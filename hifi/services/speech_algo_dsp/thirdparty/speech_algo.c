/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "speech_algo.h"
#include "plat_types.h"
#include "hal_trace.h"
#include "string.h"

static speech_algo_dsp_cfg_t g_speech_dsp_cfg = {0};

#if defined(_TUNING_ALGO)
static call_algo_cfg_t g_tuning_algo_cfg;
static bool g_tuning_algo_cfg_flag = false;
#endif

int32_t speech_algo_open(speech_algo_dsp_cfg_t *cfg)
{
    g_speech_dsp_cfg = *cfg;
    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mic_num=%d, mode=%d", __func__, \
                                        g_speech_dsp_cfg.sample_rate, \
                                        g_speech_dsp_cfg.frame_len, \
                                        g_speech_dsp_cfg.mic_num, \
                                        g_speech_dsp_cfg.mode);

#if defined(_TUNING_ALGO)
    g_tuning_algo_cfg_flag = false;
#endif

    return 0;
}

int32_t speech_algo_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    return 0;
}

int32_t speech_algo_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

#if defined(_TUNING_ALGO)
    if (len != sizeof(call_algo_cfg_t)) {
        TRACE(3, "[%s] Invalid len: %d != %d", __func__, len, sizeof(call_algo_cfg_t));
        return 1;
    }

    memcpy((uint8_t *)&g_tuning_algo_cfg, cfg, len);
    g_tuning_algo_cfg_flag = true;

    TRACE(1, "[%s] FIXME: Check cfg value", __func__);
#endif

    return 0;
}

int32_t speech_algo_capture_process(SPEECH_PCM_T *in[PCM_CHANNEL_NUM], SPEECH_PCM_T *out, uint32_t frame_len)
{
#if defined(_TUNING_ALGO)
    if (g_tuning_algo_cfg_flag) {
        TRACE(1, "[%s] FIXME: Call algo_set_cfg", __func__);
        g_tuning_algo_cfg_flag = false;
    }
#endif

    for (uint32_t i = 0; i < frame_len; i++) {
        out[i] = in[PCM_CHANNEL_MIC1][i] << 2;
    }

    return 0;
}

int32_t speech_algo_playback_process(SPEECH_PCM_T *in, SPEECH_PCM_T *out, uint32_t frame_len)
{
    for (uint32_t i = 0; i < frame_len; i++) {
        out[i] = in[i] >> 1;
    }

    return 0;
}

int32_t speech_algo_audio_open(speech_algo_dsp_cfg_t *cfg)
{
    g_speech_dsp_cfg = *cfg;
    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mode=%d", __func__, \
                                        g_speech_dsp_cfg.sample_rate, \
                                        g_speech_dsp_cfg.frame_len, \
                                        g_speech_dsp_cfg.mode);
    // Add your algo open

    return 0;
}

int32_t speech_algo_audio_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    // Add your algo close

    return 0;
}

int32_t speech_algo_audio_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

    // Add your algo set cfg or create a new set cfg API

    return 0;
}

int32_t speech_algo_audio_process(SPEECH_PCM_T *in, SPEECH_PCM_T *out, uint32_t frame_len)
{
    for (uint32_t i = 0; i < frame_len; i++) {
        out[i] = in[i] >> 1;
    }

    return 0;
}