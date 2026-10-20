#include <stdio.h>
#include <stdlib.h>

#include "debug.h"
#include "defs.h"
#include "shttpd.h"
#include "time_utils.h"
#include "websvr_api.h"
#include "websvr_fw_upload.h"

const char *post_file_html_page = 
"<!DOCTYPE html>\n"
"<html lang=\"en\">\n"
"  <head>\n"
"    <title>example</title>\n"
"    <meta charset=\"utf-8\" />\n"
"    <meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n"
"    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\" />\n"
"    <style>\n"
"      #container { margin-right: auto; margin-left: auto; max-width: 480px; }\n"
"      #info { background: #e0f0f0; border-radius: .5em; padding: 2em;  }\n"
"      #wrapper { margin-top: 1em; }\n"
"    </style>\n"
"  </head>\n"
"  <body>\n"
"    <div id=\"container\">\n"
"      <div id=\"wrapper\">\n"
"        <input type=\"file\" id=\"el1\" style=\"display: none\"/>\n"
"        <button id=\"el2\">choose file...</button>\n"
"        <span>Selected file:</span> <span id=\"el4\"></span> <br/>\n"
"        <button id=\"el5\" style=\"margin: 0.5em 0;\" disabled>upload file</button>\n"
"        <div id=\"el3\" style=\"margin-top: 1em;\"></div>\n"
"      </div>\n"
"    </div>\n"
"  </body>\n"
"  <script>\n"
"    var f; // selected file\n"
"\n"
"    // When user clicks on a button, trigger file selection dialog\n"
"    document.getElementById('el2').onclick = function(ev) {\n"
"      document.getElementById('el1').click();\n"
"    };\n"
"\n"
"    document.getElementById('el5').onclick = function(ev) {\n"
"      var r = new FileReader();\n"
"      r.readAsArrayBuffer(f);\n"
"      r.onload = function() {\n"
"        ev.target.value = '';\n"
"        document.getElementById('el3').innerText = 'Uploading...';\n"
"        fetch(`%s`, {\n"
"          method: 'POST',\n"
"          body: r.result,\n"
"        }).then(function(res) {\n"
"          document.getElementById('el3').innerText = 'Uploaded ' + r.result.byteLength + ' bytes';\n"
"        });\n"
"      };\n"
"    };\n"
"\n"
"    // If user selected a file, read it into memory and trigger sendFileData()\n"
"    document.getElementById('el1').onchange = function(ev) {\n"
"      f = ev.target.files[0];\n"
"      if (!f) return;\n"
"      document.getElementById('el4').innerText = f.name;\n"
"      document.getElementById('el5').removeAttribute('disabled');\n"
"    };\n"
"\n"
"  </script>\n"
"</html>";

typedef struct {
    uint32_t id;
    uint32_t content_length;
    uint32_t read_pos;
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
            user_data_len_callback(ctx, (void *)&ctx->session->content_length);
            shttpd_printf(arg, "HTTP/1.0 200 OK\nContent-Type: text/plain\n\n");
        } else {
            user_data_callback(ctx, (void *)arg->in.buf, (void *)(&arg->in.len));
            ctx->session->read_pos += arg->in.len;

            arg->in.num_bytes = arg->in.len;

            if (ctx->session->read_pos >= ctx->session->content_length) {
                shttpd_printf(arg, "Written %d bytes", ctx->session->read_pos);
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

    shttpd_printf(arg, post_file_html_page, "/fw_upload");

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