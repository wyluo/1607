/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "analog.h"
#include CHIP_SPECIFIC_HDR(reg_analog)
#include CHIP_SPECIFIC_HDR(extanalog)
#include CHIP_SPECIFIC_HDR(rc)
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_chipid.h"
#include "hal_cmu.h"
#include "hal_location.h"
#include "hal_codec.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "pmu.h"
#include "string.h"
#include "tgt_hardware.h"

#if !defined(SLEEP_PD_CURRENT_TEST) || defined(RC_CLK_ENABLE)
#define VCM_ON
#endif

#define VCM_LOW_VCM_VAL                     7
// Not using 1uF
#define VCM_CAP_100NF

#ifndef CFG_HW_AUD_MICKEY_DEV
#define CFG_HW_AUD_MICKEY_DEV               (AUD_VMIC_MAP_VMIC1)
#endif

#ifndef ANC_VMIC_CFG
#define ANC_VMIC_CFG                        (AUD_VMIC_MAP_VMIC1)
#endif

#define DAC_DC_CALIB_BIT_WIDTH              14

#define DAC_DC_ADJUST_STEP                  90

#define PU_OSC_FORPMU                       RESERVED_ANA_15_0(1 << 0)

#define DAC_DC_SET_VALID_CH(c)              (DAC_DC_VALID_MARK | ((c) & 0xF))
#define DAC_DC_GET_VALID_CH(v)              ((v) & 0xF)
#define DAC_DC_GET_VALID_MARK(v)            ((v) & (~(0xF)))
#define CODEC_COMP_DIV                      12 * 16
#define COMP_VAL_GET_SUM_CNT                101

struct ANALOG_PLL_CFG_T {
    uint32_t freq;
    uint8_t div;
    uint64_t val;
};

#ifdef ANC_PROD_TEST
#define OPT_TYPE
#else
#define OPT_TYPE                        const
#endif

static OPT_TYPE POSSIBLY_UNUSED uint16_t vcodec_mv = (uint16_t)(VCODEC_VOLT * 1000);

static uint32_t ext_pmu_codec = 0;

static bool ana_spk_req;
static bool ana_spk_muted;
static bool ana_spk_enabled;

static bool anc_calib_mode;

static enum ANA_CODEC_USER_T codec_common_map;
static enum ANA_CODEC_USER_T adda_common_map;
static enum ANA_CODEC_USER_T vcodec_map;
static enum ANA_CODEC_USER_T vmic_map[MAX_VMIC_CH_NUM];

static enum ANA_AUD_PLL_USER_T ana_aud_pll_map;

static enum ANA_VCM_USER_T vcm_map;

static BOOT_BSS_LOC bool vcm_pmu_only;

static uint16_t codec_dac_dev;

#ifdef ANC_APP
#ifndef DYN_ADC_GAIN
#define DYN_ADC_GAIN
#endif
#endif

#if defined (VOICE_DETECTOR_SENS_EN) || defined (VOICE_DETECTOR_EN)
#error "The best1700 sensor don`t have VAD or CODEC!"
#endif

static bool rpcsvr_osc_enable = false;

static bool rc_osc_en;
static bool codec_osc_en;

// Max allowed total tune ratio (5000ppm)
#define MAX_TOTAL_TUNE_RATIO                0.005000

static struct ANALOG_PLL_CFG_T ana_pll_cfg[2];
static int pll_cfg_idx;

const EXT_ANA_IF_T *current_driver = NULL;

uint32_t analog_aud_get_ext_pmu_codec(void)
{
    return ext_pmu_codec;
}

static void analog_aud_ext_driver_init(void)
{
    uint32_t pmu_type = pmu_get_chip_type();
    switch (pmu_type) {
        case PMU_CHIP_TYPE_1806P:
            current_driver = &analog1806p_driver;
            break;

        case PMU_CHIP_TYPE_1809:
            current_driver = &analog1809_driver;
            break;

        case PMU_CHIP_TYPE_1810:
            current_driver = &analog1810_driver;
            break;

        default:
            current_driver = NULL;
            break;
    }

    if (current_driver != NULL) {
        ext_pmu_codec = pmu_type;
    }
}

void analog_aud_freq_pll_config(uint32_t freq, uint32_t div)
{
    // CODEC_FREQ is likely 24.576M (48K series) or 22.5792M (44.1K series)
    // PLL_nominal = CODEC_FREQ * CODEC_DIV
    // PLL_cfg_val = ((CODEC_FREQ * CODEC_DIV) / OSC) * (1 << 28)

    int i, j;
    uint64_t PLL_cfg_val;
    uint32_t crystal;

    if (pll_cfg_idx < ARRAY_SIZE(ana_pll_cfg) &&
            ana_pll_cfg[pll_cfg_idx].freq == freq &&
            ana_pll_cfg[pll_cfg_idx].div == div) {
        return;
    }

    crystal = hal_cmu_get_crystal_freq() * SYSPLL_PLL_MULT;

    j = ARRAY_SIZE(ana_pll_cfg);
    for (i = 0; i < ARRAY_SIZE(ana_pll_cfg); i++) {
        if (ana_pll_cfg[i].freq == freq && ana_pll_cfg[i].div == div) {
            break;
        }
        if (j == ARRAY_SIZE(ana_pll_cfg) && ana_pll_cfg[i].freq == 0) {
            j = i;
        }
    }

    if (i < ARRAY_SIZE(ana_pll_cfg)) {
        pll_cfg_idx = i;
        PLL_cfg_val = ana_pll_cfg[pll_cfg_idx].val;
    } else {
        if (j < ARRAY_SIZE(ana_pll_cfg)) {
            pll_cfg_idx = j;
        } else {
            pll_cfg_idx = 0;
        }

        PLL_cfg_val = ((uint64_t)(1 << 25) * freq * div + crystal / 2) / crystal;

        ana_pll_cfg[pll_cfg_idx].freq = freq;
        ana_pll_cfg[pll_cfg_idx].div = div;
        ana_pll_cfg[pll_cfg_idx].val = PLL_cfg_val;
    }

    syspll_pll_update(PLL_cfg_val);
}

void analog_aud_pll_tune(float ratio)
{
    // CODEC_FREQ is likely 24.576M (48K series) or 22.5792M (44.1K series)
    // PLL_nominal = CODEC_FREQ * CODEC_DIV
    // PLL_cfg_val = ((CODEC_FREQ * CODEC_DIV) / 26M) * (1 << 28)
    // Delta = ((SampleDiff / Fs) / TimeDiff) * PLL_cfg_val

    int64_t delta, new_pll;

    if (pll_cfg_idx >= ARRAY_SIZE(ana_pll_cfg) ||
            ana_pll_cfg[pll_cfg_idx].freq == 0) {
        ANALOG_INFO_TRACE(1,"%s: WARNING: aud pll config cache invalid. Skip tuning", __FUNCTION__);
        return;
    }

    if (ABS(ratio) > MAX_TOTAL_TUNE_RATIO) {
        ANALOG_INFO_TRACE(1,"\n------\nWARNING: TUNE: ratio=%d is too large and will be cut\n------\n", FLOAT_TO_PPB_INT(ratio));
        if (ratio > 0) {
            ratio = MAX_TOTAL_TUNE_RATIO;
        } else {
            ratio = -MAX_TOTAL_TUNE_RATIO;
        }
    }

    new_pll = (int64_t)ana_pll_cfg[pll_cfg_idx].val;
    delta = (int64_t)(new_pll * ratio);

    new_pll += delta;

    syspll_pll_update(new_pll);
}

void analog_aud_pll_set_dig_div(uint32_t div)
{
    syspll_set_dig_div(div);
}

static void analog1700_pu_osc(int enable)
{
    uint16_t val;
    uint32_t lock;

    lock = int_lock();
    rc_osc_en = !!enable;
    if (!codec_osc_en) {
        analog_read(ANA_REG_06, &val);
        if (enable) {
            val |= REG_PU_OSC;
        } else {
            val &= ~REG_PU_OSC;
        }
        analog_write(ANA_REG_06, val);
    }
    int_unlock(lock);
}

void analog_pu_osc(int enable)
{
    analog1700_pu_osc(enable);
}

static void analog1700_aud_osc_clk_enable(bool enable)
{
    uint16_t val;
    uint32_t lock;
    uint16_t bfv;

    lock = int_lock();
    codec_osc_en = enable;
    if (enable) {
        analog_read(ANA_REG_06, &val);
        val |= REG_PU_OSC | REG_CRYSTAL_SEL;
        analog_write(ANA_REG_06, val);
    } else {
        analog_read(ANA_REG_06, &val);
        if (rc_osc_en) {
            bfv = REG_CRYSTAL_SEL;
        } else {
            bfv = REG_PU_OSC | REG_CRYSTAL_SEL;
        }
        val &= ~bfv;
        analog_write(ANA_REG_06, val);
    }
    int_unlock(lock);
}

void analog_aud_osc_clk_enable(int enable)
{
    if (current_driver != NULL) {
        current_driver->aud_osc_clk_enable(enable);
    }
    analog1700_aud_osc_clk_enable(enable);
}

void analog_aud_pll_clk_enable(bool enable)
{
    uint16_t val_1b, val_06;

    analog_read(ANA_REG_1B, &val_1b);
    analog_read(ANA_REG_06, &val_06);
    if (enable) {
        val_1b |= REG_PU_OSC_PLL24MADC | REG_PU_OSC_PLL24MDAC;
        val_06 |= REG_EXTPLL_SEL;
    } else {
        val_1b &= ~(REG_PU_OSC_PLL24MADC | REG_PU_OSC_PLL24MDAC);
        val_06 &= ~REG_EXTPLL_SEL;
    }
    analog_write(ANA_REG_06, val_06);
    analog_write(ANA_REG_1B, val_1b);
}

