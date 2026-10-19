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
#include "hal_location.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "pmu.h"
#include "hal_chipid.h"

#define xtal_read(reg, val)                 hal_analogif_reg_read(reg, val)
#define xtal_write(reg, val)                hal_analogif_reg_write(reg, val)

#define XTAL_CALIB_TIMEOUT_MS               5

// REG_200F
#define REG_BT_XTAL_PRECHARGE_VALUE_SHIFT   0
#define REG_BT_XTAL_PRECHARGE_VALUE_MASK    (0x7 << REG_BT_XTAL_PRECHARGE_VALUE_SHIFT)
#define REG_BT_XTAL_PRECHARGE_VALUE(n)      BITFIELD_VAL(REG_BT_XTAL_PRECHARGE_VALUE, n)
#define REG_BT_XTAL_PRECHARGE               (1 << 3)
#define REG_BT_XTAL_PRECHARGE_DR            (1 << 4)
#define REG_BT_XTAL_STABLE_DR               (1 << 5)
#define REG_BT_XTAL_STABLE                  (1 << 6)
#define REG_BT_XTAL_PU_DR                   (1 << 7)
#define REG_BT_XTAL_PU                      (1 << 8)
#define REG_BT_XTAL_PRECHARGE_DIORC_DR      (1 << 9)
#define REG_BT_XTAL_PRECHARGE_DIORC         (1 << 10)

// REG_2025
#define REG_PUOSC_ARB_THRESH_SHIFT          0
#define REG_PUOSC_ARB_THRESH_MASK           (0xF << REG_PUOSC_ARB_THRESH_SHIFT)
#define REG_PUOSC_ARB_THRESH(n)             BITFIELD_VAL(REG_PUOSC_ARB_THRESH, n)
#define REG_PUOSC_GUD_THRESH_SHIFT          4
#define REG_PUOSC_GUD_THRESH_MASK           (0xF << REG_PUOSC_GUD_THRESH_SHIFT)
#define REG_PUOSC_GUD_THRESH(n)             BITFIELD_VAL(REG_PUOSC_GUD_THRESH, n)
#define REG_FASTPD_PROTECT_MODE             (1 << 8)

// REG_2050
#define REG_XTAL_PULLDOWN_EN                (1 << 0)
#define REG_XTAL_PULLDOWN_RSEL_SHIFT        1
#define REG_XTAL_PULLDOWN_RSEL_MASK         (0x7 << REG_XTAL_PULLDOWN_RSEL_SHIFT)
#define REG_XTAL_PULLDOWN_RSEL(n)           BITFIELD_VAL(REG_XTAL_PULLDOWN_RSEL, n)
#define REG_XTAL_LDO_BYPASS                 (1 << 4)
#define REG_XTAL_MAIN_IKICK_SEL_DR          (1 << 5)

#define REG_XTAL_MAIN_ICORE_SEL_SHIFT       8
#define REG_XTAL_MAIN_ICORE_SEL_MASK        (0x1F << REG_XTAL_MAIN_ICORE_SEL_SHIFT)
#define REG_XTAL_MAIN_ICORE_SEL(n)          BITFIELD_VAL(REG_XTAL_MAIN_ICORE_SEL, n)
#define REG_XTAL_MAIN_IKICK_SEL_T_SHIFT     13
#define REG_XTAL_MAIN_IKICK_SEL_T_MASK      (0x7 << REG_XTAL_MAIN_IKICK_SEL_T_SHIFT)
#define REG_XTAL_MAIN_IKICK_SEL_T(n)        BITFIELD_VAL(REG_XTAL_MAIN_IKICK_SEL_T, n)

// REG_2053
#define REG_XTAL_PU_CLKOUT                  (1 << 3)
#define REG_XTAL_DIV1024_OUT_EN             (1 << 4)
#define REG_XTAL_FASTUP_INJ_MOD_SEL_SHIFT   5
#define REG_XTAL_FASTUP_INJ_MOD_SEL_MASK    (0x3 << REG_XTAL_FASTUP_INJ_MOD_SEL_SHIFT)
#define REG_XTAL_FASTUP_INJ_MOD_SEL(n)      BITFIELD_VAL(REG_XTAL_FASTUP_INJ_MOD_SEL, n)
#define REG_XTAL_FASTUP_RCOSC_SDM_CLK_SEL_SHIFT 7
#define REG_XTAL_FASTUP_RCOSC_SDM_CLK_SEL_MASK (0x3 << REG_XTAL_FASTUP_RCOSC_SDM_CLK_SEL_SHIFT)
#define REG_XTAL_FASTUP_RCOSC_SDM_CLK_SEL(n) BITFIELD_VAL(REG_XTAL_FASTUP_RCOSC_SDM_CLK_SEL, n)
#define REG_XTAL_FASTUP_CHG_CAP_SHIFT       9
#define REG_XTAL_FASTUP_CHG_CAP_MASK        (0x7 << REG_XTAL_FASTUP_CHG_CAP_SHIFT)
#define REG_XTAL_FASTUP_CHG_CAP(n)          BITFIELD_VAL(REG_XTAL_FASTUP_CHG_CAP, n)
#define REG_XTAL_FASTUP_CHG_DIODE_SHIFT     12
#define REG_XTAL_FASTUP_CHG_DIODE_MASK      (0x7 << REG_XTAL_FASTUP_CHG_DIODE_SHIFT)
#define REG_XTAL_FASTUP_CHG_DIODE(n)        BITFIELD_VAL(REG_XTAL_FASTUP_CHG_DIODE, n)

