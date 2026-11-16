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
#ifndef __ANALOG_BEST1505_H__
#define __ANALOG_BEST1505_H__

#ifdef __cplusplus
extern "C" {
#endif

#define ISPI_ANA_REG(r)                     (((r) & 0xFFF) | 0x1000)

#define MAX_ANA_MIC_CH_NUM                  3

enum ANA_AON_PU_OSC_USER_T {
    ANA_AON_PU_OSC_USER_CODEC,
    ANA_AON_PU_OSC_USER_MIP,
    ANA_AON_PU_OSC_USER_RCX8_CALIB,
    ANA_AON_PU_OSC_USER_RC2M_CALIB,
    ANA_AON_PU_OSC_USER_VAD,

    ANA_AON_PU_OSC_USER_QTY,
};

enum ANA_CODEC_CLOCK_T {
    ANA_CODEC_OSC = 0,
    ANA_CODEC_PLL,
    ANA_CODEC_RC,
    ANA_CODEC_I2S,
    ANA_CODEC_DIGCORE,
};

struct CODEC_DAC_DRE_CFG_T {
    // C0
    uint8_t step_mode;
    uint8_t ini_ana_gain;
    uint8_t dre_delay_lh;
    uint8_t dre_delay_hl;
    uint16_t amp_high;
    // C4
    uint32_t dre_win;
    uint8_t thd_db_offset_sign;
    uint8_t thd_db_offset;
    uint8_t gain_offset;
    // 19C
    uint8_t db_high;
    uint8_t db_low;
    uint8_t top_gain;
    uint8_t delay_dc_lh;
    uint8_t delay_dc_hl;
};


void analog_aud_pll_set_dig_div(uint32_t div);

uint32_t analog_aud_get_max_dre_gain(void);

void analog_aud_codec_anc_boost(bool en);

int analog_debug_config_vad_mic(bool enable);

void analog_aud_vad_enable(enum AUD_VAD_TYPE_T type, bool en);

void analog_aud_vad_adc_enable(bool en);

void analog_aud_classd_pa_enable(bool en);

void analog_aud_adc_dc_auto_calib_enable(enum AUD_CHANNEL_MAP_T ch_map, bool on);

void analog_capsensor_open(void);

void analog_capsensor_rc_clk_en(bool en);

void analog_capsensor_reset_set(void);

void analog_capsensor_reset_clear(void);

void analog_capsensor_clk_gate_on(void);

void analog_capsensor_clk_gate_off(void);

#ifdef __cplusplus
}
#endif

#endif

