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
#ifdef COMPAT_1810P
#include "analog_best1810p.h"
#endif
#ifdef COMPAT_1813
#include "analog_best1813.h"
#endif

#if !defined(SLEEP_PD_CURRENT_TEST) || defined(RC_CLK_ENABLE) || defined(CAPSENSOR_ENABLE)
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

#define DAC_DC_SET_VALID_CH(c)              (DAC_DC_VALID_MARK | ((c) & 0xF))
#define DAC_DC_GET_VALID_CH(v)              ((v) & 0xF)
#define DAC_DC_GET_VALID_MARK(v)            ((v) & (~(0xF)))
#define CODEC_COMP_DIV                      12 * 16
#define COMP_VAL_GET_SUM_CNT                101
// #define AUD_DC_CALIB_USE_EFUSE_VAL

#define ANA_DC_SIGN_BIT                     (13)
#define ANA_DC_REG_MSB_POS                  (12)
#define ANA_DC_REG_BIT_MAX_WIGHT            (8) //BIT 12: x256(1<<8)
#define DC_DET_GATE                         (100) //10uv
#define DC_DET_GATE_ERR                     (500) //50uv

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

static BOOT_BSS_LOC bool vcm_pmu_only;

static enum ANA_VCM_USER_T vcm_map;

static uint16_t codec_dac_dev;

#ifdef ANC_APP
#ifndef DYN_ADC_GAIN
#define DYN_ADC_GAIN
#endif
#endif

static bool rpcsvr_osc_enable = false;
#ifdef SARADC_ENABLE
static enum ANA_CODEC_USER_T sar_adc_map = 0;
static enum ANA_VAD_CLOCK_T sar_adc_clk = ANA_VAD_OSC;
#endif

static bool rc_osc_en;
static bool codec_osc_en;

static uint8_t aon_pu_osc_user_map;

// Max allowed total tune ratio (20000ppm)
#define MAX_TOTAL_TUNE_RATIO                0.020000

static struct ANALOG_PLL_CFG_T ana_pll_cfg[2];
static int pll_cfg_idx;

const EXT_ANA_IF_T *current_driver = NULL;

uint32_t analog_aud_get_ext_pmu_codec(void)
{
    return ext_pmu_codec;
}

static void analog_aud_delay(uint32_t ms)
{
    if (in_isr() || in_int_locked()){
        hal_sys_timer_delay(MS_TO_TICKS(ms));
    } else {
        osDelay(ms);
    }
}

static void analog_aud_ext_driver_init(void)
{
    uint32_t pmu_type = pmu_get_chip_type();
    switch (pmu_type) {
        case PMU_CHIP_TYPE_1813:
            current_driver = &analog1813_driver;
            break;

        case PMU_CHIP_TYPE_1806P:
            current_driver = &analog1806p_driver;
            break;

        case PMU_CHIP_TYPE_1505:
            current_driver = &analog1505_driver;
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

    crystal = (uint32_t)(hal_cmu_get_crystal_freq() * pmu_syspll_get_ref());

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

    pmu_syspll_pll_update(PLL_cfg_val);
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

    pmu_syspll_pll_update(new_pll);
}

void analog_aud_pll_set_dig_div(uint32_t div)
{
    pmu_syspll_set_dig_div(div);
}

void analog_aud_clk_sel(enum ANA_CODEC_CLOCK_T clk_sel)
{
    uint16_t val;
    uint16_t div = 0;

    // Determine clock divider based on clock source
    if (clk_sel == ANA_CODEC_DIGCORE) {
#ifndef PMU_LOW_POWER_CLOCK
        div = 1;
        ASSERT(0, "%s: GPADC not supported with 24M clock (DIGCORE without PMU_LOW_POWER_CLOCK)", __func__);
#endif
    } else if (clk_sel == ANA_CODEC_OSC || clk_sel == ANA_CODEC_PLL) {
        div = 1;
    }

    // Select codec clock source and configure low-frequency input
    analog_read(ANA_REG_81, &val);
    val = SET_BITFIELD(val, REG_CODEC_CLKMUX_CKSEL_4IOPMU, clk_sel);
    val = SET_BITFIELD(val, REG_CODEC_CLKMUX_CKSEL_4ANA, clk_sel);
    if (div == 0) {
        val |= REG_CODEC_CLKMUX_LOWF_IN;
    } else {
        val &= ~REG_CODEC_CLKMUX_LOWF_IN;
    }
    analog_write(ANA_REG_81, val);

    // Configure 26M clock divider
    analog_read(ANA_REG_82, &val);
    val = SET_BITFIELD(val, REG_CODEC_CLKMUX_CLK_26M_DIV, div);
    analog_write(ANA_REG_82, val);
}

static void analog1607_aud_osc_clk_enable(bool enable)
{
    uint32_t lock;

    lock = int_lock();
    codec_osc_en = enable;
    if (enable) {
        analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_CODEC, true);
    } else {
        if (!rc_osc_en) {
            analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_CODEC, false);
        }
    }
    int_unlock(lock);
}

void analog_aud_osc_clk_enable(int enable)
{
    if (current_driver != NULL) {
        current_driver->aud_osc_clk_enable(enable);
    }
    analog1607_aud_osc_clk_enable(enable);
}

void analog_aud_pll_clk_enable(bool enable)
{
    uint16_t val_81;

    analog_read(ANA_REG_81, &val_81);
    if (enable) {
        val_81 |= REG_CODEC_CLKMUX_PU_PLL24M;
    } else {
        val_81 &= ~REG_CODEC_CLKMUX_PU_PLL24M;
    }
    analog_write(ANA_REG_81, val_81);
}

void analog_aud_pll_open(enum ANA_AUD_PLL_USER_T user)
{
    int update_pll = false;

    if (user >= ANA_AUD_PLL_USER_END) {
        return;
    }

#ifdef __AUDIO_RESAMPLE__
    if (user == ANA_AUD_PLL_USER_CODEC &&
            hal_cmu_get_audio_resample_status()) {
#ifdef DCDC_CLOCK_CONTROL
        hal_cmu_dcdc_clock_enable(HAL_CMU_DCDC_CLOCK_USER_CODEC);
#endif
        analog_aud_osc_clk_enable(true);
        return;
    }
#endif
    if (user == ANA_AUD_PLL_USER_CODEC) {
        analog_aud_clk_sel(ANA_CODEC_PLL);
    }

    update_pll = (ana_aud_pll_map == 0);

    if (update_pll) {
        analog_aud_pll_clk_enable(true);
        // TODO: If BTH_CODEC_I2C_SLAVE defined, PLL on sys should be enabled when IIR/RS uses PLL
        hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);
    }
    ana_aud_pll_map |= user;
}

void analog_aud_pll_close(enum ANA_AUD_PLL_USER_T user)
{
    int update_pll = false;

    if (user >= ANA_AUD_PLL_USER_END) {
        return;
    }

#ifdef __AUDIO_RESAMPLE__
    if (user == ANA_AUD_PLL_USER_CODEC &&
            hal_cmu_get_audio_resample_status()) {
        analog_aud_osc_clk_enable(false);
#ifdef DCDC_CLOCK_CONTROL
        hal_cmu_dcdc_clock_disable(HAL_CMU_DCDC_CLOCK_USER_CODEC);
#endif
        return;
    }
#endif
    if (user == ANA_AUD_PLL_USER_CODEC) {
        analog_aud_clk_sel(ANA_CODEC_DIGCORE);
    }

    ana_aud_pll_map &= ~user;

    update_pll = (ana_aud_pll_map == 0);

    if (update_pll) {
        hal_cmu_pll_disable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);
        analog_aud_pll_clk_enable(false);
    }
}

