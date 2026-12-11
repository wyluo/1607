/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_chipid.h"
#include "hal_cmu.h"
#include "hal_codec.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "pmu.h"
#include "string.h"
#include "tgt_hardware.h"
#include "system_utils.h"

#define VCM_ON
//#define VCM_ALWAYS_LP

#ifdef CAPSENSOR_ENABLE
#ifndef VCM_ON
#error  "CAPSENSOR_ENABLE but no VCM_ON"
#endif
#endif

// Not using 1uF
#define VCM_CAP_100NF

#define DAC_DC_CALIB_BIT_WIDTH              14

#define DAC_DC_ADJUST_STEP                  90

//adc dc calib
//ana_76 reg_codec_adcB_ibsel_offset[3:0] | ana_77 reg_codec_adcB_offset_bit[0:12]
//0x4                                     | {5,5,10,10,20,40,40,80,160,320,320,640,1280};
//0x8                                     | {5,5,10,10,20,40,40,80,160,320,320,640,1280}*2;
//0xF                                     | {5,5,10,10,20,40,40,80,160,320,320,640,1280}*4;
#define CODEC_ADC_IBSEL_OFFSET     0xF
#define CODEC_ADC_OFFSET_BIT       12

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

#ifndef ANALOG_ADC_B_GAIN_DB
#if defined(ANC_APP) && defined(ANC_FF_ENABLED) && ((ANC_FF_MIC_CH_L == AUD_CHANNEL_MAP_CH1) || (ANC_FF_MIC_CH_R == AUD_CHANNEL_MAP_CH1))
#define ANALOG_ADC_B_GAIN_DB                DEFAULT_ANC_FF_ADC_GAIN_DB
#elif defined(ANC_APP) && defined(ANC_FB_ENABLED) && ((ANC_FB_MIC_CH_L == AUD_CHANNEL_MAP_CH1) || (ANC_FB_MIC_CH_R == AUD_CHANNEL_MAP_CH1))
#define ANALOG_ADC_B_GAIN_DB                DEFAULT_ANC_FB_ADC_GAIN_DB
#elif defined(ANC_APP) && (defined(AUDIO_ANC_TT_HW)||defined(PSAP_APP)) && ((ANC_TT_MIC_CH_L == AUD_CHANNEL_MAP_CH1) || (ANC_TT_MIC_CH_R == AUD_CHANNEL_MAP_CH1))
#define ANALOG_ADC_B_GAIN_DB                DEFAULT_ANC_TT_ADC_GAIN_DB
#else
#define ANALOG_ADC_B_GAIN_DB                DEFAULT_VOICE_ADC_GAIN_DB
#endif
#endif

#ifndef ANALOG_ADC_C_GAIN_DB
#if defined(ANC_APP) && defined(ANC_FF_ENABLED) && ((ANC_FF_MIC_CH_L == AUD_CHANNEL_MAP_CH2) || (ANC_FF_MIC_CH_R == AUD_CHANNEL_MAP_CH2))
#define ANALOG_ADC_C_GAIN_DB                DEFAULT_ANC_FF_ADC_GAIN_DB
#elif defined(ANC_APP) && defined(ANC_FB_ENABLED) && ((ANC_FB_MIC_CH_L == AUD_CHANNEL_MAP_CH2) || (ANC_FB_MIC_CH_R == AUD_CHANNEL_MAP_CH2))
#define ANALOG_ADC_C_GAIN_DB                DEFAULT_ANC_FB_ADC_GAIN_DB
#elif defined(ANC_APP) && (defined(AUDIO_ANC_TT_HW)||defined(PSAP_APP))  && ((ANC_TT_MIC_CH_L == AUD_CHANNEL_MAP_CH2) || (ANC_TT_MIC_CH_R == AUD_CHANNEL_MAP_CH2))
#define ANALOG_ADC_C_GAIN_DB                DEFAULT_ANC_TT_ADC_GAIN_DB
#else
#define ANALOG_ADC_C_GAIN_DB                DEFAULT_VOICE_ADC_GAIN_DB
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

#define AUDIO_ADC_SET_LARGE_ANA_DC

#define PMU_EFUSE_PAGE_DCCALIB2_L           PMU_EFUSE_PAGE_9
#define PMU_EFUSE_PAGE_DCCALIB2_L_LP        PMU_EFUSE_PAGE_A
#define PMU_EFUSE_PAGE_DCCALIB_L            PMU_EFUSE_PAGE_B
#define PMU_EFUSE_PAGE_DCCALIB_L_LP         PMU_EFUSE_PAGE_C

enum ANA_CODEC_USER_T {
    ANA_CODEC_USER_DAC          = (1 << 0),
    ANA_CODEC_USER_ADC          = (1 << 1),

    ANA_CODEC_USER_CODEC        = (1 << 2),
    ANA_CODEC_USER_MICKEY       = (1 << 3),

    ANA_CODEC_USER_ANC_FF       = (1 << 4),
    ANA_CODEC_USER_ANC_FB       = (1 << 5),
    ANA_CODEC_USER_ANC_TT       = (1 << 6),

    ANA_CODEC_USER_VAD          = (1 << 7),
    ANA_CODEC_USER_RPCSVR_ADC   = (1 << 8),

    ANA_CODEC_USER_ADC2         = (1 << 9),
};

enum ANA_CODEC_INIT_T {
    ANA_CODEC_INIT_FIRST          = (1 << 0),
    ANA_CODEC_INIT_FULL           = (1 << 1),
    ANA_CODEC_INIT_QUICK          = (1 << 2),
};

enum ANA_OSC_CLK_USER_T {
    ANA_OSC_CLK_USER_CODEC      = (1 << 0),
    ANA_OSC_CLK_USER_VAD        = (1 << 1),
};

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

static bool ana_spk_req;
static bool ana_spk_muted;
static bool ana_spk_enabled;

static bool anc_calib_mode;

static enum ANA_CODEC_USER_T adc_map[MAX_ANA_MIC_CH_NUM];
static enum ANA_CODEC_USER_T vmic_map[MAX_VMIC_CH_NUM];
static enum ANA_CODEC_USER_T codec_common_map;
static enum ANA_CODEC_USER_T adda_common_map;

static enum ANA_AUD_PLL_USER_T ana_aud_pll_map;

static uint8_t aon_pu_osc_user_map;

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

static const int8_t adc_db[] = { -9, -6, -3, 0, 3, 6, 9, 12, };

