#include "tts_player.h"

#include <stdio.h>
#include <stdlib.h>

#include "cmsis_os.h"
#include "easy_thread.h"
#include "lplayer.h"
#include "openai_debug.h"
#include "pipe_buffer.h"
#include "url_encode.h"

#define TTS_TXT_MAX_LEN (256)

typedef struct {
    easy_thread_ctx_t* handle_thread;
    void* handle_pipe;
    tts_player_callback cb;
    void* cb_param;
    int player_is_playing;
} tts_player_ctx_t;

static char* openai_url_prefix =
    "https://zhiwei-tech.com/cgi-bin/ekho2.pl"
    "?cmd=SPEAK"
    "&voice=BaiduMandarinFemale"
    "&speedDelta=0"
    "&pitchDelta=0"
    "&volumeDelta=0"
    "&text=";

static tts_player_ctx_t* ctx_bak = NULL;

static int tts_player_on_complete_notify(void) {
    dprt("");
    tts_player_ctx_t* ctx = ctx_bak;
    if (ctx) { ctx->player_is_playing = 0; }
    return 0;
}

static char* get_url(char* txt, int txt_len) {
    char* txt_encode = NULL;  // 编码后的文本
    char* url = NULL;
    do {
        txt_encode = url_encode(txt, txt_len);
        CHECK_RET_BREAK(!txt_encode, "url_encode");

        int url_len = strlen(openai_url_prefix) + strlen(txt_encode) + 1;
        url = (char*)malloc(url_len);
        CHECK_RET_BREAK(!url, "malloc");
        snprintf(url, url_len, "%s%s", openai_url_prefix, txt_encode);
    } while (0);

    if (txt_encode) {
        free(txt_encode);
        txt_encode = NULL;
    }

    return url;
}

static int get_txt(tts_player_ctx_t* ctx, char* txt, int len, int* used) {
    int filled_len = pipe_buffer_filled_length(ctx->handle_pipe);
    if (filled_len <= 0) { return -1; }

    *used = 0;
    int want_read = filled_len;
    if (want_read > len) { want_read = len; }


    int ret = pipe_buffer_read(ctx->handle_pipe, (uint8_t*)txt, want_read);
    CHECK_RET_RETURN(ret < 0, -1, "pipe_buffer_read");

    *used = want_read;
    return 0;
}

static void tts_player_thread(void* thread_handle, void* user_data) {  // arg2: user data
    CHECK_RET_RETURN_NULL(!thread_handle, "thread_handle == NULL\n");
    CHECK_RET_RETURN_NULL(!user_data, "user_data == NULL\n");
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)user_data;

    char txt_buffer[TTS_TXT_MAX_LEN + 1] = {0};
    int txt_buffer_used = 0;
    int ret;
    while (easy_thread_is_running(thread_handle)) {
        memset(txt_buffer, 0, sizeof(txt_buffer));
        ret = get_txt(ctx, txt_buffer, TTS_TXT_MAX_LEN, &txt_buffer_used);
        if (ret < 0) {
            osDelay(10);
            continue;
        }

        char* url = NULL;
        lplayer_t* handle_player = NULL;

        do {
            prt_ls("txt:", txt_buffer, txt_buffer_used);
            url = get_url(txt_buffer, txt_buffer_used);
            CHECK_RET_BREAK(!url, "get_url");

            //prt_ls("url:", url, strlen(url));
            ctx->player_is_playing = 1;
            handle_player = lplayer_open_url(url);
            CHECK_RET_BREAK(!handle_player, "lplayer_open_url");

            lplayer_register_complete_notify(handle_player, tts_player_on_complete_notify);
            int ret = lplayer_play(handle_player);

            while (ctx->player_is_playing) {
                osDelay(10);
            }
        } while (0);
        if (handle_player) {
            lplayer_close(handle_player);
            handle_player = NULL;
        }
        if (url) {
            free(url);
            url = NULL;
        }
    }
}

void tts_player_stop(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "!handle");
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)handle;
    ctx->player_is_playing = 0;
    if (ctx->handle_thread) {
        easy_thread_stop(ctx->handle_thread);
        ctx->handle_thread = NULL;
    }
}

