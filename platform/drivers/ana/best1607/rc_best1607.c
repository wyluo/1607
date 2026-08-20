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
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_cmu.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "pmu.h"
#include CHIP_SPECIFIC_HDR(reg_analog)
#include CHIP_SPECIFIC_HDR(rc)
#include CHIP_SPECIFIC_HDR(pmu_itn)

#define rc_read(reg, val)           hal_analogif_reg_read(ANA_REG(reg), val)
#define rc_write(reg, val)          hal_analogif_reg_write(ANA_REG(reg), val)

#define RCX8_FREQ_MHZ               384
#define RCX8_FIRST_CALIB_MODE       0
#define RCX8_CALIB_MODE             0
#define RCX8_CALIB_TIMEOUT_MS       2

#define RC2M_CALIB_MODE             0
#define RC2M_CALIB_TIMEOUT_MS       20

#define RCX8_PU_STABLE_TIME_US      10
#define RC2M_PU_STABLE_TIME_US      10

enum RC_TEMPCOMP_BG_USER_T {
    RC_TEMPCOMP_BG_USER_RCX8 = (1 << 0),
    RC_TEMPCOMP_BG_USER_RC2M = (1 << 1),
};

static uint8_t rc_2m_user_map;

#ifndef RC_USE_VCM
static uint8_t rc_bg_user_map;

static void rc_tempcomp_bandgap_enable(enum RC_TEMPCOMP_BG_USER_T user)
{
    uint16_t val;

    rc_read(ANA_REG_E0, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R0SEL, 0x30);
    rc_write(ANA_REG_E0, val);

    rc_read(ANA_REG_E1, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R1SEL_BASE, 0x30);
    val = SET_BITFIELD(val, REG_RC_OSC_BG_R1SEL, 0x10);
    rc_write(ANA_REG_E1, val);

    if (user & RC_TEMPCOMP_BG_USER_RCX8) {
        rc_read(ANA_REG_B1, &val);
        val = (val & ~REG_RC_OSC_LDO_VCM_SEL_RC_CLK_HIGH) | REG_RC_OSC_EN_BG_RC_CLK_HIGH;
        rc_write(ANA_REG_B1, val);
    }

    if (user & RC_TEMPCOMP_BG_USER_RC2M) {
        rc_read(ANA_REG_A1, &val);
        val |= REG_RC_OSC_EN_BG_RC_CLK_LOW;
        rc_write(ANA_REG_A1, val);

        rc_read(ANA_REG_A2, &val);
        val &= ~REG_RC_OSC_LDO_VCM_SEL_RC_CLK_LOW;
        rc_write(ANA_REG_A2, val);
    }

    if (rc_bg_user_map == 0) {
        rc_read(ANA_REG_A0, &val);
        val |= REG_RC_OSC_EN_BG_RC_CLK;
        rc_write(ANA_REG_A0, val);
    }

    rc_bg_user_map |= user;
}
#endif

static int POSSIBLY_UNUSED rc_2m_clock_calib(void)
{
    uint16_t val, val_cfg, val_gate, val_dig_gate, val_intr;
    int ret = 0;

    rc_read(ANA_REG_A2, &val_cfg);
    val = val_cfg | REG_RC_OSC_EN_OSC_RC_CLK_LOW_REG | REG_RC_OSC_EN_OSC_RC_CLK_LOW_DR |
        REG_RC_OSC_PU_LDO_RC_CLK_LOW_REG | REG_RC_OSC_PU_LDO_RC_CLK_LOW_DR | REG_RC_OSC_EN_ADC_DIG_RC_CLK_LOW;
    rc_write(ANA_REG_A2, val);

#ifdef RC_CLK_ENABLE
    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_RC2M_CALIB);
