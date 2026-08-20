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
#ifdef VOICE_ASSIST_PROMPT_LEAK_DETECT_ENABLED
#include <string.h>
#include "hal_trace.h"
#include "tgt_hardware.h"
#include "anc_assist.h"
#include "app_anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include "app_voice_assist_prompt_leak_detect.h"
#include "arm_math.h"
#include "speech_memory.h"
#include "app_anc.h"

static int32_t _voice_assist_prompt_leak_detect_callback(anc_assist_frame_data_t *buf);

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"prompt_leak_detect";
static int is_running= 0;
static int cfg_set_flag = 0;
static int output_mode_num = 0;

int32_t app_voice_assist_prompt_leak_detect_set_working_status(int32_t status)
{
    assist_prompt_set_working_status(status);
    return 0;
}

int32_t app_voice_assist_prompt_leak_detect_open(void)
{
    is_running = 1;
    output_mode_num = 0;
    TRACE(0,"[%s] @@@@@@@ open",__func__);
    TRACE(0,"@@@@@@@ before %d",output_mode_num);
    cfg_set_flag = 0;

    app_anc_assist_open(_index);
    assist_enable_algo(_index, ASSIST_ALGO_PROMPT);
    app_voice_assist_open_anc_assist(_index);

    return 0;
}

static float final_band1 = 0;
static float final_band2 = 0;
static float final_band3 = 0;
int32_t app_anc_assist_get_prompt_anc_index(int32_t *anc_index,int channel_idx, float *band1, float *band2, float *band3);
int32_t app_voice_assist_prompt_leak_detect_close(void)
{
    if(is_running == 1) {
        is_running = 0;
        TRACE(0,"[%s] @@@@@@@ close",__func__);

        app_anc_assist_get_prompt_anc_index(&output_mode_num,0,&final_band1,&final_band2,&final_band3);
        TRACE(0,"@@@@@@@ mode_index %d",output_mode_num);
#if defined(ANC_APP)
        app_anc_switch(1);
#endif
        app_anc_assist_close(_index);
        assist_disable_algo(_index, ASSIST_ALGO_PROMPT);
        app_voice_assist_close_anc_assist(_index);
    }
    return 0;
}

static int32_t _voice_assist_prompt_leak_detect_callback(anc_assist_frame_data_t *buf)
{
    return 0;
}

anc_assist_user_mic_cfg_t app_voice_assist_prompt_leak_detect_get_mic_cfg(void)
{
    uint32_t prompt_leak_detect_mic_map = 0;
    anc_assist_user_mic_cfg_t prompt_leak_detect_mic_cfg;

    prompt_leak_detect_mic_map |= ANC_FB_MIC_CH_L | ANC_FF_MIC_CH_L | ANC_REF_MIC_CH_L;
#if defined(VOICE_ASSIST_STEREO)
    prompt_leak_detect_mic_map |= ANC_FB_MIC_CH_R | ANC_FF_MIC_CH_R;
#endif

    //TRACE(0, "[%s] ANC_ASSIST_USER_PROMPT_LEAK_DETECT", __func__);

    prompt_leak_detect_mic_cfg.mic_ch_map = prompt_leak_detect_mic_map;
    prompt_leak_detect_mic_cfg.fs = 16000;

    return prompt_leak_detect_mic_cfg;
}

static const voice_assist_algo_callback_t voice_assist_prompt_leak_detect_algo = {
    .cap_process = _voice_assist_prompt_leak_detect_callback,
};

static const voice_assist_stream_callback_t voice_assist_prompt_leak_detect_stream = {
    .get_mic_cfg = app_voice_assist_prompt_leak_detect_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_prompt_leak_detect_cfg = {
    .voice_assist_callback = &voice_assist_prompt_leak_detect_stream,
    .assist_algo_dsp = &voice_assist_prompt_leak_detect_algo,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_prompt_leak_detect_init(void)
{
    is_running = 0;
    _index = app_voice_assist_stream_register(user_name, &voice_assist_prompt_leak_detect_cfg, NULL, NULL);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_prompt_leak_detect_cfg);
    return 0;
}

#endif
