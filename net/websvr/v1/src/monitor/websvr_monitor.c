#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debug.h"
#include "time_utils.h"
#include "websvr_monitor.h"
#include "websvr_monitor_priv.h"

static void websvr_monitor_thread(void* thread_handle, void* user_data) {
    CHECK_RET_RETURN_NULL(!thread_handle, "thread_handle == NULL\n");
    CHECK_RET_RETURN_NULL(!user_data, "user_data == NULL\n");

    websvr_monitor_ctx_t* ctx = (websvr_monitor_ctx_t*)user_data;
    while (easy_thread_is_running((easy_thread_ctx_t*)thread_handle)) {
        websvr_monitor_net(ctx, 100);
        websvr_monitor_system(ctx, 3 * 1000);
        delay_ms(20);
    }
}

void* websvr_monitor_open() {
    websvr_monitor_ctx_t* ctx = NULL;
    do {
        int ret = -1;
        ctx = (websvr_monitor_ctx_t*)malloc(sizeof(websvr_monitor_ctx_t));
        CHECK_RET_BREAK(!ctx, "malloc fail");
        memset(ctx, 0, sizeof(websvr_monitor_ctx_t));

        easy_thread_attr_t attr = easy_thread_get_attr("websvr_monitor_thread", 32 * 1024, websvr_monitor_thread, ctx);
        ctx->thread_handle = easy_thread_open(&attr);
        CHECK_RET_BREAK(!ctx->thread_handle, "easy_thread_open error");

        ret = websvr_monitor_net_init(ctx);
        CHECK_RET_BREAK(ret != 0, "websvr_monitor_net_init error");

        return ctx;
    } while (0);
    if (ctx) {
        websvr_monitor_close(ctx);
    }
    return NULL;
}

void websvr_monitor_close(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");

    websvr_monitor_stop(handle);

    websvr_monitor_ctx_t* ctx = (websvr_monitor_ctx_t*)handle;
    websvr_monitor_net_release(ctx);
    if (ctx->thread_handle) {
        easy_thread_close(ctx->thread_handle);
        ctx->thread_handle = NULL;
    }
    free(ctx);
}

int websvr_monitor_start(void* handle) {
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");

    websvr_monitor_ctx_t* ctx = (websvr_monitor_ctx_t*)handle;
    easy_thread_start(ctx->thread_handle);
    return 0;
}

void websvr_monitor_stop(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");

    websvr_monitor_ctx_t* ctx = (websvr_monitor_ctx_t*)handle;
    easy_thread_stop(ctx->thread_handle);
}

int websvr_monitor_set_event_callback(void* handle, websvr_monitor_event_callback_t callback, void* callback_param) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    CHECK_RET_RETURN(!callback, -1, "!callback");

    websvr_monitor_ctx_t* ctx = (websvr_monitor_ctx_t*)handle;
    ctx->cb = callback;
    ctx->cb_param = callback_param;
    return 0;
}
