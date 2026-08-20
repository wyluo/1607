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
#ifdef VOICE_ASSIST_AUTO_EQ_SELECTION_ENABLED
#include <string.h>
#include "hal_trace.h"
#include "tgt_hardware.h"
#include "app_anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include "anc_assist.h"

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"auto_eq_selection";

uint32_t app_voice_assist_auto_eq_selection_open(void)
{
    app_anc_assist_open(_index);
    assist_enable_algo(_index, ASSIST_ALGO_NOISE);
    assist_enable_algo(_index, ASSIST_ALGO_AUTP_EQ);
    app_voice_assist_open_anc_assist(_index);

    return 0;
}

uint32_t app_voice_assist_auto_eq_selection_close(void)
{
    TRACE(0, "[%s] close", __func__);
    app_anc_assist_close(_index);
    assist_disable_algo(_index, ASSIST_ALGO_NOISE);
    assist_disable_algo(_index, ASSIST_ALGO_AUTP_EQ);
    app_voice_assist_close_anc_assist(_index);
    return 0;
}

anc_assist_user_mic_cfg_t app_voice_assist_auto_eq_selection_get_mic_cfg(void)
{
    uint32_t auto_eq_selection_mic_map = 0;
    anc_assist_user_mic_cfg_t auto_eq_selection_mic_cfg;
    auto_eq_selection_mic_map |= ANC_FB_MIC_CH_L | ANC_REF_MIC_CH_L;

  //  TRACE(0, "[%s] ANC_ASSIST_USER_AUTO_EQ_SELECTION", __func__);

    auto_eq_selection_mic_cfg.mic_ch_map = auto_eq_selection_mic_map;
    auto_eq_selection_mic_cfg.fs = 16000;

    return auto_eq_selection_mic_cfg;
}

// static voice_assist_algo_callback_t voice_assist_auto_eq_selection_algo = {

// };

static voice_assist_stream_callback_t voice_assist_auto_eq_selection_stream = {
    .get_mic_cfg         = app_voice_assist_auto_eq_selection_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_auto_eq_selection_cfg = {
    .voice_assist_callback = &voice_assist_auto_eq_selection_stream,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_auto_eq_selection_init(void)
{
    // app_voice_assist_dsp_register(_index, user_name, &voice_assist_auto_eq_selection_algo);
    _index = app_voice_assist_stream_register(user_name, &voice_assist_auto_eq_selection_cfg, NULL, NULL);

    return 0;
}
#endif
