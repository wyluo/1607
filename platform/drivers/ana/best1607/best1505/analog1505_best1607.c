/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include EXTPMU_SPECIFIC_HDR(reg_analog1505)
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
#include "system_utils.h"

#define VCM_ON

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

static uint8_t ana_ci2s_idx = 0;

static bool vtoi_enable = false;

static enum ANA_CODEC_USER_T POSSIBLY_UNUSED adc_map[MAX_ANA1505_MIC_CH_NUM];
static enum ANA_CODEC_USER_T vmic_map[MAX_VMIC_CH_NUM];
static enum ANA_CODEC_USER_T codec_common_map;
static enum ANA_CODEC_USER_T adda_common_map;
static enum ANA_CODEC_USER_T vcodec_map;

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

static const int8_t tgt_adc_db[MAX_ANA1505_MIC_CH_NUM] = {
    ANALOG_ADC_A_GAIN_DB, ANALOG_ADC_B_GAIN_DB,
    ANALOG_ADC_C_GAIN_DB,
};

#ifdef DYN_ADC_GAIN
static int8_t dyn_adc_gain_db[MAX_ANA1505_MIC_CH_NUM];
STATIC_ASSERT(sizeof(dyn_adc_gain_db) == sizeof(tgt_adc_db), "dyn_adc_gain_db should have the same type and size as tgt_adc_db");
#endif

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
    TRACE(0, "[%s] ci2s_sel = %x", __func__, ci2s_sel);
    if (ci2s_sel & CI2S_TX_EN) {
        pmu_ana_read(ANA_REG_201, &val);
        val |= CODEC_ADC_EN;
        pmu_ana_write(ANA_REG_201, val);

        pmu_ana_read(ANA_REG_25B, &val);
        val |= CODEC_CI2S_TX_EN;
        pmu_ana_write(ANA_REG_25B, val);

        pmu_ana_read(ANA_REG_25F, &val);
        val |= REG_CLK_ADC_ANA_EN_MASK | REG_CLK_ADC_EN_MASK;
        pmu_ana_write(ANA_REG_25F, val);
    } else {
        pmu_ana_read(ANA_REG_25F, &val);
        val &= ~(REG_CLK_ADC_ANA_EN_MASK | REG_CLK_ADC_EN_MASK);
        pmu_ana_write(ANA_REG_25F, val);

        pmu_ana_read(ANA_REG_25B, &val);
        val &= ~CODEC_CI2S_TX_EN;
        pmu_ana_write(ANA_REG_25B, val);

        pmu_ana_read(ANA_REG_201, &val);
        val &= ~CODEC_ADC_EN;
        pmu_ana_write(ANA_REG_201, val);
    }

    if (ci2s_sel) {
        pmu_ana_read(ANA_REG_261, &val);
        val |= REG_SOFT_RESETN_CI2S;
        pmu_ana_write(ANA_REG_261, val);

        pmu_ana_read(ANA_REG_261, &val);
        val &= ~REG_CLK_OSC_12M;
        pmu_ana_write(ANA_REG_261, val);

        pmu_ana_read(ANA_REG_25B, &val);
        val |= CODEC_CI2S_EN;
        pmu_ana_write(ANA_REG_25B, val);
    } else {
        pmu_ana_read(ANA_REG_25B, &val);
        val &= ~CODEC_CI2S_EN;
        pmu_ana_write(ANA_REG_25B, val);

        pmu_ana_read(ANA_REG_261, &val);
        val &= ~REG_SOFT_RESETN_CI2S;
        pmu_ana_write(ANA_REG_261, val);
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

}

