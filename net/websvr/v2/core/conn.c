#include "conn.h"
#include "shttpd_string.h"
#include "http.h"
#include "compat_unix.h"
#include "debug.h"
#include <stdio.h>

static void parse_http_request(struct conn *c, char* alias);

conn_t* conn_create(void* worker, void* ctx, int sock, char* alias) {
	struct conn	*c = NULL;
	struct usa sa;
    do {
        sa.len = sizeof(sa.u.sin);
        (void) _shttpd_set_non_blocking_mode(sock);
        
		int ret = getpeername(sock, &sa.u.sa, &sa.len);
		CHECK_RET_BREAK(ret < 0, "getpeername");
        c = calloc(1, sizeof(*c) + 2 * URI_MAX);
		CHECK_RET_BREAK(!c, "calloc");
 
        c->rem.conn		= c->loc.conn = c;
        c->ctx			= ctx;
        c->worker		= worker;
        c->sa			= sa;
        c->birth_time	= _shttpd_current_time;
        c->expire_time	= _shttpd_current_time + EXPIRE_TIME;

        (void) getsockname(sock, &sa.u.sa, &sa.len);
        c->loc_port = sa.u.sin.sin_port;

        c->loc.io_class	= NULL;

        c->rem.io_class	= &_shttpd_io_socket;
        c->rem.chan.sock = sock;

        /* Set IO buffers */
        c->loc.io.buf	= (char *) (c + 1);
        c->rem.io.buf	= c->loc.io.buf + URI_MAX;
        c->loc.io.size	= c->rem.io.size = URI_MAX;
        if (alias) { c->alias = strdup(alias); }

        dprt("%s:%hu connected (socket %d)", inet_ntoa(* (struct in_addr *) &sa.u.sin.sin_addr.s_addr), ntohs(sa.u.sin.sin_port), sock);
        return c;
    } while(0);
	if (sock >= 0) { closesocket(sock); }
    conn_release(c);
    return NULL;
}

int conn_release(conn_t* c) {
    if (!c) { return 0; }

	static const struct vec	vec = {"close", 5};
	int	do_close = 0;

	// printf(("Disconnecting %d (%.*s)\n", c->rem.chan.sock, 
    //     c->ch.connection.v_vec.len, c->ch.connection.v_vec.ptr));

	if (c->loc.io_class && c->loc.io_class->io_close) {
        c->loc.io_class->io_close(&c->loc);
        c->loc.io_class = NULL;
    }

	if((c->ch.connection.v_vec.len >= vec.len && !_shttpd_strncasecmp(vec.ptr, c->ch.connection.v_vec.ptr,vec.len)) ||
	    (c->major_version < 1 || (c->major_version >= 1 && c->minor_version < 1))) {
        do_close = 1;
    }

	if (c->request) { free(c->request); c->request = NULL; }
	if (c->uri) { free(c->uri); c->uri = NULL; }

	/* Keep the connection open only if we have Content-Length set */
	if (do_close == 0 && c->loc.content_len > 0) {
		c->loc.io_class = NULL;
		c->loc.flags = 0;
		c->loc.content_len = 0;
		c->rem.flags = FLAG_W | FLAG_R | FLAG_SSL_ACCEPTED;
		c->query = c->request = c->uri = c->path_info = NULL;
		c->mime_type.len = 0;
		(void) memset(&c->ch, 0, sizeof(c->ch));
		io_clear(&c->loc.io);
		c->birth_time = _shttpd_current_time;
		if (io_data_len(&c->rem.io) > 0) { 
            conn_process_connection(c, c->alias, 0, 0); 
        }
        return 1;
	}

    if (c->rem.io_class) { c->rem.io_class->io_close(&c->rem); c->rem.io_class = NULL; }
    if (c->alias) { free(c->alias); c->alias = NULL; }
    LL_DEL(&c->link);
    free(c);
    return 0;
}

int conn_set_request_method(struct conn *c) {
	const struct vec	*v;
	/* Set the request method */
	for (v = _shttpd_known_http_methods; v->ptr != NULL; v++) {
		if (!memcmp(c->rem.io.buf, v->ptr, v->len)) {
			c->method = v - _shttpd_known_http_methods;
			break;
		}
	}
	return (v->ptr == NULL);
}

#ifdef WEBSVR_FILE_SYS_SUPPORT
static int conn_get_path_info(struct conn *c, char* root, char *path, struct stat *stp)
{
	char *p, *e;
	if (_shttpd_stat(path, stp) == 0) { return (0); }
	p = path + strlen(path);
	e = path + strlen(root) + 2;
	/* Strip directory parts of the path one by one */
	for (; p > e; p--) {
		if (*p == '/') {
			*p = '\0';
			if (!_shttpd_stat(path, stp) && !S_ISDIR(stp->st_mode)) {
				c->path_info = p + 1;
				return (0);
			} else {
				*p = '/';
			}
		}
	}
	return (-1);
}

