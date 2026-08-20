/*
* Copyright 2015-2024 BES.
* All rights reserved. All unpublished rights reserved.
*
* No part of this work may be used or reproduced in any form or by any
* means, or stored in a database or retrieval system, without prior written
* permission of BES.
*
* Use of this work is governed by a license granted by BES.
* This work contains confidential and proprietary information of
* BES. which is protected by copyright, trade secret,
* trademark and other intellectual property rights.
*
* Date: 2024-01-19
*/

#include <stdio.h>
#include "speaker_af.h"
#include <stdlib.h>
#include <string.h>

#include "audioflinger.h"
#include "hal_trace.h"
#include "hal_location.h"
#include "xthread.h"
#include "xpipe_buffer.h"
#include "cmsis_os.h"
#include "inner_debug.h"
#include "xmemory.h"

#ifdef __AUDIO_SPECTRUM__
#include "heap_api.h"
#include "audio_spectrum.h"
#endif
#ifdef ALSA_RESAMPLE_PROCESS_EN
#include "alsa_extra.h"
#endif
//
#define SINK_AF_FRAME_MAX_PAYLOAD_LEN       (3840*4) //  [192000 * 2 * 4 * (10 / 1000)]
#define SINK_AF_I2S_DMA_INTERNAL            (16) // ms
#define SINK_AF_DAC_DMA_INTERNAL            (10) // ms
#define SINK_AF_DMA_BUFFER_FRAME_COUNT      (2)
#define SINK_AF_QUEUE_BUFFER_FRAME_COUNT    (6)
#define SINK_AF_STREAM_ID                   AUD_STREAM_ID_0
#define SINK_AF_DMA_BUFFER_SIZE             (SINK_AF_FRAME_MAX_PAYLOAD_LEN * SINK_AF_DMA_BUFFER_FRAME_COUNT)
#define SINK_AF_QUEUE_BUFFER_SIZE           (SINK_AF_FRAME_MAX_PAYLOAD_LEN * SINK_AF_QUEUE_BUFFER_FRAME_COUNT)

static SRAM_BSS_LOC uint8_t speaker_af_dma_buffer[SINK_AF_DMA_BUFFER_SIZE] __attribute__((aligned(4)));
static SRAM_BSS_LOC uint8_t speaker_af_queue_buffer[SINK_AF_QUEUE_BUFFER_SIZE] __attribute__((aligned(4)));
static int soft_volume_disable = 0;
static int speaker_af_volume_level = 8;  // 0~16

#ifdef ALSA_RESAMPLE_PROCESS_EN
extern int alsa_resample_process(alsa_resample_t *resample, uint8_t **in_out_data, uint32_t *in_out_len);
extern int alsa_resample_process_close(alsa_resample_t *resample);
extern alsa_resample_t *alsa_resample_process_open(uint8_t channels, uint8_t bits, uint32_t sample_rate_src, uint32_t sample_rate_dst);
alsa_resample_t *af_resample = NULL;
#endif

typedef enum {
    SINK_STATE_IDLE = 0,
    SINK_STATE_OPEN,
    SINK_STATE_START,
    SINK_STATE_STOP
} SINK_STATE_T;

char* SINK_STATE_DESC[] = {
    "SINK_STATE_IDLE",
    "SINK_STATE_OPEN",
    "SINK_STATE_START",
    "SINK_STATE_STOP"
};

typedef struct {
    void* queue_buffer;
    xpthread_mutex_t mutex;
    xpthread_cond_t cond;
    int af_stream_id;
    SINK_STATE_T state;
    int frame_size;
    int queue_size;
    int dma_size;
} speaker_af_ctx;

static speaker_af_ctx* ctx_bak = NULL; // for dma callback

static enum AUD_STREAM_USE_DEVICE_T g_device_config = AUD_STREAM_USE_INT_CODEC;
static int speaker_af_dma_interval = SINK_AF_DAC_DMA_INTERNAL;

void sink_playback_device_config(enum AUD_STREAM_USE_DEVICE_T device)
{
    if (device > AUD_STREAM_USE_DEVICE_NULL && device <= AUD_STREAM_USE_MC)
        g_device_config = device;

    if (g_device_config == AUD_STREAM_USE_INT_CODEC) {
        speaker_af_dma_interval = SINK_AF_DAC_DMA_INTERNAL;
    }
}

static void sink_set_state(speaker_af_ctx* ctx, SINK_STATE_T state)
{
    ctx->state = state;
    dprt("%s", SINK_STATE_DESC[ctx->state]);
}

