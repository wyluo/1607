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
#ifndef __REG_AONIOMUX_BEST1605_H_
#define __REG_AONIOMUX_BEST1605_H_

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
    __IO uint32_t REG_0BC;
    __IO uint32_t REG_0C0;
    __IO uint32_t REG_0C4;
    __IO uint32_t REG_0C8;
    __IO uint32_t REG_0CC;
    __IO uint32_t REG_0D0;
};

// reg_00
#define IOMUX_AON_32_H00001605(n)                           (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_32_H00001605_MASK                         (0xFFFFFFFF << 0)
#define IOMUX_AON_32_H00001605_SHIFT                        (0)

// reg_04
#define IOMUX_AON_GPIO_P00_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P00_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_GPIO_P00_SEL_SHIFT                        (0)
#define IOMUX_AON_GPIO_P01_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P01_SEL_MASK                         (0xF << 4)
#define IOMUX_AON_GPIO_P01_SEL_SHIFT                        (4)
#define IOMUX_AON_GPIO_P02_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P02_SEL_MASK                         (0xF << 8)
#define IOMUX_AON_GPIO_P02_SEL_SHIFT                        (8)
#define IOMUX_AON_GPIO_P03_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P03_SEL_MASK                         (0xF << 12)
#define IOMUX_AON_GPIO_P03_SEL_SHIFT                        (12)
#define IOMUX_AON_GPIO_P04_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P04_SEL_MASK                         (0xF << 16)
#define IOMUX_AON_GPIO_P04_SEL_SHIFT                        (16)
#define IOMUX_AON_GPIO_P05_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P05_SEL_MASK                         (0xF << 20)
#define IOMUX_AON_GPIO_P05_SEL_SHIFT                        (20)
#define IOMUX_AON_GPIO_P06_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P06_SEL_MASK                         (0xF << 24)
#define IOMUX_AON_GPIO_P06_SEL_SHIFT                        (24)
#define IOMUX_AON_GPIO_P07_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P07_SEL_MASK                         (0xF << 28)
#define IOMUX_AON_GPIO_P07_SEL_SHIFT                        (28)

// reg_08
#define IOMUX_AON_GPIO_P10_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P10_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_GPIO_P10_SEL_SHIFT                        (0)
#define IOMUX_AON_GPIO_P11_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P11_SEL_MASK                         (0xF << 4)
#define IOMUX_AON_GPIO_P11_SEL_SHIFT                        (4)
#define IOMUX_AON_GPIO_P12_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P12_SEL_MASK                         (0xF << 8)
#define IOMUX_AON_GPIO_P12_SEL_SHIFT                        (8)
#define IOMUX_AON_GPIO_P13_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P13_SEL_MASK                         (0xF << 12)
#define IOMUX_AON_GPIO_P13_SEL_SHIFT                        (12)
#define IOMUX_AON_GPIO_P14_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P14_SEL_MASK                         (0xF << 16)
#define IOMUX_AON_GPIO_P14_SEL_SHIFT                        (16)
#define IOMUX_AON_GPIO_P15_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P15_SEL_MASK                         (0xF << 20)
#define IOMUX_AON_GPIO_P15_SEL_SHIFT                        (20)
#define IOMUX_AON_GPIO_P16_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P16_SEL_MASK                         (0xF << 24)
#define IOMUX_AON_GPIO_P16_SEL_SHIFT                        (24)
#define IOMUX_AON_GPIO_P17_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P17_SEL_MASK                         (0xF << 28)
#define IOMUX_AON_GPIO_P17_SEL_SHIFT                        (28)

// reg_0c
#define IOMUX_AON_GPIO_P20_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P20_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_GPIO_P20_SEL_SHIFT                        (0)
#define IOMUX_AON_GPIO_P21_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P21_SEL_MASK                         (0xF << 4)
#define IOMUX_AON_GPIO_P21_SEL_SHIFT                        (4)
#define IOMUX_AON_GPIO_P22_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P22_SEL_MASK                         (0xF << 8)
#define IOMUX_AON_GPIO_P22_SEL_SHIFT                        (8)
#define IOMUX_AON_GPIO_P23_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P23_SEL_MASK                         (0xF << 12)
#define IOMUX_AON_GPIO_P23_SEL_SHIFT                        (12)
#define IOMUX_AON_GPIO_P24_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P24_SEL_MASK                         (0xF << 16)
#define IOMUX_AON_GPIO_P24_SEL_SHIFT                        (16)
#define IOMUX_AON_GPIO_P25_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P25_SEL_MASK                         (0xF << 20)
#define IOMUX_AON_GPIO_P25_SEL_SHIFT                        (20)
#define IOMUX_AON_GPIO_P26_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P26_SEL_MASK                         (0xF << 24)
#define IOMUX_AON_GPIO_P26_SEL_SHIFT                        (24)
#define IOMUX_AON_GPIO_P27_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P27_SEL_MASK                         (0xF << 28)
#define IOMUX_AON_GPIO_P27_SEL_SHIFT                        (28)

// reg_10
#define IOMUX_AON_GPIO_P30_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P30_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_GPIO_P30_SEL_SHIFT                        (0)
#define IOMUX_AON_GPIO_P31_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P31_SEL_MASK                         (0xF << 4)
#define IOMUX_AON_GPIO_P31_SEL_SHIFT                        (4)
#define IOMUX_AON_GPIO_P32_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P32_SEL_MASK                         (0xF << 8)
#define IOMUX_AON_GPIO_P32_SEL_SHIFT                        (8)
#define IOMUX_AON_GPIO_P33_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P33_SEL_MASK                         (0xF << 12)
#define IOMUX_AON_GPIO_P33_SEL_SHIFT                        (12)
#define IOMUX_AON_GPIO_P34_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P34_SEL_MASK                         (0xF << 16)
#define IOMUX_AON_GPIO_P34_SEL_SHIFT                        (16)
#define IOMUX_AON_GPIO_P35_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P35_SEL_MASK                         (0xF << 20)
#define IOMUX_AON_GPIO_P35_SEL_SHIFT                        (20)
#define IOMUX_AON_GPIO_P36_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P36_SEL_MASK                         (0xF << 24)
#define IOMUX_AON_GPIO_P36_SEL_SHIFT                        (24)
#define IOMUX_AON_GPIO_P37_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P37_SEL_MASK                         (0xF << 28)
#define IOMUX_AON_GPIO_P37_SEL_SHIFT                        (28)

