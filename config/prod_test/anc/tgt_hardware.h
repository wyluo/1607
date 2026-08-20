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
#ifndef __TGT_HARDWARE__
#define __TGT_HARDWARE__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_key.h"
#include "hal_aud.h"

//pwl
#define CFG_HW_PWL_NUM (2)
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_hw_pinmux_pwl[CFG_HW_PWL_NUM];

//adckey define
#define CFG_HW_ADCKEY_NUMBER 9
extern const uint16_t cfg_hw_adckey_vol_table[CFG_HW_ADCKEY_NUMBER];
extern const uint16_t cfg_hw_adckey_map_table[CFG_HW_ADCKEY_NUMBER];

// ANC coefficient curve number
#define ANC_COEF_NUM                        (1)

//#define ANC_TALK_THROUGH

#ifdef ANC_TALK_THROUGH
#define ANC_COEF_LIST_NUM                   (ANC_COEF_NUM + 1)
#else
#define ANC_COEF_LIST_NUM                   (ANC_COEF_NUM)
#endif

#define PSAP_COEF_LIST_NUM                  (1)

#define SPKCALIB_COEF_LIST_NUM (1)

//gpiokey define
#define CFG_HW_GPIOKEY_NUM (0)
extern const struct HAL_KEY_GPIOKEY_CFG_T cfg_hw_gpio_key_cfg[CFG_HW_GPIOKEY_NUM];

// ANC function key
#define ANC_FUNCTION_KEY                    HAL_KEY_CODE_FN6

// #define ANC_SWITCH_GPIO_PIN                 HAL_IOMUX_PIN_P1_3

// #define ANC_SWITCH_GPADC_CHAN               HAL_GPADC_CHAN_3
// #define ANC_SWITCH_VOLTAGE_THRESHOLD        1600
// #define ANC_SWITCH_LEVEL_HIGH               0
// #define ANC_SWITCH_LEVEL_LOW                1

extern enum AUD_CHANNEL_MAP_T anc_ff_mic_ch_l;
extern enum AUD_CHANNEL_MAP_T anc_ff_mic_ch_r;
extern enum AUD_CHANNEL_MAP_T anc_fb_mic_ch_l;
extern enum AUD_CHANNEL_MAP_T anc_fb_mic_ch_r;
extern enum AUD_CHANNEL_MAP_T anc_tt_mic_ch_l;
extern enum AUD_CHANNEL_MAP_T anc_tt_mic_ch_r;
#ifdef ANC_FF_NUM
#if (ANC_FF_NUM >= 2)
extern enum AUD_CHANNEL_MAP_T anc_ff1_mic_ch_l;
extern enum AUD_CHANNEL_MAP_T anc_ff1_mic_ch_r;
#endif
#if (ANC_FF_NUM >= 3)
extern enum AUD_CHANNEL_MAP_T anc_ff2_mic_ch_l;
extern enum AUD_CHANNEL_MAP_T anc_ff2_mic_ch_r;
#endif
#if (ANC_FF_NUM >= 4)
extern enum AUD_CHANNEL_MAP_T anc_ff3_mic_ch_l;
extern enum AUD_CHANNEL_MAP_T anc_ff3_mic_ch_r;
#endif
#endif
#ifdef ANC_FB_NUM
#if (ANC_FB_NUM >= 2)
extern enum AUD_CHANNEL_MAP_T anc_fb1_mic_ch_l;
extern enum AUD_CHANNEL_MAP_T anc_fb1_mic_ch_r;
#endif
#endif

#define ANC_FF_MIC_CH_L                     anc_ff_mic_ch_l
#define ANC_FF_MIC_CH_R                     anc_ff_mic_ch_r
#define ANC_FB_MIC_CH_L                     anc_fb_mic_ch_l
#define ANC_FB_MIC_CH_R                     anc_fb_mic_ch_r
#define ANC_TT_MIC_CH_L                     anc_tt_mic_ch_l
#define ANC_TT_MIC_CH_R                     anc_tt_mic_ch_r
#ifdef ANC_FF_NUM
#if (ANC_FF_NUM >= 2)
#define ANC_FF1_MIC_CH_L                    anc_ff1_mic_ch_l
#define ANC_FF1_MIC_CH_R                    anc_ff1_mic_ch_r
#endif
#if (ANC_FF_NUM >= 3)
#define ANC_FF2_MIC_CH_L                    anc_ff2_mic_ch_l
#define ANC_FF2_MIC_CH_R                    anc_ff2_mic_ch_r
#endif
#if (ANC_FF_NUM >= 4)
#define ANC_FF3_MIC_CH_L                    anc_ff3_mic_ch_l
#define ANC_FF3_MIC_CH_R                    anc_ff3_mic_ch_r
#endif
#endif
#ifdef ANC_FB_NUM
#if (ANC_FB_NUM >= 2)
#define ANC_FB1_MIC_CH_L                    anc_fb1_mic_ch_l
#define ANC_FB1_MIC_CH_R                    anc_fb1_mic_ch_r
#endif
#endif

#define ANALOG_ADC_A_GAIN_DB                DEFAULT_ANC_FF_ADC_GAIN_DB
#define ANALOG_ADC_B_GAIN_DB                DEFAULT_ANC_FF_ADC_GAIN_DB
#ifndef CHIP_BEST1000
#define ANALOG_ADC_C_GAIN_DB                DEFAULT_ANC_FF_ADC_GAIN_DB
#define ANALOG_ADC_D_GAIN_DB                DEFAULT_ANC_FF_ADC_GAIN_DB
#define ANALOG_ADC_E_GAIN_DB                DEFAULT_ANC_FF_ADC_GAIN_DB
#endif


#define ANC_VMIC_CFG                        (AUD_VMIC_MAP_VMIC1 | AUD_VMIC_MAP_VMIC2 | AUD_VMIC_MAP_VMIC3 | AUD_VMIC_MAP_VMIC4| AUD_VMIC_MAP_VMIC5)

// audio codec
#define CFG_HW_AUD_INPUT_PATH_NUM           2
extern const struct AUD_IO_PATH_CFG_T cfg_audio_input_path_cfg[CFG_HW_AUD_INPUT_PATH_NUM];

#define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)

#define CFG_HW_AUD_SIDETONE_MIC_DEV         (AUD_CHANNEL_MAP_CH0)
#define CFG_HW_AUD_SIDETONE_GAIN_DBVAL      (-20)

//#define CFG_HW_AUD_OUTPUT_POP_SWITCH        HAL_GPIO_PIN_P1_3

// DC CALIB define
#if defined(CHIP_BEST1502X) || defined(CHIP_BEST1501P)
#define DAC_DC_CALIB_MIC_CHAN_MAP           (AUD_CHANNEL_MAP_CH1 | AUD_CHANNEL_MAP_CH2)
#endif

//bt config
extern const char *BT_LOCAL_NAME;
extern const char *BLE_DEFAULT_NAME;
extern uint8_t ble_global_addr[6];
extern uint8_t bt_global_addr[6];

#define CODEC_SADC_VOL (1)

extern const CODEC_DAC_VOL_T codec_dac_vol[TGT_VOLUME_LEVEL_QTY];

//battery info
#define APP_BATTERY_MIN_MV (3200)
#define APP_BATTERY_PD_MV   (3100)

#define APP_BATTERY_MAX_MV (4150)

extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_enable_cfg;
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_detecter_cfg;

#ifdef __cplusplus
}
#endif

#endif
