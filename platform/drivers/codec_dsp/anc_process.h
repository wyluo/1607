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
#ifndef __ANC_PROCESS_H__
#define __ANC_PROCESS_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "aud_section.h"
#include "hal_aud.h"

typedef enum {
    ANC_NO_ERR=0,
    ANC_TYPE_ERR,
    ANC_GAIN_ERR,
    ANC_OTHER_ERR,
    ANC_ERR_TOTAL,
}ANC_ERROR;

typedef enum {
    ANC_GAIN_NO_DELAY=0,
    ANC_GAIN_DELAY,
    ANC_GAIN_TOTAL,
}ANC_GAIN_TIME;

typedef enum {
    ANC_SWITCHING_DELAY_50ms=50,
    ANC_SWITCHING_DELAY_100ms=100,
    ANC_SWITCHING_DELAY_200ms=200,
    ANC_SWITCHING_DELAY_450ms=450,
    ANC_SWITCHING_DELAY_650ms=650,
    ANC_SWITCHING_DELAY_850ms=850,
    ANC_SWITCHING_DELAY_1300ms=1300,
    ANC_SWITCHING_DELAY_1600ms=1600,
    ANC_SWITCHING_DELAY_1900ms=1900,
    ANC_SWITCHING_DELAY_2200ms=2200,
    ANC_SWITCHING_DELAY_2600ms=2600,
    ANC_SWITCHING_DELAY_TOTAL,
}ANC_SWITCHING_DELAY;

typedef enum {
    ANC_FF_RATE_384K = 0,
    ANC_FF_RATE_768K = 1,
    ANC_FF_RATE_192K = 2,
    ANC_FF_RATE_TOTAL,
} ANC_FF_RATE_SEL_T;

typedef enum {
    ANC_FB_RATE_384K = 0,
    ANC_FB_RATE_768K = 1,
    ANC_FB_RATE_TOTAL,
} ANC_FB_RATE_SEL_T;

typedef enum {
    ANC_HOWLING_WINDOW_32=32,
    ANC_HOWLING_WINDOW_64=64,
    ANC_HOWLING_WINDOW_128=128,
    ANC_HOWLING_WINDOW_256=256,
    ANC_HOWLING_WINDOW_512=512,
    ANC_HOWLING_WINDOW_TOTAL,
}ANC_HOWLING_WINDOW;

typedef enum {
    ANC_HOWLING_THRESHOLD_m12dB=2949972,
    ANC_HOWLING_THRESHOLD_m10dB=3713795,
    ANC_HOWLING_THRESHOLD_m8dB=4675391,
    ANC_HOWLING_THRESHOLD_m6dB=5872025,
    ANC_HOWLING_THRESHOLD_m4dB=7409995,
    ANC_HOWLING_THRESHOLD_m2dB=9328631,
    ANC_HOWLING_THRESHOLD_0dB=11744051,
    ANC_HOWLING_THRESHOLD_2dB=14784884,
    ANC_HOWLING_THRESHOLD_4dB=18613066,
    ANC_HOWLING_THRESHOLD_6dB=23488102,
    ANC_HOWLING_THRESHOLD_8dB=29499722,
    ANC_HOWLING_THRESHOLD_10dB=37137950,
    ANC_HOWLING_THRESHOLD_12dB=46753909,
    ANC_HOWLING_THRESHOLD_TOTAL,
}ANC_HOWLING_THRESHOLD;


typedef enum {
    ANC_ADC_ONLY_ADC=0,
    ANC_ADC_ONLY_MC,
    ANC_ADC_ADC_ADD_MC,
    ANC_ADC_TOTAL,
}ANC_ADC_DATA;

typedef enum {
    ANC_LIMITER_ONLY_ANC=0,
    ANC_LIMITER_ANC_AND_MUSIC,

    ANC_LIMITER_MODE_TOTAL,
}ANC_LIMITER_MODE;

typedef struct {
    int32_t threshold_db;
    float att_time_ms;
    float rls_time_ms;
} anc_mixed_limiter_cfg_t;

