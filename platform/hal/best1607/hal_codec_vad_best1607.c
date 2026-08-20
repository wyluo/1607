/***************************************************************************
 *
 * Copyright 2020-2025 BES.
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
#include "plat_addr_map.h"
#include "analog.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_psc.h"
#include "hal_chipid.h"
#include "hal_cmu.h"
#include "hal_codec.h"
#include "hal_aud.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "analog.h"
#include "pmu.h"
#include CHIP_SPECIFIC_HDR(reg_codec_vad)
#include "string.h"
#include "tgt_hardware.h"
#include "system_utils.h"

#define CODEC_PLL_CLOCK                     (CODEC_FREQ_48K_SERIES * CODEC_CMU_DIV)

// vad fifo = 1024 * 20, sys wakeup 3ms
// 8k 128ms, max fifo thresh = 1000
// 16k 64ms, max fifo thresh = 976
#ifndef VAD_WAKEUP_THRESHOLD
#define VAD_WAKEUP_THRESHOLD                (512)
#endif

#define VAD_WAKEUP_THRESHOLD_MAX            (1024)
#define VAD_SYS_WKAEUP_MS                   (4)

// Recudce 0.57dB in 100Hz@16kHz SampleRate
#ifdef VAD_USE_SAR_ADC
#define CODEC_ADC_DC_FILTER_FACTOR          (6)
#endif

#define CODEC_PDM_DC_FILTER_FACTOR          (CODEC_ADC_DC_FILTER_FACTOR)
#define CODEC_SARADC_DC_FILTER_FACTOR       (0xfc00)

#define RS_CLOCK_FACTOR                     200

// Trigger DMA request when RX-FIFO count >= threshold
#define HAL_CODEC_RX_FIFO_TRIGGER_LEVEL     (4)

#define MAX_DIG_DBVAL                       (50)
#define ZERODB_DIG_DBVAL                    (0)
#define MIN_DIG_DBVAL                       (-99)

#ifndef CODEC_DIGMIC_PHASE
#define CODEC_DIGMIC_PHASE                  3
#endif

#ifndef CODEC_DIGMIC_CLK_DIV
#define CODEC_DIGMIC_CLK_DIV                8
#endif

#define MAX_DIG_MIC_CH_NUM                  10

#define NORMAL_ADC_CH_NUM                   1

#define MAX_ADC_CH_NUM                      (NORMAL_ADC_CH_NUM)

#define NORMAL_MIC_MAP                      (AUD_CHANNEL_MAP_CH0 | \
                                                AUD_CHANNEL_MAP_DIGMIC_CH0 | AUD_CHANNEL_MAP_DIGMIC_CH1 | AUD_CHANNEL_MAP_DIGMIC_CH2 | \
                                                AUD_CHANNEL_MAP_DIGMIC_CH3 | AUD_CHANNEL_MAP_DIGMIC_CH4 | AUD_CHANNEL_MAP_DIGMIC_CH5 | \
                                                AUD_CHANNEL_MAP_DIGMIC_CH6 | AUD_CHANNEL_MAP_DIGMIC_CH7 | AUD_CHANNEL_MAP_DIGMIC_CH8 | \
                                                AUD_CHANNEL_MAP_DIGMIC_CH9)

#define NORMAL_ADC_MAP                      (AUD_CHANNEL_MAP_CH0)

#define VALID_MIC_MAP                       (NORMAL_MIC_MAP)
#define VALID_ADC_MAP                       (NORMAL_ADC_MAP)

#define RSTN_ADC_FREE_RUNNING_CLK           CODEC_SOFT_RSTN_ADC(1 << (MAX_ADC_CH_NUM + 1))

#ifndef VAD_USE_SAR_ADC
#define VAD_PSC_ON
#endif

#define SARADC_IIR_COEF_NUM                 (5)
#define SARADC_IIR_COEF_COUNTER             (2)
#define SARADC_IIR_COEF_TOTAL_NUM           (SARADC_IIR_COEF_NUM * SARADC_IIR_COEF_COUNTER)

enum CODEC_IRQ_TYPE_T {
    CODEC_IRQ_TYPE_VAD,

    CODEC_IRQ_TYPE_QTY,
};

struct CODEC_ADC_SAMPLE_RATE_T {
    enum AUD_SAMPRATE_T sample_rate;
    uint32_t codec_freq;
    uint8_t codec_div;
    uint8_t cmu_div;
    uint8_t adc_down;
    uint8_t bypass_cnt;
};

static const struct CODEC_ADC_SAMPLE_RATE_T codec_adc_sample_rate[] = {
    {AUD_SAMPRATE_8000,   CODEC_FREQ_48K_SERIES,   CODEC_PLL_DIV, CODEC_CMU_DIV, 6, 0},
    {AUD_SAMPRATE_16000,  CODEC_FREQ_48K_SERIES,   CODEC_PLL_DIV, CODEC_CMU_DIV, 3, 0},
    {AUD_SAMPRATE_48000,  CODEC_FREQ_48K_SERIES,   CODEC_PLL_DIV, CODEC_CMU_DIV, 1, 0},
    {AUD_SAMPRATE_96000,  CODEC_FREQ_48K_SERIES,   CODEC_PLL_DIV, CODEC_CMU_DIV, 1, 1},
    {AUD_SAMPRATE_192000, CODEC_FREQ_48K_SERIES,   CODEC_PLL_DIV, CODEC_CMU_DIV, 1, 2},
    {AUD_SAMPRATE_384000, CODEC_FREQ_48K_SERIES,   CODEC_PLL_DIV, CODEC_CMU_DIV, 1, 3},
};

struct SARADC_IIR_COEFS_T {
    int32_t b0 ;
    int32_t b1 ;
    int32_t b2 ;

    int32_t a1 ;
    int32_t a2 ;
};

struct CODEC_SARADC_SAMPLE_RATE_T {
    enum AUD_SAMPRATE_T sample_rate;
    struct SARADC_IIR_COEFS_T *filters;
    uint8_t filter_num;
    uint8_t adc_down;
    uint8_t bypass_cnt;
};

static struct SARADC_IIR_COEFS_T filters_8k[] = {
    {0x93, 0x127, 0x93, 0x1dc32, 0xffff2180},
    {0x93, 0x127, 0x93, 0x1dc32, 0xffff2180},
};

static struct SARADC_IIR_COEFS_T filters_16k[] = {
    {0x229, 0x451, 0x229, 0x1b8bf, 0xffff3e9f},
    {0x229, 0x451, 0x229, 0x1b8bf, 0xffff3e9f},
};

static const struct CODEC_SARADC_SAMPLE_RATE_T codec_saradc_sample_rate[] = {
    {AUD_SAMPRATE_8000,  filters_8k,  SARADC_IIR_COEF_COUNTER, 24, 0},
    {AUD_SAMPRATE_16000, filters_16k, SARADC_IIR_COEF_COUNTER, 12, 0},
};

const CODEC_ADC_VOL_T WEAK codec_adc_vol[TGT_ADC_VOL_LEVEL_QTY] = {
    -99, 0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28,
};

static struct CODEC_VAD_T * const codecvad = (struct CODEC_VAD_T *)CODEC_VAD_BASE;
static struct AON_VAD_T * const aonvad = (struct AON_VAD_T *)AON_CMU_BASE;

static bool codec_init = false;
static bool codec_opened = false;

static bool codec_adc_mute;

static CODEC_ADC_VOL_T digadc_gain[NORMAL_ADC_CH_NUM];

static uint8_t codec_irq_map;
STATIC_ASSERT(sizeof(codec_irq_map) * 8 >= CODEC_IRQ_TYPE_QTY, "codec_irq_map size too small");
static HAL_CODEC_IRQ_CALLBACK codec_irq_callback[CODEC_IRQ_TYPE_QTY];

static enum AUD_CHANNEL_MAP_T codec_adc_ch_map;
static enum AUD_CHANNEL_MAP_T codec_mic_ch_map;

static uint8_t codec_digmic_phase = CODEC_DIGMIC_PHASE;

static bool dig_ana_mic_sel = false;

static void hal_codec_vad_set_dig_adc_gain(enum AUD_CHANNEL_MAP_T map, CODEC_ADC_VOL_T gain);
static int hal_codec_vad_set_adc_down(enum AUD_CHANNEL_MAP_T map, uint32_t val);
static int hal_codec_vad_set_adc_hbf_bypass_cnt(enum AUD_CHANNEL_MAP_T map, uint32_t cnt);
static uint32_t hal_codec_vad_get_adc_chan(enum AUD_CHANNEL_MAP_T mic_map);

static void hal_codec_vad_reg_update_delay(void)
{
    hal_sys_timer_delay_us(2);
}

int hal_codec_vad_open(enum HAL_CODEC_ID_T id)
{
    bool first_open;

    first_open = !codec_init;

    if (!codec_init) {
        codec_init = true;
    }

#ifdef VAD_PSC_ON
    if (first_open) {
        hal_psc_vad_enable();
    }
#endif
    hal_cmu_vad_clock_enable();
    hal_cmu_vad_reset_clear();

    codec_opened = true;

    aonvad->REG_1E0 = 0;

    aonvad->REG_1E0 |= CODEC_CODEC_IF_EN;

    if (first_open) {
        // Enable ADC zero-crossing gain adjustment
        aonvad->REG_22C &= ~CODEC_CODEC_ADC_GAIN_SEL_CH0;
        aonvad->REG_22C |= CODEC_CODEC_ADC_GAIN_UPDATE_CH0;

        aonvad->REG_220 &= ~CODEC_CODEC_SARADC_GAIN_SEL;

        aonvad->REG_234 |= CODEC_CODEC_PDM_FLUSH_MODE;
        aonvad->REG_234 &= ~CODEC_CODEC_PDM_SOFT_FLUSH;

#if defined(FIXED_CODEC_ADC_VOL) && defined(SINGLE_CODEC_ADC_VOL)
        CODEC_ADC_VOL_T adc_gain_db;

        adc_gain_db = hal_codec_get_adc_volume(CODEC_SADC_VOL);
        hal_codec_vad_set_dig_adc_gain(NORMAL_ADC_MAP, adc_gain_db);
#endif
    }

    return 0;
}

int hal_codec_vad_close(enum HAL_CODEC_ID_T id)
{
    aonvad->REG_1E0 = 0;

    codec_opened = false;

    // NEVER reset or power down CODEC registers, for the CODEC driver expects that last configurations
    // still exist in the next stream setup

    hal_cmu_vad_reset_set();
    hal_cmu_vad_clock_disable();

#ifdef VAD_PSC_ON
    hal_psc_vad_disable();
#endif

    return 0;
}

int hal_codec_vad_start_stream(enum HAL_CODEC_ID_T id, enum AUD_STREAM_T stream)
{
    if (stream == AUD_STREAM_CAPTURE) {
        // stream start
        if (dig_ana_mic_sel) {
            aonvad->REG_228 |= CODEC_CODEC_ADC_EN;
        } else {
            aonvad->REG_1F0 |= CODEC_CODEC_SARADC_EN;
#ifndef VAD_PSC_ON
            // vad psc dr close
            hal_psc_vad_dr_disable();
            hal_psc_vad_auto_power_down();
#endif
        }
    }

    return 0;
}

int hal_codec_vad_stop_stream(enum HAL_CODEC_ID_T id, enum AUD_STREAM_T stream)
{
    if (stream == AUD_STREAM_CAPTURE) {
        if (dig_ana_mic_sel) {
            aonvad->REG_228 &= ~CODEC_CODEC_ADC_EN;
        } else {
            aonvad->REG_1F0 &= ~CODEC_CODEC_SARADC_EN;
        }
    }

    return 0;
}

static void hal_codec_vad_enable_dig_mic(enum AUD_CHANNEL_MAP_T mic_map)
{
    uint32_t line_map = 0;
    uint32_t rate_sel = 0;

    for (int i = 0; i < MAX_DIG_MIC_CH_NUM; i++) {
        if (mic_map & (AUD_CHANNEL_MAP_DIGMIC_CH0 << i)) {
            line_map |= (1 << (i / 2));
        }
    }
    if (CODEC_DIGMIC_CLK_DIV >= 8) {
        rate_sel = 3;
    } else if (CODEC_DIGMIC_CLK_DIV >= 4) {
        rate_sel = 2;
    } else if (CODEC_DIGMIC_CLK_DIV >= 2) {
        rate_sel = 1;
    }
    aonvad->REG_234 = SET_BITFIELD(aonvad->REG_234, CODEC_CODEC_PDM_CAP_PHASE_CH0, codec_digmic_phase);
    aonvad->REG_234 = SET_BITFIELD(aonvad->REG_234, CODEC_CODEC_PDM_RATE_SEL, rate_sel);
    aonvad->REG_234 |= CODEC_CODEC_PDM_ENABLE;
    aonvad->REG_234 |= CODEC_CODEC_PDM_RATE_SEL_UPDATE;
    hal_iomux_set_vad_dig_mic(line_map);
}

static void hal_codec_vad_disable_dig_mic(void)
{
    hal_iomux_set_vad_dig_mic(0);
    aonvad->REG_234 &= ~CODEC_CODEC_PDM_ENABLE;
}

int hal_codec_vad_start_interface(enum HAL_CODEC_ID_T id, enum AUD_STREAM_T stream, int dma)
{
    if (stream == AUD_STREAM_CAPTURE) {

        if (codec_mic_ch_map & AUD_CHANNEL_MAP_DIGMIC_ALL) {
            hal_codec_vad_enable_dig_mic(codec_mic_ch_map);
        }

        if (dig_ana_mic_sel) {
            if ((aonvad->REG_228 & CODEC_CODEC_ADC_EN_CH0) == 0) {
                aonvad->REG_228 |= CODEC_CODEC_ADC_EN_CH0;
            }
        }

        aonvad->REG_1E0 |= CODEC_ADC_ENABLE_CH0;
        aonvad->REG_1E4 |= CODEC_RX_FIFO_FLUSH_CH0;
        if (dma) {
            aonvad->REG_1E4 = SET_BITFIELD(aonvad->REG_1E4, CODEC_CODEC_RX_THRESHOLD, HAL_CODEC_RX_FIFO_TRIGGER_LEVEL);
            aonvad->REG_1E0 |= CODEC_DMACTRL_RX;
        }
        aonvad->REG_1E0 |= CODEC_ADC_ENABLE;
        hal_codec_vad_reg_update_delay();
        aonvad->REG_1E4 &= ~CODEC_RX_FIFO_FLUSH_CH0;
    }

    return 0;
}

int hal_codec_vad_stop_interface(enum HAL_CODEC_ID_T id, enum AUD_STREAM_T stream)
{
    uint32_t fifo_flush = 0;

    if (stream == AUD_STREAM_CAPTURE) {
        aonvad->REG_1E0 &= ~(CODEC_ADC_ENABLE | CODEC_ADC_ENABLE_CH0);
        aonvad->REG_1E0 &= ~CODEC_DMACTRL_RX;

        if (dig_ana_mic_sel) {
            aonvad->REG_228 &= ~CODEC_CODEC_ADC_EN_CH0;
        }

        if (codec_mic_ch_map & AUD_CHANNEL_MAP_DIGMIC_ALL) {
            hal_codec_vad_disable_dig_mic();
        }
        fifo_flush = CODEC_RX_FIFO_FLUSH_CH0;
        aonvad->REG_1E4 |= fifo_flush;
        hal_codec_vad_reg_update_delay();
        aonvad->REG_1E4 &= ~fifo_flush;
    }

    return 0;
}

static float db_to_amplitude_ratio(float db)
{
    float coef;

    if (db == ZERODB_DIG_DBVAL) {
        coef = 1;
    } else if (db <= MIN_DIG_DBVAL) {
        coef = 0;
    } else {
        if (db > MAX_DIG_DBVAL) {
            db = MAX_DIG_DBVAL;
        }
        coef = db_to_float(db);
    }

    return coef;
}

#if defined(CODEC_ADC_DC_FILTER_FACTOR)
void hal_codec_vad_enable_adc_dc_filter(enum AUD_CHANNEL_MAP_T map, uint32_t enable)
{
    if (dig_ana_mic_sel) {
        if (enable) {
            aonvad->REG_230 = SET_BITFIELD(aonvad->REG_230, CODEC_CODEC_ADC_UDC_CH0, CODEC_PDM_DC_FILTER_FACTOR) & ~CODEC_CODEC_ADC_DCF_BYPASS_CH0;
        } else {
            aonvad->REG_230 |= CODEC_CODEC_ADC_DCF_BYPASS_CH0;
        }
    } else {
        if (enable) {
            aonvad->REG_1F0 = SET_BITFIELD(aonvad->REG_1F0, CODEC_CODEC_SARADC_COEF_UDC, CODEC_SARADC_DC_FILTER_FACTOR) & ~CODEC_CODEC_SARADC_DCF_BYPASS;
        } else {
            aonvad->REG_1F0 |= CODEC_CODEC_SARADC_DCF_BYPASS;
        }
    }
}
#endif

static void hal_codec_vad_set_adc_gain_value(enum AUD_CHANNEL_MAP_T map, uint32_t val)
{
    if (dig_ana_mic_sel) {
        aonvad->REG_22C = SET_BITFIELD(aonvad->REG_22C, CODEC_CODEC_ADC_GAIN_CH0, val);
        aonvad->REG_22C &= ~CODEC_CODEC_ADC_GAIN_UPDATE_CH0;
        hal_codec_vad_reg_update_delay();
        aonvad->REG_22C |= CODEC_CODEC_ADC_GAIN_UPDATE_CH0;
    } else {
        aonvad->REG_220 = SET_BITFIELD(aonvad->REG_220, CODEC_CODEC_SARADC_GAIN, val);
        aonvad->REG_220 &= ~CODEC_CODEC_SARADC_GAIN_UPDATE;
        hal_codec_vad_reg_update_delay();
        aonvad->REG_220 |= CODEC_CODEC_SARADC_GAIN_UPDATE;
    }
}

static void hal_codec_vad_set_dig_adc_gain(enum AUD_CHANNEL_MAP_T map, CODEC_ADC_VOL_T gain)
{
    uint32_t val;
    float coef;
    bool mute;
    int i;
    int32_t s_val;

    for (i = 0; i < NORMAL_ADC_CH_NUM; i++) {
        if (map & (1 << i)) {
            digadc_gain[i] = gain;
        }
    }

    mute = codec_adc_mute;

    if (mute) {
        val = 0;
    } else {
        if (map) {
            coef = db_to_amplitude_ratio(gain);
            // Gain format: 8.12
            s_val = (int32_t)(coef * (1 << 12));
            val = __SSAT(s_val, 20);
        } else {
            val = 0;
        }
    }

    hal_codec_vad_set_adc_gain_value(map, val);
}

static void hal_codec_vad_restore_dig_adc_gain(void)
{
    int i;

    for (i = 0; i < NORMAL_ADC_CH_NUM; i++) {
        hal_codec_vad_set_dig_adc_gain((1 << i), digadc_gain[i]);
    }
}

static void POSSIBLY_UNUSED hal_codec_vad_get_adc_gain(enum AUD_CHANNEL_MAP_T map, float *gain)
{
    struct ADC_GAIN_T {
        int32_t v : 20;
    };

    struct ADC_GAIN_T adc_val;

    if (map & AUD_CHANNEL_MAP_CH0) {
        adc_val.v = GET_BITFIELD(aonvad->REG_084, CODEC_CODEC_ADC_GAIN_CH0);
    } else {
        adc_val.v = 0;
    }

    *gain = adc_val.v;
    // Gain format: 8.12
    *gain /= (1 << 12);
}

void hal_codec_vad_adc_mute(bool mute)
{
    codec_adc_mute = mute;

    if (mute) {
        hal_codec_vad_set_adc_gain_value(NORMAL_ADC_MAP, 0);
    } else {
        hal_codec_vad_restore_dig_adc_gain();
    }
}

int hal_codec_vad_set_chan_vol(enum AUD_STREAM_T stream, enum AUD_CHANNEL_MAP_T ch_map, uint8_t vol)
{
    if (stream == AUD_STREAM_CAPTURE) {
#ifdef SINGLE_CODEC_ADC_VOL
        ASSERT(false, "%s: Cannot set cap chan vol with SINGLE_CODEC_ADC_VOL", __func__);
#else
        uint8_t mic_ch, adc_ch;
        enum AUD_CHANNEL_MAP_T map;
        CODEC_ADC_VOL_T adc_gain_db;

        adc_gain_db = hal_codec_get_adc_volume(vol);
        map = ch_map;
        while (map) {
            mic_ch = get_lsb_pos(map);
            map &= ~(1 << mic_ch);
            adc_ch = hal_codec_vad_get_adc_chan(1 << mic_ch);
            ASSERT(adc_ch < NORMAL_ADC_CH_NUM, "%s: Bad cap ch_map=0x%X (ch=%u)", __func__, ch_map, mic_ch);
            hal_codec_vad_set_dig_adc_gain((1 << adc_ch), adc_gain_db);
        }
#endif
    }

    return 0;
}

static int hal_codec_vad_set_adc_down(enum AUD_CHANNEL_MAP_T map, uint32_t val)
{
    uint32_t sel = 0;

    if (val == 3) {
        sel = 0;
    } else if (val == 6) {
        sel = 1;
    } else if (val == 1) {
        sel = 2;
    } else {
        ASSERT(false, "%s: Invalid adc down: %u", __FUNCTION__, val);
    }
    if (map & AUD_CHANNEL_MAP_CH0) {
        aonvad->REG_22C = SET_BITFIELD(aonvad->REG_22C, CODEC_CODEC_ADC_DOWN_SEL_CH0, sel);
    }
    return 0;
}

static int hal_codec_vad_set_adc_hbf_bypass_cnt(enum AUD_CHANNEL_MAP_T map, uint32_t cnt)
{
    uint32_t bypass = 0;
    uint32_t bypass_mask = CODEC_CODEC_ADC_HBF1_BYPASS_CH0 | CODEC_CODEC_ADC_HBF2_BYPASS_CH0 | CODEC_CODEC_ADC_HBF3_BYPASS_CH0;

    if (cnt == 0) {
    } else if (cnt == 1) {
        bypass = CODEC_CODEC_ADC_HBF3_BYPASS_CH0;
    } else if (cnt == 2) {
        bypass = CODEC_CODEC_ADC_HBF2_BYPASS_CH0 | CODEC_CODEC_ADC_HBF3_BYPASS_CH0;
    } else if (cnt == 3) {
        bypass = CODEC_CODEC_ADC_HBF1_BYPASS_CH0 | CODEC_CODEC_ADC_HBF2_BYPASS_CH0 | CODEC_CODEC_ADC_HBF3_BYPASS_CH0;
    } else {
        ASSERT(false, "%s: Invalid bypass cnt: %u", __FUNCTION__, cnt);
    }
    if (map & AUD_CHANNEL_MAP_CH0) {
        aonvad->REG_22C = (aonvad->REG_22C & ~bypass_mask) | bypass;
    }
    return 0;
}

static int hal_codec_vad_set_saradc_down(uint32_t val)
{
    uint32_t down_sel = 0xff;
    // DOWN_SEL_SARADC anainf sar_clk_out 0:/3 1:/4 2:/6 3:/8 4:/12 5:/16 6:/24 7:/32 else:bypass
    uint32_t sel[] = {3, 4, 6, 8, 12, 16, 24, 32, 1};

    for (int i = 0; i < ARRAY_SIZE(sel); i++) {
        down_sel = sel[i] == val ? i : down_sel;
    }
    ASSERT(down_sel != 0xff, "%s: Invalid adc down: %u", __FUNCTION__, val);

    aonvad->REG_220 = SET_BITFIELD(aonvad->REG_220, CODEC_CODEC_DOWN_SEL_SARADC, down_sel);

    return 0;
}

static int hal_codec_vad_set_saradc_hbf_bypass_cnt(uint32_t cnt)
{

    // SR_SEL_SARADC 0:hbf3 1:hbf2 2:hbf1 3:3_6_down else:en_saradc_out
    uint32_t val;
    if (cnt == 0) {
        val = 4;
    } else if (cnt == 1) {
        val = 0;
    } else if (cnt == 2) {
        val = 1;
    } else if (cnt == 3) {
        val = 2;
    } else {
        val = 3;
    }
    aonvad->REG_1F0 = SET_BITFIELD(aonvad->REG_1F0, CODEC_CODEC_SR_SEL_SARADC, val);
    return 0;
}

static void hal_codec_vad_set_saradc_coefs(uint8_t filter_num, const struct SARADC_IIR_COEFS_T *coef)
{
    const int32_t coef_vals[SARADC_IIR_COEF_TOTAL_NUM] = {
        coef[0].b0, coef[0].b1, coef[0].b2, coef[0].a1, coef[0].a2,
        coef[1].b0, coef[1].b1, coef[1].b2, coef[1].a1, coef[1].a2
    };

    aonvad->REG_1F0 = SET_BITFIELD(aonvad->REG_1F0, CODEC_CODEC_SARADC_INN_IIR_CNT, filter_num);

    for (int i = 0; i < SARADC_IIR_COEF_TOTAL_NUM; i++) {
        *(&aonvad->REG_1F4 + i) = SET_BITFIELD(*(&aonvad->REG_1F4 + i), CODEC_CODEC_SARADC_COEF0_B0, coef_vals[i]);
    }
}

int hal_codec_vad_setup_stream(enum HAL_CODEC_ID_T id, enum AUD_STREAM_T stream, const struct HAL_CODEC_CONFIG_T *cfg)
{
    int i;
    enum AUD_SAMPRATE_T sample_rate;
    POSSIBLY_UNUSED uint32_t mask, val;

    if (stream == AUD_STREAM_CAPTURE) {
        enum AUD_CHANNEL_MAP_T mic_map;
        uint8_t cnt;
        uint8_t ch_idx;
        uint32_t cfg_set_mask;
        uint32_t cfg_clr_mask;
        bool alloc_adc = false;

        mic_map = 0;
        if ((HAL_CODEC_CONFIG_CHANNEL_MAP | HAL_CODEC_CONFIG_CHANNEL_NUM) & cfg->set_flag) {
            codec_adc_ch_map = 0;
            codec_mic_ch_map = 0;
            mic_map = cfg->channel_map;
            alloc_adc = true;
        }

        if (alloc_adc) {
            codec_mic_ch_map = mic_map;

            if (mic_map & AUD_CHANNEL_MAP_CH5) {
                codec_adc_ch_map |= AUD_CHANNEL_MAP_CH0;
                mic_map &= ~AUD_CHANNEL_MAP_CH5;

                // sel ana mic
                aonvad->REG_1F0 &= ~CODEC_DIG_ANA_MIC_SEL;
                dig_ana_mic_sel = false;
            } else if (mic_map & AUD_CHANNEL_MAP_DIGMIC_ALL) {
                codec_adc_ch_map |= AUD_CHANNEL_MAP_CH0;
                mic_map &= ~AUD_CHANNEL_MAP_DIGMIC_ALL;

                aonvad->REG_234 |= CODEC_CODEC_PDM_ADC_SEL_CH0;
                // sel dig mic
                aonvad->REG_1F0 |= CODEC_DIG_ANA_MIC_SEL;
                dig_ana_mic_sel = true;
            }

            hal_cmu_vad_clk_ch_sel(dig_ana_mic_sel);

#if defined(CODEC_ADC_DC_FILTER_FACTOR)
            if (codec_adc_ch_map) {
                hal_codec_vad_enable_adc_dc_filter(codec_adc_ch_map, true);
            }
#endif

            ASSERT(mic_map == 0, "%s: Bad cap chan map: 0x%X", __func__, mic_map);
        }

        if (HAL_CODEC_CONFIG_BITS & cfg->set_flag) {
            cfg_set_mask = 0;
            cfg_clr_mask = CODEC_MODE_16BIT_ADC | CODEC_MODE_24BIT_ADC | CODEC_MODE_32BIT_ADC;
            if (cfg->bits == AUD_BITS_16) {
                cfg_set_mask |= CODEC_MODE_16BIT_ADC;
            } else if (cfg->bits == AUD_BITS_24) {
                cfg_set_mask |= CODEC_MODE_24BIT_ADC;
            } else if (cfg->bits == AUD_BITS_32) {
                cfg_set_mask |= CODEC_MODE_32BIT_ADC;
            } else {
                ASSERT(false, "%s: Bad cap bits: %d", __func__, cfg->bits);
            }
            aonvad->REG_1EC = (aonvad->REG_1EC & ~cfg_clr_mask) | cfg_set_mask;
        }

        cnt = 0;
        for (i = 0; i < MAX_ADC_CH_NUM; i++) {
            if (codec_adc_ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
                cnt++;
            }
        }
        ASSERT(cnt == cfg->channel_num, "%s: Invalid capture stream chan cfg: mic_map=0x%X adc_map=0x%X num=%u",
            __func__, codec_mic_ch_map, codec_adc_ch_map, cfg->channel_num);

        if (HAL_CODEC_CONFIG_SAMPLE_RATE & cfg->set_flag) {
            sample_rate = cfg->sample_rate;

            if (dig_ana_mic_sel) {
                for(i = 0; i < ARRAY_SIZE(codec_adc_sample_rate); i++) {
                    if(codec_adc_sample_rate[i].sample_rate == sample_rate) {
                        break;
                    }
                }

                ASSERT(i < ARRAY_SIZE(codec_adc_sample_rate), "%s: Invalid capture sample rate: %d", __func__, sample_rate);

                TRACE(2,"[%s] capture sample_rate=%d", __func__, sample_rate);

                hal_codec_vad_set_adc_down(codec_adc_ch_map, codec_adc_sample_rate[i].adc_down);
                hal_codec_vad_set_adc_hbf_bypass_cnt(codec_adc_ch_map, codec_adc_sample_rate[i].bypass_cnt);
            } else {
                for(i = 0; i < ARRAY_SIZE(codec_saradc_sample_rate); i++) {
                    if(codec_saradc_sample_rate[i].sample_rate == sample_rate) {
                        break;
                    }
                }

                hal_codec_vad_set_saradc_down(codec_saradc_sample_rate[i].adc_down);
                hal_codec_vad_set_saradc_hbf_bypass_cnt(codec_saradc_sample_rate[i].bypass_cnt);
                hal_codec_vad_set_saradc_coefs(codec_saradc_sample_rate[i].filter_num, codec_saradc_sample_rate[i].filters);

/*
                // sign of saradc sample
                aonvad->REG_1F0 |= CODEC_CODEC_SARADC_IN_SIGNED;
                aonvad->REG_224 = CODEC_CODEC_SARADC_DC_DIN(0x7c00);
                aonvad->REG_224 |= CODEC_CODEC_SARADC_DC_UPDATE;
 */
                aonvad->REG_224 = CODEC_CODEC_SARADC_DC_DIN(0x17bde);
                aonvad->REG_224 |= CODEC_CODEC_SARADC_DC_UPDATE;
            }

            // CODEC_CODEC_WAKEUP_THRESHOLD should not set 0
            uint32_t fifo_max_ms = VAD_WAKEUP_THRESHOLD_MAX * 1000 / sample_rate;
            uint32_t fifo_cur_ms = VAD_WAKEUP_THRESHOLD * 1000 / sample_rate;
            uint32_t wkup_thres;
            if (fifo_cur_ms > (fifo_max_ms - VAD_SYS_WKAEUP_MS)) {
                wkup_thres = (fifo_max_ms - VAD_SYS_WKAEUP_MS) * sample_rate / 1000;
                TRACE(0, "WARNING!! VAD THRESH MAX = %d", wkup_thres);
            } else {
                wkup_thres = VAD_WAKEUP_THRESHOLD;
            }
            aonvad->REG_1E4 = SET_BITFIELD(aonvad->REG_1E4, CODEC_CODEC_WAKEUP_THRESHOLD, wkup_thres);
        }