// reg_14
#define IOMUX_AON_GPIO_P40_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P40_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_GPIO_P40_SEL_SHIFT                        (0)
#define IOMUX_AON_GPIO_P41_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P41_SEL_MASK                         (0xF << 4)
#define IOMUX_AON_GPIO_P41_SEL_SHIFT                        (4)
#define IOMUX_AON_GPIO_P42_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P42_SEL_MASK                         (0xF << 8)
#define IOMUX_AON_GPIO_P42_SEL_SHIFT                        (8)
#define IOMUX_AON_GPIO_P43_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P43_SEL_MASK                         (0xF << 12)
#define IOMUX_AON_GPIO_P43_SEL_SHIFT                        (12)
#define IOMUX_AON_GPIO_P44_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P44_SEL_MASK                         (0xF << 16)
#define IOMUX_AON_GPIO_P44_SEL_SHIFT                        (16)
#define IOMUX_AON_GPIO_P45_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P45_SEL_MASK                         (0xF << 20)
#define IOMUX_AON_GPIO_P45_SEL_SHIFT                        (20)
#define IOMUX_AON_GPIO_P46_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P46_SEL_MASK                         (0xF << 24)
#define IOMUX_AON_GPIO_P46_SEL_SHIFT                        (24)
#define IOMUX_AON_GPIO_P47_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P47_SEL_MASK                         (0xF << 28)
#define IOMUX_AON_GPIO_P47_SEL_SHIFT                        (28)

// reg_18
#define IOMUX_AON_GPIO_P50_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P50_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_GPIO_P50_SEL_SHIFT                        (0)
#define IOMUX_AON_GPIO_P51_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P51_SEL_MASK                         (0xF << 4)
#define IOMUX_AON_GPIO_P51_SEL_SHIFT                        (4)
#define IOMUX_AON_GPIO_P52_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P52_SEL_MASK                         (0xF << 8)
#define IOMUX_AON_GPIO_P52_SEL_SHIFT                        (8)
#define IOMUX_AON_GPIO_P53_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P53_SEL_MASK                         (0xF << 12)
#define IOMUX_AON_GPIO_P53_SEL_SHIFT                        (12)
#define IOMUX_AON_GPIO_P54_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P54_SEL_MASK                         (0xF << 16)
#define IOMUX_AON_GPIO_P54_SEL_SHIFT                        (16)
#define IOMUX_AON_GPIO_P55_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P55_SEL_MASK                         (0xF << 20)
#define IOMUX_AON_GPIO_P55_SEL_SHIFT                        (20)
#define IOMUX_AON_GPIO_P56_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P56_SEL_MASK                         (0xF << 24)
#define IOMUX_AON_GPIO_P56_SEL_SHIFT                        (24)
#define IOMUX_AON_GPIO_P57_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P57_SEL_MASK                         (0xF << 28)
#define IOMUX_AON_GPIO_P57_SEL_SHIFT                        (28)

// reg_1c
#define IOMUX_AON_RESERVED1(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_RESERVED1_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_AON_RESERVED1_SHIFT                           (0)

// reg_20
#define IOMUX_AON_RESERVED2(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_RESERVED2_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_AON_RESERVED2_SHIFT                           (0)

// reg_24
#define IOMUX_AON_RESERVED3(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_RESERVED3_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_AON_RESERVED3_SHIFT                           (0)

// reg_28
#define IOMUX_AON_RESERVED4(n)                              (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_RESERVED4_MASK                            (0xFFFFFFFF << 0)
#define IOMUX_AON_RESERVED4_SHIFT                           (0)

// reg_2c
#define IOMUX_AON_R_GPIO_P0_PU(n)                           (((n) & 0xFF) << 0)
#define IOMUX_AON_R_GPIO_P0_PU_MASK                         (0xFF << 0)
#define IOMUX_AON_R_GPIO_P0_PU_SHIFT                        (0)
#define IOMUX_AON_R_GPIO_P1_PU(n)                           (((n) & 0xFF) << 8)
#define IOMUX_AON_R_GPIO_P1_PU_MASK                         (0xFF << 8)
#define IOMUX_AON_R_GPIO_P1_PU_SHIFT                        (8)
#define IOMUX_AON_R_GPIO_P2_PU(n)                           (((n) & 0xFF) << 16)
#define IOMUX_AON_R_GPIO_P2_PU_MASK                         (0xFF << 16)
#define IOMUX_AON_R_GPIO_P2_PU_SHIFT                        (16)
#define IOMUX_AON_R_GPIO_P3_PU(n)                           (((n) & 0xFF) << 24)
#define IOMUX_AON_R_GPIO_P3_PU_MASK                         (0xFF << 24)
#define IOMUX_AON_R_GPIO_P3_PU_SHIFT                        (24)

// reg_30
#define IOMUX_AON_R_GPIO_P0_PD(n)                           (((n) & 0xFF) << 0)
#define IOMUX_AON_R_GPIO_P0_PD_MASK                         (0xFF << 0)
#define IOMUX_AON_R_GPIO_P0_PD_SHIFT                        (0)
#define IOMUX_AON_R_GPIO_P1_PD(n)                           (((n) & 0xFF) << 8)
#define IOMUX_AON_R_GPIO_P1_PD_MASK                         (0xFF << 8)
#define IOMUX_AON_R_GPIO_P1_PD_SHIFT                        (8)
#define IOMUX_AON_R_GPIO_P2_PD(n)                           (((n) & 0xFF) << 16)
#define IOMUX_AON_R_GPIO_P2_PD_MASK                         (0xFF << 16)
#define IOMUX_AON_R_GPIO_P2_PD_SHIFT                        (16)
#define IOMUX_AON_R_GPIO_P3_PD(n)                           (((n) & 0xFF) << 24)
#define IOMUX_AON_R_GPIO_P3_PD_MASK                         (0xFF << 24)
#define IOMUX_AON_R_GPIO_P3_PD_SHIFT                        (24)

// reg_3c
#define IOMUX_AON_MCUIO_DB_VALUE(n)                         (((n) & 0xFF) << 0)
#define IOMUX_AON_MCUIO_DB_VALUE_MASK                       (0xFF << 0)
#define IOMUX_AON_MCUIO_DB_VALUE_SHIFT                      (0)
#define IOMUX_AON_PWK_DB_VALUE(n)                           (((n) & 0xFF) << 8)
#define IOMUX_AON_PWK_DB_VALUE_MASK                         (0xFF << 8)
#define IOMUX_AON_PWK_DB_VALUE_SHIFT                        (8)
#define IOMUX_AON_PWK_DB_ACTIVE                             (1 << 16)

// reg_40
#define IOMUX_AON_POWER_KEY_ON_INT_STATUS                   (1 << 0)
#define IOMUX_AON_POWER_KEY_OFF_INT_STATUS                  (1 << 1)
#define IOMUX_AON_R_POWER_KEY_INTR_U                        (1 << 2)
#define IOMUX_AON_R_POWER_KEY_INTR_D                        (1 << 3)
#define IOMUX_AON_POWER_KEY_ON_INT_EN                       (1 << 4)
#define IOMUX_AON_POWER_KEY_OFF_INT_EN                      (1 << 5)
#define IOMUX_AON_POWER_KEY_ON_INT_MSK                      (1 << 6)
#define IOMUX_AON_POWER_KEY_OFF_INT_MSK                     (1 << 7)
#define IOMUX_AON_POWER_KEY_DB                              (1 << 30)
#define IOMUX_AON_POWER_ON_FEEDOUT                          (1 << 31)

