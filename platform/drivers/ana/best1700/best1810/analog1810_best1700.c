/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include EXTPMU_SPECIFIC_HDR(reg_analog1810)
#include EXTPMU_SPECIFIC_HDR(extanalog)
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

// ECO METAL_ID = 1 REG_03 RESERVED_DIG_15_0
#define EN_CLK_DAC_CH1                      (1 << 0)
#define CFG_SDM_RST_ENABLE                  (1 << 1)
#define CFG_CLASSD_DRE_LEVEL_SHIFT          2
#define CFG_CLASSD_DRE_LEVEL_MASK           (0x3F << CFG_CLASSD_DRE_LEVEL_SHIFT)
#define CFG_CLASSD_DRE_LEVEL(n)             BITFIELD_VAL(CFG_CLASSD_DRE_LEVEL, n)
#define CFG_CLASSD_DRE_THRESHOLD_SHIFT      8
#define CFG_CLASSD_DRE_THRESHOLD_MASK       (0x3 << CFG_CLASSD_DRE_THRESHOLD_SHIFT)
#define CFG_CLASSD_DRE_THRESHOLD(n)         BITFIELD_VAL(CFG_CLASSD_DRE_THRESHOLD, n)
#define CFG_CLASSD_BYPASS                   (1 << 10)
#define CFG_CLASSD_OVERFLOW_RST_MODE        (1 << 11)
#define CFG_CLASSD_OVERFLOW_MUSIC_REOPEN    (1 << 12)
#define REG_CLASSD_HALF_MODE_L              (1 << 13)
#define REG_CLASSD_HALF_MODE_R              (1 << 14)
#define CLASSD_ANA_PASS0_UPT_OFF_DR         (1 << 15)

// ECO METAL_ID = 1 REG_04 RESERVED_DIG_31_16
#define CFG_CLASSD_VREF_SEL_QTR_N6_SHIFT    0
#define CFG_CLASSD_VREF_SEL_QTR_N6_MASK     (0x1F << CFG_CLASSD_VREF_SEL_QTR_N6_SHIFT)
#define CFG_CLASSD_VREF_SEL_QTR_N6(n)       BITFIELD_VAL(CFG_CLASSD_VREF_SEL_QTR_N6, n)
#define CFG_CLASSD_VREF_SEL_HLF_N6_SHIFT    5
#define CFG_CLASSD_VREF_SEL_HLF_N6_MASK     (0x1F << CFG_CLASSD_VREF_SEL_HLF_N6_SHIFT)
#define CFG_CLASSD_VREF_SEL_HLF_N6(n)       BITFIELD_VAL(CFG_CLASSD_VREF_SEL_HLF_N6, n)
#define CFG_CLASSD_VREF_SEL_QTR_N12_SHIFT   10
#define CFG_CLASSD_VREF_SEL_QTR_N12_MASK    (0x1F << CFG_CLASSD_VREF_SEL_QTR_N12_SHIFT)
#define CFG_CLASSD_VREF_SEL_QTR_N12(n)      BITFIELD_VAL(CFG_CLASSD_VREF_SEL_QTR_N12, n)
#define CFG_CLASSD_QUAR_MODE_D_BYPASS       (1 << 15)

// ECO METAL_ID = 1 REG_07 RESERVED_DIG_32
#define CFG_CLASSD_HALF_MODE_D_BYPASS       RESERVED_DIG_32

// ECO METAL_ID = 1 REG_15 RESERVED_ANA_31_16
#define POL_CLK_OSC_ALN                     (1 << 1)
#define REG_CODEC_DIV_EN                    (1 << 2)
#define REG_CODEC_DIV_MODE                  (1 << 3)
#define CFG_CLASSD_GAIN_N6DB_L_DR           (1 << 4)
#define CFG_CLASSD_GAIN_N6DB_R_DR           (1 << 5)
#define CFG_CLASSD_GAIN_N12DB_L_DR          (1 << 6)
#define CFG_CLASSD_GAIN_N12DB_R_DR          (1 << 7)
#define CFG_CLASSD_VREF_SEL_INI_SHIFT       8
#define CFG_CLASSD_VREF_SEL_INI_MASK        (0x1F << CFG_CLASSD_VREF_SEL_INI_SHIFT)
#define CFG_CLASSD_VREF_SEL_INI(n)          BITFIELD_VAL(CFG_CLASSD_VREF_SEL_INI, n)
#define CFG_CLASSD_VREF_SEL_HLF_2_0_SHIFT   13
#define CFG_CLASSD_VREF_SEL_HLF_2_0_MASK    (0x7 << CFG_CLASSD_VREF_SEL_HLF_2_0_SHIFT)
#define CFG_CLASSD_VREF_SEL_HLF_2_0(n)      BITFIELD_VAL(CFG_CLASSD_VREF_SEL_HLF_2_0, n)

// ECO METAL_ID = 1 REG_16 RESERVED_ANA_47_32
#define CFG_CLASSD_VREF_SEL_HLF_5_3_SHIFT   0
#define CFG_CLASSD_VREF_SEL_HLF_5_3_MASK    (0x7 << CFG_CLASSD_VREF_SEL_HLF_5_3_SHIFT)
#define CFG_CLASSD_VREF_SEL_HLF_5_3(n)      BITFIELD_VAL(CFG_CLASSD_VREF_SEL_HLF_5_3, n)
#define CFG_CLASSD_GAIN_REF_DELAY_SHIFT     3
#define CFG_CLASSD_GAIN_REF_DELAY_MASK      (0x7 << CFG_CLASSD_GAIN_REF_DELAY_SHIFT)
#define CFG_CLASSD_GAIN_REF_DELAY(n)        BITFIELD_VAL(CFG_CLASSD_GAIN_REF_DELAY, n)
#define CFG_CLASSD_REF_GAIN_DELAY_SHIFT     6
#define CFG_CLASSD_REF_GAIN_DELAY_MASK      (0x7 << CFG_CLASSD_REF_GAIN_DELAY_SHIFT)
#define CFG_CLASSD_REF_GAIN_DELAY(n)        BITFIELD_VAL(CFG_CLASSD_REF_GAIN_DELAY, n)
#define CFG_CLASSD_REF_PVDD_DELAY_SHIFT     9
#define CFG_CLASSD_REF_PVDD_DELAY_MASK      (0x7 << CFG_CLASSD_REF_PVDD_DELAY_SHIFT)
#define CFG_CLASSD_REF_PVDD_DELAY(n)        BITFIELD_VAL(CFG_CLASSD_REF_PVDD_DELAY, n)
#define CFG_SDM_RST_THRESHOLD_3_0_SHIFT     12
#define CFG_SDM_RST_THRESHOLD_3_0_MASK      (0xF << CFG_SDM_RST_THRESHOLD_3_0_SHIFT)
#define CFG_SDM_RST_THRESHOLD_3_0(n)        BITFIELD_VAL(CFG_SDM_RST_THRESHOLD_3_0, n)

// ECO METAL_ID = 1 REG_17 RESERVED_ANA_55_48
#define CFG_SDM_RST_THRESHOLD_4             (1 << 0)
#define CFG_SDM_RST_WINDOW_SEL              (1 << 1)
#define REG_CLASSD_GAIN_N12DB_L             (1 << 2)
#define REG_CLASSD_GAIN_N12DB_R             (1 << 3)
#define CFG_CLASSD_MAX_OVERFLOW_DELAY_SHIFT 4
#define CFG_CLASSD_MAX_OVERFLOW_DELAY_MASK  (0xF << CFG_CLASSD_MAX_OVERFLOW_DELAY_SHIFT)
#define CFG_CLASSD_MAX_OVERFLOW_DELAY(n)    BITFIELD_VAL(CFG_CLASSD_MAX_OVERFLOW_DELAY, n)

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

static OPT_TYPE uint16_t vcodec_mv = (uint16_t)(VCODEC_VOLT * 1000);

#ifdef CLASSD_PA_ENABLE
static bool classd_pa_enabled = true;
static uint8_t dac_en_state;
static uint8_t pa_en_state;
#endif

static uint8_t ana_ci2s_idx = 0;

static bool ana_spk_req;
static bool ana_spk_muted;
static bool ana_spk_enabled;

static bool vtoi_enable = false;

static enum ANA_CODEC_USER_T POSSIBLY_UNUSED adc_map[MAX_ANA1810_MIC_CH_NUM];
static enum ANA_CODEC_USER_T vmic_map[MAX_VMIC_CH_NUM];
static enum ANA_CODEC_USER_T adda_common_map;
static enum ANA_CODEC_USER_T vcodec_map;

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
#ifdef SAR_ADC_ENABLE
static enum ANA_CODEC_USER_T sar_adc_map = 0;
#endif

static bool rc_osc_en;
static bool codec_osc_en;

static const int8_t adc_db[] = { -9, -6, -3, 0, 3, 6, 9, 12, };

static const int8_t tgt_adc_db[MAX_ANA1810_MIC_CH_NUM] = {
    ANALOG_ADC_A_GAIN_DB, ANALOG_ADC_B_GAIN_DB,
    ANALOG_ADC_C_GAIN_DB,
};

#ifdef DYN_ADC_GAIN
static int8_t dyn_adc_gain_db[MAX_ANA1810_MIC_CH_NUM];
STATIC_ASSERT(sizeof(dyn_adc_gain_db) == sizeof(tgt_adc_db), "dyn_adc_gain_db should have the same type and size as tgt_adc_db");
#endif

extern struct CODEC_DAC_DRE_CFG_T dac_dre_cfg;
void hal_codec_dac_dre_get_max_ini_ana_gain(uint8_t *p_ini_gain);
static void analogext_aud_dc_calib_enable(bool en);

static uint32_t analogext_aud_pmu_dac_dev_convert(uint32_t dac)
{
    uint32_t dac_dev = analog_codec_get_dac_dev();
    uint32_t pmu_dac_dev = 0;
    switch (dac_dev) {
        case MCU_CODEC_DAC_L:
            break;
        case PMU_CODEC_DAC_L:
            if (dac & AUD_CHANNEL_MAP_CH0) {
                pmu_dac_dev |= AUD_CHANNEL_MAP_CH0;
            }
            break;
        case PMU_CODEC_DAC_R:
            if (dac & AUD_CHANNEL_MAP_CH1) {
                pmu_dac_dev |= AUD_CHANNEL_MAP_CH1;
            }
            break;
        case (MCU_CODEC_DAC_L | PMU_CODEC_DAC_R):
            if (dac & AUD_CHANNEL_MAP_CH1) {
                pmu_dac_dev |= AUD_CHANNEL_MAP_CH1;
            }
            break;
        case (MCU_CODEC_DAC_L | PMU_CODEC_DAC_L):
            if (dac & AUD_CHANNEL_MAP_CH1) {
                pmu_dac_dev |= AUD_CHANNEL_MAP_CH0;
            }
            break;
        case (MCU_CODEC_DAC_R | PMU_CODEC_DAC_L):
            if (dac & AUD_CHANNEL_MAP_CH0) {
                pmu_dac_dev |= AUD_CHANNEL_MAP_CH0;
            }
            break;
        case (PMU_CODEC_DAC_L | PMU_CODEC_DAC_R):
            if (dac & AUD_CHANNEL_MAP_CH0) {
                pmu_dac_dev |= AUD_CHANNEL_MAP_CH0;
            }
            if (dac & AUD_CHANNEL_MAP_CH1) {
                pmu_dac_dev |= AUD_CHANNEL_MAP_CH1;
            }
            break;
    }
    TRACE(0, "dac_dev(0x%x) convert pmu_dac_dev(0x%x)", dac_dev, pmu_dac_dev);
    return pmu_dac_dev;
}

/***************************************************************/
static struct CODEC_DAC_CI2S_CFG_T ana_ci2s_cfg = {
    .txch_en = 0xf,
    .rxch_en = 0xf,
    .tx_dm = 1,
    .rx_dm = 1,
    .slv = 0,
    .clk_wordsize = 0,
    // 0:3M 1:1.5M
    .rate_sel = 0,
    .en_phase_sel = 0,
    .adc_fifo_th = 0,
    .dac_fifo_th = 0,
    .dac_en_ch0 = 1,
    .dac_en_ch1 = 1,
    .dac_sinc_rate_sel_ch0 = 1,
    .dac_sinc_rate_sel_ch1 = 1,

    .tdm_en = 1,
    .tdm_mode = 0,
    .tdm_ws_neg = 0,
    .tdm_frame_width = 1,
    .tdm_ws_width = 0,
    .tdm_slot_width = 1,
    .tdm_data_offset = 0,
    .i2s_data_offset = 0,

    .pol_clk_ci2s_tx = 1,
    .tdm_tx_edge = 1
};

static void analogext_codec_ci2s_enable(uint8_t ci2s_sel)
{
    uint16_t val;
    uint32_t dac = analogext_aud_pmu_dac_dev_convert(CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV);

    TRACE(0, "[%s] ci2s_sel = %x", __func__, ci2s_sel);
    if (ci2s_sel & CI2S_TX_EN) {
        pmu_ana_read(ANA_REG_301, &val);
        val |= CODEC_ADC_EN;
        pmu_ana_write(ANA_REG_301, val);

        pmu_ana_read(ANA_REG_360, &val);
        val = SET_BITFIELD(val, SOFT_RSTN_ADC, 0xf);
        pmu_ana_write(ANA_REG_360, val);

        pmu_ana_read(ANA_REG_35B, &val);
        val |= CODEC_CI2S_TX_EN;
        pmu_ana_write(ANA_REG_35B, val);

        pmu_ana_read(ANA_REG_35F, &val);
        val |= EN_CLK_ADC_ANA_MASK | EN_CLK_ADC_MASK;
        pmu_ana_write(ANA_REG_35F, val);

        pmu_ana_read(ANA_REG_272, &val);
        val |= REG_EN_CLKADC;
        pmu_ana_write(ANA_REG_272, val);

        pmu_ana_read(ANA_REG_277, &val);
        val |= EN_CLK_ADCA_CODEC | EN_CLK_ADCB_CODEC | EN_CLK_ADCC_CODEC
            | EN_CLK_ADCD_CODEC | EN_CLK_ADC_6M_CODEC;
        pmu_ana_write(ANA_REG_277, val);
    } else {
        pmu_ana_read(ANA_REG_277, &val);
        val &= ~(EN_CLK_ADCA_CODEC | EN_CLK_ADCB_CODEC | EN_CLK_ADCC_CODEC
            | EN_CLK_ADCD_CODEC | EN_CLK_ADC_6M_CODEC);
        pmu_ana_write(ANA_REG_277, val);

        pmu_ana_read(ANA_REG_272, &val);
        val &= ~REG_EN_CLKADC;
        pmu_ana_write(ANA_REG_272, val);

        pmu_ana_read(ANA_REG_35F, &val);
        val &= ~(EN_CLK_ADC_ANA_MASK | EN_CLK_ADC_MASK);
        pmu_ana_write(ANA_REG_35F, val);

        pmu_ana_read(ANA_REG_35B, &val);
        val &= ~CODEC_CI2S_TX_EN;
        pmu_ana_write(ANA_REG_35B, val);

        pmu_ana_read(ANA_REG_360, &val);
        val = SET_BITFIELD(val, SOFT_RSTN_ADC, 0);
        pmu_ana_write(ANA_REG_360, val);

        pmu_ana_read(ANA_REG_301, &val);
        val &= ~CODEC_ADC_EN;
        pmu_ana_write(ANA_REG_301, val);
    }

    if (ci2s_sel & CI2S_RX_EN) {
        pmu_ana_read(ANA_REG_183, &val);
        val |= CLASSAB_DAC_EN;
        pmu_ana_write(ANA_REG_183, val);

        pmu_ana_read(ANA_REG_360, &val);
        val |= SOFT_RSTN_DAC;
        pmu_ana_write(ANA_REG_360, val);

        pmu_ana_read(ANA_REG_35B, &val);
        val |= CODEC_CI2S_RX_EN;
        pmu_ana_write(ANA_REG_35B, val);

        pmu_ana_read(ANA_REG_360, &val);
        val |= EN_CLK_DAC;
        pmu_ana_write(ANA_REG_360, val);
        if ((pmu_get_metal_id() >= HAL_CHIP_METAL_ID_1) && (dac & AUD_CHANNEL_MAP_CH1)) {
            pmu_ana_read(ANA_REG_03, &val);
            val |= EN_CLK_DAC_CH1;
            pmu_ana_write(ANA_REG_03, val);
        }

        pmu_ana_read(ANA_REG_277, &val);
        val |= EN_CLK_DAC_CODEC_ANA;
        pmu_ana_write(ANA_REG_277, val);
    } else {
        pmu_ana_read(ANA_REG_277, &val);
        val &= ~EN_CLK_DAC_CODEC_ANA;
        pmu_ana_write(ANA_REG_277, val);

        if ((pmu_get_metal_id() >= HAL_CHIP_METAL_ID_1) && (dac & AUD_CHANNEL_MAP_CH1)) {
            pmu_ana_read(ANA_REG_03, &val);
            val &= ~EN_CLK_DAC_CH1;
            pmu_ana_write(ANA_REG_03, val);
        }
        pmu_ana_read(ANA_REG_360, &val);
        val &= ~EN_CLK_DAC;
        pmu_ana_write(ANA_REG_360, val);

        pmu_ana_read(ANA_REG_35B, &val);
        val &= ~CODEC_CI2S_RX_EN;
        pmu_ana_write(ANA_REG_35B, val);

        pmu_ana_read(ANA_REG_360, &val);
        val &= ~SOFT_RSTN_DAC;
        pmu_ana_write(ANA_REG_360, val);

        pmu_ana_read(ANA_REG_183, &val);
        val &= ~CLASSAB_DAC_EN;
        pmu_ana_write(ANA_REG_183, val);
    }

    if (ci2s_sel) {
        pmu_ana_read(ANA_REG_362, &val);
        val |= SOFT_RSTN_CI2S;
        pmu_ana_write(ANA_REG_362, val);

#if defined(PMU_LOW_POWER_CLOCK) && defined(__AUDIO_RESAMPLE__)
        // pmu clk originates from dcdc0 12M
        if (hal_cmu_get_audio_resample_status()) {
            pmu_ana_read(ANA_REG_361, &val);
            val |= BYPASS_DIV_CLK_12M;
            pmu_ana_write(ANA_REG_361, val);

            pmu_ana_read(ANA_REG_11E, &val);
            val |= REG_CLKMUX_LOWF_IN;
            pmu_ana_write(ANA_REG_11E, val);
        }
        else
#endif
        // pmu clk originates from dcdc0 24M or pll 24.576M
        {
            pmu_ana_read(ANA_REG_361, &val);
            val &= ~BYPASS_DIV_CLK_12M;
            pmu_ana_write(ANA_REG_361, val);

            pmu_ana_read(ANA_REG_11E, &val);
            val &= ~REG_CLKMUX_LOWF_IN;
            pmu_ana_write(ANA_REG_11E, val);
        }

        pmu_ana_read(ANA_REG_35B, &val);
        val |= CODEC_CI2S_EN;
        pmu_ana_write(ANA_REG_35B, val);
    } else {
        pmu_ana_read(ANA_REG_35B, &val);
        val &= ~CODEC_CI2S_EN;
        pmu_ana_write(ANA_REG_35B, val);

        pmu_ana_read(ANA_REG_362, &val);
        val &= ~SOFT_RSTN_CI2S;
        pmu_ana_write(ANA_REG_362, val);
    }
}

