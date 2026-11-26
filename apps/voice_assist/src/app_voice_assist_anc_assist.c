/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "anc_assist.h"
#include "app_anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include <string.h>
#include "anc_assist_anc.h"
#include "anc_assist_mic.h"

#define _SAMPLE_BITS 24
POSSIBLY_UNUSED static uint32_t user_index;
POSSIBLY_UNUSED static const uint8_t* const user_name = (const uint8_t*)"anc";
POSSIBLY_UNUSED static uint8_t g_ff_ch_num = MAX_FF_CHANNEL_NUM;
POSSIBLY_UNUSED static uint8_t g_fb_ch_num = MAX_FB_CHANNEL_NUM;
POSSIBLY_UNUSED static AncAssistRes anc_assist_res;

POSSIBLY_UNUSED static uint32_t g_ff_l_ch = 0;
POSSIBLY_UNUSED static uint32_t g_ff_r_ch = 0;
POSSIBLY_UNUSED static uint32_t g_ff1_l_ch = 0;
POSSIBLY_UNUSED static uint32_t g_ff1_r_ch = 0;
POSSIBLY_UNUSED static uint32_t g_fb_l_ch = 0;
POSSIBLY_UNUSED static uint32_t g_fb_r_ch = 0;
POSSIBLY_UNUSED static uint32_t g_fb1_l_ch = 0;
POSSIBLY_UNUSED static uint32_t g_fb1_r_ch = 0;
POSSIBLY_UNUSED static uint32_t g_talk_l_ch = 0;
POSSIBLY_UNUSED static uint32_t g_talk_r_ch = 0;
POSSIBLY_UNUSED static uint32_t g_ref_l_ch = 0;
POSSIBLY_UNUSED static uint32_t g_ref_r_ch = 0;
POSSIBLY_UNUSED static uint32_t g_vpu_ch = 0;
POSSIBLY_UNUSED static uint32_t g_mic_index_buf[13];

static AncAssistState *anc_assist_st;
extern AncAssistConfig anc_assist_cfg;

POSSIBLY_UNUSED voice_anc_msg_t dsp_core_msg;
// static bool anc_dsp_flag = false;
POSSIBLY_UNUSED static uint32_t assist_bit_map = 0;
AncAssistConfig *app_voice_assist_get_anc_cfg(void)
{
    return &anc_assist_cfg;
}

#define ALGO_CHANNEL_NUM    (3)
#define ALGO_SAMPLE_RATE    (16000)
#define ALGO_FRAME_LEN      (120)

POSSIBLY_UNUSED static AncAssistState *anc_assist_st;
POSSIBLY_UNUSED static int32_t g_sample_bits = _SAMPLE_BITS;
POSSIBLY_UNUSED static anc_assist_mode_t g_sys_stream_mode = ANC_ASSIST_MODE_NONE;
extern AncAssistConfig anc_assist_cfg;
voice_anc_msg_t *anc_msg;
POSSIBLY_UNUSED static float temp_buf[ALGO_FRAME_LEN] = {0};

#ifdef VOICE_ASSIST_ANC_DSP_ENABLED

uint8_t is_sco_mode(void)
{
    return false;
}

static int assist_algo_dsp_sync_cfg(uint8_t *cfg, uint32_t cfg_len)
{
    ASSERT(cfg_len == sizeof(assist_enable_list_cfg_t), "[%s] wrong cfg len %d != %d", __func__, cfg_len, sizeof(assist_enable_list_cfg_t));

    memcpy(&anc_assist_cfg.enable_list_cfg, cfg, cfg_len);

    TRACE(2, "[%s] anc mode: %d", __func__, anc_assist_cfg.enable_list_cfg.extern_adj_eq_en);

    // tmp for pilot
  //  anc_assist_cfg.pilot_cfg.adaptive_anc_en = anc_assist_cfg.enable_list_cfg.adaptive_anc_en;
  //  anc_assist_cfg.pilot_cfg.wd_en = anc_assist_cfg.enable_list_cfg.wd_en;
  //  anc_assist_cfg.pilot_cfg.custom_leak_detect_en = anc_assist_cfg.enable_list_cfg.custom_leak_detect_en;

    if(anc_assist_st != NULL){
        anc_assist_set_cfg_sync(anc_assist_st, &anc_assist_cfg);
    }
    return 0;
}

//extern void pilot_set_play_end(bool onoff);
//extern bool pilot_get_play_end(void);
static int assist_algo_m55_custom_leak_ctrl(bool onoff)
{
    TRACE(2, "[%s] onoff: %d", __func__, onoff);
    anc_assist_set_custom_leak_working_status(onoff);

    return 0;
}

