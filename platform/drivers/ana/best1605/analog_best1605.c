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
#include CHIP_SPECIFIC_HDR(rc)
#include CHIP_SPECIFIC_HDR(extanalog)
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

#if !defined(SLEEP_PD_CURRENT_TEST) || defined(RC_USE_VCM) || defined(CAPSENSOR_ENABLE) || defined(CAPSENSOR_LEAKAGE_WORKAROUND)
#define VCM_ON
#endif

#define VCM_LOW_VCM_VAL                     7
// Not using 1uF
#define VCM_CAP_100NF

#define DAC_DC_CALIB_BIT_WIDTH              14

#define DAC_DC_ADJUST_STEP                  90

#define DEFAULT_ANC_FF_ADC_GAIN_DB          9
#define DEFAULT_ANC_FB_ADC_GAIN_DB          9
#define DEFAULT_ANC_TT_ADC_GAIN_DB          9
#define DEFAULT_VOICE_ADC_GAIN_DB           12

#ifndef ANALOG_ADC_A_GAIN_DB
#if defined(ANC_APP) && defined(ANC_FF_ENABLED) && ((ANC_FF_MIC_CH_L == AUD_CHANNEL_MAP_CH0) || (ANC_FF_MIC_CH_R == AUD_CHANNEL_MAP_CH0))
#define ANALOG_ADC_A_GAIN_DB                DEFAULT_ANC_FF_ADC_GAIN_DB
#elif defined(ANC_APP) && defined(ANC_FB_ENABLED) && ((ANC_FB_MIC_CH_L == AUD_CHANNEL_MAP_CH0) || (ANC_FB_MIC_CH_R == AUD_CHANNEL_MAP_CH0))
#define ANALOG_ADC_A_GAIN_DB                DEFAULT_ANC_FB_ADC_GAIN_DB
#elif defined(ANC_APP) && (defined(AUDIO_ANC_TT_HW)||defined(PSAP_APP)) && ((ANC_TT_MIC_CH_L == AUD_CHANNEL_MAP_CH0) || (ANC_TT_MIC_CH_R == AUD_CHANNEL_MAP_CH0))
#define ANALOG_ADC_A_GAIN_DB                DEFAULT_ANC_TT_ADC_GAIN_DB
#else
#define ANALOG_ADC_A_GAIN_DB                DEFAULT_VOICE_ADC_GAIN_DB
#endif
#endif

#ifndef LINEIN_ADC_GAIN_DB
#define LINEIN_ADC_GAIN_DB                  0
#endif

#ifndef CFG_HW_AUD_MICKEY_DEV
#define CFG_HW_AUD_MICKEY_DEV               (AUD_VMIC_MAP_VMIC1)
#endif

#ifndef ANC_VMIC_CFG
#define ANC_VMIC_CFG                        (AUD_VMIC_MAP_VMIC1)
#endif

// #define PMU_CLK_SEL_PLL                     RESERVED_ANA_15_0(1 << 2)

#define DAC_DC_SET_VALID_CH(c)              (DAC_DC_VALID_MARK | ((c) & 0xF))
#define DAC_DC_GET_VALID_CH(v)              ((v) & 0xF)
#define DAC_DC_GET_VALID_MARK(v)            ((v) & (~(0xF)))
#define CODEC_COMP_DIV                      12 * 8
#define COMP_VAL_GET_SUM_CNT                101

#define ANA_DC_SIGN_BIT                     (13)
#define ANA_DC_REG_MSB_POS                  (12)

struct ANALOG_PLL_CFG_T {
    uint32_t freq;
    uint8_t div;
    uint64_t val;
    uint64_t pll_freq;
};

#ifdef ANC_PROD_TEST
#define OPT_TYPE
#else
#define OPT_TYPE                        const
#endif

static OPT_TYPE POSSIBLY_UNUSED uint16_t vcodec_mv = (uint16_t)(VCODEC_VOLT * 1000);

static uint32_t ext_pmu_codec = 0;
static uint32_t max_ana_mic_ch_num = 0;
static bool ana_spk_req;
static bool ana_spk_muted;
static bool ana_spk_enabled;

static bool anc_calib_mode;

static enum ANA_CODEC_USER_T codec_common_map;
static enum ANA_CODEC_USER_T adda_common_map;
static enum ANA_CODEC_USER_T vcodec_map;
static enum ANA_CODEC_USER_T adc_map[MAX_ANA1605_MIC_CH_NUM];
static enum ANA_CODEC_USER_T vmic_map[MAX_VMIC_CH_NUM];

static enum ANA_AUD_PLL_USER_T ana_aud_pll_map;

static BOOT_BSS_LOC bool vcm_pmu_only;

static enum ANA_VCM_USER_T vcm_map;

static uint16_t codec_dac_dev;

static bool ana_dac_dc_calib_status = false;

#ifdef ANC_APP
#ifndef DYN_ADC_GAIN
#define DYN_ADC_GAIN
#endif
#if defined(ANC_FF_MIC_CH_L)
#if defined(ANC_TT_MIC_CH_L)
static int8_t anc_tt_gain_db_l;
#endif
#endif
#if defined(ANC_FF_MIC_CH_R)
#if defined(ANC_TT_MIC_CH_R)
static int8_t anc_tt_gain_db_r;
#endif
#endif
#endif

#if defined (VOICE_DETECTOR_SENS_EN) || defined (VOICE_DETECTOR_EN)
#error "The best1603 sensor don`t have VAD or CODEC!"
#endif

static bool rpcsvr_osc_enable = false;

static bool rc_osc_en;
static bool codec_osc_en;

static uint8_t aon_pu_osc_user_map;

static const int8_t adc_db[] = { -9, -6, -3, 0, 3, 6, 9, 12, };

static const int8_t tgt_adc_db[MAX_ANA1605_MIC_CH_NUM] = {
    ANALOG_ADC_A_GAIN_DB,
};

#ifdef DYN_ADC_GAIN
static int8_t dyn_adc_gain_db[MAX_ANA1605_MIC_CH_NUM];
STATIC_ASSERT(sizeof(dyn_adc_gain_db) == sizeof(tgt_adc_db), "dyn_adc_gain_db should have the same type and size as tgt_adc_db");
#endif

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
        case PMU_CHIP_TYPE_1813:
            current_driver = &analog1813_driver;
            break;

        case PMU_CHIP_TYPE_1806P:
            current_driver = &analog1806p_driver;
            break;

        case PMU_CHIP_TYPE_1810P:
            current_driver = &analog1810p_driver;
            break;

        default:
            current_driver = NULL;
            break;
    }

    if (current_driver != NULL) {
        ext_pmu_codec = pmu_type;
    }
}

uint32_t analog_aud_get_max_ana_mic_num(void)
{
    return max_ana_mic_ch_num;
}

static void analog_aud_max_ana_mic_num_init(void)
{
    uint32_t pmu_type = pmu_get_chip_type();

    switch (pmu_type) {
        case PMU_CHIP_TYPE_1813:
            max_ana_mic_ch_num = MAX_ANA1813_MIC_CH_NUM;
            break;

        case PMU_CHIP_TYPE_1806P:
            max_ana_mic_ch_num = MAX_ANA1806P_MIC_CH_NUM;
            break;

        default:
            max_ana_mic_ch_num = MAX_ANA1605_MIC_CH_NUM;
            break;
    }
}