static void analog_aud_enable_dac_with_classab(uint32_t dac, bool switch_pa)
{
    uint16_t val_02;
    uint16_t val_06;
    uint16_t val_07;
    uint16_t val_08;
    uint16_t val_12;
    uint16_t val_16;
    uint16_t val_17;
    uint16_t val_18;

    uint16_t val_51;

    analog_read(ANA_REG_51, &val_51);
    analog_read(ANA_REG_02, &val_02);
    analog_read(ANA_REG_06, &val_06);
    analog_read(ANA_REG_07, &val_07);
    analog_read(ANA_REG_08, &val_08);
    analog_read(ANA_REG_12, &val_12);
    analog_read(ANA_REG_16, &val_16);
    analog_read(ANA_REG_17, &val_17);
    analog_read(ANA_REG_18, &val_18);

    if (dac & (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)) {
        val_51 |= REG_CLK_DAC_ANA_GATE_EN | REG_CLK_DAC_DIG_GATE_EN;
        analog_write(ANA_REG_51, val_51);

        val_08 |= CFG_TX_TREE_EN_L;
        analog_write(ANA_REG_08, val_08);
        val_18 |= CFG_TX_TREE_EN_R;
        analog_write(ANA_REG_18, val_18);

        if (dac & AUD_CHANNEL_MAP_CH0) {
            val_02 |= REG_CODEC_TX_EAR_ENBIAS_L | REG_CODEC_TX_EAR_LPBIAS_L | REG_CODEC_TX_EAR_DR_EN_L;
            val_07 |= REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_LCLK;
            if (!switch_pa) {
                val_08 |= REG_CODEC_TX_EN_LDAC_ANA;
            }
        } else {
            if (!switch_pa) {
                val_08 &= ~REG_CODEC_TX_EN_LDAC_ANA;
            }
            val_07 &= ~(REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_LCLK);
            val_02 &= ~(REG_CODEC_TX_EAR_ENBIAS_L | REG_CODEC_TX_EAR_LPBIAS_L | REG_CODEC_TX_EAR_DR_EN_L);
        }
        if (dac & AUD_CHANNEL_MAP_CH1) {
            val_12 |= REG_CODEC_TX_EAR_ENBIAS_R | REG_CODEC_TX_EAR_LPBIAS_R | REG_CODEC_TX_EAR_DR_EN_R;
            val_17 |= REG_CODEC_TX_EN_EARPA_R | REG_CODEC_TX_EN_RCLK;
            if (!switch_pa) {
                val_18 |= REG_CODEC_TX_EN_RDAC_ANA;
            }
        } else {
            if (!switch_pa) {
                val_18 &= ~REG_CODEC_TX_EN_RDAC_ANA;
            }
            val_17 &= ~(REG_CODEC_TX_EN_EARPA_R | REG_CODEC_TX_EN_RCLK);
            val_12 &= ~(REG_CODEC_TX_EAR_ENBIAS_R | REG_CODEC_TX_EAR_LPBIAS_R | REG_CODEC_TX_EAR_DR_EN_R);
        }
        val_06 |= REG_CODEC_TX_EN_LDAC;
        val_16 |= REG_CODEC_TX_EN_RDAC;

        analog_write(ANA_REG_02, val_02);
        analog_write(ANA_REG_12, val_12);
        analog_write(ANA_REG_07, val_07);
        analog_write(ANA_REG_17, val_17);
        analog_write(ANA_REG_06, val_06);
        analog_write(ANA_REG_16, val_16);
        analog_write(ANA_REG_08, val_08);
        analog_write(ANA_REG_18, val_18);

        if (dac & AUD_CHANNEL_MAP_CH0) {
            val_08 |= REG_CODEC_TX_EN_LPPA_L;
            val_07 |= REG_CODEC_TX_EN_S1PA_L;
        } else {
            val_08 &= ~REG_CODEC_TX_EN_LPPA_L;
            val_07 &= ~REG_CODEC_TX_EN_S1PA_L;
        }
        if (dac & AUD_CHANNEL_MAP_CH1) {
            val_18 |= REG_CODEC_TX_EN_LPPA_R;
            val_17 |= REG_CODEC_TX_EN_S1PA_R;
        } else {
            val_18 &= ~REG_CODEC_TX_EN_LPPA_R;
            val_17 &= ~REG_CODEC_TX_EN_S1PA_R;
        }
        analog_write(ANA_REG_08, val_08);
        analog_write(ANA_REG_07, val_07);
        analog_write(ANA_REG_18, val_18);
        analog_write(ANA_REG_17, val_17);

        // Ensure 1ms delay before enabling dac_pa
        analog_aud_delay(1);
    } else {
        // Ensure 1ms delay after disabling dac_pa
        analog_aud_delay(1);

        val_07 &= ~REG_CODEC_TX_EN_S1PA_L;
        val_17 &= ~REG_CODEC_TX_EN_S1PA_R;
        analog_write(ANA_REG_07, val_07);
        analog_write(ANA_REG_17, val_17);

        val_08 &= ~REG_CODEC_TX_EN_LPPA_L;
        val_18 &= ~REG_CODEC_TX_EN_LPPA_R;
        analog_write(ANA_REG_08, val_08);
        analog_write(ANA_REG_18, val_18);

        val_07 &= ~(REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_LCLK);
        val_08 &= ~REG_CODEC_TX_EN_LDAC_ANA;

        val_17 &= ~(REG_CODEC_TX_EN_EARPA_R | REG_CODEC_TX_EN_RCLK);
        val_18 &= ~REG_CODEC_TX_EN_RDAC_ANA;

        val_06 &= ~REG_CODEC_TX_EN_LDAC;
        val_16 &= ~REG_CODEC_TX_EN_RDAC;

        analog_write(ANA_REG_08, val_08);
        analog_write(ANA_REG_18, val_18);
        analog_write(ANA_REG_06, val_06);
        analog_write(ANA_REG_16, val_16);
        analog_write(ANA_REG_07, val_07);
        analog_write(ANA_REG_17, val_17);

        val_08 &= ~CFG_TX_TREE_EN_L;
        val_18 &= ~CFG_TX_TREE_EN_R;
        analog_write(ANA_REG_08, val_08);
        analog_write(ANA_REG_18, val_18);

        val_02 &= ~(REG_CODEC_TX_EAR_ENBIAS_L | REG_CODEC_TX_EAR_LPBIAS_L | REG_CODEC_TX_EAR_DR_EN_L);
        analog_write(ANA_REG_02, val_02);

        val_12 &= ~(REG_CODEC_TX_EAR_ENBIAS_R | REG_CODEC_TX_EAR_LPBIAS_R | REG_CODEC_TX_EAR_DR_EN_R);
        analog_write(ANA_REG_12, val_12);

        val_51 &= ~(REG_CLK_DAC_ANA_GATE_EN | REG_CLK_DAC_DIG_GATE_EN);
        analog_write(ANA_REG_51, val_51);
    }
}

static void analog_aud_enable_dac_pa_classab(uint32_t dac)
{
    uint16_t val;

    analog_read(ANA_REG_07, &val);
    if (dac & AUD_CHANNEL_MAP_CH0) {
        val |= REG_CODEC_TX_EN_S4PA_L;
    } else {
        val &= ~REG_CODEC_TX_EN_S4PA_L;
    }
    analog_write(ANA_REG_07, val);

    analog_read(ANA_REG_17, &val);
    if (dac & AUD_CHANNEL_MAP_CH1) {
        val |= REG_CODEC_TX_EN_S4PA_R;
    } else {
        val &= ~REG_CODEC_TX_EN_S4PA_R;
    }
    analog_write(ANA_REG_17, val);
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
/*     uint16_t val;

    analog_read(ANA_REG_84, &val);
    if (en) {
        val |= REG_CODEC_VCM_EN_VCMBUFFER;
    } else {
        val &= ~REG_CODEC_VCM_EN_VCMBUFFER;
    }
    analog_write(ANA_REG_84, val); */
}

static void analog_codec_enable_bias(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_86, &val);
    if (en) {
        val |= REG_CODEC_VCM_EN_BIAS;
    } else {
        val &= ~REG_CODEC_VCM_EN_BIAS;
    }
    analog_write(ANA_REG_86, val);
}

void analog_aud_enable_codec_bias_lp(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_86, &val);
    if (en) {
        val |= REG_CODEC_VCM_EN_BIAS_LP;
    } else {
        val &= ~REG_CODEC_VCM_EN_BIAS_LP;
    }
    analog_write(ANA_REG_86, val);
}

#ifdef VOICE_DETECTOR_EN
static void analog_aud_vad_init(void)
{
    uint16_t val;

    analog_read(ANA_REG_130, &val);
    val = SET_BITFIELD(val, REG_SAR_TRIG_U_DC, 6);
    analog_write(ANA_REG_130, val);

    analog_read(ANA_REG_131, &val);
    val = SET_BITFIELD(val, REG_SAR_TRIG_COEF_A1, 0x3e);
    val = SET_BITFIELD(val, REG_SAR_TRIG_COEF_B0, 0x1);
    analog_write(ANA_REG_131, val);
    analog_read(ANA_REG_132, &val);
    val = SET_BITFIELD(val, REG_SAR_TRIG_COEF_B1, 0x1);
    analog_write(ANA_REG_132, val);

    analog_read(ANA_REG_133, &val);
    val = SET_BITFIELD(val, REG_SAR_TRIG_TH, 0x3F);
    analog_write(ANA_REG_133, val);

    analog_read(ANA_REG_134, &val);
    val &= ~REG_SAR_CLOSE_ON_DET;
    analog_write(ANA_REG_134, val);

    // delay timer base T32k
    analog_read(ANA_REG_135, &val);
    val = SET_BITFIELD(val, REG_SAR_DET_DLY_TIMER, 3);
    val |= REG_SAR_DET_DLY_EN | REG_SAR_DET_CLR_DLY_MODE;
    analog_write(ANA_REG_135, val);
}

static void POSSIBLY_UNUSED analog_aud_vad_en(bool on)
{
    uint16_t val;

    analog_read(ANA_REG_130, &val);
    if (on) {
        val |= REG_SAR_TRIG_ENABLE;
    } else {
        val &= ~REG_SAR_TRIG_ENABLE;
    }
    analog_write(ANA_REG_130, val);
}

void analog_aud_vad_clr(void)
{
    uint16_t val;

    analog_read(ANA_REG_130, &val);
    val |= REG_SAR_TRIG_DET_CLR;
    analog_write(ANA_REG_130, val);

    hal_sys_timer_delay_us(10);
    analog_read(ANA_REG_130, &val);
    val &= ~REG_SAR_TRIG_DET_CLR;
    analog_write(ANA_REG_130, val);
}
#endif /* VOICE_DETECTOR_EN */

