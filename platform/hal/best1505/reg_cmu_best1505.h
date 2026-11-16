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
#ifndef __REG_CMU_BEST1505_H__
#define __REG_CMU_BEST1505_H__

#include "plat_types.h"

struct CMU_T {
    __IO uint32_t HCLK_ENABLE;      // 0x00
    __IO uint32_t HCLK_DISABLE;     // 0x04
    __IO uint32_t PCLK_ENABLE;      // 0x08
    __IO uint32_t PCLK_DISABLE;     // 0x0C
    __IO uint32_t OCLK_ENABLE;      // 0x10
    __IO uint32_t OCLK_DISABLE;     // 0x14
    __IO uint32_t HCLK_MODE;        // 0x18
    __IO uint32_t PCLK_MODE;        // 0x1C
    __IO uint32_t OCLK_MODE;        // 0x20
    __IO uint32_t REG_RAM_CFG;      // 0x24
    __IO uint32_t HRESET_PULSE;     // 0x28
    __IO uint32_t PRESET_PULSE;     // 0x2C
    __IO uint32_t ORESET_PULSE;     // 0x30
    __IO uint32_t HRESET_SET;       // 0x34
    __IO uint32_t HRESET_CLR;       // 0x38
    __IO uint32_t PRESET_SET;       // 0x3C
    __IO uint32_t PRESET_CLR;       // 0x40
    __IO uint32_t ORESET_SET;       // 0x44
    __IO uint32_t ORESET_CLR;       // 0x48
    __IO uint32_t TIMER0_CLK;       // 0x4C
    __IO uint32_t BOOTMODE;         // 0x50
    __IO uint32_t MCU_TIMER;        // 0x54
    __IO uint32_t SLEEP;            // 0x58
    __IO uint32_t PERIPH_CLK;       // 0x5C
    __IO uint32_t SYS_CLK_ENABLE;   // 0x60
    __IO uint32_t SYS_CLK_DISABLE;  // 0x64
    __IO uint32_t ADMA_CH15_REQ;    // 0x68
    __IO uint32_t REG_RAM_CFG1;     // 0x6C
    __IO uint32_t UART_CLK;         // 0x70
    __IO uint32_t I2C_CLK;          // 0x74
    __IO uint32_t MCU2SENS_MASK0;   // 0x78
    __IO uint32_t MCU2SENS_MASK1;   // 0x7C
    __IO uint32_t WRITE_UNLOCK;     // 0x80
    __IO uint32_t WAKEUP_MASK0;     // 0x84
    __IO uint32_t WAKEUP_MASK1;     // 0x88
    __IO uint32_t WAKEUP_CLK_CFG;   // 0x8C
    __IO uint32_t TIMER1_CLK;       // 0x90
    __IO uint32_t TIMER2_CLK;       // 0x94
    __IO uint32_t M33C12M33C0_IRQ_SET; // 0x98
    __IO uint32_t M33C12M33C0_IRQ_CLR; // 0x9C
    __IO uint32_t ISIRQ_SET;        // 0xA0
    __IO uint32_t ISIRQ_CLR;        // 0xA4
    __IO uint32_t SYS_DIV;          // 0xA8
    __IO uint32_t RESERVED_0AC;     // 0xAC
    __IO uint32_t MCU2BT_INTMASK0;  // 0xB0
    __IO uint32_t MCU2BT_INTMASK1;  // 0xB4
    __IO uint32_t M33C02M33C1_IRQ_SET; // 0xB8
    __IO uint32_t M33C02M33C1_IRQ_CLR; // 0xBC
    __IO uint32_t MEMSC[4];         // 0xC0
    __I  uint32_t MEMSC_STATUS;     // 0xD0
    __IO uint32_t ADMA_CH0_4_REQ;   // 0xD4
    __IO uint32_t ADMA_CH5_9_REQ;   // 0xD8
    __IO uint32_t ADMA_CH10_14_REQ; // 0xDC
    __IO uint32_t GDMA_CH0_4_REQ;   // 0xE0
    __IO uint32_t GDMA_CH5_9_REQ;   // 0xE4
    __IO uint32_t GDMA_CH10_14_REQ; // 0xE8
    __IO uint32_t GDMA_CH15_REQ;    // 0xEC
    __IO uint32_t MISC;             // 0xF0
    __IO uint32_t SIMU_RES;         // 0xF4
    __IO uint32_t MISC_0F8;         // 0xF8
    __IO uint32_t RESERVED_0FC;     // 0xFC
    __IO uint32_t DSI_CLK_ENABLE;   // 0x100
    __IO uint32_t DSI_CLK_DISABLE;  // 0x104
    __IO uint32_t CP_VTOR;          // 0x108
    __IO uint32_t I2S0_CLK;         // 0x10C
    __IO uint32_t I2S1_CLK;         // 0x110
    __IO uint32_t REG_RAM_CFG2;     // 0x114
    __IO uint32_t RESERVED_118;     // 0x118
    __IO uint32_t RESERVED_11C;     // 0x11C
    __IO uint32_t RESERVED_120;     // 0x120
    __IO uint32_t RESERVED_124;     // 0x124
    __IO uint32_t MCU2SENS_IRQ_SET; // 0x128
    __IO uint32_t MCU2SENS_IRQ_CLR; // 0x12C
    __IO uint32_t RESERVED_130;     // 0x130
    __IO uint32_t DISPLAY_RF_RET;   // 0x134
    __IO uint32_t WAKEUP_MASK3;     // 0x138
    __IO uint32_t RESERVED_13C;     // 0x13C
    __IO uint32_t XCLK_ENABLE;      // 0x140
    __IO uint32_t XCLK_DISABLE;     // 0x144
    __IO uint32_t XCLK_MODE;        // 0x148
    __IO uint32_t XRESET_PULSE;     // 0x14C
    __IO uint32_t XRESET_SET;       // 0x150
    __IO uint32_t XRESET_CLR;       // 0x154
    __IO uint32_t LCDC_GPU_CLK;     // 0x158
    __IO uint32_t RF_WABL_2P;       // 0x15C
    __IO uint32_t MCU_ISIRQ1_SET;   // 0x160
    __IO uint32_t MCU_ISIRQ1_CLR;   // 0x164
    __IO uint32_t OXCLK_ENABLE;     // 0x168
    __IO uint32_t OXCLK_DISABLE;    // 0x16C
    __IO uint32_t OXCLK_MODE;       // 0x170
    __IO uint32_t OXRESET_SET;      // 0x174
    __IO uint32_t OXRESET_CLR;      // 0x178
    __IO uint32_t OXRESET_PULSE;    // 0x17C
    __IO uint32_t PERIPH_CLK1;      // 0x180
    __IO uint32_t PVT_CFG;          // 0x184
    __IO uint32_t PPI_CFG;          // 0x188
    __IO uint32_t RESERVED_18C;     // 0x18C
    __IO uint32_t MCU_PVT_COUNT;    // 0x190
    __IO uint32_t DIS_PVT_COUNT;    // 0x194
    __IO uint32_t HWRST_DBG;        // 0x198
    __IO uint32_t CORE_DEBUG_SEL;   // 0x19C
    __IO uint32_t CORE0_DEBUG_PORT; // 0x1A0
    __IO uint32_t CORE1_DEBUG_PORT; // 0x1A4
    __IO uint32_t WAKEUP_MASK2;     // 0x1A8
    __IO uint32_t CORE2_DEBUG_PORT; // 0x1AC
    __IO uint32_t M33C02M33C2_IRQ_SET; // 0x1B0
    __IO uint32_t M33C02M33C2_IRQ_CLR; // 0x1B4
    __IO uint32_t M33C12M33C2_IRQ_SET; // 0x1B8
    __IO uint32_t M33C12M33C2_IRQ_CLR; // 0x1BC
    __IO uint32_t RESERVED_1C0;     // 0x1C0
    __IO uint32_t RESERVED_1C4;     // 0x1C4
    __IO uint32_t RESERVED_1C8;     // 0xC8
    __IO uint32_t RESERVED_1CC;     // 0x1CC
    __IO uint32_t M33C22M33C0_IRQ_SET; // 0x1D0
    __IO uint32_t M33C22M33C0_IRQ_CLR; // 0x1D4
    __IO uint32_t M33C22M33C1_IRQ_SET; // 0x1D8
    __IO uint32_t M33C22M33C1_IRQ_CLR; // 0x1DC
    __IO uint32_t PWM01_CLK;        // 0x1E0
    __IO uint32_t PWM23_CLK;        // 0x1E4
    __IO uint32_t PWM45_CLK;        // 0x1E8
    __IO uint32_t PWM67_CLK;        // 0x1EC
    __IO uint32_t MANUAL_EN;        // 0x1F0
    __IO uint32_t M33C1_WAKEUP_MASK;  // 0x1F4
    __IO uint32_t M33C1_WAKEUP_MASK1; // 0x1F8
    __IO uint32_t M33C2_WAKEUP_MASK;  // 0x1FC
    __IO uint32_t M33C2_WAKEUP_MASK1; // 0x200
    __IO uint32_t M33C1_WAKEUP_MASK2; // 0x204
    __IO uint32_t WINTR;            // 0x208
    __IO uint32_t RESERVED_20C;     // 0x20C
    __IO uint32_t RESERVED_210;     // 0x210
    __IO uint32_t BT_SYNC_INTR;     // 0x214
    __IO uint32_t BT_SYNC_INTR_CLR; // 0x218
    __IO uint32_t BT_TOG_TRIG_INTR; // 0x21C
    __IO uint32_t BT_TOG_TRIG_INTR_CLR; // 0x220
    __IO uint32_t DD_TIMER_TRIG;    // 0x224
    __IO uint32_t DD_TIMER_TRIG_I2S0; // 0x228
    __IO uint32_t DD_TIMER_TRIG_I2S1; // 0x22C
    __IO uint32_t DD_TIMER_TRIG_I2S2; // 0x230
    __IO uint32_t DD_TIMER_TRIG_I2S3; // 0x234
    __IO uint32_t RESERVED_238;     // 0x238
    __IO uint32_t RESERVED_23C;     // 0x23C
    __IO uint32_t RD_TIMER_SEL;     // 0x240
    __IO uint32_t BT_TOG_TRIG_MSK;  // 0x244
    __IO uint32_t FAST_TIMER;       // 0x248
    __IO uint32_t FAST_TIMER_SET;   // 0x24C
    __IO uint32_t FAST_TIMER_LOAD;  // 0x250
    __IO uint32_t RESERVED_254[43]; // 0x254
    __IO uint32_t SDIO_SLV_CFG;     // 0x300
    __IO uint32_t SDIO_TEST_IO;     // 0x304
    __IO uint32_t SDIO_TEST_IO_CMD_TX; // 0x308
    __IO uint32_t SDIO_TEST_IO_DATA0_TX; // 0x30c
    __IO uint32_t SDIO_TEST_IO_DATA1_TX; // 0x310
    __IO uint32_t SDIO_TEST_IO_DATA2_TX; // 0x314
    __IO uint32_t SDIO_TEST_IO_DATA3_TX; // 0x318
    __IO uint32_t SDIO_TEST_IO_CMD_RX; // 0x31c
    __IO uint32_t SDIO_TEST_IO_DATA0_RX; // 0x320
    __IO uint32_t SDIO_TEST_IO_DATA1_RX; // 0x324
    __IO uint32_t SDIO_TEST_IO_DATA2_RX; // 0x328
    __IO uint32_t SDIO_TEST_IO_DATA3_RX; // 0x32c
    __IO uint32_t SDIO_TEST_IO_STATUS; // 0x330
    __IO uint32_t RESERVED_334[43];  // 0x334
    __IO uint32_t EMA_CFG;           // 0x3E0
    __IO uint32_t RESERVED_3E4;      // 0x3E4
    __IO uint32_t SDIO_SLV_SLP;      // 0x3E8
};

struct SAVED_CMU_REGS_T {
 uint32_t HCLK_ENABLE;
 uint32_t PCLK_ENABLE;
 uint32_t OCLK_ENABLE;
 uint32_t HCLK_MODE;
 uint32_t PCLK_MODE;
 uint32_t OCLK_MODE;
 uint32_t REG_RAM_CFG;
 uint32_t HRESET_CLR;
 uint32_t PRESET_CLR;
 uint32_t ORESET_CLR;
 uint32_t TIMER0_CLK;
 uint32_t MCU_TIMER;
 uint32_t SLEEP;
 uint32_t PERIPH_CLK;
 uint32_t SYS_CLK_ENABLE;
 uint32_t ADMA_CH15_REQ;
 uint32_t REG_RAM_CFG1;
 uint32_t UART_CLK;
 uint32_t I2C_CLK;
 uint32_t MCU2SENS_MASK0;
 uint32_t MCU2SENS_MASK1;
 uint32_t WAKEUP_CLK_CFG;
 uint32_t TIMER1_CLK;
 uint32_t TIMER2_CLK;
 uint32_t M33C12M33C0_IRQ_SET;
 uint32_t ISIRQ_SET;
 uint32_t SYS_DIV;
 uint32_t MCU2BT_INTMASK0;
 uint32_t MCU2BT_INTMASK1;
 uint32_t M33C02M33C1_IRQ_SET;
 uint32_t ADMA_CH0_4_REQ;
 uint32_t ADMA_CH5_9_REQ;
 uint32_t ADMA_CH10_14_REQ;
 uint32_t GDMA_CH0_4_REQ;
 uint32_t GDMA_CH5_9_REQ;
 uint32_t GDMA_CH10_14_REQ;
 uint32_t GDMA_CH15_REQ;
 uint32_t MISC;
 uint32_t SIMU_RES;
 uint32_t MISC_0F8;
 uint32_t DSI_CLK_ENABLE;
 uint32_t I2S0_CLK;
 uint32_t I2S1_CLK;
 uint32_t REG_RAM_CFG2;
 uint32_t DISPLAY_RF_RET;
 uint32_t WAKEUP_MASK3;
 uint32_t XCLK_ENABLE;
 uint32_t XCLK_MODE;
 uint32_t XRESET_CLR;
 uint32_t LCDC_GPU_CLK;
 uint32_t RF_WABL_2P;
 uint32_t ISIRQ_SET1;
 uint32_t OXCLK_ENABLE;
 uint32_t OXCLK_MODE;
 uint32_t OXRESET_CLR;
 uint32_t PERIPH_CLK1;
 uint32_t PVT_CFG;
 uint32_t PPI_CFG;
 uint32_t CORE_DEBUG_SEL;
 uint32_t WAKEUP_MASK2;
 uint32_t M33C02M33C2_IRQ_SET;
 uint32_t M33C12M33C2_IRQ_SET;
 uint32_t M33C22M33C1_IRQ_SET;
 uint32_t PWM01_CLK;
 uint32_t PWM23_CLK;
 uint32_t PWM45_CLK;
 uint32_t PWM67_CLK;
 uint32_t MANUAL_EN;
 uint32_t M33C1_WAKEUP_MASK;
 uint32_t M33C1_WAKEUP_MASK1;
 uint32_t M33C2_WAKEUP_MASK;
 uint32_t M33C2_WAKEUP_MASK1;
 uint32_t M33C1_WAKEUP_MASK2;
 uint32_t WINTR;
 uint32_t BT_SYNC_INTR;
 uint32_t BT_SYNC_INTR_CLR;
 uint32_t BT_TOG_TRIG_INTR;
 uint32_t BT_TOG_TRIG_INTR_CLR;
 uint32_t RD_TIMER_SEL;
 uint32_t BT_TOG_TRIG_MSK;
 uint32_t SDIO_SLV_CFG;
 uint32_t SDIO_TEST_IO;
 uint32_t SDIO_TEST_IO_CMD_TX;
 uint32_t SDIO_TEST_IO_DATA0_TX;
 uint32_t SDIO_TEST_IO_DATA1_TX;
 uint32_t SDIO_TEST_IO_DATA2_TX;
 uint32_t SDIO_TEST_IO_DATA3_TX;
 uint32_t EMA_CFG;
 uint32_t SDIO_SLV_SLP;
};

// MCU IRQ Origination REG
#define MCU2CP_IRQ_SET                                      M33C02M33C1_IRQ_SET
#define MCU2CP_IRQ_CLR                                      M33C02M33C1_IRQ_CLR
// CP IRQ Origination REG
#define CP2MCU_IRQ_SET                                      M33C12M33C0_IRQ_SET
#define CP2MCU_IRQ_CLR                                      M33C12M33C0_IRQ_CLR

// reg_000
#define CMU_MANUAL_HCLK_ENABLE(n)                           (((n) & 0xFFFFFFFF) << 0)
#define CMU_MANUAL_HCLK_ENABLE_MASK                         (0xFFFFFFFF << 0)
#define CMU_MANUAL_HCLK_ENABLE_SHIFT                        (0)

// reg_004
#define CMU_MANUAL_HCLK_DISABLE(n)                          (((n) & 0xFFFFFFFF) << 0)
#define CMU_MANUAL_HCLK_DISABLE_MASK                        (0xFFFFFFFF << 0)
#define CMU_MANUAL_HCLK_DISABLE_SHIFT                       (0)

// reg_008
#define CMU_MANUAL_PCLK_ENABLE(n)                           (((n) & 0xFFFFFFFF) << 0)
#define CMU_MANUAL_PCLK_ENABLE_MASK                         (0xFFFFFFFF << 0)
#define CMU_MANUAL_PCLK_ENABLE_SHIFT                        (0)

// reg_00c
#define CMU_MANUAL_PCLK_DISABLE(n)                          (((n) & 0xFFFFFFFF) << 0)
#define CMU_MANUAL_PCLK_DISABLE_MASK                        (0xFFFFFFFF << 0)
#define CMU_MANUAL_PCLK_DISABLE_SHIFT                       (0)

// reg_010
#define CMU_MANUAL_OCLK_ENABLE(n)                           (((n) & 0xFFFFFFFF) << 0)
#define CMU_MANUAL_OCLK_ENABLE_MASK                         (0xFFFFFFFF << 0)
#define CMU_MANUAL_OCLK_ENABLE_SHIFT                        (0)

// reg_014
#define CMU_MANUAL_OCLK_DISABLE(n)                          (((n) & 0xFFFFFFFF) << 0)
#define CMU_MANUAL_OCLK_DISABLE_MASK                        (0xFFFFFFFF << 0)
#define CMU_MANUAL_OCLK_DISABLE_SHIFT                       (0)

// reg_018
#define CMU_MODE_HCLK(n)                                    (((n) & 0xFFFFFFFF) << 0)
#define CMU_MODE_HCLK_MASK                                  (0xFFFFFFFF << 0)
#define CMU_MODE_HCLK_SHIFT                                 (0)