// REG_2054
#define REG_XTAL_FASTUP_CHG_GAIN_SHIFT      0
#define REG_XTAL_FASTUP_CHG_GAIN_MASK       (0xFF << REG_XTAL_FASTUP_CHG_GAIN_SHIFT)
#define REG_XTAL_FASTUP_CHG_GAIN(n)         BITFIELD_VAL(REG_XTAL_FASTUP_CHG_GAIN, n)
#define REG_XTAL_FASTUP_CHG_PASS_SHIFT      8
#define REG_XTAL_FASTUP_CHG_PASS_MASK       (0x3 << REG_XTAL_FASTUP_CHG_PASS_SHIFT)
#define REG_XTAL_FASTUP_CHG_PASS(n)         BITFIELD_VAL(REG_XTAL_FASTUP_CHG_PASS, n)
#define REG_XTAL_FASTUP_CHG_PERIOD          (1 << 10)
#define REG_XTAL_FASTUP_CHG_PULSE_SHIFT     11
#define REG_XTAL_FASTUP_CHG_PULSE_MASK      (0x7 << REG_XTAL_FASTUP_CHG_PULSE_SHIFT)
#define REG_XTAL_FASTUP_CHG_PULSE(n)        BITFIELD_VAL(REG_XTAL_FASTUP_CHG_PULSE, n)

// REG_2055
#define REG_XTAL_FASTUP_CHG_STOP_SHIFT      0
#define REG_XTAL_FASTUP_CHG_STOP_MASK       (0x7 << REG_XTAL_FASTUP_CHG_STOP_SHIFT)
#define REG_XTAL_FASTUP_CHG_STOP(n)         BITFIELD_VAL(REG_XTAL_FASTUP_CHG_STOP, n)
#define REG_XTAL_FASTUP_CHG_VREF_SHIFT      3
#define REG_XTAL_FASTUP_CHG_VREF_MASK       (0x3 << REG_XTAL_FASTUP_CHG_VREF_SHIFT)
#define REG_XTAL_FASTUP_CHG_VREF(n)         BITFIELD_VAL(REG_XTAL_FASTUP_CHG_VREF, n)
#define REG_XTAL_FASTUP_CHG_WAIT_SHIFT      5
#define REG_XTAL_FASTUP_CHG_WAIT_MASK       (0x3 << REG_XTAL_FASTUP_CHG_WAIT_SHIFT)
#define REG_XTAL_FASTUP_CHG_WAIT(n)         BITFIELD_VAL(REG_XTAL_FASTUP_CHG_WAIT, n)
#define REG_XTAL_FASTUP_INJ_SHORT_SHIFT     7
#define REG_XTAL_FASTUP_INJ_SHORT_MASK      (0x3 << REG_XTAL_FASTUP_INJ_SHORT_SHIFT)
#define REG_XTAL_FASTUP_INJ_SHORT(n)        BITFIELD_VAL(REG_XTAL_FASTUP_INJ_SHORT, n)
#define REG_XTAL_FASTUP_CHG_RINJ_SHIFT      9
#define REG_XTAL_FASTUP_CHG_RINJ_MASK       (0x3 << REG_XTAL_FASTUP_CHG_RINJ_SHIFT)
#define REG_XTAL_FASTUP_CHG_RINJ(n)         BITFIELD_VAL(REG_XTAL_FASTUP_CHG_RINJ, n)
#define REG_XTAL_FASTUP_VCM_SEL_SHIFT       11
#define REG_XTAL_FASTUP_VCM_SEL_MASK        (0x7 << REG_XTAL_FASTUP_VCM_SEL_SHIFT)
#define REG_XTAL_FASTUP_VCM_SEL(n)          BITFIELD_VAL(REG_XTAL_FASTUP_VCM_SEL, n)

// REG_2056
#define REG_XTAL_FASTUP_RCOSC_CLK_DLY_SEL_SHIFT 0
#define REG_XTAL_FASTUP_RCOSC_CLK_DLY_SEL_MASK (0x7 << REG_XTAL_FASTUP_RCOSC_CLK_DLY_SEL_SHIFT)
#define REG_XTAL_FASTUP_RCOSC_CLK_DLY_SEL(n) BITFIELD_VAL(REG_XTAL_FASTUP_RCOSC_CLK_DLY_SEL, n)
#define REG_XTAL_FASTUP_RCOSC_CAL_CLK_SEL_SHIFT 3
#define REG_XTAL_FASTUP_RCOSC_CAL_CLK_SEL_MASK (0x3 << REG_XTAL_FASTUP_RCOSC_CAL_CLK_SEL_SHIFT)
#define REG_XTAL_FASTUP_RCOSC_CAL_CLK_SEL(n) BITFIELD_VAL(REG_XTAL_FASTUP_RCOSC_CAL_CLK_SEL, n)
#define REG_XTAL_FASTUP_RCOSC_CLK_DEBUG_EN  (1 << 5)
#define REG_XTAL_FASTUP_RCOSC_PRECHG_BYPASS (1 << 6)
#define REG_XTAL_FASTUP_PH_SEL_DISABLE      (1 << 7)
#define REG_XTAL_ACBUF_MAIN_DIV2_EN         (1 << 8)
#define REG_XTAL_MAIN_CL_SEL_SHIFT          9
#define REG_XTAL_MAIN_CL_SEL_MASK           (0xF << REG_XTAL_MAIN_CL_SEL_SHIFT)
#define REG_XTAL_MAIN_CL_SEL(n)             BITFIELD_VAL(REG_XTAL_MAIN_CL_SEL, n)
#define REG_XTAL_MAIN_CORE_BIAS_DOUBLE      (1 << 13)
#define REG_XTAL_FASTUP_RCOSC_DEBUG         (1 << 14)