// reg_44
#define IOMUX_AON_SPI_PMU_SEL(n)                            (((n) & 0x3) << 0)
#define IOMUX_AON_SPI_PMU_SEL_MASK                          (0x3 << 0)
#define IOMUX_AON_SPI_PMU_SEL_SHIFT                         (0)
#define IOMUX_AON_SPI_ANA_SEL(n)                            (((n) & 0x3) << 2)
#define IOMUX_AON_SPI_ANA_SEL_MASK                          (0x3 << 2)
#define IOMUX_AON_SPI_ANA_SEL_SHIFT                         (2)
#define IOMUX_AON_SPI_RF_SEL(n)                             (((n) & 0x3) << 4)
#define IOMUX_AON_SPI_RF_SEL_MASK                           (0x3 << 4)
#define IOMUX_AON_SPI_RF_SEL_SHIFT                          (4)
#define IOMUX_AON_SPI_XTAL_SEL(n)                           (((n) & 0x3) << 6)
#define IOMUX_AON_SPI_XTAL_SEL_MASK                         (0x3 << 6)
#define IOMUX_AON_SPI_XTAL_SEL_SHIFT                        (6)
#define IOMUX_AON_SPI_RC_SEL(n)                             (((n) & 0x3) << 8)
#define IOMUX_AON_SPI_RC_SEL_MASK                           (0x3 << 8)
#define IOMUX_AON_SPI_RC_SEL_SHIFT                          (8)
#define IOMUX_AON_SPI_EMMC_SEL(n)                           (((n) & 0x3) << 10)
#define IOMUX_AON_SPI_EMMC_SEL_MASK                         (0x3 << 10)
#define IOMUX_AON_SPI_EMMC_SEL_SHIFT                        (10)
#define IOMUX_AON_SPI_PCIE_SEL(n)                           (((n) & 0x3) << 12)
#define IOMUX_AON_SPI_PCIE_SEL_MASK                         (0x3 << 12)
#define IOMUX_AON_SPI_PCIE_SEL_SHIFT                        (12)
#define IOMUX_AON_SPI_USB_SEL(n)                            (((n) & 0x3) << 14)
#define IOMUX_AON_SPI_USB_SEL_MASK                          (0x3 << 14)
#define IOMUX_AON_SPI_USB_SEL_SHIFT                         (14)
#define IOMUX_AON_SPI_PMU1_SEL(n)                           (((n) & 0x3) << 16)
#define IOMUX_AON_SPI_PMU1_SEL_MASK                         (0x3 << 16)
#define IOMUX_AON_SPI_PMU1_SEL_SHIFT                        (16)

// reg_48
#define IOMUX_AON_GPIO_I2C_MODE                             (1 << 0)
#define IOMUX_AON_I2C0_M_SEL_GPIO                           (1 << 1)
#define IOMUX_AON_I2C1_M_SEL_GPIO                           (1 << 2)
#define IOMUX_AON_BT_RXTX_SW_EN                             (1 << 3)

// reg_4c
#define IOMUX_AON_CFG_CODEC_TRIG_SEL(n)                     (((n) & 0x7) << 0)
#define IOMUX_AON_CFG_CODEC_TRIG_SEL_MASK                   (0x7 << 0)
#define IOMUX_AON_CFG_CODEC_TRIG_SEL_SHIFT                  (0)
#define IOMUX_AON_CFG_CODEC_TRIG_POL                        (1 << 3)
#define IOMUX_AON_CFG_EN_CLK_REQIN                          (1 << 4)
#define IOMUX_AON_CFG_POL_CLK_REQIN                         (1 << 5)
#define IOMUX_AON_CFG_EN_CLK_REQOUT                         (1 << 6)
#define IOMUX_AON_CFG_POL_CLK_REQOUT                        (1 << 7)

// reg_50
#define IOMUX_AON_GPIO_P0_DRV0_SEL(n)                       (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P0_DRV0_SEL_MASK                     (0xF << 0)
#define IOMUX_AON_GPIO_P0_DRV0_SEL_SHIFT                    (0)
#define IOMUX_AON_GPIO_P0_DRV1_SEL(n)                       (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P0_DRV1_SEL_MASK                     (0xF << 4)
#define IOMUX_AON_GPIO_P0_DRV1_SEL_SHIFT                    (4)
#define IOMUX_AON_GPIO_P0_DRV2_SEL(n)                       (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P0_DRV2_SEL_MASK                     (0xF << 8)
#define IOMUX_AON_GPIO_P0_DRV2_SEL_SHIFT                    (8)
#define IOMUX_AON_GPIO_P0_DRV3_SEL(n)                       (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P0_DRV3_SEL_MASK                     (0xF << 12)
#define IOMUX_AON_GPIO_P0_DRV3_SEL_SHIFT                    (12)
#define IOMUX_AON_GPIO_P0_DRV4_SEL(n)                       (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P0_DRV4_SEL_MASK                     (0xF << 16)
#define IOMUX_AON_GPIO_P0_DRV4_SEL_SHIFT                    (16)
#define IOMUX_AON_GPIO_P0_DRV5_SEL(n)                       (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P0_DRV5_SEL_MASK                     (0xF << 20)
#define IOMUX_AON_GPIO_P0_DRV5_SEL_SHIFT                    (20)
#define IOMUX_AON_GPIO_P0_DRV6_SEL(n)                       (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P0_DRV6_SEL_MASK                     (0xF << 24)
#define IOMUX_AON_GPIO_P0_DRV6_SEL_SHIFT                    (24)
#define IOMUX_AON_GPIO_P0_DRV7_SEL(n)                       (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P0_DRV7_SEL_MASK                     (0xF << 28)
#define IOMUX_AON_GPIO_P0_DRV7_SEL_SHIFT                    (28)

