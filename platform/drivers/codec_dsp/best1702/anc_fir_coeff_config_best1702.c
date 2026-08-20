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
#include <stdio.h>
#include <string.h>

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_codec)
#include "cmsis.h"
#include "hal_dma.h"
#include "hal_codec.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_cmu.h"
#include "hal_codec.h"
#include "system_utils.h"
#include "hwtimer_list.h"
#include "hal_sysfreq.h"
#include "hal_chipid.h"
#include "anc_fir_coeff_config.h"

#define ANC_FIR_WITH_FADE
#ifdef ANC_FIR_WITH_FADE
#define FIR_FADE_CHECK_TIMES    (3)
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
#define FIR_LEN (128)
#else
#define FIR_LEN (512)
#endif

#define FIR_BASE_ADDR           (0x50310000)
#define FIR_COEF_SEL_CH0_CH1    ((1 << 17) | (1 << 18))
#define FIR_COEF_SEL_CH2_CH3    ((1 << 19) | (1 << 20))

#define FIR_COEFF_FIXED_Q       ((1 << 23) - 1)

#define WAIT_FIR_CONFIG(reg, cond, time, cnt)       while ((reg & cond) == 0) {     \
                                                        hal_sys_timer_delay_us(10); \
                                                        cnt = cnt + 1;              \
                                                        if (cnt > time) {           \
                                                            ASSERT(0, "[%s] coeff set timeout!!", __func__); \
                                                        }                                               \
                                                    }

#define CODEC_FIR_RAMP_STEP_MAX                   (1 << 20)
#define CODEC_FIR_GAIN_0dB                        (1 << 20)
#define CODEC_FIR_UPDATE_INTERVAL_US              (20 * 1000) //20ms

/* Using REG_48C bit0~bit7 as a/b coefficients flag:
   bit0 ~ bit1: 1 means FIR0 b is using; 2 means FIR a is using;
   bit2 ~ bit3: 1 means FIR1 b is using; 2 means FIR a is using;
   bit4 ~ bit5: 1 means FIR2 b is using; 2 means FIR a is using;
   bit6 ~ bit7: 1 means FIR3 b is using; 2 means FIR a is using;
*/
#define FIR_COEFB_USING                           (1 << 0)
#define FIR_COEFA_USING                           (1 << 1)
#define FIR0_COEF_MSK                             (0x3 << 0)
#define FIR1_COEF_MSK                             (0x3 << 2)
#define FIR2_COEF_MSK                             (0x3 << 4)
#define FIR3_COEF_MSK                             (0x3 << 6)

typedef enum {
    ANC_FIR_CH0 = 0,
    ANC_FIR_CH1,
    ANC_FIR_CH2,
    ANC_FIR_CH3,

    ANC_FIR_CH_QTY
} ANC_FIR_CH_T;

static uint32_t g_fir_ramp_step;
static uint32_t g_fir_ramp_interval;
static bool g_fir0_ramp_enabled = false;
static bool g_fir1_ramp_enabled = false;
static bool g_fir2_ramp_enabled = false;
static bool g_fir3_ramp_enabled = false;

static int32_t g_fir_item[ANC_FIR_MAX_ORDER];

static uint32_t g_ch0_fir_len;
static uint32_t g_ch1_fir_len;
static uint32_t g_ch2_fir_len;
static uint32_t g_ch3_fir_len;
static bool g_fir_is_opened = false;

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;
struct _fir_control
{
	uint32_t fir_stream_enable_ch0 : 1;
	uint32_t fir_stream_enable_ch1 : 1;
	uint32_t fir_stream_enable_ch2 : 1;
	uint32_t fir_stream_enable_ch3 : 1;

	uint32_t Reserved : 28;
};

volatile static struct _fir_control *fir_control=(volatile struct _fir_control *)(CODEC_BASE+0x100);

