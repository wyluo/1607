/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "plat_types.h"
#include "app_voice_assist_vpu_wsd_standalone.h"
#include "app_anc_assist.h"
#include "anc_assist.h"
// #include "assist_resource.h"


#define DATA_SIZE 10
POSSIBLY_UNUSED static uint32_t user_index;
POSSIBLY_UNUSED static const uint8_t* const user_name = (const uint8_t*)"vpu_wsd_standalone";

POSSIBLY_UNUSED static int32_t array[DATA_SIZE];
POSSIBLY_UNUSED static voice_assist_vpu_wsd_standalone_res_t demo_res;
POSSIBLY_UNUSED static AncAssistRes vpu_wsd_standalone_res;

POSSIBLY_UNUSED static uint32_t g_ff_ch = 0;
POSSIBLY_UNUSED static uint32_t g_talk_ch = 0;
POSSIBLY_UNUSED static uint32_t g_ref_ch = 0;
POSSIBLY_UNUSED static uint32_t g_vpu_ch = 0;
POSSIBLY_UNUSED static uint32_t g_mic_index_buf[3];

#ifdef VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED
#include <string.h>
#include "anc_assist_anc.h"
#include "app_voice_assist_anc_assist.h"
#include "anc_assist_vpu_wsd_standalone.h"

AncAssistConfig anc_assist_vpu_wsd_standalone_cfg = {

    .vpu_wsd_cfg = {
        .debug_en = false,
        .debug_level = 1,

        .stage2_prob_filter_thre = 0.02,
        .talk_vpu_db_gap_cal_delay_cnt = 80, // talk_vpu_db_gap_cal_delay_cnt * 7.5ms = 600ms
        .talk_vpu_db_gap_judge_en = true,
        .talk_vpu_db_gap_entry_thre = 25.f,
        .talk_vpu_db_gap_exit_thre = 18.f,
        .talk_vpu_db_gap_judge_delay_cnt = 20, // talk_vpu_db_gap_judge_delay_cnt * 15ms = 150ms

        .talk_db_change_mic_vad_thre_en= true,
        .talk_dbfs_val_thre = -45.0f,
        .mic_vad_thre_change_up_val = 0.45f, // ovad_ai_vad_prod_thresh -> ovad_ai_vad_prod_thresh + mic_vad_thre_change_up_val

        .vpu_wsd_force_quit_cnt_len = 40000, // 40000 * 7.5ms = 5min

        .history_window_len = 100,
        .mic_vad_history_short_threshold = 0.3,
        .vpu_vad_history_short_threshold = 0.5,

        .mic_mean_threshold_low = 0.02,
        .vpu_mean_threshold_high = 0.02,
        // lower false detection
        .mic_mean_threshold_high = 0.25,
        .vpu_mean_threshold_low = 0.15,
        // normal false detection, higher four word detection
        /*.mic_mean_threshold_high = 0.22,
        .vpu_mean_threshold_low = 0.12,*/

        .ovad_vpu_vad_prod_thresh = 0.45,
        .ovad_ai_vad_prod_thresh = 0.3,
        .ovad_win_len = 30,
        .in_frame_num_thresh = 3,
        .out_frame_num_thresh = 133,

        .tvad_ai_vad_prod_low_thresh = 0.35,
        .tvad_ai_vad_prod_high_thresh = 0.40,
        .tvad_mic_strong_energy_thresh = 35,
        .tvad_ai_vad_prod_scale_factor = 0.1,

        .ovad_sp_enable = false,
        .vpu_floor_energy = -100,
        .mic_floor_energy = -85,
        .ovad_vpu_vad_energy_thresh = 15,
        .ovad_mic_strong_energy_thresh = 35,
        .ovad_ai_vad_high_prod_thresh = 0.4,
        .ovad_energy_diff_thresh = 18,
        .ai_vad_delay_len = 25,
        .sp_delay_len = 35,
    },

    .vpu_vad_cfg = {
        .debug_en = false,
        .energy_threshold = -130,
        .prod_threshold = 0.4,
    },

    .conversation_awareness_cfg = {
        .debug_en = false,
        .ai_vad_prod_threshold = 0.5,
        .in_frame_num = 2,
        .out_frame_num = 666,
    },

    .nn_vad_cfg = {
        .vad_frame_len=240,
        .vad_threhold_ancassist=0.2,
        .vad_input_gain=1,
    }
};


