#include "chat.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "cJSON.h"
#include "cJSON_tool.h"
#include "cmsis_os.h"
#include "hthread.h"
#include "http.h"
#include "openai_debug.h"
#include "pipe_buffer.h"
#include "sink.h"
#include "threading_alt.h"
#include "tts_player.h"
#include "url_encode.h"
#include "openai_api.h"

typedef struct {
    char role[16];
    char content[128];
} response_chat_completions_choices_delta_t;

typedef struct {
    response_chat_completions_choices_delta_t delta;
    char finish_reason[16];
    int index;
} response_chat_completions_choices_t;

typedef struct {
    char id[64];
    char object[32];
    int created;
    char model[32];
    int choices_count;
    response_chat_completions_choices_t choices[1];
} response_chat_completions_stream_t;

typedef struct {
    hthread_ctx_t* thread_handle;
    void* buffer_in;
    void* buffer_out;
    int is_running;
} chat_ctx_t;

#if 0
static int response_chat_completions_stream_dbg(response_chat_completions_stream_t* resp) {
    CHECK_RET_RETURN(!resp, -1, "null resp!");
    dprt("id:%s", resp->id);
    dprt("object:%s", resp->object);
    dprt("created:%d", resp->created);
    dprt("model:%s", resp->model);

    for (int i = 0; i < resp->choices_count; i++) {
        response_chat_completions_choices_t* item = &resp->choices[i];
        dprt("content:%s", item->delta.content ? item->delta.content : "");
        dprt("choices_item_finish_reason:%s", item->finish_reason ? item->finish_reason : "");
        dprt("choices_item_index:%d", item->index);
    }
    return 0;
}
#endif

static int response_chat_completions_stream_parse(cJSON* json, response_chat_completions_stream_t* resp) {
    CHECK_RET_RETURN(!json, -1, "json == NULL");
    CHECK_RET_RETURN(!resp, -1, "resp == NULL");

    memset(resp, 0, sizeof(response_chat_completions_stream_t));
    char* id = cJSON_tool_get(json, "id");
    char* object = cJSON_tool_get(json, "object");
    int created = cJSON_tool_get_num(json, "created");
    char* model = cJSON_tool_get(json, "model");

    if (id) { strncpy(resp->id, id, sizeof(resp->id) - 1); }
    if (object) { strncpy(resp->object, object, sizeof(resp->object) - 1); }
    resp->created = created;
    if (model) { strncpy(resp->model, model, sizeof(resp->model) - 1); }

    cJSON* choices = cJSON_GetObjectItem(json, "choices");
    if (choices) {
        int count = cJSON_GetArraySize(choices);
        resp->choices_count = count;
        for (int i = 0; i < count; i++) {
            response_chat_completions_choices_t* item = &resp->choices[i];
            cJSON* choices_item = cJSON_GetArrayItem(choices, i);
            if (!choices_item) { continue; }

            cJSON* delta = cJSON_GetObjectItem(choices_item, "delta");
            if (delta) {
                char* content = cJSON_tool_get(delta, "content");
                if (content) {strncpy(item->delta.content, content, sizeof(item->delta.content) - 1); }
                char* role = cJSON_tool_get(delta, "role");
                if (role) { strncpy(item->delta.role, role, sizeof(item->delta.role) - 1); }
            }

            char* finish_reason = cJSON_tool_get(choices_item, "finish_reason");
            if (finish_reason) { strncpy(item->finish_reason, finish_reason, sizeof(item->finish_reason) - 1); }
            item->index = cJSON_tool_get_num(choices_item, "index");
        }
    } else {
        resp->choices_count = 0;
    }
    // response_chat_completions_stream_dbg(resp);
    return 0;
}

static void data_parse(chat_ctx_t* ctx, char* data) {
    CHECK_RET_RETURN_NULL(!ctx, "ctx == NULL");
    CHECK_RET_RETURN_NULL(!data, "data == NULL");

    cJSON* json = NULL;
    /*split data*/
    char *token = strstr(data, "data: ");
    while(token != NULL){
        json = cJSON_Parse(token + 6);
        CHECK_RET_RETURN_NULL(json == NULL, "cJSON_Parse fail,not a json message");

        response_chat_completions_stream_t resp;
        response_chat_completions_stream_parse(json, &resp);

        if (ctx->buffer_out) {
            for (int i = 0; i < resp.choices_count; i++) {
                response_chat_completions_choices_t* item = &resp.choices[i];
                int txt_len = strlen(item->delta.content);
                char* txt = item->delta.content;
                if (txt_len > 0) {
                    pipe_buffer_write(ctx->buffer_out, (unsigned char*)txt, txt_len);
                }
            }
        }

        if (json) {
            cJSON_Delete(json);
            json = NULL;
        }
        token = strstr(token + 1, "data: ");
    }
}