// attention : m55 cant get freq
static void POSSIBLY_UNUSED _anc_assist_callback(anc_assist_notify_t msg, void *data, uint32_t value)
{
    switch (msg) {
        case ANC_ASSIST_NOTIFY_FREQ:
#ifdef ANC_ASSIST_UPDATE_SYSFREQ
            _anc_assist_update_sysfreq();
#else
            TRACE(0, "[%s] TODO: Impl ANC_ASSIST_NOTIFY_FREQ", __func__);
#endif
            break;
        default:
            break;
    }
}

#if defined(IBRT) && !defined(FREEMAN_ENABLED_STERO)
#if defined(ASSIST_LOW_RAM_MOD)
#define BASE_HEAP_BUFF_SIZE       (1024 * 21)
#else
#define BASE_HEAP_BUFF_SIZE       (1024 * 36)
#endif
#else
#define BASE_HEAP_BUFF_SIZE       (1024 * 54)
#endif

#ifdef ASSIST_VPU_WSD
#define ASSIST_VPU_WSD_BUFF_SIZE (85 * 1024)
#else
#define ASSIST_VPU_WSD_BUFF_SIZE (0)
#endif

#ifdef ASSIST_STEREO_WSD
#define ASSIST_STEREO_WSD_BUFF_SIZE (12 * 1024)
#else
#define ASSIST_STEREO_WSD_BUFF_SIZE (0)
#endif

#ifdef ASSIST_ADAPTIVE_MODE
#define ASSIST_ADAPTIVE_MODE_BUFF_SIZE (5 * 1024)
#else
#define ASSIST_ADAPTIVE_MODE_BUFF_SIZE (0)
#endif

#ifdef ASSIST_AI_VAD
#define ASSIST_AI_VAD_BUFF_SIZE (32 * 1024)
#else
#define ASSIST_AI_VAD_BUFF_SIZE (0)
#endif

#ifdef ASSIST_VPU_VAD
#define ASSIST_VPU_VAD_BUFF_SIZE (60 * 1024)
#else
#define ASSIST_VPU_VAD_BUFF_SIZE (0)
#endif

#ifdef ASSIST_VPU_AEC
#define ASSIST_VPU_AEC_BUFF_SIZE (16 * 1024)
#else
#define ASSIST_VPU_AEC_BUFF_SIZE (0)
#endif

#ifdef ASSIST_CONVERSATION_AWARENESS
#define ASSIST_CONVERSATION_AWARENESS_BUFF_SIZE (20 * 1024)
#else
#define ASSIST_CONVERSATION_AWARENESS_BUFF_SIZE (0)
#endif

#define HEAP_BUFF_SIZE  (BASE_HEAP_BUFF_SIZE + ASSIST_VPU_WSD_BUFF_SIZE + ASSIST_STEREO_WSD_BUFF_SIZE + ASSIST_ADAPTIVE_MODE_BUFF_SIZE + ASSIST_VPU_VAD_BUFF_SIZE + ASSIST_CONVERSATION_AWARENESS_BUFF_SIZE + ASSIST_AI_VAD_BUFF_SIZE + ASSIST_VPU_AEC_BUFF_SIZE)
#define EXT_HEAP_ENABLE_MULTI_HEAP
#include "ext_heap.h"
static uint8_t anc_assist_heap_buff[HEAP_BUFF_SIZE];

POSSIBLY_UNUSED static int32_t g_play_sample_rate;
extern int32_t app_anc_assist_get_play_sample_rate(void);
int32_t assist_algo_dsp_open()
{
    //TRACE(2, "[%s] %s", __func__, anc_assist_get_version());
    anc_msg = (voice_anc_msg_t *)voice_assist_get_user_ptr(user_name);
    ASSERT(anc_msg != NULL, "[%s] anc_msg is NULL", __func__);
    memcpy(&anc_assist_cfg, anc_msg->cfg, sizeof(anc_assist_cfg));
    //attention : NULL should not be null
    ext_heap_init(anc_assist_heap_buff);
    anc_assist_st = anc_assist_create(ALGO_SAMPLE_RATE, g_sample_bits, ALGO_CHANNEL_NUM, ALGO_FRAME_LEN, &anc_assist_cfg, NULL, &ext_allocator);
#if defined(ANC_ASSIST_PLAYBACK)
    g_play_sample_rate = app_anc_assist_get_play_sample_rate();
    TRACE(2, "[%s] playback stream sample rate = %d", __FUNCTION__, g_play_sample_rate);
    anc_assist_pilot_set_play_sample_rate(anc_assist_st, g_play_sample_rate);
#endif

    return 0;
}

