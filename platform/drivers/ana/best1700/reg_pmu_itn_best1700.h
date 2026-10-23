/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __REG_PMU_ITN_BEST1700_H__
#define __REG_PMU_ITN_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

// REG_000
#define REVID_SHIFT                         0
#define REVID_MASK                          (0xF << REVID_SHIFT)
#define REVID(n)                            BITFIELD_VAL(REVID, n)
#define CHIPID_SHIFT                        4
#define CHIPID_MASK                         (0xFFF << CHIPID_SHIFT)
#define CHIPID(n)                           BITFIELD_VAL(CHIPID, n)


// REG_001
#define REG_BYPASS_DIV_CLK_RAMP             (1 << 14)
#define REG_BYPASS_DIV_CLK_RAMP_BIAS        (1 << 13)
#define REG_CLK_LPO_GATE_EN                 (1 << 12)
#define REG_CLK_RAMP_BIAS_DIV_SHIFT         7
#define REG_CLK_RAMP_BIAS_DIV_MASK          (0x1F << REG_CLK_RAMP_BIAS_DIV_SHIFT)
#define REG_CLK_RAMP_BIAS_DIV(n)            BITFIELD_VAL(REG_CLK_RAMP_BIAS_DIV, n)
#define REG_CLK_RAMP_DIV_SHIFT              2
#define REG_CLK_RAMP_DIV_MASK               (0x1F << REG_CLK_RAMP_DIV_SHIFT)
#define REG_CLK_RAMP_DIV(n)                 BITFIELD_VAL(REG_CLK_RAMP_DIV, n)
#define REG_CLK_VRAMP_GATE_EN               (1 << 1)
#define REG_RAMP_BIAS_FAST_MSK              (1 << 0)

// REG_002
#define ABORT_INTR_MSK                      (1 << 15)
#define CHIP_ADDR_I2C_SHIFT                 8
#define CHIP_ADDR_I2C_MASK                  (0x7F << CHIP_ADDR_I2C_SHIFT)
#define CHIP_ADDR_I2C(n)                    BITFIELD_VAL(CHIP_ADDR_I2C, n)
#define DFT_MODE_CORE                       (1 << 4)
#define DFT_MODE_RF                         (1 << 3)
#define DFT_MODE_PSRAM                      (1 << 2)
#define DFT_MODE_USBPHY                     (1 << 1)
#define DFT_MODE_ANA                        (1 << 0)

// REG_003
#define BG_CORE_EN_DR                       (1 << 11)
#define BG_CORE_EN_REG                      (1 << 10)
#define BG_BIAS_EN_DR                       (1 << 9)
#define BG_BIAS_EN_REG                      (1 << 8)
#define REG_RAMP_CLK_TIME_SHIFT             4
#define REG_RAMP_CLK_TIME_MASK              (0xF << REG_RAMP_CLK_TIME_SHIFT)
#define REG_RAMP_CLK_TIME(n)                BITFIELD_VAL(REG_RAMP_CLK_TIME, n)
#define REG_RAMP_FAST_EN                    (1 << 3)
#define REG_RAMP_FAST_EN_DR                 (1 << 2)
#define SLEEP_ALLOW                         (1 << 1)
#define RC_ALLOW                            (1 << 0)

// REG_004
#define REG_LDO_VCORE_L_VBIT_DSLEEP_SHIFT   8
#define REG_LDO_VCORE_L_VBIT_DSLEEP_MASK    (0xFF << REG_LDO_VCORE_L_VBIT_DSLEEP_SHIFT)
#define REG_LDO_VCORE_L_VBIT_DSLEEP(n)      BITFIELD_VAL(REG_LDO_VCORE_L_VBIT_DSLEEP, n)
#define REG_LDO_VCORE_L_VBIT_NORMAL_SHIFT   0
#define REG_LDO_VCORE_L_VBIT_NORMAL_MASK    (0xFF << REG_LDO_VCORE_L_VBIT_NORMAL_SHIFT)
#define REG_LDO_VCORE_L_VBIT_NORMAL(n)      BITFIELD_VAL(REG_LDO_VCORE_L_VBIT_NORMAL, n)

// REG_005
#define REG_LDO_VCORE_L_VBIT_RC_SHIFT       0
#define REG_LDO_VCORE_L_VBIT_RC_MASK        (0xFF << REG_LDO_VCORE_L_VBIT_RC_SHIFT)
#define REG_LDO_VCORE_L_VBIT_RC(n)          BITFIELD_VAL(REG_LDO_VCORE_L_VBIT_RC, n)