void analog_aud_freq_pll_config(uint32_t freq, uint32_t div)
{
    // CODEC_FREQ is likely 24.576M (48K series) or 22.5792M (44.1K series)
    // PLL_nominal = CODEC_FREQ * CODEC_DIV
    // PLL_cfg_val = ((CODEC_FREQ * CODEC_DIV) / OSC) * (1 << 28)

    int i, j;
    uint64_t PLL_cfg_val, pll_freq;
    uint32_t crystal;

    if (pll_cfg_idx < ARRAY_SIZE(ana_pll_cfg) &&
            ana_pll_cfg[pll_cfg_idx].freq == freq &&
            ana_pll_cfg[pll_cfg_idx].div == div) {
        return;
    }

    crystal = hal_cmu_get_crystal_freq();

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
        pll_freq = ana_pll_cfg[pll_cfg_idx].pll_freq;
    } else {
        if (j < ARRAY_SIZE(ana_pll_cfg)) {
            pll_cfg_idx = j;
        } else {
            pll_cfg_idx = 0;
        }
        pll_freq = freq * div;
        PLL_cfg_val = ((uint64_t)(1 << 25) * pll_freq + crystal / 2) / crystal;
        ana_pll_cfg[pll_cfg_idx].freq = freq;
        ana_pll_cfg[pll_cfg_idx].div = div;
        ana_pll_cfg[pll_cfg_idx].val = PLL_cfg_val;
        ana_pll_cfg[pll_cfg_idx].pll_freq = pll_freq;
    }
    pmu_bbpll_calib_update(pll_freq);
    pmu_bbpll_pll_update(PLL_cfg_val);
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

    pmu_bbpll_pll_update(new_pll);
}

void analog_aud_pll_set_dig_div(uint32_t div)
{
    pmu_bbpll_set_dig_div(div);
}

void analog_aud_clk_sel(enum ANA_CODEC_CLOCK_T clk_sel)
{
    uint16_t val;
    uint16_t div = 0;
    bool iopmu_pu = false;

    if (clk_sel == ANA_CODEC_DIGCORE) {
#ifndef PMU_LOW_POWER_CLOCK
        div = 1;
#endif
    } else if (clk_sel == ANA_CODEC_OSC) {
        div = 1;
    } else if (clk_sel == ANA_CODEC_PLL) {
        div = 1;
        iopmu_pu = true;
    }

    analog_read(ANA_REG_25, &val);
    val = SET_BITFIELD(val, REG_CK26M_SEL, clk_sel);
    val = SET_BITFIELD(val, REG_CLK_26M_DIV, div);
    analog_write(ANA_REG_25, val);

    analog_read(ANA_REG_81, &val);
    if (iopmu_pu) {
        val |= REG_PU_CK24M_4IOPMU;
    } else {
        val &= ~REG_PU_CK24M_4IOPMU;
    }
    analog_write(ANA_REG_81, val);
}

static void analog1605_aud_osc_clk_enable(bool enable)
{
    uint16_t val;
    uint32_t lock;

    lock = int_lock();
    codec_osc_en = enable;
    if (enable) {
        analog_read(ANA_REG_84, &val);
        val |= REG_CRYSTAL_SEL;
        analog_write(ANA_REG_84, val);
        analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_CODEC, true);
#if 0
        analog_read(ANA_REG_3C, &val);
        val |= CFG_TX_CLK_INV;
        analog_write(ANA_REG_3C, val);
#endif
    } else {
#if 0
        analog_read(ANA_REG_3C, &val);
        val &= ~CFG_TX_CLK_INV;
        analog_write(ANA_REG_3C, val);
#endif
        analog_read(ANA_REG_84, &val);
        val &= ~REG_CRYSTAL_SEL;
        analog_write(ANA_REG_84, val);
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
    analog1605_aud_osc_clk_enable(enable);
}

void analog_aud_pll_clk_enable(bool enable)
{
    uint16_t val_24, val_84;

    analog_read(ANA_REG_24, &val_24);
    analog_read(ANA_REG_84, &val_84);

    if (enable) {
        val_24 |= REG_PU_OSC_PLL24MADC | REG_PU_OSC_PLL24MDAC;
        val_84 |= REG_EXTPLL_SEL;
    } else {
        val_24 &= ~(REG_PU_OSC_PLL24MADC | REG_PU_OSC_PLL24MDAC);
        val_84 &= ~REG_EXTPLL_SEL;
    }
    analog_write(ANA_REG_84, val_84);
    analog_write(ANA_REG_24, val_24);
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
        analog_aud_osc_clk_enable(true);
        return;
    }
#endif

    if (user == ANA_AUD_PLL_USER_CODEC) {
        analog_aud_clk_sel(ANA_CODEC_PLL);
    }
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
        return;
    }
#endif
    if (user == ANA_AUD_PLL_USER_CODEC) {
        analog_aud_clk_sel(ANA_CODEC_DIGCORE);
    }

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
}

#ifdef RC48M_ENABLE
void analog_rc48m_enable(void)
{
}
#endif

static void analog_aud_enable_dac_with_classab(uint32_t dac, bool switch_pa)
{
    uint16_t val_30;
    uint16_t val_32;
    uint16_t val_33;
    uint16_t val_38;
    uint16_t val_3B;
    uint16_t val_3C;
    // uint16_t val_81;
    uint16_t val_3A;

    analog_read(ANA_REG_30, &val_30);
    analog_read(ANA_REG_32, &val_32);
    analog_read(ANA_REG_33, &val_33);
    analog_read(ANA_REG_38, &val_38);
    analog_read(ANA_REG_3A, &val_3A);
    analog_read(ANA_REG_3B, &val_3B);
    analog_read(ANA_REG_3C, &val_3C);
    // analog_read(ANA_REG_81, &val_81);

    if (dac & (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)) {
        val_33 |= REG_CODEC_TX_EAR_ENBIAS | REG_CODEC_TX_EAR_LPBIAS;
        analog_write(ANA_REG_33, val_33);
        osDelay(1);
        val_3C |= CFG_TX_TREE_EN;
        analog_write(ANA_REG_3C, val_3C);
        osDelay(1);

        if (dac & AUD_CHANNEL_MAP_CH0) {
            val_3B |= REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_LCLK;
            if (!switch_pa) {
                val_3A |= REG_CODEC_TX_EN_LDAC;
                val_30 |= REG_CODEC_TX_EN_LDAC_ANA;
            }
            // val_81 |= CODEC_TX_EN_ANA_LDAC;
        }
        if (dac & AUD_CHANNEL_MAP_CH1) {
            val_3B |= REG_CODEC_TX_EN_EARPA_R | REG_CODEC_TX_EN_RCLK;
            if (!switch_pa) {
                val_3A |= REG_CODEC_TX_EN_RDAC;
                val_3C |= REG_CODEC_TX_EN_RDAC_ANA;
            }
        }
        analog_write(ANA_REG_30, val_30);
        analog_write(ANA_REG_3A, val_3A);
        analog_write(ANA_REG_3B, val_3B);
        val_38 |= REG_CODEC_TX_EN_DACLDO;
        analog_write(ANA_REG_38, val_38);
        val_3C |= REG_CODEC_TX_EN_LPPA;
        analog_write(ANA_REG_3C, val_3C);
        osDelay(1);

        if (dac & AUD_CHANNEL_MAP_CH0) {
            val_32 |= REG_CODEC_TX_EN_S1PA_L;
        }
        if (dac & AUD_CHANNEL_MAP_CH1) {
            val_3B |= REG_CODEC_TX_EN_S1PA_R;
        }
        analog_write(ANA_REG_32, val_32);
        analog_write(ANA_REG_3B, val_3B);

        // analog_write(ANA_REG_81, val_81);
        // Ensure 1ms delay before enabling dac_pa
        osDelay(1);
    } else {
        // Ensure 1ms delay after disabling dac_pa
        osDelay(1);
        if (dac & AUD_CHANNEL_MAP_CH0) {
            val_32 &= ~REG_CODEC_TX_EN_S1PA_L;
        }
        if (dac & AUD_CHANNEL_MAP_CH1) {
            val_3B &= ~REG_CODEC_TX_EN_S1PA_R;
        }
        analog_write(ANA_REG_32, val_32);
        analog_write(ANA_REG_3B, val_3B);

        osDelay(1);
        val_3B &= ~(REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_LCLK);
        if (!switch_pa) {
            val_3A &= ~REG_CODEC_TX_EN_LDAC;
            val_30 &= ~REG_CODEC_TX_EN_LDAC_ANA;
        }
        val_3B &= ~(REG_CODEC_TX_EN_EARPA_R | REG_CODEC_TX_EN_RCLK);
        if (!switch_pa) {
            val_3A &= ~REG_CODEC_TX_EN_RDAC;
            val_3C &= ~REG_CODEC_TX_EN_RDAC_ANA;
        }
        analog_write(ANA_REG_30, val_30);
        analog_write(ANA_REG_3C, val_3C);
        analog_write(ANA_REG_3A, val_3A);
        analog_write(ANA_REG_3B, val_3B);

        // val_81 &= ~CODEC_TX_EN_ANA_LDAC;
        // analog_write(ANA_REG_81, val_81);
        val_38 &= ~REG_CODEC_TX_EN_DACLDO;
        analog_write(ANA_REG_38, val_38);

        val_3C &= ~REG_CODEC_TX_EN_LPPA;
        analog_write(ANA_REG_3C, val_3C);
        osDelay(1);

        val_3C &= ~CFG_TX_TREE_EN;
        analog_write(ANA_REG_3C, val_3C);
        osDelay(1);

        val_33 &= ~(REG_CODEC_TX_EAR_ENBIAS | REG_CODEC_TX_EAR_LPBIAS);
        analog_write(ANA_REG_33, val_33);
    }
}

