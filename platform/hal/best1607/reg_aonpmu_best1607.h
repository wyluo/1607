/***************************************************************************
 *
 * Copyright 2022-2025 BES.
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
#ifndef __REG_AONPMU_BEST1607_H__
#define __REG_AONPMU_BEST1607_H__

#include "plat_types.h"

struct AONPMU_T {
    __I  uint32_t EFUSE_DATA;           // 0x000
    __IO uint32_t EFUSE_CTRL;           // 0x004
    __IO uint32_t EFUSE_CFG0;           // 0x008
    __IO uint32_t EFUSE_CFG1;           // 0x00C
    __IO uint32_t EFUSE_CFG2;           // 0x010
    __IO uint32_t EFUSE_DATA_OUT;       // 0x014
    __IO uint32_t EFUSE_CFG3;           // 0x018
    __IO uint32_t EFUSE_REDUN_DATA;     // 0x01C
    __IO uint32_t RESET_CFG;            // 0x020
    __IO uint32_t SLEEP_CFG;            // 0x024
    __IO uint32_t RESERVED_028;         // 0x028
    __IO uint32_t EFUSE_AUTO_READ;      // 0x02C
    __IO uint32_t MODEL_ID;             // 0x030
    __IO uint32_t MODEL_KEY[4];         // 0x034
    __IO uint32_t DEVICE_ID;            // 0x044
    __IO uint32_t DEVICE_ROOT_KEY[4];   // 0x048
    __IO uint32_t BOOT_PK_HASH[8];      // 0x058
    __IO uint32_t DEBUG_PK_HASH[8];     // 0x078
    __IO uint32_t LCS;                  // 0x098
    __IO uint32_t RESERVED_09C;         // 0x09C
    __IO uint32_t LOCK_CTRL;            // 0x0A0
    __IO uint32_t RESERVED_0A4[3];      // 0x0A4
    __IO uint32_t AUTO_ADDR_DATA[8];    // 0x0B0
    __IO uint32_t EFUSE_FSM;            // 0x0D0
    __IO uint32_t ROOT_KEY_MODE;        // 0x0D4
    __IO uint32_t VOTE_FSM;             // 0x0D8
    __IO uint32_t SYS_VOTE[4];          // 0x0DC
    __IO uint32_t VOTE_LOAD;            // 0x0EC
    __IO uint32_t REG_WAKE;             // 0x0F0
    __IO uint32_t SYS_VOTE_PMIC[4];     // 0x0F4
    __IO uint32_t VOTE_LOAD_PMIC;       // 0x104
    __IO uint32_t REG_WAKE_PMIC;        // 0x108
};

// reg_000
#define AON_PMU_EFUSE_DATA_OUT(n)                           (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_EFUSE_DATA_OUT_MASK                         (0xFFFFFFFF << 0)
#define AON_PMU_EFUSE_DATA_OUT_SHIFT                        (0)

// reg_004
#define AON_PMU_REG_EFUSE_ADDRESS(n)                        (((n) & 0xFFFF) << 0)
#define AON_PMU_REG_EFUSE_ADDRESS_MASK                      (0xFFFF << 0)
#define AON_PMU_REG_EFUSE_ADDRESS_SHIFT                     (0)
#define AON_PMU_REG_EFUSE_STROBE_TRIGGER                    (1 << 16)
#define AON_PMU_REG_EFUSE_TURN_ON                           (1 << 17)
#define AON_PMU_REG_EFUSE_CLK_EN                            (1 << 18)
#define AON_PMU_REG_EFUSE_READ_MODE                         (1 << 19)
#define AON_PMU_REG_EFUSE_PGM_READ_SEL                      (1 << 20)

// reg_008
#define AON_PMU_REG_EFUSE_TIME_CSB_ADDR_VALUE(n)            (((n) & 0xF) << 0)
#define AON_PMU_REG_EFUSE_TIME_CSB_ADDR_VALUE_MASK          (0xF << 0)
#define AON_PMU_REG_EFUSE_TIME_CSB_ADDR_VALUE_SHIFT         (0)
#define AON_PMU_REG_EFUSE_TIME_PS_CSB_VALUE(n)              (((n) & 0xF) << 4)
#define AON_PMU_REG_EFUSE_TIME_PS_CSB_VALUE_MASK            (0xF << 4)
#define AON_PMU_REG_EFUSE_TIME_PS_CSB_VALUE_SHIFT           (4)
#define AON_PMU_REG_EFUSE_TIME_PGM_STROBING_VALUE(n)        (((n) & 0x1FF) << 8)
#define AON_PMU_REG_EFUSE_TIME_PGM_STROBING_VALUE_MASK      (0x1FF << 8)
#define AON_PMU_REG_EFUSE_TIME_PGM_STROBING_VALUE_SHIFT     (8)
#define AON_PMU_REG_EFUSE_TIME_ADDR_STROBE_VALUE(n)         (((n) & 0xF) << 17)
#define AON_PMU_REG_EFUSE_TIME_ADDR_STROBE_VALUE_MASK       (0xF << 17)
#define AON_PMU_REG_EFUSE_TIME_ADDR_STROBE_VALUE_SHIFT      (17)

// reg_00c
#define AON_PMU_REG_EFUSE_TIME_READ_STROBING_VALUE(n)       (((n) & 0x1FF) << 0)
#define AON_PMU_REG_EFUSE_TIME_READ_STROBING_VALUE_MASK     (0x1FF << 0)
#define AON_PMU_REG_EFUSE_TIME_READ_STROBING_VALUE_SHIFT    (0)
#define AON_PMU_REG_EFUSE_TIME_CSB_PS_VALUE(n)              (((n) & 0xF) << 9)
#define AON_PMU_REG_EFUSE_TIME_CSB_PS_VALUE_MASK            (0xF << 9)
#define AON_PMU_REG_EFUSE_TIME_CSB_PS_VALUE_SHIFT           (9)
#define AON_PMU_REG_EFUSE_TIME_STROBE_CSB_VALUE(n)          (((n) & 0x3F) << 13)
#define AON_PMU_REG_EFUSE_TIME_STROBE_CSB_VALUE_MASK        (0x3F << 13)
#define AON_PMU_REG_EFUSE_TIME_STROBE_CSB_VALUE_SHIFT       (13)
#define AON_PMU_REG_EFUSE_TIME_PS_OFF_VALUE(n)              (((n) & 0x3F) << 19)
#define AON_PMU_REG_EFUSE_TIME_PS_OFF_VALUE_MASK            (0x3F << 19)
#define AON_PMU_REG_EFUSE_TIME_PS_OFF_VALUE_SHIFT           (19)

// reg_010
#define AON_PMU_REG_EFUSE_TEST_MODE                         (1 << 0)
#define AON_PMU_REG_EFUSE_TEST_DATA_OUT(n)                  (((n) & 0x3) << 1)
#define AON_PMU_REG_EFUSE_TEST_DATA_OUT_MASK                (0x3 << 1)
#define AON_PMU_REG_EFUSE_TEST_DATA_OUT_SHIFT               (1)
#define AON_PMU_REG_EFUSE_TEST_DATA_OUT_DR                  (1 << 3)
#define AON_PMU_REG_EFUSE_DATA_OUT_DR                       (1 << 4)

// reg_014
#define AON_PMU_REG_EFUSE_DATA_OUT_LO(n)                    (((n) & 0xFFFF) << 0)
#define AON_PMU_REG_EFUSE_DATA_OUT_LO_MASK                  (0xFFFF << 0)
#define AON_PMU_REG_EFUSE_DATA_OUT_LO_SHIFT                 (0)
#define AON_PMU_REG_EFUSE_DATA_OUT_HI(n)                    (((n) & 0xFFFF) << 16)
#define AON_PMU_REG_EFUSE_DATA_OUT_HI_MASK                  (0xFFFF << 16)
#define AON_PMU_REG_EFUSE_DATA_OUT_HI_SHIFT                 (16)

// reg_018
#define AON_PMU_EFUSE_CHIP_SEL_ENB_DR                       (1 << 0)
#define AON_PMU_EFUSE_CHIP_SEL_ENB_REG                      (1 << 1)
#define AON_PMU_EFUSE_STROBE_DR                             (1 << 2)
#define AON_PMU_EFUSE_STROBE_REG                            (1 << 3)
#define AON_PMU_EFUSE_LOAD_DR                               (1 << 4)
#define AON_PMU_EFUSE_LOAD_REG                              (1 << 5)
#define AON_PMU_EFUSE_PGM_ENB_DR                            (1 << 6)
#define AON_PMU_EFUSE_PGM_ENB_REG                           (1 << 7)
#define AON_PMU_EFUSE_PGM_SEL_DR                            (1 << 8)
#define AON_PMU_EFUSE_PGM_SEL_REG                           (1 << 9)
#define AON_PMU_EFUSE_PMR_DR                                (1 << 10)
#define AON_PMU_EFUSE_PMR_REG(n)                            (((n) & 0x3) << 11)
#define AON_PMU_EFUSE_PMR_REG_MASK                          (0x3 << 11)
#define AON_PMU_EFUSE_PMR_REG_SHIFT                         (11)
#define AON_PMU_EFUSE_VDDRDY_DR                             (1 << 13)
#define AON_PMU_EFUSE_VDDRDY_REG                            (1 << 14)
#define AON_PMU_EFUSE_TRCS_DR                               (1 << 15)
#define AON_PMU_EFUSE_TRCS_REG(n)                           (((n) & 0x7) << 16)
#define AON_PMU_EFUSE_TRCS_REG_MASK                         (0x7 << 16)
#define AON_PMU_EFUSE_TRCS_REG_SHIFT                        (16)
#define AON_PMU_EFUSE_TEST_MODE_DR                          (1 << 19)
#define AON_PMU_EFUSE_TEST_MODE_REG                         (1 << 20)

// reg_01c
#define AON_PMU_EFUSE_TEST_DATA_OUT(n)                      (((n) & 0x3) << 0)
#define AON_PMU_EFUSE_TEST_DATA_OUT_MASK                    (0x3 << 0)
#define AON_PMU_EFUSE_TEST_DATA_OUT_SHIFT                   (0)
#define AON_PMU_EFUSE_IOMUX_DIS_BIT                         (1 << 2)
#define AON_PMU_CPU_ACCESS_CRYPTO_DIS                       (1 << 3)

// reg_020
#define AON_PMU_PWR_ON_D1_REG(n)                            (((n) & 0xFF) << 0)
#define AON_PMU_PWR_ON_D1_REG_MASK                          (0xFF << 0)
#define AON_PMU_PWR_ON_D1_REG_SHIFT                         (0)
#define AON_PMU_PWR_ON_D2_REG(n)                            (((n) & 0xFF) << 8)
#define AON_PMU_PWR_ON_D2_REG_MASK                          (0xFF << 8)
#define AON_PMU_PWR_ON_D2_REG_SHIFT                         (8)
#define AON_PMU_PWR_ON_D3_REG(n)                            (((n) & 0xFF) << 16)
#define AON_PMU_PWR_ON_D3_REG_MASK                          (0xFF << 16)
#define AON_PMU_PWR_ON_D3_REG_SHIFT                         (16)
#define AON_PMU_RESETN_ANA_DR                               (1 << 24)
#define AON_PMU_RESETN_ANA_REG                              (1 << 25)
#define AON_PMU_RESETN_DIG_DR                               (1 << 26)
#define AON_PMU_RESETN_DIG_REG                              (1 << 27)
#define AON_PMU_RESETN_RC_DR                                (1 << 28)
#define AON_PMU_RESETN_RC_REG                               (1 << 29)
#define AON_PMU_RESETN_RF_DR                                (1 << 30)
#define AON_PMU_RESETN_RF_REG                               (1 << 31)

// reg_024
#define AON_PMU_SEL_RESETN_D2                               (1 << 0)
#define AON_PMU_SLEEP_ALLOW                                 (1 << 1)

// reg_02c
#define AON_PMU_REG_EFUSE_AUTO_READ                         (1 << 0)
#define AON_PMU_REG_BASE_ADDR(n)                            (((n) & 0x7F) << 1)
#define AON_PMU_REG_BASE_ADDR_MASK                          (0x7F << 1)
#define AON_PMU_REG_BASE_ADDR_SHIFT                         (1)
#define AON_PMU_REG_ADDR_INC(n)                             (((n) & 0xF) << 8)
#define AON_PMU_REG_ADDR_INC_MASK                           (0xF << 8)
#define AON_PMU_REG_ADDR_INC_SHIFT                          (8)
#define AON_PMU_REG_SQ_TIME(n)                              (((n) & 0xF) << 12)
#define AON_PMU_REG_SQ_TIME_MASK                            (0xF << 12)
#define AON_PMU_REG_SQ_TIME_SHIFT                           (12)
#define AON_PMU_CRYPTO_EFUSE_CACHE_EN                       (1 << 16)

// reg_030
#define AON_PMU_MODEL_ID(n)                                 (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_MODEL_ID_MASK                               (0xFFFFFFFF << 0)
#define AON_PMU_MODEL_ID_SHIFT                              (0)

// reg_034
#define AON_PMU_MODEL_KEY_BYTE0(n)                          (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_MODEL_KEY_BYTE0_MASK                        (0xFFFFFFFF << 0)
#define AON_PMU_MODEL_KEY_BYTE0_SHIFT                       (0)

// reg_038
#define AON_PMU_MODEL_KEY_BYTE1(n)                          (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_MODEL_KEY_BYTE1_MASK                        (0xFFFFFFFF << 0)
#define AON_PMU_MODEL_KEY_BYTE1_SHIFT                       (0)

// reg_03c
#define AON_PMU_MODEL_KEY_BYTE2(n)                          (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_MODEL_KEY_BYTE2_MASK                        (0xFFFFFFFF << 0)
#define AON_PMU_MODEL_KEY_BYTE2_SHIFT                       (0)

// reg_040
#define AON_PMU_MODEL_KEY_BYTE3(n)                          (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_MODEL_KEY_BYTE3_MASK                        (0xFFFFFFFF << 0)
#define AON_PMU_MODEL_KEY_BYTE3_SHIFT                       (0)

// reg_044
#define AON_PMU_DEVICE_ID(n)                                (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_DEVICE_ID_MASK                              (0xFFFFFFFF << 0)
#define AON_PMU_DEVICE_ID_SHIFT                             (0)

// reg_048
#define AON_PMU_DEVICE_ROOT_KEY_BYTE0(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_DEVICE_ROOT_KEY_BYTE0_MASK                  (0xFFFFFFFF << 0)
#define AON_PMU_DEVICE_ROOT_KEY_BYTE0_SHIFT                 (0)

// reg_04c
#define AON_PMU_DEVICE_ROOT_KEY_BYTE1(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_DEVICE_ROOT_KEY_BYTE1_MASK                  (0xFFFFFFFF << 0)
#define AON_PMU_DEVICE_ROOT_KEY_BYTE1_SHIFT                 (0)

// reg_050
#define AON_PMU_DEVICE_ROOT_KEY_BYTE2(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_DEVICE_ROOT_KEY_BYTE2_MASK                  (0xFFFFFFFF << 0)
#define AON_PMU_DEVICE_ROOT_KEY_BYTE2_SHIFT                 (0)

// reg_054
#define AON_PMU_DEVICE_ROOT_KEY_BYTE3(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_DEVICE_ROOT_KEY_BYTE3_MASK                  (0xFFFFFFFF << 0)
#define AON_PMU_DEVICE_ROOT_KEY_BYTE3_SHIFT                 (0)

// reg_058
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE0(n)                (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE0_MASK              (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE0_SHIFT             (0)

// reg_05c
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE1(n)                (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE1_MASK              (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE1_SHIFT             (0)

// reg_060
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE2(n)                (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE2_MASK              (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE2_SHIFT             (0)

// reg_064
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE3(n)                (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE3_MASK              (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE3_SHIFT             (0)

// reg_068
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE4(n)                (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE4_MASK              (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE4_SHIFT             (0)

// reg_06c
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE5(n)                (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE5_MASK              (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE5_SHIFT             (0)

// reg_070
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE6(n)                (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE6_MASK              (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE6_SHIFT             (0)

// reg_074
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE7(n)                (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE7_MASK              (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_BOOT_PK_HASH_BYTE7_SHIFT             (0)

// reg_078
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE0(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE0_MASK             (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE0_SHIFT            (0)

// reg_07c
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE1(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE1_MASK             (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE1_SHIFT            (0)

// reg_080
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE2(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE2_MASK             (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE2_SHIFT            (0)

// reg_084
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE3(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE3_MASK             (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE3_SHIFT            (0)

// reg_088
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE4(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE4_MASK             (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE4_SHIFT            (0)

// reg_08c
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE5(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE5_MASK             (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE5_SHIFT            (0)

// reg_090
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE6(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE6_MASK             (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE6_SHIFT            (0)

// reg_094
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE7(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE7_MASK             (0xFFFFFFFF << 0)
#define AON_PMU_SECURE_DEBUG_PK_HASH_BYTE7_SHIFT            (0)

// reg_098
#define AON_PMU_LCS(n)                                      (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_LCS_MASK                                    (0xFFFFFFFF << 0)
#define AON_PMU_LCS_SHIFT                                   (0)

// reg_09c
#define AON_PMU_RESERVED(n)                                 (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_RESERVED_MASK                               (0xFFFFFFFF << 0)
#define AON_PMU_RESERVED_SHIFT                              (0)

// reg_0a0
#define AON_PMU_LOCK_CTRL(n)                                (((n) & 0xFFFFFFFF) << 0)
#define AON_PMU_LOCK_CTRL_MASK                              (0xFFFFFFFF << 0)
#define AON_PMU_LOCK_CTRL_SHIFT                             (0)

// reg_0b0
#define AON_PMU_AUTO_ADDR0_DATA(n)                          (((n) & 0xFFFF) << 0)
#define AON_PMU_AUTO_ADDR0_DATA_MASK                        (0xFFFF << 0)
#define AON_PMU_AUTO_ADDR0_DATA_SHIFT                       (0)
#define AON_PMU_AUTO_ADDR1_DATA(n)                          (((n) & 0xFFFF) << 16)
#define AON_PMU_AUTO_ADDR1_DATA_MASK                        (0xFFFF << 16)
#define AON_PMU_AUTO_ADDR1_DATA_SHIFT                       (16)

// reg_0b4
#define AON_PMU_AUTO_ADDR2_DATA(n)                          (((n) & 0xFFFF) << 0)
#define AON_PMU_AUTO_ADDR2_DATA_MASK                        (0xFFFF << 0)
#define AON_PMU_AUTO_ADDR2_DATA_SHIFT                       (0)
#define AON_PMU_AUTO_ADDR3_DATA(n)                          (((n) & 0xFFFF) << 16)
#define AON_PMU_AUTO_ADDR3_DATA_MASK                        (0xFFFF << 16)
#define AON_PMU_AUTO_ADDR3_DATA_SHIFT                       (16)

// reg_0b8
#define AON_PMU_AUTO_ADDR4_DATA(n)                          (((n) & 0xFFFF) << 0)
#define AON_PMU_AUTO_ADDR4_DATA_MASK                        (0xFFFF << 0)
#define AON_PMU_AUTO_ADDR4_DATA_SHIFT                       (0)
#define AON_PMU_AUTO_ADDR5_DATA(n)                          (((n) & 0xFFFF) << 16)
#define AON_PMU_AUTO_ADDR5_DATA_MASK                        (0xFFFF << 16)
#define AON_PMU_AUTO_ADDR5_DATA_SHIFT                       (16)

// reg_0bc
#define AON_PMU_AUTO_ADDR6_DATA(n)                          (((n) & 0xFFFF) << 0)
#define AON_PMU_AUTO_ADDR6_DATA_MASK                        (0xFFFF << 0)
#define AON_PMU_AUTO_ADDR6_DATA_SHIFT                       (0)
#define AON_PMU_AUTO_ADDR7_DATA(n)                          (((n) & 0xFFFF) << 16)
#define AON_PMU_AUTO_ADDR7_DATA_MASK                        (0xFFFF << 16)
#define AON_PMU_AUTO_ADDR7_DATA_SHIFT                       (16)

// reg_0c0
#define AON_PMU_AUTO_ADDR8_DATA(n)                          (((n) & 0xFFFF) << 0)
#define AON_PMU_AUTO_ADDR8_DATA_MASK                        (0xFFFF << 0)
#define AON_PMU_AUTO_ADDR8_DATA_SHIFT                       (0)
#define AON_PMU_AUTO_ADDR9_DATA(n)                          (((n) & 0xFFFF) << 16)
#define AON_PMU_AUTO_ADDR9_DATA_MASK                        (0xFFFF << 16)
#define AON_PMU_AUTO_ADDR9_DATA_SHIFT                       (16)

// reg_0c4
#define AON_PMU_AUTO_ADDRA_DATA(n)                          (((n) & 0xFFFF) << 0)
#define AON_PMU_AUTO_ADDRA_DATA_MASK                        (0xFFFF << 0)
#define AON_PMU_AUTO_ADDRA_DATA_SHIFT                       (0)
#define AON_PMU_AUTO_ADDRB_DATA(n)                          (((n) & 0xFFFF) << 16)
#define AON_PMU_AUTO_ADDRB_DATA_MASK                        (0xFFFF << 16)
#define AON_PMU_AUTO_ADDRB_DATA_SHIFT                       (16)

// reg_0c8
#define AON_PMU_AUTO_ADDRC_DATA(n)                          (((n) & 0xFFFF) << 0)
#define AON_PMU_AUTO_ADDRC_DATA_MASK                        (0xFFFF << 0)
#define AON_PMU_AUTO_ADDRC_DATA_SHIFT                       (0)
#define AON_PMU_AUTO_ADDRD_DATA(n)                          (((n) & 0xFFFF) << 16)
#define AON_PMU_AUTO_ADDRD_DATA_MASK                        (0xFFFF << 16)
#define AON_PMU_AUTO_ADDRD_DATA_SHIFT                       (16)

// reg_0cc
#define AON_PMU_AUTO_ADDRE_DATA(n)                          (((n) & 0xFFFF) << 0)
#define AON_PMU_AUTO_ADDRE_DATA_MASK                        (0xFFFF << 0)
#define AON_PMU_AUTO_ADDRE_DATA_SHIFT                       (0)
#define AON_PMU_AUTO_ADDRF_DATA(n)                          (((n) & 0xFFFF) << 16)
#define AON_PMU_AUTO_ADDRF_DATA_MASK                        (0xFFFF << 16)
#define AON_PMU_AUTO_ADDRF_DATA_SHIFT                       (16)

// reg_0d0
#define AON_PMU_EFUSE_FSM(n)                                (((n) & 0xF) << 0)
#define AON_PMU_EFUSE_FSM_MASK                              (0xF << 0)
#define AON_PMU_EFUSE_FSM_SHIFT                             (0)

// reg_0d4
#define AON_PMU_CFG_DEVICE_ROOT_KEY_MODE                    (1 << 0)
#define AON_PMU_CFG_FLASH_ROOT_KEY_MODE                     (1 << 1)

// reg_0d8
#define AON_PMU_VOTE_FSM(n)                                 (((n) & 0x3) << 0)
#define AON_PMU_VOTE_FSM_MASK                               (0x3 << 0)
#define AON_PMU_VOTE_FSM_SHIFT                              (0)
#define AON_PMU_VOTE_FSM_PMIC(n)                            (((n) & 0x3) << 2)
#define AON_PMU_VOTE_FSM_PMIC_MASK                          (0x3 << 2)
#define AON_PMU_VOTE_FSM_PMIC_SHIFT                         (2)
#define AON_PMU_RAMP_DONE                                   (1 << 4)
#define AON_PMU_RAMP_DONE_PMIC                              (1 << 5)

// reg_0dc
#define AON_PMU_SYS0_VOTE(n)                                (((n) & 0x7) << 0)
#define AON_PMU_SYS0_VOTE_MASK                              (0x7 << 0)
#define AON_PMU_SYS0_VOTE_SHIFT                             (0)

// reg_0e0
#define AON_PMU_SYS1_VOTE(n)                                (((n) & 0x7) << 0)
#define AON_PMU_SYS1_VOTE_MASK                              (0x7 << 0)
#define AON_PMU_SYS1_VOTE_SHIFT                             (0)

// reg_0e4
#define AON_PMU_SYS2_VOTE(n)                                (((n) & 0x7) << 0)
#define AON_PMU_SYS2_VOTE_MASK                              (0x7 << 0)
#define AON_PMU_SYS2_VOTE_SHIFT                             (0)

// reg_0e8
#define AON_PMU_SYS3_VOTE(n)                                (((n) & 0x7) << 0)
#define AON_PMU_SYS3_VOTE_MASK                              (0x7 << 0)
#define AON_PMU_SYS3_VOTE_SHIFT                             (0)

// reg_0ec
#define AON_PMU_VOTE_LOAD                                   (1 << 0)

// reg_0f0
#define AON_PMU_REG_WAKE(n)                                 (((n) & 0xF) << 0)
#define AON_PMU_REG_WAKE_MASK                               (0xF << 0)
#define AON_PMU_REG_WAKE_SHIFT                              (0)
#define AON_PMU_REG_WAKE_DR(n)                              (((n) & 0xF) << 4)
#define AON_PMU_REG_WAKE_DR_MASK                            (0xF << 4)
#define AON_PMU_REG_WAKE_DR_SHIFT                           (4)

// reg_0f4
#define AON_PMU_SYS0_VOTE_PMIC(n)                           (((n) & 0x7) << 0)
#define AON_PMU_SYS0_VOTE_PMIC_MASK                         (0x7 << 0)
#define AON_PMU_SYS0_VOTE_PMIC_SHIFT                        (0)

// reg_0f8
#define AON_PMU_SYS1_VOTE_PMIC(n)                           (((n) & 0x7) << 0)
#define AON_PMU_SYS1_VOTE_PMIC_MASK                         (0x7 << 0)
#define AON_PMU_SYS1_VOTE_PMIC_SHIFT                        (0)

// reg_0fc
#define AON_PMU_SYS2_VOTE_PMIC(n)                           (((n) & 0x7) << 0)
#define AON_PMU_SYS2_VOTE_PMIC_MASK                         (0x7 << 0)
#define AON_PMU_SYS2_VOTE_PMIC_SHIFT                        (0)

// reg_100
#define AON_PMU_SYS3_VOTE_PMIC(n)                           (((n) & 0x7) << 0)
#define AON_PMU_SYS3_VOTE_PMIC_MASK                         (0x7 << 0)
#define AON_PMU_SYS3_VOTE_PMIC_SHIFT                        (0)

// reg_104
#define AON_PMU_VOTE_LOAD_PMIC                              (1 << 0)

// reg_108
#define AON_PMU_REG_WAKE_PMIC(n)                            (((n) & 0xF) << 0)
#define AON_PMU_REG_WAKE_PMIC_MASK                          (0xF << 0)
#define AON_PMU_REG_WAKE_PMIC_SHIFT                         (0)
#define AON_PMU_REG_WAKE_PMIC_DR(n)                         (((n) & 0xF) << 4)
#define AON_PMU_REG_WAKE_PMIC_DR_MASK                       (0xF << 4)
#define AON_PMU_REG_WAKE_PMIC_DR_SHIFT                      (4)

#endif