// reg_01c
#define CMU_MODE_PCLK(n)                                    (((n) & 0xFFFFFFFF) << 0)
#define CMU_MODE_PCLK_MASK                                  (0xFFFFFFFF << 0)
#define CMU_MODE_PCLK_SHIFT                                 (0)

// reg_020
#define CMU_MODE_OCLK(n)                                    (((n) & 0xFFFFFFFF) << 0)
#define CMU_MODE_OCLK_MASK                                  (0xFFFFFFFF << 0)
#define CMU_MODE_OCLK_SHIFT                                 (0)

// reg_024
#define CMU_RF_RET1N0(n)                                    (((n) & 0xF) << 0)
#define CMU_RF_RET1N0_MASK                                  (0xF << 0)
#define CMU_RF_RET1N0_SHIFT                                 (0)
#define CMU_RF_RET2N0(n)                                    (((n) & 0xF) << 4)
#define CMU_RF_RET2N0_MASK                                  (0xF << 4)
#define CMU_RF_RET2N0_SHIFT                                 (4)
#define CMU_RF_PGEN0(n)                                     (((n) & 0xF) << 8)
#define CMU_RF_PGEN0_MASK                                   (0xF << 8)
#define CMU_RF_PGEN0_SHIFT                                  (8)
#define CMU_RF_RET1N1(n)                                    (((n) & 0xF) << 12)
#define CMU_RF_RET1N1_MASK                                  (0xF << 12)
#define CMU_RF_RET1N1_SHIFT                                 (12)
#define CMU_RF_RET2N1(n)                                    (((n) & 0xF) << 16)
#define CMU_RF_RET2N1_MASK                                  (0xF << 16)
#define CMU_RF_RET2N1_SHIFT                                 (16)
#define CMU_RF_PGEN1(n)                                     (((n) & 0xF) << 20)
#define CMU_RF_PGEN1_MASK                                   (0xF << 20)
#define CMU_RF_PGEN1_SHIFT                                  (20)
#define CMU_RF_EMAA(n)                                      (((n) & 0x7) << 24)
#define CMU_RF_EMAA_MASK                                    (0x7 << 24)
#define CMU_RF_EMAA_SHIFT                                   (24)
#define CMU_RF_EMAB(n)                                      (((n) & 0x7) << 27)
#define CMU_RF_EMAB_MASK                                    (0x7 << 27)
#define CMU_RF_EMAB_SHIFT                                   (27)
#define CMU_RF_EMASA                                        (1 << 30)

// reg_028
#define CMU_HRESETN_PULSE(n)                                (((n) & 0xFFFFFFFF) << 0)
#define CMU_HRESETN_PULSE_MASK                              (0xFFFFFFFF << 0)
#define CMU_HRESETN_PULSE_SHIFT                             (0)

// reg_02c
#define CMU_PRESETN_PULSE(n)                                (((n) & 0xFFFFFFFF) << 0)
#define CMU_PRESETN_PULSE_MASK                              (0xFFFFFFFF << 0)
#define CMU_PRESETN_PULSE_SHIFT                             (0)

// reg_030
#define CMU_ORESETN_PULSE(n)                                (((n) & 0xFFFFFFFF) << 0)
#define CMU_ORESETN_PULSE_MASK                              (0xFFFFFFFF << 0)
#define CMU_ORESETN_PULSE_SHIFT                             (0)

// reg_034
#define CMU_HRESETN_SET(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define CMU_HRESETN_SET_MASK                                (0xFFFFFFFF << 0)
#define CMU_HRESETN_SET_SHIFT                               (0)

// reg_038
#define CMU_HRESETN_CLR(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define CMU_HRESETN_CLR_MASK                                (0xFFFFFFFF << 0)
#define CMU_HRESETN_CLR_SHIFT                               (0)

// reg_03c
#define CMU_PRESETN_SET(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define CMU_PRESETN_SET_MASK                                (0xFFFFFFFF << 0)
#define CMU_PRESETN_SET_SHIFT                               (0)

// reg_040
#define CMU_PRESETN_CLR(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define CMU_PRESETN_CLR_MASK                                (0xFFFFFFFF << 0)
#define CMU_PRESETN_CLR_SHIFT                               (0)

// reg_044
#define CMU_ORESETN_SET(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define CMU_ORESETN_SET_MASK                                (0xFFFFFFFF << 0)
#define CMU_ORESETN_SET_SHIFT                               (0)

// reg_048
#define CMU_ORESETN_CLR(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define CMU_ORESETN_CLR_MASK                                (0xFFFFFFFF << 0)
#define CMU_ORESETN_CLR_SHIFT                               (0)

// reg_04c
#define CMU_CFG_DIV_TIMER00(n)                              (((n) & 0xFFFF) << 0)
#define CMU_CFG_DIV_TIMER00_MASK                            (0xFFFF << 0)
#define CMU_CFG_DIV_TIMER00_SHIFT                           (0)
#define CMU_CFG_DIV_TIMER01(n)                              (((n) & 0xFFFF) << 16)
#define CMU_CFG_DIV_TIMER01_MASK                            (0xFFFF << 16)
#define CMU_CFG_DIV_TIMER01_SHIFT                           (16)

// reg_050
#define CMU_WATCHDOG_RESET                                  (1 << 0)
#define CMU_SOFT_GLOBLE_RESET                               (1 << 1)
#define CMU_RTC_INTR_H                                      (1 << 2)
#define CMU_CHG_INTR_H                                      (1 << 3)
#define CMU_SOFT_BOOT_MODE(n)                               (((n) & 0xFFFFFFF) << 4)
#define CMU_SOFT_BOOT_MODE_MASK                             (0xFFFFFFF << 4)
#define CMU_SOFT_BOOT_MODE_SHIFT                            (4)

// reg_054
#define CMU_MASK_OBS_CODEC_CORE2(n)                         (((n) & 0x3F) << 0)
#define CMU_MASK_OBS_CODEC_CORE2_MASK                       (0x3F << 0)
#define CMU_MASK_OBS_CODEC_CORE2_SHIFT                      (0)
#define CMU_MASK_OBS_GPIO_CORE2(n)                          (((n) & 0x3F) << 6)
#define CMU_MASK_OBS_GPIO_CORE2_MASK                        (0x3F << 6)
#define CMU_MASK_OBS_GPIO_CORE2_SHIFT                       (6)
#define CMU_CFG_HCLK_MCU_OFF_TIMER(n)                       (((n) & 0xFF) << 12)
#define CMU_CFG_HCLK_MCU_OFF_TIMER_MASK                     (0xFF << 12)
#define CMU_CFG_HCLK_MCU_OFF_TIMER_SHIFT                    (12)
#define CMU_HCLK_MCU_ENABLE                                 (1 << 20)
#define CMU_RAM_RETN_UP_EARLY                               (1 << 21)
#define CMU_FLS_SEC_MSK_EN                                  (1 << 22)
#define CMU_DEBUG_REG_SEL(n)                                (((n) & 0xF) << 23)
#define CMU_DEBUG_REG_SEL_MASK                              (0xF << 23)
#define CMU_DEBUG_REG_SEL_SHIFT                             (23)

// reg_058
#define CMU_SLEEP_TIMER(n)                                  (((n) & 0xFFFFFF) << 0)
#define CMU_SLEEP_TIMER_MASK                                (0xFFFFFF << 0)
#define CMU_SLEEP_TIMER_SHIFT                               (0)
#define CMU_SLEEP_TIMER_EN                                  (1 << 24)
#define CMU_DEEPSLEEP_EN                                    (1 << 25)
#define CMU_DEEPSLEEP_ROMRAM_EN                             (1 << 26)
#define CMU_MANUAL_RAM_RETN                                 (1 << 27)
#define CMU_DEEPSLEEP_START                                 (1 << 28)
#define CMU_DEEPSLEEP_MODE                                  (1 << 29)
#define CMU_PU_OSC                                          (1 << 30)
#define CMU_WAKEUP_DEEPSLEEP_L                              (1 << 31)

// reg_05c
#define CMU_CFG_DIV_EMMC(n)                                 (((n) & 0x3) << 0)
#define CMU_CFG_DIV_EMMC_MASK                               (0x3 << 0)
#define CMU_CFG_DIV_EMMC_SHIFT                              (0)
#define CMU_SEL_OSCX2_EMMC                                  (1 << 2)
#define CMU_SEL_PLL_EMMC                                    (1 << 3)
#define CMU_EN_PLL_EMMC                                     (1 << 4)
#define CMU_SEL_32K_TIMER(n)                                (((n) & 0x7) << 5)
#define CMU_SEL_32K_TIMER_MASK                              (0x7 << 5)
#define CMU_SEL_32K_TIMER_SHIFT                             (5)
#define CMU_SEL_32K_WDT                                     (1 << 8)
#define CMU_SEL_TIMER_FAST(n)                               (((n) & 0x7) << 9)
#define CMU_SEL_TIMER_FAST_MASK                             (0x7 << 9)
#define CMU_SEL_TIMER_FAST_SHIFT                            (9)
#define CMU_CFG_CLK_OUT(n)                                  (((n) & 0x1F) << 12)
#define CMU_CFG_CLK_OUT_MASK                                (0x1F << 12)
#define CMU_CFG_CLK_OUT_SHIFT                               (12)
#define CMU_SPI_I2C_DMAREQ_SEL                              (1 << 17)
#define CMU_MASK_OBS(n)                                     (((n) & 0x3F) << 18)
#define CMU_MASK_OBS_MASK                                   (0x3F << 18)
#define CMU_MASK_OBS_SHIFT                                  (18)
#define CMU_JTAG_SEL_CP                                     (1 << 24)
#define CMU_BT_PLAYTIME_STAMP_MASK                          (1 << 25)
#define CMU_BT_PLAYTIME_STAMP1_MASK                         (1 << 26)
#define CMU_BT_PLAYTIME_STAMP2_MASK                         (1 << 27)
#define CMU_BT_PLAYTIME_STAMP3_MASK                         (1 << 28)
#define CMU_SEL_SYS_GT(n)                                   (((n) & 0x3) << 29)
#define CMU_SEL_SYS_GT_MASK                                 (0x3 << 29)
#define CMU_SEL_SYS_GT_SHIFT                                (29)
#define CMU_JTAG_SEL_CP2                                    (1 << 31)

// reg_060
#define CMU_RSTN_DIV_FLS0_ENABLE                            (1 << 0)
#define CMU_SEL_OSCX4_FLS0_ENABLE                           (1 << 1)
#define CMU_SEL_OSCX2_FLS0_ENABLE                           (1 << 2)
#define CMU_SEL_PLL_FLS0_ENABLE                             (1 << 3)
#define CMU_BYPASS_DIV_FLS0_ENABLE                          (1 << 4)
#define CMU_RSTN_DIV_SYS_ENABLE                             (1 << 5)
#define CMU_SEL_OSC_2_SYS_ENABLE                            (1 << 6)
#define CMU_SEL_OSC_4_SYS_ENABLE                            (1 << 7)
#define CMU_SEL_SLOW_SYS_ENABLE                             (1 << 8)
#define CMU_SEL_OSCX2_SYS_ENABLE                            (1 << 9)
#define CMU_SEL_FAST_SYS_ENABLE                             (1 << 10)
#define CMU_SEL_PLL_SYS_ENABLE                              (1 << 11)
#define CMU_BYPASS_DIV_SYS_ENABLE                           (1 << 12)
#define CMU_EN_OSCX2_ENABLE                                 (1 << 13)
#define CMU_PU_OSCX2_ENABLE                                 (1 << 14)
#define CMU_EN_OSCX4_ENABLE                                 (1 << 15)
#define CMU_PU_OSCX4_ENABLE                                 (1 << 16)
#define CMU_EN_PLL_ENABLE                                   (1 << 17)
#define CMU_PU_PLL_ENABLE                                   (1 << 18)
#define CMU_RSTN_DIV_FLS1_ENABLE                            (1 << 19)
#define CMU_SEL_OSCX4_FLS1_ENABLE                           (1 << 20)
#define CMU_SEL_OSCX2_FLS1_ENABLE                           (1 << 21)
#define CMU_SEL_PLL_FLS1_ENABLE                             (1 << 22)
#define CMU_BYPASS_DIV_FLS1_ENABLE                          (1 << 23)
#define CMU_RSTN_DIV_PSRAM_ENABLE                           (1 << 24)
#define CMU_SEL_OSCX4_PSRAM_ENABLE                          (1 << 25)
#define CMU_SEL_OSCX2_PSRAM_ENABLE                          (1 << 26)
#define CMU_SEL_PLL_PSRAM_ENABLE                            (1 << 27)
#define CMU_BYPASS_DIV_PSRAM_ENABLE                         (1 << 28)
#define CMU_SEL_PLL_FLS0_FAST_ENABLE                        (1 << 29)
#define CMU_SEL_PLL_FLS1_FAST_ENABLE                        (1 << 30)

// reg_064
#define CMU_RSTN_DIV_FLS0_DISABLE                           (1 << 0)
#define CMU_SEL_OSCX4_FLS0_DISABLE                          (1 << 1)
#define CMU_SEL_OSCX2_FLS0_DISABLE                          (1 << 2)
#define CMU_SEL_PLL_FLS0_DISABLE                            (1 << 3)
#define CMU_BYPASS_DIV_FLS0_DISABLE                         (1 << 4)
#define CMU_RSTN_DIV_SYS_DISABLE                            (1 << 5)
#define CMU_SEL_OSC_2_SYS_DISABLE                           (1 << 6)
#define CMU_SEL_OSC_4_SYS_DISABLE                           (1 << 7)
#define CMU_SEL_SLOW_SYS_DISABLE                            (1 << 8)
#define CMU_SEL_OSCX2_SYS_DISABLE                           (1 << 9)
#define CMU_SEL_FAST_SYS_DISABLE                            (1 << 10)
#define CMU_SEL_PLL_SYS_DISABLE                             (1 << 11)
#define CMU_BYPASS_DIV_SYS_DISABLE                          (1 << 12)
#define CMU_EN_OSCX2_DISABLE                                (1 << 13)
#define CMU_PU_OSCX2_DISABLE                                (1 << 14)
#define CMU_EN_OSCX4_DISABLE                                (1 << 15)
#define CMU_PU_OSCX4_DISABLE                                (1 << 16)
#define CMU_EN_PLL_DISABLE                                  (1 << 17)
#define CMU_PU_PLL_DISABLE                                  (1 << 18)
#define CMU_RSTN_DIV_FLS1_DISABLE                           (1 << 19)
#define CMU_SEL_OSCX4_FLS1_DISABLE                          (1 << 20)
#define CMU_SEL_OSCX2_FLS1_DISABLE                          (1 << 21)
#define CMU_SEL_PLL_FLS1_DISABLE                            (1 << 22)
#define CMU_BYPASS_DIV_FLS1_DISABLE                         (1 << 23)
#define CMU_RSTN_DIV_PSRAM_DISABLE                          (1 << 24)
#define CMU_SEL_OSCX4_PSRAM_DISABLE                         (1 << 25)
#define CMU_SEL_OSCX2_PSRAM_DISABLE                         (1 << 26)
#define CMU_SEL_PLL_PSRAM_DISABLE                           (1 << 27)
#define CMU_BYPASS_DIV_PSRAM_DISABLE                        (1 << 28)
#define CMU_SEL_PLL_FLS0_FAST_DISABLE                       (1 << 29)
#define CMU_SEL_PLL_FLS1_FAST_DISABLE                       (1 << 30)

// reg_068
#define CMU_ADMA_CH15_REQ_IDX(n)                            (((n) & 0x3F) << 0)
#define CMU_ADMA_CH15_REQ_IDX_MASK                          (0x3F << 0)
#define CMU_ADMA_CH15_REQ_IDX_SHIFT                         (0)
#define CMU_MASK_OBS_CODEC_CORE1(n)                         (((n) & 0x3F) << 6)
#define CMU_MASK_OBS_CODEC_CORE1_MASK                       (0x3F << 6)
#define CMU_MASK_OBS_CODEC_CORE1_SHIFT                      (6)
#define CMU_MASK_OBS_GPIO_CORE0(n)                          (((n) & 0x3F) << 12)
#define CMU_MASK_OBS_GPIO_CORE0_MASK                        (0x3F << 12)
#define CMU_MASK_OBS_GPIO_CORE0_SHIFT                       (12)
#define CMU_MASK_OBS_GPIO_CORE1(n)                          (((n) & 0x3F) << 18)
#define CMU_MASK_OBS_GPIO_CORE1_MASK                        (0x3F << 18)
#define CMU_MASK_OBS_GPIO_CORE1_SHIFT                       (18)
#define CMU_CFG_DIV_SDMMC(n)                                (((n) & 0x3) << 24)
#define CMU_CFG_DIV_SDMMC_MASK                              (0x3 << 24)
#define CMU_CFG_DIV_SDMMC_SHIFT                             (24)
#define CMU_SEL_OSCX2_SDMMC                                 (1 << 26)
#define CMU_SEL_PLL_SDMMC                                   (1 << 27)
#define CMU_EN_PLL_SDMMC                                    (1 << 28)