#endif

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RC2M_CALIB, true);

    rc_read(ANA_REG_A1, &val_gate);
    val = val_gate | REG_RC_OSC_EN_DLATCH_RC_CLK_LOW;
    rc_write(ANA_REG_A1, val);

    rc_read(ANA_REG_8A, &val_dig_gate);
    val = val_dig_gate | REG_RCOSC_CLK_ADC_DIG_LOW_EN | REG_CLK_OSC_RC_LOW_REF_EN;
    rc_write(ANA_REG_8A, val);

    rc_read(ANA_REG_AC, &val);
    val = (val & ~REG_RC_CLK_LOW_CALIB_PU_RC_STOP) | REG_RC_CLK_LOW_CALIB_PU_RC_STOP_DR;
    rc_write(ANA_REG_AC, val);

    rc_read(ANA_REG_BC, &val);
    val |= PU_RC_CLK_HIGH_32K_CALIB_STOP_CLR;
    rc_write(ANA_REG_BC, val);

    rc_read(ANA_REG_A6, &val_intr);
    val = (val_intr & ~REG_RC_CLK_LOW_CALIB_DONE_INTR_EN) | REG_RC_CLK_LOW_CALIB_DONE_INTR_CLR;
    rc_write(ANA_REG_A6, val);
    val |= REG_RC_CLK_LOW_CALIB_DONE_INTR_EN;
    rc_write(ANA_REG_A6, val);

    rc_read(ANA_REG_A2, &val);
    val &= ~REG_RC_CLK_LOW_CALIB_EN;
    rc_write(ANA_REG_A2, val);
    val |= REG_RC_CLK_LOW_CALIB_EN;
    rc_write(ANA_REG_A2, val);

#ifndef SIMU
    uint32_t start;

    start = hal_sys_timer_get();
    do {
        rc_read(ANA_REG_A8, &val);
        if (hal_sys_timer_get() - start > MS_TO_TICKS(RC2M_CALIB_TIMEOUT_MS)) {
            ret = 1;
            break;
        }
    } while ((val & RC_CLK_LOW_CALIB_DONE_RAW_INTR) == 0);
#endif

    val_intr = (val_intr & ~REG_RC_CLK_LOW_CALIB_DONE_INTR_EN) | REG_RC_CLK_LOW_CALIB_DONE_INTR_CLR;
    rc_write(ANA_REG_A6, val_intr);

    rc_write(ANA_REG_A2, val_cfg);

    rc_write(ANA_REG_A1, val_gate);

    rc_write(ANA_REG_8A, val_dig_gate);

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RC2M_CALIB, false);

#ifdef RC_CLK_ENABLE
    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_RC2M_CALIB);
#endif

    return ret;
}

void rc_2m_clock_enable(enum RC_2M_CLOCK_USER_T user)
{
    uint16_t val;

    pmu_itn_bandgap_enable(PMU_ITN_BG_USER_RC2M, true);

#ifndef RC_USE_VCM
    rc_tempcomp_bandgap_enable(RC_TEMPCOMP_BG_USER_RC2M);
#endif

    rc_read(ANA_REG_A6, &val);
    val = SET_BITFIELD(val, REG_RC_CLK_LOW_CALIB_FTRIM_FINE, 0x0);
    val |= REG_RC_CLK_LOW_CALIB_FTRIM_FINE_DR;
    rc_write(ANA_REG_A6, val);

    // Sel OSC as calib ref
    rc_read(ANA_REG_8A, &val);
    val &= ~REG_REF_RC_CLK_LOW_SEL;
    rc_write(ANA_REG_8A, val);

    rc_read(ANA_REG_A2, &val);
    val = SET_BITFIELD(val, REG_RC_CLK_LOW_CALIB_MODE, RC2M_CALIB_MODE);
    val |= REG_RC_CLK_LOW_CALIB_PU_RC_MASK;
    rc_write(ANA_REG_A2, val);

    if (rc_2m_user_map == 0) {
        if (rc_2m_clock_calib()) {
            TRACE(0, "%s: rc_2m_clock_calib() fail!", __func__);
        }
    }
    rc_2m_user_map |= user;

    rc_read(ANA_REG_A2, &val);
    if (user & RC_2M_CLOCK_USER_DIG_FAST_WAKEUP) {
        val |= REG_RC_OSC_EN_CORE_DIG_RC_CLK_LOW;
    }
    if (user & RC_2M_CLOCK_USER_PMU_FAST_WAKEUP) {
        val |= REG_RC_OSC_EN_PMU_DIG_RC_CLK_LOW;
    }
    if (user & RC_2M_CLOCK_USER_VAD) {
        val |= REG_RC_OSC_EN_CORE_DIG_RC_CLK_LOW | REG_RC_OSC_EN_ADC_DIG_RC_CLK_LOW;
        // RC2M always on
        val |= REG_RC_OSC_EN_OSC_RC_CLK_LOW_REG | REG_RC_OSC_EN_OSC_RC_CLK_LOW_DR |
            REG_RC_OSC_PU_LDO_RC_CLK_LOW_REG | REG_RC_OSC_PU_LDO_RC_CLK_LOW_DR;
    }
    rc_write(ANA_REG_A2, val);
}