volatile static POSSIBLY_UNUSED int32_t *anc_fir0_coefs = (volatile int32_t *)(FIR_BASE_ADDR + 0x1000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir0_coefs_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0x9000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir2_coefs = (volatile int32_t *)(FIR_BASE_ADDR + 0x5000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir2_coefs_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0xD000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir1_coefs = (volatile int32_t *)(FIR_BASE_ADDR + 0x3000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir1_coefs_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0xB000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir3_coefs = (volatile int32_t *)(FIR_BASE_ADDR + 0x7000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir3_coefs_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0xF000);

int32_t anc_fir_coeff_config_init()
{
    uint32_t val = GET_BITFIELD(codec->REG_868, CODEC_EN_CLK_FIR);

    TRACE(0, "[%s] ptr = %x, ptr = %x", __func__, CODEC_BASE, FIR_BASE_ADDR);

    if (val == 0) {
        TRACE(0, "[%s] please open anc first!!!", __func__);
        return -1;
    }
    TRACE(0, "[%s] ptr = %x", __func__, (uint32_t)(*(uint32_t *)fir_control));

    if (codec->REG_100 & CODEC_FIR_STREAM_ENABLE_CH0)
        g_ch0_fir_len = GET_BITFIELD(codec->REG_108, CODEC_FIR_ORDER_CH0);
    if (codec->REG_100 & CODEC_FIR_STREAM_ENABLE_CH1)
        g_ch1_fir_len = GET_BITFIELD(codec->REG_110, CODEC_FIR_ORDER_CH1);
    if (codec->REG_100 & CODEC_FIR_STREAM_ENABLE_CH2)
        g_ch2_fir_len = GET_BITFIELD(codec->REG_118, CODEC_FIR_ORDER_CH2);
    if (codec->REG_100 & CODEC_FIR_STREAM_ENABLE_CH3)
        g_ch3_fir_len = GET_BITFIELD(codec->REG_120, CODEC_FIR_ORDER_CH3);

    g_fir_ramp_step = GET_BITFIELD(codec->REG_BE8, CODEC_FIR_FINE_GAIN_RAMP_STEP);
    g_fir_ramp_interval = GET_BITFIELD(codec->REG_BE8, CODEC_FIR_FINE_GAIN_RAMP_INTERVAL);

    g_fir0_ramp_enabled = false;
    g_fir1_ramp_enabled = false;
    g_fir2_ramp_enabled = false;
    g_fir3_ramp_enabled = false;

    g_fir_is_opened = true;

    TRACE(0, "[%s] ch0: %d ch1: %d ch2: %d ch3: %d", __func__, g_ch0_fir_len, g_ch1_fir_len, g_ch2_fir_len, g_ch3_fir_len);

    return 0;
}

int32_t anc_fir_coeff_config_deinit()
{
    TRACE(0, "[%s] g_fir_is_opened = %d", __func__, g_fir_is_opened);
    g_fir_is_opened = false;

    g_ch0_fir_len = 0;
    g_ch1_fir_len = 0;
    g_ch2_fir_len = 0;
    g_ch3_fir_len = 0;

    return 0;
}

int32_t anc_fir_get_len(ANC_FIR_CHANNEL_T ch)
{
    switch (ch)
    {
    case ANC_FIR_CHANNEL_FF_L:
        return g_ch0_fir_len;
        break;

    case ANC_FIR_CHANNEL_FF_R:
        return g_ch3_fir_len;
        break;

    case ANC_FIR_CHANNEL_FF1_L:
        return g_ch1_fir_len;
        break;

    case ANC_FIR_CHANNEL_TT_L:
        return g_ch0_fir_len;
        break;

    case ANC_FIR_CHANNEL_TT_R:
        return g_ch2_fir_len;
        break;

    default:
        TRACE(0, "[%s] The path is not supported!!!", __func__);
        break;
    }

    return 0;
}

POSSIBLY_UNUSED static int32_t anc_fir_ramp_cfg(ANC_FIR_CH_T ch)
{
    ASSERT(ch < ANC_FIR_CH_QTY, "ERROR ch(%d) !!!", ch);
    TRACE(0, "%s: FIR ch(%d)", __func__, ch);

    codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_RAMP_EN_CH0 << ch);
    codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_RAMP_EN_CH0_SWAP << ch);

    codec->REG_BE8 = SET_BITFIELD(codec->REG_BE8, CODEC_FIR_FINE_GAIN_RAMP_STEP, g_fir_ramp_step);
    codec->REG_BE8 = SET_BITFIELD(codec->REG_BE8, CODEC_FIR_FINE_GAIN_RAMP_INTERVAL, g_fir_ramp_interval);

    codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH0 << ch);
    codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH0_SWAP << ch);
    hal_sys_timer_delay_us(1);
    codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH0 << ch);
    codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH0_SWAP << ch);

    return 0;
}

