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
#ifdef VOICE_ASSIST_ASC_ENABLED
#include "hal_trace.h"
#include "tgt_hardware.h"
#include "anc_assist.h"
#include "app_anc_assist.h"
#include "app_voice_assist_anc.h"
#include "app_voice_assist_asc.h"
#include "nn_asc.h"
#include "string.h"
#if defined(APP_MCPP_CLI)
#include "app_mcpp_comm.h"
#include "app_mcpp.h"
#include "mcpp_server.h"
#include "voice_assist_asc_mcpp.h"
#include "hal_sysfreq.h"
#include "app_voice_assist_anc_assist.h"
#endif
#ifdef VOICE_ASSIST_FIR_LMS_ENABLED
#include "app_voice_assist_fir_lms.h"
static int8_t mode_trans_table[ASC_MODE_QTY];
static void _voice_assist_asc_mode_trans_table_init(void)
{
    mode_trans_table[MODE_COMMUTE] = NOISE_ADAPT_ANC;
    mode_trans_table[MODE_NON_COMMUTE] = NOISE_ADAPT_HT;
    mode_trans_table[MODE_Default] = NOISE_ADAPT_DEFAULT;
}
#endif


#include "audio_dump.h"
#define AUDIO_STREAM_TEST_AUDIO_DUMP

static uint32_t _index;
static POSSIBLY_UNUSED const uint8_t* const user_name = (const uint8_t*)"asc";
#define ANC_ASSIST_USER_ASC (_index)

static AscMode last_asc_mode_res = ASC_MODE_QTY;

POSSIBLY_UNUSED static ASC_MCPP_INTERACT_DATA_T interact_data;
POSSIBLY_UNUSED static ASC_MCPP_INTERACT_DATA_T interact_data_cache;
static bool g_interact_data_cache_change_flag = false;
POSSIBLY_UNUSED static uint16_t asc_result[VOICE_ASSIST_ASC_BLOCK_SIZE];

static void _voice_assist_asc_ctrl_callback_cache(int32_t ctl, void *ptr, uint16_t ptr_len)
{
    TRACE(0, "[%s] ctl: %d, ptr: %p, ptr_len: %d", __func__, ctl, ptr, ptr_len);
    if(ptr_len == sizeof(ASC_MCPP_INTERACT_DATA_T)){
        memcpy((uint8_t *)&interact_data_cache, (uint8_t *)ptr, sizeof(ASC_MCPP_INTERACT_DATA_T));
        g_interact_data_cache_change_flag = 1;
    }
}

POSSIBLY_UNUSED static int32_t _voice_assist_asc_ctrl_callback(ASC_MCPP_INTERACT_DATA_T *data)
{
    if (data->sub_cmd == ASC_MCPP_INTERACT_CMD_RETURN_RES){
        AscMode asc_mode_res;
        memcpy(&asc_mode_res, data->buf, sizeof(AscMode));

        if (asc_mode_res != last_asc_mode_res){
            TRACE(0, "[%s] asc_mode change to %d from %d", __func__, asc_mode_res, last_asc_mode_res);
#ifdef VOICE_ASSIST_FIR_LMS_ENABLED
            if (last_asc_mode_res == ASC_MODE_QTY){
                app_voice_assist_fir_lms_set_adapt_control_status(mode_trans_table[asc_mode_res],1);
            }
            else {
            app_voice_assist_fir_lms_set_adapt_control_status(mode_trans_table[asc_mode_res],0);
            }
#endif
            last_asc_mode_res = asc_mode_res;
        }
    }

    return 0;
}

int32_t app_voice_assist_asc_open(void)
{
    TRACE(0, "[%s] asc open stream", __func__);

#if defined(APP_MCPP_CLI)
    static ASC_MCPP_PCM_INFO_T pcm_info;
    pcm_info.sample_rate = VOICE_ASSIST_ASC_SAMPLE_RATE;
    pcm_info.sample_bytes = sizeof(int16_t);
    pcm_info.frame_len = VOICE_ASSIST_ASC_BLOCK_SIZE;
    // pcm_info.algo_frame_len = VOICE_ASSIST_ASC_BLOCK_SIZE;
    pcm_info.algo_frame_len = VOICE_ASSIST_ASC_BLOCK_SIZE*27;
    pcm_info.channel_num = 1;

    asc_mcpp_enable(true);
    asc_mcpp_capture_ctrl_callback_register(_voice_assist_asc_ctrl_callback_cache);
    asc_mcpp_capture_open(&pcm_info);
#endif

    _voice_assist_asc_mode_trans_table_init();

    last_asc_mode_res = ASC_MODE_QTY;
    app_anc_assist_open(ANC_ASSIST_USER_ASC);

#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)        
    audio_dump_init(VOICE_ASSIST_ASC_BLOCK_SIZE, sizeof(int16_t), 2);
#endif

    return 0;
}