static const int8_t tgt_adc_db[MAX_ANA_MIC_CH_NUM] = {
    ANALOG_ADC_A_GAIN_DB, ANALOG_ADC_B_GAIN_DB,
    ANALOG_ADC_C_GAIN_DB,
};

#ifdef DYN_ADC_GAIN
static int8_t dyn_adc_gain_db[MAX_ANA_MIC_CH_NUM];
STATIC_ASSERT(sizeof(dyn_adc_gain_db) == sizeof(tgt_adc_db), "dyn_adc_gain_db should have the same type and size as tgt_adc_db");
#endif

#ifdef SARADC_ENABLE
static enum ANA_CODEC_USER_T sar_adc_map = 0;
static enum ANA_VAD_CLOCK_T sar_adc_clk = ANA_VAD_OSC;
#endif

// Max allowed total tune ratio (5000ppm)
#define MAX_TOTAL_TUNE_RATIO                0.005000

static struct ANALOG_PLL_CFG_T ana_pll_cfg[2];
static int pll_cfg_idx;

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
    } else {
        if (j < ARRAY_SIZE(ana_pll_cfg)) {
            pll_cfg_idx = j;
        } else {
            pll_cfg_idx = 0;
        }
        PLL_cfg_val = ((uint64_t)(1 << 28) * freq * div + crystal / 2) / crystal;

        ana_pll_cfg[pll_cfg_idx].freq = freq;
        ana_pll_cfg[pll_cfg_idx].div = div;
        ana_pll_cfg[pll_cfg_idx].val = PLL_cfg_val;
    }

    pmu_bbpll_pll_update(PLL_cfg_val, true);
    pmu_bbpll_set_codec_div(div);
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

    pmu_bbpll_pll_update(new_pll, false);
}

void analog_aud_clk_sel(enum ANA_CODEC_CLOCK_T clk_sel)
{
    uint16_t val;

#if defined(PMU_LOW_POWER_CLOCK)
    if (clk_sel == ANA_CODEC_DIGCORE) {
        analog_read(ANA_REG_05, &val);
        val |= REG_CODEC_CLKMUX_LOWF_IN;
        analog_write(ANA_REG_05, val);
    } else {
        analog_read(ANA_REG_05, &val);
        val &= ~REG_CODEC_CLKMUX_LOWF_IN;
        analog_write(ANA_REG_05, val);
    }
#endif

    analog_read(ANA_REG_05, &val);
    val = SET_BITFIELD(val, REG_CODEC_CLKMUX_CKSEL_4ANA, clk_sel);
    analog_write(ANA_REG_05, val);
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
            analog_read(ANA_REG_05, &val);
            val |= REG_PU_OSC;
            analog_write(ANA_REG_05, val);
        }
        aon_pu_osc_user_map |= (1 << user);
    } else {
        aon_pu_osc_user_map &= ~(1 << user);
        if (aon_pu_osc_user_map == 0) {
            analog_read(ANA_REG_05, &val);
            val &= ~REG_PU_OSC;
            analog_write(ANA_REG_05, val);
        }
    }
    int_unlock(lock);
}

void analog_aud_osc_clk_enable(bool enable)
{
    uint32_t lock;

    lock = int_lock();
    if (enable) {
        analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_CODEC, true);
    } else {
        analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_CODEC, false);
    }
    int_unlock(lock);
}

void analog_aud_pll_clk_enable(bool enable)
{
    uint16_t val;

    analog_read(ANA_REG_04, &val);
    if (enable) {
        val |= REG_CODEC_CLKMUX_PU_PLL24M;
    } else {
        val &= ~REG_CODEC_CLKMUX_PU_PLL24M;
    }
    analog_write(ANA_REG_04, val);
}

void analog_aud_pll_open(enum ANA_AUD_PLL_USER_T user)
{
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

    if (ana_aud_pll_map == 0) {
        pmu_bbpll_codec_clock_enable(true);
        analog_aud_pll_clk_enable(true);
        hal_cmu_pll_enable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_AUD);
    }
    ana_aud_pll_map |= user;
}

void analog_aud_pll_close(enum ANA_AUD_PLL_USER_T user)
{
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
        analog_aud_clk_sel(ANA_CODEC_OSC);
    }

    ana_aud_pll_map &= ~user;
    if (ana_aud_pll_map == 0) {
        pmu_bbpll_codec_clock_enable(false);
        hal_cmu_pll_disable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_AUD);
        analog_aud_pll_clk_enable(false);
    }
}