POSSIBLY_UNUSED int32_t anc_fir_set_coeff_ch(const float *coeff,
                                             volatile int32_t *coefs_a,
                                             volatile int32_t *coefs_b,
                                             uint32_t req,
                                             uint32_t sel,
                                             uint32_t sel_new,
                                             uint32_t fir_len)
{
    int index = 0;

    if (sel_new & FIR_COEF_SEL_CH0_CH1) {
        codec->REG_104 &= ~req;
    } else if (sel_new & FIR_COEF_SEL_CH2_CH3) {
        codec->REG_104 |= req;
    } else {
        ASSERT(0, "[%s] sel_new(%d) ERROR !!!", __func__, sel_new);
    }

    if ((codec->REG_104 & sel_new) == 0) {
        for (index = 0; index < fir_len; index++) {
            coefs_a[index] = (int32_t)(coeff[index] * FIR_COEFF_FIXED_Q);
        }
        for (; index < FIR_LEN; index++) {
            coefs_a[index] = 0;
        }
    } else {
        for (index = 0; index < fir_len; index++) {
            coefs_b[index] = (int32_t)(coeff[index] * FIR_COEFF_FIXED_Q);
        }
        for (; index < FIR_LEN; index++) {
            coefs_b[index] = 0;
        }
    }

    if ((codec->REG_104 & sel_new) == 0) {
        codec->REG_104 |= sel;
    } else {
        codec->REG_104 &= ~sel;
    }

    return 0;
}

