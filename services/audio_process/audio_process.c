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
/*******************************************************************************
** namer    : Audio Process
** description  : Manage auido process algorithms, include :hw iir eq, sw iir eq,
**                  hw fir eq, drc...
** version  : V1.0
** author   : Yunjie Huo
** modify   : 2018.12.4
** todo     : NULL
** MIPS     :   NO PROCESS: 34M(TWS, one ear, Mono, AAC, 48k)
**              DRC1: 36M(3 bands)
**              DRC2: 12M
*******************************************************************************/
/*
Audio Flow:
    DECODE --> SW IIR EQ --> DRC --> LIMTER --> VOLUME --> HW IIR EQ --> SPK

                                                       +-----------------------------+
                                                       |             DAC             |
                                                       |                             |
+--------+     +-----------+    +-----+    +--------+  | +--------+    +-----------+ |  +-----+
|        | PCM |           |    |     |    |        |  | |        |    |           | |  |     |
| DECODE +---->+ SW IIR EQ +--->+ DRC +--->+ LIMTER +--->+ VOLUME +--->+ HW IIR EQ +--->+ SPK |
|        |     |           |    |     |    |        |  | |        |    |           | |  |     |
+--------+     +-----------+    +-----+    +--------+  | +--------+    +-----------+ |  +-----+
                                                       +-----------------------------+

| ------------ | ------------------------- | -------- | ----------- |
| Algorithm    | description               | MIPS(M)  | RAM(kB)     |
| ------------ | ------------------------- | -------- | ----------- |
| DRC          | Dynamic Range Compression | 12M/band | 13          |
| Limiter/DRC2 | Limiter                   | 12M      | 5           |
| EQ           | Equalizer                 | 1M/band  | Almost zero |
*/

#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "string.h"
#include "audio_process.h"
#include "audio_process_eq.h"
#include "stdbool.h"
#include "hal_location.h"
#include "hw_codec_iir_process.h"
#include "hw_iir_process.h"
#include "tgt_hardware.h"
#include "drc.h"
#include "limiter.h"
#include "reverb.h"
#include "bass_enhancer.h"
#include "audio_cfg.h"
#include "hal_codec.h"
#include "hw_dac_drc.h"
#include "audioflinger.h"
#include "af_stream_sw_gain.h"
#include "arm_math.h"
#include "heap_api.h"
#include "aud_section.h"
#include "psap_process.h"
#include "audio_cfg.h"
#include "app_utils.h"
#ifdef AUDIO_WAVER_ENABLE
#include "audio_process_AWECore.h"
#endif

#include "app_voice_assist_adaptive_volume.h"
#include "adaptive_volume.h"
#include "stereo_process.h"
#include "app_bt_stream.h"
// #include "bts_tws_api.h"
#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
#include "bts_tws_api.h"
#endif
#include "dynamic_eq.h"
#ifdef XZX_CODE
#include "xzx_hook.h"
#endif

#ifdef AUDIO_PROCESS_STEREO_INPUT
#include "audio_process_ch_select.h"
#endif

#ifdef __AUDIO_DYNAMIC_BOOST__
#include "app_bt_stream.h"
#include "dynamic_boost.h"
#endif

#if defined(ANC_APP)
#include "app_anc.h"
#endif

//#define AUDIO_PROCESS_DUMP
#ifdef AUDIO_PROCESS_DUMP
#include "audio_dump.h"
#endif

#if defined(USB_EQ_TUNING)
#if !defined(__HW_DAC_IIR_EQ_PROCESS__) && !defined(__SW_IIR_EQ_PROCESS__)
#error "Either HW_DAC_IIR_EQ_PROCESS or SW_IIR_EQ_PROCESS should be defined when enabling USB_EQ_TUNING"
#endif
#endif

#ifdef AUDIO_DSP_ACCEL
#include "audio_process_mcpp.h"
#endif

#if defined(APP_DEBUG_TOOL_TOTA) || defined(AUDIO_EQ_TUNING)
#include "hal_cmd.h"

#ifdef __AUDIO_DRC__
#define AUDIO_DRC_UPDATE_CFG
#endif

#ifdef __AUDIO_LIMITER__
#define AUDIO_LIMITER_UPDATE_CFG
#endif

#ifdef __HW_DAC_DRC__
#define HW_DAC_DRC_UPDATE_CFG
#endif

#ifdef __AUDIO_REVERB__
#define AUDIO_REVERB_UPDATE_CFG
#endif

#ifdef __AUDIO_BASS_ENHANCER__
#define AUDIO_BASS_ENHANCER_UPDATE_CFG
#endif

#ifdef __AUDIO_DYNAMIC_EQ__
#define AUDIO_DYNAMIC_EQ_UPDATE_CFG
#endif

#ifdef __AUDIO_DYNAMIC_BOOST__
#define AUDIO_DYNAMIC_BOOST_UPDATE_CFG
#endif

#if defined (__VIRTUAL_SURROUND__) || defined (__VIRTUAL_SURROUND_STEREO__)
#define VIRTUAL_SURROUND_UPDATE_CFG
#endif

#endif

#ifdef __AUDIO_ADJ_EQ_REV__
#include "app_voice_assist_adj_eq_rev.h"
#include "adj_eq_rev.h"
#include "adj_eq_rev_operate.h"
#include "app_utils.h"
extern const AdjEQConfig audio_adj_eq_rev_cfg;
#endif

#ifdef __AUDIO_DRC__
extern const DrcConfig audio_drc_cfg;
#endif

#ifdef __AUDIO_LIMITER__
extern const LimiterConfig audio_limiter_cfg;
#endif

#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_STEREO__) || defined(__VIRTUAL_SURROUND_HWFIR__)
extern const VirtualSurroundConfig audio_virtual_surround_cfg;
#endif

#ifdef __HW_DAC_DRC__
extern const struct_psap_cfg * hw_dac_drc_para_list_46p8k[HW_DAC_DRC_PARA_LIST_NUM];
#endif

#ifdef __AUDIO_REVERB__
extern const ReverbConfig audio_reverb_cfg;
#endif

#ifdef __AUDIO_BASS_ENHANCER__
extern const BassEnhancerConfig audio_bass_enhancer_cfg;
#endif

#ifdef __AUDIO_ADAPTIVE_VOLUME__
extern const AdaptiveVolumeConfig audio_adaptive_volume_cfg;
#endif

#ifdef __AUDIO_DYNAMIC_BOOST__
extern const DynamicBoostConfig audio_dynamic_boost_cfg;
#endif

#ifdef __AUDIO_DYNAMIC_EQ__
extern const DynamicEqConfig audio_dynamic_eq_cfg;
#endif

#if defined(AUDIO_DRC_UPDATE_CFG) || defined(AUDIO_LIMITER_UPDATE_CFG) || defined(AUDIO_DYNAMIC_BOOST_UPDATE_CFG) || defined(HW_DAC_DRC_UPDATE_CFG) || defined(VIRTUAL_SURROUND_UPDATE_CFG) || defined(AUDIO_BASS_ENHANCER_UPDATE_CFG) || defined(AUDIO_DYNAMIC_EQ_UPDATE_CFG)
#define AUDIO_UPDATE_CFG
#endif

#ifdef __AUDIO_ADJ_EQ_REV__
#define AUDIO_ADJ_EQ_REV_NEEDED_SIZE (1024*10)
#else
#define AUDIO_ADJ_EQ_REV_NEEDED_SIZE (0)
#endif

#ifdef __AUDIO_REVERB__
#define AUDIO_REVERB_NEEDED_SIZE (1024*9)
#else
#define AUDIO_REVERB_NEEDED_SIZE (0)
#endif

#ifdef __AUDIO_BASS_ENHANCER__
#define AUDIO_BASS_ENHANCER_NEEDED_SIZE (1024*25)
#else
#define AUDIO_BASS_ENHANCER_NEEDED_SIZE (0)
#endif

#ifdef __AUDIO_DYNAMIC_BOOST__
#ifdef XZX_CODE
// The prebuilt dynamic_boost_create() allocates with audio_malloc() (the audio heap), not
// speech_malloc(): state 2388 bytes + 2 * frame_size * 4 (~10.6 KB for AAC, frame_size 1024).
// Reserve it in the audio heap; the speech heap would never be used.
#define AUDIO_DYNAMIC_BOOST_NEEDED_SIZE (1024*18)
#define SPEECH_DYNAMIC_BOOST_NEEDED_SIZE (0)
#else
#define SPEECH_DYNAMIC_BOOST_NEEDED_SIZE (1024*18)
#endif
#else
#define SPEECH_DYNAMIC_BOOST_NEEDED_SIZE (0)
#endif

#ifdef XZX_CODE
#ifndef AUDIO_DYNAMIC_BOOST_NEEDED_SIZE
#define AUDIO_DYNAMIC_BOOST_NEEDED_SIZE (0)
#endif
#endif

#ifdef __AUDIO_DYNAMIC_EQ__
#define AUDIO_DYNAMIC_EQ_NEEDED_SIZE (1024*12)
#else
#define AUDIO_DYNAMIC_EQ_NEEDED_SIZE (0)
#endif

#ifdef __AUDIO_ADAPTIVE_VOLUME__
#define AUDIO_NOISE_ADJ_VOLUME_NEEDED_SIZE (1024*5)
#else
#define AUDIO_NOISE_ADJ_VOLUME_NEEDED_SIZE (0)
#endif

