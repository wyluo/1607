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

// REG_003
#define REG_ACIN_PP_EN                      (1 << 0)
#define REG_ACIN_PP_EN_DR                   (1 << 1)
#define REG_CHARGER_RECHARGE_EN             (1 << 13)
#define REG_CHARGER_RECHARGE_EN_DR          (1 << 14)

// REG_005
#define REG_CHARGER_VREF_PRECHARGE_SEL_HV_SHIFT 7
#define REG_CHARGER_VREF_PRECHARGE_SEL_HV_MASK (0x3 << REG_CHARGER_VREF_PRECHARGE_SEL_HV_SHIFT)
#define REG_CHARGER_VREF_PRECHARGE_SEL_HV(n) BITFIELD_VAL(REG_CHARGER_VREF_PRECHARGE_SEL_HV, n)

// REG_006
#define REG_CHARGER_CC_COMP_CAP_HV_SHIFT    0
#define REG_CHARGER_CC_COMP_CAP_HV_MASK     (0x7 << REG_CHARGER_CC_COMP_CAP_HV_SHIFT)
#define REG_CHARGER_CC_COMP_CAP_HV(n)       BITFIELD_VAL(REG_CHARGER_CC_COMP_CAP_HV, n)
#define REG_CHARGER_CC_COMP_RES_HV_SHIFT    3
#define REG_CHARGER_CC_COMP_RES_HV_MASK     (0x7 << REG_CHARGER_CC_COMP_RES_HV_SHIFT)
#define REG_CHARGER_CC_COMP_RES_HV(n)       BITFIELD_VAL(REG_CHARGER_CC_COMP_RES_HV, n)
#define REG_CHARGER_CC_GM_SEL_HV_SHIFT      6
#define REG_CHARGER_CC_GM_SEL_HV_MASK       (0x7 << REG_CHARGER_CC_GM_SEL_HV_SHIFT)
#define REG_CHARGER_CC_GM_SEL_HV(n)         BITFIELD_VAL(REG_CHARGER_CC_GM_SEL_HV, n)
#define REG_CHARGER_ITERM_SEL_HV_SHIFT      9
#define REG_CHARGER_ITERM_SEL_HV_MASK       (0x7F << REG_CHARGER_ITERM_SEL_HV_SHIFT)
#define REG_CHARGER_ITERM_SEL_HV(n)         BITFIELD_VAL(REG_CHARGER_ITERM_SEL_HV, n)

// REG_007
#define REG_CHARGER_CV_COMP_CAP_HV_SHIFT    0
#define REG_CHARGER_CV_COMP_CAP_HV_MASK     (0x7 << REG_CHARGER_CV_COMP_CAP_HV_SHIFT)
#define REG_CHARGER_CV_COMP_CAP_HV(n)       BITFIELD_VAL(REG_CHARGER_CV_COMP_CAP_HV, n)
#define REG_CHARGER_CV_COMP_RES_HV_SHIFT    3
#define REG_CHARGER_CV_COMP_RES_HV_MASK     (0x7 << REG_CHARGER_CV_COMP_RES_HV_SHIFT)
#define REG_CHARGER_CV_COMP_RES_HV(n)       BITFIELD_VAL(REG_CHARGER_CV_COMP_RES_HV, n)
#define REG_CHARGER_CV_GM_SEL_HV_SHIFT      6
#define REG_CHARGER_CV_GM_SEL_HV_MASK       (0x7 << REG_CHARGER_CV_GM_SEL_HV_SHIFT)
#define REG_CHARGER_CV_GM_SEL_HV(n)         BITFIELD_VAL(REG_CHARGER_CV_GM_SEL_HV, n)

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
#define MAX_IPRE_SEL                        (REG_CHARGER_IPRE_SEL_MASK >> REG_CHARGER_IPRE_SEL_SHIFT)
#define MAX_ICC_SEL                         (REG_CHARGER_ICC_SEL_MASK >> REG_CHARGER_ICC_SEL_SHIFT)