POSSIBLY_UNUSED static int32_t anc_fir_set_coeff_ch_with_fade(const float *coeff,
                                                              volatile int32_t *coefs_a,
                                                              volatile int32_t *coefs_b,
                                                              uint32_t req,
                                                              uint32_t sel_msk,
                                                              uint32_t sel_new,
                                                              uint32_t gaina_update,
                                                              uint32_t gainb_update,
                                                              uint32_t fir_len)
{
    int index = 0;
    int fir_ch = 0;
    int fir_coef_idx = 0;

    if (sel_new & FIR_COEF_SEL_CH0_CH1) {
        codec->REG_104 &= ~req;
    } else if (sel_new & FIR_COEF_SEL_CH2_CH3) {
        codec->REG_104 |= req;
    } else {
        ASSERT(0, "[%s] sel_new(%d) ERROR !!!", __func__, sel_new);
    }

    fir_coef_idx = get_lsb_pos(sel_msk);
    fir_ch = fir_coef_idx / 2;

    if ((codec->REG_48C & sel_msk) == (FIR_COEFB_USING << fir_coef_idx)) {
        for (index = 0; index < fir_len; index++) {
            coefs_a[index] = (int32_t)(coeff[index] * FIR_COEFF_FIXED_Q);
        }
        for (; index < FIR_LEN; index++) {
            coefs_a[index] = 0;
        }

        for (int i = 0; i < FIR_FADE_CHECK_TIMES; ++i) {
            codec->REG_BE4 &= ~gaina_update;
            codec->REG_BE4 &= ~gainb_update;

            *(&codec->REG_BEC + fir_ch) = SET_BITFIELD(*(&codec->REG_BEC + fir_ch), CODEC_FIR_FINE_GAIN_CH0, 0);
            *(&codec->REG_BFC + fir_ch) = SET_BITFIELD(*(&codec->REG_BFC + fir_ch), CODEC_FIR_FINE_GAIN_CH0_SWAP, CODEC_FIR_GAIN_0dB);
            hal_sys_timer_delay_us(1);
            codec->REG_BE4 |= (gaina_update | gainb_update);
        }
        codec->REG_48C = (codec->REG_48C & ~sel_msk) | (FIR_COEFA_USING << fir_coef_idx);
    } else if ((codec->REG_48C & sel_msk) == (FIR_COEFA_USING << fir_coef_idx)) {
        for (index = 0; index < fir_len; index++) {
            coefs_b[index] = (int32_t)(coeff[index] * FIR_COEFF_FIXED_Q);
        }
        for (; index < FIR_LEN; index++) {
            coefs_b[index] = 0;
        }
        for (int i = 0; i < FIR_FADE_CHECK_TIMES; ++i) {
            codec->REG_BE4 &= ~gaina_update;
            codec->REG_BE4 &= ~gainb_update;

            *(&codec->REG_BEC + fir_ch) = SET_BITFIELD(*(&codec->REG_BEC + fir_ch), CODEC_FIR_FINE_GAIN_CH0, CODEC_FIR_GAIN_0dB);
            *(&codec->REG_BFC + fir_ch) = SET_BITFIELD(*(&codec->REG_BFC + fir_ch), CODEC_FIR_FINE_GAIN_CH0_SWAP, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_BE4 |= (gaina_update | gainb_update);
        }
        codec->REG_48C = (codec->REG_48C & ~sel_msk) | (FIR_COEFB_USING << fir_coef_idx);
    } else {
        TRACE(0, "REG_48C (0x%x), FIR0 COEF USING ERROR !!", codec->REG_48C);
    }

    return 0;
}

POSSIBLY_UNUSED static int32_t anc_fir_set_coeff_ch_q23(const int32_t *coeff,
                                                        volatile int32_t *coefs_a,
                                                        volatile int32_t *coefs_b,
                                                        uint32_t req,
                                                        uint32_t sel,
                                                        uint32_t sel_new,
                                                        uint32_t fir_len)
{
    int index = 0;

    if (sel_new & FIR_COEF_SEL_CH0_CH1) {
        codec->REG_104 &= ~req;
    } else if (sel_new & FIR_COEF_SEL_CH2_CH3) {
        codec->REG_104 |= req;
    } else {
        ASSERT(0, "[%s] sel_new(%d) ERROR !!!", __func__, sel_new);
    }

    if ((codec->REG_104 & sel_new) == 0) {
        for (index = 0; index < fir_len; index++) {
            coefs_a[index] = (int32_t)coeff[index];
        }
        for (; index < FIR_LEN; index++) {
            coefs_a[index] = 0;
        }
    } else {
        for (index = 0; index < fir_len; index++) {
            coefs_b[index] = (int32_t)coeff[index];
        }
        for (; index < FIR_LEN; index++) {
            coefs_b[index] = 0;
        }
    }

    if ((codec->REG_104 & sel_new) == 0) {
        codec->REG_104 |= sel;
    } else {
        codec->REG_104 &= ~sel;
    }

    return 0;
}

POSSIBLY_UNUSED static int32_t anc_fir_set_coeff_ch_q23_with_fade(const int32_t *coeff,
                                                                  volatile int32_t *coefs_a,
                                                                  volatile int32_t *coefs_b,
                                                                  uint32_t req,
                                                                  uint32_t sel_msk,
                                                                  uint32_t sel_new,
                                                                  uint32_t gaina_update,
                                                                  uint32_t gainb_update,
                                                                  uint32_t fir_len)
{
    int index = 0;
    int fir_ch = 0;
    int fir_coef_idx = 0;

    if (sel_new & FIR_COEF_SEL_CH0_CH1) {
        codec->REG_104 &= ~req;
    } else if (sel_new & FIR_COEF_SEL_CH2_CH3) {
        codec->REG_104 |= req;
    } else {
        ASSERT(0, "[%s] sel_new(%d) ERROR !!!", __func__, sel_new);
    }

    fir_coef_idx = get_lsb_pos(sel_msk);
    fir_ch = fir_coef_idx / 2;

    if ((codec->REG_48C & sel_msk) == (FIR_COEFB_USING << fir_coef_idx)) {
        for (index = 0; index < fir_len; index++) {
            coefs_a[index] = (int32_t)coeff[index];
        }
        for (; index < FIR_LEN; index++) {
            coefs_a[index] = 0;
        }
        for (int i = 0; i < FIR_FADE_CHECK_TIMES; ++i) {
            codec->REG_BE4 &= ~gaina_update;
            codec->REG_BE4 &= ~gainb_update;
            *(&codec->REG_BEC + fir_ch) = SET_BITFIELD(*(&codec->REG_BEC + fir_ch), CODEC_FIR_FINE_GAIN_CH0, 0);
            *(&codec->REG_BFC + fir_ch) = SET_BITFIELD(*(&codec->REG_BFC + fir_ch), CODEC_FIR_FINE_GAIN_CH0_SWAP, CODEC_FIR_GAIN_0dB);
            hal_sys_timer_delay_us(1);
            codec->REG_BE4 |= (gaina_update | gainb_update);
        }
        codec->REG_48C = (codec->REG_48C & ~sel_msk) | (FIR_COEFA_USING << fir_coef_idx);
    } else if ((codec->REG_48C & sel_msk) == (FIR_COEFA_USING << fir_coef_idx)) {
        for (index = 0; index < fir_len; index++) {
            coefs_b[index] = (int32_t)coeff[index];
        }
        for (; index < FIR_LEN; index++) {
            coefs_b[index] = 0;
        }
        for (int i = 0; i < FIR_FADE_CHECK_TIMES; ++i) {
            codec->REG_BE4 &= ~gaina_update;
            codec->REG_BE4 &= ~gainb_update;
            *(&codec->REG_BEC + fir_ch) = SET_BITFIELD(*(&codec->REG_BEC + fir_ch), CODEC_FIR_FINE_GAIN_CH0, CODEC_FIR_GAIN_0dB);
            *(&codec->REG_BFC + fir_ch) = SET_BITFIELD(*(&codec->REG_BFC + fir_ch), CODEC_FIR_FINE_GAIN_CH0_SWAP, 0);
            hal_sys_timer_delay_us(11);
            codec->REG_BE4 |= (gaina_update | gainb_update);
        }
        codec->REG_48C = (codec->REG_48C & ~sel_msk) | (FIR_COEFB_USING << fir_coef_idx);
    } else {
        TRACE(0, "REG_48C (0x%x), FIR0 COEF USING ERROR !!", codec->REG_48C);
    }

    return 0;
}

int32_t anc_fir_set_coeff_q23(ANC_FIR_CHANNEL_T ch, const int32_t *coeff, uint32_t num)
{
    if (!g_fir_is_opened) {
        TRACE(0, "[%s] please init fir", __func__);
        return -1;
    }

    if (ch == ANC_FIR_CHANNEL_FF_L) {
        ASSERT(g_ch0_fir_len > 0, "[%s] ch0 fir len %d should greater than 0", __func__, g_ch0_fir_len);
#ifdef ANC_FIR_WITH_FADE
        static uint32_t ff_l_pre_time = 0;
        static uint32_t ff_l_cur_time = 0;
        ff_l_cur_time = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_US(ff_l_cur_time - ff_l_pre_time) >= CODEC_FIR_UPDATE_INTERVAL_US) {
            if (!g_fir0_ramp_enabled) {
                anc_fir_ramp_cfg(ANC_FIR_CH0);
                g_fir0_ramp_enabled = true;
            }
            anc_fir_set_coeff_ch_q23_with_fade(coeff,
                                            anc_fir0_coefs_swap,
                                            anc_fir0_coefs,
                                            CODEC_PDU_FS_SWAP,
                                            FIR0_COEF_MSK,
                                            CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1,
                                            CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP,
                                            CODEC_FIR_FINE_GAIN_UPDATE_CH0,
                                            g_ch0_fir_len);
            ff_l_pre_time = ff_l_cur_time;
        } else {
            TRACE(0, "Too short interval FF_L !!!");
            return 0;
        }
#else
        anc_fir_set_coeff_ch_q23(coeff,
                                 anc_fir0_coefs_swap,
                                 anc_fir0_coefs,
                                 CODEC_PDU_FS_SWAP,
                                 CODEC_ANC_COEF_SEL_FIR_CH0,
                                 CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1,
                                 g_ch0_fir_len);
#endif
        TRACE(1, "FF FIR switching left!");
    } else if (ch == ANC_FIR_CHANNEL_FF_R) {
        ASSERT(g_ch3_fir_len > 0, "[%s] ch3 fir len %d should greater than 0", __func__, g_ch3_fir_len);
#ifdef ANC_FIR_WITH_FADE
        static uint32_t ff_r_pre_time = 0;
        static uint32_t ff_r_cur_time = 0;
        ff_r_cur_time = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_US(ff_r_cur_time - ff_r_pre_time) >= CODEC_FIR_UPDATE_INTERVAL_US) {
            if (!g_fir3_ramp_enabled) {
                anc_fir_ramp_cfg(ANC_FIR_CH3);
                g_fir3_ramp_enabled = true;
            }
            anc_fir_set_coeff_ch_q23_with_fade(coeff,
                                           anc_fir3_coefs_swap,
                                           anc_fir3_coefs,
                                           CODEC_PDU_FS_SWAP,
                                           FIR3_COEF_MSK,
                                           CODEC_ANC_COEF_SEL_FIR_CH3_NEW_SYNC_1,
                                           CODEC_FIR_FINE_GAIN_UPDATE_CH3_SWAP,
                                           CODEC_FIR_FINE_GAIN_UPDATE_CH3,
                                           g_ch3_fir_len);
            ff_r_pre_time = ff_r_cur_time;
        } else {
            TRACE(0, "Too short interval FF_R !!!");
            return 0;
        }
#else
        anc_fir_set_coeff_ch_q23(coeff,
                                 anc_fir3_coefs_swap,
                                 anc_fir3_coefs,
                                 CODEC_PDU_FS_SWAP,
                                 CODEC_ANC_COEF_SEL_FIR_CH3,
                                 CODEC_ANC_COEF_SEL_FIR_CH3_NEW_SYNC_1,
                                 g_ch3_fir_len);
#endif
        TRACE(1, "FF FIR switching right!");
    } else if (ch == ANC_FIR_CHANNEL_FF1_L) {
        ASSERT(g_ch1_fir_len > 0, "[%s] ch1 fir len %d should greater than 0", __func__, g_ch1_fir_len);
#ifdef ANC_FIR_WITH_FADE
        static uint32_t ff1_l_pre_time = 0;
        static uint32_t ff1_l_cur_time = 0;
        ff1_l_cur_time = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_US(ff1_l_cur_time - ff1_l_pre_time) >= CODEC_FIR_UPDATE_INTERVAL_US) {
            if (!g_fir1_ramp_enabled) {
                anc_fir_ramp_cfg(ANC_FIR_CH1);
                g_fir1_ramp_enabled = true;
            }
            anc_fir_set_coeff_ch_q23_with_fade(coeff,
                                           anc_fir1_coefs_swap,
                                           anc_fir1_coefs,
                                           CODEC_PDU_FS_SWAP,
                                           FIR1_COEF_MSK,
                                           CODEC_ANC_COEF_SEL_FIR_CH1_NEW_SYNC_1,
                                           CODEC_FIR_FINE_GAIN_UPDATE_CH1_SWAP,
                                           CODEC_FIR_FINE_GAIN_UPDATE_CH1,
                                           g_ch1_fir_len);
            ff1_l_pre_time = ff1_l_cur_time;
        } else {
            TRACE(0, "Too short interval FF1_L !!!");
            return 0;
        }
