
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

#define ALIAS_URI "/my_etc"
#define ALIAS_DIR "/etc/"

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

    shttpd_printf(arg, "%s",
        "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n"
        "<html><body><h1>Welcome to embedded example of SHTTPD");
    shttpd_printf(arg, " v. %s </h1><ul>", shttpd_version());

    shttpd_printf(arg, "<li>Upload file example. "
        "<form method=\"post\" enctype=\"multipart/form-data\" "
        "action=\"/post\"><input type=\"file\" name=\"file\">"
        "<input type=\"submit\"></form>");

    shttpd_printf(arg, "%s", "</body></html>");
    arg->flags |= SHTTPD_END_OF_OUTPUT;
}

static int read_header_name(multipart_parser* p, const char *at, unsigned int length)
{
    printf("read_header_name: \n");
    printf("%.*s: \n", length, at);
     return 0;
}

static int read_header_value(multipart_parser* p, const char *at, unsigned int length)
{
    printf("read_header_value: \n");
    printf("%.*s\n", length, at);
    return 0;
}

static int read_body_value(multipart_parser* p, const char *at, unsigned int length)
{
    int* body_len = (int*)multipart_parser_get_data(p);
    if(body_len){*body_len = *body_len + length;}
    return 0;
}

static void show_post(struct shttpd_arg *arg)
{
    const char    *s;
    struct state {
        size_t    cl;        /* Content-Length    */
        size_t    nread;        /* Number of bytes read    */
        int body_len;
        multipart_parser* parser;
    } *state;

    /* If the connection was broken prematurely, cleanup */
    if (arg->flags & SHTTPD_CONNECTION_ERROR && arg->state) {
        state = arg->state;
        if(state->parser){multipart_parser_free(state->parser);}
        free(arg->state);
    } else if ((s = shttpd_get_header(arg, "Content-Length")) == NULL) {
        shttpd_printf(arg, "HTTP/1.0 411 Length Required\n\n");
        arg->flags |= SHTTPD_END_OF_OUTPUT;
    } else if (arg->state == NULL) {
        /* New request. Allocate a state structure, and open a file */
        arg->state = state = calloc(1, sizeof(*state));
        state->cl = strtoul(s, NULL, 10);
        const char *content_type = shttpd_get_header(arg, "Content-Type");
        char boundary[512] = {0};
        boundary[0] = '-';
        boundary[1] = '-';
        shttpd_get_header_var("boundary", content_type, strlen(content_type), &boundary[2], sizeof(boundary) - 2);

        multipart_parser_settings callbacks;
        memset(&callbacks, 0, sizeof(multipart_parser_settings));

        callbacks.on_header_field = read_header_name;
        callbacks.on_header_value = read_header_value;
        callbacks.on_part_data    = read_body_value;
        state->parser = multipart_parser_init(boundary, &callbacks);
        multipart_parser_set_data(state->parser, &state->body_len);
        shttpd_printf(arg, "HTTP/1.0 200 OK\n"
            "Content-Type: text/plain\n\n");
    } else {
        state = arg->state;

        /*
         * Write the POST data to a file. We do not do any URL
         * decoding here. File will contain form-urlencoded stuff.
         */

        state->nread += arg->in.len;
        multipart_parser_execute(state->parser, arg->in.buf, arg->in.len);
        /* Tell SHTTPD we have processed all data */
        arg->in.num_bytes = arg->in.len;

        /* Data stream finished? Close the file, and free the state */
        if (state->nread >= state->cl) {
            shttpd_printf(arg, "recv len %d, body len %d", state->nread, state->body_len);
            multipart_parser_free(state->parser);
            free(state);
            arg->flags |= SHTTPD_END_OF_OUTPUT;
        }
    }
}

int test_post_file_html_form(int argc, char *argv[])
{
    int            data = 1234567;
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
    shttpd_opt_modify(ctx, "aliases", ALIAS_URI "=" ALIAS_DIR);
    shttpd_opt_modify(ctx, "ports", "80");

    /* Register an index page under two URIs */
    shttpd_register_uri(ctx, "/", &show_index, (void *) &data);

    /* Register URI for file upload */
    shttpd_register_uri(ctx, "/post", &show_post, (void *) &data);

    /* Serve connections infinitely until someone kills us */
    while (func_map_env_is_running()) {
        shttpd_poll(ctx, 1000);
    }

    /* Probably unreached, because we will be killed by a signal */

    shttpd_error_release(ctx);

    shttpd_close(ctx);

    return (EXIT_SUCCESS);
}
