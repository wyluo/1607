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
#ifdef FIR_ADAPT_ANC_DSP
#include "plat_types.h"
#include "hal_trace.h"
#include "app_mcpp.h"
#include "voice_assist_fir_lms_mcpp.h"
#include "anc_fir_lms_common.h"
#include "speech_memory.h"
#include "hal_cmu.h"

#define FIR_LMS_CAPTURE_STREAM       APP_MCPP_STREAM_INDEX_1
#define FIR_LMS_CAPTURE_SERVER_CORE  APP_MCPP_SERVER_CORE_INDEX_1

static bool g_mcpp_enable = false;
static APP_MCPP_CONFIG_T *g_mcpp_fir_lms_st = NULL;
static uint8_t *cache_pcm_buf = NULL;

static const APP_MCPP_CONFIG_T app_mcpp_fir_lms_cfg = {
    .name = "FIR_LMS",
    .stream = {
        {
            .stream_enable = true,
            .server_core = {
#if defined(FIR_ADAPT_ANC_DSP_BTH)
                APP_MCPP_CORE_BTH,
#elif defined(FIR_ADAPT_ANC_DSP_M55)
                APP_MCPP_CORE_M55,
#elif defined(FIR_ADAPT_ANC_DSP_HIFI)
                APP_MCPP_CORE_HIFI,
#elif defined(FIR_ADAPT_ANC_DSP_SENS)
                APP_MCPP_CORE_SENS,
#elif defined(FIR_ADAPT_ANC_DSP_CP_SUBSYS)
                APP_MCPP_CORE_CP_SUBSYS,
#elif defined(FIR_ADAPT_ANC_DSP_CP_SUBSYS1)
                APP_MCPP_CORE_CP_SUBSYS1,
#endif
            },
            .pcm_info = {
                {
                    .algo_name = "FIR_LMS_Capture",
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
            },
        },
    },
};

int fir_lms_mcpp_enable(bool en)
{
    TRACE(0, "%s, old:%d, new:%d", __func__, g_mcpp_enable, en);
    g_mcpp_enable = en;
    return 0;
}

void fir_lms_mcpp_pre_open(void)
{
    if (!g_mcpp_enable) {
        return;
    }

    app_mcpp_pre_open(&app_mcpp_fir_lms_cfg);
}

void fir_lms_mcpp_wait_pre_opened(void)
{
    if (!g_mcpp_enable) {
        return;
    }

    app_mcpp_wait_pre_opened(&app_mcpp_fir_lms_cfg);
}

//c1->c0 ,callback run on c0
extern void app_voice_assist_fir_lms_receive_ctl_cache(void *buf, uint32_t len, uint32_t sub_cmd);
static void fir_lms_mcpp_ctl_callback(int32_t ctl, void *ptr, uint16_t ptr_len)
{
    TRACE(0, "[%s] %d", __func__, ctl);
    app_voice_assist_fir_lms_receive_ctl_cache(ptr, ptr_len, ctl);
}

extern int32_t app_anc_get_calib_gain(FIR_LMS_CALIB_GAIN *calib_gain);
int32_t fir_lms_mcpp_capture_open(FIR_LMS_MCPP_PCM_INFO_T *pcm_info, uint32_t mode, ANC_FF_FIR_LMS_CFG_T *cfg)
{
    if (!g_mcpp_enable) {
        return 0;
    }

    TRACE(0, "[%s] start!", __func__);
    if (g_mcpp_fir_lms_st == NULL) {
        g_mcpp_fir_lms_st = app_mcpp_create_new_config(&app_mcpp_fir_lms_cfg);
    }

    static FIR_LMS_CALIB_GAIN calib_gain[FIR_CHANNEL_NUM];
    static uint32_t anc_mode;
    app_anc_get_calib_gain(calib_gain);
    anc_mode = mode;
    TRACE(0,"[%s] %p calib_gain = ff %d fb %d mc %d", __func__, calib_gain, (int)(calib_gain->ff_gain), (int)(calib_gain->fb_gain), (int)(calib_gain->mc_gain));
    static uint32_t *share_list[3];
    share_list[0] = ADDR_CPU_TO_DEV((uint32_t*)(&calib_gain));
    share_list[1] = ADDR_CPU_TO_DEV((uint32_t*)(cfg));
    share_list[2] = ADDR_CPU_TO_DEV((uint32_t*)(&anc_mode));

    APP_MCPP_STREAM_PCM_INFO_T *cap_pcm_info = &(g_mcpp_fir_lms_st->stream[FIR_LMS_CAPTURE_STREAM].pcm_info[0]);
    cap_pcm_info->in.sample_rate = pcm_info->sample_rate;
    cap_pcm_info->in.sample_bytes = pcm_info->sample_bytes;
    cap_pcm_info->in.io_frame_len = pcm_info->frame_len;
    cap_pcm_info->in.algo_frame_len = pcm_info->algo_frame_len;
    cap_pcm_info->in.channel_num = pcm_info->channel_num;

    cap_pcm_info->params[0] = ADDR_CPU_TO_DEV((int)&share_list);

    app_mcpp_open(g_mcpp_fir_lms_st, FIR_LMS_CAPTURE_STREAM);
    // hal_subsysfreq_req(HAL_CMU_CP_SUBSYS_ID_0, HAL_CMU_AXI_FREQ_208M);
    app_mcpp_ctl_async_cb_register(g_mcpp_fir_lms_st, FIR_LMS_CAPTURE_STREAM, FIR_LMS_CAPTURE_SERVER_CORE, fir_lms_mcpp_ctl_callback);

    TRACE(0, "[%s] end!", __func__);

    return 0;
}


int32_t fir_lms_mcpp_capture_close(void)
{
    if (!g_mcpp_enable) {
        return 0;
    }

    TRACE(0, "[%s]", __func__);
    speech_free(cache_pcm_buf);
    int32_t ramain_stream_num = app_mcpp_close(g_mcpp_fir_lms_st, FIR_LMS_CAPTURE_STREAM);
    if (ramain_stream_num == 0) {
        g_mcpp_enable = false;
        g_mcpp_fir_lms_st = NULL;
    }

    return 0;
}


int32_t fir_lms_mcpp_capture_process(APP_MCPP_PCM_T *pcm_cfg)
{
    if (!g_mcpp_enable) {
        return 0;
    }

    app_mcpp_process(g_mcpp_fir_lms_st, FIR_LMS_CAPTURE_STREAM, pcm_cfg);

    return 0;
}

//c0->c1;
int32_t fir_lms_mcpp_capture_ctrl(int32_t ctrl, void *buf, uint16_t len)
{
    TRACE(0,"[%s]ctrl %d",__func__, ctrl);
    //sync_flag if flase,c0->c1->c0,will call fir_lms_mcpp_ctl_callback

    app_mcpp_send_ctl(g_mcpp_fir_lms_st, FIR_LMS_CAPTURE_STREAM, FIR_LMS_CAPTURE_SERVER_CORE, ctrl, buf, len, true);

    return 0;
}
#endif
