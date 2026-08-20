#ifndef _HTTP_H_
#define _HTTP_H_

#include <stdint.h>

#include "curl/curl.h"
#include "stddef.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

typedef struct {
    char url[1024];              // URL
    int is_post;                 // 是否为post请求
    int postdata_len;            // 发送数据长度
    char *postdata;              // 发送数据
    struct curl_slist *headers;  // 请求头
    curl_mime *mime;             // 要发送的 MIME 结构
    int enable_proxy;            // 是否使用代理
    char proxy_addr[32];         // 代理地址
    int porxy_port;              // 代理端口
} http_request_t;

typedef void (*http_ondata_t)(void *data, int len, void *user_param);

long http_request(http_request_t *request, uint8_t **out, int *size, int *ptr_is_running);
long http_request_cb(http_request_t *request, http_ondata_t cb, void *cb_param, int *ptr_is_running);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif  // _HTTP_H_