typedef enum {
    FB_MC_OUT=0,              // FB-MC, before IIR
    FB_CALIB_GAIN_OUT,
    FF_TT_CALIB_GAIN_OUT,     // After ff calib gain + tt calib gain
    TT_CALIB_GAIN_OUT,
    FF_CALIB_GAIN_OUT,
    FF1_CALIB_GAIN_OUT,
    FF2_CALIB_GAIN_OUT,
    FF3_CALIB_GAIN_OUT,
    FB1_CALIB_GAIN_OUT,
    FB1_MC1_OUT,
    FB_SWAP_OUT,              //If current the FB is using ch L, then the data is ch R; If is ch R, the data is ch L
    FF_IIR_OUT,
    FB_IIR_OUT,

    ANC_HOWLING_DATA_SEL_TOTAL,
}ANC_HOWLING_DATA_SEL;

typedef struct _aud_fir_item
{
    int32_t    fir_bypass_flag;
    int32_t    fir_len;
    int32_t    fir_coef[AUD_COEF_LEN];
    int32_t    fir_step;
} aud_fir_item;

#if defined(CHIP_BEST1605)
typedef struct _struct_anc_fir_cfg
{
    aud_fir_item anc_fir_cfg_ff_l;
} struct_anc_fir_cfg;
#else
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
    aud_fir_item anc_fir_cfg_ff1_l;
    aud_fir_item anc_fir_cfg_ff1_r;
    aud_fir_item anc_fir_cfg_mc1_l;
} struct_anc_fir_cfg;
#endif

typedef struct _anc_howling_check_cfg {
    int32_t howling_recover_time;
    int32_t howling_interval_time;

    int32_t howling_set_gain_level;
} anc_howling_check_cfg;

/*
ANC beamforming
Support CHIPS: 1603
Can set delay on tt channel, then mix it to ff channel.
*/
typedef struct _anc_bf_cfg {
    int32_t enable;               // 0:disable beamforming by default    1:enable.
    int32_t tt_delay_flag;        // 0:don't need set delay              1:set delay
    int32_t tt_delay_num;         // range: 1~15, delay point on ANC sample rate.
    int32_t tt_pdu_mix_flag;      // 1:mix to ff before iir              0:not mix.
    int32_t tt_pdu_off_flag;      // 1:disconnect tt channel after iir   0:connect.
    int32_t anc_ff_calib_gain;    // the gain is before iir.
    int32_t anc_tt_calib_gain;    // the gain is before iir.
} anc_bf_cfg_t;

typedef struct _anc_process_cfg {
    bool using_tt_as_ff_en;

    anc_howling_check_cfg howling_check_cfg;
    anc_bf_cfg_t bf_cfg;
} anc_process_cfg;

enum ANC_HW_NOTCH_IIR_ID {
    ANC_HW_NOTCH_IIR0 = 0,
    ANC_HW_NOTCH_IIR1,
    ANC_HW_NOTCH_IIR2,
    ANC_HW_NOTCH_IIR3,
    ANC_HW_NOTCH_IIR4,
    ANC_HW_NOTCH_IIR6,
    ANC_HW_NOTCH_IIR8,
    ANC_HW_NOTCH_IIR9,
    ANC_HW_NOTCH_IIR10,
    ANC_HW_NOTCH_IIR11,
    ANC_HW_NOTCH_IIR12,
    ANC_HW_NOTCH_IIR13,
    ANC_HW_NOTCH_IIR14,
    ANC_HW_NOTCH_IIR15,

    ANC_HW_NOTCH_IIR_NUM,
};

typedef struct {
    uint32_t ra;
    uint32_t ras;
    uint32_t alpha;
    uint32_t delta;
    uint32_t flt_th1;
    uint32_t flt_th2;
    uint32_t var_th;
} anc_hw_notch_cfg_t;

typedef enum {
    ANC_FIR_ALLOC_OK = 0,
    ANC_FIR_ALLOC_ERR_PATH_CONFLICT,
    ANC_FIR_ALLOC_ERR_SLOT_CONFLICT,
    ANC_FIR_ALLOC_ERR_UNSUPPORTED_PATH,
    ANC_FIR_ALLOC_ERR_UNSUPPORTED_TAPS,
} anc_fir_alloc_status_t;