static void analogext_codec_ci2s_tx_en(bool enable)
{
    TRACE(0,"%s", __func__);
    if (enable) {
        ana_ci2s_idx |= CI2S_TX_EN;
    } else {
        ana_ci2s_idx &= ~CI2S_TX_EN;
    }
    analogext_codec_ci2s_enable(ana_ci2s_idx);
}

static void analogext_codec_ci2s_rx_en(bool enable)
{
    TRACE(0,"%s", __func__);
    if (enable) {
        ana_ci2s_idx |= CI2S_RX_EN;
    } else {
        ana_ci2s_idx &= ~CI2S_RX_EN;
    }
    analogext_codec_ci2s_enable(ana_ci2s_idx);
}

static void analogext_codec_ci2s_adc_en(bool enable)
{
    if (enable) {
        hal_codec_ci2s_rx_enable(enable);
        analogext_codec_ci2s_tx_en(enable);
    } else {
        analogext_codec_ci2s_tx_en(enable);
        hal_codec_ci2s_rx_enable(enable);
    }
}

static void analogext_codec_ci2s_dac_en(bool enable)
{
    if (enable) {
        hal_codec_ci2s_tx_enable(enable);
        analogext_codec_ci2s_rx_en(enable);
    } else {
        analogext_codec_ci2s_rx_en(enable);
        hal_codec_ci2s_tx_enable(enable);
    }
}

static void analogext_codec_ci2s_slv_inf(void)
{
    struct CODEC_DAC_CI2S_CFG_T * ci2s = &ana_ci2s_cfg;
    uint32_t dac_dev = analog_codec_get_dac_dev();
    uint16_t val;

    if (ci2s->rate_sel == 0) {
        if (dac_dev == (PMU_CODEC_DAC_L | PMU_CODEC_DAC_R)) {
            ci2s->tdm_frame_width = 1;
            ci2s->tx_dm = 1;
            ci2s->rx_dm = 1;
            ci2s->pol_clk_ci2s_tx = 0;
            ci2s->tdm_tx_edge = 1;
        } else {
            ci2s->tdm_frame_width = 0;
            ci2s->tx_dm = 0;
            ci2s->rx_dm = 0;
            ci2s->pol_clk_ci2s_tx = 0;
            ci2s->tdm_tx_edge = 1;
        }
    } else if (ci2s->rate_sel == 1) {
        ci2s->tdm_frame_width = 1;
        ci2s->tx_dm = 1;
        ci2s->rx_dm = 1;
        ci2s->pol_clk_ci2s_tx = 0;
        ci2s->tdm_tx_edge = 1;
    }

    val = SOFT_RESETN_CODEC_ADC;
    pmu_ana_write(ANA_REG_15B, val);

    val = EN_CLK_ADC_SINC1(0xf) | EN_CLK_ADC_SINC2(0xf) | EN_CLK_ADC_SINC3(0) | EN_CLK_ADC_3_6_DOWN(0);
    pmu_ana_write(ANA_REG_278, val);

    val = EN_CLK_ADC_HBF1(0) | EN_CLK_ADC_HBF2(0) | EN_CLK_ADC_HBF3(0);
    pmu_ana_write(ANA_REG_279, val);

    val = CFG_DIV_CI2S(0) | BYPASS_DIV_CI2S | SEL_CI2S_CLKIN | EN_CLK_CI2S | SOFT_RSTN_CI2S;
    // val &= ~(POL_CLK_CI2S_IN | EN_CLK_CI2S_OUT | EN_SCLK_CI2S | POL_CLK_CI2S_OUT);
    pmu_ana_write(ANA_REG_362, val);

    pmu_ana_read(ANA_REG_301, &val);
    val |= CODEC_ADC_EN_CH0 | CODEC_ADC_EN_CH1 | CODEC_ADC_EN_CH2 | CODEC_ADC_EN_CH3;
    pmu_ana_write(ANA_REG_301, val);

    pmu_ana_read(ANA_REG_302, &val);
    val |= CODEC_ADC_EN_MODE;
    pmu_ana_write(ANA_REG_302, val);

    pmu_ana_read(ANA_REG_306, &val);
    val = SET_BITFIELD(val, CODEC_ADC_START_CNT ,0);
    pmu_ana_write(ANA_REG_306, val);

    pmu_ana_read(ANA_REG_307, &val);
    val |= CODEC_DAC_EN_CH0 | CODEC_DAC_EN_CH1;
    pmu_ana_write(ANA_REG_307, val);

    // codec ci2s cfg low delay
    pmu_ana_read(ANA_REG_308, &val);
    val = SET_BITFIELD(val, CODEC_DAC_SINC_RATE_SEL, 2);
    val |= CODEC_DAC_SINC_CAS_CH0 | CODEC_DAC_SINC_CAS_CH1;
    pmu_ana_write(ANA_REG_308, val);

    pmu_ana_read(ANA_REG_309, &val);
    val = SET_BITFIELD(val, CODEC_DAC_START_CNT, 2);
    // dac clk lock ws clk
    val |= CODEC_DAC_EN_MODE;
    pmu_ana_write(ANA_REG_309, val);

    pmu_ana_read(ANA_REG_35B, &val);
    val = SET_BITFIELD(val, CODEC_CI2S_TXCH_EN, ci2s->txch_en);
    val = SET_BITFIELD(val, CODEC_CI2S_RXCH_EN, ci2s->rxch_en);
    val |= CODEC_CI2S_MSTN_SLV_MODE;
    if (ci2s->tdm_tx_edge == 1) {
        val |= CODEC_CI2S_TDM_TX_EDGE;
    }
    pmu_ana_write(ANA_REG_35B, val);

    val = CODEC_CI2S_TDM_EN | CODEC_CI2S_TDM_FRAME_WIDTH(ci2s->tdm_frame_width)
        | CODEC_CI2S_TDM_WS_WIDTH(ci2s->tdm_ws_width) | CODEC_CI2S_TDM_SLOT_WIDTH(ci2s->tdm_slot_width);
    pmu_ana_write(ANA_REG_35C, val);

    val = CODEC_CI2S_RX_DM(ci2s->rx_dm) | CODEC_CI2S_TX_DM(ci2s->tx_dm) | CODEC_CI2S_RATE_SEL(ci2s->rate_sel);
    pmu_ana_write(ANA_REG_35D, val);

    // 1809B should keep EN_CLK_ADC_FREE enable
    pmu_ana_read(ANA_REG_35F, &val);
    val = SET_BITFIELD(val, SOFT_RSTN_ADC_ANA, 0x1f);
    val |= EN_CLK_ADC_FREE | EN_CLK_ADC_ANA_FREE;
    pmu_ana_write(ANA_REG_35F, val);

    val = POL_ADC_ANA(0) | SOFT_RSTN_ADC_FREE;
    pmu_ana_write(ANA_REG_360, val);

    pmu_ana_read(ANA_REG_361, &val);
    if (ci2s->pol_clk_ci2s_tx == 1) {
        val |= POL_CLK_CI2S_TX;
    }
    pmu_ana_write(ANA_REG_361, val);
}
/***************************************************************/

static void analogext_pu_osc(int enable)
{
    uint16_t val_1c;
    uint16_t val_10d;
    uint32_t lock;

    lock = int_lock();
    rc_osc_en = !!enable;
    if (!codec_osc_en) {
        pmu_ana_read(ANA_REG_1C, &val_1c);
        pmu_ana_read(ANA_REG_10D, &val_10d);
        if (enable) {
            val_10d |= REG_PU_OSC;
            val_1c |= EN_CLK_OSC;
        } else {
            val_1c &= ~EN_CLK_OSC;
            val_10d &= ~REG_PU_OSC;
        }
        pmu_ana_write(ANA_REG_10D, val_10d);
        pmu_ana_write(ANA_REG_1C, val_1c);
    }
    int_unlock(lock);
}

static void analogext_aud_osc_clk_enable(bool enable)
{
    uint16_t val;
    uint32_t lock;
    uint16_t bfv;
    uint32_t dac;
    dac = analogext_aud_pmu_dac_dev_convert(CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV);

    lock = int_lock();
    if (enable && dac) {
        codec_osc_en = true;
        pmu_ana_read(ANA_REG_10D, &val);
        val |= REG_PU_OSC | REG_CRYSTAL_SEL;
        pmu_ana_write(ANA_REG_10D, val);
        pmu_ana_read(ANA_REG_1C, &val);
        val |= EN_CLK_OSC;
        pmu_ana_write(ANA_REG_1C, val);
        pmu_ana_read(ANA_REG_116, &val);
        val |= CFG_TX_CLK_INV;
        pmu_ana_write(ANA_REG_116, val);
    } else {
        pmu_ana_read(ANA_REG_116, &val);
        val &= ~CFG_TX_CLK_INV;
        pmu_ana_write(ANA_REG_116, val);
        pmu_ana_read(ANA_REG_1C, &val);
        val &= ~EN_CLK_OSC;
        pmu_ana_write(ANA_REG_1C, val);
        pmu_ana_read(ANA_REG_10D, &val);
        if (rc_osc_en) {
            bfv = REG_CRYSTAL_SEL;
        } else {
            bfv = REG_PU_OSC | REG_CRYSTAL_SEL;
        }
        val &= ~bfv;
        pmu_ana_write(ANA_REG_10D, val);
        codec_osc_en = false;
    }
    int_unlock(lock);
}

#ifdef RC48M_ENABLE
static void analogext_rc48m_enable(void)
{
}
#endif

static void analogext_aud_enable_dac_with_classab(uint32_t dac, bool switch_pa)
{
    uint16_t val;
    uint16_t val_10c;
    uint16_t val_10e;
    uint16_t val_10f;
    uint16_t val_112;
    uint16_t val_115;
    uint16_t val_116;
    uint16_t val_11e;
    uint16_t val_14f;
    uint16_t val_1a8;
    uint16_t val_280;

    pmu_ana_read(ANA_REG_10C, &val_10c);
    pmu_ana_read(ANA_REG_10F, &val_10f);
    pmu_ana_read(ANA_REG_10E, &val_10e);
    pmu_ana_read(ANA_REG_112, &val_112);
    pmu_ana_read(ANA_REG_115, &val_115);
    pmu_ana_read(ANA_REG_116, &val_116);
    pmu_ana_read(ANA_REG_11E, &val_11e);
    pmu_ana_read(ANA_REG_14F, &val_14f);
    pmu_ana_read(ANA_REG_1A8, &val_1a8);

    if (dac & (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)) {
        val_1a8 |= REG_EN_CLKDAC;
        pmu_ana_write(ANA_REG_1A8, val_1a8);
        val_10e |= REG_CODEC_TX_EAR_ENBIAS | REG_CODEC_TX_EAR_LPBIAS;
        pmu_ana_write(ANA_REG_10E, val_10e);

        osDelay(1);
        val_116 |= CFG_TX_TREE_EN;
        pmu_ana_write(ANA_REG_116, val_116);
        osDelay(1);

        pmu_ana_read(ANA_REG_188, &val);
        val = SET_BITFIELD(val, CLASSAB_DAC_SDM_GAIN, 2);
        pmu_ana_write(ANA_REG_188, val);

        if (dac & AUD_CHANNEL_MAP_CH0) {
            val_115 |= REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_LCLK;
            val_10e |= REG_CODEC_TX_EAR_DR_EN_L;
            if (!switch_pa) {
                val_115 |= REG_CODEC_TX_EN_LDAC_ANA;
            }
            val_10f = SET_BITFIELD(val_10f, REG_OCP_SEL_L, 3);
        }
        if (dac & AUD_CHANNEL_MAP_CH1) {
            val_115 |= REG_CODEC_TX_EN_RCLK;
            val_11e |= REG_CODEC_TX_EN_EARPA_R;
            val_14f |= REG_CODEC_TX_EAR_DR_EN_R;
            if (!switch_pa) {
                val_115 |= REG_CODEC_TX_EN_RDAC_ANA;
            }
            val_10c = SET_BITFIELD(val_10c, REG_OCP_SEL_R, 3);
        }

        val_280 = EN_CLK_DAC_SINC2 | EN_CLK_DAC_SDM_CLSAB;
        pmu_ana_write(ANA_REG_280, val_280);

        pmu_ana_read(ANA_REG_15B, &val);
        val |= SOFT_RESETN_CODEC_DAC;
        pmu_ana_write(ANA_REG_15B, val);

        pmu_ana_write(ANA_REG_10C, val_10c);
        pmu_ana_write(ANA_REG_10F, val_10f);
        pmu_ana_write(ANA_REG_11E, val_11e);
        pmu_ana_write(ANA_REG_115, val_115);
        pmu_ana_write(ANA_REG_10E, val_10e);
        pmu_ana_write(ANA_REG_14F, val_14f);
        val_112 |= REG_CODEC_TX_EN_DACLDO;
        pmu_ana_write(ANA_REG_112, val_112);
        val_116 |= REG_CODEC_TX_EN_LPPA;
        pmu_ana_write(ANA_REG_116, val_116);
        osDelay(1);
        if (dac & AUD_CHANNEL_MAP_CH0) {
            val_115 |= REG_CODEC_TX_EN_S1PA_L;
            pmu_ana_write(ANA_REG_115, val_115);
        }
        if (dac & AUD_CHANNEL_MAP_CH1) {
            val_14f |= REG_CODEC_TX_EN_S1PA_R;
            pmu_ana_write(ANA_REG_14F, val_14f);
        }
        // Ensure 1ms delay before enabling dac_pa
        osDelay(1);
    } else {
        // Ensure 1ms delay after disabling dac_pa
        osDelay(1);
        val_115 &= ~REG_CODEC_TX_EN_S1PA_L;
        val_14f &= ~REG_CODEC_TX_EN_S1PA_R;
        pmu_ana_write(ANA_REG_115, val_115);
        pmu_ana_write(ANA_REG_14F, val_14f);
        osDelay(1);
        val_115 &= ~(REG_CODEC_TX_EN_EARPA_L | REG_CODEC_TX_EN_LCLK);
        if (!switch_pa) {
            val_115 &= ~REG_CODEC_TX_EN_LDAC_ANA;
        }
        val_115 &= ~REG_CODEC_TX_EN_RCLK;
        val_11e &= ~REG_CODEC_TX_EN_EARPA_R;
        if (!switch_pa) {
            val_115 &= ~REG_CODEC_TX_EN_RDAC_ANA;
        }
        pmu_ana_write(ANA_REG_11E, val_11e);
        pmu_ana_write(ANA_REG_115, val_115);

        val_112 &= ~REG_CODEC_TX_EN_DACLDO;
        pmu_ana_write(ANA_REG_112, val_112);
        val_116 &= ~REG_CODEC_TX_EN_LPPA;
        pmu_ana_write(ANA_REG_116, val_116);
        osDelay(1);

        val_116 &= ~CFG_TX_TREE_EN;
        pmu_ana_write(ANA_REG_116, val_116);
        osDelay(1);

        val_14f &= ~REG_CODEC_TX_EAR_DR_EN_R;
        pmu_ana_write(ANA_REG_14F, val_14f);

        val_10e &= ~(REG_CODEC_TX_EAR_ENBIAS | REG_CODEC_TX_EAR_LPBIAS | REG_CODEC_TX_EAR_DR_EN_L);
        pmu_ana_write(ANA_REG_10E, val_10e);

        pmu_ana_read(ANA_REG_15B, &val);
        val &= ~SOFT_RESETN_CODEC_DAC;
        pmu_ana_write(ANA_REG_15B, val);

        val_280 = 0;
        pmu_ana_write(ANA_REG_280, val_280);
        val_1a8 &= ~REG_EN_CLKDAC;
        pmu_ana_write(ANA_REG_1A8, val_1a8);

        val_10f = SET_BITFIELD(val_10f, REG_OCP_SEL_L, 0);
        val_10c = SET_BITFIELD(val_10c, REG_OCP_SEL_R, 0);
        pmu_ana_write(ANA_REG_10F, val_10f);
        pmu_ana_write(ANA_REG_10C, val_10c);
    }
}