// reg_54
#define IOMUX_AON_GPIO_P1_DRV0_SEL(n)                       (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P1_DRV0_SEL_MASK                     (0xF << 0)
#define IOMUX_AON_GPIO_P1_DRV0_SEL_SHIFT                    (0)
#define IOMUX_AON_GPIO_P1_DRV1_SEL(n)                       (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P1_DRV1_SEL_MASK                     (0xF << 4)
#define IOMUX_AON_GPIO_P1_DRV1_SEL_SHIFT                    (4)
#define IOMUX_AON_GPIO_P1_DRV2_SEL(n)                       (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P1_DRV2_SEL_MASK                     (0xF << 8)
#define IOMUX_AON_GPIO_P1_DRV2_SEL_SHIFT                    (8)
#define IOMUX_AON_GPIO_P1_DRV3_SEL(n)                       (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P1_DRV3_SEL_MASK                     (0xF << 12)
#define IOMUX_AON_GPIO_P1_DRV3_SEL_SHIFT                    (12)
#define IOMUX_AON_GPIO_P1_DRV4_SEL(n)                       (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P1_DRV4_SEL_MASK                     (0xF << 16)
#define IOMUX_AON_GPIO_P1_DRV4_SEL_SHIFT                    (16)
#define IOMUX_AON_GPIO_P1_DRV5_SEL(n)                       (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P1_DRV5_SEL_MASK                     (0xF << 20)
#define IOMUX_AON_GPIO_P1_DRV5_SEL_SHIFT                    (20)
#define IOMUX_AON_GPIO_P1_DRV6_SEL(n)                       (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P1_DRV6_SEL_MASK                     (0xF << 24)
#define IOMUX_AON_GPIO_P1_DRV6_SEL_SHIFT                    (24)
#define IOMUX_AON_GPIO_P1_DRV7_SEL(n)                       (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P1_DRV7_SEL_MASK                     (0xF << 28)
#define IOMUX_AON_GPIO_P1_DRV7_SEL_SHIFT                    (28)

// reg_58
#define IOMUX_AON_GPIO_P2_DRV0_SEL(n)                       (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P2_DRV0_SEL_MASK                     (0xF << 0)
#define IOMUX_AON_GPIO_P2_DRV0_SEL_SHIFT                    (0)
#define IOMUX_AON_GPIO_P2_DRV1_SEL(n)                       (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P2_DRV1_SEL_MASK                     (0xF << 4)
#define IOMUX_AON_GPIO_P2_DRV1_SEL_SHIFT                    (4)
#define IOMUX_AON_GPIO_P2_DRV2_SEL(n)                       (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P2_DRV2_SEL_MASK                     (0xF << 8)
#define IOMUX_AON_GPIO_P2_DRV2_SEL_SHIFT                    (8)
#define IOMUX_AON_GPIO_P2_DRV3_SEL(n)                       (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P2_DRV3_SEL_MASK                     (0xF << 12)
#define IOMUX_AON_GPIO_P2_DRV3_SEL_SHIFT                    (12)
#define IOMUX_AON_GPIO_P2_DRV4_SEL(n)                       (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P2_DRV4_SEL_MASK                     (0xF << 16)
#define IOMUX_AON_GPIO_P2_DRV4_SEL_SHIFT                    (16)
#define IOMUX_AON_GPIO_P2_DRV5_SEL(n)                       (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P2_DRV5_SEL_MASK                     (0xF << 20)
#define IOMUX_AON_GPIO_P2_DRV5_SEL_SHIFT                    (20)
#define IOMUX_AON_GPIO_P2_DRV6_SEL(n)                       (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P2_DRV6_SEL_MASK                     (0xF << 24)
#define IOMUX_AON_GPIO_P2_DRV6_SEL_SHIFT                    (24)
#define IOMUX_AON_GPIO_P2_DRV7_SEL(n)                       (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P2_DRV7_SEL_MASK                     (0xF << 28)
#define IOMUX_AON_GPIO_P2_DRV7_SEL_SHIFT                    (28)

// reg_5c
#define IOMUX_AON_GPIO_P3_DRV0_SEL(n)                       (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P3_DRV0_SEL_MASK                     (0xF << 0)
#define IOMUX_AON_GPIO_P3_DRV0_SEL_SHIFT                    (0)
#define IOMUX_AON_GPIO_P3_DRV1_SEL(n)                       (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P3_DRV1_SEL_MASK                     (0xF << 4)
#define IOMUX_AON_GPIO_P3_DRV1_SEL_SHIFT                    (4)
#define IOMUX_AON_GPIO_P3_DRV2_SEL(n)                       (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P3_DRV2_SEL_MASK                     (0xF << 8)
#define IOMUX_AON_GPIO_P3_DRV2_SEL_SHIFT                    (8)
#define IOMUX_AON_GPIO_P3_DRV3_SEL(n)                       (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P3_DRV3_SEL_MASK                     (0xF << 12)
#define IOMUX_AON_GPIO_P3_DRV3_SEL_SHIFT                    (12)
#define IOMUX_AON_GPIO_P3_DRV4_SEL(n)                       (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P3_DRV4_SEL_MASK                     (0xF << 16)
#define IOMUX_AON_GPIO_P3_DRV4_SEL_SHIFT                    (16)
#define IOMUX_AON_GPIO_P3_DRV5_SEL(n)                       (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P3_DRV5_SEL_MASK                     (0xF << 20)
#define IOMUX_AON_GPIO_P3_DRV5_SEL_SHIFT                    (20)
#define IOMUX_AON_GPIO_P3_DRV6_SEL(n)                       (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P3_DRV6_SEL_MASK                     (0xF << 24)
#define IOMUX_AON_GPIO_P3_DRV6_SEL_SHIFT                    (24)
#define IOMUX_AON_GPIO_P3_DRV7_SEL(n)                       (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P3_DRV7_SEL_MASK                     (0xF << 28)
#define IOMUX_AON_GPIO_P3_DRV7_SEL_SHIFT                    (28)

// reg_60
#define IOMUX_AON_GPIO_P4_DRV0_SEL(n)                       (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P4_DRV0_SEL_MASK                     (0xF << 0)
#define IOMUX_AON_GPIO_P4_DRV0_SEL_SHIFT                    (0)
#define IOMUX_AON_GPIO_P4_DRV1_SEL(n)                       (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P4_DRV1_SEL_MASK                     (0xF << 4)
#define IOMUX_AON_GPIO_P4_DRV1_SEL_SHIFT                    (4)
#define IOMUX_AON_GPIO_P4_DRV2_SEL(n)                       (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P4_DRV2_SEL_MASK                     (0xF << 8)
#define IOMUX_AON_GPIO_P4_DRV2_SEL_SHIFT                    (8)
#define IOMUX_AON_GPIO_P4_DRV3_SEL(n)                       (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P4_DRV3_SEL_MASK                     (0xF << 12)
#define IOMUX_AON_GPIO_P4_DRV3_SEL_SHIFT                    (12)
#define IOMUX_AON_GPIO_P4_DRV4_SEL(n)                       (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P4_DRV4_SEL_MASK                     (0xF << 16)
#define IOMUX_AON_GPIO_P4_DRV4_SEL_SHIFT                    (16)
#define IOMUX_AON_GPIO_P4_DRV5_SEL(n)                       (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P4_DRV5_SEL_MASK                     (0xF << 20)
#define IOMUX_AON_GPIO_P4_DRV5_SEL_SHIFT                    (20)
#define IOMUX_AON_GPIO_P4_DRV6_SEL(n)                       (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P4_DRV6_SEL_MASK                     (0xF << 24)
#define IOMUX_AON_GPIO_P4_DRV6_SEL_SHIFT                    (24)
#define IOMUX_AON_GPIO_P4_DRV7_SEL(n)                       (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P4_DRV7_SEL_MASK                     (0xF << 28)
#define IOMUX_AON_GPIO_P4_DRV7_SEL_SHIFT                    (28)