static void analog_aud_enable_dac_with_classab(uint32_t dac, bool switch_pa)
{
    uint16_t val_04;
    uint16_t val_14e;
    uint16_t val_155;
    uint16_t val_156;
    uint16_t val_16e;
    uint16_t val_175;
    uint16_t val_176;

    analog_read(ANA_REG_04, &val_04);
    analog_read(ANA_REG_14E, &val_14e);
    analog_read(ANA_REG_155, &val_155);
    analog_read(ANA_REG_156, &val_156);
    analog_read(ANA_REG_16E, &val_16e);
    analog_read(ANA_REG_175, &val_175);
    analog_read(ANA_REG_176, &val_176);

    if (dac & (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)) {
        val_04 |= REG_CODEC_CLKMUX_EN_CLKDAC;
        analog_write(ANA_REG_04, val_04);

        val_156 |= CFG_TX_TREE_EN_L;
        analog_write(ANA_REG_156, val_156);
        val_176 |= CFG_TX_TREE_EN_R;
        analog_write(ANA_REG_176, val_176);

        if (dac & AUD_CHANNEL_MAP_CH0) {
            val_14e |= REG_CODEC_TX_EAR_ENBIAS_L;
            val_155 |= REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_CLK_L;
            if (!switch_pa) {
                val_155 |= REG_CODEC_TX_EN_DAC_ANA_L;
            }
        } else {
            if (!switch_pa) {
                val_155 &= ~REG_CODEC_TX_EN_DAC_ANA_L;
            }
            val_155 &= ~(REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_CLK_L);
            val_14e &= ~(REG_CODEC_TX_EAR_ENBIAS_L);
        }
        if (dac & AUD_CHANNEL_MAP_CH1) {
            val_16e |= REG_CODEC_TX_EAR_ENBIAS_R;
            val_175 |= REG_CODEC_TX_EN_EARPA_R | REG_CODEC_TX_EN_CLK_R;
            if (!switch_pa) {
                val_175 |= REG_CODEC_TX_EN_DAC_ANA_R;
            }
        } else {
            if (!switch_pa) {
                val_175 &= ~REG_CODEC_TX_EN_DAC_ANA_R;
            }
            val_175 &= ~(REG_CODEC_TX_EN_EARPA_R | REG_CODEC_TX_EN_CLK_R);
            val_16e &= ~(REG_CODEC_TX_EAR_ENBIAS_R);
        }

        analog_write(ANA_REG_14E, val_14e);
        analog_write(ANA_REG_16E, val_16e);
        analog_write(ANA_REG_155, val_155);
        analog_write(ANA_REG_175, val_175);
        analog_write(ANA_REG_156, val_156);
        analog_write(ANA_REG_176, val_176);

        if (dac & AUD_CHANNEL_MAP_CH0) {
            val_156 |= REG_CODEC_TX_EN_LPPA_L;
            val_155 |= REG_CODEC_TX_EN_S1PA_L;
        } else {
            val_156 &= ~REG_CODEC_TX_EN_LPPA_L;
            val_155 &= ~REG_CODEC_TX_EN_S1PA_L;
        }
        if (dac & AUD_CHANNEL_MAP_CH1) {
            val_176 |= REG_CODEC_TX_EN_LPPA_R;
            val_175 |= REG_CODEC_TX_EN_S1PA_R;
        } else {
            val_176 &= ~REG_CODEC_TX_EN_LPPA_R;
            val_175 &= ~REG_CODEC_TX_EN_S1PA_R;
        }
        analog_write(ANA_REG_156, val_156);
        analog_write(ANA_REG_155, val_155);
        analog_write(ANA_REG_176, val_176);
        analog_write(ANA_REG_175, val_175);

        // Ensure 1ms delay before enabling dac_pa
        osDelay(1);
    } else {
        // Ensure 1ms delay after disabling dac_pa
        osDelay(1);

        val_155 &= ~REG_CODEC_TX_EN_S1PA_L;
        val_175 &= ~REG_CODEC_TX_EN_S1PA_R;
        analog_write(ANA_REG_155, val_155);
        analog_write(ANA_REG_175, val_175);

        val_156 &= ~REG_CODEC_TX_EN_LPPA_L;
        val_176 &= ~REG_CODEC_TX_EN_LPPA_R;
        analog_write(ANA_REG_156, val_156);
        analog_write(ANA_REG_176, val_176);

        val_155 &= ~(REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_CLK_L | REG_CODEC_TX_EN_DAC_ANA_L);

        val_175 &= ~(REG_CODEC_TX_EN_EARPA_R | REG_CODEC_TX_EN_CLK_R | REG_CODEC_TX_EN_DAC_ANA_R);

        analog_write(ANA_REG_176, val_176);
        analog_write(ANA_REG_155, val_155);
        analog_write(ANA_REG_175, val_175);

        val_156 &= ~CFG_TX_TREE_EN_L;
        val_176 &= ~CFG_TX_TREE_EN_R;
        analog_write(ANA_REG_156, val_156);
        analog_write(ANA_REG_176, val_176);

        val_14e &= ~(REG_CODEC_TX_EAR_ENBIAS_L);
        analog_write(ANA_REG_14E, val_14e);

        val_16e &= ~(REG_CODEC_TX_EAR_ENBIAS_R);
        analog_write(ANA_REG_16E, val_16e);

        val_04 &= ~REG_CODEC_CLKMUX_EN_CLKDAC;
        analog_write(ANA_REG_04, val_04);
    }
}

static void analog_aud_enable_dac_pa_classab(uint32_t dac)
{
    uint16_t val;

    analog_read(ANA_REG_155, &val);
    if (dac & AUD_CHANNEL_MAP_CH0) {
        val |= REG_CODEC_TX_EN_S4PA_L;
    } else {
        val &= ~REG_CODEC_TX_EN_S4PA_L;
    }
    analog_write(ANA_REG_155, val);

    analog_read(ANA_REG_175, &val);
    if (dac & AUD_CHANNEL_MAP_CH1) {
        val |= REG_CODEC_TX_EN_S4PA_R;
    } else {
        val &= ~REG_CODEC_TX_EN_S4PA_R;
    }
    analog_write(ANA_REG_175, val);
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

void analog_capsensor_rc_clk_en(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_14A, &val);
    if (en) {
        val |= (REG_CLK_CAPSENSOR_GATE_EN | REG_CLK_32K_CAPSENSOR_GATE_EN | SOFT_RESETN_CAPSENSOR | SOFT_RESETN_CAPSENSOR_REG);
        val &= ~REG_SEL_CAPSENSOR_OSC;
        val = SET_BITFIELD(val, REG_CFG_CAPSENSOR_DIV, 0x4);
    } else {
        val &= ~(REG_CLK_CAPSENSOR_GATE_EN | REG_CLK_32K_CAPSENSOR_GATE_EN | SOFT_RESETN_CAPSENSOR | SOFT_RESETN_CAPSENSOR_REG);
        val = SET_BITFIELD(val, REG_CFG_CAPSENSOR_DIV, 0x0);
    }
    analog_write(ANA_REG_14A, val);
}

void analog_capsensor_osc_clk_en(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_14A, &val);
    if (en) {
        val |= (REG_CLK_CAPSENSOR_GATE_EN | REG_CLK_32K_CAPSENSOR_GATE_EN | SOFT_RESETN_CAPSENSOR | SOFT_RESETN_CAPSENSOR_REG | REG_SEL_CAPSENSOR_OSC);
        val = SET_BITFIELD(val, REG_CFG_CAPSENSOR_DIV, 0x27);
    } else {
        val &= ~(REG_CLK_CAPSENSOR_GATE_EN | REG_CLK_32K_CAPSENSOR_GATE_EN | SOFT_RESETN_CAPSENSOR | SOFT_RESETN_CAPSENSOR_REG | REG_SEL_CAPSENSOR_OSC);
        val = SET_BITFIELD(val, REG_CFG_CAPSENSOR_DIV, 0x0);
    }
    analog_write(ANA_REG_14A, val);
}

static void analog_aud_enable_codec_bias_lp(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_01, &val);
    if (en) {
        val |= REG_CODEC_EN_BIAS_LP;
    } else {
        val &= ~REG_CODEC_EN_BIAS_LP;
    }
    analog_write(ANA_REG_01, val);
}