static void http_ondata(void* data, int len, void* user_param) {
    CHECK_RET_RETURN_NULL(!data, "data == NULL");
    CHECK_RET_RETURN_NULL(len < 0, "len error");
    CHECK_RET_RETURN_NULL(!user_param, "user_param == NULL");

    chat_ctx_t* ctx = (chat_ctx_t*)user_param;

    if (strstr(data, "role")) {
        char* tmp = strstr(data + 6, "data:");
        CHECK_RET_RETURN_NULL(!tmp, "can't find data");
        data_parse(ctx, tmp);
        return;
    }

    data_parse(ctx, data);

    if (strstr(data, "data: [DONE]")) {
        dprt("Done");
    }
}

static int chat_request(chat_ctx_t* ctx, char* txt, int txt_len) {
    CHECK_RET_RETURN(!ctx, -1, "ctx == NULL");
    CHECK_RET_RETURN(!txt, -1, "txt == NULL");
    CHECK_RET_RETURN(txt_len < 0, -1, "txt_len error");

    mbedtls_threading_set_alt(mbedtlsThreading_MutexInit, mbedtlsThreading_MutexFree, mbedtlsThreading_MutexLock, mbedtlsThreading_MutexUnlock);

    http_request_t req = {.url = "https://ai98.vip/v1/chat/completions"};
    req.is_post = 1;
    req.enable_proxy = 1;
    req.porxy_port = 808;
    strncpy(req.proxy_addr, "192.168.3.231", sizeof(req.proxy_addr) - 1);

    req.headers = curl_slist_append(req.headers, "Content-Type: application/json");
    req.headers = curl_slist_append(req.headers, AUTHORIZATION);

    void* postfields = NULL;
    void* messages = NULL;
    postfields = cJSON_tool_create();
    CHECK_RET_RETURN(!postfields, -1, "cJSON_tool_create fail");
    cJSON_tool_set_str(postfields, "model", "gpt-3.5-turbo");
    cJSON* array = cJSON_CreateArray();
    CHECK_RET_RETURN(!array, -1, "cJSON_CreateArray fail");
    messages = cJSON_tool_create();
    CHECK_RET_RETURN(!messages, -1, "cJSON_tool_create fail");
    cJSON_tool_set_str(messages, "role", "user");
    cJSON_tool_set_str(messages, "content", txt);

    cJSON_AddItemToArray(array, messages);
    cJSON_AddItemToObject(postfields, "messages", array);
    cJSON_tool_set_bool(postfields, "stream", true);
    char* data = cJSON_PrintUnformatted(postfields);
    CHECK_RET_RETURN(!data, -1, "cJSON_PrintUnformatted fail");
    // dprt("");
    // prt_ls("data", data, strlen(data));

    req.postdata = data;
    req.postdata_len = strlen(data);

    http_request_cb(&req, http_ondata, ctx, &(ctx->is_running));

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

static void chat_thread(void* thread_handle, void* user_data) {
    CHECK_RET_RETURN_NULL(!thread_handle, "thread_handle == NULL\n");
    CHECK_RET_RETURN_NULL(!user_data, "user_data == NULL\n");

    chat_ctx_t* ctx = (chat_ctx_t*)user_data;
    char txt[4096] = {0};
    while (hthread_is_running(thread_handle)) {
        int filled = pipe_buffer_filled_length(ctx->buffer_in);
        if (filled <= 0) {
            osDelay(100);
            continue;
        }

        memset(txt, 0, sizeof(txt));
        pipe_buffer_read(ctx->buffer_in, (unsigned char*)txt, filled);
        chat_request(ctx, txt, filled);
    }
}

void chat_close(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");

    chat_ctx_t* ctx = (chat_ctx_t*)handle;
    chat_stop(ctx);
    if (ctx->thread_handle) {
        hthread_close(ctx->thread_handle);
        ctx->thread_handle = NULL;
    }

    free(ctx);
}

void* chat_open(void* buffer_in, void* buffer_out) {
    CHECK_RET_RETURN(!buffer_in, NULL, "buffer_in == NULL\n");
    CHECK_RET_RETURN(!buffer_out, NULL, "buffer_out == NULL\n");

    chat_ctx_t* ctx = NULL;
    do {
        ctx = (chat_ctx_t*)malloc(sizeof(chat_ctx_t));
        CHECK_RET_BREAK(!ctx, "malloc");
        memset(ctx, 0, sizeof(chat_ctx_t));

        ctx->buffer_in = buffer_in;
        ctx->buffer_out = buffer_out;

        hthread_attr_t attr = hthread_get_attr("chat_thread", 1024 * 50, chat_thread, ctx);
        ctx->thread_handle = hthread_open(&attr);
        CHECK_RET_BREAK(!ctx->thread_handle, "hthread_open");
        return ctx;
    } while (0);

    chat_close(ctx);
    return NULL;
}

int chat_start(void* handle) {
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    chat_ctx_t* ctx = (chat_ctx_t*)handle;
    CHECK_RET_RETURN(!ctx->thread_handle, -1, "thread_handle == NULL\n");

    iprt("chat_start");
    ctx->is_running = 1;
    hthread_start(ctx->thread_handle);
    return 0;
}

void chat_stop(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    chat_ctx_t* ctx = (chat_ctx_t*)handle;
    CHECK_RET_RETURN_NULL(!ctx->thread_handle, "thread_handle == NULL\n");

    iprt("chat_stop");
    ctx->is_running = 0;
    hthread_stop(ctx->thread_handle);
}

int chat_is_running(void* handle) {
    CHECK_RET_RETURN(!handle, 0, "handle == NULL\n");

    chat_ctx_t* ctx = (chat_ctx_t*)handle;
    if (ctx->thread_handle) {
        return hthread_is_running(ctx->thread_handle);
    }
    return 0;
}

//向pipe中写入txt
int chat_write(void* handle, char* txt, int txt_len) {
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    CHECK_RET_RETURN(!txt, -1, "handle == NULL\n");
    CHECK_RET_RETURN(txt_len <= 0, -1, "txt_len error\n");
    chat_ctx_t* ctx = (chat_ctx_t*)handle;
    CHECK_RET_RETURN(!ctx->buffer_in, -1, "!ctx->buffer_in\n");
    return pipe_buffer_write_sync(ctx->buffer_in, (unsigned char*)txt, txt_len, 5000);
}

int chat_read(void* handle, char* out, int out_len, int* used) {
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    CHECK_RET_RETURN(!out, -1, "out == NULL\n");
    CHECK_RET_RETURN(out_len < 0, -1, "out_len error\n");
    CHECK_RET_RETURN(!used, -1, "used == NULL\n");

    *used = 0;
    int want_read = out_len;
    chat_ctx_t* ctx = (chat_ctx_t*)handle;
    int filled = pipe_buffer_filled_length(ctx->buffer_out);
    if (filled == 0) {
        return 0;
    }
    if (want_read > filled) {
        want_read = filled;
    }

    *used = want_read;
    return pipe_buffer_read(ctx->buffer_out, (unsigned char*)out, want_read);
}

int test_chat(int argc, char* argv[]) {
    char* input = argv[1];
    CHECK_RET_RETURN(!input, -1, "inout msg");

    void* buffer_stt2chat = pipe_buffer_open(1024 * 4);
    void* buffer_chat2tts = pipe_buffer_open(1024 * 4);
    void* handle_chat = chat_open(buffer_stt2chat, buffer_chat2tts);
    CHECK_RET_RETURN(!handle_chat, -1, "chat_open");
    void* handle_tts = tts_player_open(buffer_chat2tts);
    CHECK_RET_RETURN(!handle_tts, -1, "tts_player_open");

    chat_start(handle_chat);
    tts_player_start(handle_tts);

    chat_write(handle_chat, input, strlen(input));

    while(1) { if(tts_player_is_playing(handle_tts)) { break; } osDelay(2); } // 等待起播
    dprt("play start");

    while(1) { if(!tts_player_is_playing(handle_tts)) { break; } osDelay(2); } // 等待结束
    dprt("play end");

    tts_player_close(handle_tts);
    chat_close(handle_chat);
    if (buffer_stt2chat) { pipe_buffer_close(buffer_stt2chat); }
    if (buffer_chat2tts) { pipe_buffer_close(buffer_chat2tts); }

    return 0;
}

#ifdef __cplusplus
}
#endif