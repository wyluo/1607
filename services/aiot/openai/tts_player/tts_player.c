#include "tts_player.h"

#include <hthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include "openai_debug.h"
#include "pipe_buffer.h"
#include "sink.h"
#include "snd.h"
#include "src_tts.h"
#include "time_utils.h"
#include "url_encode.h"

#define TTS_TXT_MAX_LEN (96)

typedef struct {
    hthread_ctx_t* handle_src_thread;
    hthread_ctx_t* handle_sink_thread;

    void* buffer_in;
    void* buffer_out;

    tts_player_callback cb;
    void* cb_param;

    int is_playing;
} tts_player_ctx_t;

#define TTS_URL "https://zhiwei-tech.com/cgi-bin/ekho2.pl?cmd=SPEAK&%s&%s&%s&%s&text=%s"

//语音类型
static char* voice_type[] = {
    "BaiduMandarinFemale",
    "BaiduMandarinMale",
    "iflytek",
    "iflytekXiaomei",
    "EkhoMandarin",
    "EkhoCantonese",
};

static int voice=0;
static int speedDelta = 0;
static int pitchDelta = 0;
static int volumeDelta = 0;

int tts_player_set_type(int input){
    int loop_count = sizeof(voice_type) / sizeof(char*);
    if (input >= 0 && input < loop_count) {
        voice = input;
        return 0;
    }
    eprt("input error!0<=type<6");
    return -1;
}

static char* tts_player_get_type() {
    int type_max_len = 64;
    char* type = (char*)malloc(type_max_len);
    CHECK_RET_RETURN(!type, NULL, "malloc fail");
    memset(type, 0, type_max_len);
    snprintf(type, type_max_len, "voice=%s", voice_type[voice]);
    return type;
}

int tts_player_set_speed(int input){
    if (input >= 0 && input <= 100) {
        speedDelta = input;
        return 0;
    }
    eprt("input error!0<=speed<=100");
    return -1;
}

static char* tts_player_get_speed() {
    int speed_max_len = 32;
    char* speed = (char*)malloc(speed_max_len);
    CHECK_RET_RETURN(!speed, NULL, "malloc fail");
    memset(speed, 0, speed_max_len);
    snprintf(speed, speed_max_len, "speedDelta=%d", speedDelta);
    return speed;
}

int tts_player_set_pitch(int input) {
    speedDelta = input;
    return 0;
}

static char* tts_player_get_pitch() {
    int pitch_max_len = 32;
    char* pitch = (char*)malloc(pitch_max_len);
    CHECK_RET_RETURN(!pitch, NULL, "malloc fail");
    memset(pitch, 0, pitch_max_len);
    snprintf(pitch, pitch_max_len, "pitchDelta=%d", pitchDelta);
    return pitch;
}

int tts_player_set_volume(int input) {
    volumeDelta = input;
    return 0;
}

static char* tts_player_get_volume() {
    int volume_max_len = 32;
    char* volume = (char*)malloc(volume_max_len);
    CHECK_RET_RETURN(!volume, NULL, "malloc fail");
    memset(volume, 0, volume_max_len);
    snprintf(volume, volume_max_len, "volumeDelta=%d", volumeDelta);
    return volume;
}

static char* get_url(char* txt, int txt_len) {
    char* url = NULL;
    char* type = NULL;
    char* speed = NULL;
    char* pitch = NULL;
    char* volume = NULL;
    char* txt_encode = NULL;  // 编码后的文本
    do {
        type = tts_player_get_type();
        CHECK_RET_BREAK(!type, "tts_player_get_type");
        speed = tts_player_get_speed();
        CHECK_RET_BREAK(!speed, "tts_player_get_speed");
        pitch = tts_player_get_pitch();
        CHECK_RET_BREAK(!pitch, "tts_player_get_pitch");
        volume = tts_player_get_volume();
        CHECK_RET_BREAK(!volume, "tts_player_get_volume");
        txt_encode = url_encode(txt, txt_len);
        CHECK_RET_BREAK(!txt_encode, "url_encode");

        int url_len = strlen(TTS_URL) + strlen(type) + strlen(speed) +
                      strlen(pitch) + strlen(volume) + strlen(txt_encode) + 1;
        // dprt("url_len:%d\n",url_len);
        url = (char*)malloc(url_len);
        CHECK_RET_RETURN(!url, NULL, "malloc fail");
        memset(url, 0, url_len);
        snprintf(url, url_len, TTS_URL, type, speed, pitch, volume, txt_encode);
    } while (0);

    if (type) { free(type); type = NULL; }
    if (speed) { free(speed); speed = NULL; }
    if (pitch) { free(pitch); pitch = NULL; }
    if (volume) { free(volume); volume = NULL; }
    if (txt_encode) { free(txt_encode); txt_encode = NULL; }
    return url;
}