void analog_aud_pll_open(enum ANA_AUD_PLL_USER_T user)
{
    int update_pll = false;
    uint16_t val;

    if (user >= ANA_AUD_PLL_USER_END) {
        return;
    }

#ifdef __AUDIO_RESAMPLE__
    // codec use osc
    if (user == ANA_AUD_PLL_USER_CODEC &&
            hal_cmu_get_audio_resample_status()) {
        analog_aud_osc_clk_enable(true);
        return;
    }
#endif

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if ((user == ANA_AUD_PLL_USER_I2S || user == ANA_AUD_PLL_USER_SPDIF) &&
            (ana_aud_pll_map & (ANA_AUD_PLL_USER_I2S | ANA_AUD_PLL_USER_SPDIF)) == 0) {
        hal_cmu_axi_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);
    }
    if (!(user == ANA_AUD_PLL_USER_I2S || user == ANA_AUD_PLL_USER_SPDIF) &&
            (ana_aud_pll_map & ~(ANA_AUD_PLL_USER_I2S | ANA_AUD_PLL_USER_SPDIF)) == 0) {
        update_pll = true;
    }
#else
    update_pll = (ana_aud_pll_map == 0);
#endif
    if (update_pll) {
        analog_aud_pll_clk_enable(true);
        // TODO: If BTH_CODEC_I2C_SLAVE defined, PLL on sys should be enabled when IIR/RS uses PLL
        hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);
    }
    ana_aud_pll_map |= user;

    // codec use pll
    if (user == ANA_AUD_PLL_USER_CODEC) {
        if ((pmu_get_chip_type() == PMU_CHIP_TYPE_1806P &&
            pmu_get_metal_id() == HAL_CHIP_METAL_ID_1)
#ifdef PMU_LOW_POWER_CLOCK
            || true
#endif
        ) {
            ASSERT(false, "CODEC NOT SUPPORT PLL SEL!!");
        }
        analog_read(ANA_REG_1D, &val);
        val |= REG_CK26M_PLL_SEL;
        analog_write(ANA_REG_1D, val);
    }
}

void analog_aud_pll_close(enum ANA_AUD_PLL_USER_T user)
{
    int update_pll = false;
    uint16_t val;

    if (user >= ANA_AUD_PLL_USER_END) {
        return;
    }

#ifdef __AUDIO_RESAMPLE__
    // codec use osc
    if (user == ANA_AUD_PLL_USER_CODEC &&
            hal_cmu_get_audio_resample_status()) {

        analog_aud_osc_clk_enable(false);
        return;
    }
#endif

    ana_aud_pll_map &= ~user;
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if ((user == ANA_AUD_PLL_USER_I2S || user == ANA_AUD_PLL_USER_SPDIF) &&
            (ana_aud_pll_map & (ANA_AUD_PLL_USER_I2S | ANA_AUD_PLL_USER_SPDIF)) == 0) {
        hal_cmu_axi_pll_disable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);
    }
    if (!(user == ANA_AUD_PLL_USER_I2S || user == ANA_AUD_PLL_USER_SPDIF) &&
            (ana_aud_pll_map & ~(ANA_AUD_PLL_USER_I2S | ANA_AUD_PLL_USER_SPDIF)) == 0) {
        update_pll = true;
    }
#else
    update_pll = (ana_aud_pll_map == 0);
#endif
    if (update_pll) {
        hal_cmu_pll_disable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);
        analog_aud_pll_clk_enable(false);
    }

    // codec use pll
    if (user == ANA_AUD_PLL_USER_CODEC) {
        if (pmu_get_chip_type() == PMU_CHIP_TYPE_1806P &&
            pmu_get_metal_id() == HAL_CHIP_METAL_ID_1) {
            ASSERT(false, "CODEC NOT SUPPORT PLL SEL!!");
        }
        analog_read(ANA_REG_1D, &val);
        val &= ~REG_CK26M_PLL_SEL;
        analog_write(ANA_REG_1D, val);
    }
}

static void analog_aud_enable_dac_with_classab(uint32_t dac, bool switch_pa)
{
    uint16_t val_07;
    uint16_t val_0a;
    uint16_t val_0d;
    uint16_t val_0e;
    uint16_t val_0c;
    uint16_t val_1a;
    uint16_t val_25;

    analog_read(ANA_REG_25, &val_25);
    analog_read(ANA_REG_07, &val_07);
    analog_read(ANA_REG_0A, &val_0a);
    analog_read(ANA_REG_0C, &val_0c);
    analog_read(ANA_REG_0D, &val_0d);
    analog_read(ANA_REG_0E, &val_0e);
    analog_read(ANA_REG_1A, &val_1a);

    if (dac & (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)) {
        val_25 |= REG_CLK_DAC_ANA_GATE_EN | REG_CLK_DAC_DIG_GATE_EN;
        analog_write(ANA_REG_25, val_25);
        val_07 |= REG_CODEC_TX_EAR_ENBIAS | REG_CODEC_TX_EAR_LPBIAS | REG_CODEC_TX_EAR_DR_EN;
        analog_write(ANA_REG_07, val_07);
        osDelay(1);
        val_0e |= CFG_TX_TREE_EN;
        analog_write(ANA_REG_0E, val_0e);
        osDelay(1);

        val_0d |= REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_LCLK;
        if (!switch_pa) {
            val_0c |= REG_CODEC_TX_EN_LDAC;
            val_0e |= REG_CODEC_TX_EN_LDAC_ANA;
        }
        analog_write(ANA_REG_1A, val_1a);
        analog_write(ANA_REG_0C, val_0c);
        analog_write(ANA_REG_0D, val_0d);
        val_0a |= REG_CODEC_TX_EN_DACLDO;
        analog_write(ANA_REG_0A, val_0a);
        val_0e |= REG_CODEC_TX_EN_LPPA;
        analog_write(ANA_REG_0E, val_0e);
        osDelay(1);
        val_0d |= REG_CODEC_TX_EN_S1PA;
        analog_write(ANA_REG_0D, val_0d);
        // Ensure 1ms delay before enabling dac_pa
        osDelay(1);
    } else {
        // Ensure 1ms delay after disabling dac_pa
        osDelay(1);
        val_0d &= ~REG_CODEC_TX_EN_S1PA;
        analog_write(ANA_REG_0D, val_0d);
        osDelay(1);
        val_0d &= ~(REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_LCLK);
        if (!switch_pa) {
            val_0c &= ~REG_CODEC_TX_EN_LDAC;
            val_0e &= ~REG_CODEC_TX_EN_LDAC_ANA;
        }
        analog_write(ANA_REG_1A, val_1a);
        analog_write(ANA_REG_0C, val_0c);
        analog_write(ANA_REG_0D, val_0d);
        val_0a &= ~REG_CODEC_TX_EN_DACLDO;
        analog_write(ANA_REG_0A, val_0a);
        val_0e &= ~REG_CODEC_TX_EN_LPPA;
        analog_write(ANA_REG_0E, val_0e);
        osDelay(1);

        val_0e &= ~CFG_TX_TREE_EN;
        analog_write(ANA_REG_0E, val_0e);
        osDelay(1);

        val_07 &= ~(REG_CODEC_TX_EAR_ENBIAS | REG_CODEC_TX_EAR_LPBIAS | REG_CODEC_TX_EAR_DR_EN);
        analog_write(ANA_REG_07, val_07);

        val_25 &= ~(REG_CLK_DAC_ANA_GATE_EN | REG_CLK_DAC_DIG_GATE_EN);
        analog_write(ANA_REG_25, val_25);
    }
}

static void analog_aud_enable_dac_pa_classab(uint32_t dac)
{
    uint16_t val_0d;

    analog_read(ANA_REG_0D, &val_0d);

    if (dac & (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)) {
        val_0d |= REG_CODEC_TX_EN_S4PA;
    } else {
        val_0d &= ~REG_CODEC_TX_EN_S4PA;
    }
    analog_write(ANA_REG_0D, val_0d);
}

static void analog_aud_enable_dac(uint32_t dac)
{
    analog_aud_enable_dac_with_classab(dac, false);
}

static void analog_aud_enable_dac_pa_internal(uint32_t dac)
{
    analog_aud_enable_dac_pa_classab(dac);
}

static void analog_aud_enable_dac_pa(uint32_t dac)
{
    if (dac & (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)) {
        analog_aud_enable_dac_pa_internal(dac);

#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
        hal_codec_dac_sdm_reset_clear();
#endif
    } else {
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
        hal_codec_dac_sdm_reset_set();
#endif

        analog_aud_enable_dac_pa_internal(dac);
    }
}

static void analog_codec_enable_vcm_buffer(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_24, &val);
    if (en) {
        val |= REG_CODEC_EN_VCMBUFFER;
    } else {
        val &= ~REG_CODEC_EN_VCMBUFFER;
    }
    analog_write(ANA_REG_24, val);
}

static void analog_codec_enable_bias(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_22, &val);
    if (en) {
        val |= REG_CODEC_EN_BIAS;
    } else {
        val &= ~REG_CODEC_EN_BIAS;
    }
    analog_write(ANA_REG_22, val);
}

void analog_aud_set_adc_gain_direct(enum AUD_CHANNEL_MAP_T ch_map, int gain)
{
    if (current_driver != NULL) {
        current_driver->aud_set_adc_gain_direct(ch_map, gain);
    }
}

#ifdef ANC_APP
void analog_aud_apply_anc_adc_gain_offset(enum ANC_TYPE_T type, int16_t offset_l, int16_t offset_r)
{
    if (current_driver != NULL) {
        current_driver->aud_apply_anc_adc_gain_offset(type, offset_l, offset_r);
    }
}

void analog_aud_restore_anc_dyn_adc_gain(enum ANC_TYPE_T type)
{
    if (current_driver != NULL) {
        current_driver->aud_restore_anc_dyn_adc_gain(type);
    }
}
#endif