// reg_06c
#define CMU_ROM_RTSEL(n)                                    (((n) & 0x3) << 0)
#define CMU_ROM_RTSEL_MASK                                  (0x3 << 0)
#define CMU_ROM_RTSEL_SHIFT                                 (0)
#define CMU_ROM_PTSEL(n)                                    (((n) & 0x3) << 2)
#define CMU_ROM_PTSEL_MASK                                  (0x3 << 2)
#define CMU_ROM_PTSEL_SHIFT                                 (2)
#define CMU_ROM_TRB(n)                                      (((n) & 0x3) << 4)
#define CMU_ROM_TRB_MASK                                    (0x3 << 4)
#define CMU_ROM_TRB_SHIFT                                   (4)
#define CMU_ROM_PGEN                                        (1 << 6)
#define CMU_RF2_RET1N0(n)                                   (((n) & 0x3) << 7)
#define CMU_RF2_RET1N0_MASK                                 (0x3 << 7)
#define CMU_RF2_RET1N0_SHIFT                                (7)
#define CMU_RF2_RET2N0(n)                                   (((n) & 0x3) << 9)
#define CMU_RF2_RET2N0_MASK                                 (0x3 << 9)
#define CMU_RF2_RET2N0_SHIFT                                (9)
#define CMU_RF2_PGEN0(n)                                    (((n) & 0x3) << 11)
#define CMU_RF2_PGEN0_MASK                                  (0x3 << 11)
#define CMU_RF2_PGEN0_SHIFT                                 (11)
#define CMU_RF2_RET1N1(n)                                   (((n) & 0x3) << 13)
#define CMU_RF2_RET1N1_MASK                                 (0x3 << 13)
#define CMU_RF2_RET1N1_SHIFT                                (13)
#define CMU_RF2_RET2N1(n)                                   (((n) & 0x3) << 15)
#define CMU_RF2_RET2N1_MASK                                 (0x3 << 15)
#define CMU_RF2_RET2N1_SHIFT                                (15)
#define CMU_RF2_PGEN1(n)                                    (((n) & 0x3) << 17)
#define CMU_RF2_PGEN1_MASK                                  (0x3 << 17)
#define CMU_RF2_PGEN1_SHIFT                                 (17)
#define CMU_RF_EMA(n)                                       (((n) & 0x7) << 19)
#define CMU_RF_EMA_MASK                                     (0x7 << 19)
#define CMU_RF_EMA_SHIFT                                    (19)
#define CMU_RF_EMAW(n)                                      (((n) & 0x3) << 22)
#define CMU_RF_EMAW_MASK                                    (0x3 << 22)
#define CMU_RF_EMAW_SHIFT                                   (22)
#define CMU_RF_WABL                                         (1 << 24)
#define CMU_RF_WABLM(n)                                     (((n) & 0x3) << 25)
#define CMU_RF_WABLM_MASK                                   (0x3 << 25)
#define CMU_RF_WABLM_SHIFT                                  (25)
#define CMU_RF_EMAS                                         (1 << 27)
#define CMU_RF_RAWL                                         (1 << 28)
#define CMU_RF_RAWLM(n)                                     (((n) & 0x3) << 29)
#define CMU_RF_RAWLM_MASK                                   (0x3 << 29)
#define CMU_RF_RAWLM_SHIFT                                  (29)

// reg_070
#define CMU_CFG_DIV_UART0(n)                                (((n) & 0x3) << 0)
#define CMU_CFG_DIV_UART0_MASK                              (0x3 << 0)
#define CMU_CFG_DIV_UART0_SHIFT                             (0)
#define CMU_SEL_OSCX2_UART0                                 (1 << 2)
#define CMU_SEL_PLL_UART0                                   (1 << 3)
#define CMU_EN_PLL_UART0                                    (1 << 4)
#define CMU_CFG_DIV_UART1(n)                                (((n) & 0x3) << 5)
#define CMU_CFG_DIV_UART1_MASK                              (0x3 << 5)
#define CMU_CFG_DIV_UART1_SHIFT                             (5)
#define CMU_SEL_OSCX2_UART1                                 (1 << 7)
#define CMU_SEL_PLL_UART1                                   (1 << 8)
#define CMU_EN_PLL_UART1                                    (1 << 9)
#define CMU_CFG_DIV_UART2(n)                                (((n) & 0x3) << 10)
#define CMU_CFG_DIV_UART2_MASK                              (0x3 << 10)
#define CMU_CFG_DIV_UART2_SHIFT                             (10)
#define CMU_SEL_OSCX2_UART2                                 (1 << 12)
#define CMU_SEL_PLL_UART2                                   (1 << 13)
#define CMU_EN_PLL_UART2                                    (1 << 14)
#define CMU_CFG_DIV_DSI(n)                                  (((n) & 0x3) << 15)
#define CMU_CFG_DIV_DSI_MASK                                (0x3 << 15)
#define CMU_CFG_DIV_DSI_SHIFT                               (15)
#define CMU_SEL_PLL_SOURCE(n)                               (((n) & 0x3) << 17)
#define CMU_SEL_PLL_SOURCE_MASK                             (0x3 << 17)
#define CMU_SEL_PLL_SOURCE_SHIFT                            (17)
#define CMU_REG_CORE0_AUTO_GATE_EN                          (1 << 19)
#define CMU_SEL_SDIO_SLV_OSCX4                              (1 << 20)
#define CMU_REG_CORE1_AUTO_GATE_EN                          (1 << 21)
#define CMU_REG_CORE2_AUTO_GATE_EN                          (1 << 22)
#define CMU_CORE0_IDLE_FLAG                                 (1 << 23)
#define CMU_CORE1_IDLE_FLAG                                 (1 << 24)
#define CMU_CORE2_IDLE_FLAG                                 (1 << 25)
#define CMU_CORE0_DEEPSLEEP_IRQMASK                         (1 << 26)
#define CMU_CORE1_DEEPSLEEP_IRQMASK                         (1 << 27)
#define CMU_CORE2_DEEPSLEEP_IRQMASK                         (1 << 28)
#define CMU_SEL_OSCX8_MCU                                   (1 << 29)

// reg_074
#define CMU_CFG_DIV_I2C(n)                                  (((n) & 0x3) << 0)
#define CMU_CFG_DIV_I2C_MASK                                (0x3 << 0)
#define CMU_CFG_DIV_I2C_SHIFT                               (0)
#define CMU_SEL_OSC_I2C                                     (1 << 2)
#define CMU_SEL_OSCX2_I2C                                   (1 << 3)
#define CMU_SEL_PLL_I2C                                     (1 << 4)
#define CMU_EN_PLL_I2C                                      (1 << 5)
#define CMU_POL_CLK_PCM_IN                                  (1 << 6)
#define CMU_SEL_PCM_CLKIN                                   (1 << 7)
#define CMU_EN_CLK_PCM_OUT                                  (1 << 8)
#define CMU_POL_CLK_PCM_OUT                                 (1 << 9)
#define CMU_POL_CLK_I2S0_IN                                 (1 << 10)
#define CMU_SEL_I2S0_CLKIN                                  (1 << 11)
#define CMU_EN_CLK_I2S0_OUT                                 (1 << 12)
#define CMU_POL_CLK_I2S0_OUT                                (1 << 13)
#define CMU_FORCE_PU_OFF                                    (1 << 14)
#define CMU_LOCK_CPU_EN                                     (1 << 15)
#define CMU_SEL_ROM_FAST                                    (1 << 16)
#define CMU_POL_CLK_I2S1_IN                                 (1 << 17)
#define CMU_SEL_I2S1_CLKIN                                  (1 << 18)
#define CMU_EN_CLK_I2S1_OUT                                 (1 << 19)
#define CMU_POL_CLK_I2S1_OUT                                (1 << 20)
#define CMU_EN_I2S_MCLK                                     (1 << 21)
#define CMU_SEL_I2S_MCLK(n)                                 (((n) & 0x7) << 22)
#define CMU_SEL_I2S_MCLK_MASK                               (0x7 << 22)
#define CMU_SEL_I2S_MCLK_SHIFT                              (22)
#define CMU_POL_CLK_DSI_IN                                  (1 << 25)

// reg_078
#define CMU_MCU2SENS_INTISR_MASK0(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_MCU2SENS_INTISR_MASK0_MASK                      (0xFFFFFFFF << 0)
#define CMU_MCU2SENS_INTISR_MASK0_SHIFT                     (0)

#define CMU_CAP_INTISR_MASK                                 (1 << 25)

// reg_07c
#define CMU_MCU2SENS_INTISR_MASK1(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_MCU2SENS_INTISR_MASK1_MASK                      (0xFFFFFFFF << 0)
#define CMU_MCU2SENS_INTISR_MASK1_SHIFT                     (0)

// reg_080
#define CMU_WRITE_UNLOCK_H                                  (1 << 0)
#define CMU_WRITE_UNLOCK_STATUS                             (1 << 1)

// reg_084
#define CMU_WAKEUP_IRQ_MASK0(n)                             (((n) & 0xFFFFFFFF) << 0)
#define CMU_WAKEUP_IRQ_MASK0_MASK                           (0xFFFFFFFF << 0)
#define CMU_WAKEUP_IRQ_MASK0_SHIFT                          (0)

// reg_088
#define CMU_WAKEUP_IRQ_MASK1(n)                             (((n) & 0xFFFFFFFF) << 0)
#define CMU_WAKEUP_IRQ_MASK1_MASK                           (0xFFFFFFFF << 0)
#define CMU_WAKEUP_IRQ_MASK1_SHIFT                          (0)

// reg_08c
#define CMU_TIMER_WTPLL(n)                                  (((n) & 0xF) << 0)
#define CMU_TIMER_WTPLL_MASK                                (0xF << 0)
#define CMU_TIMER_WTPLL_SHIFT                               (0)
#define CMU_LPU_AUTO_SWITCH26                               (1 << 4)
#define CMU_LPU_AUTO_SWITCHPLL                              (1 << 5)
#define CMU_LPU_AUTO_MID                                    (1 << 6)
#define CMU_LPU_STATUS_26M                                  (1 << 7)
#define CMU_LPU_STATUS_PLL                                  (1 << 8)

// reg_090
#define CMU_CFG_DIV_TIMER10(n)                              (((n) & 0xFFFF) << 0)
#define CMU_CFG_DIV_TIMER10_MASK                            (0xFFFF << 0)
#define CMU_CFG_DIV_TIMER10_SHIFT                           (0)
#define CMU_CFG_DIV_TIMER11(n)                              (((n) & 0xFFFF) << 16)
#define CMU_CFG_DIV_TIMER11_MASK                            (0xFFFF << 16)
#define CMU_CFG_DIV_TIMER11_SHIFT                           (16)

// reg_094
#define CMU_CFG_DIV_TIMER20(n)                              (((n) & 0xFFFF) << 0)
#define CMU_CFG_DIV_TIMER20_MASK                            (0xFFFF << 0)
#define CMU_CFG_DIV_TIMER20_SHIFT                           (0)
#define CMU_CFG_DIV_TIMER21(n)                              (((n) & 0xFFFF) << 16)
#define CMU_CFG_DIV_TIMER21_MASK                            (0xFFFF << 16)
#define CMU_CFG_DIV_TIMER21_SHIFT                           (16)

// reg_098
#define CMU_MCU2CP_DATA_DONE_SET                            (1 << 0)
#define CMU_MCU2CP_DATA1_DONE_SET                           (1 << 1)
#define CMU_MCU2CP_DATA2_DONE_SET                           (1 << 2)
#define CMU_MCU2CP_DATA3_DONE_SET                           (1 << 3)
#define CMU_CP2MCU_DATA_IND_SET                             (1 << 4)
#define CMU_CP2MCU_DATA1_IND_SET                            (1 << 5)
#define CMU_CP2MCU_DATA2_IND_SET                            (1 << 6)
#define CMU_CP2MCU_DATA3_IND_SET                            (1 << 7)

#define CMU_M33C0_2_M33C1_DATA_DONE_SET                     (1 << 0)
#define CMU_M33C0_2_M33C1_DATA1_DONE_SET                    (1 << 1)
#define CMU_M33C0_2_M33C1_DATA2_DONE_SET                    (1 << 2)
#define CMU_M33C0_2_M33C1_DATA3_DONE_SET                    (1 << 3)
#define CMU_M33C1_2_M33C0_DATA_IND_SET                      (1 << 4)
#define CMU_M33C1_2_M33C0_DATA1_IND_SET                     (1 << 5)
#define CMU_M33C1_2_M33C0_DATA2_IND_SET                     (1 << 6)
#define CMU_M33C1_2_M33C0_DATA3_IND_SET                     (1 << 7)

// reg_09c
#define CMU_MCU2CP_DATA_DONE_CLR                            (1 << 0)
#define CMU_MCU2CP_DATA1_DONE_CLR                           (1 << 1)
#define CMU_MCU2CP_DATA2_DONE_CLR                           (1 << 2)
#define CMU_MCU2CP_DATA3_DONE_CLR                           (1 << 3)
#define CMU_CP2MCU_DATA_IND_CLR                             (1 << 4)
#define CMU_CP2MCU_DATA1_IND_CLR                            (1 << 5)
#define CMU_CP2MCU_DATA2_IND_CLR                            (1 << 6)
#define CMU_CP2MCU_DATA3_IND_CLR                            (1 << 7)

#define CMU_M33C0_2_M33C1_DATA_DONE_CLR                     (1 << 0)
#define CMU_M33C0_2_M33C1_DATA1_DONE_CLR                    (1 << 1)
#define CMU_M33C0_2_M33C1_DATA2_DONE_CLR                    (1 << 2)
#define CMU_M33C0_2_M33C1_DATA3_DONE_CLR                    (1 << 3)
#define CMU_M33C1_2_M33C0_DATA_IND_CLR                      (1 << 4)
#define CMU_M33C1_2_M33C0_DATA1_IND_CLR                     (1 << 5)
#define CMU_M33C1_2_M33C0_DATA2_IND_CLR                     (1 << 6)
#define CMU_M33C1_2_M33C0_DATA3_IND_CLR                     (1 << 7)

// reg_0a0
#define CMU_BT2MCU_DATA_DONE_SET                            (1 << 0)
#define CMU_BT2MCU_DATA1_DONE_SET                           (1 << 1)
#define CMU_MCU2BT_DATA_IND_SET                             (1 << 2)
#define CMU_MCU2BT_DATA1_IND_SET                            (1 << 3)
#define CMU_BT_ALLIRQ_MASK_SET                              (1 << 4)
#define CMU_BT_PLAYTIME_STAMP_INTR                          (1 << 5)
#define CMU_BT_PLAYTIME_STAMP1_INTR                         (1 << 6)
#define CMU_BT_PLAYTIME_STAMP2_INTR                         (1 << 7)
#define CMU_BT_PLAYTIME_STAMP3_INTR                         (1 << 8)
#define CMU_BT_PLAYTIME_STAMP_INTR_MSK                      (1 << 9)
#define CMU_BT_PLAYTIME_STAMP1_INTR_MSK                     (1 << 10)
#define CMU_BT_PLAYTIME_STAMP2_INTR_MSK                     (1 << 11)
#define CMU_BT_PLAYTIME_STAMP3_INTR_MSK                     (1 << 12)
#define CMU_BT2MCU_DATA_MSK_SET                             (1 << 13)
#define CMU_BT2MCU_DATA1_MSK_SET                            (1 << 14)
#define CMU_MCU2BT_DATA_MSK_SET                             (1 << 15)
#define CMU_MCU2BT_DATA1_MSK_SET                            (1 << 16)
#define CMU_BT2MCU_DATA_INTR                                (1 << 17)
#define CMU_BT2MCU_DATA1_INTR                               (1 << 18)
#define CMU_MCU2BT_DATA_INTR                                (1 << 19)
#define CMU_MCU2BT_DATA1_INTR                               (1 << 20)
#define CMU_BT2MCU_DATA_INTR_MSK                            (1 << 21)
#define CMU_BT2MCU_DATA1_INTR_MSK                           (1 << 22)
#define CMU_MCU2BT_DATA_INTR_MSK                            (1 << 23)
#define CMU_MCU2BT_DATA1_INTR_MSK                           (1 << 24)
#define CMU_SENS_ALLIRQ_MASK_SET                            (1 << 25)

// reg_0a4
#define CMU_BT2MCU_DATA_DONE_CLR                            (1 << 0)
#define CMU_BT2MCU_DATA1_DONE_CLR                           (1 << 1)
#define CMU_MCU2BT_DATA_IND_CLR                             (1 << 2)
#define CMU_MCU2BT_DATA1_IND_CLR                            (1 << 3)
#define CMU_BT_ALLIRQ_MASK_CLR                              (1 << 4)
#define CMU_BT_PLAYTIME_STAMP_INTR_CLR                      (1 << 5)
#define CMU_BT_PLAYTIME_STAMP1_INTR_CLR                     (1 << 6)
#define CMU_BT_PLAYTIME_STAMP2_INTR_CLR                     (1 << 7)
#define CMU_BT_PLAYTIME_STAMP3_INTR_CLR                     (1 << 8)
#define CMU_BT2MCU_DATA_MSK_CLR                             (1 << 13)
#define CMU_BT2MCU_DATA1_MSK_CLR                            (1 << 14)
#define CMU_MCU2BT_DATA_MSK_CLR                             (1 << 15)
#define CMU_MCU2BT_DATA1_MSK_CLR                            (1 << 16)
#define CMU_SENS_ALLIRQ_MASK_CLR                            (1 << 25)

// reg_0a8
#define CMU_CFG_DIV_SYS(n)                                  (((n) & 0x3) << 0)
#define CMU_CFG_DIV_SYS_MASK                                (0x3 << 0)
#define CMU_CFG_DIV_SYS_SHIFT                               (0)
#define CMU_SEL_SMP_MCU(n)                                  (((n) & 0xF) << 2)
#define CMU_SEL_SMP_MCU_MASK                                (0xF << 2)
#define CMU_SEL_SMP_MCU_SHIFT                               (2)
#define CMU_CFG_DIV_FLS0(n)                                 (((n) & 0x3) << 6)
#define CMU_CFG_DIV_FLS0_MASK                               (0x3 << 6)
#define CMU_CFG_DIV_FLS0_SHIFT                              (6)
#define CMU_CFG_DIV_FLS1(n)                                 (((n) & 0x3) << 8)
#define CMU_CFG_DIV_FLS1_MASK                               (0x3 << 8)
#define CMU_CFG_DIV_FLS1_SHIFT                              (8)
#define CMU_SEL_USB_6M                                      (1 << 10)
#define CMU_SEL_USB_SRC                                     (1 << 11)
#define CMU_POL_CLK_USB                                     (1 << 12)
#define CMU_USB_ID                                          (1 << 13)
#define CMU_CFG_DIV_PCLK(n)                                 (((n) & 0x3) << 14)
#define CMU_CFG_DIV_PCLK_MASK                               (0x3 << 14)
#define CMU_CFG_DIV_PCLK_SHIFT                              (14)
#define CMU_CFG_DIV_SPI1(n)                                 (((n) & 0x3) << 16)
#define CMU_CFG_DIV_SPI1_MASK                               (0x3 << 16)
#define CMU_CFG_DIV_SPI1_SHIFT                              (16)
#define CMU_SEL_OSCX2_SPI1                                  (1 << 18)
#define CMU_SEL_PLL_SPI1                                    (1 << 19)
#define CMU_EN_PLL_SPI1                                     (1 << 20)
#define CMU_SEL_OSCX2_SPI2                                  (1 << 21)
#define CMU_DSD_PCM_DMAREQ_SEL                              (1 << 22)
#define CMU_CFG_DIV_PSRAM(n)                                (((n) & 0x3) << 23)
#define CMU_CFG_DIV_PSRAM_MASK                              (0x3 << 23)
#define CMU_CFG_DIV_PSRAM_SHIFT                             (23)

// reg_0b0
#define CMU_MCU2BT_INTISR_MASK0(n)                          (((n) & 0xFFFFFFFF) << 0)
#define CMU_MCU2BT_INTISR_MASK0_MASK                        (0xFFFFFFFF << 0)
#define CMU_MCU2BT_INTISR_MASK0_SHIFT                       (0)

