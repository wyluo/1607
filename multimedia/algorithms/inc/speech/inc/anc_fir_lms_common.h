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


#ifndef __ANC_FIR_LMS_COMMON_H__
#define __ANC_FIR_LMS_COMMON_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdbool.h"
#include "stdint.h"
#include "iirfilt.h"
#include "custom_allocator.h"
#include "anc_assist.h"


#ifndef VQE_SIMULATE
#include "anc_process.h"
#else
#include "hal_aud.h"
// copy from anc_process.h
#define AUD_COEF_LEN        (500)
#define AUD_IIR_NUM        (13)

typedef struct _aud_fir_item
{
    int32_t    fir_bypass_flag;
    int32_t    fir_len;
    int32_t    fir_coef[AUD_COEF_LEN];
} aud_fir_item;

typedef struct _struct_anc_fir_cfg
{
    aud_fir_item anc_fir_cfg_ff_l;
    aud_fir_item anc_fir_cfg_ff_r;
    aud_fir_item anc_fir_cfg_fb_l;
    aud_fir_item anc_fir_cfg_fb_r;
    aud_fir_item anc_fir_cfg_tt_l;
    aud_fir_item anc_fir_cfg_tt_r;
    aud_fir_item anc_fir_cfg_mc_l;
    aud_fir_item anc_fir_cfg_mc_r;
} struct_anc_fir_cfg;
#endif

#ifdef ENABLE_DUAL_ADAPT_FIR
#define ADAPT_FF_MIC_NUM (2)
#endif

#ifndef ADAPT_FF_MIC_NUM
#define ADAPT_FF_MIC_NUM (1)
#endif

#ifdef ENABLE_ADAPTIVE_FF_IIR
#define ADAPTIVE_FF_IIR  // disabled by default; open adapt_iir before adapt_fir
#endif

#ifdef ENABLE_SERIES_FIR
#define SERIES_FIR       // open for series fir
#endif

#ifdef ENABLE_ADAPT_ANC_TEST_MODE
#define ADAPT_ANC_TEST_MODE
#endif

#ifdef DISABLE_OPTIMAL_TF
#define NO_OPTIMAL_TF   // disabled by default
#endif

#ifdef ENABLE_EVENT_DETECTION_VPU_AEC
#define EVENT_DETECTION_VPU_AEC   // disabled by default
#endif

#ifdef SERIES_FIR
#define FIR_COEF_0 0.5
#else
#define FIR_COEF_0 0.0
#endif

#if defined(FREEMAN_ENABLED_STERO)
#define FIR_CHANNEL_NUM (2)
#else
#define FIR_CHANNEL_NUM (1)
#endif

// #define WEAR_LEAK_STATUS_CHANGED_DETECT
// #define MC_FIR_LMS_ENABLED

/*adapt ht*/
#if !defined(CHIP_BEST307P) && !defined(CHIP_BEST307PH) && !defined(CHIP_BEST1505)
#define  SUPPORT_FIR_LMS_ADAPT_HT
// #define FIR_LMS_ADAPT_HT_ENABLED // disabled by default
#endif

#if defined(CHIP_BEST1702)
#if (FIR_CHANNEL_NUM == 2) // STEREO
#define LOCAL_FIR_LEN (960)     //  dual FIR
#else                      // TWS
#if (ADAPT_FF_MIC_NUM == 2)     // dual FIR
#define LOCAL_FIR_LEN (960 * 2)
#else                           // single FIR
#define LOCAL_FIR_LEN (960 * 4)
#endif
#endif
#elif defined(CHIP_BEST1607) || defined(CHIP_BEST1605)
#if (ADAPT_FF_MIC_NUM == 2)     // TWS dual FIR
#define LOCAL_FIR_LEN (960 * 2)
#else                           // TWS single FIR
#define LOCAL_FIR_LEN (960 * 4)
#endif
#elif defined(CHIP_BEST1502P)
#if (FIR_CHANNEL_NUM == 2) // STEREO
#define LOCAL_FIR_LEN (960)
#else                      // TWS
#define LOCAL_FIR_LEN (960 * 2)
#endif
#else
#define LOCAL_FIR_LEN (960)
#endif