// REG_2057
#define REG_RCOSC_CLK_SEL_SHIFT             0
#define REG_RCOSC_CLK_SEL_MASK              (0x3 << REG_RCOSC_CLK_SEL_SHIFT)
#define REG_RCOSC_CLK_SEL(n)                BITFIELD_VAL(REG_RCOSC_CLK_SEL, n)
#define REG_ISEL_CAL_2ND_EN                 (1 << 2)
#define REG_RCOSC_CAL_CSEL_EN               (1 << 3)
#define REG_RCOSC_CAL_ISEL_EN               (1 << 4)
#define REG_RCOSC_CAL_ISEL_EN_DR            (1 << 5)
#define REG_RCOSC_CAL_INIT_SHIFT            6
#define REG_RCOSC_CAL_INIT_MASK             (0x7F << REG_RCOSC_CAL_INIT_SHIFT)
#define REG_RCOSC_CAL_INIT(n)               BITFIELD_VAL(REG_RCOSC_CAL_INIT, n)
#define REG_RCOSC_CAL_INIT_DR               (1 << 13)

// REG_2058
#define RCOSC_CAL_TIME_SEL_SHIFT            0
#define RCOSC_CAL_TIME_SEL_MASK             (0x7 << RCOSC_CAL_TIME_SEL_SHIFT)
#define RCOSC_CAL_TIME_SEL(n)               BITFIELD_VAL(RCOSC_CAL_TIME_SEL, n)
#define REG_RCOSC_WAIT_TIME_SHIFT           3
#define REG_RCOSC_WAIT_TIME_MASK            (0x7 << REG_RCOSC_WAIT_TIME_SHIFT)
#define REG_RCOSC_WAIT_TIME(n)              BITFIELD_VAL(REG_RCOSC_WAIT_TIME, n)
#define REG_RCOSC_WAIT_C2I_SHIFT            6
#define REG_RCOSC_WAIT_C2I_MASK             (0x3FF << REG_RCOSC_WAIT_C2I_SHIFT)
#define REG_RCOSC_WAIT_C2I(n)               BITFIELD_VAL(REG_RCOSC_WAIT_C2I, n)

// REG_2059
#define REG_RCOSC_WAIT_I2F_SHIFT            0
#define REG_RCOSC_WAIT_I2F_MASK             (0x3FF << REG_RCOSC_WAIT_I2F_SHIFT)
#define REG_RCOSC_WAIT_I2F(n)               BITFIELD_VAL(REG_RCOSC_WAIT_I2F, n)
#define REG_XTAL_RCOSC_CAL_CSEL_DR          (1 << 10)
#define REG_XTAL_RCOSC_ISEL_DR              (1 << 11)
#define REG_XTAL_RCOSC_CAL_ISEL_DR          (1 << 12)
#define REG_CSEL_CAL_POLARITY               (1 << 13)
#define REG_ISEL_CAL_POLARITY               (1 << 14)

// REG_205A
#define REG_XTAL_RCOSC_CAL_CSEL_SHIFT       0
#define REG_XTAL_RCOSC_CAL_CSEL_MASK        (0x7F << REG_XTAL_RCOSC_CAL_CSEL_SHIFT)
#define REG_XTAL_RCOSC_CAL_CSEL(n)          BITFIELD_VAL(REG_XTAL_RCOSC_CAL_CSEL, n)
#define REG_XTAL_RCOSC_ISEL_SHIFT           7
#define REG_XTAL_RCOSC_ISEL_MASK            (0x7F << REG_XTAL_RCOSC_ISEL_SHIFT)
#define REG_XTAL_RCOSC_ISEL(n)              BITFIELD_VAL(REG_XTAL_RCOSC_ISEL, n)

// REG_205B
#define REG_XTAL_RCOSC_CAL_ISEL_SHIFT       0
#define REG_XTAL_RCOSC_CAL_ISEL_MASK        (0x7F << REG_XTAL_RCOSC_CAL_ISEL_SHIFT)
#define REG_XTAL_RCOSC_CAL_ISEL(n)          BITFIELD_VAL(REG_XTAL_RCOSC_CAL_ISEL, n)
#define REG_CNT_RCOSC_END_ISEL_0_SHIFT      7
#define REG_CNT_RCOSC_END_ISEL_0_MASK       (0xF << REG_CNT_RCOSC_END_ISEL_0_SHIFT)
#define REG_CNT_RCOSC_END_ISEL_0(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_ISEL_0, n)
#define REG_CNT_RCOSC_END_ISEL_1_SHIFT      11
#define REG_CNT_RCOSC_END_ISEL_1_MASK       (0xF << REG_CNT_RCOSC_END_ISEL_1_SHIFT)
#define REG_CNT_RCOSC_END_ISEL_1(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_ISEL_1, n)

// REG_205C
#define REG_CNT_RCOSC_END_ISEL_2_SHIFT      0
#define REG_CNT_RCOSC_END_ISEL_2_MASK       (0xF << REG_CNT_RCOSC_END_ISEL_2_SHIFT)
#define REG_CNT_RCOSC_END_ISEL_2(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_ISEL_2, n)
#define REG_CNT_RCOSC_END_ISEL_3_SHIFT      4
#define REG_CNT_RCOSC_END_ISEL_3_MASK       (0xF << REG_CNT_RCOSC_END_ISEL_3_SHIFT)
#define REG_CNT_RCOSC_END_ISEL_3(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_ISEL_3, n)
#define REG_CNT_RCOSC_END_ISEL_4_SHIFT      8
#define REG_CNT_RCOSC_END_ISEL_4_MASK       (0xF << REG_CNT_RCOSC_END_ISEL_4_SHIFT)
#define REG_CNT_RCOSC_END_ISEL_4(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_ISEL_4, n)
#define REG_CNT_RCOSC_END_ISEL_5_SHIFT      12
#define REG_CNT_RCOSC_END_ISEL_5_MASK       (0xF << REG_CNT_RCOSC_END_ISEL_5_SHIFT)
#define REG_CNT_RCOSC_END_ISEL_5(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_ISEL_5, n)