// reg_0b4
#define CMU_MCU2BT_INTISR_MASK1(n)                          (((n) & 0xFFFFFFFF) << 0)
#define CMU_MCU2BT_INTISR_MASK1_MASK                        (0xFFFFFFFF << 0)
#define CMU_MCU2BT_INTISR_MASK1_SHIFT                       (0)

// reg_0b8
#define CMU_CP2MCU_DATA_DONE_SET                            (1 << 0)
#define CMU_CP2MCU_DATA1_DONE_SET                           (1 << 1)
#define CMU_CP2MCU_DATA2_DONE_SET                           (1 << 2)
#define CMU_CP2MCU_DATA3_DONE_SET                           (1 << 3)
#define CMU_MCU2CP_DATA_IND_SET                             (1 << 4)
#define CMU_MCU2CP_DATA1_IND_SET                            (1 << 5)
#define CMU_MCU2CP_DATA2_IND_SET                            (1 << 6)
#define CMU_MCU2CP_DATA3_IND_SET                            (1 << 7)

#define CMU_M33C1_2_M33C0_DATA_DONE_SET                     (1 << 0)
#define CMU_M33C1_2_M33C0_DATA1_DONE_SET                    (1 << 1)
#define CMU_M33C1_2_M33C0_DATA2_DONE_SET                    (1 << 2)
#define CMU_M33C1_2_M33C0_DATA3_DONE_SET                    (1 << 3)
#define CMU_M33C0_2_M33C1_DATA_IND_SET                      (1 << 4)
#define CMU_M33C0_2_M33C1_DATA1_IND_SET                     (1 << 5)
#define CMU_M33C0_2_M33C1_DATA2_IND_SET                     (1 << 6)
#define CMU_M33C0_2_M33C1_DATA3_IND_SET                     (1 << 7)

// reg_0bc
#define CMU_CP2MCU_DATA_DONE_CLR                            (1 << 0)
#define CMU_CP2MCU_DATA1_DONE_CLR                           (1 << 1)
#define CMU_CP2MCU_DATA2_DONE_CLR                           (1 << 2)
#define CMU_CP2MCU_DATA3_DONE_CLR                           (1 << 3)
#define CMU_MCU2CP_DATA_IND_CLR                             (1 << 4)
#define CMU_MCU2CP_DATA1_IND_CLR                            (1 << 5)
#define CMU_MCU2CP_DATA2_IND_CLR                            (1 << 6)
#define CMU_MCU2CP_DATA3_IND_CLR                            (1 << 7)

#define CMU_M33C1_2_M33C0_DATA_DONE_CLR                     (1 << 0)
#define CMU_M33C1_2_M33C0_DATA1_DONE_CLR                    (1 << 1)
#define CMU_M33C1_2_M33C0_DATA2_DONE_CLR                    (1 << 2)
#define CMU_M33C1_2_M33C0_DATA3_DONE_CLR                    (1 << 3)
#define CMU_M33C0_2_M33C1_DATA_IND_CLR                      (1 << 4)
#define CMU_M33C0_2_M33C1_DATA1_IND_CLR                     (1 << 5)
#define CMU_M33C0_2_M33C1_DATA2_IND_CLR                     (1 << 6)
#define CMU_M33C0_2_M33C1_DATA3_IND_CLR                     (1 << 7)

// reg_0c0
#define CMU_MEMSC0                                          (1 << 0)

// reg_0c4
#define CMU_MEMSC1                                          (1 << 0)

// reg_0c8
#define CMU_MEMSC2                                          (1 << 0)

// reg_0cc
#define CMU_MEMSC3                                          (1 << 0)

// reg_0d0
#define CMU_MEMSC_STATUS0                                   (1 << 0)
#define CMU_MEMSC_STATUS1                                   (1 << 1)
#define CMU_MEMSC_STATUS2                                   (1 << 2)
#define CMU_MEMSC_STATUS3                                   (1 << 3)

// reg_0d4
#define CMU_ADMA_CH0_REQ_IDX(n)                             (((n) & 0x3F) << 0)
#define CMU_ADMA_CH0_REQ_IDX_MASK                           (0x3F << 0)
#define CMU_ADMA_CH0_REQ_IDX_SHIFT                          (0)
#define CMU_ADMA_CH1_REQ_IDX(n)                             (((n) & 0x3F) << 6)
#define CMU_ADMA_CH1_REQ_IDX_MASK                           (0x3F << 6)
#define CMU_ADMA_CH1_REQ_IDX_SHIFT                          (6)
#define CMU_ADMA_CH2_REQ_IDX(n)                             (((n) & 0x3F) << 12)
#define CMU_ADMA_CH2_REQ_IDX_MASK                           (0x3F << 12)
#define CMU_ADMA_CH2_REQ_IDX_SHIFT                          (12)
#define CMU_ADMA_CH3_REQ_IDX(n)                             (((n) & 0x3F) << 18)
#define CMU_ADMA_CH3_REQ_IDX_MASK                           (0x3F << 18)
#define CMU_ADMA_CH3_REQ_IDX_SHIFT                          (18)
#define CMU_ADMA_CH4_REQ_IDX(n)                             (((n) & 0x3F) << 24)
#define CMU_ADMA_CH4_REQ_IDX_MASK                           (0x3F << 24)
#define CMU_ADMA_CH4_REQ_IDX_SHIFT                          (24)

// reg_0d8
#define CMU_ADMA_CH5_REQ_IDX(n)                             (((n) & 0x3F) << 0)
#define CMU_ADMA_CH5_REQ_IDX_MASK                           (0x3F << 0)
#define CMU_ADMA_CH5_REQ_IDX_SHIFT                          (0)
#define CMU_ADMA_CH6_REQ_IDX(n)                             (((n) & 0x3F) << 6)
#define CMU_ADMA_CH6_REQ_IDX_MASK                           (0x3F << 6)
#define CMU_ADMA_CH6_REQ_IDX_SHIFT                          (6)
#define CMU_ADMA_CH7_REQ_IDX(n)                             (((n) & 0x3F) << 12)
#define CMU_ADMA_CH7_REQ_IDX_MASK                           (0x3F << 12)
#define CMU_ADMA_CH7_REQ_IDX_SHIFT                          (12)
#define CMU_ADMA_CH8_REQ_IDX(n)                             (((n) & 0x3F) << 18)
#define CMU_ADMA_CH8_REQ_IDX_MASK                           (0x3F << 18)
#define CMU_ADMA_CH8_REQ_IDX_SHIFT                          (18)
#define CMU_ADMA_CH9_REQ_IDX(n)                             (((n) & 0x3F) << 24)
#define CMU_ADMA_CH9_REQ_IDX_MASK                           (0x3F << 24)
#define CMU_ADMA_CH9_REQ_IDX_SHIFT                          (24)

// reg_0dc
#define CMU_ADMA_CH10_REQ_IDX(n)                            (((n) & 0x3F) << 0)
#define CMU_ADMA_CH10_REQ_IDX_MASK                          (0x3F << 0)
#define CMU_ADMA_CH10_REQ_IDX_SHIFT                         (0)
#define CMU_ADMA_CH11_REQ_IDX(n)                            (((n) & 0x3F) << 6)
#define CMU_ADMA_CH11_REQ_IDX_MASK                          (0x3F << 6)
#define CMU_ADMA_CH11_REQ_IDX_SHIFT                         (6)
#define CMU_ADMA_CH12_REQ_IDX(n)                            (((n) & 0x3F) << 12)
#define CMU_ADMA_CH12_REQ_IDX_MASK                          (0x3F << 12)
#define CMU_ADMA_CH12_REQ_IDX_SHIFT                         (12)
#define CMU_ADMA_CH13_REQ_IDX(n)                            (((n) & 0x3F) << 18)
#define CMU_ADMA_CH13_REQ_IDX_MASK                          (0x3F << 18)
#define CMU_ADMA_CH13_REQ_IDX_SHIFT                         (18)
#define CMU_ADMA_CH14_REQ_IDX(n)                            (((n) & 0x3F) << 24)
#define CMU_ADMA_CH14_REQ_IDX_MASK                          (0x3F << 24)
#define CMU_ADMA_CH14_REQ_IDX_SHIFT                         (24)

// reg_0e0
#define CMU_GDMA_CH0_REQ_IDX(n)                             (((n) & 0x3F) << 0)
#define CMU_GDMA_CH0_REQ_IDX_MASK                           (0x3F << 0)
#define CMU_GDMA_CH0_REQ_IDX_SHIFT                          (0)
#define CMU_GDMA_CH1_REQ_IDX(n)                             (((n) & 0x3F) << 6)
#define CMU_GDMA_CH1_REQ_IDX_MASK                           (0x3F << 6)
#define CMU_GDMA_CH1_REQ_IDX_SHIFT                          (6)
#define CMU_GDMA_CH2_REQ_IDX(n)                             (((n) & 0x3F) << 12)
#define CMU_GDMA_CH2_REQ_IDX_MASK                           (0x3F << 12)
#define CMU_GDMA_CH2_REQ_IDX_SHIFT                          (12)
#define CMU_GDMA_CH3_REQ_IDX(n)                             (((n) & 0x3F) << 18)
#define CMU_GDMA_CH3_REQ_IDX_MASK                           (0x3F << 18)
#define CMU_GDMA_CH3_REQ_IDX_SHIFT                          (18)
#define CMU_GDMA_CH4_REQ_IDX(n)                             (((n) & 0x3F) << 24)
#define CMU_GDMA_CH4_REQ_IDX_MASK                           (0x3F << 24)
#define CMU_GDMA_CH4_REQ_IDX_SHIFT                          (24)

// reg_0e4
#define CMU_GDMA_CH5_REQ_IDX(n)                             (((n) & 0x3F) << 0)
#define CMU_GDMA_CH5_REQ_IDX_MASK                           (0x3F << 0)
#define CMU_GDMA_CH5_REQ_IDX_SHIFT                          (0)
#define CMU_GDMA_CH6_REQ_IDX(n)                             (((n) & 0x3F) << 6)
#define CMU_GDMA_CH6_REQ_IDX_MASK                           (0x3F << 6)
#define CMU_GDMA_CH6_REQ_IDX_SHIFT                          (6)
#define CMU_GDMA_CH7_REQ_IDX(n)                             (((n) & 0x3F) << 12)
#define CMU_GDMA_CH7_REQ_IDX_MASK                           (0x3F << 12)
#define CMU_GDMA_CH7_REQ_IDX_SHIFT                          (12)
#define CMU_GDMA_CH8_REQ_IDX(n)                             (((n) & 0x3F) << 18)
#define CMU_GDMA_CH8_REQ_IDX_MASK                           (0x3F << 18)
#define CMU_GDMA_CH8_REQ_IDX_SHIFT                          (18)
#define CMU_GDMA_CH9_REQ_IDX(n)                             (((n) & 0x3F) << 24)
#define CMU_GDMA_CH9_REQ_IDX_MASK                           (0x3F << 24)
#define CMU_GDMA_CH9_REQ_IDX_SHIFT                          (24)

// reg_0e8
#define CMU_GDMA_CH10_REQ_IDX(n)                            (((n) & 0x3F) << 0)
#define CMU_GDMA_CH10_REQ_IDX_MASK                          (0x3F << 0)
#define CMU_GDMA_CH10_REQ_IDX_SHIFT                         (0)
#define CMU_GDMA_CH11_REQ_IDX(n)                            (((n) & 0x3F) << 6)
#define CMU_GDMA_CH11_REQ_IDX_MASK                          (0x3F << 6)
#define CMU_GDMA_CH11_REQ_IDX_SHIFT                         (6)
#define CMU_GDMA_CH12_REQ_IDX(n)                            (((n) & 0x3F) << 12)
#define CMU_GDMA_CH12_REQ_IDX_MASK                          (0x3F << 12)
#define CMU_GDMA_CH12_REQ_IDX_SHIFT                         (12)
#define CMU_GDMA_CH13_REQ_IDX(n)                            (((n) & 0x3F) << 18)
#define CMU_GDMA_CH13_REQ_IDX_MASK                          (0x3F << 18)
#define CMU_GDMA_CH13_REQ_IDX_SHIFT                         (18)
#define CMU_GDMA_CH14_REQ_IDX(n)                            (((n) & 0x3F) << 24)
#define CMU_GDMA_CH14_REQ_IDX_MASK                          (0x3F << 24)
#define CMU_GDMA_CH14_REQ_IDX_SHIFT                         (24)

// reg_0ec
#define CMU_GDMA_CH15_REQ_IDX(n)                            (((n) & 0x3F) << 0)
#define CMU_GDMA_CH15_REQ_IDX_MASK                          (0x3F << 0)
#define CMU_GDMA_CH15_REQ_IDX_SHIFT                         (0)
#define CMU_MCU_PC_VALUE_SEL(n)                             (((n) & 0x3) << 6)
#define CMU_MCU_PC_VALUE_SEL_MASK                           (0x3 << 6)
#define CMU_MCU_PC_VALUE_SEL_SHIFT                          (6)

// reg_0f0
#define CMU_RESERVED(n)                                     (((n) & 0xFFFFFFFF) << 0)
#define CMU_RESERVED_MASK                                   (0xFFFFFFFF << 0)
#define CMU_RESERVED_SHIFT                                  (0)

// reg_0f4
#define CMU_DEBUG(n)                                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_DEBUG_MASK                                      (0xFFFFFFFF << 0)
#define CMU_DEBUG_SHIFT                                     (0)

// reg_0f8
#define CMU_RESERVED_3(n)                                   (((n) & 0xFFFFFFFF) << 0)
#define CMU_RESERVED_3_MASK                                 (0xFFFFFFFF << 0)
#define CMU_RESERVED_3_SHIFT                                (0)

#define CMU_SEL_I2S1_OSC                                    (1 << 30)
#define CMU_SEL_I2S0_OSC                                    (1 << 31)

// reg_100
#define CMU_RSTN_DIV_DSI_ENABLE                             (1 << 0)
#define CMU_SEL_OSCX4_DSI_ENABLE                            (1 << 1)
#define CMU_SEL_OSCX2_DSI_ENABLE                            (1 << 2)
#define CMU_SEL_PLL_DSI_ENABLE                              (1 << 3)
#define CMU_BYPASS_DIV_DSI_ENABLE                           (1 << 4)
#define CMU_RSTN_DIV_PER_ENABLE                             (1 << 5)
#define CMU_BYPASS_DIV_PER_ENABLE                           (1 << 6)
#define CMU_SEL_CLKIN_DSI_ENABLE                            (1 << 7)
#define CMU_RSTN_DIV_PIX_ENABLE                             (1 << 8)
#define CMU_SEL_OSCX4_PIX_ENABLE                            (1 << 9)
#define CMU_SEL_OSCX2_PIX_ENABLE                            (1 << 10)
#define CMU_SEL_PLL_PIX_ENABLE                              (1 << 11)
#define CMU_BYPASS_DIV_PIX_ENABLE                           (1 << 12)
#define CMU_RSTN_DIV_DISQSPI_ENABLE                         (1 << 13)
#define CMU_SEL_OSCX4_DISQSPI_ENABLE                        (1 << 14)
#define CMU_SEL_OSCX2_DISQSPI_ENABLE                        (1 << 15)
#define CMU_SEL_PLL_DISQSPI_ENABLE                          (1 << 16)
#define CMU_BYPASS_DIV_DISQSPI_ENABLE                       (1 << 17)

// reg_104
#define CMU_RSTN_DIV_DSI_DISABLE                            (1 << 0)
#define CMU_SEL_OSCX4_DSI_DISABLE                           (1 << 1)
#define CMU_SEL_OSCX2_DSI_DISABLE                           (1 << 2)
#define CMU_SEL_PLL_DSI_DISABLE                             (1 << 3)
#define CMU_BYPASS_DIV_DSI_DISABLE                          (1 << 4)
#define CMU_RSTN_DIV_PER_DISABLE                            (1 << 5)
#define CMU_BYPASS_DIV_PER_DISABLE                          (1 << 6)
#define CMU_SEL_CLKIN_DSI_DISABLE                           (1 << 7)
#define CMU_RSTN_DIV_PIX_DISABLE                            (1 << 8)
#define CMU_SEL_OSCX4_PIX_DISABLE                           (1 << 9)
#define CMU_SEL_OSCX2_PIX_DISABLE                           (1 << 10)
#define CMU_SEL_PLL_PIX_DISABLE                             (1 << 11)
#define CMU_BYPASS_DIV_PIX_DISABLE                          (1 << 12)
#define CMU_RSTN_DIV_DISQSPI_DISABLE                        (1 << 13)
#define CMU_SEL_OSCX4_DISQSPI_DISABLE                       (1 << 14)
#define CMU_SEL_OSCX2_DISQSPI_DISABLE                       (1 << 15)
#define CMU_SEL_PLL_DISQSPI_DISABLE                         (1 << 16)
#define CMU_BYPASS_DIV_DISQSPI_DISABLE                      (1 << 17)

// reg_108
#define CMU_VTOR_CORE1(n)                                   (((n) & 0x1FFFFFF) << 7)
#define CMU_VTOR_CORE1_MASK                                 (0x1FFFFFF << 7)
#define CMU_VTOR_CORE1_SHIFT                                (7)

// reg_10c
#define CMU_CFG_DIV_PCM(n)                                  (((n) & 0x1FFF) << 0)
#define CMU_CFG_DIV_PCM_MASK                                (0x1FFF << 0)
#define CMU_CFG_DIV_PCM_SHIFT                               (0)
#define CMU_CFG_DIV_I2S0(n)                                 (((n) & 0x1FFF) << 13)
#define CMU_CFG_DIV_I2S0_MASK                               (0x1FFF << 13)
#define CMU_CFG_DIV_I2S0_SHIFT                              (13)
#define CMU_EN_CLK_PLL_I2S0                                 (1 << 26)
#define CMU_EN_CLK_PLL_PCM                                  (1 << 27)
#define CMU_CFG_DIV_PER(n)                                  (((n) & 0x3) << 28)
#define CMU_CFG_DIV_PER_MASK                                (0x3 << 28)
#define CMU_CFG_DIV_PER_SHIFT                               (28)
#define CMU_SEL_PLL_AUD(n)                                  (((n) & 0x3) << 30)
#define CMU_SEL_PLL_AUD_MASK                                (0x3 << 30)
#define CMU_SEL_PLL_AUD_SHIFT                               (30)

