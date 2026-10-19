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
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_cmu.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "pmu.h"
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#include CHIP_SPECIFIC_HDR(reg_analog)

#define rc_read(reg,val)            hal_analogif_reg_read(ANA_REG(reg),val)
#define rc_write(reg,val)           hal_analogif_reg_write(ANA_REG(reg),val)

#define RCX8_FREQ_MHZ               384
#define RCX8_FIRST_CALIB_MODE       0
#define RCX8_CALIB_MODE             2
#define RCX8_CALIB_TIMEOUT_MS       2

#define RC2M_CALIB_MODE             1
#define RC2M_CALIB_TIMEOUT_MS       20

#define RC_BANDGAP_STABLE_TIME_US   300
#define RCX8_PU_STABLE_TIME_US      10
#define RC2M_PU_STABLE_TIME_US      10

enum RC_BANDGAP_USER_T {
    RC_BANDGAP_USER_RCX8,
    RC_BANDGAP_USER_RC2M,
};

enum RC_ANA_CLOCK_OUT_ID_T {
    RC_ANA_CLOCK_OUT_RCX8,
    RC_ANA_CLOCK_OUT_RC2M,
};

POSSIBLY_UNUSED
static void rc_set_analog_gpio_clkout(enum RC_ANA_CLOCK_OUT_ID_T id)
{
    uint16_t val;

    if (id == RC_ANA_CLOCK_OUT_RCX8) {
        rc_read(ANA_REG_A2, &val);
        val |= REG_RC_OSC_EN_AGPIO_TEST_192M;
        rc_write(ANA_REG_A2, val);

        rc_read(ANA_REG_A0, &val);
        val |= REG_RC_OSC_CLK_AGPIO_TEST_SEL;
        rc_write(ANA_REG_A0, val);
    } else {
        rc_read(ANA_REG_A1, &val);
        val |= REG_RC_OSC_EN_AGPIO_TEST_1M;
        rc_write(ANA_REG_A1, val);

        rc_read(ANA_REG_A0, &val);
        val &= ~REG_RC_OSC_CLK_AGPIO_TEST_SEL;
        rc_write(ANA_REG_A0, val);
    }

    hal_iomux_set_analog_io(HAL_IOMUX_PIN_P6_5);
}

#ifndef RC_USE_VCM
static uint8_t rc_bandgap_user_map;

static void rc_bandgap_enable(enum RC_BANDGAP_USER_T user, int enable)
{
    uint16_t val;

    if (enable) {
        if (user == RC_BANDGAP_USER_RC2M) {
            rc_read(ANA_REG_A1, &val);
            val |= REG_RC_OSC_EN_BG_CLKRC1M;
            rc_write(ANA_REG_A1, val);
        }
        if (user == RC_BANDGAP_USER_RCX8) {
            rc_read(ANA_REG_A2, &val);
            val |= REG_RC_OSC_EN_BG_CLKRC192M;
            rc_write(ANA_REG_A2, val);
        }
        if (rc_bandgap_user_map == 0) {
            rc_read(ANA_REG_A0, &val);
            val |= REG_RC_OSC_EN_BG_CLKRC;
            rc_write(ANA_REG_A0, val);
            hal_sys_timer_delay_us(RC_BANDGAP_STABLE_TIME_US);
        }
        rc_bandgap_user_map |= (1 << user);
    } else {
        rc_bandgap_user_map &= ~(1 << user);
        if (user == RC_BANDGAP_USER_RC2M) {
            rc_read(ANA_REG_A1, &val);
            val &= ~REG_RC_OSC_EN_BG_CLKRC1M;
            rc_write(ANA_REG_A1, val);
        }
        if (user == RC_BANDGAP_USER_RCX8) {
            rc_read(ANA_REG_A2, &val);
            val &= ~REG_RC_OSC_EN_BG_CLKRC192M;
            rc_write(ANA_REG_A2, val);
        }
        if (rc_bandgap_user_map == 0) {
            rc_read(ANA_REG_A0, &val);
            val &= ~REG_RC_OSC_EN_BG_CLKRC;
            rc_write(ANA_REG_A0, val);
        }
    }
}
#endif

#ifdef RC_FAST_WAKEUP
static int rc_fast_wakeup_calib(void)
{
    uint16_t val, val_a4, val_a0, val_ab;
    int ret = 0;

    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_RC2M_CALIB);