static int get_txt(tts_player_ctx_t* ctx, char* txt, int len, int* used) {
    *used = 0;
    int filled_len = pipe_buffer_filled_length(ctx->buffer_in);
    if (filled_len <= 0) { return 0; }

    int want_read = filled_len;
    if (want_read > len) { want_read = len; }

    dprt("filled_len:%d", pipe_buffer_filled_length(ctx->buffer_in));
    int ret = pipe_buffer_read(ctx->buffer_in, (uint8_t*)txt, want_read);
    CHECK_RET_RETURN(ret < 0, -1, "pipe_buffer_read");
    dprt("filled_len:%d", pipe_buffer_filled_length(ctx->buffer_in));
    *used = want_read;
    return 0;
}

static void tts_sink_thread(void* thread_handle, void* user_data) {  // arg2: user data
    CHECK_RET_RETURN_NULL(!thread_handle, "thread_handle == NULL\n");
    CHECK_RET_RETURN_NULL(!user_data, "user_data == NULL\n");
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)user_data;
    dprt("start");
    void* snd = NULL;
    sink_volume_set(100);
    uint8_t pcm[1024] = {0};
    while (hthread_is_running(thread_handle)) {
        if (ctx->buffer_out) {
            int want_read = sizeof(pcm);
            int filled = pipe_buffer_filled_length(ctx->buffer_out);
            if (filled <= 0) {
                if (snd) { sink_close(snd); snd = NULL; }
                delay_ms(2);
                continue;
            }

            if (snd == NULL) {
                snd = sink_open(16000, 1, 16);
                if (snd) { sink_start(snd); }
            }

            if (filled < want_read) { want_read = filled; }

            int ret = pipe_buffer_read(ctx->buffer_out, pcm, want_read);
            if (ret != 0) {
                eprt("pipe_buffer_read fail");
                delay_ms(2);
                continue;
            }
            if (snd) {
                sink_write(snd, pcm, want_read);
            }
        }
    }
    if (snd) { sink_close(snd); }
    dprt("exit");
}