static void analogext_aud_enable_dac_pa_classab(uint32_t dac)
{
    uint16_t val_115;
    uint16_t val_14f;

    pmu_ana_read(ANA_REG_115, &val_115);
    if (dac & (AUD_CHANNEL_MAP_CH0)) {
        val_115 |= REG_CODEC_TX_EN_S4PA_L;
    } else {
        val_115 &= ~REG_CODEC_TX_EN_S4PA_L;
    }
    pmu_ana_write(ANA_REG_115, val_115);

    pmu_ana_read(ANA_REG_14F, &val_14f);
    if (dac & (AUD_CHANNEL_MAP_CH1)) {
        val_14f |= REG_CODEC_TX_EN_S4PA_R;
    } else {
        val_14f &= ~REG_CODEC_TX_EN_S4PA_R;
    }
    pmu_ana_write(ANA_REG_14F, val_14f);
}

#ifdef CLASSD_PA_ENABLE
static void analogext_aud_volt_ctrl_config(void)
{
    // 1810 Classd DAC ctrl voltage quarter mode launch
    uint16_t val;
    uint32_t dac = analogext_aud_pmu_dac_dev_convert(CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV);

    ASSERT(pmu_get_metal_id() >= HAL_CHIP_METAL_ID_1, "ERROR!! 1810 ClassD not support metal%d", pmu_get_metal_id());

    val = CFG_WINDOW_WIDTH_15_0(0xffff);
    pmu_ana_write(ANA_REG_390, val);
    val = CFG_WINDOW_WIDTH_22_16(0x3);
    pmu_ana_write(ANA_REG_392, val);

    // classd ramp take noise
    val = CLASSD_RAMP_STEP(0x40);
    pmu_ana_write(ANA_REG_393, val);

    val = CFG_VTOI_EN_CLASSD_EN_DELAY_L(0x18) | CFG_CLASSD_EN_CLASSD_RSTN_DELAY_L(0x5a0);
    pmu_ana_write(ANA_REG_17E, val);
    val = CFG_VTOI_EN_CLASSD_EN_DELAY_R(0x18) | CFG_CLASSD_EN_CLASSD_RSTN_DELAY_R(0x5a0);
    pmu_ana_write(ANA_REG_181, val);

    val = CFG_PATRN_RSTN_CLASSD_EN0_DELAY_L(0x18) | CFG_CLASSD_RSTN0_PATRN_RSTN_DELAY_L(0x18) | CFG_CLASSD_RSTN_DAC_ENABLE_DELAY_L(0x18);
    pmu_ana_write(ANA_REG_17F, val);
    val = CFG_PATRN_RSTN_CLASSD_EN0_DELAY_R(0x18) | CFG_CLASSD_RSTN0_PATRN_RSTN_DELAY_R(0x18) | CFG_CLASSD_RSTN_DAC_ENABLE_DELAY_R(0x18);
    pmu_ana_write(ANA_REG_182, val);

    // val = CFG_CLASSD_DUAL_CH_MODE | CFG_CLASSD_STEP0_PATRN_RSTN0_DELAY_L(0x78) | CFG_CLASSD_STEP0_PATRN_RSTN0_DELAY_R(0x78);
    val = CFG_CLASSD_STEP0_PATRN_RSTN0_DELAY_L(0x78) | CFG_CLASSD_STEP0_PATRN_RSTN0_DELAY_R(0x78);
    if (dac == (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)) {
        val |= CFG_CLASSD_DUAL_CH_MODE;
    }
    pmu_ana_write(ANA_REG_180, val);

    val = CFG_STEP_DOWN_DELAY(0xa410);
    pmu_ana_write(ANA_REG_162, val);
    val = CFG_STEP_UP_DELAY(0x258);
    pmu_ana_write(ANA_REG_163, val);
    val = CFG_THRESHOLD_0P025(0x1);
    pmu_ana_write(ANA_REG_164, val);

    val = CFG_THRESHOLD_0(0xd) | CFG_THRESHOLD_1(0x23);
    pmu_ana_write(ANA_REG_168, val);
    val = CFG_THRESHOLD_2(0x50) | CFG_THRESHOLD_3(0xb7);
    pmu_ana_write(ANA_REG_167, val);

    val = CFG_CLASSD_VREF_SEL_0(0x12) | CFG_THRES_STEP_0(0x0) | CFG_THRES_STEP_1(0X5);
    pmu_ana_write(ANA_REG_16B, val);
    val = CFG_THRES_STEP_2(0xb) | CFG_THRES_STEP_3(0xb);
    pmu_ana_write(ANA_REG_16A, val);

    val = CFG_CLASSD_VREF_SEL_2(0x1a) | CFG_CLASSD_VREF_SEL_1(0x17);
    pmu_ana_write(ANA_REG_16C, val);
    val = CFG_CLASSD_VREF_SEL_4(0x20) | CFG_CLASSD_VREF_SEL_3(0x1d);
    pmu_ana_write(ANA_REG_16D, val);
    val = CFG_CLASSD_VREF_SEL_6(0x26) | CFG_CLASSD_VREF_SEL_5(0x23);
    pmu_ana_write(ANA_REG_16E, val);
    val = CFG_CLASSD_VREF_SEL_8(0x2b) | CFG_CLASSD_VREF_SEL_7(0x28);
    pmu_ana_write(ANA_REG_16F, val);
    val = CFG_CLASSD_VREF_SEL_10(0x2f) | CFG_CLASSD_VREF_SEL_9(0x2c);
    pmu_ana_write(ANA_REG_170, val);
    val = CFG_CLASSD_VREF_SEL_11(0x32);
    pmu_ana_write(ANA_REG_171, val);
    val = CFG_CLASSD_VREF_SEL_2_QTR(0x2) | CFG_CLASSD_VREF_SEL_QTR(0x12);
    pmu_ana_write(ANA_REG_174, val);

    val = CFG_CLASSD_DIG_BUCK_VOUT_1(0x1a) | CFG_CLASSD_DIG_BUCK_VOUT_0(0xc);
    pmu_ana_write(ANA_REG_175, val);
    val = CFG_CLASSD_DIG_BUCK_VOUT_3(0x35) | CFG_CLASSD_DIG_BUCK_VOUT_2(0x28);
    pmu_ana_write(ANA_REG_176, val);
    val = CFG_CLASSD_DIG_BUCK_VOUT_5(0x4f) | CFG_CLASSD_DIG_BUCK_VOUT_4(0x42);
    pmu_ana_write(ANA_REG_177, val);
    val = CFG_CLASSD_DIG_BUCK_VOUT_7(0x6a) | CFG_CLASSD_DIG_BUCK_VOUT_6(0x5d);
    pmu_ana_write(ANA_REG_178, val);
    val = CFG_CLASSD_DIG_BUCK_VOUT_9(0x86) | CFG_CLASSD_DIG_BUCK_VOUT_8(0x78);
    pmu_ana_write(ANA_REG_179, val);
    val = CFG_CLASSD_DIG_BUCK_VOUT_11(0xa1) | CFG_CLASSD_DIG_BUCK_VOUT_10(0x93);
    pmu_ana_write(ANA_REG_17A, val);

    val = CFG_CLASSD_DIG_BUCK_VOUT_QTR(0xc);
    pmu_ana_write(ANA_REG_17D, val);

    val = RAMP_STEP_CH0(0xff) | RAMP_INTERVAL_CH0(0x2);
    pmu_ana_write(ANA_REG_187, val);
    val = RAMP_STEP_CH1(0xff) | RAMP_INTERVAL_CH1(0x2);
    pmu_ana_write(ANA_REG_186, val);
    val = RAMP_EN_CH0 | RAMP_EN_CH1;
    pmu_ana_write(ANA_REG_184, val);

    val = DAC_GAIN_CH0_15_0(0x4000);
    pmu_ana_write(ANA_REG_18C, val);
    val = DAC_GAIN_CH0_19_16(0);
    pmu_ana_write(ANA_REG_18D, val);
    val = DAC_GAIN_CH1_15_0(0x4000);
    pmu_ana_write(ANA_REG_18A, val);
    val = DAC_GAIN_CH1_19_16(0);
    pmu_ana_write(ANA_REG_18B, val);

    pmu_ana_read(ANA_REG_183, &val);
    val |= DAC_GAIN_UPDATE;
    pmu_ana_write(ANA_REG_183, val);

    // 1810 metal id >= 1
    // eco dre cfg
    pmu_ana_read(ANA_REG_183, &val);
    val &= ~(DRE_PASS0_UPDATE_DIG_GAIN_CH0 | DRE_PASS0_UPDATE_DIG_GAIN_CH1);
    pmu_ana_write(ANA_REG_183, val);

    val = CFG_CLASSD_REF_GAIN_DELAY(1) | CFG_CLASSD_REF_PVDD_DELAY(7) | CFG_CLASSD_GAIN_REF_DELAY(7) | CFG_CLASSD_VREF_SEL_HLF_5_3(2);
    pmu_ana_write(ANA_REG_16, val);

    val = CFG_CLASSD_VREF_SEL_QTR_N6(0x12) | CFG_CLASSD_VREF_SEL_HLF_N6(0x12) | CFG_CLASSD_VREF_SEL_QTR_N12(0x12);
    pmu_ana_write(ANA_REG_04, val);
    val = CFG_CLASSD_VREF_SEL_HLF_2_0(2) | CFG_CLASSD_VREF_SEL_INI(0x12);
    pmu_ana_write(ANA_REG_15, val);

    //dre config
    pmu_ana_read(ANA_REG_183, &val);
    val |= DRE_PASS0_UPDATE_DIG_GAIN_CH0 | DRE_PASS0_UPDATE_DIG_GAIN_CH1;
    pmu_ana_write(ANA_REG_183, val);
}

static void analogext_aud_classd_config(void)
{
    uint16_t val;

    // open classd

    // 0.7v n12 n6 quart half mode set
    val = REG_CLASSD_GAIN_N12DB_L | REG_CLASSD_GAIN_N12DB_R | CFG_CLASSD_MAX_OVERFLOW_DELAY(9);
    pmu_ana_write(ANA_REG_17, val);

    // n6db mode close
    val = 0;
    pmu_ana_write(ANA_REG_194, val);

    val = REG_CLASSD_QUARTER_MODE_L | REG_CLASSD_VREF_SEL_2_L(2) | REG_CLASSD_VREF_SEL_L(0x14); //0x10 0x12
    pmu_ana_write(ANA_REG_15C, val);

    val = REG_CLASSD_QUARTER_MODE_R | REG_CLASSD_VREF_SEL_2_R(2) | REG_CLASSD_VREF_SEL_R(0x14); //0x10 0x12
    pmu_ana_write(ANA_REG_15D, val);

    // half mode close
    /* CFG_CLASSD_DRE_LEVEL:
    0 [5]   0:1.125 1:1
    1 [4:3] 0:1.125 1:1 2:half_n6 3:qtr_n12
    2 [2:1] 0:1.125 1:1 2:half_n6 3:qtr_n12
    3 [0]   0:qtr   1:qtr_n12 */
    val = CFG_CLASSD_DRE_LEVEL(0xd) | CFG_CLASSD_DRE_THRESHOLD(3)
        | CLASSD_ANA_PASS0_UPT_OFF_DR; // dre step4: 0xd 3 step2: 1 0
    pmu_ana_write(ANA_REG_03, val);

    val = REG_CLASSD_DAC_ENABLE_L | REG_CLASSD_DAC_ENABLE_R | CFG_CLASSD_DIG_BUCK_VOUT_DR
        | REG_CLASSD_DIG_BUCK_VOUT(0xc) | CFG_LEVEL(1); //0x0 0xc
    pmu_ana_write(ANA_REG_15E, val);

    // n12 n6 quart half mode dr set
    val = CFG_CLASSD_DAC_ENABLE_L_DR | CFG_CLASSD_PATTERN_RSTN_L_DR
        | CFG_CLASSD_QUARTER_MODE_L_DR | CFG_CLASSD_EN_L_DR | CFG_CLASSD_VTOI_EN_L_DR | CFG_CLASSD_VREF_SEL_2_L_DR
        | CFG_CLASSD_VREF_SEL_L_DR | CFG_CLASSD_OFFSET_EN_L_DR | CFG_CLASSD_RSTN_L_DR;
    pmu_ana_write(ANA_REG_15F, val);

    val = CFG_CLASSD_DAC_ENABLE_R_DR | CFG_CLASSD_PATTERN_RSTN_R_DR
        | CFG_CLASSD_QUARTER_MODE_R_DR | CFG_CLASSD_EN_R_DR | CFG_CLASSD_VTOI_EN_R_DR | CFG_CLASSD_VREF_SEL_2_R_DR
        | CFG_CLASSD_VREF_SEL_R_DR | CFG_CLASSD_OFFSET_EN_R_DR | CFG_CLASSD_RSTN_R_DR;
    pmu_ana_write(ANA_REG_160, val);

    pmu_ana_read(ANA_REG_15, &val);
    val |= CFG_CLASSD_GAIN_N6DB_L_DR | CFG_CLASSD_GAIN_N6DB_R_DR
        | CFG_CLASSD_GAIN_N12DB_L_DR | CFG_CLASSD_GAIN_N12DB_R_DR;
    pmu_ana_write(ANA_REG_15, val);

    val = CFG_CLASSD_HALF_MODE_R_DR | CFG_CLASSD_HALF_MODE_L_DR |
        REG_CLASSD_CAP4_IN_R_3_1(4) | REG_CLASSD_CAP4_IN_L_3_1(4) | REG_CLASSD_CAP3_IN_R(9) | REG_CLASSD_CAP3_IN_L(9);
    pmu_ana_write(ANA_REG_196, val);

    val = REG_CLASSD_GAIN_INT_L_DR | REG_CLASSD_GAIN_INT_R_DR;
    pmu_ana_write(ANA_REG_197, val);

    val = REG_CLASSD_S4_IN_L | REG_CLASSD_VCM_DAC_IBIT_L(2) | REG_CLASSD_VCM_DAC_IBIT_R(2);
    pmu_ana_write(ANA_REG_1A6, val);

    val = REG_CLK_SW_IN_CLASSD_L | REG_CLK_SW_IN_CLASSD_L_DR | CFG_CLK_SW_EN_CLASSD_L;
    pmu_ana_write(ANA_REG_18F, val);
    val = 0;
    pmu_ana_write(ANA_REG_191, val);

    pmu_ana_read(ANA_REG_188, &val);
    val = SET_BITFIELD(val, CLASSD_DITHER_GAIN, 2);
    val = SET_BITFIELD(val, CLASSD_SDM_GAIN, 4);
    val = SET_BITFIELD(val, CLK_CLASSD_DAC_OUT_PHASE, 1);
    pmu_ana_write(ANA_REG_188, val);

    val = REG_CLASSD_CAP2_IN_R(9) | REG_CLASSD_CAP2_IN_L(9) | REG_CLASSD_CAP1_IN_R(9) | REG_CLASSD_CAP1_IN_L(9);
    pmu_ana_write(ANA_REG_195, val);

    val = REG_CLASSD_IBSEL_OFF_R(8) | REG_CLASSD_IBSEL_OFF_L(8) | REG_CLASSD_IBSEL_OCP_R(8) | REG_CLASSD_IBSEL_OCP_L(8);
    pmu_ana_write(ANA_REG_199, val);

    // pwr reduce
    val = REG_CLASSD_IBSEL_OP2_R(4) | REG_CLASSD_IBSEL_OP2_L(4) | REG_CLASSD_IBSEL_OP1_R(8) | REG_CLASSD_IBSEL_OP1_L(8);
    pmu_ana_write(ANA_REG_19A, val);

    val = REG_CLASSD_IBSEL_OP4_R(4) | REG_CLASSD_IBSEL_OP4_L(4) | REG_CLASSD_IBSEL_OP3_R(4) | REG_CLASSD_IBSEL_OP3_L(4);
    pmu_ana_write(ANA_REG_19B, val);

    val = REG_CLASSD_IBSEL_OP6_R(0xC) | REG_CLASSD_IBSEL_OP6_L(0xC) | REG_CLASSD_IBSEL_OP5_R(0) | REG_CLASSD_IBSEL_OP5_L(0);
    pmu_ana_write(ANA_REG_19C, val);

    val = REG_CLASSD_IBSEL_VCM_DAC_R(1) | REG_CLASSD_IBSEL_VCM_DAC_L(1) | REG_CLASSD_IBSEL_REG_R(4) | REG_CLASSD_IBSEL_REG_L(4);
    pmu_ana_write(ANA_REG_19D, val);

    val = REG_CLASSD_IBSEL_VTOI_R(4) | REG_CLASSD_IBSEL_VTOI_L(4) | REG_CLASSD_IBSEL_VREF_R(0) | REG_CLASSD_IBSEL_VREF_L(0);
    pmu_ana_write(ANA_REG_19F, val);

    val = REG_CLASSD_IBSEL_VCOMP_R(7) | REG_CLASSD_IBSEL_VCOMP_L(7) | REG_CLASSD_IBSEL_VCM_OUT_R(1) | REG_CLASSD_IBSEL_VCM_OUT_L(1);
    pmu_ana_write(ANA_REG_19E, val);

    val = REG_CLASSD_OP1_VCM_SEL_R | REG_CLASSD_OP1_VCM_SEL_L | REG_CLASSD_OP1_IBIT_IN_R(4) | REG_CLASSD_OP1_IBIT_IN_L(4);
    pmu_ana_write(ANA_REG_1A3, val);

    val = REG_CLASSD_OP4_IBIT_IN_R(1) | REG_CLASSD_OP4_IBIT_IN_L(1) | REG_CLASSD_OP2_IBIT_IN_R(1) | REG_CLASSD_OP2_IBIT_IN_L(1);
    pmu_ana_write(ANA_REG_1A4, val);

    val = REG_CLASSD_REGULATOR_BIT(6) | REG_CLASSD_OP6_IBIT_IN_R(1) | REG_CLASSD_OP6_IBIT_IN_L(1);
    pmu_ana_write(ANA_REG_1A5, val);

    val = REG_CLASSD_IBSEL_BIAS_BUFFER_R(1) | REG_CLASSD_IBSEL_BIAS_BUFFER_L(1) | REG_CLASSD_IBIT_BUFFER_P_R(1) | REG_CLASSD_IBIT_BUFFER_P_L(1)
        | REG_CLASSD_IBIT_BUFFER_N_R(1) | REG_CLASSD_IBIT_BUFFER_N_L(1);
    pmu_ana_write(ANA_REG_198, val);
}