#ifndef SIMU
    hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
#endif

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RC2M_CALIB, true);

    rc_read(ANA_REG_A4, &val_a4);
    val_a4 |= REG_ANA_VOICE_PU_LDO_1M | REG_ANA_VOICE_PU_LDO_1M_DR |
        REG_ANA_VOICE_PU_OSC_1M | REG_ANA_VOICE_PU_OSC_1M_DR;
    rc_write(ANA_REG_A4, val_a4);
#ifndef SIMU
    hal_sys_timer_delay_us(RC2M_PU_STABLE_TIME_US);
#endif

    rc_read(ANA_REG_A0, &val_a0);
    val_a0 |= REG_CLK_OSC_GATE_EN | REG_CLK_RC_1M_GATE_EN | REG_RC_OSC_EN_CLK_ADC_DIG_1M;
    rc_write(ANA_REG_A0, val_a0);

    rc_read(ANA_REG_BC, &val);
    val &= ~PU_RC_1M_32K_CALIB_STOP_CLR;
    rc_write(ANA_REG_BC, val);
    val |= PU_RC_1M_32K_CALIB_STOP_CLR;
    rc_write(ANA_REG_BC, val);

    rc_read(ANA_REG_AB, &val_ab);
    val_ab = (val_ab & ~REG_RC_1M_CALIB_DONE_INTR_EN) | REG_RC_1M_CALIB_DONE_INTR_CLR;
    rc_write(ANA_REG_AB, val_ab);
    val_ab = (val_ab & ~REG_RC_1M_CALIB_DONE_INTR_CLR) | REG_RC_1M_CALIB_DONE_INTR_EN;
    rc_write(ANA_REG_AB, val_ab);

    rc_read(ANA_REG_A8, &val);
    val &= ~REG_RC_1M_CALIB_EN;
    rc_write(ANA_REG_A8, val);
#ifndef SIMU
    hal_sys_timer_delay(1);
#endif
    val |= REG_RC_1M_CALIB_EN;
    rc_write(ANA_REG_A8, val);

#ifndef SIMU
    uint32_t start = hal_sys_timer_get();
    do {
        rc_read(ANA_REG_AD, &val);
        if (hal_sys_timer_get() - start > MS_TO_TICKS(RC2M_CALIB_TIMEOUT_MS)) {
            ret = 1;
            break;
        }
    } while ((val & RC_1M_CALIB_DONE_RAW_INTR) == 0);
#endif

    // Resume
    val_a4 &= ~(REG_ANA_VOICE_PU_LDO_1M | REG_ANA_VOICE_PU_LDO_1M_DR |
        REG_ANA_VOICE_PU_OSC_1M | REG_ANA_VOICE_PU_OSC_1M_DR);
    rc_write(ANA_REG_A4, val_a4);

    val_a0 &= ~(REG_CLK_OSC_GATE_EN | REG_CLK_RC_1M_GATE_EN | REG_RC_OSC_EN_CLK_ADC_DIG_1M);
    rc_write(ANA_REG_A0, val_a0);

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RC2M_CALIB, false);

    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_RC2M_CALIB);

    return ret;
}

static void rc_fast_wakeup_enable(void)
{
    uint16_t val;

#ifdef RC_USE_VCM
    analog_vcm_enable(ANA_VCM_USER_RC2M);

    rc_read(ANA_REG_A0, &val);
    val |= REG_RC_OSC_VCM_SEL;
    rc_write(ANA_REG_A0, val);
#else
    rc_bandgap_enable(RC_BANDGAP_USER_RC2M, true);

    rc_read(ANA_REG_A0, &val);
    val &= ~REG_RC_OSC_VCM_SEL;
    rc_write(ANA_REG_A0, val);
#endif

    rc_read(ANA_REG_A1, &val);
    val |= REG_RC_OSC_EN_DLATCH_1M | REG_RC_OSC_EN_CLK_BT1700_DIG_1M;
    val |= REG_RC_OSC_BYPASS_COUNTER_1M;
    rc_write(ANA_REG_A1, val);

    rc_read(ANA_REG_A8, &val);
    val = SET_BITFIELD(val, REG_RC_1M_CALIB_MODE, RC2M_CALIB_MODE);
    rc_write(ANA_REG_A8, val);
#ifndef SIMU
    // TODO:
    // If calib fail,
    int ret;
    ret = rc_fast_wakeup_calib();
    if (ret) {
        TRACE(0, "%s: rc_fast_wakeup_calib() fail!!! ret:%d", __func__, ret);
    }
#endif

#ifdef PMU_ITN_DIG_L_ON
    rc_read(ANA_REG_B6, &val);
    val |= REG_RC_OSC_EN_CLK_PMU_DIG_1M;
    rc_write(ANA_REG_B6, val);
#endif
}
#endif