static void analog_aud_enable_adc(enum ANA_CODEC_USER_T user, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    int i;
    uint16_t reg;
    uint16_t val;
    enum ANA_CODEC_USER_T old_map;
    bool set;

    ANALOG_DEBUG_TRACE(3,"[%s] user=%d ch_map=0x%x", __func__, user, ch_map);

    if (en) {
        for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
            if ((ch_map & (AUD_CHANNEL_MAP_CH0 << i)) && (adc_map[i] == 0)) {
                analog_read(ANA_REG_04, &val);
                val |= REG_CODEC_CLKMUX_EN_CLKADC;
                analog_write(ANA_REG_04, val);
                break;
            }
        }
    }

    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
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
                reg = ANA_REG_10C + 0x10 * i;
                analog_read(reg, &val);
                if (adc_map[i]) {
                    val |= REG_CODEC_EN_ADCA;
                } else {
                    val &= ~REG_CODEC_EN_ADCA;
                }
                analog_write(reg, val);
            }
        }
    }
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

    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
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
            analog_read(ANA_REG_101 + 0x10 * i, &val);
            val = SET_BITFIELD(val, REG_CODEC_ADCA_GAIN_BIT, gain_val);
            analog_write(ANA_REG_101 + 0x10 * i, val);
        }
    }
}

void analog_aud_set_adc_gain_direct(enum AUD_CHANNEL_MAP_T ch_map, int gain)
{
    int i;
    uint16_t gain_val;
    uint16_t val;

    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
        if (ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
            gain_val = db_to_adc_gain(gain);
            analog_read(ANA_REG_101 + 0x10 * i, &val);
            val = SET_BITFIELD(val, REG_CODEC_ADCA_GAIN_BIT, gain_val);
            analog_write(ANA_REG_101 + 0x10 * i, val);
        }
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
            if (l >= MAX_ANA_MIC_CH_NUM && r >= MAX_ANA_MIC_CH_NUM) {
                continue;
            }
            if (l < MAX_ANA_MIC_CH_NUM) {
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
            if (r < MAX_ANA_MIC_CH_NUM) {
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

        if ((l >= MAX_ANA_MIC_CH_NUM || dyn_adc_gain_db[l] == gain_l) &&
                (r >= MAX_ANA_MIC_CH_NUM || dyn_adc_gain_db[r] == gain_r)) {
            continue;
        }
        if (l < MAX_ANA_MIC_CH_NUM) {
            dyn_adc_gain_db[l] = gain_l;
        }
        if (r < MAX_ANA_MIC_CH_NUM) {
            dyn_adc_gain_db[r] = gain_r;
        }
        ANALOG_INFO_TRACE(0, "ana: update anc adc gain: type=%d gain=%d/%d", single_type, gain_l, gain_r);

        org_l = adj_l = 0;
        if (l < MAX_ANA_MIC_CH_NUM) {
            if (dyn_adc_gain_db[l] != tgt_adc_db[l]) {
                org_l = adc_db[db_to_adc_gain(tgt_adc_db[l])];
                adj_l = adc_db[db_to_adc_gain(dyn_adc_gain_db[l])];
            }
        }

        org_r = adj_r = 0;
        if (r < MAX_ANA_MIC_CH_NUM) {
            if (dyn_adc_gain_db[r] != tgt_adc_db[r]) {
                org_r = adc_db[db_to_adc_gain(tgt_adc_db[r])];
                adj_r = adc_db[db_to_adc_gain(dyn_adc_gain_db[r])];
            }
        }

        hal_codec_apply_anc_adc_gain_offset(single_type, (org_l - adj_l), (org_r - adj_r));
        analog_aud_set_adc_gain(AUD_INPUT_PATH_MAINMIC, ch_map);
    }
}

void analog_aud_apply_anc_adc_gain_offset(enum ANC_TYPE_T type, int16_t offset_l, int16_t offset_r)
{
    _update_anc_dyn_adc_gain(true, type, offset_l, offset_r);
}

void analog_aud_restore_anc_dyn_adc_gain(enum ANC_TYPE_T type)
{
    _update_anc_dyn_adc_gain(false, type, 0, 0);
}
#endif

#ifdef DYN_ADC_GAIN
void analog_aud_apply_dyn_adc_gain(enum AUD_CHANNEL_MAP_T ch_map, int16_t gain)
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
            if (i < MAX_ANA_MIC_CH_NUM) {
                dyn_adc_gain_db[i] = gain;
            }
        }

        ANALOG_INFO_TRACE(2,"ana: apply adc gain: ch_map=0x%X gain=%d", ch_map, gain);

        analog_aud_set_adc_gain(AUD_INPUT_PATH_MAINMIC, ch_map);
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

static void analog_aud_get_dc_calib_value_ext(bool classd, int16_t *dc_l, int16_t *dc_r)
{
    return;
}

void analog_aud_get_dc_calib_value(int16_t *dc_l, int16_t *dc_r)
{
    bool classd = false;
    analog_aud_get_dc_calib_value_ext(classd, dc_l, dc_r);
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

int16_t analog_aud_dac_dc_get_step(void)
{
    return DAC_DC_ADJUST_STEP;
}

void analog_aud_save_dc_calib(uint16_t val)
{
}

void analog_aud_dc_calib_set_value(uint16_t dc_l, uint16_t dc_r)
{
    uint16_t val;

    analog_read(ANA_REG_152, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL, dc_l);
    analog_write(ANA_REG_152, val);
}

void analog_aud_dc_calib_get_cur_value(uint16_t *dc_l, uint16_t *dc_r)
{
    uint16_t val;

    if (dc_l) {
        analog_read(ANA_REG_152, &val);
        *dc_l = GET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL);
    }
    if (dc_r) {
        *dc_r = 0;
    }
}