// REG_205D
#define REG_CNT_RCOSC_END_ISEL_6_SHIFT      0
#define REG_CNT_RCOSC_END_ISEL_6_MASK       (0xF << REG_CNT_RCOSC_END_ISEL_6_SHIFT)
#define REG_CNT_RCOSC_END_ISEL_6(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_ISEL_6, n)
#define REG_XTAL_CLK_FBC_EDGE               (1 << 4)
#define REG_XTAL_INT_DEC_SEL_SHIFT          5
#define REG_XTAL_INT_DEC_SEL_MASK           (0x7 << REG_XTAL_INT_DEC_SEL_SHIFT)
#define REG_XTAL_INT_DEC_SEL(n)             BITFIELD_VAL(REG_XTAL_INT_DEC_SEL, n)
#define REG_XTAL_DITHER_BYPASS              (1 << 8)
#define REG_XTAL_PRESCALER_DEL_SEL_SHIFT    9
#define REG_XTAL_PRESCALER_DEL_SEL_MASK     (0xF << REG_XTAL_PRESCALER_DEL_SEL_SHIFT)
#define REG_XTAL_PRESCALER_DEL_SEL(n)       BITFIELD_VAL(REG_XTAL_PRESCALER_DEL_SEL, n)
#define REG_XTAL_RCOSC_DIV_DR               (1 << 13)
#define REG_XTAL_RCOSC_DIV_FRAC_SHIFT       14
#define REG_XTAL_RCOSC_DIV_FRAC_MASK        (0x3 << REG_XTAL_RCOSC_DIV_FRAC_SHIFT)
#define REG_XTAL_RCOSC_DIV_FRAC(n)          BITFIELD_VAL(REG_XTAL_RCOSC_DIV_FRAC, n)

// REG_205E
#define REG_CSEL_CNTEND_DELTA_SHIFT         0
#define REG_CSEL_CNTEND_DELTA_MASK          (0xFFFF << REG_CSEL_CNTEND_DELTA_SHIFT)
#define REG_CSEL_CNTEND_DELTA(n)            BITFIELD_VAL(REG_CSEL_CNTEND_DELTA, n)

// REG_205F
#define REG_ISEL_CNTEND_DELTA_SHIFT         0
#define REG_ISEL_CNTEND_DELTA_MASK          (0xFFFF << REG_ISEL_CNTEND_DELTA_SHIFT)
#define REG_ISEL_CNTEND_DELTA(n)            BITFIELD_VAL(REG_ISEL_CNTEND_DELTA, n)

// REG_2060
#define REG_XTAL_RCOSC_DIV_INT_SHIFT        0
#define REG_XTAL_RCOSC_DIV_INT_MASK         (0x7F << REG_XTAL_RCOSC_DIV_INT_SHIFT)
#define REG_XTAL_RCOSC_DIV_INT(n)           BITFIELD_VAL(REG_XTAL_RCOSC_DIV_INT, n)
#define REG_XTAL_FASTUP_PRECHG_DR           (1 << 7)
#define REG_XTAL_FASTUP_PRECHG              (1 << 8)

// REG_2062
#define REG_RCOSC_CAL_MODE_SEL              (1 << 10)
#define REG_RCOSC_ISEL_WAKEUP_SW            (1 << 11)
#define REG_RCOSC_SDM_ADJ_SEL               (1 << 12)
#define REG_XTAL_SDM_CLK_EN_DR              (1 << 13)
#define REG_XTAL_SDM_CLK_EN                 (1 << 14)

// REG_2064
#define REG_XTAL_SDM_RSTN_EN_DR             (1 << 0)
#define REG_XTAL_SDM_RSTN_EN                (1 << 1)




#define REG_XTAL_CAL_CLK_EN                 (1 << 6)
#define REG_XTAL_SDM_CLK_GATE               (1 << 7)
#define REG_RCOSC_ADJ_CAL_MODE              (1 << 8)
#define REG_RCOSC_ADJ_CNT_STEP0_SHIFT       9
#define REG_RCOSC_ADJ_CNT_STEP0_MASK        (0x1F << REG_RCOSC_ADJ_CNT_STEP0_SHIFT)
#define REG_RCOSC_ADJ_CNT_STEP0(n)          BITFIELD_VAL(REG_RCOSC_ADJ_CNT_STEP0, n)

// REG_2065
#define REG_RCOSC_ADJ_CNT_STEP1_SHIFT       0
#define REG_RCOSC_ADJ_CNT_STEP1_MASK        (0x1F << REG_RCOSC_ADJ_CNT_STEP1_SHIFT)
#define REG_RCOSC_ADJ_CNT_STEP1(n)          BITFIELD_VAL(REG_RCOSC_ADJ_CNT_STEP1, n)
#define REG_RCOSC_ADJ_CNT_STEP2_SHIFT       5
#define REG_RCOSC_ADJ_CNT_STEP2_MASK        (0x1F << REG_RCOSC_ADJ_CNT_STEP2_SHIFT)
#define REG_RCOSC_ADJ_CNT_STEP2(n)          BITFIELD_VAL(REG_RCOSC_ADJ_CNT_STEP2, n)
#define REG_WAKEUP_CAL_EN                   (1 << 10)
#define REG_XTAL_CNT_DIV_SHIFT              11
#define REG_XTAL_CNT_DIV_MASK               (0x1F << REG_XTAL_CNT_DIV_SHIFT)
#define REG_XTAL_CNT_DIV(n)                 BITFIELD_VAL(REG_XTAL_CNT_DIV, n)

// REG_2066
#define REG_RCOSC_ADJ_CNT_STEP3_SHIFT       0
#define REG_RCOSC_ADJ_CNT_STEP3_MASK        (0x7F << REG_RCOSC_ADJ_CNT_STEP3_SHIFT)
#define REG_RCOSC_ADJ_CNT_STEP3(n)          BITFIELD_VAL(REG_RCOSC_ADJ_CNT_STEP3, n)
#define REG_XTAL_CNT_DIV_EN                 (1 << 7)
#define REG_XTAL_MAIN_CMOM_SHORT_EN         (1 << 8)