#ifdef SARADC_ENABLE
#define RC_SAR_ADC_CLK_DIV (8)   // 118 + 2 8
#define OSC_SAR_ADC_CLK_DIV (118)   // 118 + 2
void analog_aud_sar_clk_sel(enum ANA_VAD_CLOCK_T clk_sel)
{
    sar_adc_clk = clk_sel;
}

static void analog_aud_sar_clk_enable(enum ANA_VAD_CLOCK_T clk_sel)
{
    uint16_t val;
    if (clk_sel == ANA_VAD_OSC) {
        analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_VAD, true);
        analog_read(ANA_REG_90, &val);
        val |= REG_SOFT_RESETN_SAR | REG_CLK_SAR_OSC_EN;
        analog_write(ANA_REG_90, val);

        val = REG_SAR_CLK_OUT_DIV(OSC_SAR_ADC_CLK_DIV);
        analog_write(ANA_REG_10C, val);
    } else if (clk_sel == ANA_VAD_RC) {
        analog_read(ANA_REG_90, &val);
        val |= REG_SOFT_RESETN_SAR | REG_CLK_6M_SAR_CODEC_SEL | REG_CLK_SAR_RC_EN;
        analog_write(ANA_REG_90, val);

        val = REG_SAR_CLK_OUT_DIV(RC_SAR_ADC_CLK_DIV);
        analog_write(ANA_REG_10C, val);

        val = REG_CLK_SAR_INT_BYPASS;
        analog_write(ANA_REG_16B, val);
    }
}

static void analog_aud_sar_clk_disable(enum ANA_VAD_CLOCK_T clk_sel)
{
    uint16_t val;
    if (clk_sel == ANA_VAD_OSC) {
        analog_read(ANA_REG_90, &val);
        val &= ~(REG_SOFT_RESETN_SAR | REG_CLK_SAR_OSC_EN);
        analog_write(ANA_REG_90, val);
    } else if (clk_sel == ANA_VAD_RC) {
        analog_read(ANA_REG_90, &val);
        val &= ~(REG_SOFT_RESETN_SAR | REG_CLK_6M_SAR_CODEC_SEL | REG_CLK_SAR_RC_EN);
        analog_write(ANA_REG_90, val);
        analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_VAD, false);
    }
}

static uint16_t calib_sar_weight_val[ANA_REG_151 - ANA_REG_138 + 1];

static void analog_aud_enable_sar_adc(enum ANA_CODEC_USER_T user, bool enable)
{
    uint16_t val;
    bool set = false;
    enum ANA_CODEC_USER_T old_map = sar_adc_map;
    TRACE(0, "%s user = %x, enable = %d", __func__, user, enable);

    if (enable) {
        sar_adc_map |= user;
        if (old_map == 0) {
            set = true;
        }
    } else {
        sar_adc_map &= ~user;
        if ((old_map != 0) && (sar_adc_map == 0)) {
            set = true;
        }
    }
    if (set) {
        if (enable) {
            analog_aud_enable_codec_bias_lp(true);
            analog_aud_sar_clk_enable(sar_adc_clk);

            analog_read(ANA_REG_10D, &val);
            val |= REG_SAR_PU_REG | REG_SAR_PU_VREF_IN | REG_SAR_PU_VREF_REG;
            analog_write(ANA_REG_10D, val);

            analog_read(ANA_REG_171, &val);
            val |= REG_CODEC_SAR_PU_PGA | REG_CODEC_SAR_PU_PGA_DR;
            analog_write(ANA_REG_171, val);

            analog_read(ANA_REG_109, &val);
            val |= REG_SAR_ADC_ON;
            analog_write(ANA_REG_109, val);

            analog_read(ANA_REG_100, &val);
            if (val & REG_SAR_WEIGHT_DR) {
                for (uint16_t reg = ANA_REG_116; reg <= ANA_REG_12F; reg++) {
                    analog_write(reg, calib_sar_weight_val[reg - ANA_REG_116]);
                    // TRACE(0, "%s ana_0x%03x = 0x%04x", __func__, reg, calib_sar_weight_val[reg - ANA_REG_116]);
                }
            }
        } else {
            analog_read(ANA_REG_109, &val);
            val &= ~REG_SAR_ADC_ON;
            analog_write(ANA_REG_109, val);

            analog_read(ANA_REG_171, &val);
            val |= REG_CODEC_SAR_PU_PGA_DR;
            val &= ~(REG_CODEC_SAR_PU_PGA);
            analog_write(ANA_REG_171, val);

            analog_read(ANA_REG_10D, &val);
            val &= ~(REG_SAR_PU_REG | REG_SAR_PU_VREF_IN | REG_SAR_PU_VREF_REG);
            analog_write(ANA_REG_10D, val);

            analog_aud_sar_clk_disable(sar_adc_clk);
            analog_aud_enable_codec_bias_lp(false);
        }
    }
}

void analog_aud_calib_sar_adc(void)
{
    uint16_t val;
    TRACE(0, "%s ", __func__);

    analog_aud_enable_sar_adc(ANA_CODEC_USER_VAD, true);

    /* SAR ADC AUTO CALIB */
    analog_read(ANA_REG_109, &val);
    val |= REG_SAR_OFFSET_CALI_CNT(3);
    analog_write(ANA_REG_109, val);

    val = REG_SAR_CALI_CNT(3) | REG_SAR_INIT_CALI_BIT(9);
    analog_write(ANA_REG_100, val);

    analog_read(ANA_REG_109, &val);
    val &= ~REG_SAR_ADC_ON;
    analog_write(ANA_REG_109, val);

    analog_read(ANA_REG_100, &val);
    val |= REG_SAR_CALI;
    analog_write(ANA_REG_100, val);

    hal_sys_timer_delay(MS_TO_TICKS(5));
    analog_read(ANA_REG_100, &val);
    val &= ~REG_SAR_CALI;
    analog_write(ANA_REG_100, val);

    analog_read(ANA_REG_109, &val);
    val |= REG_SAR_ADC_ON;
    analog_write(ANA_REG_109, val);

    /* SAVE SAR ADC CALIB VAL */
    for (uint16_t reg = ANA_REG_138; reg <= ANA_REG_151; reg++) {
        analog_read(reg, &val);
        calib_sar_weight_val[reg - ANA_REG_138] = val;
        // TRACE(0, "%s ana_0x%03x = 0x%04x", __func__, reg, calib_sar_weight_val[reg - ANA_REG_138]);
    }

    analog_read(ANA_REG_100, &val);
    val |= REG_SAR_WEIGHT_DR;
    analog_write(ANA_REG_100, val);

    analog_aud_enable_sar_adc(ANA_CODEC_USER_VAD, false);
}
#endif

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
    codec_dac_dev = MCU_CODEC_DAC_L | MCU_CODEC_DAC_R;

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

    for (i = 0; i < 4; i++) {
        pmu_get_efuse(PMU_EFUSE_PAGE_1B + i, &efuse_val);
        TRACE(1, "ana_dc_calib_check_valid: ana_dc=0x%x", efuse_val&0x3fff);
    }

    return 0;
}

