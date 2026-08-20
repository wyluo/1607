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
#include "hal_trace.h"
bool infrasound_fadeout_flag;
#ifdef VOICE_ASSIST_WD_ENABLED
#include <string.h>
#include "tgt_hardware.h"
#include "anc_assist.h"
#include "app_anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include "app_voice_assist_wd.h"
#include "cmsis.h"

static uint32_t _voice_assist_wd_callback(anc_assist_frame_data_t *input_data);

static uint32_t out_ear_ticks = 0;
static uint32_t in_ear_ticks = 0;
static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"wd";

#define MAX_WD_TICKS (133 * 3)

static wd_status_t last_wd_status[2] = {WD_STATUS_OUT_EAR, WD_STATUS_OUT_EAR};

extern bool g_gain_switch_flag;
static uint32_t _voice_assist_wd_callback(anc_assist_frame_data_t *input_data)
{
    // TRACE(0, "[%s] len = %d", __func__, len);
    static const uint8_t* const ptr_name = (const uint8_t*)"anc";
    AncAssistRes *anc_assist_res = ((voice_anc_msg_t *)voice_assist_get_user_ptr(ptr_name))->res;
    ASSERT(anc_assist_res != NULL, "[%s] anc_assist_res is NULL", __func__);

    for (uint8_t i = 0, j = 0; i < 2 * MAX_FB_CHANNEL_NUM; i += 2, j++) {
        anc_assist_algo_status_t wd_changed = anc_assist_res->wd_changed[j];
        wd_status_t wd_status = anc_assist_res->wd_status[j];

        if (wd_changed == ANC_ASSIST_ALGO_STATUS_CHANGED) {
            if (wd_status == WD_STATUS_IN_EAR) {
                TRACE(0, "[%s] FB %d change to WD_STATUS_IN_EAR", __func__, j);
            } else {
                TRACE(0, "[%s] FB %d change to WD_STATUS_OUT_EAR", __func__, j);
            }

            out_ear_ticks = 0;
            in_ear_ticks = 0;
            last_wd_status[i] = wd_status;
        } else if (last_wd_status[i] == WD_STATUS_OUT_EAR) {
            // TRACE(2, "[%s] tick %d", __FUNCTION__, out_ear_ticks);
            if (out_ear_ticks++ == MAX_WD_TICKS) {
                g_gain_switch_flag = true;
                app_voice_assist_wd_close();
                infrasound_fadeout_flag = true;
                break;
            }
        } else if (last_wd_status[i] == WD_STATUS_IN_EAR) {
            // TRACE(2, "[%s] in_ear tick %d", __FUNCTION__, in_ear_ticks);
            if (in_ear_ticks++ == MAX_WD_TICKS) {
                g_gain_switch_flag = true;
                app_voice_assist_wd_close();
                infrasound_fadeout_flag = true;
                break;
            }
        }
    }

    return 0;
}

anc_assist_user_mic_cfg_t app_voice_assist_wd_get_mic_cfg(void)
{
    uint32_t wd_mic_map = 0;
    anc_assist_user_mic_cfg_t wd_mic_cfg;

    wd_mic_map |= ANC_FB_MIC_CH_L | ANC_REF_MIC_CH_L;
#if !defined(VOICE_ASSIST_STEREO)
    wd_mic_map |= ANC_FB_MIC_CH_R;
#endif

    wd_mic_cfg.mic_ch_map = wd_mic_map;
    wd_mic_cfg.fs = 16000;

    return wd_mic_cfg;
}

#ifndef ANC_SPK_CH
#define ANC_SPK_CH				(AUD_CHANNEL_MAP_CH0)
#endif

uint32_t app_voice_assist_wd_get_spk(void)
{
    uint32_t wd_spk_ch = 0;
    wd_spk_ch |= ANC_SPK_CH;;
    TRACE(0, "[%s] ANC_ASSIST_USER_WD", __func__);

    return wd_spk_ch;
}

static const voice_assist_algo_callback_t voice_assist_wd_algo = {
    .cap_process            = _voice_assist_wd_callback,
};

static const voice_assist_stream_callback_t voice_assist_wd_stream = {
    .get_mic_cfg            = app_voice_assist_wd_get_mic_cfg,
    .get_spk_ch_map         = app_voice_assist_wd_get_spk,
};
#endif

int32_t app_voice_assist_wd_open(void)
{
#ifdef VOICE_ASSIST_WD_ENABLED
    app_anc_assist_open(_index);
    assist_enable_algo(_index, ASSIST_ALGO_PILOT);
    app_voice_assist_open_anc_assist(_index);

    out_ear_ticks = 0;
    in_ear_ticks = 0;

    for (uint32_t i = 0; i < ARRAY_SIZE(last_wd_status); i++) {
        last_wd_status[i] = WD_STATUS_OUT_EAR;
    }
#endif
    return 0;
}

int32_t app_voice_assist_wd_close(void)
{
#ifdef VOICE_ASSIST_WD_ENABLED
    app_anc_assist_close(_index);
    assist_disable_algo(_index, ASSIST_ALGO_PILOT);
    app_voice_assist_close_anc_assist(_index);
#endif
    return 0;
}

int32_t app_voice_assist_wd_init(void)
{
#ifdef VOICE_ASSIST_WD_ENABLED
    _index = app_voice_assist_stream_register(user_name, &voice_assist_wd_stream, NULL, NULL);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_wd_algo);
#endif
    return 0;
}
