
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

#include "shttpd.h"
#include "func_map_env.h"

#include "multipart_parser.h"

#define EMMC_PATH    "/data/"

typedef struct post_file_param{
    char path[512];
    FILE *fp;
    int    cl;        /* Content-Length    */
    int    nread;        /* Number of bytes read    */
    multipart_parser* parser;
}post_file_param_t;


static void show_index(struct shttpd_arg *arg)
{
    int        *p = arg->user_data;    /* integer passed to us */
    char        value[20];
    const char     *request_method, *query_string, *request_uri;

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

        if (!strcmp(request_method, "POST")) {
            shttpd_printf(arg, "HTTP/1.1 303 See Other\r\n"
                "Location: %s\r\n\r\n", request_uri);
            arg->flags |= SHTTPD_END_OF_OUTPUT;
            return;
        }
    }

    shttpd_printf(arg, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n"
        "<html>"
        "<head>"
            "<meta charset=\"UTF-8\">"
            "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
        "</head><body><h1>post file in %s </h1><ul>", EMMC_PATH);

    shttpd_printf(arg, "<li>Upload file example. "
        "<form method=\"post\" enctype=\"multipart/form-data\" "
        "action=\"/post\"><input type=\"file\" name=\"file\">"
        "<input type=\"submit\"></form>");

    shttpd_printf(arg, "%s", "</body></html>");
    arg->flags |= SHTTPD_END_OF_OUTPUT;
}

static int read_header_value(multipart_parser* p, const char *at, unsigned int length)
{
    post_file_param_t *ctx = (post_file_param_t*)multipart_parser_get_data(p);
    char filename[128] = {0};
    shttpd_get_header_var("filename", at, length, filename, sizeof(filename));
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

static void show_post(struct shttpd_arg *arg)
{
    const char    *s;
    post_file_param_t *ctx;
    /* If the connection was broken prematurely, cleanup */
    if (arg->flags & SHTTPD_CONNECTION_ERROR && arg->state) {
        ctx = arg->state;
        free_data(ctx);
    } else if ((s = shttpd_get_header(arg, "Content-Length")) == NULL) {
        shttpd_printf(arg, "HTTP/1.0 411 Length Required\n\n");
        arg->flags |= SHTTPD_END_OF_OUTPUT;
    } else if (arg->state == NULL) {
        /* New request. Allocate a state structure, and open a file */
        arg->state = ctx = calloc(1, sizeof(post_file_param_t));
        ctx->cl = strtoul(s, NULL, 10);
        const char *content_type = shttpd_get_header(arg, "Content-Type");
        char boundary[512] = {0};
        boundary[0] = '-';
        boundary[1] = '-';
        shttpd_get_header_var("boundary", content_type, strlen(content_type), &boundary[2], sizeof(boundary) - 2);

        multipart_parser_settings callbacks;
        memset(&callbacks, 0, sizeof(multipart_parser_settings));

        callbacks.on_header_value = read_header_value;
        callbacks.on_part_data    = read_body_value;
        ctx->parser = multipart_parser_init(boundary, &callbacks);
        multipart_parser_set_data(ctx->parser, ctx);
        shttpd_printf(arg, "HTTP/1.0 200 OK\n"
            "Content-Type: text/plain\n\n");
    } else {
        ctx = arg->state;

        /*
         * Write the POST data to a file. We do not do any URL
         * decoding here. File will contain form-urlencoded stuff.
         */

        ctx->nread += arg->in.len;
        multipart_parser_execute(ctx->parser, arg->in.buf, arg->in.len);
        /* Tell SHTTPD we have processed all data */
        arg->in.num_bytes = arg->in.len;

        /* Data stream finished? Close the file, and free the state */
        if (ctx->nread >= ctx->cl) {
            shttpd_printf(arg, "post file success,path %s", ctx->path);
            free_data(ctx);
            arg->flags |= SHTTPD_END_OF_OUTPUT;
        }
    }
}

int test_post_file_in_emmc(int argc, char *argv[])
{
    struct shttpd_ctx    *ctx;
    
    /* Get rid of warnings */
    argc = argc;
    argv = argv;

    /*
     * Initialize SHTTPD context.
     * Attach folder c:\ to the URL /my_c  (for windows), and
     * /etc/ to URL /my_etc (for UNIX). These are Apache-like aliases.
     * Set WWW root to current directory.
     * Start listening on ports 8080 and 8081
     */
    ctx = shttpd_open(argc, argv);
    // shttpd_opt_modify(ctx, "ssl_cert", "shttpd.pem");
    shttpd_opt_modify(ctx, "ports", "80");

    /* Register an index page under two URIs */
    shttpd_register_uri(ctx, "/", &show_index, NULL);

    /* Register URI for file upload */
    shttpd_register_uri(ctx, "/post", &show_post, NULL);

    /* Serve connections infinitely until someone kills us */
    while (func_map_env_is_running()) {
        shttpd_poll(ctx, 1000);
    }

    /* Probably unreached, because we will be killed by a signal */

    shttpd_error_release(ctx);

    shttpd_close(ctx);

    return (EXIT_SUCCESS);
}
