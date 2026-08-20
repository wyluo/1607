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
#ifdef VOICE_ASSIST_ONESHOT_ADAPT_ANC_ENABLED
#include <string.h>
#include "hal_trace.h"
#include "tgt_hardware.h"
#include "app_anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include "app_voice_assist_oneshot_adapt_anc.h"
#include "anc_select_mode.h"
#include "anc_assist.h"


#include "aud_section.h"
#include "anc_process.h"
#include "arm_math.h"
#include "audio_dump.h"
#include "app_utils.h"
#include "heap_api.h"

// #define ONESHOT_ADAPT_ANC_DUMP

#ifdef ONESHOT_ADAPT_ANC_DUMP
static short tmp_data[120];
#endif

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"oneshot_adapt_anc";

static int local_close_cnt = 0;
static int g_best_mode_index;

static uint32_t g_ff_ch = 0;
static uint32_t g_fb_ch = 0;
static uint32_t g_mic_index_buf[2];

// local anc settings for adaptive anc
static const struct_anc_cfg POSSIBLY_UNUSED AncFirCoef_50p7k_mode0;

struct_anc_cfg const * POSSIBLY_UNUSED anc_mode_list[6] = {
    &AncFirCoef_50p7k_mode0,
    &AncFirCoef_50p7k_mode0,
    &AncFirCoef_50p7k_mode0,
    &AncFirCoef_50p7k_mode0,
    &AncFirCoef_50p7k_mode0,
    &AncFirCoef_50p7k_mode0,
};

// gain search list for algo
// mode search list for mode gain



static int custom_error_mapping(float diff, int mode){
    return 1;
}

AncSelectModeState * anc_select_mode_st = NULL;
SELECT_MODE_CFG_T anc_select_mode_cfg = {
        .sample_rate = 16000, // sample rate, same as anc_assist_module
        .frame_size = 120, // frame size, same as anc_assist_modult

        .process_debug = 1,  // show debug log for process
        .snr_debug = 0,   // not show debug lof for snr
        .snr_on = 0,  // set snr function not affect procedure

        .wait_period = 50, // wait period for change anc, here is about 30*7.5 ms
        .test_period = 90, // time for whole test, total time is 80*7.5ms

        .mode_test_num = 4, // the upper bound for gain adapt, pnc_mode_list[49]

        .fb_power_thd = 0, // the fb energy lower bound for mode adapt
        .ff_power_thd = 0, // the fb energy upper bound for mode adapt

        .analysis_freq_upper = 800,
        .analysis_freq_lower = 200,

        .min_db_diff = 20, // the min diff for adaption, avoid the mistaken from in-ear detection
};

static int32_t _voice_assist_oneshot_adapt_anc_callback(anc_assist_frame_data_t *buf);

static enum ONESHOT_ADAPTIVE_ANC_STATE oneshot_adaptive_anc_state = ONESHOT_ADAPTIVE_ANC_STATE_RUNNING;

#define ADAPT_ANC_HEAP_SIZE (40*1024)
static uint8_t heap_buf[ADAPT_ANC_HEAP_SIZE];
int32_t app_voice_assist_oneshot_adapt_anc_open(void)
{
    TRACE(0, "[%s] oneshot adapt anc start stream", __func__);

    app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_208M);

    oneshot_adaptive_anc_state = ONESHOT_ADAPTIVE_ANC_STATE_RUNNING;
    app_anc_assist_open(_index);
    assist_enable_algo(_index, ASSIST_ALGO_FF_HOWLING);
    assist_enable_algo(_index, ASSIST_ALGO_FB_HOWLING);
    assist_enable_algo(_index, ASSIST_ALGO_WIND);
    app_voice_assist_open_anc_assist(_index);

    local_close_cnt = 0;

    //create st
    AncSelectModeState * tmp_st = anc_select_mode_create(&anc_select_mode_cfg, custom_error_mapping,heap_buf,ADAPT_ANC_HEAP_SIZE);
    if(tmp_st != NULL){
        anc_select_mode_st = tmp_st;
    }

    // close fb anc for adaptive anc, it is better not to open it during the init state
    TRACE(2,"[adapt_anc_action] change mode %d ",0);
    anc_set_cfg(anc_mode_list[0], ANC_FEEDFORWARD, ANC_GAIN_NO_DELAY);
    anc_set_gain(0,0,ANC_FEEDBACK);
