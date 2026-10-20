#include <stdio.h>
#include <stdlib.h>

#include "debug.h"
#include "defs.h"
#include "easy_thread.h"
#include "shttpd.h"
#include "time_utils.h"
#include "websvr.h"

typedef struct {
    easy_thread_ctx_t* thread_handle;
    struct shttpd_ctx* shttpd_handle;
} websvr_ctx_t;

static void websvr_thread(void* thread_handle, void* user_data) {
    CHECK_RET_RETURN_NULL(!thread_handle, "!thread_handle");
    CHECK_RET_RETURN_NULL(!user_data, "!user_data");

    websvr_ctx_t* ctx = (websvr_ctx_t*)user_data;
    (void)ctx;
    while (easy_thread_is_running((easy_thread_ctx_t*)thread_handle)) {
        shttpd_poll(ctx->shttpd_handle, 10 * 1000);
        delay_ms(10);
    }
}

void* websvr_open() {
    websvr_ctx_t* ctx = NULL;
    do {
        ctx = (websvr_ctx_t*)malloc(sizeof(websvr_ctx_t));
        CHECK_RET_BREAK(!ctx, "malloc fail");
        memset(ctx, 0, sizeof(websvr_ctx_t));

        easy_thread_attr_t attr = easy_thread_get_attr("websvr_thread", 32 * 1024, websvr_thread, ctx);
        ctx->thread_handle = easy_thread_open(&attr);
        CHECK_RET_BREAK(!ctx->thread_handle, "easy_thread_open error");

        return ctx;
    } while (0);
    websvr_close(ctx);
    return NULL;
}

void websvr_close(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "!handle");

    websvr_ctx_t* ctx = (websvr_ctx_t*)handle;
    websvr_stop(ctx);
    if (ctx->thread_handle) {
        easy_thread_close(ctx->thread_handle);
        ctx->thread_handle = NULL;
    }
    free(ctx);
}

int websvr_start(void* handle) {
    CHECK_RET_RETURN(!handle, -1, "!handle");

    websvr_ctx_t* ctx = (websvr_ctx_t*)handle;
    do {
        ctx->shttpd_handle = shttpd_init(0, NULL);
#if defined(FLASH_BASE) && defined(NORFLASH_FS_SIZE) && (NORFLASH_FS_SIZE > 0)
        char* root_dir_path = "/data";
#else
        char* root_dir_path = "/emmc1";
#endif
        shttpd_set_option(ctx->shttpd_handle, "root", root_dir_path);
        dprt("set root dir %s", root_dir_path);
        if (!ctx->shttpd_handle) { _shttpd_elog(E_FATAL, NULL, "%s", "Cannot initialize SHTTPD context"); break; }
        _shttpd_elog(E_LOG, NULL, "shttpd %s started on port(s) %s, serving %s", VERSION, ctx->shttpd_handle->options[OPT_PORTS], ctx->shttpd_handle->options[OPT_ROOT]);

        easy_thread_start(ctx->thread_handle);
        return 0;
    } while (0);
    return -1;
}

void websvr_stop(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");

    websvr_ctx_t* ctx = (websvr_ctx_t*)handle;
    if (ctx->thread_handle) { easy_thread_stop(ctx->thread_handle); }
    if (ctx->shttpd_handle) { shttpd_fini(ctx->shttpd_handle); ctx->shttpd_handle = NULL; }
}

int websvr_register_uri(void* handle, const char *uri, shttpd_callback_t callback, void *user_data) {
    CHECK_RET_RETURN(!handle, -1,"handle == NULL\n");
    CHECK_RET_RETURN(!uri, -1, "!uri");
    CHECK_RET_RETURN(!callback, -1, "!callback");

    websvr_ctx_t* ctx = (websvr_ctx_t*)handle;
    CHECK_RET_RETURN(!ctx->shttpd_handle, -1, "!ctx->shttpd_handle");

    return shttpd_register_uri(ctx->shttpd_handle, uri, callback, user_data);
}