static void analog_aud_enable_dac_pa_classab(uint32_t dac)
{
    uint16_t val_3B;
    uint16_t val_32;

    analog_read(ANA_REG_32, &val_32);
    analog_read(ANA_REG_3B, &val_3B);

    if (dac & AUD_CHANNEL_MAP_CH0) {
        val_32 |= REG_CODEC_TX_EN_S4PA_L;
    } else {
        val_32 &= ~REG_CODEC_TX_EN_S4PA_L;
    }
    if (dac & AUD_CHANNEL_MAP_CH1) {
        val_3B |= REG_CODEC_TX_EN_S4PA_R;
    } else {
        val_3B &= ~REG_CODEC_TX_EN_S4PA_R;
    }

    analog_write(ANA_REG_32, val_32);
    analog_write(ANA_REG_3B, val_3B);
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
    analog_aud_enable_dac_pa_internal(dac);
}

void analog_codec_enable_vcm_buffer(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_84, &val);
    if (en) {
        val |= REG_CODEC_EN_VCMBUFFER;
    } else {
        val &= ~REG_CODEC_EN_VCMBUFFER;
    }
    analog_write(ANA_REG_84, val);
}

static void analog_codec_enable_bias(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_84, &val);
    if (en) {
        val |= REG_CODEC_EN_BIAS;
    } else {
        val &= ~REG_CODEC_EN_BIAS;
    }
    analog_write(ANA_REG_84, val);
}

static void analog_aud_enable_adc(enum ANA_CODEC_USER_T user, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    int i;
    uint16_t val;
    enum ANA_CODEC_USER_T old_map;
    bool set;
#if !defined(CODEC_TX_PEAK_DETECT)
    bool global_update = false;
#endif

    ANALOG_DEBUG_TRACE(3,"[%s] user=%d ch_map=0x%x", __func__, user, ch_map);

    /* enable normal analog adc */
    for (i = 0; i < MAX_ANA1605_MIC_CH_NUM; i++) {
        if (ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
            set = false;
            if (en) {
                if (adc_map[i] == 0) {
                    set = true;
                }
                adc_map[i] |= user;
            } else {
                old_map = adc_map[i];
                adc_map[i] &= ~user;
                if (old_map != 0 && adc_map[i] == 0) {
                    set = true;
                }
            }
            if (set) {
#if !defined(CODEC_TX_PEAK_DETECT)
                if (!global_update) {
                    global_update = true;
                    if (en) {
                        analog_codec_enable_vcm_buffer(true);
                    }
                }
#endif

                analog_read(ANA_REG_01 + 0x10 * i, &val);
                if (adc_map[i]) {
                    val |= REG_CODEC_EN_ADCA;
                } else {
                    val &= ~REG_CODEC_EN_ADCA;
                }
                analog_write(ANA_REG_01 + 0x10 * i, val);
            }
        }
    }

#if !defined(CODEC_TX_PEAK_DETECT)
    if (global_update && !en) {
        for (i = 0; i < MAX_ANA1605_MIC_CH_NUM; i++) {
            if (adc_map[i]) {
                break;
            }
        }
        if (i >= MAX_ANA1605_MIC_CH_NUM) {
            analog_codec_enable_vcm_buffer(false);
        }
    }
#endif
}

static uint32_t db_to_adc_gain(int db)
{
    int i;
    uint8_t cnt;
    const int8_t *list;

    list = adc_db;
    cnt = ARRAY_SIZE(adc_db);

    for (i = 0; i < cnt - 1; i++) {
        if (db < list[i + 1]) {
            break;
        }
    }

    if (i == cnt - 1) {
        return i;
    }
    else if (db * 2 < list[i] + list[i + 1]) {
        return i;
    } else {
        return i + 1;
    }
}

static int8_t get_chan_adc_gain(uint32_t i)
{
    int8_t gain;

#ifdef DYN_ADC_GAIN
    gain = dyn_adc_gain_db[i];
#else
    gain = tgt_adc_db[i];
#endif

    return gain;
}

static void analog_aud_set_adc_gain(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map)
{
    int i;
    int gain;
    uint16_t gain_val;
    uint16_t val;

    for (i = 0; i < MAX_ANA1605_MIC_CH_NUM; i++) {
        if (ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
            if (0) {
#ifdef ANC_APP
#ifdef ANC_FF_ENABLED
            } else if ((ANC_FF_MIC_CH_L | ANC_FF_MIC_CH_R) & (AUD_CHANNEL_MAP_CH0 << i)) {
                gain = get_chan_adc_gain(i);
#endif
#ifdef ANC_FB_ENABLED
            } else if ((ANC_FB_MIC_CH_L | ANC_FB_MIC_CH_R) & (AUD_CHANNEL_MAP_CH0 << i)) {
                gain = get_chan_adc_gain(i);
#endif
#endif
            } else if (input_path == AUD_INPUT_PATH_LINEIN) {
                gain = LINEIN_ADC_GAIN_DB;
            } else {
                gain = get_chan_adc_gain(i);
            }
            gain_val = db_to_adc_gain(gain);

            analog_read(ANA_REG_01, &val);
            val = SET_BITFIELD(val, REG_CODEC_ADCA_GAIN_BIT, gain_val);
            analog_write(ANA_REG_01, val);
        }
    }
}

static void analog1605_aud_set_adc_gain_direct(enum AUD_CHANNEL_MAP_T ch_map, int gain)
{
    int i;
    uint16_t gain_val;
    uint16_t reg;
    uint16_t val;

    for (i = 0; i < MAX_ANA1605_MIC_CH_NUM; i++) {
        if (ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
            gain_val = db_to_adc_gain(gain);
            reg = ANA_REG_01 + 0x10 * i;
            analog_read(reg, &val);
            val = SET_BITFIELD(val, REG_CODEC_ADCA_GAIN_BIT, gain_val);
            analog_write(reg, val);
        }
    }
}

void analog_aud_set_adc_gain_direct(enum AUD_CHANNEL_MAP_T ch_map, int gain)
{
    if (current_driver != NULL) {
        current_driver->aud_set_adc_gain_direct(ch_map, gain);
    } else {
        analog1605_aud_set_adc_gain_direct(ch_map, gain);
    }
}