int32_t assist_algo_dsp_close(void)
{
    TRACE(1, "[%s] ...", __func__);

#ifdef ANC_APP
    anc_assist_anc_deinit();
#endif
    anc_assist_destroy(anc_assist_st);
    anc_assist_st = NULL;
    ext_heap_deinit();

    return 0;
}

int32_t assist_algo_dsp_get_freq(void)
{
#if 0
    TRACE(4, "[%s] mode: %d, wind: %d, pilot: %d",
        __func__,
        g_sys_stream_mode,
        anc_assist_cfg.enable_list_cfg.wind_en,
        anc_assist_cfg.enable_list_cfg.pilot_en);
#endif

  /*  if ((g_sys_stream_mode == ANC_ASSIST_MODE_PHONE_CALL) &&
        (anc_assist_cfg.enable_list_cfg.wind_en == 0) &&
        (anc_assist_cfg.enable_list_cfg.pilot_en == 0)) {

        TRACE(2, "[%s] Opt MIPS for call", __func__);
        return 0;
    } else { */
    TRACE(0, "[%s] freq: ", __func__);
    if (anc_assist_st == NULL) {
        return 0;
    }
    return anc_assist_get_required_mips(anc_assist_st);
  //  }
}

int assist_algo_dsp_set_mode(uint32_t mode)
{
    TRACE(2, "[%s] mode: %d", __func__, mode);
    g_sys_stream_mode = mode;
    return 0;
}

anc_assist_user_mic_cfg_t assist_algo_dsp_get_cfg()
{
    anc_assist_user_mic_cfg_t anc_mic_cfg;

    anc_mic_cfg.fs = 16000;
   // anc_mic_cfg.mic_ch_map = ANC_FF_MIC_CH_L | ANC_TALK_MIC_CH;

    return anc_mic_cfg;
}