// REG_010
#define REG_TRIM_BGTEMP_HV_SHIFT            0
#define REG_TRIM_BGTEMP_HV_MASK             (0xF << REG_TRIM_BGTEMP_HV_SHIFT)
#define REG_TRIM_BGTEMP_HV(n)               BITFIELD_VAL(REG_TRIM_BGTEMP_HV, n)
#define REG_TRIM_BGTEMP_DR                  (1 << 4)
#define REG_TRIM_VBG_HV_SHIFT               5
#define REG_TRIM_VBG_HV_MASK                (0x3F << REG_TRIM_VBG_HV_SHIFT)
#define REG_TRIM_VBG_HV(n)                  BITFIELD_VAL(REG_TRIM_VBG_HV, n)
#define REG_TRIM_VBG_DR                     (1 << 11)

// REG_013
#define REG_TRIM_VREF_CC_HV_SHIFT           0
#define REG_TRIM_VREF_CC_HV_MASK            (0x1F << REG_TRIM_VREF_CC_HV_SHIFT)
#define REG_TRIM_VREF_CC_HV(n)              BITFIELD_VAL(REG_TRIM_VREF_CC_HV, n)
#define REG_TRIM_VREF_CC_DR                 (1 << 5)
#define REG_TRIM_VOREG_HV_SHIFT             8
#define REG_TRIM_VOREG_HV_MASK              (0x1F << REG_TRIM_VOREG_HV_SHIFT)
#define REG_TRIM_VOREG_HV(n)                BITFIELD_VAL(REG_TRIM_VOREG_HV, n)
#define REG_TRIM_VOREG_DR                   (1 << 13)

// REG_014
#define REG_TRIM_VREF_PRE_HV_SHIFT          0
#define REG_TRIM_VREF_PRE_HV_MASK           (0x1F << REG_TRIM_VREF_PRE_HV_SHIFT)
#define REG_TRIM_VREF_PRE_HV(n)             BITFIELD_VAL(REG_TRIM_VREF_PRE_HV, n)
#define REG_TRIM_VREF_PRE_DR                (1 << 5)

// REG_030
#define REG_COMMAND_0_ENABLE                (1 << 0)

// REG_079
#define RESERVED_ANA_HV_17_9_SHIFT          0
#define RESERVED_ANA_HV_17_9_MASK           (0x1FF << RESERVED_ANA_HV_17_9_SHIFT)
#define RESERVED_ANA_HV_17_9(n)             BITFIELD_VAL(RESERVED_ANA_HV_17_9, n)

#define REG_VBAT_OCP_EN                     (1 << 6)

// REG_07D
#define CHARGE_STATE_SHIFT                  10
#define CHARGE_STATE_MASK                   (0x7 << CHARGE_STATE_SHIFT)
#define CHARGE_STATE(n)                     BITFIELD_VAL(CHARGE_STATE, n)

// REG_083
#define REG_ACIN_PP_ILIMIT_SEL_HV_SHIFT     0
#define REG_ACIN_PP_ILIMIT_SEL_HV_MASK      (0x1F << REG_ACIN_PP_ILIMIT_SEL_HV_SHIFT)
#define REG_ACIN_PP_ILIMIT_SEL_HV(n)        BITFIELD_VAL(REG_ACIN_PP_ILIMIT_SEL_HV, n)
#define REG_ACIN_RPD_HV                     (1 << 5)
#define ACIN_CAP_RPD                        (1 << 6)
#define ACIN_OV_VSEL_SHIFT                  7
#define ACIN_OV_VSEL_MASK                   (0x3 << ACIN_OV_VSEL_SHIFT)
#define ACIN_OV_VSEL(n)                     BITFIELD_VAL(ACIN_OV_VSEL, n)
#define REG_ACIN_UVLO_VSEL_HV_SHIFT         9
#define REG_ACIN_UVLO_VSEL_HV_MASK          (0x3 << REG_ACIN_UVLO_VSEL_HV_SHIFT)
#define REG_ACIN_UVLO_VSEL_HV(n)            BITFIELD_VAL(REG_ACIN_UVLO_VSEL_HV, n)
#define ACIN_PP_DPM_EN_SHIFT                11
#define ACIN_PP_DPM_EN_MASK                 (0x7 << ACIN_PP_DPM_EN_SHIFT)
#define ACIN_PP_DPM_EN(n)                   BITFIELD_VAL(ACIN_PP_DPM_EN, n)