// reg_64
#define IOMUX_AON_UART0_HALFN_MCU                           (1 << 0)
#define IOMUX_AON_UART1_HALFN_MCU                           (1 << 1)
#define IOMUX_AON_UART0_HALFN_BTC                           (1 << 2)
#define IOMUX_AON_UART_HALFN_WCI_BTC                        (1 << 3)
#define IOMUX_AON_UART0_HALFN_BTH                           (1 << 4)
#define IOMUX_AON_UART1_HALFN_BTH                           (1 << 5)
#define IOMUX_AON_UART2_HALFN_BTH                           (1 << 6)
#define IOMUX_AON_SPI0_WM3_MCU                              (1 << 7)
#define IOMUX_AON_SPI1_WM3_MCU                              (1 << 8)
#define IOMUX_AON_SEL_SPI0_SLAVE_MCU                        (1 << 9)
#define IOMUX_AON_SEL_SPI1_SLAVE_MCU                        (1 << 10)
#define IOMUX_AON_SEL_SPI0_SI1_MUX_SI0_MCU                  (1 << 11)
#define IOMUX_AON_SEL_SPI0_SI2_MUX_SI0_MCU                  (1 << 12)
#define IOMUX_AON_SEL_SPI1_SI1_MUX_SI0_MCU                  (1 << 13)
#define IOMUX_AON_SEL_SPI1_SI2_MUX_SI0_MCU                  (1 << 14)
#define IOMUX_AON_SPI0_WM3_BTH                              (1 << 15)
#define IOMUX_AON_SPI1_WM3_BTH                              (1 << 16)
#define IOMUX_AON_SEL_SPI0_SLAVE_BTH                        (1 << 17)
#define IOMUX_AON_SEL_SPI1_SLAVE_BTH                        (1 << 18)
#define IOMUX_AON_SEL_SPI0_SI1_MUX_SI0_BTH                  (1 << 19)
#define IOMUX_AON_SEL_SPI0_SI2_MUX_SI0_BTH                  (1 << 20)
#define IOMUX_AON_SEL_SPI1_SI1_MUX_SI0_BTH                  (1 << 21)
#define IOMUX_AON_SEL_SPI1_SI2_MUX_SI0_BTH                  (1 << 22)
#define IOMUX_AON_SPILCD0_WM3_0_SYS                         (1 << 23)
#define IOMUX_AON_SPILCD0_WM3_1_SYS                         (1 << 24)
#define IOMUX_AON_SPILCD0_WM3_2_SYS                         (1 << 25)
#define IOMUX_AON_SPILCD0_WM3_3_SYS                         (1 << 26)
#define IOMUX_AON_SEL_ACTIVE_WF_AON                         (1 << 27)
#define IOMUX_AON_SEL_LCDTE_AON                             (1 << 28)

// reg_68
#define IOMUX_AON_SPI2_WM3_MCU                              (1 << 0)
#define IOMUX_AON_SPI3_WM3_MCU                              (1 << 1)
#define IOMUX_AON_SEL_SPI2_SLAVE_MCU                        (1 << 2)
#define IOMUX_AON_SEL_SPI3_SLAVE_MCU                        (1 << 3)
#define IOMUX_AON_SEL_SPI2_SI1_MUX_SI0_MCU                  (1 << 4)
#define IOMUX_AON_SEL_SPI2_SI2_MUX_SI0_MCU                  (1 << 5)
#define IOMUX_AON_SEL_SPI3_SI1_MUX_SI0_MCU                  (1 << 6)
#define IOMUX_AON_SEL_SPI3_SI2_MUX_SI0_MCU                  (1 << 7)
#define IOMUX_AON_SPI2_WM3_BTH                              (1 << 8)
#define IOMUX_AON_SEL_SPI2_SLAVE_BTH                        (1 << 9)
#define IOMUX_AON_SEL_SPI2_SI1_MUX_SI0_BTH                  (1 << 10)
#define IOMUX_AON_SEL_SPI2_SI2_MUX_SI0_BTH                  (1 << 11)
#define IOMUX_AON_QSPI_NAND_WM3_0                           (1 << 12)
#define IOMUX_AON_QSPI_NAND_WM3_1                           (1 << 13)
#define IOMUX_AON_QSPI_NAND_WM3_2                           (1 << 14)
#define IOMUX_AON_QSPI_NAND_WM3_3                           (1 << 15)

// reg_70
#define IOMUX_AON_SPI_INTR_RESETN                           (1 << 0)
#define IOMUX_AON_SPI_INTR_MASK                             (1 << 1)
#define IOMUX_AON_SEL_SPI_SLV_SENB_BTH                      (1 << 2)

// reg_74
#define IOMUX_AON_GPIO_P60_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P60_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_GPIO_P60_SEL_SHIFT                        (0)
#define IOMUX_AON_GPIO_P61_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P61_SEL_MASK                         (0xF << 4)
#define IOMUX_AON_GPIO_P61_SEL_SHIFT                        (4)
#define IOMUX_AON_GPIO_P62_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P62_SEL_MASK                         (0xF << 8)
#define IOMUX_AON_GPIO_P62_SEL_SHIFT                        (8)
#define IOMUX_AON_GPIO_P63_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P63_SEL_MASK                         (0xF << 12)
#define IOMUX_AON_GPIO_P63_SEL_SHIFT                        (12)
#define IOMUX_AON_GPIO_P64_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P64_SEL_MASK                         (0xF << 16)
#define IOMUX_AON_GPIO_P64_SEL_SHIFT                        (16)
#define IOMUX_AON_GPIO_P65_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P65_SEL_MASK                         (0xF << 20)
#define IOMUX_AON_GPIO_P65_SEL_SHIFT                        (20)
#define IOMUX_AON_GPIO_P66_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P66_SEL_MASK                         (0xF << 24)
#define IOMUX_AON_GPIO_P66_SEL_SHIFT                        (24)
#define IOMUX_AON_GPIO_P67_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P67_SEL_MASK                         (0xF << 28)
#define IOMUX_AON_GPIO_P67_SEL_SHIFT                        (28)