int32_t assist_algo_dsp_process(anc_assist_frame_data_t *process_frame_data)
{
    int loop_cnt = 1;
    int offset = 0;

    uint32_t* mic_cfg = voice_assist_get_user_mic_cfg(user_name);
    memcpy(g_mic_index_buf, mic_cfg, sizeof(g_mic_index_buf));
    g_ff_l_ch = g_mic_index_buf[0];
    g_ff_r_ch = g_mic_index_buf[1];
    g_ff1_l_ch = g_mic_index_buf[2];
    g_ff1_r_ch = g_mic_index_buf[3];
    g_fb_l_ch =  g_mic_index_buf[4];
    g_fb_r_ch = g_mic_index_buf[5];
    g_fb1_l_ch = g_mic_index_buf[6];
    g_fb1_r_ch = g_mic_index_buf[7];
    g_talk_l_ch = g_mic_index_buf[8];
    g_talk_r_ch = g_mic_index_buf[9];
    g_ref_l_ch = g_mic_index_buf[10];
    g_ref_r_ch = g_mic_index_buf[11];
    g_vpu_ch = g_mic_index_buf[12];

    ASSERT(((process_frame_data->frame_len % 120) == 0), "[%s] the 120 data_len is error ", __func__);
    loop_cnt = process_frame_data->frame_len / 120;
    for (int i = 0; i < loop_cnt; i++) {
        float *ff_mic_buf[MAX_FF_CHANNEL_NUM];
        float *fb_mic_buf[MAX_FB_CHANNEL_NUM];
        float *talk_mic_buf[MAX_TALK_CHANNEL_NUM];
        float *ref_mic_buf[MAX_REF_CHANNEL_NUM];
        float *vpu_mic_buf = NULL;
        int ret = 0;
        uint32_t  mic_buf_index = 0;

        for (uint8_t j = 0; j < MAX_FF_CHANNEL_NUM; j++) {
            if (j == 0) {
                ret = app_anc_assist_get_mic_buf_index(g_ff_l_ch, &mic_buf_index);
            } else if (j == 1) {
                ret = app_anc_assist_get_mic_buf_index(g_ff_r_ch, &mic_buf_index);
            } else if (j == 2) {
                ret = app_anc_assist_get_mic_buf_index(g_ff1_l_ch, &mic_buf_index);
            } else if (j == 3) {
                ret = app_anc_assist_get_mic_buf_index(g_ff1_r_ch, &mic_buf_index);
            }
            if (ret == 0) {
                ff_mic_buf[j] = process_frame_data->adc_ch_buf[mic_buf_index] + offset;
            } else {
                ff_mic_buf[j] = temp_buf;
            }
        }

        for (uint8_t j = 0; j < MAX_FB_CHANNEL_NUM; j++) {
            if (j == 0) {
                ret = app_anc_assist_get_mic_buf_index(g_fb_l_ch, &mic_buf_index);
            } else if (j == 1) {
                ret = app_anc_assist_get_mic_buf_index(g_fb_r_ch, &mic_buf_index);
            } else if (j == 2) {
                ret = app_anc_assist_get_mic_buf_index(g_fb1_l_ch, &mic_buf_index);
            } else if (j == 3) {
                ret = app_anc_assist_get_mic_buf_index(g_fb1_r_ch, &mic_buf_index);
            }
            if (ret == 0) {
                fb_mic_buf[j] = process_frame_data->adc_ch_buf[mic_buf_index] + offset;
            } else {
                fb_mic_buf[j] = temp_buf;
            }
        }

        for (uint8_t j = 0; j < MAX_TALK_CHANNEL_NUM; j++) {
            if (j == 0) {
                ret = app_anc_assist_get_mic_buf_index(g_talk_l_ch, &mic_buf_index);
            } else if (j == 1) {
                ret = app_anc_assist_get_mic_buf_index(g_talk_r_ch, &mic_buf_index);
            }
            if (ret == 0) {
                talk_mic_buf[j] = process_frame_data->adc_ch_buf[mic_buf_index] + offset;
            } else {
                talk_mic_buf[j] = temp_buf;
            }
        }

        for (uint8_t j = 0; j < MAX_REF_CHANNEL_NUM; j++) {
             if (j == 0) {
                ret = app_anc_assist_get_mic_buf_index(g_ref_l_ch, &mic_buf_index);
            } else if (j == 1) {
                ret = app_anc_assist_get_mic_buf_index(g_ref_r_ch, &mic_buf_index);
            }
            if (ret == 0) {
                ref_mic_buf[j] = process_frame_data->adc_ch_buf[mic_buf_index] + offset;
            } else {
                ref_mic_buf[j] = temp_buf;
            }
        }

#if defined(ANC_ASSIST_VPU)
#if defined(ANC_ASSIST_VPU_TDM)
        vpu_mic_buf = process_frame_data->vpu_mic + offset;
#else
        ret = app_anc_assist_get_mic_buf_index(g_vpu_ch, &mic_buf_index);
        if (ret == 0) {
            vpu_mic_buf = process_frame_data->adc_ch_buf[mic_buf_index] + offset;
        } else {
            vpu_mic_buf = temp_buf;
        }
#endif
#else
        vpu_mic_buf = temp_buf;
#endif

        anc_assist_res = anc_assist_process(anc_assist_st, ff_mic_buf, MAX_FF_CHANNEL_NUM,
                                            fb_mic_buf, MAX_FB_CHANNEL_NUM, talk_mic_buf, MAX_TALK_CHANNEL_NUM,
                                            ref_mic_buf, MAX_REF_CHANNEL_NUM, vpu_mic_buf, ALGO_FRAME_LEN);
        offset += ALGO_FRAME_LEN;
        if (any_of_u32(anc_assist_res.ff_gain_changed, g_ff_ch_num, ANC_ASSIST_ALGO_STATUS_CHANGED) ||
            any_of_u32(anc_assist_res.fb_gain_changed, g_fb_ch_num, ANC_ASSIST_ALGO_STATUS_CHANGED) ||
            anc_assist_res.curve_changed[0] ||
            anc_assist_res.vpu_wsd_flag_changed ||
            anc_assist_res.stereo_wsd_flag_changed ||
            anc_assist_res.adaptive_mode_res.status ||
            anc_assist_res.vpu_vad_flag_changed ||
            anc_assist_res.conversation_awareness_flag_changed) {
            anc_assist_dsp_send_result_to_apply(user_index, (uint8_t *)&anc_assist_res, sizeof(anc_assist_res), 0);
        }
    }

    return 0;
}

static void assist_algo_dsp_sync_pilot_cfg(uint8_t *ptr, uint32_t ptr_len)
{
    AncAssistConfig *cfg = app_voice_assist_get_anc_cfg();
    if (cfg == NULL) {
        TRACE(1, "[%s] cfg is NULL", __func__);
        return;
    }

    /* Configure pilot settings for custom leak detection mode */
    cfg->pilot_cfg.adaptive_anc_en = 0;
    cfg->pilot_cfg.wd_en = 0;
    cfg->pilot_cfg.custom_leak_detect_en = 1;

    anc_assist_set_cfg_sync(anc_assist_st, cfg);
}