// REG_206A
#define AON_DBG_REG4_SHIFT                  0
#define AON_DBG_REG4_MASK                   (0xFFFF << AON_DBG_REG4_SHIFT)
#define AON_DBG_REG4(n)                     BITFIELD_VAL(AON_DBG_REG4, n)

#define AON_DBG_REG_ISEL_DONE               (1 << 1)
#define AON_DBG_REG_CSEL_DONE               (1 << 2)

// REG_2074
#define REG_XTAL_RCOSC_ISEL_THRES_L_SHIFT   0
#define REG_XTAL_RCOSC_ISEL_THRES_L_MASK    (0x7F << REG_XTAL_RCOSC_ISEL_THRES_L_SHIFT)
#define REG_XTAL_RCOSC_ISEL_THRES_L(n)      BITFIELD_VAL(REG_XTAL_RCOSC_ISEL_THRES_L, n)
#define REG_XTAL_RCOSC_ISEL_THRES_H_SHIFT   7
#define REG_XTAL_RCOSC_ISEL_THRES_H_MASK    (0x7F << REG_XTAL_RCOSC_ISEL_THRES_H_SHIFT)
#define REG_XTAL_RCOSC_ISEL_THRES_H(n)      BITFIELD_VAL(REG_XTAL_RCOSC_ISEL_THRES_H, n)

// REG_2075
#define REG_ISEL_CAL_DELTA_SHIFT            0
#define REG_ISEL_CAL_DELTA_MASK             (0x3F << REG_ISEL_CAL_DELTA_SHIFT)
#define REG_ISEL_CAL_DELTA(n)               BITFIELD_VAL(REG_ISEL_CAL_DELTA, n)
#define REG_RCOSC_CAL_FRAC_EN               (1 << 6)
#define REG_RCOSC_CAL_FRAC_EN_DR            (1 << 7)
#define REG_XTAL_RCOSC_CAL_FRAC_SHIFT       8
#define REG_XTAL_RCOSC_CAL_FRAC_MASK        (0x7F << REG_XTAL_RCOSC_CAL_FRAC_SHIFT)
#define REG_XTAL_RCOSC_CAL_FRAC(n)          BITFIELD_VAL(REG_XTAL_RCOSC_CAL_FRAC, n)
#define REG_XTAL_RCOSC_CAL_FRAC_DR          (1 << 15)

// REG_2076
#define REG_CNT_RCOSC_END_FRAC_0_SHIFT      0
#define REG_CNT_RCOSC_END_FRAC_0_MASK       (0xF << REG_CNT_RCOSC_END_FRAC_0_SHIFT)
#define REG_CNT_RCOSC_END_FRAC_0(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_FRAC_0, n)
#define REG_CNT_RCOSC_END_FRAC_1_SHIFT      4
#define REG_CNT_RCOSC_END_FRAC_1_MASK       (0xF << REG_CNT_RCOSC_END_FRAC_1_SHIFT)
#define REG_CNT_RCOSC_END_FRAC_1(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_FRAC_1, n)
#define REG_CNT_RCOSC_END_FRAC_2_SHIFT      8
#define REG_CNT_RCOSC_END_FRAC_2_MASK       (0xF << REG_CNT_RCOSC_END_FRAC_2_SHIFT)
#define REG_CNT_RCOSC_END_FRAC_2(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_FRAC_2, n)
#define REG_CNT_RCOSC_END_FRAC_3_SHIFT      12
#define REG_CNT_RCOSC_END_FRAC_3_MASK       (0xF << REG_CNT_RCOSC_END_FRAC_3_SHIFT)
#define REG_CNT_RCOSC_END_FRAC_3(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_FRAC_3, n)

// REG_2077
#define REG_CNT_RCOSC_END_FRAC_4_SHIFT      0
#define REG_CNT_RCOSC_END_FRAC_4_MASK       (0xF << REG_CNT_RCOSC_END_FRAC_4_SHIFT)
#define REG_CNT_RCOSC_END_FRAC_4(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_FRAC_4, n)
#define REG_CNT_RCOSC_END_FRAC_5_SHIFT      4
#define REG_CNT_RCOSC_END_FRAC_5_MASK       (0xF << REG_CNT_RCOSC_END_FRAC_5_SHIFT)
#define REG_CNT_RCOSC_END_FRAC_5(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_FRAC_5, n)
#define REG_CNT_RCOSC_END_FRAC_6_SHIFT      8
#define REG_CNT_RCOSC_END_FRAC_6_MASK       (0xF << REG_CNT_RCOSC_END_FRAC_6_SHIFT)
#define REG_CNT_RCOSC_END_FRAC_6(n)         BITFIELD_VAL(REG_CNT_RCOSC_END_FRAC_6, n)
#define REG_FRAC_CAL_POLARITY               (1 << 12)
#define REG_RCOSC_ADJ_CAL_INIT_DR           (1 << 13)
#define REG_RCOSC_ADJ_CAL_EN                (1 << 14)
#define REG_RCOSC_ADJ_CAL_EN_DR             (1 << 15)

// REG_2078
#define REG_RCOSC_ADJ_CAL_INIT_SHIFT        0
#define REG_RCOSC_ADJ_CAL_INIT_MASK         (0x7F << REG_RCOSC_ADJ_CAL_INIT_SHIFT)
#define REG_RCOSC_ADJ_CAL_INIT(n)           BITFIELD_VAL(REG_RCOSC_ADJ_CAL_INIT, n)
#define REG_RCOSC_ADJ_WAIT_TIME_SHIFT       7
#define REG_RCOSC_ADJ_WAIT_TIME_MASK        (0x7 << REG_RCOSC_ADJ_WAIT_TIME_SHIFT)
#define REG_RCOSC_ADJ_WAIT_TIME(n)          BITFIELD_VAL(REG_RCOSC_ADJ_WAIT_TIME, n)
#define REG_RCOSC_DELTA_STEP0_SHIFT         10
#define REG_RCOSC_DELTA_STEP0_MASK          (0x3F << REG_RCOSC_DELTA_STEP0_SHIFT)
#define REG_RCOSC_DELTA_STEP0(n)            BITFIELD_VAL(REG_RCOSC_DELTA_STEP0, n)

