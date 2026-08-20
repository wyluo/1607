/*****************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 *****************************************************************************/
#include "tinyrec_types.h"
#include "tinyrec_core.h"
#include "tinyrec_log.h"
#include "tinyrec_mm.h"
#include "tinyrec_device.h"
#include "tinyrec_errno.h"
#include "audioflinger.h"

/******************************************************************************
 * Type Definitions
 *****************************************************************************/
struct TINYREC_DEVICE_CODEC_CTX_T {
    struct TINYREC_RECORDER_T *recorder;
    uint8_t                   *buf;
    uint32_t                   buf_size;
};

/******************************************************************************
 * Static Variables
 *****************************************************************************/
static struct TINYREC_DEVICE_CODEC_CTX_T g_codec_ctx;

/******************************************************************************
 * Private Functions
 *****************************************************************************/
static uint32_t device_codec_capture(uint8_t *buf, uint32_t len)
{
    if (g_codec_ctx.recorder == NULL) {
        TINYREC_LOG_WARN("[device_codec] capture dropped, reason=null_recorder");
        return (uint32_t)0;
    }

    if (tinyrec_is_error(tinyrec_core_push_data(g_codec_ctx.recorder, buf, len))) {
        TINYREC_LOG_WARN("[device_codec] capture dropped, rec=%p, size=%u", g_codec_ctx.recorder, len);
        return (uint32_t)0;
    }
    return len;
}

static int device_codec_open(struct TINYREC_RECORDER_T *recorder)
{
    int ret;
    struct TINYREC_DEVICE_CFG_T *device_cfg = &recorder->cfg.device_cfg;
    struct AF_STREAM_CONFIG_T stream_cfg;

    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.io_path      = AUD_INPUT_PATH_MAINMIC;
    stream_cfg.channel_num  = device_cfg->channels;
    stream_cfg.sample_rate  = device_cfg->samprate;
    stream_cfg.bits         = device_cfg->bit_depth;
    stream_cfg.data_size    = recorder->frame_size * 2 * 2;
    stream_cfg.vol          = TGT_VOLUME_LEVEL_8;
    stream_cfg.device       = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.handler      = device_codec_capture;
    stream_cfg.data_ptr     = tinyrec_heap_alloc(stream_cfg.data_size);
    if (stream_cfg.data_ptr == NULL) {
        TINYREC_LOG_ERROR("[device_codec] open failed, rec=%p, reason=alloc_buf_failed", recorder);
        return TINYREC_ERR_NO_MEMORY;
    }

    ret = af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);
    if (ret != 0) {
        TINYREC_LOG_ERROR("[device_codec] open failed, rec=%p, ret=%d", recorder, ret);
        tinyrec_heap_free(stream_cfg.data_ptr);
        g_codec_ctx.recorder = NULL;
        g_codec_ctx.buf = NULL;
        g_codec_ctx.buf_size = 0;
        return TINYREC_ERR_BACKEND;
    }

    g_codec_ctx.recorder = recorder;
    g_codec_ctx.buf      = stream_cfg.data_ptr;
    g_codec_ctx.buf_size = stream_cfg.data_size;

    recorder->device_ctx = NULL;

    return TINYREC_OK;
}

static int device_codec_start(struct TINYREC_RECORDER_T *recorder)
{
    int ret = af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    if (ret != 0) {
        TINYREC_LOG_ERROR("[device_codec] start failed, rec=%p, ret=%d", recorder, ret);
        return TINYREC_ERR_BACKEND;
    }
    return TINYREC_OK;
}

static int device_codec_stop(struct TINYREC_RECORDER_T *recorder)
{
    int ret = af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    if (ret != 0) {
        TINYREC_LOG_ERROR("[device_codec] stop failed, rec=%p, ret=%d", recorder, ret);
        return TINYREC_ERR_BACKEND;
    }
    return TINYREC_OK;
}

static int device_codec_close(struct TINYREC_RECORDER_T *recorder)
{
    g_codec_ctx.recorder = NULL;

    int ret = af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    if (ret != 0) {
        TINYREC_LOG_ERROR("[device_codec] close failed, rec=%p, ret=%d", recorder, ret);
    }

    tinyrec_heap_free(g_codec_ctx.buf);
    g_codec_ctx.buf      = NULL;
    g_codec_ctx.buf_size = 0;

    return (ret != 0) ? TINYREC_ERR_BACKEND : TINYREC_OK;
}

/******************************************************************************
 * Extern Device Ops
 *****************************************************************************/
const struct TINYREC_DEVICE_OPS_T tinyrec_device_codec_ops = {
    .open  = device_codec_open,
    .start = device_codec_start,
    .close = device_codec_close,
    .stop  = device_codec_stop,
};