#include <stdio.h>
#include "page.h"
#include "shttpd.h"
#include "debug.h"
#include "websvr_api.h"

static web_page_item_t* find_page_item(const char* url) {
	if (!url) { return NULL; }
    int item_count = web_page_count;
	for(int i = 0; i < item_count; i++) {
		web_page_item_t* item = &web_page_arr[i];
		if (strcmp(item->url, url) == 0) { return item; }
	}
	return NULL;
}

static void show_page(struct shttpd_arg *arg) {
	const char* request_uri = shttpd_get_env(arg, "REQUEST_URI");
	dprt("request_uri:%s", request_uri);
	web_page_item_t* item = find_page_item(request_uri);
    if (item == NULL) {
        item = find_page_item("/index.html");
    }
	CHECK_RET_RETURN_NULL(item == NULL , "find_page_item:%s", request_uri);

	int	state = (int)arg->state;
	if (state == 0) {
		shttpd_printf(arg, "HTTP/1.1 200 OK\r\n");

		if (item->type == web_page_type_html) {
			shttpd_printf(arg, "Content-Type: text/html\r\n");
		} else if (item->type == web_page_type_css) {
			shttpd_printf(arg, "Content-Type: text/css\r\n");
		} else if (item->type == web_page_type_js) { 
			shttpd_printf(arg, "Content-Type: application/javascript\r\n");	
		}

		shttpd_printf(arg, "Content-Length: %d\r\n", item->content_size);
		shttpd_printf(arg, "Content-Type: text/html\r\n\r\n");
	} 
	while (arg->out.num_bytes < arg->out.len) {
		arg->out.buf[arg->out.num_bytes] = item->content[state];
		arg->out.num_bytes++;
		state++;
		if (state == item->content_size) {	/* Output 1Mb Kb of data */
			arg->flags |= SHTTPD_END_OF_OUTPUT;
			break;
		}
	}
	dprt("bytes:%d", state);
	arg->state = (void*) state;
}


int websvr_webpage_register() {
    int ret;
    int item_count = web_page_count;
	for(int i = 0; i < item_count; i++) {
		web_page_item_t* item = &web_page_arr[i];
		if (item->url == NULL) { continue; }

		if(strstr(item->url, ".js")) { item->type = web_page_type_js; }
		if(strstr(item->url, ".css")) { item->type = web_page_type_css; }
		if(strstr(item->url, ".html")) { item->type = web_page_type_html; }

        ret = websvr_api_register_uri(item->url, &show_page, NULL);
        CHECK_RET_RETURN(ret < 0, -1, "websvr_api_register_uri");
	}
    ret = websvr_api_register_uri("*", &show_page, NULL);
    CHECK_RET_RETURN(ret < 0, -1, "websvr_api_register_uri");
    websvr_api_show_register_uri_list();
    return 0;
}

void websvr_webpage_unregister() {

}