// REG_085
#define REG_BAT_OC_ISEL_HV_SHIFT            1
#define REG_BAT_OC_ISEL_HV_MASK             (0x1F << REG_BAT_OC_ISEL_HV_SHIFT)
#define REG_BAT_OC_ISEL_HV(n)               BITFIELD_VAL(REG_BAT_OC_ISEL_HV, n)
#define REG_TRIM_VREF_ITERM_HV_SHIFT        6
#define REG_TRIM_VREF_ITERM_HV_MASK         (0x1F << REG_TRIM_VREF_ITERM_HV_SHIFT)
#define REG_TRIM_VREF_ITERM_HV(n)           BITFIELD_VAL(REG_TRIM_VREF_ITERM_HV, n)

// REG_0A0
#define REG_ACIN_DET_BIAS_EN_HV             (1 << 4)
#define REG_ACIN_DET_COMP_EN_HV             (1 << 5)

// REG_0A5
#define REG_CHARGER_ENUP_P_EDGE_CON_HV_SHIFT 0
#define REG_CHARGER_ENUP_P_EDGE_CON_HV_MASK (0x7 << REG_CHARGER_ENUP_P_EDGE_CON_HV_SHIFT)
#define REG_CHARGER_ENUP_P_EDGE_CON_HV(n)   BITFIELD_VAL(REG_CHARGER_ENUP_P_EDGE_CON_HV, n)
#define REG_CHARGER_ENUP_N_EDGE_CON_HV_SHIFT 3
#define REG_CHARGER_ENUP_N_EDGE_CON_HV_MASK (0x7 << REG_CHARGER_ENUP_N_EDGE_CON_HV_SHIFT)
#define REG_CHARGER_ENUP_N_EDGE_CON_HV(n)   BITFIELD_VAL(REG_CHARGER_ENUP_N_EDGE_CON_HV, n)
#define REG_ACIN_PP_ID_DELTA_VBIT_HV_SHIFT  6
#define REG_ACIN_PP_ID_DELTA_VBIT_HV_MASK   (0x7 << REG_ACIN_PP_ID_DELTA_VBIT_HV_SHIFT)
#define REG_ACIN_PP_ID_DELTA_VBIT_HV(n)     BITFIELD_VAL(REG_ACIN_PP_ID_DELTA_VBIT_HV, n)

// REG_0A6
#define REG_PRECHRG_OUT                     (1 << 3)

// PMU_EXT_EFUSE_PAGE_1
#define EXT_EFUSE_CAL_TRIM_BG_HV_SHIFT                  0
#define EXT_EFUSE_CAL_TRIM_BG_HV_MASK                   (0x3F << EXT_EFUSE_CAL_TRIM_BG_HV_SHIFT)
#define EXT_EFUSE_CAL_TRIM_BG_HV(n)                     BITFIELD_VAL(EXT_EFUSE_CAL_TRIM_BG_HV, n)
#define EXT_EFUSE_CAL_TRIM_VREF_PRE_HV_SHIFT            6
#define EXT_EFUSE_CAL_TRIM_VREF_PRE_HV_MASK             (0x1F << EXT_EFUSE_CAL_TRIM_VREF_PRE_HV_SHIFT)
#define EXT_EFUSE_CAL_TRIM_VREF_PRE_HV(n)               BITFIELD_VAL(EXT_EFUSE_CAL_TRIM_VREF_PRE_HV, n)
#define EXT_EFUSE_CAL_TRIM_VREF_CC_HV_SHIFT             11
#define EXT_EFUSE_CAL_TRIM_VREF_CC_HV_MASK              (0x1F << EXT_EFUSE_CAL_TRIM_VREF_CC_HV_SHIFT)
#define EXT_EFUSE_CAL_TRIM_VREF_CC_HV(n)                BITFIELD_VAL(EXT_EFUSE_CAL_TRIM_VREF_CC_HV, n)

