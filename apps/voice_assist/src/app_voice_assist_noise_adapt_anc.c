/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifdef VOICE_ASSIST_NOISE_ADAPT_ANC_ENABLED
#include "hal_trace.h"
#include "anc_assist.h"
#include "tgt_hardware.h"

#include "app_anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include "anc_process.h"
#include "app_voice_assist_noise_adapt_anc.h"

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"noise_adapt_anc";

static int32_t _voice_assist_noise_adapt_anc_callback(anc_assist_frame_data_t *buf);

int32_t app_voice_assist_noise_adapt_anc_open(void)
{
    TRACE(0, "[%s] noise adapt anc start stream", __func__);
    app_anc_assist_open(_index);
    assist_enable_algo(_index, ASSIST_ALGO_NOISE);
    app_voice_assist_open_anc_assist(_index);

    return 0;
}


int32_t app_voice_assist_noise_adapt_anc_close(void)
{
    TRACE(0, "[%s] noise adapt anc close stream", __func__);
    app_anc_assist_close(_index);
    assist_disable_algo(_index, ASSIST_ALGO_NOISE);
    app_voice_assist_close_anc_assist(_index);

    return 0;
}


static int32_t _voice_assist_noise_adapt_anc_callback(anc_assist_frame_data_t *buf)
{
    static const uint8_t* const ptr_name = (const uint8_t*)"anc";
    AncAssistRes * assist_res = ((voice_anc_msg_t *)voice_assist_get_user_ptr(ptr_name))->res;
    ASSERT(assist_res != NULL, "[%s] assist_res is NULL", __func__);
    noise_status_t noise_status = assist_res->noise_status[0];
    anc_assist_algo_status_t noise_adapt_changed = assist_res->noise_adapt_changed[0];

    if (noise_adapt_changed)
    {
        TRACE(0, "noise status = %d", noise_status);

        if (noise_status == NOISE_STATUS_STRONG_ANC) {
            TRACE(4, "NOISE_STATUS_STRONG_ANC");
        } else if (noise_status == NOISE_STATUS_MIDDLE_ANC) {
            TRACE(3, "NOISE_STATUS_MIDDLE_ANC");
        } else if (noise_status == NOISE_STATUS_LOWER_ANC) {
            TRACE(2, "NOISE_STATUS_LOWER_ANC");
        } else {
            TRACE(1, "NOISE_STATUS_QUIET_ANC");
        }
    }

    return 0;
}

anc_assist_user_mic_cfg_t app_voice_assist_noise_adapt_anc_get_mic_cfg(void)
{
    uint32_t noise_adapt_anc_mic_map = 0;
    anc_assist_user_mic_cfg_t noise_adapt_anc_mic_cfg;

    noise_adapt_anc_mic_map |= ANC_FF_MIC_CH_L;

    noise_adapt_anc_mic_cfg.mic_ch_map = noise_adapt_anc_mic_map;
    noise_adapt_anc_mic_cfg.fs = 16000;

    return noise_adapt_anc_mic_cfg;
}

static const voice_assist_algo_callback_t voice_assist_noise_adapt_anc_algo = {
    .cap_process = _voice_assist_noise_adapt_anc_callback,
};

static const voice_assist_stream_callback_t voice_assist_noise_adapt_anc_stream = {
    .get_mic_cfg = app_voice_assist_noise_adapt_anc_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_noise_adapt_anc_cfg = {
    .voice_assist_callback = &voice_assist_noise_adapt_anc_stream,
    .assist_algo_dsp = &voice_assist_noise_adapt_anc_algo,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_noise_adapt_anc_init(void)
{
    _index = app_voice_assist_stream_register(user_name, &voice_assist_noise_adapt_anc_cfg, NULL, NULL);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_noise_adapt_anc_cfg);
    return 0;
}
#endif