#ifdef DYN_ADC_GAIN
void analog_aud_apply_dyn_adc_gain(enum AUD_CHANNEL_MAP_T ch_map, int16_t gain)
{
    if (current_driver != NULL) {
        current_driver->aud_apply_dyn_adc_gain(ch_map, gain);
    }
}
#endif

void analog_aud_set_dac_gain(int32_t v)
{
}

uint32_t analog_codec_get_dac_gain(void)
{
    return 0;
}

uint32_t analog_codec_dac_gain_to_db(int32_t gain)
{
    return 0;
}

int32_t analog_codec_dac_max_attn_db(void)
{
    return 0;
}

void static set_codec_dac_dev(void)
{
    if (pmu_get_chip_type() == PMU_CHIP_TYPE_1806P) {
        codec_dac_dev = MCU_CODEC_DAC_L;
    } else {
#ifdef CLASSD_PA_ENABLE
        codec_dac_dev = PMU_CODEC_DAC_L | PMU_CODEC_DAC_R;
#else
        codec_dac_dev = MCU_CODEC_DAC_L | PMU_CODEC_DAC_L;
#endif
    }

    TRACE(1, "set_codec_dac_dev: 0x%x", codec_dac_dev);
}

uint16_t analog_codec_get_dac_dev(void)
{
    return codec_dac_dev;
}

static uint16_t POSSIBLY_UNUSED ana_dc_calib_check_valid(void)
{
    int i;
    uint16_t efuse_val;

    for (i = 0; i < 2; i++) {
        pmu_get_efuse(PMU_EFUSE_PAGE_LDO_CALIB_NEW + i, &efuse_val);
        TRACE(1, "ana_dc_calib_check_valid: ana_dc=0x%x", efuse_val&0x3fff);
    }

    return 0;
}

static uint16_t POSSIBLY_UNUSED ana_dc_calib_get_dig_gain(void)
{
    uint16_t efuse_val;
    pmu_get_efuse(PMU_EFUSE_PAGE_DCDC1_CALIB_NEW, &efuse_val);

    TRACE(1, "ana_dc_calib_get_dig_gain: ana_gain=%d", (int)efuse_val);
    return 0;
}

static int POSSIBLY_UNUSED dc_calib_checksum_valid(uint32_t efuse)
{
    int i;
    uint32_t cnt = 0;
    uint32_t chksum_mask = (1 << (16 - DAC_DC_CALIB_BIT_WIDTH)) - 1;

    for (i = 0; i < DAC_DC_CALIB_BIT_WIDTH; i++) {
        if (efuse & (1 << i)) {
            cnt++;
        }
    }

    return (((~cnt) & chksum_mask) == ((efuse >> DAC_DC_CALIB_BIT_WIDTH) & chksum_mask));
}

bool analog_aud_dc_calib_valid(void)
{
    return false;
}

uint16_t analog_aud_dac_dc_diff_to_val(int32_t diff)
{
    uint16_t val;

    // BIT 13: SIGN
    // BIT 12: x256
    // BIT 11: x128
    // BIT 10: x64
    // BIT  9: x64
    // BIT  8: x32
    // BIT  7: x16
    // BIT  6: x8
    // BIT  5: x8
    // BIT  4: x4
    // BIT  3: x2
    // BIT  2: x2
    // BIT  1: x1
    // BIT  1: x1

    val = 0;
    if (diff < 0) {
        val |= (1 << 13);
        diff = -diff;
    }
    if (diff & (1 << 8)) {
        val |= (1 << 12);
    }
    if (diff & (1 << 7)) {
        val |= (1 << 11);
    }
    if (diff & (1 << 6)) {
        val |= (1 << 9);
    }
    if (diff & (1 << 5)) {
        val |= (1 << 8);
    }
    if (diff & (1 << 4)) {
        val |= (1 << 7);
    }
    if (diff & (1 << 3)) {
        val |= (1 << 5);
    }
    if (diff & (1 << 2)) {
        val |= (1 << 4);
    }
    if (diff & (1 << 1)) {
        val |= (1 << 2);
    }
    if (diff & (1 << 0)) {
        val |= (1 << 0);
    }

    return val;
}

uint16_t analog_aud_dc_calib_val_to_efuse(uint16_t val)
{
    int i;
    uint32_t cnt = 0;
    uint32_t chksum_mask = (1 << (16 - DAC_DC_CALIB_BIT_WIDTH)) - 1;
    uint32_t val_mask = (1 << DAC_DC_CALIB_BIT_WIDTH) - 1;

    for (i = 0; i < DAC_DC_CALIB_BIT_WIDTH; i++) {
        if (val & (1 << i)) {
            cnt++;
        }
    }

    return (((~cnt) & chksum_mask) << DAC_DC_CALIB_BIT_WIDTH) | (val & val_mask);
}

int16_t analog1700_aud_dac_dc_get_step(void)
{
    return DAC_DC_ADJUST_STEP;
}

int16_t analog_aud_dac_dc_get_step(void)
{
    if (current_driver != NULL) {
        return current_driver->aud_dac_dc_get_step();
    }
    // 1700 dac should not use AUDIO_OUTPUT_DC_CALIB_ANA
    return 0;
}

void analog_aud_save_dc_calib(uint16_t val)
{
}

static void analog1700_aud_dc_calib_set_value(uint16_t dc_l, uint16_t dc_r)
{
    uint16_t val;

    analog_read(ANA_REG_0A, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL_TMP, dc_l);
    analog_write(ANA_REG_0A, val);
}

void analog_aud_dc_calib_set_value(uint16_t dc_l, uint16_t dc_r)
{
    if (current_driver != NULL) {
        current_driver->aud_dc_calib_set_value(dc_l, dc_r);
    }
}

void analog_aud_dc_calib_get_cur_value(uint16_t *dc_l, uint16_t *dc_r)
{
    if (current_driver != NULL) {
        current_driver->aud_dc_calib_get_cur_value(dc_l, dc_r);
    }
}

void analog_aud_dc_calib_get_fixed_comp_value(uint32_t dre_gain, int32_t *dc_l, int32_t *dc_r)
{
    if (current_driver != NULL) {
        current_driver->aud_dc_calib_get_fixed_comp_value(dre_gain, dc_l, dc_r);
    }
}

#ifdef AUDIO_ANA_DC_RANGE_SEL
static void analog_aud_dc_calib_ana_dc_range_sel(void)
{
    uint16_t val;
    // improve ana_dc conpensation accuracy(max ana_dc_val conpensat 1.6mv)
    analog_read(ANA_REG_11, &val);
    val |= REG_CODEC_TX_OC_PATH;
    analog_write(ANA_REG_11, val);
}
#endif

bool analog1700_aud_dc_calib_get_large_ana_dc_value(int16_t *ana_dc, int cur_dig_dc, int tgt_dig_dc,
    int chan, bool init)
{
#define DAC_LARGE_ANA_DC_WEIGHT_INIT_R (0x0)
#define DAC_LARGE_ANA_DC_WEIGHT_INIT_L (0x20)  //DC=230uv
#define DAC_LARGE_ANA_DC_WEIGHT_STEP   (0x10)  //DC=100uv
#define DAC_DIG_DC_THRES_MIN    (3000)

    bool success = false;
    int16_t dc;
    int comp_dig_dc;
    if (!ana_dc) {
        return success;
    }
    comp_dig_dc = tgt_dig_dc - cur_dig_dc;
    if (init) {
        if (chan == 0) {
            *ana_dc = DAC_LARGE_ANA_DC_WEIGHT_INIT_L;
        } else {
            *ana_dc = DAC_LARGE_ANA_DC_WEIGHT_INIT_R;
        }

        dc = ABS(*ana_dc);
        if (comp_dig_dc > 0) {
            dc = -dc;
        }
        *ana_dc = dc;
    } else {
        if (ABS(comp_dig_dc) >= DAC_DIG_DC_THRES_MIN) {
            success = true;
        } else {
            dc = ABS(*ana_dc);
            dc += DAC_LARGE_ANA_DC_WEIGHT_STEP;
            if (comp_dig_dc > 0) {
                dc = -dc;
            }
            *ana_dc = dc;
        }
    }
    return success;
}

bool analog_aud_dc_calib_get_large_ana_dc_value(int16_t *ana_dc, int cur_dig_dc, int tgt_dig_dc,
    int chan, bool init)
{
    if (current_driver != NULL) {
        return current_driver->aud_dc_calib_get_large_ana_dc_value(ana_dc, cur_dig_dc, tgt_dig_dc, chan, init);
    }
    return 0;
}

static void analog1700_aud_dc_calib_enable(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_0A, &val);
    if (en) {
        val |= REG_CODEC_TX_EAR_OFFEN;
    } else {
        val &= ~REG_CODEC_TX_EAR_OFFEN;
    }
    analog_write(ANA_REG_0A, val);
}

void analog_aud_dc_calib_enable(bool en)
{
    if (current_driver != NULL) {
        if (GET_BITFIELD(codec_dac_dev, PMU_CODEC_DAC)) {
            current_driver->aud_dc_calib_enable(en);
        }
    }
}

void analog_aud_dac_dc_auto_calib_enable(void)
{
    if (current_driver != NULL) {
        current_driver->aud_dac_dc_auto_calib_enable();
    }
}

void analog_aud_dac_dc_auto_calib_disable(void)
{
    if (current_driver != NULL) {
        current_driver->aud_dac_dc_auto_calib_disable();
    }
}

void analog_aud_dac_dc_auto_calib_set_mode(enum ANA_DAC_DC_CALIB_MODE_T mode)
{
    if (current_driver != NULL) {
        current_driver->aud_dac_dc_auto_calib_set_mode(mode);
    }
}

