#ifndef _WEB_SRV_PAGE_H_
#define _WEB_SRV_PAGE_H_

#include <stdint.h>

typedef enum {
	web_page_type_html,
	web_page_type_css,
	web_page_type_js,
	web_page_type_count
} web_page_type_e;

typedef struct {
	char* url;
	web_page_type_e type;
	uint32_t content_size;
	const uint8_t* content;
} web_page_item_t;

#define BIN_ARR(name) static const uint8_t name##_arr[] = { name }
#define WEB_PAGE_ITEM(url, name) {url, web_page_type_html, sizeof(name##_arr), name##_arr}
#define WEB_PAGE_COUNT(arr) sizeof(arr) / sizeof(web_page_item_t)

extern web_page_item_t web_page_arr[];
extern uint32_t web_page_count;
#endif // _WEB_SRV_PAGE_H_