// REG_2079
#define REG_RCOSC_DELTA_STEP1_SHIFT         0
#define REG_RCOSC_DELTA_STEP1_MASK          (0x3F << REG_RCOSC_DELTA_STEP1_SHIFT)
#define REG_RCOSC_DELTA_STEP1(n)            BITFIELD_VAL(REG_RCOSC_DELTA_STEP1, n)
#define REG_RCOSC_DELTA_STEP2_SHIFT         6
#define REG_RCOSC_DELTA_STEP2_MASK          (0x3F << REG_RCOSC_DELTA_STEP2_SHIFT)
#define REG_RCOSC_DELTA_STEP2(n)            BITFIELD_VAL(REG_RCOSC_DELTA_STEP2, n)
#define REG_XTAL_RCOSC_IBIT_DR              (1 << 12)
#define REG_RCOSC_CAL_OUT_POLARITY          (1 << 13)
#define REG_XTAL_RCOSC_CAL_EN_DR            (1 << 14)
#define REG_XTAL_RCOSC_CAL_EN               (1 << 15)

// REG_207A
#define REG_RCOSC_DELTA_STEP3_SHIFT         0
#define REG_RCOSC_DELTA_STEP3_MASK          (0x3F << REG_RCOSC_DELTA_STEP3_SHIFT)
#define REG_RCOSC_DELTA_STEP3(n)            BITFIELD_VAL(REG_RCOSC_DELTA_STEP3, n)
#define REG_XTAL_RCOSC_IBIT_SHIFT           6
#define REG_XTAL_RCOSC_IBIT_MASK            (0x7F << REG_XTAL_RCOSC_IBIT_SHIFT)
#define REG_XTAL_RCOSC_IBIT(n)              BITFIELD_VAL(REG_XTAL_RCOSC_IBIT, n)

// REG_207B
#define REG_XTAL_RCOSC_CAL_CSEL_ADD_SHIFT   0
#define REG_XTAL_RCOSC_CAL_CSEL_ADD_MASK    (0xF << REG_XTAL_RCOSC_CAL_CSEL_ADD_SHIFT)
#define REG_XTAL_RCOSC_CAL_CSEL_ADD(n)      BITFIELD_VAL(REG_XTAL_RCOSC_CAL_CSEL_ADD, n)
#define REG_XTAL_RCOSC_CAL_ISEL_ADD_SHIFT   4
#define REG_XTAL_RCOSC_CAL_ISEL_ADD_MASK    (0xF << REG_XTAL_RCOSC_CAL_ISEL_ADD_SHIFT)
#define REG_XTAL_RCOSC_CAL_ISEL_ADD(n)      BITFIELD_VAL(REG_XTAL_RCOSC_CAL_ISEL_ADD, n)
#define REG_WAIT_WAKEUP_CAL_SHIFT           8
#define REG_WAIT_WAKEUP_CAL_MASK            (0x7F << REG_WAIT_WAKEUP_CAL_SHIFT)
#define REG_WAIT_WAKEUP_CAL(n)              BITFIELD_VAL(REG_WAIT_WAKEUP_CAL, n)

enum XTAL_REG_T {
    XTAL_REG_2_0F           = RF2_REG(0x0F),
    XTAL_REG_2_25           = RF2_REG(0x25),
    XTAL_REG_2_50           = RF2_REG(0x50),
    XTAL_REG_2_53           = RF2_REG(0x53),
    XTAL_REG_2_54           = RF2_REG(0x54),
    XTAL_REG_2_55           = RF2_REG(0x55),
    XTAL_REG_2_56           = RF2_REG(0x56),
    XTAL_REG_2_57           = RF2_REG(0x57),
    XTAL_REG_2_58           = RF2_REG(0x58),
    XTAL_REG_2_59           = RF2_REG(0x59),
    XTAL_REG_2_5A           = RF2_REG(0x5A),
    XTAL_REG_2_5B           = RF2_REG(0x5B),
    XTAL_REG_2_5C           = RF2_REG(0x5C),
    XTAL_REG_2_5D           = RF2_REG(0x5D),
    XTAL_REG_2_5E           = RF2_REG(0x5E),
    XTAL_REG_2_5F           = RF2_REG(0x5F),
    XTAL_REG_2_60           = RF2_REG(0x60),
    XTAL_REG_2_62           = RF2_REG(0x62),
    XTAL_REG_2_64           = RF2_REG(0x64),
    XTAL_REG_2_65           = RF2_REG(0x65),
    XTAL_REG_2_66           = RF2_REG(0x66),
    XTAL_REG_2_6A           = RF2_REG(0x6A),
    XTAL_REG_2_74           = RF2_REG(0x74),
    XTAL_REG_2_75           = RF2_REG(0x75),
    XTAL_REG_2_76           = RF2_REG(0x76),
    XTAL_REG_2_77           = RF2_REG(0x77),
    XTAL_REG_2_78           = RF2_REG(0x78),
    XTAL_REG_2_79           = RF2_REG(0x79),
    XTAL_REG_2_7A           = RF2_REG(0x7A),
    XTAL_REG_2_7B           = RF2_REG(0x7B),
};

