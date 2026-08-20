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
#include CHIP_SPECIFIC_HDR(pmu_itn)

#define rc_read(reg,val)            hal_analogif_reg_read(ANA_REG(reg),val)
#define rc_write(reg,val)           hal_analogif_reg_write(ANA_REG(reg),val)

#define RCX8_USE_FLL

#define RCX8_FREQ_MHZ               192
#define RCX8_FIRST_CALIB_MODE       0
#define RCX8_CALIB_MODE             2
#define RCX8_CALIB_TIMEOUT_MS       2

#define RC2M_CALIB_MODE             0
#define RC2M_CALIB_TIMEOUT_MS       20

#define RCX8_PU_STABLE_TIME_US      10
#define RC2M_PU_STABLE_TIME_US      10

#ifdef RC_FAST_WAKEUP
static int rc_fast_wakeup_calib(void)
{
    uint16_t val, val_cfg, val_8a, val_a5, val_ab;
    int ret = 0;

    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_RC2M_CALIB);
#ifndef SIMU
    hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
#endif

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RC2M_CALIB, true);

    // Enable RC2M
    rc_read(ANA_REG_A6, &val_cfg);
    val_cfg |= REG_ANA_VOICE_PU_LDO_CLK_LOW | REG_ANA_VOICE_PU_LDO_CLK_LOW_DR |
        REG_ANA_VOICE_PU_OSC_CLK_LOW | REG_ANA_VOICE_PU_OSC_CLK_LOW_DR;
    rc_write(ANA_REG_A6, val_cfg);
#ifndef SIMU
    hal_sys_timer_delay_us(RC2M_PU_STABLE_TIME_US);
#endif

    rc_read(ANA_REG_8A, &val_8a);
    val_8a |= REG_RCOSC_CLK_ADC_DIG_LOW_EN | REG_CLK_OSC_RC_LOW_REF_EN;
    rc_write(ANA_REG_8A, val_8a);

    rc_read(ANA_REG_A5, &val_a5);
    val_a5 |= REG_RC_OSC_EN_ADC_DIG_RC_CLK_LOW;
    rc_write(ANA_REG_A5, val_a5);

    rc_read(ANA_REG_BC, &val);
    val &= ~PU_RC_CLK_LOW_32K_CALIB_STOP_CLR;
    rc_write(ANA_REG_BC, val);
    val |= PU_RC_CLK_LOW_32K_CALIB_STOP_CLR;
    rc_write(ANA_REG_BC, val);

    rc_read(ANA_REG_AB, &val_ab);
    val_ab = (val_ab & ~REG_RC_CLK_LOW_CALIB_DONE_INTR_EN) | REG_RC_CLK_LOW_CALIB_DONE_INTR_CLR;
    rc_write(ANA_REG_AB, val_ab);
    val_ab = (val_ab & ~REG_RC_CLK_LOW_CALIB_DONE_INTR_CLR) | REG_RC_CLK_LOW_CALIB_DONE_INTR_EN;
    rc_write(ANA_REG_AB, val_ab);

    rc_read(ANA_REG_A8, &val);
    val &= ~REG_RC_CLK_LOW_CALIB_EN;
    rc_write(ANA_REG_A8, val);
#ifndef SIMU
    hal_sys_timer_delay(1);
#endif
    val |= REG_RC_CLK_LOW_CALIB_EN;
    rc_write(ANA_REG_A8, val);

#ifndef SIMU
    uint32_t start = hal_sys_timer_get();
    do {
        rc_read(ANA_REG_AD, &val);
        if (hal_sys_timer_get() - start > MS_TO_TICKS(RC2M_CALIB_TIMEOUT_MS)) {
            ret = 1;
            break;
        }
    } while ((val & RC_CLK_LOW_CALIB_DONE_RAW_INTR) == 0);
#endif

    val_ab = (val_ab & ~REG_RC_CLK_LOW_CALIB_DONE_INTR_EN) | REG_RC_CLK_LOW_CALIB_DONE_INTR_EN;
    rc_write(ANA_REG_AB, val_ab);

    val_cfg &= ~(REG_ANA_VOICE_PU_LDO_CLK_LOW | REG_ANA_VOICE_PU_LDO_CLK_LOW_DR |
        REG_ANA_VOICE_PU_OSC_CLK_LOW | REG_ANA_VOICE_PU_OSC_CLK_LOW_DR);
    rc_write(ANA_REG_A6, val_cfg);

    val_8a &= ~(REG_RCOSC_CLK_ADC_DIG_LOW_EN | REG_CLK_OSC_RC_LOW_REF_EN);
    rc_write(ANA_REG_8A, val_8a);

    val_a5 &= ~REG_RC_OSC_EN_ADC_DIG_RC_CLK_LOW;
    rc_write(ANA_REG_A5, val_a5);

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RC2M_CALIB, false);

    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_RC2M_CALIB);

    return ret;
}