int32_t assist_algo_dsp_ctrl(uint32_t ctrl, uint8_t *ptr, uint32_t ptr_len)
{
    TRACE(3, "[%s] ctrl: %d, len: %d", __func__, ctrl, ptr_len);
    switch (ctrl) {
        case ASSIST_CTRL_CFG_SYNC:
            assist_algo_dsp_sync_cfg(ptr,ptr_len);
            break;

        case ASSIST_CTRL_CUSTOM_LEAK_CTRL_ON:
            assist_algo_m55_custom_leak_ctrl(false);
            break;

        case ASSIST_CTRL_CUSTOM_LEAK_CTRL_OFF:
            assist_algo_m55_custom_leak_ctrl(true);
            break;
        case ASSIST_CTRL_CUSTOM_LEAK_CTRL_RESET:
           // anc_assist_pilot_status_reset(anc_assist_st, &anc_assist_cfg);
            break;
        case ASSIST_CTRL_RESET_ST_CFG:
            anc_assist_algo_reset_impl(anc_assist_st, &anc_assist_cfg);
            break;
        case ASSIST_CTRL_RESET_PILOT:
            anc_assist_reset_pilot_state(anc_assist_st);
            break;

        case ASSIST_CTRL_PILOT_CFG_SYNC:
            assist_algo_dsp_sync_pilot_cfg(ptr, ptr_len);
            break;

        default:
            ASSERT(0, "[%s] ctrl (%d) is invalid", __func__, ctrl);
            break;
    }
    return 0;

}

int32_t assist_algo_dsp_reset(void)
{
    TRACE(0, "[%s] assist_algo_dsp reset open...", __func__);
    // TODO ie. fix when switching standalone and phone

    // follow bth method
    anc_assist_destroy(anc_assist_st);
    anc_assist_st = NULL;
    ext_heap_deinit();
    ext_heap_init(anc_assist_heap_buff);
    anc_assist_st = anc_assist_create(ALGO_SAMPLE_RATE, g_sample_bits, ALGO_CHANNEL_NUM, ALGO_FRAME_LEN, &anc_assist_cfg, NULL, &ext_allocator);

    return 0;
}

static const voice_assist_algo_callback_t assist_algo_dsp = {
    .open       = assist_algo_dsp_open,
    .close      = assist_algo_dsp_close,
    .cap_process    = assist_algo_dsp_process,
    .ctrl       = assist_algo_dsp_ctrl,
    .reset      = assist_algo_dsp_reset,
    .get_freq   = assist_algo_dsp_get_freq,
    .set_mode   = assist_algo_dsp_set_mode,
    .get_cfg    = assist_algo_dsp_get_cfg,
};

static voice_assist_user_register_cfg voice_assist_anc_cfg = {
    .assist_algo_dsp = &assist_algo_dsp,
};

int32_t assist_algo_dsp_init(void)
{
    TRACE(0,"[%s] user_index = %d", __func__, user_index);
    app_voice_assist_dsp_register(&user_index, user_name , &voice_assist_anc_cfg);

    return 0;
}

#endif

#ifdef VOICE_ASSIST_ANC_STREAM_ENABLED

#include <string.h>
#include "app_utils.h"
#include "cmsis_os.h"
#include "tgt_hardware.h"
#include "anc_assist_anc.h"
#include "app_voice_assist_anc_sync.h"
#include "anc_sync_cfg.h"

#ifndef ANC_FF_MIC_CH_L
#define ANC_FF_MIC_CH_L        (0x0)
#endif

#ifndef ANC_FF_MIC_CH_R
#define ANC_FF_MIC_CH_R        (0x0)
#endif

#ifndef ANC_FF1_MIC_CH_L
#define ANC_FF1_MIC_CH_L       (0x0)
#endif

#ifndef ANC_FF1_MIC_CH_R
#define ANC_FF1_MIC_CH_R       (0x0)
#endif

#ifndef ANC_FB_MIC_CH_L
#define ANC_FB_MIC_CH_L        (0x0)
#endif

#ifndef ANC_FB_MIC_CH_R
#define ANC_FB_MIC_CH_R        (0x0)
#endif

#ifndef ANC_FB1_MIC_CH_L
#define ANC_FB1_MIC_CH_L       (0x0)
#endif

#ifndef ANC_FB1_MIC_CH_R
#define ANC_FB1_MIC_CH_R       (0x0)
#endif

#ifndef ANC_TALK_MIC_CH_L
#define ANC_TALK_MIC_CH_L       (0x0)
#endif

#ifndef ANC_TALK_MIC_CH_R
#define ANC_TALK_MIC_CH_R       (0x0)
#endif