static void analogext_codec_ci2s_slv_inf(void)
{
    struct CODEC_DAC_CI2S_CFG_T *ci2s = &ana_ci2s_cfg;
    uint16_t val;

    if (ci2s->rate_sel == 0) {
        ci2s->tdm_frame_width = 0;
        ci2s->tx_dm = 0;
        ci2s->rx_dm = 0;
        ci2s->pol_clk_ci2s_tx = 0;
        ci2s->tdm_tx_edge = 1;
    } else if (ci2s->rate_sel == 1) {
        ci2s->tdm_frame_width = 1;
        ci2s->tx_dm = 1;
        ci2s->rx_dm = 1;
        ci2s->pol_clk_ci2s_tx = 0;
        ci2s->tdm_tx_edge = 1;
    }

    val = REG_CLK_ADC_SINC1_EN(0xf) | REG_CLK_ADC_SINC2_EN(0xf);
    pmu_ana_write(ANA_REG_290, val);

    pmu_ana_read(ANA_REG_201, &val);
    val |= CODEC_ADC_EN_CH0 | CODEC_ADC_EN_CH1 | CODEC_ADC_EN_CH2;
    pmu_ana_write(ANA_REG_201, val);

    pmu_ana_read(ANA_REG_202, &val);
    val |= CODEC_ADC_EN_MODE;
    pmu_ana_write(ANA_REG_202, val);

    pmu_ana_read(ANA_REG_25B, &val);
    val = SET_BITFIELD(val, CODEC_CI2S_TXCH_EN, ci2s->txch_en);
    val = SET_BITFIELD(val, CODEC_CI2S_RXCH_EN, ci2s->rxch_en);
    val |= CODEC_CI2S_MSTN_SLV_MODE;
    if (ci2s->tdm_tx_edge == 1) {
        val |= CODEC_CI2S_TDM_TX_EDGE;
    }
    pmu_ana_write(ANA_REG_25B, val);

    val = CODEC_CI2S_TDM_EN | CODEC_CI2S_TDM_FRAME_WIDTH(ci2s->tdm_frame_width)
        | CODEC_CI2S_TDM_WS_WIDTH(ci2s->tdm_ws_width) | CODEC_CI2S_TDM_SLOT_WIDTH(ci2s->tdm_slot_width);
    pmu_ana_write(ANA_REG_25C, val);

    val = CODEC_CI2S_RX_DM(ci2s->rx_dm) | CODEC_CI2S_TX_DM(ci2s->tx_dm) | CODEC_CI2S_RATE_SEL(ci2s->rate_sel);
    pmu_ana_write(ANA_REG_25D, val);

    pmu_ana_read(ANA_REG_25F, &val);
    val = SET_BITFIELD(val, SOFT_RSTN_ADC_ANA, 0xf);
    pmu_ana_write(ANA_REG_25F, val);

    pmu_ana_read(ANA_REG_260, &val);
    val = SET_BITFIELD(val, SOFT_RSTN_ADC, 0xf);
    val = SET_BITFIELD(val, REG_CLK_ADC_ANA_POL, 0x7);
    pmu_ana_write(ANA_REG_260, val);

    val = 0;
    if (ci2s->pol_clk_ci2s_tx == 1) {
        val = POL_CLK_CI2S_TX;
    }
    pmu_ana_write(ANA_REG_261, val);

    val = REG_CLK_OSC_CI2S_DIV(0) | REG_CLK_CI2S_CLKIN_SEL | REG_CLK_CI2S_EN;
    pmu_ana_write(ANA_REG_262, val);

    pmu_ana_read(ANA_REG_206, &val);
    val = SET_BITFIELD(val, CODEC_ADC_START_CNT, 0);
    pmu_ana_write(ANA_REG_206, val);
}
/***************************************************************/

static void analogext_pu_osc(int enable)
{

}

void analogext_aud_clk_sel(enum ANA_CODEC_CLOCK_T clk_sel)
{
    uint16_t val;

#if defined(PMU_LOW_POWER_CLOCK)
    if (clk_sel == ANA_CODEC_DIGCORE) {
        pmu_ana_read(ANA_REG_05, &val);
        val |= REG_CODEC_CLKMUX_LOWF_IN;
        pmu_ana_write(ANA_REG_05, val);
    } else {
        pmu_ana_read(ANA_REG_05, &val);
        val &= ~REG_CODEC_CLKMUX_LOWF_IN;
        pmu_ana_write(ANA_REG_05, val);
    }
#endif

    pmu_ana_read(ANA_REG_05, &val);
    val = SET_BITFIELD(val, REG_CODEC_CLKMUX_CKSEL_4ANA, clk_sel);
    pmu_ana_write(ANA_REG_05, val);
}

