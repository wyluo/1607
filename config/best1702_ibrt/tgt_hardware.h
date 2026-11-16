/***************************************************************************
 *
 * Copyright 2022-2025 BES.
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

//config hwardware codec iir.
#define EQ_HW_DAC_IIR_LIMITER_LIST_NUM      1
#define EQ_HW_DAC_IIR_LIST_NUM              1
#define EQ_HW_ADC_IIR_LIST_NUM              1
#define EQ_HW_IIR_LIST_NUM                  1
#define EQ_SW_IIR_LIST_NUM                  1
#define EQ_HW_FIR_LIST_NUM                  3
#define HW_DAC_DRC_PARA_LIST_NUM            (1)
#define HW_DAC_DRC_CHANNEL 2

#ifdef __TENCENT_VOICE__
extern const char *BT_FIRMWARE_VERSION;
#endif

#if defined(__NuttX__)
#include "arch/board/board.h"
#else

//pwl

#ifdef __BT_DEBUG_TPORTS__
#define CFG_HW_PWL_NUM (0)
#else
#ifdef __APP_USE_LED_INDICATE_IBRT_STATUS__
#define CFG_HW_PWL_NUM (0)
#else
#define CFG_HW_PWL_NUM (0)
#endif
#endif

//adckey define
#define CFG_HW_ADCKEY_NUMBER 0
extern const uint16_t cfg_hw_adckey_vol_table[CFG_HW_ADCKEY_NUMBER];
extern const uint16_t cfg_hw_adckey_map_table[CFG_HW_ADCKEY_NUMBER];

#ifdef __BT_DEBUG_TPORTS__
#ifdef TPORTS_KEY_COEXIST
#define CFG_HW_GPIOKEY_NUM (2)
#else
#define CFG_HW_GPIOKEY_NUM (0)
#endif
#else
//gpiokey define
#ifdef IS_MULTI_AI_ENABLED
#define CFG_HW_GPIOKEY_NUM (3)
#elif BES_AUDIO_DEV_Main_Board_9v0
#define CFG_HW_GPIOKEY_NUM (6)
#else
#define CFG_HW_GPIOKEY_NUM (3)
#endif
#endif
#endif

#undef CFG_HW_GPIOKEY_NUM
#define CFG_HW_GPIOKEY_NUM (0)

#ifdef __APP_USE_LED_INDICATE_IBRT_STATUS__
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_ibrt_indication_pinmux_pwl[3];
#endif

#ifdef __KNOWLES
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_pinmux_uart[2];
#endif
extern const struct HAL_KEY_GPIOKEY_CFG_T cfg_hw_gpio_key_cfg[CFG_HW_GPIOKEY_NUM];
extern const uint16_t cfg_hw_adckey_map_table[CFG_HW_ADCKEY_NUMBER];
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_hw_pinmux_pwl[CFG_HW_PWL_NUM];

// Notes: the real CFG_ADC_DC_CALIB_CH_NUM need be equal to the real calibrate mic number!!!
#define CFG_ADC_DC_CALIB_MIC_DEV            (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 | AUD_CHANNEL_MAP_CH2)
#define CFG_ADC_DC_CALIB_CH_NUM             (AUD_CHANNEL_NUM_3)

// ANC function key
#define ANC_FUNCTION_KEY                    HAL_KEY_CODE_PWR

// ANC coefficient curve number
#define ANC_COEF_NUM                        (4)

#define PSAP_COEF_LIST_NUM                  (1)
//#define ANC_TALK_THROUGH

#ifdef ANC_TALK_THROUGH
#define ANC_COEF_LIST_NUM                   (ANC_COEF_NUM + 1)
#else
#define ANC_COEF_LIST_NUM                   (ANC_COEF_NUM)
#endif

#ifdef DEFAULT_USE_DIGMIC
#define ANC_FF_MIC_CH_L                     AUD_CHANNEL_MAP_DIGMIC_CH0
#define ANC_FF_MIC_CH_R                     AUD_CHANNEL_MAP_DIGMIC_CH2
#define ANC_FF1_MIC_CH_L                    0
#define ANC_FF1_MIC_CH_R                    0
#define ANC_FF2_MIC_CH_L                    0
#define ANC_FF2_MIC_CH_R                    0
#define ANC_FF3_MIC_CH_L                    0
#define ANC_FF3_MIC_CH_R                    0

#define ANC_FB_MIC_CH_L                     AUD_CHANNEL_MAP_DIGMIC_CH1
#define ANC_FB_MIC_CH_R                     AUD_CHANNEL_MAP_DIGMIC_CH3
#define ANC_FB1_MIC_CH_L                    0
#define ANC_FB1_MIC_CH_R                    0

/**
 * NOTE:
 *  1. TT can work with FF, which means two FF channels.
 *  2. PSAP use TT channel, which means PSAP can not work with TT
 **/