#ifdef ONESHOT_ADAPT_ANC_DUMP
    audio_dump_init(120,sizeof(short),2);
#endif
    return 0;
}

int32_t app_voice_assist_oneshot_adapt_anc_close(void)
{
    oneshot_adaptive_anc_state = ONESHOT_ADAPTIVE_ANC_STATE_STOP;
    TRACE(0, "[%s] oneshot adapt anc close stream", __func__);

#ifdef ONESHOT_ADAPT_ANC_DUMP
    audio_dump_deinit();
#endif
    return 0;
}

// TODO: update for multi-channel feedforward/feedback microphone
static int32_t _voice_assist_oneshot_adapt_anc_callback(anc_assist_frame_data_t * buf)
{
    if(oneshot_adaptive_anc_state == ONESHOT_ADAPTIVE_ANC_STATE_STOP){
        TRACE(2,"[%s] stop in callback func with state %d",__func__,oneshot_adaptive_anc_state);
        anc_select_mode_destroy(anc_select_mode_st);
        // app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
        oneshot_adaptive_anc_state = ONESHOT_ADAPTIVE_ANC_STATE_POST_STOP;

        TRACE(0, "[%s] noise adapt anc close stream", __func__);
        app_anc_assist_close(_index);
        assist_disable_algo(_index, ASSIST_ALGO_FF_HOWLING);
        assist_disable_algo(_index, ASSIST_ALGO_FB_HOWLING);
        assist_disable_algo(_index, ASSIST_ALGO_WIND);
        app_voice_assist_close_anc_assist(_index);
        return 0;
    } else if(oneshot_adaptive_anc_state == ONESHOT_ADAPTIVE_ANC_STATE_POST_STOP){
        TRACE(2,"[%s] stop in callback func with state %d",__func__,oneshot_adaptive_anc_state);
        return 0;
    }
    // deal with input values

    uint32_t mic_buf_index;
    app_anc_assist_get_mic_buf_index(g_ff_ch, &mic_buf_index);
    float * ff_data = buf->adc_ch_buf[mic_buf_index];
    app_anc_assist_get_mic_buf_index(g_fb_ch, &mic_buf_index);
    float * fb_data = buf->adc_ch_buf[mic_buf_index];
    uint32_t len = buf->frame_len;
    static const uint8_t* const ptr_name = (const uint8_t*)"anc";
    AncAssistRes * assist_res = ((voice_anc_msg_t *)voice_assist_get_user_ptr(ptr_name))->res;
    ASSERT(assist_res != NULL, "[%s] assist_res is NULL", __func__);
    int wind_status = 0; // will not pause algo
    // check working status
    if(assist_res->wind_status != WIND_STATUS_NONE
    || any_of_u32(assist_res->noise_status, assist_res->ff_ch_num, NOISE_STATUS_QUIET_ANC)
    || any_of_u32(assist_res->ff_howling_status, assist_res->ff_ch_num, HOWLING_STATUS_HOWLING)
    || any_of_u32(assist_res->fb_howling_status, assist_res->fb_ch_num, HOWLING_STATUS_HOWLING)
    || any_of_u32(assist_res->hybrid_howling_status, assist_res->fb_ch_num, HOWLING_STATUS_HOWLING)){
        wind_status = 1; // will pause algo
    }

#ifdef ONESHOT_ADAPT_ANC_DUMP
    audio_dump_clear_up();
    for(int i = 0; i< len; i++){
        tmp_data[i] = (short)(ff_data[i]/256);
    }
    audio_dump_add_channel_data(0,tmp_data,len);
    for(int i = 0; i< len; i++){
        tmp_data[i] = (short)(fb_data[i]/256);
    }
    audio_dump_add_channel_data(1,tmp_data,len);
    audio_dump_run();
#endif

    for(int i = 0; i< len; i++){
        ff_data[i] = ff_data[i]/ 256;
        fb_data[i] = fb_data[i]/ 256;
    }

    SELECT_MODE_RESULT_T res = anc_select_process(anc_select_mode_st,ff_data,fb_data,len,wind_status);
    // TRACE(2,"res state: current_mode : %d denoise_score: %d best_mode: %d",res.current_mode,(int)(100*res.denoise_score),res.best_mode);
    // TRACE(2,"res state: snr: %d fb: %d ff: %d min_diff: %d",res.snr_stop_flag,res.fb_pwr_stop_flag,res.ff_pwr_stop_flag,res.min_diff_stop_flag);
    if(res.snr_stop_flag == 1 || res.fb_pwr_stop_flag == 1 || res.ff_pwr_stop_flag == 1 || res.min_diff_stop_flag == 1){
        // if you want to stop when you meet wrong condition
        // app_voice_assist_oneshot_adapt_anc_close();
        // return 0;
    }

    // keep running to the end
    if(res.current_mode >= 0){
        TRACE(2,"[adapt_anc_action] change mode %d ",res.current_mode);
        anc_set_cfg(anc_mode_list[res.current_mode], ANC_FEEDFORWARD, ANC_GAIN_NO_DELAY);
    }

    if(res.best_mode >= 0 && res.normal_stop_flag == 1){
        TRACE(2,"[adapt_anc_action] test stop, change mode %d",res.best_mode);
        anc_set_cfg(anc_mode_list[res.best_mode], ANC_FEEDFORWARD, ANC_GAIN_NO_DELAY);
        g_best_mode_index = res.best_mode;
        app_voice_assist_oneshot_adapt_anc_close();
    }

    return 0;
}

