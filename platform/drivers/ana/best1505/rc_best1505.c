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
#include CHIP_SPECIFIC_HDR(reg_pmu)
#include CHIP_SPECIFIC_HDR(rc)

#define rc_read(reg,val)            hal_analogif_reg_read(PMU_REG(reg),val)
#define rc_write(reg,val)           hal_analogif_reg_write(PMU_REG(reg),val)

#define RCX8_USE_FLL

#define RCX8_FREQ_MHZ               384
#define RCX8_FIRST_CALIB_MODE       0
#define RCX8_CALIB_MODE             0
#define RCX8_CALIB_TIMEOUT_MS       20

#define RC2M_CALIB_MODE             0
#define RC2M_CALIB_TIMEOUT_MS       20

#define RCX8_PU_STABLE_TIME_US      10
#define RC2M_PU_STABLE_TIME_US      10

#define RC_AGPIO_CLKOUT_PIN         HAL_IOMUX_PIN_P4_1

enum RC_ANA_CLOCK_OUT_ID_T {
    RC_ANA_CLOCK_OUT_RCX8,
    RC_ANA_CLOCK_OUT_RC2M,
};

static uint8_t rc_2m_user_map;

// RC384M/FLL384M clkout freq is 187.5KHz
// RC2M clkout freq is 62.5KHz
static void POSSIBLY_UNUSED rc_set_analog_gpio_clkout(enum RC_ANA_CLOCK_OUT_ID_T id)
{
    uint16_t val;

    if (id == RC_ANA_CLOCK_OUT_RCX8) {
        rc_read(PMU_REG_F3, &val);
        val |= REG_RCOSC_CLK_AGPIO_TEST_SEL;
        rc_write(PMU_REG_F3, val);

        rc_read(PMU_REG_FA, &val);
        val |= REG_384M_EN_CLK_AGPIO_TEST | REG_384M_EN_CLK_DLATCH;
        val = SET_BITFIELD(val, REG_384M_OSC_FR, 0x4);
        rc_write(PMU_REG_FA, val);
    } else {
        rc_read(PMU_REG_F3, &val);
        val &= ~REG_RCOSC_CLK_AGPIO_TEST_SEL;
        rc_write(PMU_REG_F3, val);

        rc_read(PMU_REG_RCOSC_2M_CFG, &val);
        val |= REG_RCOSC_2M_EN_CLK_AGPIO_TEST | REG_RCOSC_2M_EN_CLK_DLATCH;
        rc_write(PMU_REG_RCOSC_2M_CFG, val);
    }

    hal_iomux_set_analog_io(RC_AGPIO_CLKOUT_PIN);
}

#ifndef SIMU
static int rc_2m_clock_calib(void)
{
    int ret = 0;
    uint16_t val, val_cfg, val_199, val_193;

    rc_read(PMU_REG_RCOSC_2M_CFG, &val_cfg);
    val = val_cfg | REG_RCOSC_2M_PU_LDO | REG_RCOSC_2M_PU_LDO_DR | REG_RCOSC_2M_EN | REG_RCOSC_2M_EN_DR;
    val |= REG_RCOSC_2M_EN_CLK_PMU;
    rc_write(PMU_REG_RCOSC_2M_CFG, val);
    hal_sys_timer_delay_us(RC2M_PU_STABLE_TIME_US);

#ifndef RC_CAL_USE_EXT_32K
    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_RC2M_CALIB);
    hal_cmu_dcdc_clock_enable(HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB);