static void analog_aud_vcodec_enable(enum ANA_CODEC_USER_T user, bool en)
{
    uint32_t lock;
    bool set = false;

    lock = int_lock();
    if (en) {
        if (vcodec_map == 0) {
            set = true;
        }
        vcodec_map |= user;
    } else {
        vcodec_map &= ~user;
        if (vcodec_map == 0) {
            set = true;
        }
    }
    int_unlock(lock);

    if (set) {
        pmu_codec_config(!!vcodec_map);
    }
}

static void analog_aud_enable_common_internal(enum ANA_CODEC_USER_T user, bool en)
{
#ifdef SPLIT_VMEM_VMEM2
    enum PMU_CHIP_TYPE_T pmu_type = pmu_get_chip_type();

    if (pmu_type == PMU_CHIP_TYPE_1805 || pmu_type == PMU_CHIP_TYPE_1806) {
        return;
    }
#endif

    uint32_t lock;
    bool set = false;
    bool vcm_en = false;
    bool xtal_buf = false;
#ifndef SIMU
    bool lpf_delay = false;
#endif

    lock = int_lock();
    if (en) {
        if (codec_common_map == 0) {
            set = true;
        }
        codec_common_map |= user;
    } else {
        codec_common_map &= ~user;
        if (codec_common_map == 0) {
            set = true;
        }
    }
    int_unlock(lock);

    if (set) {
        if (codec_common_map) {
            vcm_en = true;
            xtal_buf = true;
        } else {
            vcm_en = false;
            xtal_buf = false;
        }
        if (codec_common_map) {
            analog_codec_set_vcm_low_vcm(VCM_LOW_VCM_VAL);
            analog_codec_set_vcm_low_vcm_lp(VCM_LOW_VCM_VAL);
            analog_codec_set_vcm_low_vcm_lpf(VCM_LOW_VCM_VAL);
            analog_codec_vcm_enable_lpf(false);
            analog_codec_lp_vcm(false);
            // RTOS application startup time is long enougth for VCM charging
#if !(defined(VCM_ON) && defined(RTOS)) || defined(RC_CLK_ENABLE)
            // VCM fully stable time is about 60ms/1.95V or 150ms/1.7V
            // Quick startup:
            // 1) Disable VCM LPF and target to a higher voltage than the required one
            // 2) Wait for a short time when VCM is in quick charge (high voltage)
            // 3) Enable VCM LPF and target to the required VCM LPF voltage
            analog_vcm_enable(ANA_VCM_USER_CODEC);
#ifndef SIMU
            osDelay(10);
            lpf_delay = true;
#endif
#endif // !(VCM_ON && RTOS)
        }
        if (vcm_en) {
            analog_vcm_enable(ANA_VCM_USER_CODEC);
        } else {
            analog_vcm_disable(ANA_VCM_USER_CODEC);
        }
        pmu_codec_clock_buf_config(xtal_buf);
        analog_codec_vcm_enable_lpf(true);
#ifndef SIMU
        if (lpf_delay) {
            osDelay(100);
        }
#endif
    }
}

static void analog_aud_enable_codec_common(enum ANA_CODEC_USER_T user, bool en)
{
#ifndef VCM_ON
    analog_aud_enable_common_internal(user, en);
#endif
}

static void analog_aud_enable_adda_common(enum ANA_CODEC_USER_T user, bool en)
{
    uint32_t lock;
    uint16_t reg05_val;
    bool set = false;
    bool en_bias = false;

    lock = int_lock();
    if (en) {
        if (adda_common_map == 0) {
            set = true;
        }
        adda_common_map |= user;
    } else {
        adda_common_map &= ~user;
        if (adda_common_map == 0) {
            set = true;
        }
    }
    int_unlock(lock);

    if (set) {
        /* bypass or pu tx regulator */
        analog_read(ANA_REG_05, &reg05_val);
        if (adda_common_map) {
            reg05_val |= REG_BYPASS_TX_REGULATOR;
            en_bias = true;
        } else {
            reg05_val &= ~REG_BYPASS_TX_REGULATOR;
            en_bias = false;
        }
        analog_codec_enable_bias(en_bias);

#if defined(CODEC_TX_PEAK_DETECT)
        analog_codec_enable_vcm_buffer(!!adda_common_map);
#endif
        analog_write(ANA_REG_05, reg05_val);
    }
}

static void analog_aud_enable_vmic(enum ANA_CODEC_USER_T user, uint32_t dev, bool en)
{
    uint32_t lock;
    enum ANA_CODEC_USER_T old_map;
    bool set = false;
    bool global_update = false;
    int i;
    uint32_t pmu_map = 0;

    lock = int_lock();

    dev = pmu_codec_mic_bias_remap(dev);

    for (i = 0; i < MAX_VMIC_CH_NUM; i++) {
        if ((dev & (AUD_VMIC_MAP_VMIC1 << i)) == 0) {
            continue;
        }
        set = false;
        if (en) {
            if (vmic_map[i] == 0) {
                set = true;
            }
            vmic_map[i] |= user;
        } else {
            old_map = vmic_map[i];
            vmic_map[i] &= ~user;
            if (old_map != 0 && vmic_map[i] == 0) {
                set = true;
            }
        }

        if (set) {
            pmu_map |= (AUD_VMIC_MAP_VMIC1 << i);
            global_update = true;
        }
    }

    int_unlock(lock);

    if (global_update) {
        pmu_codec_mic_bias_noremap_enable(pmu_map, en);
#ifdef VOICE_DETECTOR_EN
        pmu_codec_mic_bias_noremap_lowpower_mode(pmu_map, en);
#endif
        if (pmu_map) {
            osDelay(1);
        }
    }
}

uint32_t analog_aud_get_max_dre_gain(void)
{
    // From REG_CODEC_TX_EAR_DRE_GAIN_L
    return 0x10;
}

int analog_reset(void)
{
    return 0;
}

#ifdef CODEC_LOW_POWER_DAC
static void analog_codec_low_power_dac(void)
{
    uint16_t val;
    val = REG_CODEC_TX_EAR_COMP2_L(0x80) | REG_CODEC_TX_EAR_COMP1_L(0x18);
    analog_write(ANA_REG_08, val);

    analog_read(ANA_REG_1D, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_ST1_LP_L, 3);
    analog_write(ANA_REG_1D, val);
}
#endif

void analog_open(void)
{
    uint16_t val;

    analog_read(ANA_REG_23, &val);
    val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL, 0x8);
    val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL_TX, 0x2);
    // val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL_VOICE, 0x8);
    analog_write(ANA_REG_23, val);

    val = RESERVED_DIG_32;
    analog_write(ANA_REG_04, val);

    analog_read(ANA_REG_23, &val);
    val = SET_BITFIELD(val, REG_CODEC_BUF_LOWVCM, 0x4);
    analog_write(ANA_REG_23, val);

    val = REG_TX_REGULATOR_BIT(8);
#ifdef CODEC_TX_PEAK_DETECT
    val |= REG_CODEC_TX_PEAK_NL_EN | REG_CODEC_TX_PEAK_PL_EN;
#endif
    analog_write(ANA_REG_06, val);

    val = REG_CODEC_TX_EAR_DRE_GAIN_L(0x10)
#ifdef DAC_DRE_GAIN_DC_UPDATE
        | REG_CODEC_TX_EAR_DRE_GAIN_L_UPDATE
#endif
        | REG_CODEC_TX_DAC_VREF_L(5);
    analog_write(ANA_REG_07, val);

    val = REG_CODEC_TX_EAR_COMP2_L(0x80) | REG_CODEC_TX_EAR_COMP1_L(0x1b);
    analog_write(ANA_REG_08, val);

    val = REG_CODEC_TX_EAR_LOWGAINL(3);
    analog_write(ANA_REG_09, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_L(1) | REG_CODEC_TX_EAR_SOFTSTART(0x8)
         | REG_CODEC_TX_EAR_DR_ST_L(3);
    analog_write(ANA_REG_0C, val);

    val = REG_CODEC_DAC_CLK_EDGE_SEL | REG_CODEC_TX_EAR_GAIN_TMP;
    analog_write(ANA_REG_0D, val);

    val = REG_CODEC_TX_EAR_VCM_L(7)
        | REG_CODEC_TX_OUTPUT_L_LP_DR;
    // DAC dre gain select dig ctrl mode
    val |= DRE_GAIN_SEL_L;
    analog_write(ANA_REG_0E, val);

    val = REG_CODEC_TX_VREFBUF_LP(7) | REG_CODEC_TX_VREF_RZ;
    analog_write(ANA_REG_11, val);

    val = REG_CODEC_DAC_LOWGAIN(1) | REG_CODEC_TX_VREFBUF_CSEL_L(0) | REG_CODEC_CLKMUX_VREFGEN_EN
        | REG_CODEC_TX_REG_LP(1) | REG_CODEC_TX_OCP_SEL_L(3);
    analog_write(ANA_REG_1A, val);

    val = REG_CODEC_TX_ST2_LP_L(2) | REG_CODEC_TX_EAR_ST1_LP_L(0);
    analog_write(ANA_REG_1D, val);

    analog_aud_ext_driver_init();
    // DAC dre dc select ana ctrl mode
    analog_aud_dre_dc_sel(true);
    // enbale ana dc composition
    analog1700_aud_dc_calib_enable(true);

#ifdef AUDIO_ANA_DC_RANGE_SEL
    analog_aud_dc_calib_ana_dc_range_sel();
#endif

#ifdef CODEC_TX_ZERO_CROSSING_EN_GAIN
    val = REG_PU_ZERO_DET_L | REG_PU_ZERO_DET_R | REG_ZERO_DETECT_CHANGE;
    analog_write(ANA_REG_11, val);
#endif

#ifdef VCM_ON
    if (!pmu_codec_vcm_on() && vcm_pmu_only) {
        ASSERT(false, "%s Invalid VCM config!", __func__);
    }
    analog_aud_enable_common_internal(ANA_CODEC_USER_DAC, true);
#endif

#ifdef CODEC_LOW_POWER_DAC
    analog_codec_low_power_dac();
#endif

    set_codec_dac_dev();

    if (current_driver != NULL) {
        current_driver->open();
    }

#ifdef RC_CLK_ENABLE
#ifndef VCM_ON
#error "RC_CLK_ENABLE should work with VCM_ON"
#endif
    rc_clock_enable();
#endif
#ifdef CAPSENSOR_ENABLE
    uint32_t pmu_type = pmu_get_chip_type();
    if (pmu_type != PMU_CHIP_TYPE_1809) {
        ASSERT(false, "pmu:%d no capsensor!", pmu_type);
    }
#endif
}