#ifdef ANC_APP
static void _update_anc_dyn_adc_gain(bool set, enum ANC_TYPE_T type, int16_t offset_l, int16_t offset_r)
{
    enum ANC_TYPE_T single_type;
    enum AUD_CHANNEL_MAP_T ch_map;
    uint32_t l, r;
    int8_t org_l, adj_l;
    int8_t org_r, adj_r;
    int8_t gain_l, gain_r;

    if (set) {
        // qdb to db
        gain_l = DEFAULT_ANC_FF_ADC_GAIN_DB + offset_l / 4;
        gain_r = DEFAULT_ANC_FF_ADC_GAIN_DB + offset_r / 4;
    } else {
        gain_l = gain_r = 0;
    }

    while (type) {
        l = get_msb_pos(type);
        single_type = (1 << l);
        type &= ~single_type;

        ch_map = 0;
        l = r = 32;
        if (0) {
#if defined(ANC_FF_MIC_CH_L) && defined(ANC_FF_MIC_CH_R)
        } else if (single_type == ANC_FEEDFORWARD) {
            if (ANC_FF_MIC_CH_L) {
                ch_map |= ANC_FF_MIC_CH_L;
                l = get_msb_pos(ANC_FF_MIC_CH_L);
            }
            if (ANC_FF_MIC_CH_R) {
                ch_map |= ANC_FF_MIC_CH_R;
                r = get_msb_pos(ANC_FF_MIC_CH_R);
            }
#endif
#if defined(ANC_FB_MIC_CH_L) && defined(ANC_FB_MIC_CH_R)
        } else if (single_type == ANC_FEEDBACK) {
            if (ANC_FB_MIC_CH_L) {
                ch_map |= ANC_FB_MIC_CH_L;
                l = get_msb_pos(ANC_FB_MIC_CH_L);
            }
            if (ANC_FB_MIC_CH_R) {
                ch_map |= ANC_FB_MIC_CH_R;
                r = get_msb_pos(ANC_FB_MIC_CH_R);
            }
#endif
#if defined(ANC_TT_MIC_CH_L) && defined(ANC_TT_MIC_CH_R)
        } else if (single_type == ANC_TALKTHRU) {
            if (ANC_TT_MIC_CH_L) {
                ch_map |= ANC_TT_MIC_CH_L;
                l = get_msb_pos(ANC_TT_MIC_CH_L);
            }
            if (ANC_TT_MIC_CH_R) {
                ch_map |= ANC_TT_MIC_CH_R;
                r = get_msb_pos(ANC_TT_MIC_CH_R);
            }
#if defined(ANC_FF_MIC_CH_L) && defined(ANC_FF_MIC_CH_R)
            if (set) {
                anc_tt_gain_db_l = gain_l;
                anc_tt_gain_db_r = gain_r;
            }
            if (adda_common_map & ANA_CODEC_USER_ANC_FF) {
                if (ANC_TT_MIC_CH_L & (ANC_FF_MIC_CH_L)) {
                    ch_map &= ~ANC_TT_MIC_CH_L;
                    l = 32;
                }
                if (ANC_TT_MIC_CH_R & (ANC_FF_MIC_CH_R)) {
                    ch_map &= ~ANC_TT_MIC_CH_R;
                    r = 32;
                }
            }
#endif
#endif
        } else {
            continue;
        }

        if (set) {
            ANALOG_INFO_TRACE(0, "ana: set anc adc gain: type=%d", single_type);
        } else {
            if (l >= MAX_ANA1605_MIC_CH_NUM && r >= MAX_ANA1605_MIC_CH_NUM) {
                continue;
            }
            if (l < MAX_ANA1605_MIC_CH_NUM) {
                gain_l = tgt_adc_db[l];
#if defined(ANC_TT_MIC_CH_L)
#if defined(ANC_FF_MIC_CH_L)
                if ((single_type & ANC_FEEDFORWARD) && (adda_common_map & ANA_CODEC_USER_ANC_TT) &&
                        (ANC_TT_MIC_CH_L & (ANC_FF_MIC_CH_L))) {
                    gain_l = anc_tt_gain_db_l;
                }
#endif
#endif
            }
            if (r < MAX_ANA1605_MIC_CH_NUM) {
                gain_r = tgt_adc_db[r];
#if defined(ANC_TT_MIC_CH_R)
#if defined(ANC_FF_MIC_CH_R)
                if ((single_type & ANC_FEEDFORWARD) && (adda_common_map & ANA_CODEC_USER_ANC_TT) &&
                        (ANC_TT_MIC_CH_R & (ANC_FF_MIC_CH_R))) {
                    gain_r = anc_tt_gain_db_r;
                }
#endif
#endif
            }
            ANALOG_INFO_TRACE(0, "ana: clear anc adc gain: type=%d", single_type);
        }

        if ((l >= MAX_ANA1605_MIC_CH_NUM || dyn_adc_gain_db[l] == gain_l) &&
                (r >= MAX_ANA1605_MIC_CH_NUM || dyn_adc_gain_db[r] == gain_r)) {
            continue;
        }
        if (l < MAX_ANA1605_MIC_CH_NUM) {
            dyn_adc_gain_db[l] = gain_l;
        }
        if (r < MAX_ANA1605_MIC_CH_NUM) {
            dyn_adc_gain_db[r] = gain_r;
        }
        ANALOG_INFO_TRACE(0, "ana: update anc adc gain: type=%d gain=%d/%d", single_type, gain_l, gain_r);

        org_l = adj_l = 0;
        if (l < MAX_ANA1605_MIC_CH_NUM) {
            if (dyn_adc_gain_db[l] != tgt_adc_db[l]) {
                org_l = adc_db[db_to_adc_gain(tgt_adc_db[l])];
                adj_l = adc_db[db_to_adc_gain(dyn_adc_gain_db[l])];
            }
        }

        org_r = adj_r = 0;
        if (r < MAX_ANA1605_MIC_CH_NUM) {
            if (dyn_adc_gain_db[r] != tgt_adc_db[r]) {
                org_r = adc_db[db_to_adc_gain(tgt_adc_db[r])];
                adj_r = adc_db[db_to_adc_gain(dyn_adc_gain_db[r])];
            }
        }

        hal_codec_apply_anc_adc_gain_offset(single_type, (org_l - adj_l), (org_r - adj_r));
        analog_aud_set_adc_gain(AUD_INPUT_PATH_MAINMIC, ch_map);
    }
}

static void analog1605_aud_apply_anc_adc_gain_offset(enum ANC_TYPE_T type, int16_t offset_l, int16_t offset_r)
{
    _update_anc_dyn_adc_gain(true, type, offset_l, offset_r);
}

static void analog1605_aud_restore_anc_dyn_adc_gain(enum ANC_TYPE_T type)
{
    _update_anc_dyn_adc_gain(false, type, 0, 0);
}

void analog_aud_apply_anc_adc_gain_offset(enum ANC_TYPE_T type, int16_t offset_l, int16_t offset_r)
{
    if ((current_driver != NULL) && (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P)) {
        current_driver->aud_apply_anc_adc_gain_offset(type, offset_l, offset_r);
    } else {
        analog1605_aud_apply_anc_adc_gain_offset(type, offset_l, offset_r);
    }
}

void analog_aud_restore_anc_dyn_adc_gain(enum ANC_TYPE_T type)
{
    if ((current_driver != NULL) && (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P)) {
        current_driver->aud_restore_anc_dyn_adc_gain(type);
    } else {
        analog1605_aud_restore_anc_dyn_adc_gain(type);
    }
}
#endif

#ifdef DYN_ADC_GAIN
void analog1605_aud_apply_dyn_adc_gain(enum AUD_CHANNEL_MAP_T ch_map, int16_t gain)
{
    enum AUD_CHANNEL_MAP_T map;
    int i;

#ifdef ANC_APP
#ifdef ANC_FF_ENABLED
    ch_map &= ~(ANC_FF_MIC_CH_L | ANC_FF_MIC_CH_R);
#endif
#ifdef ANC_FB_ENABLED
    ch_map &= ~(ANC_FB_MIC_CH_L | ANC_FB_MIC_CH_R);
#endif
#if defined(ANC_TT_MIC_CH_L)
    ch_map &= ~ANC_TT_MIC_CH_L;
#endif
#if defined(ANC_TT_MIC_CH_R)
    ch_map &= ~ANC_TT_MIC_CH_R;
#endif
#endif

    if (ch_map) {
        map = ch_map;

        while (map) {
            i = get_msb_pos(map);
            map &= ~(1 << i);
            if (i < MAX_ANA1605_MIC_CH_NUM) {
                dyn_adc_gain_db[i] = gain;
            }
        }

        ANALOG_INFO_TRACE(2,"ana: apply adc gain: ch_map=0x%X gain=%d", ch_map, gain);

        analog_aud_set_adc_gain(AUD_INPUT_PATH_MAINMIC, ch_map);
    }
}

