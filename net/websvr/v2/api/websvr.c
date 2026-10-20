#include <stdio.h>
#include <stdlib.h>

#include "debug.h"
#include "defs.h"
#include "easy_thread.h"
#include "shttpd.h"
#include "time_utils.h"
#include "websvr.h"
#include "log.h"
#include "websvr_post_file.h"
#include "linked_list.h"

typedef struct {
    char uri[128];
    websvr_callback_t func;
    void* user_data;
} websvr_cb_info_t;

typedef struct {
    easy_thread_ctx_t* thread_handle;
    struct shttpd_ctx* shttpd_handle;
    void* reg_urls_list;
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

static void websvr_callback(struct shttpd_arg *arg) {
    websvr_cb_info_t* cb_info = arg->user_data;
    websvr_arg_t websvr_arg = {0};
    websvr_arg.priv = arg;
    websvr_arg.user_data = cb_info->user_data;
    websvr_arg.buff = arg->in.buf;
    websvr_arg.buff_len = arg->in.len;
    if(arg->flags & SHTTPD_CONNECTION_ERROR) {websvr_arg.flags |= WEBSVR_CONNECTION_ERROR;}
    if(arg->flags & SHTTPD_MORE_POST_DATA) {websvr_arg.flags |= WEBSVR_MORE_POST_DATA;}

    cb_info->func(&websvr_arg);
    arg->in.num_bytes = websvr_arg.buff_readed;
}

static int websvr_list_iter_cb(void *item, void *buffer, int len, void *user_data){
    if (!buffer) { return 0; }
    if (!user_data) { return 0; }
    websvr_cb_info_t* cb_info = (websvr_cb_info_t*)buffer;
    websvr_ctx_t* ctx = user_data;

    shttpd_register_uri(ctx->shttpd_handle, cb_info->uri, websvr_callback, cb_info);
    return 0;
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

        ctx->reg_urls_list = linked_list_open("reg_urls_list");
        CHECK_RET_BREAK(!ctx->reg_urls_list, "reg_urls_list");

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
    if (ctx->reg_urls_list) { linked_list_close(ctx->reg_urls_list); ctx->reg_urls_list = NULL; }

    free(ctx);
}

int websvr_start(void* handle) {
    CHECK_RET_RETURN(!handle, -1, "!handle");

    websvr_ctx_t* ctx = (websvr_ctx_t*)handle;
    do {
        ctx->shttpd_handle = shttpd_open(0, NULL);
        CHECK_RET_BREAK(!ctx->shttpd_handle, "Cannot initialize SHTTPD context");
        dprt("shttpd %s started on port(s) %s, serving %s", VERSION, ctx->shttpd_handle->options[OPT_PORTS], ctx->shttpd_handle->options[OPT_ROOT]);

        if(linked_list_count(ctx->reg_urls_list) > 0){ linked_list_foreach(ctx->reg_urls_list, websvr_list_iter_cb, ctx); }
        easy_thread_start(ctx->thread_handle);
        return 0;
    } while (0);
    return -1;
}

void websvr_stop(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");

    websvr_ctx_t* ctx = (websvr_ctx_t*)handle;
    if (ctx->thread_handle) { easy_thread_stop(ctx->thread_handle); }
    if (ctx->shttpd_handle) { shttpd_close(ctx->shttpd_handle); ctx->shttpd_handle = NULL; }
}

int websvr_register_uri(void* handle, const char *uri, shttpd_callback_t callback, void *user_data) {
    CHECK_RET_RETURN(!handle, -1,"handle == NULL\n");
    CHECK_RET_RETURN(!uri, -1, "!uri");
    CHECK_RET_RETURN(!callback, -1, "!callback");

    websvr_ctx_t* ctx = (websvr_ctx_t*)handle;
    CHECK_RET_RETURN(!ctx->shttpd_handle, -1, "!ctx->shttpd_handle");

    shttpd_register_uri(ctx->shttpd_handle, uri, callback, user_data);
    return 0;
}

void websvr_show_register_uri_list(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL");
    websvr_ctx_t* ctx = (websvr_ctx_t*)handle;
    shttpd_show_register_uri_list(ctx->shttpd_handle);
}

int websvr_set_opt(void* handle, const char *opt, char *val) {
    CHECK_RET_RETURN(!handle, -1,"handle == NULL\n");
    CHECK_RET_RETURN(!opt, -1, "!opt");

    websvr_ctx_t* ctx = (websvr_ctx_t*)handle;
    return shttpd_opt_modify(ctx->shttpd_handle, opt, val);
}

//websvr callback
void* websvr_arg_get_state(websvr_arg_t* arg) {
    CHECK_RET_RETURN(!arg, NULL, "!arg");
    struct shttpd_arg *shttpd = (struct shttpd_arg *)(arg->priv);
    return shttpd->state;
}

void websvr_arg_set_state(websvr_arg_t* arg, void* state) {
    CHECK_RET_RETURN_NULL(!arg, "!arg");
    struct shttpd_arg *shttpd = (struct shttpd_arg *)(arg->priv);

    shttpd->state = state;
    return ;
}

const char* websvr_arg_get_env(websvr_arg_t* arg, const char* name){
    CHECK_RET_RETURN(!arg, NULL, "!arg");
    CHECK_RET_RETURN(!name, NULL, "!name");
    struct shttpd_arg *shttpd = (struct shttpd_arg *)(arg->priv);
    return shttpd_get_env(shttpd, name);
}

int websvr_arg_get_var(const char *var, const char *buf, int buf_len, char *value, int value_len){
    CHECK_RET_RETURN(!var, -1, "!var");
    CHECK_RET_RETURN(!buf, -1, "!buf");
    CHECK_RET_RETURN(buf_len <= 0, -1, "buf_len <= 0");

    return shttpd_get_var(var, buf, buf_len, value, value_len);
}

const char *websvr_arg_get_header(websvr_arg_t *arg, const char *header_name){
    CHECK_RET_RETURN(!arg, NULL, "!arg");
    CHECK_RET_RETURN(!header_name, NULL, "!header_name");
    struct shttpd_arg *shttpd = (struct shttpd_arg *)(arg->priv);
    return shttpd_get_header(shttpd, header_name);
}

int websvr_arg_get_header_var(const char *var, const char *buf, int buf_len, char *value, int value_len){
    CHECK_RET_RETURN(!var, -1, "!var");
    CHECK_RET_RETURN(!buf, -1, "!buf");
    CHECK_RET_RETURN(buf_len <= 0, -1, "buf_len <= 0");

    return shttpd_get_header_var(var, buf, buf_len, value, value_len);
}

int websvr_arg_add_response(websvr_arg_t* arg, const char *fmt, ...){
    CHECK_RET_RETURN(!arg, -1, "!arg");
    va_list	ap;

    va_start(ap, fmt);
    struct shttpd_arg *shttpd = (struct shttpd_arg *)(arg->priv);
    int len = shttpd_vprintf(shttpd, fmt, ap);
    va_end(ap);

    return len;
}

int websvr_arg_response_end(websvr_arg_t* arg) {
    CHECK_RET_RETURN(!arg, -1, "!arg");

    struct shttpd_arg *shttpd = (struct shttpd_arg *)(arg->priv);
    shttpd->flags |= SHTTPD_END_OF_OUTPUT;

    return 0;
}

int websvr_register_uri2(void* handle, const char *uri, websvr_callback_t callback, void *user_data) {
    CHECK_RET_RETURN(!handle, -1,"handle == NULL\n");
    CHECK_RET_RETURN(!uri, -1, "!uri");
    CHECK_RET_RETURN(!callback, -1, "!callback");

    websvr_ctx_t* ctx = (websvr_ctx_t*)handle;

    websvr_cb_info_t cb_info = {0};
    cb_info.func = callback;
    cb_info.user_data = user_data;
    strncpy(cb_info.uri, uri, sizeof(cb_info.uri) - 1);

    linked_list_add(ctx->reg_urls_list, &cb_info, sizeof(websvr_cb_info_t));
    return 0;
}