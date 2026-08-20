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
#include "app_anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include "app_voice_assist_custom_leak_detect.h"

#ifdef VOICE_ASSIST_CUSTOM_LEAK_DETECT_ENABLED
#include <string.h>
#include "tgt_hardware.h"
#include "arm_math.h"
#include "anc_assist.h"

static int32_t _voice_assist_custom_leak_detect_callback(anc_assist_frame_data_t *input_data);
#define Average (10)
#define Summary (3)      /*control test time*/
#define BeepLen (500)
#define SINGLE10HZ_THRESHOLD  (100000)
#define BEEP10HZ_THRESHOLD    (20000)
static int cnt=0;
static int energy_cnt=0;
static int summary_cnt=0;
static int stop_flag = 0;

#define SINGLE10HZ (0)
#define BEEP10HZ   (1)
#define NOSWITCH (0)
#define SWITCH   (1)

float standard = 2000;   /*important parameter after calib finish decide*/
float aec_ref = 1;

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"custom_leak_detect";

static enum LEAK_DETECT_STATUS leak_detect_flag;

static int running_flag = 0;
extern void app_anc_assist_reset_pilot_state(void);

void app_voice_assist_custom_leak_detect_set_working_status(int32_t status)
{
    anc_assist_set_custom_leak_working_status(status);
    if(status == 0){
        if(running_flag){
            app_anc_assist_ctrl_algo(_index, ASSIST_CTRL_CUSTOM_LEAK_CTRL_OFF, 0, NULL, 0);
            running_flag = 0;
        } else {
        }

    } else {
        app_anc_assist_ctrl_algo(_index, ASSIST_CTRL_CUSTOM_LEAK_CTRL_ON, 0, NULL, 0);
    }
}

int32_t app_voice_assist_custom_leak_detect_open(void)
{
    app_anc_assist_open(_index);
    assist_enable_algo(_index, ASSIST_ALGO_PILOT);
    assist_enable_algo(_index, ASSIST_ALGO_NOISE);
    app_voice_assist_open_anc_assist(_index);

    // should add a ctrl cmd to sync pilot_cfg;
    // AncAssistConfig *cfg = app_voice_assist_get_anc_cfg();
    // cfg->pilot_cfg.adaptive_anc_en = 0;
    // cfg->pilot_cfg.wd_en = 0;
    // cfg->pilot_cfg.custom_leak_detect_en = 1;

    // reset_custom_leak_detect();
    app_anc_assist_reset_pilot_state();
    leak_detect_flag = 0 ;
    stop_flag = 0;
    cnt=0;
    energy_cnt=0;
    summary_cnt=0;
    app_voice_assist_custom_leak_detect_set_working_status(1);
    running_flag = 1;

    return 0;
}

int32_t app_voice_assist_custom_leak_detect_close(void)
{
    app_anc_assist_close(_index);
    assist_disable_algo(_index, ASSIST_ALGO_PILOT);
    assist_disable_algo(_index, ASSIST_ALGO_NOISE);
    app_voice_assist_close_anc_assist(_index);
    TRACE(0, "[%s] close", __func__);

    return 0;
}


