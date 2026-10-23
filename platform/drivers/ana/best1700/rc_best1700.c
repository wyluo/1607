/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include CHIP_SPECIFIC_HDR(reg_rc)
#include CHIP_SPECIFIC_HDR(rc)

#define rc_read(reg, val)                   hal_analogif_reg_read(RC_REG(reg), val)
#define rc_write(reg, val)                  hal_analogif_reg_write(RC_REG(reg), val)

#define RC192M_COUNTER_BYPASS
// #define RC192M_VREF_USE_VCM

#ifdef RC_CLK_ENABLE
int rc_fast_wakeup_calib(void)
{
    uint16_t val;
    uint32_t start;
    uint32_t timeout = MS_TO_TICKS(50);

    // pu osc, pd after calib
    analog_pu_osc(1);

    rc_read(RC_REG_02, &val);
    val |= REG_CLK_OSC_GATE_EN | REG_CLK_RC_1M_GATE_EN;
    rc_write(RC_REG_02, val);

    rc_read(RC_REG_02, &val);
    val |= REG_RC_OSC_EN_CLK_ADC_DIG_1M;
    rc_write(RC_REG_02, val);

    rc_read(RC_REG_13, &val);
    val |= REG_RC_1M_CALIB_DONE_INTR_EN;
    rc_write(RC_REG_13, val);

    rc_read(RC_REG_10, &val);
    val = SET_BITFIELD(val, REG_RC_1M_CALIB_MODE, 0);
    rc_write(RC_REG_10, val);

    rc_read(RC_REG_10, &val);
    val |= REG_RC_1M_CALIB_EN;
    rc_write(RC_REG_10, val);

    start = hal_sys_timer_get();
    do {
        rc_read(RC_REG_15, &val);
        if (hal_sys_timer_get() - start > timeout) {
            return 1;
        }
    } while ((val & RC_1M_CALIB_DONE_RAW_INTR) == 0);

    rc_read(RC_REG_13, &val);
    val |= REG_RC_1M_CALIB_DONE_INTR_CLR;
    rc_write(RC_REG_13, val);

    // end rc calib
    rc_read(RC_REG_02, &val);
    val &= ~(REG_CLK_OSC_GATE_EN | REG_CLK_RC_1M_GATE_EN);
    rc_write(RC_REG_02, val);

    rc_read(RC_REG_02, &val);
    val &= ~REG_RC_OSC_EN_CLK_ADC_DIG_1M;
    rc_write(RC_REG_02, val);

    analog_pu_osc(0);

    return 0;
}

void rc_fast_wakeup_enable(void)
{
    uint16_t val;

    // rcosc 2m to digital
    rc_read(RC_REG_02, &val);
    val |= REG_RC_OSC_VCM_SEL;
    rc_write(RC_REG_02, val);

    rc_read(RC_REG_03, &val);
    val &= ~REG_RC_OSC_BYPASS_COUNTER_1M;
    rc_write(RC_REG_03, val);
#ifndef SIMU
    osDelay(50);
#endif

    // open LDO & gate
    rc_read(RC_REG_07, &val);
    val |= REG_ANA_VOICE_PU_LDO_1M | REG_ANA_VOICE_PU_LDO_1M_DR;
    rc_write(RC_REG_07, val);

    rc_read(RC_REG_07, &val);
    val |= REG_ANA_VOICE_PU_OSC_1M | REG_ANA_VOICE_PU_OSC_1M_DR;
    rc_write(RC_REG_07, val);
#ifndef SIMU
    osDelay(100);
#endif

    rc_read(RC_REG_03, &val);
    val |= REG_RC_OSC_EN_CLK_BT1700_DIG_1M;
    rc_write(RC_REG_03, val);

    // rcosc 2m to pmu
    rc_read(RC_REG_27, &val);
    val |= REG_RC_OSC_EN_CLK_PMU_DIG_1M;
    rc_write(RC_REG_27, val);

#ifndef SIMU
    int ret = rc_fast_wakeup_calib();
    if (ret) {
        SAFE_PROGRAM_STOP();
    }
#endif

    pmu_rc_fast_wakeup_enable();
}