bool analog_aud_dc_calib_get_large_ana_dc_value(int16_t *ana_dc, int cur_dig_dc, int tgt_dig_dc,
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

#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
static void analog_aud_dc_calib_init(void)
{

}
#endif

void analog_aud_dc_calib_enable(bool en)
{
    uint16_t val;

    analog_read(ANA_REG_152, &val);
    if (en) {
        val |= REG_CODEC_TX_EAR_OFFEN_L;
    } else {
        val &= ~REG_CODEC_TX_EAR_OFFEN_L;
    }
    analog_write(ANA_REG_152, val);

    analog_read(ANA_REG_172, &val);
    if (en) {
        val |= REG_CODEC_TX_EAR_OFFEN_R;
    } else {
        val &= ~REG_CODEC_TX_EAR_OFFEN_R;
    }
    analog_write(ANA_REG_172, val);
}

static void analog_aud_dac_dc_backup_regs(bool save)
{
    uint32_t i;
    uint16_t regaddr[] = {
        ANA_REG_101, ANA_REG_121,
        ANA_REG_106, ANA_REG_126,
        ANA_REG_10C, ANA_REG_12C};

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

#ifdef AUDIO_ADC_SET_LARGE_ANA_DC
static void analog_set_large_adc_dc(bool enable)
{
    uint16_t i;
    uint16_t val;

    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
        analog_read(ANA_REG_10C + 0x10 * i, &val);
        if (enable) {
            val |= REG_CODEC_ADCA_EN_RDAC_OFFSET;
        } else {
            val &= ~REG_CODEC_ADCA_EN_RDAC_OFFSET;
        }
        analog_write(ANA_REG_10C + 0x10 * i, val);
    }
}
#endif

#define analog_aud_dac_dc_save_regs()    analog_aud_dac_dc_backup_regs(true)
#define analog_aud_dac_dc_restore_regs() analog_aud_dac_dc_backup_regs(false)

void analog_aud_dac_dc_auto_calib_enable(void)
{
    uint16_t val;

    analog_aud_dac_dc_save_regs();

    analog_aud_enable_dac(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    analog_aud_enable_dac_pa(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    analog_aud_set_adc_gain_direct((AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH2), -3);
    analog_aud_enable_adc(ANA_CODEC_USER_ADC, (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH2), false);
    analog_aud_enable_adc(ANA_CODEC_USER_ADC, (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH2), true);
#ifdef AUDIO_ADC_SET_LARGE_ANA_DC
    analog_set_large_adc_dc(false);
#endif

    analog_read(ANA_REG_106, &val);
    val |= REG_CODEC_ADCA_OFFSET_SW_EN;
    analog_write(ANA_REG_106, val);

    analog_read(ANA_REG_126, &val);
    val |= REG_CODEC_ADCC_OFFSET_SW_EN;
    analog_write(ANA_REG_126, val);

    // Force ADC precharge = 1
    analog_read(ANA_REG_101, &val);
    val |= REG_CODEC_ADCA_PRE_CHARGE;
    analog_write(ANA_REG_101, val);
    analog_read(ANA_REG_121, &val);
    val |= REG_CODEC_ADCC_PRE_CHARGE;
    analog_write(ANA_REG_121, val);

    // precharge DR = 1
    analog_read(ANA_REG_101, &val);
    val |= CFG_PRE_CHARGE_ADCA_DR;
    analog_write(ANA_REG_101, val);
    analog_read(ANA_REG_121, &val);
    val |= CFG_PRE_CHARGE_ADCC_DR;
    analog_write(ANA_REG_121, val);
    osDelay(200);

    // precharge DR = 0
    analog_read(ANA_REG_101, &val);
    val &= ~CFG_PRE_CHARGE_ADCA_DR;
    analog_write(ANA_REG_101, val);
    analog_read(ANA_REG_121, &val);
    val &= ~CFG_PRE_CHARGE_ADCC_DR;
    analog_write(ANA_REG_121, val);

    // Force ADC precharge = 0
    analog_read(ANA_REG_101, &val);
    val &= ~REG_CODEC_ADCA_PRE_CHARGE;
    analog_write(ANA_REG_101, val);
    analog_read(ANA_REG_121, &val);
    val &= ~REG_CODEC_ADCC_PRE_CHARGE;
    analog_write(ANA_REG_121, val);
}

void analog_aud_dac_dc_auto_calib_disable(void)
{
    analog_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_NORMAL);

#ifdef AUDIO_ADC_SET_LARGE_ANA_DC
    analog_set_large_adc_dc(true);
#endif
    analog_aud_enable_adc(ANA_CODEC_USER_ADC, (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH2), false);
    analog_aud_enable_dac_pa(0);
    analog_aud_enable_dac(0);

    analog_aud_dac_dc_restore_regs();
}

void analog_aud_dac_dc_auto_calib_set_mode(enum ANA_DAC_DC_CALIB_MODE_T mode)
{
    uint16_t val;

    analog_read(ANA_REG_106, &val);
    if (mode == ANA_DAC_DC_CALIB_MODE_ADC_ONLY) {
        val = SET_BITFIELD(val, REG_CODEC_ADCA_OFFSET_CAL_S, 0x06);
    } else if (mode == ANA_DAC_DC_CALIB_MODE_ADC_SUB_DAC) {
        val = SET_BITFIELD(val, REG_CODEC_ADCA_OFFSET_CAL_S, 0x0C);
    } else {
        val = SET_BITFIELD(val, REG_CODEC_ADCA_OFFSET_CAL_S, 0x12);
    }
    analog_write(ANA_REG_106, val);

    analog_read(ANA_REG_10C, &val);
    val = SET_BITFIELD(val, REG_CODEC_ADCA_CHANNEL_SEL, 4);
    analog_write(ANA_REG_10C, val);

    analog_read(ANA_REG_126, &val);
    if (mode == ANA_DAC_DC_CALIB_MODE_ADC_ONLY) {
        val = SET_BITFIELD(val, REG_CODEC_ADCC_OFFSET_CAL_S, 0x06);
    } else if (mode == ANA_DAC_DC_CALIB_MODE_ADC_SUB_DAC) {
        val = SET_BITFIELD(val, REG_CODEC_ADCC_OFFSET_CAL_S, 0x0C);
    } else {
        val = SET_BITFIELD(val, REG_CODEC_ADCC_OFFSET_CAL_S, 0x12);
    }
    analog_write(ANA_REG_126, val);

    analog_read(ANA_REG_12C, &val);
    val = SET_BITFIELD(val, REG_CODEC_ADCC_CHANNEL_SEL, 4);
    analog_write(ANA_REG_12C, val);
}

static void analog_aud_enable_common_internal(enum ANA_CODEC_USER_T user, bool en)
{
    uint32_t lock;
    POSSIBLY_UNUSED uint16_t val;
    uint16_t val_03;
    uint16_t val_04;
    bool set = false;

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
        analog_read(ANA_REG_03, &val_03);
        analog_read(ANA_REG_04, &val_04);
        if (codec_common_map) {
            val_03 |= REG_CODEC_EN_VCM;
        } else {
            val_03 &= ~REG_CODEC_EN_VCM;
            val_04 &= ~REG_CODEC_VCM_EN_LPF;
        }
        if (codec_common_map) {
            // RTOS application startup time is long enougth for VCM charging
#if !(defined(VCM_ON) && defined(RTOS)) || defined(RC_CLK_ENABLE)
            // VCM fully stable time is about 60ms/1.95V or 150ms/1.7V
            // Quick startup:
            // 1) Disable VCM LPF and target to a higher voltage than the required one
            // 2) Wait for a short time when VCM is in quick charge (high voltage)
            // 3) Enable VCM LPF and target to the required VCM LPF voltage
            analog_write(ANA_REG_03, SET_BITFIELD(val_03, REG_CODEC_VCM_LOW_VCM, 0));
            uint32_t delay;

#if defined(VCM_CAP_100NF)
            if (vcodec_mv >= 1900) {
                delay = 6;
            } else {
                delay = 10;
            }
#else
            if (vcodec_mv >= 1900) {
                delay = 25;
            } else {
                delay = 100;
            }
#endif
            osDelay(delay);
#endif // !(VCM_ON && RTOS)
            val_04 |= REG_CODEC_VCM_EN_LPF;
#ifdef VCM_ALWAYS_LP
            val_03 |= REG_CODEC_LP_VCM;
#endif
        }
        analog_write(ANA_REG_03, val_03);
        analog_write(ANA_REG_04, val_04);
    }
#ifdef CAPSENSOR_ENABLE
    analog_read(ANA_REG_01, &val);
    val |= REG_CODEC_EN_BIAS_LP;
    analog_write(ANA_REG_01, val);
#endif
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
    uint16_t val;
    bool set = false;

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
        analog_read(ANA_REG_01, &val);
        if (adda_common_map) {
            val |= REG_CODEC_EN_BIAS;
            // bypass or pu tx regulator
        } else {
            val &= ~REG_CODEC_EN_BIAS;
        }
        analog_write(ANA_REG_01, val);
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
        pmu_codec_mic_bias_enable(pmu_map, en);
        if (pmu_map) {
            hal_sys_timer_delay(MS_TO_TICKS(1));
        }
    }
}

