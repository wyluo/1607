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
#ifdef AUDIO_ADJ_EQ_REV
#include "hal_trace.h"
#include "plat_types.h"
#include "audioflinger.h"
#include "speech_ssat.h"
#include "app_anc_assist.h"
#include "adj_eq_rev.h"
#include "audio_dump.h"
#include "app_utils.h"
#include "app_voice_assist_anc_assist.h"
#include "app_anc_assist_comm.h"
#include "tgt_hardware.h"

static uint32_t g_fb_ch = 0;
static uint32_t g_ref_ch = 0;
static uint32_t g_fb1_ch = 0;
static uint32_t g_ref1_ch = 0;
static uint32_t g_mic_index_buf[4];

#define EXT_HEAP_ENABLE_MULTI_HEAP

#define HEAP_BUFF_SIZE (6 * 1024)

#include "ext_heap.h"

static uint8_t adj_eq_ext_heap[HEAP_BUFF_SIZE];

int32_t adj_eq_heap_init(void)
{
    return ext_heap_init(adj_eq_ext_heap);
}

int32_t adj_eq_heap_deinit(void)
{
    TRACE(0,"[%s]..",__func__);
    return ext_heap_deinit();
}

custom_allocator *adj_eq_allocator(void)
{
    return &ext_allocator;
}

// #define CAL_MIPS
#ifdef CAL_MIPS
#include "hal_timer.h"
#endif
static int32_t g_working_status = 0;
static AdjEQState *adj_eq_rev_st;
extern const AdjEQConfig audio_adj_eq_rev_cfg;
extern void app_anc_assist_get_cfg(int *frame_size, int *sample_rate, int *ch_num);
extern void audio_adj_eq_rev_switch(int val);

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"adj_eq";
#define ADJ_EQ_FRAME_SIZE   (120)
#define ADJ_EQ_SAMPLE_RATE   (16000)

int32_t app_voice_assist_adj_eq_rev_open(void)
{
    TRACE(0, "[%s] ADJ EQ open stream", __func__);
    // int anc_assist_frame, anc_assist_sample_rate, ch_num;
    // app_anc_assist_get_cfg(&anc_assist_frame, &anc_assist_sample_rate, &ch_num);
    // TRACE(0, "[%s] frame=%d, sample_rate=%d, num=%d", __func__, anc_assist_frame, anc_assist_sample_rate, ch_num);
    adj_eq_heap_init();
    adj_eq_rev_st = adj_eq_rev_create(2, ADJ_EQ_FRAME_SIZE, ADJ_EQ_SAMPLE_RATE, &audio_adj_eq_rev_cfg, adj_eq_allocator());
    // speed up
    app_sysfreq_req(APP_SYSFREQ_USER_ADJ_EQ_REV, APP_SYSFREQ_104M);
    app_anc_assist_open(_index);
    return 0;
}

int32_t app_voice_assist_adj_eq_rev_close(void)
{
    TRACE(0, "[%s] ADJ EQ close stream", __func__);
    // recover sysfreq
    app_sysfreq_req(APP_SYSFREQ_USER_ADJ_EQ_REV, APP_SYSFREQ_32K);
    app_anc_assist_close(_index);
    adj_eq_rev_destroy(adj_eq_rev_st);
    ext_heap_deinit();
    return 0;
}