// PMU_EXT_EFUSE_PAGE_2
#define EXT_EFUSE_CAL_TRIM_VOREG_HV_SHIFT               0
#define EXT_EFUSE_CAL_TRIM_VOREG_HV_MASK                (0x1F << EXT_EFUSE_CAL_TRIM_VOREG_HV_SHIFT)
#define EXT_EFUSE_CAL_TRIM_VOREG_HV(n)                  BITFIELD_VAL(EXT_EFUSE_CAL_TRIM_VOREG_HV, n)
#define EXT_EFUSE_CAL_TRIM_VREF_ITERM_HV_SHIFT          5
#define EXT_EFUSE_CAL_TRIM_VREF_ITERM_HV_MASK           (0x1F << EXT_EFUSE_CAL_TRIM_VREF_ITERM_HV_SHIFT)
#define EXT_EFUSE_CAL_TRIM_VREF_ITERM_HV(n)             BITFIELD_VAL(EXT_EFUSE_CAL_TRIM_VREF_ITERM_HV, n)
#define EXT_EFUSE_CAL_ACIN_PP_ILIMIT_SEL_HV_SHIFT       10
#define EXT_EFUSE_CAL_ACIN_PP_ILIMIT_SEL_HV_MASK        (0x1F << EXT_EFUSE_CAL_ACIN_PP_ILIMIT_SEL_HV_SHIFT)
#define EXT_EFUSE_CAL_ACIN_PP_ILIMIT_SEL_HV(n)          BITFIELD_VAL(EXT_EFUSE_CAL_ACIN_PP_ILIMIT_SEL_HV, n)

// PMU_EXT_EFUSE_PAGE_3
#define EXT_EFUSE_CAL_VER_SHIFT                         0
#define EXT_EFUSE_CAL_VER_MASK                          (0x7 << EXT_EFUSE_CAL_VER_SHIFT)
#define EXT_EFUSE_CAL_VER(n)                            BITFIELD_VAL(EXT_EFUSE_CAL_VER, n)
#define EXT_EFUSE_CAL_ACIN_PP_ID_DELTA_VBIT_HV_SHIFT    3
#define EXT_EFUSE_CAL_ACIN_PP_ID_DELTA_VBIT_HV_MASK     (0x7 << EXT_EFUSE_CAL_ACIN_PP_ID_DELTA_VBIT_HV_SHIFT)
#define EXT_EFUSE_CAL_ACIN_PP_ID_DELTA_VBIT_HV(n)       BITFIELD_VAL(EXT_EFUSE_CAL_ACIN_PP_ID_DELTA_VBIT_HV, n)

// PMU_EXT_EFUSE_PAGE_4
#define EXT_EFUSE_CAL_ICC_SEL_COMP_SHIFT                0
#define EXT_EFUSE_CAL_ICC_SEL_COMP_MASK                 (0x3F << EXT_EFUSE_CAL_ICC_SEL_COMP_SHIFT)
#define EXT_EFUSE_CAL_ICC_SEL_COMP(n)                   BITFIELD_VAL(EXT_EFUSE_CAL_ICC_SEL_COMP, n)
#define EXT_EFUSE_CAL_ICC_SEL_COMP_SIGN                 (1 << 6)
#define EXT_EFUSE_CAL_IPRE_SEL_COMP_SHIFT               7
#define EXT_EFUSE_CAL_IPRE_SEL_COMP_MASK                (0xF << EXT_EFUSE_CAL_IPRE_SEL_COMP_SHIFT)
#define EXT_EFUSE_CAL_IPRE_SEL_COMP(n)                  BITFIELD_VAL(EXT_EFUSE_CAL_IPRE_SEL_COMP, n)
#define EXT_EFUSE_CAL_IPRE_SEL_COMP_SIGN                (1 << 11)

struct PRE2CC_CURRENT_REMAP_T {
    enum CHARGER_CHARGE_PRE2CC_CURRENT_E ipre;
    uint16_t raw;
};

static const struct PRE2CC_CURRENT_REMAP_T ipre_remap_tbl[] = {
    {CHARGER_CHARGE_PRE2CC_CURRENT_1MA,  3},
    {CHARGER_CHARGE_PRE2CC_CURRENT_2MA,  8},
    {CHARGER_CHARGE_PRE2CC_CURRENT_3MA,  12},
    {CHARGER_CHARGE_PRE2CC_CURRENT_4MA,  17},
    {CHARGER_CHARGE_PRE2CC_CURRENT_5MA,  22},
    {CHARGER_CHARGE_PRE2CC_CURRENT_6MA,  27},
    {CHARGER_CHARGE_PRE2CC_CURRENT_7MA,  32},
    {CHARGER_CHARGE_PRE2CC_CURRENT_8MA,  36},
    {CHARGER_CHARGE_PRE2CC_CURRENT_9MA,  41},
    {CHARGER_CHARGE_PRE2CC_CURRENT_10MA, 46},
    {CHARGER_CHARGE_PRE2CC_CURRENT_11MA, 51},
    {CHARGER_CHARGE_PRE2CC_CURRENT_12MA, 56},
    {CHARGER_CHARGE_PRE2CC_CURRENT_13MA, 61},
    {CHARGER_CHARGE_PRE2CC_CURRENT_14MA, 65},
    {CHARGER_CHARGE_PRE2CC_CURRENT_15MA, 70},
    {CHARGER_CHARGE_PRE2CC_CURRENT_16MA, 75},
    {CHARGER_CHARGE_PRE2CC_CURRENT_17MA, 80},
    {CHARGER_CHARGE_PRE2CC_CURRENT_18MA, 85},
    {CHARGER_CHARGE_PRE2CC_CURRENT_19MA, 89},
    {CHARGER_CHARGE_PRE2CC_CURRENT_20MA, 94},
};

