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
#ifdef CHIP_SUBSYS_BTH
#include "plat_addr_map.h"
#include "analog.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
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

// Recudce 0.57dB in 100Hz@16kHz SampleRate
#ifdef VAD_USE_SAR_ADC
#define CODEC_ADC_DC_FILTER_FACTOR          (6)
#endif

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

#define MAX_DIG_MIC_CH_NUM                  6

#define NORMAL_ADC_CH_NUM                   1

#define MAX_ADC_CH_NUM                      (NORMAL_ADC_CH_NUM)

#define NORMAL_MIC_MAP                      (AUD_CHANNEL_MAP_DIGMIC_CH0)

#define NORMAL_ADC_MAP                      (AUD_CHANNEL_MAP_CH0)

#define VALID_MIC_MAP                       (NORMAL_MIC_MAP)
#define VALID_ADC_MAP                       (NORMAL_ADC_MAP)

#define RSTN_ADC_FREE_RUNNING_CLK           CODEC_SOFT_RSTN_ADC(1 << (MAX_ADC_CH_NUM + 1))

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

const CODEC_ADC_VOL_T WEAK codec_adc_vol[TGT_ADC_VOL_LEVEL_QTY] = {
    -99, 0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28,
};

static struct CODEC_VAD_T * const vad = (struct CODEC_VAD_T *)CODEC_VAD_BASE;

static bool codec_init = false;
static bool codec_opened = false;

static bool codec_adc_mute;

static CODEC_ADC_VOL_T digadc_gain[NORMAL_ADC_CH_NUM];

static enum AUD_CHANNEL_MAP_T codec_adc_ch_map;
static enum AUD_CHANNEL_MAP_T codec_mic_ch_map;

static uint8_t codec_digmic_phase = CODEC_DIGMIC_PHASE;

enum CODEC_ADC_USER_MAP_T {
    CODEC_ADC_USER_STREAM,
    CODEC_ADC_USER_VAD,

    CODEC_ADC_USER_QTY,
};

static enum CODEC_ADC_USER_MAP_T codec_adc_user_map[MAX_ADC_CH_NUM];

#ifdef VOICE_DETECTOR_EN
#ifdef CODEC_VAD_CFG_BUF_SIZE
#define CODEC_VAD_BUF_SIZE    CODEC_VAD_CFG_BUF_SIZE // 0x20000
#else
#define CODEC_VAD_BUF_SIZE    0
#endif
#define CODEC_VAD_BUF_ADDR    (CODEC_VAD_RAM_BASE + CODEC_VAD_MAX_BUF_SIZE - CODEC_VAD_BUF_SIZE)
static enum AUD_CHANNEL_MAP_T vad_mic_ch;
static enum AUD_VAD_TYPE_T vad_type;
static bool vad_enabled;
static bool ana_vad_trig;
static uint8_t stream_started;
static uint8_t vad_adc_down;
static uint8_t vad_byte_cunt;
static uint8_t codec_adc_down;
static enum AUD_BITS_T vad_adc_bits;
static enum AUD_BITS_T codec_adc_bits;
static AUD_VAD_CALLBACK vad_handler;
static uint32_t vad_data_cnt;
static uint32_t vad_addr_cnt;
#endif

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

    analog_aud_pll_open(ANA_AUD_PLL_USER_CODEC);

    if (!codec_init) {
#ifdef VOICE_DETECTOR_EN
        vad_mic_ch = hal_codec_vad_get_input_path_cfg(AUD_INPUT_PATH_VADMIC) & AUD_CHANNEL_MAP_NORMAL_ALL;
        ASSERT((vad_mic_ch & NORMAL_MIC_MAP) && ((vad_mic_ch & (vad_mic_ch - 1)) == 0),
            "Bad vad mic ch: 0x%X", vad_mic_ch);
#endif
        codec_init = true;
    }

    hal_cmu_clock_set_mode(HAL_CMU_MOD_O_VAD, HAL_CMU_CLK_MANUAL);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_VAD);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_VAD);

    codec_opened = true;

    vad->REG_000 = 0;
    vad->REG_004 = ~0UL;
    hal_codec_vad_reg_update_delay();
    vad->REG_004 = 0;
    vad->REG_000 |= CODEC_CODEC_IF_EN;

    if (first_open) {
        // Enable ADC zero-crossing gain adjustment
        // vad->REG_084 |= CODEC_CODEC_ADC_GAIN_SEL_CH0;
        vad->REG_084 |= CODEC_CODEC_ADC_GAIN_UPDATE_CH0;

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
    vad->REG_000 = 0;

    codec_opened = false;

    // NEVER reset or power down CODEC registers, for the CODEC driver expects that last configurations
    // still exist in the next stream setup
    // hal_cmu_codec_clock_disable();

    hal_cmu_reset_set(HAL_CMU_MOD_O_VAD);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_VAD);

    analog_aud_pll_close(ANA_AUD_PLL_USER_CODEC);

    return 0;
}