// reg_110
#define CMU_CFG_DIV_SPDIF0(n)                               (((n) & 0x1FFF) << 0)
#define CMU_CFG_DIV_SPDIF0_MASK                             (0x1FFF << 0)
#define CMU_CFG_DIV_SPDIF0_SHIFT                            (0)
#define CMU_CFG_DIV_I2S1(n)                                 (((n) & 0x1FFF) << 13)
#define CMU_CFG_DIV_I2S1_MASK                               (0x1FFF << 13)
#define CMU_CFG_DIV_I2S1_SHIFT                              (13)
#define CMU_EN_CLK_PLL_SPDIF0                               (1 << 26)
#define CMU_EN_CLK_PLL_I2S1                                 (1 << 27)
#define CMU_CFG_DIV_PIX(n)                                  (((n) & 0xF) << 28)
#define CMU_CFG_DIV_PIX_MASK                                (0xF << 28)
#define CMU_CFG_DIV_PIX_SHIFT                               (28)

// reg_114
#define CMU_RF3_RET1N0                                      (1 << 0)
#define CMU_RF3_RET2N0                                      (1 << 1)
#define CMU_RF3_PGEN0                                       (1 << 2)
#define CMU_RF3_RET1N1                                      (1 << 3)
#define CMU_RF3_RET2N1                                      (1 << 4)
#define CMU_RF3_PGEN1                                       (1 << 5)

// reg_128
#define CMU_SENS2MCU_DATA_DONE_SET                          (1 << 0)
#define CMU_SENS2MCU_DATA1_DONE_SET                         (1 << 1)
#define CMU_SENS2MCU_DATA2_DONE_SET                         (1 << 2)
#define CMU_SENS2MCU_DATA3_DONE_SET                         (1 << 3)
#define CMU_MCU2SENS_DATA_IND_SET                           (1 << 4)
#define CMU_MCU2SENS_DATA1_IND_SET                          (1 << 5)
#define CMU_MCU2SENS_DATA2_IND_SET                          (1 << 6)
#define CMU_MCU2SENS_DATA3_IND_SET                          (1 << 7)
#define CMU_SENS2MCU_DATA_MSK_SET                           (1 << 8)
#define CMU_SENS2MCU_DATA1_MSK_SET                          (1 << 9)
#define CMU_SENS2MCU_DATA2_MSK_SET                          (1 << 10)
#define CMU_SENS2MCU_DATA3_MSK_SET                          (1 << 11)
#define CMU_MCU2SENS_DATA_MSK_SET                           (1 << 12)
#define CMU_MCU2SENS_DATA1_MSK_SET                          (1 << 13)
#define CMU_MCU2SENS_DATA2_MSK_SET                          (1 << 14)
#define CMU_MCU2SENS_DATA3_MSK_SET                          (1 << 15)
#define CMU_SENS2MCU_DATA_INTR                              (1 << 16)
#define CMU_SENS2MCU_DATA1_INTR                             (1 << 17)
#define CMU_SENS2MCU_DATA2_INTR                             (1 << 18)
#define CMU_SENS2MCU_DATA3_INTR                             (1 << 19)
#define CMU_MCU2SENS_DATA_INTR                              (1 << 20)
#define CMU_MCU2SENS_DATA1_INTR                             (1 << 21)
#define CMU_MCU2SENS_DATA2_INTR                             (1 << 22)
#define CMU_MCU2SENS_DATA3_INTR                             (1 << 23)
#define CMU_SENS2MCU_DATA_INTR_MSK                          (1 << 24)
#define CMU_SENS2MCU_DATA1_INTR_MSK                         (1 << 25)
#define CMU_SENS2MCU_DATA2_INTR_MSK                         (1 << 26)
#define CMU_SENS2MCU_DATA3_INTR_MSK                         (1 << 27)
#define CMU_MCU2SENS_DATA_INTR_MSK                          (1 << 28)
#define CMU_MCU2SENS_DATA1_INTR_MSK                         (1 << 29)
#define CMU_MCU2SENS_DATA2_INTR_MSK                         (1 << 30)
#define CMU_MCU2SENS_DATA3_INTR_MSK                         (1 << 31)

// reg_12c
#define CMU_SENS2MCU_DATA_DONE_CLR                          (1 << 0)
#define CMU_SENS2MCU_DATA1_DONE_CLR                         (1 << 1)
#define CMU_SENS2MCU_DATA2_DONE_CLR                         (1 << 2)
#define CMU_SENS2MCU_DATA3_DONE_CLR                         (1 << 3)
#define CMU_MCU2SENS_DATA_IND_CLR                           (1 << 4)
#define CMU_MCU2SENS_DATA1_IND_CLR                          (1 << 5)
#define CMU_MCU2SENS_DATA2_IND_CLR                          (1 << 6)
#define CMU_MCU2SENS_DATA3_IND_CLR                          (1 << 7)
#define CMU_SENS2MCU_DATA_MSK_CLR                           (1 << 8)
#define CMU_SENS2MCU_DATA1_MSK_CLR                          (1 << 9)
#define CMU_SENS2MCU_DATA2_MSK_CLR                          (1 << 10)
#define CMU_SENS2MCU_DATA3_MSK_CLR                          (1 << 11)
#define CMU_MCU2SENS_DATA_MSK_CLR                           (1 << 12)
#define CMU_MCU2SENS_DATA1_MSK_CLR                          (1 << 13)
#define CMU_MCU2SENS_DATA2_MSK_CLR                          (1 << 14)
#define CMU_MCU2SENS_DATA3_MSK_CLR                          (1 << 15)

// reg_134
#define CMU_DISPLAY_RF_RET1N0(n)                            (((n) & 0x1F) << 0)
#define CMU_DISPLAY_RF_RET1N0_MASK                          (0x1F << 0)
#define CMU_DISPLAY_RF_RET1N0_SHIFT                         (0)
#define CMU_DISPLAY_RF_RET2N0(n)                            (((n) & 0x1F) << 5)
#define CMU_DISPLAY_RF_RET2N0_MASK                          (0x1F << 5)
#define CMU_DISPLAY_RF_RET2N0_SHIFT                         (5)
#define CMU_DISPLAY_RF_PGEN0(n)                             (((n) & 0x1F) << 10)
#define CMU_DISPLAY_RF_PGEN0_MASK                           (0x1F << 10)
#define CMU_DISPLAY_RF_PGEN0_SHIFT                          (10)
#define CMU_DISPLAY_RF_RET1N1(n)                            (((n) & 0x1F) << 15)
#define CMU_DISPLAY_RF_RET1N1_MASK                          (0x1F << 15)
#define CMU_DISPLAY_RF_RET1N1_SHIFT                         (15)
#define CMU_DISPLAY_RF_RET2N1(n)                            (((n) & 0x1F) << 20)
#define CMU_DISPLAY_RF_RET2N1_MASK                          (0x1F << 20)
#define CMU_DISPLAY_RF_RET2N1_SHIFT                         (20)
#define CMU_DISPLAY_RF_PGEN1(n)                             (((n) & 0x1F) << 25)
#define CMU_DISPLAY_RF_PGEN1_MASK                           (0x1F << 25)
#define CMU_DISPLAY_RF_PGEN1_SHIFT                          (25)
#define CMU_BECO_CLK_AUTO_EN_CORE0                          (1 << 30)
#define CMU_BECO_CLK_AUTO_EN_CORE1                          (1 << 31)

// reg_138
#define CMU_MCU2AON_INTISR_MASK3(n)                         (((n) & 0xFFFF) << 0)
#define CMU_MCU2AON_INTISR_MASK3_MASK                       (0xFFFF << 0)
#define CMU_MCU2AON_INTISR_MASK3_SHIFT                      (0)
#define CMU_MCU2BT_INTISR_MASK3(n)                          (((n) & 0xFFFF) << 16)
#define CMU_MCU2BT_INTISR_MASK3_MASK                        (0xFFFF << 16)
#define CMU_MCU2BT_INTISR_MASK3_SHIFT                       (16)

// reg_140
#define CMU_MANUAL_HCLK_X_ENABLE(n)                         (((n) & 0xFFFFFFFF) << 0)
#define CMU_MANUAL_HCLK_X_ENABLE_MASK                       (0xFFFFFFFF << 0)
#define CMU_MANUAL_HCLK_X_ENABLE_SHIFT                      (0)

// reg_144
#define CMU_MANUAL_HCLK_X_DISABLE(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_MANUAL_HCLK_X_DISABLE_MASK                      (0xFFFFFFFF << 0)
#define CMU_MANUAL_HCLK_X_DISABLE_SHIFT                     (0)

// reg_148
#define CMU_MODE_HCLK_X(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define CMU_MODE_HCLK_X_MASK                                (0xFFFFFFFF << 0)
#define CMU_MODE_HCLK_X_SHIFT                               (0)

// reg_14c
#define CMU_HRESETN_X_PULSE(n)                              (((n) & 0xFFFFFFFF) << 0)
#define CMU_HRESETN_X_PULSE_MASK                            (0xFFFFFFFF << 0)
#define CMU_HRESETN_X_PULSE_SHIFT                           (0)

// reg_150
#define CMU_HRESETN_X_SET(n)                                (((n) & 0xFFFFFFFF) << 0)
#define CMU_HRESETN_X_SET_MASK                              (0xFFFFFFFF << 0)
#define CMU_HRESETN_X_SET_SHIFT                             (0)

// reg_154
#define CMU_HRESETN_X_CLR(n)                                (((n) & 0xFFFFFFFF) << 0)
#define CMU_HRESETN_X_CLR_MASK                              (0xFFFFFFFF << 0)
#define CMU_HRESETN_X_CLR_SHIFT                             (0)

// reg_158
#define CMU_RSTN_DIV_GPU                                    (1 << 0)
#define CMU_SEL_OSC_2_GPU                                   (1 << 1)
#define CMU_SEL_OSC_4_GPU                                   (1 << 2)
#define CMU_SEL_OSC_8_GPU                                   (1 << 3)
#define CMU_SEL_SLOW_GPU                                    (1 << 4)
#define CMU_SEL_OSCX2_GPU                                   (1 << 5)
#define CMU_SEL_FAST_GPU                                    (1 << 6)
#define CMU_SEL_PLL_GPU                                     (1 << 7)
#define CMU_BYPASS_DIV_GPU                                  (1 << 8)
#define CMU_CFG_DIV_GPU(n)                                  (((n) & 0x3) << 9)
#define CMU_CFG_DIV_GPU_MASK                                (0x3 << 9)
#define CMU_CFG_DIV_GPU_SHIFT                               (9)
#define CMU_RSTN_DIV_LCDCP                                  (1 << 11)
#define CMU_SEL_OSCX4_LCDCP                                 (1 << 12)
#define CMU_SEL_OSCX2_LCDCP                                 (1 << 13)
#define CMU_SEL_PLL_LCDCP                                   (1 << 14)
#define CMU_BYPASS_DIV_LCDCP                                (1 << 15)
#define CMU_CFG_DIV_LCDCP(n)                                (((n) & 0xF) << 16)
#define CMU_CFG_DIV_LCDCP_MASK                              (0xF << 16)
#define CMU_CFG_DIV_LCDCP_SHIFT                             (16)
#define CMU_EN_PLL_RSTX                                     (1 << 20)
#define CMU_CFG_DIV_RSTX(n)                                 (((n) & 0x3) << 21)
#define CMU_CFG_DIV_RSTX_MASK                               (0x3 << 21)
#define CMU_CFG_DIV_RSTX_SHIFT                              (21)
#define CMU_SEL_PLL_RSTX                                    (1 << 23)
#define CMU_BYPASS_DIV_RSTX                                 (1 << 24)
#define CMU_SEL_OSCX2_RSTX                                  (1 << 25)
#define CMU_SEL_OSCX4_RSTX                                  (1 << 26)

// reg_15c
#define CMU_RF_WABL_2P                                      (1 << 0)
#define CMU_RF_WABLM_2P(n)                                  (((n) & 0x3) << 1)
#define CMU_RF_WABLM_2P_MASK                                (0x3 << 1)
#define CMU_RF_WABLM_2P_SHIFT                               (1)
#define CMU_BECO_CLK_AUTO_EN_CORE2                          (1 << 3)

// reg_160
#define CMU_BT2MCU_DATA2_DONE_SET                           (1 << 0)
#define CMU_BT2MCU_DATA3_DONE_SET                           (1 << 1)
#define CMU_MCU2BT_DATA2_IND_SET                            (1 << 2)
#define CMU_MCU2BT_DATA3_IND_SET                            (1 << 3)
#define CMU_BT2MCU_DATA2_MSK_SET                            (1 << 4)
#define CMU_BT2MCU_DATA3_MSK_SET                            (1 << 5)
#define CMU_MCU2BT_DATA2_MSK_SET                            (1 << 6)
#define CMU_MCU2BT_DATA3_MSK_SET                            (1 << 7)
#define CMU_BT2MCU_DATA2_INTR                               (1 << 8)
#define CMU_BT2MCU_DATA3_INTR                               (1 << 9)
#define CMU_MCU2BT_DATA2_INTR                               (1 << 10)
#define CMU_MCU2BT_DATA3_INTR                               (1 << 11)
#define CMU_BT2MCU_DATA2_INTR_MSK                           (1 << 12)
#define CMU_BT2MCU_DATA3_INTR_MSK                           (1 << 13)
#define CMU_MCU2BT_DATA2_INTR_MSK                           (1 << 14)
#define CMU_MCU2BT_DATA3_INTR_MSK                           (1 << 15)

// reg_164
#define CMU_BT2MCU_DATA2_DONE_CLR                           (1 << 0)
#define CMU_BT2MCU_DATA3_DONE_CLR                           (1 << 1)
#define CMU_MCU2BT_DATA2_IND_CLR                            (1 << 2)
#define CMU_MCU2BT_DATA3_IND_CLR                            (1 << 3)
#define CMU_BT2MCU_DATA2_MSK_CLR                            (1 << 4)
#define CMU_BT2MCU_DATA3_MSK_CLR                            (1 << 5)
#define CMU_MCU2BT_DATA2_MSK_CLR                            (1 << 6)
#define CMU_MCU2BT_DATA3_MSK_CLR                            (1 << 7)

// reg_168
#define CMU_MANUAL_OCLK_X_ENABLE(n)                         (((n) & 0xFFFFFFFF) << 0)
#define CMU_MANUAL_OCLK_X_ENABLE_MASK                       (0xFFFFFFFF << 0)
#define CMU_MANUAL_OCLK_X_ENABLE_SHIFT                      (0)

// reg_16c
#define CMU_MANUAL_OCLK_X_DISABLE(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_MANUAL_OCLK_X_DISABLE_MASK                      (0xFFFFFFFF << 0)
#define CMU_MANUAL_OCLK_X_DISABLE_SHIFT                     (0)

// reg_170
#define CMU_MODE_OCLK_X(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define CMU_MODE_OCLK_X_MASK                                (0xFFFFFFFF << 0)
#define CMU_MODE_OCLK_X_SHIFT                               (0)

#define SYS_PRST_NUM                                        32

// reg_174
#define CMU_ORESETN_X_SET(n)                                (((n) & 0xFFFFFFFF) << 0)
#define CMU_ORESETN_X_SET_MASK                              (0xFFFFFFFF << 0)
#define CMU_ORESETN_X_SET_SHIFT                             (0)
#define CMU_GLOBAL_RESETN_SET                               (1 << (SYS_ORST_NUM_X+1-1))

// reg_178
#define CMU_ORESETN_X_CLR(n)                                (((n) & 0xFFFFFFFF) << 0)
#define CMU_ORESETN_X_CLR_MASK                              (0xFFFFFFFF << 0)
#define CMU_ORESETN_X_CLR_SHIFT                             (0)
#define CMU_GLOBAL_RESETN_CLR                               (1 << (SYS_ORST_NUM_X+1-1))

// reg_17c
#define CMU_ORESETN_X_PULSE(n)                              (((n) & 0xFFFFFFFF) << 0)
#define CMU_ORESETN_X_PULSE_MASK                            (0xFFFFFFFF << 0)
#define CMU_ORESETN_X_PULSE_SHIFT                           (0)
#define CMU_GLOBAL_RESETN_PULSE                             (1 << (SYS_ORST_NUM_X+1-1))

// reg_180
#define CMU_CFG_DIV_SPI3(n)                                 (((n) & 0x3) << 0)
#define CMU_CFG_DIV_SPI3_MASK                               (0x3 << 0)
#define CMU_CFG_DIV_SPI3_SHIFT                              (0)
#define CMU_SEL_OSCX2_SPI3                                  (1 << 2)
#define CMU_SEL_PLL_SPI3                                    (1 << 3)
#define CMU_EN_PLL_SPI3                                     (1 << 4)
#define CMU_CFG_DIV_SPI4(n)                                 (((n) & 0x3) << 5)
#define CMU_CFG_DIV_SPI4_MASK                               (0x3 << 5)
#define CMU_CFG_DIV_SPI4_SHIFT                              (5)
#define CMU_SEL_OSCX2_SPI4                                  (1 << 7)
#define CMU_SEL_PLL_SPI4                                    (1 << 8)
#define CMU_EN_PLL_SPI4                                     (1 << 9)
#define CMU_CFG_DIV_UART3(n)                                (((n) & 0x3) << 10)
#define CMU_CFG_DIV_UART3_MASK                              (0x3 << 10)
#define CMU_CFG_DIV_UART3_SHIFT                             (10)
#define CMU_SEL_OSCX2_UART3                                 (1 << 12)
#define CMU_SEL_PLL_UART3                                   (1 << 13)
#define CMU_EN_PLL_UART3                                    (1 << 14)
#define CMU_CFG_DIV_UART4(n)                                (((n) & 0x3) << 15)
#define CMU_CFG_DIV_UART4_MASK                              (0x3 << 15)
#define CMU_CFG_DIV_UART4_SHIFT                             (15)
#define CMU_SEL_OSCX2_UART4                                 (1 << 17)
#define CMU_SEL_PLL_UART4                                   (1 << 18)
#define CMU_EN_PLL_UART4                                    (1 << 19)
#define CMU_CFG_DIV_UART5(n)                                (((n) & 0x3) << 20)
#define CMU_CFG_DIV_UART5_MASK                              (0x3 << 20)
#define CMU_CFG_DIV_UART5_SHIFT                             (20)
#define CMU_SEL_OSCX2_UART5                                 (1 << 22)
#define CMU_SEL_PLL_UART5                                   (1 << 23)
#define CMU_EN_PLL_UART5                                    (1 << 24)
#define CMU_CFG_DIV_DISQSPI(n)                              (((n) & 0xF) << 25)
#define CMU_CFG_DIV_DISQSPI_MASK                            (0xF << 25)
#define CMU_CFG_DIV_DISQSPI_SHIFT                           (25)
#define CMU_SEL_PLL_I2S                                     (1 << 29)
#define CMU_SEL_SYS_TICK_6M                                 (1 << 30)