// reg_78
#define IOMUX_AON_GPIO_P70_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P70_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_GPIO_P70_SEL_SHIFT                        (0)
#define IOMUX_AON_GPIO_P71_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P71_SEL_MASK                         (0xF << 4)
#define IOMUX_AON_GPIO_P71_SEL_SHIFT                        (4)
#define IOMUX_AON_GPIO_P72_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P72_SEL_MASK                         (0xF << 8)
#define IOMUX_AON_GPIO_P72_SEL_SHIFT                        (8)
#define IOMUX_AON_GPIO_P73_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P73_SEL_MASK                         (0xF << 12)
#define IOMUX_AON_GPIO_P73_SEL_SHIFT                        (12)
#define IOMUX_AON_GPIO_P74_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P74_SEL_MASK                         (0xF << 16)
#define IOMUX_AON_GPIO_P74_SEL_SHIFT                        (16)
#define IOMUX_AON_GPIO_P75_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P75_SEL_MASK                         (0xF << 20)
#define IOMUX_AON_GPIO_P75_SEL_SHIFT                        (20)
#define IOMUX_AON_GPIO_P76_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P76_SEL_MASK                         (0xF << 24)
#define IOMUX_AON_GPIO_P76_SEL_SHIFT                        (24)
#define IOMUX_AON_GPIO_P77_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P77_SEL_MASK                         (0xF << 28)
#define IOMUX_AON_GPIO_P77_SEL_SHIFT                        (28)

// reg_7c
#define IOMUX_AON_GPIO_P80_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P80_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_GPIO_P80_SEL_SHIFT                        (0)
#define IOMUX_AON_GPIO_P81_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P81_SEL_MASK                         (0xF << 4)
#define IOMUX_AON_GPIO_P81_SEL_SHIFT                        (4)
#define IOMUX_AON_GPIO_P82_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P82_SEL_MASK                         (0xF << 8)
#define IOMUX_AON_GPIO_P82_SEL_SHIFT                        (8)
#define IOMUX_AON_GPIO_P83_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P83_SEL_MASK                         (0xF << 12)
#define IOMUX_AON_GPIO_P83_SEL_SHIFT                        (12)
#define IOMUX_AON_GPIO_P84_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P84_SEL_MASK                         (0xF << 16)
#define IOMUX_AON_GPIO_P84_SEL_SHIFT                        (16)
#define IOMUX_AON_GPIO_P85_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P85_SEL_MASK                         (0xF << 20)
#define IOMUX_AON_GPIO_P85_SEL_SHIFT                        (20)
#define IOMUX_AON_GPIO_P86_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P86_SEL_MASK                         (0xF << 24)
#define IOMUX_AON_GPIO_P86_SEL_SHIFT                        (24)
#define IOMUX_AON_GPIO_P87_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P87_SEL_MASK                         (0xF << 28)
#define IOMUX_AON_GPIO_P87_SEL_SHIFT                        (28)

// reg_80
#define IOMUX_AON_GPIO_P90_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P90_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_GPIO_P90_SEL_SHIFT                        (0)
#define IOMUX_AON_GPIO_P91_SEL(n)                           (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P91_SEL_MASK                         (0xF << 4)
#define IOMUX_AON_GPIO_P91_SEL_SHIFT                        (4)
#define IOMUX_AON_GPIO_P92_SEL(n)                           (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P92_SEL_MASK                         (0xF << 8)
#define IOMUX_AON_GPIO_P92_SEL_SHIFT                        (8)
#define IOMUX_AON_GPIO_P93_SEL(n)                           (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P93_SEL_MASK                         (0xF << 12)
#define IOMUX_AON_GPIO_P93_SEL_SHIFT                        (12)
#define IOMUX_AON_GPIO_P94_SEL(n)                           (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P94_SEL_MASK                         (0xF << 16)
#define IOMUX_AON_GPIO_P94_SEL_SHIFT                        (16)
#define IOMUX_AON_GPIO_P95_SEL(n)                           (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P95_SEL_MASK                         (0xF << 20)
#define IOMUX_AON_GPIO_P95_SEL_SHIFT                        (20)
#define IOMUX_AON_GPIO_P96_SEL(n)                           (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P96_SEL_MASK                         (0xF << 24)
#define IOMUX_AON_GPIO_P96_SEL_SHIFT                        (24)
#define IOMUX_AON_GPIO_P97_SEL(n)                           (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P97_SEL_MASK                         (0xF << 28)
#define IOMUX_AON_GPIO_P97_SEL_SHIFT                        (28)

// reg_84
#define IOMUX_AON_R_GPIO_P4_PU(n)                           (((n) & 0xFF) << 0)
#define IOMUX_AON_R_GPIO_P4_PU_MASK                         (0xFF << 0)
#define IOMUX_AON_R_GPIO_P4_PU_SHIFT                        (0)
#define IOMUX_AON_R_GPIO_P5_PU(n)                           (((n) & 0xFF) << 8)
#define IOMUX_AON_R_GPIO_P5_PU_MASK                         (0xFF << 8)
#define IOMUX_AON_R_GPIO_P5_PU_SHIFT                        (8)
#define IOMUX_AON_R_GPIO_P6_PU(n)                           (((n) & 0xFF) << 16)
#define IOMUX_AON_R_GPIO_P6_PU_MASK                         (0xFF << 16)
#define IOMUX_AON_R_GPIO_P6_PU_SHIFT                        (16)
#define IOMUX_AON_R_GPIO_P7_PU(n)                           (((n) & 0xFF) << 24)
#define IOMUX_AON_R_GPIO_P7_PU_MASK                         (0xFF << 24)
#define IOMUX_AON_R_GPIO_P7_PU_SHIFT                        (24)

// reg_88
#define IOMUX_AON_R_GPIO_P4_PD(n)                           (((n) & 0xFF) << 0)
#define IOMUX_AON_R_GPIO_P4_PD_MASK                         (0xFF << 0)
#define IOMUX_AON_R_GPIO_P4_PD_SHIFT                        (0)
#define IOMUX_AON_R_GPIO_P5_PD(n)                           (((n) & 0xFF) << 8)
#define IOMUX_AON_R_GPIO_P5_PD_MASK                         (0xFF << 8)
#define IOMUX_AON_R_GPIO_P5_PD_SHIFT                        (8)
#define IOMUX_AON_R_GPIO_P6_PD(n)                           (((n) & 0xFF) << 16)
#define IOMUX_AON_R_GPIO_P6_PD_MASK                         (0xFF << 16)
#define IOMUX_AON_R_GPIO_P6_PD_SHIFT                        (16)
#define IOMUX_AON_R_GPIO_P7_PD(n)                           (((n) & 0xFF) << 24)
#define IOMUX_AON_R_GPIO_P7_PD_MASK                         (0xFF << 24)
#define IOMUX_AON_R_GPIO_P7_PD_SHIFT                        (24)

// reg_8c
#define IOMUX_AON_R_GPIO_P8_PU(n)                           (((n) & 0xFF) << 0)
#define IOMUX_AON_R_GPIO_P8_PU_MASK                         (0xFF << 0)
#define IOMUX_AON_R_GPIO_P8_PU_SHIFT                        (0)
#define IOMUX_AON_R_GPIO_P9_PU(n)                           (((n) & 0xFF) << 8)
#define IOMUX_AON_R_GPIO_P9_PU_MASK                         (0xFF << 8)
#define IOMUX_AON_R_GPIO_P9_PU_SHIFT                        (8)