void rc_2m_clock_disable(enum RC_2M_CLOCK_USER_T user)
{
}

#ifdef RC_CLK_ENABLE
int rc_clock_calib(void)
{
    uint16_t val, val_cfg, val_gate, val_gate2, val_dig_gate, val_intr;
    int ret = 0;

    rc_read(ANA_REG_B3, &val_cfg);
    val_cfg |= REG_RC_OSC_PU_LDO_RC_CLK_HIGH_REG | REG_RC_OSC_PU_LDO_RC_CLK_HIGH_DR |
        REG_RC_OSC_EN_OSC_RC_CLK_HIGH_REG | REG_RC_OSC_EN_OSC_RC_CLK_HIGH_DR;
    rc_write(ANA_REG_B3, val_cfg);

    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_RCX8_CALIB);

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RCX8_CALIB, true);

    rc_read(ANA_REG_B1, &val_gate);
    val_gate |= REG_RC_OSC_EN_48M_ADC_DIG_RC_CLK_HIGH;
    rc_write(ANA_REG_B1, val_gate);

    rc_read(ANA_REG_B0, &val_gate2);
    val_gate2 |= REG_RC_OSC_EN_DLATCH_RC_CLK_HIGH;
    rc_write(ANA_REG_B0, val_gate2);

    rc_read(ANA_REG_89, &val_dig_gate);
    val_dig_gate |= REG_RCOSC_CLK_ADC_DIG_EN | REG_CLK_OSC_RC_HIGH_REF_EN;
    rc_write(ANA_REG_89, val_dig_gate);

    rc_read(ANA_REG_B7, &val_intr);
    val_intr = (val_intr & ~REG_RC_CLK_HIGH_CALIB_DONE_INTR_EN) | REG_RC_CLK_HIGH_CALIB_DONE_INTR_CLR;
    rc_write(ANA_REG_B7, val_intr);
    val_intr |= REG_RC_CLK_HIGH_CALIB_DONE_INTR_EN;
    rc_write(ANA_REG_B7, val_intr);

    rc_read(ANA_REG_B4, &val);
    val &= ~REG_RC_CLK_HIGH_CALIB_EN;
    rc_write(ANA_REG_B4, val);
    val |= REG_RC_CLK_HIGH_CALIB_EN;
    rc_write(ANA_REG_B4, val);

#ifndef SIMU
    uint32_t start;

    start = hal_sys_timer_get();
    do {
        rc_read(ANA_REG_B9, &val);
        if (hal_sys_timer_get() - start > MS_TO_TICKS(RCX8_CALIB_TIMEOUT_MS)) {
            ret = 1;
            break;
        }
    } while ((val & RC_CLK_HIGH_CALIB_DONE_RAW_INTR) == 0);