static int _rc_clock_calib(int first_cal)
{
    uint16_t val, val_cfg, val_gate, val_intr;
    uint16_t ftrim_cal, ftrim_fine_cal;
    int ret = 0;

    rc_read(ANA_REG_A4, &val_cfg);
    val_cfg |= REG_ANA_VOICE_PU_LDO_192M | REG_ANA_VOICE_PU_LDO_192M_DR |
        REG_ANA_VOICE_PU_OSC_192M | REG_ANA_VOICE_PU_OSC_192M_DR;
    rc_write(ANA_REG_A4, val_cfg);

    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_RCX8_CALIB);
#ifndef SIMU
    hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
#endif

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RCX8_CALIB, true);

    if (first_cal) {
        rc_read(ANA_REG_AF, &val);
        val = SET_BITFIELD(val, REG_RC_192M_CALIB_MODE, RCX8_FIRST_CALIB_MODE);
        rc_write(ANA_REG_AF, val);
    } else {
        rc_read(ANA_REG_B4, &val);
        ftrim_cal = GET_BITFIELD(val, RC_192M_CALIB_FTRIM);
        ftrim_fine_cal = GET_BITFIELD(val, RC_192M_CALIB_FTRIM_FINE);
        rc_read(ANA_REG_B2, &val);
        val = SET_BITFIELD(val, REG_RC_192M_CALIB_FTRIM, ftrim_cal);
        val = SET_BITFIELD(val, REG_RC_192M_CALIB_FTRIM_FINE, ftrim_fine_cal);
        rc_write(ANA_REG_B2, val);

        rc_read(ANA_REG_AF, &val);
        val = SET_BITFIELD(val, REG_RC_192M_CALIB_MODE, RCX8_CALIB_MODE);
        rc_write(ANA_REG_AF, val);
    }

    rc_read(ANA_REG_A0, &val_gate);
    val_gate |= REG_CLK_OSC_GATE_EN | REG_CLK_RC_192M_GATE_EN;
    rc_write(ANA_REG_A0, val_gate);

    rc_read(ANA_REG_B2, &val_intr);
    val_intr |= REG_RC_192M_CALIB_DONE_INTR_EN;
    rc_write(ANA_REG_B2, val_intr);

    rc_read(ANA_REG_B9, &val);
    val |= PU_RC_192M_32K_CALIB_STOP_CLR;
    rc_write(ANA_REG_B9, val);

    if (first_cal) {
        rc_read(ANA_REG_AF, &val);
        val &= ~REG_RC_192M_CALIB_EN;
        rc_write(ANA_REG_AF, val);
#ifndef SIMU
        hal_sys_timer_delay(1);
#endif
        val |= REG_RC_192M_CALIB_EN;
        rc_write(ANA_REG_AF, val);
    } else {
        rc_read(ANA_REG_BA, &val);
        val = (val & ~REG_RC_32K_CALIB_192M) | RC_32K_CALIB_DR_192M;
        rc_write(ANA_REG_BA, val);
#ifndef SIMU
        hal_sys_timer_delay(1);
#endif
        val |= REG_RC_32K_CALIB_192M | RC_32K_CALIB_DR_192M;
        rc_write(ANA_REG_BA, val);
    }

#ifndef SIMU
    uint32_t start = hal_sys_timer_get();
    do {
        rc_read(ANA_REG_B4, &val);
        if (hal_sys_timer_get() - start > MS_TO_TICKS(RCX8_CALIB_TIMEOUT_MS)) {
            ret = 1;
            break;
        }
    } while ((val & RC_192M_CALIB_DONE_RAW_INTR) == 0);
