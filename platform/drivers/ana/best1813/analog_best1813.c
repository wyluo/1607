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
#include "pmu.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_timer.h"
#include "hal_cmu.h"
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#include "hal_trace.h"
#include "analog_best1813.h"
#include "reg_analog_best1813.h"

#define MAX_RETRY                       15

#define CAP_1813_REG_084                0x0084
#define CAP_1813_REG_092                0x0092

// CAP_1813_REG_084
#define PU_OSC_CAP_SENSOR_DR            (1 << 4)

// CAP_1813_REG_092
#define CDC_PU_LDO2                     (1 << 3)
#define CDC_BYPASS_LDO2                 (1 << 4)

#define ana_read(reg,val)               hal_analogif_reg_read(EXTANA_REG(reg),val)
#define ana_write(reg,val)              hal_analogif_reg_write(EXTANA_REG(reg),val)

#define RC48M_FREQ_MHZ                  48
#define RC48M_CALIB_MODE                0
#define RC48M_CALIB_TIMEOUT_MS          5
#define RC48M_PU_STABLE_TIME_US         10

enum ANALOG_RC48M_CLOCK_USER_T {
    ANALOG_RC48M_CLOCK_USER_CAPSENSOR   = (1 << 0),
};

static int analog_ext_48m_clock_calib(void)
{
    uint16_t val, val_8, val_9, val_1b, val_277;
    int ret = 0;

    // Pu RC
    ana_read(ANA_REG_009, &val_9);
    val_9 |= REG_PU_RC | REG_PU_RC_DR;
    ana_write(ANA_REG_009, val_9);

#ifdef RC_CLK_ENABLE
    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_EXTPMU_RC_CALIB);
    hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
#endif

    hal_cmu_dcdc_clock_enable(HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB);

    ana_read(ANA_REG_01B, &val_1b);
    val = val_1b | EN_CLK_OSC | REG_PU_OSC;
    ana_write(ANA_REG_01B, val);

    ana_read(ANA_REG_008, &val_8);
    val_8 |= REG_RCOSC_48M_EN_CLK_PMU_DIG | REG_RCOSC_48M_EN_DLATCH;
    ana_write(ANA_REG_008, val_8);

    ana_read(ANA_REG_277, &val_277);
    val_277 |= REG_EN_CLK_PMU_DIG;
    ana_write(ANA_REG_277, val_277);

    ana_read(ANA_REG_124, &val);
    val |= REG_RC_CALIB_DONE_INTR_EN | REG_RC_CALIB_DONE_INTR_CLR;
    ana_write(ANA_REG_124, val);

    ana_read(ANA_REG_121, &val);
    val &= ~REG_RC_CALIB_EN;
    ana_write(ANA_REG_121, val);
    hal_sys_timer_delay(1);
    val |= REG_RC_CALIB_EN;
    ana_write(ANA_REG_121, val);

#ifndef SIMU
    uint32_t start;
    start = hal_sys_timer_get();
    do {
        if (hal_sys_timer_get() - start > MS_TO_TICKS(RC48M_CALIB_TIMEOUT_MS)) {
            ret = -1;
            break;
        }
        ana_read(ANA_REG_127, &val);
    } while ((val & REG_RC_CALIB_DONE_RAW_INTR) == 0);
#endif

    ana_read(ANA_REG_124, &val);
    val = (val & ~REG_RC_CALIB_DONE_INTR_EN) | REG_RC_CALIB_DONE_INTR_CLR;
    ana_write(ANA_REG_124, val);

    ana_write(ANA_REG_01B, val_1b);

    val_8 &= ~(REG_RCOSC_48M_EN_CLK_PMU_DIG | REG_RCOSC_48M_EN_DLATCH);
    ana_write(ANA_REG_008, val_8);

    val_277 &= ~REG_EN_CLK_PMU_DIG;
    ana_write(ANA_REG_277, val_277);

    val_9 &= ~(REG_PU_RC | REG_PU_RC_DR);
    ana_write(ANA_REG_009, val_9);

    hal_cmu_dcdc_clock_disable(HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB);

#ifdef RC_CLK_ENABLE
    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_EXTPMU_RC_CALIB);
#endif

    return ret;
}

