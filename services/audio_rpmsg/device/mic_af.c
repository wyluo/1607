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
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "cmsis_os.h"
#include "audioflinger.h"

#include "hal_timer.h"
#include "hal_trace.h"
#include "tgt_hardware.h"
#include "mic_af.h"
#include "inner_debug.h"
#include "xthread.h"

#define SND_SAMPLE_RATE                 48000
#define SND_SAMPLE_SIZE                 2
#define SND_CAPTURE_CHAN                2
#define CAPTURE_FRAME_NUM               2
#define RATE_TO_SIZE(n)                 (((n) + (1000 - 1)) / 1000)
#define SND_CAPTURE_FRAME_SIZE          (RATE_TO_SIZE(SND_SAMPLE_RATE) * SND_SAMPLE_SIZE * SND_CAPTURE_CHAN)
#define SND_UP_ALIGN(val, exp)          (((val) + ((exp)-1)) / (exp) * (exp))
#define ALIGN_N                         (16)
#define CAPTURE_SIZE                    SND_UP_ALIGN(SND_CAPTURE_FRAME_SIZE *CAPTURE_FRAME_NUM, ALIGN_N)
#define ALIGNED4                        ALIGNED(4)
#ifndef CAPTURE_AUD_STREAM_CODEC
#define CAPTURE_AUD_STREAM_CODEC        AUD_STREAM_USE_INT_CODEC
#endif
#ifndef CAPTURE_AF_STREAM_ID
#define CAPTURE_AF_STREAM_ID            AUD_STREAM_ID_0
#endif
#ifndef CAPTURE_AF_VOL
#define CAPTURE_AF_VOL                  (12)
#endif

static uint8_t ALIGNED4 snd_capture_buf[CAPTURE_SIZE];

struct lock_s {
    int inited;
    PTHREAD_MUTEX_T mutex;
};

typedef struct {
    int status;
    int sample_rate;
    int channel;
    int bits;
    int dma_size;
    int device_id;
    struct lock_s lock;
} mic_af_dev;

char *CAPTURE_STATUS_DESC[] = {
    "CAPTURE_STATUS_IDLE",
    "CAPTURE_STATUS_OPEN",
    "CAPTURE_STATUS_START",
    "CAPTURE_STATUS_STOP"};

struct capture_handler_func {
    void *user_data;
    mic_af_cb_t cb;
};

#define MAX_CALLBACK_NUM (4)
static struct capture_handler_func cap_funs[MAX_CALLBACK_NUM] = {0};
static mic_af_stream_cfg_cb_t user_stream_cfg_func = NULL;
static mic_af_dev capture_dev = {.status = CAPTURE_STATUS_IDLE};

#if defined(CHIP_BEST2009)
static const int channal_maps[9] = {
    0,
    AUD_CHANNEL_MAP_CH0,
    (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH4)};
#elif defined(CHIP_BEST2003)
static const int channal_maps[9] = {
    0,
    AUD_CHANNEL_MAP_CH2,
    (AUD_CHANNEL_MAP_CH2 | AUD_CHANNEL_MAP_CH4)};
#else
static const int channal_maps[9] = {0};
#endif

static int mic_lock_init(struct lock_s *lock)
{
    if (!lock) {
        return -1;
    }
    if (lock->inited) {
        return 0;
    }
    PTHREAD_MUTEX_INIT(&lock->mutex, NULL);
    lock->inited = 1;
    return 0;
}

static int mic_lock(struct lock_s *lock)
{
    if (!lock) {
        return -1;
    }
    if (!lock->inited) {
        mic_lock_init(lock);
    }
    PTHREAD_MUTEX_LOCK(&lock->mutex);
    return 0;
}

static int mic_unlock(struct lock_s *lock)
{
    if (!lock) {
        return -1;
    }
    if (!lock->inited) {
        return -1;
    }
    PTHREAD_MUTEX_UNLOCK(&lock->mutex);
    return 0;
}

static void mic_lock_deinit(struct lock_s *lock)
{
    if (!lock) {
        return;
    }
    if (!lock->inited) {
        return;
    }
    PTHREAD_MUTEX_DESTROY(&lock->mutex);
    lock->inited = 0;
}

void mic_af_set_stream_cfg_callback(mic_af_stream_cfg_cb_t cb)
{
    user_stream_cfg_func = cb;
}

void mic_af_register_output_callback(mic_af_cb_t cb, void *user_data)
{
    if (!cb) {
        return;
    }
    int i;
    for (i = 0; i < MAX_CALLBACK_NUM; i++) {
        if (cap_funs[i].cb == cb && cap_funs[i].user_data == user_data) {
            return;
        }
    }
    for (i = 0; i < MAX_CALLBACK_NUM; i++) {
        if (cap_funs[i].cb == NULL) {
            cap_funs[i].cb = cb;
            cap_funs[i].user_data = user_data;
            return;
        }
    }
    // This is error.
}

void mic_af_unregister_output_callback(mic_af_cb_t cb, void *user_data)
{
    if (!cb) {
        return;
    }
    int i;
    for (i = 0; i < MAX_CALLBACK_NUM; i++) {
        if (cap_funs[i].cb == cb && cap_funs[i].user_data) {
            cap_funs[i].cb = NULL;
            cap_funs[i].user_data = NULL;
        }
    }
}

static uint32_t snd_data_capture(uint8_t *buf, uint32_t len)
{
    int i = 0;
    for (i = 0; i < MAX_CALLBACK_NUM; i++) {
        if (cap_funs[i].cb) {
            cap_funs[i].cb(buf, len, cap_funs[i].user_data);
        }
    }
    return 0;
}