#endif

    val_intr = (val_intr & ~REG_RC_192M_CALIB_DONE_INTR_EN) | REG_RC_192M_CALIB_DONE_INTR_CLR;
    rc_write(ANA_REG_B2, val_intr);

    // Resume
    val_cfg &= ~(REG_ANA_VOICE_PU_LDO_192M | REG_ANA_VOICE_PU_LDO_192M_DR |
        REG_ANA_VOICE_PU_OSC_192M | REG_ANA_VOICE_PU_OSC_192M_DR);
    rc_write(ANA_REG_A4, val_cfg);

    val_gate &= ~(REG_CLK_OSC_GATE_EN | REG_CLK_RC_192M_GATE_EN);
    rc_write(ANA_REG_A0, val_gate);

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RCX8_CALIB, false);

    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_RCX8_CALIB);

    return ret;
}

int rc_clock_calib(void)
{
    int ret;

    ret = _rc_clock_calib(false);

    return ret;
}

void rc_clock_enable(void)
{
    enum HAL_CMU_CLK_SEL_OSC_USER_T user;
    uint16_t val;

#ifdef RC_USE_VCM
    analog_vcm_enable(ANA_VCM_USER_RCX8);

    rc_read(ANA_REG_B6, &val);
    val |= REG_RC_OSC_VCM_SEL_LDO_192M;
    rc_write(ANA_REG_B6, val);
#else
    rc_read(ANA_REG_A5, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R0SEL, 0x10);
    rc_write(ANA_REG_A5, val);

    rc_read(ANA_REG_A6, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R1SEL, 0x10);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R1SEL_BASE, 0x10);
    rc_write(ANA_REG_A6, val);

    rc_read(ANA_REG_A7, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R2SEL, 0x10);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R2SEL_BASE, 0x10);
    rc_write(ANA_REG_A7, val);

    rc_bandgap_enable(RC_BANDGAP_USER_RCX8, true);

    rc_read(ANA_REG_B6, &val);
    val &= ~REG_RC_OSC_VCM_SEL_LDO_192M;
    rc_write(ANA_REG_B6, val);
#endif

    rc_read(ANA_REG_A2, &val);
    val |= REG_RC_OSC_EN_DLATCH_192M | REG_RC_OSC_EN_CLK_BT1700_DIG_192M;
    val |= REG_RC_OSC_BYPASS_COUNTER_192M;
    rc_write(ANA_REG_A2, val);

#if (RCX8_FREQ_MHZ == 384)
    rc_read(ANA_REG_A0, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_EN_CLK192M_DIV, 0x0);
    rc_write(ANA_REG_A0, val);

    hal_cmu_set_rc_div(2);
#elif (RCX8_FREQ_MHZ == 192)
    rc_read(ANA_REG_A0, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_EN_CLK192M_DIV, 0x1);
    rc_write(ANA_REG_A0, val);

    hal_cmu_set_rc_div(1);
#else
#error "RCX8_FREQ_MHZ should be 384 or 192!"
#endif

#ifndef SIMU
    // TODO:
    // If calib fail,
    int ret;
    ret = _rc_clock_calib(true);
    if (ret) {
        TRACE(0, "%s: fail! ret=%d", __func__, ret);
    }
#endif

#ifdef RC_FAST_WAKEUP
    if (hal_cmu_get_rc_slow_clock_freq_mhz() == 2 ||
#ifdef PMU_ITN_DIG_L_ON
        true ||
#endif
        false) {
        rc_fast_wakeup_enable();
    }
    pmu_fast_wakeup_enable();
#endif

    user = 0;
#ifdef SYS_USE_RC_CLK
    user |= HAL_CMU_CLK_SEL_OSC_USER_SYS;
#endif
#ifdef BTH_USE_RC_CLK
    user |= HAL_CMU_CLK_SEL_OSC_USER_BTH;
#endif
    if (user == 0) {
        user = HAL_CMU_CLK_SEL_OSC_USER_SYS | HAL_CMU_CLK_SEL_OSC_USER_BTH;
    }
    hal_cmu_select_rc_clock(user);
}

void rc_clock_disable(void)
{
#ifdef RC_USE_VCM
    analog_vcm_disable(ANA_VCM_USER_RCX8);
#ifdef RC_FAST_WAKEUP
    analog_vcm_disable(ANA_VCM_USER_RC2M);
#endif
#else
    rc_bandgap_enable(RC_BANDGAP_USER_RCX8, false);
#ifdef RC_FAST_WAKEUP
    rc_bandgap_enable(RC_BANDGAP_USER_RC2M, false);
#endif
#endif
}