uint32_t analog_aud_get_max_dre_gain(void)
{
    return 0xf;
}

int analog_reset(void)
{
    return 0;
}

static void analog_adc_enable(void)
{
    uint16_t i;
    uint16_t val;

    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
        val = 0;
        analog_write(ANA_REG_101 + 0x10 * i, val);
        val = REG_CODEC_ADCA_CAP_BIT1(0x7F) | REG_CODEC_ADCA_CAP_BIT2(0x1F);
        analog_write(ANA_REG_102 + 0x10 * i, val);
        val = REG_CODEC_ADCA_CAP_BIT3(0x1F) | REG_CODEC_ADCA_OP1_IBIT(1) | REG_CODEC_ADCA_REG_VSEL(1);
        analog_write(ANA_REG_103 + 0x10 * i, val);
        val = REG_CODEC_ADCA_IBSEL_OFFSET(8) | REG_CODEC_ADCA_IBSEL_OP1(8) | REG_CODEC_ADCA_IBSEL_OP2(4) | REG_CODEC_ADCA_IBSEL_OP3(8);
        analog_write(ANA_REG_104 + 0x10 * i, val);
        val = REG_CODEC_ADCA_IBSEL_OP4(8) | REG_CODEC_ADCA_IBSEL_REG(8) | REG_CODEC_ADCA_IBSEL_VCOMP(4) | REG_CODEC_ADCA_IBSEL_VREF(0xa);
        analog_write(ANA_REG_105 + 0x10 * i, val);
        val = REG_CODEC_ADCA_IBSEL_VREFBUF(4) | REG_CODEC_ADCA_IBSEL_IDAC2(8) | REG_CODEC_ADCA_OFFSET_CURRENT_SEL;
        analog_write(ANA_REG_106 + 0x10 * i, val);
        val = REG_CODEC_ADCA_PU_REG | REG_CODEC_ADCA_DVDD_SEL;
        analog_write(ANA_REG_107 + 0x10 * i, val);
        val = REG_CODEC_ADCA_VREF_SEL(3) | REG_CODEC_ADCA_VREFBUF_BIT(8) | ADCA_TIMER_RSTN_DLY(0x10);
        analog_write(ANA_REG_108 + 0x10 * i, val);
        val = ADCA_PRE_CHARGE_TIMER_DLY(0x14) | REG_CODEC_ADCA_OP1_HP_MODE | REG_CODEC_ADCA_HP_MODE;
        analog_write(ANA_REG_109 + 0x10 * i, val);
        val = REG_CODEC_ADCA_CHANNEL_SEL(2);
        analog_write(ANA_REG_10C + 0x10 * i, val);
    }
}