static void analogext_aon_pu_osc_enable(enum ANA_AON_PU_OSC_USER_T user, int enable)
{
    uint32_t lock;
    uint16_t val;

    if (user >= ANA_AON_PU_OSC_USER_QTY) {
        return;
    }

    lock = int_lock();
    if (enable) {
        if (aon_pu_osc_user_map == 0) {
            pmu_ana_read(ANA_REG_05, &val);
            val |= REG_PU_OSC;
            pmu_ana_write(ANA_REG_05, val);
        }
        aon_pu_osc_user_map |= (1 << user);
    } else {
        aon_pu_osc_user_map &= ~(1 << user);
        if (aon_pu_osc_user_map == 0) {
            pmu_ana_read(ANA_REG_05, &val);
            val &= ~REG_PU_OSC;
            pmu_ana_write(ANA_REG_05, val);
        }
    }
    int_unlock(lock);
}

static void analogext_aud_osc_clk_enable(bool enable)
{
    uint32_t lock;

    lock = int_lock();
    if (enable) {
        analogext_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_CODEC, true);
    } else {
        analogext_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_CODEC, false);
    }
    int_unlock(lock);
}

#ifdef RC48M_ENABLE
static void analogext_rc48m_enable(void)
{
}
#endif

static void POSSIBLY_UNUSED analogext_codec_enable_vcm_buffer(bool en)
{

}

static void analogext_codec_vtoi_enable(void)
{
    uint16_t adc_user = 0;
    bool vtoi_enable_old;

    //check adc ch enable
    for (int i = 0; i < MAX_ANA1505_MIC_CH_NUM; i++) {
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

    ANALOG_DEBUG_TRACE(3,"[%s] user=%d ch_map=0x%x", __func__, user, ch_map);

    if (en) {
        for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
            if ((ch_map & (AUD_CHANNEL_MAP_CH0 << i)) && (adc_map[i] == 0)) {
                pmu_ana_read(ANA_REG_04, &val);
                val |= REG_CODEC_CLKMUX_EN_CLKADC;
                pmu_ana_write(ANA_REG_04, val);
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
                pmu_ana_read(reg, &val);
                if (adc_map[i]) {
                    val |= REG_CODEC_EN_ADCA;
                } else {
                    val &= ~REG_CODEC_EN_ADCA;
                }
                pmu_ana_write(reg, val);
            }
        }
    }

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
            pmu_ana_read(ANA_REG_101 + 0x10 * i, &val);
            val = SET_BITFIELD(val, REG_CODEC_ADCA_GAIN_BIT, gain_val);
            pmu_ana_write(ANA_REG_101 + 0x10 * i, val);
        }
    }
}

