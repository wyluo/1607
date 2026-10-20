#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debug.h"
#include "net_utils.h"
#include "net_utils_ap.h"
#include "nm_mutex.h"
#include "time_utils.h"
#include "websvr.h"
#include "websvr_api.h"

typedef struct {
    void* websvr_handle;
} websvr_ctx_t;

static websvr_ctx_t* g_ctx = NULL;
static void* g_mutex = NULL;

static int websvr_run(websvr_ctx_t* ctx) {
    CHECK_RET_RETURN(!ctx, -1, "!ctx");
    if (ctx->websvr_handle) {
        dprt("websvr is running");
        return 0;
    }

    if (net_utils_is_connected() == 0 && net_utils_ap_is_on() == 0) {
        dprt("net not connected!");
        return 0;
    }

    do {
        int ret = -1;
        ctx->websvr_handle = websvr_open();
        CHECK_RET_BREAK(!ctx->websvr_handle, "websvr_open error");
        ret = websvr_start(ctx->websvr_handle);
        CHECK_RET_BREAK(ret != 0, "websvr_start error");
        return 0;
    } while (0);
    return -1;
}

static void websvr_release(websvr_ctx_t* ctx) {
    if (ctx->websvr_handle) {
        websvr_stop(ctx->websvr_handle);
        websvr_close(ctx->websvr_handle);
        ctx->websvr_handle = NULL;
    }
}

void websvr_api_release() {
    if (!g_ctx) {
        return;
    }

    MUTEX_LOCk(g_mutex);
    websvr_release(g_ctx);

    free(g_ctx);
    g_ctx = NULL;
    MUTEX_UNLOCk(g_mutex);
    MUTEX_DESTROY(g_mutex);
    g_mutex = NULL;
}

int websvr_api_run() {
    if (g_ctx) {
        dprt("websvr is running");
        return 0;
    }

    int err = -1;
    MUTEX_LOCk(g_mutex);
    do {
        int ret = -1;
        g_ctx = (websvr_ctx_t*)malloc(sizeof(websvr_ctx_t));
        CHECK_RET_BREAK(!g_ctx, "malloc fail");
        memset(g_ctx, 0, sizeof(websvr_ctx_t));

        ret = websvr_run(g_ctx);
        CHECK_RET_BREAK(ret != 0, "websvr_run error");
        err = 0;
    } while (0);
    MUTEX_UNLOCk(g_mutex);
    if (err) {
        websvr_api_release();
    }
    return err;
}

int websvr_api_set(char* type, void* arg1, void* arg2) {
    CHECK_RET_RETURN(!type, -1, "!type");

    int err = -1;
    MUTEX_LOCk(g_mutex);
    do {
        if (strcmp(type, "wifi_ssid_pwd") == 0) {
            // CHECK_RET_BREAK(!arg1, "!arg1");
            // CHECK_RET_BREAK(!arg2, "!arg2");
            // char* ssid = (char*)arg1;
            // char* pwd = (char*)arg2;
            // websvr_flash_set_wifi_ssid_pwd(ssid, strlen(ssid), pwd, strlen(pwd));
        } else {
            break;
        }
        err = 0;
    } while (0);
    MUTEX_UNLOCk(g_mutex);
    return err;
}

int websvr_api_is_running() {
    int flag = 0; 
    MUTEX_LOCk(g_mutex);
    if(g_ctx) { flag = 1; }
    MUTEX_UNLOCk(g_mutex);
    return flag;
}
int websvr_api_register_uri(const char *uri, shttpd_callback_t callback, void *user_data) {
    CHECK_RET_RETURN(!g_ctx, -1, "!g_ctx");
    CHECK_RET_RETURN(!g_ctx->websvr_handle, -1, "!g_ctx->websvr_handle");
    CHECK_RET_RETURN(!uri, -1, "!uri");
    CHECK_RET_RETURN(!callback, -1, "!callback");

    MUTEX_LOCk(g_mutex);
    int ret =  websvr_register_uri(g_ctx->websvr_handle, uri, callback, user_data);
    MUTEX_UNLOCk(g_mutex);

    return ret;
}