#else
        anc_fir_set_coeff_ch_q23(coeff,
                                 anc_fir1_coefs_swap,
                                 anc_fir1_coefs,
                                 CODEC_PDU_FS_SWAP,
                                 CODEC_ANC_COEF_SEL_FIR_CH1,
                                 CODEC_ANC_COEF_SEL_FIR_CH1_NEW_SYNC_1,
                                 g_ch1_fir_len);
#endif
        TRACE(1, "FF1 FIR switching left!");
    } else if (ch == ANC_FIR_CHANNEL_TT_L) {
        ASSERT(g_ch0_fir_len > 0, "[%s] ch0 fir len %d should greater than 0", __func__, g_ch0_fir_len);
#ifdef ANC_FIR_WITH_FADE
        static uint32_t tt_l_pre_time = 0;
        static uint32_t tt_l_cur_time = 0;
        tt_l_cur_time = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_US(tt_l_cur_time - tt_l_pre_time) >= CODEC_FIR_UPDATE_INTERVAL_US) {
            if (!g_fir0_ramp_enabled) {
                anc_fir_ramp_cfg(ANC_FIR_CH0);
                g_fir0_ramp_enabled = true;
            }
            anc_fir_set_coeff_ch_q23_with_fade(coeff,
                                            anc_fir0_coefs_swap,
                                            anc_fir0_coefs,
                                            CODEC_PDU_FS_SWAP,
                                            FIR0_COEF_MSK,
                                            CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1,
                                            CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP,
                                            CODEC_FIR_FINE_GAIN_UPDATE_CH0,
                                            g_ch0_fir_len);
            tt_l_pre_time = tt_l_cur_time;
        } else {
            TRACE(0, "Too short interval TT_L !!!");
            return 0;
        }