void analog_open(void)
{
    uint16_t val;

#ifdef DYN_ADC_GAIN
    memcpy(dyn_adc_gain_db, tgt_adc_db, sizeof(dyn_adc_gain_db));
#endif

    analog_adc_enable();

#ifdef AUDIO_ADC_SET_LARGE_ANA_DC
    analog_set_large_adc_dc(false);
#endif

    val = REG_CODEC_BIAS_IBSEL_RSEL(3) | REG_CODEC_BIAS_IBSEL_LP_RSEL(3);
    analog_write(ANA_REG_01, val);

    val = REG_CODEC_BIAS_IBSEL(7) | REG_CODEC_BIAS_IBSEL_TX(4) | REG_CODEC_BIAS_IBSEL_LP(8);
    analog_write(ANA_REG_02, val);

    val = REG_CODEC_VCM_LOW_VCM(7) | REG_CODEC_VCM_LOW_VCM_LP(7) | REG_CODEC_VCM_LOW_VCM_LPF(7);
    analog_write(ANA_REG_03, val);

    val = REG_CODEC_BIAS_LOWV_LP(2) | REG_CODEC_CLKMUX_PU_CK24M_IOPMU;
    analog_write(ANA_REG_04, val);

    val = 0;
    analog_write(ANA_REG_05, val);

    val = REG_CODEC_TX_EAR_OCEN_L | REG_CODEC_TX_EAR_DRE_GAIN_L(0xf);
#ifdef DAC_DRE_GAIN_DC_UPDATE
    val |= REG_CODEC_TX_EAR_DRE_GAIN_L_UPDATE;
#endif
    analog_write(ANA_REG_14E, val);

    val = REG_CODEC_TX_EAR_OCEN_R | REG_CODEC_TX_EAR_DRE_GAIN_R(0xf);
#ifdef DAC_DRE_GAIN_DC_UPDATE
    val |= REG_CODEC_TX_EAR_DRE_GAIN_R_UPDATE;
#endif
    analog_write(ANA_REG_16E, val);

    val = REG_CODEC_TX_DAC_CLK_EDGE_SEL_L | REG_CODEC_TX_DAC_VREF_L(8);
    analog_write(ANA_REG_14F, val);

    val = REG_CODEC_TX_DAC_CLK_EDGE_SEL_R | REG_CODEC_TX_DAC_VREF_R(8);
    analog_write(ANA_REG_16F, val);

    val = REG_CODEC_TX_EAR_COMP1_L(0x73);
    analog_write(ANA_REG_150, val);

    val = REG_CODEC_TX_EAR_COMP1_R(0x73);
    analog_write(ANA_REG_170, val);

    val = REG_CODEC_TX_EAR_IBSEL_L(1);
    analog_write(ANA_REG_151, val);

    val = REG_CODEC_TX_EAR_IBSEL_R(1);
    analog_write(ANA_REG_171, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_L(2) | REG_CODEC_TX_OCP_SEL_L(3);
    analog_write(ANA_REG_154, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_R(2) | REG_CODEC_TX_OCP_SEL_R(3);
    analog_write(ANA_REG_174, val);

    val = REG_CODEC_TX_EAR_GAIN_L;
    analog_write(ANA_REG_155, val);

    val = REG_CODEC_TX_EAR_GAIN_R;
    analog_write(ANA_REG_175, val);

    // DAC dre gain select dig ctrl mode
    val = DRE_GAIN_SEL_L | REG_CODEC_TX_EAR_VCM_L(3);
    analog_write(ANA_REG_156, val);

    val = DRE_GAIN_SEL_R | REG_CODEC_TX_EAR_VCM_R(3);
    analog_write(ANA_REG_176, val);

    val = REG_CODEC_TX_CASN_L(2) | REG_CODEC_TX_CASP_L(2) | REG_CODEC_TX_IB_SEL_ST2_L(2);
    analog_write(ANA_REG_15B, val);

    val = REG_CODEC_TX_CASN_R(2) | REG_CODEC_TX_CASP_R(2) | REG_CODEC_TX_IB_SEL_ST2_R(2);
    analog_write(ANA_REG_17B, val);

    val = REG_CODEC_TX_VREFBUF_ISEL_L(7);
    analog_write(ANA_REG_15C, val);

    val = REG_CODEC_TX_VREFBUF_ISEL_R(7);
    analog_write(ANA_REG_17C, val);

#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
    analog_aud_dc_calib_init();
    analog_aud_dc_calib_enable(true);
#endif

    analog_aud_clk_sel(ANA_CODEC_OSC);

#ifdef VCM_ON
    analog_aud_enable_common_internal(ANA_CODEC_USER_DAC, true);
#endif
}

void analog_sleep(void)
{
    uint16_t val;

#ifndef VCM_ALWAYS_LP
#ifndef VCM_ON
    if (codec_common_map)
#endif
    {
        analog_read(ANA_REG_03, &val);
        val |= REG_CODEC_LP_VCM;
        analog_write(ANA_REG_03, val);
    }
#endif
}

void analog_wakeup(void)
{
    uint16_t val;

#ifndef VCM_ALWAYS_LP
#ifndef VCM_ON
    if (codec_common_map)
#endif
    {
        analog_read(ANA_REG_03, &val);
        val &= ~REG_CODEC_LP_VCM;
        analog_write(ANA_REG_03, val);
    }
#endif
}

void analog_aud_codec_anc_enable(enum ANC_TYPE_T type, bool en)
{
    enum ANA_CODEC_USER_T user;
    enum AUD_CHANNEL_MAP_T ch_map;

    user = 0;
    ch_map = 0;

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

    ANALOG_DEBUG_TRACE(0, "%s: type=%d en=%d ch_map=0x%x", __func__, type, en, ch_map);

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

void analog_aud_codec_anc_boost(bool en)
{
}

void analog_aud_mickey_enable(bool en)
{
    if (en) {
        analog_aud_enable_vmic(ANA_CODEC_USER_MICKEY, CFG_HW_AUD_MICKEY_DEV, true);
        analog_aud_enable_codec_common(ANA_CODEC_USER_MICKEY, true);
    } else {
        analog_aud_enable_codec_common(ANA_CODEC_USER_MICKEY, false);
        analog_aud_enable_vmic(ANA_CODEC_USER_MICKEY, CFG_HW_AUD_MICKEY_DEV, false);
    }
}

void analog_aud_codec_adc_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    dev = hal_codec_get_input_path_cfg(input_path);

    if (en) {
        // Enable vmic first to overlap vmic stable time with codec vcm stable time
        analog_aud_enable_vmic(ANA_CODEC_USER_ADC, dev, true);
        analog_aud_enable_codec_common(ANA_CODEC_USER_ADC, true);
        analog_aud_enable_adda_common(ANA_CODEC_USER_ADC, true);
        analog_aud_set_adc_gain(input_path, ch_map);
        analog_aud_enable_adc(ANA_CODEC_USER_ADC, ch_map, true);
    } else {
        analog_aud_enable_adc(ANA_CODEC_USER_ADC, ch_map, false);
        analog_aud_enable_adda_common(ANA_CODEC_USER_ADC, false);
        analog_aud_enable_codec_common(ANA_CODEC_USER_ADC, false);
        analog_aud_enable_vmic(ANA_CODEC_USER_ADC, dev, false);
    }
}

void analog_aud_codec_adc2_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    dev = hal_codec_get_input_path_cfg(input_path);

    if (en) {
        // Enable vmic first to overlap vmic stable time with codec vcm stable time
        analog_aud_enable_vmic(ANA_CODEC_USER_ADC2, dev, true);
        analog_aud_enable_codec_common(ANA_CODEC_USER_ADC2, true);
        analog_aud_enable_adda_common(ANA_CODEC_USER_ADC2, true);
        analog_aud_set_adc_gain(input_path, ch_map);
        analog_aud_enable_adc(ANA_CODEC_USER_ADC2, ch_map, true);
    } else {
        analog_aud_enable_adc(ANA_CODEC_USER_ADC2, ch_map, false);
        analog_aud_enable_adda_common(ANA_CODEC_USER_ADC2, false);
        analog_aud_enable_codec_common(ANA_CODEC_USER_ADC2, false);
        analog_aud_enable_vmic(ANA_CODEC_USER_ADC2, dev, false);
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
            analog_aud_enable_dac_pa(CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV);
        } else {
            analog_aud_enable_dac_pa(0);
        }
    }
}

