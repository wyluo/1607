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

extern void speech_algo_init(int tx_sample_rate, int rx_sample_rate, int tx_frame_ms, int rx_frame_ms, int sco_frame_ms);
extern void speech_algo_deinit(void);
extern void speech_algo_capture_process(uint8_t *buf, uint32_t *len);

static APP_MCPP_STREAM_PCM_INFO_T g_capture_cfg = {0};

/***************************capture***************************/

int32_t algo_process_usb_audio_capture_open(APP_MCPP_STREAM_PCM_INFO_T *cfg)
{
    g_capture_cfg = *cfg;
    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mic_num=%d", __func__, \
                                        g_capture_cfg.in.sample_rate, \
                                        g_capture_cfg.in.algo_frame_len, \
                                        g_capture_cfg.in.channel_num);

    // Add capture algo open func
    int frame_ms = g_capture_cfg.in.algo_frame_len / g_capture_cfg.in.channel_num * 1000 / g_capture_cfg.in.sample_rate;
    speech_algo_init(g_capture_cfg.in.sample_rate, g_capture_cfg.in.sample_rate, frame_ms, frame_ms, frame_ms);

    return 0;
}

int32_t algo_process_usb_audio_capture_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    // Add capture algo close func
    speech_algo_deinit();

    return 0;
}

int32_t algo_process_usb_audio_capture_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

    // Set your algo config or tuning algo config

    return 0;
}

int32_t algo_process_usb_audio_capture_ctl(uint32_t ctl, uint8_t *ptr, uint32_t ptr_len)
{
    ASSERT(ptr != NULL, "[%s] cfg is NULL", __func__);

    // Ctrl your algo params or return algo params

    return 0;
}

MCPP_TEXT_LOC
int32_t algo_process_usb_audio_capture_process(uint8_t *in, uint8_t *out, uint32_t frame_len)
{
    uint32_t len = frame_len * g_capture_cfg.in.channel_num * g_capture_cfg.in.sample_bytes;
    speech_algo_capture_process(in, &len);
    memcpy(out, in, frame_len * g_capture_cfg.in.sample_bytes);

    return 0;
}

const static algo_process_stream_t algo_process_usb_audio_capture = {
    .open      = algo_process_usb_audio_capture_open,
    .close     = algo_process_usb_audio_capture_close,
    .set_cfg   = algo_process_usb_audio_capture_set_cfg,
    .ctl       = algo_process_usb_audio_capture_ctl,
    .process   = algo_process_usb_audio_capture_process,
};

APP_MCPP_ALGO_REGISTER("USB_Capture", algo_process_usb_audio_capture)