#if defined(__VIRTUAL_SURROUND__)
#define AUDIO_STEREO_SORROUNDING_NEEDED_SIZE (1024*40)
#define AUDIO_STEREO_SORROUNDING_NEEDED_SIZE2 (1024*0)
#elif defined(__VIRTUAL_SURROUND_CP__)
#define AUDIO_STEREO_SORROUNDING_NEEDED_SIZE (1024*35)
#define AUDIO_STEREO_SORROUNDING_NEEDED_SIZE2 (1024*0)
#elif defined(__VIRTUAL_SURROUND_HWFIR__)
#define AUDIO_STEREO_SORROUNDING_NEEDED_SIZE (1024*60)
#define AUDIO_STEREO_SORROUNDING_NEEDED_SIZE2 (1024*0)
#elif defined(__VIRTUAL_SURROUND_STEREO__)
#define AUDIO_STEREO_SORROUNDING_NEEDED_SIZE (1024*90)
#define AUDIO_STEREO_SORROUNDING_NEEDED_SIZE2 (1024*0)
#else
#define AUDIO_STEREO_SORROUNDING_NEEDED_SIZE (0)
#define AUDIO_STEREO_SORROUNDING_NEEDED_SIZE2 (1024*0)
#endif

#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
StereoSurroundState * stereo_surround_st = NULL;
#endif

#ifdef AUDIO_PROCESS_STEREO_INPUT
#define AUDIO_ALGO_STEREO_IN_NEEDED_SIZE (1024*16)
#else
#define AUDIO_ALGO_STEREO_IN_NEEDED_SIZE (0)
#endif

#ifdef XZX_CODE
#define AUDIO_MEMORY_SIZE (AUDIO_REVERB_NEEDED_SIZE + AUDIO_BASS_ENHANCER_NEEDED_SIZE + AUDIO_NOISE_ADJ_VOLUME_NEEDED_SIZE + AUDIO_STEREO_SORROUNDING_NEEDED_SIZE + AUDIO_ADJ_EQ_REV_NEEDED_SIZE + AUDIO_DYNAMIC_EQ_NEEDED_SIZE + AUDIO_ALGO_STEREO_IN_NEEDED_SIZE + AUDIO_DYNAMIC_BOOST_NEEDED_SIZE)
#else
#define AUDIO_MEMORY_SIZE (AUDIO_REVERB_NEEDED_SIZE + AUDIO_BASS_ENHANCER_NEEDED_SIZE + AUDIO_NOISE_ADJ_VOLUME_NEEDED_SIZE + AUDIO_STEREO_SORROUNDING_NEEDED_SIZE + AUDIO_ADJ_EQ_REV_NEEDED_SIZE + AUDIO_DYNAMIC_EQ_NEEDED_SIZE + AUDIO_ALGO_STEREO_IN_NEEDED_SIZE)
#endif

#define SPEECH_MEMORY_SIZE (SPEECH_DYNAMIC_BOOST_NEEDED_SIZE)

static int g_audio_memory_size = 0;

#include "audio_memory.h"

#if SPEECH_MEMORY_SIZE > 0
#include "speech_memory.h"
#include "audio_memory.h"
#endif

#ifndef CODEC_OUTPUT_DEV
#define CODEC_OUTPUT_DEV                    CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV
#endif

typedef signed int          pcm_24bits_t;
typedef signed short int    pcm_16bits_t;

#if BLE_AUDIO_ENABLED
extern bool is_le_media_mode(void);
#endif

typedef struct{
    enum AUD_BITS_T         sample_bits;
    enum AUD_SAMPRATE_T     sample_rate;
    enum AUD_CHANNEL_NUM_T  sw_ch_num;
    enum AUD_CHANNEL_NUM_T  hw_ch_num;

    uint8_t *audio_heap;

#if SPEECH_MEMORY_SIZE > 0
    uint8_t *speech_heap;
#endif

#ifdef __AUDIO_DRC__
    DrcState *drc_st;
#endif

#ifdef __AUDIO_LIMITER__
    LimiterState *limiter_st;
#endif

#ifdef __AUDIO_REVERB__
    ReverbState *reverb_st;
#endif

#ifdef __AUDIO_BASS_ENHANCER__
    BassEnhancerState *bass_st;
#endif

#ifdef __AUDIO_DYNAMIC_BOOST__
    DynamicBoostState *dynamic_boost_st;
#endif

#ifdef __AUDIO_DYNAMIC_EQ__
    DynamicEqState *dynamic_eq_st;
#endif

#ifdef __AUDIO_ADAPTIVE_VOLUME__
    AdaptiveVolumeState *adaptive_volume;
#endif

#ifdef __AUDIO_ADJ_EQ_REV__
    AdjEqOperateState *adj_eq_rev_operate_st;
#endif

#ifdef AUDIO_UPDATE_CFG
    bool update_cfg;
#endif

#ifdef USB_EQ_TUNING
	bool eq_updated_cfg;
#endif

#ifdef AUDIO_DRC_UPDATE_CFG
    bool drc_update;
    DrcConfig drc_cfg;
#endif

#ifdef AUDIO_LIMITER_UPDATE_CFG
    bool limiter_update;
    LimiterConfig limiter_cfg;
#endif

#ifdef AUDIO_BASS_ENHANCER_UPDATE_CFG
    bool bass_enhancer_update;
    BassEnhancerConfig bass_enhancer_cfg;
#endif

#ifdef HW_DAC_DRC_UPDATE_CFG
    struct_psap_cfg hw_dac_drc_cfg;
#endif

#ifdef AUDIO_REVERB_UPDATE_CFG
    bool reverb_update;
    ReverbConfig reverb_cfg;
#endif

#ifdef VIRTUAL_SURROUND_UPDATE_CFG
    bool virtual_surround_update;
    VirtualSurroundConfig virtual_surround_cfg;
#endif

#ifdef AUDIO_DYNAMIC_BOOST_UPDATE_CFG
    bool dynamic_boost_update;
    DynamicBoostConfig dynamic_boost_cfg;
#endif

#ifdef AUDIO_DYNAMIC_EQ_UPDATE_CFG
    bool dynamic_eq_update;
    DynamicEqConfig dynamic_eq_cfg;
#endif

} AUDIO_PROCESS_T;