static void tts_src_thread(void* thread_handle, void* user_data) {  // arg2: user data
    CHECK_RET_RETURN_NULL(!thread_handle, "thread_handle == NULL\n");
    CHECK_RET_RETURN_NULL(!user_data, "user_data == NULL\n");
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)user_data;
    dprt("start");
    char txt_buffer[TTS_TXT_MAX_LEN + 1] = {0};
    char chinese_buffer[6] = {0};/*UTF-8*/
    int txt_buffer_used = 0;
    int i=0,txt_buffer_offset = 0;

    while (hthread_is_running(thread_handle)) {
        ctx->is_playing = 0;
        //memset(txt_buffer, 0, sizeof(txt_buffer));
        if(txt_buffer_offset != 0){
            memcpy(txt_buffer, chinese_buffer, txt_buffer_offset);
        }
        int ret = get_txt(ctx, txt_buffer + txt_buffer_offset, TTS_TXT_MAX_LEN - txt_buffer_offset, &txt_buffer_used);
        if (ret != 0) {
            eprt("get_txt fail");
            delay_ms(10);
            continue;
        }

        if (txt_buffer_used == 0) {
            delay_ms(10);
            continue;
        }
        txt_buffer_used += txt_buffer_offset;
        txt_buffer_offset = 0;

        /*check chinese data len*/
        if((txt_buffer[txt_buffer_used-1] & 0x80) && (txt_buffer_used < 3)){
            memcpy(chinese_buffer, &txt_buffer[i], txt_buffer_used);
            txt_buffer_offset = txt_buffer_used;
            delay_ms(10);
            continue;
        }

        /*check chinese end data*/
        if(((txt_buffer[txt_buffer_used-1] & 0x80) && ((txt_buffer[txt_buffer_used - 3] & 0xE0) != 0xE0))){
            for(i = txt_buffer_used - 1; i > 0; i--)
                if((txt_buffer[i] & 0xE0) == 0xE0){
                    txt_buffer_offset = txt_buffer_used - i;
                    memcpy(chinese_buffer, &txt_buffer[i], txt_buffer_offset);
                    txt_buffer_used -= txt_buffer_offset;
                    break;
                }
        }

        /*split chinese data*/

        ctx->is_playing = 1;
        char* url = NULL;
        void* handle_player = NULL;
        do {
            prt_ls("txt:", txt_buffer, txt_buffer_used);
            url = get_url(txt_buffer, txt_buffer_used);
            CHECK_RET_BREAK(!url, "get_url");
            //TRACE(0, "=========================");
            //prt_ls("url:", url, strlen(url));
#if 1
            handle_player = src_tts_open(url, ctx->buffer_out);
            src_tts_start(handle_player);
            while (hthread_is_running(thread_handle)) {
                if (src_tts_is_complete(handle_player)) { break; }
                delay_ms(2);
            }
            if (handle_player) {
                src_tts_close(handle_player);
                handle_player = NULL;
            }
#endif
        } while (0);
        if (url) { free(url); url = NULL; }
    }
    ctx->is_playing = 0;
    dprt("exit");
}

void tts_player_stop(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "!handle");
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)handle;
    if (ctx->handle_src_thread) {
        hthread_stop(ctx->handle_src_thread);
    }
    if (ctx->handle_sink_thread) {
        hthread_stop(ctx->handle_sink_thread);
    }
}

void tts_player_close(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "!handle");
    tts_player_stop(handle);
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)handle;

    if (ctx->handle_src_thread) {
        hthread_close(ctx->handle_src_thread);
        ctx->handle_src_thread = NULL;
    }
    if (ctx->handle_sink_thread) {
        hthread_close(ctx->handle_sink_thread);
        ctx->handle_sink_thread = NULL;
    }
    if (ctx->buffer_out) {
        pipe_buffer_close(ctx->buffer_out);
        ctx->buffer_out = NULL;
    }

    free(ctx);
}

void* tts_player_open(void* buffer_in) {
    tts_player_ctx_t* ctx;
    do {
        ctx = (tts_player_ctx_t*)malloc(sizeof(tts_player_ctx_t));
        if (!ctx) {
            eprt("Err:malloc\n");
            break;
        }
        memset(ctx, 0, sizeof(tts_player_ctx_t));

        ctx->buffer_in = buffer_in;
        CHECK_RET_BREAK(!ctx->buffer_in, "pipe_buffer_open");

        ctx->buffer_out = pipe_buffer_open(128 * 1024);
        CHECK_RET_BREAK(!ctx->buffer_out, "pipe_buffer_open");

        hthread_attr_t attr = hthread_get_attr("tts_src_thread", 32 * 1024, tts_src_thread, ctx);
        ctx->handle_src_thread = hthread_open(&attr);
        CHECK_RET_BREAK(!ctx->handle_src_thread, "hthread_open");

        attr = hthread_get_attr("tts_sink_thread", 32 * 1024, tts_sink_thread, ctx);
        ctx->handle_sink_thread = hthread_open(&attr);
        CHECK_RET_BREAK(!ctx->handle_sink_thread, "hthread_open");

        return ctx;
    } while (0);

    tts_player_close(ctx);
    return NULL;
}

int tts_player_start(void* handle) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)handle;
    hthread_start(ctx->handle_src_thread);
    hthread_start(ctx->handle_sink_thread);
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
    return pipe_buffer_write_sync(ctx->buffer_in, (uint8_t*)txt, txt_len, 5000);
}