#define SAMPLE_RATE (16000)
#define SAMPLE_BITS (24)
#define CH_NUM      (3)
#define FRAME_SIZE  (int)(7.5 * 16)
#define VPU_WSD_STANDALONE_ALGO_FRAME_LEN (120)

static voice_assist_vpu_wsd_standalone_msg_t *demo_data;

static AncAssistState2 *vpu_wsd_standalone;

int32_t voice_assist_vpu_wsd_standalone_open(void)
{
    TRACE(1, "[%s] ...", __func__);
    //TRACE(2, "[%s] %s", __func__, anc_assist_get_version());
    demo_data = (voice_assist_vpu_wsd_standalone_msg_t *)voice_assist_get_user_ptr(user_name);
    ASSERT(demo_data != NULL, "[%s] demo_data is NULL", __func__);
    memcpy((uint8_t *)array, demo_data->data, sizeof(int32_t) * DATA_SIZE);

    anc_assist_vpu_wsd_standalone_cfg.enable_list_cfg.vpu_wsd_en = 1;
    anc_assist_vpu_wsd_standalone_cfg.enable_list_cfg.vpu_vad_en = 1;
    anc_assist_vpu_wsd_standalone_cfg.enable_list_cfg.vpu_aec_en = 1;
    anc_assist_vpu_wsd_standalone_cfg.enable_list_cfg.ai_vad_en = 1;

    vpu_wsd_standalone = anc_assist_vpu_wsd_standalone_create(SAMPLE_RATE, SAMPLE_BITS, CH_NUM, FRAME_SIZE, &anc_assist_vpu_wsd_standalone_cfg,  NULL);

    // anc_assist_vpu_wsd_standalone_reset(vpu_wsd_standalone);

    anc_assist_vpu_wsd_standalone_set_cfg(vpu_wsd_standalone,  &anc_assist_vpu_wsd_standalone_cfg);


    // TRACE(0,"[%s] array: %p",__func__, array);
    TRACE(0, "[%s] array:: %d", __func__, array[4]);

    //create your algorithm
    //create

    return 0;
}

int32_t voice_assist_vpu_wsd_standalone_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    anc_assist_vpu_wsd_standalone_destroy(vpu_wsd_standalone);

    //destroy your algorithm
    //destroy

    return 0;
}

static anc_assist_user_mic_cfg_t voice_assist_vpu_wsd_standalone_get_mic_cfg(void)
{
    uint32_t vpu_wsd_standalone_mic_map = 0;
    anc_assist_user_mic_cfg_t vpu_wsd_standalone_mic_cfg;
    // vpu_wsd_standalone_mic_map |= ANC_TALK_MIC_CH_L | ANC_VPU_MIC_CH | ANC_REF_MIC_CH_L;

    vpu_wsd_standalone_mic_cfg.mic_ch_map = vpu_wsd_standalone_mic_map;
    vpu_wsd_standalone_mic_cfg.fs = 16000;
   // TRACE(0, "[%s] ANC_ASSIST_USER_DEMO", __func__);

    return vpu_wsd_standalone_mic_cfg;
}

int32_t voice_assist_vpu_wsd_standalone_get_freq(void)
{
    int32_t vpu_wsd_standalone_freq = 0;
    vpu_wsd_standalone_freq = anc_assist_vpu_wsd_standalone_get_required_mips();
    return vpu_wsd_standalone_freq;
}