#if !(defined(FIXED_CODEC_ADC_VOL) && defined(SINGLE_CODEC_ADC_VOL))
        if (HAL_CODEC_CONFIG_VOL & cfg->set_flag) {
#ifdef SINGLE_CODEC_ADC_VOL
            CODEC_ADC_VOL_T adc_gain_db;
            adc_gain_db = hal_codec_get_adc_volume(cfg->vol);
            hal_codec_vad_set_dig_adc_gain(NORMAL_ADC_MAP, adc_gain_db);
#else // !SINGLE_CODEC_ADC_VOL
            uint32_t vol;

            mic_map = codec_mic_ch_map;
            while (mic_map) {
                ch_idx = get_lsb_pos(mic_map);
                mic_map &= ~(1 << ch_idx);
                vol = hal_codec_get_mic_chan_volume_level(1 << ch_idx);
                hal_codec_vad_set_chan_vol(AUD_STREAM_CAPTURE, (1 << ch_idx), vol);
            }
#endif // !SINGLE_CODEC_ADC_VOL
        }
#endif
    }

    return 0;
}

static uint32_t POSSIBLY_UNUSED hal_codec_vad_get_adc_chan(enum AUD_CHANNEL_MAP_T mic_map)
{
    uint8_t adc_ch;

    adc_ch = MAX_ADC_CH_NUM;

    if (mic_map & AUD_CHANNEL_MAP_CH5) {
        adc_ch = 0;
    } else if (mic_map & AUD_CHANNEL_MAP_DIGMIC_ALL) {
        adc_ch = 0;
    }
    return adc_ch;
}

