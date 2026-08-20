#include "completions.h"

#include <stdlib.h>
#include <string.h>

#include "openai_api/api.h"
#include "api_map.h"
#include "cJSON.h"
#include "cJSON_tool.h"
#include "curl/curl.h"
#include "openai_api.h"
#include "openai_debug.h"

// 请求的名称
#define OPENAI_NAME "completions"

void completions_show(response_completions_t* info) {
    CHECK_RET_RETURN_NULL(!info, "null info!");
    prt_ls("info->choices[0].text", info->choices[0].text, strnlen(info->choices[0].text, 2048));
    dprt("info->choices[0].index:%d", info->choices[0].index);
}

// 解析
static int response_parse(void* handle, void* _info) {
    response_completions_t* info = (response_completions_t*)_info;
    CHECK_RET_RETURN(!handle, -1, "!handle");
    CHECK_RET_RETURN(!info, -1, "!info");

    memset(info, 0, sizeof(response_completions_t));

    cJSON* json = (cJSON*)handle;
    cJSON* choices = cJSON_GetObjectItem(json, "choices");
    CHECK_RET_RETURN(!choices, -1, "cJSON_GetObjectItem choices");

    int count = cJSON_GetArraySize(choices);
    for (int i = 0; i < count; i++) {
        cJSON* json_item = cJSON_GetArrayItem(choices, i);
        response_completions_choices_t* item = &info->choices[i];

        char* text = cJSON_tool_get(json_item, "text");
        if (strlen(text) > 0) {
            strncpy(item->text, text, sizeof(item->text) - 1);
        }
        item->index = cJSON_tool_get_num(json_item, "index");
    }
    // completions_show(info);
    return 0;
}

// 将发送数据中公共部分与不同部分组合
static int post_data(void* _userdata, uint8_t* outbuf, int outbufsize, int* usedlen) {
    request_completions_t* userdata = (request_completions_t*)_userdata;
    void* postfields = NULL;
    postfields = cJSON_tool_create();
    // 发送数据需要拼接一下
    char prompt[256 + 5] = {0};
    sprintf(prompt, "YOU:%s\n", userdata->prompt);
    cJSON_tool_set_str(postfields, "prompt", prompt);
    cJSON_tool_set_num(postfields, "max_tokens", userdata->max_tokens);
    cJSON_tool_set_str(postfields, "model", userdata->model);
    char* data = cJSON_PrintUnformatted(postfields);
    strncpy((char*)outbuf, data, outbufsize - 1);
    *usedlen = strlen(data);

    cJSON_tool_destroy(postfields);
    free(data);
    return 0;
}

// 获取 API 的请求 URL
static int get_url(char* url, int size) {
    CHECK_RET_RETURN(url == NULL, -1, "input null url");
    CHECK_RET_RETURN(size <= 0, -1, "input size error");
    strncpy(url, OPNEAI_URL, size - 1);
    strncpy(url + sizeof(OPNEAI_URL) - 1, OPENAI_NAME, size - sizeof(OPNEAI_URL) - 1);
    return 0;
}

// 获取 API 是否为 post，是返回 1
static int is_post(void) {
    return 1;
}

// 设置私有的请求头
static int get_headers(void** headers) {
    CHECK_RET_RETURN(headers == NULL, -1, "input null headers");
    *headers = curl_slist_append(*headers, "Content-Type: application/json");
    *headers = curl_slist_append(*headers, AUTHORIZATION);
    return 0;
}

// 此 API 不需要设置 mime
static int get_mime(void* userdata, void** mime) {
    mime = NULL;
    return 0;
}

// 获取默认的用户输入
static void get_defalut_userdata(void* _content) {
    request_completions_t* content = (request_completions_t*)_content;
    strncpy(content->prompt, "The Witcher 3", sizeof(content->prompt) - 1);
    content->max_tokens = 2048;
    strncpy(content->model, "text-davinci-003", sizeof(content->model) - 1);
}

api_op_t completions_op = {
    .name = "completions",
    .api_post_data = post_data,
    .api_response_parse = response_parse,
    .api_get_defalut_userdata = get_defalut_userdata,
    .api_get_url = get_url,
    .api_is_post = is_post,
    .api_get_headers = get_headers,
    .api_get_mime = get_mime,
};

#if 0
int test_completions(int argc, char* argv[]) {
    request_completions_t req;
    response_completions_t rsp;
    memset(&rsp, 0, sizeof(rsp));
    get_defalut_userdata(&req);
    api_set_proxy("192.168.3.231", 909);
    api_request("completions", &req, &rsp, NULL);
    completions_show(&rsp);
    return 0;
}
#endif