void analog_aud_codec_speaker_enable(bool en)
{
    ana_spk_req = en;
    analog_aud_codec_config_speaker();
}

void analog_aud_codec_dac_enable(bool en)
{
    if (en) {
        analog_aud_enable_codec_common(ANA_CODEC_USER_DAC, true);
        analog_aud_enable_adda_common(ANA_CODEC_USER_DAC, true);
        analog_aud_enable_dac(CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV);
#if !defined(AUDIO_OUTPUT_DC_CALIB_ANA) && !defined(AUDIO_OUTPUT_DC_CALIB)
        osDelay(1);
        analog_aud_codec_speaker_enable(true);
#endif
    } else {
#if !defined(AUDIO_OUTPUT_DC_CALIB_ANA) && !defined(AUDIO_OUTPUT_DC_CALIB)
        analog_aud_codec_speaker_enable(false);
        osDelay(1);
#endif
        analog_aud_enable_dac(0);
        analog_aud_enable_adda_common(ANA_CODEC_USER_DAC, false);
        analog_aud_enable_codec_common(ANA_CODEC_USER_DAC, false);
    }
}

void analog_aud_codec_open(void)
{
}

void analog_aud_codec_close(void)
{
    analog_aud_codec_speaker_enable(false);
    osDelay(1);
    analog_aud_codec_dac_enable(false);
}

void analog_aud_codec_mute(void)
{
#ifndef AUDIO_OUTPUT_DC_CALIB
    //analog_codec_tx_pa_gain_sel(0);
#endif

    ana_spk_muted = true;
    analog_aud_codec_config_speaker();
}

void analog_aud_codec_nomute(void)
{
    ana_spk_muted = false;
    analog_aud_codec_config_speaker();

#ifndef AUDIO_OUTPUT_DC_CALIB
    //analog_aud_set_dac_gain(dac_gain);
#endif
}

int analog_debug_config_audio_output(bool diff)
{
    return 0;
}

int analog_debug_config_codec(uint16_t mv)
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

void analog_aud_adc_dc_auto_calib_enable(enum AUD_CHANNEL_MAP_T ch_map, bool on)
{
    uint16_t val;
    int i;

    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
        if (ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
            analog_read(ANA_REG_10C + 0x10 * i, &val);
            if (on) {
                val = SET_BITFIELD(val, REG_CODEC_ADCA_CHANNEL_SEL, 0);
            } else {
                val = SET_BITFIELD(val, REG_CODEC_ADCA_CHANNEL_SEL, 2);
            }
            analog_write(ANA_REG_10C + 0x10 * i, val);
            osDelay(10);
        }
    }
}

static void analog_aud_adc_dc_calib_set_step(enum AUD_CHANNEL_MAP_T ch_map, uint16_t step)
{
    int i;
    uint16_t val;

    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
        if (ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
            analog_read(ANA_REG_104 + i * 0x10, &val);
            val = SET_BITFIELD(val, REG_CODEC_ADCA_IBSEL_OFFSET, step);
            analog_write(ANA_REG_104 + i * 0x10, val);
        }
    }
}

static void analog_aud_adc_dc_calib_offset_update_enable(enum AUD_CHANNEL_MAP_T ch_map, bool on)
{
    int i;
    uint16_t val;

    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
        if (ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
            analog_read(ANA_REG_106 + i * 0x10, &val);
            if (on) {
                val |= REG_CODEC_ADCA_OFFSET_CURRENT_EN;
                val &= ~(REG_CODEC_ADCA_OFFSET_CURRENT_SEL);
            } else {
                val |= REG_CODEC_ADCA_OFFSET_CURRENT_SEL;
                val &= ~(REG_CODEC_ADCA_OFFSET_CURRENT_EN);
            }
            analog_write(ANA_REG_106 + i * 0x10, val);
        }
    }
}

static void analog_aud_adc_dc_calib_offset_update(enum AUD_CHANNEL_MAP_T ch_map, uint16_t value)
{
    int i;
    uint16_t val;
    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
        value &= REG_CODEC_ADCA_OFFSET_BIT_MASK;
        if (ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
            analog_read(ANA_REG_107 + i * 0x10, &val);
            val = SET_BITFIELD(val, REG_CODEC_ADCA_OFFSET_BIT, value);
            analog_write(ANA_REG_107 + i * 0x10, val);
        }
    }
}

void analog_aud_adc_dc_offset_update(enum AUD_CHANNEL_MAP_T ch_map, uint16_t calib_step, uint16_t calib_value)
{
    analog_aud_adc_dc_calib_set_step(ch_map, calib_step);
    analog_aud_adc_dc_calib_offset_update(ch_map, calib_value);
    analog_aud_adc_dc_calib_offset_update_enable(ch_map, true);
}

void analog_capsensor_open(void) //0x82, 0x7779 \ 0x83, 0x0081 \ 0x84,0x0240
{
    analog_aud_enable_codec_bias_lp(true);  //0x80, 0x4000
    analog_capsensor_osc_clk_en(true); //0x5A 0xF04f
    // analog_capsensor_rc_clk_en(true);  //0x5A 0xF010
}

void analog_capsensor_reset_set(void)
{
    uint16_t val;

    analog_read(ANA_REG_14A, &val);
    val &= ~(SOFT_RESETN_CAPSENSOR | SOFT_RESETN_CAPSENSOR_REG);
    analog_write(ANA_REG_14A, val);
}

void analog_capsensor_reset_clear(void)
{
    uint16_t val;

    analog_read(ANA_REG_14A, &val);
    val |= SOFT_RESETN_CAPSENSOR | SOFT_RESETN_CAPSENSOR_REG;
    analog_write(ANA_REG_14A, val);
}

void analog_capsensor_clk_gate_on(void)
{
    uint16_t val;

    analog_read(ANA_REG_14A, &val);
    val &= ~(REG_CLK_CAPSENSOR_GATE_EN | REG_CLK_32K_CAPSENSOR_GATE_EN);
    analog_write(ANA_REG_14A, val);
}

void analog_capsensor_clk_gate_off(void)
{
    uint16_t val;

    analog_read(ANA_REG_14A, &val);
    val |= REG_CLK_CAPSENSOR_GATE_EN | REG_CLK_32K_CAPSENSOR_GATE_EN;
    analog_write(ANA_REG_14A, val);
}