anc_assist_user_mic_cfg_t app_voice_assist_oneshot_adapt_anc_get_mic_cfg(void)
{
    uint32_t oneshot_adapt_anc_mic_map = 0;
    anc_assist_user_mic_cfg_t oneshot_adapt_anc_mic_cfg;

    oneshot_adapt_anc_mic_map |= ANC_FF_MIC_CH_L | ANC_FB_MIC_CH_L | ANC_TALK_MIC_CH_L;
#if !defined(IBRT)
    oneshot_adapt_anc_mic_map |= ANC_FF_MIC_CH_R | ANC_FB_MIC_CH_R;
#endif
   // TRACE(0, "[%s] ANC_ASSIST_USER_ONESHOT_ADAPT_ANC", __func__);
#if defined(ASSIST_LOW_RAM_MOD)
    //If ASSIST LOW RAM MOD is ON, we should abandon some function.
    ASSERT(0, "Do not support howling when ASSIST_LOW_RAM_MOD is ON!!!");
#endif
    oneshot_adapt_anc_mic_cfg.mic_ch_map = oneshot_adapt_anc_mic_map;
    oneshot_adapt_anc_mic_cfg.fs = 16000;

    return oneshot_adapt_anc_mic_cfg;
}

static const voice_assist_algo_callback_t voice_assist_oneshot_adapt_anc_algo = {
    .cap_process = _voice_assist_oneshot_adapt_anc_callback,
};

static const voice_assist_stream_callback_t voice_assist_oneshot_adapt_anc_stream = {
    .get_mic_cfg = app_voice_assist_oneshot_adapt_anc_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_oneshot_adapt_anc_cfg = {
    .voice_assist_callback = &voice_assist_oneshot_adapt_anc_stream,
    .assist_algo_dsp = &voice_assist_oneshot_adapt_anc_algo,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_oneshot_adapt_anc_init(void)
{
    oneshot_adaptive_anc_state = ONESHOT_ADAPTIVE_ANC_STATE_RUNNING;
    //set when anc init, not here， just example here
    anc_set_switching_delay(ANC_SWITCHING_DELAY_50ms,ANC_FEEDFORWARD);
    anc_set_switching_delay(ANC_SWITCHING_DELAY_50ms,ANC_FEEDBACK);

    g_ff_ch = ANC_FF_MIC_CH_L;
    g_fb_ch = ANC_FB_MIC_CH_L;
    g_mic_index_buf[0] = g_ff_ch;
    g_mic_index_buf[1] = g_fb_ch;

    _index = app_voice_assist_stream_register(user_name, &voice_assist_oneshot_adapt_anc_cfg, NULL, g_mic_index_buf);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_oneshot_adapt_anc_cfg);
    return 0;
}
#endif