static void analogext_aud_enable_dac_with_classd(uint32_t dac, bool switch_pa)
{
    uint16_t val;
    uint16_t val_1a8;
    uint16_t val_183;

    pmu_ana_read(ANA_REG_1A8, &val_1a8);
    pmu_ana_read(ANA_REG_183, &val_183);

    if (dac & (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)) {
        pmu_buck_classd_enable();

        osDelay(1);
        // classd dig en
        val_183 |= CLASSD_DAC_EN | DAC_EN_CLASS_SEL;
        pmu_ana_write(ANA_REG_183, val_183);

        val_1a8 |= REG_EN_CLKDAC | REG_EN_CLK_CLASSD3M;
        val_1a8 = SET_BITFIELD(val_1a8, REG_CLASSD_VTOI_IDAC_SEL_L, 4);
        val_1a8 = SET_BITFIELD(val_1a8, REG_CLASSD_VTOI_IDAC_SEL_R, 4);
        pmu_ana_write(ANA_REG_1A8, val_1a8);

        pmu_ana_read(ANA_REG_116, &val);
        val |= CFG_TX_TREE_EN;
        pmu_ana_write(ANA_REG_116, val);

        val = EN_CLK_DAC_HBF1 | EN_CLK_DAC_HBF2 | EN_CLK_DAC_HBF3 | EN_CLK_DAC_2_6_UP | EN_CLK_DAC_HBF4
            | EN_CLK_DAC_HBF5 | EN_CLK_DAC_SINC2 | EN_CLK_DAC_SDM_CLSD | EN_CLK_DAC_SIN1K | EN_CLK_DAC_OUT_DIG | EN_CLK_DAC_OUT_ANA;
        pmu_ana_write(ANA_REG_280, val);

        osDelay(1);
        if (dac & AUD_CHANNEL_MAP_CH0) {
            if (!switch_pa) {
                pmu_ana_read(ANA_REG_38E, &val);
                val |= REG_CODEC_TX_EN_LDAC_ANA_CLASSD;
                pmu_ana_write(ANA_REG_38E, val);
            }

            // classD pattern rst
            pmu_ana_read(ANA_REG_15C, &val);
            val |= REG_CLASSD_OFFSET_EN_L | REG_CLASSD_QUARTER_MODE_L;
            pmu_ana_write(ANA_REG_15C, val);
        }

        // Ensure 1ms delay before enabling dac_pa
        osDelay(1);
    } else {
        // Ensure 1ms delay after disabling dac_pa
        osDelay(1);

        if (dac & AUD_CHANNEL_MAP_CH0) {
            // classD rst
            pmu_ana_read(ANA_REG_15C, &val);
            val &= ~(REG_CLASSD_OFFSET_EN_L | REG_CLASSD_QUARTER_MODE_L);
            pmu_ana_write(ANA_REG_15C, val);

            if (!switch_pa) {
                pmu_ana_read(ANA_REG_38E, &val);
                val &= ~REG_CODEC_TX_EN_LDAC_ANA_CLASSD;
                pmu_ana_write(ANA_REG_38E, val);
            }
        }

        val = 0;
        pmu_ana_write(ANA_REG_280, val);

        pmu_ana_read(ANA_REG_116, &val);
        val &= ~CFG_TX_TREE_EN;
        pmu_ana_write(ANA_REG_116, val);

        val_1a8 &= ~(REG_EN_CLKDAC | REG_EN_CLK_CLASSD3M);
        pmu_ana_write(ANA_REG_1A8, val_1a8);
        val_183 &= ~CLASSD_DAC_EN;
        pmu_ana_write(ANA_REG_183, val_183);

        pmu_buck_classd_disable();
    }
}

static void analogext_aud_enable_dac_pa_classd(uint32_t dac)
{
    uint16_t val;

    if (dac & (AUD_CHANNEL_MAP_CH0)) {
        // set soft rstn codec dac after UH_EN
        pmu_ana_read(ANA_REG_15B, &val);
        val |= SOFT_RESETN_CODEC_DAC;
        pmu_ana_write(ANA_REG_15B, val);

        // qatr + open
        pmu_ana_read(ANA_REG_15C, &val);
        val &= ~REG_CLASSD_QUARTER_MODE_L;
        pmu_ana_write(ANA_REG_15C, val);

        pmu_ana_read(ANA_REG_15C, &val);
        val |= REG_CLASSD_VTOI_EN_L | REG_CLASSD_EN_L | REG_CLASSD_PATTERN_RSTN_L;
        pmu_ana_write(ANA_REG_15C, val);

        pmu_ana_read(ANA_REG_15C, &val);
        val |= REG_CLASSD_QUARTER_MODE_L;
        pmu_ana_write(ANA_REG_15C, val);

        pmu_ana_read(ANA_REG_15C, &val);
        val |= REG_CLASSD_RSTN_L;
        pmu_ana_write(ANA_REG_15C, val);
        hal_sys_timer_delay(MS_TO_TICKS(5));

        // qtr -> half
        pmu_ana_read(ANA_REG_03, &val);
        val |= REG_CLASSD_HALF_MODE_L | REG_CLASSD_HALF_MODE_R;
        pmu_ana_write(ANA_REG_03, val);

        pmu_ana_read(ANA_REG_194, &val);
        val |= REG_CLASSD_GAIN_N6DB_L | REG_CLASSD_GAIN_N6DB_R;
        pmu_ana_write(ANA_REG_194, val);

        pmu_ana_read(ANA_REG_15C, &val);
        val &= ~REG_CLASSD_QUARTER_MODE_L;
        pmu_ana_write(ANA_REG_15C, val);

        pmu_ana_read(ANA_REG_17, &val);
        val &= ~(REG_CLASSD_GAIN_N12DB_L | REG_CLASSD_GAIN_N12DB_L);
        pmu_ana_write(ANA_REG_17, val);
        hal_sys_timer_delay(MS_TO_TICKS(5));

        // half -> normal
        pmu_ana_read(ANA_REG_03, &val);
        val &= ~(REG_CLASSD_HALF_MODE_L | REG_CLASSD_HALF_MODE_R);
        pmu_ana_write(ANA_REG_03, val);

        pmu_ana_read(ANA_REG_194, &val);
        val &= ~(REG_CLASSD_GAIN_N6DB_L | REG_CLASSD_GAIN_N6DB_R);
        pmu_ana_write(ANA_REG_194, val);
        hal_sys_timer_delay(MS_TO_TICKS(5));

        //open 0.7v dr
        pmu_ana_read(ANA_REG_15E, &val);
        val &= ~CFG_CLASSD_DIG_BUCK_VOUT_DR;
        pmu_ana_write(ANA_REG_15E, val);

        pmu_ana_read(ANA_REG_15F, &val);
        val &= ~CFG_CLASSD_VREF_SEL_L_DR;
        pmu_ana_write(ANA_REG_15F, val);

        pmu_ana_read(ANA_REG_15F, &val);
        val |= CFG_CLASSD_L_ENABLE;
        pmu_ana_write(ANA_REG_15F, val);
    } else {
        pmu_ana_read(ANA_REG_15F, &val);
        val &= ~CFG_CLASSD_L_ENABLE;
        pmu_ana_write(ANA_REG_15F, val);

        //open 0.7v dr
        pmu_ana_read(ANA_REG_15F, &val);
        val |= CFG_CLASSD_VREF_SEL_L_DR;
        pmu_ana_write(ANA_REG_15F, val);

        pmu_ana_read(ANA_REG_15E, &val);
        val |= CFG_CLASSD_DIG_BUCK_VOUT_DR;
        pmu_ana_write(ANA_REG_15E, val);
        hal_sys_timer_delay(MS_TO_TICKS(5));

        // normal -> half
        pmu_ana_read(ANA_REG_194, &val);
        val |= (REG_CLASSD_GAIN_N6DB_L | REG_CLASSD_GAIN_N6DB_R);
        pmu_ana_write(ANA_REG_194, val);

        pmu_ana_read(ANA_REG_03, &val);
        val |= (REG_CLASSD_HALF_MODE_L | REG_CLASSD_HALF_MODE_R);
        pmu_ana_write(ANA_REG_03, val);

        hal_sys_timer_delay(MS_TO_TICKS(5));
        // half -> qtr
        pmu_ana_read(ANA_REG_17, &val);
        val |= (REG_CLASSD_GAIN_N12DB_L | REG_CLASSD_GAIN_N12DB_L);
        pmu_ana_write(ANA_REG_17, val);

        pmu_ana_read(ANA_REG_15C, &val);
        val |= REG_CLASSD_QUARTER_MODE_L;
        pmu_ana_write(ANA_REG_15C, val);

        pmu_ana_read(ANA_REG_194, &val);
        val &= ~(REG_CLASSD_GAIN_N6DB_L | REG_CLASSD_GAIN_N6DB_R);
        pmu_ana_write(ANA_REG_194, val);

        pmu_ana_read(ANA_REG_03, &val);
        val &= ~(REG_CLASSD_HALF_MODE_L | REG_CLASSD_HALF_MODE_R);
        pmu_ana_write(ANA_REG_03, val);
        hal_sys_timer_delay(MS_TO_TICKS(5));

        // qatr -> close
        pmu_ana_read(ANA_REG_15C, &val);
        val &= ~(REG_CLASSD_PATTERN_RSTN_L);
        pmu_ana_write(ANA_REG_15C, val);
        hal_sys_timer_delay(MS_TO_TICKS(1));

        pmu_ana_read(ANA_REG_15C, &val);
        val &= ~REG_CLASSD_QUARTER_MODE_L;
        pmu_ana_write(ANA_REG_15C, val);

        pmu_ana_read(ANA_REG_15C, &val);
        val &= ~(REG_CLASSD_VTOI_EN_L | REG_CLASSD_EN_L | REG_CLASSD_RSTN_L);
        pmu_ana_write(ANA_REG_15C, val);

        pmu_ana_read(ANA_REG_15B, &val);
        val &= ~SOFT_RESETN_CODEC_DAC;
        pmu_ana_write(ANA_REG_15B, val);
    }
}

static void analogext_aud_switch_dac(uint32_t dac)
{
    if (classd_pa_enabled) {
        analogext_aud_enable_dac_with_classd(dac, true);
    } else {
        analogext_aud_enable_dac_with_classab(dac, true);
    }
}

static void analogext_aud_switch_dac_pa_internal(uint32_t dac)
{
    if (classd_pa_enabled) {
        analogext_aud_enable_dac_pa_classd(dac);
    } else {
        analogext_aud_enable_dac_pa_classab(dac);
    }
}

static void POSSIBLY_UNUSED analogext_aud_classd_pa_enable(bool en)
{
    if (classd_pa_enabled != en) {
        if (pa_en_state) {
            analogext_aud_switch_dac_pa_internal(0);
        }
        if (dac_en_state) {
            analogext_aud_switch_dac(0);
        }
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
        analogext_aud_dc_calib_enable(false);
#endif

        classd_pa_enabled = en;

#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
        analogext_aud_dc_calib_enable(true);
#endif
        if (dac_en_state) {
            analogext_aud_switch_dac(dac_en_state);
        }
        if (pa_en_state) {
            analogext_aud_switch_dac_pa_internal(pa_en_state);
        }
    }
}
#endif

static void analogext_aud_enable_dac(uint32_t dac)
{
#ifdef CLASSD_PA_ENABLE
    dac_en_state = dac;
    if (classd_pa_enabled) {
        analogext_aud_enable_dac_with_classd(dac, false);
    }
    else
#endif
    {
        analogext_aud_enable_dac_with_classab(dac, false);
    }
}

static void analogext_aud_enable_dac_pa_internal(uint32_t dac)
{
#ifdef CLASSD_PA_ENABLE
    pa_en_state = dac;
    if (classd_pa_enabled) {
        analogext_aud_enable_dac_pa_classd(dac);
    }
    else
#endif
    {
        analogext_aud_enable_dac_pa_classab(dac);
    }
}

static void analogext_aud_enable_dac_pa(uint32_t dac)
{
    if (dac & (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)) {
        analogext_aud_enable_dac_pa_internal(dac);

#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
        hal_codec_dac_sdm_reset_clear();
#endif
    } else {
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
        hal_codec_dac_sdm_reset_set();
#endif

        analogext_aud_enable_dac_pa_internal(dac);
    }
}

#ifdef SAR_ADC_ENABLE
static void analogext_aud_enable_sar_adc(enum ANA_CODEC_USER_T user, bool enable)
{
    uint16_t val;
    bool set = false;
    enum ANA_CODEC_USER_T old_map = sar_adc_map;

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
            // enable clock
            val = REG_SAR_CLK_EN | REG_SAR_EN_PREAMP | REG_SAR_DELAY_BIT(1);
            pmu_ana_write(ANA_REG_8B, val);

            val = REG_SAR_CALI_LSB_SCRN
#if !defined(RC48M_ENABLE)
                | REG_CLK_SAR_MUX
#endif
                | REG_SAR_CALI_CNT(2)
                | REG_SAR_INIT_CALI_BIT(9);
            pmu_ana_write(ANA_REG_86, val);

            val = REG_SAR_PU_START_DLY_CNT(0x32) | REG_SAR_PU_VREF_IN;
            pmu_ana_write(ANA_REG_8E, val);
#if 1
#define SAR_ADC_CLK_DIV (512*3-2)
            val = REG_SAR_CLOSE_ON_DET | REG_SAR_TO_SIGN | SEL_SARCLK_DIV2;
            pmu_ana_write(ANA_REG_CF, val);

            //sample rate=24M/SAR_CLK_OUT_DIV = 16K
            val = REG_SAR_CLK_OUT_DIV(SAR_ADC_CLK_DIV);
            pmu_ana_write(ANA_REG_8D, val);
#endif
            val = REG_SAR_RESULT_SEL
                | REG_SAR_CLK_INT_DIV(0x16)
                | REG_SAR_OFFSET_CALI_CNT(2);
            pmu_ana_write(ANA_REG_8A, val);
            // sar adc on
            val |= REG_SAR_ADC_ON;
            pmu_ana_write(ANA_REG_8A, val);
        } else {
            pmu_ana_read(ANA_REG_8A, &val);
            val &= ~REG_SAR_ADC_ON;
            pmu_ana_write(ANA_REG_8A, val);

            pmu_ana_read(ANA_REG_8B, &val);
            val &= ~REG_SAR_CLK_EN;
            pmu_ana_write(ANA_REG_8B, val);
        }
        rc_codec_enable_bias_lp(enable);
    }
}
#endif