// reg_184
#define CMU_MCU_PVT_RO_EN                                   (1 << 0)
#define CMU_MCU_PVT_COUNT_START_EN                          (1 << 1)
#define CMU_MCU_PVT_OSC_CLK_EN                              (1 << 2)
#define CMU_MCU_PVT_RSTN                                    (1 << 3)
#define CMU_MCU_PVT_REG_TIMESET(n)                          (((n) & 0x3FF) << 4)
#define CMU_MCU_PVT_REG_TIMESET_MASK                        (0x3FF << 4)
#define CMU_MCU_PVT_REG_TIMESET_SHIFT                       (4)
#define CMU_DIS_PVT_RO_EN                                   (1 << 14)
#define CMU_DIS_PVT_COUNT_START_EN                          (1 << 15)
#define CMU_DIS_PVT_OSC_CLK_EN                              (1 << 16)
#define CMU_DIS_PVT_RSTN                                    (1 << 17)
#define CMU_DIS_PVT_REG_TIMESET(n)                          (((n) & 0x3FF) << 18)
#define CMU_DIS_PVT_REG_TIMESET_MASK                        (0x3FF << 18)
#define CMU_DIS_PVT_REG_TIMESET_SHIFT                       (18)

// reg_188
#define CMU_EN_OSC_PPI                                      (1 << 0)
#define CMU_CFG_DIV_PPI(n)                                  (((n) & 0xFF) << 1)
#define CMU_CFG_DIV_PPI_MASK                                (0xFF << 1)
#define CMU_CFG_DIV_PPI_SHIFT                               (1)
#define CMU_SEL_PPI_DIV_BYPASS                              (1 << 9)
#define CMU_SEL_PPI_32K                                     (1 << 10)
#define CMU_SEL_OSCX4_CSI                                   (1 << 11)
#define CMU_SEL_OSCX2_CSI                                   (1 << 12)
#define CMU_SEL_OSCD2_CSI                                   (1 << 13)
#define CMU_SEL_PLL_CSI                                     (1 << 14)
#define CMU_SEL_RCX8_CSI                                    (1 << 15)
#define CMU_BYPASS_DIV_CSI                                  (1 << 16)
#define CMU_CFG_DIV_CSI(n)                                  (((n) & 0xF) << 17)
#define CMU_CFG_DIV_CSI_MASK                                (0xF << 17)
#define CMU_CFG_DIV_CSI_SHIFT                               (17)
#define CMU_RSTN_DIV_CSI                                    (1 << 21)
#define CMU_POL_CLK_PHYCSI                                  (1 << 22)
#define CMU_SEL_OSCX4_CAN                                   (1 << 23)
#define CMU_SEL_OSCX2_CAN                                   (1 << 24)
#define CMU_SEL_PLL_CSI_APB                                 (1 << 25)
#define CMU_BYPASS_DIV_CSI_APB                              (1 << 26)
#define CMU_CFG_DIV_CSI_APB(n)                              (((n) & 0xF) << 27)
#define CMU_CFG_DIV_CSI_APB_MASK                            (0xF << 27)
#define CMU_CFG_DIV_CSI_APB_SHIFT                           (27)
#define CMU_RSTN_DIV_CSI_APB                                (1 << 31)

// reg_190
#define CMU_MCU_PVT_COUNT_VALUE(n)                          (((n) & 0x3FFFF) << 0)
#define CMU_MCU_PVT_COUNT_VALUE_MASK                        (0x3FFFF << 0)
#define CMU_MCU_PVT_COUNT_VALUE_SHIFT                       (0)
#define CMU_MCU_PVT_COUNT_DONE                              (1 << 18)

// reg_194
#define CMU_DIS_PVT_COUNT_VALUE(n)                          (((n) & 0x3FFFF) << 0)
#define CMU_DIS_PVT_COUNT_VALUE_MASK                        (0x3FFFF << 0)
#define CMU_DIS_PVT_COUNT_VALUE_SHIFT                       (0)
#define CMU_DIS_PVT_COUNT_DONE                              (1 << 18)

// reg_198
#define CMU_HWRST_DBG_REG(n)                                (((n) & 0xFFFFFFFF) << 0)
#define CMU_HWRST_DBG_REG_MASK                              (0xFFFFFFFF << 0)
#define CMU_HWRST_DBG_REG_SHIFT                             (0)

// reg_19c
#define CMU_CORE0_DEBUG_SEL(n)                              (((n) & 0xF) << 0)
#define CMU_CORE0_DEBUG_SEL_MASK                            (0xF << 0)
#define CMU_CORE0_DEBUG_SEL_SHIFT                           (0)
#define CMU_CORE1_DEBUG_SEL(n)                              (((n) & 0xF) << 4)
#define CMU_CORE1_DEBUG_SEL_MASK                            (0xF << 4)
#define CMU_CORE1_DEBUG_SEL_SHIFT                           (4)
#define CMU_CORE2_DEBUG_SEL(n)                              (((n) & 0xF) << 8)
#define CMU_CORE2_DEBUG_SEL_MASK                            (0xF << 8)
#define CMU_CORE2_DEBUG_SEL_SHIFT                           (8)

// reg_1a0
#define CMU_CORE0_DEBUG_PORT(n)                             (((n) & 0xFFFFFFFF) << 0)
#define CMU_CORE0_DEBUG_PORT_MASK                           (0xFFFFFFFF << 0)
#define CMU_CORE0_DEBUG_PORT_SHIFT                          (0)

// reg_1a4
#define CMU_CORE1_DEBUG_PORT(n)                             (((n) & 0xFFFFFFFF) << 0)
#define CMU_CORE1_DEBUG_PORT_MASK                           (0xFFFFFFFF << 0)
#define CMU_CORE1_DEBUG_PORT_SHIFT                          (0)

// reg_1a8
#define CMU_WAKEUP_IRQ_MASK3(n)                             (((n) & 0xFFFF) << 0)
#define CMU_WAKEUP_IRQ_MASK3_MASK                           (0xFFFF << 0)
#define CMU_WAKEUP_IRQ_MASK3_SHIFT                          (0)

// reg_1ac
#define CMU_CORE2_DEBUG_PORT(n)                             (((n) & 0xFFFFFFFF) << 0)
#define CMU_CORE2_DEBUG_PORT_MASK                           (0xFFFFFFFF << 0)
#define CMU_CORE2_DEBUG_PORT_SHIFT                          (0)

// reg_1b0
#define CMU_CP22MCU_DATA_DONE_SET                           (1 << 0)
#define CMU_CP22MCU_DATA1_DONE_SET                          (1 << 1)
#define CMU_CP22MCU_DATA2_DONE_SET                          (1 << 2)
#define CMU_CP22MCU_DATA3_DONE_SET                          (1 << 3)
#define CMU_MCU2CP2_DATA_IND_SET                            (1 << 4)
#define CMU_MCU2CP2_DATA1_IND_SET                           (1 << 5)
#define CMU_MCU2CP2_DATA2_IND_SET                           (1 << 6)
#define CMU_MCU2CP2_DATA3_IND_SET                           (1 << 7)

#define CMU_M33C2_2_M33C0_DATA_DONE_SET                     (1 << 0)
#define CMU_M33C2_2_M33C0_DATA1_DONE_SET                    (1 << 1)
#define CMU_M33C2_2_M33C0_DATA2_DONE_SET                    (1 << 2)
#define CMU_M33C2_2_M33C0_DATA3_DONE_SET                    (1 << 3)
#define CMU_M33C0_2_M33C2_DATA_IND_SET                      (1 << 4)
#define CMU_M33C0_2_M33C2_DATA1_IND_SET                     (1 << 5)
#define CMU_M33C0_2_M33C2_DATA2_IND_SET                     (1 << 6)
#define CMU_M33C0_2_M33C2_DATA3_IND_SET                     (1 << 7)

// reg_1b4
#define CMU_CP22MCU_DATA_DONE_CLR                           (1 << 0)
#define CMU_CP22MCU_DATA1_DONE_CLR                          (1 << 1)
#define CMU_CP22MCU_DATA2_DONE_CLR                          (1 << 2)
#define CMU_CP22MCU_DATA3_DONE_CLR                          (1 << 3)
#define CMU_MCU2CP2_DATA_IND_CLR                            (1 << 4)
#define CMU_MCU2CP2_DATA1_IND_CLR                           (1 << 5)
#define CMU_MCU2CP2_DATA2_IND_CLR                           (1 << 6)
#define CMU_MCU2CP2_DATA3_IND_CLR                           (1 << 7)

#define CMU_M33C2_2_M33C0_DATA_DONE_CLR                     (1 << 0)
#define CMU_M33C2_2_M33C0_DATA1_DONE_CLR                    (1 << 1)
#define CMU_M33C2_2_M33C0_DATA2_DONE_CLR                    (1 << 2)
#define CMU_M33C2_2_M33C0_DATA3_DONE_CLR                    (1 << 3)
#define CMU_M33C0_2_M33C2_DATA_IND_CLR                      (1 << 4)
#define CMU_M33C0_2_M33C2_DATA1_IND_CLR                     (1 << 5)
#define CMU_M33C0_2_M33C2_DATA2_IND_CLR                     (1 << 6)
#define CMU_M33C0_2_M33C2_DATA3_IND_CLR                     (1 << 7)

// reg_1b8
#define CMU_CP22CP_DATA_DONE_SET                            (1 << 0)
#define CMU_CP22CP_DATA1_DONE_SET                           (1 << 1)
#define CMU_CP22CP_DATA2_DONE_SET                           (1 << 2)
#define CMU_CP22CP_DATA3_DONE_SET                           (1 << 3)
#define CMU_CP2CP2_DATA_IND_SET                             (1 << 4)
#define CMU_CP2CP2_DATA1_IND_SET                            (1 << 5)
#define CMU_CP2CP2_DATA2_IND_SET                            (1 << 6)
#define CMU_CP2CP2_DATA3_IND_SET                            (1 << 7)

#define CMU_M33C2_2_M33C1_DATA_DONE_SET                     (1 << 0)
#define CMU_M33C2_2_M33C1_DATA1_DONE_SET                    (1 << 1)
#define CMU_M33C2_2_M33C1_DATA2_DONE_SET                    (1 << 2)
#define CMU_M33C2_2_M33C1_DATA3_DONE_SET                    (1 << 3)
#define CMU_M33C1_2_M33C2_DATA_IND_SET                      (1 << 4)
#define CMU_M33C1_2_M33C2_DATA1_IND_SET                     (1 << 5)
#define CMU_M33C1_2_M33C2_DATA2_IND_SET                     (1 << 6)
#define CMU_M33C1_2_M33C2_DATA3_IND_SET                     (1 << 7)

// reg_1bc
#define CMU_CP22CP_DATA_DONE_CLR                            (1 << 0)
#define CMU_CP22CP_DATA1_DONE_CLR                           (1 << 1)
#define CMU_CP22CP_DATA2_DONE_CLR                           (1 << 2)
#define CMU_CP22CP_DATA3_DONE_CLR                           (1 << 3)
#define CMU_CP2CP2_DATA_IND_CLR                             (1 << 4)
#define CMU_CP2CP2_DATA1_IND_CLR                            (1 << 5)
#define CMU_CP2CP2_DATA2_IND_CLR                            (1 << 6)
#define CMU_CP2CP2_DATA3_IND_CLR                            (1 << 7)

#define CMU_M33C2_2_M33C1_DATA_DONE_CLR                     (1 << 0)
#define CMU_M33C2_2_M33C1_DATA1_DONE_CLR                    (1 << 1)
#define CMU_M33C2_2_M33C1_DATA2_DONE_CLR                    (1 << 2)
#define CMU_M33C2_2_M33C1_DATA3_DONE_CLR                    (1 << 3)
#define CMU_M33C1_2_M33C2_DATA_IND_CLR                      (1 << 4)
#define CMU_M33C1_2_M33C2_DATA1_IND_CLR                     (1 << 5)
#define CMU_M33C1_2_M33C2_DATA2_IND_CLR                     (1 << 6)
#define CMU_M33C1_2_M33C2_DATA3_IND_CLR                     (1 << 7)

// reg_1d0
#define CMU_MCU2CP2_DATA_DONE_SET                           (1 << 0)
#define CMU_MCU2CP2_DATA1_DONE_SET                          (1 << 1)
#define CMU_MCU2CP2_DATA2_DONE_SET                          (1 << 2)
#define CMU_MCU2CP2_DATA3_DONE_SET                          (1 << 3)
#define CMU_CP22MCU_DATA_IND_SET                            (1 << 4)
#define CMU_CP22MCU_DATA1_IND_SET                           (1 << 5)
#define CMU_CP22MCU_DATA2_IND_SET                           (1 << 6)
#define CMU_CP22MCU_DATA3_IND_SET                           (1 << 7)

#define CMU_M33C0_2_M33C2_DATA_DONE_SET                     (1 << 0)
#define CMU_M33C0_2_M33C2_DATA1_DONE_SET                    (1 << 1)
#define CMU_M33C0_2_M33C2_DATA2_DONE_SET                    (1 << 2)
#define CMU_M33C0_2_M33C2_DATA3_DONE_SET                    (1 << 3)
#define CMU_M33C2_2_M33C0_DATA_IND_SET                      (1 << 4)
#define CMU_M33C2_2_M33C0_DATA1_IND_SET                     (1 << 5)
#define CMU_M33C2_2_M33C0_DATA2_IND_SET                     (1 << 6)
#define CMU_M33C2_2_M33C0_DATA3_IND_SET                     (1 << 7)

// reg_1d4
#define CMU_MCU2CP2_DATA_DONE_CLR                           (1 << 0)
#define CMU_MCU2CP2_DATA1_DONE_CLR                          (1 << 1)
#define CMU_MCU2CP2_DATA2_DONE_CLR                          (1 << 2)
#define CMU_MCU2CP2_DATA3_DONE_CLR                          (1 << 3)
#define CMU_CP22MCU_DATA_IND_CLR                            (1 << 4)
#define CMU_CP22MCU_DATA1_IND_CLR                           (1 << 5)
#define CMU_CP22MCU_DATA2_IND_CLR                           (1 << 6)
#define CMU_CP22MCU_DATA3_IND_CLR                           (1 << 7)

#define CMU_M33C0_2_M33C2_DATA_DONE_CLR                     (1 << 0)
#define CMU_M33C0_2_M33C2_DATA1_DONE_CLR                    (1 << 1)
#define CMU_M33C0_2_M33C2_DATA2_DONE_CLR                    (1 << 2)
#define CMU_M33C0_2_M33C2_DATA3_DONE_CLR                    (1 << 3)
#define CMU_M33C2_2_M33C0_DATA_IND_CLR                      (1 << 4)
#define CMU_M33C2_2_M33C0_DATA1_IND_CLR                     (1 << 5)
#define CMU_M33C2_2_M33C0_DATA2_IND_CLR                     (1 << 6)
#define CMU_M33C2_2_M33C0_DATA3_IND_CLR                     (1 << 7)

// reg_1d8
#define CMU_CP2CP2_DATA_DONE_SET                            (1 << 0)
#define CMU_CP2CP2_DATA1_DONE_SET                           (1 << 1)
#define CMU_CP2CP2_DATA2_DONE_SET                           (1 << 2)
#define CMU_CP2CP2_DATA3_DONE_SET                           (1 << 3)
#define CMU_CP22CP_DATA_IND_SET                             (1 << 4)
#define CMU_CP22CP_DATA1_IND_SET                            (1 << 5)
#define CMU_CP22CP_DATA2_IND_SET                            (1 << 6)
#define CMU_CP22CP_DATA3_IND_SET                            (1 << 7)

#define CMU_M33C1_2_M33C2_DATA_DONE_SET                     (1 << 0)
#define CMU_M33C1_2_M33C2_DATA1_DONE_SET                    (1 << 1)
#define CMU_M33C1_2_M33C2_DATA2_DONE_SET                    (1 << 2)
#define CMU_M33C1_2_M33C2_DATA3_DONE_SET                    (1 << 3)
#define CMU_M33C2_2_M33C1_DATA_IND_SET                      (1 << 4)
#define CMU_M33C2_2_M33C1_DATA1_IND_SET                     (1 << 5)
#define CMU_M33C2_2_M33C1_DATA2_IND_SET                     (1 << 6)
#define CMU_M33C2_2_M33C1_DATA3_IND_SET                     (1 << 7)

// reg_1dc
#define CMU_CP2CP2_DATA_DONE_CLR                            (1 << 0)
#define CMU_CP2CP2_DATA1_DONE_CLR                           (1 << 1)
#define CMU_CP2CP2_DATA2_DONE_CLR                           (1 << 2)
#define CMU_CP2CP2_DATA3_DONE_CLR                           (1 << 3)
#define CMU_CP22CP_DATA_IND_CLR                             (1 << 4)
#define CMU_CP22CP_DATA1_IND_CLR                            (1 << 5)
#define CMU_CP22CP_DATA2_IND_CLR                            (1 << 6)
#define CMU_CP22CP_DATA3_IND_CLR                            (1 << 7)

#define CMU_M33C1_2_M33C2_DATA_DONE_CLR                     (1 << 0)
#define CMU_M33C1_2_M33C2_DATA1_DONE_CLR                    (1 << 1)
#define CMU_M33C1_2_M33C2_DATA2_DONE_CLR                    (1 << 2)
#define CMU_M33C1_2_M33C2_DATA3_DONE_CLR                    (1 << 3)
#define CMU_M33C2_2_M33C1_DATA_IND_CLR                      (1 << 4)
#define CMU_M33C2_2_M33C1_DATA1_IND_CLR                     (1 << 5)
#define CMU_M33C2_2_M33C1_DATA2_IND_CLR                     (1 << 6)
#define CMU_M33C2_2_M33C1_DATA3_IND_CLR                     (1 << 7)

// reg_1e0
#define CMU_CFG_DIV_PWM0(n)                                 (((n) & 0xFFF) << 0)
#define CMU_CFG_DIV_PWM0_MASK                               (0xFFF << 0)
#define CMU_CFG_DIV_PWM0_SHIFT                              (0)
#define CMU_SEL_OSC_PWM0                                    (1 << 12)
#define CMU_EN_OSC_PWM0                                     (1 << 13)
#define CMU_CFG_DIV_PWM1(n)                                 (((n) & 0xFFF) << 16)
#define CMU_CFG_DIV_PWM1_MASK                               (0xFFF << 16)
#define CMU_CFG_DIV_PWM1_SHIFT                              (16)
#define CMU_SEL_OSC_PWM1                                    (1 << 28)
#define CMU_EN_OSC_PWM1                                     (1 << 29)

