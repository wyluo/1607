/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "app_mcpp_algo.h"
#include "plat_types.h"
#include "hal_trace.h"
#include "string.h"
#include "speech_cfg.h"
#include "speech_memory.h"
#include "hifi4_math.h"
#include "stream_mcps.h"
#include "app_utils.h"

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

static APP_MCPP_STREAM_PCM_INFO_T g_capture_cfg = {0};
static APP_MCPP_STREAM_PCM_INFO_T g_playback_cfg = {0};

#define SPEECH_HEAP_MEMORY_SIZE (100 * 1024)
static uint8_t speech_heap_memory[SPEECH_HEAP_MEMORY_SIZE] = {0};

static void check_buffer_align(char* x)
{
    if((uintptr_t)x & 7)
        TRACE(1, "WARNING: buffer (%p) should be times of 8!", x);
}

/***************************capture***************************/

int32_t algo_process_call_capture_open(APP_MCPP_STREAM_PCM_INFO_T *cfg)
{
    g_capture_cfg = *cfg;
    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mic_num=%d, mode=%d", __func__, \
                                        g_capture_cfg.in.sample_rate, \
                                        g_capture_cfg.in.algo_frame_len, \
                                        g_capture_cfg.in.channel_num, \
                                        g_capture_cfg.params[SCO_MODE]);

#if defined(CALC_MIPS_CNT_THD_MS)
    float frame_ms = (float)(g_capture_cfg.in.algo_frame_len * 1000) / g_capture_cfg.in.sample_rate;
    stream_mcps_start("CALL_TX", frame_ms, CALC_MIPS_CNT_THD_MS);
    TRACE(4, "[%s] sample rate=%d, frams ms=%.2f, cnt_ms=%d", __func__,
                        g_capture_cfg.in.sample_rate, (double)frame_ms, CALC_MIPS_CNT_THD_MS);
#endif

    app_sysfreq_req(APP_SYSFREQ_USER_SPEECH_ALGO, APP_SYSFREQ_104M);
    speech_heap_init(speech_heap_memory, SPEECH_HEAP_MEMORY_SIZE);

    POSSIBLY_UNUSED int fs = g_capture_cfg.in.sample_rate;
    POSSIBLY_UNUSED int frame_size = g_capture_cfg.in.algo_frame_len;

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


    return 0;
}

int32_t algo_process_call_capture_close(void)
{
    TRACE(1, "[%s] ...", __func__);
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

    app_sysfreq_req(APP_SYSFREQ_USER_SPEECH_ALGO, APP_SYSFREQ_32K);

#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_stop("CALL_TX");
#endif
    return 0;
}

int32_t algo_process_call_capture_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

    // Set your algo config or tuning algo config

    return 0;
}

int32_t algo_process_call_capture_ctl(uint32_t ctl, uint8_t *ptr, uint32_t ptr_len)
{
    ASSERT(ptr != NULL, "[%s] cfg is NULL", __func__);

    // Ctrl your algo params or return algo params

    return 0;
}

MCPP_TEXT_LOC
int32_t algo_process_call_capture_process(uint8_t *in, uint8_t *out, uint32_t frame_len)
{
#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_pre("CALL_TX");
#endif

    if (g_capture_cfg.in.sample_bytes == sizeof(int16_t)){
        int16_t *pcm_in = (int16_t *)in;
        int16_t *pcm_out = (int16_t *)out;
#if 0
        // Add your 16bit algo process
#else
        uint16_t channel_num = 0;
        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[channel_num * frame_len + i];
        }
#endif
    } else if (g_capture_cfg.in.sample_bytes == sizeof(int32_t)){
        int32_t *pcm_in = (int32_t *)in;
        int32_t *pcm_out = (int32_t *)out;
#if 1
        int32_t *pcm32_buf = pcm_in;
#if defined(SPEECH_TX_2MIC_NS7)
        int32_t *pcm32_buf2 = (int32_t *)&pcm_in[frame_len];
#endif
        int32_t *ref32_buf = (int32_t *)&pcm_in[(g_capture_cfg.in.channel_num - 1) * frame_len];
        int i;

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
            pcm_out[i] = pcm32_buf[i];

#else
        uint16_t channel_num = 0;
        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[channel_num * frame_len + i];
        }