void tts_player_close(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "!handle");
    tts_player_stop(handle);
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)handle;

    if (ctx->handle_thread) {
        easy_thread_close(ctx->handle_thread);
        ctx->handle_thread = NULL;
    }
    if (ctx->handle_pipe) {
        pipe_buffer_close(ctx->handle_pipe);
        ctx->handle_pipe = NULL;
    }

    free(ctx);
    ctx_bak = NULL;
}

void* tts_player_open() {
    tts_player_ctx_t* ctx;
    do {
        ctx = (tts_player_ctx_t*)malloc(sizeof(tts_player_ctx_t));
        if (!ctx) {
            eprt("Err:malloc\n");
            break;
        }
        memset(ctx, 0, sizeof(tts_player_ctx_t));

        ctx->handle_pipe = pipe_buffer_open(1024 * 4);
        CHECK_RET_BREAK(!ctx->handle_pipe, "pipe_buffer_open");

        easy_thread_attr_t attr = easy_thread_get_attr("tts_player_thread", 32 * 1024, tts_player_thread, ctx);
        ctx->handle_thread = easy_thread_open(&attr);
        CHECK_RET_BREAK(!ctx->handle_thread, "easy_hread_open");

        ctx_bak = ctx;
        return ctx;
    } while (0);

    tts_player_close(ctx);
    return NULL;
}

int tts_player_start(void* handle) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)handle;
    easy_thread_start(ctx->handle_thread);
    return 0;
}

void tts_player_set_callback(void* handle, tts_player_callback cb, void* param) {
    CHECK_RET_RETURN_NULL(!handle, "!handle");
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)handle;
    ctx->cb = cb;
    ctx->cb_param = param;
}

int tts_player_write(void* handle, char* txt, int txt_len) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)handle;
    return pipe_buffer_write(ctx->handle_pipe, (uint8_t*)txt, txt_len);
}

int tts_player_is_playing(void* handle) {
    if(!handle) { return 0; }
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)handle;
    if(!ctx->handle_thread) { return 0; }
    return easy_thread_is_running(ctx->handle_thread);
}

static void* g_player_handle = NULL;
int tts_play(char* txt, int txt_len) {
    if (g_player_handle == NULL) {
        g_player_handle = tts_player_open();
        CHECK_RET_RETURN(!g_player_handle, -1, "tts_player_open");
        tts_player_start(g_player_handle);
    }
    tts_player_write(g_player_handle, txt, txt_len);
    return 0;
}

void tts_release() {
    if (g_player_handle) {
        tts_player_close(g_player_handle);
        g_player_handle = NULL;
    }
}

int tts_play_sync(char* txt, int txt_len) {
    // g_player_handle = tts_player_open();
    // CHECK_RET_RETURN(!g_player_handle, -1, "tts_player_open");
    // int ret = tts_player_start(g_player_handle);
    // if (ret < 0) {
    //     tts_player_close(g_player_handle);
    //     return -1;
    // }

    // tts_player_write(g_player_handle, txt, txt_len);

    // while(tts_player_is_playing(g_player_handle)) {
    //     osDelay(10);
    // }
    // tts_player_close(g_player_handle);
    // g_player_handle = NULL;
    return 0;
}

#if 0
#include "sink.h"
int test_tts_player_lplayer(int argc, char* argv[]) {
    sink_volume_set(100);
    // tts_play(argv[1], strlen(argv[1]));
    // tts_release();

    char* txt = "4月17日傍晚开始，虽然我国中东部很多地方还处在一片热气腾腾的氛围中";
    for(int i = 0; i < 10; i ++) {
        tts_play(txt, strlen(txt));
    }
    // tts_play_sync(txt, strlen(txt));

    // char* txt2 = "4月17日傍晚开始，虽然我国中东部很多地方还处在一片热气腾腾的氛围中,4月17日傍晚开始，虽然我国中东部很多地方还处在一片热气腾腾的氛围中";
    // tts_play_sync(txt2, strlen(txt2));
    return 0;
}
#endif
