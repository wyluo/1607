#include "audio_transcriptions.h"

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
#define OPENAI_NAME "audio/transcriptions"

void audio_transcriptions_show(response_audio_transcriptions_t* info) {
    CHECK_RET_RETURN_NULL(!info, "null info!");
    dprt("info->text:%s", info->text);
    dprt("");
}

// 解析
static int response_parse(void* handle, void* _info) {
    response_audio_transcriptions_t* info = (response_audio_transcriptions_t*)_info;
    CHECK_RET_RETURN(!handle, -1, "!handle");
    CHECK_RET_RETURN(!info, -1, "!info");

    memset(info, 0, sizeof(response_audio_transcriptions_t));

    cJSON* json = (cJSON*)handle;
    char* text = cJSON_tool_get(json, "text");
    if (strnlen(text, 2048) > 0) {
        strncpy(info->text, text, sizeof(info->text) - 1);
    }
    // audio_transcriptions_show(info);
    return 0;
}

// 此 API 没有发送数据
static int post_data(void* userdata, uint8_t* outbuf, int outbufsize, int* usedlen) {
    *usedlen = 0;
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

// 获取 API 是否为 post，不是返回 0
static int is_post(void) {
    return 0;
}

// 设置私有的请求头
static int get_headers(void** headers) {
    CHECK_RET_RETURN(headers == NULL, -1, "input null headers");
    *headers = curl_slist_append(*headers, "Content-Type: multipart/form-data");
    *headers = curl_slist_append(*headers, AUTHORIZATION);
    return 0;
}

// 设置mime
static int get_mime(void* userdata, void** mime) {
    CHECK_RET_RETURN(userdata == NULL, -1, "input null userdata");
    CHECK_RET_RETURN(mime == NULL, -1, "input null mime");

    request_audio_transcriptions_t* input = (request_audio_transcriptions_t*)userdata;
    // 初始化表单
    *mime = curl_mime_init(NULL);

    // 添加表单数据
    curl_mimepart* model_field = NULL;
    model_field = curl_mime_addpart(*mime);
    curl_mime_name(model_field, "model");
    curl_mime_data(model_field, input->model, CURL_ZERO_TERMINATED);

    curl_mimepart* file_field = NULL;
    file_field = curl_mime_addpart(*mime);
    curl_mime_name(file_field, "file");
    curl_mime_filename(file_field, input->file);
    curl_mime_data(file_field, (char*)input->buffer, input->bufferlen);
    curl_mime_type(file_field, "application/octet-stream");
    return 0;
}

// 获取默认的用户输入
static void get_defalut_userdata(void* _content) {
    request_audio_transcriptions_t* content = (request_audio_transcriptions_t*)_content;

    strncpy(content->file, "audio.mp3", sizeof(content->file) - 1);
    strncpy(content->model, "whisper-1", sizeof(content->model) - 1);
}

api_op_t audio_transcriptions_op = {
    .name = "audio_transcriptions",
    .api_post_data = post_data,
    .api_response_parse = response_parse,
    .api_get_defalut_userdata = get_defalut_userdata,
    .api_get_url = get_url,
    .api_is_post = is_post,
    .api_get_headers = get_headers,
    .api_get_mime = get_mime,
};

#if 0
#include "cmsis_os.h"
#include "hthread.h"
#include "vfile.h"

int test_audio_transcriptions(int argc, char* argv[]) {
    request_audio_transcriptions_t req;
    response_audio_transcriptions_t rsp;
    memset(&rsp, 0, sizeof(rsp));
    get_defalut_userdata(&req);

    uint32_t size = 0;
    uint8_t buffer[8 * 1024] = {0};
    char* path = "bin_pairing_mp3";
    void* handle = vfile_open(path);
    CHECK_RET_RETURN(handle == NULL, -1, "vfile not exist");
    vfile_read(handle, buffer, sizeof(buffer), &size);
    // TRACE(0,"vfile_unit_test,read %d\n", file_size);
    vfile_close(handle);

    req.buffer = buffer;
    req.bufferlen = size;
    api_set_proxy("192.168.3.231", 909);
    api_request("audio_transcriptions", &req, &rsp, NULL);
    audio_transcriptions_show(&rsp);
    return 0;
}

static void audio_transcriptions_thread(void* arg1, void* arg2) {
    CHECK_RET_RETURN_NULL(!arg1, "Err:arg1 == NULL\n");
    CHECK_RET_RETURN_NULL(!arg2, "Err:arg2 == NULL\n");

    // hthread_ctx_t* thread_handle = (hthread_ctx_t*)arg1;
    int* ptr_is_running = (int*)arg2;
    *ptr_is_running = 1;

    request_audio_transcriptions_t req;
    response_audio_transcriptions_t rsp;
    memset(&rsp, 0, sizeof(rsp));
    get_defalut_userdata(&req);

    uint32_t size = 0;
    uint8_t buffer[8 * 1024] = {0};
    char* path = "bin_pairing_mp3";
    void* handle = vfile_open(path);
    CHECK_RET_RETURN_NULL(handle == NULL, "vfile not exist");
    vfile_read(handle, buffer, sizeof(buffer), &size);
    // TRACE(0,"vfile_unit_test,read %d\n", file_size);
    vfile_close(handle);

    req.buffer = buffer;
    req.bufferlen = size;
    api_set_proxy("192.168.3.231", 909);
    api_request("audio_transcriptions", &req, &rsp, ptr_is_running);
    audio_transcriptions_show(&rsp);
    *ptr_is_running = 0;
}

int test_audio_transcriptions_interrupts(int argc, char* argv[]) {
    int is_running = 0;
    hthread_attr_t attr;
    memset(&attr, 0, sizeof(attr));
    strncpy(attr.name, "audio_transcriptions_thread", sizeof(attr.name) - 1);

    attr.stack_size = 32 * 1024;
    attr.priority = osPriorityNormal;
    attr.func = audio_transcriptions_thread;
    attr.func_param = &is_running;

    hthread_ctx_t* handle = hthread_open(&attr);
    CHECK_RET_RETURN(!handle, -1, "hthread_open fail\n");
    hthread_start(handle);

    int delay = 1;
    if (argc > 1) {
        delay = atoi(argv[1]);
    }
    osDelay(delay * 1000);

    is_running = 0;

    hthread_stop(handle);
    hthread_close(handle);
    return 0;
}
#endif