static void POSSIBLY_UNUSED analogext_codec_enable_vcm_buffer(bool en)
{
    uint16_t val;

    pmu_ana_read(ANA_REG_06, &val);
    if (en) {
        val |= REG_CODEC_EN_VCMBUFFER;
    } else {
        val &= ~REG_CODEC_EN_VCMBUFFER;
    }
    pmu_ana_write(ANA_REG_06, val);
}

static void analogext_codec_enable_bias(bool en)
{
    uint16_t val;

    pmu_ana_read(ANA_REG_05, &val);
    if (en) {
        val |= REG_CODEC_EN_BIAS;
    } else {
        val &= ~REG_CODEC_EN_BIAS;
    }
    pmu_ana_write(ANA_REG_05, val);
}


static void POSSIBLY_UNUSED analogext_codec_enable_capsensor_osc(bool en)
{
}

static void POSSIBLY_UNUSED analogext_codec_enable_pu_rc(bool en)
{
    uint16_t val;

    pmu_ana_read(ANA_REG_09, &val);
    if (en) {
        val |= (REG_PU_RC_DR | REG_PU_RC);
        val = SET_BITFIELD(val, REG_RCOSC_COUNTER_SEL, 0x2);
    } else {
        val &= ~(REG_PU_RC_DR | REG_PU_RC);
        val = SET_BITFIELD(val, REG_RCOSC_COUNTER_SEL, 0x0);
    }
    pmu_ana_write(ANA_REG_09, val);
}

static void POSSIBLY_UNUSED analogext_codec_enable_bias_lp(bool en)
{
    uint16_t val;

    pmu_ana_read(ANA_REG_05, &val);
    if (en) {
        val |= REG_CODEC_EN_BIAS_LP;
    } else {
        val &= ~REG_CODEC_EN_BIAS_LP;
    }
    pmu_ana_write(ANA_REG_05, val);
}

static void analogext_codec_vtoi_enable(void)
{
    uint16_t val_011;
    uint16_t val_150;
    uint16_t adc_user = 0;
    bool vtoi_enable_old;

    //check adc ch enable
    for (int i = 0; i < MAX_ANA1810_MIC_CH_NUM; i++) {
        if (adc_map[i]) {
            adc_user |= AUD_CHANNEL_MAP_CH0 << i;
        }
    }

    vtoi_enable_old = vtoi_enable;

    if (adc_user) {
        vtoi_enable = true;
    } else {
        vtoi_enable = false;
    }

    if (vtoi_enable != vtoi_enable_old) {
        // vtoi enable
        pmu_ana_read(ANA_REG_11, &val_011);
        if (vtoi_enable) {
            val_011 |= REG_CODEC_EN_VTOI_INT;
        } else {
            val_011 &= ~REG_CODEC_EN_VTOI_INT;
        }
        pmu_ana_write(ANA_REG_11, val_011);

        // rx regulator
        pmu_ana_read(ANA_REG_150, &val_150);
        if (vtoi_enable) {
            val_150 |= REG_PU_RX_REGULATOR;
        } else {
            val_150 &= ~REG_PU_RX_REGULATOR;
        }
        pmu_ana_write(ANA_REG_150, val_150);

        analogext_codec_ci2s_adc_en(vtoi_enable);
    }
}

static void analogext_aud_enable_adc(enum ANA_CODEC_USER_T user, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    int i;
    uint16_t reg;
    uint16_t val;
    enum ANA_CODEC_USER_T old_map;
    bool set;
#if !(defined(CLASSD_PA_ENABLE) || defined(CODEC_TX_PEAK_DETECT))
    bool global_update = false;
#endif

    ANALOG_DEBUG_TRACE(3,"[%s] user=%d ch_map=0x%x", __func__, user, ch_map);

    /* enable normal analog adc */
    for (i = 0; i < MAX_ANA1810_MIC_CH_NUM; i++) {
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
#if !(defined(CLASSD_PA_ENABLE) || defined(CODEC_TX_PEAK_DETECT))
                if (!global_update) {
                    global_update = true;
                    if (en) {
                        analogext_codec_enable_vcm_buffer(true);
                    }
                }
#endif
                pmu_ana_read(ANA_REG_01, &val);
                if (adc_map[i]) {
                    val |= (REG_CODEC_EN_ADCA << i);
                } else {
                    val &= ~(REG_CODEC_EN_ADCA << i);
                }
                pmu_ana_write(ANA_REG_01, val);

                reg = ANA_REG_20F + 0x10 * i;
                pmu_ana_read(reg, &val);
                if (adc_map[i]) {
                    val = SET_BITFIELD(val, REG_ADCA_INPUT_CM_MODE, 4);
                    val |= REG_CODEC_CLK_SW_IN_ADCA_INT;
                } else {
                    val = SET_BITFIELD(val, REG_ADCA_INPUT_CM_MODE, 0);
                    val &= ~REG_CODEC_CLK_SW_IN_ADCA_INT;
                }
                pmu_ana_write(reg, val);
            }
        }
    }

#if !(defined(CLASSD_PA_ENABLE) || defined(CODEC_TX_PEAK_DETECT))
    if (global_update && !en) {
        for (i = 0; i < MAX_ANA1810_MIC_CH_NUM; i++) {
            if (adc_map[i]) {
                break;
            }
        }
        if (i >= MAX_ANA1810_MIC_CH_NUM) {
            analogext_codec_enable_vcm_buffer(false);
        }
    }
#endif

    analogext_codec_vtoi_enable();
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

static void analogext_aud_set_adc_gain(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map)
{
    int i;
    int gain;
    uint16_t gain_val;
    uint16_t reg;
    uint16_t val;

    for (i = 0; i < MAX_ANA1810_MIC_CH_NUM; i++) {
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
            reg = ANA_REG_201 + 0x10 * i;
            pmu_ana_read(reg, &val);
            val = SET_BITFIELD(val, REG_CODEC_ADCA_GAIN_BIT, gain_val);
            pmu_ana_write(reg, val);
        }
    }
}

static void analogext_aud_set_adc_gain_direct(enum AUD_CHANNEL_MAP_T ch_map, int gain)
{
    int i;
    uint16_t gain_val;
    uint16_t reg;
    uint16_t val;

    for (i = 0; i < MAX_ANA1810_MIC_CH_NUM; i++) {
        if (ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
            gain_val = db_to_adc_gain(gain);
            reg = ANA_REG_201 + 0x10 * i;
            pmu_ana_read(reg, &val);
            val = SET_BITFIELD(val, REG_CODEC_ADCA_GAIN_BIT, gain_val);
            pmu_ana_write(reg, val);
        }
    }
}

static void analogext_aud_enable_adda_common(enum ANA_CODEC_USER_T user, bool en)
{
    uint32_t lock;
    uint16_t reg115_val, reg15_val;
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
        pmu_ana_read(ANA_REG_115, &reg115_val);
        if (adda_common_map) {
            reg115_val &= ~REG_BYPASS_CODEC_TX_REGULATOR;
            reg115_val |= REG_PU_CODEC_TX_REGULATOR;

            // Ensure that the phase difference of the dig_clk & ana_clk remains constant.
            pmu_ana_read(ANA_REG_15, &reg15_val);
            reg15_val |= REG_CODEC_DIV_MODE;
            pmu_ana_write(ANA_REG_15, reg15_val);

            pmu_ana_read(ANA_REG_15, &reg15_val);
            reg15_val |= REG_CODEC_DIV_EN;
            pmu_ana_write(ANA_REG_15, reg15_val);

            en_bias = true;
        } else {
            pmu_ana_read(ANA_REG_15, &reg15_val);
            reg15_val &= ~REG_CODEC_DIV_EN;
            pmu_ana_write(ANA_REG_15, reg15_val);

            pmu_ana_read(ANA_REG_15, &reg15_val);
            reg15_val &= ~REG_CODEC_DIV_MODE;
            pmu_ana_write(ANA_REG_15, reg15_val);

            reg115_val |= REG_BYPASS_CODEC_TX_REGULATOR;
            reg115_val &= ~REG_PU_CODEC_TX_REGULATOR;
            en_bias = false;
        }
        analogext_codec_enable_bias(en_bias);

#if defined(CLASSD_PA_ENABLE) || defined(CODEC_TX_PEAK_DETECT)
        analogext_codec_enable_vcm_buffer(!!adda_common_map);
#endif
        pmu_ana_write(ANA_REG_115, reg115_val);

        analogext_pu_osc(en);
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
            if (l >= MAX_ANA1810_MIC_CH_NUM && r >= MAX_ANA1810_MIC_CH_NUM) {
                continue;
            }
            if (l < MAX_ANA1810_MIC_CH_NUM) {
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
            if (r < MAX_ANA1810_MIC_CH_NUM) {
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

        if ((l >= MAX_ANA1810_MIC_CH_NUM || dyn_adc_gain_db[l] == gain_l) &&
                (r >= MAX_ANA1810_MIC_CH_NUM || dyn_adc_gain_db[r] == gain_r)) {
            continue;
        }
        if (l < MAX_ANA1810_MIC_CH_NUM) {
            dyn_adc_gain_db[l] = gain_l;
        }
        if (r < MAX_ANA1810_MIC_CH_NUM) {
            dyn_adc_gain_db[r] = gain_r;
        }
        ANALOG_INFO_TRACE(0, "ana: update anc adc gain: type=%d gain=%d/%d", single_type, gain_l, gain_r);

        org_l = adj_l = 0;
        if (l < MAX_ANA1810_MIC_CH_NUM) {
            if (dyn_adc_gain_db[l] != tgt_adc_db[l]) {
                org_l = adc_db[db_to_adc_gain(tgt_adc_db[l])];
                adj_l = adc_db[db_to_adc_gain(dyn_adc_gain_db[l])];
            }
        }

        org_r = adj_r = 0;
        if (r < MAX_ANA1810_MIC_CH_NUM) {
            if (dyn_adc_gain_db[r] != tgt_adc_db[r]) {
                org_r = adc_db[db_to_adc_gain(tgt_adc_db[r])];
                adj_r = adc_db[db_to_adc_gain(dyn_adc_gain_db[r])];
            }
        }

        hal_codec_apply_anc_adc_gain_offset(single_type, (org_l - adj_l), (org_r - adj_r));
        analogext_aud_set_adc_gain(AUD_INPUT_PATH_MAINMIC, ch_map);
    }
}

static void analogext_aud_apply_anc_adc_gain_offset(enum ANC_TYPE_T type, int16_t offset_l, int16_t offset_r)
{
    _update_anc_dyn_adc_gain(true, type, offset_l, offset_r);
}

static void analogext_aud_restore_anc_dyn_adc_gain(enum ANC_TYPE_T type)
{
    _update_anc_dyn_adc_gain(false, type, 0, 0);
}
#endif

#ifdef DYN_ADC_GAIN
static void analogext_aud_apply_dyn_adc_gain(enum AUD_CHANNEL_MAP_T ch_map, int16_t gain)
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
            if (i < MAX_ANA1810_MIC_CH_NUM) {
                dyn_adc_gain_db[i] = gain;
            }
        }

        ANALOG_INFO_TRACE(2,"ana: apply adc gain: ch_map=0x%X gain=%d", ch_map, gain);

        analogext_aud_set_adc_gain(AUD_INPUT_PATH_MAINMIC, ch_map);
    }
}
#endif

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

static int16_t analogext_aud_dac_dc_get_step(void)
{
    return DAC_DC_ADJUST_STEP;
}

static void analogext_aud_dc_calib_set_value(uint16_t dc_l, uint16_t dc_r)
{
    uint16_t val;
    uint16_t dac_dev = analog_codec_get_dac_dev();
    uint32_t pmu_dc_val_l = dc_l, pmu_dc_val_r = dc_r;
    if(dac_dev == (MCU_CODEC_DAC_L | PMU_CODEC_DAC_L))
    {
        pmu_dc_val_l = dc_r;
        pmu_dc_val_r = dc_l;
    }
#ifdef CLASSD_PA_ENABLE
    if (classd_pa_enabled) {
        pmu_ana_read(ANA_REG_1A1, &val);
        val = SET_BITFIELD(val, REG_CLASSD_OFFSET_L, pmu_dc_val_l);
        pmu_ana_write(ANA_REG_1A1, val);

        pmu_ana_read(ANA_REG_1A2, &val);
        val = SET_BITFIELD(val, REG_CLASSD_OFFSET_R, pmu_dc_val_r);
        pmu_ana_write(ANA_REG_1A2, val);
    } else
#endif
    {
        pmu_ana_read(ANA_REG_112, &val);
        val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL_TMP, pmu_dc_val_l);
        pmu_ana_write(ANA_REG_112, val);

        pmu_ana_read(ANA_REG_113, &val);
        val = SET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITR_TMP, pmu_dc_val_r);
        pmu_ana_write(ANA_REG_113, val);
    }
}

static void analogext_aud_dc_calib_get_cur_value(uint16_t *dc_l, uint16_t *dc_r)
{
    uint16_t val;

    if (dc_l) {
#ifdef CLASSD_PA_ENABLE
        if (classd_pa_enabled) {
            pmu_ana_read(ANA_REG_112, &val);
            *dc_l = GET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL_TMP);
        } else
#endif
        {
            pmu_ana_read(ANA_REG_112, &val);
            *dc_l = GET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITL_TMP);
        }
    }
    if (dc_r) {
#ifdef CLASSD_PA_ENABLE
        if (classd_pa_enabled) {
            pmu_ana_read(ANA_REG_113, &val);
            *dc_r = GET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITR_TMP);
        } else
#endif
        {
            pmu_ana_read(ANA_REG_113, &val);
            *dc_r = GET_BITFIELD(val, REG_CODEC_TX_EAR_OFF_BITR_TMP);
        }
    }
}

static void analogext_aud_dc_calib_get_fixed_comp_value(uint32_t dre_gain, int32_t *dc_l, int32_t *dc_r)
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