enum CHG_REG_T {
    CHG_REG_01  = EXTCHG_REG(0x1),
    CHG_REG_03  = EXTCHG_REG(0x3),
    CHG_REG_05  = EXTCHG_REG(0x5),
    CHG_REG_06  = EXTCHG_REG(0x6),
    CHG_REG_07  = EXTCHG_REG(0x7),
    CHG_REG_08  = EXTCHG_REG(0x8),
    CHG_REG_09  = EXTCHG_REG(0x9),
    CHG_REG_0A  = EXTCHG_REG(0xA),
    CHG_REG_0C  = EXTCHG_REG(0xC),
    CHG_REG_10  = EXTCHG_REG(0x10),
    CHG_REG_13  = EXTCHG_REG(0x13),
    CHG_REG_14  = EXTCHG_REG(0x14),
    CHG_REG_30  = EXTCHG_REG(0x30),
    CHG_REG_79  = EXTCHG_REG(0x79),
    CHG_REG_7D  = EXTCHG_REG(0x7D),
    CHG_REG_83  = EXTCHG_REG(0x83),
    CHG_REG_85  = EXTCHG_REG(0x85),
    CHG_REG_A0  = EXTCHG_REG(0xA0),
    CHG_REG_A5  = EXTCHG_REG(0xA5),
    CHG_REG_A6  = EXTCHG_REG(0xA6),
};

static uint8_t chg_cal_ver;

static int16_t ipre_comp = 0;
static int16_t icc_comp = 0;

static unsigned short charger_reg_val_add(unsigned short val, int delta, unsigned short max)
{
    int result = val + delta;

    if (result > max) {
        result = max;
    } else if (result < 0) {
        result = 0;
    }

    return (unsigned short)result;
}

static uint16_t charger_charge_pre2cc_current_remap(enum CHARGER_CHARGE_PRE2CC_CURRENT_E pre2cc_current)
{
    uint16_t val;

    val = pre2cc_current;

    for (int i = 0; i < ARRAY_SIZE(ipre_remap_tbl); i++) {
        if (ipre_remap_tbl[i].ipre == pre2cc_current) {
            val = ipre_remap_tbl[i].raw;
        }
    }

    return val;
}

enum CHARGER_CHARGE_STATE_E charger_charge_state_get(void)
{
    enum CHARGER_CHARGE_STATE_E state = CHARGER_CHARGE_STATE_QTY;
    uint16_t val;

    if (pmu_get_chip_type() == PMU_CHIP_TYPE_1810P) {
        chg_read(CHG_REG_7D, &val);
        val = GET_BITFIELD(val, CHARGE_STATE);
        if (val == 0) {
            state = CHARGER_CHARGE_STATE_IDLE;
        } else if (val == 1) {
            state = CHARGER_CHARGE_STATE_TRICKLE;
        } else if (val == 2) {
            state = CHARGER_CHARGE_STATE_FAST;
        } else if (val == 3) {
            state = CHARGER_CHARGE_STATE_PRE;
        } else if (val == 6) {
            state = CHARGER_CHARGE_STATE_OFF;
        } else if (val == 7) {
            state = CHARGER_CHARGE_STATE_DONE;
        }
    }

    return state;
}

