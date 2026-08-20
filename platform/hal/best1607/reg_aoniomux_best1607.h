/***************************************************************************
 *
 * Copyright 2020-2025 BES.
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
#ifndef __REG_AONIOMUX_BEST1607_H_
#define __REG_AONIOMUX_BEST1607_H_

#include "plat_types.h"

struct AONIOMUX_T {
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
    __IO uint32_t REG_074;
    __IO uint32_t REG_078;
    __IO uint32_t REG_07C;
    __IO uint32_t REG_080;
    __IO uint32_t REG_084;
    __IO uint32_t REG_088;
    __IO uint32_t REG_08C;
    __IO uint32_t REG_090;
    __IO uint32_t REG_094;
    __IO uint32_t REG_098;
    __IO uint32_t REG_09C;
    __IO uint32_t REG_0A0;
    __IO uint32_t REG_0A4;
    __IO uint32_t REG_0A8;
    __IO uint32_t REG_0AC;
    __IO uint32_t REG_0B0;
    __IO uint32_t REG_0B4;
    __IO uint32_t REG_0B8;
};

// reg_00
#define IOMUX_AON_32_H00001607(n)                           (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_32_H00001607_MASK                         (0xFFFFFFFF << 0)
#define IOMUX_AON_32_H00001607_SHIFT                        (0)

// reg_04
#define IOMUX_AON_GPIO_P000_SEL(n)                          (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P000_SEL_MASK                        (0xF << 0)
#define IOMUX_AON_GPIO_P000_SEL_SHIFT                       (0)
#define IOMUX_AON_GPIO_P001_SEL(n)                          (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P001_SEL_MASK                        (0xF << 4)
#define IOMUX_AON_GPIO_P001_SEL_SHIFT                       (4)
#define IOMUX_AON_GPIO_P002_SEL(n)                          (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P002_SEL_MASK                        (0xF << 8)
#define IOMUX_AON_GPIO_P002_SEL_SHIFT                       (8)
#define IOMUX_AON_GPIO_P003_SEL(n)                          (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P003_SEL_MASK                        (0xF << 12)
#define IOMUX_AON_GPIO_P003_SEL_SHIFT                       (12)
#define IOMUX_AON_GPIO_P004_SEL(n)                          (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P004_SEL_MASK                        (0xF << 16)
#define IOMUX_AON_GPIO_P004_SEL_SHIFT                       (16)
#define IOMUX_AON_GPIO_P005_SEL(n)                          (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P005_SEL_MASK                        (0xF << 20)
#define IOMUX_AON_GPIO_P005_SEL_SHIFT                       (20)
#define IOMUX_AON_GPIO_P006_SEL(n)                          (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P006_SEL_MASK                        (0xF << 24)
#define IOMUX_AON_GPIO_P006_SEL_SHIFT                       (24)
#define IOMUX_AON_GPIO_P007_SEL(n)                          (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P007_SEL_MASK                        (0xF << 28)
#define IOMUX_AON_GPIO_P007_SEL_SHIFT                       (28)

// reg_08
#define IOMUX_AON_GPIO_P010_SEL(n)                          (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P010_SEL_MASK                        (0xF << 0)
#define IOMUX_AON_GPIO_P010_SEL_SHIFT                       (0)
#define IOMUX_AON_GPIO_P011_SEL(n)                          (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P011_SEL_MASK                        (0xF << 4)
#define IOMUX_AON_GPIO_P011_SEL_SHIFT                       (4)
#define IOMUX_AON_GPIO_P012_SEL(n)                          (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P012_SEL_MASK                        (0xF << 8)
#define IOMUX_AON_GPIO_P012_SEL_SHIFT                       (8)
#define IOMUX_AON_GPIO_P013_SEL(n)                          (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P013_SEL_MASK                        (0xF << 12)
#define IOMUX_AON_GPIO_P013_SEL_SHIFT                       (12)
#define IOMUX_AON_GPIO_P014_SEL(n)                          (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P014_SEL_MASK                        (0xF << 16)
#define IOMUX_AON_GPIO_P014_SEL_SHIFT                       (16)
#define IOMUX_AON_GPIO_P015_SEL(n)                          (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P015_SEL_MASK                        (0xF << 20)
#define IOMUX_AON_GPIO_P015_SEL_SHIFT                       (20)
#define IOMUX_AON_GPIO_P016_SEL(n)                          (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P016_SEL_MASK                        (0xF << 24)
#define IOMUX_AON_GPIO_P016_SEL_SHIFT                       (24)
#define IOMUX_AON_GPIO_P017_SEL(n)                          (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P017_SEL_MASK                        (0xF << 28)
#define IOMUX_AON_GPIO_P017_SEL_SHIFT                       (28)

// reg_0c
#define IOMUX_AON_GPIO_P020_SEL(n)                          (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P020_SEL_MASK                        (0xF << 0)
#define IOMUX_AON_GPIO_P020_SEL_SHIFT                       (0)
#define IOMUX_AON_GPIO_P021_SEL(n)                          (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P021_SEL_MASK                        (0xF << 4)
#define IOMUX_AON_GPIO_P021_SEL_SHIFT                       (4)
#define IOMUX_AON_GPIO_P022_SEL(n)                          (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P022_SEL_MASK                        (0xF << 8)
#define IOMUX_AON_GPIO_P022_SEL_SHIFT                       (8)
#define IOMUX_AON_GPIO_P023_SEL(n)                          (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P023_SEL_MASK                        (0xF << 12)
#define IOMUX_AON_GPIO_P023_SEL_SHIFT                       (12)
#define IOMUX_AON_GPIO_P024_SEL(n)                          (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P024_SEL_MASK                        (0xF << 16)
#define IOMUX_AON_GPIO_P024_SEL_SHIFT                       (16)
#define IOMUX_AON_GPIO_P025_SEL(n)                          (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P025_SEL_MASK                        (0xF << 20)
#define IOMUX_AON_GPIO_P025_SEL_SHIFT                       (20)
#define IOMUX_AON_GPIO_P026_SEL(n)                          (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P026_SEL_MASK                        (0xF << 24)
#define IOMUX_AON_GPIO_P026_SEL_SHIFT                       (24)
#define IOMUX_AON_GPIO_P027_SEL(n)                          (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P027_SEL_MASK                        (0xF << 28)
#define IOMUX_AON_GPIO_P027_SEL_SHIFT                       (28)

// reg_10
#define IOMUX_AON_GPIO_P030_SEL(n)                          (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P030_SEL_MASK                        (0xF << 0)
#define IOMUX_AON_GPIO_P030_SEL_SHIFT                       (0)
#define IOMUX_AON_GPIO_P031_SEL(n)                          (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P031_SEL_MASK                        (0xF << 4)
#define IOMUX_AON_GPIO_P031_SEL_SHIFT                       (4)
#define IOMUX_AON_GPIO_P032_SEL(n)                          (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P032_SEL_MASK                        (0xF << 8)
#define IOMUX_AON_GPIO_P032_SEL_SHIFT                       (8)
#define IOMUX_AON_GPIO_P033_SEL(n)                          (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P033_SEL_MASK                        (0xF << 12)
#define IOMUX_AON_GPIO_P033_SEL_SHIFT                       (12)
#define IOMUX_AON_GPIO_P034_SEL(n)                          (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P034_SEL_MASK                        (0xF << 16)
#define IOMUX_AON_GPIO_P034_SEL_SHIFT                       (16)
#define IOMUX_AON_GPIO_P035_SEL(n)                          (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P035_SEL_MASK                        (0xF << 20)
#define IOMUX_AON_GPIO_P035_SEL_SHIFT                       (20)
#define IOMUX_AON_GPIO_P036_SEL(n)                          (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P036_SEL_MASK                        (0xF << 24)
#define IOMUX_AON_GPIO_P036_SEL_SHIFT                       (24)
#define IOMUX_AON_GPIO_P037_SEL(n)                          (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P037_SEL_MASK                        (0xF << 28)
#define IOMUX_AON_GPIO_P037_SEL_SHIFT                       (28)

// reg_14
#define IOMUX_AON_GPIO_P040_SEL(n)                          (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P040_SEL_MASK                        (0xF << 0)
#define IOMUX_AON_GPIO_P040_SEL_SHIFT                       (0)
#define IOMUX_AON_GPIO_P041_SEL(n)                          (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P041_SEL_MASK                        (0xF << 4)
#define IOMUX_AON_GPIO_P041_SEL_SHIFT                       (4)
#define IOMUX_AON_GPIO_P042_SEL(n)                          (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P042_SEL_MASK                        (0xF << 8)
#define IOMUX_AON_GPIO_P042_SEL_SHIFT                       (8)
#define IOMUX_AON_GPIO_P043_SEL(n)                          (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P043_SEL_MASK                        (0xF << 12)
#define IOMUX_AON_GPIO_P043_SEL_SHIFT                       (12)
#define IOMUX_AON_GPIO_P044_SEL(n)                          (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P044_SEL_MASK                        (0xF << 16)
#define IOMUX_AON_GPIO_P044_SEL_SHIFT                       (16)
#define IOMUX_AON_GPIO_P045_SEL(n)                          (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P045_SEL_MASK                        (0xF << 20)
#define IOMUX_AON_GPIO_P045_SEL_SHIFT                       (20)
#define IOMUX_AON_GPIO_P046_SEL(n)                          (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P046_SEL_MASK                        (0xF << 24)
#define IOMUX_AON_GPIO_P046_SEL_SHIFT                       (24)
#define IOMUX_AON_GPIO_P047_SEL(n)                          (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P047_SEL_MASK                        (0xF << 28)
#define IOMUX_AON_GPIO_P047_SEL_SHIFT                       (28)

// reg_18
#define IOMUX_AON_GPIO_P050_SEL(n)                          (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P050_SEL_MASK                        (0xF << 0)
#define IOMUX_AON_GPIO_P050_SEL_SHIFT                       (0)
#define IOMUX_AON_GPIO_P051_SEL(n)                          (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P051_SEL_MASK                        (0xF << 4)
#define IOMUX_AON_GPIO_P051_SEL_SHIFT                       (4)
#define IOMUX_AON_GPIO_P052_SEL(n)                          (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P052_SEL_MASK                        (0xF << 8)
#define IOMUX_AON_GPIO_P052_SEL_SHIFT                       (8)
#define IOMUX_AON_GPIO_P053_SEL(n)                          (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P053_SEL_MASK                        (0xF << 12)
#define IOMUX_AON_GPIO_P053_SEL_SHIFT                       (12)
#define IOMUX_AON_GPIO_P054_SEL(n)                          (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P054_SEL_MASK                        (0xF << 16)
#define IOMUX_AON_GPIO_P054_SEL_SHIFT                       (16)
#define IOMUX_AON_GPIO_P055_SEL(n)                          (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P055_SEL_MASK                        (0xF << 20)
#define IOMUX_AON_GPIO_P055_SEL_SHIFT                       (20)
#define IOMUX_AON_GPIO_P056_SEL(n)                          (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P056_SEL_MASK                        (0xF << 24)
#define IOMUX_AON_GPIO_P056_SEL_SHIFT                       (24)
#define IOMUX_AON_GPIO_P057_SEL(n)                          (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P057_SEL_MASK                        (0xF << 28)
#define IOMUX_AON_GPIO_P057_SEL_SHIFT                       (28)

// reg_1c
#define IOMUX_AON_GPIO_P060_SEL(n)                          (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P060_SEL_MASK                        (0xF << 0)
#define IOMUX_AON_GPIO_P060_SEL_SHIFT                       (0)
#define IOMUX_AON_GPIO_P061_SEL(n)                          (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P061_SEL_MASK                        (0xF << 4)
#define IOMUX_AON_GPIO_P061_SEL_SHIFT                       (4)
#define IOMUX_AON_GPIO_P062_SEL(n)                          (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P062_SEL_MASK                        (0xF << 8)
#define IOMUX_AON_GPIO_P062_SEL_SHIFT                       (8)
#define IOMUX_AON_GPIO_P063_SEL(n)                          (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P063_SEL_MASK                        (0xF << 12)
#define IOMUX_AON_GPIO_P063_SEL_SHIFT                       (12)
#define IOMUX_AON_GPIO_P064_SEL(n)                          (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P064_SEL_MASK                        (0xF << 16)
#define IOMUX_AON_GPIO_P064_SEL_SHIFT                       (16)
#define IOMUX_AON_GPIO_P065_SEL(n)                          (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P065_SEL_MASK                        (0xF << 20)
#define IOMUX_AON_GPIO_P065_SEL_SHIFT                       (20)
#define IOMUX_AON_GPIO_P066_SEL(n)                          (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P066_SEL_MASK                        (0xF << 24)
#define IOMUX_AON_GPIO_P066_SEL_SHIFT                       (24)
#define IOMUX_AON_GPIO_P067_SEL(n)                          (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P067_SEL_MASK                        (0xF << 28)
#define IOMUX_AON_GPIO_P067_SEL_SHIFT                       (28)

// reg_20
#define IOMUX_AON_GPIO_P070_SEL(n)                          (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P070_SEL_MASK                        (0xF << 0)
#define IOMUX_AON_GPIO_P070_SEL_SHIFT                       (0)
#define IOMUX_AON_GPIO_P071_SEL(n)                          (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P071_SEL_MASK                        (0xF << 4)
#define IOMUX_AON_GPIO_P071_SEL_SHIFT                       (4)
#define IOMUX_AON_GPIO_P072_SEL(n)                          (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P072_SEL_MASK                        (0xF << 8)
#define IOMUX_AON_GPIO_P072_SEL_SHIFT                       (8)
#define IOMUX_AON_GPIO_P073_SEL(n)                          (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P073_SEL_MASK                        (0xF << 12)
#define IOMUX_AON_GPIO_P073_SEL_SHIFT                       (12)
#define IOMUX_AON_GPIO_P074_SEL(n)                          (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P074_SEL_MASK                        (0xF << 16)
#define IOMUX_AON_GPIO_P074_SEL_SHIFT                       (16)
#define IOMUX_AON_GPIO_P075_SEL(n)                          (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P075_SEL_MASK                        (0xF << 20)
#define IOMUX_AON_GPIO_P075_SEL_SHIFT                       (20)
#define IOMUX_AON_GPIO_P076_SEL(n)                          (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P076_SEL_MASK                        (0xF << 24)
#define IOMUX_AON_GPIO_P076_SEL_SHIFT                       (24)
#define IOMUX_AON_GPIO_P077_SEL(n)                          (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P077_SEL_MASK                        (0xF << 28)
#define IOMUX_AON_GPIO_P077_SEL_SHIFT                       (28)

// reg_28
#define IOMUX_AON_MCUIO_DB_ACTIVE0(n)                       (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_MCUIO_DB_ACTIVE0_MASK                     (0xFFFFFFFF << 0)
#define IOMUX_AON_MCUIO_DB_ACTIVE0_SHIFT                    (0)

// reg_2c
#define IOMUX_AON_MCUIO_DB_ACTIVE1(n)                       (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_MCUIO_DB_ACTIVE1_MASK                     (0xFFFFFFFF << 0)
#define IOMUX_AON_MCUIO_DB_ACTIVE1_SHIFT                    (0)

// reg_3c
#define IOMUX_AON_MCUIO_DB_VALUE(n)                         (((n) & 0xFF) << 0)
#define IOMUX_AON_MCUIO_DB_VALUE_MASK                       (0xFF << 0)
#define IOMUX_AON_MCUIO_DB_VALUE_SHIFT                      (0)

// reg_48
#define IOMUX_AON_GPIO_I2C_MODE                             (1 << 0)
#define IOMUX_AON_I2C0_M_SEL_GPIO                           (1 << 1)
#define IOMUX_AON_BT_RXTX_SW_EN                             (1 << 2)
#define IOMUX_AON_CFG_CODEC_TRIG_SEL(n)                     (((n) & 0x7) << 3)
#define IOMUX_AON_CFG_CODEC_TRIG_SEL_MASK                   (0x7 << 3)
#define IOMUX_AON_CFG_CODEC_TRIG_SEL_SHIFT                  (3)
#define IOMUX_AON_CFG_CODEC_TRIG_POL                        (1 << 6)
#define IOMUX_AON_SPI_INTR_RESETN                           (1 << 7)
#define IOMUX_AON_SPI_INTR_MASK                             (1 << 8)
#define IOMUX_AON_GPIO_P2_RPU_SEL                           (1 << 9)
#define IOMUX_AON_PPS_GPIO_IN_SEL(n)                        (((n) & 0x7) << 10)
#define IOMUX_AON_PPS_GPIO_IN_SEL_MASK                      (0x7 << 10)
#define IOMUX_AON_PPS_GPIO_IN_SEL_SHIFT                     (10)

// reg_50
#define IOMUX_AON_GPIO_P00_DRV0_SEL(n)                      (((n) & 0x3) << 0)
#define IOMUX_AON_GPIO_P00_DRV0_SEL_MASK                    (0x3 << 0)
#define IOMUX_AON_GPIO_P00_DRV0_SEL_SHIFT                   (0)
#define IOMUX_AON_GPIO_P00_DRV1_SEL(n)                      (((n) & 0x3) << 2)
#define IOMUX_AON_GPIO_P00_DRV1_SEL_MASK                    (0x3 << 2)
#define IOMUX_AON_GPIO_P00_DRV1_SEL_SHIFT                   (2)
#define IOMUX_AON_GPIO_P00_DRV2_SEL(n)                      (((n) & 0x3) << 4)
#define IOMUX_AON_GPIO_P00_DRV2_SEL_MASK                    (0x3 << 4)
#define IOMUX_AON_GPIO_P00_DRV2_SEL_SHIFT                   (4)
#define IOMUX_AON_GPIO_P00_DRV3_SEL(n)                      (((n) & 0x3) << 6)
#define IOMUX_AON_GPIO_P00_DRV3_SEL_MASK                    (0x3 << 6)
#define IOMUX_AON_GPIO_P00_DRV3_SEL_SHIFT                   (6)
#define IOMUX_AON_GPIO_P00_DRV4_SEL(n)                      (((n) & 0x3) << 8)
#define IOMUX_AON_GPIO_P00_DRV4_SEL_MASK                    (0x3 << 8)
#define IOMUX_AON_GPIO_P00_DRV4_SEL_SHIFT                   (8)
#define IOMUX_AON_GPIO_P00_DRV5_SEL(n)                      (((n) & 0x3) << 10)
#define IOMUX_AON_GPIO_P00_DRV5_SEL_MASK                    (0x3 << 10)
#define IOMUX_AON_GPIO_P00_DRV5_SEL_SHIFT                   (10)
#define IOMUX_AON_GPIO_P00_DRV6_SEL(n)                      (((n) & 0x3) << 12)
#define IOMUX_AON_GPIO_P00_DRV6_SEL_MASK                    (0x3 << 12)
#define IOMUX_AON_GPIO_P00_DRV6_SEL_SHIFT                   (12)
#define IOMUX_AON_GPIO_P00_DRV7_SEL(n)                      (((n) & 0x3) << 14)
#define IOMUX_AON_GPIO_P00_DRV7_SEL_MASK                    (0x3 << 14)
#define IOMUX_AON_GPIO_P00_DRV7_SEL_SHIFT                   (14)
#define IOMUX_AON_GPIO_P01_DRV0_SEL(n)                      (((n) & 0x3) << 16)
#define IOMUX_AON_GPIO_P01_DRV0_SEL_MASK                    (0x3 << 16)
#define IOMUX_AON_GPIO_P01_DRV0_SEL_SHIFT                   (16)
#define IOMUX_AON_GPIO_P01_DRV1_SEL(n)                      (((n) & 0x3) << 18)
#define IOMUX_AON_GPIO_P01_DRV1_SEL_MASK                    (0x3 << 18)
#define IOMUX_AON_GPIO_P01_DRV1_SEL_SHIFT                   (18)
#define IOMUX_AON_GPIO_P01_DRV2_SEL(n)                      (((n) & 0x3) << 20)
#define IOMUX_AON_GPIO_P01_DRV2_SEL_MASK                    (0x3 << 20)
#define IOMUX_AON_GPIO_P01_DRV2_SEL_SHIFT                   (20)
#define IOMUX_AON_GPIO_P01_DRV3_SEL(n)                      (((n) & 0x3) << 22)
#define IOMUX_AON_GPIO_P01_DRV3_SEL_MASK                    (0x3 << 22)
#define IOMUX_AON_GPIO_P01_DRV3_SEL_SHIFT                   (22)
#define IOMUX_AON_GPIO_P01_DRV4_SEL(n)                      (((n) & 0x3) << 24)
#define IOMUX_AON_GPIO_P01_DRV4_SEL_MASK                    (0x3 << 24)
#define IOMUX_AON_GPIO_P01_DRV4_SEL_SHIFT                   (24)
#define IOMUX_AON_GPIO_P01_DRV5_SEL(n)                      (((n) & 0x3) << 26)
#define IOMUX_AON_GPIO_P01_DRV5_SEL_MASK                    (0x3 << 26)
#define IOMUX_AON_GPIO_P01_DRV5_SEL_SHIFT                   (26)
#define IOMUX_AON_GPIO_P01_DRV6_SEL(n)                      (((n) & 0x3) << 28)
#define IOMUX_AON_GPIO_P01_DRV6_SEL_MASK                    (0x3 << 28)
#define IOMUX_AON_GPIO_P01_DRV6_SEL_SHIFT                   (28)
#define IOMUX_AON_GPIO_P01_DRV7_SEL(n)                      (((n) & 0x3) << 30)
#define IOMUX_AON_GPIO_P01_DRV7_SEL_MASK                    (0x3 << 30)
#define IOMUX_AON_GPIO_P01_DRV7_SEL_SHIFT                   (30)

// reg_54
#define IOMUX_AON_GPIO_P02_DRV0_SEL(n)                      (((n) & 0x3) << 0)
#define IOMUX_AON_GPIO_P02_DRV0_SEL_MASK                    (0x3 << 0)
#define IOMUX_AON_GPIO_P02_DRV0_SEL_SHIFT                   (0)
#define IOMUX_AON_GPIO_P02_DRV1_SEL(n)                      (((n) & 0x3) << 2)
#define IOMUX_AON_GPIO_P02_DRV1_SEL_MASK                    (0x3 << 2)
#define IOMUX_AON_GPIO_P02_DRV1_SEL_SHIFT                   (2)
#define IOMUX_AON_GPIO_P02_DRV2_SEL(n)                      (((n) & 0x3) << 4)
#define IOMUX_AON_GPIO_P02_DRV2_SEL_MASK                    (0x3 << 4)
#define IOMUX_AON_GPIO_P02_DRV2_SEL_SHIFT                   (4)
#define IOMUX_AON_GPIO_P02_DRV3_SEL(n)                      (((n) & 0x3) << 6)
#define IOMUX_AON_GPIO_P02_DRV3_SEL_MASK                    (0x3 << 6)
#define IOMUX_AON_GPIO_P02_DRV3_SEL_SHIFT                   (6)
#define IOMUX_AON_GPIO_P02_DRV4_SEL(n)                      (((n) & 0x3) << 8)
#define IOMUX_AON_GPIO_P02_DRV4_SEL_MASK                    (0x3 << 8)
#define IOMUX_AON_GPIO_P02_DRV4_SEL_SHIFT                   (8)
#define IOMUX_AON_GPIO_P02_DRV5_SEL(n)                      (((n) & 0x3) << 10)
#define IOMUX_AON_GPIO_P02_DRV5_SEL_MASK                    (0x3 << 10)
#define IOMUX_AON_GPIO_P02_DRV5_SEL_SHIFT                   (10)
#define IOMUX_AON_GPIO_P02_DRV6_SEL(n)                      (((n) & 0x3) << 12)
#define IOMUX_AON_GPIO_P02_DRV6_SEL_MASK                    (0x3 << 12)
#define IOMUX_AON_GPIO_P02_DRV6_SEL_SHIFT                   (12)
#define IOMUX_AON_GPIO_P02_DRV7_SEL(n)                      (((n) & 0x3) << 14)
#define IOMUX_AON_GPIO_P02_DRV7_SEL_MASK                    (0x3 << 14)
#define IOMUX_AON_GPIO_P02_DRV7_SEL_SHIFT                   (14)
#define IOMUX_AON_GPIO_P03_DRV0_SEL(n)                      (((n) & 0x3) << 16)
#define IOMUX_AON_GPIO_P03_DRV0_SEL_MASK                    (0x3 << 16)
#define IOMUX_AON_GPIO_P03_DRV0_SEL_SHIFT                   (16)
#define IOMUX_AON_GPIO_P03_DRV1_SEL(n)                      (((n) & 0x3) << 18)
#define IOMUX_AON_GPIO_P03_DRV1_SEL_MASK                    (0x3 << 18)
#define IOMUX_AON_GPIO_P03_DRV1_SEL_SHIFT                   (18)
#define IOMUX_AON_GPIO_P03_DRV2_SEL(n)                      (((n) & 0x3) << 20)
#define IOMUX_AON_GPIO_P03_DRV2_SEL_MASK                    (0x3 << 20)
#define IOMUX_AON_GPIO_P03_DRV2_SEL_SHIFT                   (20)
#define IOMUX_AON_GPIO_P03_DRV3_SEL(n)                      (((n) & 0x3) << 22)
#define IOMUX_AON_GPIO_P03_DRV3_SEL_MASK                    (0x3 << 22)
#define IOMUX_AON_GPIO_P03_DRV3_SEL_SHIFT                   (22)
#define IOMUX_AON_GPIO_P03_DRV4_SEL(n)                      (((n) & 0x3) << 24)
#define IOMUX_AON_GPIO_P03_DRV4_SEL_MASK                    (0x3 << 24)
#define IOMUX_AON_GPIO_P03_DRV4_SEL_SHIFT                   (24)
#define IOMUX_AON_GPIO_P03_DRV5_SEL(n)                      (((n) & 0x3) << 26)
#define IOMUX_AON_GPIO_P03_DRV5_SEL_MASK                    (0x3 << 26)
#define IOMUX_AON_GPIO_P03_DRV5_SEL_SHIFT                   (26)
#define IOMUX_AON_GPIO_P03_DRV6_SEL(n)                      (((n) & 0x3) << 28)
#define IOMUX_AON_GPIO_P03_DRV6_SEL_MASK                    (0x3 << 28)
#define IOMUX_AON_GPIO_P03_DRV6_SEL_SHIFT                   (28)
#define IOMUX_AON_GPIO_P03_DRV7_SEL(n)                      (((n) & 0x3) << 30)
#define IOMUX_AON_GPIO_P03_DRV7_SEL_MASK                    (0x3 << 30)
#define IOMUX_AON_GPIO_P03_DRV7_SEL_SHIFT                   (30)

// reg_58
#define IOMUX_AON_GPIO_P04_DRV0_SEL(n)                      (((n) & 0x3) << 0)
#define IOMUX_AON_GPIO_P04_DRV0_SEL_MASK                    (0x3 << 0)
#define IOMUX_AON_GPIO_P04_DRV0_SEL_SHIFT                   (0)
#define IOMUX_AON_GPIO_P04_DRV1_SEL(n)                      (((n) & 0x3) << 2)
#define IOMUX_AON_GPIO_P04_DRV1_SEL_MASK                    (0x3 << 2)
#define IOMUX_AON_GPIO_P04_DRV1_SEL_SHIFT                   (2)
#define IOMUX_AON_GPIO_P04_DRV2_SEL(n)                      (((n) & 0x3) << 4)
#define IOMUX_AON_GPIO_P04_DRV2_SEL_MASK                    (0x3 << 4)
#define IOMUX_AON_GPIO_P04_DRV2_SEL_SHIFT                   (4)
#define IOMUX_AON_GPIO_P04_DRV3_SEL(n)                      (((n) & 0x3) << 6)
#define IOMUX_AON_GPIO_P04_DRV3_SEL_MASK                    (0x3 << 6)
#define IOMUX_AON_GPIO_P04_DRV3_SEL_SHIFT                   (6)
#define IOMUX_AON_GPIO_P04_DRV4_SEL(n)                      (((n) & 0x3) << 8)
#define IOMUX_AON_GPIO_P04_DRV4_SEL_MASK                    (0x3 << 8)
#define IOMUX_AON_GPIO_P04_DRV4_SEL_SHIFT                   (8)
#define IOMUX_AON_GPIO_P04_DRV5_SEL(n)                      (((n) & 0x3) << 10)
#define IOMUX_AON_GPIO_P04_DRV5_SEL_MASK                    (0x3 << 10)
#define IOMUX_AON_GPIO_P04_DRV5_SEL_SHIFT                   (10)
#define IOMUX_AON_GPIO_P04_DRV6_SEL(n)                      (((n) & 0x3) << 12)
#define IOMUX_AON_GPIO_P04_DRV6_SEL_MASK                    (0x3 << 12)
#define IOMUX_AON_GPIO_P04_DRV6_SEL_SHIFT                   (12)
#define IOMUX_AON_GPIO_P04_DRV7_SEL(n)                      (((n) & 0x3) << 14)
#define IOMUX_AON_GPIO_P04_DRV7_SEL_MASK                    (0x3 << 14)
#define IOMUX_AON_GPIO_P04_DRV7_SEL_SHIFT                   (14)
#define IOMUX_AON_GPIO_P05_DRV0_SEL(n)                      (((n) & 0x3) << 16)
#define IOMUX_AON_GPIO_P05_DRV0_SEL_MASK                    (0x3 << 16)
#define IOMUX_AON_GPIO_P05_DRV0_SEL_SHIFT                   (16)
#define IOMUX_AON_GPIO_P05_DRV1_SEL(n)                      (((n) & 0x3) << 18)
#define IOMUX_AON_GPIO_P05_DRV1_SEL_MASK                    (0x3 << 18)
#define IOMUX_AON_GPIO_P05_DRV1_SEL_SHIFT                   (18)
#define IOMUX_AON_GPIO_P05_DRV2_SEL(n)                      (((n) & 0x3) << 20)
#define IOMUX_AON_GPIO_P05_DRV2_SEL_MASK                    (0x3 << 20)
#define IOMUX_AON_GPIO_P05_DRV2_SEL_SHIFT                   (20)
#define IOMUX_AON_GPIO_P05_DRV3_SEL(n)                      (((n) & 0x3) << 22)
#define IOMUX_AON_GPIO_P05_DRV3_SEL_MASK                    (0x3 << 22)
#define IOMUX_AON_GPIO_P05_DRV3_SEL_SHIFT                   (22)
#define IOMUX_AON_GPIO_P05_DRV4_SEL(n)                      (((n) & 0x3) << 24)
#define IOMUX_AON_GPIO_P05_DRV4_SEL_MASK                    (0x3 << 24)
#define IOMUX_AON_GPIO_P05_DRV4_SEL_SHIFT                   (24)
#define IOMUX_AON_GPIO_P05_DRV5_SEL(n)                      (((n) & 0x3) << 26)
#define IOMUX_AON_GPIO_P05_DRV5_SEL_MASK                    (0x3 << 26)
#define IOMUX_AON_GPIO_P05_DRV5_SEL_SHIFT                   (26)
#define IOMUX_AON_GPIO_P05_DRV6_SEL(n)                      (((n) & 0x3) << 28)
#define IOMUX_AON_GPIO_P05_DRV6_SEL_MASK                    (0x3 << 28)
#define IOMUX_AON_GPIO_P05_DRV6_SEL_SHIFT                   (28)
#define IOMUX_AON_GPIO_P05_DRV7_SEL(n)                      (((n) & 0x3) << 30)
#define IOMUX_AON_GPIO_P05_DRV7_SEL_MASK                    (0x3 << 30)
#define IOMUX_AON_GPIO_P05_DRV7_SEL_SHIFT                   (30)

// reg_5c
#define IOMUX_AON_GPIO_P06_DRV0_SEL(n)                      (((n) & 0x3) << 0)
#define IOMUX_AON_GPIO_P06_DRV0_SEL_MASK                    (0x3 << 0)
#define IOMUX_AON_GPIO_P06_DRV0_SEL_SHIFT                   (0)
#define IOMUX_AON_GPIO_P06_DRV1_SEL(n)                      (((n) & 0x3) << 2)
#define IOMUX_AON_GPIO_P06_DRV1_SEL_MASK                    (0x3 << 2)
#define IOMUX_AON_GPIO_P06_DRV1_SEL_SHIFT                   (2)
#define IOMUX_AON_GPIO_P06_DRV2_SEL(n)                      (((n) & 0x3) << 4)
#define IOMUX_AON_GPIO_P06_DRV2_SEL_MASK                    (0x3 << 4)
#define IOMUX_AON_GPIO_P06_DRV2_SEL_SHIFT                   (4)
#define IOMUX_AON_GPIO_P06_DRV3_SEL(n)                      (((n) & 0x3) << 6)
#define IOMUX_AON_GPIO_P06_DRV3_SEL_MASK                    (0x3 << 6)
#define IOMUX_AON_GPIO_P06_DRV3_SEL_SHIFT                   (6)
#define IOMUX_AON_GPIO_P06_DRV4_SEL(n)                      (((n) & 0x3) << 8)
#define IOMUX_AON_GPIO_P06_DRV4_SEL_MASK                    (0x3 << 8)
#define IOMUX_AON_GPIO_P06_DRV4_SEL_SHIFT                   (8)
#define IOMUX_AON_GPIO_P06_DRV5_SEL(n)                      (((n) & 0x3) << 10)
#define IOMUX_AON_GPIO_P06_DRV5_SEL_MASK                    (0x3 << 10)
#define IOMUX_AON_GPIO_P06_DRV5_SEL_SHIFT                   (10)
#define IOMUX_AON_GPIO_P06_DRV6_SEL(n)                      (((n) & 0x3) << 12)
#define IOMUX_AON_GPIO_P06_DRV6_SEL_MASK                    (0x3 << 12)
#define IOMUX_AON_GPIO_P06_DRV6_SEL_SHIFT                   (12)
#define IOMUX_AON_GPIO_P06_DRV7_SEL(n)                      (((n) & 0x3) << 14)
#define IOMUX_AON_GPIO_P06_DRV7_SEL_MASK                    (0x3 << 14)
#define IOMUX_AON_GPIO_P06_DRV7_SEL_SHIFT                   (14)
#define IOMUX_AON_GPIO_P07_DRV0_SEL(n)                      (((n) & 0x3) << 16)
#define IOMUX_AON_GPIO_P07_DRV0_SEL_MASK                    (0x3 << 16)
#define IOMUX_AON_GPIO_P07_DRV0_SEL_SHIFT                   (16)
#define IOMUX_AON_GPIO_P07_DRV1_SEL(n)                      (((n) & 0x3) << 18)
#define IOMUX_AON_GPIO_P07_DRV1_SEL_MASK                    (0x3 << 18)
#define IOMUX_AON_GPIO_P07_DRV1_SEL_SHIFT                   (18)
#define IOMUX_AON_GPIO_P07_DRV2_SEL(n)                      (((n) & 0x3) << 20)
#define IOMUX_AON_GPIO_P07_DRV2_SEL_MASK                    (0x3 << 20)
#define IOMUX_AON_GPIO_P07_DRV2_SEL_SHIFT                   (20)
#define IOMUX_AON_GPIO_P07_DRV3_SEL(n)                      (((n) & 0x3) << 22)
#define IOMUX_AON_GPIO_P07_DRV3_SEL_MASK                    (0x3 << 22)
#define IOMUX_AON_GPIO_P07_DRV3_SEL_SHIFT                   (22)
#define IOMUX_AON_GPIO_P07_DRV4_SEL(n)                      (((n) & 0x3) << 24)
#define IOMUX_AON_GPIO_P07_DRV4_SEL_MASK                    (0x3 << 24)
#define IOMUX_AON_GPIO_P07_DRV4_SEL_SHIFT                   (24)
#define IOMUX_AON_GPIO_P07_DRV5_SEL(n)                      (((n) & 0x3) << 26)
#define IOMUX_AON_GPIO_P07_DRV5_SEL_MASK                    (0x3 << 26)
#define IOMUX_AON_GPIO_P07_DRV5_SEL_SHIFT                   (26)
#define IOMUX_AON_GPIO_P07_DRV6_SEL(n)                      (((n) & 0x3) << 28)
#define IOMUX_AON_GPIO_P07_DRV6_SEL_MASK                    (0x3 << 28)
#define IOMUX_AON_GPIO_P07_DRV6_SEL_SHIFT                   (28)
#define IOMUX_AON_GPIO_P07_DRV7_SEL(n)                      (((n) & 0x3) << 30)
#define IOMUX_AON_GPIO_P07_DRV7_SEL_MASK                    (0x3 << 30)
#define IOMUX_AON_GPIO_P07_DRV7_SEL_SHIFT                   (30)

// reg_64
#define IOMUX_AON_R_GPIO_P00_PU(n)                          (((n) & 0xFF) << 0)
#define IOMUX_AON_R_GPIO_P00_PU_MASK                        (0xFF << 0)
#define IOMUX_AON_R_GPIO_P00_PU_SHIFT                       (0)
#define IOMUX_AON_R_GPIO_P01_PU(n)                          (((n) & 0xFF) << 8)
#define IOMUX_AON_R_GPIO_P01_PU_MASK                        (0xFF << 8)
#define IOMUX_AON_R_GPIO_P01_PU_SHIFT                       (8)
#define IOMUX_AON_R_GPIO_P02_PU(n)                          (((n) & 0xFF) << 16)
#define IOMUX_AON_R_GPIO_P02_PU_MASK                        (0xFF << 16)
#define IOMUX_AON_R_GPIO_P02_PU_SHIFT                       (16)
#define IOMUX_AON_R_GPIO_P03_PU(n)                          (((n) & 0xFF) << 24)
#define IOMUX_AON_R_GPIO_P03_PU_MASK                        (0xFF << 24)
#define IOMUX_AON_R_GPIO_P03_PU_SHIFT                       (24)

// reg_68
#define IOMUX_AON_R_GPIO_P04_PU(n)                          (((n) & 0xFF) << 0)
#define IOMUX_AON_R_GPIO_P04_PU_MASK                        (0xFF << 0)
#define IOMUX_AON_R_GPIO_P04_PU_SHIFT                       (0)
#define IOMUX_AON_R_GPIO_P05_PU(n)                          (((n) & 0xFF) << 8)
#define IOMUX_AON_R_GPIO_P05_PU_MASK                        (0xFF << 8)
#define IOMUX_AON_R_GPIO_P05_PU_SHIFT                       (8)
#define IOMUX_AON_R_GPIO_P06_PU(n)                          (((n) & 0xFF) << 16)
#define IOMUX_AON_R_GPIO_P06_PU_MASK                        (0xFF << 16)
#define IOMUX_AON_R_GPIO_P06_PU_SHIFT                       (16)
#define IOMUX_AON_R_GPIO_P07_PU(n)                          (((n) & 0xFF) << 24)
#define IOMUX_AON_R_GPIO_P07_PU_MASK                        (0xFF << 24)
#define IOMUX_AON_R_GPIO_P07_PU_SHIFT                       (24)

// reg_6c
#define IOMUX_AON_R_GPIO_P00_PD(n)                          (((n) & 0xFF) << 0)
#define IOMUX_AON_R_GPIO_P00_PD_MASK                        (0xFF << 0)
#define IOMUX_AON_R_GPIO_P00_PD_SHIFT                       (0)
#define IOMUX_AON_R_GPIO_P01_PD(n)                          (((n) & 0xFF) << 8)
#define IOMUX_AON_R_GPIO_P01_PD_MASK                        (0xFF << 8)
#define IOMUX_AON_R_GPIO_P01_PD_SHIFT                       (8)
#define IOMUX_AON_R_GPIO_P02_PD(n)                          (((n) & 0xFF) << 16)
#define IOMUX_AON_R_GPIO_P02_PD_MASK                        (0xFF << 16)
#define IOMUX_AON_R_GPIO_P02_PD_SHIFT                       (16)
#define IOMUX_AON_R_GPIO_P03_PD(n)                          (((n) & 0xFF) << 24)
#define IOMUX_AON_R_GPIO_P03_PD_MASK                        (0xFF << 24)
#define IOMUX_AON_R_GPIO_P03_PD_SHIFT                       (24)

// reg_70
#define IOMUX_AON_R_GPIO_P04_PD(n)                          (((n) & 0xFF) << 0)
#define IOMUX_AON_R_GPIO_P04_PD_MASK                        (0xFF << 0)
#define IOMUX_AON_R_GPIO_P04_PD_SHIFT                       (0)
#define IOMUX_AON_R_GPIO_P05_PD(n)                          (((n) & 0xFF) << 8)
#define IOMUX_AON_R_GPIO_P05_PD_MASK                        (0xFF << 8)
#define IOMUX_AON_R_GPIO_P05_PD_SHIFT                       (8)
#define IOMUX_AON_R_GPIO_P06_PD(n)                          (((n) & 0xFF) << 16)
#define IOMUX_AON_R_GPIO_P06_PD_MASK                        (0xFF << 16)
#define IOMUX_AON_R_GPIO_P06_PD_SHIFT                       (16)
#define IOMUX_AON_R_GPIO_P07_PD(n)                          (((n) & 0xFF) << 24)
#define IOMUX_AON_R_GPIO_P07_PD_MASK                        (0xFF << 24)
#define IOMUX_AON_R_GPIO_P07_PD_SHIFT                       (24)

// reg_88
#define IOMUX_AON_AGPIO_EN0(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_AGPIO_EN0_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_AON_AGPIO_EN0_SHIFT                           (0)

// reg_8c
#define IOMUX_AON_AGPIO_EN1(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_AGPIO_EN1_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_AON_AGPIO_EN1_SHIFT                           (0)

// reg_9c
#define IOMUX_AON_SPI0_WM3_SYS                              (1 << 0)
#define IOMUX_AON_SPI1_WM3_SYS                              (1 << 1)
#define IOMUX_AON_SPI2_WM3_SYS                              (1 << 2)
#define IOMUX_AON_SEL_SPI0_SLAVE_SYS                        (1 << 3)
#define IOMUX_AON_SEL_SPI1_SLAVE_SYS                        (1 << 4)
#define IOMUX_AON_SEL_SPI2_SLAVE_SYS                        (1 << 5)
#define IOMUX_AON_SEL_QSPI_SLAVE_SYS                        (1 << 6)
#define IOMUX_AON_SEL_SPI0_SI1_MUX_SI0_SYS                  (1 << 7)
#define IOMUX_AON_SEL_SPI1_SI1_MUX_SI0_SYS                  (1 << 8)
#define IOMUX_AON_SEL_SPI2_SI1_MUX_SI0_SYS                  (1 << 9)
#define IOMUX_AON_UART0_HALFN_SYS                           (1 << 10)
#define IOMUX_AON_UART1_HALFN_SYS                           (1 << 11)
#define IOMUX_AON_UART2_HALFN_SYS                           (1 << 12)
#define IOMUX_AON_UART3_HALFN_SYS                           (1 << 13)
#define IOMUX_AON_UART4_HALFN_SYS                           (1 << 14)
#define IOMUX_AON_QSPI_0_WM3_SYS                            (1 << 15)
#define IOMUX_AON_QSPI_1_WM3_SYS                            (1 << 16)
#define IOMUX_AON_QSPI_2_WM3_SYS                            (1 << 17)
#define IOMUX_AON_QSPI_3_WM3_SYS                            (1 << 18)

// reg_a0
#define IOMUX_AON_CFG_EN_CLK_REQIN                          (1 << 0)
#define IOMUX_AON_CFG_POL_CLK_REQIN                         (1 << 1)
#define IOMUX_AON_CFG_EN_CLK_REQOUT                         (1 << 2)
#define IOMUX_AON_CFG_POL_CLK_REQOUT                        (1 << 3)

// reg_a8
#define IOMUX_AON_UART0_HALFN_BTC                           (1 << 0)
#define IOMUX_AON_UART_HALFN_WCI_BTC                        (1 << 1)
#define IOMUX_AON_UART0_HALFN_WF                            (1 << 2)
#define IOMUX_AON_UART_HALFN_WCI_WF                         (1 << 3)

// reg_ac
#define IOMUX_AON_ANA_TEST_DIR(n)                           (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_ANA_TEST_DIR_MASK                         (0xFFFFFFFF << 0)
#define IOMUX_AON_ANA_TEST_DIR_SHIFT                        (0)

// reg_b0
#define IOMUX_AON_ANA_TEST_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_ANA_TEST_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_ANA_TEST_SEL_SHIFT                        (0)

// reg_b4
#define IOMUX_AON_RESERVED1(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_RESERVED1_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_AON_RESERVED1_SHIFT                           (0)

// reg_b8
#define IOMUX_AON_RESERVED2(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_RESERVED2_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_AON_RESERVED2_SHIFT                           (0)

#endif

