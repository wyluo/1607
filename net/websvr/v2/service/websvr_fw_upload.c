#include <stdio.h>
#include <stdlib.h>

#include "debug.h"
#include "defs.h"
#include "shttpd.h"
#include "time_utils.h"
#include "websvr_api.h"
#include "websvr_fw_upload.h"
#include "multipart_parser.h"

typedef struct {
    uint32_t id;
    uint32_t content_length;
    uint32_t read_pos;
    multipart_parser *parser;
    char *buf_start;
    uint32_t boby_len;
    uint32_t end_boundary_len;
} session_t;

typedef struct {
    session_t *session;
    fw_upload_event_callback_t cb;
    void* param; 
} fw_upload_ctx_t;

static int user_callback(fw_upload_ctx_t *ctx, fw_upload_event_type_e type, void* arg1, void* arg2, void* arg3) {
    CHECK_RET_RETURN(!ctx, -1, "!ctx");
    if(ctx->cb) {return ctx->cb(ctx->param, type, arg1, arg2, arg3);}

    return 0;
}

static int user_error_callback(fw_upload_ctx_t *ctx, void *error_info) {
    return user_callback(ctx, fw_upload_event_type_error, error_info, NULL, NULL);
}

static int user_data_len_callback(fw_upload_ctx_t *ctx, void *all_data_len) {
    return user_callback(ctx, fw_upload_event_type_data_length, all_data_len, NULL, NULL);
}

static int user_data_callback(fw_upload_ctx_t *ctx, void *data, void *data_len) {
    return user_callback(ctx, fw_upload_event_type_data, data, data_len, NULL);
}

static int user_eof_callback(fw_upload_ctx_t *ctx) {
    return user_callback(ctx, fw_upload_event_type_eof, NULL, NULL, NULL);
}

static int check_is_error(unsigned int flags, fw_upload_ctx_t *ctx) {
    if(flags & SHTTPD_CONNECTION_ERROR && ctx->session){
        user_error_callback(ctx, "connection error");
        if(ctx->session->parser) {multipart_parser_free(ctx->session->parser);ctx->session->parser = NULL;}
        free(ctx->session);
        ctx->session = NULL;
        return -1;
    }

    return 0;
}

static const char* get_content_length(struct shttpd_arg *arg, fw_upload_ctx_t *ctx) {
    const char *length = shttpd_get_header(arg, "Content-Length");
    if(!length) {
        user_error_callback(ctx, "http header error");
        shttpd_printf(arg, "HTTP/1.0 411 Length Required\n\n");
        arg->flags |= SHTTPD_END_OF_OUTPUT;
        return NULL;
    }

    return length;
}

static int read_body_value(multipart_parser* p, const char *at, unsigned int length)
{
    fw_upload_ctx_t *ctx = (fw_upload_ctx_t*)multipart_parser_get_data(p);
    if(ctx->session->boby_len == 0){
        printf("start boundary len %d\n",(int)(at - ctx->session->buf_start));
        printf("end boundary len %d\n",ctx->session->end_boundary_len);
        ctx->session->boby_len = ctx->session->content_length - (int)(at - ctx->session->buf_start) - ctx->session->end_boundary_len;
        uint32_t boby_len = ctx->session->boby_len;
        user_data_len_callback(ctx, (void *)&boby_len);
    }
    user_data_callback(ctx, (void *)at, (void *)(&length));
    return 0;
}