void anc_fir_open(struct_anc_fir_cfg *cfg, enum ANC_TYPE_T anc_type);
int anc_set_fir_cfg( struct_anc_fir_cfg * cfg, enum ANC_TYPE_T anc_type);
anc_fir_alloc_status_t anc_fir_check_config(struct_anc_fir_cfg *cfg, enum ANC_TYPE_T anc_type);

/**
 * anc_fir_set_gain - set default FIR gain in dB for all channels
 *
 * @gain_db: gain in dB, valid range [-36, +36], must be multiple of 6
 *           e.g. -36/-30/-24/-18/-12/-6/0/+6/+12/+18/+24/+30/+36
 *           hardware mapping: sel = gain_db/6 + 6 (sel 0~12, 4-bit field)
 *           take effect at next anc_fir_ctrl_reg_open()
 *
 * @return 0 on success, -1 on invalid parameter
 */
int32_t anc_fir_set_gain(int32_t gain_db);

/**
 * Used to calib anc gain in production line
 * Call this function when init platform
 */
int32_t anc_set_calib_gain(enum ANC_TYPE_T type, int32_t gain_l, int32_t gain_r);

int anc_opened(enum ANC_TYPE_T anc_type);
int anc_open(enum ANC_TYPE_T anc_type);
void anc_close(enum ANC_TYPE_T anc_type);

int anc_disable(void);
int anc_enable(void);

int anc_set_cfg(const struct_anc_cfg * cfg,enum ANC_TYPE_T anc_type,ANC_GAIN_TIME anc_gain_delay);
int anc_set_gain(int32_t gain_ch_l, int32_t gain_ch_r,enum ANC_TYPE_T anc_type);
int anc_get_gain(int32_t *gain_ch_l, int32_t *gain_ch_r,enum ANC_TYPE_T anc_type);
int anc_get_cfg_gain(int32_t *gain_ch_l, int32_t *gain_ch_r,enum ANC_TYPE_T anc_type);
int anc_set_gain_f32(float gain_l, float gain_r, enum ANC_TYPE_T type);
int anc_set_ch_gain_f32(float gain_l, float gain_r, enum ANC_TYPE_T type, uint32_t ch_map);

//void AncPduHardwarCh0(const short Coef[], short CoefLen);
//void AncPduHardwarCh1(const short Coef[], short CoefLen);
void AncPduHardwarCh0(const short Coef[], short CoefLen,short gain);
void AncPduHardwarCh1(const short Coef[], short CoefLen,short gain);

int anc_select_coef(enum AUD_SAMPRATE_T rate,enum ANC_INDEX index,enum ANC_TYPE_T anc_type,ANC_GAIN_TIME anc_gain_delay);
int spkcalib_select_coef(enum AUD_SAMPRATE_T rate,int index);
int anc_set_psap_eq_cfg(const struct_psap_eq_cfg *cfg);

int anc_load_cfg(void);
int anc_cmd_receve_process(uint8_t *buf,uint32_t len);
int anc_cmd_send_process(uint8_t **pbuf,uint16_t *len);

enum ANC_INDEX anc_get_current_coef_index(void);
enum AUD_SAMPRATE_T anc_get_current_coef_samplerate(void);
const struct_anc_cfg ** anc_get_current_coef(enum AUD_SAMPRATE_T rate);
int anc_mc_run_stereo(uint8_t *buf, int len,float left_gain,float right_gain,enum AUD_BITS_T sample_bit);
int anc_mc_run_mono(uint8_t *buf, int len,float left_gain,enum AUD_BITS_T sample_bit);
void anc_mc_run_init(enum AUD_SAMPRATE_T rate);
void anc_mc_run_setup(enum AUD_SAMPRATE_T rate);

void anc_disable_gain_updated_when_pass0(uint8_t on);
void  anc_set_ch_map( int32_t ch_map );
int32_t anc_get_ch_map(void);
void  anc_set_ch_map_by_type( enum ANC_TYPE_T anc_type, int32_t ch_map);
void  anc_set_tws_route_r_to_l( enum ANC_TYPE_T anc_type, bool enable);