int xtal_fast_wakeup_enable(void)
{
    uint16_t val;
    int ret = 0;

#ifdef SIMU
    return ret;
#endif

    xtal_read(XTAL_REG_2_64, &val);
    val |= REG_XTAL_CAL_CLK_EN;
    xtal_write(XTAL_REG_2_64, val);

    xtal_read(XTAL_REG_2_57, &val);
    val = SET_BITFIELD(val, REG_RCOSC_CLK_SEL, 0x0);
    xtal_write(XTAL_REG_2_57, val);

    xtal_read(XTAL_REG_2_56, &val);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_RCOSC_CAL_CLK_SEL, 0x0);
    xtal_write(XTAL_REG_2_56, val);

    xtal_read(XTAL_REG_2_58, &val);
    val = SET_BITFIELD(val, REG_RCOSC_WAIT_TIME, 0x7);
    val = SET_BITFIELD(val, RCOSC_CAL_TIME_SEL, 0x7);
    val = SET_BITFIELD(val, REG_RCOSC_WAIT_C2I, 0xF);
    xtal_write(XTAL_REG_2_58, val);

    xtal_read(XTAL_REG_2_59, &val);
    val = SET_BITFIELD(val, REG_RCOSC_WAIT_I2F, 0xF);
    xtal_write(XTAL_REG_2_59, val);

    xtal_read(XTAL_REG_2_62, &val);
    val |= REG_RCOSC_CAL_MODE_SEL;
    val &= ~(REG_RCOSC_SDM_ADJ_SEL | REG_RCOSC_ISEL_WAKEUP_SW);
    xtal_write(XTAL_REG_2_62, val);

    xtal_read(XTAL_REG_2_57, &val);
    val &= ~REG_ISEL_CAL_2ND_EN;
    xtal_write(XTAL_REG_2_57, val);

    xtal_read(XTAL_REG_2_59, &val);
    val &= ~REG_XTAL_RCOSC_ISEL_DR;
    xtal_write(XTAL_REG_2_59, val);

    xtal_read(XTAL_REG_2_5A, &val);
    val = SET_BITFIELD(val, REG_XTAL_RCOSC_ISEL, 0x40);
    xtal_write(XTAL_REG_2_5A, val);

    xtal_read(XTAL_REG_2_57, &val);
    val &= ~(REG_RCOSC_CAL_ISEL_EN_DR | REG_RCOSC_CAL_ISEL_EN);
    xtal_write(XTAL_REG_2_57, val);

    xtal_read(XTAL_REG_2_75, &val);
    val &= ~(REG_RCOSC_CAL_FRAC_EN_DR | REG_RCOSC_CAL_FRAC_EN);
    xtal_write(XTAL_REG_2_75, val);

    xtal_read(XTAL_REG_2_57, &val);
    val &= ~REG_RCOSC_CAL_INIT_DR;
    val = SET_BITFIELD(val, REG_RCOSC_CAL_INIT, 0x40);
    xtal_write(XTAL_REG_2_57, val);

    xtal_read(XTAL_REG_2_7B, &val);
    val = SET_BITFIELD(val, REG_XTAL_RCOSC_CAL_CSEL_ADD, 0x0);
    val = SET_BITFIELD(val, REG_XTAL_RCOSC_CAL_ISEL_ADD, 0x0);
    xtal_write(XTAL_REG_2_7B, val);

    xtal_read(XTAL_REG_2_74, &val);
    val = SET_BITFIELD(val, REG_XTAL_RCOSC_ISEL_THRES_L, 0x1);
    val = SET_BITFIELD(val, REG_XTAL_RCOSC_ISEL_THRES_H, 0x7F);
    xtal_write(XTAL_REG_2_74, val);

    xtal_read(XTAL_REG_2_75, &val);
    val = SET_BITFIELD(val, REG_ISEL_CAL_DELTA, 0x0);
    xtal_write(XTAL_REG_2_75, val);

    // reg_csel_cntend_delta
    xtal_write(XTAL_REG_2_5E, 0);

    // reg_isel_cntend_delta
    xtal_write(XTAL_REG_2_5F, 0);

    xtal_read(XTAL_REG_2_59, &val);
    val &= ~REG_XTAL_RCOSC_CAL_CSEL_DR;
    xtal_write(XTAL_REG_2_59, val);

    xtal_read(XTAL_REG_2_5A, &val);
    val = SET_BITFIELD(val, REG_XTAL_RCOSC_CAL_CSEL, 0x40);
    xtal_write(XTAL_REG_2_5A, val);

    xtal_read(XTAL_REG_2_59, &val);
    val &= ~REG_XTAL_RCOSC_CAL_ISEL_DR;
    xtal_write(XTAL_REG_2_59, val);

    xtal_read(XTAL_REG_2_5B, &val);
    val = SET_BITFIELD(val, REG_XTAL_RCOSC_CAL_ISEL, 0x40);
    xtal_write(XTAL_REG_2_5B, val);

    xtal_read(XTAL_REG_2_75, &val);
    val &= ~REG_XTAL_RCOSC_CAL_FRAC_DR;
    val = SET_BITFIELD(val, REG_XTAL_RCOSC_CAL_FRAC, 0x40);
    xtal_write(XTAL_REG_2_75, val);

    xtal_read(XTAL_REG_2_59, &val);
    val &= ~(REG_CSEL_CAL_POLARITY | REG_ISEL_CAL_POLARITY);
    xtal_write(XTAL_REG_2_59, val);

    xtal_read(XTAL_REG_2_77, &val);
    val &= ~REG_FRAC_CAL_POLARITY;
    xtal_write(XTAL_REG_2_77, val);

    xtal_read(XTAL_REG_2_5D, &val);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_ISEL_6, 0xF);
    xtal_write(XTAL_REG_2_5D, val);

    xtal_read(XTAL_REG_2_5C, &val);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_ISEL_5, 0xF);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_ISEL_4, 0xF);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_ISEL_3, 0xF);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_ISEL_2, 0xF);
    xtal_write(XTAL_REG_2_5C, val);

    xtal_read(XTAL_REG_2_5B, &val);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_ISEL_1, 0xF);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_ISEL_0, 0xF);
    xtal_write(XTAL_REG_2_5B, val);

    xtal_read(XTAL_REG_2_77, &val);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_FRAC_6, 0x0);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_FRAC_5, 0x0);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_FRAC_4, 0x0);
    xtal_write(XTAL_REG_2_77, val);

    xtal_read(XTAL_REG_2_76, &val);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_FRAC_3, 0x0);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_FRAC_2, 0x0);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_FRAC_1, 0x0);
    val = SET_BITFIELD(val, REG_CNT_RCOSC_END_FRAC_0, 0x0);
    xtal_write(XTAL_REG_2_76, val);

    xtal_read(XTAL_REG_2_7B, &val);
    val = SET_BITFIELD(val, REG_WAIT_WAKEUP_CAL, 0x8);
    xtal_write(XTAL_REG_2_7B, val);

    xtal_read(XTAL_REG_2_0F, &val);
    val = SET_BITFIELD(val, REG_BT_XTAL_PRECHARGE_VALUE, 0x1);
    xtal_write(XTAL_REG_2_0F, val);

    xtal_read(XTAL_REG_2_56, &val);
    val |= REG_XTAL_FASTUP_RCOSC_CLK_DEBUG_EN;
    xtal_write(XTAL_REG_2_56, val);

    xtal_read(XTAL_REG_2_7A, &val);
    val = SET_BITFIELD(val, REG_RCOSC_DELTA_STEP3, 0x1);
    xtal_write(XTAL_REG_2_7A, val);

    xtal_read(XTAL_REG_2_79, &val);
    val = SET_BITFIELD(val, REG_RCOSC_DELTA_STEP2, 0x1);
    val = SET_BITFIELD(val, REG_RCOSC_DELTA_STEP1, 0x1);
    xtal_write(XTAL_REG_2_79, val);

    xtal_read(XTAL_REG_2_78, &val);
    val = SET_BITFIELD(val, REG_RCOSC_DELTA_STEP0, 0x1);
    xtal_write(XTAL_REG_2_78, val);

    xtal_read(XTAL_REG_2_66, &val);
    val = SET_BITFIELD(val, REG_RCOSC_ADJ_CNT_STEP3, 0x7F);
    xtal_write(XTAL_REG_2_66, val);

    xtal_read(XTAL_REG_2_65, &val);
    val = SET_BITFIELD(val, REG_RCOSC_ADJ_CNT_STEP2, 0xF);
    val = SET_BITFIELD(val, REG_RCOSC_ADJ_CNT_STEP1, 0xF);
    xtal_write(XTAL_REG_2_65, val);

    xtal_read(XTAL_REG_2_64, &val);
    val = SET_BITFIELD(val, REG_RCOSC_ADJ_CNT_STEP0, 0xF);
    xtal_write(XTAL_REG_2_64, val);

    xtal_read(XTAL_REG_2_62, &val);
    val |= REG_RCOSC_ISEL_WAKEUP_SW;
    xtal_write(XTAL_REG_2_62, val);

    xtal_read(XTAL_REG_2_56, &val);
    val |= REG_XTAL_FASTUP_PH_SEL_DISABLE;
    xtal_write(XTAL_REG_2_56, val);

    xtal_read(XTAL_REG_2_53, &val);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_INJ_MOD_SEL, 0x3);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_CHG_CAP, 0x5);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_CHG_DIODE, 0x4);
    xtal_write(XTAL_REG_2_53, val);

    xtal_read(XTAL_REG_2_54, &val);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_CHG_GAIN, 0x66);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_CHG_PASS, 0x8);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_CHG_PULSE, 0x6);
    val |= REG_XTAL_FASTUP_CHG_PERIOD;
    xtal_write(XTAL_REG_2_54, val);

    xtal_read(XTAL_REG_2_55, &val);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_CHG_STOP, 0x2);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_CHG_VREF, 0x1);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_CHG_WAIT, 0x0);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_INJ_SHORT, 0x3);
    val = SET_BITFIELD(val, REG_XTAL_FASTUP_CHG_RINJ, 0x1);
    xtal_write(XTAL_REG_2_55, val);

    xtal_read(XTAL_REG_2_60, &val);
    val |= REG_XTAL_FASTUP_PRECHG_DR | REG_XTAL_FASTUP_PRECHG;
    xtal_write(XTAL_REG_2_60, val);

    xtal_read(XTAL_REG_2_25, &val);
    val |= REG_FASTPD_PROTECT_MODE;
    val = SET_BITFIELD(val, REG_PUOSC_GUD_THRESH, 0xA);
    xtal_write(XTAL_REG_2_25, val);

    xtal_read(XTAL_REG_2_50, &val);
    val |= REG_XTAL_PULLDOWN_EN;
    val = SET_BITFIELD(val, REG_XTAL_PULLDOWN_RSEL, 0x7);
    xtal_write(XTAL_REG_2_50, val);

    xtal_read(XTAL_REG_2_66, &val);
    val |= REG_XTAL_MAIN_CMOM_SHORT_EN;
    xtal_write(XTAL_REG_2_66, val);

    xtal_read(XTAL_REG_2_56, &val);
    val = SET_BITFIELD(val, REG_XTAL_MAIN_CL_SEL, 0x6);
    xtal_write(XTAL_REG_2_56, val);

    hal_sys_timer_delay_us(100);

    xtal_read(XTAL_REG_2_57, &val);
    val = (val & ~REG_ISEL_CAL_2ND_EN) | REG_RCOSC_CAL_CSEL_EN;
    xtal_write(XTAL_REG_2_57, val);

    uint32_t start = hal_sys_timer_get();
    do {
        if (hal_sys_timer_get() - start > MS_TO_TICKS(XTAL_CALIB_TIMEOUT_MS)) {
            ret = 1;
            break;
        }
        xtal_read(XTAL_REG_2_6A, &val);
        val &= (AON_DBG_REG_CSEL_DONE | AON_DBG_REG_ISEL_DONE);
    } while (val == (AON_DBG_REG_CSEL_DONE | AON_DBG_REG_ISEL_DONE)) ;

    return ret;
}
