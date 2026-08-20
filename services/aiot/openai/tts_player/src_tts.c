#include "src_tts.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "openai_debug.h"
#include "decoder.h"
#include "demuxer.h"
#include "event_listener.h"
#include "hthread.h"
#include "pipe_buffer.h"
#include "player_def.h"
#include "src.h"

typedef struct {
    char* url;

    event_listener_t event_listener;
    buff_queue_t* queue_data_to_decode;

    void* source;
    void* demuxer;
    void* decoder;
    void* sink;

    int is_complete;
} src_tts_ctx_t;

static void queue_data_to_decode_clear(buff_queue_t* queue_data_to_decode) {
    CHECK_RET_RETURN_NULL(!queue_data_to_decode, "queue_data_to_decode null\n");
    while (buff_queue_len(queue_data_to_decode) > 0) {
        uint32_t real = 0;
        frame_info_t *frame_info_ptr = NULL;
        buff_queue_front_and_dequeue(queue_data_to_decode, (uint8_t **)&frame_info_ptr, &real);
        if (frame_info_ptr && frame_info_ptr->frame_buffer) {
            free(frame_info_ptr->frame_buffer);
            frame_info_ptr->frame_buffer = NULL;
        }
        if (frame_info_ptr) {
            free(frame_info_ptr);
            frame_info_ptr = NULL;
        }
    }
}

static int on_media_info(void* handle, media_info_t* info) {
    dprt("sample_rate:%d channel:%d", info->sample_rate, info->channel);
    src_tts_ctx_t* ctx = (src_tts_ctx_t*)handle;
    ctx->decoder = decoder_open(ctx->sink, *info, ctx->queue_data_to_decode);
    if (ctx->decoder) {
        decoder_set_eventlistener(ctx->decoder, &ctx->event_listener);
        decoder_start(ctx->decoder);
    }

    if (ctx->demuxer) {
        demuxer_start(ctx->demuxer);
    }

    return 0;
}

static int on_event(void* handle, EVENT event, void* buffer, int len) {
    src_tts_ctx_t* ctx = (src_tts_ctx_t*)handle;
    if (event == EVENT_MEDIA_INFO) {
        dprt("EVENT_MEDIA_INFO");
        media_info_t* info = (media_info_t*)buffer;
        on_media_info(ctx, info);

    } else if (event == EVENT_COMPLETE) {
        dprt("EVENT_COMPLETE");
        // if (ctx->cb) {
        //     ctx->cb(CALLBACK_ON_COMPLETE,  NULL, 0, ctx->cb_param);
        // }
        ctx->is_complete = 1;
    } else if (event == EVENT_ERROR_SRC) {
        eprt("EVENT_ERROR_SRC");
        // if (ctx->cb) {
        //     ctx->cb(CALLBACK_ON_ERROR, NULL, 0, ctx->cb_param);
        // }
    }
    return 0;
}

void src_tts_close(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    src_tts_ctx_t* ctx = (src_tts_ctx_t*)handle;

    src_tts_stop(ctx);
    if (ctx->url) {
        free(ctx->url);
        ctx->url = NULL;
    }
    if (ctx->queue_data_to_decode) {
        buff_queue_close(ctx->queue_data_to_decode);
        ctx->queue_data_to_decode = NULL;
    }

    free(ctx);
}

void* src_tts_open(char* url, void* sink) {
    CHECK_RET_RETURN(!url, NULL, "!url");
    src_tts_ctx_t* ctx = NULL;
    do {
        ctx = (src_tts_ctx_t*)malloc(sizeof(src_tts_ctx_t));
        CHECK_RET_BREAK(!ctx, "malloc");
        memset(ctx, 0, sizeof(src_tts_ctx_t));

        ctx->url = strdup(url);
        CHECK_RET_BREAK(!ctx->url, "strdup url");

        ctx->event_listener.on_event = on_event;
        ctx->event_listener.param = ctx;
        ctx->queue_data_to_decode = buff_queue_open("src_tts_queue");

        ctx->sink = sink;

        return ctx;
    } while (0);

    src_tts_close(ctx);
    return NULL;
}

int src_tts_start(void* handle) {
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    src_tts_ctx_t* ctx = (src_tts_ctx_t*)handle;
    iprt("src_tts_start\n");

    ctx->source = src_open(ctx->url);
    if (ctx->source) {
        src_set_eventlistener(ctx->source, &ctx->event_listener);
    }
    ctx->demuxer = demuxer_open(ctx->source, &ctx->event_listener, ctx->queue_data_to_decode);
    if (ctx->demuxer) {
        demuxer_prepare(ctx->demuxer);
    }

    return 0;
}