static uint16_t POSSIBLY_UNUSED ana_dc_calib_get_dig_gain(void)
{
    uint16_t efuse_val;
    pmu_get_efuse(PMU_EFUSE_PAGE_1B, &efuse_val);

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
    // BIT  0: x1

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

uint16_t analog_aud_dc_diff_to_val(int32_t val, int32_t val_offset[])
{
    int32_t i = 0;
    uint16_t reg_val = 0;
    int32_t val_tgt = val;

    if (val > 0) {
        reg_val |= (1 << ANA_DC_SIGN_BIT);
    }

    for (i = ANA_DC_REG_MSB_POS; i >= 0; i--) {
        if (ABS(val) >= ABS(val_offset[i])) {
            val = val + val_offset[i];
            reg_val |= (1 << i);
        }
    }
    TRACE(0, "val_tgt=%d offset:0x%04x result:%d", val_tgt, reg_val, val);

    return reg_val;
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

int16_t analog1607_aud_dac_dc_get_step(void)
{
    return DAC_DC_ADJUST_STEP;
}

int16_t analog_aud_dac_dc_get_step(void)
{
    // 1607 dac should not use AUDIO_OUTPUT_DC_CALIB_ANA
    return 0;
}

void analog_aud_save_dc_calib(uint16_t val)
{
}

static void analog1607_aud_dc_calib_set_value(uint16_t dc_l, uint16_t dc_r)
{
    uint16_t val;

    analog_read(ANA_REG_05, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL_TMP, dc_l);
    analog_write(ANA_REG_05, val);

    analog_read(ANA_REG_15, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITR_TMP, dc_r);
    analog_write(ANA_REG_15, val);
}

void analog_aud_dc_calib_set_value(uint16_t dc_l, uint16_t dc_r)
{
    analog1607_aud_dc_calib_set_value(dc_l, dc_r);
}

void analog_aud_dc_calib_get_cur_value(uint16_t *dc_l, uint16_t *dc_r)
{

}

void analog_aud_dc_calib_get_fixed_comp_value(uint32_t dre_gain, int32_t *dc_l, int32_t *dc_r)
{

}

#ifdef AUDIO_ANA_DC_RANGE_SEL
static void analog_aud_dc_calib_ana_dc_range_sel(void)
{
    uint16_t val;
    // improve ana_dc conpensation accuracy(max ana_dc_val conpensat 1.6mv)
    analog_read(ANA_REG_0B, &val);
    val |= REG_CODEC_TX_OC_PATH_L | REG_CODEC_TX_OFF_RANGE_X2_L;
    analog_write(ANA_REG_0B, val);

    analog_read(ANA_REG_1B, &val);
    val |= REG_CODEC_TX_OC_PATH_R;
    analog_write(ANA_REG_1B, val);

    analog_read(ANA_REG_1C, &val);
    val |= REG_CODEC_TX_OFF_RANGE_X2_R;
    analog_write(ANA_REG_1C, val);
}
#endif

bool analog1607_aud_dc_calib_get_large_ana_dc_value(int16_t *ana_dc, int cur_dig_dc, int tgt_dig_dc,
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
    analog1607_aud_dc_calib_get_large_ana_dc_value(ana_dc, cur_dig_dc, tgt_dig_dc, chan, init);
    return 0;
}

static void analog1607_aud_dc_calib_enable(bool en)
{
    uint16_t val_03, val_05, val_13, val_15;

    analog_read(ANA_REG_03, &val_03);
    analog_read(ANA_REG_13, &val_13);
    analog_read(ANA_REG_05, &val_05);
    analog_read(ANA_REG_15, &val_15);
    if (en) {
        val_03 = REG_CODEC_TX_EAR_COMP2_L(0x83) | REG_CODEC_TX_EAR_COMP1_L(0x1b);
        val_13 = REG_CODEC_TX_EAR_COMP2_R(0x83) | REG_CODEC_TX_EAR_COMP1_R(0x1b);
        val_05 |= REG_CODEC_TX_EAR_OFFEN_L;
        val_15 |= REG_CODEC_TX_EAR_OFFEN_R;
    } else {
        val_05 &= ~REG_CODEC_TX_EAR_OFFEN_L;
        val_15 &= ~REG_CODEC_TX_EAR_OFFEN_R;
        val_03 = REG_CODEC_TX_EAR_COMP2_L(0x80) | REG_CODEC_TX_EAR_COMP1_L(0x1b);
        val_13 = REG_CODEC_TX_EAR_COMP2_R(0x80) | REG_CODEC_TX_EAR_COMP1_R(0x1b);
    }
    analog_write(ANA_REG_03, val_03);
    analog_write(ANA_REG_13, val_13);
    analog_write(ANA_REG_05, val_05);
    analog_write(ANA_REG_15, val_15);
}

void analog_aud_dc_calib_enable(bool en)
{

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

static void analog_codec_lp_vcm(bool en)
{
    uint16_t val;

    pmu_codec_lp_vcm(en);
    if (!vcm_pmu_only) {
        analog_read(ANA_REG_86, &val);
        if (en) {
            val |= REG_CODEC_VCM_LP_VCM;
        } else {
            val &= ~REG_CODEC_VCM_LP_VCM;
        }
        analog_write(ANA_REG_86, val);
    }
}

static void analog_codec_vcm_enable_lpf(bool en)
{
    uint16_t val;

    pmu_codec_vcm_enable_lpf(en);
    if (!vcm_pmu_only) {
        analog_read(ANA_REG_84, &val);
        if (en) {
            val |= REG_CODEC_VCM_EN_LPF;
        } else {
            val &= ~REG_CODEC_VCM_EN_LPF;
        }
        analog_write(ANA_REG_84, val);
    }
}

static void analog_codec_set_vcm_low_vcm_lp(uint16_t v)
{
    uint16_t val;

    pmu_codec_set_vcm_low_vcm_lp(v);
    if (!vcm_pmu_only) {
        analog_read(ANA_REG_86, &val);
        val = SET_BITFIELD(val, REG_CODEC_VCM_LOW_VCM_LP, v);
        analog_write(ANA_REG_86, val);
    }
}

static void analog_codec_set_vcm_low_vcm_lpf(uint16_t v)
{
    uint16_t val;

    pmu_codec_set_vcm_low_vcm_lpf(v);
    if (!vcm_pmu_only) {
        analog_read(ANA_REG_86, &val);
        val = SET_BITFIELD(val, REG_CODEC_VCM_LOW_VCM_LPF, v);
        analog_write(ANA_REG_86, val);
    }
}

static void analog_codec_set_vcm_low_vcm(uint16_t v)
{
    uint16_t val;

    pmu_codec_set_vcm_low_vcm(v);
    if (!vcm_pmu_only) {
        analog_read(ANA_REG_86, &val);
        val = SET_BITFIELD(val, REG_CODEC_VCM_LOW_VCM, v);
        analog_write(ANA_REG_86, val);
    }
}

static void analog_aud_enable_common_internal(enum ANA_CODEC_USER_T user, bool en)
{
    uint32_t lock;
    bool set = false;
    bool vcm_en = false;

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
        } else {
            vcm_en = false;
        }
        if (vcm_en) {
            analog_codec_set_vcm_low_vcm(VCM_LOW_VCM_VAL);
            analog_codec_set_vcm_low_vcm_lp(VCM_LOW_VCM_VAL);
            analog_codec_set_vcm_low_vcm_lpf(VCM_LOW_VCM_VAL);
            analog_codec_vcm_enable_lpf(false);
            analog_codec_lp_vcm(false);
            analog_vcm_enable(ANA_VCM_USER_CODEC);
#ifndef SIMU
            analog_aud_delay(10);
#endif
            analog_codec_vcm_enable_lpf(true);
#ifndef SIMU
#if (defined(PRESSURE_ENABLE) || defined(CAPSENSOR_USE_RC))
            analog_aud_delay(80);
#endif
#endif
        } else {
            analog_vcm_disable(ANA_VCM_USER_CODEC);
        }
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
    uint16_t val_04, val_12;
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
        analog_read(ANA_REG_04, &val_04);
        analog_read(ANA_REG_12, &val_12);
        if (adda_common_map) {
            val_04 |= REG_BYPASS_TX_REGULATOR_L;
            val_12 |= REG_BYPASS_TX_REGULATOR_R;
            en_bias = true;
        } else {
            val_04 &= ~REG_BYPASS_TX_REGULATOR_L;
            val_12 &= ~REG_BYPASS_TX_REGULATOR_R;
            en_bias = false;
        }
        analog_codec_enable_bias(en_bias);

#if defined(CODEC_TX_PEAK_DETECT)
        analog_codec_enable_vcm_buffer(!!adda_common_map);
#endif
        analog_write(ANA_REG_04, val_04);
        analog_write(ANA_REG_12, val_12);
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
            hal_sys_timer_delay(MS_TO_TICKS(1));
        }
    }
}

uint32_t analog_aud_get_max_dre_gain(void)
{
    // From REG_CODEC_TX_EAR_DRE_GAIN_L
    return 0x11;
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
    analog_write(ANA_REG_03, val);

    val = REG_CODEC_TX_EAR_COMP2_R(0x80) | REG_CODEC_TX_EAR_COMP1_R(0x18);
    analog_write(ANA_REG_13, val);

    analog_read(ANA_REG_11, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_ST1_LP_L, 3);
    analog_write(ANA_REG_11, val);

    analog_read(ANA_REG_1F, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_ST1_LP_R, 3);
    analog_write(ANA_REG_1F, val);
}
#endif

