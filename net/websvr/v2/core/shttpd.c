#include "defs.h"
#include "log.h"
#include "http.h"
#include "opt.h"
#include "shttpd_string.h"
#include "worker.h"
#include "debug.h"

time_t	_shttpd_current_time;	/* Current UTC time		*/
int	_shttpd_tz_offset;	/* Time zone offset from UTC	*/
int	_shttpd_exit_flag;	/* Program exit flag		*/

static void listener_destructor(struct llhead *lp) {
	struct listener	*listener = LL_ENTRY(lp, struct listener, link);
	(void) closesocket(listener->sock);
	free(listener);
}

static void registered_uri_destructor(struct llhead *lp) {
	struct registered_uri *ruri = LL_ENTRY(lp, struct registered_uri, link);
	io_emb_uri_release(ruri);
	ruri = NULL;
}

static void list_acl_destructor(struct llhead *lp) {
	struct list_acl	*list_acl = LL_ENTRY(lp, struct list_acl, link);
	free(list_acl);
}

void _shttpd_get_mime_type(struct shttpd_ctx *ctx, const char *uri, int len, struct vec *vec) {
	get_mime_type(ctx->options[OPT_MIME_TYPES], uri, len, vec);
}

static worker_t* first_worker(struct shttpd_ctx *ctx) {
	return (LL_ENTRY(ctx->list_workers.next, struct worker, link));
}

static void pass_socket(struct shttpd_ctx *ctx, int sock, int is_ssl) {
	struct llhead	*lp;
	worker_t	*worker, *lazy;
	int		buf[3];
	lazy = first_worker(ctx);
	/* Find least busy worker */
	LL_FOREACH(&ctx->list_workers, lp) {
		worker = LL_ENTRY(lp, struct worker, link);
		if (worker->num_conns < lazy->num_conns) {
			lazy = worker;
		}
	}
	buf[0] = CTL_PASS_SOCKET;
	buf[1] = sock;
	buf[2] = is_ssl;
	(void) send(lazy->ctl[1], (void *) buf, sizeof(buf), 0);
}

int set_ports(void *_ctx, const char *p)
{
	shttpd_ctx_t* ctx = (shttpd_ctx_t*)_ctx;
	int		sock, len, is_ssl, port;
	struct listener	*l;
	free_list(&ctx->list_listeners, &listener_destructor);
	FOR_EACH_WORD_IN_LIST(p, len) {
		is_ssl	= p[len - 1] == 's' ? 1 : 0;
		port	= atoi(p);

		sock = open_listening_port(port);
		if (sock == -1) {
			_shttpd_elog(E_LOG, NULL, "cannot open port %d", port);
			goto fail;
		}
		l = calloc(1, sizeof(*l));
		if (l == NULL) {
			(void) closesocket(sock);
			_shttpd_elog(E_LOG, NULL, "cannot allocate listener");
			goto fail;
		}

		l->is_ssl = is_ssl;
		l->sock	= sock;
		l->ctx	= ctx;
		LL_TAIL(&ctx->list_listeners, &l->link);
		DBG(("shttpd_listen: added socket %d", sock));
	}
	return (TRUE);
fail:
	free_list(&ctx->list_listeners, &listener_destructor);
	return (FALSE);
}

static int is_allowed(const struct shttpd_ctx *ctx, const struct usa *usa) {
	const struct list_acl	*list_acl;
	const struct llhead	*lp;
	int			allowed = '+';
	uint32_t		ip;

	LL_FOREACH(&ctx->list_acl, lp) {
		list_acl = LL_ENTRY(lp, struct list_acl, link);
		(void) memcpy(&ip, &usa->u.sin.sin_addr, sizeof(ip));
		if (list_acl->ip == (ntohl(ip) & list_acl->mask))
			allowed = list_acl->flag;
	}

	return (allowed == '+');
}

static int num_list_workers(const struct shttpd_ctx *ctx) {
	char *p = ctx->options[OPT_THREADS];
	return (p ? atoi(p) : 1);
}

static void handle_connected_socket(struct shttpd_ctx *ctx, struct usa *sap, int sock, int is_ssl) {
	if (sock >= (int) FD_SETSIZE) {
		_shttpd_elog(E_LOG, NULL, "ctx %p: discarding socket %d, too busy", ctx, sock);
		(void) closesocket(sock);
		return;
	} 
	if (!is_allowed(ctx, sap)) {
		_shttpd_elog(E_LOG, NULL, "%s is not allowed to connect", inet_ntoa(sap->u.sin.sin_addr));
		(void) closesocket(sock);
		return;
	}

	if (num_list_workers(ctx) == 1) { 
		woker_conn_create(first_worker(ctx), ctx, sock, is_ssl);
	} else {
		pass_socket(ctx, sock, is_ssl); 
	}

}