int charger_charge_pre2cc_current_set(enum CHARGER_CHARGE_PRE2CC_CURRENT_E pre2cc_current)
{
    uint16_t val, val_ipre;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return -1;
    }

    val_ipre = pre2cc_current;

    if (chg_cal_ver >= 3) {
        val_ipre = charger_charge_pre2cc_current_remap(pre2cc_current);
        val_ipre = charger_reg_val_add(val_ipre, ipre_comp, MAX_IPRE_SEL);
    } else if (chg_cal_ver >= 2) {
        val_ipre = (uint16_t)(val_ipre * (1.0f / 0.83f));
    }

    chg_read(CHG_REG_0A, &val);
    val = SET_BITFIELD(val, REG_CHARGER_IPRE_SEL, val_ipre);
    chg_write(CHG_REG_0A, val);

    return 0;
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
    uint16_t val, val_icc;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return -1;
    }

    val_icc = cc_current;

    if (chg_cal_ver >= 3) {
        if (cc_current >= CHARGER_CHARGE_CONSTANT_CURRENT_20MA) {
            if (cc_current < CHARGER_CHARGE_CONSTANT_CURRENT_55MA) {
                val_icc += 1;
            } else if (cc_current < CHARGER_CHARGE_CONSTANT_CURRENT_90MA) {
                val_icc += 2;
            } else if (cc_current < CHARGER_CHARGE_CONSTANT_CURRENT_125MA) {
                val_icc += 3;
            } else if (cc_current < CHARGER_CHARGE_CONSTANT_CURRENT_160MA) {
                val_icc += 4;
            } else if (cc_current < CHARGER_CHARGE_CONSTANT_CURRENT_195MA) {
                val_icc += 5;
            } else {
                val_icc += 6;
            }
        }
        val_icc = charger_reg_val_add(val_icc, icc_comp, MAX_ICC_SEL);
    } else if (chg_cal_ver >= 2) {
        val_icc = (uint16_t)(val_icc * (1.0f / 0.93f));
    }

    chg_read(CHG_REG_0A, &val);
    val = SET_BITFIELD(val, REG_CHARGER_ICC_SEL, val_icc);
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
    val = (val & ~REG_CHARGER_CHARGE_EN_DR) | REG_CHARGER_CHARGE_EN;
    chg_write(CHG_REG_08, val);
}

void charger_charge_disable(void)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return;
    }

    chg_read(CHG_REG_08, &val);
    val = (val & ~REG_CHARGER_CHARGE_EN) | REG_CHARGER_CHARGE_EN_DR;
    chg_write(CHG_REG_08, val);
}

void charger_recharge_enable(void)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return;
    }

    chg_read(CHG_REG_03, &val);
    val = (val & ~REG_CHARGER_RECHARGE_EN_DR) | REG_CHARGER_RECHARGE_EN;
    chg_write(CHG_REG_03, val);
}

void charger_recharge_disable(void)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return;
    }

    chg_read(CHG_REG_03, &val);
    val = (val & ~REG_CHARGER_RECHARGE_EN) | REG_CHARGER_RECHARGE_EN_DR;
    chg_write(CHG_REG_03, val);
}

void charger_acin_to_vsys_enable(void)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return;
    }

    chg_read(CHG_REG_03, &val);
    val = (val & ~REG_ACIN_PP_EN_DR) | REG_ACIN_PP_EN;
    chg_write(CHG_REG_03, val);
}

void charger_acin_to_vsys_disable(void)
{
    uint16_t val;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return;
    }

    chg_read(CHG_REG_03, &val);
    val = (val & ~REG_ACIN_PP_EN) | REG_ACIN_PP_EN_DR;
    chg_write(CHG_REG_03, val);
}