static int find_index_file(struct conn *c, char *path, size_t maxpath, struct stat *stp) {
	char buf[FILENAME_MAX] = {0};
	struct shttpd_ctx* ctx = (struct shttpd_ctx*)c->ctx;
	const char *s = ctx->options[OPT_INDEX_FILES];
	size_t len;

	FOR_EACH_WORD_IN_LIST(s, len) {
		/* path must end with '/' character */
		_shttpd_snprintf(buf, sizeof(buf), "%s%.*s", path, len, s);
		if (_shttpd_stat(buf, stp) == 0) {
			_shttpd_strlcpy(path, buf, maxpath);
			get_mime_type(NULL, s, len, &c->mime_type);
			return (0);
		}
	}
	return (-1);
}
#endif

void conn_process_connection(struct conn *c, char* alias, int remote_ready, int local_ready) {
	/* Read from remote end if it is ready */
	if (remote_ready && io_space_len(&c->rem.io)) { stream_read_data(&c->rem); }
	/* If the request is not parsed yet, do so */
	if (!(c->rem.flags & FLAG_HEADERS_PARSED)) { parse_http_request(c, alias); }

	if (io_data_len(&c->loc.io) > 0) {
		DBG(("loc: %d [%.*s]", (int) io_data_len(&c->loc.io), (int) io_data_len(&c->loc.io), io_data(&c->loc.io)));
	}
	if (io_data_len(&c->rem.io) > 0) {
		DBG(("rem: %d [%.*s]", (int) io_data_len(&c->rem.io), (int) io_data_len(&c->rem.io), io_data(&c->rem.io)));
	}

	/* Read from the local end if it is ready */
	if (local_ready && io_space_len(&c->loc.io)) { stream_read_data(&c->loc); }

	if (io_data_len(&c->rem.io) > 0 && (c->loc.flags & FLAG_W) && c->loc.io_class && c->loc.io_class->io_write) { 
        stream_write_data(&c->rem, &c->loc); 
    }
	if (io_data_len(&c->loc.io) > 0 && c->rem.io_class) { 
        stream_write_data(&c->loc, &c->rem);
    }
}

int conn_is_need_destory(conn_t* conn) {
    if (_shttpd_current_time > conn->expire_time) { return 1; }
    if (conn->rem.flags & FLAG_CLOSED) { return 1; }
    if ((conn->loc.flags & FLAG_CLOSED) && io_data_len(&conn->loc.io) == 0) { return 1; }
    return 0;
}