int add_listeners_to_set(struct shttpd_ctx *ctx, fd_set *read_set, fd_set *write_set, int *max_fd) {
	struct llhead	*lp;
	struct listener	*l;
	int	nowait = FALSE;
	/* Add listening sockets to the read set */
	LL_FOREACH(&ctx->list_listeners, lp) {
		l = LL_ENTRY(lp, struct listener, link);
		add_to_set(l->sock, read_set, max_fd);
		// DBG(("FD_SET(%d) (listening)", l->sock));
	}
	return (nowait);
}

/*
 * One iteration of server loop. This is the core of the data exchange.
 */


int set_alog(void *_ctx, const char *path) {
	shttpd_ctx_t* ctx = (shttpd_ctx_t*)_ctx;
	return (open_log_file(&ctx->access_log, path));
}

int set_elog(void *_ctx, const char *path) {
	shttpd_ctx_t* ctx = (shttpd_ctx_t*)_ctx;
	return (open_log_file(&ctx->error_log, path));
}

static worker_t* worker_create_to_list(struct shttpd_ctx *ctx) {
	worker_t* worker = worker_create(ctx);
	LL_TAIL(&ctx->list_workers, &worker->link);
	return (worker);
}

int stop_worker_list(struct llhead* list_worker_head) {
	struct llhead *lp;
	struct llhead *tmp;	
	worker_t *worker;
	int num = list_count(list_worker_head);
	if (num == 0) { return 0;}

	LL_FOREACH_SAFE(list_worker_head, lp, tmp) {
		worker = LL_ENTRY(lp, struct worker, link);
		LL_DEL(&worker->link);
		worker = LL_ENTRY(lp, struct worker, link);
		worker_stop(worker);
	}
	return 0;
}

int set_workers(void *_ctx, const char *value) {
	shttpd_ctx_t* ctx = (shttpd_ctx_t*)_ctx;
	int	new_num;
	int old_num;
	worker_t *worker;

    new_num = atoi(value);
	old_num = list_count(&ctx->list_workers);

	dprt("new_num:%d old_num:%d", new_num, old_num);
	if (new_num == 1) {
		stop_worker_list(&ctx->list_workers);
		worker_create_to_list(ctx);
	}
	else if (new_num > 1) {
		/* FIXME: we cannot here reduce the number of threads */
		while (new_num > old_num) {
			worker = worker_create_to_list(ctx);
			worker_run(worker);
			old_num++;
		}
	}
	return (TRUE);
}

static int shttpd_opt_init(struct shttpd_ctx *ctx) {
	const struct opt *o = NULL;
	int ret = 0;
	for (o = known_options; o->name != NULL; o++) {
		ctx->options[o->index] = o->default_value ? _shttpd_strdup(o->default_value) : NULL;
	}

	/* Call setter functions */
	for (o = known_options; o->name != NULL; o++) {
		if (o->setter && ctx->options[o->index] != NULL) {
			dprt("func:%s", o->description);
			if (o->setter(ctx, ctx->options[o->index]) == FALSE) {
				// shttpd_close(ctx);
				ret = -1;
				break;
			}
		}
	}
	return ret;
}

static void show_cfg_page(struct shttpd_arg *arg)
{
	struct shttpd_ctx	*ctx = arg->user_data;
	char opt_name[20], value[BUFSIZ];
	const struct opt	*o;
	opt_name[0] = value[0] = '\0';
	if (!strcmp(shttpd_get_env(arg, "REQUEST_METHOD"), "POST")) {
		if (arg->flags & SHTTPD_MORE_POST_DATA) { return; }
		(void) shttpd_get_var("o", arg->in.buf, arg->in.len, opt_name, sizeof(opt_name));
		(void) shttpd_get_var("v", arg->in.buf, arg->in.len, value, sizeof(value));
		shttpd_opt_modify(ctx, opt_name, value[0] ? value : NULL);
	}

	shttpd_printf(arg, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n"
	    "<html><body><h1>SHTTPD v. %s</h1>", shttpd_version());

	shttpd_printf(arg, "%s", "<table border=1"
	    "<tr><th>Option</th><th>Description</th>"
	    "<th colspan=2>Value</th></tr>");

	if (opt_name[0] != '\0' && value[0] != '\0') {
		shttpd_printf(arg, "<p style='color: green'>Saved: %s=%s</p>", opt_name, value[0] ? value : "NULL");
	}
	for (o = known_options; o->name != NULL; o++) {
		shttpd_printf(arg,
		    "<form method=post><tr><td>%s</td><td>%s</td>"
		    "<input type=hidden name=o value='%s'>"
		    "<td><input type=text name=v value='%s'></td>"
		    "<td><input type=submit value=save></td></form></tr>",
		    o->name, o->description, o->name,
		    ctx->options[o->index] ? ctx->options[o->index] : "");
	}
	shttpd_printf(arg, "%s", "</table></body></html>");
	arg->flags |= SHTTPD_END_OF_OUTPUT;
}

