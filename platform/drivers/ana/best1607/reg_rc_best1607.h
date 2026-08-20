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
#ifndef __REG_RC_BEST1607_H__
#define __REG_RC_BEST1607_H__

#include "plat_types.h"

// REG_02
#define REG_RC_OSC_CLK_AGPIO_TEST_SEL       (1 << 0)
#define REG_RC_OSC_EN_BG_CLKRC              (1 << 1)
#define REG_RC_OSC_EN_CLK_ADC_DIG_1M        (1 << 4)
#define REG_RC_OSC_VCM_SEL                  (1 << 6)
#define REG_CLK_OSC_GATE_EN                 (1 << 10)
#define REG_CLK_RC_1M_GATE_EN               (1 << 11)
#define REG_CLK_RC_192M_GATE_EN             (1 << 12)

// REG_03
#define REG_RC_OSC_BYPASS_COUNTER_1M        (1 << 0)
#define REG_RC_OSC_EN_CLK_BT1607_DIG_1M     (1 << 6)
#define REG_RCOSC48M_LLC_SFT_RSTN           (1 << 7)
#define REG_RCOSC48M_CALIB_EN               (1 << 8)
#define REG_RCOSC48M_POLAR_SEL              (1 << 9)
#define REG_RCOSC48M_GOAL_CNT_MARK_16       (1 << 10)
#define REG_VOICE_PU_LDO_DR                 (1 << 11)
#define REG_VOICE_PU_LDO                    (1 << 12)
#define REG_VOICE_PU_OSC_DR                 (1 << 13)
#define REG_VOICE_PU_OSC                    (1 << 14)
#define REG_CODEC_EN_BIAS_LP_DR             (1 << 15)

// REG_04
#define REG_RC_OSC_BYPASS_COUNTER_192M      (1 << 0)
#define REG_RC_OSC_COUNTER_SEL_192M_SHIFT   1
#define REG_RC_OSC_COUNTER_SEL_192M_MASK    (0x7 << REG_RC_OSC_COUNTER_SEL_192M_SHIFT)
#define REG_RC_OSC_COUNTER_SEL_192M(n)      BITFIELD_VAL(REG_RC_OSC_COUNTER_SEL_192M, n)
#define REG_RC_OSC_EN_AGPIO_TEST_192M       (1 << 4)
#define REG_RC_OSC_EN_BG_CLKRC192M          (1 << 5)
#define REG_RC_OSC_EN_CLK_BT1607_DIG_192M   (1 << 6)
#define REG_RC_OSC_EN_DLATCH_192M           (1 << 7)
#define REG_RC_OSC_PWR_BIT_192M_SHIFT       11
#define REG_RC_OSC_PWR_BIT_192M_MASK        (0x3 << REG_RC_OSC_PWR_BIT_192M_SHIFT)
#define REG_RC_OSC_PWR_BIT_192M(n)          BITFIELD_VAL(REG_RC_OSC_PWR_BIT_192M, n)

// REG_06
#define RESERVED_RC_SHIFT                   0
#define RESERVED_RC_MASK                    (0xFFFF << RESERVED_RC_SHIFT)
#define RESERVED_RC(n)                      BITFIELD_VAL(RESERVED_RC, n)

#define REG_RCOSC48M_ITF_CLK_EN             (1 << 0)

// REG_07

#define REG_ANA_VOICE_PU_LDO_1M             (1 << 0)
#define REG_ANA_VOICE_PU_LDO_1M_DR          (1 << 1)
#define REG_ANA_VOICE_PU_OSC_1M             (1 << 2)
#define REG_ANA_VOICE_PU_OSC_1M_DR          (1 << 3)
#define REG_ANA_VOICE_PU_1M_EN              (1 << 4)
#define REG_ANA_VOICE_PU_LDO_192M           (1 << 5)
#define REG_ANA_VOICE_PU_LDO_192M_DR        (1 << 6)
#define REG_ANA_VOICE_PU_OSC_192M           (1 << 7)
#define REG_ANA_VOICE_PU_OSC_192M_DR        (1 << 8)

// REG_08
#define REG_RC_OSC_BG_R0SEL_SHIFT           0
#define REG_RC_OSC_BG_R0SEL_MASK            (0x3F << REG_RC_OSC_BG_R0SEL_SHIFT)
#define REG_RC_OSC_BG_R0SEL(n)              BITFIELD_VAL(REG_RC_OSC_BG_R0SEL, n)

