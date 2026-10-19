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
#include "charger.h"
#include "pmu.h"
#include "cmsis.h"
#include "cmsis_nvic.h"
#include "hal_chipid.h"
#include "hal_timer.h"
#include "hal_trace.h"

// REG_001
#define REG_PU_VBAT_DIV_HV                  (1 << 11)

// REG_005
#define REG_CHARGER_VREF_PRECHARGE_SEL_HV_SHIFT 7
#define REG_CHARGER_VREF_PRECHARGE_SEL_HV_MASK (0x3 << REG_CHARGER_VREF_PRECHARGE_SEL_HV_SHIFT)
#define REG_CHARGER_VREF_PRECHARGE_SEL_HV(n) BITFIELD_VAL(REG_CHARGER_VREF_PRECHARGE_SEL_HV, n)

// REG_006
#define REG_CHARGER_ITERM_SEL_HV_SHIFT      9
#define REG_CHARGER_ITERM_SEL_HV_MASK       (0x7F << REG_CHARGER_ITERM_SEL_HV_SHIFT)
#define REG_CHARGER_ITERM_SEL_HV(n)         BITFIELD_VAL(REG_CHARGER_ITERM_SEL_HV, n)

// REG_008
#define REG_CHARGER_CHARGE_EN               (1 << 0)
#define REG_CHARGER_CHARGE_EN_DR            (1 << 1)

// REG_009
#define REG_CHARGER_VOREG_BIT_HV_SHIFT      0
#define REG_CHARGER_VOREG_BIT_HV_MASK       (0x3F << REG_CHARGER_VOREG_BIT_HV_SHIFT)
#define REG_CHARGER_VOREG_BIT_HV(n)         BITFIELD_VAL(REG_CHARGER_VOREG_BIT_HV, n)
#define REG_CHARGER_VOREG_BIT_DR            (1 << 6)

// REG_00A
#define REG_CHARGER_IPRE_SEL_SHIFT          0
#define REG_CHARGER_IPRE_SEL_MASK           (0x7F << REG_CHARGER_IPRE_SEL_SHIFT)
#define REG_CHARGER_IPRE_SEL(n)             BITFIELD_VAL(REG_CHARGER_IPRE_SEL, n)
#define REG_CHARGER_ICC_SEL_SHIFT           7
#define REG_CHARGER_ICC_SEL_MASK            (0x7F << REG_CHARGER_ICC_SEL_SHIFT)
#define REG_CHARGER_ICC_SEL(n)              BITFIELD_VAL(REG_CHARGER_ICC_SEL, n)
#define REG_CHARGER_ICC_SEL_DR              (1 << 14)

// REG_00C
#define REG_PWUP_POGO_DIV_HV                (1 << 11)

// REG_030
#define REG_COMMAND_0_ENABLE                (1 << 0)

// REG_07D
#define CHARGE_STATE_SHIFT                  10
#define CHARGE_STATE_MASK                   (0x7 << CHARGE_STATE_SHIFT)
#define CHARGE_STATE(n)                     BITFIELD_VAL(CHARGE_STATE, n)

// REG_0A0
#define REG_ACIN_DET_BIAS_EN_HV             (1 << 4)
#define REG_ACIN_DET_COMP_EN_HV             (1 << 5)

// REG_0A6
#define REG_PRECHRG_OUT                     (1 << 3)

enum CHG_REG_T {
    CHG_REG_01  = EXTCHG_REG(0x1),
    CHG_REG_05  = EXTCHG_REG(0x5),
    CHG_REG_06  = EXTCHG_REG(0x6),
    CHG_REG_08  = EXTCHG_REG(0x8),
    CHG_REG_09  = EXTCHG_REG(0x9),
    CHG_REG_0A  = EXTCHG_REG(0xA),
    CHG_REG_0C  = EXTCHG_REG(0xC),
    CHG_REG_30  = EXTCHG_REG(0x30),
    CHG_REG_7D  = EXTCHG_REG(0x7D),
    CHG_REG_A0  = EXTCHG_REG(0xA0),
    CHG_REG_A6  = EXTCHG_REG(0xA6),
};

