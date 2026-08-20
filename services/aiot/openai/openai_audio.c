#include "openai_audio.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "openai_api/api.h"
#include "audio_transcriptions.h"
#include "chat_completions.h"
#include "cmsis_os.h"
#include "hthread.h"
#include "openai_debug.h"
#include "pipe_buffer.h"
#include "play_pcm.h"
//#include "play_wav.h"
#include "play_question.h"
#include "recorder.h"
#include "sink.h"
#include "tts_player.h"
#include "chat.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RECORDER_BUF_LEN (10 * 16000 * 1 * 2)  // 10s

// buffer_stt2chat => handle_chat => buffer_chat2tts => handle_tts
typedef struct {
    int record_running;
    hthread_ctx_t* thread_handle;

    void* handle_chat;
    void* handle_tts;

    void* buffer_stt2chat;
    void* buffer_chat2tts;

    int is_running;
} openai_recorder_ctx;

int record_to_pcm(int samplerate, int channels, int bits, uint8_t* pcm_buffer, int pcm_buffer_len, int* pcm_buffer_used, int* record_running) {
    CHECK_RET_RETURN(samplerate <= 0, -1, "input samplerate error");
    CHECK_RET_RETURN(channels <= 0, -1, "input channels error");
    CHECK_RET_RETURN(bits <= 0, -1, "input bits error");
    CHECK_RET_RETURN(pcm_buffer == NULL, -1, "input null pcm_buffer");
    CHECK_RET_RETURN(pcm_buffer_len <= 0, -1, "input pcm_buffer_len error");

    int ret = -1;
    void* pipe = NULL;
    void* recorder_handle = NULL;
    void* recorder_buff = NULL;
    do {
        //创建一个pipe
        pipe = pipe_buffer_open2(pcm_buffer_len, pcm_buffer);
        CHECK_RET_BREAK(!pipe, "pipe_buffer_open2 error");
        //申请用于装10ms的录音数据的空间
        uint32_t recorder_buff_size_10ms = (samplerate / 100) * channels * (bits / 8);
        recorder_buff = (uint8_t*)malloc(recorder_buff_size_10ms);
        CHECK_RET_BREAK(!recorder_buff, "recorder_buff malloc fail");

        // openai_play_pcm("bin_record_start_16k_ch1_s16le_pcm");
        recorder_handle = recorder_open_with_type(samplerate, channels, "data_dump");
        CHECK_RET_BREAK(!recorder_handle, "recorder_open_with_type error");
        ret = recorder_start(recorder_handle);
        CHECK_RET_BREAK(ret != 0, "recorder_start error");

        dprt("record begin");

        int available_length = 0;
        int want_read = 0;
        uint32_t read_len = 0;
        *record_running = 1;
        while (1) {
            // dprt("record_running=%d", *record_running);
            memset(recorder_buff, 0, recorder_buff_size_10ms);
            want_read = recorder_buff_size_10ms;
            available_length = pipe_buffer_available_length(pipe);
            if (available_length <= 0) {
                dprt("pcm_buffer full,break");
                break;
            }
            //强制退出
            if (*record_running == 0) {
                dprt("now stop,break");
                break;
            }
            if (want_read > available_length) {
                want_read = available_length;
            }
            recorder_read(recorder_handle, recorder_buff, want_read, &read_len);
            if (read_len <= want_read) {
                pipe_buffer_write(pipe, recorder_buff, read_len);
            }
        }
        //当前写入长度
        *pcm_buffer_used = pipe_buffer_filled_length(pipe);
        dprt("record over");
    } while (0);

    if (recorder_handle) {
        recorder_stop(recorder_handle);
        recorder_close(recorder_handle);
        recorder_handle = NULL;
    }
    if (recorder_buff) {
        free(recorder_buff);
        recorder_buff = NULL;
    }
    if (pipe) {
        pipe_buffer_close(pipe);
        pipe = NULL;
    }
    //重置flag
    *record_running = 0;
    dprt("%s", !ret ? "record_to_pcm success" : "record_to_pcm faild");
    return ret;
}