// REG_09
#define REG_RC_OSC_BG_R1SEL_BASE_SHIFT      0
#define REG_RC_OSC_BG_R1SEL_BASE_MASK       (0x3F << REG_RC_OSC_BG_R1SEL_BASE_SHIFT)
#define REG_RC_OSC_BG_R1SEL_BASE(n)         BITFIELD_VAL(REG_RC_OSC_BG_R1SEL_BASE, n)
#define REG_RC_OSC_BG_R1SEL_SHIFT           6
#define REG_RC_OSC_BG_R1SEL_MASK            (0x3F << REG_RC_OSC_BG_R1SEL_SHIFT)
#define REG_RC_OSC_BG_R1SEL(n)              BITFIELD_VAL(REG_RC_OSC_BG_R1SEL, n)

// REG_0A
#define REG_RC_OSC_BG_R2SEL_BASE_SHIFT      0
#define REG_RC_OSC_BG_R2SEL_BASE_MASK       (0x3F << REG_RC_OSC_BG_R2SEL_BASE_SHIFT)
#define REG_RC_OSC_BG_R2SEL_BASE(n)         BITFIELD_VAL(REG_RC_OSC_BG_R2SEL_BASE, n)
#define REG_RC_OSC_BG_R2SEL_SHIFT           6
#define REG_RC_OSC_BG_R2SEL_MASK            (0x3F << REG_RC_OSC_BG_R2SEL_SHIFT)
#define REG_RC_OSC_BG_R2SEL(n)              BITFIELD_VAL(REG_RC_OSC_BG_R2SEL, n)

// REG_10
#define REG_RC_1M_CALIB_EN                  (1 << 0)
#define REG_RC_1M_CALIB_MODE_SHIFT          2
#define REG_RC_1M_CALIB_MODE_MASK           (0x3 << REG_RC_1M_CALIB_MODE_SHIFT)
#define REG_RC_1M_CALIB_MODE(n)             BITFIELD_VAL(REG_RC_1M_CALIB_MODE, n)

// REG_13
#define REG_RC_1M_CALIB_DONE_INTR_EN        (1 << 13)
#define REG_RC_1M_CALIB_DONE_INTR_CLR       (1 << 15)

// REG_15
#define RC_1M_CALIB_DONE_RAW_INTR           (1 << 13)

// REG_20
#define REG_RC_192M_CALIB_EN                (1 << 0)
#define REG_RC_192M_CALIB_MODE_SHIFT        2
#define REG_RC_192M_CALIB_MODE_MASK         (0x3 << REG_RC_192M_CALIB_MODE_SHIFT)
#define REG_RC_192M_CALIB_MODE(n)           BITFIELD_VAL(REG_RC_192M_CALIB_MODE, n)

// REG_23
#define REG_RC_192M_CALIB_DONE_INTR_EN      (1 << 13)
#define REG_RC_192M_CALIB_DONE_INTR_CLR     (1 << 15)

// REG_25
#define REG_RC_192M_CALIB_DONE_RAW_INTR     (1 << 13)

// REG_27
#define REG_RC_OSC_EN_CLK_PMU_DIG_1M        (1 << 0)
#define REG_RC_OSC_IBIT_LDO_192M_SHIFT      1
#define REG_RC_OSC_IBIT_LDO_192M_MASK       (0x7 << REG_RC_OSC_IBIT_LDO_192M_SHIFT)
#define REG_RC_OSC_IBIT_LDO_192M(n)         BITFIELD_VAL(REG_RC_OSC_IBIT_LDO_192M, n)
#define REG_RC_OSC_VCM_SEL_LDO_192M         (1 << 9)

enum RC_REG_T {
    RC_REG_00       = 0x00,
    RC_REG_01,
    RC_REG_02,
    RC_REG_03,
    RC_REG_04,
    RC_REG_05,
    RC_REG_06,
    RC_REG_07,
    RC_REG_08,
    RC_REG_09,
    RC_REG_0A,
    RC_REG_0B,
    RC_REG_0C,
    RC_REG_10       = 0x10,
    RC_REG_13       = 0x13,
    RC_REG_15       = 0x15,
    RC_REG_20       = 0x20,
    RC_REG_23       = 0x23,
    RC_REG_25       = 0x25,
    RC_REG_27       = 0x27,
};

#endif