#ifndef ANC_REF_MIC_CH_L
#define ANC_REF_MIC_CH_L        (0x0)
#endif

#ifndef ANC_REF_MIC_CH_R
#define ANC_REF_MIC_CH_R        (0x0)
#endif

#ifndef ANC_VPU_MIC_CH
#define ANC_VPU_MIC_CH          (0x0)
#endif

#define ALGO_SAMPLE_RATE    (16000)

#if defined(IBRT)
#define ALGO_CHANNEL_NUM    (3)
#else
#define ALGO_CHANNEL_NUM    (5)
#endif

#define ALGO_FRAME_LEN      (120)
#define ALGO_FRAME_MS       (1000.0 * ALGO_FRAME_LEN / ALGO_SAMPLE_RATE)

static int32_t _assist_anc_dsp_result_callback(void *buf, uint32_t len, void *other, uint32_t sub_cmd)
{
    memcpy(&anc_assist_res, buf, sizeof(AncAssistRes));

#ifdef ANC_APP
    if (any_of_u32(anc_assist_res.ff_gain_changed, g_ff_ch_num, ANC_ASSIST_ALGO_STATUS_CHANGED) ||
            any_of_u32(anc_assist_res.fb_gain_changed, g_fb_ch_num, ANC_ASSIST_ALGO_STATUS_CHANGED)) {
            anc_assist_anc_set_gain_coef(anc_assist_res.ff_gain_changed, anc_assist_res.ff_gain_id, anc_assist_res.ff_gain, g_ff_ch_num,anc_assist_res.fb_gain_changed, anc_assist_res.fb_gain_id, anc_assist_res.fb_gain, g_fb_ch_num);
    }

    // TODO: deal with stereo headphone
    if (anc_assist_res.curve_changed[0]) {
        anc_assist_anc_switch_curve(anc_assist_res.curve_id[0], anc_assist_res.curve_index[0]);
    }

#endif

    return 0;
}

int32_t app_anc_assist_get_prompt_anc_index(int32_t *anc_index,int channel_idx, float *band1, float *band2, float *band3)
{
#ifndef ANC_ASSIST_ALGO_ON_DSP
    ASSERT(anc_assist_st != NULL,"[%s] st is null",__func__);
    TRACE(0,"[%s] st is not null, set new one",__func__);
    anc_assist_get_prompt_anc_index(anc_assist_st,anc_index,band1,band2,band3,channel_idx);
#endif

    return 0;
}

static uint32_t* assist_get_algo_field(assist_algo_t algo)
{
    switch (algo) {
        case ASSIST_ALGO_FF_HOWLING:      return &anc_assist_cfg.enable_list_cfg.ff_howling_en;
        case ASSIST_ALGO_FB_HOWLING:      return &anc_assist_cfg.enable_list_cfg.fb_howling_en;
        case ASSIST_ALGO_NOISE:           return &anc_assist_cfg.enable_list_cfg.noise_en;
        case ASSIST_ALGO_NOISE_CLASSIFY:  return &anc_assist_cfg.enable_list_cfg.noise_classify_en;
        case ASSIST_ALGO_ADAPTIVE_MODE:   return &anc_assist_cfg.enable_list_cfg.adaptive_mode_en;
        case ASSIST_ALGO_ADAPTIVE_VOLUME: return &anc_assist_cfg.enable_list_cfg.adaptive_volume_en;
        case ASSIST_ALGO_AI_VAD:          return &anc_assist_cfg.enable_list_cfg.ai_vad_en;
        case ASSIST_ALGO_WIND:            return &anc_assist_cfg.enable_list_cfg.wind_en;
        case ASSIST_ALGO_PILOT:           return &anc_assist_cfg.enable_list_cfg.pilot_en;
        case ASSIST_ALGO_CUSTOM_LEAK:     return &anc_assist_cfg.enable_list_cfg.custom_leak_en;
        case ASSIST_ALGO_PNC:             return &anc_assist_cfg.enable_list_cfg.pnc_en;
        case ASSIST_ALGO_WSD:             return &anc_assist_cfg.enable_list_cfg.wsd_en;
        case ASSIST_ALGO_VPU_WSD:         return &anc_assist_cfg.enable_list_cfg.vpu_wsd_en;
        case ASSIST_ALGO_VPU_VAD:         return &anc_assist_cfg.enable_list_cfg.vpu_vad_en;
        case ASSIST_ALGO_CONVERSATION_AWARENESS:         return &anc_assist_cfg.enable_list_cfg.conversation_awareness_en;
        case ASSIST_ALGO_VPU_AEC:         return &anc_assist_cfg.enable_list_cfg.vpu_aec_en;
        case ASSIST_ALGO_EXTERN_KWS:      return &anc_assist_cfg.enable_list_cfg.extern_kws_en;
        case ASSIST_ALGO_PROMPT:          return &anc_assist_cfg.enable_list_cfg.prompt_adaptive_en;
        case ASSIST_ALGO_EXTERN_ADAPT_EQ: return &anc_assist_cfg.enable_list_cfg.extern_adaptive_eq_en;
        case ASSIST_ALGO_EXTERN_ADJ_EQ:   return &anc_assist_cfg.enable_list_cfg.extern_adj_eq_en;
        case ASSIST_ALGO_AUTP_EQ:         return &anc_assist_cfg.enable_list_cfg.autp_eq_en;
        case ASSIST_ALGO_FIR_LMS:         return &anc_assist_cfg.enable_list_cfg.fir_lms_en;
        case ASSIST_ALGO_STEREO_WSD:      return &anc_assist_cfg.enable_list_cfg.stereo_wsd_en;
        case ASSIST_ALGO_ASC:             return &anc_assist_cfg.enable_list_cfg.asc_en;
        default:                          return NULL;
    }
}

