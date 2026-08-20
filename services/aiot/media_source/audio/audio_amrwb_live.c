/*
* Copyright 2015-2023 BES.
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
* Author: jianchen@bestechnic.com
* Date: 2023-05-06
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "hal_trace.h"
#include "hal_timer.h"

#include "recorder.h"
#include "audio_amrwb_encode.h"
#include "audio_recorder.h"
#include "cmsis_os2.h"
#include "pipe_buffer.h"
#include "audio_source_api.h"
#include "media_log.h"

struct audio_amrwb_ctx {
    void* handler;
    void* encoder;
    void* fifo;
    struct audio_config cfg;
    int amr_count;
};

#define AMR_SAMPLE_REATES               (16000)
#define AMR_SMAPLE_CHANNEL              (1)

#define RECORDER_SAMPLE_BITS            (16)
#define PTIME_MS                        (20)

#define FRAME_SIZE_20MS                 (640)
#define AMR_MAX_SIZE                    (68)

/*
    AMR-WB 16000/16/1
    20ms =  640 bytes.
*/

static void audio_pcm_input(unsigned char* pcm, int size, void* user_data)
{
    if(user_data == NULL) {
        DBG_LOG_E("no context");
        return;
    }

    struct audio_amrwb_ctx* ctx = (struct audio_amrwb_ctx*)user_data;
    int remain_size = pipe_buffer_available_length(ctx->fifo);
    if(remain_size < AMR_MAX_SIZE) {
        return;
    }

    uint8_t amr[AMR_MAX_SIZE] = {0};
    int amr_len = audio_amrwb_encoder_encode(ctx->encoder, pcm, size, amr + 4, 0);
    if(amr_len < 0) {
        DBG_LOG_E("This is bug");
        return;
    }

    memcpy(amr, &amr_len, sizeof(int));
    pipe_buffer_write(ctx->fifo, amr, AMR_MAX_SIZE);
}

static void audio_live_amrwb_close(void* handler);

static void* audio_live_amrwb_open(void* parameter)
{
    if(parameter == NULL) {
        return NULL;
    }

    struct audio_amrwb_ctx *ctx = (struct audio_amrwb_ctx*)malloc(sizeof(struct audio_amrwb_ctx));
    if(ctx == NULL) {
        return NULL;
    }

    do {
        ctx->fifo = pipe_buffer_open(AMR_MAX_SIZE * 12);
        if(!ctx->fifo) {
            break;
        }

        ctx->encoder = audio_amrwb_encoder_init();
        if(!ctx->encoder) {
            break;
        }

        if(!audio_recorder_opened()) {
            audio_recorder_set_config(16000);
            audio_recorder_start();
        }
        audio_recorder_register_capture(audio_pcm_input, ctx);
        osDelay(100);
        return ctx;
    } while(0);
    audio_live_amrwb_close((void*)ctx);
    return NULL;
}

static void audio_live_amrwb_close(void* handler)
{
    if(handler == NULL) {
        return ;
    }

    struct audio_amrwb_ctx* ctx = (struct audio_amrwb_ctx*)handler;
    audio_recorder_unregister_capture(audio_pcm_input, ctx);
    audio_recorder_stop();
    pipe_buffer_close(ctx->fifo);

    if(ctx->encoder) {
        audio_amrwb_encoder_deinit(ctx->encoder);
    }
    free(ctx);
}

static int audio_live_amrwb_read(void* handler, unsigned char* data, int size)
{
    if(handler == NULL) {
        DBG_LOG_E("Parameter error.");
        return -1;
    }

    if(data == NULL || size < 0) {
        DBG_LOG_E("Parameter error.");
        return -1;
    }

    struct audio_amrwb_ctx* ctx = (struct audio_amrwb_ctx*)handler;
    if(ctx->encoder == NULL) {
        DBG_LOG_E("Parameter error.");
        return -1;
    }

    // 读amr数据

    int used_size = 0;
    unsigned t = GET_CURRENT_MS();
    while(1) {
        used_size = pipe_buffer_filled_length(ctx->fifo);
        if(used_size >= AMR_MAX_SIZE) {
            break;
        }
        if((GET_CURRENT_MS() - t) > 25) {
            // DBG_LOG_W("no more amr data.");
            return -1;
        }
        osDelay(5);
    }

    uint8_t amr[AMR_MAX_SIZE] = {0};
    pipe_buffer_read(ctx->fifo, amr, AMR_MAX_SIZE);
    int amr_len = 0;
    memcpy(&amr_len, amr, sizeof(int));
    if(size < amr_len) {
        DBG_LOG_W("no memory for amr data.");
        return -1;
    }
    memcpy(data, amr+4, amr_len);
    // 统计读取次数
    ctx->amr_count ++;
    return amr_len;
}

static struct audio_capture_ops audio_live_ops = {
    .open = audio_live_amrwb_open,
    .close = audio_live_amrwb_close,
    .read = audio_live_amrwb_read,
};

struct audio_capture_ops* get_audio_amrwb_ops()
{
    return &audio_live_ops;
}