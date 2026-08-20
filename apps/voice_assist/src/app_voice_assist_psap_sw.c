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
#ifdef VOICE_ASSIST_PSAP_SW_ENABLED
#include <string.h>
#include "tgt_hardware.h"
#include "app_anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include "anc_assist.h"
#include "hal_trace.h"

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"psap_sw";

uint32_t app_voice_assist_psap_sw_open(void)
{
    app_anc_assist_open(_index);
    assist_enable_algo(_index, ASSIST_ALGO_FF_HOWLING);
    assist_enable_algo(_index, ASSIST_ALGO_FB_HOWLING);
    assist_enable_algo(_index, ASSIST_ALGO_WIND);
    app_voice_assist_open_anc_assist(_index);

    return 0;
}

uint32_t app_voice_assist_psap_sw_close(void)
{
    app_anc_assist_close(_index);
    assist_disable_algo(_index, ASSIST_ALGO_FF_HOWLING);
    assist_disable_algo(_index, ASSIST_ALGO_FB_HOWLING);
    assist_disable_algo(_index, ASSIST_ALGO_WIND);
    app_voice_assist_close_anc_assist(_index);

    return 0;
}

anc_assist_user_mic_cfg_t app_voice_assist_psap_sw_get_mic_cfg(void)
{
    uint32_t psap_sw_mic_map = 0;
    anc_assist_user_mic_cfg_t psap_sw_mic_cfg;

    psap_sw_mic_map |= ANC_FF_MIC_CH_L | ANC_FB_MIC_CH_L | ANC_TALK_MIC_CH_L;
#if !defined(VOICE_ASSIST_STEREO)
    psap_sw_mic_map |= ANC_FF_MIC_CH_R | ANC_FB_MIC_CH_R;
#endif
    //TRACE(0, "[%s] ANC_ASSIST_USER_PSAP_SW", __func__);
#if defined(ASSIST_LOW_RAM_MOD)
    //If ASSIST LOW RAM MOD is ON, we should abandon some function.
    ASSERT(0, "Do not support howling when ASSIST_LOW_RAM_MOD is ON!!!");
#endif

    psap_sw_mic_cfg.mic_ch_map = psap_sw_mic_map;
    psap_sw_mic_cfg.fs = 16000;

    return psap_sw_mic_cfg;
}

// static voice_assist_algo_callback_t voice_assist_psap_sw_algo = {

// };

static voice_assist_stream_callback_t voice_assist_psap_sw_stream = {
    .get_mic_cfg         = app_voice_assist_psap_sw_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_psap_sw_cfg = {
    .voice_assist_callback = &voice_assist_psap_sw_stream,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_psap_sw_init(void)
{
    // app_voice_assist_dsp_register(&_index, user_name, &voice_assist_psap_sw_algo);
    _index = app_voice_assist_stream_register(user_name, &voice_assist_psap_sw_cfg, NULL, NULL);

    return 0;
}
#endif