#else
        anc_fir_set_coeff_ch_q23(coeff,
                                 anc_fir0_coefs_swap,
                                 anc_fir0_coefs,
                                 CODEC_PDU_FS_SWAP,
                                 CODEC_ANC_COEF_SEL_FIR_CH0,
                                 CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1,
                                 g_ch0_fir_len);
#endif
        TRACE(1, "TT FIR switching left!");
    } else if (ch == ANC_FIR_CHANNEL_TT_R) {
        ASSERT(g_ch2_fir_len > 0, "[%s] ch2 fir len %d should greater than 0", __func__, g_ch2_fir_len);
#ifdef ANC_FIR_WITH_FADE
        static uint32_t tt_r_pre_time = 0;
        static uint32_t tt_r_cur_time = 0;
        tt_r_cur_time = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_US(tt_r_cur_time - tt_r_pre_time) >= CODEC_FIR_UPDATE_INTERVAL_US) {
            if (!g_fir2_ramp_enabled) {
                anc_fir_ramp_cfg(ANC_FIR_CH2);
                g_fir2_ramp_enabled = true;
            }
            anc_fir_set_coeff_ch_q23_with_fade(coeff,
                                            anc_fir2_coefs_swap,
                                            anc_fir2_coefs,
                                            CODEC_PDU_FS_SWAP,
                                            FIR2_COEF_MSK,
                                            CODEC_ANC_COEF_SEL_FIR_CH2_NEW_SYNC_1,
                                            CODEC_FIR_FINE_GAIN_UPDATE_CH2_SWAP,
                                            CODEC_FIR_FINE_GAIN_UPDATE_CH2,
                                            g_ch2_fir_len);
            tt_r_pre_time = tt_r_cur_time;
        } else {
            TRACE(0, "Too short interval TT_R !!!");
            return 0;
        }
#else
        anc_fir_set_coeff_ch_q23(coeff,
                                 anc_fir2_coefs_swap,
                                 anc_fir2_coefs,
                                 CODEC_PDU_FS_SWAP,
                                 CODEC_ANC_COEF_SEL_FIR_CH2,
                                 CODEC_ANC_COEF_SEL_FIR_CH2_NEW_SYNC_1,
                                 g_ch2_fir_len);
#endif
        TRACE(1, "TT FIR switching right!");
    }

    return 0;
}