// REG_006
#define REG_VCORE_L_RAMP_STEP_SHIFT         4
#define REG_VCORE_L_RAMP_STEP_MASK          (0xF << REG_VCORE_L_RAMP_STEP_SHIFT)
#define REG_VCORE_L_RAMP_STEP(n)            BITFIELD_VAL(REG_VCORE_L_RAMP_STEP, n)
#define REG_VCORE_L_RAMP_EN                 (1 << 3)
#define REG_PU_LDO_VCORE_L_DSLEEP           (1 << 2)
#define REG_PU_LDO_VCORE_L_DR               (1 << 1)
#define REG_PU_LDO_VCORE_L                  (1 << 0)

#define REG_PU_LDO_VCORE_L_REG              REG_PU_LDO_VCORE_L

// REG_008
#define REG_VCORE_L_INTR_MSK                (1 << 15)
#define REG_VCORE_L_OSCP_FUNC_EN            (1 << 14)
#define REG_VCORE_L_OCP_EN_DR               (1 << 13)
#define REG_VCORE_L_OCP_EN_REG              (1 << 12)
#define REG_VCORE_L_LDO_OFF_DR              (1 << 11)
#define REG_VCORE_L_LDO_OFF_REG             (1 << 10)
#define REG_VCORE_L_PMU_OFF_DR              (1 << 9)
#define REG_VCORE_L_PMU_OFF_REG             (1 << 8)
#define REG_VCORE_L_PROTEC_CYCLE_SHIFT      6
#define REG_VCORE_L_PROTEC_CYCLE_MASK       (0x3 << REG_VCORE_L_PROTEC_CYCLE_SHIFT)
#define REG_VCORE_L_PROTEC_CYCLE(n)         BITFIELD_VAL(REG_VCORE_L_PROTEC_CYCLE, n)
#define REG_VCORE_L_REBOOT_CYCLE_SHIFT      2
#define REG_VCORE_L_REBOOT_CYCLE_MASK       (0xF << REG_VCORE_L_REBOOT_CYCLE_SHIFT)
#define REG_VCORE_L_REBOOT_CYCLE(n)         BITFIELD_VAL(REG_VCORE_L_REBOOT_CYCLE, n)
#define REG_VCORE_L_REBOOT_TRIGGER          (1 << 1)
#define REG_VCORE_L_REBOOT_TRIGGER_DR       (1 << 0)

// REG_00D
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

// REG_010
#define REG_LDO_VCORE_L_BYPASS_DR           (1 << 9)
#define REG_LDO_VCORE_L_BYPASS              (1 << 8)
#define REG_LDO_VCORE_L_PULL_DOWN           (1 << 6)
#define REG_LDO_VCORE_L_CAP_BIT1_SHIFT      4
#define REG_LDO_VCORE_L_CAP_BIT1_MASK       (0x3 << REG_LDO_VCORE_L_CAP_BIT1_SHIFT)
#define REG_LDO_VCORE_L_CAP_BIT1(n)         BITFIELD_VAL(REG_LDO_VCORE_L_CAP_BIT1, n)
#define REG_LDO_VCORE_L_CAP_BIT2_SHIFT      1
#define REG_LDO_VCORE_L_CAP_BIT2_MASK       (0x7 << REG_LDO_VCORE_L_CAP_BIT2_SHIFT)
#define REG_LDO_VCORE_L_CAP_BIT2(n)         BITFIELD_VAL(REG_LDO_VCORE_L_CAP_BIT2, n)
#define REG_LDO_VCORE_L_GM_CC_SEL           (1 << 0)

// REG_012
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

// REG_014
#define REG_REFRESH_ON_DLY_CNT_SHIFT        11
#define REG_REFRESH_ON_DLY_CNT_MASK         (0x7 << REG_REFRESH_ON_DLY_CNT_SHIFT)
#define REG_REFRESH_ON_DLY_CNT(n)           BITFIELD_VAL(REG_REFRESH_ON_DLY_CNT, n)
#define SLEEP_AUTO_REFRESH_MSK              (1 << 10)
#define BG_REFRESH_PULSE_DR                 (1 << 9)
#define BG_REFRESH_PULSE_REG                (1 << 8)
#define BG_REFRESH_EN_DR                    (1 << 7)
#define BG_REFRESH_EN_REG                   (1 << 6)
#define REG_REFRESH_ON_CNT_SHIFT            0
#define REG_REFRESH_ON_CNT_MASK             (0x3F << REG_REFRESH_ON_CNT_SHIFT)
#define REG_REFRESH_ON_CNT(n)               BITFIELD_VAL(REG_REFRESH_ON_CNT, n)

#ifdef __cplusplus
}
#endif

#endif

