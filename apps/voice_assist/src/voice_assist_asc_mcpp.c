/***************************************************************************
 *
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
 ****************************************************************************/
#include "plat_types.h"
#include "hal_trace.h"
#include "app_mcpp.h"
#include "voice_assist_asc_mcpp.h"

#define ASC_CAPTURE_STREAM       APP_MCPP_STREAM_INDEX_1
#define ASC_CAPTURE_SERVER_CORE  APP_MCPP_SERVER_CORE_INDEX_1

static bool g_mcpp_enable = false;
static APP_MCPP_CONFIG_T *g_mcpp_asc_st = NULL;
static app_mcpp_ctl_async_handler_t g_mcpp_asc_ctrl_callback = NULL;

static const APP_MCPP_CONFIG_T app_mcpp_asc_cfg = {
    .name = "ASC",
    .stream = {
        {
            .stream_enable = true,
            .server_core = {
#if defined(VOICE_ASSIST_ASC_DSP_BTH)
                APP_MCPP_CORE_BTH,
#elif defined(VOICE_ASSIST_ASC_DSP_M55)
                APP_MCPP_CORE_M55,
#elif defined(VOICE_ASSIST_ASC_DSP_HIFI)
                APP_MCPP_CORE_HIFI,
#elif defined(VOICE_ASSIST_ASC_DSP_SENS)
                APP_MCPP_CORE_SENS,
#elif defined(VOICE_ASSIST_ASC_DSP_CP_SUBSYS)
                APP_MCPP_CORE_CP_SUBSYS,
#elif defined(VOICE_ASSIST_ASC_DSP_CP_SUBSYS1)
                APP_MCPP_CORE_CP_SUBSYS1,
#endif
            },
            .pcm_info = {
                {
                    .algo_name = "ASC_Capture",
                },
            },
            .in_data_mode = {
                DATA_PROCESS_MODE_NONE,
            },
            .out_data_mode = {
                DATA_PROCESS_MODE_ASYNC_CMD,
            },
            .is_low_priority_task = {
                true,
            }
        },
    },
};

int asc_mcpp_enable(bool en)
{
    TRACE(0, "[%s], old: %d, new: %d", __func__, g_mcpp_enable, en);
    g_mcpp_enable = en;
    return 0;
}

void asc_mcpp_pre_open(void)
{
    TRACE(0, "[%s]", __func__);

    if (!g_mcpp_enable) {
        return;
    }

    app_mcpp_pre_open(&app_mcpp_asc_cfg);
}

void asc_mcpp_wait_pre_opened(void)
{
    TRACE(0, "[%s]", __func__);

    if (!g_mcpp_enable) {
        return;
    }

    app_mcpp_wait_pre_opened(&app_mcpp_asc_cfg);
}

void asc_mcpp_capture_ctrl_callback_register(void *callback)
{
    TRACE(0, "[%s]", __func__);

    if (!g_mcpp_enable) {
        return;
    }

    g_mcpp_asc_ctrl_callback = callback;
}
 
int32_t asc_mcpp_capture_open(ASC_MCPP_PCM_INFO_T *pcm_info)
{
    TRACE(0, "[%s] ...", __func__);

    if (!g_mcpp_enable) {
        return 0;
    }

    if (g_mcpp_asc_st == NULL) {
        g_mcpp_asc_st = app_mcpp_create_new_config(&app_mcpp_asc_cfg);
    }

    APP_MCPP_STREAM_PCM_INFO_T *cap_pcm_info = &(g_mcpp_asc_st->stream[ASC_CAPTURE_STREAM].pcm_info[0]);
    cap_pcm_info->in.sample_rate = pcm_info->sample_rate;
    cap_pcm_info->in.sample_bytes = pcm_info->sample_bytes;
    cap_pcm_info->in.io_frame_len = pcm_info->frame_len;
    cap_pcm_info->in.algo_frame_len = pcm_info->algo_frame_len;
    cap_pcm_info->in.channel_num = pcm_info->channel_num;
    app_mcpp_open(g_mcpp_asc_st, ASC_CAPTURE_STREAM);
    app_mcpp_ctl_async_cb_register(g_mcpp_asc_st, ASC_CAPTURE_STREAM, ASC_CAPTURE_SERVER_CORE, g_mcpp_asc_ctrl_callback);
    return 0;
}

int32_t asc_mcpp_capture_close(void)
{
    TRACE(0, "[%s] ...", __func__);

    if (!g_mcpp_enable) {
        return 0;
    }

    int32_t ramain_stream_num = app_mcpp_close(g_mcpp_asc_st, ASC_CAPTURE_STREAM);
    if (ramain_stream_num == 0) {
        g_mcpp_enable = false;
        g_mcpp_asc_st = NULL;
    }

    return 0;
}

int32_t asc_mcpp_capture_process(APP_MCPP_PCM_T *pcm_cfg)
{
    if (!g_mcpp_enable) {
        return 0;
    }

    app_mcpp_process(g_mcpp_asc_st, ASC_CAPTURE_STREAM, pcm_cfg);

    return 0;
}

