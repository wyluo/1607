#include "src.h"
#include "player_common.h"

// extern src_op_t src_vfile_op;
// extern src_op_t src_file_op;
extern src_op_t src_http_op;



static void init_src_op(src_ctx* ctx) {
    if(strncmp(ctx->url, "http", strlen("http")) == 0) { ctx->src_op = src_http_op; return; } 
    // ctx->src_op = src_file_op;
}

void* src_open(char* url) { 
    src_ctx* ctx;
    do {
        ctx = (src_ctx *)malloc(sizeof(src_ctx));
        if (!ctx) {
            eprt("Err:malloc\n");
            break;
        }
        memset(ctx, 0, sizeof(src_ctx));
        strncpy(ctx->url, url, sizeof(ctx->url) - 1);
        init_src_op(ctx);
        ctx->protocol_handle = ctx->src_op.open(ctx);
        CHECK_RET_BREAK(!ctx->protocol_handle, "open %s", url);

        return ctx;
    } while(0);

    src_close(ctx);
    return NULL;
}

void src_close(void* handle) {
    if (!handle) return;
    src_ctx* ctx = (src_ctx*)handle;

    if (ctx->protocol_handle) {
        ctx->src_op.close(ctx->protocol_handle);
        ctx->protocol_handle = NULL;
    }

    free(ctx);
}



int src_start(void* handle) { 
    if (!handle) return -1;
    src_ctx* ctx = (src_ctx*)handle;
    if (ctx->protocol_handle && ctx->src_op.start) {
        ctx->src_op.start(ctx->protocol_handle);
    }
    return 0;
}

void src_stop(void* handle) { 
    if (!handle) return;
    src_ctx* ctx = (src_ctx*)handle;
    if (ctx->protocol_handle && ctx->src_op.stop) {
        ctx->src_op.stop(ctx->protocol_handle);
    }
}

int src_pause(void* handle) {
    if (!handle) return -1;
    // src_ctx* ctx = (src_ctx*)handle;
    return 0;
}

int src_read(void* handle, uint8_t* buffer, unsigned int len, unsigned int* real, int* flag) {
    if (!handle) return -1;
    src_ctx* ctx = (src_ctx*)handle;
    if (ctx->protocol_handle && ctx->src_op.read) {
        ctx->src_op.read(ctx->protocol_handle, buffer, len, real, flag);
    }
    return 0;
}

int src_peek(void* handle, unsigned char* buffer, unsigned int len, unsigned int* real) {
    if (!handle) return -1;
    src_ctx* ctx = (src_ctx*)handle;
    if (ctx->protocol_handle && ctx->src_op.peek) {
        ctx->src_op.peek(ctx->protocol_handle, buffer, len, real);
    }
    return 0;    
}

int src_seek(void* handle, int pos) {
    if (!handle) return -1;
    src_ctx* ctx = (src_ctx*)handle;
    if (ctx->protocol_handle && ctx->src_op.seek) {
        ctx->src_op.seek(ctx->protocol_handle, pos);
    }
    return 0;
}

int src_ctl(void* handle, SRC_CTL type, void* parambuf, int parambufsize, void* retbuf, int retbufsize) {
    if (!handle) return -1;
    src_ctx* ctx = (src_ctx*)handle;
    if (ctx->protocol_handle && ctx->src_op.ctl) {
        ctx->src_op.ctl(ctx->protocol_handle, type, parambuf, parambufsize, retbuf, retbufsize);
    }
    return 0;    
}

int src_is_eof(void* handle, unsigned int* eof) {
    if (!handle) return -1;
    src_ctx* ctx = (src_ctx*)handle;
    int ret = 0;
    if (ctx->protocol_handle && ctx->src_op.is_eof) {
        ret = ctx->src_op.is_eof(ctx->protocol_handle, eof);
    }
    return ret;
}

int src_filled(void* handle, uint32_t* filled) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    CHECK_RET_RETURN(!filled, -1, "!filled");
    src_ctx* ctx = (src_ctx*)handle;
    int ret = -1;
    if (ctx->protocol_handle && ctx->src_op.filled) {
        ret = ctx->src_op.filled(ctx->protocol_handle, filled);
    }
    return ret;
}

void src_set_eventlistener(void* handle, event_listener_t* event_listener) {
    if (!handle) return;
    src_ctx* ctx = (src_ctx*) handle;
    ctx->listener = event_listener;
}

int src_get_url(void* handle, char* buf, int len) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    CHECK_RET_RETURN(!buf, -1, "!buf");
    src_ctx* ctx = (src_ctx*) handle;
    strncpy(buf, ctx->url, len - 1);
    return 0;
}



void test_src(int argc, char* argv[]) {
    char* url = argv[1];
    unsigned char buf[1024] = {0};
    unsigned int real;
    int eof;
    void* handle = src_open(url);
    CHECK_RET_RETURN_NULL(!handle, "src_open");

    while(1) {
        src_read(handle, buf, sizeof(buf), &real, &eof);
        if (eof) {
            dprt("eof");
            break;
        }
        printf("%5d|%s||real %d\n", __LINE__, __FUNCTION__, real);
        osDelay(10);
    }
    src_close(handle);
} 