#define FIR_SAMPLE_RATE (32000)

#if FIR_SAMPLE_RATE == 48000
#define FIR_BLOCK_SIZE (360)
#elif FIR_SAMPLE_RATE == 32000
#define FIR_BLOCK_SIZE (240)
#else
#define FIR_BLOCK_SIZE (120)
#endif

#define SKIP_FRAME_COUNT (70)

#if defined(VOICE_ASSIST_FF_IIR_LMS)
#define FIR_CAPTURE_SAMPLE_RATE (16000)
#define FIR_CAPTURE_BLOCK_SIZE (120)
#else
#define FIR_CAPTURE_SAMPLE_RATE (32000)
#define FIR_CAPTURE_BLOCK_SIZE (240)
#endif

#define MAX_ADAPT_FIR_LEN (LOCAL_FIR_LEN / 12)

typedef enum
{
    ANC_FF_FIR_LMS_STAGE_IDLE = 0,
    ANC_FF_FIR_LMS_STAGE_SKIP,
    ANC_FF_FIR_LMS_STAGE_PNC,
    ANC_FF_FIR_LMS_STAGE_WAITING_ANC_ON,
    ANC_FF_FIR_LMS_STAGE_ANC,
    ANC_FF_FIR_LMS_STAGE_WAITING_ADAPTIVE_ANC_ON,
    ANC_FF_FIR_LMS_STAGE_ADAPTIVE_IIR,
    ANC_FF_FIR_LMS_STAGE_ADAPTIVE_ANC,
    ANC_FF_FIR_LMS_STAGE_NORMAL_ANC,
    ANC_FF_FIR_LMS_STAGE_WAITING_ANC_OFF,
    ANC_FF_FIR_LMS_STAGE_NUM,
} ANC_FF_FIR_LMS_STAGE;

typedef enum
{
    ANC_FF_FIR_LMS_RES_NORMAL = 0,
    ANC_FF_FIR_LMS_RES_PZ_ERR,
    ANC_FF_FIR_LMS_RES_SZ_ERR,
    ANC_FF_FIR_LMS_RES_BACKTRACK,
    ANC_FF_FIR_LMS_RES_BYPASS_FF_FIR,
    ANC_FF_FIR_LMS_RES_CONVERGENT,
    ANC_FF_FIR_LMS_RES_IN_CONVERGING,
} ANC_FF_FIR_LMS_RES;

static POSSIBLY_UNUSED const char *stage_desc[ANC_FF_FIR_LMS_STAGE_NUM] = {
    "IDLE",
    "SKIP",
    "PNC",
    "WAITING ANC ON",
    "ANC",
    "WAITING ADAPTIVE ANC ON",
    "ADAPTIVE IIR",
    "ADAPTIVE ANC",
    "NORMAL ANC",
    "WAITING ANC OFF",
};

typedef enum
{
    ANC_FF_FIR_LMS_FREQ_LOW = 0, // event detection
    ANC_FF_FIR_LMS_FREQ_MID,     // event detection + aec
    ANC_FF_FIR_LMS_FREQ_HIGH,    // event detection + aec + fir
    ANC_FF_FIR_LMS_FREQ_NONE,          // close
} ANC_FF_FIR_LMS_FREQ;

typedef enum
{
    FIR_ADAPT_INVALID = 0,
    FIR_ADAPT_ANC,
    FIR_ADAPT_HT,
    FIR_ADAPT_CTRL,
} fir_adapt_mode_t;

typedef struct {
    float ff_gain;
    float fb_gain;
    float mc_gain;
} FIR_LMS_CALIB_GAIN;

typedef struct {
    float base_denoise;
    float iir_denoise;
    float fir_denoise;
} denoise_res_t;

typedef struct {
    enum IIR_BIQUARD_TYPE type;
    float       gain;
    int         freq;
    float       q;
}Biquard_Param;