static struct AF_STREAM_CONFIG_T get_stream_default_cfg(int sample_rate, int channel, int bits)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    memset(&stream_cfg, 0, sizeof(stream_cfg));
    memset(snd_capture_buf, 0, sizeof(snd_capture_buf));
    stream_cfg.bits = bits;
    stream_cfg.channel_num = channel;
    stream_cfg.sample_rate = sample_rate;
    stream_cfg.device = CAPTURE_AUD_STREAM_CODEC;
    stream_cfg.vol = CAPTURE_AF_VOL;
    stream_cfg.handler = snd_data_capture;
    stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
    stream_cfg.data_ptr = snd_capture_buf;
    stream_cfg.data_size = sizeof(snd_capture_buf);
    stream_cfg.channel_map = channal_maps[channel];
    return stream_cfg;
}

static int mic_af_check_stream_cfg_invalid(struct AF_STREAM_CONFIG_T *stream_cfg)
{
    CHECK_RET_RETURN(stream_cfg->channel_num < 0, -1, "channel_num = %d error.", stream_cfg->channel_num);
    CHECK_RET_RETURN(stream_cfg->channel_num > 8, -1, "channel_num = %d error.", stream_cfg->channel_num);
    CHECK_RET_RETURN(stream_cfg->data_ptr == NULL, -1, "no memory");
    CHECK_RET_RETURN(stream_cfg->device != AUD_STREAM_USE_INT_CODEC, -1, "codec = %d error.", stream_cfg->device);
    CHECK_RET_RETURN(stream_cfg->io_path != AUD_INPUT_PATH_MAINMIC && stream_cfg->io_path != AUD_IO_PATH_NULL, -1,
                     "io path = %d error.", stream_cfg->io_path);
    return 0;
}

static void mic_af_state(mic_af_dev *dev, int status)
{
    dev->status = status;
    dprt("%s", CAPTURE_STATUS_DESC[dev->status]);
}

int mic_af_open(int sample_rate, int channels, int sample_bits)
{
    CHECK_RET_RETURN(sample_rate < 0, -1, "sample_rate = %d error", sample_rate);
    CHECK_RET_RETURN(channels < 0, -1, "channel = %d error", channels);
    CHECK_RET_RETURN(channels > 8, -1, "channel = %d error", channels);
    CHECK_RET_RETURN(sample_bits < 0, -1, "bits = %d error", sample_bits);
    CHECK_RET_RETURN(capture_dev.status != CAPTURE_STATUS_IDLE, -1, "capture dev status error[%d]!!", capture_dev.status);
    mic_lock_init(&capture_dev.lock);
    do {
        mic_lock(&capture_dev.lock);
        struct AF_STREAM_CONFIG_T stream_cfg = get_stream_default_cfg(sample_rate, channels, sample_bits);
        if (user_stream_cfg_func) {
            user_stream_cfg_func(&stream_cfg);
        }
        int ret = mic_af_check_stream_cfg_invalid(&stream_cfg);
        CHECK_RET_BREAK(ret < 0, "af stream cfg error");
        capture_dev.bits = sample_bits;
        capture_dev.channel = channels;
        capture_dev.sample_rate = sample_rate;
        capture_dev.device_id = CAPTURE_AF_STREAM_ID;
        ret = af_stream_open(capture_dev.device_id, AUD_STREAM_CAPTURE, &stream_cfg);
        CHECK_RET_BREAK(ret < 0, "af_stream_open error");
        mic_af_state(&capture_dev, CAPTURE_STATUS_OPEN);
        mic_unlock(&capture_dev.lock);
        return 0;
    } while (0);
    af_stream_close(capture_dev.device_id, AUD_STREAM_CAPTURE);
    mic_unlock(&capture_dev.lock);
    mic_lock_deinit(&capture_dev.lock);
    return -1;
}

int mic_af_start(void)
{
    mic_lock(&capture_dev.lock);
    do {
        CHECK_RET_BREAK(capture_dev.status != CAPTURE_STATUS_OPEN, "capture dev status error[%d]!!", capture_dev.status);
        int ret = af_stream_start(capture_dev.device_id, AUD_STREAM_CAPTURE);
        CHECK_RET_BREAK(ret < 0, "af_stream_start error");
        mic_af_state(&capture_dev, CAPTURE_STATUS_START);
        mic_unlock(&capture_dev.lock);
        return 0;
    } while (0);
    mic_unlock(&capture_dev.lock);
    return -1;
}

void mic_af_stop(void)
{
    mic_lock(&capture_dev.lock);
    do {
        if (capture_dev.status == CAPTURE_STATUS_IDLE) {
            break;
        }
        if (capture_dev.status != CAPTURE_STATUS_START) {
            break;
        }
        mic_af_state(&capture_dev, CAPTURE_STATUS_STOP);
        af_stream_stop(capture_dev.device_id, AUD_STREAM_CAPTURE);
    } while (0);
    mic_unlock(&capture_dev.lock);
}

void mic_af_close(void)
{
    mic_lock(&capture_dev.lock);
    do {
        if (capture_dev.status == CAPTURE_STATUS_IDLE) {
            break;
        }
        if (capture_dev.status == CAPTURE_STATUS_START) {
            mic_af_stop();
        }
        if (capture_dev.status == CAPTURE_STATUS_STOP) {
            af_stream_close(capture_dev.device_id, AUD_STREAM_CAPTURE);
        }
        memset(&capture_dev, 0, sizeof(mic_af_dev));
        mic_af_state(&capture_dev, CAPTURE_STATUS_IDLE);
    } while (0);
    mic_unlock(&capture_dev.lock);
    mic_lock_deinit(&capture_dev.lock);
    return;
}

void mic_af_reset(void)
{
    mic_af_close();
}

int mic_af_status(void)
{
    return capture_dev.status;
}