static void openai_audio_thread(void* thread_handle, void* user_data) {  // arg2: user data
    CHECK_RET_RETURN_NULL(!thread_handle, "thread_handle == NULL\n");
    CHECK_RET_RETURN_NULL(!user_data, "user_data == NULL\n");
    openai_recorder_ctx* ctx = (openai_recorder_ctx*)user_data;
    CHECK_RET_RETURN_NULL(!ctx->handle_chat, "ctx->handle_chat == NULL\n");

    uint8_t* pcm_buffer = NULL;
    uint8_t* wav_buffer = NULL;
    ctx->is_running = 1;
    do {
        pcm_buffer = (uint8_t*)malloc(RECORDER_BUF_LEN);
        CHECK_RET_BREAK(pcm_buffer == NULL, "pcm_buffer malloc fail");
        memset(pcm_buffer, 0, RECORDER_BUF_LEN);
        wav_buffer = (uint8_t*)malloc(RECORDER_BUF_LEN + sizeof(struct wav_header));
        CHECK_RET_BREAK(wav_buffer == NULL, "wav_buffer malloc fail");
        memset(wav_buffer, 0, RECORDER_BUF_LEN + sizeof(struct wav_header));

        int ret = -1;
        int used = 0;
        ctx->record_running = 0;
        dprt("ctx->record_running:%d", ctx->record_running);
        ret = record_to_pcm(16000, 1, 16, pcm_buffer, RECORDER_BUF_LEN, &used, &(ctx->record_running));
        CHECK_RET_BREAK(ret != 0, "record_to_pcm fail");
        dprt("ctx->record_running:%d", ctx->record_running);
        if (ctx->is_running != 1) { dprt("be asked to exit"); break; }
        ret = openai_pcm2wav(16000, 1, 16, pcm_buffer, used, wav_buffer, used + sizeof(struct wav_header));
        CHECK_RET_BREAK(ret != 0, "openai_pcm2wav fail");
        if (ctx->is_running != 1) { dprt("be asked to exit"); break; }

        request_audio_transcriptions_t content;
        api_defalut_userdata("audio_transcriptions", &content);
        content.buffer = wav_buffer;
        content.bufferlen = used + sizeof(struct wav_header);
        response_audio_transcriptions_t info;
        api_request("audio_transcriptions", &content, &info, &(ctx->is_running));
        audio_transcriptions_show(&info);
        if (ctx->is_running != 1) { dprt("be asked to exit"); break; }
        tts_player_write(ctx->handle_tts, info.text, strlen(info.text));
        if (ctx->is_running != 1) { dprt("be asked to exit"); break; }

        chat_write(ctx->handle_chat, info.text, strlen(info.text));
    } while (0);

    ctx->is_running = 0;
    if (pcm_buffer) { free(pcm_buffer); pcm_buffer = NULL; }
    if (wav_buffer) { free(wav_buffer); wav_buffer = NULL; }
}

void openai_audio_close(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    openai_recorder_ctx* ctx = (openai_recorder_ctx*)handle;

    openai_audio_stop(ctx);
    if (ctx->thread_handle) { hthread_close(ctx->thread_handle); ctx->thread_handle = NULL; }
    if (ctx->handle_tts) { tts_player_close(ctx->handle_tts); ctx->handle_tts = NULL; }
    if (ctx->handle_chat) { chat_close(ctx->handle_chat); ctx->handle_chat = NULL; }
    if (ctx->buffer_chat2tts) { pipe_buffer_close(ctx->buffer_chat2tts); ctx->buffer_chat2tts = NULL; }
    if (ctx->buffer_stt2chat) { pipe_buffer_close(ctx->buffer_stt2chat); ctx->buffer_stt2chat = NULL; }

    free(ctx);
}