void analog_open(void)
{
    uint16_t val;

    pmu_psc_codec_enable();

    analog_read(ANA_REG_85, &val);
    val = SET_BITFIELD(val, REG_CODEC_VCM_BIAS_IBSEL_TX, 0x8);
    val = SET_BITFIELD(val, REG_CODEC_VCM_BIAS_IBSEL, 0x8);
    val = SET_BITFIELD(val, REG_CODEC_VCM_IBSEL_TX_LP, 0x8);
    val = SET_BITFIELD(val, REG_CODEC_VCM_IBSEL_LP, 0x8);
    analog_write(ANA_REG_85, val);

    val = REG_CODEC_TX_EAR_DRE_GAIN_L(0x10)
#ifdef DAC_DRE_GAIN_DC_UPDATE
        | REG_CODEC_TX_EAR_DRE_GAIN_L_UPDATE
#endif
        | REG_CODEC_TX_DAC_VREF_L(7) | REG_CODEC_TX_EAR_OCEN_L;
    analog_write(ANA_REG_02, val);

    val = REG_CODEC_TX_EAR_DRE_GAIN_R(0x10)
#ifdef DAC_DRE_GAIN_DC_UPDATE
        | REG_CODEC_TX_EAR_DRE_GAIN_R_UPDATE
#endif
        | REG_CODEC_TX_DAC_VREF_R(7) | REG_CODEC_TX_EAR_OCEN_R;
    analog_write(ANA_REG_12, val);

    val = REG_CODEC_TX_EAR_COMP2_L(0x80) | REG_CODEC_TX_EAR_COMP1_L(0x1b);
    analog_write(ANA_REG_03, val);

    val = REG_CODEC_TX_EAR_COMP2_R(0x80) | REG_CODEC_TX_EAR_COMP1_R(0x1b);
    analog_write(ANA_REG_13, val);

    val = REG_TX_REGULATOR_BIT_L(8) | REG_CODEC_TX_EAR_LOWGAINL(3);
    analog_write(ANA_REG_04, val);

    val = REG_TX_REGULATOR_BIT_R(8) | REG_CODEC_TX_EAR_LOWGAINR(3);
    analog_write(ANA_REG_14, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_L(0) | REG_CODEC_TX_EAR_SOFTSTART_L(0x8)
         | REG_CODEC_TX_EAR_DR_ST_L(3);
    analog_write(ANA_REG_06, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_R(0) | REG_CODEC_TX_EAR_SOFTSTART_R(0x8)
         | REG_CODEC_TX_EAR_DR_ST_R(3);
    analog_write(ANA_REG_16, val);

    val = REG_CODEC_DAC_CLK_EDGE_SEL_L | REG_CODEC_TX_EAR_GAIN_L;
    analog_write(ANA_REG_07, val);

    val = REG_CODEC_DAC_CLK_EDGE_SEL_R | REG_CODEC_TX_EAR_GAIN_R;
    analog_write(ANA_REG_17, val);

    val = REG_CODEC_TX_EAR_VCM_L(7)
        | REG_CODEC_TX_OUTPUT_L_LP_DR;
    // DAC dre gain select dig ctrl mode
    val |= DRE_GAIN_SEL_L;
    analog_write(ANA_REG_08, val);

    val = REG_CODEC_TX_EAR_VCM_R(7)
        | REG_CODEC_TX_OUTPUT_R_LP_DR;
    // DAC dre gain select dig ctrl mode
    val |= DRE_GAIN_SEL_R;
    analog_write(ANA_REG_18, val);

    val = REG_CODEC_TX_VREFBUF_LP_L(2) | REG_CODEC_TX_VREF_RZ_L;
    analog_write(ANA_REG_0B, val);

    val = REG_CODEC_TX_VREF_RZ_R;
    analog_write(ANA_REG_1B, val);

    val = REG_CODEC_TX_RLOAD500_EN_L;
    analog_write(ANA_REG_0E, val);

    val = REG_CODEC_TX_VREFBUF_LP_R(2) | REG_CODEC_TX_RLOAD500_EN_R;
    analog_write(ANA_REG_1D, val);

    val = REG_CODEC_DAC_LOWGAIN_L(1) | REG_CODEC_TX_VREFBUF_CSEL_L(0)
        | REG_CODEC_TX_REG_LP_L(1) | REG_CODEC_TX_OCP_SEL_L(3);
    analog_write(ANA_REG_0F, val);

    val = REG_CODEC_DAC_LOWGAIN_R(1) | REG_CODEC_TX_VREFBUF_CSEL_R(0)
        | REG_CODEC_TX_REG_LP_R(1) | REG_CODEC_TX_OCP_SEL_R(3);
    analog_write(ANA_REG_1E, val);

    val = REG_CODEC_TX_ST2_LP_L(2) | REG_CODEC_TX_EAR_ST1_LP_L(0);
    analog_write(ANA_REG_11, val);

    val = REG_CODEC_TX_ST2_LP_R(2) | REG_CODEC_TX_EAR_ST1_LP_R(0);
    analog_write(ANA_REG_1F, val);

    analog_read(ANA_REG_81, &val);
    val |= REG_CODEC_CLKMUX_PU_OSC_DR;
    analog_write(ANA_REG_81, val);

    analog_read(ANA_REG_82, &val);
    val |= REG_CODEC_CLKMUX_EN_CLKADC | REG_CODEC_CLKMUX_EN_CLKDAC;
    analog_write(ANA_REG_82, val);

    analog_aud_ext_driver_init();
    // DAC dre dc select ana ctrl mode
    analog_aud_dre_dc_sel(true);
    // enbale ana dc composition
    analog1607_aud_dc_calib_enable(true);

#ifdef AUDIO_ANA_DC_RANGE_SEL
    analog_aud_dc_calib_ana_dc_range_sel();
#endif

#ifdef VCM_ON
    analog_aud_enable_common_internal(ANA_CODEC_USER_DAC, true);
#endif

#ifdef CODEC_LOW_POWER_DAC
    analog_codec_low_power_dac();
#endif

#ifdef VOICE_DETECTOR_EN
    analog_aud_vad_init();
#endif

#ifdef SARADC_ENABLE
#ifdef VAD_USE_RC
    analog_aud_sar_clk_sel(ANA_VAD_RC);
    rc_2m_clock_enable(RC_2M_CLOCK_USER_VAD);
#endif
    val = 0;
    analog_write(ANA_REG_100, val);

    val = REG_CODEC_SAR_PGA_CFB_SEL(0xf) | REG_CODEC_SAR_ADC_DELAY_BIT(0x8);
    analog_write(ANA_REG_104, val);

    val = REG_CLK_SARADC_ANA_SEL;
    analog_write(ANA_REG_90, val);

    val = REG_SAR_PU_PRECHARGE_DR | REG_CODEC_SAR_EN_DOUT | REG_DET_EN | REG_SAR_PU_VREF_DR;
    val &= ~REG_SAR_PU_PRECHARGE_REG;
    analog_write(ANA_REG_10D, val);

    val = REG_CODEC_SAR_DVDD_VSEL(1) | REG_CODEC_SAR_VREF_IBIT(2) | REG_CODEC_SAR_VREF_SEL(0xc);
    analog_write(ANA_REG_170, val);

    val = REG_CODEC_SAR_PGA_OP_IBIT2(1);
    analog_write(ANA_REG_171, val);

    val = REG_CODEC_SAR_ADC_CLK_TRIM(2) | REG_CODEC_SAR_ADC_RSTN | REG_CODEC_SAR_ADC_HPW_CMP;
    analog_write(ANA_REG_10A, val);

    val = REG_SAR_ADC_OFFSET_DR | REG_CODEC_SAR_PGA_OP_CC_SEL | REG_SAR_DIFF_EN_IN_REG | REG_SAR_DIFF_EN_IN_DR;
    analog_write(ANA_REG_102, val);

    val = SAR_CONV_DONE_INV | REG_SAR_CLK_INT_DIV(0xb);
    analog_write(ANA_REG_109, val);

    analog_aud_calib_sar_adc();
#endif

    set_codec_dac_dev();

    if (current_driver != NULL) {
        current_driver->open();
    }

#ifdef CAPSENSOR_ENABLE
    if (0) {
#ifdef COMPAT_1810P
    } else if (pmu_get_chip_type() == PMU_CHIP_TYPE_1810P) {
        pmu_psc_capsensor_enable();
        analog_1810p_capsensor_open();
#endif
#ifdef COMPAT_1813
    } else if (pmu_get_chip_type() == PMU_CHIP_TYPE_1813) {
        analog_1813_capsensor_open();
#endif
    } else {
        ASSERT(false, "pmu:%d no capsensor!", pmu_get_chip_type());
    }
#endif
}

static void analog1607_sleep(void)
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
    analog1607_sleep();
}

static void analog1607_wakeup(void)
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
    analog1607_wakeup();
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
    }
    analog_aud_enable_vmic(user, ANC_VMIC_CFG, en);
}

void analog_aud_codec_anc_boost(bool en)
{
}

void analog_aud_mickey_enable(bool en)
{
    if (current_driver != NULL) {
        current_driver->aud_mickey_enable(en);
    }
    analog_aud_enable_vmic(ANA_CODEC_USER_MICKEY, CFG_HW_AUD_MICKEY_DEV, en);
}

#ifdef SARADC_ENABLE
void analog_aud_vad_adc_enable(bool en)
{
    if (en) {
        analog_aud_enable_codec_common(ANA_CODEC_USER_VAD, true);
        analog_aud_enable_sar_adc(ANA_CODEC_USER_VAD, true);
#if defined(VOICE_DETECTOR_EN)
        analog_aud_vad_en(true);
#endif
    } else {
#if defined(VOICE_DETECTOR_EN)
        analog_aud_vad_en(false);
#endif
        analog_aud_enable_sar_adc(ANA_CODEC_USER_VAD, false);
        analog_aud_enable_codec_common(ANA_CODEC_USER_VAD, false);
    }
}
#endif

void analog_aud_codec_adc_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    dev = hal_codec_get_input_path_cfg(input_path);
#ifdef SARADC_ENABLE
    enum AUD_CHANNEL_MAP_T sar_ch_map = (ch_map | ANA1607_SAR_ADC_CH);
    ch_map &= ~ANA1607_SAR_ADC_CH;
    if (sar_ch_map == ANA1607_SAR_ADC_CH) {
        analog_aud_vad_adc_enable(en);
    }
#endif
    if (current_driver != NULL && ch_map) {
        current_driver->aud_codec_adc_enable(ANA_CODEC_USER_ADC, input_path, ch_map, en);
    }
    analog_aud_enable_vmic(ANA_CODEC_USER_ADC, dev, en);
}

void analog_aud_codec_adc2_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    dev = hal_codec_get_input_path_cfg(input_path);

    if (current_driver != NULL) {
        current_driver->aud_codec_adc_enable(ANA_CODEC_USER_ADC2, input_path, ch_map, en);
    }
    analog_aud_enable_vmic(ANA_CODEC_USER_ADC2, dev, en);
}

void analog_aud_codec_adc3_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    dev = hal_codec_get_input_path_cfg(input_path);

    if (current_driver != NULL) {
        current_driver->aud_codec_adc_enable(ANA_CODEC_USER_ADC3, input_path, ch_map, en);
    }
    analog_aud_enable_vmic(ANA_CODEC_USER_ADC3, dev, en);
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