void charger_charge_open(void)
{
    uint16_t val, val_cal, val_ext_efuse_1, val_ext_efuse_2, val_ext_efuse_3;

    if (pmu_get_chip_type() != PMU_CHIP_TYPE_1810P) {
        return;
    }

    chg_read(CHG_REG_79, &val);
    val &= ~REG_VBAT_OCP_EN;
    chg_write(CHG_REG_79, val);

    pmu_ext_get_efuse(PMU_EXT_EFUSE_PAGE_1, &val_ext_efuse_1);
    pmu_ext_get_efuse(PMU_EXT_EFUSE_PAGE_2, &val_ext_efuse_2);
    pmu_ext_get_efuse(PMU_EXT_EFUSE_PAGE_3, &val_ext_efuse_3);
    chg_cal_ver = GET_BITFIELD(val_ext_efuse_3, EXT_EFUSE_CAL_VER);
    TRACE(0, "%s: chg_cal_ver:%d, ext_efuse1/2/3=0x%x/0x%x/0x%x",
        __func__, chg_cal_ver, val_ext_efuse_1, val_ext_efuse_2, val_ext_efuse_3);

    if (chg_cal_ver) {
        charger_charge_disable();

        val_cal = GET_BITFIELD(val_ext_efuse_1, EXT_EFUSE_CAL_TRIM_BG_HV);
        chg_read(CHG_REG_10, &val);
        val = SET_BITFIELD(val, REG_TRIM_VBG_HV, val_cal);
        chg_write(CHG_REG_10, val);

        val_cal = GET_BITFIELD(val_ext_efuse_1, EXT_EFUSE_CAL_TRIM_VREF_PRE_HV);
        chg_read(CHG_REG_14, &val);
        val = SET_BITFIELD(val, REG_TRIM_VREF_PRE_HV, val_cal);
        chg_write(CHG_REG_14, val);

        val_cal = GET_BITFIELD(val_ext_efuse_1, EXT_EFUSE_CAL_TRIM_VREF_CC_HV);
        chg_read(CHG_REG_13, &val);
        val = SET_BITFIELD(val, REG_TRIM_VREF_CC_HV, val_cal);

        val_cal = GET_BITFIELD(val_ext_efuse_2, EXT_EFUSE_CAL_TRIM_VOREG_HV);
        val = SET_BITFIELD(val, REG_TRIM_VOREG_HV, val_cal);
        chg_write(CHG_REG_13, val);

        val_cal = GET_BITFIELD(val_ext_efuse_2, EXT_EFUSE_CAL_ACIN_PP_ILIMIT_SEL_HV);
        chg_read(CHG_REG_83, &val);
        val = SET_BITFIELD(val, REG_ACIN_PP_ILIMIT_SEL_HV, val_cal);
        chg_write(CHG_REG_83, val);

        val_cal = GET_BITFIELD(val_ext_efuse_3, EXT_EFUSE_CAL_ACIN_PP_ID_DELTA_VBIT_HV);
        chg_read(CHG_REG_A5, &val);
        val = SET_BITFIELD(val, REG_ACIN_PP_ID_DELTA_VBIT_HV, val_cal);
        chg_write(CHG_REG_A5, val);

        if (chg_cal_ver >= 2) {
            chg_read(CHG_REG_07, &val);
            val = SET_BITFIELD(val, REG_CHARGER_CV_COMP_CAP_HV, 0x6);
            val = SET_BITFIELD(val, REG_CHARGER_CV_COMP_RES_HV, 0x6);
            val = SET_BITFIELD(val, REG_CHARGER_CV_GM_SEL_HV, 0x4);
            chg_write(CHG_REG_07, val);

            val_cal = GET_BITFIELD(val_ext_efuse_2, EXT_EFUSE_CAL_TRIM_VREF_ITERM_HV);
            chg_read(CHG_REG_85, &val);
            val = SET_BITFIELD(val, REG_TRIM_VREF_ITERM_HV, val_cal);
            chg_write(CHG_REG_85, val);
        }

        if (chg_cal_ver >= 3) {
            pmu_ext_get_efuse(PMU_EXT_EFUSE_PAGE_4, &val);
            icc_comp = GET_BITFIELD(val, EXT_EFUSE_CAL_ICC_SEL_COMP);
            if (val & EXT_EFUSE_CAL_ICC_SEL_COMP_SIGN) {
                icc_comp = -icc_comp;
            }
            ipre_comp = GET_BITFIELD(val, EXT_EFUSE_CAL_IPRE_SEL_COMP);
            if (val & EXT_EFUSE_CAL_IPRE_SEL_COMP_SIGN) {
                ipre_comp = -ipre_comp;
            }
            TRACE(0, "%s: ext_efuse4=0x%x icc_comp=%d ipre_comp=%d", __func__, val, icc_comp, ipre_comp);
        }

        charger_charge_enable();
    }

    chg_read(CHG_REG_06, &val);
    val = SET_BITFIELD(val, REG_CHARGER_CC_GM_SEL_HV, 0x7);
    chg_write(CHG_REG_06, val);

    // Enable CC/CV charging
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
