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
#ifndef __REG_ANALOG_BEST1810P_H__
#define __REG_ANALOG_BEST1810P_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

enum ANA_REG_T {
    ANA_REG_005     = 0x5,
    ANA_REG_008     = 0x8,
    ANA_REG_009     = 0x9,
    ANA_REG_00B     = 0xB,
    ANA_REG_012     = 0x12,
    ANA_REG_01B     = 0x1B,
    ANA_REG_121     = 0x121,
    ANA_REG_122     = 0x122,
    ANA_REG_123     = 0x123,
    ANA_REG_124     = 0x124,
    ANA_REG_127     = 0x127,
    ANA_REG_277     = 0x277,
};

// REG_05
#define REG_CODEC_EN_BIAS                   (1 << 13)
#define REG_CODEC_EN_BIAS_LP                (1 << 14)

// REG_08
#define REG_RCOSC_48M_EN_CLK_PMU_DIG        (1 << 13)
#define REG_RCOSC_48M_EN_DLATCH             (1 << 15)

// REG_09
#define REG_PU_RC                           (1 << 3)
#define REG_PU_RC_DR                        (1 << 4)
#define REG_CODEC_RC_OSC_PU_LDO             (1 << 5)
#define REG_CODEC_RC_OSC_PU_OSC             (1 << 6)
#define REG_RCOSC_BYPASS_COUNTER            (1 << 7)
#define REG_RCOSC_COUNTER_SEL_SHIFT         8
#define REG_RCOSC_COUNTER_SEL_MASK          (0x7 << REG_RCOSC_COUNTER_SEL_SHIFT)
#define REG_RCOSC_COUNTER_SEL(n)            BITFIELD_VAL(REG_RCOSC_COUNTER_SEL, n)
#define REG_RCOSC_EN_COUNTER_DLATCH         (1 << 11)

// REG_12
#define REG_SEL_CAPSENOR_OSC                (1 << 0)
#define REG_CFG_CAPSENSOR_DIV_SHIFT         1
#define REG_CFG_CAPSENSOR_DIV_MASK          (0x7FF << REG_CFG_CAPSENSOR_DIV_SHIFT)
#define REG_CFG_CAPSENSOR_DIV(n)            BITFIELD_VAL(REG_CFG_CAPSENSOR_DIV, n)
#define REG_CLK_CAPSENSOR_GATE_EN           (1 << 12)
#define REG_CLK_32K_CAPSENSOR_GATE_EN       (1 << 13)
#define SOFT_RESETN_CAPSENSOR               (1 << 14)
#define SOFT_RESETN_CAPSENSOR_REG           (1 << 15)

// REG_1B
#define POWER_STATE_SHIFT                   0
#define POWER_STATE_MASK                    (0x7 << POWER_STATE_SHIFT)
#define POWER_STATE(n)                      BITFIELD_VAL(POWER_STATE, n)
#define REG_RCOSC_EN_CLK_INF_DIG            (1 << 3)
#define EN_CLK_OSC                          (1 << 4)
#define EN_RC_OSC_CLK_ADC_DIG               (1 << 5)
#define REG_PU_OSC                          (1 << 6)
#define REG_CRYSTAL_SEL                     (1 << 7)

// REG_121
#define REG_RC_CALIB_EN                     (1 << 0)
#define REG_RC_CALIB_MODE_SHIFT             2
#define REG_RC_CALIB_MODE_MASK              (0x3 << REG_RC_CALIB_MODE_SHIFT)
#define REG_RC_CALIB_MODE(n)                BITFIELD_VAL(REG_RC_CALIB_MODE, n)
#define REG_RC_CALIB_CLK_REF_DIV_SHIFT      4
#define REG_RC_CALIB_CLK_REF_DIV_MASK       (0x3F << REG_RC_CALIB_CLK_REF_DIV_SHIFT)
#define REG_RC_CALIB_CLK_REF_DIV(n)         BITFIELD_VAL(REG_RC_CALIB_CLK_REF_DIV, n)

// REG_122
#define REG_RC_CALIB_GOAL_CNT_SHIFT         0
#define REG_RC_CALIB_GOAL_CNT_MASK          (0xFFFF << REG_RC_CALIB_GOAL_CNT_SHIFT)
#define REG_RC_CALIB_GOAL_CNT(n)            BITFIELD_VAL(REG_RC_CALIB_GOAL_CNT, n)

// REG_123
#define REG_RC_CALIB_GOAL_CNT16(n)          (1 << 0)
#define REG_RC_CALIB_REF_CNT_SHIFT          1
#define REG_RC_CALIB_REF_CNT_MASK           (0x3FF << REG_RC_CALIB_REF_CNT_SHIFT)
#define REG_RC_CALIB_REF_CNT(n)             BITFIELD_VAL(REG_RC_CALIB_REF_CNT, n)

// REG_124
#define REG_RC_CALIB_DONE_INTR_EN           (1 << 13)
#define REG_RC_CALIB_DONE_INTR_CLR          (1 << 15)

// REG_127
#define REG_RC_CALIB_DONE_RAW_INTR          (1 << 13)

// REG_277
#define REG_EN_CLK_PMU_DIG                  (1 << 8)

#ifdef __cplusplus
}
#endif

#endif