int hal_codec_vad_config_digmic_phase(uint8_t phase)
{
#ifdef ANC_PROD_TEST
    codec_digmic_phase = phase;
#endif
    return 0;
}

void hal_vad_wkup_irq_clr(void)
{
    codecvad->REG_00C = CODEC_CODEC_VAD_CPU_WAKEUP;
}

static void hal_codec_vad_irq_en(bool en)
{
    if (en) {
        aonvad->REG_1E8 |= CODEC_CODEC_VAD_CPU_WAKEUP_MSK;
    } else {
        aonvad->REG_1E8 &= ~CODEC_CODEC_VAD_CPU_WAKEUP_MSK;
    }
}

void hal_codec_vad_fa_clr(bool vad_pd)
{
    hal_vad_wkup_irq_clr();
    hal_codec_vad_reg_update_delay();
    hal_codec_vad_irq_en(true);

    if (!dig_ana_mic_sel && vad_pd) {
#ifdef VOICE_DETECTOR_EN
        analog_aud_vad_clr();
#endif
#ifndef VAD_PSC_ON
        hal_psc_vad_auto_power_down();
#endif
    }
}

static HAL_CODEC_IRQ_CALLBACK vad_trigger_callback = NULL;
static void hal_codec_vad_isr(uint32_t irq_status)
{
    if ((irq_status & CODEC_CODEC_VAD_CPU_WAKEUP) == 0) {
        return;
    }

    TRACE(2,"%s VAD CPU WAKEUP = %d", __func__, !!(irq_status & CODEC_CODEC_VAD_CPU_WAKEUP));
    hal_codec_vad_irq_en(false);

    if (vad_trigger_callback) {
        vad_trigger_callback(0);
    }
}