static void analog1700_sleep(void)
{
#ifndef VCM_ON
    if (codec_common_map)
#endif
    {
        analog_codec_lp_vcm(true);
    }
}

void analog_sleep(void)
{
    if (current_driver != NULL) {
        current_driver->sleep();
    }
    analog1700_sleep();
}

static void analog1700_wakeup(void)
{
#ifndef VCM_ON
    if (codec_common_map)
#endif
    {
        analog_codec_lp_vcm(false);
    }
}

void analog_wakeup(void)
{
    if (current_driver != NULL) {
        current_driver->wakeup();
    }
    analog1700_wakeup();
}

void analog_aud_codec_anc_enable(enum ANC_TYPE_T type, bool en)
{
    enum ANA_CODEC_USER_T user;
    enum AUD_CHANNEL_MAP_T ch_map;

    user = (enum ANA_CODEC_USER_T)0;
    ch_map = (enum AUD_CHANNEL_MAP_T)0;
#if defined(ANC_FF_MIC_CH_L) || defined(ANC_FF_MIC_CH_R)
    if (type & ANC_FEEDFORWARD) {
        user |= ANA_CODEC_USER_ANC_FF;
        ch_map |= ANC_FF_MIC_CH_L | ANC_FF_MIC_CH_R;
    }
#endif
#if defined(ANC_FB_MIC_CH_L) || defined(ANC_FB_MIC_CH_R)
    if (type & ANC_FEEDBACK) {
        user |= ANA_CODEC_USER_ANC_FB;
        ch_map |= ANC_FB_MIC_CH_L | ANC_FB_MIC_CH_R;
    }
#endif
#if defined(ANC_TT_MIC_CH_L) || defined(ANC_TT_MIC_CH_R)
    if (type & ANC_TALKTHRU) {
        user |= ANA_CODEC_USER_ANC_TT;
        ch_map |= ANC_TT_MIC_CH_L | ANC_TT_MIC_CH_R;
    }
#endif

    if (current_driver != NULL) {
        current_driver->aud_codec_anc_enable(user, type, ch_map, en);
    } else {
        analog_aud_enable_vmic(user, ANC_VMIC_CFG, en);
    }
}

void analog_aud_codec_anc_boost(bool en)
{
}

void analog_aud_mickey_enable(bool en)
{
    if (current_driver != NULL) {
        current_driver->aud_mickey_enable(en);
    } else {
        analog_aud_enable_vmic(ANA_CODEC_USER_MICKEY, CFG_HW_AUD_MICKEY_DEV, en);
    }
}

void analog_aud_codec_adc_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    dev = hal_codec_get_input_path_cfg(input_path);

    if (current_driver != NULL) {
        current_driver->aud_codec_adc_enable(ANA_CODEC_USER_ADC, input_path, ch_map, en);
    } else {
        analog_aud_enable_vmic(ANA_CODEC_USER_ADC, dev, en);
    }
}

void analog_aud_codec_adc2_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    dev = hal_codec_get_input_path_cfg(input_path);

    if (current_driver != NULL) {
        current_driver->aud_codec_adc_enable(ANA_CODEC_USER_ADC2, input_path, ch_map, en);
    } else {
        analog_aud_enable_vmic(ANA_CODEC_USER_ADC2, dev, en);
    }
}

void analog_aud_codec_adc3_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    dev = hal_codec_get_input_path_cfg(input_path);

    if (current_driver != NULL) {
        current_driver->aud_codec_adc_enable(ANA_CODEC_USER_ADC3, input_path, ch_map, en);
    } else {
        analog_aud_enable_vmic(ANA_CODEC_USER_ADC3, dev, en);
    }
}

static void analog_aud_codec_config_speaker(void)
{
    bool en;

    if (ana_spk_req && !ana_spk_muted) {
        en = true;
    } else {
        en = false;
    }

    if (ana_spk_enabled != en) {
        ana_spk_enabled = en;
        if (en) {
            analog_aud_enable_dac_pa(GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC));
        } else {
            analog_aud_enable_dac_pa(0);
        }
    }
}

static void analog1700_aud_codec_speaker_enable(bool en)
{
    ana_spk_req = en;
    analog_aud_codec_config_speaker();
}

void analog_aud_codec_speaker_enable(bool en)
{
    if (current_driver != NULL) {
        if (GET_BITFIELD(codec_dac_dev, PMU_CODEC_DAC)) {
            current_driver->aud_codec_speaker_enable(en);
        }
    }
    if (CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV & GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC)) {
        analog1700_aud_codec_speaker_enable(en);
    }
}

static void analog1700_aud_codec_dac_enable(bool en)
{
    if (en) {
        analog_aud_enable_codec_common(ANA_CODEC_USER_DAC, true);
        analog_aud_enable_adda_common(ANA_CODEC_USER_DAC, true);
        pmu_codec_hppa_enable(1);
        analog_aud_enable_dac(GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC));
#if !defined(AUDIO_OUTPUT_DC_CALIB_ANA) && !defined(AUDIO_OUTPUT_DC_CALIB)
        osDelay(1);
        analog1700_aud_codec_speaker_enable(true);
#endif
    } else {
#if !defined(AUDIO_OUTPUT_DC_CALIB_ANA) && !defined(AUDIO_OUTPUT_DC_CALIB)
        analog1700_aud_codec_speaker_enable(false);
        osDelay(1);
#endif
        analog_aud_enable_dac(0);
        pmu_codec_hppa_enable(0);
        analog_aud_enable_adda_common(ANA_CODEC_USER_DAC, false);
        analog_aud_enable_codec_common(ANA_CODEC_USER_DAC, false);
    }
}

void analog_aud_codec_dac_enable(bool en)
{
    if (current_driver != NULL) {
        if (GET_BITFIELD(codec_dac_dev, PMU_CODEC_DAC)) {
            current_driver->aud_codec_dac_enable(en);
        }
    }
    if (CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV & GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC)) {
        analog1700_aud_codec_dac_enable(en);
    }
}

static void analog1700_aud_codec_open(void)
{
    analog_aud_vcodec_enable(ANA_CODEC_USER_CODEC, true);
}

void analog_aud_codec_open(void)
{
    if (current_driver != NULL) {
        if (GET_BITFIELD(codec_dac_dev, PMU_CODEC_DAC)) {
            current_driver->aud_codec_open();
        }
    }
    if (CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV & GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC)) {
        analog1700_aud_codec_open();
    }
}

static void analog1700_aud_codec_close(void)
{
    analog1700_aud_codec_speaker_enable(false);
    osDelay(1);
    analog1700_aud_codec_dac_enable(false);

    analog_aud_vcodec_enable(ANA_CODEC_USER_CODEC, false);
}

void analog_aud_codec_close(void)
{
    if (current_driver != NULL) {
        if (GET_BITFIELD(codec_dac_dev, PMU_CODEC_DAC)) {
            current_driver->aud_codec_close();
        }
    }
    if (CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV & GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC)) {
        analog1700_aud_codec_close();
    }
}

static void analog1700_aud_codec_mute(void)
{
#ifndef AUDIO_OUTPUT_DC_CALIB
    //analog_codec_tx_pa_gain_sel(0);
#endif

    ana_spk_muted = true;
    analog_aud_codec_config_speaker();
}

void analog_aud_codec_mute(void)
{
    if (current_driver != NULL) {
        if (GET_BITFIELD(codec_dac_dev, PMU_CODEC_DAC)) {
            current_driver->aud_codec_mute();
        }
    }
    analog1700_aud_codec_mute();
}

static void analog1700_aud_codec_nomute(void)
{
    ana_spk_muted = false;
    analog_aud_codec_config_speaker();

#ifndef AUDIO_OUTPUT_DC_CALIB
    //analog_aud_set_dac_gain(dac_gain);
#endif
}

void analog_aud_codec_nomute(void)
{
    if (current_driver != NULL) {
        if (GET_BITFIELD(codec_dac_dev, PMU_CODEC_DAC)) {
            current_driver->aud_codec_nomute();
        }
    }
    analog1700_aud_codec_nomute();
}

int analog_debug_config_audio_output(bool diff)
{
    return 0;
}

int analog1700_debug_config_codec(uint16_t mv)
{
#ifdef ANC_PROD_TEST
    int ret;

    ret = pmu_debug_config_codec(mv);
    if (ret) {
        return ret;
    }

    vcodec_mv = mv;
#endif
    return 0;
}

int analog_debug_config_codec(uint16_t mv)
{
    if (current_driver != NULL) {
        current_driver->debug_config_codec(mv);
    }
    return 0;
}

int analog_debug_config_low_power_adc(bool enable)
{
    return 0;
}

void analog_debug_config_anc_calib_mode(bool enable)
{
    anc_calib_mode = enable;
}

bool analog_debug_get_anc_calib_mode(void)
{
    return anc_calib_mode;
}

int analog_debug_config_vad_mic(bool enable)
{
    return 0;
}

#if 1//def RPC_DEBUG_EN
#define RPC_DBG TRACE
#else
#define RPC_DBG(...) do{}while(0)
#endif

static void analog1700_rpcsvr_freq_pll_config(uint32_t freq, uint32_t div)
{
    RPC_DBG(1, "%s: freq=%d, div=%d", __func__, freq, div);
    analog_aud_freq_pll_config(freq, div);
}