int set_cfg_uri(void *_ctx, const char *uri) {
	shttpd_ctx_t* ctx = (shttpd_ctx_t*)_ctx;
	free_list(&ctx->list_registered_uris, &registered_uri_destructor);
	if (uri != NULL) { shttpd_register_uri(ctx, uri, &show_cfg_page, ctx); }
	return (TRUE);
}

shttpd_ctx_t* shttpd_open(int argc, char *argv[]) {
	shttpd_ctx_t *ctx;
	struct tm *tm; (void)tm;
	do {
		ctx = (shttpd_ctx_t*)malloc(sizeof(shttpd_ctx_t));
		CHECK_RET_RETURN(!ctx, NULL, "calloc");
		memset(ctx, 0, sizeof(shttpd_ctx_t));

		LL_INIT(&ctx->list_registered_uris);
		LL_INIT(&ctx->list_error_handlers);
		LL_INIT(&ctx->list_acl);
		LL_INIT(&ctx->list_ssi_funcs);
		LL_INIT(&ctx->list_listeners);
		LL_INIT(&ctx->list_workers);

		int ret = shttpd_opt_init(ctx);
		CHECK_RET_BREAK(ret < 0, "shttpd_opt_init");

		_shttpd_current_time = time(NULL);
		tm = localtime(&_shttpd_current_time);
		_shttpd_tz_offset = 0;

		int count = list_count(&ctx->list_workers);
		dprt("worker count:%d", count);
		return (ctx);
	} while(0);
	shttpd_close(ctx);
	return NULL;
}

void shttpd_close(struct shttpd_ctx *ctx) {
	if (!ctx) { return; }
	free_list(&ctx->list_workers, worker_destructor);
	free_list(&ctx->list_registered_uris, registered_uri_destructor);
	free_list(&ctx->list_acl, list_acl_destructor);
	free_list(&ctx->list_listeners, listener_destructor);

	for (int i = 0; i < NELEMS(ctx->options); i++) {
		if (ctx->options[i]) { free(ctx->options[i]); }
	}
	if (ctx->access_log) { fclose(ctx->access_log); }
	if (ctx->error_log)	{ fclose(ctx->error_log); }
	free(ctx);
}

int shttpd_opt_modify(struct shttpd_ctx *ctx, const char *opt, const char *val) {
	int index = opt_get_index(opt);
	CHECK_RET_RETURN(index < 0, -1, "opt_get_index");
	opt_set(opt, val, ctx);

	if (ctx->options[index]) { free(ctx->options[index]); }
	ctx->options[index] = val ? _shttpd_strdup(val) : NULL;
	return 0;
}

void shttpd_poll(struct shttpd_ctx *ctx, int milliseconds) {
	struct llhead	*lp;
	struct listener	*l;
	fd_set read_set, write_set;
	int sock, max_fd = -1;
	struct usa	sa;
	_shttpd_current_time = time(0);
	// printf("_shttpd_current_time: %ld\n", _shttpd_current_time);
	FD_ZERO(&read_set);
	FD_ZERO(&write_set);

	// 添加相关socket到read_set/write_set
	int no_wait = add_listeners_to_set(ctx, &read_set, &write_set, &max_fd);

	if (num_list_workers(ctx) == 1) { 
		no_wait = worker_add_to_set(first_worker(ctx), &max_fd, &read_set, &write_set); 
	}

	if (no_wait) { milliseconds = 0; }
	int err = do_select(max_fd, &read_set, &write_set, milliseconds);
	if (err < 0){ return; }

	/* Check for incoming connections on listener sockets */
	LL_FOREACH(&ctx->list_listeners, lp) {
		l = LL_ENTRY(lp, struct listener, link);
		if (!FD_ISSET(l->sock, &read_set)) { continue; }
		do {
			sa.len = sizeof(sa.u.sin);
			sock = accept(l->sock, &sa.u.sa, &sa.len);
			if (sock >= 0) {
				handle_connected_socket(ctx, &sa, sock, l->is_ssl);
			}
		} while (sock != -1);
	}

	if (num_list_workers(ctx) == 1) { 
		process_worker_sockets(first_worker(ctx), &read_set, ctx->options[OPT_ALIASES]); 
	}
}

void shttpd_register_uri(struct shttpd_ctx *ctx, const char *uri, shttpd_callback_t callback, void *data) {
	registered_uri_t* e = io_emb_uri_create(uri, callback, data);
	LL_TAIL(&ctx->list_registered_uris, &e->link);
}

void shttpd_show_register_uri_list(struct shttpd_ctx *ctx) {
	io_emb_show_registered_list(&ctx->list_registered_uris);
}