void* openai_audio_open() {
    openai_recorder_ctx* ctx = NULL;
    do {
        ctx = (openai_recorder_ctx*)malloc(sizeof(openai_recorder_ctx));
        CHECK_RET_BREAK(!ctx, "malloc");
        memset(ctx, 0, sizeof(openai_recorder_ctx));

        ctx->buffer_stt2chat = pipe_buffer_open(1024 * 4);
        CHECK_RET_BREAK(!ctx->buffer_stt2chat, "pipe_buffer_open");
        ctx->buffer_chat2tts = pipe_buffer_open(1024 * 4);
        CHECK_RET_BREAK(!ctx->buffer_chat2tts, "pipe_buffer_open");
        ctx->handle_chat = chat_open(ctx->buffer_stt2chat, ctx->buffer_chat2tts);
        CHECK_RET_BREAK(!ctx->buffer_chat2tts, "chat_open");

        ctx->handle_tts = tts_player_open(ctx->buffer_chat2tts);
        CHECK_RET_BREAK(!ctx->handle_tts, "chat_open");

        hthread_attr_t attr = hthread_get_attr("openai_audio_thread", 64 * 1024, openai_audio_thread, ctx);
        ctx->thread_handle = hthread_open(&attr);
        CHECK_RET_BREAK(!ctx->thread_handle, "hthread_open");
        return ctx;
    } while (0);

    openai_audio_close(ctx);
    return NULL;
}

int openai_audio_start(void* handle) {
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    openai_recorder_ctx* ctx = (openai_recorder_ctx*)handle;
    CHECK_RET_RETURN(!ctx->thread_handle, -1, "thread_handle == NULL\n");
    CHECK_RET_RETURN(!ctx->handle_chat, -1, "handle_chat == NULL\n");
    iprt("openai_audio_start\n");
    tts_player_start(ctx->handle_tts);
    chat_start(ctx->handle_chat);
    hthread_start(ctx->thread_handle);
    return 0;
}

void openai_audio_stop(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    openai_recorder_ctx* ctx = (openai_recorder_ctx*)handle;
    CHECK_RET_RETURN_NULL(!ctx->thread_handle, "thread_handle == NULL\n");
    CHECK_RET_RETURN_NULL(!ctx->handle_chat, "handle_chat == NULL\n");
    iprt("openai_audio_stop\n");
    ctx->is_running = 0;
    hthread_stop(ctx->thread_handle);
    chat_stop(ctx->handle_chat);
    tts_player_stop(ctx->handle_tts);
}

void openai_audio_record_finish(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    openai_recorder_ctx* ctx = (openai_recorder_ctx*)handle;
    CHECK_RET_RETURN_NULL(!ctx->thread_handle, "thread_handle == NULL\n");
    ctx->record_running = 0;
}

static void* handle_openai = NULL;
void openai_stop() {
    openai_record_finish();
    if (handle_openai) {
        openai_audio_close(handle_openai);
        handle_openai = NULL;
    }
}

int openai_start() {
    openai_stop();

    api_set_proxy("192.168.3.231", 808);
    handle_openai = openai_audio_open();
    openai_audio_start(handle_openai);
    return 0;
}

int openai_record_finish() {
    if (handle_openai) { openai_audio_record_finish(handle_openai); }
    return 0;
}

int test_openai_audio(int argc, char* argv[]) {
    CHECK_RET_RETURN(argc < 2, -1, "input cmd,input start,record_finish or stop");
    api_set_proxy("192.168.3.231", 808);
    if (strcmp(argv[1], "start") == 0) {
        openai_start();
        return 0;
    }
    if (strcmp(argv[1], "stop") == 0) {
        openai_stop();
        return 0;
    }
    if (strcmp(argv[1], "record_finish") == 0) {
        openai_record_finish();
        return 0;
    }
    dprt("invalid cmd,input start,record_finish or stop");
    return -1;
}

#ifdef __cplusplus
}
#endif
