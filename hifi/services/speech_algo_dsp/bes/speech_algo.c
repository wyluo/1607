/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "speech_algo.h"
#include "plat_types.h"
#include "hal_trace.h"
#include "string.h"
#include "speech_cfg.h"
#include "speech_memory.h"
#include "hifi4_math.h"

#define SPEECH_TX_2MIC_NS7
#define SPEECH_TX_AEC
//#define SPEECH_TX_NS
#define SPEECH_TX_EQ
#define SPEECH_TX_COMPEXP
#define SPEECH_RX_EQ
#define SPEECH_RX_COMPEXP

#ifdef SPEECH_TX_2MIC_NS7
static Speech2MicNs7State *dualmic_ns7_st = NULL;
static float mic_calib_filter[128] = {1.f, };
#endif
#ifdef SPEECH_TX_NS
static SpeechNs4State *ns4_st = NULL;
#endif
#ifdef SPEECH_TX_AEC
static Ec2FloatState *ec2float_st = NULL;
#endif
#ifdef SPEECH_TX_EQ
static EqState *tx_eq_st = NULL;
#endif
#ifdef SPEECH_TX_COMPEXP
static CompexpState *tx_comp_st = NULL;
#endif
#ifdef SPEECH_RX_EQ
static EqState *rx_eq_st = NULL;
#endif
#ifdef SPEECH_RX_COMPEXP
static CompexpState *rx_comp_st = NULL;
#endif
static speech_algo_dsp_cfg_t g_speech_dsp_cfg = {0};

//#define TEST_MIPS
#ifdef TEST_MIPS
#include "hal_timer.h"
static uint32_t tx_start_ticks = 0;
static uint32_t tx_end_ticks = 0;
#endif

#if defined(_TUNING_ALGO)
static call_algo_cfg_t g_tuning_algo_cfg;
static bool g_tuning_algo_cfg_flag = false;
#endif

static void check_buffer_align(char* x)
{
    if((uintptr_t)x & 7)
        TRACE(1, "WARNING: buffer (%p) should be times of 8!", x);
}