static void rc_fast_wakeup_enable(void)
{
    uint16_t val;

    pmu_itn_bandgap_enable(PMU_ITN_BG_USER_RC2M, true);

    rc_read(ANA_REG_A5, &val);
    val |= REG_RC_OSC_LDO_VCM_SEL_RC_CLK_LOW | REG_RC_OSC_EN_CORE_DIG_RC_CLK_LOW;
    val |= REG_RC_OSC_EN_PMU_DIG_RC_CLK_LOW;
    rc_write(ANA_REG_A5, val);

    rc_read(ANA_REG_A1, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_PWR_BIT_RC_CLK_LOW, 0x0);
    val |= REG_RC_OSC_EN_DLATCH_RC_CLK_LOW;
    rc_write(ANA_REG_A1, val);

    rc_read(ANA_REG_8A, &val);
    val &= ~REG_REF_RC_CLK_LOW_SEL;
    rc_write(ANA_REG_8A, val);

    rc_read(ANA_REG_A8, &val);
    val = SET_BITFIELD(val, REG_RC_CLK_LOW_CALIB_MODE, RC2M_CALIB_MODE);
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
}
#endif

#ifdef RCX8_USE_FLL
static int rc_fll_clock_calib(int first_cal)
{
    uint16_t val, val_gate, val_gate2, val_gate3;

    // FLL calib once is enough
    if (!first_cal) {
        return 0;
    }

    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_RCX8_CALIB);
#ifndef SIMU
    hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
#endif

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RCX8_CALIB, true);

    rc_read(ANA_REG_C5, &val);
    val = SET_BITFIELD(val, REG_FLL_CALIB_MODE, RCX8_FIRST_CALIB_MODE);
    rc_write(ANA_REG_C5, val);

    rc_read(ANA_REG_C1, &val_gate);
    val_gate |= REG_FLL_EN_CLK_48M_CALIB_DIG;
    rc_write(ANA_REG_C1, val_gate);

    rc_read(ANA_REG_88, &val_gate2);
    val_gate2 = (val_gate2 & ~REG_REF_FLL_CLK_SEL) | REG_FLL_CLK_CALIB_6M_DIG_EN;
    rc_write(ANA_REG_88, val_gate2);

    rc_read(ANA_REG_A0, &val_gate3);
    val_gate3 |= AON_REG_CLK_OSC_GATE_EN;
    rc_write(ANA_REG_A0, val_gate3);

    rc_read(ANA_REG_C5, &val);
    val &= ~REG_FLL_CALIB_EN;
    rc_write(ANA_REG_C5, val);
#ifndef SIMU
    hal_sys_timer_delay(1);
#endif
    val |= REG_FLL_CALIB_EN;
    rc_write(ANA_REG_C5, val);

    // TODO:
    // Interface not support calib done flag
    hal_sys_timer_delay(MS_TO_TICKS(RCX8_CALIB_TIMEOUT_MS));

    val_gate &= ~REG_FLL_EN_CLK_48M_CALIB_DIG;
    rc_write(ANA_REG_C1, val_gate);

    val_gate2 &= ~REG_FLL_CLK_CALIB_6M_DIG_EN;
    rc_write(ANA_REG_88, val_gate2);

    val_gate3 &= ~AON_REG_CLK_OSC_GATE_EN;
    rc_write(ANA_REG_A0, val_gate3);

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RCX8_CALIB, false);

    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_RCX8_CALIB);

    return 0;
}
#endif

static int _rc_clock_calib(int first_cal)
{
    uint16_t val, val_cfg, val_gate, val_intr, val_gate2;
    uint16_t ftrim_cal, ftrim_fine_cal;
    int ret = 0;

#ifdef RCX8_USE_FLL
    ret = rc_fll_clock_calib(first_cal);
    return ret;
#endif

    // Enable RCX8
    rc_read(ANA_REG_A6, &val_cfg);
    val_cfg |= REG_ANA_VOICE_PU_LDO_CLK_HIGH | REG_ANA_VOICE_PU_LDO_CLK_HIGH_DR |
        REG_ANA_VOICE_PU_OSC_CLK_HIGH | REG_ANA_VOICE_PU_OSC_CLK_HIGH_DR;
    rc_write(ANA_REG_A6, val_cfg);

    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_RCX8_CALIB);