#endif

    rc_read(PMU_REG_199, &val_199);
    val_199 |= REG_RC2M_CALIB_CLK_OSC_EN | REG_RCOSC_2M_CALIB_GATE | REG_SOFT_RESETN_CALIB_RC2M;
    rc_write(PMU_REG_199, val_199);

    rc_read(PMU_REG_193, &val_193);
    val_193 |= REG_RC_2M_CALIB_DONE_INTR_EN;
    rc_write(PMU_REG_193, val_193);

    rc_read(PMU_REG_190, &val);
    val &= ~REG_RC_2M_CALIB_EN;
    rc_write(PMU_REG_190, val);
    val |= REG_RC_2M_CALIB_EN;
    rc_write(PMU_REG_190, val);

    uint32_t start = hal_sys_timer_get();
    do {
        rc_read(PMU_REG_RC2M_CAL_RESULT, &val);
        if (hal_sys_timer_get() - start > MS_TO_TICKS(RC2M_CALIB_TIMEOUT_MS)) {
            ret = 1;
            break;
        }
    } while ((val & RC_2M_CALIB_DONE_RAW_INTR) == 0);

    val_193 = (val_193 & ~REG_RC_2M_CALIB_DONE_INTR_EN) | REG_RC_2M_CALIB_DONE_INTR_CLR;
    rc_write(PMU_REG_193, val_193);

    val_199 &= ~(REG_RC2M_CALIB_CLK_OSC_EN | REG_RCOSC_2M_CALIB_GATE);
    rc_write(PMU_REG_199, val_199);

    rc_write(PMU_REG_RCOSC_2M_CFG, val_cfg);

#ifndef RC_CAL_USE_EXT_32K
    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_RC2M_CALIB);
    hal_cmu_dcdc_clock_disable(HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB);
#endif

    return ret;
}

static int _rc_clock_calib(int first_cal)
{
    int ret = 0;
    uint16_t val, val_fb, val_fa;
#ifdef RCX8_USE_FLL
    uint16_t val_fc, val_18c, val_183;
#else
    uint16_t val_179, val_173;
#endif

    if (!first_cal) {
        return 0;
    }

#ifdef RCX8_USE_FLL
    rc_read(PMU_REG_FC, &val_fc);
    val_fc |= REG_FLL_384M_PU_AMP | REG_FLL_384M_PU_AMP_DR | REG_FLL_384M_PU_VCO | REG_FLL_384M_PU_VCO_DR;
    val_fc |= REG_FLL_384M_PU_DIG | REG_FLL_384M_PU_DIG_DR;
    rc_write(PMU_REG_FC, val_fc);

    rc_read(PMU_REG_FB, &val_fb);
    val_fb |= REG_RCOSC_384M_PU_LDO | REG_RCOSC_384M_PU_LDO_DR;
    rc_write(PMU_REG_FB, val_fb);
#else
    rc_read(PMU_REG_FB, &val_fb);
    val_fb |= REG_RCOSC_384M_PU_LDO | REG_RCOSC_384M_PU_LDO_DR | REG_RCOSC_384M_EN_OSC | REG_RCOSC_384M_EN_OSC_DR;
    rc_write(PMU_REG_FB, val_fb);
#endif
    hal_sys_timer_delay_us(RCX8_PU_STABLE_TIME_US);

#ifndef RC_CAL_USE_EXT_32K
    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_RCX8_CALIB);
    hal_cmu_dcdc_clock_enable(HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB);
#endif

    rc_read(PMU_REG_FA, &val_fa);
    val_fa |= REG_384M_EN_CLK_RAMP_6M | REG_384M_EN_CLK_DLATCH;
    rc_write(PMU_REG_FA, val_fa);

#ifdef RCX8_USE_FLL
    rc_read(PMU_REG_18C, &val_18c);
    val_18c |= REG_FLL384M_CALIB_CLK_OSC_EN | REG_FLL384M_CALIB_GATE | REG_SOFT_RESETN_CALIB_FLL384M;
    rc_write(PMU_REG_18C, val_18c);

    rc_read(PMU_REG_183, &val_183);
    val_183 |= REG_FLL_384M_CALIB_DONE_INTR_EN;
    rc_write(PMU_REG_183, val_183);

    rc_read(PMU_REG_180, &val);
    val &= ~REG_FLL_384M_CALIB_EN;
    rc_write(PMU_REG_180, val);
    val |= REG_FLL_384M_CALIB_EN;
    rc_write(PMU_REG_180, val);