void src_tts_stop(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    src_tts_ctx_t* ctx = (src_tts_ctx_t*)handle;
    iprt("src_tts_stop\n");

    if (ctx->decoder) {
        decoder_close(ctx->decoder);
        ctx->decoder = NULL;
    }

    if (ctx->demuxer) {
        demuxer_close(ctx->demuxer);
        ctx->demuxer = NULL;
    }

    if (ctx->source) {
        src_close(ctx->source);
        ctx->source = NULL;
    }

    dprt("wait src_tts_stop");
    while (1) {
        if (ctx->decoder == NULL && ctx->source == NULL && ctx->demuxer == NULL) {
            break;
        }
        delay_ms(10);
    }
    queue_data_to_decode_clear(ctx->queue_data_to_decode);
    dprt("success");
}

int src_tts_read(void* handle, uint8_t* buffer, int buffer_len, int* used, int* is_complete) {
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    src_tts_ctx_t* ctx = (src_tts_ctx_t*)handle;
    int ret = -1;
    *used = 0;
    *is_complete = ctx->is_complete;
    if (ctx->sink) {
        int want_read = buffer_len;
        int filled = pipe_buffer_filled_length(ctx->sink);
        if (filled < want_read) {
            want_read = filled;
        }
        *used = want_read;
        ret = pipe_buffer_read(ctx->sink, buffer, want_read);
    }
    return ret;
}

int src_tts_is_complete(void* handle) {
    int ret = 0;
    if (handle) {
        src_tts_ctx_t* ctx = (src_tts_ctx_t*)handle;
        ret = ctx->is_complete;
    }
    return ret;
}

#if 1
#include "sink.h"
static void* snd = NULL;
static int tts_play(char* url, void* buffer) {
    void* handle = src_tts_open(url, buffer);
    CHECK_RET_RETURN(!handle, -1, "src_tts_open");
    src_tts_start(handle);
    uint8_t read_buffer[1024] = {0};
    int all_count = 0;
    while (1) {
        memset(read_buffer, 0, sizeof(read_buffer));
        int used = 0;
        int is_complete = 0;
        int ret = src_tts_read(handle, read_buffer, sizeof(read_buffer), &used, &is_complete);
        if (ret < 0) {
            osDelay(10);
            continue;
        }
        if (used == 0) {
            if (is_complete == 1) {
                break;
            } else {
                osDelay(1000);
                continue;
            }
        }
        all_count += used;
        if (snd) {
            sink_write(snd, read_buffer, used);
        }
    }
    if (handle) {
        src_tts_close(handle);
        handle = NULL;
    }
    return 0;
}

int test_tts_src(int argc, char* argv[]) {
    char* url =
        "https://zhiwei-tech.com/cgi-bin/ekho2.pl"
        "?cmd=SPEAK"
        "&voice=BaiduMandarinFemale"
        "&speedDelta=0"
        "&pitchDelta=0"
        "&volumeDelta=0"
        "&text=%E9%BB%84%E6%98%93%E5%8B%87%E6%98%AF%E4%B8%80%E4%BD%8D%E5%8B%87"
        "%E6%95%A2%E7%9A%84%E6%BD%9C%E6%B0%B4%E6%89%93%E6%8D%9E%E6%89%8B%EF%BC"
        "%8C%E4%BB%96%E7%9A%84%E6%97%A5%E5%B8%B8%E5%B7%A5%E4%BD%9C%E6%98%AF%E5"
        "%9C%A8%E6%9D%AD%E5%B7%9E%E8%A5%BF%E6%B9%96%E4%B8%BA%E6%B8%B8%E5%AE%A2"
        "%E6%89%93%E6%8D%9E%E6%89%8B%E6%9C%BA%E5%92%8C%E8%B4%B5%E9%87%8D%E7%89"
        "%A9%E5%93%81%EF%BC%8C%E6%AF%8F%E5%A4%A9";
    snd = sink_open(16000, 1, 16);
    CHECK_RET_RETURN(!snd, -1, "sink_open");
    sink_volume_set(100);
    sink_start(snd);
    void* buffer = pipe_buffer_open(128 * 1024);
    CHECK_RET_RETURN(!buffer, -1, "pipe_buffer_open");

    tts_play(url, buffer);

    if (buffer) {
        pipe_buffer_close(buffer);
        buffer = NULL;
    }
    if (snd) {
        sink_close(snd);
        snd = NULL;
    }
    return 0;
}
#endif

#ifdef __cplusplus
}
#endif