#define ANC_TT_MIC_CH_L                     0
#define ANC_TT_MIC_CH_R                     0

#define ANC_TALK_MIC_CH                     AUD_CHANNEL_MAP_DIGMIC_CH4
#define ANC_TALK_MIC_CH_L                   ANC_TALK_MIC_CH
#define ANC_TALK_MIC_CH_R                   0
#else
#define ANC_FF_MIC_CH_L                     AUD_CHANNEL_MAP_CH1
#define ANC_FF_MIC_CH_R                     0
#define ANC_FB_MIC_CH_L                     AUD_CHANNEL_MAP_CH2
#define ANC_FB_MIC_CH_R                     0

/**
 * NOTE:
 *  1. TT can work with FF, which means two FF channels.
 *  2. PSAP use TT channel, which means PSAP can not work with TT
 **/
#define ANC_TT_MIC_CH_L                     AUD_CHANNEL_MAP_CH0
#define ANC_TT_MIC_CH_R                     0

#define ANC_TALK_MIC_CH                     AUD_CHANNEL_MAP_CH0
#define ANC_TALK_MIC_CH_L                   (ANC_TALK_MIC_CH)
#define ANC_TALK_MIC_CH_R                   0
#endif

#define ANC_REF_MIC_CH                      AUD_CHANNEL_MAP_ECMIC_CH0
#define ANC_REF_MIC_CH_L                    (ANC_REF_MIC_CH)
#define ANC_REF_MIC_CH_R                    AUD_CHANNEL_MAP_ECMIC_CH1

#define ANC_VPU_MIC_CH                      0

#define ANC_VMIC_CFG                        (AUD_VMIC_MAP_VMIC2|AUD_VMIC_MAP_VMIC1|AUD_VMIC_MAP_VMIC3|AUD_VMIC_MAP_VMIC4|AUD_VMIC_MAP_VMIC5)

#ifdef PRESSURE_ENABLE
#define PRESSURE_MIC_CH                     (AUD_CHANNEL_MAP_CH2)
#define PRESSURE_ADC_CH                     (AUD_CHANNEL_MAP_CH2)
#define CODEC_MIC_CH2_SADC_VOL              (1)
#define ANALOG_ADC_C_GAIN_DB                (3)
#ifdef ANC_APP
#if (((ANC_FF_MIC_CH_L  | ANC_FF_MIC_CH_R  | \
       ANC_FF1_MIC_CH_L | ANC_FF1_MIC_CH_R | \
       ANC_FF2_MIC_CH_L | ANC_FF2_MIC_CH_R | \
       ANC_FF3_MIC_CH_L | ANC_FF3_MIC_CH_R | \
       ANC_FB_MIC_CH_L  | ANC_FB_MIC_CH_R  | \
       ANC_FB1_MIC_CH_L | ANC_FB1_MIC_CH_R | \
       ANC_TT_MIC_CH_L  | ANC_TT_MIC_CH_R) & PRESSURE_MIC_CH) != 0 )
#error "Bad mic, PRESSURE_MIC_CH conflict!!!"
#endif
#endif
#endif

// audio codec
#define CFG_HW_AUD_INPUT_PATH_NUM           (6)
extern const struct AUD_IO_PATH_CFG_T cfg_audio_input_path_cfg[CFG_HW_AUD_INPUT_PATH_NUM];

#if defined(BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT) || defined(FREEMAN_ENABLED_STERO)
#define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#else
#define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0)
#endif

#ifdef DEFAULT_USE_DIGMIC
#define CFG_HW_AUD_SIDETONE_MIC_DEV         (AUD_CHANNEL_MAP_DIGMIC_CH0)
#else
#define CFG_HW_AUD_SIDETONE_MIC_DEV         (AUD_CHANNEL_MAP_CH0)
#endif
#define CFG_HW_AUD_SIDETONE_GAIN_DBVAL      (-20)

//bt config
extern const char *BT_LOCAL_NAME;
extern const char *BLE_DEFAULT_NAME;
extern uint8_t ble_global_addr[6];
extern uint8_t bt_global_addr[6];

extern uint8_t tota_rfcomm_custom_uuid[16];

#define CODEC_SADC_VOL (12)

extern const CODEC_DAC_VOL_T codec_dac_vol[TGT_VOLUME_LEVEL_QTY];

#define CFG_AUD_EQ_IIR_NUM_BANDS (4)

//battery info
#define APP_BATTERY_MIN_MV (3200)
#define APP_BATTERY_PD_MV   (3100)

#define APP_BATTERY_MAX_MV (4200)

extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_enable_cfg;
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_detecter_cfg;
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_indicator_cfg;

#ifdef __cplusplus
}
#endif

#endif