void assist_enable_algo(uint32_t user_id, assist_algo_t algo)
{
    uint32_t *field = assist_get_algo_field(algo);
    if (field) {
        *field |= (1U << user_id);
    }
}

void assist_disable_algo(uint32_t user_id, assist_algo_t algo)
{
    uint32_t *field = assist_get_algo_field(algo);
    if (field) {
        *field &= ~(1U << user_id);
    }
}

bool assist_is_algo_enabled(assist_algo_t algo)
{
    uint32_t *field = assist_get_algo_field(algo);
    return (field && *field != 0);
}

anc_assist_user_mic_cfg_t app_voice_assist_get_anc_mic_cfg()
{
    anc_assist_user_mic_cfg_t anc_mic_cfg;
    // TRACE(0, "[%s] ANC_ASSIST_USER_ANC", __func__);

    anc_mic_cfg.fs = 16000;

    return anc_mic_cfg;
}

int32_t app_voice_assist_get_spk_ch()
{
    uint32_t anc_spk_ch = 0;
    // if (anc_dsp_flag) {

    // }

    return anc_spk_ch;
}

int32_t app_voice_assist_open_anc_assist(uint32_t user)
{
    uint32_t old_bit_map = assist_bit_map;
    uint32_t new_bit_map = old_bit_map | (1 << user);

    TRACE(0, "[%s] old=%x, new=%x, user=%d", __func__, old_bit_map, new_bit_map, user);

    if (old_bit_map == 0 && new_bit_map != 0) {
        app_anc_assist_open(user_index);
#ifdef ANC_APP
        app_voice_assist_anc_sync_open();
#endif
    }

    app_voice_assist_sync_st_cfg();
    assist_bit_map = new_bit_map;
    return 0;
}

int32_t app_voice_assist_close_anc_assist(uint32_t user)
{
    uint32_t old_bit_map = assist_bit_map;
    uint32_t new_bit_map = old_bit_map & ~(1 << user);

    TRACE(0, "[%s] old=%x, new=%x, user=%d", __func__, old_bit_map, new_bit_map, user);
    app_voice_assist_sync_st_cfg();

    if (old_bit_map != 0 && new_bit_map == 0) {
        app_anc_assist_close(user_index);
#ifdef ANC_APP
        app_voice_assist_anc_sync_close();
#endif
        AncAssistConfig *cfg = app_voice_assist_get_anc_cfg();
        if (cfg) {
            memset(&(cfg->enable_list_cfg), 0, sizeof(assist_enable_list_cfg_t));
        }
    }

    assist_bit_map = new_bit_map;
    return 0;
}

int32_t app_voice_assist_set_pilot_cfg(void)
{
    TRACE(0, "[%s] ctrl", __func__);

    app_anc_assist_ctrl_algo(user_index, ASSIST_CTRL_PILOT_CFG_SYNC, 0, NULL, 0);
    return 0;
}

int32_t app_voice_assist_sync_st_cfg(void)
{
    TRACE(0, "[%s] ctrl", __func__);

    app_anc_assist_ctrl_algo(user_index, ASSIST_CTRL_CFG_SYNC, ANC_ASSIST_CTRL_TYPE_BUF, (uint8_t *)&(app_voice_assist_get_anc_cfg()->enable_list_cfg), sizeof(assist_enable_list_cfg_t));

    return 0;
}