#ifdef AUDIO_PROCESS_IN_CP
CP_DATA_LOC
#endif
static AUDIO_PROCESS_T audio_process = {
    .sample_bits = AUD_BITS_24,
    .sample_rate = AUD_SAMPRATE_44100,
    .sw_ch_num = AUD_CHANNEL_NUM_2,
    .hw_ch_num = AUD_CHANNEL_NUM_2,

#ifdef AUDIO_UPDATE_CFG
    .update_cfg = false,
#endif

#ifdef AUDIO_DRC_UPDATE_CFG
    .drc_update = false,
    .drc_cfg = {
        .knee = 0,
        .filter_type = {-1, -1},
        .band_num = 1,
        .look_ahead_time = 0,
        .band_settings = {
            {0, 0, 1, 1, 1, 1},
            {0, 0, 1, 1, 1, 1},
        }
    },
#endif

#ifdef VIRTUAL_SURROUND_UPDATE_CFG
    .virtual_surround_update = false,
    .virtual_surround_cfg = {
        .switch_on = false,
        .pre_delay_1 = 115,
        .pre_delay_2 = 215,
        .pre_delay_3 = 215,
        .allpass_len1 = 400,
        .allpass_len2 = 353,
        .allpass_len3 = 215,
        .allpass_len4 = 400,
        .allpass_len5 = 130,
        .allpass_len6 = 400,

        // percent
        .reverb_input_ratio_1 = 100,
        .reverb_input_ratio_2 = 100,

        .k1 = 50,
        .k2 = 40,
        .k3 = 50,
        .k4 = 40,
        .k5 = 20,
        .k6 = 100,

        .center_channel_ratio = 30,
        .surround_channel_ratio = 100,
        .output_ratio = 120,

        .hrtf_input_ratio = 100,
        .hrtf_output_ratio = 100,
        .hrtf_select_index = 1,
    },
#endif

#ifdef AUDIO_LIMITER_UPDATE_CFG
    .limiter_update = false,
    .limiter_cfg = {
        .knee = 0,
        .look_ahead_time = 0,
        .threshold = 0,
        .makeup_gain = 0,
        .ratio = 1000,
        .attack_time = 1,
        .release_time = 1,
    },
#endif

#ifdef HW_DAC_DRC_UPDATE_CFG
    .hw_dac_drc_cfg = {
        .psap_cfg_l = {
            .psap_total_gain = 512,
            .psap_band_num = 2,
            .psap_band_gain={0x08000000, 0x08000000},
            .psap_iir_coef[0].iir0.coef_b={0x07f4eae6, 0xf00b1afc, 0x08000000, 0x00000000},
            .psap_iir_coef[0].iir0.coef_a={0x08000000, 0xf00b1afc, 0x07f4eae6, 0x00000000},
            .psap_iir_coef[0].iir1.coef_b={0xf80b151a, 0x17e9cc4a, 0xe80b1ea1, 0x08000000},
            .psap_iir_coef[0].iir1.coef_a={0x08000000, 0xe80b1ea1, 0x17e9cc4a, 0xf80b151a},
            .psap_cpd_cfg[0]={0x5740, 0x0000, 0x4e02, 0x0000, 0x3b85, 0x0000, 0x7cf7, 0x0309, 0x7ff0, 0x0010, 0x7333, 0x0ccd, 0},
            .psap_limiter_cfg={524287, 0x7cf7, 0x0309, 0x7ff0, 0x0010, 0},
            .psap_dehowling_cfg.dehowling_delay=0.0,
            .psap_dehowling_cfg.dehowling_l.total_gain=0,
            .psap_dehowling_cfg.dehowling_l.iir_bypass_flag=0,
            .psap_dehowling_cfg.dehowling_l.iir_counter=1,
            .psap_dehowling_cfg.dehowling_l.iir_coef[0].coef_b={0x08000000, 0xf08d9c03, 0x077b49d0},
            .psap_dehowling_cfg.dehowling_l.iir_coef[0].coef_a={0x08000000, 0xf08d9c03, 0x077b49d0},
            .psap_dehowling_cfg.dehowling_l.dac_gain_offset=0,
            .psap_dehowling_cfg.dehowling_l.adc_gain_offset=0,
            .psap_type = 3,
            .psap_dac_gain_offset=0,
            .psap_adc_gain_offset=-24,
        }
    },
#endif

#ifdef AUDIO_REVERB_UPDATE_CFG
    .reverb_update = false,
    .reverb_cfg = {
        .bypass = 1,
        .high_pass_f0 = 100,
        .gain = 0,
    },
#endif

#ifdef AUDIO_DYNAMIC_EQ_UPDATE_CFG
    .dynamic_eq_update = false,
    .dynamic_eq_cfg = {
        .switch_on = 1,
        .debug = 0,
        .offset = 3.9,
        .gain = 0,
        .eq_num = 6,
        .dyeq_param_cfg = {
            {
                .dyeq_eq_cfg = {IIR_TYPE_PEAK, 6.0,   100.0,   1.0},
                .dyeq_drc_cfg = {-50.0,   20.0,   200.0},
            },
            {
                .dyeq_eq_cfg = {IIR_TYPE_PEAK, 0.0,   500.0,   1.0},
                .dyeq_drc_cfg = {-50.0,   20.0,   200.0},
            },
            {
                .dyeq_eq_cfg = {IIR_TYPE_PEAK, 0.0,   2000.0,   1.0},
                .dyeq_drc_cfg = {-50.0,   20.0,   200.0},
            },
            {
                .dyeq_eq_cfg = {IIR_TYPE_PEAK, 0.0,   4000.0,   1.0},
                .dyeq_drc_cfg = {-50.0,   20.0,   200.0},
            },
            {
                .dyeq_eq_cfg = {IIR_TYPE_PEAK, 0.0,   6000.0,   1.0},
                .dyeq_drc_cfg = {-50.0,   20.0,   200.0},
            },
            {
                .dyeq_eq_cfg = {IIR_TYPE_PEAK, 0.0,   8000.0,   1.0},
                .dyeq_drc_cfg = {-50.0,   20.0,   200.0},
            },
        }
    },
#endif

#ifdef AUDIO_DYNAMIC_BOOST_UPDATE_CFG
    .dynamic_boost_update = false,
    .dynamic_boost_cfg = {
        .debug = 1,
        .xover_freq = {200},
        .order = 4,
        .CT = -35,
        .CS = 0.2,
        .WT = -35,
        .WS = 0.1,
        .ET = -65,
        .ES = 0,
        .attack_time        = 0.0001f,
        .release_time       = 0.0001f,
        .makeup_gain        = -3,
        .delay              = 128,
        .tav                = 1.0f,
        .eq_num = 2,
        .boost_eq = {
            {
                .gain = 10,
                .freq = 33,
                .Q = 0.5,
            },
            {
                .gain = -1,
                .freq = 240,
                .Q = 1.1,
            },
            {
                .gain = 10,
                .freq = 1000, // -1 for unused eq
                .Q = 0.7,
            },
            {
                .gain = 10,
                .freq = 2000, // -1 for unused eq
                .Q = 0.7,
            }
        },
    },
#endif

#ifdef AUDIO_BASS_ENHANCER_UPDATE_CFG
    .bass_enhancer_update = false,
    .bass_enhancer_cfg = {
        .switch_on = false,
        .low_cut_freq = 100,
        .high_cut_freq = 700,
        .gain0 = 0,
        .gain1 = 7.95,
    },
#endif

};

#if defined(AUDIO_OUTPUT_SW_GAIN) && defined(AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC)
static enum AUD_STREAM_ID_T audio_aud_stream_id = AUD_STREAM_ID_0;
void audio_process_set_aud_stream_id(enum AUD_STREAM_ID_T id)
{
    audio_aud_stream_id = id;
}
#endif

static bool g_audio_process_opened = false;

bool audio_process_is_opened(void)
{
    return g_audio_process_opened;
}

uint32_t audio_process_need_audio_buf_size(void)
{
    return AUDIO_MEMORY_SIZE;
}

#ifdef __AUDIO_BASS_ENHANCER__
extern int stereo_surround_freq_controller(uint32_t freq);
static int32_t curr_virtual_bass_status = 0xff;
static int32_t next_virtual_bass_status = 0xff;
void audio_virtual_bass_switch(bool onoff)
{
    TRACE(1,"[%s] audio_virtual_bass_switch %d", __func__, onoff);
    next_virtual_bass_status = onoff;
}

void audio_virtual_bass_set_freq(bool onoff)
{
    TRACE(0,"%s onoff = %d",__func__,onoff);
#if defined(XZX_CODE) && (defined(__AUDIO_DRC__) || defined(__AUDIO_LIMITER__))
    // This replaces the A2DP normal freq set by the player. 104M/52M is not enough
    // for the whole process chain, so keep the 208M that DRC/limiter need.
    stereo_surround_freq_controller(APP_SYSFREQ_208M);
    return;
#endif
     if(onoff == 1){
#if defined(__VIRTUAL_SURROUND__)
        if (audio_process.sample_rate > AUD_SAMPRATE_48000) {
            stereo_surround_freq_controller(APP_SYSFREQ_208M);
        } else {
            stereo_surround_freq_controller(APP_SYSFREQ_104M);
        }
#else
        stereo_surround_freq_controller(APP_SYSFREQ_104M);
#endif
    } else { // back to origin freq
        stereo_surround_freq_controller(APP_SYSFREQ_52M);
    }
}
#endif

#ifdef __AUDIO_ADJ_EQ_REV__
#include "app_voice_assist_adj_eq_rev.h"
extern void app_voice_assist_adj_eq_rev_set_status(int val);

static int32_t curr_adj_eq_rev_status = 0;
static int32_t next_adj_eq_rev_status = 0;
void audio_adj_eq_rev_switch(int val)
{
    // TRACE(1,"[%s] audio_adj_eq_rev_switch %d", __func__,val);
    next_adj_eq_rev_status = val;
}

void adj_eq_rev_operate_set_freq(int32_t onoff)   // call within the algo
{
    // TRACE(0, "%s onoff = %d" ,__func__, onoff);
    if(onoff == 1){ // on, increase sysfreq
        app_sysfreq_req(APP_SYSFREQ_USER_ADJ_EQ_REV, APP_SYSFREQ_104M);
    }else{ // fadeout end and off, decrease sysfreq
        app_sysfreq_req(APP_SYSFREQ_USER_ADJ_EQ_REV, APP_SYSFREQ_32K);
    }
}

#endif

#ifdef __AUDIO_DYNAMIC_BOOST__
static int32_t curr_dynamic_boost_status = 0xff;
static int32_t next_dynamic_boost_status = 0xff;

int audio_dynamic_boost_set_dynamic_level(int val)
{
    if(audio_process.dynamic_boost_st == NULL){
        return 0;
    }
    TRACE(1,"[%s] %d", __func__, val);

    dynamic_boost_set_dynamic_level(audio_process.dynamic_boost_st, val);
    return 0;
}

int audio_dynamic_boost_get_dynamic_level()
{
    if(audio_process.dynamic_boost_st == NULL){
        return 0;
    }
    int val = dynamic_boost_get_dynamic_level(audio_process.dynamic_boost_st);

    TRACE(1,"[%s] %d", __func__, val);

    return 0;
}

int audio_dynamic_boost_switch(int val)
{
    TRACE(1,"[%s] %d", __func__, val);
    next_dynamic_boost_status = val;

    return 0;
}

#ifdef __HW_DAC_IIR_EQ_PROCESS__
extern IIR_CFG_T * const POSSIBLY_UNUSED audio_eq_hw_dac_iir_cfg_list[EQ_HW_DAC_IIR_LIST_NUM];

int audio_dynamic_boost_set_new_eq_compensation(const IIR_CFG_T *customer_iir_cfg)
{
    dynamic_boost_set_new_eq_compensation(audio_process.dynamic_boost_st, customer_iir_cfg);
    return 0;
}
#endif
#endif

#ifdef AUDIO_PROCESS_IN_CP
static CP_BSS_LOC uint32_t cp_heap_buf[AUDIO_MEMORY_SIZE/4];
#endif

#ifdef __AUDIO_ADAPTIVE_VOLUME__
#include "app_voice_assist_adaptive_volume.h"


void audio_adaptive_volume_switch(int val)
{
    TRACE(1, "[%s] %d", __func__, val);
    ASSERT(audio_process.adaptive_volume != NULL, "[%s] audio_process.adaptive_volume is null", __func__);
    audio_process.adaptive_volume->next_adaptive_volume_status = val;
}

