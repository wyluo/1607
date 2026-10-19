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
#include EXTPMU_SPECIFIC_HDR(reg_analog1810p)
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

#ifndef LINEIN_ADC_GAIN_DB
#define LINEIN_ADC_GAIN_DB                  0
#endif

#ifndef CFG_HW_AUD_MICKEY_DEV
#define CFG_HW_AUD_MICKEY_DEV               (AUD_VMIC_MAP_VMIC1)
#endif

#ifndef ANC_VMIC_CFG
#define ANC_VMIC_CFG                        (AUD_VMIC_MAP_VMIC1)
#endif

#define SAR_RESERVE_BIT0                RESERVED_ANA_15_0(1 << 0)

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

static enum ANA_CODEC_USER_T POSSIBLY_UNUSED adc_map[MAX_ANA1810P_MIC_CH_NUM];
static enum ANA_CODEC_USER_T vmic_map[MAX_VMIC_CH_NUM];
static enum ANA_CODEC_USER_T adda_common_map;
static enum ANA_CODEC_USER_T vcodec_map;

#if defined (VOICE_DETECTOR_SENS_EN) || defined (VOICE_DETECTOR_EN)
#error "The best1605 sensor don`t have VAD or CODEC!"
#endif

static bool rpcsvr_osc_enable = false;
#ifdef VAD_USE_SAR_ADC
static enum ANA_CODEC_USER_T sar_adc_map = 0;
#endif

static bool rc_osc_en;
static bool codec_osc_en;

static void analogext_pu_osc(int enable)
{
    uint16_t val;
    uint32_t lock;

    lock = int_lock();
    rc_osc_en = !!enable;
    if (!codec_osc_en) {
        pmu_sar_read(ANA_REG_06, &val);
        if (enable) {
            val |= REG_PU_OSC;
        } else {
            val &= ~REG_PU_OSC;
        }
        pmu_sar_write(ANA_REG_06, val);
    }
    int_unlock(lock);
}

static void analogext_aud_osc_clk_enable(bool enable)
{

}

static void POSSIBLY_UNUSED analogext_codec_enable_bias_lp(bool en)
{
    uint16_t val;
    pmu_sar_read(ANA_REG_02, &val);
    if (en) {
        val |= REG_CODEC_EN_BIAS_LP;
    } else {
        val &= ~REG_CODEC_EN_BIAS_LP;
    }
    pmu_sar_write(ANA_REG_02, val);
}

#ifdef RC48M_ENABLE
static void analogext_rc48m_enable(void)
{
}
#endif

#ifdef VAD_USE_SAR_ADC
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
            pmu_sar_read(ANA_REG_02, &val);
            val = SET_BITFIELD(val, REG_CODEC_BIAS_IBSEL_LP_RSEL, 3);
            pmu_sar_write(ANA_REG_02, val);

            // enable clock
            pmu_sar_read(ANA_REG_03, &val);
            val |= REG_CLKMUX_RSTN;
            pmu_sar_write(ANA_REG_03, val);

            pmu_sar_read(ANA_REG_05, &val);
            val |= REG_EN_CLKADC;
            pmu_sar_write(ANA_REG_05, val);

            val = REG_CLK_SAR_INT_BYPASS | REG_CLK_SAR_SEL_PDM | REG_SOFT_RESETN_PDM | REG_CLK_PDM_EN
                    | REG_CLK_SARADC_ANA_SEL | REG_SOFT_RESETN_SAR | REG_CLK_6M_SAR_EN | REG_CLK_6M_CODEC_SAR_EN;
            pmu_sar_write(ANA_REG_10, val);

            pmu_sar_read(ANA_REG_32, &val);
            val |= REG_SAR_DIFF_EN_IN_DR | REG_SAR_DIFF_EN_IN_REG;
            pmu_sar_write(ANA_REG_32, val);

            pmu_sar_read(ANA_REG_0B, &val);
            val |= SAR_RESERVE_BIT0;
            pmu_sar_write(ANA_REG_0B, val);

            val = SAR_CONV_DONE_INV | REG_SAR_CLK_INT_DIV(1) | REG_SAR_OFFSET_CALI_CNT(2)
                | REG_SAR_RESULT_SEL | REG_SAR_ADC_ON;
            pmu_sar_write(ANA_REG_40, val);

            val = 0;
            pmu_sar_write(ANA_REG_33, val);