static void analogext_aud_set_adc_gain_direct(enum AUD_CHANNEL_MAP_T ch_map, int gain)
{
    int i;
    uint16_t gain_val;
    uint16_t val;

    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
        if (ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
            gain_val = db_to_adc_gain(gain);
            pmu_ana_read(ANA_REG_101 + 0x10 * i, &val);
            val = SET_BITFIELD(val, REG_CODEC_ADCA_GAIN_BIT, gain_val);
            pmu_ana_write(ANA_REG_101 + 0x10 * i, val);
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
            if (l >= MAX_ANA1505_MIC_CH_NUM && r >= MAX_ANA1505_MIC_CH_NUM) {
                continue;
            }
            if (l < MAX_ANA1505_MIC_CH_NUM) {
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
            if (r < MAX_ANA1505_MIC_CH_NUM) {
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

        if ((l >= MAX_ANA1505_MIC_CH_NUM || dyn_adc_gain_db[l] == gain_l) &&
                (r >= MAX_ANA1505_MIC_CH_NUM || dyn_adc_gain_db[r] == gain_r)) {
            continue;
        }
        if (l < MAX_ANA1505_MIC_CH_NUM) {
            dyn_adc_gain_db[l] = gain_l;
        }
        if (r < MAX_ANA1505_MIC_CH_NUM) {
            dyn_adc_gain_db[r] = gain_r;
        }
        ANALOG_INFO_TRACE(0, "ana: update anc adc gain: type=%d gain=%d/%d", single_type, gain_l, gain_r);

        org_l = adj_l = 0;
        if (l < MAX_ANA1505_MIC_CH_NUM) {
            if (dyn_adc_gain_db[l] != tgt_adc_db[l]) {
                org_l = adc_db[db_to_adc_gain(tgt_adc_db[l])];
                adj_l = adc_db[db_to_adc_gain(dyn_adc_gain_db[l])];
            }
        }

        org_r = adj_r = 0;
        if (r < MAX_ANA1505_MIC_CH_NUM) {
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
            if (i < MAX_ANA1505_MIC_CH_NUM) {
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

}

static void analogext_aud_dc_calib_get_cur_value(uint16_t *dc_l, uint16_t *dc_r)
{

}

static void analogext_aud_dc_calib_get_fixed_comp_value(uint32_t dre_gain, int32_t *dc_l, int32_t *dc_r)
{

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

}

static void analogext_aud_dac_dc_auto_calib_enable(void)
{

}

static void analogext_aud_dac_dc_auto_calib_disable(void)
{

}

static void analogext_aud_dac_dc_auto_calib_set_mode(enum ANA_DAC_DC_CALIB_MODE_T mode)
{

}

/* hal codec 1809 dre config*/
static void analogext_aud_dac_dc_offset_enable(int32_t dc_l, int32_t dc_r)
{

}

static void analogext_aud_set_dac_ana_gain(uint8_t ini_gain, uint8_t gain_offset)
{

}

static void analogext_aud_dac_dre_init(void)
{

}

static void analogext_aud_get_dre_cfg(uint32_t *ini_gain, uint32_t *gain_offs)
{

}

#ifdef DAC_DRE_ENABLE
static void analogext_aud_dac_dre_enable(int32_t dac_dc_l, int32_t dac_dc_r, enum AUD_CHANNEL_MAP_T codec_dac_ch_map)
{

}

static void analogext_aud_dac_dre_disable(void)
{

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


static void analogext_aud_enable_common_internal(enum ANA_CODEC_USER_T user, bool en)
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
        pmu_ana_read(ANA_REG_03, &val_03);
        pmu_ana_read(ANA_REG_04, &val_04);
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
            pmu_ana_write(ANA_REG_03, SET_BITFIELD(val_03, REG_CODEC_VCM_LOW_VCM, 0));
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
        pmu_ana_write(ANA_REG_03, val_03);
        pmu_ana_write(ANA_REG_04, val_04);
    }
#ifdef CAPSENSOR_ENABLE
    pmu_ana_read(ANA_REG_01, &val);
    val |= REG_CODEC_EN_BIAS_LP;
    pmu_ana_write(ANA_REG_01, val);
#endif
}

static void analogext_aud_enable_adda_common(enum ANA_CODEC_USER_T user, bool en)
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
        if (adda_common_map) {
            pmu_ana_read(ANA_REG_01, &val);
            val |= REG_CODEC_EN_BIAS;
            pmu_ana_write(ANA_REG_01, val);

            pmu_ana_read(ANA_REG_14C, &val);
            val |= REG_CODEC_DIV_MODE | REG_CODEC_DIV_EN;
            pmu_ana_write(ANA_REG_14C, val);
        } else {
            pmu_ana_read(ANA_REG_14C, &val);
            val &= ~(REG_CODEC_DIV_MODE | REG_CODEC_DIV_EN);
            pmu_ana_write(ANA_REG_14C, val);

            pmu_ana_read(ANA_REG_01, &val);
            val &= ~REG_CODEC_EN_BIAS;
            pmu_ana_write(ANA_REG_01, val);
        }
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

static void analog_adc_enable(void)
{
    uint16_t i;
    uint16_t val;

    for (i = 0; i < MAX_ANA_MIC_CH_NUM; i++) {
        val = 0;
        pmu_ana_write(ANA_REG_101 + 0x10 * i, val);
        val = REG_CODEC_ADCA_CAP_BIT1(0x7F) | REG_CODEC_ADCA_CAP_BIT2(0x1F);
        pmu_ana_write(ANA_REG_102 + 0x10 * i, val);
        val = REG_CODEC_ADCA_CAP_BIT3(0x1F) | REG_CODEC_ADCA_OP1_IBIT(1) | REG_CODEC_ADCA_REG_VSEL(1);
        pmu_ana_write(ANA_REG_103 + 0x10 * i, val);
        val = REG_CODEC_ADCA_IBSEL_OFFSET(8) | REG_CODEC_ADCA_IBSEL_OP1(8) | REG_CODEC_ADCA_IBSEL_OP2(4) | REG_CODEC_ADCA_IBSEL_OP3(8);
        pmu_ana_write(ANA_REG_104 + 0x10 * i, val);
        val = REG_CODEC_ADCA_IBSEL_OP4(8) | REG_CODEC_ADCA_IBSEL_REG(8) | REG_CODEC_ADCA_IBSEL_VCOMP(4) | REG_CODEC_ADCA_IBSEL_VREF(0xa);
        pmu_ana_write(ANA_REG_105 + 0x10 * i, val);
        val = REG_CODEC_ADCA_IBSEL_VREFBUF(4) | REG_CODEC_ADCA_IBSEL_IDAC2(8) | REG_CODEC_ADCA_OFFSET_CURRENT_SEL;
        pmu_ana_write(ANA_REG_106 + 0x10 * i, val);
        val = REG_CODEC_ADCA_PU_REG | REG_CODEC_ADCA_DVDD_SEL;
        pmu_ana_write(ANA_REG_107 + 0x10 * i, val);
        val = REG_CODEC_ADCA_VREF_SEL(3) | REG_CODEC_ADCA_VREFBUF_BIT(8) | ADCA_TIMER_RSTN_DLY(0x10);
        pmu_ana_write(ANA_REG_108 + 0x10 * i, val);
        val = ADCA_PRE_CHARGE_TIMER_DLY(0x14) | REG_CODEC_ADCA_OP1_HP_MODE | REG_CODEC_ADCA_HP_MODE;
        pmu_ana_write(ANA_REG_109 + 0x10 * i, val);
        val = REG_CODEC_ADCA_CHANNEL_SEL(2) | REG_CODEC_ADCA_EN_RDAC_OFFSET;
        pmu_ana_write(ANA_REG_10C + 0x10 * i, val);
    }
}

static uint32_t analogext_aud_get_max_dre_gain(void)
{
    // From REG_CODEC_TX_EAR_DRE_GAIN_L
    return 0xf;
}

static void analogext_open(void)
{
    uint16_t val;

#ifdef DYN_ADC_GAIN
    memcpy(dyn_adc_gain_db, tgt_adc_db, sizeof(dyn_adc_gain_db));
#endif

    analog_adc_enable();

    val = REG_CODEC_BIAS_IBSEL_RSEL(3) | REG_CODEC_BIAS_IBSEL_LP_RSEL(3);
    pmu_ana_write(ANA_REG_01, val);

    val = REG_CODEC_BIAS_IBSEL(7) | REG_CODEC_BIAS_IBSEL_TX(4) | REG_CODEC_BIAS_IBSEL_LP(8);
    pmu_ana_write(ANA_REG_02, val);

    val = REG_CODEC_VCM_LOW_VCM(7) | REG_CODEC_VCM_LOW_VCM_LP(7) | REG_CODEC_VCM_LOW_VCM_LPF(7);
    pmu_ana_write(ANA_REG_03, val);

    val = REG_CODEC_BIAS_LOWV_LP(2) | REG_CODEC_CLKMUX_PU_CK24M_IOPMU;
    pmu_ana_write(ANA_REG_04, val);

    val = 0;
    pmu_ana_write(ANA_REG_05, val);

    val = REG_CODEC_TX_EAR_OCEN_L | REG_CODEC_TX_EAR_DRE_GAIN_L(0xf);
#ifdef DAC_DRE_GAIN_DC_UPDATE
    val |= REG_CODEC_TX_EAR_DRE_GAIN_L_UPDATE;
#endif
    pmu_ana_write(ANA_REG_14E, val);

    val = REG_CODEC_TX_EAR_OCEN_R | REG_CODEC_TX_EAR_DRE_GAIN_R(0xf);
#ifdef DAC_DRE_GAIN_DC_UPDATE
    val |= REG_CODEC_TX_EAR_DRE_GAIN_R_UPDATE;
#endif
    pmu_ana_write(ANA_REG_16E, val);

    val = REG_CODEC_TX_DAC_CLK_EDGE_SEL_L | REG_CODEC_TX_DAC_VREF_L(8);
    pmu_ana_write(ANA_REG_14F, val);

    val = REG_CODEC_TX_DAC_CLK_EDGE_SEL_R | REG_CODEC_TX_DAC_VREF_R(8);
    pmu_ana_write(ANA_REG_16F, val);

    val = REG_CODEC_TX_EAR_COMP1_L(0x73);
    pmu_ana_write(ANA_REG_150, val);

    val = REG_CODEC_TX_EAR_COMP1_R(0x73);
    pmu_ana_write(ANA_REG_170, val);

    val = REG_CODEC_TX_EAR_IBSEL_L(1);
    pmu_ana_write(ANA_REG_151, val);

    val = REG_CODEC_TX_EAR_IBSEL_R(1);
    pmu_ana_write(ANA_REG_171, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_L(1) | REG_CODEC_TX_OCP_SEL_L(3);
    pmu_ana_write(ANA_REG_154, val);

    val = REG_CODEC_TX_EAR_OUTPUTSEL_R(1) | REG_CODEC_TX_OCP_SEL_R(3);
    pmu_ana_write(ANA_REG_174, val);

    val = REG_CODEC_TX_EAR_GAIN_L;
    pmu_ana_write(ANA_REG_155, val);

    val = REG_CODEC_TX_EAR_GAIN_R;
    pmu_ana_write(ANA_REG_175, val);

    // DAC dre gain select dig ctrl mode
    val = DRE_GAIN_SEL_L | REG_CODEC_TX_EAR_VCM_L(3);
    pmu_ana_write(ANA_REG_156, val);

    val = DRE_GAIN_SEL_R | REG_CODEC_TX_EAR_VCM_R(3);
    pmu_ana_write(ANA_REG_176, val);

    val = REG_CODEC_TX_CASN_L(2) | REG_CODEC_TX_CASP_L(2) | REG_CODEC_TX_IB_SEL_ST2_L(2);
    pmu_ana_write(ANA_REG_15B, val);

    val = REG_CODEC_TX_CASN_R(2) | REG_CODEC_TX_CASP_R(2) | REG_CODEC_TX_IB_SEL_ST2_R(2);
    pmu_ana_write(ANA_REG_17B, val);

    val = 0;
    pmu_ana_write(ANA_REG_15C, val);

    val = 0;
    pmu_ana_write(ANA_REG_17C, val);

#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
    analogext_aud_dc_calib_enable(true);
#endif

    analogext_aud_clk_sel(ANA_CODEC_OSC);

#ifdef VCM_ON
    analogext_aud_enable_common_internal(ANA_CODEC_USER_DAC, true);
#endif

    analogext_codec_ci2s_slv_inf();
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

static void analogext_aud_codec_speaker_enable(bool en)
{

}

static void analogext_aud_codec_dac_enable(bool en)
{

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

}

static void analogext_aud_codec_nomute(void)
{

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

}

static void analogext_rpcsvr_codec_open(bool en)
{

}

static void analogext_rpcsvr_codec_adc_enable(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{

}

static void analogext_rpcsvr_vad_enable(enum AUD_VAD_TYPE_T type, bool en)
{

}

static void analogext_rpcsvr_vad_adc_enable(bool en)
{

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

const EXT_ANA_IF_T analog1505_driver = {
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
