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
#ifndef __REG_PMU_ITN_BEST1607_H__
#define __REG_PMU_ITN_BEST1607_H__

#ifdef __cplusplus
extern "C" {
#endif

// REG_003
#define BG_CORE_EN_DR                       (1 << 11)
#define BG_CORE_EN_REG                      (1 << 10)
#define REG_RAMP_CLK_TIME_SHIFT             4
#define REG_RAMP_CLK_TIME_MASK              (0xF << REG_RAMP_CLK_TIME_SHIFT)
#define REG_RAMP_CLK_TIME(n)                BITFIELD_VAL(REG_RAMP_CLK_TIME, n)
#define REG_RAMP_FAST_EN                    (1 << 3)
#define REG_RAMP_FAST_EN_DR                 (1 << 2)
#define SLEEP_ALLOW                         (1 << 1)
#define RC_ALLOW                            (1 << 0)

// REG_006
#define VCORE_ON_DELAY_DR                   (1 << 13)
#define RESETN_DIG_DR                       (1 << 12)
#define RESETN_RF_DR                        (1 << 11)
#define RESETN_PSRAM_DR                     (1 << 10)
#define RESETN_USB_DR                       (1 << 9)
#define RESETN_ANA_DR                       (1 << 8)
#define RESETN_RC_DR                        (1 << 7)
#define VCORE_ON_DELAY_REG                  (1 << 6)
#define REG_RESETN_DIG                      (1 << 5)
#define REG_RESETN_RF                       (1 << 4)
#define REG_RESETN_PSRAM                    (1 << 3)
#define REG_RESETN_USB                      (1 << 2)
#define REG_RESETN_ANA                      (1 << 1)
#define REG_RESETN_RC                       (1 << 0)

// REG_008
#define REG_BIAS_RAMP_STEP_SHIFT            12
#define REG_BIAS_RAMP_STEP_MASK             (0x7 << REG_BIAS_RAMP_STEP_SHIFT)
#define REG_BIAS_RAMP_STEP(n)               BITFIELD_VAL(REG_BIAS_RAMP_STEP, n)
#define REG_LDO_BIAS_VBIT_RC_SHIFT          8
#define REG_LDO_BIAS_VBIT_RC_MASK           (0xF << REG_LDO_BIAS_VBIT_RC_SHIFT)
#define REG_LDO_BIAS_VBIT_RC(n)             BITFIELD_VAL(REG_LDO_BIAS_VBIT_RC, n)
#define REG_LDO_BIAS_VBIT_DSLEEP_SHIFT      4
#define REG_LDO_BIAS_VBIT_DSLEEP_MASK       (0xF << REG_LDO_BIAS_VBIT_DSLEEP_SHIFT)
#define REG_LDO_BIAS_VBIT_DSLEEP(n)         BITFIELD_VAL(REG_LDO_BIAS_VBIT_DSLEEP, n)
#define REG_LDO_BIAS_VBIT_NORMAL_SHIFT      0
#define REG_LDO_BIAS_VBIT_NORMAL_MASK       (0xF << REG_LDO_BIAS_VBIT_NORMAL_SHIFT)
#define REG_LDO_BIAS_VBIT_NORMAL(n)         BITFIELD_VAL(REG_LDO_BIAS_VBIT_NORMAL, n)

// REG_009
#define REG_BIAS_RAMP_EN                    (1 << 6)
#define REG_LDO_BIAS_VBIT_LOAD              (1 << 5)
#define REG_LDO_BIAS_RES_SEL_DR             (1 << 4)

// REG_00F
#define REG_RAMP_MODE_SEL                   (1 << 10)
#define REG_2M_RAMP_GATE_MSK_SHIFT          8
#define REG_2M_RAMP_GATE_MSK_MASK           (0x3 << REG_2M_RAMP_GATE_MSK_SHIFT)
#define REG_2M_RAMP_GATE_MSK(n)             BITFIELD_VAL(REG_2M_RAMP_GATE_MSK, n)
#define REG_2M_OPEN_CNT_SHIFT               0
#define REG_2M_OPEN_CNT_MASK                (0xFF << REG_2M_OPEN_CNT_SHIFT)
#define REG_2M_OPEN_CNT(n)                  BITFIELD_VAL(REG_2M_OPEN_CNT, n)

// REG_010
#define REG_LDO_VCORE_L_VBIT_DSLEEP_SHIFT   8
#define REG_LDO_VCORE_L_VBIT_DSLEEP_MASK    (0xFF << REG_LDO_VCORE_L_VBIT_DSLEEP_SHIFT)
#define REG_LDO_VCORE_L_VBIT_DSLEEP(n)      BITFIELD_VAL(REG_LDO_VCORE_L_VBIT_DSLEEP, n)
#define REG_LDO_VCORE_L_VBIT_NORMAL_SHIFT   0
#define REG_LDO_VCORE_L_VBIT_NORMAL_MASK    (0xFF << REG_LDO_VCORE_L_VBIT_NORMAL_SHIFT)
#define REG_LDO_VCORE_L_VBIT_NORMAL(n)      BITFIELD_VAL(REG_LDO_VCORE_L_VBIT_NORMAL, n)

// REG_011
#define REG_LDO_VCORE_L_VBIT_RC_SHIFT       8
#define REG_LDO_VCORE_L_VBIT_RC_MASK        (0xFF << REG_LDO_VCORE_L_VBIT_RC_SHIFT)
#define REG_LDO_VCORE_L_VBIT_RC(n)          BITFIELD_VAL(REG_LDO_VCORE_L_VBIT_RC, n)
#define REG_VCORE_L_RAMP_STEP_SHIFT         4
#define REG_VCORE_L_RAMP_STEP_MASK          (0xF << REG_VCORE_L_RAMP_STEP_SHIFT)
#define REG_VCORE_L_RAMP_STEP(n)            BITFIELD_VAL(REG_VCORE_L_RAMP_STEP, n)
#define REG_VCORE_L_RAMP_EN                 (1 << 3)
#define REG_PU_LDO_VCORE_L_DSLEEP           (1 << 2)
#define REG_PU_LDO_VCORE_L_DR               (1 << 1)
#define REG_PU_LDO_VCORE_L                  (1 << 0)

// REG_012
#define REG_LDO_VCORE_L1_VBIT_LOAD          (1 << 8)
#define REG_LDO_VCORE_L1_RES_SEL_DR         (1 << 7)

// REG_013
#define REG_VCORE_L_OSCP_FUNC_EN            (1 << 14)

// REG_017
#define REG_LDO_VCORE_L_BYPASS_DR           (1 << 9)
#define REG_LDO_VCORE_L_BYPASS              (1 << 8)

#ifdef __cplusplus
}
#endif

#endif

