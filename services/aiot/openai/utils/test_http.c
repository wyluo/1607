#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "cJSON.h"
#include "cJSON_tool.h"
#include "hthread.h"
#include "http.h"
#include "openai_debug.h"
#include "pipe_buffer.h"
#include "threading_alt.h"
#include "vfile.h"
#include "openai_api.h"

static void http_ondata(void *data, int len, void *user_param) {
    // dprt("");
    char *str = (char *)data;
    prt_long_str(str, len);
    if (strstr(data, "data: [DONE]")) {
        dprt("Done\n");
    }
}

//测试能否和openai文字交流
static int test_http_request_chat_completions() {
    mbedtls_threading_set_alt(mbedtlsThreading_MutexInit, mbedtlsThreading_MutexFree, mbedtlsThreading_MutexLock, mbedtlsThreading_MutexUnlock);

    http_request_t req = {.url = "https://ai98.vip/v1/chat/completions"};
    req.is_post = 1;
    req.enable_proxy = 1;
    req.porxy_port = 808;
    strncpy(req.proxy_addr, "192.168.3.231", sizeof(req.proxy_addr) - 1);

    void *head = NULL;
    void *object = NULL;
    head = cJSON_tool_create();
    cJSON_tool_set_str(head, "model", "gpt-3.5-turbo");
    cJSON *array = cJSON_CreateArray();
    object = cJSON_tool_create();
    cJSON_tool_set_str(object, "role", "user");
    cJSON_tool_set_str(object, "content", "star war");
    cJSON_AddItemToArray(array, object);
    cJSON_AddItemToObject(head, "messages", array);

    char *data = cJSON_Print(head);
    printf("%s\n", data);
    req.postdata = data;
    req.postdata_len = strlen(data);

    req.headers = curl_slist_append(req.headers, "content-type: application/json");
    req.headers = curl_slist_append(req.headers, AUTHORIZATION);

    uint8_t *out = NULL;
    int outsize = 0;

    http_request(&req, &out, &outsize, NULL);

    if (out) {
        printf("outsize:%d\n", outsize);
        if (outsize > 1000) {
            prt_long_str(out, 1000);
        } else {
            prt_long_str(out, outsize);
        }
        free(out);
        out = NULL;
    }
    cJSON_tool_destroy(head);
    mbedtls_threading_free_alt();
    return 0;
}

//测试能否和openai语音转换
static int test_http_request_audio_transcriptions() {
    mbedtls_threading_set_alt(mbedtlsThreading_MutexInit, mbedtlsThreading_MutexFree, mbedtlsThreading_MutexLock, mbedtlsThreading_MutexUnlock);
    http_request_t req = {.url = "https://ai98.vip/v1/audio/transcriptions"};
    req.is_post = 0;
    req.enable_proxy = 1;
    req.porxy_port = 808;
    strncpy(req.proxy_addr, "192.168.3.231", sizeof(req.proxy_addr) - 1);

    req.headers = curl_slist_append(req.headers, "Content-Type: multipart/form-data");
    req.headers = curl_slist_append(req.headers, AUTHORIZATION);

    char buffer[10 * 1024] = {0};
    uint32_t size = 0;

    // 注意，需要先把 mp3 文件添加到 file_map 里面
    char *path = "bin_pairing_mp3";
    void *handle = vfile_open(path);
    if (handle) {
        vfile_read(handle, (uint8_t *)buffer, sizeof(buffer), &size);
        // TRACE(0,"vfile_unit_test,read %d\n", file_size);
        vfile_close(handle);
    }

    curl_mime *mime;
    mime = curl_mime_init(NULL);

    // 添加表单数据
    curl_mimepart *model_field = NULL;
    model_field = curl_mime_addpart(mime);
    curl_mime_name(model_field, "model");
    curl_mime_data(model_field, "whisper-1", CURL_ZERO_TERMINATED);

    curl_mimepart *file_field = NULL;
    file_field = curl_mime_addpart(mime);
    curl_mime_name(file_field, "file");
    curl_mime_filename(file_field, "test_3.wav");
    curl_mime_data(file_field, buffer, size);
    curl_mime_type(file_field, "application/octet-stream");

    req.mime = mime;

    uint8_t *out = NULL;
    int outsize = 0;

    http_request(&req, &out, &outsize, NULL);

    if (out) {
        printf("outsize:%d\n", outsize);
        if (outsize > 1000) {
            prt_long_str(out, 1000);
        } else {
            prt_long_str(out, outsize);
        }
        free(out);
        out = NULL;
    }
    if (req.headers) {
        curl_slist_free_all(req.headers);
    }
    if (req.mime) {
        curl_mime_free(req.mime);
    }
    mbedtls_threading_free_alt();
    return 0;
}

