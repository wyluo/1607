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
#ifdef VOICE_ASSIST_CONVERSATION_AWARENESS_ENABLED
#include "hal_trace.h"
#include "anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include "app_anc_assist.h"
#include "app_voice_assist_conversation_awareness.h"
#include "app_anc.h"
#include "cmsis_os.h"
#include "cmsis.h"
#include "tgt_hardware.h"

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"conversation_awareness";
static int32_t _voice_assist_conversation_awareness_callback(anc_assist_frame_data_t *buf);

static bool last_conversation_awareness_flag = 0;
// static app_anc_mode_t last_anc_mode = APP_ANC_MODE_QTY;

int32_t app_voice_assist_conversation_awareness_open(void)
{
    TRACE(0, "[%s] conversation awareness open stream", __func__);

    app_anc_assist_open(_index);
    assist_enable_algo(_index, ASSIST_ALGO_AI_VAD);
    assist_enable_algo(_index, ASSIST_ALGO_VPU_VAD);
    assist_enable_algo(_index, ASSIST_ALGO_VPU_AEC);
    assist_enable_algo(_index, ASSIST_ALGO_CONVERSATION_AWARENESS);
    app_voice_assist_open_anc_assist(_index);

    // app_anc_switch(APP_ANC_MODE1);

    last_conversation_awareness_flag = 0;

    return 0;
}

int32_t app_voice_assist_conversation_awareness_close(void)
{
    TRACE(0, "[%s] conversation awareness close stream", __func__);

    app_anc_assist_close(_index);
    assist_disable_algo(_index, ASSIST_ALGO_AI_VAD);
    assist_disable_algo(_index, ASSIST_ALGO_VPU_VAD);
    assist_disable_algo(_index, ASSIST_ALGO_VPU_AEC);
    assist_disable_algo(_index, ASSIST_ALGO_CONVERSATION_AWARENESS);
    app_voice_assist_close_anc_assist(_index);

    // app_anc_switch(APP_ANC_MODE_OFF);
    return 0;
}

static int32_t _voice_assist_conversation_awareness_callback(anc_assist_frame_data_t *buf)
{
    static const uint8_t* const ptr_name = (const uint8_t*)"anc";
    AncAssistRes * assist_res = ((voice_anc_msg_t *)voice_assist_get_user_ptr(ptr_name))->res;
    ASSERT(assist_res != NULL, "[%s] assist_res is NULL", __func__);

    bool conversation_awareness_flag = assist_res->conversation_awareness_flag;

    /*
     * when conversation_awareness_flag 0 -> 1, switch to TT
     * when conversation_awareness_flag 1 -> 0, start timer, when timer arrive, switch to ANC.
     */
    if (last_conversation_awareness_flag != conversation_awareness_flag) {
        last_conversation_awareness_flag = conversation_awareness_flag;
        TRACE(0, "[%s] Change to %d", __func__, conversation_awareness_flag);

        if (conversation_awareness_flag == true) {
            // last_anc_mode = app_anc_get_curr_mode();
            // if (app_anc_get_curr_mode() != APP_ANC_MODE6) {
            //     app_anc_switch(APP_ANC_MODE6);
            // }
        } else {
        }
    }

    return 0;
}

static anc_assist_user_mic_cfg_t app_voice_assist_conversation_awareness_get_mic_cfg(void)
{
    uint32_t conversation_awareness_mic_map = 0;
    anc_assist_user_mic_cfg_t conversation_awareness_mic_cfg;

    conversation_awareness_mic_map |= ANC_REF_MIC_CH_L | ANC_VPU_MIC_CH | ANC_FF_MIC_CH_L;

   // TRACE(0, "[%s] ANC_ASSIST_USER_CONVERSATION_AWARENESS", __func__);

    conversation_awareness_mic_cfg.mic_ch_map = conversation_awareness_mic_map;
    conversation_awareness_mic_cfg.fs = 16000;

    return conversation_awareness_mic_cfg;
}

static voice_assist_algo_callback_t voice_assist_conversation_awareness_algo = {
    .cap_process = _voice_assist_conversation_awareness_callback,
};

static voice_assist_stream_callback_t voice_assist_conversation_awareness_stream = {
    .get_mic_cfg = app_voice_assist_conversation_awareness_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_conversation_awareness_cfg = {
    .voice_assist_callback = &voice_assist_conversation_awareness_stream,
    .assist_algo_dsp = &voice_assist_conversation_awareness_algo,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_conversation_awareness_init(void)
{
    _index = app_voice_assist_stream_register(user_name, &voice_assist_conversation_awareness_cfg, NULL, NULL);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_conversation_awareness_cfg);

    return 0;
}
#endif