int32_t app_voice_assist_reset_st_cfg(void)
{
    TRACE(0, "[%s] ctrl", __func__);

    app_anc_assist_ctrl_algo(user_index, ASSIST_CTRL_RESET_ST_CFG, ANC_ASSIST_CTRL_TYPE_PTR, NULL, 0);

#if !defined(VOICE_ASSIST_STEREO)
    anc_assist_tws_reset_curr_info();
#endif
    return 0;
}

void app_anc_assist_reset_pilot_state(void)
{
    TRACE(0, "[%s]", __func__);

    app_anc_assist_ctrl_algo(user_index, ASSIST_CTRL_RESET_PILOT, ANC_ASSIST_CTRL_TYPE_PTR, NULL, 0);
}

extern bool pilot_play_get_fadeout_state(void);
uint32_t voice_assist_pilot_set_play_fadeout(void)
{
#ifndef VOICE_ASSIST_WD_ENABLED
#ifndef ANC_ASSIST_ALGO_ON_DSP
    anc_assist_pilot_set_play_fadeout(anc_assist_st);
#endif
    osDelay(anc_assist_cfg.pilot_cfg.gain_smooth_ms + 300);     // 300: More time to fadeout
#else
    if (pilot_play_get_fadeout_state()) {
        osDelay(anc_assist_cfg.pilot_cfg.gain_smooth_ms + 300);
    } else {
        osDelay(10);
    }
#endif
    return 0;
}

void voice_assist_anc_playback_handler(float *play_buf, uint32_t block_len)
{
    anc_assist_pilot_get_play_data(anc_assist_st, play_buf, block_len);
    return;
}

voice_assist_stream_callback_t voice_assist_anc_stream = {
    .get_mic_cfg       = app_voice_assist_get_anc_mic_cfg,
    .get_spk_ch_map       = app_voice_assist_get_spk_ch,
    .result_handler       = _assist_anc_dsp_result_callback,
};

static voice_assist_user_register_cfg voice_assist_anc_stream_cfg = {
    .voice_assist_callback = &voice_assist_anc_stream,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_SRV_CORE,
};

int32_t app_voice_assist_anc_init(void)
{
    //TODO: this method is not perfect
    g_ff_l_ch = ANC_FF_MIC_CH_L;
    g_ff_r_ch = ANC_FF_MIC_CH_R;
    g_ff1_l_ch = ANC_FF1_MIC_CH_L;
    g_ff1_r_ch = ANC_FF1_MIC_CH_R;
    g_fb_l_ch = ANC_FB_MIC_CH_L;
    g_fb_r_ch = ANC_FB_MIC_CH_R;
    g_fb1_l_ch = ANC_FB1_MIC_CH_L;
    g_fb1_r_ch = ANC_FB1_MIC_CH_R;
    g_talk_l_ch = ANC_TALK_MIC_CH_L;
    g_talk_r_ch = ANC_TALK_MIC_CH_R;
    g_ref_l_ch = ANC_REF_MIC_CH_L;
    g_ref_r_ch = ANC_REF_MIC_CH_R;
    g_vpu_ch = ANC_VPU_MIC_CH;

    g_mic_index_buf[0] = g_ff_l_ch;
    g_mic_index_buf[1] = g_ff_r_ch;
    g_mic_index_buf[2] = g_ff1_l_ch;
    g_mic_index_buf[3] = g_ff1_r_ch;
    g_mic_index_buf[4] = g_fb_l_ch;
    g_mic_index_buf[5] = g_fb_r_ch;
    g_mic_index_buf[6] = g_fb1_l_ch;
    g_mic_index_buf[7] = g_fb1_r_ch;
    g_mic_index_buf[8] = g_talk_l_ch;
    g_mic_index_buf[9] = g_talk_r_ch;
    g_mic_index_buf[10] = g_ref_l_ch;
    g_mic_index_buf[11] = g_ref_r_ch;
    g_mic_index_buf[12] = g_vpu_ch;
    dsp_core_msg.cfg = ADDR_CPU_TO_DEV(&anc_assist_cfg);
    dsp_core_msg.res = ADDR_CPU_TO_DEV(&anc_assist_res);
    TRACE(0, "[%s].. cli core = %d srv core = %d", __func__, voice_assist_anc_stream_cfg.user_cli_core, voice_assist_anc_stream_cfg.user_srv_core);
    user_index = app_voice_assist_stream_register(user_name, &voice_assist_anc_stream_cfg, (uint8_t *)&dsp_core_msg, g_mic_index_buf);

    return 0;
}
#endif