void audio_adaptive_volume_set_gain_db(float gain)
{
    TRACE(0, "[%s] %d (x10)", __func__, (int)(gain*10));
    ASSERT(audio_process.adaptive_volume != NULL, "[%s] audio_process.adaptive_volume is null", __func__);
    audio_process.adaptive_volume->adaptive_volume_gain = gain;
    audio_process.adaptive_volume->adaptive_volume_gain_update_flag = 1;
}

AdaptiveVolumeState* get_audio_adaptive_volume_st(void)
{
    return audio_process.adaptive_volume;
}

#endif

#ifdef __AUDIO_DYNAMIC_EQ__
static int32_t curr_dynamic_eq_status = 0xff;
static int32_t next_dynamic_eq_status = 0xff;

int audio_dynamic_eq_set_dynamic_level(float *val)
{
    if(audio_process.dynamic_eq_st == NULL){
        return 0;
    }

    TRACE(4,"[%s] %d, %d, %d", __func__, (int)val[0], (int)val[1], (int)val[2]);
    dynamic_eq_set_dynamic_level(audio_process.dynamic_eq_st, val);
    return 0;
}

int audio_dynamic_eq_switch(int val)
{
    TRACE(1,"[%s] %d", __func__, val);
    next_dynamic_eq_status = val;
    return 0;
}
#endif

// TODO: audio_process_tuning.c will be fully decoupled in future
// For now, include directly due to shared static context
#include "audio_process_tuning.c"

#ifdef AUDIO_PROCESS_DUMP
short dump_buf[1024] = {0};
#endif

#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
#include "a2dp_decoder.h"
static int nv_role = 0;
// static bool virtual_surround_open_flag = false;
static int32_t curr_surround_status = 0xff;
static int32_t next_surround_status = 0xff;
#endif

int SRAM_TEXT_LOC audio_process_run(uint8_t *buf, uint32_t len)
{
    int POSSIBLY_UNUSED pcm_len = 0;

    if(audio_process.sample_bits == AUD_BITS_16)
    {
        pcm_len = len / sizeof(pcm_16bits_t);
    }
    else if(audio_process.sample_bits == AUD_BITS_24)
    {
        pcm_len = len / sizeof(pcm_24bits_t);
    }
    else
    {
        ASSERT(0, "[%s] bits(%d) is invalid", __func__, audio_process.sample_bits);
    }

#ifdef XZX_CODE
    // Factory test: skip bass enhancer, dynamic boost, dynamic EQ and DRC; audio_process_eq_run() skips
    // the SW IIR and flattens the HW DAC IIR. Volume and limiter stay on.
    const bool eq_bypass = xzx_eq_bypass_is_on();
#endif

#ifdef AUDIO_PROCESS_STEREO_INPUT
    audio_process_ch_select_pre_dump(buf, pcm_len / 2, audio_process.sample_bits);
#endif

#if defined(AUDIO_OUTPUT_SW_GAIN) && defined(AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC)
    af_stream_sw_gain_playback_process(audio_aud_stream_id, AUD_STREAM_PLAYBACK, buf, len);
#endif

#ifdef __AUDIO_BASS_ENHANCER__
#ifdef AUDIO_BASS_ENHANCER_UPDATE_CFG
    if(audio_process.bass_enhancer_update)
    {
        TRACE(1,"[%s] bass_enhancer_update: %d", __func__,audio_process.bass_enhancer_update);
        bass_enhancer_set_cfg(audio_process.bass_st, &audio_process.bass_enhancer_cfg);
        audio_process.bass_enhancer_update =false;
    }
#endif

    if (next_virtual_bass_status != curr_virtual_bass_status) {
        if(audio_process.bass_st != NULL){
            bass_enhancer_switch(audio_process.bass_st, next_virtual_bass_status);
            curr_virtual_bass_status = next_virtual_bass_status;
        }else{
            TRACE(0,"%s warning, BASS_ENHANCER is not created",__func__);
        }
    }
#ifdef XZX_CODE
    if (!eq_bypass)
#endif
    bass_enhancer_process(audio_process.bass_st, buf, pcm_len);
#endif

#ifdef __AUDIO_REVERB__
    reverb_preprocess(audio_process.reverb_st, buf, len);
#endif


#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
#ifdef VIRTUAL_SURROUND_UPDATE_CFG
    if(audio_process.virtual_surround_update)
    {
        TRACE(1, "[%s] virtual_surround_update: %d", __func__, audio_process.virtual_surround_update);
        stereo_surround_set_config(stereo_surround_st, &audio_process.virtual_surround_cfg);
        audio_process.virtual_surround_update = false;
    }
#endif

    if (next_surround_status != curr_surround_status) {
        if(stereo_surround_st != NULL){
            if(next_surround_status == 1){
                stereo_surround_fir_onoff(stereo_surround_st,next_surround_status);
                a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_STEREO);
            }
            stereo_surround_onoff(stereo_surround_st, next_surround_status);
            curr_surround_status = next_surround_status;
        } else {
            TRACE(0,"%s warning, module is not created",__func__);
        }
    }
    stereo_surround_preprocess(stereo_surround_st,buf,pcm_len);
#elif defined(__VIRTUAL_SURROUND_CP__)
    stereo_surround_preprocess_ap(stereo_surround_st,buf,pcm_len);
#endif

    if (audio_process.sw_ch_num == audio_process.hw_ch_num) {
        // do nothing
    } else if (audio_process.sw_ch_num == AUD_CHANNEL_NUM_1 &&
               audio_process.hw_ch_num == AUD_CHANNEL_NUM_2) {
        if (audio_process.sample_bits == AUD_BITS_16) {
            int16_t *pcm_buf = (int16_t *)buf;
            for (uint32_t i = 0, j = 0; i < pcm_len; i += 2, j++) {
                pcm_buf[j] = pcm_buf[i];
            }
        } else {
            int32_t *pcm_buf = (int32_t *)buf;
            for (uint32_t i = 0, j = 0; i < pcm_len; i += 2, j++) {
                pcm_buf[j] = pcm_buf[i];
            }
        }

        pcm_len /= 2;
        len /= 2;
    } else {
        ASSERT(0, "[%s] sw_ch_num(%d) or hw_ch_num(%d) is invalid", __FUNCTION__, audio_process.sw_ch_num, audio_process.hw_ch_num);
    }

#ifdef AUDIO_DSP_ACCEL
    audio_process_mcpp_process(buf, buf, pcm_len);
#endif

#ifdef AUDIO_PROCESS_DUMP
    int *buf32 = (int *)buf;
    for(int i=0;i<1024;i++)
        dump_buf[i] = buf32[2 * i]>>8;
    audio_dump_clear_up();
    audio_dump_add_channel_data(0, dump_buf, 1024);

#endif

    //int32_t s_time,e_time;
    //s_time = hal_fast_sys_timer_get();

#ifdef __AUDIO_DYNAMIC_BOOST__
#ifdef AUDIO_DYNAMIC_BOOST_UPDATE_CFG
    if(audio_process.dynamic_boost_update)
    {
        TRACE(1,"[%s] dynamic_boost_update: %d", __func__, audio_process.dynamic_boost_update);
        dynamic_boost_set_config(audio_process.dynamic_boost_st, &audio_process.dynamic_boost_cfg);
        audio_process.dynamic_boost_update =false;
    }
#endif

    if (next_dynamic_boost_status != curr_dynamic_boost_status) {
        if(audio_process.dynamic_boost_st != NULL){
            dynamic_boost_switch(audio_process.dynamic_boost_st, next_dynamic_boost_status);
            curr_dynamic_boost_status = next_dynamic_boost_status;
        }else{
            TRACE(0,"%s warning, DYNAMIC_BOOST is not created",__func__);
        }
    }

    int vol_level = app_bt_stream_local_volume_get();
#ifdef XZX_CODE
    if (!eq_bypass)
#endif
    dynamic_boost_process(audio_process.dynamic_boost_st, buf, pcm_len, vol_level);

    if(dynamic_boost_get_eq_update_flag(audio_process.dynamic_boost_st) == 1) {
        IIR_CFG_T * dynamic_boost_iir_running_cfg = dynamic_boost_get_iir_eq_running_cfg(audio_process.dynamic_boost_st);
        bt_audio_set_dynamcic_boost_eq_cfg(dynamic_boost_iir_running_cfg);
        dynamic_boost_set_eq_update_flag(audio_process.dynamic_boost_st, 0);
    }
#endif

#ifdef __AUDIO_DYNAMIC_EQ__
#ifdef AUDIO_DYNAMIC_EQ_UPDATE_CFG
    if(audio_process.dynamic_eq_update)
    {
        TRACE(1,"[%s] dynamic_eq_update: %d", __func__, audio_process.dynamic_eq_update);
        dynamic_eq_set_config(audio_process.dynamic_eq_st, &audio_process.dynamic_eq_cfg);
        audio_process.dynamic_eq_update =false;
    }
#endif

    if (next_dynamic_eq_status != curr_dynamic_eq_status) {
        if(audio_process.dynamic_eq_st != NULL){
            dynamic_eq_switch(audio_process.dynamic_eq_st, next_dynamic_eq_status);
            curr_dynamic_eq_status = next_dynamic_eq_status;
        }else{
            TRACE(0,"%s warning, DYNAMIC EQ is not created",__func__);
        }
    }