static uint32_t playback_callback(uint8_t *buf, uint32_t len)
{
    CHECK_RET_RETURN(!ctx_bak, 0, "!ctx_bak");
    speaker_af_ctx* ctx = ctx_bak;
    uint32_t real = 0;
    xpthread_mutex_lock(&ctx->mutex);
    int filled = xpipe_buffer_filled_length(ctx->queue_buffer);
    if (filled >= len) {
        real = len;
        xpipe_buffer_read(ctx->queue_buffer, buf, real);
    } else {
        memset(buf, 0, len);
        real = len;
    }
#ifdef __AUDIO_SPECTRUM__
    audio_spectrum_run(buf, len);
#endif
    xpthread_mutex_unlock(&ctx->mutex);
    xpthread_cond_signal(&ctx->cond);
    return real;
}

static struct AF_STREAM_CONFIG_T get_stream_cfg(speaker_af_ctx* ctx, int sample_rate, int channel,int bits)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    memset(&stream_cfg, 0, sizeof(stream_cfg));
    memset(speaker_af_dma_buffer, 0, sizeof(speaker_af_dma_buffer));

    ctx->frame_size = sample_rate * channel * ((bits+7)/8) * speaker_af_dma_interval / 1000;
    ctx->queue_size = ctx->frame_size * SINK_AF_QUEUE_BUFFER_FRAME_COUNT;
    ctx->dma_size = ctx->frame_size * SINK_AF_DMA_BUFFER_FRAME_COUNT / 32 * 32;
    ctx->af_stream_id = SINK_AF_STREAM_ID;

    if (g_device_config >= AUD_STREAM_USE_I2S0_MASTER && g_device_config <= AUD_STREAM_USE_I2S1_SLAVE) {
        stream_cfg.device =  g_device_config;
        stream_cfg.io_path = AUD_IO_PATH_NULL;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1);
    } else if (g_device_config == AUD_STREAM_USE_INT_CODEC) {
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
    } else {
        dprt("af device config error ... ");
    }

    stream_cfg.channel_num = channel;
    stream_cfg.sample_rate = sample_rate;
    stream_cfg.bits = bits;
    stream_cfg.handler = playback_callback;
    stream_cfg.data_ptr = speaker_af_dma_buffer;
    stream_cfg.data_size = ctx->dma_size;
    if (soft_volume_disable == 1) {
        stream_cfg.vol = speaker_af_volume_level;
        dprt("speaker_af_volume_level %d", speaker_af_volume_level);
    } else {
        stream_cfg.vol = 16;
    }

    dprt("frame_size %d", ctx->frame_size);
    dprt("queue_size %d", ctx->queue_size);
    dprt("dma_size %d", ctx->dma_size);
    return stream_cfg;
}

void speaker_af_stop(void* handle)
{
    if (!handle) return;
    speaker_af_ctx* ctx = (speaker_af_ctx*)handle;

    xpthread_mutex_lock(&ctx->mutex);
    if (ctx->state != SINK_STATE_START) {
        xpthread_mutex_unlock(&ctx->mutex);
        return;
    }
    af_stream_stop(ctx->af_stream_id, AUD_STREAM_PLAYBACK);
    sink_set_state(ctx, SINK_STATE_STOP);
    xpthread_mutex_unlock(&ctx->mutex);
}

void speaker_af_close(void* handle)
{
    if (!handle) return;
    speaker_af_ctx* ctx = (speaker_af_ctx*)handle;
    speaker_af_stop(ctx);

    xpthread_mutex_lock(&ctx->mutex);
#ifdef __AUDIO_SPECTRUM__
   audio_spectrum_close();
#endif
    af_stream_close(ctx->af_stream_id, AUD_STREAM_PLAYBACK);
#ifdef ALSA_RESAMPLE_PROCESS_EN
    alsa_resample_process_close(af_resample);
#endif
    if(ctx->queue_buffer) { xpipe_buffer_close(ctx->queue_buffer); ctx->queue_buffer = NULL; }
    xpthread_cond_destroy(&ctx->cond);
    xpthread_mutex_unlock(&ctx->mutex);

    if(ctx->mutex) { xpthread_mutex_destroy(&ctx->mutex); ctx->mutex = NULL; }
    xmemory_free(ctx);
    ctx_bak = NULL;
}