void analog_aud_apply_dyn_adc_gain(enum AUD_CHANNEL_MAP_T ch_map, int16_t gain)
{
    if (current_driver != NULL) {
        current_driver->aud_apply_dyn_adc_gain(ch_map, gain);
    } else {
        analog1605_aud_apply_dyn_adc_gain(ch_map, gain);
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
    TRACE(1, "set_codec_dac_dev: 0x%x",codec_dac_dev);
}

uint16_t analog_codec_get_dac_dev(void)
{
    return codec_dac_dev;
}

static uint16_t POSSIBLY_UNUSED ana_dc_calib_check_valid(void)
{
    return 0;
}

static uint16_t POSSIBLY_UNUSED ana_dc_calib_get_dig_gain(void)
{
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
    ANALOG_INFO_TRACE(0, "val_tgt=%d offset:0x%04x result:%d", val_tgt, reg_val, val);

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

int16_t analog1605_aud_dac_dc_get_step(void)
{
    return DAC_DC_ADJUST_STEP;
}

int16_t analog_aud_dac_dc_get_step(void)
{
    // 1605 dac should not use AUDIO_OUTPUT_DC_CALIB_ANA
    return 0;
}

void analog_aud_save_dc_calib(uint16_t val)
{
}

void analog1605_aud_dc_calib_set_value(uint16_t dc_l, uint16_t dc_r)
{
    uint16_t val;

    analog_read(ANA_REG_38, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL, dc_l);
    analog_write(ANA_REG_38, val);

    analog_read(ANA_REG_31, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITR, dc_r);
    analog_write(ANA_REG_31, val);
}

void analog_aud_dc_calib_set_value(uint16_t dc_l, uint16_t dc_r)
{
    analog1605_aud_dc_calib_set_value(dc_l, dc_r);
}

void analog1605_aud_dc_calib_get_cur_value(uint16_t *dc_l, uint16_t *dc_r)
{
    uint16_t val;

    if (dc_l) {
        analog_read(ANA_REG_38, &val);
        *dc_l = GET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL);
    }
    if (dc_r) {
        analog_read(ANA_REG_31, &val);
        *dc_r = GET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITR);
    }
}

void analog_aud_dc_calib_get_cur_value(uint16_t *dc_l, uint16_t *dc_r)
{
    analog1605_aud_dc_calib_get_cur_value(dc_l, dc_r);
}

void analog1605_aud_dc_calib_get_fixed_comp_value(uint32_t dre_gain, int32_t *dc_l, int32_t *dc_r)
{
    int gain_idx = 0;
    int dc_val[][2] = {
        {-100, 0},
        {-100, 0},
    };

    if (dre_gain > 8) {
        gain_idx = 1;
    }
    if (dc_l) {
        *dc_l = (int32_t)dc_val[gain_idx][0];
    }
    if (dc_r) {
        *dc_r = (int32_t)dc_val[gain_idx][1];
    }
}

void analog_aud_dc_calib_get_fixed_comp_value(uint32_t dre_gain, int32_t *dc_l, int32_t *dc_r)
{
    analog1605_aud_dc_calib_get_fixed_comp_value(dre_gain, dc_l, dc_r);
}

#ifdef AUDIO_ANA_DC_RANGE_SEL
static void analog_aud_dc_calib_ana_dc_range_sel(void)
{
    uint16_t val;
    // improve ana_dc conpensation accuracy(max ana_dc_val conpensat 1.6mv)
    analog_read(ANA_REG_39, &val);
    val |= REG_CODEC_TX_OC_PATH_L;
    analog_write(ANA_REG_39, val);

    analog_read(ANA_REG_41, &val);
    val |= REG_CODEC_TX_OC_PATH_R | REG_CODEC_TX_OFF_RANGE_X2_R | REG_CODEC_TX_OFF_RANGE_X2_L;
    analog_write(ANA_REG_41, val);
}
#endif

bool analog1605_aud_dc_calib_get_large_ana_dc_value(int16_t *ana_dc, int cur_dig_dc, int tgt_dig_dc,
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
    analog1605_aud_dc_calib_get_large_ana_dc_value(ana_dc, cur_dig_dc, tgt_dig_dc, chan, init);
    return 0;
}

static void analog1605_aud_dc_calib_enable(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_30, &val);
    if (en) {
        val |= REG_CODEC_TX_EAR_OFFEN_L;
    } else {
        val &= ~REG_CODEC_TX_EAR_OFFEN_L;
    }
    analog_write(ANA_REG_30, val);

    analog_read(ANA_REG_38, &val);
    if (en) {
        val |= REG_CODEC_TX_EAR_OFFEN_R;
    } else {
        val &= ~REG_CODEC_TX_EAR_OFFEN_R;
    }
    analog_write(ANA_REG_38, val);
}

void analog_aud_dc_calib_enable(bool en)
{
    analog1605_aud_dc_calib_enable(en);
}

static void analog1605_aud_dac_dc_backup_regs(bool save)
{
    uint32_t i;
    uint16_t regaddr[] = {
        ANA_REG_01,
        ANA_REG_06,
        ANA_REG_08};

    static uint16_t regval[ARRAY_SIZE(regaddr)] = {0};
    static bool regs_saved = false;

    if (save) {
        if (!regs_saved) {
            for(i = 0; i < ARRAY_SIZE(regaddr); i++) {
                analog_read(regaddr[i], &regval[i]);
            }
            regs_saved = true;
        }
    } else {
        if (regs_saved) {
            for(i = 0; i < ARRAY_SIZE(regaddr); i++) {
                analog_write(regaddr[i], regval[i]);
            }
            regs_saved = false;
        }
    }
}

#define analog_aud_dac_dc_save_regs()    analog1605_aud_dac_dc_backup_regs(true)
#define analog_aud_dac_dc_restore_regs() analog1605_aud_dac_dc_backup_regs(false)

void analog1605_aud_dac_dc_auto_calib_set_mode(enum ANA_DAC_DC_CALIB_MODE_T mode)
{
    uint16_t val;

    analog_read(ANA_REG_06, &val);
    if (mode == ANA_DAC_DC_CALIB_MODE_ADC_ONLY) {
        val = SET_BITFIELD(val, REG_CODEC_ADCA_OFFSET_CAL_S, 0x06);
    } else if (mode == ANA_DAC_DC_CALIB_MODE_ADC_SUB_DAC) {
        val = SET_BITFIELD(val, REG_CODEC_ADCA_OFFSET_CAL_S, 0x0C);
    } else {
        val = SET_BITFIELD(val, REG_CODEC_ADCA_OFFSET_CAL_S, 0x12);
    }
    analog_write(ANA_REG_06, val);

    analog_read(ANA_REG_01, &val);
    val = SET_BITFIELD(val, REG_CODEC_ADCA_CH_SEL, 2);
    analog_write(ANA_REG_01, val);

    osDelay(10);
}

void analog_aud_dac_dc_auto_calib_set_mode(enum ANA_DAC_DC_CALIB_MODE_T mode)
{
    analog1605_aud_dac_dc_auto_calib_set_mode(mode);
}

