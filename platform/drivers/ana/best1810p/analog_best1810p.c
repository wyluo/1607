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
#include "analog_best1810p.h"
#include "reg_analog_best1810p.h"

#define ana_read(reg,val)               pmu_ext2_read(EXTVAD_REG(reg),val)
#define ana_write(reg,val)              pmu_ext2_write(EXTVAD_REG(reg),val)

#define RC48M_USE_FLL

#define RC48M_FREQ_MHZ                  48
#define RC48M_CALIB_MODE                0
#define RC48M_CALIB_TIMEOUT_MS          5
#define RC48M_PU_STABLE_TIME_US         10

enum ANALOG_RC48M_CLOCK_USER_T {
    ANALOG_RC48M_CLOCK_USER_CAPSENSOR   = (1 << 0),
    ANALOG_RC48M_CLOCK_USER_SAR_ADC     = (1 << 1),
};

static int analog_ext_48m_clock_calib(void)
{
    uint16_t val, val_6, val_11, val_110, val_112;
    int ret = 0;

    // Pu FLL
    ana_read(ANA_REG_112, &val_112);
    val_112 |= REG_FLL_48M_PU_LDO;
    ana_write(ANA_REG_112, val_112);

#ifdef RC_CLK_ENABLE
    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_EXTPMU_RC_CALIB);
    hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
#endif

    hal_cmu_dcdc_clock_enable(HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB);

    ana_read(ANA_REG_006, &val_6);
    val_6 |= REG_PU_OSC;
    ana_write(ANA_REG_006, val_6);

    // Analog gate
    ana_read(ANA_REG_110, &val_110);
    val_110 |= REG_FLL_48M_EN_CLK_CALIB_6M_DIG;
    ana_write(ANA_REG_110, val_110);

    // Intf gate
    ana_read(ANA_REG_011, &val_11);
    val_11 |= REG_FLL_CLK_CALIB_6M_DIG_EN | REG_CLK_OSC_FLL_REF_EN;
    ana_write(ANA_REG_011, val_11);

    ana_read(ANA_REG_118, &val);
    val |= REG_FLL_CALIB_DONE_INTR_EN | REG_FLL_CALIB_DONE_INTR_CLR;
    ana_write(ANA_REG_118, val);

    ana_read(ANA_REG_115, &val);
    val &= ~REG_FLL_CALIB_EN;
    ana_write(ANA_REG_115, val);
    hal_sys_timer_delay(1);
    val |= REG_FLL_CALIB_EN;
    ana_write(ANA_REG_115, val);

#ifndef SIMU
    uint32_t start;
    start = hal_sys_timer_get();
    do {
        if (hal_sys_timer_get() - start > MS_TO_TICKS(RC48M_CALIB_TIMEOUT_MS)) {
            ret = -1;
            break;
        }
        ana_read(ANA_REG_007, &val);
    } while ((val & FLL_CALIB_DONE_RAW_INTR) == 0);
#endif

    ana_read(ANA_REG_118, &val);
    val = (val & ~REG_FLL_CALIB_DONE_INTR_EN) | REG_FLL_CALIB_DONE_INTR_CLR;
    ana_write(ANA_REG_118, val);

    val_110 &= ~REG_FLL_48M_EN_CLK_CALIB_6M_DIG;
    ana_write(ANA_REG_110, val_110);

    val_11 &= ~(REG_FLL_CLK_CALIB_6M_DIG_EN | REG_CLK_OSC_FLL_REF_EN);
    ana_write(ANA_REG_011, val_11);

    val_112 &= ~REG_FLL_48M_PU_LDO;
    ana_write(ANA_REG_112, val_112);

    val_6 &= ~REG_PU_OSC;
    ana_write(ANA_REG_006, val_6);

    hal_cmu_dcdc_clock_disable(HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB);

#ifdef RC_CLK_ENABLE
    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_EXTPMU_RC_CALIB);
#endif

    return ret;
}