// reg_1e4
#define CMU_CFG_DIV_PWM2(n)                                 (((n) & 0xFFF) << 0)
#define CMU_CFG_DIV_PWM2_MASK                               (0xFFF << 0)
#define CMU_CFG_DIV_PWM2_SHIFT                              (0)
#define CMU_SEL_OSC_PWM2                                    (1 << 12)
#define CMU_EN_OSC_PWM2                                     (1 << 13)
#define CMU_CFG_DIV_PWM3(n)                                 (((n) & 0xFFF) << 16)
#define CMU_CFG_DIV_PWM3_MASK                               (0xFFF << 16)
#define CMU_CFG_DIV_PWM3_SHIFT                              (16)
#define CMU_SEL_OSC_PWM3                                    (1 << 28)
#define CMU_EN_OSC_PWM3                                     (1 << 29)

// reg_1e8
#define CMU_CFG_DIV_PWM4(n)                                 (((n) & 0xFFF) << 0)
#define CMU_CFG_DIV_PWM4_MASK                               (0xFFF << 0)
#define CMU_CFG_DIV_PWM4_SHIFT                              (0)
#define CMU_SEL_OSC_PWM4                                    (1 << 12)
#define CMU_EN_OSC_PWM4                                     (1 << 13)
#define CMU_CFG_DIV_PWM5(n)                                 (((n) & 0xFFF) << 16)
#define CMU_CFG_DIV_PWM5_MASK                               (0xFFF << 16)
#define CMU_CFG_DIV_PWM5_SHIFT                              (16)
#define CMU_SEL_OSC_PWM5                                    (1 << 28)
#define CMU_EN_OSC_PWM5                                     (1 << 29)

// reg_1ec
#define CMU_CFG_DIV_PWM6(n)                                 (((n) & 0xFFF) << 0)
#define CMU_CFG_DIV_PWM6_MASK                               (0xFFF << 0)
#define CMU_CFG_DIV_PWM6_SHIFT                              (0)
#define CMU_SEL_OSC_PWM6                                    (1 << 12)
#define CMU_EN_OSC_PWM6                                     (1 << 13)
#define CMU_CFG_DIV_PWM7(n)                                 (((n) & 0xFFF) << 16)
#define CMU_CFG_DIV_PWM7_MASK                               (0xFFF << 16)
#define CMU_CFG_DIV_PWM7_SHIFT                              (16)
#define CMU_SEL_OSC_PWM7                                    (1 << 28)
#define CMU_EN_OSC_PWM7                                     (1 << 29)

// reg_1f0
#define CMU_MANUAL_EN_BTC2SYS                               (1 << 0)
#define CMU_MANUAL_EN_SYS2BTC                               (1 << 1)
#define CMU_MANUAL_EN_SYS2CODEC                             (1 << 2)
#define CMU_MANUAL_EN_AON                                   (1 << 3)
#define CMU_MANUAL_EN_AON2AHB0                              (1 << 4)
#define CMU_REG_FLASH_CACHE_ADDR_SEL                        (1 << 5)

// reg_1f4
#define CMU_WAKEUP_IRQ1_MASK_31_0(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_WAKEUP_IRQ1_MASK_31_0_MASK                      (0xFFFFFFFF << 0)
#define CMU_WAKEUP_IRQ1_MASK_31_0_SHIFT                     (0)

// reg_1f8
#define CMU_WAKEUP_IRQ1_MASK_63_32(n)                       (((n) & 0xFFFFFFFF) << 0)
#define CMU_WAKEUP_IRQ1_MASK_63_32_MASK                     (0xFFFFFFFF << 0)
#define CMU_WAKEUP_IRQ1_MASK_63_32_SHIFT                    (0)

// reg_1fc
#define CMU_WAKEUP_IRQ2_MASK_31_0(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_WAKEUP_IRQ2_MASK_31_0_MASK                      (0xFFFFFFFF << 0)
#define CMU_WAKEUP_IRQ2_MASK_31_0_SHIFT                     (0)

// reg_200
#define CMU_WAKEUP_IRQ2_MASK_63_32(n)                       (((n) & 0xFFFFFFFF) << 0)
#define CMU_WAKEUP_IRQ2_MASK_63_32_MASK                     (0xFFFFFFFF << 0)
#define CMU_WAKEUP_IRQ2_MASK_63_32_SHIFT                    (0)

// reg_204
#define CMU_WAKEUP_IRQ1_MASK_79_64(n)                       (((n) & 0xFFFF) << 0)
#define CMU_WAKEUP_IRQ1_MASK_79_64_MASK                     (0xFFFF << 0)
#define CMU_WAKEUP_IRQ1_MASK_79_64_SHIFT                    (0)
#define CMU_WAKEUP_IRQ2_MASK_79_64(n)                       (((n) & 0xFFFF) << 16)
#define CMU_WAKEUP_IRQ2_MASK_79_64_MASK                     (0xFFFF << 16)
#define CMU_WAKEUP_IRQ2_MASK_79_64_SHIFT                    (16)

// reg_208
#define CMU_EN_WINTR                                        (1 << 0)
#define CMU_CLR_WINTR                                       (1 << 1)
#define CMU_MASK_WINTR                                      (1 << 2)
#define CMU_EN_RINTR                                        (1 << 3)
#define CMU_CLR_RINTR                                       (1 << 4)
#define CMU_MASK_RINTR                                      (1 << 5)
#define CMU_EN_RXFIFO_FULL_INTR                             (1 << 6)
#define CMU_CLR_RXFIFO_FULL_INTR                            (1 << 7)
#define CMU_MASK_RXFIFO_FULL_INTR                           (1 << 8)
#define CMU_RAW_WINTR                                       (1 << 9)
#define CMU_MASKED_WINTR                                    (1 << 10)
#define CMU_RAW_RINTR                                       (1 << 11)
#define CMU_MASKED_RINTR                                    (1 << 12)
#define CMU_RAW_RXFIFO_FULL_INTR                            (1 << 13)
#define CMU_MASKED_RXFIFO_FULL_INTR                         (1 << 14)

// reg_214
#define CMU_BT_SYNC_INTR                                    (1 << 7)
#define CMU_BT_SYNC_INTR_MSK                                (1 << 12)

// reg_218
#define CMU_BT_SYNC_INTR_CLR                                (1 << 7)
#define CMU_BT_SYNC_INTR_MSK                                (1 << 12)

// reg_21c
#define CMU_BT_TOG_TRIG0_INTR                               (1 << 0)
#define CMU_BT_TOG_TRIG1_INTR                               (1 << 1)
#define CMU_BT_TOG_TRIG2_INTR                               (1 << 2)
#define CMU_BT_TOG_TRIG3_INTR                               (1 << 3)
#define CMU_BT_TOG_TRIG4_INTR                               (1 << 4)
#define CMU_BT_TOG_TRIG5_INTR                               (1 << 5)
#define CMU_BT_TOG_TRIG6_INTR                               (1 << 6)
#define CMU_BT_TOG_TRIG7_INTR                               (1 << 7)
#define CMU_BT_TOG_TRIG0_INTR_MSK                           (1 << 8)
#define CMU_BT_TOG_TRIG1_INTR_MSK                           (1 << 9)
#define CMU_BT_TOG_TRIG2_INTR_MSK                           (1 << 10)
#define CMU_BT_TOG_TRIG3_INTR_MSK                           (1 << 11)
#define CMU_BT_TOG_TRIG4_INTR_MSK                           (1 << 12)
#define CMU_BT_TOG_TRIG5_INTR_MSK                           (1 << 13)
#define CMU_BT_TOG_TRIG6_INTR_MSK                           (1 << 14)
#define CMU_BT_TOG_TRIG7_INTR_MSK                           (1 << 15)

// reg_220
#define CMU_BT_TOG_TRIG0_INTR_CLR                           (1 << 0)
#define CMU_BT_TOG_TRIG1_INTR_CLR                           (1 << 1)
#define CMU_BT_TOG_TRIG2_INTR_CLR                           (1 << 2)
#define CMU_BT_TOG_TRIG3_INTR_CLR                           (1 << 3)
#define CMU_BT_TOG_TRIG4_INTR_CLR                           (1 << 4)
#define CMU_BT_TOG_TRIG5_INTR_CLR                           (1 << 5)
#define CMU_BT_TOG_TRIG6_INTR_CLR                           (1 << 6)
#define CMU_BT_TOG_TRIG7_INTR_CLR                           (1 << 7)

// reg_224
#define CMU_RD_TIMER_TRIG(n)                                (((n) & 0xFFFFFFFF) << 0)
#define CMU_RD_TIMER_TRIG_MASK                              (0xFFFFFFFF << 0)
#define CMU_RD_TIMER_TRIG_SHIFT                             (0)

// reg_228
#define CMU_RD_TIMER_TRIG_I2S0(n)                           (((n) & 0xFFFFFFFF) << 0)
#define CMU_RD_TIMER_TRIG_I2S0_MASK                         (0xFFFFFFFF << 0)
#define CMU_RD_TIMER_TRIG_I2S0_SHIFT                        (0)

// reg_22c
#define CMU_RD_TIMER_TRIG_I2S1(n)                           (((n) & 0xFFFFFFFF) << 0)
#define CMU_RD_TIMER_TRIG_I2S1_MASK                         (0xFFFFFFFF << 0)
#define CMU_RD_TIMER_TRIG_I2S1_SHIFT                        (0)

// reg_230
#define CMU_RD_TIMER_TRIG_I2S2(n)                           (((n) & 0xFFFFFFFF) << 0)
#define CMU_RD_TIMER_TRIG_I2S2_MASK                         (0xFFFFFFFF << 0)
#define CMU_RD_TIMER_TRIG_I2S2_SHIFT                        (0)

// reg_234
#define CMU_RD_TIMER_TRIG_I2S3(n)                           (((n) & 0xFFFFFFFF) << 0)
#define CMU_RD_TIMER_TRIG_I2S3_MASK                         (0xFFFFFFFF << 0)
#define CMU_RD_TIMER_TRIG_I2S3_SHIFT                        (0)

// reg_240
#define CMU_RD_TIMER_SEL0(n)                                (((n) & 0x3F) << 0)
#define CMU_RD_TIMER_SEL0_MASK                              (0x3F << 0)
#define CMU_RD_TIMER_SEL0_SHIFT                             (0)
#define CMU_RD_TIMER_SEL1(n)                                (((n) & 0x3F) << 6)
#define CMU_RD_TIMER_SEL1_MASK                              (0x3F << 6)
#define CMU_RD_TIMER_SEL1_SHIFT                             (6)
#define CMU_RD_TIMER_SEL2(n)                                (((n) & 0x3F) << 12)
#define CMU_RD_TIMER_SEL2_MASK                              (0x3F << 12)
#define CMU_RD_TIMER_SEL2_SHIFT                             (12)
#define CMU_RD_TIMER_SEL3(n)                                (((n) & 0x3F) << 18)
#define CMU_RD_TIMER_SEL3_MASK                              (0x3F << 18)
#define CMU_RD_TIMER_SEL3_SHIFT                             (18)

// reg_244
#define CMU_BT_TOG_TRIG0_MASK                               (1 << 0)
#define CMU_BT_TOG_TRIG1_MASK                               (1 << 1)
#define CMU_BT_TOG_TRIG2_MASK                               (1 << 2)
#define CMU_BT_TOG_TRIG3_MASK                               (1 << 3)
#define CMU_BT_TOG_TRIG4_MASK                               (1 << 4)
#define CMU_BT_TOG_TRIG5_MASK                               (1 << 5)
#define CMU_BT_TOG_TRIG6_MASK                               (1 << 6)
#define CMU_BT_TOG_TRIG7_MASK                               (1 << 7)
#define CMU_BT_SYNC_MASK                                    (1 << 8)

// reg_250
#define CMU_FREE_TIMER_LOAD                               (1 << 0)

// reg_300
#define CMU_SDIO_SLV_SD_MMC_SEL(n)                          (((n) & 0x3) << 0)
#define CMU_SDIO_SLV_SD_MMC_SEL_MASK                        (0x3 << 0)
#define CMU_SDIO_SLV_SD_MMC_SEL_SHIFT                       (0)
#define CMU_SDIO_SLV_SD_VER_SEL                             (1 << 2)
#define CMU_SDIO_SLV_MMC_VER_SEL                            (1 << 3)
#define CMU_SDIO_SLV_ESD_CMD_ACCEPT                         (1 << 4)
#define CMU_SDIO_SLV_LRST                                   (1 << 5)
#define CMU_SDIO_SLV_CLK_POL                                (1 << 6)
#define CMU_SDIO_SLV_TEST_SEL                               (1 << 7)
#define CMU_SDIO_SLV_DSR(n)                                 (((n) & 0xFFFF) << 8)
#define CMU_SDIO_SLV_DSR_MASK                               (0xFFFF << 8)
#define CMU_SDIO_SLV_DSR_SHIFT                              (8)

// reg_304
#define CMU_SDIO_TEST_IO_CMD_START                          (1 << 0)
#define CMU_SDIO_TEST_IO_DATA0_START                        (1 << 1)
#define CMU_SDIO_TEST_IO_DATA1_START                        (1 << 2)
#define CMU_SDIO_TEST_IO_DATA2_START                        (1 << 3)
#define CMU_SDIO_TEST_IO_DATA3_START                        (1 << 4)
#define CMU_SDIO_TEST_IO_CMD_OUT                            (1 << 5)
#define CMU_SDIO_TEST_IO_DATA0_OUT                          (1 << 6)
#define CMU_SDIO_TEST_IO_DATA1_OUT                          (1 << 7)
#define CMU_SDIO_TEST_IO_DATA2_OUT                          (1 << 8)
#define CMU_SDIO_TEST_IO_DATA3_OUT                          (1 << 9)
#define CMU_SDIO_TEST_CLK_EN                                (1 << 10)
#define CMU_SDIO_TEST_SDCLK_SEL                             (1 << 11)
#define CMU_SDIO_SLV_EN_OCLK                                (1 << 12)

// reg_308
#define CMU_SDIO_TEST_IO_CMD_TX(n)                          (((n) & 0xFFFFFFFF) << 0)
#define CMU_SDIO_TEST_IO_CMD_TX_MASK                        (0xFFFFFFFF << 0)
#define CMU_SDIO_TEST_IO_CMD_TX_SHIFT                       (0)

// reg_30c
#define CMU_SDIO_TEST_IO_DATA0_TX(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_SDIO_TEST_IO_DATA0_TX_MASK                      (0xFFFFFFFF << 0)
#define CMU_SDIO_TEST_IO_DATA0_TX_SHIFT                     (0)

// reg_310
#define CMU_SDIO_TEST_IO_DATA1_TX(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_SDIO_TEST_IO_DATA1_TX_MASK                      (0xFFFFFFFF << 0)
#define CMU_SDIO_TEST_IO_DATA1_TX_SHIFT                     (0)

// reg_314
#define CMU_SDIO_TEST_IO_DATA2_TX(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_SDIO_TEST_IO_DATA2_TX_MASK                      (0xFFFFFFFF << 0)
#define CMU_SDIO_TEST_IO_DATA2_TX_SHIFT                     (0)

// reg_318
#define CMU_SDIO_TEST_IO_DATA3_TX(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_SDIO_TEST_IO_DATA3_TX_MASK                      (0xFFFFFFFF << 0)
#define CMU_SDIO_TEST_IO_DATA3_TX_SHIFT                     (0)

// reg_31c
#define CMU_SDIO_TEST_IO_CMD_RX(n)                          (((n) & 0xFFFFFFFF) << 0)
#define CMU_SDIO_TEST_IO_CMD_RX_MASK                        (0xFFFFFFFF << 0)
#define CMU_SDIO_TEST_IO_CMD_RX_SHIFT                       (0)

// reg_320
#define CMU_SDIO_TEST_IO_DATA0_RX(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_SDIO_TEST_IO_DATA0_RX_MASK                      (0xFFFFFFFF << 0)
#define CMU_SDIO_TEST_IO_DATA0_RX_SHIFT                     (0)

// reg_324
#define CMU_SDIO_TEST_IO_DATA1_RX(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_SDIO_TEST_IO_DATA1_RX_MASK                      (0xFFFFFFFF << 0)
#define CMU_SDIO_TEST_IO_DATA1_RX_SHIFT                     (0)

// reg_328
#define CMU_SDIO_TEST_IO_DATA2_RX(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_SDIO_TEST_IO_DATA2_RX_MASK                      (0xFFFFFFFF << 0)
#define CMU_SDIO_TEST_IO_DATA2_RX_SHIFT                     (0)

// reg_32c
#define CMU_SDIO_TEST_IO_DATA3_RX(n)                        (((n) & 0xFFFFFFFF) << 0)
#define CMU_SDIO_TEST_IO_DATA3_RX_MASK                      (0xFFFFFFFF << 0)
#define CMU_SDIO_TEST_IO_DATA3_RX_SHIFT                     (0)

// reg_330
#define CMU_SDIO_TEST_IO_CMD_DONE                           (1 << 0)
#define CMU_SDIO_TEST_IO_DATA0_DONE                         (1 << 1)
#define CMU_SDIO_TEST_IO_DATA1_DONE                         (1 << 2)
#define CMU_SDIO_TEST_IO_DATA2_DONE                         (1 << 3)
#define CMU_SDIO_TEST_IO_DATA3_DONE                         (1 << 4)
#define CMU_SDIO_TEST_IO_CMD_FAIL                           (1 << 5)
#define CMU_SDIO_TEST_IO_DATA0_FAIL                         (1 << 6)
#define CMU_SDIO_TEST_IO_DATA1_FAIL                         (1 << 7)
#define CMU_SDIO_TEST_IO_DATA2_FAIL                         (1 << 8)
#define CMU_SDIO_TEST_IO_DATA3_FAIL                         (1 << 9)
#define CMU_SDIO_TEST_IO_CMD_OK                             (1 << 10)
#define CMU_SDIO_TEST_IO_DATA0_OK                           (1 << 11)
#define CMU_SDIO_TEST_IO_DATA1_OK                           (1 << 12)
#define CMU_SDIO_TEST_IO_DATA2_OK                           (1 << 13)
#define CMU_SDIO_TEST_IO_DATA3_OK                           (1 << 14)

// reg_3e0
#define CMU_RF_2P_HDE_EMAA(n)                               (((n) & 0x7) << 0)
#define CMU_RF_2P_HDE_EMAA_MASK                             (0x7 << 0)
#define CMU_RF_2P_HDE_EMAA_SHIFT                            (0)
#define CMU_RF_2P_HDE_EMAB(n)                               (((n) & 0x7) << 3)
#define CMU_RF_2P_HDE_EMAB_MASK                             (0x7 << 3)
#define CMU_RF_2P_HDE_EMAB_SHIFT                            (3)
#define CMU_RF_2P_HDE_EMASA                                 (1 << 6)
#define CMU_RF_2P_HDE_WABLM(n)                              (((n) & 0x3) << 7)
#define CMU_RF_2P_HDE_WABLM_MASK                            (0x3 << 7)
#define CMU_RF_2P_HDE_WABLM_SHIFT                           (7)
#define CMU_RF_2P_HDE_WABL                                  (1 << 9)