int anc_set_limiter_enabled(enum ANC_TYPE_T anc_type, bool enabled);
void  anc_howling_check_enable(int32_t flag );
void anc_howling_gain_reset(void);
int anc_set_switching_delay(ANC_SWITCHING_DELAY  anc_switching_delay,enum ANC_TYPE_T anc_type);
int anc_howling_set_with_map(ANC_HOWLING_WINDOW window, ANC_HOWLING_THRESHOLD threshold, uint32_t ch_map);
int anc_howling_set(ANC_HOWLING_WINDOW window, ANC_HOWLING_THRESHOLD threshold);
int anc_howling_check_set_status(bool flag);
int anc_howling_check_set_2ch_mode(bool en);
int anc_howling_check_set_type(enum ANC_TYPE_T anc_type);
enum ANC_TYPE_T anc_howling_check_get_type(void);
bool anc_howling_check_enabled(void);
int anc_howling_check_set_default_data(void);
int anc_howling_check_data_select(ANC_HOWLING_DATA_SEL sel);
void anc_howling_check_dump_status(void);

int anc_set_dehowling_cfg(const dehowling_config *cfg);
int anc_set_spkcalib_cfg(const struct_spkcalib_cfg *cfg);
int anc_adc_data_select(ANC_ADC_DATA data_select);
int anc_mc1_adc_data_select(ANC_ADC_DATA data_select);
int anc_limiter_enable(enum ANC_TYPE_T anc_type);
int anc_limiter_disable(enum ANC_TYPE_T anc_type);
int anc_limiter_threhold_set(enum ANC_TYPE_T anc_type,int32_t threhold_db);
int32_t anc_limiter_get_gain_f32(enum ANC_TYPE_T anc_type, int32_t ch_map, float *gain);

void anc_mixed_limiter_disable(uint32_t ch_map);
int32_t anc_mixed_limiter_enable(uint32_t ch_map, ANC_LIMITER_MODE mode);
int32_t anc_mixed_limiter_set(uint32_t ch_map, int32_t threhold_db);
int anc_mixed_limiter_att_time_set(uint32_t ch_map, float attack_ms);
int anc_mixed_limiter_rls_time_set(uint32_t ch_map, float release_ms);
int32_t anc_mixed_limiter_set_status(bool flag);
bool anc_mixed_limiter_opened(void);
int32_t anc_mixed_limiter_set_cfg(const anc_mixed_limiter_cfg_t *cfg);

#if defined(CHIP_BEST1702)
int anc_limiter_att_rls_coef_generate(anc_iir_coefs *limiter_coef, float limiter_time);
#endif


int anc_set_gain2_float(float gain);
float anc_get_gain2_float(void);

int32_t anc_get_ramping_gain(int32_t *gain_ch_l, int32_t *gain_ch_r, enum ANC_TYPE_T anc_type);

/* API: just support partial chip version*/
int anc_limiter_rls_time_set(enum ANC_TYPE_T anc_type, float release_ms); // 1305/1501

void anc_fir_set_order_step(uint16_t max_order, uint16_t step);
int32_t anc_fir_ramp_set_time(uint32_t ms);
int32_t anc_ramp_set_time(uint32_t ramp_ms);  //1600.
int32_t anc_ramp_get_time(void);
int32_t anc_hw_notch_set_status(bool flag);
bool anc_hw_notch_opened(void);
int32_t anc_fir_set_status(bool flag);
int32_t anc_hw_notch_enable(enum ANC_HW_NOTCH_IIR_ID iir_index);
int32_t anc_hw_notch_disable(enum ANC_HW_NOTCH_IIR_ID iir_index);
int32_t anc_hw_notch_set_cfg(const anc_hw_notch_cfg_t *cfg);

int32_t anc_process_set_cfg(const anc_process_cfg * anc_cfg);
int32_t anc_enable_iir_fade(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map, bool en);
int32_t anc_set_iir_cfg_without_fade(enum ANC_TYPE_T anc_type, const struct_anc_cfg *cfg);
bool anc_iir_fade_mode_is_ready_to_switch(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
bool anc_iir_switch_coeff_is_ramping(void);
void anc_ff_pass_mc_enable(bool en);
void anc_tt_pass_mc_enable(bool en);

int32_t anc_set_rate_sel(ANC_FF_RATE_SEL_T ff_sel, ANC_FB_RATE_SEL_T fb_sel);

#ifdef __cplusplus
}
#endif

#endif