int rc_clock_calib(void)
{
    uint16_t val;
    uint32_t start;
    uint32_t timeout = MS_TO_TICKS(50);

    // pu osc, pd after calib
    analog_pu_osc(1);

    // open rc calib gate
    rc_read(RC_REG_02, &val);
    val |= REG_CLK_RC_192M_GATE_EN;
    rc_write(RC_REG_02, val);

    rc_read(RC_REG_02, &val);
    val |= REG_CLK_OSC_GATE_EN;
    rc_write(RC_REG_02, val);

    rc_read(RC_REG_23, &val);
    val |= REG_RC_192M_CALIB_DONE_INTR_EN;
    rc_write(RC_REG_23, val);

    rc_read(RC_REG_20, &val);
    val = SET_BITFIELD(val, REG_RC_192M_CALIB_MODE, 0);
    rc_write(RC_REG_20, val);

    rc_read(RC_REG_20, &val);
    val &= ~REG_RC_192M_CALIB_EN;
    rc_write(RC_REG_20, val);
    val |= REG_RC_192M_CALIB_EN;
    rc_write(RC_REG_20, val);

    start = hal_sys_timer_get();
    do {
        rc_read(RC_REG_25, &val);
        if (hal_sys_timer_get() - start > timeout) {
            return 1;
        }
    } while ((val & REG_RC_192M_CALIB_DONE_RAW_INTR) == 0);

    // end rc calib
    rc_read(RC_REG_23, &val);
    val |= REG_RC_192M_CALIB_DONE_INTR_CLR;
    rc_write(RC_REG_23, val);

    analog_pu_osc(0);

    rc_read(RC_REG_02, &val);
    val &= ~REG_CLK_OSC_GATE_EN;
    rc_write(RC_REG_02, val);

    return 0;
}

void rc_clock_enable(void)
{
    uint16_t val;
    enum HAL_CMU_CLK_SEL_OSC_USER_T user;

    //rc clock temperature compensation
    rc_read(RC_REG_08, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R0SEL, 0x10);
    rc_write(RC_REG_08, val);

    rc_read(RC_REG_09, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R1SEL, 0x10);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R1SEL_BASE, 0x10);
    rc_write(RC_REG_09, val);

    rc_read(RC_REG_0A, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R2SEL, 0x10);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R2SEL_BASE, 0x10);
    rc_write(RC_REG_0A, val);

    rc_read(RC_REG_02, &val);
    val |= REG_RC_OSC_EN_BG_CLKRC;
    rc_write(RC_REG_02, val);

    rc_read(RC_REG_04, &val);
    val |= REG_RC_OSC_EN_BG_CLKRC192M;
    rc_write(RC_REG_04, val);

#ifdef RC192M_VREF_USE_VCM
    analog_vcm_enable(ANA_VCM_USER_RC);

    rc_read(RC_REG_27, &val);
    val |= REG_RC_OSC_VCM_SEL_LDO_192M;
    rc_write(RC_REG_27, val);
#else
    rc_read(RC_REG_27, &val);
    val &= ~REG_RC_OSC_VCM_SEL_LDO_192M;
    rc_write(RC_REG_27, val);
#endif

#ifndef SIMU
    osDelay(50);
#endif

    // decrease ldo volt and open cnter
    rc_read(RC_REG_04, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_PWR_BIT_192M, 0);
#ifdef RC192M_COUNTER_BYPASS
    val &= ~REG_RC_OSC_EN_DLATCH_192M;
    val |= REG_RC_OSC_BYPASS_COUNTER_192M;
#else
    val = SET_BITFIELD(val, REG_RC_OSC_COUNTER_SEL_192M, 6);
    val |= REG_RC_OSC_EN_DLATCH_192M;
    val &= ~REG_RC_OSC_BYPASS_COUNTER_192M;
#endif
    rc_write(RC_REG_04, val);

#ifndef SIMU
    osDelay(50);
#endif

    // open rc ldo and gate
    rc_read(RC_REG_07, &val);
    val |= (REG_ANA_VOICE_PU_OSC_192M_DR | REG_ANA_VOICE_PU_OSC_192M | REG_ANA_VOICE_PU_LDO_192M_DR | REG_ANA_VOICE_PU_LDO_192M);
    rc_write(RC_REG_07, val);

#ifndef SIMU
    osDelay(100);
#endif

    // open gate from ana rc to dig gate
    rc_read(RC_REG_04, &val);
    val |= REG_RC_OSC_EN_CLK_BT1700_DIG_192M;
    rc_write(RC_REG_04, val);

#ifndef SIMU
    int ret = rc_clock_calib();
    if (ret) {
        SAFE_PROGRAM_STOP();
    }
#endif

#ifdef RC_FAST_WAKEUP
    rc_fast_wakeup_enable();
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

    rc_read(RC_REG_07, &val);
    val = (val & ~REG_ANA_VOICE_PU_OSC_192M_DR) | REG_ANA_VOICE_PU_OSC_192M;
#ifdef RC_FAST_WAKEUP
    // LDO always on to speed up rc192m clock setup.(100nA@Icodec)
    val |= REG_ANA_VOICE_PU_LDO_192M_DR | REG_ANA_VOICE_PU_LDO_192M;
#else
    val = (val & ~REG_ANA_VOICE_PU_LDO_192M_DR) | REG_ANA_VOICE_PU_LDO_192M;
#endif
    rc_write(RC_REG_07, val);
}

void rc_clock_disable(void)
{
#ifdef RC192M_VREF_USE_VCM
    analog_vcm_disable(ANA_VCM_USER_RC);
#endif
}
#endif