static void decide_what_to_do(struct conn *c, char* alias)
{
	char path[URI_MAX], *root;
	struct vec	alias_uri, alias_path;
	struct stat	st;
	
	struct registered_uri *ruri;
	struct shttpd_ctx* ctx = (struct shttpd_ctx*)c->ctx;
	dprt("decide_what_to_do: [%s]", c->uri);

	if ((c->query = strchr(c->uri, '?')) != NULL) { *c->query++ = '\0'; }

	url_decode(c->uri, strlen(c->uri), c->uri, strlen(c->uri) + 1);
	remove_double_dots(c->uri);
	
	root = ctx->options[OPT_ROOT];
	if (strlen(c->uri) + strlen(root) >= sizeof(path)) {
		conn_send_server_error(c, 400, "URI is too long");
		return;
	}

	(void) _shttpd_snprintf(path, sizeof(path), "%s%s", root, c->uri);
	dprt("path:%s", path);
	/* User may use the aliases - check URI for mount point */
	if (is_alias(alias, c->uri, &alias_uri, &alias_path) != NULL) {
		(void) _shttpd_snprintf(path, sizeof(path), "%.*s%s", alias_path.len, alias_path.ptr, c->uri + alias_uri.len);
		DBG(("using alias %.*s -> %.*s", alias_uri.len, alias_uri.ptr, alias_path.len, alias_path.ptr));
	}
	ruri = io_emb_is_registered_uri(&ctx->list_registered_uris, c->uri);
	if (ruri) {
		io_emb_setup(c, ruri->callback, ruri->callback_data);
		return;
	}
#ifdef WEBSVR_FILE_SYS_SUPPORT
	int rc;
	char buf[1024];
	if (strstr(path, HTPASSWD)) {
		/* Do not allow to view passwords files */
		conn_send_server_error(c, 403, "Forbidden");
		return;
	}
	if (c->method == METHOD_PUT) {
		c->status = _shttpd_stat(path, &st) == 0 ? 200 : 201;
		if (c->ch.range.v_vec.len > 0) {
			conn_send_server_error(c, 501, "PUT Range Not Implemented");
		} 
        else if ((rc = io_dir_put_dir(path)) == 0) {
			conn_send_server_error(c, 200, "OK");
		} 
        else if (rc == -1) {
			conn_send_server_error(c, 500, "PUT Directory Error");
		} 
        else if (c->rem.content_len == 0) {
			conn_send_server_error(c, 411, "Length Required");
		} 
        else if ((c->loc.chan.fd = _shttpd_open(path, O_WRONLY | O_BINARY | O_CREAT | O_NONBLOCK | O_TRUNC, 0644)) == -1) {
			conn_send_server_error(c, 500, "PUT Error");
		} 
        else {
			DBG(("PUT file [%s]", c->uri));
			c->loc.io_class = &_shttpd_io_file;
			c->loc.flags |= FLAG_W | FLAG_ALWAYS_READY ;
		}
		return;
	}

	if (c->method == METHOD_DELETE) {
		DBG(("DELETE [%s]", c->uri));
		if (_shttpd_remove(path) == 0) {
			conn_send_server_error(c, 200, "OK");
		} else {
			conn_send_server_error(c, 500, "DELETE Error");
		}
		return;
	}

	// int vfile = _shttpd_get_vfile(c, path);
	// if (vfile != -1) { c->loc.chan.fd = vfile; return; }
	if (conn_get_path_info(c, ctx->options[OPT_ROOT], path, &st) != 0) {
		conn_send_server_error(c, 404, "Not Found");
		return;
	} 

	if (S_ISDIR(st.st_mode)) {
		if (path[strlen(path) - 1] != '/') {
			(void) _shttpd_snprintf(buf, sizeof(buf), "Moved Permanently\r\nLocation: %s/", c->uri);
			conn_send_server_error(c, 301, buf);
			return;
		}

		if (find_index_file(c, path, sizeof(path) - 1, &st) == -1 && !IS_TRUE(ctx, OPT_DIR_LIST)) {
			conn_send_server_error(c, 403, "Directory Listing Denied");
			return;
		}

		if (IS_TRUE(ctx, OPT_DIR_LIST)) {
			if ((c->loc.chan.dir.path = _shttpd_strdup(path)) != NULL) {
				io_dir_get_dir(c);
			} else {
				conn_send_server_error(c, 500, "GET Directory Error");
			}
			return;
		} 

		if (IS_TRUE(ctx, OPT_DIR_LIST)) {
			if ((c->loc.chan.dir.path = _shttpd_strdup(path)) != NULL) {
				io_dir_get_dir(c);
			} else {
				conn_send_server_error(c, 500, "GET Directory Error");
			}
		} else {
			conn_send_server_error(c, 403, "Directory listing denied");
		}
		return;
	}
#endif
	if (c->ch.ims.v_time && st.st_mtime <= c->ch.ims.v_time) {
		conn_send_server_error(c, 304, "Not Modified");
		return;
	}
#ifdef WEBSVR_FILE_SYS_SUPPORT
	if ((c->loc.chan.fd = _shttpd_open(path, O_RDONLY | O_BINARY, 0644)) != -1) {
		io_file_get_st(c, &st);
		return;
	}
#endif
#ifdef WEBSVR_VFILE_SUPPORT
	int vfile = io_vfile_get_st(c, path);
	if (vfile != -1) { c->loc.chan.fd = vfile; return; }
#endif

	conn_send_server_error(c, 500, "Internal Error");
}