#ifdef XZX_CODE
    if (!eq_bypass)
#endif
    dynamic_eq_process(audio_process.dynamic_eq_st, buf, pcm_len);
#endif

#ifdef __AUDIO_ADJ_EQ_REV__
    if (next_adj_eq_rev_status != curr_adj_eq_rev_status) {
        if(audio_process.adj_eq_rev_operate_st != NULL){
            if (next_adj_eq_rev_status){
                adj_eq_rev_operate_switch(audio_process.adj_eq_rev_operate_st, 1);
            }else{
                adj_eq_rev_operate_switch(audio_process.adj_eq_rev_operate_st, 0);
            }
            curr_adj_eq_rev_status = next_adj_eq_rev_status;
        }else{
            TRACE(0,"%s warning, audio_process.adj_eq_rev_st is not created",__func__);
        }
    }
    // TRACE(0,"audio process len = %d===============",len);// 4096
    adj_eq_rev_operate_process(audio_process.adj_eq_rev_operate_st, buf, pcm_len);

#endif

    audio_process_eq_run(buf, len);

#ifdef AUDIO_PROCESS_DUMP
    for(int i=0;i<1024;i++)
        dump_buf[i] = buf32[2 * i+0]>>8;
    audio_dump_add_channel_data(1, dump_buf, 1024);
#endif

#ifdef __AUDIO_DRC__
#ifdef AUDIO_DRC_UPDATE_CFG
	if(audio_process.drc_update)
	{
        drc_set_config(audio_process.drc_st, &audio_process.drc_cfg);
        audio_process.drc_update =false;
	}
#endif

#ifdef XZX_CODE
    if (!eq_bypass)
#endif
	drc_process(audio_process.drc_st, buf, pcm_len);
#endif

    //int32_t m_time = hal_fast_sys_timer_get();
    // int32_t m_time = hal_fast_sys_timer_get();

#ifdef __AUDIO_ADAPTIVE_VOLUME__
    if(audio_process.limiter_st == NULL){
        ASSERT(0, "%s warning, audio_process.limiter_st is not created",__func__);
    }
    if(audio_process.adaptive_volume == NULL){
        ASSERT(0, "%s warning, audio_process.adaptive_volume is not created",__func__);
    }

    if (audio_process.adaptive_volume->next_adaptive_volume_status != audio_process.adaptive_volume->curr_adaptive_volume_status) {
        adaptive_volume_switch(audio_process.adaptive_volume);
        if (audio_process.adaptive_volume->next_adaptive_volume_status){
            app_voice_assist_adaptive_volume_open();
        }else{
            app_voice_assist_adaptive_volume_close();
        }
        audio_process.adaptive_volume->curr_adaptive_volume_status = audio_process.adaptive_volume->next_adaptive_volume_status;
    }

    if(audio_process.adaptive_volume->adaptive_volume_gain_update_flag){
        TRACE(0,"[%s] audio adaptive volume gain*10 = %d", __func__, (int32_t)(audio_process.adaptive_volume->adaptive_volume_gain*10));
        limiter_set_pre_gain(audio_process.limiter_st, audio_process.adaptive_volume->adaptive_volume_gain);
        TRACE(0,"[%s] limiter_set_pre_gain %d done ", __func__,(int32_t)audio_process.adaptive_volume->adaptive_volume_gain);
        audio_process.adaptive_volume->adaptive_volume_gain_update_flag = 0;
    }
#endif

#ifdef __AUDIO_LIMITER__
#ifdef AUDIO_LIMITER_UPDATE_CFG
    if(audio_process.limiter_update)
    {
        limiter_set_config(audio_process.limiter_st, &audio_process.limiter_cfg);
        audio_process.limiter_update =false;
    }
#endif

    limiter_process(audio_process.limiter_st, buf, pcm_len);
#endif

#ifdef __AUDIO_REVERB__
#ifdef AUDIO_REVERB_UPDATE_CFG
    if(audio_process.reverb_update)
    {
        reverb_set_config(audio_process.reverb_st, &audio_process.reverb_cfg);
        audio_process.reverb_update = false;
    }
#endif

    reverb_process(audio_process.reverb_st, buf, len);
#endif

    if (audio_process.sw_ch_num == audio_process.hw_ch_num) {
        // do nothing
    } else if (audio_process.sw_ch_num == AUD_CHANNEL_NUM_1 &&
        audio_process.hw_ch_num == AUD_CHANNEL_NUM_2) {
        if (audio_process.sample_bits == AUD_BITS_16) {
            int16_t *pcm_buf = (int16_t *)buf;
            for (int32_t i = pcm_len - 1, j = 2 * pcm_len - 2; i >= 0; i--, j -= 2) {
                pcm_buf[j + 1] = pcm_buf[i];
                pcm_buf[j + 0] = pcm_buf[i];
            }
        } else {
            int32_t *pcm_buf = (int32_t *)buf;
            for (int32_t i = pcm_len - 1, j = 2 * pcm_len -  2; i >= 0; i--, j -= 2) {
                pcm_buf[j + 1] = pcm_buf[i];
                pcm_buf[j + 0] = pcm_buf[i];
            }
        }

        pcm_len *= 2;
        len *= 2;
    } else {
        ASSERT(0, "[%s] sw_ch_num(%d) or hw_ch_num(%d) is invalid", __FUNCTION__, audio_process.sw_ch_num, audio_process.hw_ch_num);
    }

#ifdef AUDIO_WAVER_ENABLE
    // DUMP32("%x ", buf, 10);
    awe_process(buf, len);
    // DUMP32("%x ", buf, 10);
#endif

#ifdef AUDIO_PROCESS_DUMP
        //for(int i=0;i<1024;i++)
        //    dump_buf[i] = buf32[2 * i+0]>>8;
        //audio_dump_add_channel_data(1, dump_buf, 1024);
        audio_dump_run();
#endif

#ifdef AUDIO_PROCESS_STEREO_INPUT
    if (audio_process.hw_ch_num == AUD_CHANNEL_NUM_2) {
        uint32_t frames = pcm_len / 2;
        audio_process_ch_select_run(buf, frames, audio_process.sample_bits);
        audio_process_ch_select_post_dump(buf, frames, audio_process.sample_bits);
    }
#endif

    //e_time = hal_fast_sys_timer_get();
    //TRACE(4,"[%s] Sample len = %d, drc1 %d us, limiter %d us",
    //    __func__, pcm_len, FAST_TICKS_TO_US(m_time - s_time), FAST_TICKS_TO_US(e_time - m_time));

    return 0;
}

#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
#include "app_tws_ibrt.h"
#include "app_utils.h"

int32_t audio_process_stereo_set_yaw(float yaw){
    if(stereo_surround_st == NULL){
        return 0;
    }
    stereo_surround_set_yaw_angle(stereo_surround_st, 57.3*yaw);
    // stereo_surround_set_yaw_angle(stereo_surround_st, yaw);
    return 0;
}

int32_t audio_process_stereo_set_pitch(float pitch){
    if(stereo_surround_st == NULL){
        return 0;
    }
    stereo_surround_set_pitch_angle(stereo_surround_st, 57.3*pitch);
    return 0;
}

extern void app_audio_set_a2dp_freq(uint32_t freq);
int32_t audio_process_stereo_surround_onoff(int32_t onoff){
    TRACE(0,"%s onoff = %d",__func__,onoff);
    next_surround_status = onoff;
    return 0;
}
#endif

#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
int32_t stereo_surround_set_freq(int onoff){
    TRACE(0,"%s onoff = %d",__func__,onoff);
    if(onoff == 1){
        if(stereo_surround_is_ldac()){ // 96k to 208M
            stereo_surround_freq_controller(APP_SYSFREQ_208M);
            // app_audio_set_a2dp_freq(APP_SYSFREQ_208M);
        } else { // 44.1/48 to 104M
#if defined(__VIRTUAL_SURROUWND_HWFIR__)
            stereo_surround_freq_controller(APP_SYSFREQ_52M);
#else
            stereo_surround_freq_controller(APP_SYSFREQ_104M);
#endif
            // app_audio_set_a2dp_freq(APP_SYSFREQ_104M);
        }

    } else { // back to origin freq
#if !defined(__VIRTUAL_SURROUND_STEREO__)
        if (bts_tws_if_get_nv_role() == BT_IBRT_SLAVE){
            a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_LCHNL);  // left
        } else{
            a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_RCHNL);  // right
        }
#endif
        if(stereo_surround_is_ldac()){ // 96k to 104M
            stereo_surround_freq_controller(APP_SYSFREQ_104M);
            // app_audio_set_a2dp_freq(APP_SYSFREQ_104M);
        } else { // 44.1/48 to 26M
            stereo_surround_freq_controller(APP_SYSFREQ_26M);
            // app_audio_set_a2dp_freq(APP_SYSFREQ_26M);
        }
    }
    return 0;
}
#elif defined(__VIRTUAL_SURROUND_CP__)
int32_t stereo_surround_set_freq(int onoff){
    TRACE(0,"%s onoff = %d",__func__,onoff);
    if(onoff == 1){
        if(stereo_surround_is_ldac() == 0){ // aac sbc 44.1
            stereo_surround_freq_controller(APP_SYSFREQ_52M);
        } else if(stereo_surround_is_ldac() == 1){ // ldac 48k
            stereo_surround_freq_controller(APP_SYSFREQ_104M);
        } else { // ldac 96k
            stereo_surround_freq_controller(APP_SYSFREQ_208M);
        }
    } else { // back to origin freq
        if (bts_tws_if_get_nv_role() == BT_IBRT_SLAVE){
            a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_LCHNL);  // left
        } else{
            a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_RCHNL);  // right
        }
        if(stereo_surround_is_ldac() == 0){ // aac sbc 44.1
            stereo_surround_freq_controller(APP_SYSFREQ_26M);
        } else if(stereo_surround_is_ldac() == 1){ // ldac 48k
            stereo_surround_freq_controller(APP_SYSFREQ_52M);
        } else { // ldac 96k
            stereo_surround_freq_controller(APP_SYSFREQ_104M);
        }
    }
    return 0;
}
#endif