static void analog_1813_48m_clock_enable(enum ANALOG_RC48M_CLOCK_USER_T user)
{
    uint16_t val;
    int ret;

    ana_read(ANA_REG_005, &val);
    val |= REG_CODEC_EN_BIAS | REG_CODEC_EN_BIAS_LP;
    ana_write(ANA_REG_005, val);

    // Set OSC calib freq 1M
    // RC calib freq fixed 6M
    ana_read(ANA_REG_121, &val);
#ifdef PMU_LOW_POWER_CLOCK
    val = SET_BITFIELD(val, REG_RC_CALIB_CLK_REF_DIV, 10);
#else
    val = SET_BITFIELD(val, REG_RC_CALIB_CLK_REF_DIV, 22);
#endif
    val = SET_BITFIELD(val, REG_RC_CALIB_MODE, RC48M_CALIB_MODE);
    ana_write(ANA_REG_121, val);

    ana_read(ANA_REG_122, &val);
    val = SET_BITFIELD(val, REG_RC_CALIB_GOAL_CNT, 1529);
    ana_write(ANA_REG_122, val);

    ana_read(ANA_REG_123, &val);
    val = SET_BITFIELD(val, REG_RC_CALIB_REF_CNT, 254);
    ana_write(ANA_REG_123, val);

    ret = analog_ext_48m_clock_calib();
    if (ret) {
        // TODO:
    }

    if (user & ANALOG_RC48M_CLOCK_USER_CAPSENSOR) {
        ana_read(ANA_REG_009, &val);
        val |= REG_PU_RC_DR | REG_PU_RC;
        val = SET_BITFIELD(val, REG_RCOSC_COUNTER_SEL, 0x2);
        ana_write(ANA_REG_009, val);

        ana_read(ANA_REG_01B, &val);
        val |= REG_RCOSC_EN_CLK_INF_DIG | EN_RC_OSC_CLK_ADC_DIG;
        ana_write(ANA_REG_01B, val);

        ana_read(ANA_REG_012, &val);
        val |= REG_CLK_CAPSENSOR_GATE_EN | REG_CLK_32K_CAPSENSOR_GATE_EN |
            SOFT_RESETN_CAPSENSOR | SOFT_RESETN_CAPSENSOR_REG;
        val = SET_BITFIELD(val, REG_CFG_CAPSENSOR_DIV, 0x4E);
        ana_write(ANA_REG_012, val);
    }
}

void analog_1813_capsensor_open(void)
{
    analog_1813_48m_clock_enable(ANALOG_RC48M_CLOCK_USER_CAPSENSOR);
}

void analog_1813_capsensor_force_sleep(void)
{
    uint16_t val;
    uint32_t retry = 0;

    ana_read(ANA_REG_012, &val);
    val |= REG_CLK_CAPSENSOR_GATE_EN | REG_CLK_32K_CAPSENSOR_GATE_EN | REG_SEL_CAPSENOR_OSC |
        SOFT_RESETN_CAPSENSOR | SOFT_RESETN_CAPSENSOR_REG;
    val = SET_BITFIELD(val, REG_CFG_CAPSENSOR_DIV, 0x27);
    ana_write(ANA_REG_012, val);

    ana_read(ANA_REG_01B, &val);
    val |= EN_CLK_OSC | REG_PU_OSC;
    ana_write(ANA_REG_01B, val);

    hal_cmu_dcdc_clock_enable(HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB);

    do {
        pmu_cap_reg_read(CAP_1813_REG_084, &val);
        val &= ~PU_OSC_CAP_SENSOR_DR;
        pmu_cap_reg_write(CAP_1813_REG_084, val);

        pmu_cap_reg_read(CAP_1813_REG_092, &val);
        val |= CDC_PU_LDO2 | CDC_BYPASS_LDO2;
        pmu_cap_reg_write(CAP_1813_REG_092, val);

        pmu_cap_reg_read(CAP_1813_REG_084, &val);
        if (val & PU_OSC_CAP_SENSOR_DR) {
            retry++;
            osDelay(1);
            continue;
        }

        pmu_cap_reg_read(CAP_1813_REG_092, &val);
        if (!(val & CDC_PU_LDO2) || !(val & CDC_BYPASS_LDO2)) {
            retry++;
            osDelay(1);
            continue;
        }

        break;

    } while (retry < MAX_RETRY);

    if (retry >= MAX_RETRY) {
        TRACE(0, "WARNING: analog_1813_capsensor_force_sleep fail!");
    }

    pmu_cap_reg_read(CAP_1813_REG_084, &val);
    val |= PU_OSC_CAP_SENSOR_DR;
    pmu_cap_reg_write(CAP_1813_REG_084, val);

    hal_cmu_dcdc_clock_disable(HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB);

    ana_read(ANA_REG_012, &val);
    val &= ~(REG_CLK_CAPSENSOR_GATE_EN | REG_CLK_32K_CAPSENSOR_GATE_EN);
    ana_write(ANA_REG_012, val);

    ana_read(ANA_REG_01B, &val);
    val &= ~(EN_CLK_OSC | REG_PU_OSC);
    ana_write(ANA_REG_01B, val);
}

void analog_1813_capsensor_reset_set(void)
{
    uint16_t val;

    ana_read(ANA_REG_012, &val);
    val &= ~(SOFT_RESETN_CAPSENSOR | SOFT_RESETN_CAPSENSOR_REG);
    ana_write(ANA_REG_012, val);
}

void analog_1813_capsensor_reset_clear(void)
{
    uint16_t val;

    ana_read(ANA_REG_012, &val);
    val |= SOFT_RESETN_CAPSENSOR | SOFT_RESETN_CAPSENSOR_REG;
    ana_write(ANA_REG_012, val);
}