#else
    rc_read(PMU_REG_179, &val_179);
    val_179 |= REG_RC384M_CALIB_CLK_OSC_EN | REG_RCOSC_384M_CALIB_GATE | REG_SOFT_RESETN_CALIB_RC384M;
    rc_write(PMU_REG_179, val_179);

    rc_read(PMU_REG_173, &val_173);
    val_173 |= REG_RC_384M_CALIB_DONE_INTR_EN;
    rc_write(PMU_REG_173, val_173);

    rc_read(PMU_REG_170, &val);
    val &= ~REG_RC_384M_CALIB_EN;
    rc_write(PMU_REG_170, val);
    val |= REG_RC_384M_CALIB_EN;
    rc_write(PMU_REG_170, val);
#endif

    uint32_t start = hal_sys_timer_get();
    do {
#ifdef RCX8_USE_FLL
        rc_read(PMU_REG_FLL_CAL_RESULT, &val);
#else
        rc_read(PMU_REG_RC_CAL_RESULT, &val);
#endif
        if (hal_sys_timer_get() - start > MS_TO_TICKS(RCX8_CALIB_TIMEOUT_MS)) {
            ret = 1;
            break;
        }
    } while ((val & FLL_384M_CALIB_DONE_RAW_INTR) == 0);

    // Resume
#ifdef RCX8_USE_FLL
    val_183 = (val_183 & ~REG_FLL_384M_CALIB_DONE_INTR_EN) | REG_FLL_384M_CALIB_DONE_INTR_CLR;
    rc_write(PMU_REG_183, val_183);

    val_18c &= ~(REG_FLL384M_CALIB_CLK_OSC_EN | REG_FLL384M_CALIB_GATE);
    rc_write(PMU_REG_18C, val_18c);

    val_fc &= ~(REG_FLL_384M_PU_AMP | REG_FLL_384M_PU_AMP_DR | REG_FLL_384M_PU_VCO | REG_FLL_384M_PU_VCO_DR);
    val_fc &= ~(REG_FLL_384M_PU_DIG | REG_FLL_384M_PU_DIG_DR);
    rc_write(PMU_REG_FC, val_fc);

    val_fb &= ~(REG_RCOSC_384M_PU_LDO | REG_RCOSC_384M_PU_LDO_DR);
    rc_write(PMU_REG_FB, val_fb);
#else
    val_173 = (val_173 & ~REG_RC_384M_CALIB_DONE_INTR_EN) | REG_RC_384M_CALIB_DONE_INTR_CLR;
    rc_write(PMU_REG_173, val_173);

    val_179 &= ~(REG_RC384M_CALIB_CLK_OSC_EN | REG_RCOSC_384M_CALIB_GATE);
    rc_write(PMU_REG_179, val_179);

    val_fb &= ~(REG_RCOSC_384M_PU_LDO | REG_RCOSC_384M_PU_LDO_DR | REG_RCOSC_384M_EN_OSC | REG_RCOSC_384M_EN_OSC_DR);
    rc_write(PMU_REG_FB, val_fb);
#endif

    val_fa &= ~REG_384M_EN_CLK_RAMP_6M;
    rc_write(PMU_REG_FA, val_fa);

#ifndef RC_CAL_USE_EXT_32K
    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_RCX8_CALIB);
    hal_cmu_dcdc_clock_disable(HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB);
#endif

    return ret;
}
#endif

int rc_clock_calib(void)
{
    int ret = 0;

#ifndef SIMU
    ret = _rc_clock_calib(false);
#endif

    return ret;
}