static bool analogext_aud_dc_calib_get_large_ana_dc_value(int16_t *ana_dc, int cur_dig_dc, int tgt_dig_dc,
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

static void analogext_aud_dc_calib_enable(bool en)
{
    uint16_t val;

#ifdef CLASSD_PA_ENABLE
    if (classd_pa_enabled) {
        pmu_ana_read(ANA_REG_15C, &val);
        if (en) {
            val |= REG_CLASSD_OFFSET_EN_L;
        } else {
            val &= ~REG_CLASSD_OFFSET_EN_L;
        }
        pmu_ana_write(ANA_REG_15C, val);

        pmu_ana_read(ANA_REG_15D, &val);
        if (en) {
            val |= REG_CLASSD_OFFSET_EN_R;
        } else {
            val &= ~REG_CLASSD_OFFSET_EN_R;
        }
        pmu_ana_write(ANA_REG_15D, val);
    }
    else
#endif
    {
        pmu_ana_read(ANA_REG_112, &val);
        if (en) {
            val |= REG_CODEC_TX_EAR_OFFEN_L;
        } else {
            val &= ~REG_CODEC_TX_EAR_OFFEN_L;
        }
        pmu_ana_write(ANA_REG_112, val);

        pmu_ana_read(ANA_REG_150, &val);
        if (en) {
            val |= REG_CODEC_TX_EAR_OFFEN_R;
        } else {
            val &= ~REG_CODEC_TX_EAR_OFFEN_R;
        }
        pmu_ana_write(ANA_REG_150, val);
    }
}

static void POSSIBLY_UNUSED analogext_aud_dac_dc_backup_regs(bool save)
{
    uint32_t i;
    uint16_t regaddr[] = {
#ifdef CLASSD_PA_ENABLE
        ANA_REG_221,ANA_REG_231,
        ANA_REG_226,ANA_REG_236,
        ANA_REG_228,ANA_REG_238,
        ANA_REG_22F,ANA_REG_23F
#else
        ANA_REG_201,ANA_REG_211,
        ANA_REG_206,ANA_REG_216,
        ANA_REG_208,ANA_REG_218,
        ANA_REG_20F,ANA_REG_21F
#endif
    };

    static uint16_t regval[ARRAY_SIZE(regaddr)] = {0};
    static bool regs_saved = false;

    if (save) {
        if (!regs_saved) {
            for(i = 0; i < ARRAY_SIZE(regaddr); i++) {
                pmu_ana_read(regaddr[i], &regval[i]);
            }
            regs_saved = true;
        }
    } else {
        if (regs_saved) {
            for(i = 0; i < ARRAY_SIZE(regaddr); i++) {
                pmu_ana_write(regaddr[i], regval[i]);
            }
            regs_saved = false;
        }
    }
}

static void analogext_aud_dac_dc_auto_calib_set_mode(enum ANA_DAC_DC_CALIB_MODE_T mode)
{
    uint16_t val;

#ifdef CLASSD_PA_ENABLE
    uint16_t adc_ch_mask;

    adc_ch_mask = REG_CLASSD_OFFSET_CAL_N2N_EN_L | REG_CLASSD_OFFSET_CAL_N2N_EN_R | REG_CLASSD_OFFSET_CAL_N2P_EN_L
        | REG_CLASSD_OFFSET_CAL_N2P_EN_R | REG_CLASSD_OFFSET_CAL_P2N_EN_L | REG_CLASSD_OFFSET_CAL_P2N_EN_R
        | REG_CLASSD_OFFSET_CAL_P2P_EN_L | REG_CLASSD_OFFSET_CAL_P2P_EN_R;

    // DACL ADC3, DACR ADC4
    pmu_ana_read(ANA_REG_1A0, &val);
    if (mode == ANA_DAC_DC_CALIB_MODE_ADC_SUB_DAC) {
        val &= ~adc_ch_mask;
        val |= REG_CLASSD_OFFSET_CAL_P2N_EN_L | REG_CLASSD_OFFSET_CAL_N2P_EN_L
            | REG_CLASSD_OFFSET_CAL_P2N_EN_R | REG_CLASSD_OFFSET_CAL_N2P_EN_R;
    } else if (mode == ANA_DAC_DC_CALIB_MODE_ADC_ADD_DAC) {
        val &= ~adc_ch_mask;
        val |= REG_CLASSD_OFFSET_CAL_P2P_EN_L | REG_CLASSD_OFFSET_CAL_N2N_EN_L
            | REG_CLASSD_OFFSET_CAL_P2P_EN_R | REG_CLASSD_OFFSET_CAL_N2N_EN_R;
    } else {
        val &= ~adc_ch_mask;
    }
    pmu_ana_write(ANA_REG_1A0, val);

    pmu_ana_read(ANA_REG_226, &val);
    val = SET_BITFIELD(val, REG_ADCC_OFFSET_CAL, 0x12);
    pmu_ana_write(ANA_REG_226, val);

    pmu_ana_read(ANA_REG_221, &val);
    val = SET_BITFIELD(val, REG_CODEC_ADCC_CHANNEL_SEL, 2);
    pmu_ana_write(ANA_REG_221, val);

    pmu_ana_read(ANA_REG_236, &val);
    val = SET_BITFIELD(val, REG_ADCD_OFFSET_CAL, 0x12);
    pmu_ana_write(ANA_REG_236, val);

    pmu_ana_read(ANA_REG_231, &val);
    val = SET_BITFIELD(val, REG_CODEC_ADCD_CHANNEL_SEL, 2);
    pmu_ana_write(ANA_REG_231, val);
#endif

    pmu_ana_read(ANA_REG_206, &val);
    if (mode == ANA_DAC_DC_CALIB_MODE_ADC_ONLY) {
        val = SET_BITFIELD(val, REG_ADCA_OFFSET_CAL, 0x06);
    } else if (mode == ANA_DAC_DC_CALIB_MODE_ADC_SUB_DAC) {
        val = SET_BITFIELD(val, REG_ADCA_OFFSET_CAL, 0x0C);
    } else {
        val = SET_BITFIELD(val, REG_ADCA_OFFSET_CAL, 0x12);
    }
    pmu_ana_write(ANA_REG_206, val);

    pmu_ana_read(ANA_REG_201, &val);
    val = SET_BITFIELD(val, REG_CODEC_ADCA_CH_SEL_INT, 2);
    pmu_ana_write(ANA_REG_201, val);

    pmu_ana_read(ANA_REG_216, &val);
    if (mode == ANA_DAC_DC_CALIB_MODE_ADC_ONLY) {
        val = SET_BITFIELD(val, REG_ADCB_OFFSET_CAL, 0x06);
    } else if (mode == ANA_DAC_DC_CALIB_MODE_ADC_SUB_DAC) {
        val = SET_BITFIELD(val, REG_ADCB_OFFSET_CAL, 0x0C);
    } else {
        val = SET_BITFIELD(val, REG_ADCB_OFFSET_CAL, 0x12);
    }
    pmu_ana_write(ANA_REG_216, val);

    pmu_ana_read(ANA_REG_211, &val);
    val = SET_BITFIELD(val, REG_CODEC_ADCB_CHANNEL_SEL, 2);
    pmu_ana_write(ANA_REG_211, val);

    osDelay(10);
}

#define analogext_aud_dac_dc_save_regs()    analogext_aud_dac_dc_backup_regs(true)
#define analogext_aud_dac_dc_restore_regs() analogext_aud_dac_dc_backup_regs(false)

static void analogext_aud_dac_dc_auto_calib_enable(void)
{
    uint16_t val;
    uint32_t dac;
    uint16_t reg;
    uint32_t calib_map;
#ifdef CLASSD_PA_ENABLE
    calib_map = (AUD_CHANNEL_MAP_CH2 | AUD_CHANNEL_MAP_CH3);
#else
    calib_map = (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
#endif

    analogext_aud_dac_dc_save_regs();

    dac = analogext_aud_pmu_dac_dev_convert(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    analogext_aud_enable_adda_common(ANA_CODEC_USER_DAC, true);
    analogext_codec_ci2s_dac_en(true);
    analogext_aud_enable_dac(dac);
    analogext_aud_enable_dac_pa(dac);
    analogext_aud_set_adc_gain_direct(calib_map, -3);
    analogext_aud_enable_adc(ANA_CODEC_USER_ADC, calib_map, false);
    analogext_aud_enable_adc(ANA_CODEC_USER_ADC, calib_map, true);

#ifdef CLASSD_PA_ENABLE
    pmu_ana_read(ANA_REG_05, &val);
    val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL, 0xa);
    pmu_ana_write(ANA_REG_05, val);

    for (int i = 0; i < MAX_ANA1810_MIC_CH_NUM; i++) {
        reg = ANA_REG_20F + 0x10 * i;
        pmu_ana_read(reg, &val);
        // only classd calib use cm mode 0
        val = SET_BITFIELD(val, REG_ADCA_INPUT_CM_MODE, 0);
        val |= REG_CODEC_CLK_SW_IN_ADCA_INT;
        pmu_ana_write(reg, val);
    }
#endif

    for (int i = 0; i < MAX_ANA1810_MIC_CH_NUM; i++) {
        reg = ANA_REG_201 + 0x10 * i;
        // Force ADC precharge = 1
        pmu_ana_read(reg, &val);
        val |= REG_CODEC_ADCA_PRE_CHARGE;
        pmu_ana_write(reg, val);
        // precharge DR = 1
        pmu_ana_read(reg, &val);
        val |= CFG_PRE_CHARGE_ADCA_DR;
        pmu_ana_write(reg, val);
    }

    osDelay(200);

    for (int i = 0; i < MAX_ANA1810_MIC_CH_NUM; i++) {
        reg = ANA_REG_201 + 0x10 * i;
        // precharge DR = 0
        pmu_ana_read(reg, &val);
        val &= ~CFG_PRE_CHARGE_ADCA_DR;
        pmu_ana_write(reg, val);
        // Force ADC precharge = 0
        pmu_ana_read(reg, &val);
        val &= ~REG_CODEC_ADCA_PRE_CHARGE;
        pmu_ana_write(reg, val);
    }
}

static void analogext_aud_dac_dc_auto_calib_disable(void)
{
    uint32_t calib_map;
#ifdef CLASSD_PA_ENABLE
    calib_map = (AUD_CHANNEL_MAP_CH2 | AUD_CHANNEL_MAP_CH3);
#else
    calib_map = (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
#endif
    analogext_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_NORMAL);

    analogext_aud_enable_adc(ANA_CODEC_USER_ADC, calib_map, false);
    analogext_aud_enable_dac_pa(0);
    analogext_aud_enable_dac(0);
    analogext_codec_ci2s_dac_en(false);
    analogext_aud_enable_adda_common(ANA_CODEC_USER_DAC, false);

    analogext_aud_dac_dc_restore_regs();
}

static uint32_t analogext_aud_get_max_dre_gain(void)
{
    // From REG_CODEC_TX_EAR_DRE_GAIN_L
    return 0x10;
}

/* hal codec 1809 dre config*/
static void analogext_aud_dac_dc_offset_enable(int32_t dc_l, int32_t dc_r)
{
    uint16_t val;
    if (!analog_aud_get_ext_pmu_codec()) {
        return ;
    }
    pmu_ana_read(ANA_REG_30C, &val);
    val &= ~(CODEC_DAC_DC_UPDATE_CH0 | CODEC_DAC_DC_UPDATE_CH1);
    pmu_ana_write(ANA_REG_30C, val);

    pmu_ana_read(ANA_REG_30A, &val);
    val = SET_BITFIELD(val, CODEC_DAC_DC_CH0_15_0, dc_l & 0xffff);
    pmu_ana_write(ANA_REG_30A, val);

    pmu_ana_read(ANA_REG_30B, &val);
    val = SET_BITFIELD(val, CODEC_DAC_DC_CH1_15_0, dc_r & 0xffff);
    pmu_ana_write(ANA_REG_30B, val);

    pmu_ana_read(ANA_REG_30C, &val);
    val = SET_BITFIELD(val, CODEC_DAC_DC_CH0_18_16, (dc_l >> 16) & 0xffff);
    val = SET_BITFIELD(val, CODEC_DAC_DC_CH1_18_16, (dc_r >> 16) & 0xffff);
    val |= CODEC_DAC_DC_UPDATE_CH0 | CODEC_DAC_DC_UPDATE_CH1;
    pmu_ana_write(ANA_REG_30C, val);
    TRACE(0, "DC_L = %d, 15_0:0x%x, 18_16:0x%x", dc_l, dc_l & 0xffff, (dc_l >> 16) & 0x7000);
    TRACE(0, "DC_R = %d, 15_0:0x%x, 18_16:0x%x", dc_r, dc_r & 0xffff, (dc_r >> 16) & 0x7000);
}

static void analogext_aud_set_dac_ana_gain(uint8_t ini_gain, uint8_t gain_offset)
{
    uint16_t val;
    uint8_t max_gain = analogext_aud_get_max_dre_gain();
    if (!analog_aud_get_ext_pmu_codec()) {
        return ;
    }
    pmu_ana_read(ANA_REG_30D, &val);
    val = SET_BITFIELD(val, CODEC_DRE_INI_ANA_GAIN_CH0, ini_gain);
    pmu_ana_write(ANA_REG_30D, val);
    pmu_ana_read(ANA_REG_30E, &val);
    val = SET_BITFIELD(val, CODEC_DRE_GAIN_OFFSET_CH0, gain_offset);
    pmu_ana_write(ANA_REG_30E, val);
    pmu_ana_read(ANA_REG_30F, &val);
    val = SET_BITFIELD(val, CODEC_DRE_GAIN_TOP_CH0, max_gain);
    pmu_ana_write(ANA_REG_30F, val);

    pmu_ana_read(ANA_REG_314, &val);
    val = SET_BITFIELD(val, CODEC_DRE_INI_ANA_GAIN_CH1, ini_gain);
    pmu_ana_write(ANA_REG_314, val);
    pmu_ana_read(ANA_REG_315, &val);
    val = SET_BITFIELD(val, CODEC_DRE_GAIN_OFFSET_CH1, gain_offset);
    pmu_ana_write(ANA_REG_315, val);
    pmu_ana_read(ANA_REG_316, &val);
    val = SET_BITFIELD(val, CODEC_DRE_GAIN_TOP_CH1, max_gain);
    pmu_ana_write(ANA_REG_316, val);

    pmu_ana_read(ANA_REG_35E, &val);
    val = SET_BITFIELD(val, CODEC_DAC_ANA_GAIN_UPDATE_DELAY_CH0, 0);
    val = SET_BITFIELD(val, CODEC_DAC_ANA_GAIN_UPDATE_DELAY_CH1, 0);
    pmu_ana_write(ANA_REG_35E, val);
    TRACE(0, "[%s] max_gain=0x%x, ini_gain=0x%x, gain_offset=0x%x", __func__, max_gain, ini_gain, gain_offset);
}

static void analogext_aud_dac_dre_init(void)
{
    uint8_t max_gain, ini_gain, dre_offset;
    uint16_t val;
    ini_gain = 0;
    max_gain = analogext_aud_get_max_dre_gain();
    if (!analog_aud_get_ext_pmu_codec()) {
        return ;
    }
#ifdef CLASSD_PA_ENABLE
    // classd dre offset = 0. max_gain = 0xc
    dre_offset = 0;
    max_gain = 0xc;
#else
    if (max_gain >= 0xF) {
        dre_offset = max_gain - 0xF;
    } else {
        dre_offset = 32 - (0xF - max_gain);
    }
#endif

    pmu_ana_read(ANA_REG_30D, &val);
    val = SET_BITFIELD(val, CODEC_DRE_INI_ANA_GAIN_CH0, ini_gain);
    pmu_ana_write(ANA_REG_30D, val);
    pmu_ana_read(ANA_REG_30E, &val);
    val = SET_BITFIELD(val, CODEC_DRE_GAIN_OFFSET_CH0, dre_offset);
    pmu_ana_write(ANA_REG_30E, val);
    pmu_ana_read(ANA_REG_30F, &val);
    val = SET_BITFIELD(val, CODEC_DRE_GAIN_TOP_CH0, max_gain);
    pmu_ana_write(ANA_REG_30F, val);

    pmu_ana_read(ANA_REG_314, &val);
    val = SET_BITFIELD(val, CODEC_DRE_INI_ANA_GAIN_CH1, ini_gain);
    pmu_ana_write(ANA_REG_314, val);
    pmu_ana_read(ANA_REG_315, &val);
    val = SET_BITFIELD(val, CODEC_DRE_GAIN_OFFSET_CH1, dre_offset);
    pmu_ana_write(ANA_REG_315, val);
    pmu_ana_read(ANA_REG_316, &val);
    val = SET_BITFIELD(val, CODEC_DRE_GAIN_TOP_CH1, max_gain);
    pmu_ana_write(ANA_REG_316, val);

    pmu_ana_read(ANA_REG_35E, &val);
    val = SET_BITFIELD(val, CODEC_DAC_ANA_GAIN_UPDATE_DELAY_CH0, 0);
    val = SET_BITFIELD(val, CODEC_DAC_ANA_GAIN_UPDATE_DELAY_CH1, 0);
    pmu_ana_write(ANA_REG_35E, val);
}

static void analogext_aud_get_dre_cfg(uint32_t *ini_gain, uint32_t *gain_offs)
{
    uint16_t val;
    if (!analog_aud_get_ext_pmu_codec()) {
        return ;
    }
    pmu_ana_read(ANA_REG_314, &val);
    *ini_gain = GET_BITFIELD(val, CODEC_DRE_INI_ANA_GAIN_CH0);

    pmu_ana_read(ANA_REG_30E, &val);
    *gain_offs = GET_BITFIELD(val, CODEC_DRE_GAIN_OFFSET_CH0);
}

#ifdef DAC_DRE_ENABLE
#ifdef CLASSD_PA_ENABLE
#define DRE_MAX_INI_ANA_GAIN_FIRST
#endif
bool static analogext_aud_dac_dre_setup_calib_param(struct CODEC_DAC_DRE_CFG_T *cfg,
                                                int32_t dac_dc_l, int32_t dac_dc_r)
{
    struct HAL_CODEC_DAC_DRE_CALIB_CFG_T *cal;
    uint32_t num = 0, i;
    uint16_t val;
    uint32_t dac_dev = analog_codec_get_dac_dev();

    cal = hal_codec_dac_dre_get_calib_cfg(&num);

    cfg->step_mode    = cal->step_mode;
    cfg->ini_ana_gain = cal->ini_ana_gain;
    cfg->gain_offset  = cal->gain_offset;
    cfg->top_gain     = cal->top_gain;

    for (i = 0; i < num; i++, cal++) {
        if (dac_dev == (MCU_CODEC_DAC_L | PMU_CODEC_DAC_L)) {
            if (cal->valid & 0x2) {
                int32_t dc_r = (int32_t)(cal->dc_r - dac_dc_r);
                uint8_t dc_step = cal->ini_ana_gain;
                int32_t gain_r = (int32_t)(cal->gain_r * (float)2048);
                uint32_t dc_ch_shift[]={0,2,4,6,8,10,12,14,0,2,4,6,8,10,12,14};

                val = CODEC_DAC_DRE_DC0_CH0_15_0(dc_r & 0xffff);
                pmu_ana_write(ANA_REG_33B + dc_step, val);
                pmu_ana_read(ANA_REG_369 + dc_step / 8, &val);
                val |= CODEC_DAC_DRE_DC0_CH0_17_16((dc_r >> 16) & 0xffff) << dc_ch_shift[dc_step] ;
                pmu_ana_write(ANA_REG_369 + dc_step / 8, val);

                val = SET_BITFIELD(val, CODEC_DAC_DRE_GAIN_STEP0_CH0, gain_r);
                pmu_ana_write(ANA_REG_31B + dc_step, val);
            }
        } else {
            if (cal->valid & 0x1) {
                int32_t dc_l = (int32_t)(cal->dc_l - dac_dc_l);
                uint8_t dc_step = cal->ini_ana_gain;
                int32_t gain_l = (int32_t)(cal->gain_l * (float)2048);
                uint32_t dc_ch_shift[]={0,2,4,6,8,10,12,14,0,2,4,6,8,10,12,14};

                val = CODEC_DAC_DRE_DC0_CH0_15_0(dc_l & 0xffff);
                pmu_ana_write(ANA_REG_33B + dc_step, val);
                pmu_ana_read(ANA_REG_369 + dc_step / 8, &val);
                val |= CODEC_DAC_DRE_DC0_CH0_17_16((dc_l >> 16) & 0xffff) << dc_ch_shift[dc_step] ;
                pmu_ana_write(ANA_REG_369 + dc_step / 8, val);

                val = SET_BITFIELD(val, CODEC_DAC_DRE_GAIN_STEP0_CH0, gain_l);
                pmu_ana_write(ANA_REG_31B + dc_step, val);
            }
            if (cal->valid & 0x2) {
                int32_t dc_r = (int32_t)((cal->dc_r) - dac_dc_r);
                uint8_t dc_step = cal->ini_ana_gain;
                int32_t gain_r = (int32_t)(cal->gain_r * (float)2048);
                uint32_t dc_ch_shift[]={0,2,4,6,8,10,12,14,0,2,4,6,8,10,12,14};

                val = CODEC_DAC_DRE_DC0_CH1_15_0(dc_r & 0xffff);
                pmu_ana_write(ANA_REG_34B + dc_step, val);
                pmu_ana_read(ANA_REG_36B + dc_step / 8, &val);
                val |= CODEC_DAC_DRE_DC0_CH1_17_16((dc_r >> 16) & 0xffff) << dc_ch_shift[dc_step];
                pmu_ana_write(ANA_REG_36B + dc_step / 8, val);

                val = SET_BITFIELD(val, CODEC_DAC_DRE_GAIN_STEP0_CH1, gain_r);
                pmu_ana_write(ANA_REG_32B + dc_step, val);
            }
        }
    }
    return true;
}

static void analogext_aud_dac_dre_enable(int32_t dac_dc_l, int32_t dac_dc_r, enum AUD_CHANNEL_MAP_T codec_dac_ch_map)
{
    uint16_t val = 0;
    struct CODEC_DAC_DRE_CFG_T *cfg = &dac_dre_cfg;
    uint8_t ini_ana_gain = cfg->ini_ana_gain;
    if (!analog_aud_get_ext_pmu_codec()) {
        return ;
    }
    analogext_aud_dac_dre_setup_calib_param(cfg, dac_dc_l, dac_dc_r);
#ifdef DRE_MAX_INI_ANA_GAIN_FIRST
    hal_codec_dac_dre_get_max_ini_ana_gain(&ini_ana_gain);
#endif
    // enable DAC CH0 DRE
    if (codec_dac_ch_map & AUD_CHANNEL_MAP_CH0) {
        pmu_ana_read(ANA_REG_30D, &val);
        val |= CODEC_DRE_DELAY_MODE_CH0;
        val = SET_BITFIELD(val, CODEC_DRE_STEP_MODE_CH0, cfg->step_mode);
        val = SET_BITFIELD(val, CODEC_DRE_INI_ANA_GAIN_CH0, ini_ana_gain);
        val = SET_BITFIELD(val, CODEC_DRE_THD_DB_OFFSET_CH0, cfg->thd_db_offset);
        if (cfg->thd_db_offset_sign) {
            val |= CODEC_DRE_THD_DB_OFFSET_SIGN_CH0;
        }
        pmu_ana_write(ANA_REG_30D, val);

        pmu_ana_read(ANA_REG_30E, &val);
        val = SET_BITFIELD(val, CODEC_DRE_WINDOW_CH0_20_16, (cfg->dre_win >> 16) & 0xffff);
        val = SET_BITFIELD(val, CODEC_DRE_GAIN_OFFSET_CH0, cfg->gain_offset);
        pmu_ana_write(ANA_REG_30E, val);

        pmu_ana_read(ANA_REG_30F, &val);
        val = SET_BITFIELD(val, CODEC_DRE_DB_HIGH_CH0, cfg->db_high);
        val = SET_BITFIELD(val, CODEC_DRE_DB_LOW_CH0, cfg->db_low);
        val = SET_BITFIELD(val, CODEC_DRE_GAIN_TOP_CH0, cfg->top_gain);
        pmu_ana_write(ANA_REG_30F, val);

        pmu_ana_read(ANA_REG_310, &val);
        val = SET_BITFIELD(val, CODEC_DRE_DELAY_HL_CH0, cfg->dre_delay_hl);
        val = SET_BITFIELD(val, CODEC_DRE_DELAY_LH_CH0, cfg->dre_delay_lh);
        pmu_ana_write(ANA_REG_310, val);

        pmu_ana_read(ANA_REG_311, &val);
        val = SET_BITFIELD(val, CODEC_DRE_DELAY_DC_LH_CH0, cfg->delay_dc_lh);
        val = SET_BITFIELD(val, CODEC_DRE_DELAY_DC_HL_CH0, cfg->delay_dc_hl);
        pmu_ana_write(ANA_REG_311, val);

        pmu_ana_read(ANA_REG_312, &val);
        val = SET_BITFIELD(val, CODEC_DRE_AMP_HIGH_CH0, cfg->amp_high);
        pmu_ana_write(ANA_REG_312, val);

        pmu_ana_read(ANA_REG_313, &val);
        val = SET_BITFIELD(val, CODEC_DRE_WINDOW_CH0_15_0, cfg->dre_win & 0xffff);
        pmu_ana_write(ANA_REG_313, val);

        pmu_ana_read(ANA_REG_30D, &val);
        val |= CODEC_DRE_ENABLE_CH0;
        pmu_ana_write(ANA_REG_30D, val);
    }
    // enable DAC CH1 DRE
    if (codec_dac_ch_map & AUD_CHANNEL_MAP_CH1) {
        pmu_ana_read(ANA_REG_314, &val);
        val |= CODEC_DRE_DELAY_MODE_CH1;
        val = SET_BITFIELD(val, CODEC_DRE_STEP_MODE_CH1, cfg->step_mode);
        val = SET_BITFIELD(val, CODEC_DRE_INI_ANA_GAIN_CH1, ini_ana_gain);
        val = SET_BITFIELD(val, CODEC_DRE_THD_DB_OFFSET_CH1, cfg->thd_db_offset);
        if (cfg->thd_db_offset_sign) {
            val |= CODEC_DRE_THD_DB_OFFSET_SIGN_CH1;
        }
        pmu_ana_write(ANA_REG_314, val);

        pmu_ana_read(ANA_REG_315, &val);
        val = SET_BITFIELD(val, CODEC_DRE_WINDOW_CH1_20_16, (cfg->dre_win >> 16) & 0xffff);
        val = SET_BITFIELD(val, CODEC_DRE_GAIN_OFFSET_CH1, cfg->gain_offset);
        pmu_ana_write(ANA_REG_315, val);

        pmu_ana_read(ANA_REG_316, &val);
        val = SET_BITFIELD(val, CODEC_DRE_DB_HIGH_CH1, cfg->db_high);
        val = SET_BITFIELD(val, CODEC_DRE_DB_LOW_CH1, cfg->db_low);
        val = SET_BITFIELD(val, CODEC_DRE_GAIN_TOP_CH1, cfg->top_gain);
        pmu_ana_write(ANA_REG_316, val);

        pmu_ana_read(ANA_REG_317, &val);
        val = SET_BITFIELD(val, CODEC_DRE_DELAY_HL_CH1, cfg->dre_delay_hl);
        val = SET_BITFIELD(val, CODEC_DRE_DELAY_LH_CH1, cfg->dre_delay_lh);
        pmu_ana_write(ANA_REG_317, val);

        pmu_ana_read(ANA_REG_318, &val);
        val = SET_BITFIELD(val, CODEC_DRE_DELAY_DC_LH_CH1, cfg->delay_dc_lh);
        val = SET_BITFIELD(val, CODEC_DRE_DELAY_DC_HL_CH1, cfg->delay_dc_hl);
        pmu_ana_write(ANA_REG_318, val);

        pmu_ana_read(ANA_REG_319, &val);
        val = SET_BITFIELD(val, CODEC_DRE_AMP_HIGH_CH1, cfg->amp_high);
        pmu_ana_write(ANA_REG_319, val);

        pmu_ana_read(ANA_REG_31A, &val);
        val = SET_BITFIELD(val, CODEC_DRE_WINDOW_CH1_15_0, cfg->dre_win & 0xffff);
        pmu_ana_write(ANA_REG_31A, val);

        pmu_ana_read(ANA_REG_314, &val);
        val |= CODEC_DRE_ENABLE_CH1;
        pmu_ana_write(ANA_REG_314, val);
    }
}

static void analogext_aud_dac_dre_disable(void)
{
    uint16_t val = 0;
    if (!analog_aud_get_ext_pmu_codec()) {
        return ;
    }
    // disable DAC CH0 DRE
    pmu_ana_read(ANA_REG_30D, &val);
    val &= ~CODEC_DRE_ENABLE_CH0;
    pmu_ana_write(ANA_REG_30D, val);
    // disable DAC CH1 DRE
    pmu_ana_read(ANA_REG_314, &val);
    val &= ~CODEC_DRE_ENABLE_CH1;
    pmu_ana_write(ANA_REG_314, val);
}
#endif

static void analogext_aud_vcodec_enable(enum ANA_CODEC_USER_T user, bool en)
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

static void analogext_aud_enable_vmic(enum ANA_CODEC_USER_T user, uint32_t dev, bool en)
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

static void analogext_codec_vtoi_config(void)
{
    uint16_t val;
    pmu_ana_read(ANA_REG_11, &val);
    val = REG_CODEC_VTOI_VCS_SEL(0xc) | REG_CODEC_VTOI_IDAC_SEL(0xc) | REG_CODEC_VTOI_I_DAC2(4);
    pmu_ana_write(ANA_REG_11, val);
}

static void analogext_aud_adc_clk_sw_config(void)
{
    uint16_t i;
    uint16_t val;
    uint32_t offs;
    for (i = 0; i < MAX_ANA1810_MIC_CH_NUM; i++) {
        offs = 0x2 * i;   //adcA ~ adcC
        val = CFG_CLK_SW_ADCA_TIME(0x3C);
        pmu_ana_write(ANA_REG_372 + offs, val);
    }
    val = CFG_CLK_SW_PRD(0x40) | CFG_CLK_SW_EN;
    pmu_ana_write(ANA_REG_370, val);
}

static void analogext_aud_adc_chan_init(void)
{
    uint16_t i;
    uint16_t val;
    uint32_t offs;

    for (i = 0; i < MAX_ANA1810_MIC_CH_NUM; i++) {
        offs = 0x10 * i;   //adcA ~ adcC

        val = REG_CODEC_ADCA_CH_SEL_INT(1);
        pmu_ana_write(ANA_REG_201 + offs, val);

        val = REG_CODEC_ADCA_CAP_BIT1(0xf) | REG_CODEC_ADCA_CAP_BIT2(0xf);
        pmu_ana_write(ANA_REG_202 + offs, val);

        val = REG_CODEC_ADCA_CAP_BIT3(0xf) | REG_CODEC_ADCA_OP1_IBIT(0x2)
            | REG_CODEC_ADCA_OP4_IBIT(0x0);
        pmu_ana_write(ANA_REG_203 + offs, val);

        if (vcodec_mv > 1350) {
            val = REG_CODEC_ADCA_IBSEL_OFFSET(8) | REG_CODEC_ADCA_IBSEL_OP1(8)
                | REG_CODEC_ADCA_IBSEL_OP2(4) | REG_CODEC_ADCA_IBSEL_OP3(8);
        } else {
            val = REG_CODEC_ADCA_IBSEL_OFFSET(8) | REG_CODEC_ADCA_IBSEL_OP1(8)
                | REG_CODEC_ADCA_IBSEL_OP2(5) | REG_CODEC_ADCA_IBSEL_OP3(8);
        }
        pmu_ana_write(ANA_REG_204 + offs, val);

        if (vcodec_mv > 1350) {
            val = REG_CODEC_ADCA_IBSEL_OP4(8) | REG_CODEC_ADCA_IBSEL_REG(4)
                | REG_CODEC_ADCA_IBSEL_VCOMP(4) | REG_CODEC_ADCA_IBSEL_VREF(0xa);
        } else {
            val = REG_CODEC_ADCA_IBSEL_OP4(9) | REG_CODEC_ADCA_IBSEL_REG(8)
                | REG_CODEC_ADCA_IBSEL_VCOMP(0xa) | REG_CODEC_ADCA_IBSEL_VREF(0xb);
        }
        pmu_ana_write(ANA_REG_205 + offs, val);

        val = REG_CODEC_ADCA_IBSEL_DAC2(0xa);
        pmu_ana_write(ANA_REG_206 + offs, val);

        pmu_ana_read(ANA_REG_207 + offs, &val);
        val |= REG_ADCA_DVDD_SEL;
        pmu_ana_write(ANA_REG_207 + offs, val);

        val = REG_CODEC_ADCA_VREF_SEL(2) | ADCA_TIMER_RSTN_DLY(0x10);
        pmu_ana_write(ANA_REG_208 + offs, val);

        val = ADCA_PRE_CHARGE_TIMER_DLY(0x14);
        pmu_ana_write(ANA_REG_209 + offs, val);

        val = REG_CODEC_ADCA_IBSEL_RES_VOLT(4) | REG_CODEC_ADCA_IBSEL_BIAS_BUFFER(4) | REG_CODEC_ADCA_BUFFERP_IBIT(0) | REG_CODEC_ADCA_BUFFERN_IBIT(0);
        pmu_ana_write(ANA_REG_20D + offs, val);

        val = REG_CODEC_ADCA_VCM_DAC_IBIT(0) | REG_CODEC_ADCA_IBSEL_VCM_DAC(4) | REG_CODEC_ADCA_JUMP_EN | REG_CODEC_ADCA_JUMP_BIT(4);
        pmu_ana_write(ANA_REG_20E + offs, val);

        if (vcodec_mv > 1350) {
            val = REG_CODEC_ADCA_REG_VSEL(8);
        } else {
            val = REG_CODEC_ADCA_REG_VSEL(8) | REG_CODEC_CLK_SW_IN_ADCA_DR;
        }
        pmu_ana_write(ANA_REG_20F + offs, val);
    }

    analogext_codec_vtoi_config();
    analogext_aud_adc_clk_sw_config();
}

#ifdef CODEC_LOW_POWER_DAC
static void analogext_codec_low_power_dac(void)
{
    uint16_t val;
    pmu_ana_read(ANA_REG_110, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_COMP_L, 0x19);
    val = SET_BITFIELD(val, REG_CODEC_TX_EAR_COMP_R, 0x19);
    pmu_ana_write(ANA_REG_110, val);

    pmu_ana_read(ANA_REG_11B, &val);
    val = SET_BITFIELD(val, REG_CODEC_TX_IB_SEL_ST2_L, 0);
    pmu_ana_write(ANA_REG_11B, val);
}
#endif

static void analogext_open(void)
{
    uint16_t val;

#ifdef DYN_ADC_GAIN
    memcpy(dyn_adc_gain_db, tgt_adc_db, sizeof(dyn_adc_gain_db));
#endif

    pmu_ana_read(ANA_REG_05, &val);
    val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL, 0x8);
    val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL_TX, 0x8);
    val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL_VOICE, 0x8);
    pmu_ana_write(ANA_REG_05, val);

    analogext_aud_adc_chan_init();

    val = REG_CODEC_BUF_LOWVCM(0x4);
    pmu_ana_write(ANA_REG_07, val);

    val = REG_CODEC_TX_REGULATOR_BIT(6);
