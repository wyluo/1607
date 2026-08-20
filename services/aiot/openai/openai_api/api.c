#include "openai_api/api.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "api_map.h"
#include "cJSON.h"
#include "cJSON_tool.h"
#include "cost_time.h"
#include "curl/curl.h"
#include "http.h"
#include "openai_debug.h"
#include "threading_alt.h"

static int used_proxy = 0;
static char proxy_ip[32];
static int porxy_port;

// 设置代理
void api_set_proxy(char* ip, int port) {
    used_proxy = 1;
    strncpy(proxy_ip, ip, sizeof(proxy_ip) - 1);
    porxy_port = port;
}

// 取消代理
void api_remove_proxy() {
    used_proxy = 0;
    memset(proxy_ip, 0, sizeof(proxy_ip));
    porxy_port = 0;
}

// 生成发送数据的公共部分
int generate_post_data(char* input, char* outbuf, int outbufsize, int* usedlen) {
    return 0;
}

// 根据标识符获取默认用户输入
void api_defalut_userdata(char* req, void* content) {
    api_op_t* op = api_get_op(req, strlen(req));
    op->api_get_defalut_userdata(content);
}

// 生成请求结构体
static int generate_http_request(api_op_t* op, void* userdata, http_request_t* request) {
    CHECK_RET_RETURN(op == NULL, -1, "input null op!");
    CHECK_RET_RETURN(request == NULL, -1, "input null request!");

    memset(request, 0, sizeof(http_request_t));

    // 设置是否使用代理
    if (used_proxy) {
        request->enable_proxy = 1;
        request->porxy_port = porxy_port;
        strncpy(request->proxy_addr, proxy_ip, sizeof(request->proxy_addr));
    }

    // 设置 url
    int ret = op->api_get_url(request->url, sizeof(request->url));
    CHECK_RET_RETURN(ret != 0, -1, "get api url fail!");

    request->is_post = op->api_is_post();
    if (request->is_post) {
        // 需要根据长度决定申请空间大小
        uint8_t postdata[1024] = {0};
        int postdata_len = 0;
        op->api_post_data(userdata, postdata, sizeof(postdata), &postdata_len);
        request->postdata = (char*)malloc(postdata_len + 1);
        CHECK_RET_RETURN(request->postdata == NULL, -1, "malloc");
        memset(request->postdata, 0, postdata_len + 1);
        memcpy(request->postdata, postdata, postdata_len);
        request->postdata_len = postdata_len;
    }

    // 设置请求头
    ret = op->api_get_headers((void**)&(request->headers));
    // 设置 mime
    ret = op->api_get_mime(userdata, (void**)&(request->mime));
    return ret;
}

// 释放请求结构体
static void release_http_request(http_request_t* request) {
    if (request->postdata) {
        free(request->postdata);
        request->postdata = NULL;
    }
    if (request->headers) {
        curl_slist_free_all(request->headers);
        request->headers = NULL;
    }
    if (request->mime) {
        curl_mime_free(request->mime);
        request->mime = NULL;
    }
    memset(request, 0, sizeof(http_request_t));
}

// 将接收到的字符串转成回复结构体
static int generate_http_response(api_op_t* op, char* message, void* out) {
    CHECK_RET_RETURN(op == NULL, -1, "input null op");
    CHECK_RET_RETURN(message == NULL, -1, "input null message");
    CHECK_RET_RETURN(out == NULL, -1, "input null out");

    cJSON* json = NULL;
    json = cJSON_Parse(message);
    CHECK_RET_RETURN(json == NULL, -1, "cJSON_Parse fail,not a json message");
    op->api_response_parse(json, out);
    if (json) {
        cJSON_Delete(json);
    }

    return 0;
}

// 释放回复的字符串
static void release_http_response(uint8_t* response_str) {
    if (response_str) {
        free(response_str);
    }
}

// 发送请求-解析接收-输出
static int _api_request(api_op_t* op, void* userdata, void* out, int *ptr_is_running) {
    CHECK_RET_RETURN(op == NULL, -1, "op NULL");
    CHECK_RET_RETURN(userdata == NULL, -1, "userdata NULL");
    CHECK_RET_RETURN(out == NULL, -1, "out NULL");

    int ret = -1;
    http_request_t request;
    uint8_t* response_str = NULL;
    int response_str_size = 0;

    // 生成请求并发送
    ret = generate_http_request(op, userdata, &request);
    CHECK_RET_RETURN(ret != 0, -1, "generate_http_request fail");
    // prt_ls("post", request.postdata, request.postdata_len);
    ret = http_request(&request, &response_str, &response_str_size, ptr_is_running);
    release_http_request(&request);
    if (ptr_is_running && *ptr_is_running == 0) { dprt("be asked to exit"); return 0; }
    CHECK_RET_RETURN(ret != 200, -1, "http_request error,code=%d", ret);

    // 接收回复并解析
    // prt_ls("response", response_str, response_str_size);
    ret = generate_http_response(op, (char*)response_str, out);
    release_http_response(response_str);
    response_str = NULL;

    return 0;
}

int api_request(char* req, void* userdata, void* out, int *ptr_is_running) {
    DBG_COSTTIME_START
    mbedtls_threading_set_alt(mbedtlsThreading_MutexInit, mbedtlsThreading_MutexFree, mbedtlsThreading_MutexLock, mbedtlsThreading_MutexUnlock);
    int ret = _api_request(api_get_op(req, strlen(req)), userdata, out, ptr_is_running);
    mbedtls_threading_free_alt();
    DBG_COSTTIME_END
    return ret;
}

#if 0
#include "chat_completions.h"
int test_api(int argc, char* argv[]) {
    request_chat_completions_t content;
    response_chat_completions_t info;
    memset(&info, 0, sizeof(info));
    char* apiname = "chat_completions";
    api_op_t* op = api_get_op(apiname, strlen(apiname));
    op->api_get_defalut_userdata(&content);
    api_set_proxy("192.168.3.231", 909);
    api_request("chat_completions", &content, &info, NULL);
    chat_completion_show(&info);
    return 0;
}
#endif