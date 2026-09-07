/***************************************************************************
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
 ****************************************************************************/
#include "app_mcpp_algo.h"
#include "plat_types.h"
#include "hal_trace.h"
#include "string.h"
#include "stream_mcps.h"
#include "app_utils.h"

static APP_MCPP_STREAM_PCM_INFO_T g_capture_cfg = {0};
static bool detection_result = false;

/***************************capture***************************/

int32_t algo_process_kws_capture_open(APP_MCPP_STREAM_PCM_INFO_T *cfg)
{
    g_capture_cfg = *cfg;
    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mic_num=%d", __func__, \
                                        g_capture_cfg.in.sample_rate, \
                                        g_capture_cfg.in.algo_frame_len, \
                                        g_capture_cfg.in.channel_num);

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_26M);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_5, HAL_CMU_FREQ_26M);
#endif

    // Add capture algo open func

#if defined(CALC_MIPS_CNT_THD_MS)
    float frame_ms = (float)(g_capture_cfg.in.algo_frame_len * 1000) / g_capture_cfg.in.sample_rate;
    stream_mcps_start("KWS_TX", frame_ms, CALC_MIPS_CNT_THD_MS);
    TRACE(4, "[%s] sample rate=%d, frams us=%d, cnt_ms=%d", __func__,
                        g_capture_cfg.in.sample_rate, (int)(frame_ms * 1000), CALC_MIPS_CNT_THD_MS);
#endif

    return 0;
}

int32_t algo_process_kws_capture_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    // Add capture algo close func


#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_stop("KWS_TX");
#endif

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_5, HAL_CMU_FREQ_32K);
#endif

    return 0;
}

int32_t algo_process_kws_capture_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

    // Set your algo config or tuning algo config

    return 0;
}

int32_t algo_process_kws_capture_ctl(uint32_t ctl, uint8_t *ptr, uint32_t ptr_len)
{
    ASSERT(ptr != NULL, "[%s] cfg is NULL", __func__);

    // Ctrl your algo params or return algo params

    return 0;
}

MCPP_TEXT_LOC
int32_t algo_process_kws_capture_detection(uint8_t *in, uint32_t frame_len, uint8_t **result_ptr, uint32_t *ptr_len)
{
#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_pre("KWS_TX");
#endif

    if (g_capture_cfg.in.sample_bytes == sizeof(int16_t)){
        POSSIBLY_UNUSED int16_t *pcm_in = (int16_t*)in;
#if 0
        // Add your 16bit algo process
#else
        detection_result = !(detection_result);
        if (detection_result) {
            *result_ptr = (uint8_t *)&detection_result;
            *ptr_len = sizeof(detection_result);
        }
#endif
    } else if (g_capture_cfg.in.sample_bytes == sizeof(int32_t)){
        POSSIBLY_UNUSED int32_t *pcm_in = (int32_t *)in;
#if 0
        // Add your 24bit algo process
#else
        detection_result = !(detection_result);
        if (detection_result) {
            *result_ptr = (uint8_t *)&detection_result;
            *ptr_len = sizeof(detection_result);
        }
#endif
    }

#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_post("KWS_TX");
#endif
    return 0;
}

const static algo_process_stream_t algo_process_kws_capture = {
    .open      = algo_process_kws_capture_open,
    .close     = algo_process_kws_capture_close,
    .set_cfg   = algo_process_kws_capture_set_cfg,
    .ctl       = algo_process_kws_capture_ctl,
    .detection = algo_process_kws_capture_detection,
};

APP_MCPP_ALGO_REGISTER("Kws_Capture", algo_process_kws_capture)