int32_t speech_algo_open(speech_algo_dsp_cfg_t *cfg)
{
    g_speech_dsp_cfg = *cfg;
    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mic_num=%d, mode=%d", __func__, \
                                        g_speech_dsp_cfg.sample_rate, \
                                        g_speech_dsp_cfg.frame_len, \
                                        g_speech_dsp_cfg.mic_num, \
                                        g_speech_dsp_cfg.mode);

    POSSIBLY_UNUSED int fs = g_speech_dsp_cfg.sample_rate;
    POSSIBLY_UNUSED int frame_size = g_speech_dsp_cfg.frame_len;

#if defined(_TUNING_ALGO)
    g_tuning_algo_cfg_flag = false;
#endif

    TRACE(1,"SPEECH_TX_CONFIG");
#if defined(SPEECH_TX_2MIC_NS7)
static const Speech2MicNs7Config dualmic_ns7_cfg = {
    .bypass =       0,
    .wnr_enable =   1,
    .wind_thd =     0.7,
    .wnd_pwr_thd =  1600,
    .wind_gamma =   0.7,
    .state_trans_frame_thd = 60,
    .af_enable =    1,
    .filter_gamma = 0.9,
    .vad_bin_start1 =   50,
    .vad_bin_end1 =   3230,
    .vad_bin_start2 =   300,
    .vad_bin_end2 =   930,
    .vad_bin_start3 =   150,
    .vad_bin_end3 =   1500,
    .coef1_thd =    0.94F,
    .coef2_thd =    0.9F,
    .coef3_thd =    30.0F,
    .supp_times =   2,

    .calib_enable=  1,
    .calib_delay=   2,
    .filter=       mic_calib_filter,
    .filter_len=  ARRAY_SIZE(mic_calib_filter),

    .low_ram_enable=    0,
    .low_mips_enable=    0,

    .echo_supp_enable=  0,
    .ref_delay= 0,

    .post_supp_enable=  0,
    .denoise_db=    -20,
};
#endif

#ifdef SPEECH_TX_AEC
static const Ec2FloatConfig config = {
    .bypass = 0,
    .hpf_enabled = 0,
    .af_enabled = 1,
    .adprop_enabled = 0,
    .varistep_enabled = 0,
    .nlp_enabled = 1,
    .clip_enabled = 0,
    .stsupp_enabled = 0,
    .hfsupp_enabled = 0,
    .constrain_enabled = 0,
    .ns_enabled = 1,
    .cng_enabled = 0,
    .blocks = 1,
    .delay = 0,
    .gamma = 0.875,
    .echo_band_start = 300,
    .echo_band_end = 1800,
    .min_ovrd = 2,
    .target_supp = -40,
    .highfre_band_start = 4000,
    .highfre_supp = 8.f,
    .noise_supp = -15,
    .cng_type = 1,
    .cng_level = -60,
    .clip_threshold = -20.f,
    .banks = 64,
};
#endif

#ifdef SPEECH_TX_NS
static const SpeechNs4Config ns4_cfg = {
    .bypass = 0,
    .denoise_dB = -18,
};
#endif

#ifdef SPEECH_TX_EQ
static const EqConfig tx_eq_cfg = {
    .bypass = 0,
    .gain   = 0.f,
    .num    = 1,
    .params = {
        {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
    },
};
#endif

#ifdef SPEECH_TX_COMPEXP
static const CompexpConfig tx_compexp_cfg = {
    .bypass =              0,
    .type =                0,
    .comp_threshold =      -15.f,
    .comp_ratio =          2.f,
    .expand_threshold =    -45.f,
    .expand_ratio =        0.555,
    .attack_time =         0.001f,
    .release_time =        0.002f,
    .makeup_gain =         6,
    .delay =               32,
    .tav =                 0.2
};
#endif

    TRACE(1,"SPEECH_TX_2MIC_NS7");
#ifdef SPEECH_TX_2MIC_NS7
    dualmic_ns7_st = speech_2mic_ns7_create(fs, frame_size, &dualmic_ns7_cfg);
#endif
    TRACE(1,"SPEECH_TX_AEC");
#ifdef SPEECH_TX_AEC
    ec2float_st = ec2float_create(fs, frame_size, 0, &config);
#endif
    TRACE(1,"SPEECH_TX_NS");
#ifdef SPEECH_TX_NS
    ns4_st = speech_ns4_create(fs, frame_size, &ns4_cfg);
#endif
    TRACE(1,"SPEECH_TX_EQ");
#ifdef SPEECH_TX_EQ
    tx_eq_st = eq_init(fs, frame_size, &tx_eq_cfg);
#endif
    TRACE(1,"SPEECH_TX_COMPEXP");
#ifdef SPEECH_TX_COMPEXP
    tx_comp_st = compexp_create(fs, frame_size, &tx_compexp_cfg);
#endif

    TRACE(1,"SPEECH_RX_CONFIG");
#ifdef SPEECH_RX_EQ
static const EqConfig rx_eq_cfg = {
    .bypass = 0,
    .gain   = 0.f,
    .num    = 1,
    .params = {
        {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
    },
};
#endif

#ifdef SPEECH_RX_COMPEXP
static const CompexpConfig rx_compexp_cfg = {
    .bypass =              0,
    .type =                0,
    .comp_threshold =      -15.f,
    .comp_ratio =          2.f,
    .expand_threshold =    -45.f,
    .expand_ratio =        0.555,
    .attack_time =         0.001f,
    .release_time =        0.002f,
    .makeup_gain =         6,
    .delay =               32,
    .tav =                 0.2
};
#endif

    TRACE(1,"SPEECH_RX_EQ");
#ifdef SPEECH_RX_EQ
    rx_eq_st = eq_init(fs, frame_size, &rx_eq_cfg);
#endif
    TRACE(1,"SPEECH_RX_COMPEXP");
#ifdef SPEECH_RX_COMPEXP
    rx_comp_st = compexp_create(fs, frame_size, &rx_compexp_cfg);
#endif

    return 0;
}

int32_t speech_algo_close(void)
{
    TRACE(1, "[%s]: release tx speech algo memory", __func__);
#if defined(SPEECH_TX_2MIC_NS7)
    if(dualmic_ns7_st){
        speech_2mic_ns7_destroy(dualmic_ns7_st);
        dualmic_ns7_st = NULL;
    }
#endif
#if defined(SPEECH_TX_AEC)
    if(ec2float_st) {
        ec2float_destroy(ec2float_st);
        ec2float_st = NULL;
    }
#endif
#ifdef SPEECH_TX_NS
    if(ns4_st) {
        speech_ns4_destroy(ns4_st);
        ns4_st = NULL;
    }
#endif
#if defined(SPEECH_TX_EQ)
    if(tx_eq_st) {
        eq_destroy(tx_eq_st);
        tx_eq_st = NULL;
    }
#endif
#ifdef SPEECH_TX_COMPEXP
    if(tx_comp_st) {
        compexp_destroy(tx_comp_st);
        tx_comp_st = NULL;
    }
#endif
    TRACE(1, "[%s]: release rx speech algo memory", __func__);
#if defined(SPEECH_RX_EQ)
    if(rx_eq_st) {
        eq_destroy(rx_eq_st);
        rx_eq_st = NULL;
    }
#endif
#ifdef SPEECH_RX_COMPEXP
    if(rx_comp_st) {
        compexp_destroy(rx_comp_st);
        rx_comp_st = NULL;
    }
#endif
    return 0;
}

int32_t speech_algo_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

#if defined(_TUNING_ALGO)
    if (len != sizeof(call_algo_cfg_t)) {
        TRACE(3, "[%s] Invalid len: %d != %d", __func__, len, sizeof(call_algo_cfg_t));
        return 1;
    }

    memcpy((uint8_t *)&g_tuning_algo_cfg, cfg, len);
    g_tuning_algo_cfg_flag = true;

    TRACE(1, "[%s] FIXME: Check cfg value", __func__);
#endif

    return 0;
}

int32_t speech_algo_capture_process(SPEECH_PCM_T *in[PCM_CHANNEL_NUM], SPEECH_PCM_T *out, uint32_t frame_len)
{
#if defined(_TUNING_ALGO)
    if (g_tuning_algo_cfg_flag) {
        TRACE(1, "[%s] FIXME: Call algo_set_cfg", __func__);
        g_tuning_algo_cfg_flag = false;
    }
#endif

    int32_t *pcm32_buf = in[PCM_CHANNEL_MIC1];
#if defined(SPEECH_TX_2MIC_NS7)
    int32_t *pcm32_buf2 = in[PCM_CHANNEL_MIC2];
#endif
    int32_t *ref32_buf = in[PCM_CHANNEL_REF];
    int i;

#ifdef TEST_MIPS
    uint32_t old_tick = tx_start_ticks;
    tx_start_ticks = hal_fast_sys_timer_get();
#endif

    for(i=0;i<frame_len;i++)
    {
        pcm32_buf[i] = (int32_t)(pcm32_buf[i]>>8);
#if defined(SPEECH_TX_2MIC_NS7)
        pcm32_buf2[i] = (int32_t)(pcm32_buf2[i]>>8);
#endif
        ref32_buf[i] = (int32_t)(ref32_buf[i]>>8);
    }

#ifdef SPEECH_TX_2MIC_NS7
    speech_2mic_ns7_process(dualmic_ns7_st, pcm32_buf, pcm32_buf2, ref32_buf, frame_len * 2, pcm32_buf);
#endif
#ifdef SPEECH_TX_AEC
    ec2float_process(ec2float_st, pcm32_buf, ref32_buf, frame_len, pcm32_buf);
#endif
#ifdef SPEECH_TX_NS
    speech_ns4_process(ns4_st, pcm32_buf, frame_len);
#endif
#ifdef SPEECH_TX_EQ
    eq_process_int24(tx_eq_st, pcm32_buf, frame_len);
#endif

    for(i=0;i<frame_len;i++)
        pcm32_buf[i] <<= 8;

#ifdef SPEECH_TX_COMPEXP
    compexp_process_int24_opti(tx_comp_st, pcm32_buf, frame_len);
#endif
    for(i=0;i<frame_len;i++)
        out[i] = pcm32_buf[i];

#ifdef TEST_MIPS
     tx_end_ticks = hal_fast_sys_timer_get();
     TRACE(2,"[%s] takes %d us in  %d us", __FUNCTION__,
           FAST_TICKS_TO_US(tx_end_ticks - tx_start_ticks),FAST_TICKS_TO_US(tx_start_ticks - old_tick));
#endif

    return 0;
}

int32_t speech_algo_playback_process(SPEECH_PCM_T *in, SPEECH_PCM_T *out, uint32_t frame_len)
{
    check_buffer_align((char*)in);
    for(uint32_t i=0;i<frame_len;i++) {
        in[i] >>= 8;
    }

#ifdef SPEECH_RX_EQ
    eq_process_int24(rx_eq_st, in, frame_len);
#endif
#ifdef SPEECH_RX_COMPEXP
    for (uint32_t i = 0; i < frame_len; i++) {
        in[i] <<= 8;
    }
    compexp_process_int24_opti(rx_comp_st, in, frame_len);
#endif
    for (uint32_t i = 0; i < frame_len; i++) {
        out[i] = in[i];
    }

    return 0;
}

int32_t speech_algo_audio_open(speech_algo_dsp_cfg_t *cfg)
{
    g_speech_dsp_cfg = *cfg;
    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mode=%d", __func__, \
                                        g_speech_dsp_cfg.sample_rate, \
                                        g_speech_dsp_cfg.frame_len, \
                                        g_speech_dsp_cfg.mode);
    // Add your algo open

    return 0;
}

int32_t speech_algo_audio_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    // Add your algo close

    return 0;
}

int32_t speech_algo_audio_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

    // Add your algo set cfg or create a new set cfg API

    return 0;
}

int32_t speech_algo_audio_process(SPEECH_PCM_T *in, SPEECH_PCM_T *out, uint32_t frame_len)
{
    for (uint32_t i = 0; i < frame_len; i++) {
        out[i] = in[i] >> 1;
    }

    return 0;
}