void audio_process_reset_audio_buffer(void)
{
    TRACE(0,"[%s]", __func__);

    audio_process_reset_eq_buffer();

#if !defined(AUDIO_PROCESS_IN_CP)
    audio_process.audio_heap = NULL;
#endif

#if SPEECH_MEMORY_SIZE > 0
    audio_process.speech_heap = NULL;
#endif

#ifdef AUDIO_WAVER_ENABLE
    awe_reset_dynamic_buffer();
#endif
}

/*
 * frame_size stands for samples per channel
 */
int audio_process_open(enum AUD_SAMPRATE_T sample_rate, enum AUD_BITS_T sample_bits, enum AUD_CHANNEL_NUM_T sw_ch_num, enum AUD_CHANNEL_NUM_T hw_ch_num, int32_t frame_size, void *eq_buf, uint32_t len)
{
    TRACE(5,"[%s] sample_rate = %d, sample_bits = %d, sw_ch_num = %d, hw_ch_num = %d", __func__, sample_rate, sample_bits, sw_ch_num, hw_ch_num);

#if BLE_AUDIO_ENABLED
    if (!is_le_media_mode())
#endif
    {
        audio_process_reset_audio_buffer();
    }

#ifdef AUDIO_WAVER_ENABLE
    awe_open(sample_rate, sample_bits, sw_ch_num, frame_size);
#endif

#ifdef AUDIO_PROCESS_DUMP
    audio_dump_init(1024, sizeof(short), 2);
#endif
    audio_process.sample_rate = sample_rate;
    audio_process.sample_bits = sample_bits;
    audio_process.sw_ch_num = sw_ch_num;
    audio_process.hw_ch_num = hw_ch_num;

#if defined(AUDIO_OUTPUT_SW_GAIN) && defined(AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC)
    af_stream_sw_gain_set_position(audio_aud_stream_id, AUD_STREAM_PLAYBACK, AF_STREAM_SW_GAIN_POS_ALT);
#endif

    audio_process_eq_open(sample_rate, sample_bits, sw_ch_num, hw_ch_num, frame_size, eq_buf, len);

    g_audio_memory_size = 0;
    g_audio_memory_size += AUDIO_MEMORY_SIZE;

#ifdef __AUDIO_DRC__
    int drc_max_look_ahead_time = 10;
    int max_band_num = 3;
    int drc_ram_size = drc_get_buffer_size(sample_rate, sw_ch_num, max_band_num, drc_max_look_ahead_time);
    g_audio_memory_size += drc_ram_size;
#endif

#ifdef __AUDIO_LIMITER__
    int limiter_max_attack_time = 15;
    int limiter_ram_size = limiter_get_buffer_size(sample_rate, sw_ch_num, limiter_max_attack_time);
    g_audio_memory_size += limiter_ram_size;
#endif
    if (g_audio_memory_size > 0) {
        syspool_get_buff(&audio_process.audio_heap, g_audio_memory_size);
        audio_heap_init(audio_process.audio_heap, g_audio_memory_size);
    }

#if SPEECH_MEMORY_SIZE > 0
    if (audio_process.speech_heap == NULL) {
        syspool_get_buff(&audio_process.speech_heap, SPEECH_MEMORY_SIZE);
    }
    speech_heap_init(audio_process.speech_heap, SPEECH_MEMORY_SIZE);
#endif

#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
    if(curr_surround_status == 1 && next_surround_status == 1) {
        curr_surround_status = 0xff;
    }
#ifndef FREEMAN_ENABLED_STERO
    if (bts_tws_if_get_nv_role() == BT_IBRT_SLAVE){
        nv_role = 0;
    } else
#endif
    {
        nv_role = 1;
    }
    stereo_surround_st = stereo_surround_init(sample_rate,frame_size,sample_bits,nv_role,
#if defined(__VIRTUAL_SURROUND_CP__)
    1
#else
    0
#endif
,sw_ch_num,
#ifdef VIRTUAL_SURROUND_UPDATE_CFG
    &audio_process.virtual_surround_cfg
#else
    &audio_virtual_surround_cfg
#endif
    );
#ifdef VIRTUAL_SURROUND_UPDATE_CFG
    audio_process.virtual_surround_update = false;
#endif
#endif

#ifdef __AUDIO_DRC__
    audio_process.drc_st = drc_create(sample_rate, sample_bits, sw_ch_num, drc_max_look_ahead_time,
#ifdef AUDIO_DRC_UPDATE_CFG
        &audio_process.drc_cfg
#else
        &audio_drc_cfg
#endif
        );
#ifdef AUDIO_DRC_UPDATE_CFG
    audio_process.drc_update = false;
#endif
#endif

#ifdef __AUDIO_ADAPTIVE_VOLUME__
    audio_process.adaptive_volume = adaptive_volume_create(sample_rate, frame_size, sample_bits, sw_ch_num, &audio_adaptive_volume_cfg,audio_allocator());
#endif

#ifdef __AUDIO_BASS_ENHANCER__
    curr_virtual_bass_status = 0;
    audio_process.bass_st = bass_enhancer_init(sample_rate, frame_size, sample_bits, sw_ch_num, hw_ch_num,
#ifdef AUDIO_BASS_ENHANCER_UPDATE_CFG
        &audio_process.bass_enhancer_cfg
#else
        &audio_bass_enhancer_cfg
#endif
    );
#ifdef AUDIO_BASS_ENHANCER_UPDATE_CFG
    audio_process.bass_enhancer_update = false;
#endif
#endif

#ifdef __AUDIO_LIMITER__
    audio_process.limiter_st = limiter_create(sample_rate, sample_bits, sw_ch_num, limiter_max_attack_time,
#ifdef AUDIO_LIMITER_UPDATE_CFG
        &audio_process.limiter_cfg
#else
        &audio_limiter_cfg
#endif
        );
#ifdef AUDIO_LIMITER_UPDATE_CFG
    audio_process.limiter_update = false;
#endif
#endif

#ifdef __AUDIO_REVERB__
    audio_process.reverb_st = reverb_create(sample_rate, frame_size, sample_bits, hw_ch_num,
#ifdef AUDIO_REVERB_UPDATE_CFG
        &audio_process.reverb_cfg
#else
        &audio_reverb_cfg
#endif
        );
#ifdef AUDIO_REVERB_UPDATE_CFG
    audio_process.reverb_update = false;
#endif
#endif

#ifdef __AUDIO_ADJ_EQ_REV__
    app_voice_assist_adj_eq_rev_open();
    audio_process.adj_eq_rev_operate_st = adj_eq_rev_operate_create(sample_rate, frame_size, sample_bits, sw_ch_num, &audio_adj_eq_rev_cfg, audio_allocator());
    // TRACE(0,"sw_ch_num=%d,anc_assist_frame=%d, anc_assist_sample_rate=%d",sw_ch_num,anc_assist_frame, anc_assist_sample_rate);
    curr_adj_eq_rev_status = 0;
#endif


#ifdef __AUDIO_DYNAMIC_EQ__
    curr_dynamic_eq_status = 0;
    audio_process.dynamic_eq_st = dynamic_eq_create(sample_rate, frame_size, sample_bits, sw_ch_num,
#ifdef AUDIO_DYNAMIC_EQ_UPDATE_CFG
    	&audio_process.dynamic_eq_cfg
#else
        &audio_dynamic_eq_cfg
#endif
    );
#ifdef XZX_CODE
#ifdef AUDIO_DYNAMIC_EQ_UPDATE_CFG
    // EQ tuning: keep the tuned on/off ("dyeq" switch_on) across A2DP stop/start, like the cfg
    audio_dynamic_eq_switch(audio_process.dynamic_eq_cfg.switch_on);
#else
    audio_dynamic_eq_switch(audio_dynamic_eq_cfg.switch_on);
#endif
#else
    audio_dynamic_eq_switch(audio_dynamic_eq_cfg.switch_on);
#endif
#ifdef AUDIO_DYNAMIC_EQ_UPDATE_CFG
    audio_process.dynamic_eq_update = false;
#endif
#endif

#ifdef __AUDIO_DYNAMIC_BOOST__
    if(curr_dynamic_boost_status == 1 && next_dynamic_boost_status == 1) {
        curr_dynamic_boost_status = 0xff;
    }

#ifdef XZX_CODE
    // The prebuilt lib takes 6 args (adds hw_ch_num, the channel count of the buffer that
    // dynamic_boost_process() gets, and asserts frame_size == pcm_len / hw_ch_num).
    // audio_process_run() calls it after folding hw_ch_num to sw_ch_num, so pass sw_ch_num.
    audio_process.dynamic_boost_st = dynamic_boost_create(sample_rate, frame_size, sample_bits, sw_ch_num, sw_ch_num,
#else
    audio_process.dynamic_boost_st = dynamic_boost_create(sample_rate, frame_size, sample_bits, sw_ch_num,
#endif
#ifdef AUDIO_DYNAMIC_BOOST_UPDATE_CFG
        &audio_process.dynamic_boost_cfg
#else
        &audio_dynamic_boost_cfg
#endif
    );
#ifdef AUDIO_DYNAMIC_BOOST_UPDATE_CFG
    audio_process.dynamic_boost_update = false;
#endif

    dynamic_boost_set_customer_volume_table_type(audio_process.dynamic_boost_st, TGT_VOLUME_LEVEL_MAX);

#ifdef __HW_DAC_IIR_EQ_PROCESS__
    // use hw_dac_iir_eq need to set new eq_compensation for dynamic_boost algo
    IIR_CFG_T *customer_iir_cfg = audio_eq_hw_dac_iir_cfg_list[audio_process_eq_get_index(AUDIO_EQ_TYPE_HW_DAC_IIR)];
#ifdef XZX_CODE
    // EQ tuning: the running HW DAC IIR cfg is the tuned one, not the built-in one
    if (audio_eq_get_hw_dac_iir_cfg() != NULL) {
        customer_iir_cfg = audio_eq_get_hw_dac_iir_cfg();
    }
#endif
    dynamic_boost_set_new_eq_compensation(audio_process.dynamic_boost_st, customer_iir_cfg);
#endif

#endif

#ifdef __HW_DAC_DRC__
    hw_dac_drc_open(CODEC_OUTPUT_DEV);
#ifdef HW_DAC_DRC_UPDATE_CFG
    if(psap_opened()) {
        psap_set_cfg_coef(&audio_process.hw_dac_drc_cfg);
    }
#else
    hw_dac_drc_set_cfg(sample_rate,0);
#endif
    hw_dac_drc_enable(CODEC_OUTPUT_DEV);
#endif

#if defined(PC_CMD_UART_ID) && defined(USB_AUDIO_APP)
    hal_cmd_open();
#endif

#ifdef AUDIO_DSP_ACCEL
    audio_process_mcpp_enable(true);
    audio_process_mcpp_open(sample_rate, sample_bits, frame_size, sw_ch_num);
#endif

#if defined(__AUDIO_ADJ_EQ__)
    int anc_assist_frame, anc_assist_sample_rate;
    get_anc_assist_cfg(&anc_assist_frame, &anc_assist_sample_rate);
    adj_eq_init(anc_assist_frame/4, frame_size, anc_assist_sample_rate/4, sample_rate);
#endif

    audio_process_eq_update();

#ifdef AUDIO_PROCESS_STEREO_INPUT
    audio_process_ch_select_open((uint32_t)sample_rate, sample_bits);
#endif

    g_audio_process_opened = true;

    return 0;
}

int audio_process_close(void)
{
    g_audio_process_opened = false;

#ifdef AUDIO_PROCESS_STEREO_INPUT
    audio_process_ch_select_close();
#endif

#ifdef AUDIO_WAVER_ENABLE
    awe_close();
#endif

    audio_process_eq_close();

#ifdef __AUDIO_DRC__
#ifdef AUDIO_DRC_UPDATE_CFG
    audio_process.drc_update = false;
#endif
    drc_destroy(audio_process.drc_st);
    audio_process.drc_st = NULL;
#endif

#ifdef __AUDIO_LIMITER__
#ifdef AUDIO_LIMITER_UPDATE_CFG
    audio_process.limiter_update = false;
#endif
    limiter_destroy(audio_process.limiter_st);
    audio_process.limiter_st = NULL;
#endif

#ifdef __AUDIO_ADAPTIVE_VOLUME__
    adaptive_volume_destroy(audio_process.adaptive_volume);
    app_voice_assist_adaptive_volume_close();
#endif

#ifdef __AUDIO_REVERB__
#ifdef AUDIO_REVERB_UPDATE_CFG
    audio_process.reverb_update = false;
#endif
    reverb_destroy(audio_process.reverb_st);
    audio_process.reverb_st = NULL;
#endif

#ifdef __AUDIO_BASS_ENHANCER__
#ifdef AUDIO_BASS_ENHANCER_UPDATE_CFG
    audio_process.bass_enhancer_update = false;
#endif
    bass_enhancer_destroy(audio_process.bass_st);
    audio_process.bass_st = NULL;
#endif

#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
#ifdef VIRTUAL_SURROUND_UPDATE_CFG
    audio_process.virtual_surround_update = false;
#endif
    stereo_surround_fir_onoff(stereo_surround_st,0);
    stereo_surround_destroy(stereo_surround_st);
    stereo_surround_st = NULL;
#endif

#ifdef __AUDIO_ADJ_EQ_REV__
    app_voice_assist_adj_eq_rev_set_status(0);
    adj_eq_rev_operate_destroy(audio_process.adj_eq_rev_operate_st);
    audio_process.adj_eq_rev_operate_st = NULL;
    app_voice_assist_adj_eq_rev_close();
#endif


#ifdef __AUDIO_DYNAMIC_EQ__
#ifdef AUDIO_DYNAMIC_EQ_UPDATE_CFG
    audio_process.dynamic_eq_update = false;
#endif
    dynamic_eq_destroy(audio_process.dynamic_eq_st);
    audio_process.dynamic_eq_st = NULL;
#endif

#ifdef __AUDIO_DYNAMIC_BOOST__
#ifdef AUDIO_DYNAMIC_BOOST_UPDATE_CFG
    audio_process.dynamic_boost_update = false;
#endif
    dynamic_boost_destroy(audio_process.dynamic_boost_st);
    audio_process.dynamic_boost_st = NULL;
#endif

#ifdef AUDIO_DSP_ACCEL
    audio_process_mcpp_close();
#endif

    if (g_audio_memory_size > 0) {
        size_t total = 0, used = 0, max_used = 0;
        audio_memory_info(&total, &used, &max_used);
        TRACE(3,"AUDIO MALLOC MEM: total - %d, used - %d, max_used - %d.", total, used, max_used);
        ASSERT(used == 0, "[%s] used != 0", __func__);
        g_audio_memory_size = 0;
    }

#if SPEECH_MEMORY_SIZE > 0
    size_t total_speech = 0, used_speech = 0, max_used_speech = 0;
    audio_memory_info(&total_speech, &used_speech, &max_used_speech);
    TRACE(3,"SPEECH MALLOC MEM: total - %d, used - %d, max_used - %d.", total_speech, used_speech, max_used_speech);
    ASSERT(used_speech == 0, "[%s] used != 0", __func__);
#endif


#ifdef __HW_DAC_DRC__
    hw_dac_drc_disable(CODEC_OUTPUT_DEV);
    hw_dac_drc_close();
#endif

#if defined(PC_CMD_UART_ID) && defined(USB_AUDIO_APP)
    hal_cmd_close();
#endif

    return 0;
}

int audio_process_init(void)
{
    g_audio_process_opened = false;

#ifdef AUDIO_WAVER_ENABLE
    awe_core_init();
#endif

#if defined(AUDIO_SECTION_ENABLE)
    audio_cfg_section_init();
#endif

#if defined(AUDIO_EQ_TUNING)
#if defined(USB_EQ_TUNING) || defined(__PC_CMD_UART__)
    hal_cmd_init();
#endif

#if defined(USB_EQ_TUNING)
#if defined(AUDIO_EQ_SW_IIR_UPDATE_CFG) || defined(AUDIO_EQ_HW_DAC_IIR_UPDATE_CFG)
    hal_cmd_register("iir_eq", audio_eq_usb_iir_callback);
#endif

#else   // #if defined(USB_EQ_TUNING)
#ifdef AUDIO_EQ_SW_IIR_UPDATE_CFG
    hal_cmd_register("sw_iir_eq", audio_eq_sw_iir_callback);
#endif

#ifdef AUDIO_EQ_HW_DAC_IIR_UPDATE_CFG
    hal_cmd_register("dac_iir_eq", audio_eq_hw_dac_iir_callback);
#endif

#ifdef __IIR_EQ_PROCESS_LR_2CH__
    hal_cmd_register("iir_channel", audio_eq_iir_channel_select_callback);
#endif

#ifdef AUDIO_EQ_HW_IIR_UPDATE_CFG
    hal_cmd_register("hw_iir_eq", audio_eq_hw_iir_callback);
#endif

#ifdef AUDIO_EQ_HW_FIR_UPDATE_CFG
    hal_cmd_register("fir_eq", audio_eq_hw_fir_callback);
#endif

#ifdef AUDIO_DRC_UPDATE_CFG
    hal_cmd_register("drc", audio_drc_callback);
#endif

#ifdef AUDIO_DYNAMIC_BOOST_UPDATE_CFG
    hal_cmd_register("wdrc", audio_dynamic_boost_callback);
#endif

#ifdef AUDIO_DYNAMIC_EQ_UPDATE_CFG
    hal_cmd_register("dyeq", audio_dynamic_eq_callback);
#endif

#ifdef AUDIO_LIMITER_UPDATE_CFG
    hal_cmd_register("limiter", audio_limiter_callback);
#endif

#ifdef HW_DAC_DRC_UPDATE_CFG
    hal_cmd_register("hw_drc", audio_hw_drc_callback);
#endif

#ifdef VIRTUAL_SURROUND_UPDATE_CFG
    hal_cmd_register("virtual_3D", audio_virtual_surround_callback);
#endif

#ifdef AUDIO_REVERB_UPDATE_CFG
    hal_cmd_register("reverb", audio_reverb_callback);
#endif

#ifdef AUDIO_BASS_ENHANCER_UPDATE_CFG
    hal_cmd_register("virtualbass", audio_bass_enhancer_callback);
#endif


#ifdef AUDIO_SECTION_ENABLE
    // hal_cmd_register("burn", audio_cfg_burn_callback);
    hal_cmd_register("bn_sw_eq", audio_cfg_burn_sw_eq_callback);
    hal_cmd_register("bn_hw_dac_eq", audio_cfg_burn_hw_dac_eq_callback);
    hal_cmd_register("bn_drc", audio_cfg_burn_drc_callback);
    hal_cmd_register("bn_hw_drc", audio_cfg_burn_hw_drc_callback);
    hal_cmd_register("bn_limiter", audio_cfg_burn_limiter_callback);
    hal_cmd_register("bn_dac_lmt", audio_cfg_burn_hw_dac_iir_limiter_callback);
    hal_cmd_register("bn_dy_eq", audio_cfg_burn_dynamic_eq_callback);
#endif
#endif  // #if defined(USB_EQ_TUNING)

    hal_cmd_register("anc_switch", audio_anc_switch_callback);

    hal_cmd_register("cmd", audio_cmd_callback);
    hal_cmd_register("get_info", audio_get_info_callback);
    hal_cmd_register("ping", audio_ping_callback);
#endif  // #if defined(AUDIO_EQ_TUNING)

#ifdef AUDIO_HEARING_COMPSATN
#if SWIIR_MOD==HEARING_MOD_VAL
#if defined(__SW_IIR_EQ_PROCESS__)
    memcpy(&audio_process.hear_iir_cfg, audio_eq_sw_iir_cfg_list[0], sizeof(IIR_CFG_T));
    memcpy(&audio_process.hear_iir_cfg_update, audio_eq_sw_iir_cfg_list[0], sizeof(IIR_CFG_T));
#endif
#elif HWFIR_MOD==HEARING_MOD_VAL
#if defined(__HW_FIR_EQ_PROCESS__)
    memcpy(&audio_process.hear_hw_fir_cfg, audio_eq_hw_fir_cfg_list[0], sizeof(FIR_CFG_T));
#endif
#elif HWIIR_MOD==HEARING_MOD_VAL
#if defined(__HW_DAC_IIR_EQ_PROCESS__)
    memcpy(&audio_process.hear_iir_cfg, audio_eq_hw_dac_iir_cfg_list[0], sizeof(IIR_CFG_T));
    memcpy(&audio_process.hear_iir_cfg_update, audio_eq_hw_dac_iir_cfg_list[0], sizeof(IIR_CFG_T));
#if defined(__IIR_EQ_PROCESS_LR_2CH__)
    memcpy(&audio_process.hear_iir_cfg_2, audio_eq_hw_dac_iir_cfg_list2[0], sizeof(IIR_CFG_T));
    memcpy(&audio_process.hear_iir_cfg_update_2, audio_eq_hw_dac_iir_cfg_list2[0], sizeof(IIR_CFG_T));
#endif
#endif
#endif
#endif

    // load default cfg
#ifdef AUDIO_EQ_SW_IIR_UPDATE_CFG
    memcpy(&audio_process.sw_iir_cfg, audio_eq_sw_iir_cfg_list[0], sizeof(IIR_CFG_T));
#if defined(AUDIO_SECTION_ENABLE)
    const IIR_CFG_T *sw_iir_cfg_from_audio_section = (const IIR_CFG_T *)load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_SW_IIR_EQ, 0);
    if (sw_iir_cfg_from_audio_section)
    {
        memcpy(&audio_process.sw_iir_cfg, sw_iir_cfg_from_audio_section, sizeof(IIR_CFG_T));
    }
#endif
#endif

#ifdef AUDIO_EQ_HW_DAC_IIR_UPDATE_CFG
    memcpy(&audio_process.hw_dac_iir_cfg, audio_eq_hw_dac_iir_cfg_list[0], sizeof(IIR_CFG_T));
#if defined(__IIR_EQ_PROCESS_LR_2CH__)
    memcpy(&audio_process.hw_dac_iir_cfg2, audio_eq_hw_dac_iir_cfg_list2[0], sizeof(IIR_CFG_T));
#endif
#if defined(AUDIO_SECTION_ENABLE)
    const IIR_CFG_T *hw_dac_iir_cfg_from_audio_section = (const IIR_CFG_T *)load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_HW_DAC_IIR_EQ, 0);
    if (hw_dac_iir_cfg_from_audio_section)
    {
        memcpy(&audio_process.hw_dac_iir_cfg, hw_dac_iir_cfg_from_audio_section, sizeof(IIR_CFG_T));
#if defined(__IIR_EQ_PROCESS_LR_2CH__)
        memcpy(&audio_process.hw_dac_iir_cfg2, hw_dac_iir_cfg_from_audio_section, sizeof(IIR_CFG_T));
#endif
    }
