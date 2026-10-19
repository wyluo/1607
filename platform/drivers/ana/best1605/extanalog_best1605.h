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
#ifndef __EXTANALOG_BEST1605_H__
#define __EXTANALOG_BEST1605_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_aud.h"

#define ISPI_ANA_REG(r)                     (((r) & 0xFFF) | 0x1000)

#define pmu_ana_read(reg, val)              hal_analogif_reg_read(EXTANA_REG(reg), val)
#define pmu_ana_write(reg, val)             hal_analogif_reg_write(EXTANA_REG(reg), val)

#define EXTSAR_REG(r)                       (((r) & 0x3FF) | 0x2000)

#define pmu_sar_read(reg, val)              hal_analogif_ext2_reg_read(EXTSAR_REG(reg), val)
#define pmu_sar_write(reg, val)             hal_analogif_ext2_reg_write(EXTSAR_REG(reg), val)

#define MAX_ANA1605_MIC_CH_NUM              1
#define MAX_ANA1806P_MIC_CH_NUM             3
#define MAX_ANA1809_MIC_CH_NUM              3
#define MAX_ANA1810_MIC_CH_NUM              4
#define MAX_ANA1813_MIC_CH_NUM              3
#define MAX_ANA1810P_MIC_CH_NUM             1

#define ANA1605_SAR_ADC_CH                  (AUD_CHANNEL_MAP_CH5)

enum ANA1809_VCM_USER_T {
    ANA1809_VCM_USER_CODEC       = (1 << 0),
    ANA1809_VCM_USER_RC          = (1 << 1),
};

typedef struct {
    void (*pu_osc)(int enable);
    uint32_t (*aud_get_max_dre_gain)(void);
    void (*aud_codec_anc_boost)(bool en);
    int (*debug_config_vad_mic)(bool enable);
    void (*aud_apply_anc_adc_gain_offset)(enum ANC_TYPE_T type, int16_t offset_l, int16_t offset_r);
    void (*aud_restore_anc_dyn_adc_gain)(enum ANC_TYPE_T type);
    void (*aud_apply_dyn_adc_gain)(enum AUD_CHANNEL_MAP_T ch_map, int16_t gain);
    void (*aud_set_adc_gain_direct)(enum AUD_CHANNEL_MAP_T ch_map, int gain);
    int16_t (*aud_dac_dc_get_step)(void);
    void (*aud_dc_calib_set_value)(uint16_t dc_l, uint16_t dc_r);
    void (*aud_dc_calib_get_cur_value)(uint16_t *dc_l, uint16_t *dc_r);
    void (*aud_dc_calib_get_fixed_comp_value)(uint32_t dre_gain, int32_t *dc_l, int32_t *dc_r);
    bool (*aud_dc_calib_get_large_ana_dc_value)(int16_t *ana_dc, int cur_dig_dc, int tgt_dig_dc, int chan, bool init);
    void (*aud_dc_calib_enable)(bool en);
    void (*aud_dac_dc_auto_calib_enable)(void);
    void (*aud_dac_dc_auto_calib_disable)(void);
    void (*sleep)(void);
    void (*wakeup)(void);
    int (*debug_config_codec)(uint16_t mv);
    void (*vcm_pmu_on)(bool enable);
    void (*vcm_enable)(enum ANA1809_VCM_USER_T user);
    void (*vcm_disable)(enum ANA1809_VCM_USER_T user);
    void (*codec_lp_vcm)(bool en);
    void (*codec_vcm_enable_lpf)(bool en);
    void (*codec_set_vcm_low_vcm_lp)(uint16_t v);
    void (*codec_set_vcm_low_vcm_lpf)(uint16_t v);
    void (*codec_set_vcm_low_vcm)(uint16_t v);
    void (*codec_ci2s_adc_en)(bool enable);
    void (*codec_ci2s_dac_en)(bool enable);
    void (*aud_dac_dc_auto_calib_set_mode)(enum ANA_DAC_DC_CALIB_MODE_T mode);
    void (*open)(void);
    void (*aud_codec_dac_enable)(bool en);
    void (*aud_codec_speaker_enable)(bool en);
    void (*aud_osc_clk_enable)(bool enable);
    void (*aud_mickey_enable)(bool en);
    void (*aud_codec_adc_enable)(enum ANA_CODEC_USER_T user, enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en);
    void (*aud_codec_open)(void);
    void (*aud_codec_close)(void);
    void (*aud_codec_mute)(void);
    void (*aud_codec_nomute)(void);
    void (*aud_codec_anc_enable)(enum ANA_CODEC_USER_T user, enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T ch_map, bool en);
    void (*rpcsvr_freq_pll_config)(uint32_t freq, uint32_t div);
    void (*rpcsvr_osc_clk_enable)(bool en);
    void (*aud_adc_dc_auto_calib_enable)(enum AUD_CHANNEL_MAP_T ch_map, bool on);
    void (*aud_adc_dc_calib_set_step)(enum AUD_CHANNEL_MAP_T ch_map, uint16_t step);
    void (*aud_adc_dc_calib_offset_update_enable)(enum AUD_CHANNEL_MAP_T ch_map, bool on);
    void (*aud_adc_dc_calib_offset_update)(enum AUD_CHANNEL_MAP_T ch_map, uint16_t value);
    void (*rpcsvr_codec_open)(bool en);
    void (*rpcsvr_codec_adc_enable)(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en);
    void (*rpcsvr_vad_enable)(enum AUD_VAD_TYPE_T type, bool en);
    void (*rpcsvr_vad_adc_enable)(bool en);
    void (*capsensor_open)(void);
    void (*capsensor_reset_set)(void);
    void (*capsensor_reset_clear)(void);
    void (*capsensor_clk_gate_on)(void);
    void (*capsensor_clk_gate_off)(void);
    /*1809 hal codec*/
    void (*aud_dac_dc_offset_enable)(int32_t dc_l, int32_t dc_r);
    void (*aud_set_dac_ana_gain)(uint8_t ini_gain, uint8_t gain_offset);
    void (*aud_get_dre_cfg)(uint32_t *ini_gain, uint32_t *gain_offs);
    void (*aud_dac_dre_init)(void);
    void (*aud_dac_dre_enable)(int32_t dac_dc_l, int32_t dac_dc_r, enum AUD_CHANNEL_MAP_T codec_dac_ch_map);
    void (*aud_dac_dre_disable)(void);
    void (*aud_adc_force_precharge_enable)(uint32_t mic_map, bool enable);
    void (*aud_adc_force_precharge_disable)(uint32_t mic_map);
    void (*aud_codec_press_enable)(enum ANA_CODEC_USER_T user, enum AUD_CHANNEL_MAP_T ch_map, bool en);
} EXT_ANA_IF_T;

extern const EXT_ANA_IF_T analog1809_driver;
extern const EXT_ANA_IF_T analog1810_driver;
extern const EXT_ANA_IF_T analog1813_driver;
extern const EXT_ANA_IF_T analog1806p_driver;
extern const EXT_ANA_IF_T analog1810p_driver;

#ifdef __cplusplus
}
#endif

#endif
