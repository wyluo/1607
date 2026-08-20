#include "chat_completions.h"

#include <stdlib.h>
#include <string.h>

#include "api_map.h"
#include "cJSON.h"
#include "cJSON_tool.h"
#include "curl/curl.h"
#include "openai_api.h"
#include "openai_api/api.h"
#include "openai_debug.h"

// 请求的名称
#define OPENAI_NAME "chat/completions"

void chat_completion_show(response_chat_completions_t* info) {
    CHECK_RET_RETURN_NULL(!info, "null info!");
    dprt("id:%s", info->id);
    dprt("object:%s", info->object);
    dprt("created:%d", info->created);
    dprt("model:%s", info->model);

    dprt("usage_prompt_tokens:%d", info->usage.prompt_tokens);
    dprt("usage_completion_tokens:%d", info->usage.completion_tokens);
    dprt("usage_total_tokens:%d", info->usage.total_tokens);

    for (int i = 0; i < info->choices_count; i++) {
        response_chat_completions_choices_t* item = &info->choices[i];
        dprt("choices_item_message_role:%s", item->message.role);
        prt_ls("choices_item_message_content", item->message.content, strnlen(item->message.content, 2048));
        dprt("choices_item_finish_reason:%s", item->finish_reason);
        dprt("choices_item_index:%d", item->index);
    }
}

// 解析
static int response_parse(void* handle, void* _info) {
    response_chat_completions_t* info = (void*)_info;
    CHECK_RET_RETURN(!handle, -1, "!handle");
    CHECK_RET_RETURN(!info, -1, "!info");

    memset(info, 0, sizeof(response_chat_completions_t));

    cJSON* json = (cJSON*)handle;

    char* id = cJSON_tool_get(json, "id");
    char* object = cJSON_tool_get(json, "object");
    int created = cJSON_tool_get_num(json, "created");
    char* model = cJSON_tool_get(json, "model");

    if (id) { strncpy(info->id, id, sizeof(info->id) - 1); }
    if (object) { strncpy(info->object, object, sizeof(info->object) - 1); }
    info->created = created;
    if (model) { strncpy(info->model, model, sizeof(info->model) - 1); }

    cJSON* usage = cJSON_GetObjectItem(json, "usage");
    if (usage) {
        int usage_prompt_tokens = cJSON_tool_get_num(usage, "prompt_tokens");
        int usage_completion_tokens = cJSON_tool_get_num(usage, "completion_tokens");
        int usage_total_tokens = cJSON_tool_get_num(usage, "total_tokens");

        info->usage.prompt_tokens = usage_prompt_tokens;
        info->usage.completion_tokens = usage_completion_tokens;
        info->usage.total_tokens = usage_total_tokens;
    }

    cJSON* choices = cJSON_GetObjectItem(json, "choices");
    if (choices) {
        int count = cJSON_GetArraySize(choices);
        info->choices_count = count;
        for (int i = 0; i < count; i++) {
            response_chat_completions_choices_t* item = &info->choices[i];
            cJSON* json_item = cJSON_GetArrayItem(choices, i);
            if (!json_item) { continue; }

            char* choices_item_finish_reason = cJSON_tool_get(json_item, "finish_reason");
            int choices_item_index = cJSON_tool_get_num(json_item, "index");

            if (choices_item_finish_reason) { strncpy(item->finish_reason, choices_item_finish_reason, sizeof(item->finish_reason) - 1); }
            item->index = choices_item_index;

            cJSON* choices_item_message = cJSON_GetObjectItem(json_item, "message");
            if (!choices_item_message) { continue; }

            char* choices_item_message_role = cJSON_tool_get(choices_item_message, "role");
            char* choices_item_message_content = cJSON_tool_get(choices_item_message, "content");

            if (choices_item_message_role) { strncpy(item->message.role, choices_item_message_role, sizeof(item->message.role) - 1); }
            if (choices_item_message_content) { strncpy(item->message.content, choices_item_message_content, sizeof(item->message.content) - 1); }
        }
    } else {
        info->choices_count = 0;
    }
    // chat_completion_show(info);
    return 0;
}

// 将发送数据中公共部分与不同部分组合
static int post_data(void* _userdata, uint8_t* outbuf, int outbufsize, int* usedlen) {
    request_chat_completions_t* userdata = (void*)_userdata;

    int ret = -1;
    void* postfields = NULL;
    void* message = NULL;
    char* data = NULL;
    do {
        postfields = cJSON_tool_create();
        CHECK_RET_BREAK(!postfields, "cJSON_tool_create fail");
        cJSON_tool_set_str(postfields, "model", userdata->model);
        message = cJSON_tool_create();
        CHECK_RET_BREAK(!message, "cJSON_tool_create fail");
        cJSON_tool_set_str(message, "role", userdata->role);
        cJSON_tool_set_str(message, "content", userdata->content);
        cJSON* array = cJSON_CreateArray();
        CHECK_RET_BREAK(!array, "cJSON_tool_create fail");
        cJSON_AddItemToArray(array, message);
        cJSON_AddItemToObject(postfields, "messages", array);
        data = cJSON_PrintUnformatted(postfields);
        CHECK_RET_BREAK(!data, "cJSON_PrintUnformatted");
        // dprt("data:%s", data);
        strncpy((char*)outbuf, data, outbufsize - 1);
        *usedlen = strlen(data);
        ret = 0;
    } while (0);

    if(postfields) { cJSON_tool_destroy(postfields); }
    if(data) { cJSON_free(data); }
    return ret;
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
    CHECK_RET_RETURN_NULL(!_content,"_content NULL");
    request_chat_completions_t* content = (void*)_content;
    strncpy(content->model, "gpt-3.5-turbo", sizeof(content->model) - 1);
    strncpy(content->role, "user", sizeof(content->role) - 1);
    strncpy(content->content, "star war", sizeof(content->content) - 1);
}

api_op_t chat_completions_op = {
    .name = "chat_completions",
    .api_post_data = post_data,
    .api_response_parse = response_parse,
    .api_get_defalut_userdata = get_defalut_userdata,
    .api_get_url = get_url,
    .api_is_post = is_post,
    .api_get_headers = get_headers,
    .api_get_mime = get_mime,
};

#if 0
int test_chat_completions(int argc, char* argv[]) {
    request_chat_completions_t req;
    response_chat_completions_t rsp;
    memset(&rsp, 0, sizeof(rsp));
    get_defalut_userdata(&req);
    api_set_proxy("192.168.3.231", 909);
    api_request("chat_completions", &req, &rsp, NULL);
    chat_completion_show(&rsp);
    return 0;
}
#endif