void rc_clock_enable(void)
{
    uint16_t val;

#ifdef RCX8_USE_FLL
    rc_read(PMU_REG_FE, &val);
    val |= REG_FLL_CLK_SEL;
    rc_write(PMU_REG_FE, val);

    rc_read(PMU_REG_EC, &val);
    val = (val & ~REG_RC_384M_PU_RC_MASK) | REG_FLL_384M_PU_RC_MASK;
    rc_write(PMU_REG_EC, val);

    rc_read(PMU_REG_180, &val);
    val = SET_BITFIELD(val, REG_FLL_384M_CALIB_MODE, RCX8_CALIB_MODE);
    rc_write(PMU_REG_180, val);
#else
    rc_read(PMU_REG_FE, &val);
    val &= ~REG_FLL_CLK_SEL;
    rc_write(PMU_REG_FE, val);

    rc_read(PMU_REG_EC, &val);
    val = (val & ~REG_FLL_384M_PU_RC_MASK) | REG_RC_384M_PU_RC_MASK;
    rc_write(PMU_REG_EC, val);

    rc_read(PMU_REG_170, &val);
    val = SET_BITFIELD(val, REG_RC_384M_CALIB_MODE, RCX8_CALIB_MODE);
    rc_write(PMU_REG_170, val);

    rc_read(PMU_REG_APSRAM_VLOGIC_ISO, &val);
    val |= REG_CTAT_VREF_EN;
    val = SET_BITFIELD(val, REG_CTAT_VREF_ISEL, 0xB);
    val = SET_BITFIELD(val, REG_CTAT_VREF_RES_SEL, 0xB);
    rc_write(PMU_REG_APSRAM_VLOGIC_ISO, val);

    rc_read(PMU_REG_FA, &val);
    val |= REG_384M_VREF0P8_SEL_LDO;
    rc_write(PMU_REG_FA, val);
#endif

#ifdef DSI_USE_RCX16
    rc_read(PMU_REG_RCOSC_6M_CFG, &val);
    val |= REG_384M_EN_CLK_DSI_384M;
    rc_write(PMU_REG_RCOSC_6M_CFG, val);
#endif

#ifndef SIMU
    int ret;
    ret = _rc_clock_calib(true);
    if (ret) {
        TRACE(0, "%s: fail! ret=%d", __func__, ret);
    }
#endif

#ifdef RC_FAST_WAKEUP
    rc_2m_clock_enable(RC_2M_CLOCK_USER_DIG_FAST_WAKEUP);
    pmu_fast_wakeup_enable();
#endif

#ifdef SYS_USE_RC_CLK
    hal_cmu_select_rc_clock(HAL_CMU_CLK_SEL_OSC_USER_SYS);
#endif
}

void rc_clock_disable(void)
{
}

void rc_2m_clock_enable(enum RC_2M_CLOCK_USER_T user)
{
    uint16_t val;

    rc_read(PMU_REG_190, &val);
    val = SET_BITFIELD(val, REG_RC_2M_CALIB_MODE, RC2M_CALIB_MODE);
    rc_write(PMU_REG_190, val);

#ifndef SIMU
    if (rc_2m_user_map == 0) {
        int ret;
        ret = rc_2m_clock_calib();
        if (ret) {
            TRACE(0, "%s: rc_2m_clock_calib() fail!!! ret:%d", __func__, ret);
        }
    }
#endif

    if (user & RC_2M_CLOCK_USER_DIG_FAST_WAKEUP) {
        rc_read(PMU_REG_RCOSC_2M_CFG, &val);
        val |= REG_RCOSC_2M_EN_CLK_CORE;
        rc_write(PMU_REG_RCOSC_2M_CFG, val);
    }

    if (user & RC_2M_CLOCK_USER_PMU_FAST_WAKEUP) {
        rc_read(PMU_REG_RCOSC_2M_CFG, &val);
        val |= REG_RCOSC_2M_EN_CLK_PMU;
        rc_write(PMU_REG_RCOSC_2M_CFG, val);
    }

    rc_2m_user_map |= user;
}

void rc_2m_clock_disable(enum RC_2M_CLOCK_USER_T user)
{
}
