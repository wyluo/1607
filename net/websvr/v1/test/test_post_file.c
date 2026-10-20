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
#include "defs.h"

const char *signle_post_html_page = 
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

static void show_signle_post_html(struct shttpd_arg *arg)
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

    shttpd_printf(arg, signle_post_html_page, "/signle_post_post");

    arg->flags |= SHTTPD_END_OF_OUTPUT;
}

static void post_signle(struct shttpd_arg *arg)
{
    const char *s;
    struct state {
        size_t cl;  /* Content-Length */
        size_t nread;  /* Number of bytes read */
        size_t body_len;
    } *state;

    /* If the connection was broken prematurely, cleanup */
    if (arg->flags & SHTTPD_CONNECTION_ERROR && arg->state) {
        free(arg->state);
    } else if ((s = shttpd_get_header(arg, "Content-Length")) == NULL) {
        shttpd_printf(arg, "HTTP/1.0 411 Length Required\n\n");
        arg->flags |= SHTTPD_END_OF_OUTPUT;
    } else if (arg->state == NULL) {
        /* New request. Allocate a state structure, and open a file */
        arg->state = state = calloc(1, sizeof(*state));
        state->cl = strtoul(s, NULL, 10);
        state->body_len = 0;
        // state->fp = fopen(path, "wb+");
        shttpd_printf(arg, "HTTP/1.0 200 OK\n"
            "Content-Type: text/plain\n\n");
    } else {
        state = arg->state;

        /* Tell SHTTPD we have processed all data */
        arg->in.num_bytes = arg->in.len;
        state->nread += arg->in.len;
        state->body_len += arg->in.len;

        /* Data stream finished? Close the file, and free the state */
        if (state->nread >= state->cl) {
            printf("recv length: %u bytes\n",state->nread);
            shttpd_printf(arg, "Written %d bytes, body len %d",
                state->nread, state->body_len);
            free(state);
            arg->flags |= SHTTPD_END_OF_OUTPUT;
        }
    }
}

int test_post_file(int argc, char *argv[])
{
    struct shttpd_ctx *ctx;

    argc = argc;
    argv = argv;
    ctx = shttpd_init(argc, argv);
    shttpd_set_option(ctx, "ports", "80");

    //signle post
    shttpd_register_uri(ctx, "/signle_post_html", &show_signle_post_html, NULL);
    shttpd_register_uri(ctx, "/signle_post_post", &post_signle, NULL);

    while (1) {
        shttpd_poll(ctx, 1000);
    }

    shttpd_error_release(ctx);

    shttpd_fini(ctx);

    return (EXIT_SUCCESS);
}