void analog_rpcsvr_freq_pll_config(uint32_t freq, uint32_t div)
{
    analog1700_rpcsvr_freq_pll_config(freq, div);
}

static void analog1700_rpcsvr_osc_clk_enable(bool en)
{
    RPC_DBG(1, "%s: en=%d", __func__, en);
    rpcsvr_osc_enable = en;
    analog_aud_osc_clk_enable(en);
}

void analog_rpcsvr_osc_clk_enable(bool en)
{
    if (current_driver != NULL) {
        current_driver->rpcsvr_osc_clk_enable(en);
    }
    analog1700_rpcsvr_osc_clk_enable(en);
}

static void analog1700_rpcsvr_codec_open(bool en)
{
    RPC_DBG(1, "%s: en=%d", __func__, en);
    analog_aud_vcodec_enable(ANA_CODEC_USER_VAD, en);
}

void analog_rpcsvr_codec_open(bool en)
{
    if (current_driver != NULL) {
        current_driver->rpcsvr_codec_open(en);
    }
    analog1700_rpcsvr_codec_open(en);
}

void analog_rpcsvr_codec_adc_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    dev = hal_codec_get_input_path_cfg(input_path);

    if (current_driver != NULL) {
        current_driver->rpcsvr_codec_adc_enable(input_path, ch_map, en);
    } else {
        analog_aud_enable_vmic(ANA_CODEC_USER_RPCSVR_ADC, dev, en);
    }
}

void analog_rpcsvr_vad_enable(enum AUD_VAD_TYPE_T type, bool en)
{
    RPC_DBG(1, "%s: type=%d, en=%d", __func__, type, en);
}

void analog_rpcsvr_vad_adc_enable(bool en)
{
    RPC_DBG(1, "%s: en=%d", __func__, en);
}

void analog_vcm_pmu_only(bool enable)
{
    vcm_pmu_only = enable;
}

void analog_vcm_enable(enum ANA_VCM_USER_T user)
{
    uint32_t lock;
    uint16_t val;

    lock = int_lock();
    if (vcm_map == 0) {
        pmu_codec_vcm_enable(true);
        if (!vcm_pmu_only) {
            analog_read(ANA_REG_22, &val);
            val |= REG_CODEC_EN_VCM;
            analog_write(ANA_REG_22, val);
        }
    }
    vcm_map |= user;
    int_unlock(lock);
}

void analog_vcm_disable(enum ANA_VCM_USER_T user)
{
    uint32_t lock;
    uint16_t val;

    lock = int_lock();
    if (vcm_map == user) {
        pmu_codec_vcm_enable(false);
        if (!vcm_pmu_only) {
            analog_read(ANA_REG_22, &val);
            val &= ~REG_CODEC_EN_VCM;
            analog_write(ANA_REG_22, val);
        }
    }
    vcm_map &= ~user;
    int_unlock(lock);
}

void analog_codec_lp_vcm(bool en)
{
    uint16_t val;

    pmu_codec_lp_vcm(en);
    if (!vcm_pmu_only) {
        analog_read(ANA_REG_22, &val);
        if (en) {
            val |= REG_CODEC_LP_VCM;
        } else {
            val &= ~REG_CODEC_LP_VCM;
        }
        analog_write(ANA_REG_22, val);
    }
}

void analog_codec_vcm_enable_lpf(bool en)
{
    uint16_t val;

    pmu_codec_vcm_enable_lpf(en);
    if (!vcm_pmu_only) {
        analog_read(ANA_REG_22, &val);
        if (en) {
            val |= REG_CODEC_VCM_EN_LPF;
        } else {
            val &= ~REG_CODEC_VCM_EN_LPF;
        }
        analog_write(ANA_REG_22, val);
    }
}

void analog_codec_set_vcm_low_vcm_lp(uint16_t v)
{
    uint16_t val;

    pmu_codec_set_vcm_low_vcm_lp(v);
    if (!vcm_pmu_only) {
        analog_read(ANA_REG_24, &val);
        val = SET_BITFIELD(val, REG_CODEC_VCM_LOW_VCM_LP, v);
        analog_write(ANA_REG_24, val);
    }
}

void analog_codec_set_vcm_low_vcm_lpf(uint16_t v)
{
    uint16_t val;

    pmu_codec_set_vcm_low_vcm_lpf(v);
    if (!vcm_pmu_only) {
        analog_read(ANA_REG_24, &val);
        val = SET_BITFIELD(val, REG_CODEC_VCM_LOW_VCM_LPF, v);
        analog_write(ANA_REG_24, val);
    }
}

void analog_codec_set_vcm_low_vcm(uint16_t v)
{
    uint16_t val;

    pmu_codec_set_vcm_low_vcm(v);
    if (!vcm_pmu_only) {
        analog_read(ANA_REG_24, &val);
        val = SET_BITFIELD(val, REG_CODEC_VCM_LOW_VCM, v);
        analog_write(ANA_REG_24, val);
    }
}

// DAC dc calib use comp
void analog_aud_dre_dc_sel(bool en)
{
    uint16_t val;
    analog_read(ANA_REG_1A, &val);
    if (en) {
        val |= ANADRE_DC_SEL;
    } else {
        val &= ~ANADRE_DC_SEL;
    }
    analog_write(ANA_REG_1A, val);
}

void analog_aud_dc_calib_set_dre_ana_dc(uint32_t offs, uint16_t dc_offs_l, uint16_t dc_offs_r)
{
    uint16_t val;
    uint16_t chip_val = 0;

    TRACE(0, "set_dre_ana_dc offs = %d, dc_offs_l = 0x%x, dc_offs_r = 0x%x", offs, dc_offs_l, dc_offs_r);
    if(codec_dac_dev & MCU_CODEC_DAC_R) {
        chip_val = dc_offs_r;
    } else if(codec_dac_dev & MCU_CODEC_DAC_L) {
        chip_val = dc_offs_l;
    }
    analog_read(ANA_REG_16 + (uint16_t)offs, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL_1, chip_val);
    analog_write(ANA_REG_16 + (uint16_t)offs, val);
}

static void analog_aud_codec_set_dre_gain(uint16_t gain_val_l)
{
    uint16_t val;

    analog_read(ANA_REG_07, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_DRE_GAIN_L, gain_val_l);
    analog_write(ANA_REG_07, val);
}

