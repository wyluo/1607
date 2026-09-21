/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "plat_types.h"
#include "hal_trace.h"
#include "app_mcpp.h"
#include "audio_process_mcpp.h"

#define AUDIO_PLAYBACK_STREAM APP_MCPP_STREAM_INDEX_1

static bool g_mcpp_enable = false;
static APP_MCPP_CONFIG_T *g_mcpp_audio_st = NULL;

static const APP_MCPP_CONFIG_T app_mcpp_audio_cfg = {
    .name = "AUDIO",
    .stream = {
        {
            .stream_enable = true,
            .server_core = {
#if defined(AUDIO_DSP_ACCEL_M55)
                APP_MCPP_CORE_M55,
#elif defined(AUDIO_DSP_ACCEL_HIFI)
                APP_MCPP_CORE_HIFI,
#elif defined(AUDIO_DSP_ACCEL_SENS)
                APP_MCPP_CORE_SENS,
#elif defined(AUDIO_DSP_ACCEL_CP_SUBSYS)
                APP_MCPP_CORE_CP_SUBSYS,
#endif
            },
            .pcm_info = {
                {
                    .algo_name = "Audio_Playback",
                },
            },
            .in_data_mode = {
                DATA_PROCESS_MODE_NONE,
            },
            .out_data_mode = {
                DATA_PROCESS_MODE_NONE,
            },
            .wait_server_process = true,
        },
    },
};

int audio_process_mcpp_enable(bool en)
{
    TRACE(0, "%s, old:%d, new:%d", __func__, g_mcpp_enable, en);
    g_mcpp_enable = en;
    return 0;
}

int32_t audio_process_mcpp_open(uint32_t sample_rate, uint32_t sample_bits, uint32_t frame_len, uint32_t ch_num)
{
    if (!g_mcpp_enable) {
        return 0;
    }

    TRACE(0, "[%s] start!", __func__);
    if (g_mcpp_audio_st == NULL) {
        g_mcpp_audio_st = app_mcpp_create_new_config(&app_mcpp_audio_cfg);
    }

    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &g_mcpp_audio_st->stream[AUDIO_PLAYBACK_STREAM].pcm_info[0];
    pcm_info->in.sample_rate = sample_rate;
    pcm_info->in.io_frame_len = frame_len;
    pcm_info->in.algo_frame_len = frame_len;
    pcm_info->in.channel_num = ch_num;
    pcm_info->out.channel_num = ch_num;

    if (sample_bits == 24){
        pcm_info->in.sample_bytes = sizeof(int32_t);
    }
    else if (sample_bits == 16){
        pcm_info->in.sample_bytes = sizeof(int16_t);
    }

    app_mcpp_open_all(g_mcpp_audio_st);

    TRACE(0, "[%s] end!", __func__);

    return 0;
}

int32_t audio_process_mcpp_close(void)
{
    if (!g_mcpp_enable) {
        return 0;
    }

    TRACE(0, "[%s]", __func__);
    app_mcpp_close_all(g_mcpp_audio_st);
    g_mcpp_enable = false;
    g_mcpp_audio_st = NULL;

    return 0;
}

int32_t audio_process_mcpp_process(void *in, void *out, uint32_t pcm_len)
{
    if (!g_mcpp_enable) {
        return 0;
    }

    APP_MCPP_PCM_T pcm_cfg = {0};
    pcm_cfg.in = in;
    pcm_cfg.out = out;

    app_mcpp_process(g_mcpp_audio_st, AUDIO_PLAYBACK_STREAM, &pcm_cfg);

    return 0;
}