#define SAR_ADC_CLK_DIV (6)
            val = REG_SAR_CLK_SEL(3) | REG_SAR_CLK_OUT_DIV(SAR_ADC_CLK_DIV);
            pmu_sar_write(ANA_REG_43, val);

            pmu_sar_read(ANA_REG_34, &val);
            val |= REG_SAR_PU_AVDD18;
            pmu_sar_write(ANA_REG_34, val);

            val = REG_DET_EN | PU_OSC_SAR | REG_SAR_PU_REG | REG_SAR_PU_DR
                | REG_SAR_PU_VREF_IN | REG_SAR_PU_VREF_REG | REG_SAR_PU_VREF_DR;
            pmu_sar_write(ANA_REG_44, val);

            val = REG_SAR_CLK_EN | REG_SAR_EN_PREAMP | REG_SAR_CLK_TRIM(2);
            pmu_sar_write(ANA_REG_41, val);

            val = REG_PGA_IBIT_IN2(1) | REG_PGA_EN | REG_PGA_CFB_SEL(0xf) | REG_PGA_CC_SEL;
            pmu_sar_write(ANA_REG_16, val);

            pmu_sar_read(ANA_REG_32, &val);
            val |= REG_SAR_PGA_EN_IN;
            pmu_sar_write(ANA_REG_32, val);

            pmu_sar_read(ANA_REG_0F, &val);
            val |= REG_CLK_PDM_DIV_BYPASS;
            pmu_sar_write(ANA_REG_0F, val);

            pmu_sar_read(ANA_REG_15, &val);
            val |= REG_SINC2_BYPASS;
            pmu_sar_write(ANA_REG_15, val);

            pmu_sar_read(ANA_REG_17, &val);
            val |= REG_PGA_RFB_EN;
            val = SET_BITFIELD(val, REG_PGA_RES_BIT, 3);
            pmu_sar_write(ANA_REG_17, val);

            pmu_sar_read(ANA_REG_90, &val);
            val |= REG_SARADC_IN_SIGNED;
            pmu_sar_write(ANA_REG_90, val);

            pmu_sar_read(ANA_REG_06, &val);
            val |= REG_PDM_EN;
            pmu_sar_write(ANA_REG_06, val);
        } else {
            pmu_sar_read(ANA_REG_40, &val);
            val &= ~REG_SAR_ADC_ON;
            pmu_sar_write(ANA_REG_40, val);

            pmu_sar_read(ANA_REG_41, &val);
            val &= ~REG_SAR_CLK_EN;
            pmu_sar_write(ANA_REG_41, val);
        }
        analogext_codec_enable_bias_lp(enable);
    }
}
#endif

static void POSSIBLY_UNUSED analogext_codec_enable_vcm_buffer(bool en)
{

}

static void analogext_aud_enable_adc(enum ANA_CODEC_USER_T user, enum AUD_CHANNEL_MAP_T ch_map, bool en)
{
    ANALOG_DEBUG_TRACE(3,"[%s] user=%d ch_map=0x%x", __func__, user, ch_map);

#if defined(VAD_USE_SAR_ADC)
    if (ch_map == AUD_CHANNEL_MAP_CH1) {
        analogext_aud_enable_sar_adc(user, en);
        return;
    }
#endif
}

static void analogext_aud_set_adc_gain(enum AUD_IO_PATH_T input_path, enum AUD_CHANNEL_MAP_T ch_map)
{

}

static void analogext_aud_set_adc_gain_direct(enum AUD_CHANNEL_MAP_T ch_map, int gain)
{

}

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

static void analogext_aud_enable_adda_common(enum ANA_CODEC_USER_T user, bool en)
{
    uint32_t lock;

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
        analogext_pu_osc(en);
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

static void analogext_open(void)
{
#ifdef RC48M_ENABLE
    analogext_rc48m_enable();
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

    if (ch_map == AUD_CHANNEL_MAP_CH1) {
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
}

static void analogext_aud_codec_open(void)
{
    analogext_aud_vcodec_enable(ANA_CODEC_USER_CODEC, true);
}

static void analogext_aud_codec_close(void)
{
    analogext_aud_vcodec_enable(ANA_CODEC_USER_CODEC, false);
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

static void analogext_capsensor_open(void) //0x52, 0x7779 \ 0x53, 0x1081
{
}

const EXT_ANA_IF_T analog1810p_driver = {
    .pu_osc = analogext_pu_osc,
    .aud_codec_anc_boost = analogext_aud_codec_anc_boost,
    .debug_config_vad_mic = analogext_debug_config_vad_mic,
    .aud_set_adc_gain_direct = analogext_aud_set_adc_gain_direct,
    .sleep = analogext_sleep,
    .wakeup = analogext_wakeup,
    .debug_config_codec = analogext_debug_config_codec,
    .open = analogext_open,
    .aud_osc_clk_enable = analogext_aud_osc_clk_enable,
    .aud_mickey_enable = analogext_aud_mickey_enable,
    .aud_codec_adc_enable = analogext_aud_codec_adc_enable,
    .aud_codec_open = analogext_aud_codec_open,
    .aud_codec_close = analogext_aud_codec_close,
    .aud_codec_anc_enable = analogext_aud_codec_anc_enable,
    .rpcsvr_freq_pll_config = analogext_rpcsvr_freq_pll_config,
    .rpcsvr_osc_clk_enable = analogext_rpcsvr_osc_clk_enable,
    .rpcsvr_codec_open = analogext_rpcsvr_codec_open,
    .rpcsvr_codec_adc_enable = analogext_rpcsvr_codec_adc_enable,
    .rpcsvr_vad_enable = analogext_rpcsvr_vad_enable,
    .rpcsvr_vad_adc_enable = analogext_rpcsvr_vad_adc_enable,
    .capsensor_open = analogext_capsensor_open,
};
