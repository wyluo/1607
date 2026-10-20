#include "vfile.h"
#include "defs.h"
#include "debug.h"

static int write_vfile(struct stream *stream, const void *buf, size_t len) {
#if 0
    struct stat st;
    struct stream   *rem = &stream->conn->rem;
    int n, fd = stream->chan.fd;

    assert(fd != -1);
    n = write(fd, buf, len);
    DBG(("put_file(%p, %d): %d bytes", (void *) stream, (int) len, n));
    if (n <= 0 || (rem->io.total >= (big_int_t) rem->content_len)) {
        (void) fstat(fd, &st);
        stream->io.head = stream->headers_len =
            _shttpd_snprintf(stream->io.buf,
            stream->io.size, "HTTP/1.1 %d OK\r\n"
            "Content-Length: %lu\r\nConnection: close\r\n\r\n",
            stream->conn->status, st.st_size);
        _shttpd_stop_stream(stream);
    }
    return (n);
#endif
    return len;
}

static int read_vfile(struct stream *stream, void *buf, size_t len) {
    // assert(stream->chan.fd != -1);
    uint32_t used;
    int ret = vfile_read((void*)stream->chan.fd, buf, len, &used);
    if(ret < 0){ printf("vfile_read fail"); }

    if (used == 0) {
        vfile_seek((void*)stream->chan.fd, 0, 0);
        vfile_read((void*)stream->chan.fd, buf, len, &used);
    }

    dprt("used:%d", used);
    return used;
}

static void close_vfile(struct stream *stream) {
    (void) vfile_close((void*)stream->chan.fd);
}

int _shttpd_get_vfile(struct conn *c, char* name) {
    size_t status = 200;
    int cl; /* Content-Length */

    char* ptr = name;
    if (strncmp(ptr, c->ctx->options[OPT_ROOT], strlen(c->ctx->options[OPT_ROOT])) == 0) { ptr += strlen(c->ctx->options[OPT_ROOT]); }
    if (strncmp(ptr, "/", 1) == 0) { ptr += 1; }
    void *temp = vfile_open(ptr);
    int handle = (int)temp;
    printf("temp %p, handle %x, ptr %s\n",temp, handle, ptr);
    if(!handle){ return -1; }
    vfile_length((void*)handle, &cl);
    cl = cl * 100;

    c->loc.io.head = c->loc.headers_len = _shttpd_snprintf(c->loc.io.buf,
        c->loc.io.size,
        "HTTP/1.1 200 OK\r\n"
        "Date: Fri, 30 Jan 1970 13:05:33 GMT\r\n"
        "Last-Modified: Tue, 09 Jul 2024 14:30:52 GMT\r\n"
        "Etag: \"668cd91c.2f3f2e2\"\r\n"
        "Content-Type: audio/x-wav\r\n"
        "Content-Length: %lu\r\n"
        "Accept-Ranges: bytes\r\n"
        "\r\n", cl);
    c->status = status;
    c->loc.content_len = cl;
    c->loc.io_class = &_shttpd_io_vfile;
    c->loc.flags |= FLAG_R | FLAG_ALWAYS_READY;
    if (c->method == METHOD_HEAD) {
        _shttpd_stop_stream(&c->loc);
    }
    return handle;
}

const struct io_class _shttpd_io_vfile = {
    "vfile",
    read_vfile,
    write_vfile,
    close_vfile
};