// reg_90
#define IOMUX_AON_R_GPIO_P8_PD(n)                           (((n) & 0xFF) << 0)
#define IOMUX_AON_R_GPIO_P8_PD_MASK                         (0xFF << 0)
#define IOMUX_AON_R_GPIO_P8_PD_SHIFT                        (0)
#define IOMUX_AON_R_GPIO_P9_PD(n)                           (((n) & 0xFF) << 8)
#define IOMUX_AON_R_GPIO_P9_PD_MASK                         (0xFF << 8)
#define IOMUX_AON_R_GPIO_P9_PD_SHIFT                        (8)

// reg_94
#define IOMUX_AON_AGPIO_EN_31_0(n)                          (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_AGPIO_EN_31_0_MASK                        (0xFFFFFFFF << 0)
#define IOMUX_AON_AGPIO_EN_31_0_SHIFT                       (0)

// reg_98
#define IOMUX_AON_AGPIO_EN_63_32(n)                         (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_AGPIO_EN_63_32_MASK                       (0xFFFFFFFF << 0)
#define IOMUX_AON_AGPIO_EN_63_32_SHIFT                      (0)

// reg_9c
#define IOMUX_AON_AGPIO_EN_79_64(n)                         (((n) & 0xFFFF) << 0)
#define IOMUX_AON_AGPIO_EN_79_64_MASK                       (0xFFFF << 0)
#define IOMUX_AON_AGPIO_EN_79_64_SHIFT                      (0)

// reg_a0
#define IOMUX_AON_MCUIO_DB_ACTIVE_31_0(n)                   (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_MCUIO_DB_ACTIVE_31_0_MASK                 (0xFFFFFFFF << 0)
#define IOMUX_AON_MCUIO_DB_ACTIVE_31_0_SHIFT                (0)

// reg_a4
#define IOMUX_AON_MCUIO_DB_ACTIVE_63_32(n)                  (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_MCUIO_DB_ACTIVE_63_32_MASK                (0xFFFFFFFF << 0)
#define IOMUX_AON_MCUIO_DB_ACTIVE_63_32_SHIFT               (0)

// reg_a8
#define IOMUX_AON_MCUIO_DB_ACTIVE_79_64(n)                  (((n) & 0xFFFF) << 0)
#define IOMUX_AON_MCUIO_DB_ACTIVE_79_64_MASK                (0xFFFF << 0)
#define IOMUX_AON_MCUIO_DB_ACTIVE_79_64_SHIFT               (0)

// reg_ac
#define IOMUX_AON_ANA_TEST_DIR(n)                           (((n) & 0xFFFFFFFF) << 0)
#define IOMUX_AON_ANA_TEST_DIR_MASK                         (0xFFFFFFFF << 0)
#define IOMUX_AON_ANA_TEST_DIR_SHIFT                        (0)

// reg_b0
#define IOMUX_AON_ANA_TEST_SEL(n)                           (((n) & 0xF) << 0)
#define IOMUX_AON_ANA_TEST_SEL_MASK                         (0xF << 0)
#define IOMUX_AON_ANA_TEST_SEL_SHIFT                        (0)

// reg_c0
#define IOMUX_AON_GPIO_P5_DRV0_SEL(n)                       (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P5_DRV0_SEL_MASK                     (0xF << 0)
#define IOMUX_AON_GPIO_P5_DRV0_SEL_SHIFT                    (0)
#define IOMUX_AON_GPIO_P5_DRV1_SEL(n)                       (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P5_DRV1_SEL_MASK                     (0xF << 4)
#define IOMUX_AON_GPIO_P5_DRV1_SEL_SHIFT                    (4)
#define IOMUX_AON_GPIO_P5_DRV2_SEL(n)                       (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P5_DRV2_SEL_MASK                     (0xF << 8)
#define IOMUX_AON_GPIO_P5_DRV2_SEL_SHIFT                    (8)
#define IOMUX_AON_GPIO_P5_DRV3_SEL(n)                       (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P5_DRV3_SEL_MASK                     (0xF << 12)
#define IOMUX_AON_GPIO_P5_DRV3_SEL_SHIFT                    (12)
#define IOMUX_AON_GPIO_P5_DRV4_SEL(n)                       (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P5_DRV4_SEL_MASK                     (0xF << 16)
#define IOMUX_AON_GPIO_P5_DRV4_SEL_SHIFT                    (16)
#define IOMUX_AON_GPIO_P5_DRV5_SEL(n)                       (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P5_DRV5_SEL_MASK                     (0xF << 20)
#define IOMUX_AON_GPIO_P5_DRV5_SEL_SHIFT                    (20)
#define IOMUX_AON_GPIO_P5_DRV6_SEL(n)                       (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P5_DRV6_SEL_MASK                     (0xF << 24)
#define IOMUX_AON_GPIO_P5_DRV6_SEL_SHIFT                    (24)
#define IOMUX_AON_GPIO_P5_DRV7_SEL(n)                       (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P5_DRV7_SEL_MASK                     (0xF << 28)
#define IOMUX_AON_GPIO_P5_DRV7_SEL_SHIFT                    (28)

// reg_c4
#define IOMUX_AON_GPIO_P6_DRV0_SEL(n)                       (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P6_DRV0_SEL_MASK                     (0xF << 0)
#define IOMUX_AON_GPIO_P6_DRV0_SEL_SHIFT                    (0)
#define IOMUX_AON_GPIO_P6_DRV1_SEL(n)                       (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P6_DRV1_SEL_MASK                     (0xF << 4)
#define IOMUX_AON_GPIO_P6_DRV1_SEL_SHIFT                    (4)
#define IOMUX_AON_GPIO_P6_DRV2_SEL(n)                       (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P6_DRV2_SEL_MASK                     (0xF << 8)
#define IOMUX_AON_GPIO_P6_DRV2_SEL_SHIFT                    (8)
#define IOMUX_AON_GPIO_P6_DRV3_SEL(n)                       (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P6_DRV3_SEL_MASK                     (0xF << 12)
#define IOMUX_AON_GPIO_P6_DRV3_SEL_SHIFT                    (12)
#define IOMUX_AON_GPIO_P6_DRV4_SEL(n)                       (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P6_DRV4_SEL_MASK                     (0xF << 16)
#define IOMUX_AON_GPIO_P6_DRV4_SEL_SHIFT                    (16)
#define IOMUX_AON_GPIO_P6_DRV5_SEL(n)                       (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P6_DRV5_SEL_MASK                     (0xF << 20)
#define IOMUX_AON_GPIO_P6_DRV5_SEL_SHIFT                    (20)
#define IOMUX_AON_GPIO_P6_DRV6_SEL(n)                       (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P6_DRV6_SEL_MASK                     (0xF << 24)
#define IOMUX_AON_GPIO_P6_DRV6_SEL_SHIFT                    (24)
#define IOMUX_AON_GPIO_P6_DRV7_SEL(n)                       (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P6_DRV7_SEL_MASK                     (0xF << 28)
#define IOMUX_AON_GPIO_P6_DRV7_SEL_SHIFT                    (28)