#ifdef VQE_SIMULATE
#define AUD_IIR_NUM 8
#endif

typedef struct {
    bool reverse;
    float ref_gain;
    uint32_t filt_cnt;
    Biquard_Param filt[AUD_IIR_NUM];
}FIR_LMS_FILTER_CFG_T;

typedef struct {
    bool cached;
    float g_gain;
    FIR_LMS_FILTER_CFG_T filt_cfg;
} IIR_LMS_FILTER_CACHE_T;

typedef struct {
    bool cached;
    float fir_coeffs[MAX_ADAPT_FIR_LEN];
#if defined(ADAPTIVE_FF_IIR)
    IIR_LMS_FILTER_CACHE_T iir_cache;
#endif
} FIR_LMS_FILTER_CACHE_T;

typedef struct {
    anc_assist_pcm_t **ff_mic;
    uint8_t ff_ch_num;
    anc_assist_pcm_t **fb_mic;
    uint8_t fb_ch_num;
    anc_assist_pcm_t **talk_mic;
    uint8_t talk_ch_num;
    anc_assist_pcm_t **ref;
    uint8_t ref_ch_num;
    anc_assist_pcm_t *vpu_mic;
    uint32_t frame_len;
} process_frame_data_t;

typedef struct
{
    // Status changed flag
    uint32_t    ff_gain_changed[MAX_FF_CHANNEL_NUM];
    uint32_t    fb_gain_changed[MAX_FB_CHANNEL_NUM];
    uint32_t    curve_changed[MAX_FB_CHANNEL_NUM];
    uint32_t    fir_flag_changed;

    // Who change gain or curve
    anc_assist_algo_id_t    ff_gain_id[MAX_FF_CHANNEL_NUM];
    anc_assist_algo_id_t    fb_gain_id[MAX_FB_CHANNEL_NUM];
    anc_assist_algo_id_t    curve_id[MAX_FB_CHANNEL_NUM];
    anc_assist_algo_id_t    fir_flag_id;

    // Gain or curve
    float   ff_gain[MAX_FF_CHANNEL_NUM];
    float   fb_gain[MAX_FB_CHANNEL_NUM];
    uint32_t    curve_index[MAX_FB_CHANNEL_NUM];
    uint32_t    fir_flag;

    noise_status_t noise_status;
    wind_status_t wind_status;

} ANCFFFirLmsRes;

typedef int32_t (*anc_ff_fir_lms_set_anc_fir_cfg_handler_t)(struct_anc_fir_cfg *cfg, enum ANC_TYPE_T cmd, enum AUD_CHANNEL_MAP_T map);

typedef int32_t (*anc_ff_fir_lms_set_anc_fir_cfg_handler_v2_t)(const float *coeff, uint32_t num, uint32_t ch, enum AUD_CHANNEL_MAP_T map);

#if defined(VOICE_ASSIST_FIR_LMS_ENABLED)
typedef int32_t (*anc_ff_fir_lms_set_iir_handler_t)(enum ANC_TYPE_T anc_type, uint32_t index, int32_t *coeffs, int32_t len, enum AUD_CHANNEL_MAP_T map);
#else
typedef int32_t (*anc_ff_fir_lms_set_iir_handler_t)(enum ANC_TYPE_T anc_type, uint32_t index, int32_t *coeffs, int32_t len);
#endif

#if defined(VOICE_ASSIST_FF_IIR_LMS)
typedef void (*anc_ff_fir_lms_set_fir_freq_handler_t)(ANC_FF_FIR_LMS_FREQ freq, int line);
#else
typedef void (*anc_ff_fir_lms_set_fir_freq_handler_t)(int freq, int line);
#endif

typedef void (*anc_ff_fir_lms_convergence_handler_t)(void);

typedef int32_t (*anc_ff_fir_lms_return_denoise_handler_t)(denoise_res_t *denoise);

#ifdef __cplusplus
}
#endif

#endif