static void analog_aud_codec_comp_enable(bool on)
{
    uint16_t val;

    analog_codec_enable_vcm_buffer(on);

    // dac analog enable default mute
    analog1700_aud_codec_dac_enable(on);
    if (on) {
        analog_aud_enable_dac(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
        osDelay(200);
        analog_aud_enable_dac_pa(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    } else {
        analog_aud_enable_dac_pa(0);
        analog_aud_enable_dac(0);
    }

    // dre_gain_sel ctrl
    analog_read(ANA_REG_0E, &val);
    if(on) {
        val &= ~DRE_GAIN_SEL_L;
    } else {
        val |= DRE_GAIN_SEL_L;
    }
    analog_write(ANA_REG_0E, val);

    // comparator enable
    analog_read(ANA_REG_20, &val);
    if(on) {
        val |= REG_CODEC_COMP_EN;
    } else {
        val &= ~REG_CODEC_COMP_EN;
    }
    analog_write(ANA_REG_20, val);

    // comparator clock enable
    analog_read(ANA_REG_20, &val);
    if(on) {
        val |= REG_DC_CLK_SEL_OSC;
    } else {
        val &= ~REG_DC_CLK_SEL_OSC;
    }
    analog_write(ANA_REG_20, val);

    // comparator clock gate
    analog_read(ANA_REG_25, &val);
    if(on) {
        val |= REG_CLK_OSC_GATE_EN;
    } else {
        val &= ~REG_CLK_OSC_GATE_EN;
    }
    analog_write(ANA_REG_25, val);

    // comparator speed
    analog_read(ANA_REG_21, &val);
    val = SET_BITFIELD(val, REG_CODEC_COMP_CNT, CODEC_COMP_DIV);
    analog_write(ANA_REG_21, val);

    // comparator IBSLE
    analog_read(ANA_REG_20, &val);
    val = SET_BITFIELD(val, REG_CODEC_COMP_IBSEL, 0xf);
    analog_write(ANA_REG_20, val);
}

static void analog_aud_codec_get_comp_vop(bool *comp_vop)
{
    uint16_t val;
    uint16_t pos = 0, neg = 0;
    for (int i = COMP_VAL_GET_SUM_CNT; i > 0; i--) {
        analog_read(ANA_REG_20, &val);
        val |= REG_CODEC_COMP_GEN_PULSE;
        analog_write(ANA_REG_20, val);
        osDelay(1);

        analog_read(ANA_REG_20, &val);
        *comp_vop = !!(val & REG_CODEC_COMP_VOP);
        if (*comp_vop) {
            pos++;
        } else {
            neg++;
        }
    }

    if (pos > neg) {
        *comp_vop = true;
    } else {
        *comp_vop = false;
    }
}

void analog_aud_dac_dc_do_calib(uint32_t *ana_dc_offset_l, uint32_t *ana_dc_offset_r)
{
#define ANA_DC_SIGN_BIT             (13)
#define ANA_DC_REG_MSB_POS          (12)
#define ANA_DC_REG_BIT_MAX_WIGHT    (8) //BIT 12: x256(1<<8)

    uint16_t regval_l = 0, regval_r = 0;
    int16_t wight_val_l = 0;
    bool sign, comp_vop;
    int16_t wight_a = -511; //(a, b) = (-0x1ff, 0x1ff)
    int16_t wight_b = 511;

    // set ana dc wight = 511
    regval_l = analog_aud_dac_dc_diff_to_val(wight_b);
    analog1700_aud_dc_calib_set_value(regval_l, 0);
    osDelay(1);

    // get first sign
    analog_aud_codec_get_comp_vop(&comp_vop);
    sign = comp_vop;
    for (int i = ANA_DC_REG_BIT_MAX_WIGHT; i + 1 >= 0; i--) {
        wight_val_l = (wight_a + wight_b)/2;
        TRACE(0,"wight_val_l = %d", wight_val_l);
        regval_l = analog_aud_dac_dc_diff_to_val(wight_val_l);
        analog1700_aud_dc_calib_set_value(regval_l, regval_r);
        osDelay(1);

        analog_aud_codec_get_comp_vop(&comp_vop);
        TRACE(0,"regval_l = 0x%x, regval_r = 0x%x comp_vop = %d", regval_l, regval_r, comp_vop);
        if (comp_vop == sign) {
            wight_b = wight_val_l;
        } else {
            wight_a = wight_val_l;
        }

        TRACE(0,"wight_a = %d, wight_b = %d ", wight_a, wight_b);
    }

    analog1700_aud_dc_calib_set_value(0, 0);
    regval_l = analog_aud_dac_dc_diff_to_val((wight_a + wight_b)/2);
    *ana_dc_offset_l = regval_l;
}

int analog_aud_comparator_calib_dac_dc(void)
{
    uint32_t ana_dc_l = 0, ana_dc_r = 0;
    uint32_t num;
    int i;
    int ret = 0;
    struct HAL_CODEC_DAC_DRE_CALIB_CFG_T *cfg, *comp_calib_cfg;

    if (GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC) == 0) {
        TRACE(1, "%s: codec_dac_dev=%x should not calib 1700 dac", __func__, codec_dac_dev);
        goto _exit0;
    }

    // clk enable
    analog1700_aud_osc_clk_enable(true);

    // dac mute
    analog_aud_codec_comp_enable(true);
    osDelay(200);

    // enbale ana dc composition
    analog1700_aud_dc_calib_enable(true);

    // disable ana dre sel
    analog_aud_dre_dc_sel(false);

    hal_codec_dac_dre_init_calib_cfg();
    comp_calib_cfg = hal_codec_dac_dre_get_calib_cfg(&num);
    if (comp_calib_cfg == NULL || num == 0) {
        TRACE(1, "%s: invalid calib_cfg=%x or num=%d", __func__, (int)comp_calib_cfg, num);
        ret = -1;
        goto _exit0;
    }

    for (i = 0, cfg = comp_calib_cfg; i < num; i++, cfg++) {
        // set ana gain step
        analog_aud_codec_set_dre_gain(cfg->ana_gain);
        TRACE(0,"cfg->ana_gain = 0x%x", cfg->ana_gain);
        osDelay(1);

        // do calib
        analog_aud_dac_dc_do_calib(&ana_dc_l, &ana_dc_r);
        if (codec_dac_dev & MCU_CODEC_DAC_L) {
            cfg->ana_dc_l = (uint16_t)ana_dc_l;
            cfg->valid |= DAC_DC_SET_VALID_CH(1<<0);
        }
        if (codec_dac_dev & MCU_CODEC_DAC_R) {
            cfg->ana_dc_r = (uint16_t)ana_dc_l;
            cfg->valid |= DAC_DC_SET_VALID_CH(1<<1);
        }
        analog1700_aud_dc_calib_set_value(0, 0);
        TRACE(0,"ana_dc_l=0x%x, ana_dc_r=0x%x", ana_dc_l, ana_dc_r);

        // cfg->valid |= DAC_DC_SET_VALID_CH(1<<1);
    }

    // ana_dc_calib_check_valid();
    for (i = 0, cfg = comp_calib_cfg; i < num; i++, cfg++) {
        float gain_comp_l;

        if (i == 0) {
            gain_comp_l = 1;
        } else {
            gain_comp_l = 11;
        }
        if (codec_dac_dev & MCU_CODEC_DAC_L) {
            cfg->dc_l = 0;
            cfg->gain_l = gain_comp_l;
            cfg->valid |= DAC_DC_SET_VALID_CH(1<<2);
        }
        if (codec_dac_dev & MCU_CODEC_DAC_R) {
            cfg->dc_r = 0;
            cfg->gain_r = gain_comp_l;
            cfg->valid |= DAC_DC_SET_VALID_CH(1<<3);
        }
        // cfg->valid |= DAC_DC_SET_VALID_CH(1<<3);
        TRACE(1, "AUTO CALIB DAC GAIN: ana_gain=%d, L*1000=%d ",
            cfg->ana_gain, (int)(gain_comp_l*1000));
    }
    // ana_dc_calib_get_dig_gain();

_exit0:
    // enable ana dre sel
    analog_aud_dre_dc_sel(true);

    // close dac
    analog_aud_codec_comp_enable(false);

    // clk disable
    analog1700_aud_osc_clk_enable(false);
    return ret;
}

/* 1700 dac dc calib use sdm1b*/
static void analog_aud_codec_sdm1b_enable(bool on)
{
    uint16_t val = 0;

    analog_codec_enable_vcm_buffer(on);

    // dac analog enable default mute
    analog1700_aud_codec_dac_enable(on);
    if (on) {
        analog_aud_enable_dac(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
        osDelay(200);
        analog_aud_enable_dac_pa(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);

        // dre_gain_sel ctrl
        analog_read(ANA_REG_0E, &val);
        val &= ~DRE_GAIN_SEL_L;
        analog_write(ANA_REG_0E, val);

        // sdm1b enable
        val = REG_SDM1B_RSTB | REG_SDM1B_EN;
        analog_write(ANA_REG_30, val);

        val = REG_SDM1B_SOFT_RESETN | REG_CLK_SDM1B_GATE_EN;
        analog_write(ANA_REG_31, val);

        val = SDM1B_DOWN_SEL(4) | SDM1B_ENABLE;
        analog_write(ANA_REG_32, val);

        val = SDM1B_SINC3_DSR | SDM1B_SINC2_DSR(3) | SDM1B_SINC1_DSR(3) | SDM1B_SINC3_CAS(3)
            | SDM1B_SINC2_CAS(3) | SDM1B_SINC1_CAS(3);
        analog_write(ANA_REG_3E, val);

        analog_read(ANA_REG_21, &val);
        val = SET_BITFIELD(val, REG_OFFSET_BIT, 0xf);
        analog_write(ANA_REG_21, val);
    } else {
        analog_aud_enable_dac_pa(0);
        analog_aud_enable_dac(0);

        // sdm1b disable
        analog_read(ANA_REG_21, &val);
        val = SET_BITFIELD(val, REG_OFFSET_BIT, 0);
        analog_write(ANA_REG_21, val);

        val = 0;
        analog_write(ANA_REG_30, val);
        analog_write(ANA_REG_31, val);
        analog_write(ANA_REG_32, val);
        analog_write(ANA_REG_3E, val);

        analog_read(ANA_REG_0E, &val);
        val |= DRE_GAIN_SEL_L;
        analog_write(ANA_REG_0E, val);
    }
}

static void analog_aud_codec_get_sdm1b_val(uint32_t *sdm1b_val)
{
    uint16_t val;
    uint16_t sdm1b_15_0, sdm1b_19_16;
    uint32_t sdm1b = 0x7ffff, sdm1b_val_min = 0xfffff, sdm1b_val_max = 0;
    *sdm1b_val = 0;

    for (int i = COMP_VAL_GET_SUM_CNT; i > 0; i--) {
        analog_write(ANA_REG_3F, 0x0);
        val = SDM1B_READ_EN;
        analog_write(ANA_REG_3F, val);
        osDelay(1);

        analog_read(ANA_REG_3D, &sdm1b_19_16);
        analog_read(ANA_REG_3C, &sdm1b_15_0);
        sdm1b = (uint32_t)(sdm1b_19_16 << 16) + sdm1b_15_0;
        if (sdm1b > sdm1b_val_max) {
            sdm1b_val_max = sdm1b;
        }
        if (sdm1b < sdm1b_val_min) {
            sdm1b_val_min = sdm1b;
        }
        *sdm1b_val += sdm1b;

        analog_write(ANA_REG_3F, 0x0);
        osDelay(1);
    }
    *sdm1b_val /= COMP_VAL_GET_SUM_CNT;
    TRACE(0, "[%s] sdm1b_val = 0x%x", __func__, *sdm1b_val);
    TRACE(0, "[%s] sdm1b_val_max = 0x%x, sdm1b_val_min = 0x%x, delta = %d", __func__,
        sdm1b_val_max, sdm1b_val_min, sdm1b_val_max - sdm1b_val_min);
}

static void analog_aud_dac_dc_do_calib_use_sdm1b(uint32_t *ana_dc_offset_l, uint32_t *ana_dc_offset_r)
{
#define ANA_DC_SIGN_BIT             (13)
#define ANA_DC_REG_MSB_POS          (12)
#define ANA_DC_REG_BIT_MAX_WIGHT    (8) //BIT 12: x256(1<<8)
#define DC_DET_GATE    (5)

    int16_t i;
    uint16_t val;
    uint32_t target_dc;
    uint32_t dc_l;
    uint16_t regval_l = 0;
    uint32_t det_gate_l = DC_DET_GATE;
    int ch_l_done = 0;
    int16_t weight_a = -586, weight_b = 586;
    int16_t weight_mid = 0;

    // ADC short
    TRACE(1, "\nsdm1b Adc only\n");
    analog_read(ANA_REG_30, &val);
    val = SET_BITFIELD(val, REG_SDM1B_OFFSET_CAL_S, 0x6);
    analog_write(ANA_REG_30, val);
    osDelay(100);
    analog_aud_codec_get_sdm1b_val(&target_dc);

    // DAC TO ADC
    TRACE(1, "\nsdm1b Dac to Adc\n");
    analog_read(ANA_REG_30, &val);
    val = SET_BITFIELD(val, REG_SDM1B_OFFSET_CAL_S, 0x12);
    analog_write(ANA_REG_30, val);
    analog_aud_codec_get_sdm1b_val(&dc_l);

    // weight_mid = (weight_a + weight_b) / 2;
    // DAC TO ADC
    for (i = ANA_DC_REG_BIT_MAX_WIGHT; i >= 0;) {
        if (ABS(target_dc - dc_l) < det_gate_l) {
            ch_l_done = 1;
            TRACE(1, "[%d]: DONE: comp_val_l=%x", i, weight_mid);
        }
        if (!ch_l_done) {
            weight_mid = (weight_a + weight_b) / 2;
            regval_l = analog_aud_dac_dc_diff_to_val(weight_mid);
            analog1700_aud_dc_calib_set_value(regval_l, 0);
            analog_aud_codec_get_sdm1b_val(&dc_l);
            if (dc_l < target_dc) {
                weight_a = weight_mid;
            } else {
                weight_b = weight_mid;
            }
        }
        TRACE(0, "[%d]: dc_l=0x%x, det_l=%d", i, dc_l, dc_l - target_dc);
        TRACE(0, "[%d, %d]", weight_a, weight_b);
        i--;
    }

    analog1700_aud_dc_calib_set_value(0, 0);
    regval_l = analog_aud_dac_dc_diff_to_val(weight_a);
    *ana_dc_offset_l = regval_l;
}

int analog_aud_sdm1b_calib_dac_dc(void)
{
    uint32_t ana_dc_l = 0, ana_dc_r = 0;
    uint32_t num;
    int i;
    int ret = 0;
    struct HAL_CODEC_DAC_DRE_CALIB_CFG_T *cfg, *comp_calib_cfg;

    if (GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC) == 0) {
        TRACE(0, "%s: codec_dac_dev=%x should not calib 1700 dac", __func__, codec_dac_dev);
        goto _exit0;
    }

    // clk enable
    analog1700_aud_osc_clk_enable(true);

    // dac mute
    analog_aud_codec_sdm1b_enable(true);
    osDelay(200);

    // enbale ana dc composition
    analog1700_aud_dc_calib_enable(true);

    // disable ana dre sel
    analog_aud_dre_dc_sel(false);

    hal_codec_dac_dre_init_calib_cfg();
    comp_calib_cfg = hal_codec_dac_dre_get_calib_cfg(&num);
    if (comp_calib_cfg == NULL || num == 0) {
        TRACE(1, "%s: invalid calib_cfg=%x or num=%d", __func__, (int)comp_calib_cfg, num);
        ret = -1;
        goto _exit0;
    }

    for (i = 0, cfg = comp_calib_cfg; i < num; i++, cfg++) {
        // set ana gain step
        analog_aud_codec_set_dre_gain(cfg->ana_gain);
        TRACE(0,"cfg->ana_gain = 0x%x", cfg->ana_gain);
        osDelay(1);

        // do calib
        analog_aud_dac_dc_do_calib_use_sdm1b(&ana_dc_l, &ana_dc_r);
        if (codec_dac_dev & MCU_CODEC_DAC_L) {
            cfg->ana_dc_l = (uint16_t)ana_dc_l;
            cfg->valid |= DAC_DC_SET_VALID_CH(1 << 0);
        }
        if (codec_dac_dev & MCU_CODEC_DAC_R) {
            cfg->ana_dc_r = (uint16_t)ana_dc_l;
            cfg->valid |= DAC_DC_SET_VALID_CH(1 << 1);
        }
        analog1700_aud_dc_calib_set_value(0, 0);
        TRACE(0,"ana_dc_l=0x%x, ana_dc_r=0x%x", ana_dc_l, ana_dc_r);

        // cfg->valid |= DAC_DC_SET_VALID_CH(1 << 1);
    }

    // ana_dc_calib_check_valid();
    for (i = 0, cfg = comp_calib_cfg; i < num; i++, cfg++) {
        float gain_comp_l;

        if (i == 0) {
            gain_comp_l = 1;
        } else {
            gain_comp_l = 11;
        }
        if (codec_dac_dev & MCU_CODEC_DAC_L) {
            cfg->dc_l = 0;
            cfg->gain_l = gain_comp_l;
            cfg->valid |= DAC_DC_SET_VALID_CH(1 << 2);
        }
        if (codec_dac_dev & MCU_CODEC_DAC_R) {
            cfg->dc_r = 0;
            cfg->gain_r = gain_comp_l;
            cfg->valid |= DAC_DC_SET_VALID_CH(1 << 3);
        }
        // cfg->valid |= DAC_DC_SET_VALID_CH(1 << 3);
        TRACE(1, "AUTO CALIB DAC GAIN: ana_gain = %d, L*1000 = %d ",
            cfg->ana_gain, (int)(gain_comp_l * 1000));
    }
    // ana_dc_calib_get_dig_gain();

_exit0:
    // enable ana dre sel
    analog_aud_dre_dc_sel(true);

    // close dac
    analog_aud_codec_sdm1b_enable(false);

    // clk disable
    analog1700_aud_osc_clk_enable(false);
    return ret;
}

/*1809 hal codec*/
void analog_aud_dac_dc_offset_enable(int32_t dc_l, int32_t dc_r)
{
    if (current_driver != NULL) {
        current_driver->aud_dac_dc_offset_enable(dc_l, dc_r);
    }
}

void analog_aud_set_dac_ana_gain(uint8_t ini_gain, uint8_t gain_offset)
{
    if (current_driver != NULL) {
        current_driver->aud_set_dac_ana_gain(ini_gain, gain_offset);
    }
}

void analog_aud_get_dre_cfg(uint32_t *ini_gain, uint32_t *gain_offs)
{
    if (current_driver != NULL) {
        current_driver->aud_get_dre_cfg(ini_gain, gain_offs);
    }
}

void analog_aud_dac_dre_init(void)
{
    if (current_driver != NULL) {
        current_driver->aud_dac_dre_init();
    }
}

void analog_aud_dac_dre_enable(int32_t dac_dc_l, int32_t dac_dc_r, enum AUD_CHANNEL_MAP_T codec_dac_ch_map)
{
    if (current_driver != NULL) {
        current_driver->aud_dac_dre_enable(dac_dc_l, dac_dc_r, codec_dac_ch_map);
    }
}

void analog_aud_dac_dre_disable(void)
{
    if (current_driver != NULL) {
        current_driver->aud_dac_dre_disable();
    }
}

void analog_aud_adc_dc_auto_calib_enable(enum AUD_CHANNEL_MAP_T ch_map, bool on)
{
    if (pmu_get_chip_type() == PMU_CHIP_TYPE_1809) {
        current_driver->aud_adc_dc_auto_calib_enable(ch_map, on);
    }
}

static void analog_aud_adc_dc_calib_set_step(enum AUD_CHANNEL_MAP_T ch_map, uint16_t step)
{
    if (pmu_get_chip_type() == PMU_CHIP_TYPE_1809) {
        current_driver->aud_adc_dc_calib_set_step(ch_map, step);
    }
}

static void analog_aud_adc_dc_calib_offset_update_enable(enum AUD_CHANNEL_MAP_T ch_map, bool on)
{
    if (pmu_get_chip_type() == PMU_CHIP_TYPE_1809) {
        current_driver->aud_adc_dc_calib_offset_update_enable(ch_map, on);
    }
}

static void analog_aud_adc_dc_calib_offset_update(enum AUD_CHANNEL_MAP_T ch_map, uint16_t value)
{
    if (pmu_get_chip_type() == PMU_CHIP_TYPE_1809) {
        current_driver->aud_adc_dc_calib_offset_update(ch_map, value);
    }
}

void analog_aud_adc_dc_offset_update(enum AUD_CHANNEL_MAP_T ch_map, uint16_t calib_step, uint16_t calib_value)
{
    analog_aud_adc_dc_calib_set_step(ch_map, calib_step);
    analog_aud_adc_dc_calib_offset_update(ch_map, calib_value);
    analog_aud_adc_dc_calib_offset_update_enable(ch_map, true);
}

#ifdef RC_CLK_ENABLE
int analog_rc_clock_calib(void)
{
    int val;
    uint32_t lock;

    lock = int_lock();
    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_RC_CALIB);
    hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
    val = rc_clock_calib();
    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_RC_CALIB);
    int_unlock(lock);

    return val;
}
#endif