#endif
    }
#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_post("CALL_TX");
#endif
    return 0;
}

/***************************playback***************************/

int32_t algo_process_call_playback_open(APP_MCPP_STREAM_PCM_INFO_T *cfg)
{
    g_playback_cfg = *cfg;
    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mic_num=%d", __func__, \
                                        g_playback_cfg.in.sample_rate, \
                                        g_playback_cfg.in.algo_frame_len, \
                                        g_playback_cfg.in.channel_num);

    POSSIBLY_UNUSED int fs = g_playback_cfg.in.sample_rate;
    POSSIBLY_UNUSED int frame_size = g_playback_cfg.in.algo_frame_len;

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

#if defined(CALC_MIPS_CNT_THD_MS)
    float frame_ms = (float)(g_playback_cfg.in.algo_frame_len * 1000) / g_playback_cfg.in.sample_rate;
    stream_mcps_start("CALL_RX", frame_ms, CALC_MIPS_CNT_THD_MS);
    TRACE(4, "[%s] sample rate=%d, frams us=%d, cnt_ms=%d", __func__,
                        g_playback_cfg.in.sample_rate, (int)(frame_ms * 1000), CALC_MIPS_CNT_THD_MS);
#endif
    return 0;
}

int32_t algo_process_call_playback_close(void)
{
    TRACE(1, "[%s] ...", __func__);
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

#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_stop("CALL_RX");
#endif
    return 0;
}

int32_t algo_process_call_playback_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

    // Set your algo config or tuning algo config

    return 0;
}

int32_t algo_process_call_playback_ctl(uint32_t ctl, uint8_t *ptr, uint32_t ptr_len)
{
    ASSERT(ptr != NULL, "[%s] cfg is NULL", __func__);

    // Ctrl your algo params or return algo params

    return 0;
}

MCPP_TEXT_LOC
int32_t algo_process_call_playback_process(uint8_t *in, uint8_t *out, uint32_t frame_len)
{
#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_pre("CALL_RX");
#endif

    if (g_playback_cfg.in.sample_bytes == sizeof(int16_t)){
        int16_t *pcm_in = (int16_t *)in;
        int16_t *pcm_out = (int16_t *)out;
#if 0
        // Add your 16bit algo process
#else
        uint16_t channel_num = 0;
        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[channel_num * frame_len + i];
        }
#endif
    } else if (g_playback_cfg.in.sample_bytes == sizeof(int32_t)){
        int32_t *pcm_in = (int32_t *)in;
        int32_t *pcm_out = (int32_t *)out;
#if 1
        check_buffer_align((char*)pcm_in);
        for(uint32_t i=0;i<frame_len;i++) {
            pcm_in[i] >>= 8;
        }

#ifdef SPEECH_RX_EQ
        eq_process_int24(rx_eq_st, pcm_in, frame_len);
#endif

        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_in[i] <<= 8;
        }
#ifdef SPEECH_RX_COMPEXP
        compexp_process_int24_opti(rx_comp_st, pcm_in, frame_len);
#endif
        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[i];
        }
#else
        uint16_t channel_num = 0;
        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[channel_num * frame_len + i];
        }
#endif
    }

#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_post("CALL_RX");
#endif
    return 0;
}

const static algo_process_stream_t algo_process_call_capture = {
    .open    = algo_process_call_capture_open,
    .close   = algo_process_call_capture_close,
    .set_cfg = algo_process_call_capture_set_cfg,
    .ctl     = algo_process_call_capture_ctl,
    .process = algo_process_call_capture_process,
};

const static algo_process_stream_t algo_process_call_playback = {
    .open    = algo_process_call_playback_open,
    .close   = algo_process_call_playback_close,
    .set_cfg = algo_process_call_playback_set_cfg,
    .ctl     = algo_process_call_playback_ctl,
    .process = algo_process_call_playback_process,
};

APP_MCPP_ALGO_REGISTER("Call_Capture", algo_process_call_capture)
APP_MCPP_ALGO_REGISTER("Call_Playback", algo_process_call_playback)