#ifndef SIMU
    hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
#endif

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RCX8_CALIB, true);

    if (first_cal) {
        rc_read(ANA_REG_AF, &val);
        val = SET_BITFIELD(val, REG_RC_CLK_HIGH_CALIB_MODE, RCX8_FIRST_CALIB_MODE);
        rc_write(ANA_REG_AF, val);
    } else {
        rc_read(ANA_REG_B4, &val);
        ftrim_cal = GET_BITFIELD(val, RC_CLK_HIGH_CALIB_FTRIM);
        ftrim_fine_cal = GET_BITFIELD(val, RC_CLK_HIGH_CALIB_FTRIM_FINE);

        rc_read(ANA_REG_B2, &val);
        val = SET_BITFIELD(val, REG_RC_CLK_HIGH_CALIB_FTRIM, ftrim_cal);
        val = SET_BITFIELD(val, REG_RC_CLK_HIGH_CALIB_FTRIM_FINE, ftrim_fine_cal);
        rc_write(ANA_REG_B2, val);

        rc_read(ANA_REG_AF, &val);
        val = SET_BITFIELD(val, REG_RC_CLK_HIGH_CALIB_MODE, RCX8_CALIB_MODE);
        rc_write(ANA_REG_AF, val);
    }

    rc_read(ANA_REG_89, &val_gate);
    val_gate |= REG_RCOSC_CLK_ADC_DIG_EN | REG_CLK_OSC_RC_HIGH_REF_EN;
    rc_write(ANA_REG_89, val_gate);

    rc_read(ANA_REG_A3, &val_gate2);
    val_gate2 |= REG_RC_OSC_EN_48M_ADC_DIG_RC_CLK_HIGH;
    rc_write(ANA_REG_A3, val_gate2);

    rc_read(ANA_REG_B2, &val_intr);
    val_intr |= REG_RC_CLK_HIGH_CALIB_DONE_INTR_EN;
    rc_write(ANA_REG_B2, val_intr);

    rc_read(ANA_REG_B9, &val);
    val |= PU_RC_CLK_HIGH_32K_CALIB_STOP_CLR;
    rc_write(ANA_REG_B9, val);

    rc_read(ANA_REG_AF, &val);
    val &= ~REG_RC_CLK_HIGH_CALIB_EN;
    rc_write(ANA_REG_AF, val);
#ifndef SIMU
    hal_sys_timer_delay(1);
#endif
    val |= REG_RC_CLK_HIGH_CALIB_EN;
    rc_write(ANA_REG_AF, val);

#ifndef SIMU
    uint32_t start = hal_sys_timer_get();
    do {
        rc_read(ANA_REG_B4, &val);
        if (hal_sys_timer_get() - start > MS_TO_TICKS(RCX8_CALIB_TIMEOUT_MS)) {
            ret = 1;
            break;
        }
    } while ((val & RC_CLK_HIGH_CALIB_DONE_RAW_INTR) == 0);
#endif

    val_intr = (val_intr & ~REG_RC_CLK_HIGH_CALIB_DONE_INTR_EN) | REG_RC_CLK_HIGH_CALIB_DONE_INTR_CLR;
    rc_write(ANA_REG_B2, val_intr);

    // Resume
    val_cfg &= ~(REG_ANA_VOICE_PU_LDO_CLK_HIGH | REG_ANA_VOICE_PU_LDO_CLK_HIGH_DR |
        REG_ANA_VOICE_PU_OSC_CLK_HIGH | REG_ANA_VOICE_PU_OSC_CLK_HIGH_DR);
    rc_write(ANA_REG_A6, val_cfg);

    val_gate &= ~(REG_RCOSC_CLK_ADC_DIG_EN | REG_CLK_OSC_RC_HIGH_REF_EN);
    rc_write(ANA_REG_89, val_gate);

    val_gate2 &= ~REG_RC_OSC_EN_48M_ADC_DIG_RC_CLK_HIGH;
    rc_write(ANA_REG_A3, val_gate2);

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

#if (RCX8_FREQ_MHZ != 192)
#error "RCX8_FREQ_MHZ should be 192!"
#endif

    pmu_itn_bandgap_enable(PMU_ITN_BG_USER_RCX8, true);