void analog1605_aud_dac_dc_auto_calib_enable(void)
{
    uint16_t val;

    ana_dac_dc_calib_status = true;

    analog_aud_dac_dc_save_regs();

    analog_aud_enable_dac(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    analog_aud_enable_dac_pa(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    analog1605_aud_set_adc_gain_direct(AUD_CHANNEL_MAP_CH0, -3);
    analog_aud_enable_adc(ANA_CODEC_USER_DAC_CALIB, AUD_CHANNEL_MAP_CH0, false);
    analog_aud_enable_adc(ANA_CODEC_USER_DAC_CALIB, AUD_CHANNEL_MAP_CH0, true);

    analog_read(ANA_REG_06, &val);
    val |= REG_CODEC_ADCA_OFFSET_SW_EN;
    analog_write(ANA_REG_06, val);

    // Force ADC precharge = 1
    analog_read(ANA_REG_01, &val);
    val |= REG_CODEC_ADCA_PRE_CHARGE;
    analog_write(ANA_REG_01, val);
    // precharge DR = 1
    analog_read(ANA_REG_01, &val);
    val |= CFG_PRE_CHARGE_ADCA_DR;
    analog_write(ANA_REG_01, val);

    osDelay(200);

    // precharge DR = 0
    analog_read(ANA_REG_01, &val);
    val &= ~CFG_PRE_CHARGE_ADCA_DR;
    analog_write(ANA_REG_01, val);

    // Force ADC precharge = 0
    analog_read(ANA_REG_01, &val);
    val &= ~REG_CODEC_ADCA_PRE_CHARGE;
    analog_write(ANA_REG_01, val);

    analog_read(ANA_REG_08, &val);
    val = SET_BITFIELD(val, REG_CODEC_ADCA_VREFBUF_BIT, 0xF);
    analog_write(ANA_REG_08, val);
}

void analog_aud_dac_dc_auto_calib_enable(void)
{
    analog1605_aud_dac_dc_auto_calib_enable();
}

void analog1605_aud_dac_dc_auto_calib_disable(void)
{
    analog1605_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_NORMAL);

    analog_aud_enable_adc(ANA_CODEC_USER_DAC_CALIB, AUD_CHANNEL_MAP_CH0, false);
    analog_aud_enable_dac_pa(0);
    analog_aud_enable_dac(0);

    analog_aud_dac_dc_restore_regs();

    ana_dac_dc_calib_status = false;
}

void analog_aud_dac_dc_auto_calib_disable(void)
{
    analog1605_aud_dac_dc_auto_calib_disable();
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
        analog_read(ANA_REG_84, &val);
        if (en) {
            val |= REG_CODEC_LP_VCM;
        } else {
            val &= ~REG_CODEC_LP_VCM;
        }
        analog_write(ANA_REG_84, val);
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
            osDelay(10);
#endif
            analog_codec_vcm_enable_lpf(true);
#ifndef SIMU
#ifdef CAPSENSOR_USE_RC
            osDelay(80);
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
    uint16_t reg20_val;
    uint16_t reg08_val;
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
        analog_read(ANA_REG_20, &reg20_val);
        analog_read(ANA_REG_08, &reg08_val);
        if (adda_common_map) {
            reg08_val |= REG_CODEC_EN_ADCA_PSW;
            reg20_val |= REG_BYPASS_TX_REGULATOR;
            en_bias = true;
        } else {
            reg20_val &= ~REG_BYPASS_TX_REGULATOR;
            reg08_val &= ~REG_CODEC_EN_ADCA_PSW;
            en_bias = false;
        }
        analog_codec_enable_bias(en_bias);

#if defined(CODEC_TX_PEAK_DETECT)
        analog_codec_enable_vcm_buffer(!!adda_common_map);
#endif
        analog_write(ANA_REG_08, reg08_val);
        analog_write(ANA_REG_20, reg20_val);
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

static void analog_aud_adc_chan_init(void)
{
    uint16_t i;
    uint16_t val;
    uint32_t offs;

    for (i = 0; i < MAX_ANA1605_MIC_CH_NUM; i++) {
        offs = 0x10 * i;

        val = REG_CODEC_ADCA_CH_SEL(1);
        analog_write(ANA_REG_01 + offs, val);

        val = REG_CODEC_ADCA_CAP_BIT1(0x0C) | REG_CODEC_ADCA_CAP_BIT2(0x18);
        analog_write(ANA_REG_02 + offs, val);

        val = REG_CODEC_ADCA_REG_VSEL(5) | REG_CODEC_ADCA_CAP_BIT3(0x18);
        analog_write(ANA_REG_03 + offs, val);

        val = REG_CODEC_ADCA_IBSEL_OFFSET(8) | REG_CODEC_ADCA_IBSEL_OP1(6) | REG_CODEC_ADCA_IBSEL_OP2(1) | REG_CODEC_ADCA_IBSEL_OP3(8);
        analog_write(ANA_REG_04 + offs, val);

        val = REG_CODEC_ADCA_IBSEL_OP4(8) | REG_CODEC_ADCA_IBSEL_REG(1) | REG_CODEC_ADCA_IBSEL_VCOMP(1) | REG_CODEC_ADCA_IBSEL_VREF(0xA);
        analog_write(ANA_REG_05 + offs, val);

        val = REG_CODEC_ADCA_IBSEL_VREFBUF(0x4) | REG_CODEC_ADCA_IBSEL_IDAC2(8) | REG_CODEC_ADCA_OFFSET_CURRENT_SEL;
        analog_write(ANA_REG_06 + offs, val);

        val = REG_CODEC_ADCA_VREF_SEL(3) | REG_CODEC_ADCA_VREFBUF_BIT(7) | ADCA_TIMER_RSTN_DLY(0x10);
        analog_write(ANA_REG_08 + offs, val);

        val = ADCA_OPEN_TIMER_DLY(4) | ADCA_PRE_CHARGE_TIMER_DLY(0x14) | REG_CODEC_ADCA_LP_MODE;
        analog_write(ANA_REG_09 + offs, val);

        val = REG_CODEC_ADCA_VREFBUF_CAS(2) | REG_CODEC_ADCA_VREFBUF_LOWGAIN(3) | REG_CODEC_ADCA_VREFBUF_LP(4);
        analog_write(ANA_REG_0A + i, val);
    }
}

uint32_t analog_aud_get_max_dre_gain(void)
{
    // From REG_CODEC_TX_EAR_DRE_GAIN_L
    return 0x10;
}

void static analog_codec_low_power_mode(void)
{
    uint16_t val;
    if (vcodec_mv <=1500) {
        analog_read(ANA_REG_DD, &val);
        val = SET_BITFIELD(val, REG_CODEC_TX_EAR_ST1_LP_L, 2);
        analog_write(ANA_REG_DD, val);

        analog_read(ANA_REG_35, &val);
        val = SET_BITFIELD(val, REG_CODEC_TX_EAR_COMP1_L, 0x12);
        val = SET_BITFIELD(val, REG_CODEC_TX_EAR_COMP2_L, 0xC3);
        analog_write(ANA_REG_35, val);
    }
}

int analog_reset(void)
{
    return 0;
}

void analog_open(void)
{
    uint16_t val;

    pmu_psc_codec_enable();

    analog_aud_adc_chan_init();

    val = REG_CODEC_BUF_LOWPOWER | REG_CLKMUX_DVDD_SEL | DIG_PU_CLKMUX_LDO0P9;
    analog_write(ANA_REG_84, val);

    analog_read(ANA_REG_85, &val);
    val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL, 0x8);
    val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL_TX, 0x8);
    val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL_VOICE, 0x8);
    analog_write(ANA_REG_85, val);

    analog_read(ANA_REG_85, &val);
    val = SET_BITFIELD(val, REG_CODEC_BUF_LOWVCM, 0x4);
    analog_write(ANA_REG_85, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_L(1) | REG_CODEC_TX_EAR_DR_ST_L(2);
#ifdef CODEC_TX_PEAK_DETECT
    val |= REG_CODEC_TX_PEAK_NL_EN | REG_CODEC_TX_PEAK_PL_EN;
#endif
    analog_write(ANA_REG_30, val);

    val = REG_TX_REGULATOR_BIT(8) | REG_CODEC_TX_EAR_OCEN_L | REG_CODEC_TX_EAR_VCM_L(6);
    analog_write(ANA_REG_32, val);

    val = REG_CODEC_TX_EAR_DRE_GAIN_L(0x10) | REG_CODEC_TX_EAR_DRE_GAIN_R(0x10)
#ifdef DAC_DRE_GAIN_DC_UPDATE
        | REG_CODEC_TX_EAR_DRE_GAIN_L_UPDATE | REG_CODEC_TX_EAR_DRE_GAIN_R_UPDATE
#endif
        | REG_CODEC_TX_EAR_OCEN_R;
    analog_write(ANA_REG_33, val);

    val = REG_CODEC_TX_DAC_VREF_L(7) | REG_CODEC_TX_DAC_VREF_R(7);
    analog_write(ANA_REG_34, val);

    val = REG_CODEC_TX_EAR_COMP2_L(0x8B) | REG_CODEC_TX_EAR_COMP1_L(0x0F);
    analog_write(ANA_REG_35, val);

    val = REG_CODEC_TX_EAR_COMP2_R(0x8B) | REG_CODEC_TX_EAR_COMP1_R(0x0F);
    analog_write(ANA_REG_36, val);

    val = REG_CODEC_TX_EAR_LOWGAINL(3) | REG_CODEC_TX_EAR_LOWGAINR(3);
    analog_write(ANA_REG_37, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_R(1) | REG_CODEC_TX_EAR_SOFTSTART(0x38) | REG_CODEC_TX_EAR_DR_ST_R(2);
    analog_write(ANA_REG_3A, val);

    val = REG_CODEC_DAC_CLK_EDGE_SEL | REG_CODEC_TX_EAR_GAIN(1);
    analog_write(ANA_REG_3B, val);

    val = REG_CODEC_TX_EAR_VCM_R(6)
        | REG_CODEC_TX_OUTPUT_L_LP_DR | REG_CODEC_TX_OUTPUT_R_LP_DR;
    // DAC dre gain select dig ctrl mode
    val |= DRE_GAIN_SEL_L | DRE_GAIN_SEL_R;
    analog_write(ANA_REG_3C, val);

    val = REG_CODEC_DAC_LOWGAIN_L(1) | REG_CODEC_DAC_LOWGAIN_R(1)
        | REG_CODEC_TX_VREFBUF_CSEL_L(3) | REG_CODEC_TX_VREFBUF_CSEL_R(3);
    analog_write(ANA_REG_49, val);

    val = REG_CODEC_CLKMUX_VREFGEN_EN | REG_EN_CLKADC | REG_EN_CLKDAC;
#ifdef CODEC_TX_ZERO_CROSSING_EN_GAIN
    val |= REG_ZERO_DETECT_CHANGE;
#endif
    analog_write(ANA_REG_23, val);

    val = REG_CODEC_TX_REG_LP(1) | REG_CODEC_CLKMUX_VREFGEN_VSEL(5);
    analog_write(ANA_REG_24, val);

    val = REG_CODEC_TX_EAR_GAIN_L | REG_CODEC_TX_EAR_GAIN_R
        | REG_CODEC_TX_VREF_RZ_L | REG_CODEC_TX_VREF_RZ_R;
    analog_write(ANA_REG_41, val);

    val = REG_CODEC_TX_OCP_SEL_L(3) | REG_CODEC_TX_OCP_SEL_R(3)
        | REG_CODEC_TX_CASP_L(2) | REG_CODEC_TX_CASP_R(2)
        | REG_CODEC_TX_CASN_L(2) | REG_CODEC_TX_CASN_R(2);
    analog_write(ANA_REG_4A, val);

    val = REG_CODEC_TX_ST2_LP_L(2) | REG_CODEC_TX_ST2_LP_R(2)
        | REG_CODEC_TX_EAR_ST1_LP_L(0) | REG_CODEC_TX_EAR_ST1_LP_R(0);
    analog_write(ANA_REG_4B, val);

    val = REG_CODEC_TX_VREFBUF_LP_L(7) | REG_CODEC_TX_VREFBUF_LP_R(7);
    analog_write(ANA_REG_4C, val);

    // codec dc calib sel ch0 default
    analog_aud_dac_calib_sel(AUD_CHANNEL_MAP_CH0);

    analog_aud_ext_driver_init();
    analog_aud_max_ana_mic_num_init();

    analog_codec_low_power_mode();
#ifdef AUDIO_ANA_DC_RANGE_SEL
    analog_aud_dc_calib_ana_dc_range_sel();
#endif

#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
    analog_aud_dre_dc_sel(true);
#endif

#ifdef VCM_ON
    analog_aud_enable_common_internal(ANA_CODEC_USER_DAC, true);
#endif

    set_codec_dac_dev();

    analog_aud_clk_sel(ANA_CODEC_DIGCORE);

    if (current_driver != NULL) {
        current_driver->open();
    }

#if defined(RC_CLK_ENABLE) && defined(RC_USE_VCM)
#ifndef VCM_ON
#error "RC_USE_VCM should work with VCM_ON"
#endif
    rc_clock_enable();
#endif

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
#else
#if (defined(CAPSENSOR_LEAKAGE_WORKAROUND) && defined(COMPAT_1813))
    if (pmu_get_chip_type() == PMU_CHIP_TYPE_1813) {
        hal_iomux_set_analogif_ext2_spi(1);
        // cs0: cdc
        pmu_cap_set_cs(0);
        hal_analogif_ext2_open(1, 0, 1);
        analog_1813_capsensor_force_sleep();
        hal_analogif_ext2_close(1, 0);
        hal_iomux_clear_analogif_ext2_spi(1);
    }
#endif
#endif
}

static void analog1605_sleep(void)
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
    analog1605_sleep();
}