static void analog1607_aud_codec_speaker_enable(bool en)
{
    ana_spk_req = en;
    analog_aud_codec_config_speaker();
}

void analog_aud_codec_speaker_enable(bool en)
{
    analog1607_aud_codec_speaker_enable(en);
}

static void analog1607_aud_codec_dac_enable(bool en)
{
    if (en) {
        analog_aud_enable_codec_common(ANA_CODEC_USER_DAC, true);
        analog_aud_enable_adda_common(ANA_CODEC_USER_DAC, true);
        pmu_codec_hppa_enable(1);
        analog_aud_enable_dac(CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV);
#if !defined(AUDIO_OUTPUT_DC_CALIB_ANA) && !defined(AUDIO_OUTPUT_DC_CALIB)
        analog_aud_delay(1);
        analog1607_aud_codec_speaker_enable(true);
#endif
    } else {
#if !defined(AUDIO_OUTPUT_DC_CALIB_ANA) && !defined(AUDIO_OUTPUT_DC_CALIB)
        analog1607_aud_codec_speaker_enable(false);
        analog_aud_delay(1);
#endif
        analog_aud_enable_dac(0);
        pmu_codec_hppa_enable(0);
        analog_aud_enable_adda_common(ANA_CODEC_USER_DAC, false);
        analog_aud_enable_codec_common(ANA_CODEC_USER_DAC, false);
    }
}

void analog_aud_codec_dac_enable(bool en)
{
    analog1607_aud_codec_dac_enable(en);
}

static void analog1607_aud_codec_open(void)
{
    analog_aud_vcodec_enable(ANA_CODEC_USER_CODEC, true);
}

void analog_aud_codec_open(void)
{
    analog1607_aud_codec_open();
}

static void analog1607_aud_codec_close(void)
{
    analog1607_aud_codec_speaker_enable(false);
    analog_aud_delay(1);
    analog1607_aud_codec_dac_enable(false);

    analog_aud_vcodec_enable(ANA_CODEC_USER_CODEC, false);
}

void analog_aud_codec_close(void)
{
    analog1607_aud_codec_close();
}

static void analog1607_aud_codec_mute(void)
{
#ifndef AUDIO_OUTPUT_DC_CALIB
    //analog_codec_tx_pa_gain_sel(0);
#endif

    ana_spk_muted = true;
    analog_aud_codec_config_speaker();
}

void analog_aud_codec_mute(void)
{
    analog1607_aud_codec_mute();
}

static void analog1607_aud_codec_nomute(void)
{
    ana_spk_muted = false;
    analog_aud_codec_config_speaker();

#ifndef AUDIO_OUTPUT_DC_CALIB
    //analog_aud_set_dac_gain(dac_gain);
#endif
}

void analog_aud_codec_nomute(void)
{
    analog1607_aud_codec_nomute();
}

int analog_debug_config_audio_output(bool diff)
{
    return 0;
}

int analog1607_debug_config_codec(uint16_t mv)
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

static void analog1607_rpcsvr_freq_pll_config(uint32_t freq, uint32_t div)
{
    RPC_DBG(1, "%s: freq=%d, div=%d", __func__, freq, div);
    analog_aud_freq_pll_config(freq, div);
}

void analog_rpcsvr_freq_pll_config(uint32_t freq, uint32_t div)
{
    analog1607_rpcsvr_freq_pll_config(freq, div);
}

static void analog1607_rpcsvr_osc_clk_enable(bool en)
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
    analog1607_rpcsvr_osc_clk_enable(en);
}

static void analog1607_rpcsvr_codec_open(bool en)
{
    RPC_DBG(1, "%s: en=%d", __func__, en);
    analog_aud_vcodec_enable(ANA_CODEC_USER_VAD, en);
}

void analog_rpcsvr_codec_open(bool en)
{
    if (current_driver != NULL) {
        current_driver->rpcsvr_codec_open(en);
    }
    analog1607_rpcsvr_codec_open(en);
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

void BOOT_TEXT_FLASH_LOC analog_vcm_pmu_only(bool enable)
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
            analog_read(ANA_REG_86, &val);
            val |= REG_CODEC_VCM_EN_VCM;
            analog_write(ANA_REG_86, val);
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
            analog_read(ANA_REG_86, &val);
            val &= ~REG_CODEC_VCM_EN_VCM;
            analog_write(ANA_REG_86, val);
        }
    }
    vcm_map &= ~user;
    int_unlock(lock);
}

// DAC dc calib use comp
void analog_aud_dre_dc_sel(bool en)
{
    uint16_t val;
    analog_read(ANA_REG_0F, &val);
    if (en) {
        val |= ANADRE_DC_SEL_L;
    } else {
        val &= ~ANADRE_DC_SEL_L;
    }
    analog_write(ANA_REG_0F, val);
    analog_read(ANA_REG_1E, &val);
    if (en) {
        val |= ANADRE_DC_SEL_R;
    } else {
        val &= ~ANADRE_DC_SEL_R;
    }
    analog_write(ANA_REG_1E, val);
}

void analog_aud_dc_calib_set_dre_ana_dc(uint32_t offs, uint16_t dc_offs_l, uint16_t dc_offs_r)
{
    uint16_t val;

    TRACE(0, "set_dre_ana_dc offs = %d, dc_offs_l = 0x%x, dc_offs_r = 0x%x", offs, dc_offs_l, dc_offs_r);
    analog_read(ANA_REG_0C + (uint16_t)offs, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL_1, dc_offs_l);
    analog_write(ANA_REG_0C + (uint16_t)offs, val);

    analog_read(ANA_REG_1B + (uint16_t)offs, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITR_1, dc_offs_r);
    analog_write(ANA_REG_1B + (uint16_t)offs, val);
}

static void analog_aud_codec_set_dre_gain(uint16_t gain_val_l, uint16_t gain_val_r)
{
    uint16_t val;

    analog_read(ANA_REG_02, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_DRE_GAIN_L, gain_val_l);
    analog_write(ANA_REG_02, val);

    analog_read(ANA_REG_12, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_DRE_GAIN_R, gain_val_r);
    analog_write(ANA_REG_12, val);
}

// DC CALIB GET EFUSE
#ifdef AUD_DC_CALIB_USE_EFUSE_VAL
static uint16_t ana_set_dc_calib_val(uint8_t ana_gain, uint16_t *dc_l, uint16_t *dc_r)
{
    if (ana_gain == analog_aud_get_max_dre_gain()) {
        pmu_get_efuse(PMU_EFUSE_PAGE_1B, dc_l);
        pmu_get_efuse(PMU_EFUSE_PAGE_1C, dc_r);
    } else {
        pmu_get_efuse(PMU_EFUSE_PAGE_1D, dc_l);
        pmu_get_efuse(PMU_EFUSE_PAGE_30, dc_r);
    }
    TRACE(0, "ana_gain = 0x%x, dc_l = 0x%x, dc_r = 0x%x", ana_gain, *dc_l, *dc_r);

    return 0;
}
#endif