int tts_player_is_playing(void* handle) {
    if (!handle) { return 0; }
    tts_player_ctx_t* ctx = (tts_player_ctx_t*)handle;
    int buffer_in_filled = pipe_buffer_filled_length(ctx->buffer_in);
    int buffer_out_filled = pipe_buffer_filled_length(ctx->buffer_out);
    if (buffer_in_filled == 0 && buffer_out_filled == 0 && ctx->is_playing == 0) {
        return 0;
    } else {
        return 1;
    }
}

static void* g_player_handle = NULL;
static void* g_buffer_in = NULL;
int tts_play(char* txt, int txt_len) {
    if (g_player_handle == NULL) {
        g_buffer_in = pipe_buffer_open(1024 * 4);
        CHECK_RET_RETURN(!g_buffer_in, -1, "pipe_buffer_open");
        g_player_handle = tts_player_open(g_buffer_in);
        if (!g_player_handle) {
            pipe_buffer_close(g_buffer_in);
            eprt("Err:tts_player_open");
            return -1;
        }
        tts_player_start(g_player_handle);
    }
    return tts_player_write(g_player_handle, txt, txt_len);
}

void tts_release() {
    if (g_player_handle) { tts_player_close(g_player_handle); g_player_handle = NULL; }
    if (g_buffer_in) { pipe_buffer_close(g_buffer_in); g_buffer_in = NULL; }
}

int tts_wait_complete() {
    CHECK_RET_RETURN(!g_player_handle, -1, "g_player_handle");
    while(1) {
        int is_playing = tts_player_is_playing(g_player_handle);
        if (is_playing == 0) { break;}
        delay_ms(2);
    }
    return 0;
}

int tts_play_sync(char* txt, int txt_len) {
    tts_play(txt, txt_len);
    tts_wait_complete();
    return 0;
}

#include "sink.h"
int test_tts_player(int argc, char* argv[]) {
#if 1
    char* txt =
        "黄易勇是一位勇敢的潜水打捞手，他的日常工作是在杭州西湖为游客打捞手机和贵重物品，"
        "每天可以接到2-3单订单，每单订单价值在1500元到2000元之间，这意味着他一天可以赚取近一万元的收入。"
        "在五一长假期间，西湖游客流量增加，黄易勇的订单数量也相应增加，每天可以接到5-6单订单，日赚近一万元。"
        "这个事件引起了广泛关注，有人对打捞费太贵表示质疑，"
        "而黄易勇则表示这是一项高风险行业，需要专业技能和投入巨大的设备。"
        "从打捞师的角度来看，这项工作确实需要成本。"
        "潜水打捞不仅需要耗费大量的时间和精力，而且还需要专业的技能和设备。"
        "在黄易勇的工作中，如果设备没有足够的保障，其生命和健康会受到极大的威胁。"
        "除了成本之外，这项工作也存在着高风险，因此黄易勇和其他潜水打捞师往往要支付高额的保险费。"
        "从游客的角度来看，如果手机掉入西湖的深水区，可能需要花费大量的时间和精力来寻找和捞回手机。"
        "此外，游客们可能会面临失去手机和贵重物品的风险，这也是一个巨大的成本。"
        "在这种情况下，如果游客需要支付一定的费用，他们将获得专业的照顾和及时的救援服务。"
        "此外，我们还应该看到黄易勇所背负的家庭责任。"
        "在他的老家，有妻子和5个孩子。"
        "他们需要黄易勇为他们提供生活费用，这是黄易勇日常工作的一个重要动力。"
        "在这种情况下，我们应该更理解和尊重潜水打捞师黄易勇所做出的努力。"
        "因此，对于这个事件，我们应该有一个更全面的考虑。"
        "从打捞师的角度来看，这项工作确实需要成本和高风险，打捞费也应该根据实际情况做出相应的调整。"
        "从游客的角度来看，如果希望获得专业的帮助，他们也应该承担一定的成本。"
        "最重要的是，我们应该更理解和尊重黄易勇所做出的努力，"
        "他为了家庭责任而勇敢地面对高风险行业，在工作中付出了大量时间和精力。来源 |综合钱江晚报";
#endif
    // char* txt = "黄易勇是一位勇敢的潜水打捞手，他的日常工作是在杭州西湖为游客打捞手机和贵重物品，";
    tts_play(txt, strlen(txt));
    tts_wait_complete();
    tts_release();
    return 0;
}