static void analog1605_wakeup(void)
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
    analog1605_wakeup();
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

    if ((current_driver != NULL) && (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P)) {
        current_driver->aud_codec_anc_enable(user, type, ch_map, en);
    } else {
        if (en) {
            analog_aud_enable_vmic(user, ANC_VMIC_CFG, true);
            analog_aud_enable_codec_common(user, true);
            analog_aud_enable_adda_common(user, true);
            analog_aud_set_adc_gain(AUD_INPUT_PATH_MAINMIC, ch_map);
            analog_aud_enable_adc(user, ch_map, true);
        } else {
            analog_aud_restore_anc_dyn_adc_gain(type);
            analog_aud_enable_adc(user, ch_map, false);
            analog_aud_enable_adda_common(user, false);
            analog_aud_enable_codec_common(user, false);
            analog_aud_enable_vmic(user, ANC_VMIC_CFG, false);
        }
    }
}

void analog_aud_adc_force_precharge_enable(uint32_t mic_map, bool enable)
{
    if ((pmu_get_chip_type() == PMU_CHIP_TYPE_1813)) {
        current_driver->aud_adc_force_precharge_enable(mic_map, enable);
    }
}

void analog_aud_adc_force_precharge_disable(uint32_t mic_map)
{
    if ((pmu_get_chip_type() == PMU_CHIP_TYPE_1813)) {
        current_driver->aud_adc_force_precharge_disable(mic_map);
    }
}


void analog_aud_codec_press_enable(bool en)
{
#if defined(PRESSURE_ENABLE)
    enum ANA_CODEC_USER_T user;
    enum AUD_CHANNEL_MAP_T ch_map;

    user = 0;
    ch_map = 0;

    user |= ANA_CODEC_USER_PRESSURE;
    ch_map |= PRESS_MIC_CH;

    ANALOG_DEBUG_TRACE(0, "%s: en=%d ch_map=0x%x", __func__, en, ch_map);

    if ((pmu_get_chip_type() == PMU_CHIP_TYPE_1813)) {
        current_driver->aud_codec_press_enable(user, ch_map, en);
    }
#endif
}

void analog_aud_codec_anc_boost(bool en)
{
}

void analog1605_aud_mickey_enable(bool en)
{
    if (en) {
        analog_aud_vcodec_enable(ANA_CODEC_USER_MICKEY, true);
        analog_aud_enable_vmic(ANA_CODEC_USER_MICKEY, CFG_HW_AUD_MICKEY_DEV, true);
        analog_aud_enable_codec_common(ANA_CODEC_USER_MICKEY, true);
    } else {
        analog_aud_enable_codec_common(ANA_CODEC_USER_MICKEY, false);
        analog_aud_enable_vmic(ANA_CODEC_USER_MICKEY, CFG_HW_AUD_MICKEY_DEV, false);
        analog_aud_vcodec_enable(ANA_CODEC_USER_MICKEY, false);
    }
}

void analog_aud_mickey_enable(bool en)
{
    if (current_driver != NULL) {
        current_driver->aud_mickey_enable(en);
    } else {
        analog_aud_mickey_enable(en);
    }
}