// reg_3e8
#define CMU_SLP_SDIO_SLV_PGEN                               (1 << 0)
#define CMU_SLP_SDIO_SLV_RET1N                              (1 << 1)
#define CMU_SLP_SDIO_SLV_RET2N                              (1 << 2)
#define CMU_SDIO_SLV_PGEN                                   (1 << 3)
#define CMU_SDIO_SLV_RET1N                                  (1 << 4)
#define CMU_SDIO_SLV_RET2N                                  (1 << 5)

// MCU System AHB Clocks:
#define SYS_HCLK_CORE0                                      (1 << 0)
#define SYS_HRST_CORE0                                      (1 << 0)
#define SYS_HCLK_ROM0                                       (1 << 1)
#define SYS_HRST_ROM0                                       (1 << 1)
#define SYS_HCLK_ROM1                                       (1 << 2)
#define SYS_HRST_ROM1                                       (1 << 2)
#define SYS_HCLK_FLASH1                                     (1 << 3)
#define SYS_HRST_FLASH1                                     (1 << 3)
#define SYS_HCLK_RAM0                                       (1 << 4)
#define SYS_HRST_RAM0                                       (1 << 4)
#define SYS_HCLK_RAM1                                       (1 << 5)
#define SYS_HRST_RAM1                                       (1 << 5)
#define SYS_HCLK_RAM2                                       (1 << 6)
#define SYS_HRST_RAM2                                       (1 << 6)
#define SYS_HCLK_CORDIC                                     (1 << 7)
#define SYS_HRST_CORDIC                                     (1 << 7)
#define SYS_HCLK_AHB0                                       (1 << 8)
#define SYS_HRST_AHB0                                       (1 << 8)
#define SYS_HCLK_AHB1                                       (1 << 9)
#define SYS_HRST_AHB1                                       (1 << 9)
#define SYS_HCLK_AH2H_BT                                    (1 << 10)
#define SYS_HRST_AH2H_BT                                    (1 << 10)
#define SYS_HCLK_ADMA                                       (1 << 11)
#define SYS_HRST_ADMA                                       (1 << 11)
#define SYS_HCLK_GDMA                                       (1 << 12)
#define SYS_HRST_GDMA                                       (1 << 12)
#define SYS_HCLK_PSPY                                       (1 << 13)
#define SYS_HRST_PSPY                                       (1 << 13)
#define SYS_HCLK_FLASH                                      (1 << 14)
#define SYS_HRST_FLASH                                      (1 << 14)
#define SYS_HCLK_EMMC                                       (1 << 15)
#define SYS_HRST_EMMC                                       (1 << 15)
#define SYS_HCLK_USBC                                       (1 << 16)
#define SYS_HRST_USBC                                       (1 << 16)
#define SYS_HCLK_CODEC                                      (1 << 17)
#define SYS_HRST_CODEC                                      (1 << 17)
#define SYS_HCLK_CP0                                        (1 << 18)
#define SYS_HRST_CP0                                        (1 << 18)
#define SYS_HCLK_BT_TPORT                                   (1 << 19)
#define SYS_HRST_BT_TPORT                                   (1 << 19)
#define SYS_HCLK_USBH                                       (1 << 20)
#define SYS_HRST_USBH                                       (1 << 20)
#define SYS_HCLK_LCDC                                       (1 << 21)
#define SYS_HRST_LCDC                                       (1 << 21)
#define SYS_HCLK_BT_DUMP                                    (1 << 22)
#define SYS_HRST_BT_DUMP                                    (1 << 22)
#define SYS_HCLK_CORE1                                      (1 << 23)
#define SYS_HRST_CORE1                                      (1 << 23)
#define SYS_HCLK_RAM3                                       (1 << 24)
#define SYS_HRST_RAM3                                       (1 << 24)
#define SYS_HCLK_RAM4                                       (1 << 25)
#define SYS_HRST_RAM4                                       (1 << 25)
#define SYS_HCLK_RAM5                                       (1 << 26)
#define SYS_HRST_RAM5                                       (1 << 26)
#define SYS_HCLK_RAM6                                       (1 << 27)
#define SYS_HRST_RAM6                                       (1 << 27)
#define SYS_HCLK_BCM                                        (1 << 28)
#define SYS_HRST_BCM                                        (1 << 28)
#define SYS_HCLK_CACHE0                                     (1 << 29)
#define SYS_HRST_CACHE0                                     (1 << 29)
#define SYS_HCLK_AH2H_CODEC                                 (1 << 30)
#define SYS_HRST_AH2H_CODEC                                 (1 << 30)
#define SYS_HCLK_SPI_AHB                                    (1 << 31)
#define SYS_HRST_SPI_AHB                                    (1 << 31)

// MCU System APB Clocks:
#define SYS_PCLK_CMU                                        (1 << 0)
#define SYS_PRST_CMU                                        (1 << 0)
#define SYS_PCLK_WDT                                        (1 << 1)
#define SYS_PRST_WDT                                        (1 << 1)
#define SYS_PCLK_TIMER0                                     (1 << 2)
#define SYS_PRST_TIMER0                                     (1 << 2)
#define SYS_PCLK_TIMER1                                     (1 << 3)
#define SYS_PRST_TIMER1                                     (1 << 3)
#define SYS_PCLK_TIMER2                                     (1 << 4)
#define SYS_PRST_TIMER2                                     (1 << 4)
#define SYS_PCLK_I2C0                                       (1 << 5)
#define SYS_PRST_I2C0                                       (1 << 5)
#define SYS_PCLK_I2C1                                       (1 << 6)
#define SYS_PRST_I2C1                                       (1 << 6)
#define SYS_PCLK_SPI                                        (1 << 7)
#define SYS_PRST_SPI                                        (1 << 7)
#define SYS_PCLK_TRNG                                       (1 << 8)
#define SYS_PRST_TRNG                                       (1 << 8)
#define SYS_PCLK_SPI_ITN                                    (1 << 9)
#define SYS_PRST_SPI_ITN                                    (1 << 9)
#define SYS_PCLK_UART0                                      (1 << 10)
#define SYS_PRST_UART0                                      (1 << 10)
#define SYS_PCLK_UART1                                      (1 << 11)
#define SYS_PRST_UART1                                      (1 << 11)
#define SYS_PCLK_UART2                                      (1 << 12)
#define SYS_PRST_UART2                                      (1 << 12)
#define SYS_PCLK_PCM                                        (1 << 13)
#define SYS_PRST_PCM                                        (1 << 13)
#define SYS_PCLK_I2S0                                       (1 << 14)
#define SYS_PRST_I2S0                                       (1 << 14)
#define SYS_PCLK_SPDIF0                                     (1 << 15)
#define SYS_PRST_SPDIF0                                     (1 << 15)
#define SYS_PCLK_I2S1                                       (1 << 16)
#define SYS_PRST_I2S1                                       (1 << 16)
#define SYS_PCLK_BCM                                        (1 << 17)
#define SYS_PRST_BCM                                        (1 << 17)
#define SYS_PCLK_TZC                                        (1 << 18)
#define SYS_PRST_TZC                                        (1 << 18)
#define SYS_PCLK_UART5                                      (1 << 19)
#define SYS_PRST_UART5                                      (1 << 19)
#define SYS_PCLK_PPI                                        (1 << 20)
#define SYS_PRST_PPI                                        (1 << 20)
#define SYS_PCLK_PSPY                                       (1 << 21)
#define SYS_PRST_PSPY                                       (1 << 21)
#define SYS_PCLK_I2C2                                       (1 << 22)
#define SYS_PRST_I2C2                                       (1 << 22)
#define SYS_PCLK_I2C3                                       (1 << 23)
#define SYS_PRST_I2C3                                       (1 << 23)
#define SYS_PCLK_I2C4                                       (1 << 24)
#define SYS_PRST_I2C4                                       (1 << 24)
#define SYS_PCLK_PWM0                                       (1 << 25)
#define SYS_PRST_PWM0                                       (1 << 25)
#define SYS_PCLK_PWM1                                       (1 << 26)
#define SYS_PRST_PWM1                                       (1 << 26)
#define SYS_PCLK_CSI                                        (1 << 27)
#define SYS_PRST_CSI                                        (1 << 27)
#define SYS_PCLK_UART3                                      (1 << 28)
#define SYS_PRST_UART3                                      (1 << 28)
#define SYS_PCLK_SPI1                                       (1 << 29)
#define SYS_PRST_SPI1                                       (1 << 29)
#define SYS_PCLK_SPI2                                       (1 << 30)
#define SYS_PRST_SPI2                                       (1 << 30)
#define SYS_PCLK_RSMP                                       (1 << 31)
#define SYS_PRST_RSMP                                       (1 << 31)

// MCU System Other Clocks:
#define SYS_OCLK_SLEEP                                      (1 << 0)
#define SYS_ORST_SLEEP                                      (1 << 0)
#define SYS_OCLK_FLASH                                      (1 << 1)
#define SYS_ORST_FLASH                                      (1 << 1)
#define SYS_OCLK_USB                                        (1 << 2)
#define SYS_ORST_USB                                        (1 << 2)
#define SYS_OCLK_EMMC                                       (1 << 3)
#define SYS_ORST_EMMC                                       (1 << 3)
#define SYS_OCLK_WDT                                        (1 << 4)
#define SYS_ORST_WDT                                        (1 << 4)
#define SYS_OCLK_TIMER0                                     (1 << 5)
#define SYS_ORST_TIMER0                                     (1 << 5)
#define SYS_OCLK_TIMER1                                     (1 << 6)
#define SYS_ORST_TIMER1                                     (1 << 6)
#define SYS_OCLK_TIMER2                                     (1 << 7)
#define SYS_ORST_TIMER2                                     (1 << 7)
#define SYS_OCLK_I2C0                                       (1 << 8)
#define SYS_ORST_I2C0                                       (1 << 8)
#define SYS_OCLK_I2C1                                       (1 << 9)
#define SYS_ORST_I2C1                                       (1 << 9)
#define SYS_OCLK_SPI                                        (1 << 10)
#define SYS_ORST_SPI                                        (1 << 10)
#define SYS_OCLK_SPI_ITN                                    (1 << 11)
#define SYS_ORST_SPI_ITN                                    (1 << 11)
#define SYS_OCLK_UART0                                      (1 << 12)
#define SYS_ORST_UART0                                      (1 << 12)
#define SYS_OCLK_UART1                                      (1 << 13)
#define SYS_ORST_UART1                                      (1 << 13)
#define SYS_OCLK_UART2                                      (1 << 14)
#define SYS_ORST_UART2                                      (1 << 14)
#define SYS_OCLK_I2S0                                       (1 << 15)
#define SYS_ORST_I2S0                                       (1 << 15)
#define SYS_OCLK_SPDIF0                                     (1 << 16)
#define SYS_ORST_SPDIF0                                     (1 << 16)
#define SYS_OCLK_PCM                                        (1 << 17)
#define SYS_ORST_PCM                                        (1 << 17)
#define SYS_OCLK_USB32K                                     (1 << 18)
#define SYS_ORST_USB32K                                     (1 << 18)
#define SYS_OCLK_I2S1                                       (1 << 19)
#define SYS_ORST_I2S1                                       (1 << 19)
#define SYS_OCLK_FLASH1                                     (1 << 20)
#define SYS_ORST_FLASH1                                     (1 << 20)
#define SYS_OCLK_DISPIX                                     (1 << 21)
#define SYS_ORST_DISPIX                                     (1 << 21)
#define SYS_OCLK_DISDSI                                     (1 << 22)
#define SYS_ORST_DISDSI                                     (1 << 22)
#define SYS_OCLK_I2C2                                       (1 << 23)
#define SYS_ORST_I2C2                                       (1 << 23)
#define SYS_OCLK_I2C3                                       (1 << 24)
#define SYS_ORST_I2C3                                       (1 << 24)
#define SYS_OCLK_SDMMC                                      (1 << 25)
#define SYS_ORST_SDMMC                                      (1 << 25)
#define SYS_OCLK_PSRAM                                      (1 << 26)
#define SYS_ORST_PSRAM                                      (1 << 26)
#define SYS_OCLK_DISPN                                      (1 << 27)
#define SYS_ORST_DISPN                                      (1 << 27)
#define SYS_OCLK_DISTV                                      (1 << 28)
#define SYS_ORST_DISTV                                      (1 << 28)
#define SYS_OCLK_2DPNTV                                     (1 << 29)
#define SYS_ORST_2DPNTV                                     (1 << 29)
#define SYS_OCLK_GPU                                        (1 << 30)
#define SYS_ORST_GPU                                        (1 << 30)
#define SYS_OCLK_LCDC_P                                     (1 << 31)
#define SYS_ORST_LCDC_P                                     (1 << 31)

// MCU System AXI Clocks:
#define SYS_XCLK_PSRAM                                      (1 << 0)
#define SYS_XRST_PSRAM                                      (1 << 0)
#define SYS_XCLK_SDMMC                                      (1 << 1)
#define SYS_XRST_SDMMC                                      (1 << 1)
#define SYS_XCLK_GPU                                        (1 << 2)
#define SYS_XRST_GPU                                        (1 << 2)
#define SYS_XCLK_L2CC                                       (1 << 3)
#define SYS_XRST_L2CC                                       (1 << 3)
#define SYS_XCLK_VMMU                                       (1 << 4)
#define SYS_XRST_VMMU                                       (1 << 4)
#define SYS_XCLK_GA2D                                       (1 << 5)
#define SYS_XRST_GA2D                                       (1 << 5)
#define SYS_XCLK_MISC                                       (1 << 6)
#define SYS_XRST_MISC                                       (1 << 6)
#define SYS_XCLK_LCDC                                       (1 << 7)
#define SYS_XRST_LCDC                                       (1 << 7)
#define SYS_XCLK_AHB2                                       (1 << 8)
#define SYS_XRST_AHB2                                       (1 << 8)
#define SYS_XCLK_CACHE1                                     (1 << 9)
#define SYS_XRST_CACHE1                                     (1 << 9)
#define SYS_XCLK_CP1                                        (1 << 10)
#define SYS_XRST_CP1                                        (1 << 10)
#define SYS_XCLK_CPUDUMP                                    (1 << 11)
#define SYS_XRST_CPUCUMP                                    (1 << 11)
#define SYS_XCLK_H2H_AON                                    (1 << 12)
#define SYS_XRST_H2H_AON                                    (1 << 12)
#define SYS_XCLK_CRC                                        (1 << 13)
#define SYS_XRST_CRC                                        (1 << 13)
#define SYS_XCLK_CHS                                        (1 << 14)
#define SYS_XRST_CHS                                        (1 << 14)
#define SYS_XCLK_CRCCHS                                     (1 << 15)
#define SYS_XRST_CRCCHS                                     (1 << 15)
#define SYS_XCLK_CORE2                                      (1 << 16)
#define SYS_XRST_CORE2                                      (1 << 16)
#define SYS_XCLK_CP2                                        (1 << 17)
#define SYS_XRST_CP2                                        (1 << 17)
#define SYS_XCLK_SDIOS                                      (1 << 18)
#define SYS_XRST_SDIOS                                      (1 << 18)
#define SYS_XCLK_CAN                                        (1 << 19)
#define SYS_XRST_CAN                                        (1 << 19)
#define SYS_XCLK_CSI                                        (1 << 20)
#define SYS_XRST_CSI                                        (1 << 20)

// MCU System Other_X Clocks:
#define SYS_OCLK_X_I2C4                                     (1 << 0)
#define SYS_ORST_X_I2C4                                     (1 << 0)
#define SYS_OCLK_X_PWM00                                    (1 << 1)
#define SYS_ORST_X_PWM00                                    (1 << 1)
#define SYS_OCLK_X_PWM01                                    (1 << 2)
#define SYS_ORST_X_PWM01                                    (1 << 2)
#define SYS_OCLK_X_PWM02                                    (1 << 3)
#define SYS_ORST_X_PWM02                                    (1 << 3)
#define SYS_OCLK_X_PWM03                                    (1 << 4)
#define SYS_ORST_X_PWM03                                    (1 << 4)
#define SYS_OCLK_X_SPI1                                     (1 << 5)
#define SYS_ORST_X_SPI1                                     (1 << 5)
#define SYS_OCLK_X_SPI2                                     (1 << 6)
#define SYS_ORST_X_SPI2                                     (1 << 6)
#define SYS_OCLK_X_UART4                                    (1 << 7)
#define SYS_ORST_X_UART4                                    (1 << 7)
#define SYS_OCLK_X_UART5                                    (1 << 8)
#define SYS_ORST_X_UART5                                    (1 << 8)
#define SYS_OCLK_X_PPI                                      (1 << 9)
#define SYS_ORST_X_PPI                                      (1 << 9)
#define SYS_OCLK_X_DISQSPI                                  (1 << 10)
#define SYS_ORST_X_DISQSPI                                  (1 << 10)
#define SYS_OCLK_X_UART3                                    (1 << 11)
#define SYS_ORST_X_UART3                                    (1 << 11)
#define SYS_OCLK_X_PWM10                                    (1 << 12)
#define SYS_ORST_X_PWM10                                    (1 << 12)
#define SYS_OCLK_X_PWM11                                    (1 << 13)
#define SYS_ORST_X_PWM11                                    (1 << 13)
#define SYS_OCLK_X_PWM12                                    (1 << 14)
#define SYS_ORST_X_PWM12                                    (1 << 14)
#define SYS_OCLK_X_PWM13                                    (1 << 15)
#define SYS_ORST_X_PWM13                                    (1 << 15)
#define SYS_OCLK_X_CAN                                      (1 << 16)
#define SYS_ORST_X_CAN                                      (1 << 16)
#define SYS_OCLK_X_CSI                                      (1 << 17)
#define SYS_ORST_X_CSI                                      (1 << 17)
#define SYS_OCLK_X_CSI_PHY                                  (1 << 18)
#define SYS_ORST_X_CSI_PHY                                  (1 << 18)
#define SYS_OCLK_X_CSI_P                                    (1 << 19)
#define SYS_ORST_X_CSI_P                                    (1 << 19)
#define SYS_OCLK_X_RSTX                                     (1 << 20)
#define SYS_ORST_X_RSTX                                     (1 << 20)
#endif

