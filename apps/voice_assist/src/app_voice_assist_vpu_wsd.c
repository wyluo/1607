/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifdef VOICE_ASSIST_VPU_WSD_ENABLED
#include "hal_trace.h"
#include "anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include "app_anc_assist.h"
#include "app_voice_assist_vpu_wsd.h"
#include "app_anc.h"
#include "cmsis_os.h"
#include "cmsis.h"
#include "tgt_hardware.h"

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"vpu_wsd";
static int32_t _voice_assist_vpu_wsd_callback(anc_assist_frame_data_t *buf);

static bool last_vpu_wsd_flag = 0;
// static app_anc_mode_t last_anc_mode = APP_ANC_MODE_QTY;


int32_t app_voice_assist_vpu_wsd_open(void)
{
    TRACE(0, "[%s] vpu wsd open stream", __func__);

    app_anc_assist_open(_index);
    assist_enable_algo(_index, ASSIST_ALGO_VPU_WSD);
    assist_enable_algo(_index, ASSIST_ALGO_VPU_AEC);
    app_voice_assist_open_anc_assist(_index);
    // app_anc_switch(APP_ANC_MODE1);

    last_vpu_wsd_flag = 0;

    return 0;
}

int32_t app_voice_assist_vpu_wsd_close(void)
{
    TRACE(0, "[%s] vpu wsd close stream", __func__);

    app_anc_assist_close(_index);
    assist_disable_algo(_index, ASSIST_ALGO_VPU_WSD);
    assist_disable_algo(_index, ASSIST_ALGO_VPU_AEC);
    app_voice_assist_close_anc_assist(_index);

    // app_anc_switch(APP_ANC_MODE_OFF);
    return 0;
}

static int32_t _voice_assist_vpu_wsd_callback(anc_assist_frame_data_t *buf)
{
    static const uint8_t* const ptr_name = (const uint8_t*)"anc";
    AncAssistRes * assist_res = ((voice_anc_msg_t *)voice_assist_get_user_ptr(ptr_name))->res;
    ASSERT(assist_res != NULL, "[%s] assist_res is NULL", __func__);

    bool vpu_wsd_flag = assist_res->vpu_wsd_flag;

    /*
     * when vpu_wsd 0 -> 1, switch to TT
     * when vpu_wsd 1 -> 0, start timer, when timer arrive, switch to ANC.
     */
    if (last_vpu_wsd_flag != vpu_wsd_flag) {
        last_vpu_wsd_flag = vpu_wsd_flag;
        TRACE(0, "[%s] Change to %d", __func__, vpu_wsd_flag);
        // last_anc_mode = app_anc_get_curr_mode();

        if (vpu_wsd_flag == true) {
            // if (app_anc_get_curr_mode() != APP_ANC_MODE6) {
            //     app_anc_switch(APP_ANC_MODE6);
            // }
        } else {
        }
    }

    return 0;
}

static anc_assist_user_mic_cfg_t app_voice_assist_vpu_wsd_get_mic_cfg(void)
{
    uint32_t vpu_wsd_mic_map = 0;
    anc_assist_user_mic_cfg_t vpu_wsd_mic_cfg;

    vpu_wsd_mic_map |= ANC_FF_MIC_CH_L | ANC_VPU_MIC_CH | ANC_REF_MIC_CH_L;

   // TRACE(0, "[%s] ANC_ASSIST_USER_VPU_WSD", __func__);

    vpu_wsd_mic_cfg.mic_ch_map = vpu_wsd_mic_map;
    vpu_wsd_mic_cfg.fs = 16000;

    return vpu_wsd_mic_cfg;
}

static voice_assist_algo_callback_t voice_assist_vpu_wsd_algo = {
    .cap_process = _voice_assist_vpu_wsd_callback,
};

static voice_assist_stream_callback_t voice_assist_vpu_wsd_stream = {
    .get_mic_cfg = app_voice_assist_vpu_wsd_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_vpu_wsd_cfg = {
    .voice_assist_callback = &voice_assist_vpu_wsd_stream,
    .assist_algo_dsp = &voice_assist_vpu_wsd_algo,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_vpu_wsd_init(void)
{
    _index = app_voice_assist_stream_register(user_name, &voice_assist_vpu_wsd_cfg, NULL, NULL);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_vpu_wsd_cfg);

    return 0;
}
#endif