static void parse_http_request(struct conn *c, char* alias)
{
	char *s, *e, *p, *start;
	int	uri_len, req_len, n;

	s = io_data(&c->rem.io);;
	req_len = c->rem.headers_len = get_headers_len(s, io_data_len(&c->rem.io));

	if (req_len == 0 && io_space_len(&c->rem.io) == 0) {
		io_clear(&c->rem.io);
		conn_send_server_error(c, 400, "Request is too big");
	}

	if (req_len == 0) {
		return;
	} else if (req_len < 16) {	/* Minimal: "GET / HTTP/1.0\n\n" */
		conn_send_server_error(c, 400, "Bad request");
	} else if (conn_set_request_method(c)) {
		conn_send_server_error(c, 501, "Method Not Implemented");
	} else if ((c->request = _shttpd_strndup(s, req_len)) == NULL) {
		conn_send_server_error(c, 500, "Cannot allocate request");
	}

	if (c->loc.flags & FLAG_CLOSED) { return; }
	io_inc_tail(&c->rem.io, req_len);
	// DBG(("Conn %d: parsing request: [%.*s]", c->rem.chan.sock, req_len, s));
	c->rem.flags |= FLAG_HEADERS_PARSED;

	/* Set headers pointer. Headers follow the request line */
	c->headers = memchr(c->request, '\n', req_len);
	assert(c->headers != NULL);
	assert(c->headers < c->request + req_len);
	if (c->headers > c->request && c->headers[-1] == '\r') {
		c->headers[-1] = '\0';
	}
	*c->headers++ = '\0';

	/*
	 * Now make a copy of the URI, because it will be URL-decoded,
	 * and we need a copy of unmodified URI for the access log.
	 * First, we skip the REQUEST_METHOD and shift to the URI.
	 */
	for (p = c->request, e = p + req_len; *p != ' ' && p < e; p++);
	while (p < e && *p == ' ') { p++; } 

	/* Now remember where URI starts, and shift to the end of URI */
	for (start = p; p < e && !isspace((unsigned char)*p); ) { p++; }
	uri_len = p - start;

	/* Skip space following the URI */
	while (p < e && *p == ' ') { p++; }

	/* Now comes the HTTP-Version in the form HTTP/<major>.<minor> */
	if (sscanf(p, "HTTP/%lu.%lu%n",
	    &c->major_version, &c->minor_version, &n) != 2 || p[n] != '\0') {
		conn_send_server_error(c, 400, "Bad HTTP version");
        return;
	} 
    if (c->major_version > 1 ||
	    (c->major_version == 1 && c->minor_version > 1)) {
		conn_send_server_error(c, 505, "HTTP version not supported");
        return;
    } 
    if (uri_len <= 0) {
		conn_send_server_error(c, 400, "Bad URI");
        return;
	} 
    c->uri = malloc(uri_len + 1);
    if (c->uri == NULL) {
		conn_send_server_error(c, 500, "Cannot allocate URI");
        return;
	}  

    _shttpd_strlcpy(c->uri, (char *) start, uri_len + 1);
    parse_headers(c->headers, (c->request + req_len) - c->headers, &c->ch);

    /* Remove the length of request from total, count only data */
    assert(c->rem.io.total >= (big_int_t) req_len);
    c->rem.io.total -= req_len;
    c->rem.content_len = c->ch.cl.v_big_int;
    decide_what_to_do(c, alias);
}

int conn_add_to_set(conn_t *c, int *max_fd, fd_set *read_set, fd_set *write_set) {
    int no_wait = 0;

    if (io_space_len(&c->rem.io)) { // 如果还有空间可以接收remote数据
        add_to_set(c->rem.chan.sock, read_set, max_fd);
    }

    /*
    * If there is some data read from local endpoint, check the
    * remote socket for write availability
    */
    //如果还是空间可以发送local数据
    if (io_data_len(&c->loc.io) && !(c->loc.flags & FLAG_SUSPEND)) {
        add_to_set(c->rem.chan.sock, write_set, max_fd);
    }
    /*
    * Set select wait interval to zero if FLAG_ALWAYS_READY set
    */
    if (io_space_len(&c->loc.io) && (c->loc.flags & FLAG_R) && (c->loc.flags & FLAG_ALWAYS_READY)) { no_wait = 1; }
    if (io_data_len(&c->rem.io) && (c->loc.flags & FLAG_W) && (c->loc.flags & FLAG_ALWAYS_READY)) { no_wait = 1; }
    return no_wait;
}

void conn_send_server_error(struct conn *c, int status, const char *reason) {
	struct llhead *lp;
	struct error_handler *e;

	struct shttpd_ctx* ctx = (struct shttpd_ctx*)c->ctx;

	LL_FOREACH(&ctx->list_error_handlers, lp) {
		e = LL_ENTRY(lp, struct error_handler, link);

		if (e->code == status) {
			if (c->loc.io_class != NULL && c->loc.io_class->io_close != NULL) {
				c->loc.io_class->io_close(&c->loc);
			}
			io_clear(&c->loc.io);
			io_emb_setup(c, e->callback, e->callback_data);
			return;
		}
	}

	io_clear(&c->loc.io);
	c->loc.io.head = _shttpd_snprintf(c->loc.io.buf, c->loc.io.size,
	    "HTTP/1.1 %d %s\r\n"
	    "Content-Type: text/plain\r\n"
	    "Content-Length: 12\r\n"
	    "\r\n"
	    "Error: %03d\r\n",
	    status, reason, status);
	c->loc.content_len = 10;
	c->status = status;
	stream_stop(&c->loc);
}