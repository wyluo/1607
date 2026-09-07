/***************************************************************************
 *
 * Copyright 2020-2024 BES.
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
#ifndef __REG_IOMUX_BEST1605_H_
#define __REG_IOMUX_BEST1605_H_

#include "plat_types.h"

struct IOMUX_T {
    __IO uint32_t REG_000;
    __IO uint32_t REG_004;
    __IO uint32_t REG_008;
    __IO uint32_t REG_00C;
    __IO uint32_t REG_010;
    __IO uint32_t REG_014;
    __IO uint32_t REG_018;
    __IO uint32_t REG_01C;
    __IO uint32_t REG_020;
    __IO uint32_t REG_024;
    __IO uint32_t REG_028;
    __IO uint32_t REG_02C;
    __IO uint32_t REG_030;
    __IO uint32_t REG_034;
    __IO uint32_t REG_038;
    __IO uint32_t REG_03C;
    __IO uint32_t REG_040;
    __IO uint32_t REG_044;
    __IO uint32_t REG_048;
    __IO uint32_t REG_04C;
    __IO uint32_t REG_050;
    __IO uint32_t REG_054;
    __IO uint32_t REG_058;
    __IO uint32_t REG_05C;
    __IO uint32_t REG_060;
    __IO uint32_t REG_064;
    __IO uint32_t REG_068;
    __IO uint32_t REG_06C;
    __IO uint32_t REG_070;
};

struct SAVED_IOMUX_T {
    uint32_t REG_004;
    uint32_t REG_008;
    uint32_t REG_00C;
    uint32_t REG_010;
    uint32_t REG_014;
    uint32_t REG_024;
    uint32_t REG_028;
    uint32_t REG_02C;
    uint32_t REG_030;
    uint32_t REG_034;
    uint32_t REG_038;
    uint32_t REG_03C;
    uint32_t REG_040;
    uint32_t REG_044;
    uint32_t REG_048;
    uint32_t REG_04C;
    uint32_t REG_050;
    uint32_t REG_054;
    uint32_t REG_058;
    uint32_t REG_05C;
    uint32_t REG_060;
    uint32_t REG_064;
    uint32_t REG_068;
    uint32_t REG_06C;
    uint32_t REG_070;
};

// reg_00
#define IOMUX_SYS_32_H00001600(n)                           (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_SYS_32_H00001600_MASK                         (0xFFFFFFFF << 0)
#define IOMUX_SYS_32_H00001600_SHIFT                        (0)

// reg_04
#define IOMUX_SYS_GPIO_S10_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_SYS_GPIO_S10_SEL_MASK                         (0xF << 0)
#define IOMUX_SYS_GPIO_S10_SEL_SHIFT                        (0)
#define IOMUX_SYS_GPIO_S11_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_SYS_GPIO_S11_SEL_MASK                         (0xF << 4)
#define IOMUX_SYS_GPIO_S11_SEL_SHIFT                        (4)
#define IOMUX_SYS_GPIO_S12_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_SYS_GPIO_S12_SEL_MASK                         (0xF << 8)
#define IOMUX_SYS_GPIO_S12_SEL_SHIFT                        (8)
#define IOMUX_SYS_GPIO_S13_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_SYS_GPIO_S13_SEL_MASK                         (0xF << 12)
#define IOMUX_SYS_GPIO_S13_SEL_SHIFT                        (12)
#define IOMUX_SYS_GPIO_S14_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_SYS_GPIO_S14_SEL_MASK                         (0xF << 16)
#define IOMUX_SYS_GPIO_S14_SEL_SHIFT                        (16)
#define IOMUX_SYS_GPIO_S15_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_SYS_GPIO_S15_SEL_MASK                         (0xF << 20)
#define IOMUX_SYS_GPIO_S15_SEL_SHIFT                        (20)
#define IOMUX_SYS_GPIO_S16_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_SYS_GPIO_S16_SEL_MASK                         (0xF << 24)
#define IOMUX_SYS_GPIO_S16_SEL_SHIFT                        (24)
#define IOMUX_SYS_GPIO_S17_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_SYS_GPIO_S17_SEL_MASK                         (0xF << 28)
#define IOMUX_SYS_GPIO_S17_SEL_SHIFT                        (28)

// reg_08
#define IOMUX_SYS_GPIO_S20_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_SYS_GPIO_S20_SEL_MASK                         (0xF << 0)
#define IOMUX_SYS_GPIO_S20_SEL_SHIFT                        (0)
#define IOMUX_SYS_GPIO_S21_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_SYS_GPIO_S21_SEL_MASK                         (0xF << 4)
#define IOMUX_SYS_GPIO_S21_SEL_SHIFT                        (4)
#define IOMUX_SYS_GPIO_S22_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_SYS_GPIO_S22_SEL_MASK                         (0xF << 8)
#define IOMUX_SYS_GPIO_S22_SEL_SHIFT                        (8)
#define IOMUX_SYS_GPIO_S23_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_SYS_GPIO_S23_SEL_MASK                         (0xF << 12)
#define IOMUX_SYS_GPIO_S23_SEL_SHIFT                        (12)
#define IOMUX_SYS_GPIO_S24_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_SYS_GPIO_S24_SEL_MASK                         (0xF << 16)
#define IOMUX_SYS_GPIO_S24_SEL_SHIFT                        (16)
#define IOMUX_SYS_GPIO_S25_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_SYS_GPIO_S25_SEL_MASK                         (0xF << 20)
#define IOMUX_SYS_GPIO_S25_SEL_SHIFT                        (20)
#define IOMUX_SYS_GPIO_S26_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_SYS_GPIO_S26_SEL_MASK                         (0xF << 24)
#define IOMUX_SYS_GPIO_S26_SEL_SHIFT                        (24)
#define IOMUX_SYS_GPIO_S27_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_SYS_GPIO_S27_SEL_MASK                         (0xF << 28)
#define IOMUX_SYS_GPIO_S27_SEL_SHIFT                        (28)

// reg_0c
#define IOMUX_SYS_GPIO_S30_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_SYS_GPIO_S30_SEL_MASK                         (0xF << 0)
#define IOMUX_SYS_GPIO_S30_SEL_SHIFT                        (0)
#define IOMUX_SYS_GPIO_S31_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_SYS_GPIO_S31_SEL_MASK                         (0xF << 4)
#define IOMUX_SYS_GPIO_S31_SEL_SHIFT                        (4)
#define IOMUX_SYS_GPIO_S32_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_SYS_GPIO_S32_SEL_MASK                         (0xF << 8)
#define IOMUX_SYS_GPIO_S32_SEL_SHIFT                        (8)
#define IOMUX_SYS_GPIO_S33_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_SYS_GPIO_S33_SEL_MASK                         (0xF << 12)
#define IOMUX_SYS_GPIO_S33_SEL_SHIFT                        (12)
#define IOMUX_SYS_GPIO_S34_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_SYS_GPIO_S34_SEL_MASK                         (0xF << 16)
#define IOMUX_SYS_GPIO_S34_SEL_SHIFT                        (16)
#define IOMUX_SYS_GPIO_S35_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_SYS_GPIO_S35_SEL_MASK                         (0xF << 20)
#define IOMUX_SYS_GPIO_S35_SEL_SHIFT                        (20)
#define IOMUX_SYS_GPIO_S36_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_SYS_GPIO_S36_SEL_MASK                         (0xF << 24)
#define IOMUX_SYS_GPIO_S36_SEL_SHIFT                        (24)
#define IOMUX_SYS_GPIO_S37_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_SYS_GPIO_S37_SEL_MASK                         (0xF << 28)
#define IOMUX_SYS_GPIO_S37_SEL_SHIFT                        (28)

// reg_10
#define IOMUX_SYS_GPIO_S40_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_SYS_GPIO_S40_SEL_MASK                         (0xF << 0)
#define IOMUX_SYS_GPIO_S40_SEL_SHIFT                        (0)
#define IOMUX_SYS_GPIO_S41_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_SYS_GPIO_S41_SEL_MASK                         (0xF << 4)
#define IOMUX_SYS_GPIO_S41_SEL_SHIFT                        (4)
#define IOMUX_SYS_GPIO_S42_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_SYS_GPIO_S42_SEL_MASK                         (0xF << 8)
#define IOMUX_SYS_GPIO_S42_SEL_SHIFT                        (8)
#define IOMUX_SYS_GPIO_S43_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_SYS_GPIO_S43_SEL_MASK                         (0xF << 12)
#define IOMUX_SYS_GPIO_S43_SEL_SHIFT                        (12)
#define IOMUX_SYS_GPIO_S44_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_SYS_GPIO_S44_SEL_MASK                         (0xF << 16)
#define IOMUX_SYS_GPIO_S44_SEL_SHIFT                        (16)
#define IOMUX_SYS_GPIO_S45_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_SYS_GPIO_S45_SEL_MASK                         (0xF << 20)
#define IOMUX_SYS_GPIO_S45_SEL_SHIFT                        (20)
#define IOMUX_SYS_GPIO_S46_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_SYS_GPIO_S46_SEL_MASK                         (0xF << 24)
#define IOMUX_SYS_GPIO_S46_SEL_SHIFT                        (24)
#define IOMUX_SYS_GPIO_S47_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_SYS_GPIO_S47_SEL_MASK                         (0xF << 28)
#define IOMUX_SYS_GPIO_S47_SEL_SHIFT                        (28)

// reg_14
#define IOMUX_SYS_GPIO_S50_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_SYS_GPIO_S50_SEL_MASK                         (0xF << 0)
#define IOMUX_SYS_GPIO_S50_SEL_SHIFT                        (0)
#define IOMUX_SYS_GPIO_S51_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_SYS_GPIO_S51_SEL_MASK                         (0xF << 4)
#define IOMUX_SYS_GPIO_S51_SEL_SHIFT                        (4)
#define IOMUX_SYS_GPIO_S52_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_SYS_GPIO_S52_SEL_MASK                         (0xF << 8)
#define IOMUX_SYS_GPIO_S52_SEL_SHIFT                        (8)
#define IOMUX_SYS_GPIO_S53_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_SYS_GPIO_S53_SEL_MASK                         (0xF << 12)
#define IOMUX_SYS_GPIO_S53_SEL_SHIFT                        (12)
#define IOMUX_SYS_GPIO_S54_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_SYS_GPIO_S54_SEL_MASK                         (0xF << 16)
#define IOMUX_SYS_GPIO_S54_SEL_SHIFT                        (16)
#define IOMUX_SYS_GPIO_S55_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_SYS_GPIO_S55_SEL_MASK                         (0xF << 20)
#define IOMUX_SYS_GPIO_S55_SEL_SHIFT                        (20)
#define IOMUX_SYS_GPIO_S56_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_SYS_GPIO_S56_SEL_MASK                         (0xF << 24)
#define IOMUX_SYS_GPIO_S56_SEL_SHIFT                        (24)
#define IOMUX_SYS_GPIO_S57_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_SYS_GPIO_S57_SEL_MASK                         (0xF << 28)
#define IOMUX_SYS_GPIO_S57_SEL_SHIFT                        (28)

// reg_18
#define IOMUX_SYS_RESERVED1(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_SYS_RESERVED1_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_SYS_RESERVED1_SHIFT                           (0)

// reg_1c
#define IOMUX_SYS_RESERVED2(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_SYS_RESERVED2_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_SYS_RESERVED2_SHIFT                           (0)

// reg_20
#define IOMUX_SYS_RESERVED3(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_SYS_RESERVED3_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_SYS_RESERVED3_SHIFT                           (0)

// reg_24
#define IOMUX_SYS_R_GPIO_S1_PU(n)                           (((n) & 0xFF) << 0)
#define IOMUX_SYS_R_GPIO_S1_PU_MASK                         (0xFF << 0)
#define IOMUX_SYS_R_GPIO_S1_PU_SHIFT                        (0)
#define IOMUX_SYS_R_GPIO_S2_PU(n)                           (((n) & 0xFF) << 8)
#define IOMUX_SYS_R_GPIO_S2_PU_MASK                         (0xFF << 8)
#define IOMUX_SYS_R_GPIO_S2_PU_SHIFT                        (8)
#define IOMUX_SYS_R_GPIO_S3_PU(n)                           (((n) & 0xFF) << 16)
#define IOMUX_SYS_R_GPIO_S3_PU_MASK                         (0xFF << 16)
#define IOMUX_SYS_R_GPIO_S3_PU_SHIFT                        (16)
#define IOMUX_SYS_R_GPIO_S4_PU(n)                           (((n) & 0xFF) << 24)
#define IOMUX_SYS_R_GPIO_S4_PU_MASK                         (0xFF << 24)
#define IOMUX_SYS_R_GPIO_S4_PU_SHIFT                        (24)

// reg_28
#define IOMUX_SYS_R_GPIO_S1_PD(n)                           (((n) & 0xFF) << 0)
#define IOMUX_SYS_R_GPIO_S1_PD_MASK                         (0xFF << 0)
#define IOMUX_SYS_R_GPIO_S1_PD_SHIFT                        (0)
#define IOMUX_SYS_R_GPIO_S2_PD(n)                           (((n) & 0xFF) << 8)
#define IOMUX_SYS_R_GPIO_S2_PD_MASK                         (0xFF << 8)
#define IOMUX_SYS_R_GPIO_S2_PD_SHIFT                        (8)
#define IOMUX_SYS_R_GPIO_S3_PD(n)                           (((n) & 0xFF) << 16)
#define IOMUX_SYS_R_GPIO_S3_PD_MASK                         (0xFF << 16)
#define IOMUX_SYS_R_GPIO_S3_PD_SHIFT                        (16)
#define IOMUX_SYS_R_GPIO_S4_PD(n)                           (((n) & 0xFF) << 24)
#define IOMUX_SYS_R_GPIO_S4_PD_MASK                         (0xFF << 24)
#define IOMUX_SYS_R_GPIO_S4_PD_SHIFT                        (24)

// reg_2c
#define IOMUX_SYS_R_GPIO_S5_PU(n)                           (((n) & 0xFF) << 0)
#define IOMUX_SYS_R_GPIO_S5_PU_MASK                         (0xFF << 0)
#define IOMUX_SYS_R_GPIO_S5_PU_SHIFT                        (0)
#define IOMUX_SYS_R_GPIO_S5_PD(n)                           (((n) & 0xFF) << 8)
#define IOMUX_SYS_R_GPIO_S5_PD_MASK                         (0xFF << 8)
#define IOMUX_SYS_R_GPIO_S5_PD_SHIFT                        (8)
#define IOMUX_SYS_R_GPIO_S6_PU(n)                           (((n) & 0xFF) << 16)
#define IOMUX_SYS_R_GPIO_S6_PU_MASK                         (0xFF << 16)
#define IOMUX_SYS_R_GPIO_S6_PU_SHIFT                        (16)
#define IOMUX_SYS_R_GPIO_S6_PD(n)                           (((n) & 0xFF) << 24)
#define IOMUX_SYS_R_GPIO_S6_PD_MASK                         (0xFF << 24)
#define IOMUX_SYS_R_GPIO_S6_PD_SHIFT                        (24)

// reg_30
#define IOMUX_SYS_MCUIO_DB_ACTIVE_31_0(n)                   (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_SYS_MCUIO_DB_ACTIVE_31_0_MASK                 (0xFFFFFFFF << 0)
#define IOMUX_SYS_MCUIO_DB_ACTIVE_31_0_SHIFT                (0)

// reg_34
#define IOMUX_SYS_MCUIO_DB_VALUE(n)                         (((n) & 0xFF) << 0)
#define IOMUX_SYS_MCUIO_DB_VALUE_MASK                       (0xFF << 0)
#define IOMUX_SYS_MCUIO_DB_VALUE_SHIFT                      (0)
#define IOMUX_SYS_PWK_DB_VALUE(n)                           (((n) & 0xFF) << 8)
#define IOMUX_SYS_PWK_DB_VALUE_MASK                         (0xFF << 8)
#define IOMUX_SYS_PWK_DB_VALUE_SHIFT                        (8)
#define IOMUX_SYS_PWK_DB_ACTIVE                             (1 << 16)

// reg_38
#define IOMUX_SYS_GPIO_S60_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_SYS_GPIO_S60_SEL_MASK                         (0xF << 0)
#define IOMUX_SYS_GPIO_S60_SEL_SHIFT                        (0)
#define IOMUX_SYS_GPIO_S61_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_SYS_GPIO_S61_SEL_MASK                         (0xF << 4)
#define IOMUX_SYS_GPIO_S61_SEL_SHIFT                        (4)
#define IOMUX_SYS_GPIO_S62_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_SYS_GPIO_S62_SEL_MASK                         (0xF << 8)
#define IOMUX_SYS_GPIO_S62_SEL_SHIFT                        (8)
#define IOMUX_SYS_GPIO_S63_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_SYS_GPIO_S63_SEL_MASK                         (0xF << 12)
#define IOMUX_SYS_GPIO_S63_SEL_SHIFT                        (12)
#define IOMUX_SYS_GPIO_S64_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_SYS_GPIO_S64_SEL_MASK                         (0xF << 16)
#define IOMUX_SYS_GPIO_S64_SEL_SHIFT                        (16)
#define IOMUX_SYS_GPIO_S65_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_SYS_GPIO_S65_SEL_MASK                         (0xF << 20)
#define IOMUX_SYS_GPIO_S65_SEL_SHIFT                        (20)
#define IOMUX_SYS_GPIO_S66_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_SYS_GPIO_S66_SEL_MASK                         (0xF << 24)
#define IOMUX_SYS_GPIO_S66_SEL_SHIFT                        (24)
#define IOMUX_SYS_GPIO_S67_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_SYS_GPIO_S67_SEL_MASK                         (0xF << 28)
#define IOMUX_SYS_GPIO_S67_SEL_SHIFT                        (28)

// reg_40
#define IOMUX_SYS_POWER_KEY_ON_INT_STATUS                   (1 << 0)
#define IOMUX_SYS_POWER_KEY_OFF_INT_STATUS                  (1 << 1)
#define IOMUX_SYS_R_POWER_KEY_INTR_U                        (1 << 2)
#define IOMUX_SYS_R_POWER_KEY_INTR_D                        (1 << 3)
#define IOMUX_SYS_POWER_KEY_ON_INT_EN                       (1 << 4)
#define IOMUX_SYS_POWER_KEY_OFF_INT_EN                      (1 << 5)
#define IOMUX_SYS_POWER_KEY_ON_INT_MSK                      (1 << 6)
#define IOMUX_SYS_POWER_KEY_OFF_INT_MSK                     (1 << 7)
#define IOMUX_SYS_POWER_KEY_DB                              (1 << 30)
#define IOMUX_SYS_POWER_ON_FEEDOUT                          (1 << 31)

// reg_44
#define IOMUX_SYS_GPIO_S1_DRV0_SEL(n)                       (((n) & 0x3) << 0)
#define IOMUX_SYS_GPIO_S1_DRV0_SEL_MASK                     (0x3 << 0)
#define IOMUX_SYS_GPIO_S1_DRV0_SEL_SHIFT                    (0)
#define IOMUX_SYS_GPIO_S1_DRV1_SEL(n)                       (((n) & 0x3) << 2)
#define IOMUX_SYS_GPIO_S1_DRV1_SEL_MASK                     (0x3 << 2)
#define IOMUX_SYS_GPIO_S1_DRV1_SEL_SHIFT                    (2)
#define IOMUX_SYS_GPIO_S1_DRV2_SEL(n)                       (((n) & 0x3) << 4)
#define IOMUX_SYS_GPIO_S1_DRV2_SEL_MASK                     (0x3 << 4)
#define IOMUX_SYS_GPIO_S1_DRV2_SEL_SHIFT                    (4)
#define IOMUX_SYS_GPIO_S1_DRV3_SEL(n)                       (((n) & 0x3) << 6)
#define IOMUX_SYS_GPIO_S1_DRV3_SEL_MASK                     (0x3 << 6)
#define IOMUX_SYS_GPIO_S1_DRV3_SEL_SHIFT                    (6)
#define IOMUX_SYS_GPIO_S1_DRV4_SEL(n)                       (((n) & 0x3) << 8)
#define IOMUX_SYS_GPIO_S1_DRV4_SEL_MASK                     (0x3 << 8)
#define IOMUX_SYS_GPIO_S1_DRV4_SEL_SHIFT                    (8)
#define IOMUX_SYS_GPIO_S1_DRV5_SEL(n)                       (((n) & 0x3) << 10)
#define IOMUX_SYS_GPIO_S1_DRV5_SEL_MASK                     (0x3 << 10)
#define IOMUX_SYS_GPIO_S1_DRV5_SEL_SHIFT                    (10)
#define IOMUX_SYS_GPIO_S1_DRV6_SEL(n)                       (((n) & 0x3) << 12)
#define IOMUX_SYS_GPIO_S1_DRV6_SEL_MASK                     (0x3 << 12)
#define IOMUX_SYS_GPIO_S1_DRV6_SEL_SHIFT                    (12)
#define IOMUX_SYS_GPIO_S1_DRV7_SEL(n)                       (((n) & 0x3) << 14)
#define IOMUX_SYS_GPIO_S1_DRV7_SEL_MASK                     (0x3 << 14)
#define IOMUX_SYS_GPIO_S1_DRV7_SEL_SHIFT                    (14)

// reg_48
#define IOMUX_SYS_GPIO_S2_DRV0_SEL(n)                       (((n) & 0x3) << 0)
#define IOMUX_SYS_GPIO_S2_DRV0_SEL_MASK                     (0x3 << 0)
#define IOMUX_SYS_GPIO_S2_DRV0_SEL_SHIFT                    (0)
#define IOMUX_SYS_GPIO_S2_DRV1_SEL(n)                       (((n) & 0x3) << 2)
#define IOMUX_SYS_GPIO_S2_DRV1_SEL_MASK                     (0x3 << 2)
#define IOMUX_SYS_GPIO_S2_DRV1_SEL_SHIFT                    (2)
#define IOMUX_SYS_GPIO_S2_DRV2_SEL(n)                       (((n) & 0x3) << 4)
#define IOMUX_SYS_GPIO_S2_DRV2_SEL_MASK                     (0x3 << 4)
#define IOMUX_SYS_GPIO_S2_DRV2_SEL_SHIFT                    (4)
#define IOMUX_SYS_GPIO_S2_DRV3_SEL(n)                       (((n) & 0x3) << 6)
#define IOMUX_SYS_GPIO_S2_DRV3_SEL_MASK                     (0x3 << 6)
#define IOMUX_SYS_GPIO_S2_DRV3_SEL_SHIFT                    (6)
#define IOMUX_SYS_GPIO_S2_DRV4_SEL(n)                       (((n) & 0x3) << 8)
#define IOMUX_SYS_GPIO_S2_DRV4_SEL_MASK                     (0x3 << 8)
#define IOMUX_SYS_GPIO_S2_DRV4_SEL_SHIFT                    (8)
#define IOMUX_SYS_GPIO_S2_DRV5_SEL(n)                       (((n) & 0x3) << 10)
#define IOMUX_SYS_GPIO_S2_DRV5_SEL_MASK                     (0x3 << 10)
#define IOMUX_SYS_GPIO_S2_DRV5_SEL_SHIFT                    (10)
#define IOMUX_SYS_GPIO_S2_DRV6_SEL(n)                       (((n) & 0x3) << 12)
#define IOMUX_SYS_GPIO_S2_DRV6_SEL_MASK                     (0x3 << 12)
#define IOMUX_SYS_GPIO_S2_DRV6_SEL_SHIFT                    (12)
#define IOMUX_SYS_GPIO_S2_DRV7_SEL(n)                       (((n) & 0x3) << 14)
#define IOMUX_SYS_GPIO_S2_DRV7_SEL_MASK                     (0x3 << 14)
#define IOMUX_SYS_GPIO_S2_DRV7_SEL_SHIFT                    (14)
#define IOMUX_SYS_GPIO_S3_DRV0_SEL(n)                       (((n) & 0x3) << 16)
#define IOMUX_SYS_GPIO_S3_DRV0_SEL_MASK                     (0x3 << 16)
#define IOMUX_SYS_GPIO_S3_DRV0_SEL_SHIFT                    (16)
#define IOMUX_SYS_GPIO_S3_DRV1_SEL(n)                       (((n) & 0x3) << 18)
#define IOMUX_SYS_GPIO_S3_DRV1_SEL_MASK                     (0x3 << 18)
#define IOMUX_SYS_GPIO_S3_DRV1_SEL_SHIFT                    (18)
#define IOMUX_SYS_GPIO_S3_DRV2_SEL(n)                       (((n) & 0x3) << 20)
#define IOMUX_SYS_GPIO_S3_DRV2_SEL_MASK                     (0x3 << 20)
#define IOMUX_SYS_GPIO_S3_DRV2_SEL_SHIFT                    (20)
#define IOMUX_SYS_GPIO_S3_DRV3_SEL(n)                       (((n) & 0x3) << 22)
#define IOMUX_SYS_GPIO_S3_DRV3_SEL_MASK                     (0x3 << 22)
#define IOMUX_SYS_GPIO_S3_DRV3_SEL_SHIFT                    (22)
#define IOMUX_SYS_GPIO_S3_DRV4_SEL(n)                       (((n) & 0x3) << 24)
#define IOMUX_SYS_GPIO_S3_DRV4_SEL_MASK                     (0x3 << 24)
#define IOMUX_SYS_GPIO_S3_DRV4_SEL_SHIFT                    (24)
#define IOMUX_SYS_GPIO_S3_DRV5_SEL(n)                       (((n) & 0x3) << 26)
#define IOMUX_SYS_GPIO_S3_DRV5_SEL_MASK                     (0x3 << 26)
#define IOMUX_SYS_GPIO_S3_DRV5_SEL_SHIFT                    (26)
#define IOMUX_SYS_GPIO_S3_DRV6_SEL(n)                       (((n) & 0x3) << 28)
#define IOMUX_SYS_GPIO_S3_DRV6_SEL_MASK                     (0x3 << 28)
#define IOMUX_SYS_GPIO_S3_DRV6_SEL_SHIFT                    (28)
#define IOMUX_SYS_GPIO_S3_DRV7_SEL(n)                       (((n) & 0x3) << 30)
#define IOMUX_SYS_GPIO_S3_DRV7_SEL_MASK                     (0x3 << 30)
#define IOMUX_SYS_GPIO_S3_DRV7_SEL_SHIFT                    (30)

// reg_4c
#define IOMUX_SYS_GPIO_S4_DRV0_SEL(n)                       (((n) & 0x3) << 0)
#define IOMUX_SYS_GPIO_S4_DRV0_SEL_MASK                     (0x3 << 0)
#define IOMUX_SYS_GPIO_S4_DRV0_SEL_SHIFT                    (0)
#define IOMUX_SYS_GPIO_S4_DRV1_SEL(n)                       (((n) & 0x3) << 2)
#define IOMUX_SYS_GPIO_S4_DRV1_SEL_MASK                     (0x3 << 2)
#define IOMUX_SYS_GPIO_S4_DRV1_SEL_SHIFT                    (2)
#define IOMUX_SYS_GPIO_S4_DRV2_SEL(n)                       (((n) & 0x3) << 4)
#define IOMUX_SYS_GPIO_S4_DRV2_SEL_MASK                     (0x3 << 4)
#define IOMUX_SYS_GPIO_S4_DRV2_SEL_SHIFT                    (4)
#define IOMUX_SYS_GPIO_S4_DRV3_SEL(n)                       (((n) & 0x3) << 6)
#define IOMUX_SYS_GPIO_S4_DRV3_SEL_MASK                     (0x3 << 6)
#define IOMUX_SYS_GPIO_S4_DRV3_SEL_SHIFT                    (6)
#define IOMUX_SYS_GPIO_S4_DRV4_SEL(n)                       (((n) & 0x3) << 8)
#define IOMUX_SYS_GPIO_S4_DRV4_SEL_MASK                     (0x3 << 8)
#define IOMUX_SYS_GPIO_S4_DRV4_SEL_SHIFT                    (8)
#define IOMUX_SYS_GPIO_S4_DRV5_SEL(n)                       (((n) & 0x3) << 10)
#define IOMUX_SYS_GPIO_S4_DRV5_SEL_MASK                     (0x3 << 10)
#define IOMUX_SYS_GPIO_S4_DRV5_SEL_SHIFT                    (10)
#define IOMUX_SYS_GPIO_S4_DRV6_SEL(n)                       (((n) & 0x3) << 12)
#define IOMUX_SYS_GPIO_S4_DRV6_SEL_MASK                     (0x3 << 12)
#define IOMUX_SYS_GPIO_S4_DRV6_SEL_SHIFT                    (12)
#define IOMUX_SYS_GPIO_S4_DRV7_SEL(n)                       (((n) & 0x3) << 14)
#define IOMUX_SYS_GPIO_S4_DRV7_SEL_MASK                     (0x3 << 14)
#define IOMUX_SYS_GPIO_S4_DRV7_SEL_SHIFT                    (14)
#define IOMUX_SYS_GPIO_S5_DRV0_SEL(n)                       (((n) & 0x3) << 16)
#define IOMUX_SYS_GPIO_S5_DRV0_SEL_MASK                     (0x3 << 16)
#define IOMUX_SYS_GPIO_S5_DRV0_SEL_SHIFT                    (16)
#define IOMUX_SYS_GPIO_S5_DRV1_SEL(n)                       (((n) & 0x3) << 18)
#define IOMUX_SYS_GPIO_S5_DRV1_SEL_MASK                     (0x3 << 18)
#define IOMUX_SYS_GPIO_S5_DRV1_SEL_SHIFT                    (18)
#define IOMUX_SYS_GPIO_S5_DRV2_SEL(n)                       (((n) & 0x3) << 20)
#define IOMUX_SYS_GPIO_S5_DRV2_SEL_MASK                     (0x3 << 20)
#define IOMUX_SYS_GPIO_S5_DRV2_SEL_SHIFT                    (20)
#define IOMUX_SYS_GPIO_S5_DRV3_SEL(n)                       (((n) & 0x3) << 22)
#define IOMUX_SYS_GPIO_S5_DRV3_SEL_MASK                     (0x3 << 22)
#define IOMUX_SYS_GPIO_S5_DRV3_SEL_SHIFT                    (22)
#define IOMUX_SYS_GPIO_S5_DRV4_SEL(n)                       (((n) & 0x3) << 24)
#define IOMUX_SYS_GPIO_S5_DRV4_SEL_MASK                     (0x3 << 24)
#define IOMUX_SYS_GPIO_S5_DRV4_SEL_SHIFT                    (24)
#define IOMUX_SYS_GPIO_S5_DRV5_SEL(n)                       (((n) & 0x3) << 26)
#define IOMUX_SYS_GPIO_S5_DRV5_SEL_MASK                     (0x3 << 26)
#define IOMUX_SYS_GPIO_S5_DRV5_SEL_SHIFT                    (26)
#define IOMUX_SYS_GPIO_S5_DRV6_SEL(n)                       (((n) & 0x3) << 28)
#define IOMUX_SYS_GPIO_S5_DRV6_SEL_MASK                     (0x3 << 28)
#define IOMUX_SYS_GPIO_S5_DRV6_SEL_SHIFT                    (28)
#define IOMUX_SYS_GPIO_S5_DRV7_SEL(n)                       (((n) & 0x3) << 30)
#define IOMUX_SYS_GPIO_S5_DRV7_SEL_MASK                     (0x3 << 30)
#define IOMUX_SYS_GPIO_S5_DRV7_SEL_SHIFT                    (30)

// reg_50
#define IOMUX_SYS_SPI0_WM3                                  (1 << 0)
#define IOMUX_SYS_SPI1_WM3                                  (1 << 1)
#define IOMUX_SYS_SPILCD_WM3_0_MCU                          (1 << 2)
#define IOMUX_SYS_SPILCD_WM3_1_MCU                          (1 << 3)
#define IOMUX_SYS_SPILCD_WM3_2_MCU                          (1 << 4)
#define IOMUX_SYS_SPILCD_WM3_3_MCU                          (1 << 5)
#define IOMUX_SYS_UART0_HALFN                               (1 << 6)
#define IOMUX_SYS_UART1_HALFN                               (1 << 7)
#define IOMUX_SYS_UART_HALFN_WCI_BTC                        (1 << 8)
#define IOMUX_SYS_UART0_SEL_AON                             (1 << 9)
#define IOMUX_SYS_SEL_SPI0_SI1_MUX_SI0                      (1 << 10)
#define IOMUX_SYS_SEL_SPI0_SI2_MUX_SI0                      (1 << 11)
#define IOMUX_SYS_SEL_SPI1_SI1_MUX_SI0                      (1 << 12)
#define IOMUX_SYS_SEL_SPI1_SI2_MUX_SI0                      (1 << 13)
#define IOMUX_SYS_SEL_SPI0_SLAVE                            (1 << 14)
#define IOMUX_SYS_SEL_SPI1_SLAVE                            (1 << 15)

// reg_54
#define IOMUX_SYS_MCUIO_DB_ACTIVE_55_32(n)                  (((n) & 0xFFFFFF) << 0)
#define IOMUX_SYS_MCUIO_DB_ACTIVE_55_32_MASK                (0xFFFFFF << 0)
#define IOMUX_SYS_MCUIO_DB_ACTIVE_55_32_SHIFT               (0)

// reg_58
#define IOMUX_SYS_GPIO_S00_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_SYS_GPIO_S00_SEL_MASK                         (0xF << 0)
#define IOMUX_SYS_GPIO_S00_SEL_SHIFT                        (0)
#define IOMUX_SYS_GPIO_S01_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_SYS_GPIO_S01_SEL_MASK                         (0xF << 4)
#define IOMUX_SYS_GPIO_S01_SEL_SHIFT                        (4)
#define IOMUX_SYS_GPIO_S02_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_SYS_GPIO_S02_SEL_MASK                         (0xF << 8)
#define IOMUX_SYS_GPIO_S02_SEL_SHIFT                        (8)
#define IOMUX_SYS_GPIO_S03_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_SYS_GPIO_S03_SEL_MASK                         (0xF << 12)
#define IOMUX_SYS_GPIO_S03_SEL_SHIFT                        (12)
#define IOMUX_SYS_GPIO_S04_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_SYS_GPIO_S04_SEL_MASK                         (0xF << 16)
#define IOMUX_SYS_GPIO_S04_SEL_SHIFT                        (16)
#define IOMUX_SYS_GPIO_S05_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_SYS_GPIO_S05_SEL_MASK                         (0xF << 20)
#define IOMUX_SYS_GPIO_S05_SEL_SHIFT                        (20)
#define IOMUX_SYS_GPIO_S06_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_SYS_GPIO_S06_SEL_MASK                         (0xF << 24)
#define IOMUX_SYS_GPIO_S06_SEL_SHIFT                        (24)
#define IOMUX_SYS_GPIO_S07_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_SYS_GPIO_S07_SEL_MASK                         (0xF << 28)
#define IOMUX_SYS_GPIO_S07_SEL_SHIFT                        (28)

// reg_5c
#define IOMUX_SYS_GPIO_S6_DRV0_SEL(n)                       (((n) & 0x3) << 0)
#define IOMUX_SYS_GPIO_S6_DRV0_SEL_MASK                     (0x3 << 0)
#define IOMUX_SYS_GPIO_S6_DRV0_SEL_SHIFT                    (0)
#define IOMUX_SYS_GPIO_S6_DRV1_SEL(n)                       (((n) & 0x3) << 2)
#define IOMUX_SYS_GPIO_S6_DRV1_SEL_MASK                     (0x3 << 2)
#define IOMUX_SYS_GPIO_S6_DRV1_SEL_SHIFT                    (2)
#define IOMUX_SYS_GPIO_S6_DRV2_SEL(n)                       (((n) & 0x3) << 4)
#define IOMUX_SYS_GPIO_S6_DRV2_SEL_MASK                     (0x3 << 4)
#define IOMUX_SYS_GPIO_S6_DRV2_SEL_SHIFT                    (4)
#define IOMUX_SYS_GPIO_S6_DRV3_SEL(n)                       (((n) & 0x3) << 6)
#define IOMUX_SYS_GPIO_S6_DRV3_SEL_MASK                     (0x3 << 6)
#define IOMUX_SYS_GPIO_S6_DRV3_SEL_SHIFT                    (6)
#define IOMUX_SYS_GPIO_S6_DRV4_SEL(n)                       (((n) & 0x3) << 8)
#define IOMUX_SYS_GPIO_S6_DRV4_SEL_MASK                     (0x3 << 8)
#define IOMUX_SYS_GPIO_S6_DRV4_SEL_SHIFT                    (8)
#define IOMUX_SYS_GPIO_S6_DRV5_SEL(n)                       (((n) & 0x3) << 10)
#define IOMUX_SYS_GPIO_S6_DRV5_SEL_MASK                     (0x3 << 10)
#define IOMUX_SYS_GPIO_S6_DRV5_SEL_SHIFT                    (10)
#define IOMUX_SYS_GPIO_S6_DRV6_SEL(n)                       (((n) & 0x3) << 12)
#define IOMUX_SYS_GPIO_S6_DRV6_SEL_MASK                     (0x3 << 12)
#define IOMUX_SYS_GPIO_S6_DRV6_SEL_SHIFT                    (12)
#define IOMUX_SYS_GPIO_S6_DRV7_SEL(n)                       (((n) & 0x3) << 14)
#define IOMUX_SYS_GPIO_S6_DRV7_SEL_MASK                     (0x3 << 14)
#define IOMUX_SYS_GPIO_S6_DRV7_SEL_SHIFT                    (14)

// reg_60
#define IOMUX_SYS_R_GPIO_S0_PU(n)                           (((n) & 0xFF) << 0)
#define IOMUX_SYS_R_GPIO_S0_PU_MASK                         (0xFF << 0)
#define IOMUX_SYS_R_GPIO_S0_PU_SHIFT                        (0)
#define IOMUX_SYS_R_GPIO_S0_PD(n)                           (((n) & 0xFF) << 8)
#define IOMUX_SYS_R_GPIO_S0_PD_MASK                         (0xFF << 8)
#define IOMUX_SYS_R_GPIO_S0_PD_SHIFT                        (8)
#define IOMUX_SYS_GPIO_S0_DRV0_SEL(n)                       (((n) & 0x3) << 16)
#define IOMUX_SYS_GPIO_S0_DRV0_SEL_MASK                     (0x3 << 16)
#define IOMUX_SYS_GPIO_S0_DRV0_SEL_SHIFT                    (16)
#define IOMUX_SYS_GPIO_S0_DRV1_SEL(n)                       (((n) & 0x3) << 18)
#define IOMUX_SYS_GPIO_S0_DRV1_SEL_MASK                     (0x3 << 18)
#define IOMUX_SYS_GPIO_S0_DRV1_SEL_SHIFT                    (18)
#define IOMUX_SYS_GPIO_S0_DRV2_SEL(n)                       (((n) & 0x3) << 20)
#define IOMUX_SYS_GPIO_S0_DRV2_SEL_MASK                     (0x3 << 20)
#define IOMUX_SYS_GPIO_S0_DRV2_SEL_SHIFT                    (20)
#define IOMUX_SYS_GPIO_S0_DRV3_SEL(n)                       (((n) & 0x3) << 22)
#define IOMUX_SYS_GPIO_S0_DRV3_SEL_MASK                     (0x3 << 22)
#define IOMUX_SYS_GPIO_S0_DRV3_SEL_SHIFT                    (22)
#define IOMUX_SYS_GPIO_S0_DRV4_SEL(n)                       (((n) & 0x3) << 24)
#define IOMUX_SYS_GPIO_S0_DRV4_SEL_MASK                     (0x3 << 24)
#define IOMUX_SYS_GPIO_S0_DRV4_SEL_SHIFT                    (24)
#define IOMUX_SYS_GPIO_S0_DRV5_SEL(n)                       (((n) & 0x3) << 26)
#define IOMUX_SYS_GPIO_S0_DRV5_SEL_MASK                     (0x3 << 26)
#define IOMUX_SYS_GPIO_S0_DRV5_SEL_SHIFT                    (26)
#define IOMUX_SYS_GPIO_S0_DRV6_SEL(n)                       (((n) & 0x3) << 28)
#define IOMUX_SYS_GPIO_S0_DRV6_SEL_MASK                     (0x3 << 28)
#define IOMUX_SYS_GPIO_S0_DRV6_SEL_SHIFT                    (28)
#define IOMUX_SYS_GPIO_S0_DRV7_SEL(n)                       (((n) & 0x3) << 30)
#define IOMUX_SYS_GPIO_S0_DRV7_SEL_MASK                     (0x3 << 30)
#define IOMUX_SYS_GPIO_S0_DRV7_SEL_SHIFT                    (30)

// reg_64
#define IOMUX_SYS_SPI_INTR_RESETN                           (1 << 0)
#define IOMUX_SYS_SPI_INTR_MASK                             (1 << 1)

// reg_68
#define IOMUX_SYS_ANA_TEST_DIR(n)                           (((n) & 0xFFFF) << 0)
#define IOMUX_SYS_ANA_TEST_DIR_MASK                         (0xFFFF << 0)
#define IOMUX_SYS_ANA_TEST_DIR_SHIFT                        (0)

// reg_70
#define IOMUX_SYS_ANA_TEST_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_SYS_ANA_TEST_SEL_MASK                         (0xF << 0)
#define IOMUX_SYS_ANA_TEST_SEL_SHIFT                        (0)
#define IOMUX_SYS_AGPIO_EN(n)                               (((n) & 0xF) << 4)
#define IOMUX_SYS_AGPIO_EN_MASK                             (0xF << 4)
#define IOMUX_SYS_AGPIO_EN_SHIFT                            (4)
#define IOMUX_SYS_BT_RXTX_SW_EN                             (1 << 8)

#endif