int32_t voice_assist_vpu_wsd_standalone_process(anc_assist_frame_data_t *process_frame_data)
{
    int loop_cnt = 1;
    int offset = 0;
    ASSERT(((process_frame_data->frame_len % VPU_WSD_STANDALONE_ALGO_FRAME_LEN) == 0), "[%s] the 120 data_len is error ", __func__);
    loop_cnt = process_frame_data->frame_len / VPU_WSD_STANDALONE_ALGO_FRAME_LEN;


    uint32_t* mic_cfg = voice_assist_get_user_mic_cfg(user_name);
    memcpy(g_mic_index_buf, mic_cfg, sizeof(g_mic_index_buf));

    g_talk_ch = g_mic_index_buf[0];
    g_ref_ch = g_mic_index_buf[1];
    g_vpu_ch = g_mic_index_buf[2];


    for (int i = 0; i < loop_cnt; i++) {
        //process
        float *talk_mic_buf[MAX_TALK_CHANNEL_NUM];
        float *ref_mic_buf[MAX_REF_CHANNEL_NUM];
        float *vpu_mic_buf;

        uint32_t mic_ch_index = 0;
        app_anc_assist_get_mic_buf_index(g_talk_ch, &mic_ch_index);
        talk_mic_buf[0] = process_frame_data->adc_ch_buf[mic_ch_index] + offset;
        app_anc_assist_get_mic_buf_index(g_ref_ch, &mic_ch_index);
        ref_mic_buf[0] = process_frame_data->adc_ch_buf[mic_ch_index] + offset;

#if defined(ANC_ASSIST_VPU)
#if defined(ANC_ASSIST_VPU_TDM)
        vpu_mic_buf = process_frame_data->vpu_mic + offset;
#else
        app_anc_assist_get_mic_buf_index(g_vpu_ch, &mic_ch_index);
        vpu_mic_buf = process_frame_data->adc_ch_buf[mic_ch_index] + offset;
#endif
#else
        vpu_mic_buf = NULL;
#endif

        vpu_wsd_standalone_res =  anc_assist_vpu_wsd_standalone_process(vpu_wsd_standalone,
                                            talk_mic_buf, 1,  NULL,
                                            1,  talk_mic_buf,
                                            1,  ref_mic_buf,
                                            1,  vpu_mic_buf,
                                            VPU_WSD_STANDALONE_ALGO_FRAME_LEN);
        offset += VPU_WSD_STANDALONE_ALGO_FRAME_LEN;
        if (vpu_wsd_standalone_res.vpu_wsd_flag_changed ||
           vpu_wsd_standalone_res.vpu_vad_flag_changed) {
            anc_assist_dsp_send_result_to_apply(user_index, (uint8_t *)&vpu_wsd_standalone_res, 
                                                sizeof(vpu_wsd_standalone_res), 0);
        }
    }

    return 0;
}



int32_t voice_assist_vpu_wsd_standalone_reset(void)
{
    TRACE(0, "[%s] voice_assist_demo_dsp reset open...", __func__);

    // reset


    return 0;
}

int voice_assist_vpu_wsd_standalone_set_mode(uint32_t mode)
{
    TRACE(2, "[%s] mode: %d", __func__, mode);

    return 0;
}

int32_t voice_assist_vpu_wsd_standalone_ctrl(uint32_t ctrl, uint8_t *ptr, uint32_t ptr_len)
{
    TRACE(3, "[%s] ctrl: %d, len: %d", __func__, ctrl, ptr_len);
    switch (ctrl) {
        case 1: {

            bool reset_flag = (bool)(*ptr);
            if (reset_flag) {
                anc_assist_vpu_wsd_standalone_reset(vpu_wsd_standalone);
                TRACE(0,"[%s] reset done",__func__);
            }
            break;
        }

        case 2: {

            uint32_t new_out_frame_num = *((uint32_t*)ptr);
            anc_assist_vpu_wsd_standalone_out_frame_num_thre_change(vpu_wsd_standalone, new_out_frame_num);
            TRACE(0,"[%s] out_frame_num_thre_change",__func__);


            break;
        }


        default:
            ASSERT(0, "[%s] ctrl (%d) is invalid", __func__, ctrl);
            break;
    }
    return 0;
}