void* speaker_af_open(unsigned int sample_rate, int channel, int format_size)
{
    speaker_af_ctx* ctx;
    do {
        ctx = (speaker_af_ctx *)xmemory_malloc(sizeof(speaker_af_ctx));
        if (!ctx) {
            eprt("Err:xmemory_malloc\n");
            break;
        }
        memset(ctx, 0, sizeof(speaker_af_ctx));
        int ret;
        ret = xpthread_mutex_init(&ctx->mutex, NULL);
        CHECK_RET_BREAK(ret < 0, "xpthread_mutex_init");
        ret = xpthread_cond_init(&ctx->cond, NULL);
        CHECK_RET_BREAK(ret < 0, "xpthread_cond_init");
#ifdef ALSA_RESAMPLE_PROCESS_EN
        af_resample = alsa_resample_process_open(2, 16, sample_rate, 48000);
        sample_rate = 48000;
#endif
        af_set_priority(AF_USER_WIFI, osPriorityHigh);
        struct AF_STREAM_CONFIG_T stream_cfg = get_stream_cfg(ctx, sample_rate, channel, format_size);
        ret = af_stream_open(ctx->af_stream_id, AUD_STREAM_PLAYBACK, &stream_cfg);
        CHECK_RET_BREAK(ret < 0, "af_stream_open");
#ifdef __AUDIO_SPECTRUM__
        syspool_init();
        audio_spectrum_open(stream_cfg.sample_rate, stream_cfg.bits, stream_cfg.channel_num);
#endif
        memset(speaker_af_queue_buffer, 0, sizeof(speaker_af_queue_buffer));
        ctx->queue_buffer = xpipe_buffer_open2(ctx->queue_size, speaker_af_queue_buffer);
        CHECK_RET_BREAK(!ctx->queue_buffer, "xpipe_buffer_open");

        sink_set_state(ctx, SINK_STATE_OPEN);

        ctx_bak = ctx;
        return ctx;
    } while(0);

    speaker_af_close(ctx);
    return NULL;
}

int speaker_af_start(void* handle)
{
    if (!handle) return -1;
    speaker_af_ctx* ctx = (speaker_af_ctx*)handle;
    xpthread_mutex_lock(&ctx->mutex);

    if (ctx->state != SINK_STATE_OPEN) {
        xpthread_mutex_unlock(&ctx->mutex);
        return -1;
    }

    af_stream_start(ctx->af_stream_id, AUD_STREAM_PLAYBACK);
    sink_set_state(ctx, SINK_STATE_START);
    xpthread_mutex_unlock(&ctx->mutex);
    return 0;
}

int speaker_af_write(void* handle, unsigned char* buffer, int buffer_size)
{
    CHECK_RET_RETURN(!handle, -1, "handle == NULL");
    speaker_af_ctx* ctx = (speaker_af_ctx*)handle;
    CHECK_RET_RETURN(buffer_size > sizeof(speaker_af_queue_buffer), -1, "buffer is not enough");
    CHECK_RET_RETURN(!ctx->queue_buffer, -1, "!ctx->queue_buffer");
    int ret = 0;
    struct ctimespec timeout;
    timeout.tv_sec = 1;
    timeout.tv_nsec = 0;
    xpthread_mutex_lock(&ctx->mutex);
#ifdef ALSA_RESAMPLE_PROCESS_EN
    alsa_resample_process(af_resample, &buffer, &buffer_size);
#endif
    while(1) {
        if (ctx->state != SINK_STATE_START) { break; }
        int available_length = xpipe_buffer_available_length(ctx->queue_buffer);
        if (available_length >= buffer_size) { break; }
        xpthread_cond_timedwait(&ctx->cond, &ctx->mutex, &timeout);
    }

    ret = xpipe_buffer_write(ctx->queue_buffer, buffer, buffer_size);
    if (ret != 0) { ret = -1; }
    xpthread_mutex_unlock(&ctx->mutex);
    return ret;
}

int speaker_af_volume_get(int* get_vol)
{
    int ret = 0;
    uint8_t old_vol;
    ret = af_stream_get_vol(SINK_AF_STREAM_ID, AUD_STREAM_PLAYBACK, &old_vol, false);
    if (ret == 0) {
        *get_vol = old_vol;
        TRACE(0, "get vol = %d", old_vol);
    }

    return 0;
}

void speaker_af_volume_set(uint8_t set_vol)
{
    CHECK_RET_RETURN_NULL(set_vol > 16, "vol is error");

    TRACE(0, "speaker set_vol = %d", set_vol);
    af_stream_set_vol(SINK_AF_STREAM_ID, AUD_STREAM_PLAYBACK, set_vol);

    return ;
}

int speaker_af_volume_level_get(int* get_level)
{
    CHECK_RET_RETURN(!get_level, -1, "!get_level");
    (*get_level) = speaker_af_volume_level;
    return 0;
}

int speaker_af_volume_level_set(int set_level)
{
    speaker_af_volume_level = set_level;
    return 0;
}

int speaker_af_disable_soft_volume(int disable)
{
    CHECK_RET_RETURN(disable != 0 && disable != 1, -1, "disable invalid");

    soft_volume_disable = disable;
    dprt("sink af soft volume disable: %d", soft_volume_disable);
    return 0;
}
#if 0
sink_op_t speaker_af_op = {
    .name = "af",
    .open = speaker_af_open,
    .close = speaker_af_close,
    .write = speaker_af_write,
    .start = speaker_af_start,
    .stop = speaker_af_stop,
    .pause = NULL,
    .resume = NULL,
    .volume_get = speaker_af_volume_get,
    .volume_set = speaker_af_volume_set,
    .volume_level_get = speaker_af_volume_level_get,
    .volume_level_set = speaker_af_volume_level_set,
    .disable_soft_volume = speaker_af_disable_soft_volume
};
#endif