//以数据流的形式请求openai
static int test_http_request_chat_completions_cb() {
    mbedtls_threading_set_alt(mbedtlsThreading_MutexInit, mbedtlsThreading_MutexFree, mbedtlsThreading_MutexLock, mbedtlsThreading_MutexUnlock);

    http_request_t req = {.url = "https://ai98.vip/v1/chat/completions"};
    req.is_post = 1;
    req.enable_proxy = 1;
    req.porxy_port = 808;
    strncpy(req.proxy_addr, "192.168.3.231", sizeof(req.proxy_addr) - 1);

    req.headers = curl_slist_append(req.headers, "Content-Type: application/json");
    req.headers = curl_slist_append(req.headers, AUTHORIZATION);

    void *postfields = NULL;
    void *messages = NULL;
    postfields = cJSON_tool_create();
    cJSON_tool_set_str(postfields, "model", "gpt-3.5-turbo");
    cJSON *array = cJSON_CreateArray();
    messages = cJSON_tool_create();
    cJSON_tool_set_str(messages, "role", "user");
    cJSON_tool_set_str(messages, "content", "hello");

    cJSON_AddItemToArray(array, messages);
    cJSON_AddItemToObject(postfields, "messages", array);
    cJSON_tool_set_bool(postfields, "stream", true);
    char *data = cJSON_PrintUnformatted(postfields);
    CHECK_RET_RETURN(!data, -1, "cJSON_PrintUnformatted");
    // dprt("data:%s", data);

    req.postdata = data;
    req.postdata_len = strlen(data);

    http_request_cb(&req, http_ondata, NULL, NULL);

    if (req.headers) {
        curl_slist_free_all(req.headers);
        req.headers = NULL;
    }
    if (postfields) {
        cJSON_tool_destroy(postfields);
        postfields = NULL;
    }
    if (data) {
        cJSON_free(data);
        data = NULL;
    }
    mbedtls_threading_free_alt();
    return 0;
}

//测试能否正常中止数据包请求
static void http_request_thread(void *arg1, void *arg2) {
    CHECK_RET_RETURN_NULL(!arg1, "Err:arg1 == NULL\n");
    CHECK_RET_RETURN_NULL(!arg2, "Err:arg2 == NULL\n");

    mbedtls_threading_set_alt(mbedtlsThreading_MutexInit, mbedtlsThreading_MutexFree, mbedtlsThreading_MutexLock, mbedtlsThreading_MutexUnlock);

    http_request_t req = {.url = "https://ai98.vip/v1/chat/completions"};
    req.is_post = 1;
    req.enable_proxy = 1;
    req.porxy_port = 808;
    strncpy(req.proxy_addr, "192.168.3.231", sizeof(req.proxy_addr) - 1);

    void *head = NULL;
    void *object = NULL;
    head = cJSON_tool_create();
    cJSON_tool_set_str(head, "model", "gpt-3.5-turbo");
    cJSON *array = cJSON_CreateArray();
    object = cJSON_tool_create();
    cJSON_tool_set_str(object, "role", "user");
    cJSON_tool_set_str(object, "content", "star war");
    cJSON_AddItemToArray(array, object);
    cJSON_AddItemToObject(head, "messages", array);

    char *data = cJSON_Print(head);
    printf("%s\n", data);
    req.postdata = data;
    req.postdata_len = strlen(data);

    req.headers = curl_slist_append(req.headers, "content-type: application/json");
    req.headers = curl_slist_append(req.headers, AUTHORIZATION);

    uint8_t *out = NULL;
    int outsize = 0;

    http_request(&req, &out, &outsize, (int *)arg2);

    if (out) {
        printf("outsize:%d\n", outsize);
        if (outsize > 1000) {
            prt_long_str(out, 1000);
        } else {
            prt_long_str(out, outsize);
        }
        free(out);
        out = NULL;
    }
    cJSON_tool_destroy(head);
    mbedtls_threading_free_alt();
}

static int test_http_request_chat_completions_interrupt(int delay) {
    hthread_attr_t attr;
    memset(&attr, 0, sizeof(attr));
    strncpy(attr.name, "test_http_request", sizeof(attr.name) - 1);
    int is_running = 1;

    attr.stack_size = 16 * 1024;
    attr.priority = osPriorityNormal;
    attr.func = http_request_thread;
    attr.func_param = &is_running;

    hthread_ctx_t *handle = hthread_open(&attr);
    CHECK_RET_RETURN(!handle, -1, "hthread_open fail\n");
    hthread_start(handle);

    osDelay(delay * 1000);

    is_running = 0;

    hthread_stop(handle);
    hthread_close(handle);
    return 0;
}