void analog_1810p_48m_clock_enable(enum ANALOG_RC48M_CLOCK_USER_T user)
{
    uint16_t val;
    int ret;

    ana_read(ANA_REG_002, &val);
    val |= REG_CODEC_EN_BIAS_LP | REG_CODEC_EN_BIAS;
    ana_write(ANA_REG_002, val);

    // Set ldo1 0.9V
    ana_read(ANA_REG_110, &val);
    val = SET_BITFIELD(val, REG_FLL_48M_VSEL_AMP, 0x0);
    ana_write(ANA_REG_110, val);

    ana_read(ANA_REG_111, &val);
    // Set ldo2 0.9V
    val = SET_BITFIELD(val, REG_FLL_48M_VSEL_LDO, 0x0);
    // Set FLL calib freq 6M
    val = SET_BITFIELD(val, REG_FLL_48M_FREQ_SEL, 0x0);
    val &= ~REG_FLL_48M_BYPASS_COUNTER;
    val |= REG_FLL_48M_EN_COUNTER_DLATCH;
    ana_write(ANA_REG_111, val);

    ana_read(ANA_REG_122, &val);
    val = SET_BITFIELD(val, REG_FLL_48M_COUNTER_SEL, 0x6);
    ana_write(ANA_REG_122, val);

    // Caib ref sel OSC
    ana_read(ANA_REG_011, &val);
    val &= ~REG_REF_FLL_CLK_SEL;
#ifdef PMU_LOW_POWER_CLOCK
    val = SET_BITFIELD(val, REG_CLK_OSC_FLL_REF_DIV, 10);
#else
    val = SET_BITFIELD(val, REG_CLK_OSC_FLL_REF_DIV, 22);
#endif
    ana_write(ANA_REG_011, val);

    // Set OSC calib freq 1M, RC/FLL calib freq is 6M
    ana_read(ANA_REG_116, &val);
    val = SET_BITFIELD(val, REG_FLL_CALIB_GOAL_CNT_15_0, 1529);
    ana_write(ANA_REG_116, val);

    ana_read(ANA_REG_117, &val);
    val = SET_BITFIELD(val, REG_FLL_CALIB_REF_CNT, 254);
    ana_write(ANA_REG_117, val);

    ana_read(ANA_REG_115, &val);
    val = SET_BITFIELD(val, REG_FLL_CALIB_MODE, RC48M_CALIB_MODE);
    ana_write(ANA_REG_115, val);

    ret = analog_ext_48m_clock_calib();
    if (ret) {
        // TODO:
    }

    if (user & ANALOG_RC48M_CLOCK_USER_CAPSENSOR) {
        ana_read(ANA_REG_003, &val);
        val |= REG_CLKMUX_RSTN;
        ana_write(ANA_REG_003, val);

        ana_read(ANA_REG_005, &val);
        val = (val & ~REG_CRYSTAL_SEL) | REG_LPO_SEL | REG_EN_CLKADC;
        ana_write(ANA_REG_005, val);

        ana_read(ANA_REG_014, &val);
        val |= REG_CLK_CAPSENSOR_GATE_EN | REG_CLK_32K_CAPSENSOR_GATE_EN;
        val = SET_BITFIELD(val, REG_CFG_CAPSENSOR_DIV, 0x10);
        ana_write(ANA_REG_014, val);

        // Pu FLL
        ana_read(ANA_REG_112, &val);
        val |= REG_FLL_48M_PU_LDO;
        ana_write(ANA_REG_112, val);

        // Codec intf use FLL
        ana_read(ANA_REG_001, &val);
        val |= REG_CLKMUX_FLL_SEL;
        ana_write(ANA_REG_001, val);

        ana_read(ANA_REG_111, &val);
        val |= REG_PU_FLL_48M;
        ana_write(ANA_REG_111, val);

        ana_read(ANA_REG_110, &val);
        val |= REG_FLL_48M_EN_CLK_CODEC_48M_DIG;
        ana_write(ANA_REG_110, val);
    }
}

void analog_1810p_capsensor_open(void)
{
    analog_1810p_48m_clock_enable(ANALOG_RC48M_CLOCK_USER_CAPSENSOR);
}