void hal_codec_vad_crash_mute(void)
{
}

int hal_codec_vad_start_stream(enum HAL_CODEC_ID_T id, enum AUD_STREAM_T stream)
{
    if (stream == AUD_STREAM_CAPTURE) {
        if (codec_adc_user_map[0]) {
            vad->REG_080 |= CODEC_CODEC_ADC_EN;
        }
    }

    return 0;
}

int hal_codec_vad_stop_stream(enum HAL_CODEC_ID_T id, enum AUD_STREAM_T stream)
{
    if (stream == AUD_STREAM_CAPTURE) {
        if (!codec_adc_user_map[0]) {
            vad->REG_080 &= ~CODEC_CODEC_ADC_EN;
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
    vad->REG_090 = SET_BITFIELD(vad->REG_090, CODEC_CODEC_PDM_CAP_PHASE_CH0, codec_digmic_phase);
    vad->REG_090 = SET_BITFIELD(vad->REG_090, CODEC_CODEC_PDM_RATE_SEL, rate_sel);
    vad->REG_090 |= CODEC_CODEC_PDM_RATE_SEL_UPDATE;
    vad->REG_090 |= CODEC_CODEC_PDM_ENABLE;

    hal_iomux_set_vad_dig_mic(line_map);
}

static void hal_codec_vad_disable_dig_mic(void)
{
    vad->REG_090 &= ~CODEC_CODEC_PDM_ENABLE;
}

int hal_codec_vad_start_interface(enum HAL_CODEC_ID_T id, enum AUD_STREAM_T stream, int dma)
{
    uint32_t fifo_flush = 0;

    if (stream == AUD_STREAM_CAPTURE) {
#ifdef VOICE_DETECTOR_EN
        if (vad_type == AUD_VAD_TYPE_MIX || vad_type == AUD_VAD_TYPE_DIG) {
            ASSERT(vad_adc_bits == codec_adc_bits, "%s: Cap bits conflict: vad=%d codec=%d", __func__, vad_adc_bits, codec_adc_bits);
            ASSERT(vad_adc_down == codec_adc_down, "%s: Adc down conflict: vad=%d codec=%d", __func__, vad_adc_down, codec_adc_down);
            // Stop vad buffering
            hal_codec_vad_vad_stop();
        }
#endif
        if (codec_mic_ch_map & AUD_CHANNEL_MAP_DIGMIC_ALL) {
            hal_codec_vad_enable_dig_mic(codec_mic_ch_map);
        }
        for (int i = 0; i < MAX_ADC_CH_NUM; i++) {
            if (codec_adc_ch_map & (AUD_CHANNEL_MAP_CH0 << i)) {
                if ((vad->REG_080 & (CODEC_CODEC_ADC_EN_CH0 << i)) == 0) {
                    if (codec_adc_user_map[i] == 0) {
                        vad->REG_080 |= (CODEC_CODEC_ADC_EN_CH0 << i);
                    }
                    codec_adc_user_map[i] |= (1<<CODEC_ADC_USER_STREAM);
                }
                vad->REG_000 |= (CODEC_ADC_ENABLE_CH0 << i);
            }
        }
        fifo_flush = CODEC_RX_FIFO_FLUSH_CH0;
        vad->REG_004 |= fifo_flush;
        hal_codec_vad_reg_update_delay();
        vad->REG_004 &= ~fifo_flush;
        if (dma) {
            vad->REG_004 = SET_BITFIELD(vad->REG_004, CODEC_CODEC_RX_THRESHOLD, HAL_CODEC_RX_FIFO_TRIGGER_LEVEL);
            vad->REG_000 |= CODEC_DMACTRL_RX;
        }
        vad->REG_000 |= CODEC_ADC_ENABLE;
    }

    return 0;
}

int hal_codec_vad_stop_interface(enum HAL_CODEC_ID_T id, enum AUD_STREAM_T stream)
{
    uint32_t fifo_flush = 0;

    if (stream == AUD_STREAM_CAPTURE) {
        vad->REG_000 &= ~(CODEC_ADC_ENABLE | CODEC_ADC_ENABLE_CH0);
        vad->REG_000 &= ~CODEC_DMACTRL_RX;
        for (int i = 0; i < MAX_ADC_CH_NUM; i++) {
            if (i < NORMAL_ADC_CH_NUM &&
                    (codec_adc_ch_map & (AUD_CHANNEL_MAP_CH0 << i)) == 0) {

                codec_adc_user_map[i] &= (~(1<<CODEC_ADC_USER_STREAM));
                if (codec_adc_user_map[i] == 0) {
                    vad->REG_080 &= ~(CODEC_CODEC_ADC_EN_CH0 << i);
                }
            }
        }
        if (codec_mic_ch_map & AUD_CHANNEL_MAP_DIGMIC_ALL) {
            hal_codec_vad_disable_dig_mic();
        }
        fifo_flush = CODEC_RX_FIFO_FLUSH_CH0;
        vad->REG_004 |= fifo_flush;
        hal_codec_vad_reg_update_delay();
        vad->REG_004 &= ~fifo_flush;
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
    if (map & AUD_CHANNEL_MAP_CH0) {
        if (enable) {
            vad->REG_08C = SET_BITFIELD(vad->REG_08C, CODEC_CODEC_ADC_UDC_CH0, CODEC_ADC_DC_FILTER_FACTOR) & ~CODEC_CODEC_ADC_DCF_BYPASS_CH0;
        } else {
            vad->REG_08C |= CODEC_CODEC_ADC_DCF_BYPASS_CH0;
        }
    }
}
#endif

static void hal_codec_vad_set_adc_gain_value(enum AUD_CHANNEL_MAP_T map, uint32_t val)
{
    if (map & AUD_CHANNEL_MAP_CH0) {
        vad->REG_084 = SET_BITFIELD(vad->REG_084, CODEC_CODEC_ADC_GAIN_CH0, val);
        vad->REG_084 &= ~CODEC_CODEC_ADC_GAIN_UPDATE_CH0;
        hal_codec_vad_reg_update_delay();
        vad->REG_084 |= CODEC_CODEC_ADC_GAIN_UPDATE_CH0;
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
#ifdef VAD_USE_SAR_ADC
        // sar adc hack 6db gain
            gain += 6;
#endif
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
        adc_val.v = GET_BITFIELD(vad->REG_084, CODEC_CODEC_ADC_GAIN_CH0);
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
        vad->REG_084 = SET_BITFIELD(vad->REG_084, CODEC_CODEC_ADC_DOWN_SEL_CH0, sel);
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
        vad->REG_084 = (vad->REG_084 & ~bypass_mask) | bypass;
    }
    return 0;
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
            if (mic_map & AUD_CHANNEL_MAP_CH1) {
                mic_map = (mic_map & ~AUD_CHANNEL_MAP_CH1) | AUD_CHANNEL_MAP_DIGMIC_CH4;
            }
            codec_mic_ch_map = mic_map;

            if (mic_map & AUD_CHANNEL_MAP_DIGMIC_ALL) {
                codec_adc_ch_map |= AUD_CHANNEL_MAP_CH0;
                ch_idx = get_lsb_pos(mic_map);
                mic_map &= ~(1 << ch_idx);

                vad->REG_090 |= CODEC_CODEC_PDM_ADC_SEL_CH0;
            }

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
            vad->REG_040 = (vad->REG_040 & ~cfg_clr_mask) | cfg_set_mask;
#ifdef VOICE_DETECTOR_EN
            codec_adc_bits = cfg->bits;
#endif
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

            for(i = 0; i < ARRAY_SIZE(codec_adc_sample_rate); i++) {
                if(codec_adc_sample_rate[i].sample_rate == sample_rate) {
                    break;
                }
            }
            ASSERT(i < ARRAY_SIZE(codec_adc_sample_rate), "%s: Invalid capture sample rate: %d", __func__, sample_rate);

            TRACE(2,"[%s] capture sample_rate=%d", __func__, sample_rate);

            hal_codec_vad_set_adc_down(codec_adc_ch_map, codec_adc_sample_rate[i].adc_down);
            hal_codec_vad_set_adc_hbf_bypass_cnt(codec_adc_ch_map, codec_adc_sample_rate[i].bypass_cnt);
#ifdef VOICE_DETECTOR_EN
            codec_adc_down = codec_adc_sample_rate[i].adc_down;
#endif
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

    if (mic_map & AUD_CHANNEL_MAP_CH4) {
        adc_ch = 0;
    } else if (mic_map & AUD_CHANNEL_MAP_DIGMIC_ALL) {
        adc_ch = 0;
    } else if (mic_map & AUD_CHANNEL_MAP_CH5) {
        adc_ch = 1;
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

#endif