static void hal_vad_general_irq_handler(void)
{
    uint32_t status;

    status = codecvad->REG_00C;
    // clear irq msk
    // codecvad->REG_00C = status;

    for (int i = 0; i < CODEC_IRQ_TYPE_QTY; i++) {
        if (codec_irq_callback[i]) {
            codec_irq_callback[i](status);
        }
    }
}

POSSIBLY_UNUSED
static void hal_codec_set_irq_handler(enum CODEC_IRQ_TYPE_T type, HAL_CODEC_IRQ_CALLBACK cb)
{
    uint32_t lock;

    ASSERT(type < CODEC_IRQ_TYPE_QTY, "%s: Bad type=%d", __func__, type);

    lock = int_lock();

    codec_irq_callback[type] = cb;

    if (cb) {
        if (codec_irq_map == 0) {
            NVIC_SetVector(VAD_IRQn, (uint32_t)hal_vad_general_irq_handler);
            NVIC_SetPriority(VAD_IRQn, IRQ_PRIORITY_NORMAL);
            NVIC_ClearPendingIRQ(VAD_IRQn);
            NVIC_EnableIRQ(VAD_IRQn);
        }
        codec_irq_map |= (1 << type);
    } else {
        codec_irq_map &= ~(1 << type);
        if (codec_irq_map == 0) {
            NVIC_DisableIRQ(VAD_IRQn);
            NVIC_ClearPendingIRQ(VAD_IRQn);
        }
    }
    int_unlock(lock);
}

void hal_vad_set_vad_trigger_callback(HAL_CODEC_IRQ_CALLBACK callback)
{
    uint32_t lock;

    vad_trigger_callback = callback;

    lock = int_lock();
    if (callback) {
        hal_codec_vad_irq_en(true);
        hal_codec_set_irq_handler(CODEC_IRQ_TYPE_VAD, hal_codec_vad_isr);
    } else {
        hal_codec_set_irq_handler(CODEC_IRQ_TYPE_VAD, NULL);
        hal_codec_vad_irq_en(false);
    }
    int_unlock(lock);
}