void analog1605_aud_codec_adc_enable(enum ANA_CODEC_USER_T user, enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    if ((ch_map & AUD_CHANNEL_MAP_CH1) && (ana_dac_dc_calib_status == false)) {
        ASSERT(false, "ERROR!! 1605 ADC ONLY SUPPROT AUD_CHANNEL_MAP_CH0 BUT MIC_CH_MAP = 0x%x", ch_map);
    }

    dev = hal_codec_get_input_path_cfg(input_path);
    if (en) {
        // Enable vmic first to overlap vmic stable time with codec vcm stable time
        analog_aud_enable_vmic(user, dev, true);
        analog_aud_enable_codec_common(user, true);
        analog_aud_enable_adda_common(user, true);
        analog_aud_set_adc_gain(input_path, ch_map);
        analog_aud_enable_adc(user, ch_map, true);
    } else {
        analog_aud_enable_adc(user, ch_map, false);
        analog_aud_enable_adda_common(user, false);
        analog_aud_enable_codec_common(user, false);
        analog_aud_enable_vmic(user, dev, false);
    }
}

void analog_aud_codec_adc_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    if (current_driver != NULL) {
        if (en) {
            analog_aud_enable_adda_common(ANA_CODEC_USER_ADC, true);
            current_driver->aud_codec_adc_enable(ANA_CODEC_USER_ADC, input_path, ch_map, true);
        } else {
            current_driver->aud_codec_adc_enable(ANA_CODEC_USER_ADC, input_path, ch_map, false);
            analog_aud_enable_adda_common(ANA_CODEC_USER_ADC, false);
        }
    }
    if ((pmu_get_chip_type() == PMU_CHIP_TYPE_1810P) || (current_driver == NULL)) {
        analog1605_aud_codec_adc_enable(ANA_CODEC_USER_ADC, input_path, ch_map, en);
    }
}

void analog_aud_codec_adc2_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    if (current_driver != NULL) {
        if (en) {
            analog_aud_enable_adda_common(ANA_CODEC_USER_ADC2, true);
            current_driver->aud_codec_adc_enable(ANA_CODEC_USER_ADC2, input_path, ch_map, true);
        } else {
            current_driver->aud_codec_adc_enable(ANA_CODEC_USER_ADC2, input_path, ch_map, false);
            analog_aud_enable_adda_common(ANA_CODEC_USER_ADC2, false);
        }
    }
    if ((pmu_get_chip_type() == PMU_CHIP_TYPE_1810P) || (current_driver == NULL)) {
        analog1605_aud_codec_adc_enable(ANA_CODEC_USER_ADC2, input_path, ch_map, en);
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
            analog_aud_enable_dac_pa(CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV & GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC));
        } else {
            analog_aud_enable_dac_pa(0);
        }
    }
}

static void analog1605_aud_codec_speaker_enable(bool en)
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
        analog1605_aud_codec_speaker_enable(en);
    }
}

static void analog1605_aud_codec_dac_enable(bool en)
{
    if (en) {
        analog_aud_enable_codec_common(ANA_CODEC_USER_DAC, true);
        analog_aud_enable_adda_common(ANA_CODEC_USER_DAC, true);
        pmu_codec_hppa_enable(1);
        analog_aud_enable_dac(CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV & GET_BITFIELD(codec_dac_dev, MCU_CODEC_DAC));
#if !defined(AUDIO_OUTPUT_DC_CALIB_ANA) && !defined(AUDIO_OUTPUT_DC_CALIB)
        osDelay(1);
        analog1605_aud_codec_speaker_enable(true);
#endif
    } else {
#if !defined(AUDIO_OUTPUT_DC_CALIB_ANA) && !defined(AUDIO_OUTPUT_DC_CALIB)
        analog1605_aud_codec_speaker_enable(false);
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
        analog1605_aud_codec_dac_enable(en);
    }
}

static void analog1605_aud_codec_open(void)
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
        analog1605_aud_codec_open();
    }
}

static void analog1605_aud_codec_close(void)
{
    analog1605_aud_codec_speaker_enable(false);
    osDelay(1);
    analog1605_aud_codec_dac_enable(false);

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
        analog1605_aud_codec_close();
    }
}

static void analog1605_aud_codec_mute(void)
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
    analog1605_aud_codec_mute();
}

static void analog1605_aud_codec_nomute(void)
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
    analog1605_aud_codec_nomute();
}

int analog_debug_config_audio_output(bool diff)
{
    return 0;
}

int analog1605_debug_config_codec(uint16_t mv)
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

static void analog1605_rpcsvr_freq_pll_config(uint32_t freq, uint32_t div)
{
    RPC_DBG(1, "%s: freq=%d, div=%d", __func__, freq, div);
    analog_aud_freq_pll_config(freq, div);
}

void analog_rpcsvr_freq_pll_config(uint32_t freq, uint32_t div)
{
    analog1605_rpcsvr_freq_pll_config(freq, div);
}

static void analog1605_rpcsvr_osc_clk_enable(bool en)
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
    analog1605_rpcsvr_osc_clk_enable(en);
}

static void analog1605_rpcsvr_codec_open(bool en)
{
    RPC_DBG(1, "%s: en=%d", __func__, en);
    analog_aud_vcodec_enable(ANA_CODEC_USER_VAD, en);
}

void analog_rpcsvr_codec_open(bool en)
{
    if (current_driver != NULL) {
        current_driver->rpcsvr_codec_open(en);
    }
    analog1605_rpcsvr_codec_open(en);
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
            analog_read(ANA_REG_84, &val);
            val |= REG_CODEC_EN_VCM;
            analog_write(ANA_REG_84, val);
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
            analog_read(ANA_REG_84, &val);
            val &= ~REG_CODEC_EN_VCM;
            analog_write(ANA_REG_84, val);
        }
    }
    vcm_map &= ~user;
    int_unlock(lock);
}

// DAC dc calib use comp
void analog_aud_dre_dc_sel(bool en)
{
    uint16_t val;
    analog_read(ANA_REG_48, &val);
    if (en) {
        val |= ANADRE_DC_SEL;
    } else {
        val &= ~ANADRE_DC_SEL;
    }
    analog_write(ANA_REG_48, val);
}

void analog_aud_dc_calib_set_dre_ana_dc(uint32_t offs, uint16_t dc_offs_l, uint16_t dc_offs_r)
{
    uint16_t val;

    TRACE(0, "set_dre_ana_dc offs = %d, dc_offs_l = 0x%x, dc_offs_r = 0x%x", offs, dc_offs_l, dc_offs_r);

    analog_read(ANA_REG_46 + (uint16_t)offs, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL_1, dc_offs_l);
    analog_write(ANA_REG_46 + (uint16_t)offs, val);

    analog_read(ANA_REG_43 + (uint16_t)offs, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITR_1, dc_offs_r);
    analog_write(ANA_REG_43 + (uint16_t)offs, val);
}

void analog_aud_codec_set_dre_gain(uint16_t gain_val_l)
{
    uint16_t val;

    analog_read(ANA_REG_33, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_DRE_GAIN_L, gain_val_l);
    analog_write(ANA_REG_33, val);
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
            analog_read(ANA_REG_84, &val);
            val |= AON_REG_PU_OSC;
            analog_write(ANA_REG_84, val);
        }
        aon_pu_osc_user_map |= (1 << user);
    } else {
        aon_pu_osc_user_map &= ~(1 << user);
        if (aon_pu_osc_user_map == 0) {
            analog_read(ANA_REG_84, &val);
            val &= ~AON_REG_PU_OSC;
            analog_write(ANA_REG_84, val);
        }
    }
    int_unlock(lock);
}

void analog_aud_dac_calib_sel(enum AUD_CHANNEL_MAP_T ch_map)
{
    uint16_t val;
    uint16_t ch_sel = 0;

    if (ch_map == AUD_CHANNEL_MAP_CH0) {
        ch_sel = 1;
    } else if (ch_map == AUD_CHANNEL_MAP_CH1) {
        ch_sel = 2;
    }

    analog_read(ANA_REG_25, &val);
    val = SET_BITFIELD(val, REG_VO2AD_CH_SEL, ch_sel);
    analog_write(ANA_REG_25, val);
}

uint16_t analog_aud_get_dac_calib_sel(void)
{
    uint16_t val;
    uint16_t ch_sel = 0;

    analog_read(ANA_REG_25, &val);
    ch_sel = GET_BITFIELD(val, REG_VO2AD_CH_SEL);

    return ch_sel;
}
