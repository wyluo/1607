#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "audio_source_api.h"
#include "hal_trace.h"
#include "recorder.h"

struct audio_pcm_ctx {
    void* handler;
    struct audio_config cfg;
    int pcm_frame_size;
    int pcm_ts;
};

#define RECORDER_SAMPLE_BITS            (16)
#define PTIME_MS                        (20)

static void audio_live_pcm_close(void* handler);
static void* audio_live_pcm_open(void* parameter)
{
    struct audio_config* cfg = (struct audio_config*)parameter;
    struct audio_pcm_ctx *ctx = (struct audio_pcm_ctx*)malloc(sizeof(struct audio_pcm_ctx));
    if(ctx == NULL) {
        return NULL;
    }
    do {
        ctx->cfg.sample_rates = cfg->sample_rates;
        ctx->cfg.channels = cfg->channels;
        int sencond_size = cfg->sample_rates * (RECORDER_SAMPLE_BITS / 8) * cfg->channels;
        ctx->pcm_frame_size = (sencond_size / 1000) * PTIME_MS;
        ctx->handler = recorder_open(cfg->sample_rates, cfg->channels);
        if(ctx->handler == NULL) {
            TRACE(0, "%s(%d)", __FUNCTION__, __LINE__);
            break;
        }
        recorder_start(ctx->handler);
        return (void*)ctx;
    } while(0);
    audio_live_pcm_close((void*)ctx);
    return NULL;
}

static void audio_live_pcm_close(void* handler)
{
    if(handler == NULL) {
        return;
    }
    struct audio_pcm_ctx *ctx = (struct audio_pcm_ctx *)handler;
    recorder_close(ctx->handler);
    free(ctx);
}

static int audio_live_pcm_read(void* handler, unsigned char* data, int size)
{
    if(handler == NULL) {
        TRACE(0, "%s(%d)", __FUNCTION__, __LINE__);
        return 0;
    }
    struct audio_pcm_ctx *ctx = (struct audio_pcm_ctx *)handler;
    int out_size = 0;
    int num = size / ctx->pcm_frame_size;
    ctx->pcm_ts = num * ctx->cfg.sample_rates * PTIME_MS;
    size = ctx->pcm_frame_size * num;
    // TRACE(0, "%s(%d) want:%d", __FUNCTION__, __LINE__, size);
    recorder_read(ctx->handler, data, size, (unsigned int*)&out_size);
    // TRACE(0, "%s(%d) read:%d", __FUNCTION__, __LINE__, out_size);
    return out_size;
}

static struct audio_capture_ops audio_live_ops = {
    .open = audio_live_pcm_open,
    .close = audio_live_pcm_close,
    .read = audio_live_pcm_read,
};

struct audio_capture_ops* get_audio_pcm_ops()
{
    return &audio_live_ops;
}