static int32_t voice_assist_adj_eq_rev_process(anc_assist_frame_data_t *process_frame_data)
{
#ifdef CAL_MIPS
    static int start = 0;
    static int end = 0;
    static int pre = 0;
    int cpu_freq = hal_sys_timer_calc_cpu_freq(5, 0) / 1000000;
    TRACE(2, "[%s]:CPU freq: %u M",__func__, cpu_freq);
    TRACE(3,"=============== start ================");
    start = hal_fast_sys_timer_get();
#endif

    if(g_working_status == 0){
        // TRACE(0, "[%s] ADJ EQ has already closed", __func__);
        return 0;
    }

    uint32_t frame_len = process_frame_data->frame_len;
    float *fb_buf[2] = {NULL};
    float *ref_buf[2] = {NULL};

    uint32_t mic_ch_index = 0;
    app_anc_assist_get_mic_buf_index(g_fb_ch, &mic_ch_index);
    fb_buf[0] = process_frame_data->adc_ch_buf[mic_ch_index];
    app_anc_assist_get_mic_buf_index(g_ref_ch, &mic_ch_index);
    ref_buf[0] = process_frame_data->adc_ch_buf[mic_ch_index];
#if defined(FREEMAN_ENABLED_STERO)
    app_anc_assist_get_mic_buf_index(g_fb1_ch, &mic_ch_index);
    fb_buf[1] = process_frame_data->adc_ch_buf[mic_ch_index];
    app_anc_assist_get_mic_buf_index(g_ref1_ch, &mic_ch_index);
    ref_buf[1] = process_frame_data->adc_ch_buf[mic_ch_index];
#endif

    float POSSIBLY_UNUSED *fb_buf_ptr[2];
    float POSSIBLY_UNUSED *ref_buf_ptr[2];
    uint32_t loop_cnt = frame_len / ADJ_EQ_FRAME_SIZE;
    uint32_t offset = 0;
    for(int cnt = 0; cnt < loop_cnt; cnt++) {
        fb_buf_ptr[0] = fb_buf[0] + offset;
        fb_buf_ptr[1] = fb_buf[1] + offset;
        ref_buf_ptr[0] = ref_buf[0] + offset;
        ref_buf_ptr[1] = ref_buf[1] + offset;
        adj_eq_rev_filter_estimate(adj_eq_rev_st, fb_buf_ptr, ref_buf_ptr, ADJ_EQ_FRAME_SIZE);
        offset += ADJ_EQ_FRAME_SIZE;
    }

#ifdef CAL_MIPS
    end = hal_fast_sys_timer_get();
    int mips = (end - start) * cpu_freq / (start - pre);
    TRACE(3,"[%s] Usage: %d / %d (ticks).", __func__, end - start, start - pre);
    TRACE(2,"[%s] Usage: %d (MIPS).", __func__, mips);
    pre = start;
    TRACE(3,"=============== end ================");
#endif
    return 0;
}

static anc_assist_user_mic_cfg_t voice_assist_adj_eq_rev_get_mic_map(void)
{
    uint32_t adj_eq_rev_mic_map = 0;
    anc_assist_user_mic_cfg_t adj_eq_rev_mic_cfg;

    adj_eq_rev_mic_cfg.fs = ADJ_EQ_SAMPLE_RATE;

    adj_eq_rev_mic_map |= g_fb_ch | g_ref_ch;
#if defined(FREEMAN_ENABLED_STERO)
    adj_eq_rev_mic_map |= g_fb1_ch | g_ref1_ch;
#endif

    AncAssistConfig *cfg = app_voice_assist_get_anc_cfg();
    cfg->enable_list_cfg.extern_adj_eq_rev_en = true;

    adj_eq_rev_mic_cfg.mic_ch_map = adj_eq_rev_mic_map;

    return adj_eq_rev_mic_cfg;
}

static const voice_assist_algo_callback_t adj_eq_rev_assist_algo_dsp = {
    .cap_process  = voice_assist_adj_eq_rev_process,
};

static const voice_assist_stream_callback_t voice_assist_adj_eq_rev_stream = {
    .get_mic_cfg       = voice_assist_adj_eq_rev_get_mic_map,
};

voice_assist_user_register_cfg voice_assist_adj_eq_cfg_cfg = {
    .voice_assist_callback = &voice_assist_adj_eq_rev_stream,
    .assist_algo_dsp = &adj_eq_rev_assist_algo_dsp,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_adj_eq_rev_init(void)
{
    g_fb_ch = ANC_FB_MIC_CH_L;
    g_ref_ch = ANC_REF_MIC_CH_L;
#if defined(FREEMAN_ENABLED_STERO)
    g_fb1_ch = ANC_FB_MIC_CH_R;
    g_ref1_ch = ANC_REF_MIC_CH_R;
#endif

    g_mic_index_buf[0] = g_fb_ch;
    g_mic_index_buf[1] = g_ref_ch;
    g_mic_index_buf[2] = g_fb1_ch;
    g_mic_index_buf[3] = g_ref1_ch;
    _index = app_voice_assist_stream_register(user_name, &voice_assist_adj_eq_cfg_cfg, NULL, g_mic_index_buf);
    app_voice_assist_dsp_register(&_index, user_name , &voice_assist_adj_eq_cfg_cfg);

    return 0;
}

void app_voice_assist_adj_eq_rev_set_status(int val)
{
    g_working_status = val;
    audio_adj_eq_rev_switch(g_working_status);
}
#endif