#ifndef _API_MAP_H_
#define _API_MAP_H_

#include <stdint.h>

typedef int (*api_post_data_t)(void* userdata, uint8_t* outbuf, int outbufsize, int* usedlen);
typedef int (*api_response_parse_t)(void* handle, void* info);
typedef void (*api_get_defalut_userdata_t)(void* content);
typedef int (*api_get_url_t)(char* url, int size);
typedef int (*api_is_post_t)(void);
typedef int (*api_get_headers_t)(void** headers);
typedef int (*api_get_mime_t)(void* userdata, void** mime);

typedef struct {
    char name[32];
    api_post_data_t api_post_data;
    api_response_parse_t api_response_parse;
    api_get_defalut_userdata_t api_get_defalut_userdata;
    api_get_url_t api_get_url;
    api_is_post_t api_is_post;
    api_get_headers_t api_get_headers;
    api_get_mime_t api_get_mime;
} api_op_t;

api_op_t* api_get_op(char* req, int req_len);

#endif  //_API_MAP_H_