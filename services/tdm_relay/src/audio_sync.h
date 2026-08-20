/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
 ****************************************************************************/
#ifndef __AUDIO_SYNC_H__
#define __AUDIO_SYNC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_aud.h"
#include "hal_codec.h"
#include "audioflinger.h"

typedef struct {
    uint32_t enable      : 1;
    uint32_t time_init   : 1;
    uint32_t tune        : 1;
    uint32_t pause       : 1;
    uint32_t rsvd        : 28;
} i2s_codec_sync_state_t;

typedef void (*sync_tune_func_t)(float ratio);

#define SYNC_STREAM_NUM  (AUD_STREAM_NUM)

typedef struct {
    i2s_codec_sync_state_t s;
    int clock_div;
    uint16_t sync_err_cnt;
    uint16_t sync_norm_cnt;
    uint32_t high_cnt;
    uint32_t sync_time_base;
    uint32_t intv_clk_cnt;
    uint32_t samp_cnt;
    uint32_t skip_cnt;
    uint32_t clk_coef;
    float coef_n;
    float coef_m;
    float ratio;
    float rate_tune_ratio;
    int hist_val[3];
    sync_tune_func_t tune_func;
} i2s_codec_sync_cntl_t;

void audio_sync_init(enum AUD_STREAM_T stream, i2s_codec_sync_cntl_t *cntl, int clk);
void audio_sync_setup(enum AUD_STREAM_T stream, enum AUD_SAMPRATE_T samp_rate, sync_tune_func_t tune_func);
void audio_sync_enable(enum AUD_STREAM_T stream, bool enable);
bool audio_sync_enabled(enum AUD_STREAM_T stream);
void audio_sync_pause(enum AUD_STREAM_T stream, bool pause);
void audio_sync_tune_clock(enum AUD_STREAM_T stream, uint32_t codec_time);

#ifdef __cplusplus
}
#endif

#endif