static void fw_upload(struct shttpd_arg *arg)
{
    const char *content_length;

    fw_upload_ctx_t *ctx = (fw_upload_ctx_t *)arg->user_data;
    do{
        int ret = check_is_error(arg->flags, ctx);
        CHECK_RET_BREAK(ret < 0, "check_arg_flag fails");

        content_length = get_content_length(arg, ctx);
        CHECK_RET_BREAK(!content_length, "check_arg_http_header fails");

        if(ctx->session == NULL) {
            ctx->session = calloc(1, sizeof(session_t));
            CHECK_RET_BREAK(!ctx->session, "calloc fails");
            ctx->session->content_length = strtoul(content_length, NULL, 10);
            const char *content_type = shttpd_get_header(arg, "Content-Type");
            char boundary[512] = {0};
            boundary[0] = '-';
            boundary[1] = '-';
            shttpd_get_header_var("boundary", content_type, strlen(content_type), &boundary[2], sizeof(boundary) - 2);

            multipart_parser_settings callbacks;
            memset(&callbacks, 0, sizeof(multipart_parser_settings));
            callbacks.on_part_data    = read_body_value;
            ctx->session->parser = multipart_parser_init(boundary, &callbacks);
            ctx->session->end_boundary_len = strlen(boundary) + strlen("\r\n--\r\n") ;
            CHECK_RET_BREAK(!ctx->session->parser, "multipart_parser_init fails");
            multipart_parser_set_data(ctx->session->parser, arg->user_data);

            shttpd_printf(arg, "HTTP/1.0 200 OK\nContent-Type: text/plain\n\n");
        } else {

            if(arg->in.len > 0){
                if(ctx->session->boby_len == 0){ctx->session->buf_start = arg->in.buf;}
                multipart_parser_execute(ctx->session->parser, arg->in.buf, arg->in.len);
            }
            ctx->session->read_pos += arg->in.len;

            arg->in.num_bytes = arg->in.len;

            if (ctx->session->read_pos >= ctx->session->content_length) {
                shttpd_printf(arg, "Written %d bytes", ctx->session->read_pos);
                if(ctx->session->parser) {multipart_parser_free(ctx->session->parser);ctx->session->parser = NULL;}
                free(ctx->session);
                ctx->session = NULL;
                arg->flags |= SHTTPD_END_OF_OUTPUT;
                user_eof_callback(ctx);
            }
        }
    }while(0);

    return ;
}

static void show_post_html(struct shttpd_arg *arg)
{
    int        *p = arg->user_data;    /* integer passed to us */
    char        value[20];
    const char  *request_method, *query_string, *request_uri;

    request_method = shttpd_get_env(arg, "REQUEST_METHOD");
    request_uri = shttpd_get_env(arg, "REQUEST_URI");
    query_string = shttpd_get_env(arg, "QUERY_STRING");

    /* Change the value of integer variable */
    value[0] = '\0';
    if (!strcmp(request_method, "POST")) {
        /* If not all data is POSTed, wait for the rest */
        if (arg->flags & SHTTPD_MORE_POST_DATA)
            return;
        (void) shttpd_get_var("name1", arg->in.buf, arg->in.len,
            value, sizeof(value));
    } else if (query_string != NULL) {
        (void) shttpd_get_var("name1", query_string,
            strlen(query_string), value, sizeof(value));
    }
    if (value[0] != '\0') {
        *p = atoi(value);

        /*
         * Suggested by Luke Dunstan. When POST is used,
         * send 303 code to force the browser to re-request the
         * page using GET method. This prevents the possibility of
         * the user accidentally resubmitting the form when using
         * Refresh or Back commands in the browser.
         */
        if (!strcmp(request_method, "POST")) {
            shttpd_printf(arg, "HTTP/1.1 303 See Other\r\n"
                "Location: %s\r\n\r\n", request_uri);
            arg->flags |= SHTTPD_END_OF_OUTPUT;
            return;
        }
    }

    shttpd_printf(arg, "%s",
        "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n");

    shttpd_printf(arg, "<li>Upload file example. "
        "<form method=\"post\" enctype=\"multipart/form-data\" "
        "action=\"/fw_upload\"><input type=\"file\" name=\"file\">"
        "<input type=\"submit\"></form>");

    shttpd_printf(arg, "%s", "</body></html>");

    arg->flags |= SHTTPD_END_OF_OUTPUT;
}

void *websvr_register_fw_upload(fw_upload_event_callback_t cb, void* param) {
    CHECK_RET_RETURN(!websvr_api_is_running(), NULL, "!websvr_api_is_running()");
    CHECK_RET_RETURN(!websvr_api_is_running(), NULL, "!websvr_api_is_running()");
    fw_upload_ctx_t* ctx = NULL;
    do {
        ctx = (fw_upload_ctx_t *)malloc(sizeof(fw_upload_ctx_t));
        CHECK_RET_BREAK(!ctx, "malloc");
        memset(ctx, 0, sizeof(fw_upload_ctx_t));
        ctx->cb = cb;
        ctx->param = param;

        int ret = websvr_api_register_uri("/fw_upload", &fw_upload, ctx);
        CHECK_RET_BREAK(ret < 0, "websvr_api_register_uri fail");

        ret = websvr_api_register_uri("/post_html", &show_post_html, ctx);
        CHECK_RET_BREAK(ret < 0, "websvr_api_register_uri fail");

        return ctx;
    } while(0);
    websvr_unregister_fw_upload(ctx);

    return NULL;
}

int websvr_unregister_fw_upload(void *handle) {
    CHECK_RET_RETURN(!handle, -1, "!handle");

    //need unregister uri

    free(handle);

    return 0;
}