// reg_c8
#define IOMUX_AON_GPIO_P7_DRV0_SEL(n)                       (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P7_DRV0_SEL_MASK                     (0xF << 0)
#define IOMUX_AON_GPIO_P7_DRV0_SEL_SHIFT                    (0)
#define IOMUX_AON_GPIO_P7_DRV1_SEL(n)                       (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P7_DRV1_SEL_MASK                     (0xF << 4)
#define IOMUX_AON_GPIO_P7_DRV1_SEL_SHIFT                    (4)
#define IOMUX_AON_GPIO_P7_DRV2_SEL(n)                       (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P7_DRV2_SEL_MASK                     (0xF << 8)
#define IOMUX_AON_GPIO_P7_DRV2_SEL_SHIFT                    (8)
#define IOMUX_AON_GPIO_P7_DRV3_SEL(n)                       (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P7_DRV3_SEL_MASK                     (0xF << 12)
#define IOMUX_AON_GPIO_P7_DRV3_SEL_SHIFT                    (12)
#define IOMUX_AON_GPIO_P7_DRV4_SEL(n)                       (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P7_DRV4_SEL_MASK                     (0xF << 16)
#define IOMUX_AON_GPIO_P7_DRV4_SEL_SHIFT                    (16)
#define IOMUX_AON_GPIO_P7_DRV5_SEL(n)                       (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P7_DRV5_SEL_MASK                     (0xF << 20)
#define IOMUX_AON_GPIO_P7_DRV5_SEL_SHIFT                    (20)
#define IOMUX_AON_GPIO_P7_DRV6_SEL(n)                       (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P7_DRV6_SEL_MASK                     (0xF << 24)
#define IOMUX_AON_GPIO_P7_DRV6_SEL_SHIFT                    (24)
#define IOMUX_AON_GPIO_P7_DRV7_SEL(n)                       (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P7_DRV7_SEL_MASK                     (0xF << 28)
#define IOMUX_AON_GPIO_P7_DRV7_SEL_SHIFT                    (28)

// reg_cc
#define IOMUX_AON_GPIO_P8_DRV0_SEL(n)                       (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P8_DRV0_SEL_MASK                     (0xF << 0)
#define IOMUX_AON_GPIO_P8_DRV0_SEL_SHIFT                    (0)
#define IOMUX_AON_GPIO_P8_DRV1_SEL(n)                       (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P8_DRV1_SEL_MASK                     (0xF << 4)
#define IOMUX_AON_GPIO_P8_DRV1_SEL_SHIFT                    (4)
#define IOMUX_AON_GPIO_P8_DRV2_SEL(n)                       (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P8_DRV2_SEL_MASK                     (0xF << 8)
#define IOMUX_AON_GPIO_P8_DRV2_SEL_SHIFT                    (8)
#define IOMUX_AON_GPIO_P8_DRV3_SEL(n)                       (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P8_DRV3_SEL_MASK                     (0xF << 12)
#define IOMUX_AON_GPIO_P8_DRV3_SEL_SHIFT                    (12)
#define IOMUX_AON_GPIO_P8_DRV4_SEL(n)                       (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P8_DRV4_SEL_MASK                     (0xF << 16)
#define IOMUX_AON_GPIO_P8_DRV4_SEL_SHIFT                    (16)
#define IOMUX_AON_GPIO_P8_DRV5_SEL(n)                       (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P8_DRV5_SEL_MASK                     (0xF << 20)
#define IOMUX_AON_GPIO_P8_DRV5_SEL_SHIFT                    (20)
#define IOMUX_AON_GPIO_P8_DRV6_SEL(n)                       (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P8_DRV6_SEL_MASK                     (0xF << 24)
#define IOMUX_AON_GPIO_P8_DRV6_SEL_SHIFT                    (24)
#define IOMUX_AON_GPIO_P8_DRV7_SEL(n)                       (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P8_DRV7_SEL_MASK                     (0xF << 28)
#define IOMUX_AON_GPIO_P8_DRV7_SEL_SHIFT                    (28)

// reg_d0
#define IOMUX_AON_GPIO_P9_DRV0_SEL(n)                       (((n) & 0xF) << 0)
#define IOMUX_AON_GPIO_P9_DRV0_SEL_MASK                     (0xF << 0)
#define IOMUX_AON_GPIO_P9_DRV0_SEL_SHIFT                    (0)
#define IOMUX_AON_GPIO_P9_DRV1_SEL(n)                       (((n) & 0xF) << 4)
#define IOMUX_AON_GPIO_P9_DRV1_SEL_MASK                     (0xF << 4)
#define IOMUX_AON_GPIO_P9_DRV1_SEL_SHIFT                    (4)
#define IOMUX_AON_GPIO_P9_DRV2_SEL(n)                       (((n) & 0xF) << 8)
#define IOMUX_AON_GPIO_P9_DRV2_SEL_MASK                     (0xF << 8)
#define IOMUX_AON_GPIO_P9_DRV2_SEL_SHIFT                    (8)
#define IOMUX_AON_GPIO_P9_DRV3_SEL(n)                       (((n) & 0xF) << 12)
#define IOMUX_AON_GPIO_P9_DRV3_SEL_MASK                     (0xF << 12)
#define IOMUX_AON_GPIO_P9_DRV3_SEL_SHIFT                    (12)
#define IOMUX_AON_GPIO_P9_DRV4_SEL(n)                       (((n) & 0xF) << 16)
#define IOMUX_AON_GPIO_P9_DRV4_SEL_MASK                     (0xF << 16)
#define IOMUX_AON_GPIO_P9_DRV4_SEL_SHIFT                    (16)
#define IOMUX_AON_GPIO_P9_DRV5_SEL(n)                       (((n) & 0xF) << 20)
#define IOMUX_AON_GPIO_P9_DRV5_SEL_MASK                     (0xF << 20)
#define IOMUX_AON_GPIO_P9_DRV5_SEL_SHIFT                    (20)
#define IOMUX_AON_GPIO_P9_DRV6_SEL(n)                       (((n) & 0xF) << 24)
#define IOMUX_AON_GPIO_P9_DRV6_SEL_MASK                     (0xF << 24)
#define IOMUX_AON_GPIO_P9_DRV6_SEL_SHIFT                    (24)
#define IOMUX_AON_GPIO_P9_DRV7_SEL(n)                       (((n) & 0xF) << 28)
#define IOMUX_AON_GPIO_P9_DRV7_SEL_MASK                     (0xF << 28)
#define IOMUX_AON_GPIO_P9_DRV7_SEL_SHIFT                    (28)

#endif