void analog_reg_val_print(void)
{
    uint32_t pmu_type = pmu_get_chip_type();
    uint16_t val, reg;
    uint16_t reg_s = 0x0;
    uint16_t reg_e = 0x3f;

    TRACE(0, "%s start", __func__);
    for (reg = reg_s; reg <= reg_e; reg++) {
        analog_read(reg, &val);
        TRACE_IMM(0, "ITNANA reg 0x%04X=0x%04X", reg, val);
    }

    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        reg_e = 0x212;
    } else if (pmu_type == PMU_CHIP_TYPE_1809 || pmu_type == PMU_CHIP_TYPE_1810) {
        reg_e = 0x400;
    } else {
        return;
    }
    for (reg = reg_s; reg <= reg_e; reg++) {
        pmu_ana_read(reg, &val);
        TRACE_IMM(0, "EXTANA reg 0x%04X=0x%04X", reg, val);
    }
    TRACE(0, "%s done", __func__);
}

void analog_aud_dac_dc_calib_get_efuse(int32_t classd_dc[4])
{
    uint16_t val_efuse[5];
    // uint32_t classd_dc[4];

    for (int i = 0; i < 5; i++) {
        pmu_get_efuse(PMU_EFUSE_PAGE_RESERVED_63 + i, &val_efuse[i]);
    }

    for (int i = 0; i < 4; i++) {
        classd_dc[i] = val_efuse[i] | (((val_efuse[4] >> 3 * i) & 0x7) << 16);
        classd_dc[i] = (classd_dc[i] << 13) >> 13;
        TRACE(0, "classd_dc[%d] = %d(0x%x)", i, classd_dc[i], classd_dc[i]);
    }
}