int32_t anc_fir_set_coeff(ANC_FIR_CHANNEL_T ch, const float *coeff, uint32_t num)
{
    if (!g_fir_is_opened) {
        TRACE(0, "[%s] please init fir", __func__);
        return -1;
    }

    if (ch == ANC_FIR_CHANNEL_FF_L) {
        ASSERT(g_ch0_fir_len > 0, "[%s] ch0 fir len %d should greater than 0", __func__, g_ch0_fir_len);
#ifdef ANC_FIR_WITH_FADE
        static uint32_t ff_l_pre_time = 0;
        static uint32_t ff_l_cur_time = 0;
        ff_l_cur_time = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_US(ff_l_cur_time - ff_l_pre_time) >= CODEC_FIR_UPDATE_INTERVAL_US) {
            if (!g_fir0_ramp_enabled) {
                anc_fir_ramp_cfg(ANC_FIR_CH0);
                g_fir0_ramp_enabled = true;
            }
            anc_fir_set_coeff_ch_with_fade(coeff,
                                       anc_fir0_coefs_swap,
                                       anc_fir0_coefs,
                                       CODEC_PDU_FS_SWAP,
                                       FIR0_COEF_MSK,
                                       CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1,
                                       CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP,
                                       CODEC_FIR_FINE_GAIN_UPDATE_CH0,
                                       g_ch0_fir_len);
            ff_l_pre_time = ff_l_cur_time;
        } else {
            TRACE(0, "Too short interval FF_L !!!");
            return 0;
        }
#else
        anc_fir_set_coeff_ch(coeff,
                             anc_fir0_coefs_swap,
                             anc_fir0_coefs,
                             CODEC_PDU_FS_SWAP,
                             CODEC_ANC_COEF_SEL_FIR_CH0,
                             CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1,
                             g_ch0_fir_len);
#endif
        TRACE(1, "FF FIR switching left!");
    } else if (ch == ANC_FIR_CHANNEL_FF_R) {
        ASSERT(g_ch3_fir_len > 0, "[%s] ch3 fir len %d should greater than 0", __func__, g_ch3_fir_len);
#ifdef ANC_FIR_WITH_FADE
        static uint32_t ff_r_pre_time = 0;
        static uint32_t ff_r_cur_time = 0;
        ff_r_cur_time = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_US(ff_r_cur_time - ff_r_pre_time) >= CODEC_FIR_UPDATE_INTERVAL_US) {
            if (!g_fir3_ramp_enabled) {
                anc_fir_ramp_cfg(ANC_FIR_CH3);
                g_fir3_ramp_enabled = true;
            }
            anc_fir_set_coeff_ch_with_fade(coeff,
                                       anc_fir3_coefs_swap,
                                       anc_fir3_coefs,
                                       CODEC_PDU_FS_SWAP,
                                       FIR3_COEF_MSK,
                                       CODEC_ANC_COEF_SEL_FIR_CH3_NEW_SYNC_1,
                                       CODEC_FIR_FINE_GAIN_UPDATE_CH3_SWAP,
                                       CODEC_FIR_FINE_GAIN_UPDATE_CH3,
                                       g_ch3_fir_len);
            ff_r_pre_time = ff_r_cur_time;
        } else {
            TRACE(0, "Too short interval FF_R !!!");
            return 0;
        }
#else
        anc_fir_set_coeff_ch(coeff,
                             anc_fir3_coefs_swap,
                             anc_fir3_coefs,
                             CODEC_PDU_FS_SWAP,
                             CODEC_ANC_COEF_SEL_FIR_CH3,
                             CODEC_ANC_COEF_SEL_FIR_CH3_NEW_SYNC_1,
                             g_ch3_fir_len);
#endif
        TRACE(1, "FF FIR switching right!");
    } else if (ch == ANC_FIR_CHANNEL_FF1_L) {
        ASSERT(g_ch1_fir_len > 0, "[%s] ch1 fir len %d should greater than 0", __func__, g_ch1_fir_len);
#ifdef ANC_FIR_WITH_FADE
        static uint32_t ff1_l_pre_time = 0;
        static uint32_t ff1_l_cur_time = 0;
        ff1_l_cur_time = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_US(ff1_l_cur_time - ff1_l_pre_time) >= CODEC_FIR_UPDATE_INTERVAL_US) {
            if (!g_fir1_ramp_enabled) {
                anc_fir_ramp_cfg(ANC_FIR_CH1);
                g_fir1_ramp_enabled = true;
            }
            anc_fir_set_coeff_ch_with_fade(coeff,
                                       anc_fir1_coefs_swap,
                                       anc_fir1_coefs,
                                       CODEC_PDU_FS_SWAP,
                                       FIR1_COEF_MSK,
                                       CODEC_ANC_COEF_SEL_FIR_CH1_NEW_SYNC_1,
                                       CODEC_FIR_FINE_GAIN_UPDATE_CH1_SWAP,
                                       CODEC_FIR_FINE_GAIN_UPDATE_CH1,
                                       g_ch1_fir_len);
            ff1_l_pre_time = ff1_l_cur_time;
        } else {
            TRACE(0, "Too short interval FF1_L !!!");
            return 0;
        }