#ifdef CODEC_TX_PEAK_DETECT
    val |= REG_CODEC_TX_PEAK_NL_EN | REG_CODEC_TX_PEAK_PL_EN;
#endif
    pmu_ana_write(ANA_REG_10D, val);


    val = REG_CODEC_IO_DRV_SEL(0Xf);//SET SPI DRV(ONLY FOR CI2S)
    pmu_ana_write(ANA_REG_11E, val);

    val = REG_CODEC_TX_EAR_DRE_GAIN_L_TMP(0x10) | REG_CODEC_TX_EAR_DRE_GAIN_R_TMP(0x10);
#ifdef DAC_DRE_GAIN_DC_UPDATE
    val |= REG_CODEC_TX_EAR_DRE_GAIN_L_UPDATE | REG_CODEC_TX_EAR_DRE_GAIN_R_UPDATE;
#endif
    pmu_ana_write(ANA_REG_10E, val);

    if (vcodec_mv > 1350) {
        val = REG_CODEC_TX_DAC_VREF_L(5) | REG_CODEC_TX_DAC_VREF_R(5);
    } else {
        val = REG_CODEC_TX_DAC_VREF_L(6) | REG_CODEC_TX_DAC_VREF_R(6);
    }

    pmu_ana_write(ANA_REG_10F, val);

    val = REG_CODEC_TX_EAR_COMP_L(0x13) | REG_CODEC_TX_EAR_COMP_R(0x13);
    pmu_ana_write(ANA_REG_110, val);

    val = REG_CODEC_TX_EAR_IBSEL_L(1) | REG_CODEC_TX_EAR_IBSEL_R(1) | REG_CODEC_TX_EAR_LOWGAINL(0) | REG_CODEC_TX_EAR_LOWGAINR(0);
    pmu_ana_write(ANA_REG_111, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_L(1) | REG_CODEC_TX_EAR_SOFTSTART(0x8) | REG_CODEC_TX_EAR_DR_ST_L(2) | REG_CODEC_TX_EAR_DR_ST_R(2);
    pmu_ana_write(ANA_REG_114, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_R(1) | REG_CODEC_TX_IB_SEL_ST2_R(1);
    pmu_ana_write(ANA_REG_14F, val);

    val = REG_CODEC_TX_EAR_GAIN_L | REG_CODEC_TX_EAR_GAIN_R | REG_CODEC_DAC_CLK_EDGE_SEL;
    pmu_ana_write(ANA_REG_115, val);

    if (vcodec_mv > 1350) {
        val = REG_CODEC_TX_EAR_VCM_R(2) | REG_CODEC_TX_EAR_VCM_L(2);
    } else {
        val = REG_CODEC_TX_EAR_VCM_R(1) | REG_CODEC_TX_EAR_VCM_L(1);
    }
    // DAC dre gain select dig ctrl mode
    val |= (DRE_GAIN_SEL_L | DRE_GAIN_SEL_R);
    pmu_ana_write(ANA_REG_116, val);

    val = REG_CODEC_TX_IB_SEL_ST2_L(1) | REG_CODEC_TX_CASP_L(3) | REG_CODEC_TX_CASP_R(3)
        | REG_CODEC_TX_CASN_L(3) | REG_CODEC_TX_CASN_R(3);
    pmu_ana_write(ANA_REG_11B, val);

    val = REG_CODEC_TX_VREFBUF_L_LP(0) | REG_CODEC_TX_VREFBUF_R_LP(0) | REG_VSEL_CLKMUX(2);
    pmu_ana_write(ANA_REG_120, val);

    val = REG_RX_REGULAOTR_BIT(8);
    pmu_ana_write(ANA_REG_150, val);

#ifdef CODEC_TX_ZERO_CROSSING_EN_GAIN
    val = REG_PU_ZERO_DET_L | REG_PU_ZERO_DET_R | REG_ZERO_DETECT_CHANGE;
    pmu_ana_write(ANA_REG_7A, val);
#endif

#ifdef CODEC_LOW_POWER_DAC
    analogext_codec_low_power_dac();
#endif

    analogext_codec_ci2s_slv_inf();
#ifdef CLASSD_PA_ENABLE
    analogext_aud_volt_ctrl_config();
    analogext_aud_classd_config();
#endif
}

static void analogext_sleep(void)
{
}

static void analogext_wakeup(void)
{
}

static void analogext_aud_codec_anc_enable(enum ANA_CODEC_USER_T user, enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    ANALOG_DEBUG_TRACE(0, "%s: type=%d en=%d ch_map=0x%x", __func__, type, en, ch_map);

    if (en) {
        analogext_aud_enable_vmic(user, ANC_VMIC_CFG, true);
        if (ch_map & AUD_CHANNEL_MAP_ANA_ALL) {
            analogext_aud_enable_adda_common(user, true);
            analogext_aud_set_adc_gain(AUD_INPUT_PATH_MAINMIC, ch_map);
            analogext_aud_enable_adc(user, ch_map, true);
        }
    } else {
        if (ch_map & AUD_CHANNEL_MAP_ANA_ALL) {
#ifdef ANC_APP
            analogext_aud_restore_anc_dyn_adc_gain(type);
#endif
            analogext_aud_enable_adc(user, ch_map, false);
            analogext_aud_enable_adda_common(user, false);
        }
        analogext_aud_enable_vmic(user, ANC_VMIC_CFG, false);
    }
}

static void analogext_aud_codec_anc_boost(bool en)
{

}

static void analogext_aud_mickey_enable(bool en)
{
    if (en) {
        analogext_aud_vcodec_enable(ANA_CODEC_USER_MICKEY, true);
        analogext_aud_enable_vmic(ANA_CODEC_USER_MICKEY, CFG_HW_AUD_MICKEY_DEV, true);
    } else {
        analogext_aud_enable_vmic(ANA_CODEC_USER_MICKEY, CFG_HW_AUD_MICKEY_DEV, false);
        analogext_aud_vcodec_enable(ANA_CODEC_USER_MICKEY, false);
    }
}

static void analogext_aud_codec_adc_enable(enum ANA_CODEC_USER_T user, enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    dev = hal_codec_get_input_path_cfg(input_path);

    if (en) {
        // Enable vmic first to overlap vmic stable time with codec vcm stable time
        analogext_aud_enable_vmic(user, dev, true);
        analogext_aud_enable_adda_common(user, true);
        analogext_aud_set_adc_gain(input_path, ch_map);
        analogext_aud_enable_adc(user, ch_map, true);
    } else {
        analogext_aud_enable_adc(user, ch_map, false);
        analogext_aud_enable_adda_common(user, false);
        analogext_aud_enable_vmic(user, dev, false);
    }
}

static void analogext_aud_codec_config_speaker(void)
{
    bool en;
    uint32_t dac;

    if (ana_spk_req && !ana_spk_muted) {
        en = true;
    } else {
        en = false;
    }

    if (ana_spk_enabled != en) {
        ana_spk_enabled = en;
        if (en) {
            dac = analogext_aud_pmu_dac_dev_convert(CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV);
            analogext_aud_enable_dac_pa(dac);
        } else {
            analogext_aud_enable_dac_pa(0);
        }
    }
}

static void analogext_aud_codec_speaker_enable(bool en)
{
    ana_spk_req = en;
    analogext_aud_codec_config_speaker();
}

static void analogext_aud_codec_dac_enable(bool en)
{
    uint32_t dac;
    dac = analogext_aud_pmu_dac_dev_convert(CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV);
    if (en && dac) {
        analogext_aud_enable_adda_common(ANA_CODEC_USER_DAC, true);
        analogext_codec_ci2s_dac_en(true);
        pmu_codec_hppa_enable(1);
        analogext_aud_enable_dac(dac);
#if !defined(AUDIO_OUTPUT_DC_CALIB_ANA) && !defined(AUDIO_OUTPUT_DC_CALIB)
        osDelay(1);
        analogext_aud_codec_speaker_enable(true);
#endif
    } else {
#if !defined(AUDIO_OUTPUT_DC_CALIB_ANA) && !defined(AUDIO_OUTPUT_DC_CALIB)
        analogext_aud_codec_speaker_enable(false);
        osDelay(1);
#endif
        analogext_aud_enable_dac(0);
        pmu_codec_hppa_enable(0);
        analogext_codec_ci2s_dac_en(false);
        analogext_aud_enable_adda_common(ANA_CODEC_USER_DAC, false);
    }
}

static void analogext_aud_codec_open(void)
{
    analogext_aud_vcodec_enable(ANA_CODEC_USER_CODEC, true);
}

static void analogext_aud_codec_close(void)
{
    analogext_aud_codec_speaker_enable(false);
    osDelay(1);
    analogext_aud_codec_dac_enable(false);

    analogext_aud_vcodec_enable(ANA_CODEC_USER_CODEC, false);
}

static void analogext_aud_codec_mute(void)
{
#ifndef AUDIO_OUTPUT_DC_CALIB
    //analogext_codec_tx_pa_gain_sel(0);
#endif

    ana_spk_muted = true;
    analogext_aud_codec_config_speaker();
}

static void analogext_aud_codec_nomute(void)
{
    ana_spk_muted = false;
    analogext_aud_codec_config_speaker();

#ifndef AUDIO_OUTPUT_DC_CALIB
    //analogext_aud_set_dac_gain(dac_gain);
#endif
}

static int analogext_debug_config_codec(uint16_t mv)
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

static int analogext_debug_config_vad_mic(bool enable)
{
    return 0;
}

#if 1//def RPC_DEBUG_EN
#define RPC_DBG TRACE
#else
#define RPC_DBG(...) do{}while(0)
#endif

static void analogext_rpcsvr_freq_pll_config(uint32_t freq, uint32_t div)
{
    RPC_DBG(1, "%s: freq=%d, div=%d", __func__, freq, div);
}

static void analogext_rpcsvr_osc_clk_enable(bool en)
{
    RPC_DBG(1, "%s: en=%d", __func__, en);
    rpcsvr_osc_enable = en;
    analogext_aud_osc_clk_enable(en);
}

static void analogext_rpcsvr_codec_open(bool en)
{
    RPC_DBG(1, "%s: en=%d", __func__, en);
    analogext_aud_vcodec_enable(ANA_CODEC_USER_VAD, en);
}

static void analogext_rpcsvr_codec_adc_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    uint32_t dev;

    RPC_DBG(1, "%s: input_path=%d, ch_map=0x%x, en=%d", __func__, input_path, ch_map, en);
    dev = hal_codec_get_input_path_cfg(input_path);
#if defined(VAD_USE_SAR_ADC)
    ASSERT(ch_map==AUD_CHANNEL_MAP_CH5, "%s: bad ch_map=%x", __func__, ch_map);
    dev = (dev & (~AUD_CHANNEL_MAP_ANA_ALL)) | ch_map;
#endif

    if (en) {
        // Enable vmic first to overlap vmic stable time with codec vcm stable time
        analogext_aud_enable_vmic(ANA_CODEC_USER_RPCSVR_ADC, dev, true);
        analogext_aud_enable_adda_common(ANA_CODEC_USER_RPCSVR_ADC, true);
        analogext_aud_set_adc_gain(input_path, ch_map);
        analogext_aud_enable_adc(ANA_CODEC_USER_RPCSVR_ADC, ch_map, true);
    } else {
        analogext_aud_enable_adc(ANA_CODEC_USER_RPCSVR_ADC, ch_map, false);
        analogext_aud_enable_adda_common(ANA_CODEC_USER_RPCSVR_ADC, false);
        analogext_aud_enable_vmic(ANA_CODEC_USER_RPCSVR_ADC, dev, false);
    }
}

