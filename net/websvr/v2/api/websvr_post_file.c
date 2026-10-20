
#include <sys/types.h>
#include <sys/select.h>
#include <sys/wait.h>

#include <time.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

// #include "shttpd.h"
#include "fs/fs.h"
#include "debug.h"
#include "multipart_parser.h"
#include "websvr.h"

#define EMMC_PATH    "/data/emmc0/"

typedef struct post_file_param{
    char path[512];
    FILE *fp;
    int    cl;        /* Content-Length    */
    int    nread;        /* Number of bytes read    */
    multipart_parser* parser;
}post_file_param_t;

void post_file_index(websvr_arg_t* arg)
{
    char        value[20];
    const char     *request_method, *query_string, *request_uri;

    request_method = websvr_arg_get_env(arg, "REQUEST_METHOD");
    request_uri = websvr_arg_get_env(arg, "REQUEST_URI");
    query_string = websvr_arg_get_env(arg, "QUERY_STRING");

    /* Change the value of integer variable */
    value[0] = '\0';
    if (!strcmp(request_method, "POST")) {
        /* If not all data is POSTed, wait for the rest */
        if (arg->flags & WEBSVR_MORE_POST_DATA)
            return;
        (void) websvr_arg_get_var("name1", arg->buff, arg->buff_len,
            value, sizeof(value));
    } else if (query_string != NULL) {
        (void) websvr_arg_get_var("name1", query_string,
            strlen(query_string), value, sizeof(value));
    }
    if (value[0] != '\0') {

        if (!strcmp(request_method, "POST")) {
            websvr_arg_add_response(arg, "HTTP/1.1 303 See Other\r\n"
                "Location: %s\r\n\r\n", request_uri);
            websvr_arg_response_end(arg);
            return;
        }
    }

    websvr_arg_add_response(arg, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n"
        "<html>"
        "<head>"
            "<meta charset=\"UTF-8\">"
            "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
        "</head><body><h1>post file in %s </h1><ul>", EMMC_PATH);

    websvr_arg_add_response(arg, "<li>Upload file example. "
        "<form method=\"post\" enctype=\"multipart/form-data\" "
        "action=\"/post\"><input type=\"file\" name=\"file\">"
        "<input type=\"submit\"></form>");

    websvr_arg_add_response(arg, "%s", "</body></html>");
    websvr_arg_response_end(arg);
}

static int read_header_value(multipart_parser* p, const char *at, unsigned int length)
{
    post_file_param_t *ctx = (post_file_param_t*)multipart_parser_get_data(p);
    char filename[128] = {0};
    websvr_arg_get_header_var("filename", at, length, filename, sizeof(filename));
    if(strlen(filename) > 0){

        snprintf(ctx->path, sizeof(ctx->path),"%s%s", EMMC_PATH, filename);
        printf("path:%s\n", ctx->path);
    }

    return 0;
}

static int read_body_value(multipart_parser* p, const char *at, unsigned int length)
{
    post_file_param_t *ctx = (post_file_param_t*)multipart_parser_get_data(p);
    if(ctx->fp == NULL && strlen(ctx->path) > 0) {
        ctx->fp = fopen(ctx->path, "w+");
    }

    if(ctx->fp) {
        fwrite(at, 1, length, ctx->fp);
    }

    return 0;
}

static void free_data(post_file_param_t *ctx)
{
    if(ctx->parser){multipart_parser_free(ctx->parser);ctx->parser=NULL;}
    if(ctx->fp){fclose(ctx->fp);ctx->fp=NULL;}
    free(ctx);
}

void post_file_recv_data(websvr_arg_t* arg)
{
    const char    *s;
    post_file_param_t *ctx;
    /* If the connection was broken prematurely, cleanup */
    void* state = websvr_arg_get_state(arg);
    if (arg->flags & SHTTPD_CONNECTION_ERROR && state) {
        free_data(state);
    } else if ((s = websvr_arg_get_header(arg, "Content-Length")) == NULL) {
        websvr_arg_add_response(arg, "HTTP/1.0 411 Length Required\n\n");
        websvr_arg_response_end(arg);
    } else if (state == NULL) {
        /* New request. Allocate a state structure, and open a file */
        ctx = calloc(1, sizeof(post_file_param_t));
        websvr_arg_set_state(arg, ctx);
        ctx->cl = strtoul(s, NULL, 10);
        const char *content_type = websvr_arg_get_header(arg, "Content-Type");
        char boundary[512] = {0};
        boundary[0] = '-';
        boundary[1] = '-';
        websvr_arg_get_header_var("boundary", content_type, strlen(content_type), &boundary[2], sizeof(boundary) - 2);

        multipart_parser_settings callbacks;
        memset(&callbacks, 0, sizeof(multipart_parser_settings));

        callbacks.on_header_value = read_header_value;
        callbacks.on_part_data    = read_body_value;
        ctx->parser = multipart_parser_init(boundary, &callbacks);
        multipart_parser_set_data(ctx->parser, ctx);
        websvr_arg_add_response(arg, "HTTP/1.0 200 OK\n"
            "Content-Type: text/plain\n\n");
    } else {
        ctx = (post_file_param_t*)state;

        ctx->nread += arg->buff_len;
        multipart_parser_execute(ctx->parser, arg->buff, arg->buff_len);
        /* Tell SHTTPD we have processed all data */
        arg->buff_readed = arg->buff_len;

        /* Data stream finished? Close the file, and free the state */
        if (ctx->nread >= ctx->cl) {
            websvr_arg_add_response(arg, "post file success,path %s", ctx->path);
            free_data(ctx);
            websvr_arg_response_end(arg);
        }
    }
}