#else
        anc_fir_set_coeff_ch(coeff,
                             anc_fir1_coefs_swap,
                             anc_fir1_coefs,
                             CODEC_PDU_FS_SWAP,
                             CODEC_ANC_COEF_SEL_FIR_CH1,
                             CODEC_ANC_COEF_SEL_FIR_CH1_NEW_SYNC_1,
                             g_ch1_fir_len);
#endif
        TRACE(1, "FF1 FIR switching left!");
    } else if (ch == ANC_FIR_CHANNEL_TT_L) {
        ASSERT(g_ch0_fir_len > 0, "[%s] ch0 fir len %d should greater than 0", __func__, g_ch0_fir_len);
#ifdef ANC_FIR_WITH_FADE
        static uint32_t tt_l_pre_time = 0;
        static uint32_t tt_l_cur_time = 0;
        tt_l_cur_time = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_US(tt_l_cur_time - tt_l_pre_time) >= CODEC_FIR_UPDATE_INTERVAL_US) {
            if (!g_fir0_ramp_enabled) {
                anc_fir_ramp_cfg(ANC_FIR_CH0);
                g_fir0_ramp_enabled = true;
            }
            anc_fir_set_coeff_ch_with_fade(coeff,
                                        anc_fir0_coefs_swap,
                                        anc_fir0_coefs,
                                        CODEC_PDU_FS_SWAP,
                                        FIR0_COEF_MSK,
                                        CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1,
                                        CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP,
                                        CODEC_FIR_FINE_GAIN_UPDATE_CH0,
                                        g_ch0_fir_len);
            tt_l_pre_time = tt_l_cur_time;
        } else {
            TRACE(0, "Too short interval TT_L !!!");
            return 0;
        }
#else
        anc_fir_set_coeff_ch(coeff,
                             anc_fir0_coefs_swap,
                             anc_fir0_coefs,
                             CODEC_PDU_FS_SWAP,
                             CODEC_ANC_COEF_SEL_FIR_CH0,
                             CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1,
                             g_ch0_fir_len);
#endif
        TRACE(1, "TT FIR switching left!");
    } else if (ch == ANC_FIR_CHANNEL_TT_R) {
        ASSERT(g_ch2_fir_len > 0, "[%s] ch2 fir len %d should greater than 0", __func__, g_ch2_fir_len);
#ifdef ANC_FIR_WITH_FADE
        static uint32_t tt_r_pre_time = 0;
        static uint32_t tt_r_cur_time = 0;
        tt_r_cur_time = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_US(tt_r_cur_time - tt_r_pre_time) >= CODEC_FIR_UPDATE_INTERVAL_US) {
            if (!g_fir2_ramp_enabled) {
                anc_fir_ramp_cfg(ANC_FIR_CH2);
                g_fir2_ramp_enabled = true;
            }
            anc_fir_set_coeff_ch_with_fade(coeff,
                                        anc_fir2_coefs_swap,
                                        anc_fir2_coefs,
                                        CODEC_PDU_FS_SWAP,
                                        FIR2_COEF_MSK,
                                        CODEC_ANC_COEF_SEL_FIR_CH2_NEW_SYNC_1,
                                        CODEC_FIR_FINE_GAIN_UPDATE_CH2_SWAP,
                                        CODEC_FIR_FINE_GAIN_UPDATE_CH2,
                                        g_ch2_fir_len);
            tt_r_pre_time = tt_r_cur_time;
        } else {
            TRACE(0, "Too short interval TT_R !!!");
            return 0;
        }
#else
        anc_fir_set_coeff_ch(coeff,
                             anc_fir2_coefs_swap,
                             anc_fir2_coefs,
                             CODEC_PDU_FS_SWAP,
                             CODEC_ANC_COEF_SEL_FIR_CH2,
                             CODEC_ANC_COEF_SEL_FIR_CH2_NEW_SYNC_1,
                             g_ch2_fir_len);
#endif
        TRACE(1, "TT FIR switching right!");
    }

    return 0;
}

int32_t anc_fir_set_gain_test(uint32_t gain, ANC_FIR_CHANNEL_T ch)
{
    TRACE(0, "[%s], gain:%d", __func__, gain);

    float ratio = gain / 10.0;
    g_fir_item[0] = (uint32_t)(ratio * FIR_COEFF_FIXED_Q);

    anc_fir_set_coeff_q23(ch, g_fir_item, FIR_LEN);

    return 0;
}