#endif
#endif

#ifdef AUDIO_EQ_HW_IIR_UPDATE_CFG
    memcpy(&audio_process.hw_iir_cfg, audio_eq_hw_iir_cfg_list[0], sizeof(IIR_CFG_T));
#if defined(AUDIO_SECTION_ENABLE)
    const IIR_CFG_T *hw_iir_cfg_from_audio_section = (const IIR_CFG_T *)load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_SW_IIR_EQ, 0);
    if (hw_iir_cfg_from_audio_section)
    {
        memcpy(&audio_process.hw_iir_cfg, hw_iir_cfg_from_audio_section, sizeof(IIR_CFG_T));
    }
#endif
#endif

#ifdef AUDIO_EQ_HW_FIR_UPDATE_CFG
    memcpy(&audio_process.hw_fir_cfg, audio_eq_hw_fir_cfg_list[0], sizeof(FIR_CFG_T));
#endif

#ifdef AUDIO_DRC_UPDATE_CFG
    memcpy(&audio_process.drc_cfg, &audio_drc_cfg, sizeof(DrcConfig));
#if defined(AUDIO_SECTION_ENABLE)
    const DrcConfig *drc_cfg_from_audio_section = (const DrcConfig *)load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_DRC, 0);
    if (drc_cfg_from_audio_section)
    {
        memcpy(&audio_process.drc_cfg, drc_cfg_from_audio_section, sizeof(DrcConfig));
    }