static void analogext_rpcsvr_vad_enable(enum AUD_VAD_TYPE_T type, bool en)
{
    RPC_DBG(1, "%s: type=%d, en=%d", __func__, type, en);
}

static void analogext_rpcsvr_vad_adc_enable(bool en)
{
    RPC_DBG(1, "%s: en=%d", __func__, en);
}

static void analogext_aud_adc_dc_auto_calib_enable(enum AUD_CHANNEL_MAP_T ch_map, bool on)
{

}

static void analogext_aud_adc_dc_calib_set_step(enum AUD_CHANNEL_MAP_T ch_map, uint16_t step)
{

}

static void analogext_aud_adc_dc_calib_offset_update_enable(enum AUD_CHANNEL_MAP_T ch_map, bool on)
{

}

static void analogext_aud_adc_dc_calib_offset_update(enum AUD_CHANNEL_MAP_T ch_map, uint16_t value)
{

}

const EXT_ANA_IF_T analog1810_driver = {
    .pu_osc = analogext_pu_osc,
    .aud_get_max_dre_gain = analogext_aud_get_max_dre_gain,
    .aud_codec_anc_boost = analogext_aud_codec_anc_boost,
    .debug_config_vad_mic = analogext_debug_config_vad_mic,
#ifdef ANC_APP
    .aud_apply_anc_adc_gain_offset = analogext_aud_apply_anc_adc_gain_offset,
    .aud_restore_anc_dyn_adc_gain = analogext_aud_restore_anc_dyn_adc_gain,
#endif
#ifdef DYN_ADC_GAIN
    .aud_apply_dyn_adc_gain = analogext_aud_apply_dyn_adc_gain,
#endif
    .aud_set_adc_gain_direct = analogext_aud_set_adc_gain_direct,
    .aud_dac_dc_get_step = analogext_aud_dac_dc_get_step,
    .aud_dc_calib_set_value = analogext_aud_dc_calib_set_value,
    .aud_dc_calib_get_cur_value = analogext_aud_dc_calib_get_cur_value,
    .aud_dc_calib_get_fixed_comp_value = analogext_aud_dc_calib_get_fixed_comp_value,
    .aud_dc_calib_get_large_ana_dc_value = analogext_aud_dc_calib_get_large_ana_dc_value,
    .aud_dc_calib_enable = analogext_aud_dc_calib_enable,
    .aud_dac_dc_auto_calib_enable = analogext_aud_dac_dc_auto_calib_enable,
    .aud_dac_dc_auto_calib_disable = analogext_aud_dac_dc_auto_calib_disable,
    .sleep = analogext_sleep,
    .wakeup = analogext_wakeup,
    .debug_config_codec = analogext_debug_config_codec,
    .codec_ci2s_adc_en = analogext_codec_ci2s_adc_en,
    .codec_ci2s_dac_en = analogext_codec_ci2s_dac_en,
    .aud_dac_dc_auto_calib_set_mode = analogext_aud_dac_dc_auto_calib_set_mode,
    .open = analogext_open,
    .aud_codec_dac_enable = analogext_aud_codec_dac_enable,
    .aud_codec_speaker_enable = analogext_aud_codec_speaker_enable,
    .aud_osc_clk_enable = analogext_aud_osc_clk_enable,
    .aud_mickey_enable = analogext_aud_mickey_enable,
    .aud_codec_adc_enable = analogext_aud_codec_adc_enable,
    .aud_codec_open = analogext_aud_codec_open,
    .aud_codec_close = analogext_aud_codec_close,
    .aud_codec_mute = analogext_aud_codec_mute,
    .aud_codec_nomute = analogext_aud_codec_nomute,
    .aud_codec_anc_enable = analogext_aud_codec_anc_enable,
    .rpcsvr_freq_pll_config = analogext_rpcsvr_freq_pll_config,
    .rpcsvr_osc_clk_enable = analogext_rpcsvr_osc_clk_enable,
    .aud_adc_dc_auto_calib_enable = analogext_aud_adc_dc_auto_calib_enable,
    .aud_adc_dc_calib_set_step = analogext_aud_adc_dc_calib_set_step,
    .aud_adc_dc_calib_offset_update_enable = analogext_aud_adc_dc_calib_offset_update_enable,
    .aud_adc_dc_calib_offset_update = analogext_aud_adc_dc_calib_offset_update,
    .rpcsvr_codec_open = analogext_rpcsvr_codec_open,
    .rpcsvr_codec_adc_enable = analogext_rpcsvr_codec_adc_enable,
    .rpcsvr_vad_enable = analogext_rpcsvr_vad_enable,
    .rpcsvr_vad_adc_enable = analogext_rpcsvr_vad_adc_enable,
    .aud_dac_dc_offset_enable = analogext_aud_dac_dc_offset_enable,
    .aud_set_dac_ana_gain = analogext_aud_set_dac_ana_gain,
    .aud_get_dre_cfg = analogext_aud_get_dre_cfg,
    .aud_dac_dre_init = analogext_aud_dac_dre_init,
#ifdef DAC_DRE_ENABLE
    .aud_dac_dre_enable = analogext_aud_dac_dre_enable,
    .aud_dac_dre_disable = analogext_aud_dac_dre_disable,
#endif
};