static const voice_assist_algo_callback_t voice_assist_demo_dsp = {
    .open           = voice_assist_vpu_wsd_standalone_open,
    .close          = voice_assist_vpu_wsd_standalone_close,
    .get_cfg        = voice_assist_vpu_wsd_standalone_get_mic_cfg,
    .get_freq       = voice_assist_vpu_wsd_standalone_get_freq,
    .set_mode       = voice_assist_vpu_wsd_standalone_set_mode,
    .cap_process    = voice_assist_vpu_wsd_standalone_process,
    .ctrl           = voice_assist_vpu_wsd_standalone_ctrl,
    .reset          = voice_assist_vpu_wsd_standalone_reset,
};

static voice_assist_user_register_cfg voice_assist_demo_cfg = {
    .assist_algo_dsp = &voice_assist_demo_dsp,
};

int32_t app_voice_assist_vpu_wsd_standalone_dsp_init(void)
{
    TRACE(0,"[%s] user_index = %d", __func__, user_index);
    app_voice_assist_dsp_register(&user_index, user_name , &voice_assist_demo_cfg);

    return 0;
}
#endif

#ifdef VOICE_ASSIST_VPU_WSD_STANDALONE_STREAM_ENABLED
#include <string.h>
#include "app_utils.h"
#include "cmsis_os.h"
#include "tgt_hardware.h"
#include "anc_assist_anc.h"
#include "app_anc_assist_tws_sync.h"


voice_assist_vpu_wsd_standalone_msg_t dsp_vpu_wsd_standalone_core_msg;

static bool last_vpu_wsd_standalone_flag = 0;
static bool last_vpu_vad_standalone_flag = 0;
static int32_t voice_assist_vpu_wsd_standalone_result_callback(void *buf, uint32_t len, void *other, uint32_t sub_cmd)
{
    memcpy(&vpu_wsd_standalone_res, buf, sizeof(AncAssistRes));

    bool vpu_wsd_flag = vpu_wsd_standalone_res.vpu_wsd_flag;
    bool vpu_vad_flag = vpu_wsd_standalone_res.vpu_vad_flag;

   if (last_vpu_wsd_standalone_flag != vpu_wsd_flag) {
        last_vpu_wsd_standalone_flag = vpu_wsd_flag;
        TRACE(0, "[%s] Change to %d", __func__, vpu_wsd_flag);
        // last_anc_mode = app_anc_get_curr_mode();

        if (vpu_wsd_flag == true) {
            // if (app_anc_get_curr_mode() != APP_ANC_MODE6) {
            //     app_anc_switch(APP_ANC_MODE6);
            // }
        } else {
        }
    }

    if (last_vpu_vad_standalone_flag != vpu_vad_flag) {
        last_vpu_vad_standalone_flag = vpu_vad_flag;
        TRACE(0, "[%s] vpu_vad_flag Change to %d", __func__, vpu_vad_flag);
        // last_anc_mode = app_anc_get_curr_mode();

        if (vpu_vad_flag == true) {
            // if (app_anc_get_curr_mode() != APP_ANC_MODE6) {
            //     app_anc_switch(APP_ANC_MODE6);
            // }
        } else {
        }
    }


    return 0;
}


static anc_assist_user_mic_cfg_t voice_assist_vpu_wsd_standalone_get_mic_cfg_dsp(void)
{
    uint32_t vpu_wsd_standalone_mic_map = 0;
    anc_assist_user_mic_cfg_t vpu_wsd_standalone_mic_cfg;
    vpu_wsd_standalone_mic_map |=   g_talk_ch | g_ref_ch | g_vpu_ch;

    vpu_wsd_standalone_mic_cfg.mic_ch_map = vpu_wsd_standalone_mic_map;
    vpu_wsd_standalone_mic_cfg.fs = 16000;
   // TRACE(0, "[%s] ANC_ASSIST_USER_DEMO", __func__);

    return vpu_wsd_standalone_mic_cfg;
}