int32_t app_voice_assist_asc_close(void)
{
    TRACE(0, "[%s] asc close stream", __func__);

    app_anc_assist_close(ANC_ASSIST_USER_ASC);

#if defined(APP_MCPP_CLI)
    asc_mcpp_capture_ctrl_callback_register(NULL);
    asc_mcpp_capture_close();
#endif

#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)
    audio_dump_deinit();
#endif

    return 0;
}

#if !defined(MCX_DSP_NODE)
static int32_t _voice_assist_asc_callback(anc_assist_frame_data_t *buf)
{
    // TRACE(0, "[%s] ...", __func__);
    uint32_t ff_ch_index = 0;
    app_anc_assist_get_mic_buf_index(ANC_FF_MIC_CH_L, &ff_ch_index);

#if defined(APP_MCPP_CLI)
    float *ff_mic = buf->adc_ch_buf[ff_ch_index];
    static int16_t input_data[VOICE_ASSIST_ASC_BLOCK_SIZE];
    uint32_t frame_len = buf->frame_len;
    ASSERT(frame_len % VOICE_ASSIST_ASC_BLOCK_SIZE == 0, "[%s] frame_len(%d) is error", __func__, buf->frame_len);
    uint32_t loop_cnt = frame_len / VOICE_ASSIST_ASC_BLOCK_SIZE;

    // TRACE(1,"[%s] frame_len: %d, loop_cnt: %d", __func__, frame_len, loop_cnt);
    for (uint32_t cnt = 0; cnt < loop_cnt; cnt++){
        for(uint32_t i = 0;i < VOICE_ASSIST_ASC_BLOCK_SIZE; i++){
            input_data[i] = (int16_t)(ff_mic[i + cnt * VOICE_ASSIST_ASC_BLOCK_SIZE] / 256.0);
        }

#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)
        audio_dump_add_channel_data(0, input_data, VOICE_ASSIST_ASC_BLOCK_SIZE);
#endif

        APP_MCPP_PCM_T pcm_cfg;
        memset(&pcm_cfg, 0, sizeof(pcm_cfg));
        pcm_cfg.in = input_data;
        pcm_cfg.out = input_data;

        asc_mcpp_capture_process(&pcm_cfg);

        if (g_interact_data_cache_change_flag) {
            memcpy(&interact_data, &interact_data_cache, sizeof(ASC_MCPP_INTERACT_DATA_T));
            g_interact_data_cache_change_flag = 0;
            _voice_assist_asc_ctrl_callback(&interact_data);
        }

        for(uint32_t i = 0;i < VOICE_ASSIST_ASC_BLOCK_SIZE; i++)
            asc_result[i] = (uint16_t)((uint16_t)last_asc_mode_res*32760/4);
#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)
        audio_dump_add_channel_data(1, asc_result, VOICE_ASSIST_ASC_BLOCK_SIZE);
        audio_dump_run();
#endif
    } 
#endif

    return 0;
}

static anc_assist_user_mic_cfg_t app_voice_assist_asc_get_mic_cfg(void)
{
    uint32_t asc_mic_map = 0;
    anc_assist_user_mic_cfg_t asc_mic_cfg;

    asc_mic_map |= ANC_FF_MIC_CH_L;

   // TRACE(0, "[%s] ANC_ASSIST_USER_ASC", __func__);
    AncAssistConfig *cfg = app_voice_assist_get_anc_cfg();
    cfg->enable_list_cfg.asc_en = true;

    asc_mic_cfg.mic_ch_map = asc_mic_map;
    asc_mic_cfg.fs = 16000;

    return asc_mic_cfg;
}

static voice_assist_algo_callback_t voice_assist_asc_algo = {
    .cap_process = _voice_assist_asc_callback,
};

static voice_assist_stream_callback_t voice_assist_asc_stream = {
    .get_mic_cfg = app_voice_assist_asc_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_asc_cfg = {
    .voice_assist_callback = &voice_assist_asc_stream,
    .assist_algo_dsp = &voice_assist_asc_algo,
// todoaamark
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_asc_init(void)
{
    _index = app_voice_assist_stream_register(user_name, &voice_assist_asc_cfg, NULL, NULL);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_asc_cfg);

    return 0;
}
#endif
#endif