/* 1607 dac dc calib use sdm1b*/
static void analog_aud_codec_sdm1b_enable(bool on)
{
    uint16_t val = 0;

    analog_codec_enable_vcm_buffer(on);

    // dac analog enable default mute
    analog1607_aud_codec_dac_enable(on);
    if (on) {
        analog_aud_enable_dac(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
        analog_aud_delay(200);
        analog_aud_enable_dac_pa(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);

        // dre_gain_sel ctrl
        analog_read(ANA_REG_08, &val);
        val &= ~DRE_GAIN_SEL_L;
        analog_write(ANA_REG_08, val);
        analog_read(ANA_REG_18, &val);
        val &= ~DRE_GAIN_SEL_R;
        analog_write(ANA_REG_18, val);

        // sdm1b enable
        val = REG_SDM1B_RSTB | REG_SDM1B_EN;
        analog_write(ANA_REG_30, val);

        val = REG_SDM1B_SOFT_RESETN | REG_CLK_SDM1B_GATE_EN;
        analog_write(ANA_REG_31, val);

        val = SDM1B_DOWN_SEL(4) | SDM1B_ENABLE;
        analog_write(ANA_REG_32, val);

        val = SDM1B_SINC3_DSR | SDM1B_SINC2_DSR(3) | SDM1B_SINC1_DSR(3) | SDM1B_SINC3_CAS(0)
            | SDM1B_SINC2_CAS(0) | SDM1B_SINC1_CAS(0);
        analog_write(ANA_REG_3E, val);

        analog_read(ANA_REG_40, &val);
        val = SET_BITFIELD(val, REG_OFFSET_BIT, 0xf);
        analog_write(ANA_REG_40, val);
    } else {
        analog_aud_enable_dac_pa(0);
        analog_aud_enable_dac(0);

        // sdm1b disable
        analog_read(ANA_REG_40, &val);
        val = SET_BITFIELD(val, REG_OFFSET_BIT, 0);
        analog_write(ANA_REG_40, val);

        val = 0;
        analog_write(ANA_REG_30, val);
        analog_write(ANA_REG_31, val);
        analog_write(ANA_REG_32, val);
        analog_write(ANA_REG_3E, val);

        analog_read(ANA_REG_08, &val);
        val |= DRE_GAIN_SEL_L;
        analog_write(ANA_REG_08, val);
        analog_read(ANA_REG_18, &val);
        val |= DRE_GAIN_SEL_R;
        analog_write(ANA_REG_18, val);
    }
}

static void analog_aud_codec_get_sdm1b_val(uint32_t *sdm1b_val)
{
    uint16_t val;
    uint16_t sdm1b_15_0, sdm1b_19_16;
    uint32_t sdm1b = 0x7ffff, sdm1b_val_min = 0xfffff, sdm1b_val_max = 0;
    *sdm1b_val = 0;

    for (int i = 0; i < COMP_VAL_GET_SUM_CNT; i++) {
        analog_write(ANA_REG_3F, 0x0);
        val = SDM1B_READ_EN;
        analog_write(ANA_REG_3F, val);
        analog_aud_delay(1);

        analog_read(ANA_REG_3D, &sdm1b_19_16);
        analog_read(ANA_REG_3C, &sdm1b_15_0);
        sdm1b = (uint32_t)(sdm1b_19_16 << 16) + sdm1b_15_0;
        // Set i > 20 to ensure DC stability.
        if (i > 20) {
            if (sdm1b > sdm1b_val_max) {
                sdm1b_val_max = sdm1b;
            }
            if (sdm1b < sdm1b_val_min) {
                sdm1b_val_min = sdm1b;
            }
            *sdm1b_val += sdm1b;
        }

        analog_write(ANA_REG_3F, 0x0);
        analog_aud_delay(1);
    }
    *sdm1b_val /= (COMP_VAL_GET_SUM_CNT - 20);
    TRACE(0, "[%s] sdm1b_val = 0x%x(%d)", __func__, *sdm1b_val, *sdm1b_val - 0x7ffff);
    TRACE_DUMMY(0, "[%s] sdm1b_val_max = 0x%x, sdm1b_val_min = 0x%x, delta = %d", __func__,
        sdm1b_val_max, sdm1b_val_min, sdm1b_val_max - sdm1b_val_min);
}

static bool POSSIBLY_UNUSED analog_aud_dac_dc_do_calib_use_sdm1b(uint32_t *ana_dc_offset_l, uint32_t *ana_dc_offset_r)
{
    int16_t i;
    uint16_t val;
    uint32_t target_dc;
    uint32_t dc_l;
    uint16_t regval_l = 0;
    bool success = false;
    int ch_l_done = 0;
    int32_t weight_a, weight_b;
    int32_t weight_mid = 0;
    int32_t det_l = 0;
    int32_t orig_det = 0;

    analog1607_aud_dc_calib_set_value(0, 0);

    // ADC short
    TRACE(1, "\nsdm1b Adc only\n");
    analog_read(ANA_REG_30, &val);
    val = SET_BITFIELD(val, REG_SDM1B_OFFSET_CAL_S, 0x6);
    analog_write(ANA_REG_30, val);
    analog_aud_delay(100);
    analog_aud_codec_get_sdm1b_val(&target_dc);

    // DAC TO ADC
    TRACE(1, "\nsdm1b Dac to Adc\n");
    analog_read(ANA_REG_30, &val);
    val = SET_BITFIELD(val, REG_SDM1B_OFFSET_CAL_S, 0x12);
    analog_write(ANA_REG_30, val);
    analog_aud_codec_get_sdm1b_val(&dc_l);

    orig_det = target_dc - dc_l;
    TRACE(0, "orig_det: %d", orig_det);

    int32_t dac_l_dc_value[ANA_DC_SIGN_BIT];
    int32_t max_dac_l_dc = 0;
    for (uint16_t reg_bit = 0; reg_bit < ANA_DC_SIGN_BIT; reg_bit++) {
        regval_l = (1 << reg_bit);
        if (orig_det < 0) {
            regval_l |= (1 << ANA_DC_SIGN_BIT);
        }
        analog1607_aud_dc_calib_set_value(regval_l, regval_l);

        analog_aud_codec_get_sdm1b_val(&dc_l);
        det_l = target_dc - dc_l;

        dac_l_dc_value[reg_bit] = orig_det - det_l;
    }

    for (uint16_t reg_bit = 0; reg_bit < ANA_DC_SIGN_BIT; reg_bit++) {
        max_dac_l_dc += ABS(dac_l_dc_value[reg_bit]);
        TRACE(0, "[%d] dc_l: %d", reg_bit, dac_l_dc_value[reg_bit]);
    }

    weight_a = -max_dac_l_dc;
    weight_b = max_dac_l_dc;

    analog1607_aud_dc_calib_set_value(0, 0);
    TRACE(0, "init [%d, %d]", weight_a, weight_b);

    analog_aud_codec_get_sdm1b_val(&dc_l);
#ifdef XZX_CODE
    // det_l still holds the value of the last bit test above. If that one was small, the loop below
    // would stop at once with weight_mid = 0 and report success without any calibration.
    det_l = target_dc - dc_l;
#endif

    // weight_mid = (weight_a + weight_b) / 2;
    // DAC TO ADC
    for (i = ANA_DC_REG_BIT_MAX_WIGHT; i >= 0;) {
        if (ABS(det_l) < DC_DET_GATE) {
            ch_l_done = 1;
            TRACE(1, "[%d]: DONE: comp_val_l=%x", i, weight_mid);
            break;
        }
        if (!ch_l_done) {
            weight_mid = (weight_a + weight_b) / 2;
            regval_l = analog_aud_dc_diff_to_val(weight_mid, dac_l_dc_value);
            analog1607_aud_dc_calib_set_value(regval_l, regval_l);
            analog_aud_codec_get_sdm1b_val(&dc_l);
            det_l = target_dc - dc_l;
            if (det_l < 0) {
                weight_a = weight_mid;
            } else {
                weight_b = weight_mid;
            }
        }
        TRACE(0, "[%d]: dc_l=0x%x, det_l=%d", i, dc_l, det_l);
        TRACE(0, "[%d, %d], diff(%d)2val(0x%x)", weight_a, weight_b, weight_mid, regval_l);
        i--;
    }

    TRACE(0, "dac dc calib result = %d ", det_l);
    if (ABS(det_l) < DC_DET_GATE_ERR || ch_l_done) {
        success = true;
    } else {
#ifdef XZX_CODE
        // Reported by codec_dac_dc_auto_load(), the factory test reads it over SPP
        TRACE(0, "dac dc calib result = %d EXCEED DC_DET_GATE_ERR = %d", det_l, DC_DET_GATE_ERR);
#else
        ASSERT(false, "dac dc calib result = %d EXCEED DC_DET_GATE_ERR = %d", det_l, DC_DET_GATE_ERR);
#endif
    }

    analog1607_aud_dc_calib_set_value(0, 0);
    regval_l = analog_aud_dc_diff_to_val(weight_mid, dac_l_dc_value);
    *ana_dc_offset_l = regval_l;
    *ana_dc_offset_r = regval_l;

    return success;
}

static void analog_aud_dac_calib_sel(enum AUD_CHANNEL_MAP_T ch_map)
{
    uint16_t val;

    if (ch_map == AUD_CHANNEL_MAP_CH0) {
        analog_read(ANA_REG_07, &val);
        val |= REG_CODEC_TX_VO2AD_CH_SEL_L;
        analog_write(ANA_REG_07, val);

        analog_read(ANA_REG_17, &val);
        val &= ~REG_CODEC_TX_VO2AD_CH_SEL_R;
        analog_write(ANA_REG_17, val);
    } else if (ch_map == AUD_CHANNEL_MAP_CH1) {
        analog_read(ANA_REG_07, &val);
        val &= ~REG_CODEC_TX_VO2AD_CH_SEL_L;
        analog_write(ANA_REG_07, val);

        analog_read(ANA_REG_17, &val);
        val |= REG_CODEC_TX_VO2AD_CH_SEL_R;
        analog_write(ANA_REG_17, val);
    }
}

#ifdef AUDIO_OUTPUT_SET_LARGE_DIG_DC
#define DAC_DIG_DC_OFFSET (0x2579)
#else
#define DAC_DIG_DC_OFFSET (0)
#endif
int analog_aud_sdm1b_calib_dac_dc(void)
{
    uint32_t ana_dc_l = 0, ana_dc_r = 0;
    uint32_t num;
    int i;
    int ret = 0;
    bool success;
    struct HAL_CODEC_DAC_DRE_CALIB_CFG_T *cfg, *comp_calib_cfg;

    if (GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC) == 0) {
        TRACE(0, "%s: codec_dac_dev=%x should not calib 1607 dac", __func__, codec_dac_dev);
        goto _exit;
    }

    // clk enable
    analog_aud_pll_open(ANA_AUD_PLL_USER_CODEC);

    // dac mute
    analog_aud_codec_sdm1b_enable(true);
    analog_aud_delay(200);

    // enbale ana dc composition
    analog1607_aud_dc_calib_enable(true);

    // disable ana dre sel
    analog_aud_dre_dc_sel(false);

#ifdef AUDIO_OUTPUT_SET_LARGE_DIG_DC
    struct HAL_CODEC_CONFIG_T codec_cfg;
    hal_codec_open(HAL_CODEC_ID_0);
    memset(&codec_cfg, 0, sizeof(codec_cfg));
    codec_cfg.bits = 24;
    codec_cfg.sample_rate = AUD_SAMPRATE_48000;
    codec_cfg.channel_num = 2;
    codec_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    codec_cfg.vol = 10;
    codec_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
    codec_cfg.set_flag = HAL_CODEC_CONFIG_ALL;
    hal_codec_setup_stream(HAL_CODEC_ID_0, AUD_STREAM_PLAYBACK, &codec_cfg);
    hal_codec_start_interface(HAL_CODEC_ID_0, AUD_STREAM_PLAYBACK, false);
    hal_codec_start_stream(HAL_CODEC_ID_0, AUD_STREAM_PLAYBACK);
#endif

    hal_codec_dac_dre_init_calib_cfg();
    comp_calib_cfg = hal_codec_dac_dre_get_calib_cfg(&num);
    if (comp_calib_cfg == NULL || num == 0) {
        TRACE(1, "%s: invalid calib_cfg=%x or num=%d", __func__, (int)comp_calib_cfg, num);
        ret = -1;
        goto _exit0;
    }

    uint16_t dac_dc_calib_resp_ch = 0;
    bool calib_ch_l = 0, calib_ch_r = 0;
    TRACE(0, "\nDAC CALIB CH0\n");
#ifdef AUDIO_OUTPUT_DC_CALIB_DUAL_CHAN
_calib_twice:
#endif
    TRACE(0, "dac_dc_calib_resp_ch = %d", dac_dc_calib_resp_ch);
    if (dac_dc_calib_resp_ch == 0) {
        calib_ch_l = true;
        calib_ch_r = false;
    } else if (dac_dc_calib_resp_ch == 1) {
        calib_ch_l = false;
        calib_ch_r = true;
    }
    analog_aud_dac_calib_sel(AUD_CHANNEL_MAP_CH0 << dac_dc_calib_resp_ch);

    for (i = 0, cfg = comp_calib_cfg; i < num; i++, cfg++) {
        // set ana gain step
        int32_t dac_dig_dc_offset = 0;

        analog_aud_codec_set_dre_gain(cfg->ana_gain, cfg->ana_gain);
        TRACE(0,"cfg->ana_gain = 0x%x", cfg->ana_gain);
        analog_aud_delay(1);
        if (cfg->ana_gain != analog_aud_get_max_dre_gain()) {
            dac_dig_dc_offset = DAC_DIG_DC_OFFSET;
        }
        hal_codec_dac_dc_offset_enable(dac_dig_dc_offset, dac_dig_dc_offset);

        // do calib
#ifdef AUD_DC_CALIB_USE_EFUSE_VAL
        ana_set_dc_calib_val(cfg->ana_gain, (uint16_t*)&ana_dc_l, (uint16_t*)&ana_dc_r);
#else
        success = analog_aud_dac_dc_do_calib_use_sdm1b(&ana_dc_l, &ana_dc_r);
#endif
        if ((codec_dac_dev & MCU_CODEC_DAC_L) && calib_ch_l) {
            cfg->ana_dc_l = (uint16_t)ana_dc_l;
            cfg->valid |= success ? DAC_DC_SET_VALID_CH(1 << 0) : 0;
#ifdef XZX_CODE
            if (!success) {
                cfg->valid &= ~(1 << 0);
                ret = -1;
            }
#endif
        }
        if ((codec_dac_dev & MCU_CODEC_DAC_R) && calib_ch_r) {
            cfg->ana_dc_r = (uint16_t)ana_dc_r;
            cfg->valid |= success ? DAC_DC_SET_VALID_CH(1 << 1) : 0;
#ifdef XZX_CODE
            if (!success) {
                cfg->valid &= ~(1 << 1);
                ret = -1;
            }
#endif
        }
        analog1607_aud_dc_calib_set_value(0, 0);
        hal_codec_dac_dc_offset_enable(0, 0);
        TRACE(0,"ana_dc_l=0x%x, ana_dc_r=0x%x", cfg->ana_dc_l, cfg->ana_dc_r);
    }

    // ana_dc_calib_check_valid();
    for (i = 0, cfg = comp_calib_cfg; i < num; i++, cfg++) {
        float gain_comp_l;

        if (i == 0) {
            gain_comp_l = 1;
        } else {
            gain_comp_l = 8.45;
        }
        if ((codec_dac_dev & MCU_CODEC_DAC_L) && calib_ch_l) {
            cfg->dc_l = i ? DAC_DIG_DC_OFFSET : 0;
            cfg->gain_l = gain_comp_l;
            cfg->valid |= DAC_DC_SET_VALID_CH(1 << 2);
        }
        if ((codec_dac_dev & MCU_CODEC_DAC_R) && calib_ch_r) {
            cfg->dc_r = i ? DAC_DIG_DC_OFFSET : 0;
            cfg->gain_r = gain_comp_l;
            cfg->valid |= DAC_DC_SET_VALID_CH(1 << 3);
        }
        TRACE(1, "AUTO CALIB DAC GAIN: ana_gain = %d, L*1000 = %d ",
            cfg->ana_gain, (int)(gain_comp_l * 1000));
    }
    // ana_dc_calib_get_dig_gain();

#ifdef AUDIO_OUTPUT_DC_CALIB_DUAL_CHAN
    if (dac_dc_calib_resp_ch == 0) {
        TRACE(0, "\nDAC CALIB CH1\n");
        dac_dc_calib_resp_ch++;
        goto _calib_twice;
    }
#endif

_exit0:
#ifdef AUDIO_OUTPUT_SET_LARGE_DIG_DC
    hal_codec_stop_stream(HAL_CODEC_ID_0, AUD_STREAM_PLAYBACK);
    hal_codec_stop_interface(HAL_CODEC_ID_0, AUD_STREAM_PLAYBACK);
    hal_codec_close(HAL_CODEC_ID_0);
#endif
    // enable ana dre sel
    analog_aud_dre_dc_sel(true);

    // close dac
    analog_aud_codec_sdm1b_enable(false);

    // clk disable
    analog_aud_pll_close(ANA_AUD_PLL_USER_CODEC);
_exit:

    return ret;
}