static int32_t _voice_assist_custom_leak_detect_callback(anc_assist_frame_data_t *input_data)
{
    // TRACE(0, "[%s] len = %d", __func__, len);
    static float fb_energy_l[Average];
    static float fb_energy_s[Summary];
    float energy_monitor = 0.0;
    float energy_sum = 0.0;
    float energy_summary = 0.0;

    static const uint8_t* const ptr_name = (const uint8_t*)"anc";
    AncAssistRes *anc_assist_res = ((voice_anc_msg_t *)voice_assist_get_user_ptr(ptr_name))->res;
    ASSERT(anc_assist_res != NULL, "[%s] anc_assist_res is NULL", __func__);
    float res = anc_assist_res->custom_leak_detect_result[0];
    uint32_t standalone_wd_working_status = anc_assist_res->custom_leak_detect_status[0];
    // int assist_standalone_wd_total_cnt = (int)res_lst[2];
    // TRACE(2,"!!!!!!!!!!!!!!!!!!!!!!!!!!!! %d ",(int)(100000* res));
    if(standalone_wd_working_status == CUSTOM_LEAK_DETECT_STATUS_UNKNOWN){
        TRACE(2,"[%s] get unknown status", __func__);
    }
    if(standalone_wd_working_status == CUSTOM_LEAK_DETECT_STATUS_WAIT){
        return 0;
    }
    // TRACE(2,"[%s] stop stream with status: %d %d",__func__,standalone_wd_working_status,cnt);
    if(standalone_wd_working_status != CUSTOM_LEAK_DETECT_STATUS_STOP)
    {
        cnt++;
        // api (fb ref)
        if(cnt == 25)
        {
            if(res < 0){
                fb_energy_l[energy_cnt] = -(100000*res);
            }
            else{
                fb_energy_l[energy_cnt] = (100000*res);
            }

            energy_cnt++;
            // TRACE(2, "energy_cnt = %d", energy_cnt);
            cnt = 0;
        }

        if(energy_cnt >= Average)
        {
            for (int i=0;i<Average;i++)
                energy_sum += fb_energy_l[i];
            energy_monitor = energy_sum/Average;
            fb_energy_s[summary_cnt] = energy_monitor;
            TRACE(2, "[%s] leak detect test: [%d]time, fb_energy = %d", __func__, summary_cnt, (int)(fb_energy_s[summary_cnt]));
            summary_cnt++;
            if(summary_cnt >= Summary){
                summary_cnt = Summary-1;
            }
            energy_cnt = 0;
        }

        if(standalone_wd_working_status == CUSTOM_LEAK_DETECT_STATUS_RESULT)
        {
            for(int i=1; i<Summary; i++) energy_summary += fb_energy_s[i];
            energy_summary /=(Summary-1);
            aec_ref = standard/energy_summary;
            summary_cnt = 0;

            // if(leak_detect_flag == 0)
            // {

            // }

#ifdef LEAK_DETECT_CALIB
            else if(leak_detect_flag == 1)
            {
                TRACE(2, "[%s] ===============CALIB FINISHED==============="__func__);
                TRACE(2, "[%s] fb_energy = %d, aec_ref = %d", __func__, (int)(energy_summary), (int)(10*aec_ref));
            }
#endif
            // else
            // {
            //     TRACE(2, "[%s] unkonw status: %d", __func__, leak_detect_flag);
            // }
            stop_flag++;
            if(stop_flag == 1){
                TRACE(2,"[%s] ======LEAK DETECT TEST FINISHED======",__func__);
                TRACE(2,"[%s] fb_energy = %d, aec_ref = %d  monitor = %d", __func__, (int)(energy_summary), (int)(10*aec_ref),(int)(energy_monitor));
                if ((int)(energy_summary) >= BEEP10HZ_THRESHOLD) TRACE(2,"NORMAL");
                else TRACE(2,"LOOSE");
                TRACE(2,"[%s] stop stream with status: %d",__func__,standalone_wd_working_status);
                app_voice_assist_custom_leak_detect_close();
            }

        }
    }
    // if(standalone_wd_working_status)
    // {
    //     app_voice_assist_standalone_wd_close();
    // }


    return 0;
}

anc_assist_user_mic_cfg_t app_voice_assist_custom_leak_detect_get_mic_cfg(void)
{
    uint32_t custom_leak_mic_map = 0;
    anc_assist_user_mic_cfg_t custom_leak_mic_cfg;

    custom_leak_mic_map |= ANC_FB_MIC_CH_L | ANC_REF_MIC_CH_L;
#if !defined(IBRT)
    custom_leak_mic_map |= ANC_FB_MIC_CH_R;
#endif

   // TRACE(0, "[%s] ANC_ASSIST_USER_CUSTOM_LEAK_DETECT", __func__);

    custom_leak_mic_cfg.mic_ch_map = custom_leak_mic_map;
    custom_leak_mic_cfg.fs = 16000;

    return custom_leak_mic_cfg;
}

static const voice_assist_stream_callback_t voice_assist_custom_leak_detect_stream = {
    .get_mic_cfg = app_voice_assist_custom_leak_detect_get_mic_cfg,
};

static const voice_assist_algo_callback_t voice_assist_custom_leak_detect_algo = {
    .cap_process = _voice_assist_custom_leak_detect_callback,
};

static voice_assist_user_register_cfg voice_assist_custom_leak_detect_cfg = {
    .voice_assist_callback = &voice_assist_custom_leak_detect_stream,
    .assist_algo_dsp = &voice_assist_custom_leak_detect_algo,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_custom_leak_detect_init(void)
{
    _index = app_voice_assist_stream_register(user_name, &voice_assist_custom_leak_detect_cfg, NULL, NULL);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_custom_leak_detect_cfg);
    cnt = 0;

    return 0;
}
#endif
