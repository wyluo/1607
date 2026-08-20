#include "player_common.h"
#include "src.h"
#include "vfile.h"

typedef struct {
    void* file;
    int file_size;
    src_ctx* base;
} src_file_ctx;

static long get_file_size(void* handle) {
    if (!handle) return -1;
    src_file_ctx* ctx = (src_file_ctx*)handle;
    int length;
    if (vfile_length(ctx->file, &length) < 0) {
        return -1;
    }
    return length;
}

static void src_file_close(void* handle) {
    if (!handle) return;
    src_file_ctx* ctx = (src_file_ctx*)handle;
    if (ctx->file) {
        vfile_close(ctx->file);
        ctx->file = NULL;
    }
    free(ctx);
}


static void* src_file_open(void* base) { 
    CHECK_RET_RETURN(!base, NULL, "base == NULL");
    src_file_ctx* ctx;
    do {
        ctx = (src_file_ctx *)malloc(sizeof(src_file_ctx));
        if (!ctx) {
            eprt("Err:malloc\n");
            break;
        }
        memset(ctx, 0, sizeof(src_file_ctx));
        ctx->base = (src_ctx*)base;
        ctx->file = vfile_open(ctx->base->url);
        CHECK_RET_BREAK(!ctx->file, "fopen");
        ctx->file_size = get_file_size(ctx);

        return ctx;
    } while(0);

    src_file_close(ctx);
    return NULL;
}


static int src_file_read(void* handle, uint8_t* buffer, unsigned int len, unsigned int* real, int* flag) {
    if (!handle) return -1;
    src_file_ctx* ctx = (src_file_ctx*)handle;
    if (!ctx->file) { return -1; }
    *real = 0;
    *flag = 0;

    int ret = vfile_read(ctx->file, buffer, len, real);
    if (ret < 0) {
        return -1;
    }

    long pos = vfile_tell(ctx->file);
    if (pos >= ctx->file_size) {
        *flag = 1;
    }
    // dprt("pos %ld", pos);
    return 0;
}

static int src_file_peek(void* handle, uint8_t* buffer, unsigned int len, unsigned int* real) {
    if (!handle) return -1;
    src_file_ctx* ctx = (src_file_ctx*)handle;
    *real = 0;

    return vfile_peek(ctx->file, buffer,len, real);
}

static int src_file_seek(void* handle, int pos) {
    if (!handle) return -1;
    src_file_ctx* ctx = (src_file_ctx*)handle;
    vfile_seek(ctx->file, pos, 0);
    return 0;
}

static int src_file_is_eof(void* handle, unsigned int* eof) {
    if (!handle) return 0; 
    src_file_ctx* ctx = (src_file_ctx*)handle;
    int pos = vfile_tell(ctx->file);
    // dprt("pos %d filesize %d", pos, ctx->file_size);
    if (pos >= ctx->file_size) {
        *eof = 1;
    }
    return 0;
}


static int src_file_ctl(void* handle, SRC_CTL type, void* parambuf, int parambufsize, void* retbuf, int retbufsize) {
    if (!handle) return 0; 
    src_file_ctx* ctx = (src_file_ctx*)handle;
    if (type == SRC_CTL_GET_FILE_LENGTH) {
        memcpy(retbuf, &ctx->file_size, retbufsize);
    }
    return 0;
}

src_op_t src_vfile_op = {
    .open = src_file_open,
    .close = src_file_close,
    .seek = src_file_seek,
    .read = src_file_read,
    .peek = src_file_peek,
    .ctl = src_file_ctl,
    .is_eof = src_file_is_eof,
    .start = NULL,
    .stop = NULL,
};


#if 0
void src_vfile_unit_test() {
    src_op_t op = src_vfile_op;
    char* path = "/connecting.mp3";
    unsigned char buf[1024 * 10] = {0};
    void* handle = op.open(NULL, path);
    unsigned int readed;
    int eof;
    if (handle) {
        int length;
        op.ctl(handle, SRC_CTL_GET_FILE_LENGTH, NULL, 0, &length, sizeof(length));
        dprt("length %d\n", length);
        op.read(handle, buf, 10, &readed, &eof);
        hexdump("", buf, readed);

        op.seek(handle, 32);
        op.read(handle, buf, 10, &readed, &eof);
        hexdump("", buf, readed);

        op.peek(handle, buf, 10, &readed);
        hexdump("", buf, readed);
        op.read(handle, buf, 10, &readed, &eof);
        hexdump("", buf, readed);

        op.close(handle);
    }
}
#endif