#include "http_media/http.h"
#include "player_common.h"
#include "src.h"
#include "event_listener.h"

typedef struct {
    void* http_handle;
    int file_size;
    src_ctx* base;
} src_http_ctx;

static void onerror(int http_error, int local_error, void* param, int support_retry) {
    CHECK_RET_RETURN_NULL(!param, "param == NULL");
    src_http_ctx* ctx = (src_http_ctx*)param;
    src_ctx* base = ctx->base;
    CHECK_RET_RETURN_NULL(!base, "base == NULL");
    eprt("http %d local %d", http_error, local_error);
    if (base->listener && base->listener->on_event) {
        base->listener->on_event(base->listener->param, EVENT_ERROR_SRC, NULL, 0);
    }
}

void src_http_close(void* handle) {
    if (!handle) return;
    src_http_ctx* ctx = (src_http_ctx*)handle;
    if (ctx->http_handle) {
        http_close(ctx->http_handle);
        ctx->http_handle = NULL;
    }
    free(ctx);
    dprt("success");
}


void* src_http_open(void* base) { 
    CHECK_RET_RETURN(!base, NULL, "base == NULL");
    src_http_ctx* ctx;
    do {
        ctx = (src_http_ctx *)malloc(sizeof(src_http_ctx));
        if (!ctx) {
            eprt("Err:malloc\n");
            break;
        }
        memset(ctx, 0, sizeof(src_http_ctx));

        ctx->base = (src_ctx*)base;
        //prt_ls("D|", ctx->base->url, strlen(ctx->base->url));

        http_attr_t http_attr;
        memset(&http_attr, 0, sizeof(http_attr_t));
        http_attr.buffer_size = 300 * 1024;
        http_attr.onerror = onerror;
        http_attr.onerror_param = ctx;
#ifdef RTOS 
        http_attr.priority = osPriorityNormal ;
#endif
        ctx->http_handle = http_open(ctx->base->url, &http_attr);
        CHECK_RET_BREAK(!ctx->http_handle, "http_open");

        return ctx;
    } while(0);

    src_http_close(ctx);
    return NULL;
}


int src_http_read(void* handle, uint8_t* buffer, unsigned int len, unsigned int* real, int* flag) {
    if (!handle) return -1;
    src_http_ctx* ctx = (src_http_ctx*)handle;
    *real = 0;
    *flag = 0;
    return http_read(ctx->http_handle, buffer, len, real, flag);
}

int src_http_peek(void* handle, uint8_t* buffer, unsigned int len, unsigned int* real) {
    if (!handle) return -1;
    src_http_ctx* ctx = (src_http_ctx*)handle;
    *real = 0;
    return http_peek(ctx->http_handle, buffer, len, real);
}

int src_http_seek(void* handle, int pos) {
    if (!handle) return -1;
    src_http_ctx* ctx = (src_http_ctx*)handle;
    http_seek(ctx->http_handle, pos);
    return 0;
}

int src_http_ctl(void* handle, SRC_CTL type, void* parambuf, int parambufsize, void* retbuf, int retbufsize) {
    if (!handle) return -1;
    src_http_ctx* ctx = (src_http_ctx*)handle;
    if (type == SRC_CTL_GET_FILE_LENGTH) {
        long length;
        if (http_get_content_length(ctx->http_handle, &length) < 0) {
            return -1;
        }
        memcpy(retbuf, &length, retbufsize);
    } 
    return 0;
}

int src_http_filled(void* handle, uint32_t* filled) {
    if (!handle) return -1;
    src_http_ctx* ctx = (src_http_ctx*)handle;
    return http_get_cache_size(ctx->http_handle, filled);
}

int src_http_is_eof(void* handle, unsigned int* eof) {
    if (!handle) return -1;
    src_http_ctx* ctx = (src_http_ctx*)handle;
    return http_is_eof(ctx->http_handle, eof);
}

src_op_t src_http_op = {
    .open = src_http_open,
    .close = src_http_close,
    .seek = src_http_seek,
    .start = NULL,
    .stop = NULL,
    .read = src_http_read,
    .peek = src_http_peek,
    .ctl = src_http_ctl,
    .filled = src_http_filled,
    .is_eof = src_http_is_eof,
};

