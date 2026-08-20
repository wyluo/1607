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
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "tinyrec_types.h"
#include "tinyrec_log.h"
#include "tinyrec_mm.h"
#include "tinyrec_encode.h"
#include "tinyrec_errno.h"
#include "opus_api.h"

/******************************************************************************
 * Type Definitions
 *****************************************************************************/
struct TINYREC_ENCODE_OPUS_CTX_T {
    struct TINYREC_RECORDER_T *recorder;
    void                      *encoder;
    OpusApi_BasePort_t         api_port;
};

/******************************************************************************
 * Private Functions
 *****************************************************************************/
static void *opus_api_malloc(int size)
{
    void *ptr = (void *)tinyrec_heap_alloc(size);
    TINYREC_LOG_DBG("[encode_opus] alloc, ptr=%p, size=%d", ptr, size);
    return ptr;
}

static void* opus_api_realloc(void *ptr, int new_size)
{
    void *new_ptr = tinyrec_heap_realloc(ptr, new_size);
    TINYREC_LOG_DBG("[encode_opus] realloc, old=%p, new=%p, size=%d", ptr, new_ptr, new_size);
    return new_ptr;
}

static void opus_api_free(void *ptr)
{
    tinyrec_heap_free(ptr);
    TINYREC_LOG_DBG("[encode_opus] free, ptr=%p", ptr);
}

static void opus_api_print(const char* fmt, ...)
{
    char buf[256];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    TINYREC_LOG_DBG("[encode_opus] print:%s", buf);
}

static void opus_api_port_init(OpusApi_BasePort_t *api_port)
{
    api_port->malloc_cb  = opus_api_malloc;
    api_port->realloc_cb = opus_api_realloc;
    api_port->free_cb    = opus_api_free;
    api_port->print_cb   = opus_api_print;
}

static int encode_opus_open(struct TINYREC_RECORDER_T *recorder)
{
    struct TINYREC_DEVICE_CFG_T *device_cfg = &recorder->cfg.device_cfg;
    struct TINYREC_ENCODE_CFG_T *encode_cfg = &recorder->cfg.encode_cfg;

    struct TINYREC_ENCODE_OPUS_CTX_T *ctx = tinyrec_heap_alloc(sizeof(struct TINYREC_ENCODE_OPUS_CTX_T));
    if (ctx == NULL) {
        TINYREC_LOG_ERROR("[encode_opus] open failed, rec=%p, reason=alloc_ctx_failed", recorder);
        return TINYREC_ERR_NO_MEMORY;
    }
    ctx->recorder = recorder;
    recorder->encode_ctx = ctx;

    void **encoder = &ctx->encoder;

    bool has_head = false;
    int complexity = 0;
    OpusApiRet_t opus_ret;

    opus_api_port_init(&ctx->api_port);

    opus_ret = opus_api_create_encoder(encoder, &ctx->api_port,
                                        device_cfg->samprate, device_cfg->channels,
                                        has_head, OPUS_API_ENC_CHOOSE_NORMAL);

    if (opus_ret != OPUS_API_RET_SUCCESS) {
        TINYREC_LOG_ERROR("[encode_opus] create failed, rec=%p, ret=%d", recorder, opus_ret);
        goto err;
    }

    opus_ret = opus_api_encoder_set(*encoder, OPUS_API_ENC_SET_BIT_RATE, (void *)encode_cfg->bitrate);
    if (opus_ret != OPUS_API_RET_SUCCESS) {
        TINYREC_LOG_ERROR("[encode_opus] config failed, rec=%p, ret=%d, bitrate=%d",
                          recorder, opus_ret, encode_cfg->bitrate);
        goto err;
    }

    opus_ret = opus_api_encoder_set(*encoder, OPUS_API_ENC_SET_FRAME_DURATION_0P1MS,
                                    (void *)(device_cfg->frame_ms * 10));
    if (opus_ret != OPUS_API_RET_SUCCESS){
        TINYREC_LOG_ERROR("[encode_opus] config failed, rec=%p, ret=%d, frame_ms=%d",
                          recorder, opus_ret, device_cfg->frame_ms);
        goto err;
    }

    opus_ret = opus_api_encoder_set(*encoder, OPUS_API_ENC_SET_USE_VBR, (void *)false);
    if (opus_ret != OPUS_API_RET_SUCCESS){
        TINYREC_LOG_ERROR("[encode_opus] config failed, rec=%p, ret=%d, VBR=false",
                          recorder, opus_ret);
        goto err;
    }

    opus_ret = opus_api_encoder_set(*encoder, OPUS_API_ENC_SET_COMPLEXITY, (void *)complexity);
    if (opus_ret != OPUS_API_RET_SUCCESS){
        TINYREC_LOG_ERROR("[encode_opus] config failed, rec=%p, ret=%d, complexity=%d",
                          recorder, opus_ret, complexity);
        goto err;
    }

    TINYREC_LOG_INFO("[encode_opus] open done, rec=%p", recorder);
    return TINYREC_OK;

err:
    if (ctx->encoder) {
        opus_api_destory_encoder(ctx->encoder);
    }
    tinyrec_heap_free(ctx);
    recorder->encode_ctx = NULL;
    return TINYREC_ERR_BACKEND;
}

static int encode_opus_process(struct TINYREC_RECORDER_T *recorder, void *data, uint32_t size, uint8_t *out, uint32_t *out_size)
{
    int samples = size / recorder->cfg.device_cfg.channels / 2;
    int encode_size = recorder->frame_size;
    struct TINYREC_ENCODE_OPUS_CTX_T *ctx = recorder->encode_ctx;
    OpusApiRet_t opus_ret;

    if (ctx == NULL || ctx->encoder == NULL) {
        TINYREC_LOG_WARN("[encode_opus] process failed, rec=%p, reason=invalid_ctx", recorder);
        return TINYREC_ERR_INTERNAL;
    }

    opus_ret = opus_api_encoder_run(ctx->encoder, (short *)data, samples, out, &encode_size);
    if (opus_ret != OPUS_API_RET_SUCCESS) {
        TINYREC_LOG_ERROR("[encode_opus] process failed, rec=%p, ret=%d", recorder, opus_ret);
        return TINYREC_ERR_BACKEND;
    }
    *out_size = encode_size;

    TINYREC_LOG_DBG("[encode_opus] process done, samples=%d, out_size=%d", samples, *out_size);
    return TINYREC_OK;
}

static int encode_opus_close(struct TINYREC_RECORDER_T *recorder)
{
    struct TINYREC_ENCODE_OPUS_CTX_T *ctx = recorder->encode_ctx;
    if (ctx == NULL || ctx->encoder == NULL) {
        TINYREC_LOG_WARN("[encode_opus] close failed, rec=%p, reason=invalid_ctx", recorder);
        return TINYREC_ERR_INTERNAL;
    }
    opus_api_destory_encoder(ctx->encoder);
    tinyrec_heap_free(ctx);
    recorder->encode_ctx = NULL;

    TINYREC_LOG_INFO("[encode_opus] close done, rec=%p", recorder);
    return TINYREC_OK;
}

/******************************************************************************
 * Extern Encode Ops
 *****************************************************************************/
const struct TINYREC_ENCODE_OPS_T tinyrec_encode_opus_ops = {
    .open    = encode_opus_open,
    .process = encode_opus_process,
    .close   = encode_opus_close,
};