#endif

    val_intr = (val_intr & ~REG_RC_CLK_HIGH_CALIB_DONE_INTR_EN) | REG_RC_CLK_HIGH_CALIB_DONE_INTR_CLR;
    rc_write(ANA_REG_B7, val_intr);

    val_cfg &= ~(REG_RC_OSC_PU_LDO_RC_CLK_HIGH_REG | REG_RC_OSC_PU_LDO_RC_CLK_HIGH_DR |
            REG_RC_OSC_EN_OSC_RC_CLK_HIGH_REG | REG_RC_OSC_EN_OSC_RC_CLK_HIGH_DR);
    rc_write(ANA_REG_B3, val_cfg);

    val_gate &= ~REG_RC_OSC_EN_48M_ADC_DIG_RC_CLK_HIGH;
    rc_write(ANA_REG_B1, val_gate);

    val_gate2 &= ~REG_RC_OSC_EN_DLATCH_RC_CLK_HIGH;
    rc_write(ANA_REG_B0, val_gate2);

    val_dig_gate &= ~(REG_RCOSC_CLK_ADC_DIG_EN | REG_CLK_OSC_RC_HIGH_REF_EN);
    rc_write(ANA_REG_89, val_dig_gate);

    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_RCX8_CALIB);

    analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_RCX8_CALIB, false);

    return ret;
}

void rc_clock_enable(void)
{
    uint16_t val;

    pmu_itn_bandgap_enable(PMU_ITN_BG_USER_RCX8, true);

#ifndef RC_USE_VCM
    rc_tempcomp_bandgap_enable(RC_TEMPCOMP_BG_USER_RCX8);
#endif

    rc_read(ANA_REG_B2, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_FTRIM_ADJ_RC_CLK_HIGH, 0x0);
    rc_write(ANA_REG_B2, val);

    rc_read(ANA_REG_B0, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_PWR_BIT_RC_CLK_HIGH, 0x3);
    rc_write(ANA_REG_B0, val);

    rc_read(ANA_REG_B4, &val);
    val = SET_BITFIELD(val, REG_RC_CLK_HIGH_CALIB_MODE, RCX8_CALIB_MODE);
    val |= REG_RC_CLK_HIGH_CALIB_PU_RC_MASK;
    rc_write(ANA_REG_B4, val);

    rc_read(ANA_REG_CB, &val);
    val &= ~REG_FLL_PU_RC_MASK;
    rc_write(ANA_REG_CB, val);

    rc_read(ANA_REG_D2, &val);
    val &= ~REG_FLL_RC_CLK_SEL;
    rc_write(ANA_REG_D2, val);

    // Sel OSC as calib ref
    rc_read(ANA_REG_89, &val);
    val &= ~REG_REF_RC_CLK_HIGH_SEL;
    rc_write(ANA_REG_89, val);

    rc_read(ANA_REG_B3, &val);
    val |= REG_RC_OSC_EN_CORE_DIG_RC_CLK_HIGH;
    rc_write(ANA_REG_B3, val);

    if (rc_clock_calib()) {
        TRACE(0, "%s: rc_clock_calib() fail!", __func__);
    }

#ifdef RC_FAST_WAKEUP
    rc_2m_clock_enable(RC_2M_CLOCK_USER_DIG_FAST_WAKEUP);
    pmu_fast_wakeup_enable();
#endif

#ifdef RC_SYS_DIV_2
    rc_read(ANA_REG_B0, &val);
    val |= REG_RC_OSC_EN_DLATCH_RC_CLK_HIGH;
    rc_write(ANA_REG_B0, val);

    rc_read(ANA_REG_B2, &val);
    val = SET_BITFIELD(val, REG_RC_OSC_FREQ_DIV_RC_CLK_HIGH, 0x1);
    rc_write(ANA_REG_B2, val);
#endif

#ifdef SYS_USE_RC_CLK
    hal_cmu_select_rc_clock(HAL_CMU_CLK_SEL_OSC_USER_SYS);
#endif
}

void rc_clock_disable(void)
{
}
#endif