static int32_t voice_assist_vpu_wsd_standalone_get_vpu_tdm_cfg(void)
{
    //if ues vpu_tdm，set anc_vpu_tdm_ch =1, else anc_vpu_tdm_ch = 0
    uint32_t anc_vpu_tdm_ch = 1;

    return anc_vpu_tdm_ch;
}

int32_t app_voice_assist_vpu_wsd_standalone_open(void)
{
    TRACE(0, "[%s] open", __func__);
    last_vpu_wsd_standalone_flag = 0;
    app_anc_assist_open(user_index);

    // app_voice_assist_vpu_wsd_standalone_reset();


    return 0;
}

int32_t app_voice_assist_vpu_wsd_standalone_close(void)
{
    TRACE(0, "[%s] close", __func__);
    app_anc_assist_close(user_index);

    return 0;
}

int32_t app_voice_assist_vpu_wsd_standalone_reset(void)
{
    TRACE(0, "[%s] reset", __func__);

    bool reset_flag = true;

    app_anc_assist_ctrl_algo(user_index, ASSIST_VPU_WSD_STANDALONE_CTRL_ALGO_RESET, ANC_ASSIST_CTRL_TYPE_BUF, (uint8_t *)&(reset_flag), sizeof(bool));

    return 0;
}

int32_t app_voice_assist_vpu_wsd_standalone_out_frame_num_thre_change(uint32_t new_out_frame_num)
{
    TRACE(0, "[%s] run", __func__);

    app_anc_assist_ctrl_algo(user_index, ASSIST_VPU_WSD_STANDALONE_CTRL_OUT_FRAME_NUM_CHANGE,
                    ANC_ASSIST_CTRL_TYPE_BUF, (uint8_t *)&(new_out_frame_num), sizeof(uint32_t));

    return 0;
}

int32_t app_voice_assist_vpu_wsd_standalone_ctrl(void)
{
    TRACE(0, "[%s] ctrl", __func__);
    return 0;
}

voice_assist_stream_callback_t voice_assist_vpu_wsd_standalone_stream = {
    .get_mic_cfg        = voice_assist_vpu_wsd_standalone_get_mic_cfg_dsp,
    .get_vpu_tdm_cfg    = voice_assist_vpu_wsd_standalone_get_vpu_tdm_cfg,
    .result_handler     = voice_assist_vpu_wsd_standalone_result_callback,
};

voice_assist_user_register_cfg voice_assist_vpu_wsd_standalone_stream_cfg = {
    .voice_assist_callback = &voice_assist_vpu_wsd_standalone_stream,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = VPU_WSD_STANDALONE_SRV_CORE,
};

int32_t app_voice_assist_vpu_wsd_standalone_stream_init(void)
{
    g_talk_ch = ANC_TALK_MIC_CH_L;
    g_ref_ch = ANC_REF_MIC_CH_L;
    g_vpu_ch = ANC_VPU_MIC_CH;

    g_mic_index_buf[0] = g_talk_ch;
    g_mic_index_buf[1] = g_ref_ch;
    g_mic_index_buf[2] = g_vpu_ch;

#ifdef CPU_TO_DEV_ADDR_REMAP
    dsp_vpu_wsd_standalone_core_msg.data = (uint8_t *)addr_remap_cpu_to_dev((uint32_t)array);
#else
    dsp_vpu_wsd_standalone_core_msg.data = (uint8_t *)array;
#endif
    TRACE(0, "[%s].. cli core = %d srv core = %d", __func__, voice_assist_vpu_wsd_standalone_stream_cfg.user_cli_core, voice_assist_vpu_wsd_standalone_stream_cfg.user_srv_core);

    user_index = app_voice_assist_stream_register(user_name, &voice_assist_vpu_wsd_standalone_stream_cfg, (uint8_t *)&dsp_vpu_wsd_standalone_core_msg, g_mic_index_buf);

    return 0;
}
#endif