#endif
#endif

#ifdef AUDIO_DYNAMIC_BOOST_UPDATE_CFG
    memcpy(&audio_process.dynamic_boost_cfg, &audio_dynamic_boost_cfg, sizeof(DynamicBoostConfig));
#endif

#ifdef AUDIO_DYNAMIC_EQ_UPDATE_CFG
    memcpy(&audio_process.dynamic_eq_cfg, &audio_dynamic_eq_cfg, sizeof(DynamicEqConfig));
#if defined(AUDIO_SECTION_ENABLE)
    const DynamicEqConfig *dyeq_cfg_from_audio_section = (const DynamicEqConfig *)load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_DYNAMIC_EQ, 0);
    if (dyeq_cfg_from_audio_section)
    {
        memcpy(&audio_process.dynamic_eq_cfg, dyeq_cfg_from_audio_section, sizeof(DynamicEqConfig));
    }
#endif
#endif

#ifdef AUDIO_LIMITER_UPDATE_CFG
    memcpy(&audio_process.limiter_cfg, &audio_limiter_cfg, sizeof(LimiterConfig));
#if defined(AUDIO_SECTION_ENABLE)
    const LimiterConfig *limiter_cfg_from_audio_section = (const LimiterConfig *)load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_LIMITER, 0);
    if (limiter_cfg_from_audio_section)
    {
        memcpy(&audio_process.limiter_cfg, limiter_cfg_from_audio_section, sizeof(LimiterConfig));
    }
#endif
#endif

#ifdef HW_DAC_DRC_UPDATE_CFG
    memcpy(&audio_process.hw_dac_drc_cfg, hw_dac_drc_para_list_46p8k[0], sizeof(struct_psap_cfg));
#if defined(AUDIO_SECTION_ENABLE)
    const struct_psap_cfg *hw_dac_drc_cfg_from_audio_section = (const struct_psap_cfg *)load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_HW_DRC, 0);
    if (hw_dac_drc_cfg_from_audio_section)
    {
        memcpy(&audio_process.hw_dac_drc_cfg, hw_dac_drc_cfg_from_audio_section, sizeof(struct_psap_cfg));
    }
#endif
#endif

#ifdef AUDIO_REVERB_UPDATE_CFG
    memcpy(&audio_process.reverb_cfg, &audio_reverb_cfg, sizeof(ReverbConfig));
#endif

#ifdef AUDIO_BASS_ENHANCER_UPDATE_CFG
    memcpy(&audio_process.bass_enhancer_cfg, &audio_bass_enhancer_cfg, sizeof(BassEnhancerConfig));
#endif

#ifdef VIRTUAL_SURROUND_UPDATE_CFG
    memcpy(&audio_process.virtual_surround_cfg, &audio_virtual_surround_cfg, sizeof(VirtualSurroundConfig));
#endif

    audio_process_eq_init();

    return 0;
}