void analog_aud_adc_dc_auto_calib_enable(enum AUD_CHANNEL_MAP_T ch_map, bool on)
{
    if (current_driver != NULL) {
        current_driver->aud_adc_dc_auto_calib_enable(ch_map, on);
    }
}

static void analog_aud_adc_dc_calib_set_step(enum AUD_CHANNEL_MAP_T ch_map, uint16_t step)
{
    if (current_driver != NULL) {
        current_driver->aud_adc_dc_calib_set_step(ch_map, step);
    }
}

static void analog_aud_adc_dc_calib_offset_update_enable(enum AUD_CHANNEL_MAP_T ch_map, bool on)
{
    if (current_driver != NULL) {
        current_driver->aud_adc_dc_calib_offset_update_enable(ch_map, on);
    }
}

static void analog_aud_adc_dc_calib_offset_update(enum AUD_CHANNEL_MAP_T ch_map, uint16_t value)
{
    if (current_driver != NULL) {
        current_driver->aud_adc_dc_calib_offset_update(ch_map, value);
    }
}

void analog_aud_adc_dc_offset_update(enum AUD_CHANNEL_MAP_T ch_map, uint16_t calib_step, uint16_t calib_value)
{
    analog_aud_adc_dc_calib_set_step(ch_map, calib_step);
    analog_aud_adc_dc_calib_offset_update(ch_map, calib_value);
    analog_aud_adc_dc_calib_offset_update_enable(ch_map, true);
}

void analog_aon_pu_osc_enable(enum ANA_AON_PU_OSC_USER_T user, int enable)
{
    uint32_t lock;
    uint16_t val;

    if (user >= ANA_AON_PU_OSC_USER_QTY) {
        return;
    }

    lock = int_lock();
    if (enable) {
        if (aon_pu_osc_user_map == 0) {
            analog_read(ANA_REG_81, &val);
            val |= REG_CODEC_CLKMUX_PU_OSC;
            analog_write(ANA_REG_81, val);
        }
        aon_pu_osc_user_map |= (1 << user);
    } else {
        aon_pu_osc_user_map &= ~(1 << user);
        if (aon_pu_osc_user_map == 0) {
            analog_read(ANA_REG_81, &val);
            val &= ~REG_CODEC_CLKMUX_PU_OSC;
            analog_write(ANA_REG_81, val);
        }
    }
    int_unlock(lock);
}

void analog_reg_val_print(void)
{
    uint16_t val, reg;
    uint16_t reg_s = 0x0;
    uint16_t reg_e = 0x3f;

    TRACE(0, "%s start", __func__);
    for (reg = reg_s; reg <= reg_e; reg++) {
        analog_read(reg, &val);
        TRACE_IMM(0, "ITNANA reg 0x%04X=0x%04X", reg, val);
    }
}

#ifdef PRESSURE_ENABLE
void analog_aud_sar_adc_press_enable(bool enable)
{
    enum ANA_CODEC_USER_T user;
    user = ANA_CODEC_USER_PRESSURE;

    analog_aud_enable_sar_adc(user, enable);
    // analog_aud_enable_vmic(user, AUD_VMIC_MAP_VMIC1, enable); // Recommended decoupling capacitor: 1 µF
}

int analog_aud_sar_adc_pressure_data_get(void)
{
    uint16_t val;
    analog_read(ANA_REG_108, &val);
    return val;
}
#endif