//测试能否正常中止数据流请求
static void http_request_cb_thread(void *arg1, void *arg2) {
    CHECK_RET_RETURN_NULL(!arg1, "Err:arg1 == NULL\n");
    CHECK_RET_RETURN_NULL(!arg2, "Err:arg2 == NULL\n");

    mbedtls_threading_set_alt(mbedtlsThreading_MutexInit, mbedtlsThreading_MutexFree, mbedtlsThreading_MutexLock, mbedtlsThreading_MutexUnlock);

    http_request_t req = {.url = "https://ai98.vip/v1/chat/completions"};
    req.is_post = 1;
    req.enable_proxy = 1;
    req.porxy_port = 808;
    strncpy(req.proxy_addr, "192.168.3.231", sizeof(req.proxy_addr) - 1);

    req.headers = curl_slist_append(req.headers, "Content-Type: application/json");
    req.headers = curl_slist_append(req.headers, AUTHORIZATION);

    void *postfields = NULL;
    void *messages = NULL;
    postfields = cJSON_tool_create();
    cJSON_tool_set_str(postfields, "model", "gpt-3.5-turbo");
    cJSON *array = cJSON_CreateArray();
    messages = cJSON_tool_create();
    cJSON_tool_set_str(messages, "role", "user");
    cJSON_tool_set_str(messages, "content", "红烧肉怎么做");

    cJSON_AddItemToArray(array, messages);
    cJSON_AddItemToObject(postfields, "messages", array);
    cJSON_tool_set_bool(postfields, "stream", true);
    char *data = cJSON_PrintUnformatted(postfields);
    CHECK_RET_RETURN_NULL(!data, "cJSON_PrintUnformatted");
    // dprt("data:%s", data);

    req.postdata = data;
    req.postdata_len = strlen(data);

    http_request_cb(&req, http_ondata, NULL, (int *)arg2);

    if (req.headers) {
        curl_slist_free_all(req.headers);
        req.headers = NULL;
    }
    if (postfields) {
        cJSON_tool_destroy(postfields);
        postfields = NULL;
    }
    if (data) {
        cJSON_free(data);
        data = NULL;
    }
    mbedtls_threading_free_alt();
}

static int test_http_request_chat_completions_cb_interrupt(int delay) {
    hthread_attr_t attr;
    memset(&attr, 0, sizeof(attr));
    strncpy(attr.name, "test_http_request", sizeof(attr.name) - 1);
    int is_running = 1;

    attr.stack_size = 16 * 1024;
    attr.priority = osPriorityNormal;
    attr.func = http_request_cb_thread;
    attr.func_param = &is_running;

    hthread_ctx_t *handle = hthread_open(&attr);
    CHECK_RET_RETURN(!handle, -1, "hthread_open fail\n");
    hthread_start(handle);

    osDelay(delay * 1000);

    is_running = 0;

    hthread_stop(handle);
    hthread_close(handle);
    return 0;
}

//测试能否正常访问tts的网页
static int test_http_request_tts() {
    mbedtls_threading_set_alt(mbedtlsThreading_MutexInit, mbedtlsThreading_MutexFree, mbedtlsThreading_MutexLock, mbedtlsThreading_MutexUnlock);

    http_request_t req =
        {.url =
             "https://zhiwei-tech.com/cgi-bin/ekho2.pl"
             "?cmd=SPEAK"
             "&voice=BaiduMandarinFemale"
             "&speedDelta=0"
             "&pitchDelta=0"
             "&volumeDelta=0"
             "&text=hello%20world"};

    uint8_t *out = NULL;
    int outsize = 0;

    http_request(&req, &out, &outsize, NULL);

    if (out) {
        printf("outsize:%d\n", outsize);
        if (outsize > 1000) {
            prt_long_str(out, 1000);
        } else {
            prt_long_str(out, outsize);
        }
        free(out);
        out = NULL;
    }
    mbedtls_threading_free_alt();
    return 0;
}

int test_http_request(int argc, char *argv[]) {
    int ret = -1;
    int time = 5;
    if (argc > 1) {
        time = atoi(argv[1]);
    }
    // ret = test_http_request_chat_completions();
    // CHECK_RET_RETURN(ret != 0, -1, "test_http_request_chat_completions fail\n");
    // ret = test_http_request_audio_transcriptions();
    // CHECK_RET_RETURN(ret != 0, -1, "test_http_request_audio_transcriptions fail\n");
    // ret = test_http_request_chat_completions_cb();
    // CHECK_RET_RETURN(ret != 0, -1, "test_http_request_chat_completions_cb fail\n");
    ret = test_http_request_chat_completions_interrupt(time);
    CHECK_RET_RETURN(ret != 0, -1, "test_http_request_chat_completions_interrupt fail\n");
    ret = test_http_request_chat_completions_cb_interrupt(time);
    CHECK_RET_RETURN(ret != 0, -1, "test_http_request_chat_completions_cb_interrupt fail\n");
    // ret = test_http_request_tts();
    // CHECK_RET_RETURN(ret != 0, -1, "test_http_request_tts fail\n");
    return 0;
}