enum CHARGER_CHARGE_STATUE_E charger_charge_status_get(void)
{
    enum CHARGER_CHARGE_STATUE_E status = CHARGER_CHARGE_STATUS_QTY;
    uint16_t val;

    if (pmu_get_chip_type() == PMU_CHIP_TYPE_1810P) {
        chg_read(CHG_REG_7D, &val);
        val = GET_BITFIELD(val, CHARGE_STATE);
        if (val == 0) {
            status = CHARGER_CHARGE_STATUS_IDLE;
        } else if (val == 1) {
            status = CHARGER_CHARGE_STATUS_TRICKLE;
        } else if (val == 2) {
            status = CHARGER_CHARGE_STATUS_FAST;
        } else if (val == 3) {
            status = CHARGER_CHARGE_STATUS_PRE;
        } else if (val == 6) {
            status = CHARGER_CHARGE_STATUS_OFF;
        } else if (val == 7) {
            status = CHARGER_CHARGE_STATUS_DONE;
        }
    }

    return status;
}

int charger_charge_pre2cc_volt_set(enum CHARGER_CHARGE_PRE2CC_VOLTAGE_E pre2cc_volt)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return -1;
    }

    chg_read(CHG_REG_05, &val);
    val = SET_BITFIELD(val, REG_CHARGER_VREF_PRECHARGE_SEL_HV, pre2cc_volt);
    chg_write(CHG_REG_05, val);

    return 0;
}

int charger_charge_cc_current_set(enum CHARGER_CHARGE_CONSTANT_CURRENT_E cc_current)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return -1;
    }

    chg_read(CHG_REG_0A, &val);
    val = SET_BITFIELD(val, REG_CHARGER_ICC_SEL, cc_current);
    chg_write(CHG_REG_0A, val);

    return 0;
}

int charger_charge_stop_current_set(enum CHARGER_CHARGE_STOP_CURRENT_E stop_current)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return -1;
    }

    chg_read(CHG_REG_06, &val);
    val = SET_BITFIELD(val, REG_CHARGER_ITERM_SEL_HV, stop_current);
    chg_write(CHG_REG_06, val);

    return 0;
}

int charger_charge_cv_volt_set(enum CHARGER_CHARGE_CONSTANT_VOLTAGE_E cv_volt)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return -1;
    }

    chg_read(CHG_REG_09, &val);
    val = SET_BITFIELD(val, REG_CHARGER_VOREG_BIT_HV, cv_volt);
    chg_write(CHG_REG_09, val);

    return 0;
}

void charger_charge_enable(void)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return;
    }

    chg_read(CHG_REG_08, &val);
    val |= REG_CHARGER_CHARGE_EN;
    chg_write(CHG_REG_08, val);
}

void charger_charge_disable(void)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return;
    }

    chg_read(CHG_REG_08, &val);
    val &= ~REG_CHARGER_CHARGE_EN;
    chg_write(CHG_REG_08, val);
}

void charger_charge_open(void)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return;
    }

    chg_read(CHG_REG_A6, &val);
    val |= REG_PRECHRG_OUT;
    chg_write(CHG_REG_A6, val);
}

void charger_pattern_enable(bool enable)
{
}

void charger_pogo_comp_enable(enum CHARGER_POGO_COMP_USER_T user, int enable)
{
    static enum CHARGER_POGO_COMP_USER_T pogo_comp_user = 0;
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return;
    }

    if (enable) {
        if (pogo_comp_user == 0) {
            chg_read(CHG_REG_A0, &val);
            val |= REG_ACIN_DET_BIAS_EN_HV | REG_ACIN_DET_COMP_EN_HV;
            chg_write(CHG_REG_A0, val);
        }
        pogo_comp_user |= (1 << user);
    } else {
        pogo_comp_user &= ~(1 << user);
        if (pogo_comp_user == 0) {
            chg_read(CHG_REG_A0, &val);
            val &= ~(REG_ACIN_DET_BIAS_EN_HV | REG_ACIN_DET_COMP_EN_HV);
            chg_write(CHG_REG_A0, val);
        }
    }
}