#ifdef RCX8_USE_FLL
    rc_read(ANA_REG_D3, &val);
    val |= PU_RC_CALIB_RC_FLL_MASK;
    rc_write(ANA_REG_D3, val);

    rc_read(ANA_REG_D2, &val);
    val = SET_BITFIELD(val, REG_FLL_VCO_SPD, 0x6);
    rc_write(ANA_REG_D2, val);

    rc_read(ANA_REG_D3, &val);
    val = SET_BITFIELD(val, REG_FLL_LDO_VOUT_SEL, 0x4);
    rc_write(ANA_REG_D3, val);

    // Sel OSC as ref
    rc_read(ANA_REG_88, &val);
    val |= REG_CLK_OSC_FLL_REF_EN;
    rc_write(ANA_REG_88, val);

    // FLL freq 48M
    rc_read(ANA_REG_C6, &val);
    val = SET_BITFIELD(val, REG_FLL_CALIB_GOAL_CNT_15_0, 0xFFF);
    rc_write(ANA_REG_C6, val);

    // OSC freq 6M
    rc_read(ANA_REG_C7, &val);
    val = SET_BITFIELD(val, REG_FLL_CALIB_REF_CNT, 0x1FF);
    rc_write(ANA_REG_C7, val);

    rc_read(ANA_REG_C1, &val);
    val |= REG_FLL_EN_COUNTER_DLATCH;
    rc_write(ANA_REG_C1, val);

    rc_read(ANA_REG_D2, &val);
    val |= REG_FLL_RC_CLK_SEL;
    rc_write(ANA_REG_D2, val);

    rc_read(ANA_REG_CB, &val);
    val |= REG_FLL_PU_RC_MASK;
    rc_write(ANA_REG_CB, val);

    rc_read(ANA_REG_C1, &val);
    val = SET_BITFIELD(val,REG_FLL_FREQ_SEL, 0x2);
    rc_write(ANA_REG_C1, val);

    rc_read(ANA_REG_C2, &val);
    val |= REG_FLL_EN_CLK_CORE_DIG;
    rc_write(ANA_REG_C2, val);
#else
    // Sel vref_0p6 as ldo ldo ref
    // Gate RC384m2intf
    // Set ldo 0.8V
    rc_read(ANA_REG_A3, &val);
    val |= REG_RC_OSC_LDO_VCM_SEL_RC_CLK_HIGH | REG_RC_OSC_EN_CORE_DIG_RC_CLK_HIGH;
    val = SET_BITFIELD(val, REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_HIGH, 0x4);
    rc_write(ANA_REG_A3, val);

    // Trim
    rc_read(ANA_REG_A4, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_FTRIM_ADJ_RC_CLK_HIGH, 0x5);
    rc_write(ANA_REG_A4, val);

    rc_read(ANA_REG_A2, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_PWR_BIT_RC_CLK_LOW, 0x3);
    val |= REG_RC_OSC_EN_DLATCH_RC_CLK_HIGH;
    rc_write(ANA_REG_A2, val);

    // Sel OSC as calib ref
    rc_read(ANA_REG_89, &val);
    val &= ~REG_REF_RC_CLK_HIGH_SEL;
    rc_write(ANA_REG_89, val);

    // Sel calib mode
    rc_read(ANA_REG_AF, &val);
    val = SET_BITFIELD(val, REG_RC_CLK_HIGH_CALIB_MODE, RCX8_CALIB_MODE);
    val |= REG_RC_CLK_HIGH_CALIB_PU_RC_MASK;
    rc_write(ANA_REG_AF, val);

    rc_read(ANA_REG_CB, &val);
    val &= ~REG_FLL_PU_RC_MASK;
    rc_write(ANA_REG_CB, val);

    rc_read(ANA_REG_A4, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_FREQ_DIV_RC_CLK_HIGH, 0x2);
    rc_write(ANA_REG_A4, val);
#endif

#ifndef SIMU
    // TODO:
    // If calib fail,
    int ret;
    ret = _rc_clock_calib(true);
    if (ret) {
        TRACE(0, "%s: rc_clock_calib() fail!!! ret:%d", __func__, ret);
    }
#endif

#ifdef RC_FAST_WAKEUP
    rc_fast_wakeup_enable();
    pmu_fast_wakeup_enable();
#endif

    user = 0;
#ifdef SYS_USE_RC_CLK
    user |= HAL_CMU_CLK_SEL_OSC_USER_SYS;
#endif
#ifdef HP_USE_RC_CLK
    user |= HAL_CMU_CLK_SEL_OSC_USER_HP;
#endif
    if (user == 0) {
        user = HAL_CMU_CLK_SEL_OSC_USER_SYS | HAL_CMU_CLK_SEL_OSC_USER_HP;
    }
    hal_cmu_select_rc_clock(user);
}

void rc_clock_disable(void)
{
    pmu_itn_bandgap_enable(PMU_ITN_BG_USER_RCX8, false);
}
