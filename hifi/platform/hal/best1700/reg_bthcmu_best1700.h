/***************************************************************************
 *
 * Copyright 2020-2022 BES.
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
#ifndef __REG_BTHCMU_BEST1700_H__
#define __REG_BTHCMU_BEST1700_H__

#include "plat_types.h"

struct BTHCMU_T {
    __IO uint32_t HCLK_ENABLE;      // 0x00
    __IO uint32_t HCLK_DISABLE;     // 0x04
    __IO uint32_t PCLK_ENABLE;      // 0x08
    __IO uint32_t PCLK_DISABLE;     // 0x0C
    __IO uint32_t OCLK_ENABLE;      // 0x10
    __IO uint32_t OCLK_DISABLE;     // 0x14
    __IO uint32_t HCLK_MODE;        // 0x18
    __IO uint32_t PCLK_MODE;        // 0x1C
    __IO uint32_t OCLK_MODE;        // 0x20
    __IO uint32_t REG_RAM_CFG0;     // 0x24
    __IO uint32_t HRESET_PULSE;     // 0x28
    __IO uint32_t PRESET_PULSE;     // 0x2C
    __IO uint32_t ORESET_PULSE;     // 0x30
    __IO uint32_t HRESET_SET;       // 0x34
    __IO uint32_t HRESET_CLR;       // 0x38
    __IO uint32_t PRESET_SET;       // 0x3C
    __IO uint32_t PRESET_CLR;       // 0x40
    __IO uint32_t ORESET_SET;       // 0x44
    __IO uint32_t ORESET_CLR;       // 0x48
    __IO uint32_t I2S_MCLK;         // 0x4C
    __IO uint32_t BOOTMODE;         // 0x50
    __IO uint32_t MCU_TIMER;        // 0x54
    __IO uint32_t SLEEP;            // 0x58
    __IO uint32_t PERIPH_CLK;       // 0x5C
    __IO uint32_t SYS_CLK_ENABLE;   // 0x60
    __IO uint32_t SYS_CLK_DISABLE;  // 0x64
    __IO uint32_t SYS_DIV;          // 0x68
    __IO uint32_t REG_RAM_CFG1;     // 0x6C
    __IO uint32_t UART_CLK;         // 0x70
    __IO uint32_t CPU_CFG;          // 0x74
    __IO uint32_t ISIRQ1_SET;       // 0x78
    __IO uint32_t ISIRQ1_CLR;       // 0x7C
    __IO uint32_t WRITE_UNLOCK;     // 0x80
    __IO uint32_t CPU_IDLE_GATE;    // 0x84
    __IO uint32_t CORE_BECO;        // 0x88
    __IO uint32_t WAKEUP_CLK_CFG;   // 0x8C
    __IO uint32_t FAST_TIMER;       // 0x90
    __IO uint32_t FAST_TIMER_HI;    // 0x94
    __IO uint32_t FAST_TIMER_SET;   // 0x98
    __IO uint32_t FAST_TIMER_HI_SET; // 0x9C
    __IO uint32_t ISIRQ_SET;        // 0xA0
    __IO uint32_t ISIRQ_CLR;        // 0xA4
    __IO uint32_t WFDMA_CFG;        // 0xA8
    __IO uint32_t RESERVED_0AC;     // 0xAC
    __IO uint32_t MCU2BT_INTMASK0;  // 0xB0
    __IO uint32_t MCU2BT_INTMASK1;  // 0xB4
    __IO uint32_t RESERVED_0B8;     // 0xB8
    __IO uint32_t RESERVED_0BC;     // 0xBC
    __IO uint32_t MEMSC[4];         // 0xC0
    __I  uint32_t MEMSC_STATUS;     // 0xD0
    __IO uint32_t RESERVED_0D4[3];  // 0xD4
    __IO uint32_t GDMA_CH0_4_REQ;   // 0xE0
    __IO uint32_t GDMA_CH5_9_REQ;   // 0xE4
    __IO uint32_t GDMA_CH10_14_REQ; // 0xE8
    __IO uint32_t GDMA_CH15_REQ;    // 0xEC
    __IO uint32_t MISC;             // 0xF0
    __IO uint32_t SIMU_RES;         // 0xF4
    __IO uint32_t MISC_0F8;         // 0xF8
    __IO uint32_t RESERVED_0FC[6];  // 0xFC
    __IO uint32_t REG_RAM_CFG2;     // 0x114
    __IO uint32_t TPORT_IRQ_LEN;    // 0x118
    __IO uint32_t TPORT_CUR_ADDR;   // 0x11C
    __IO uint32_t TPORT_START;      // 0x120
    __IO uint32_t TPORT_END;        // 0x124
    __IO uint32_t RESERVED_128;     // 0x128
    __IO uint32_t RESERVED_12C;     // 0x12C
    __IO uint32_t TPORT_CTRL;       // 0x130
    __IO uint32_t BTH2SYS_IRQ_SET;  // 0x134
    __IO uint32_t BTH2SYS_IRQ_CLR;  // 0x138
    __IO uint32_t BTH2SYS_INTMASK0; // 0x13C
    __IO uint32_t BTH2SYS_INTMASK1; // 0x140
    __IO uint32_t BT_TOG_IRQ;       // 0x144
    __IO uint32_t BT_TOG_IRQ_CLR;   // 0x148
    __IO uint32_t ADMA_CH0_4_REQ;   // 0x14C
    __IO uint32_t ADMA_CH5_9_REQ;   // 0x150
    __IO uint32_t ADMA_CH10_14_REQ; // 0x154
    __IO uint32_t MCU2WIFI_IRQ_SET; // 0x158
    __IO uint32_t MCU2WIFI_IRQ_CLR; // 0x15C
    __IO uint32_t BTH2WIFI_INTMASK0; // 0x160
    __IO uint32_t BTH2WIFI_INTMASK1; // 0x164
    __IO uint32_t BTH2SYS_MASK_SET; // 0x168
    __IO uint32_t BTH2SYS_MASK_CLR; // 0x16C
    __IO uint32_t BTH2SYS_IRQ_TX_STATUS; // 0x170
    __IO uint32_t BTH2SYS_IRQ_RX_STATUS; // 0x174
    __IO uint32_t CP2MCU_IRQ_SET;   // 0x178
    __IO uint32_t CP2MCU_IRQ_CLR;   // 0x17C
    __IO uint32_t MCU2CP_IRQ_SET;   // 0x180
    __IO uint32_t MCU2CP_IRQ_CLR;   // 0x184
    __IO uint32_t RESERVED_188;     // 0x188
    __IO uint32_t RESERVED_18C;     // 0x18C
    __IO uint32_t MCU2BT_INTMASK2;  // 0x190
    __IO uint32_t MCU2BT_INTMASK3;  // 0x194
    __IO uint32_t BTH2WIFI_INTMASK2; // 0x198
    __IO uint32_t BTH2WIFI_INTMASK3; // 0x19C
    __IO uint32_t BTH2SYS_INTMASK2; // 0x1A0
    __IO uint32_t BTH2SYS_INTMASK3; // 0x1A4
    __IO uint32_t BTHC0_WAKEUP_MASK0; // 0x1A8
    __IO uint32_t BTHC0_WAKEUP_MASK1; // 0x1AC
    __IO uint32_t BTHC0_WAKEUP_MASK2; // 0x1B0
    __IO uint32_t BTHC0_WAKEUP_MASK3; // 0x1B4
    __IO uint32_t BTHC1_WAKEUP_MASK0; // 0x1B8
    __IO uint32_t BTHC1_WAKEUP_MASK1; // 0x1BC
    __IO uint32_t BTHC1_WAKEUP_MASK2; // 0x1C0
    __IO uint32_t BTHC1_WAKEUP_MASK3; // 0x1C4
    __IO uint32_t I2C_CLK;          // 0x1C8
    __IO uint32_t RESERVED_1CC;     // 0x1CC
    __IO uint32_t I2S_CLK;          // 0x1D0
    __IO uint32_t PWM01_CLK;        // 0x1D4
    __IO uint32_t PWM23_CLK;        // 0x1D8
    __IO uint32_t QCLK_ENABLE;      // 0x1DC
    __IO uint32_t QCLK_DISABLE;     // 0x1E0
    __IO uint32_t QCLK_MODE;        // 0x1E4
    __IO uint32_t QRESET_PULSE;     // 0x1E8
    __IO uint32_t QRESET_SET;       // 0x1EC
    __IO uint32_t QRESET_CLR;       // 0x1F0
    __IO uint32_t OSC_EXT_TIMER;    // 0x1F4
    __IO uint32_t RB_STATE;         // 0x1F8
    __IO uint32_t RB_INTR;          // 0x1FC
    __IO uint32_t RB_CALIB_TIMER;   // 0x200
    __IO uint32_t SLEEP_TARGET;     // 0x204
    __IO uint32_t RB_LP_TIMER32K;   // 0x208
    __IO uint32_t I2S_DIV;          // 0x20C
    __IO uint32_t SPDIF_CLK;        // 0x210
    __IO uint32_t TIMER_TRIG_VAL0;  // 0x214
    __IO uint32_t TIMER_TRIG_VAL1;  // 0x218
    __IO uint32_t TIMER_TRIG_VAL2;  // 0x21C
    __IO uint32_t TIMER_TRIG_VAL3;  // 0x220
    __IO uint32_t TIMER_TRIG_SEL; 	// 0x224
    __IO uint32_t RESERVED_228[6]; 	// 0x228
    __IO uint32_t SPI_SLV_CFG;      // 0x240
    __IO uint32_t PVT_CFG;          // 0x244
    __IO uint32_t PVT_COUNT;        // 0x248
};

struct SAVED_BTHCMU_REGS_T {
    uint32_t HCLK_ENABLE;
    uint32_t PCLK_ENABLE;
    uint32_t OCLK_ENABLE;
    uint32_t HCLK_MODE;
    uint32_t PCLK_MODE;
    uint32_t OCLK_MODE;
    uint32_t REG_RAM_CFG0;
    uint32_t HRESET_CLR;
    uint32_t PRESET_CLR;
    uint32_t ORESET_CLR;
    uint32_t I2S_MCLK;
    uint32_t BOOTMODE;
    uint32_t MCU_TIMER;
    uint32_t SLEEP;
    uint32_t PERIPH_CLK;
    uint32_t SYS_CLK_ENABLE;
    uint32_t SYS_DIV;
    uint32_t REG_RAM_CFG1;
    uint32_t UART_CLK;
    uint32_t CPU_CFG;
    uint32_t ISIRQ1_SET;
    uint32_t CPU_IDLE_GATE;
    uint32_t CORE_BECO;
    uint32_t WAKEUP_CLK_CFG;
    uint32_t ISIRQ_SET;
    uint32_t WFDMA_CFG;
    uint32_t MCU2BT_INTMASK0;
    uint32_t MCU2BT_INTMASK1;
    uint32_t GDMA_CH0_4_REQ;
    uint32_t GDMA_CH5_9_REQ;
    uint32_t GDMA_CH10_14_REQ;
    uint32_t GDMA_CH15_REQ;
    uint32_t MISC;
    uint32_t MISC_0F8;
    uint32_t REG_RAM_CFG2;
    uint32_t TPORT_IRQ_LEN;
    uint32_t TPORT_CUR_ADDR;
    uint32_t TPORT_START;
    uint32_t TPORT_END;
    uint32_t TPORT_CTRL;
    uint32_t BT_TOG_IRQ;
    uint32_t ADMA_CH0_4_REQ;
    uint32_t ADMA_CH5_9_REQ;
    uint32_t ADMA_CH10_14_REQ;
    uint32_t MCU2WIFI_IRQ_SET;
    uint32_t BTH2WIFI_INTMASK0;
    uint32_t BTH2WIFI_INTMASK1;
    uint32_t BTH2SYS_MASK_SET;
    uint32_t MCU2BT_INTMASK2;
    uint32_t MCU2BT_INTMASK3;
    uint32_t BTH2WIFI_INTMASK2;
    uint32_t BTH2WIFI_INTMASK3;
    uint32_t BTH2SYS_INTMASK2;
    uint32_t BTH2SYS_INTMASK3;
    uint32_t BTHC0_WAKEUP_MASK0;
    uint32_t BTHC0_WAKEUP_MASK1;
    uint32_t BTHC0_WAKEUP_MASK2;
    uint32_t BTHC0_WAKEUP_MASK3;
    uint32_t BTHC1_WAKEUP_MASK0;
    uint32_t BTHC1_WAKEUP_MASK1;
    uint32_t BTHC1_WAKEUP_MASK2;
    uint32_t BTHC1_WAKEUP_MASK3;
    uint32_t I2C_CLK;
    uint32_t I2S_CLK;
    uint32_t PWM01_CLK;
    uint32_t PWM23_CLK;
    uint32_t QCLK_ENABLE;
    uint32_t QCLK_MODE;
    uint32_t QRESET_CLR;
    uint32_t OSC_EXT_TIMER;
    uint32_t RB_STATE;
    uint32_t RB_INTR;
    uint32_t RB_CALIB_TIMER;
    uint32_t SLEEP_TARGET;
    uint32_t RB_LP_TIMER32K;
    uint32_t I2S_DIV;
    uint32_t SPDIF_CLK;
    uint32_t TIMER_TRIG_SEL;
    uint32_t SPI_SLV_CFG;
    uint32_t PVT_CFG;
    uint32_t PVT_COUNT;
};

// reg_000
#define BTH_CMU_MANUAL_HCLK_ENABLE(n)                       (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MANUAL_HCLK_ENABLE_MASK                     (0xFFFFFFFF << 0)
#define BTH_CMU_MANUAL_HCLK_ENABLE_SHIFT                    (0)

// reg_004
#define BTH_CMU_MANUAL_HCLK_DISABLE(n)                      (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MANUAL_HCLK_DISABLE_MASK                    (0xFFFFFFFF << 0)
#define BTH_CMU_MANUAL_HCLK_DISABLE_SHIFT                   (0)

// reg_008
#define BTH_CMU_MANUAL_PCLK_ENABLE(n)                       (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MANUAL_PCLK_ENABLE_MASK                     (0xFFFFFFFF << 0)
#define BTH_CMU_MANUAL_PCLK_ENABLE_SHIFT                    (0)

// reg_00c
#define BTH_CMU_MANUAL_PCLK_DISABLE(n)                      (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MANUAL_PCLK_DISABLE_MASK                    (0xFFFFFFFF << 0)
#define BTH_CMU_MANUAL_PCLK_DISABLE_SHIFT                   (0)

// reg_010
#define BTH_CMU_MANUAL_OCLK_ENABLE(n)                       (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MANUAL_OCLK_ENABLE_MASK                     (0xFFFFFFFF << 0)
#define BTH_CMU_MANUAL_OCLK_ENABLE_SHIFT                    (0)

// reg_014
#define BTH_CMU_MANUAL_OCLK_DISABLE(n)                      (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MANUAL_OCLK_DISABLE_MASK                    (0xFFFFFFFF << 0)
#define BTH_CMU_MANUAL_OCLK_DISABLE_SHIFT                   (0)

// reg_018
#define BTH_CMU_MODE_HCLK(n)                                (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MODE_HCLK_MASK                              (0xFFFFFFFF << 0)
#define BTH_CMU_MODE_HCLK_SHIFT                             (0)

// reg_01c
#define BTH_CMU_MODE_PCLK(n)                                (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MODE_PCLK_MASK                              (0xFFFFFFFF << 0)
#define BTH_CMU_MODE_PCLK_SHIFT                             (0)

// reg_020
#define BTH_CMU_MODE_OCLK(n)                                (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MODE_OCLK_MASK                              (0xFFFFFFFF << 0)
#define BTH_CMU_MODE_OCLK_SHIFT                             (0)

// reg_024
#define BTH_CMU_RF_RET1N0(n)                                (((n) & 0xF) << 0)
#define BTH_CMU_RF_RET1N0_MASK                              (0xF << 0)
#define BTH_CMU_RF_RET1N0_SHIFT                             (0)
#define BTH_CMU_RF_RET2N0(n)                                (((n) & 0xF) << 4)
#define BTH_CMU_RF_RET2N0_MASK                              (0xF << 4)
#define BTH_CMU_RF_RET2N0_SHIFT                             (4)
#define BTH_CMU_RF_PGEN0(n)                                 (((n) & 0xF) << 8)
#define BTH_CMU_RF_PGEN0_MASK                               (0xF << 8)
#define BTH_CMU_RF_PGEN0_SHIFT                              (8)
#define BTH_CMU_RF_RET1N1(n)                                (((n) & 0xF) << 12)
#define BTH_CMU_RF_RET1N1_MASK                              (0xF << 12)
#define BTH_CMU_RF_RET1N1_SHIFT                             (12)
#define BTH_CMU_RF_RET2N1(n)                                (((n) & 0xF) << 16)
#define BTH_CMU_RF_RET2N1_MASK                              (0xF << 16)
#define BTH_CMU_RF_RET2N1_SHIFT                             (16)
#define BTH_CMU_RF_PGEN1(n)                                 (((n) & 0xF) << 20)
#define BTH_CMU_RF_PGEN1_MASK                               (0xF << 20)
#define BTH_CMU_RF_PGEN1_SHIFT                              (20)
#define BTH_CMU_RF_EMAA(n)                                  (((n) & 0x7) << 24)
#define BTH_CMU_RF_EMAA_MASK                                (0x7 << 24)
#define BTH_CMU_RF_EMAA_SHIFT                               (24)
#define BTH_CMU_RF_EMAB(n)                                  (((n) & 0x7) << 27)
#define BTH_CMU_RF_EMAB_MASK                                (0x7 << 27)
#define BTH_CMU_RF_EMAB_SHIFT                               (27)
#define BTH_CMU_RF_EMASA                                    (1 << 30)

// reg_028
#define BTH_CMU_HRESETN_PULSE(n)                            (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_HRESETN_PULSE_MASK                          (0xFFFFFFFF << 0)
#define BTH_CMU_HRESETN_PULSE_SHIFT                         (0)

#define BTH_PRST_NUM                                        28

// reg_02c
#define BTH_CMU_PRESETN_PULSE(n)                            (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_PRESETN_PULSE_MASK                          (0xFFFFFFFF << 0)
#define BTH_CMU_PRESETN_PULSE_SHIFT                         (0)
#define BTH_CMU_GLOBAL_RESETN_PULSE                         (1 << (BTH_PRST_NUM+1-1))

// reg_030
#define BTH_CMU_ORESETN_PULSE(n)                            (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_ORESETN_PULSE_MASK                          (0xFFFFFFFF << 0)
#define BTH_CMU_ORESETN_PULSE_SHIFT                         (0)

// reg_034
#define BTH_CMU_HRESETN_SET(n)                              (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_HRESETN_SET_MASK                            (0xFFFFFFFF << 0)
#define BTH_CMU_HRESETN_SET_SHIFT                           (0)

// reg_038
#define BTH_CMU_HRESETN_CLR(n)                              (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_HRESETN_CLR_MASK                            (0xFFFFFFFF << 0)
#define BTH_CMU_HRESETN_CLR_SHIFT                           (0)

// reg_03c
#define BTH_CMU_PRESETN_SET(n)                              (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_PRESETN_SET_MASK                            (0xFFFFFFFF << 0)
#define BTH_CMU_PRESETN_SET_SHIFT                           (0)
#define BTH_CMU_GLOBAL_RESETN_SET                           (1 << (BTH_PRST_NUM+1-1))

// reg_040
#define BTH_CMU_PRESETN_CLR(n)                              (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_PRESETN_CLR_MASK                            (0xFFFFFFFF << 0)
#define BTH_CMU_PRESETN_CLR_SHIFT                           (0)
#define BTH_CMU_GLOBAL_RESETN_CLR                           (1 << (BTH_PRST_NUM+1-1))

// reg_044
#define BTH_CMU_ORESETN_SET(n)                              (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_ORESETN_SET_MASK                            (0xFFFFFFFF << 0)
#define BTH_CMU_ORESETN_SET_SHIFT                           (0)

// reg_048
#define BTH_CMU_ORESETN_CLR(n)                              (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_ORESETN_CLR_MASK                            (0xFFFFFFFF << 0)
#define BTH_CMU_ORESETN_CLR_SHIFT                           (0)

// reg_04c
#define BTH_CMU_CFG_DIV_MI2S0(n)                            (((n) & 0x1FFF) << 0)
#define BTH_CMU_CFG_DIV_MI2S0_MASK                          (0x1FFF << 0)
#define BTH_CMU_CFG_DIV_MI2S0_SHIFT                         (0)
#define BTH_CMU_SEL_MI2S0_OSC                               (1 << 13)
#define BTH_CMU_SEL_MI2S0_OSCD2                             (1 << 14)
#define BTH_CMU_EN_CLK_PLL_MI2S0                            (1 << 15)
#define BTH_CMU_CFG_DIV_MI2S1(n)                            (((n) & 0x1FFF) << 16)
#define BTH_CMU_CFG_DIV_MI2S1_MASK                          (0x1FFF << 16)
#define BTH_CMU_CFG_DIV_MI2S1_SHIFT                         (16)
#define BTH_CMU_SEL_MI2S1_OSC                               (1 << 29)
#define BTH_CMU_SEL_MI2S1_OSCD2                             (1 << 30)
#define BTH_CMU_EN_CLK_PLL_MI2S1                            (1 << 31)

// reg_050
#define BTH_CMU_WATCHDOG_RESET                              (1 << 0)
#define BTH_CMU_SOFT_GLOBLE_RESET                           (1 << 1)
#define BTH_CMU_RTC_INTR_H                                  (1 << 2)
#define BTH_CMU_CHG_INTR_H                                  (1 << 3)
#define BTH_CMU_SOFT_BOOT_MODE(n)                           (((n) & 0xFFFFFFF) << 4)
#define BTH_CMU_SOFT_BOOT_MODE_MASK                         (0xFFFFFFF << 4)
#define BTH_CMU_SOFT_BOOT_MODE_SHIFT                        (4)

// reg_054
#define BTH_CMU_CFG_HCLK_MCU_OFF_TIMER(n)                   (((n) & 0xFF) << 0)
#define BTH_CMU_CFG_HCLK_MCU_OFF_TIMER_MASK                 (0xFF << 0)
#define BTH_CMU_CFG_HCLK_MCU_OFF_TIMER_SHIFT                (0)
#define BTH_CMU_HCLK_MCU_ENABLE                             (1 << 8)
#define BTH_CMU_RAM_RETN_UP_EARLY                           (1 << 9)
#define BTH_CMU_FLS_SEC_MSK_EN                              (1 << 10)
#define BTH_CMU_DEBUG_REG_SEL(n)                            (((n) & 0x7) << 11)
#define BTH_CMU_DEBUG_REG_SEL_MASK                          (0x7 << 11)
#define BTH_CMU_DEBUG_REG_SEL_SHIFT                         (11)
#define BTH_CMU_M33_DEBUG_SEL(n)                            (((n) & 0xF) << 14)
#define BTH_CMU_M33_DEBUG_SEL_MASK                          (0xF << 14)
#define BTH_CMU_M33_DEBUG_SEL_SHIFT                         (14)
#define BTH_CMU_DUMP_CPU_SEL                                (1 << 18)

// reg_058
#define BTH_CMU_SLEEP_TIMER(n)                              (((n) & 0xFFFFFF) << 0)
#define BTH_CMU_SLEEP_TIMER_MASK                            (0xFFFFFF << 0)
#define BTH_CMU_SLEEP_TIMER_SHIFT                           (0)
#define BTH_CMU_SLEEP_TIMER_EN                              (1 << 24)
#define BTH_CMU_DEEPSLEEP_EN                                (1 << 25)
#define BTH_CMU_DEEPSLEEP_ROMRAM_EN                         (1 << 26)
#define BTH_CMU_MANUAL_RAM_RETN                             (1 << 27)
#define BTH_CMU_DEEPSLEEP_START                             (1 << 28)
#define BTH_CMU_DEEPSLEEP_MODE                              (1 << 29)
#define BTH_CMU_PU_OSC                                      (1 << 30)
#define BTH_CMU_WAKEUP_DEEPSLEEP_L                          (1 << 31)

// reg_05c
#define BTH_CMU_CFG_DIV_PER(n)                              (((n) & 0x3) << 0)
#define BTH_CMU_CFG_DIV_PER_MASK                            (0x3 << 0)
#define BTH_CMU_CFG_DIV_PER_SHIFT                           (0)
#define BTH_CMU_POL_CLK_PCM_IN                              (1 << 2)
#define BTH_CMU_FORCE_PU_OFF                                (1 << 3)
#define BTH_CMU_LOCK_CPU_EN                                 (1 << 4)
#define BTH_CMU_SEL_TIMER_32K                               (1 << 5)
#define BTH_CMU_CFG_TIMER_FAST(n)                           (((n) & 0x3) << 6)
#define BTH_CMU_CFG_TIMER_FAST_MASK                         (0x3 << 6)
#define BTH_CMU_CFG_TIMER_FAST_SHIFT                        (6)
#define BTH_CMU_SEL_TIMER_FAST(n)                           (((n) & 0xF) << 8)
#define BTH_CMU_SEL_TIMER_FAST_MASK                         (0xF << 8)
#define BTH_CMU_SEL_TIMER_FAST_SHIFT                        (8)
#define BTH_CMU_CFG_CLK_OUT(n)                              (((n) & 0x1F) << 12)
#define BTH_CMU_CFG_CLK_OUT_MASK                            (0x1F << 12)
#define BTH_CMU_CFG_CLK_OUT_SHIFT                           (12)
#define BTH_CMU_MASK_OBS(n)                                 (((n) & 0x3F) << 17)
#define BTH_CMU_MASK_OBS_MASK                               (0x3F << 17)
#define BTH_CMU_MASK_OBS_SHIFT                              (17)
#define BTH_CMU_SEL_OSCX2_SPI2                              (1 << 23)
#define BTH_CMU_BT_PLAYTIME_STAMP_MASK                      (1 << 24)
#define BTH_CMU_BT_PLAYTIME_STAMP1_MASK                     (1 << 25)
#define BTH_CMU_BT_PLAYTIME_STAMP2_MASK                     (1 << 26)
#define BTH_CMU_BT_PLAYTIME_STAMP3_MASK                     (1 << 27)
#define BTH_CMU_BT_SYNC_MASK                                (1 << 28)

// reg_060
#define BTH_CMU_RSTN_DIV_FLS0_ENABLE                        (1 << 0)
#define BTH_CMU_SEL_OSCX4_FLS0_ENABLE                       (1 << 1)
#define BTH_CMU_SEL_OSCX2_FLS0_ENABLE                       (1 << 2)
#define BTH_CMU_SEL_PLL_FLS0_ENABLE                         (1 << 3)
#define BTH_CMU_BYPASS_DIV_FLS0_ENABLE                      (1 << 4)
#define BTH_CMU_RSTN_DIV_BTH_ENABLE                         (1 << 5)
#define BTH_CMU_SEL_OSC_2_BTH_ENABLE                        (1 << 6)
#define BTH_CMU_SEL_OSC_4_BTH_ENABLE                        (1 << 7)
#define BTH_CMU_SEL_SLOW_BTH_ENABLE                         (1 << 8)
#define BTH_CMU_SEL_OSCX2_BTH_ENABLE                        (1 << 9)
#define BTH_CMU_SEL_FAST_BTH_ENABLE                         (1 << 10)
#define BTH_CMU_SEL_PLL_BTH_ENABLE                          (1 << 11)
#define BTH_CMU_BYPASS_DIV_BTH_ENABLE                       (1 << 12)
#define BTH_CMU_EN_OSCX2_ENABLE                             (1 << 13)
#define BTH_CMU_PU_OSCX2_ENABLE                             (1 << 14)
#define BTH_CMU_EN_OSCX4_ENABLE                             (1 << 15)
#define BTH_CMU_PU_OSCX4_ENABLE                             (1 << 16)
#define BTH_CMU_EN_PLL_ENABLE                               (1 << 17)
#define BTH_CMU_PU_PLL_ENABLE                               (1 << 18)
#define BTH_CMU_RSTN_DIV_PER_ENABLE                         (1 << 19)
#define BTH_CMU_BYPASS_DIV_PER_ENABLE                       (1 << 20)
#define BTH_CMU_SEL_RCX8_BTH_ENABLE                         (1 << 21)
#define BTH_CMU_SEL_RCX8_FLS0_ENABLE                        (1 << 22)
#define BTH_CMU_SEL_RCX8_PER_ENABLE                         (1 << 23)
#define BTH_CMU_SEL_OSCX4_PER_ENABLE                        (1 << 24)
#define BTH_CMU_PU_OSC_AON_ENABLE                           (1 << 25)
#define BTH_CMU_SEL_RC1M_BTH_ENABLE                         (1 << 26)

// reg_064
#define BTH_CMU_RSTN_DIV_FLS0_DISABLE                       (1 << 0)
#define BTH_CMU_SEL_OSCX4_FLS0_DISABLE                      (1 << 1)
#define BTH_CMU_SEL_OSCX2_FLS0_DISABLE                      (1 << 2)
#define BTH_CMU_SEL_PLL_FLS0_DISABLE                        (1 << 3)
#define BTH_CMU_BYPASS_DIV_FLS0_DISABLE                     (1 << 4)
#define BTH_CMU_RSTN_DIV_BTH_DISABLE                        (1 << 5)
#define BTH_CMU_SEL_OSC_2_BTH_DISABLE                       (1 << 6)
#define BTH_CMU_SEL_OSC_4_BTH_DISABLE                       (1 << 7)
#define BTH_CMU_SEL_SLOW_BTH_DISABLE                        (1 << 8)
#define BTH_CMU_SEL_OSCX2_BTH_DISABLE                       (1 << 9)
#define BTH_CMU_SEL_FAST_BTH_DISABLE                        (1 << 10)
#define BTH_CMU_SEL_PLL_BTH_DISABLE                         (1 << 11)
#define BTH_CMU_BYPASS_DIV_BTH_DISABLE                      (1 << 12)
#define BTH_CMU_EN_OSCX2_DISABLE                            (1 << 13)
#define BTH_CMU_PU_OSCX2_DISABLE                            (1 << 14)
#define BTH_CMU_EN_OSCX4_DISABLE                            (1 << 15)
#define BTH_CMU_PU_OSCX4_DISABLE                            (1 << 16)
#define BTH_CMU_EN_PLL_DISABLE                              (1 << 17)
#define BTH_CMU_PU_PLL_DISABLE                              (1 << 18)
#define BTH_CMU_RSTN_DIV_PER_DISABLE                        (1 << 19)
#define BTH_CMU_BYPASS_DIV_PER_DISABLE                      (1 << 20)
#define BTH_CMU_SEL_RCX8_BTH_DISABLE                        (1 << 21)
#define BTH_CMU_SEL_RCX8_FLS0_DISABLE                       (1 << 22)
#define BTH_CMU_SEL_RCX8_PER_DISABLE                        (1 << 23)
#define BTH_CMU_SEL_OSCX4_PER_DISABLE                       (1 << 24)
#define BTH_CMU_PU_OSC_AON_DISABLE                          (1 << 25)
#define BTH_CMU_SEL_RC1M_BTH_DISABLE                        (1 << 26)

// reg_068
#define BTH_CMU_CFG_DIV_BTH(n)                              (((n) & 0x3) << 0)
#define BTH_CMU_CFG_DIV_BTH_MASK                            (0x3 << 0)
#define BTH_CMU_CFG_DIV_BTH_SHIFT                           (0)
#define BTH_CMU_CFG_DIV_FLS0(n)                             (((n) & 0x3) << 2)
#define BTH_CMU_CFG_DIV_FLS0_MASK                           (0x3 << 2)
#define BTH_CMU_CFG_DIV_FLS0_SHIFT                          (2)
#define BTH_CMU_CFG_DIV_PCLK(n)                             (((n) & 0x3) << 4)
#define BTH_CMU_CFG_DIV_PCLK_MASK                           (0x3 << 4)
#define BTH_CMU_CFG_DIV_PCLK_SHIFT                          (4)
#define BTH_CMU_MASK_OBS_GPIO_CORE0(n)                      (((n) & 0x3F) << 6)
#define BTH_CMU_MASK_OBS_GPIO_CORE0_MASK                    (0x3F << 6)
#define BTH_CMU_MASK_OBS_GPIO_CORE0_SHIFT                   (6)
#define BTH_CMU_WDT_NMI_MASK(n)                             (((n) & 0x3) << 12)
#define BTH_CMU_WDT_NMI_MASK_MASK                           (0x3 << 12)
#define BTH_CMU_WDT_NMI_MASK_SHIFT                          (12)
#define BTH_CMU_WDT1_NMI_MASK(n)                            (((n) & 0x3) << 14)
#define BTH_CMU_WDT1_NMI_MASK_MASK                          (0x3 << 14)
#define BTH_CMU_WDT1_NMI_MASK_SHIFT                         (14)
#define BTH_CMU_SEL_SYS_GT(n)                               (((n) & 0x3) << 16)
#define BTH_CMU_SEL_SYS_GT_MASK                             (0x3 << 16)
#define BTH_CMU_SEL_SYS_GT_SHIFT                            (16)
#define BTH_CMU_BT_TOG_TRIG0_MASK                           (1 << 18)
#define BTH_CMU_BT_TOG_TRIG1_MASK                           (1 << 19)
#define BTH_CMU_BT_TOG_TRIG2_MASK                           (1 << 20)
#define BTH_CMU_BT_TOG_TRIG3_MASK                           (1 << 21)
#define BTH_CMU_RF_SD0(n)                                   (((n) & 0x7) << 22)
#define BTH_CMU_RF_SD0_MASK                                 (0x7 << 22)
#define BTH_CMU_RF_SD0_SHIFT                                (22)
#define BTH_CMU_RF_SD1(n)                                   (((n) & 0x7) << 25)
#define BTH_CMU_RF_SD1_MASK                                 (0x7 << 25)
#define BTH_CMU_RF_SD1_SHIFT                                (25)

// reg_06c
#define BTH_CMU_RF2_RET1N0(n)                               (((n) & 0x3) << 0)
#define BTH_CMU_RF2_RET1N0_MASK                             (0x3 << 0)
#define BTH_CMU_RF2_RET1N0_SHIFT                            (0)
#define BTH_CMU_RF2_RET2N0(n)                               (((n) & 0x3) << 2)
#define BTH_CMU_RF2_RET2N0_MASK                             (0x3 << 2)
#define BTH_CMU_RF2_RET2N0_SHIFT                            (2)
#define BTH_CMU_RF2_PGEN0(n)                                (((n) & 0x3) << 4)
#define BTH_CMU_RF2_PGEN0_MASK                              (0x3 << 4)
#define BTH_CMU_RF2_PGEN0_SHIFT                             (4)
#define BTH_CMU_RF2_RET1N1(n)                               (((n) & 0x3) << 6)
#define BTH_CMU_RF2_RET1N1_MASK                             (0x3 << 6)
#define BTH_CMU_RF2_RET1N1_SHIFT                            (6)
#define BTH_CMU_RF2_RET2N1(n)                               (((n) & 0x3) << 8)
#define BTH_CMU_RF2_RET2N1_MASK                             (0x3 << 8)
#define BTH_CMU_RF2_RET2N1_SHIFT                            (8)
#define BTH_CMU_RF2_PGEN1(n)                                (((n) & 0x3) << 10)
#define BTH_CMU_RF2_PGEN1_MASK                              (0x3 << 10)
#define BTH_CMU_RF2_PGEN1_SHIFT                             (10)
#define BTH_CMU_RF_EMA(n)                                   (((n) & 0x7) << 12)
#define BTH_CMU_RF_EMA_MASK                                 (0x7 << 12)
#define BTH_CMU_RF_EMA_SHIFT                                (12)
#define BTH_CMU_RF_EMAW(n)                                  (((n) & 0x3) << 15)
#define BTH_CMU_RF_EMAW_MASK                                (0x3 << 15)
#define BTH_CMU_RF_EMAW_SHIFT                               (15)
#define BTH_CMU_RF_WABL                                     (1 << 17)
#define BTH_CMU_RF_WABLM(n)                                 (((n) & 0x3) << 18)
#define BTH_CMU_RF_WABLM_MASK                               (0x3 << 18)
#define BTH_CMU_RF_WABLM_SHIFT                              (18)
#define BTH_CMU_RF_EMAS                                     (1 << 20)
#define BTH_CMU_RF_RAWL                                     (1 << 21)
#define BTH_CMU_RF_RAWLM(n)                                 (((n) & 0x3) << 22)
#define BTH_CMU_RF_RAWLM_MASK                               (0x3 << 22)
#define BTH_CMU_RF_RAWLM_SHIFT                              (22)
#define BTH_CMU_RF_DSLP0(n)                                 (((n) & 0x7) << 24)
#define BTH_CMU_RF_DSLP0_MASK                               (0x7 << 24)
#define BTH_CMU_RF_DSLP0_SHIFT                              (24)
#define BTH_CMU_RF_DSLP1(n)                                 (((n) & 0x7) << 27)
#define BTH_CMU_RF_DSLP1_MASK                               (0x7 << 27)
#define BTH_CMU_RF_DSLP1_SHIFT                              (27)

// reg_070
#define BTH_CMU_CFG_DIV_UART0(n)                            (((n) & 0x3) << 0)
#define BTH_CMU_CFG_DIV_UART0_MASK                          (0x3 << 0)
#define BTH_CMU_CFG_DIV_UART0_SHIFT                         (0)
#define BTH_CMU_SEL_OSCX2_UART0                             (1 << 2)
#define BTH_CMU_SEL_OSCX4_UART0                             (1 << 3)
#define BTH_CMU_SEL_PLL_UART0                               (1 << 4)
#define BTH_CMU_EN_PLL_UART0                                (1 << 5)
#define BTH_CMU_CFG_DIV_UART1(n)                            (((n) & 0x3) << 6)
#define BTH_CMU_CFG_DIV_UART1_MASK                          (0x3 << 6)
#define BTH_CMU_CFG_DIV_UART1_SHIFT                         (6)
#define BTH_CMU_SEL_OSCX2_UART1                             (1 << 8)
#define BTH_CMU_SEL_OSCX4_UART1                             (1 << 9)
#define BTH_CMU_SEL_PLL_UART1                               (1 << 10)
#define BTH_CMU_EN_PLL_UART1                                (1 << 11)
#define BTH_CMU_CFG_DIV_UART2(n)                            (((n) & 0x3) << 12)
#define BTH_CMU_CFG_DIV_UART2_MASK                          (0x3 << 12)
#define BTH_CMU_CFG_DIV_UART2_SHIFT                         (12)
#define BTH_CMU_SEL_OSCX2_UART2                             (1 << 14)
#define BTH_CMU_SEL_OSCX4_UART2                             (1 << 15)
#define BTH_CMU_SEL_PLL_UART2                               (1 << 16)
#define BTH_CMU_EN_PLL_UART2                                (1 << 17)
#define BTH_CMU_CFG_DIV_I3C(n)                              (((n) & 0x3) << 18)
#define BTH_CMU_CFG_DIV_I3C_MASK                            (0x3 << 18)
#define BTH_CMU_CFG_DIV_I3C_SHIFT                           (18)
#define BTH_CMU_SEL_OSC_I3C                                 (1 << 20)
#define BTH_CMU_SEL_OSCX2_I3C                               (1 << 21)
#define BTH_CMU_SEL_OSCX4_I3C                               (1 << 22)
#define BTH_CMU_SEL_RC1M_I3C                                (1 << 23)
#define BTH_CMU_SEL_PLL_I3C                                 (1 << 24)
#define BTH_CMU_EN_PLL_I3C                                  (1 << 25)
#define BTH_CMU_CFG_DIV_SDMMC(n)                            (((n) & 0x3) << 26)
#define BTH_CMU_CFG_DIV_SDMMC_MASK                          (0x3 << 26)
#define BTH_CMU_CFG_DIV_SDMMC_SHIFT                         (26)
#define BTH_CMU_SEL_OSCX2_SDMMC                             (1 << 28)
#define BTH_CMU_SEL_OSCX4_SDMMC                             (1 << 29)
#define BTH_CMU_SEL_PLL_SDMMC                               (1 << 30)
#define BTH_CMU_EN_PLL_SDMMC                                (1 << 31)

// reg_074
#define BTH_CMU_CFG_FPU0                                    (1 << 0)
#define BTH_CMU_CFG_DSP0                                    (1 << 1)
#define BTH_CMU_CFG_DBGEN0                                  (1 << 2)
#define BTH_CMU_CFG_IDEN0                                   (1 << 3)
#define BTH_CMU_BYPASS_CG_RAM                               (1 << 4)
#define BTH_CMU_CFG_FPU1                                    (1 << 5)
#define BTH_CMU_CFG_DSP1                                    (1 << 6)
#define BTH_CMU_CFG_DBGEN1                                  (1 << 7)
#define BTH_CMU_CFG_IDEN1                                   (1 << 8)
#define BTH_CMU_BECO_CLK_AUTO_EN_CORE0                      (1 << 9)
#define BTH_CMU_BECO_CLK_AUTO_EN_CORE1                      (1 << 10)
#define BTH_CMU_MANUAL_EN_AON2BTH                           (1 << 11)
#define BTH_CMU_MANUAL_EN_BTH2AON                           (1 << 12)
#define BTH_CMU_MANUAL_EN_MCU2BT                            (1 << 13)
#define BTH_CMU_MANUAL_EN_BT2MCU                            (1 << 14)
#define BTH_CMU_MANUAL_EN_MCU2WF                            (1 << 15)
#define BTH_CMU_MANUAL_EN_WF2MCU                            (1 << 16)
#define BTH_CMU_MANUAL_EN_BTH2CODEC                         (1 << 17)
#define BTH_CMU_FREE_TIMER_LOAD                             (1 << 18)
#define BTH_CMU_BECO_BYPASS_CMD_BUF_CORE0                   (1 << 19)
#define BTH_CMU_BECO_BYPASS_CMD_BUF_CORE1                   (1 << 20)
#define BTH_CMU_BECO_INT_EN_CORE0                           (1 << 21)
#define BTH_CMU_BECO_INT_EN_CORE1                           (1 << 22)
#define BTH_CMU_BECO_INT_CLR_CORE0                          (1 << 23)
#define BTH_CMU_BECO_INT_CLR_CORE1                          (1 << 24)
#define BTH_CMU_MANUAL_EN_BTH2SYS                           (1 << 25)
#define BTH_CMU_AWSPARSE_SEL_WFDMA2MCU                      (1 << 26)
#define BTH_CMU_APSELID_CORE1                               (1 << 27)
#define BTH_CMU_JTAG_SMP                                    (1 << 28)

// reg_078
#define BTH_CMU_BT2MCU_DATA2_DONE_SET                       (1 << 0)
#define BTH_CMU_BT2MCU_DATA3_DONE_SET                       (1 << 1)
#define BTH_CMU_MCU2BT_DATA2_IND_SET                        (1 << 2)
#define BTH_CMU_MCU2BT_DATA3_IND_SET                        (1 << 3)
#define BTH_CMU_BT2MCU_DATA2_MSK_SET                        (1 << 4)
#define BTH_CMU_BT2MCU_DATA3_MSK_SET                        (1 << 5)
#define BTH_CMU_MCU2BT_DATA2_MSK_SET                        (1 << 6)
#define BTH_CMU_MCU2BT_DATA3_MSK_SET                        (1 << 7)
#define BTH_CMU_BT2MCU_DATA2_INTR                           (1 << 8)
#define BTH_CMU_BT2MCU_DATA3_INTR                           (1 << 9)
#define BTH_CMU_MCU2BT_DATA2_INTR                           (1 << 10)
#define BTH_CMU_MCU2BT_DATA3_INTR                           (1 << 11)
#define BTH_CMU_BT2MCU_DATA2_INTR_MSK                       (1 << 12)
#define BTH_CMU_BT2MCU_DATA3_INTR_MSK                       (1 << 13)
#define BTH_CMU_MCU2BT_DATA2_INTR_MSK                       (1 << 14)
#define BTH_CMU_MCU2BT_DATA3_INTR_MSK                       (1 << 15)

#ifndef CMU_BT2MCU_DATA2_DONE_SET
#define MCU_ISIRQ1_SET                                      ISIRQ1_SET
#define MCU_ISIRQ1_CLR                                      ISIRQ1_CLR

#define CMU_BT2MCU_DATA2_DONE_SET                           BTH_CMU_BT2MCU_DATA2_DONE_SET
#define CMU_BT2MCU_DATA3_DONE_SET                           BTH_CMU_BT2MCU_DATA3_DONE_SET
#define CMU_MCU2BT_DATA2_IND_SET                            BTH_CMU_MCU2BT_DATA2_IND_SET
#define CMU_MCU2BT_DATA3_IND_SET                            BTH_CMU_MCU2BT_DATA3_IND_SET
#define CMU_BT2MCU_DATA2_MSK_SET                            BTH_CMU_BT2MCU_DATA2_MSK_SET
#define CMU_BT2MCU_DATA3_MSK_SET                            BTH_CMU_BT2MCU_DATA3_MSK_SET
#define CMU_MCU2BT_DATA2_MSK_SET                            BTH_CMU_MCU2BT_DATA2_MSK_SET
#define CMU_MCU2BT_DATA3_MSK_SET                            BTH_CMU_MCU2BT_DATA3_MSK_SET
#define CMU_BT2MCU_DATA2_INTR_MSK                           BTH_CMU_BT2MCU_DATA2_INTR_MSK
#define CMU_BT2MCU_DATA3_INTR_MSK                           BTH_CMU_BT2MCU_DATA3_INTR_MSK
#define CMU_MCU2BT_DATA2_INTR_MSK                           BTH_CMU_MCU2BT_DATA2_INTR_MSK
#define CMU_MCU2BT_DATA3_INTR_MSK                           BTH_CMU_MCU2BT_DATA3_INTR_MSK
#endif

// reg_07c
#define BTH_CMU_BT2MCU_DATA2_DONE_CLR                       (1 << 0)
#define BTH_CMU_BT2MCU_DATA3_DONE_CLR                       (1 << 1)
#define BTH_CMU_MCU2BT_DATA2_IND_CLR                        (1 << 2)
#define BTH_CMU_MCU2BT_DATA3_IND_CLR                        (1 << 3)
#define BTH_CMU_BT2MCU_DATA2_MSK_CLR                        (1 << 4)
#define BTH_CMU_BT2MCU_DATA3_MSK_CLR                        (1 << 5)
#define BTH_CMU_MCU2BT_DATA2_MSK_CLR                        (1 << 6)
#define BTH_CMU_MCU2BT_DATA3_MSK_CLR                        (1 << 7)

#ifndef CMU_BT2MCU_DATA2_DONE_CLR
#define CMU_BT2MCU_DATA2_DONE_CLR                           BTH_CMU_BT2MCU_DATA2_DONE_CLR
#define CMU_BT2MCU_DATA3_DONE_CLR                           BTH_CMU_BT2MCU_DATA3_DONE_CLR
#define CMU_MCU2BT_DATA2_IND_CLR                            BTH_CMU_MCU2BT_DATA2_IND_CLR
#define CMU_MCU2BT_DATA3_IND_CLR                            BTH_CMU_MCU2BT_DATA3_IND_CLR
#define CMU_BT2MCU_DATA2_MSK_CLR                            BTH_CMU_BT2MCU_DATA2_MSK_CLR
#define CMU_BT2MCU_DATA3_MSK_CLR                            BTH_CMU_BT2MCU_DATA3_MSK_CLR
#define CMU_MCU2BT_DATA2_MSK_CLR                            BTH_CMU_MCU2BT_DATA2_MSK_CLR
#define CMU_MCU2BT_DATA3_MSK_CLR                            BTH_CMU_MCU2BT_DATA3_MSK_CLR
#endif

// reg_080
#define BTH_CMU_WRITE_UNLOCK_H                              (1 << 0)
#define BTH_CMU_WRITE_UNLOCK_STATUS                         (1 << 1)

// reg_084
#define BTH_CMU_CORE0_IDLE_GATE_EN                          (1 << 0)
#define BTH_CMU_CORE1_IDLE_GATE_EN                          (1 << 1)
#define BTH_CMU_CORE0_IDLE_FLAG                             (1 << 2)
#define BTH_CMU_CORE1_IDLE_FLAG                             (1 << 3)
#define BTH_CMU_CPU_IDLE_H_MSK_CORE0                        (1 << 4)
#define BTH_CMU_CPU_IDLE_H_MSK_CORE1                        (1 << 5)
#define BTH_CMU_CORE0_DEEPSLEEP_EN                          (1 << 6)
#define BTH_CMU_CORE1_DEEPSLEEP_EN                          (1 << 7)
#define BTH_CMU_CORE0_IDLE_GATE                             (1 << 8)
#define BTH_CMU_CORE1_IDLE_GATE                             (1 << 9)
#define BTH_CMU_WFDMAW_NEED_CLKS                            (1 << 10)
#define BTH_CMU_WFDMAR_NEED_CLKS                            (1 << 11)
#define BTH_CMU_SPI_SLV_NEED_CLKS                           (1 << 12)
#define BTH_CMU_BT_TPORT_NEED_CLKS                          (1 << 13)
#define BTH_CMU_I3C_NEED_CLKS                               (1 << 14)
#define BTH_CMU_CORDIC_NEED_CLKS                            (1 << 15)
#define BTH_CMU_CORE0_IDLE_SEL                              (1 << 16)
#define BTH_CMU_CORE1_IDLE_SEL                              (1 << 17)

// reg_088
#define BTH_CMU_CPSPRESENT_CORE0(n)                         (((n) & 0xFF) << 0)
#define BTH_CMU_CPSPRESENT_CORE0_MASK                       (0xFF << 0)
#define BTH_CMU_CPSPRESENT_CORE0_SHIFT                      (0)
#define BTH_CMU_CPNSPRESENT_CORE0(n)                        (((n) & 0xFF) << 8)
#define BTH_CMU_CPNSPRESENT_CORE0_MASK                      (0xFF << 8)
#define BTH_CMU_CPNSPRESENT_CORE0_SHIFT                     (8)
#define BTH_CMU_CPSPRESENT_CORE1(n)                         (((n) & 0xFF) << 16)
#define BTH_CMU_CPSPRESENT_CORE1_MASK                       (0xFF << 16)
#define BTH_CMU_CPSPRESENT_CORE1_SHIFT                      (16)
#define BTH_CMU_CPNSPRESENT_CORE1(n)                        (((n) & 0xFF) << 24)
#define BTH_CMU_CPNSPRESENT_CORE1_MASK                      (0xFF << 24)
#define BTH_CMU_CPNSPRESENT_CORE1_SHIFT                     (24)

// reg_08c
#define BTH_CMU_TIMER_WTPLL(n)                              (((n) & 0x1F) << 0)
#define BTH_CMU_TIMER_WTPLL_MASK                            (0x1F << 0)
#define BTH_CMU_TIMER_WTPLL_SHIFT                           (0)
#define BTH_CMU_LPU_AUTO_SWITCH26                           (1 << 5)
#define BTH_CMU_LPU_AUTO_SWITCHPLL                          (1 << 6)
#define BTH_CMU_LPU_STATUS_26M                              (1 << 7)
#define BTH_CMU_LPU_STATUS_PLL                              (1 << 8)
#define BTH_CMU_LPU_AUTO_MID                                (1 << 9)

// reg_090
#define BTH_CMU_FREE_TIMER_FAST0(n)                         (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_FREE_TIMER_FAST0_MASK                       (0xFFFFFFFF << 0)
#define BTH_CMU_FREE_TIMER_FAST0_SHIFT                      (0)

// reg_094
#define BTH_CMU_FREE_TIMER_FAST1(n)                         (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_FREE_TIMER_FAST1_MASK                       (0xFFFFFFFF << 0)
#define BTH_CMU_FREE_TIMER_FAST1_SHIFT                      (0)

// reg_098
#define BTH_CMU_FREE_TIMER_VAL0(n)                          (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_FREE_TIMER_VAL0_MASK                        (0xFFFFFFFF << 0)
#define BTH_CMU_FREE_TIMER_VAL0_SHIFT                       (0)

// reg_09c
#define BTH_CMU_FREE_TIMER_VAL1(n)                          (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_FREE_TIMER_VAL1_MASK                        (0xFFFFFFFF << 0)
#define BTH_CMU_FREE_TIMER_VAL1_SHIFT                       (0)

// reg_0a0
#define BTH_CMU_BT2MCU_DATA_DONE_SET                        (1 << 0)
#define BTH_CMU_BT2MCU_DATA1_DONE_SET                       (1 << 1)
#define BTH_CMU_MCU2BT_DATA_IND_SET                         (1 << 2)
#define BTH_CMU_MCU2BT_DATA1_IND_SET                        (1 << 3)
#define BTH_CMU_BT_ALLIRQ_MASK_SET                          (1 << 4)
#define BTH_CMU_BT_PLAYTIME_STAMP_INTR                      (1 << 5)
#define BTH_CMU_BT_PLAYTIME_STAMP1_INTR                     (1 << 6)
#define BTH_CMU_BT_PLAYTIME_STAMP2_INTR                     (1 << 7)
#define BTH_CMU_BT_PLAYTIME_STAMP3_INTR                     (1 << 8)
#define BTH_CMU_BT_PLAYTIME_STAMP_INTR_MSK                  (1 << 9)
#define BTH_CMU_BT_PLAYTIME_STAMP1_INTR_MSK                 (1 << 10)
#define BTH_CMU_BT_PLAYTIME_STAMP2_INTR_MSK                 (1 << 11)
#define BTH_CMU_BT_PLAYTIME_STAMP3_INTR_MSK                 (1 << 12)
#define BTH_CMU_BT2MCU_DATA_MSK_SET                         (1 << 13)
#define BTH_CMU_BT2MCU_DATA1_MSK_SET                        (1 << 14)
#define BTH_CMU_MCU2BT_DATA_MSK_SET                         (1 << 15)
#define BTH_CMU_MCU2BT_DATA1_MSK_SET                        (1 << 16)
#define BTH_CMU_BT2MCU_DATA_INTR                            (1 << 17)
#define BTH_CMU_BT2MCU_DATA1_INTR                           (1 << 18)
#define BTH_CMU_MCU2BT_DATA_INTR                            (1 << 19)
#define BTH_CMU_MCU2BT_DATA1_INTR                           (1 << 20)
#define BTH_CMU_BT2MCU_DATA_INTR_MSK                        (1 << 21)
#define BTH_CMU_BT2MCU_DATA1_INTR_MSK                       (1 << 22)
#define BTH_CMU_MCU2BT_DATA_INTR_MSK                        (1 << 23)
#define BTH_CMU_MCU2BT_DATA1_INTR_MSK                       (1 << 24)
#define BTH_CMU_SENS_ALLIRQ_MASK_SET                        (1 << 25)
#define BTH_CMU_BT_SYNC_INTR                                (1 << 26)
#define BTH_CMU_BT_SYNC_INTR_MSK                            (1 << 27)
#define BTH_CMU_SYS_ALLIRQ_MASK_SET                         (1 << 28)

#ifndef CMU_BT2MCU_DATA_DONE_SET
#define CMU_BT2MCU_DATA_DONE_SET                            BTH_CMU_BT2MCU_DATA_DONE_SET
#define CMU_BT2MCU_DATA1_DONE_SET                           BTH_CMU_BT2MCU_DATA1_DONE_SET
#define CMU_MCU2BT_DATA_IND_SET                             BTH_CMU_MCU2BT_DATA_IND_SET
#define CMU_MCU2BT_DATA1_IND_SET                            BTH_CMU_MCU2BT_DATA1_IND_SET
#define CMU_BT2MCU_DATA_MSK_SET                             BTH_CMU_BT2MCU_DATA_MSK_SET
#define CMU_BT2MCU_DATA1_MSK_SET                            BTH_CMU_BT2MCU_DATA1_MSK_SET
#define CMU_MCU2BT_DATA_MSK_SET                             BTH_CMU_MCU2BT_DATA_MSK_SET
#define CMU_MCU2BT_DATA1_MSK_SET                            BTH_CMU_MCU2BT_DATA1_MSK_SET
#define CMU_BT2MCU_DATA_INTR_MSK                            BTH_CMU_BT2MCU_DATA_INTR_MSK
#define CMU_BT2MCU_DATA1_INTR_MSK                           BTH_CMU_BT2MCU_DATA1_INTR_MSK
#define CMU_MCU2BT_DATA_INTR_MSK                            BTH_CMU_MCU2BT_DATA_INTR_MSK
#define CMU_MCU2BT_DATA1_INTR_MSK                           BTH_CMU_MCU2BT_DATA1_INTR_MSK
#endif

// reg_0a4
#define BTH_CMU_BT2MCU_DATA_DONE_CLR                        (1 << 0)
#define BTH_CMU_BT2MCU_DATA1_DONE_CLR                       (1 << 1)
#define BTH_CMU_MCU2BT_DATA_IND_CLR                         (1 << 2)
#define BTH_CMU_MCU2BT_DATA1_IND_CLR                        (1 << 3)
#define BTH_CMU_BT_ALLIRQ_MASK_CLR                          (1 << 4)
#define BTH_CMU_BT_PLAYTIME_STAMP_INTR_CLR                  (1 << 5)
#define BTH_CMU_BT_PLAYTIME_STAMP1_INTR_CLR                 (1 << 6)
#define BTH_CMU_BT_PLAYTIME_STAMP2_INTR_CLR                 (1 << 7)
#define BTH_CMU_BT_PLAYTIME_STAMP3_INTR_CLR                 (1 << 8)
#define BTH_CMU_BT2MCU_DATA_MSK_CLR                         (1 << 13)
#define BTH_CMU_BT2MCU_DATA1_MSK_CLR                        (1 << 14)
#define BTH_CMU_MCU2BT_DATA_MSK_CLR                         (1 << 15)
#define BTH_CMU_MCU2BT_DATA1_MSK_CLR                        (1 << 16)
#define BTH_CMU_SENS_ALLIRQ_MASK_CLR                        (1 << 25)
#define BTH_CMU_BT_SYNC_INTR_CLR                            (1 << 26)
#define BTH_CMU_SYS_ALLIRQ_MASK_CLR                         (1 << 28)

#ifndef CMU_BT2MCU_DATA_DONE_CLR
#define CMU_BT2MCU_DATA_DONE_CLR                            BTH_CMU_BT2MCU_DATA_DONE_CLR
#define CMU_BT2MCU_DATA1_DONE_CLR                           BTH_CMU_BT2MCU_DATA1_DONE_CLR
#define CMU_MCU2BT_DATA_IND_CLR                             BTH_CMU_MCU2BT_DATA_IND_CLR
#define CMU_MCU2BT_DATA1_IND_CLR                            BTH_CMU_MCU2BT_DATA1_IND_CLR
#define CMU_BT2MCU_DATA_MSK_CLR                             BTH_CMU_BT2MCU_DATA_MSK_CLR
#define CMU_BT2MCU_DATA1_MSK_CLR                            BTH_CMU_BT2MCU_DATA1_MSK_CLR
#define CMU_MCU2BT_DATA_MSK_CLR                             BTH_CMU_MCU2BT_DATA_MSK_CLR
#define CMU_MCU2BT_DATA1_MSK_CLR                            BTH_CMU_MCU2BT_DATA1_MSK_CLR
#endif

// reg_0a8
#define BTH_CMU_CFG_LP_ENABLE_WFDMA                         (1 << 0)
#define BTH_CMU_CFG_FORCE_LP_WFDMA                          (1 << 1)
#define BTH_CMU_CFG_BYPASS_CLKEN_WFDMA                      (1 << 2)
#define BTH_CMU_MANUAL_EN_WFDMA                             (1 << 3)
#define BTH_CMU_CFG_LP_NUMBER(n)                            (((n) & 0xFFFF) << 4)
#define BTH_CMU_CFG_LP_NUMBER_MASK                          (0xFFFF << 4)
#define BTH_CMU_CFG_LP_NUMBER_SHIFT                         (4)
#define BTH_CMU_FORCE_ACK_WFDMA                             (1 << 20)

// reg_0b0
#define BTH_CMU_MCU2BT_INTISR_MASK0(n)                      (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MCU2BT_INTISR_MASK0_MASK                    (0xFFFFFFFF << 0)
#define BTH_CMU_MCU2BT_INTISR_MASK0_SHIFT                   (0)

// reg_0b4
#define BTH_CMU_MCU2BT_INTISR_MASK1(n)                      (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MCU2BT_INTISR_MASK1_MASK                    (0xFFFFFFFF << 0)
#define BTH_CMU_MCU2BT_INTISR_MASK1_SHIFT                   (0)

// reg_0c0
#define BTH_CMU_MEMSC0                                      (1 << 0)

// reg_0c4
#define BTH_CMU_MEMSC1                                      (1 << 0)

// reg_0c8
#define BTH_CMU_MEMSC2                                      (1 << 0)

// reg_0cc
#define BTH_CMU_MEMSC3                                      (1 << 0)

// reg_0d0
#define BTH_CMU_MEMSC_STATUS0                               (1 << 0)
#define BTH_CMU_MEMSC_STATUS1                               (1 << 1)
#define BTH_CMU_MEMSC_STATUS2                               (1 << 2)
#define BTH_CMU_MEMSC_STATUS3                               (1 << 3)

// reg_0e0
#define BTH_CMU_GDMA_CH0_REQ_IDX(n)                         (((n) & 0x3F) << 0)
#define BTH_CMU_GDMA_CH0_REQ_IDX_MASK                       (0x3F << 0)
#define BTH_CMU_GDMA_CH0_REQ_IDX_SHIFT                      (0)
#define BTH_CMU_GDMA_CH1_REQ_IDX(n)                         (((n) & 0x3F) << 6)
#define BTH_CMU_GDMA_CH1_REQ_IDX_MASK                       (0x3F << 6)
#define BTH_CMU_GDMA_CH1_REQ_IDX_SHIFT                      (6)
#define BTH_CMU_GDMA_CH2_REQ_IDX(n)                         (((n) & 0x3F) << 12)
#define BTH_CMU_GDMA_CH2_REQ_IDX_MASK                       (0x3F << 12)
#define BTH_CMU_GDMA_CH2_REQ_IDX_SHIFT                      (12)
#define BTH_CMU_GDMA_CH3_REQ_IDX(n)                         (((n) & 0x3F) << 18)
#define BTH_CMU_GDMA_CH3_REQ_IDX_MASK                       (0x3F << 18)
#define BTH_CMU_GDMA_CH3_REQ_IDX_SHIFT                      (18)
#define BTH_CMU_GDMA_CH4_REQ_IDX(n)                         (((n) & 0x3F) << 24)
#define BTH_CMU_GDMA_CH4_REQ_IDX_MASK                       (0x3F << 24)
#define BTH_CMU_GDMA_CH4_REQ_IDX_SHIFT                      (24)

// reg_0e4
#define BTH_CMU_GDMA_CH5_REQ_IDX(n)                         (((n) & 0x3F) << 0)
#define BTH_CMU_GDMA_CH5_REQ_IDX_MASK                       (0x3F << 0)
#define BTH_CMU_GDMA_CH5_REQ_IDX_SHIFT                      (0)
#define BTH_CMU_GDMA_CH6_REQ_IDX(n)                         (((n) & 0x3F) << 6)
#define BTH_CMU_GDMA_CH6_REQ_IDX_MASK                       (0x3F << 6)
#define BTH_CMU_GDMA_CH6_REQ_IDX_SHIFT                      (6)
#define BTH_CMU_GDMA_CH7_REQ_IDX(n)                         (((n) & 0x3F) << 12)
#define BTH_CMU_GDMA_CH7_REQ_IDX_MASK                       (0x3F << 12)
#define BTH_CMU_GDMA_CH7_REQ_IDX_SHIFT                      (12)
#define BTH_CMU_GDMA_CH8_REQ_IDX(n)                         (((n) & 0x3F) << 18)
#define BTH_CMU_GDMA_CH8_REQ_IDX_MASK                       (0x3F << 18)
#define BTH_CMU_GDMA_CH8_REQ_IDX_SHIFT                      (18)
#define BTH_CMU_GDMA_CH9_REQ_IDX(n)                         (((n) & 0x3F) << 24)
#define BTH_CMU_GDMA_CH9_REQ_IDX_MASK                       (0x3F << 24)
#define BTH_CMU_GDMA_CH9_REQ_IDX_SHIFT                      (24)

// reg_0e8
#define BTH_CMU_GDMA_CH10_REQ_IDX(n)                        (((n) & 0x3F) << 0)
#define BTH_CMU_GDMA_CH10_REQ_IDX_MASK                      (0x3F << 0)
#define BTH_CMU_GDMA_CH10_REQ_IDX_SHIFT                     (0)
#define BTH_CMU_GDMA_CH11_REQ_IDX(n)                        (((n) & 0x3F) << 6)
#define BTH_CMU_GDMA_CH11_REQ_IDX_MASK                      (0x3F << 6)
#define BTH_CMU_GDMA_CH11_REQ_IDX_SHIFT                     (6)
#define BTH_CMU_GDMA_CH12_REQ_IDX(n)                        (((n) & 0x3F) << 12)
#define BTH_CMU_GDMA_CH12_REQ_IDX_MASK                      (0x3F << 12)
#define BTH_CMU_GDMA_CH12_REQ_IDX_SHIFT                     (12)
#define BTH_CMU_GDMA_CH13_REQ_IDX(n)                        (((n) & 0x3F) << 18)
#define BTH_CMU_GDMA_CH13_REQ_IDX_MASK                      (0x3F << 18)
#define BTH_CMU_GDMA_CH13_REQ_IDX_SHIFT                     (18)
#define BTH_CMU_GDMA_CH14_REQ_IDX(n)                        (((n) & 0x3F) << 24)
#define BTH_CMU_GDMA_CH14_REQ_IDX_MASK                      (0x3F << 24)
#define BTH_CMU_GDMA_CH14_REQ_IDX_SHIFT                     (24)

// reg_0ec
#define BTH_CMU_GDMA_CH15_REQ_IDX(n)                        (((n) & 0x3F) << 0)
#define BTH_CMU_GDMA_CH15_REQ_IDX_MASK                      (0x3F << 0)
#define BTH_CMU_GDMA_CH15_REQ_IDX_SHIFT                     (0)
#define BTH_CMU_ADMA_CH15_REQ_IDX(n)                        (((n) & 0x3F) << 6)
#define BTH_CMU_ADMA_CH15_REQ_IDX_MASK                      (0x3F << 6)
#define BTH_CMU_ADMA_CH15_REQ_IDX_SHIFT                     (6)
#define BTH_CMU_MASK_OBS_CODEC_CORE1(n)                     (((n) & 0x3F) << 12)
#define BTH_CMU_MASK_OBS_CODEC_CORE1_MASK                   (0x3F << 12)
#define BTH_CMU_MASK_OBS_CODEC_CORE1_SHIFT                  (12)
#define BTH_CMU_MASK_OBS_GPIO_CORE1(n)                      (((n) & 0x3F) << 18)
#define BTH_CMU_MASK_OBS_GPIO_CORE1_MASK                    (0x3F << 18)
#define BTH_CMU_MASK_OBS_GPIO_CORE1_SHIFT                   (18)
#define BTH_CMU_INTR_MUX(n)                                 (((n) & 0xF) << 24)
#define BTH_CMU_INTR_MUX_MASK                               (0xF << 24)
#define BTH_CMU_INTR_MUX_SHIFT                              (24)

// reg_0f0
#define BTH_CMU_RESERVED(n)                                 (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_RESERVED_MASK                               (0xFFFFFFFF << 0)
#define BTH_CMU_RESERVED_SHIFT                              (0)

// reg_0f4
#define BTH_CMU_DEBUG(n)                                    (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_DEBUG_MASK                                  (0xFFFFFFFF << 0)
#define BTH_CMU_DEBUG_SHIFT                                 (0)

// reg_0f8
#define BTH_CMU_RESERVED_3(n)                               (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_RESERVED_3_MASK                             (0xFFFFFFFF << 0)
#define BTH_CMU_RESERVED_3_SHIFT                            (0)

// reg_114
#define BTH_CMU_RF3_RET1N0                                  (1 << 0)
#define BTH_CMU_RF3_RET2N0                                  (1 << 1)
#define BTH_CMU_RF3_PGEN0                                   (1 << 2)
#define BTH_CMU_RF3_RET1N1                                  (1 << 3)
#define BTH_CMU_RF3_RET2N1                                  (1 << 4)
#define BTH_CMU_RF3_PGEN1                                   (1 << 5)

// reg_118
#define BTH_CMU_TPORT_INTR_LEN(n)                           (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_TPORT_INTR_LEN_MASK                         (0xFFFFFFFF << 0)
#define BTH_CMU_TPORT_INTR_LEN_SHIFT                        (0)

// reg_11c
#define BTH_CMU_TPORT_CURR_ADDR(n)                          (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_TPORT_CURR_ADDR_MASK                        (0xFFFFFFFF << 0)
#define BTH_CMU_TPORT_CURR_ADDR_SHIFT                       (0)

// reg_120
#define BTH_CMU_TPORT_START_ADDR(n)                         (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_TPORT_START_ADDR_MASK                       (0xFFFFFFFF << 0)
#define BTH_CMU_TPORT_START_ADDR_SHIFT                      (0)

// reg_124
#define BTH_CMU_TPORT_END_ADDR(n)                           (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_TPORT_END_ADDR_MASK                         (0xFFFFFFFF << 0)
#define BTH_CMU_TPORT_END_ADDR_SHIFT                        (0)

// reg_130
#define BTH_CMU_TPORT_INTR_MSK                              (1 << 0)
#define BTH_CMU_TPORT_INTR_EN                               (1 << 1)
#define BTH_CMU_TPORT_INTR_CLR                              (1 << 2)
#define BTH_CMU_TPORT_ADDR_BYPASS                           (1 << 3)
#define BTH_CMU_TPORT_FILTER_SEL                            (1 << 4)
#define BTH_CMU_TPORT_EN                                    (1 << 5)
#define BTH_CMU_TPORT_INTR_STATUS                           (1 << 6)

// reg_134
#define BTH_CMU_SYS2BTH_DATA_DONE_SET                       (1 << 0)
#define BTH_CMU_SYS2BTH_DATA1_DONE_SET                      (1 << 1)
#define BTH_CMU_SYS2BTH_DATA2_DONE_SET                      (1 << 2)
#define BTH_CMU_SYS2BTH_DATA3_DONE_SET                      (1 << 3)
#define BTH_CMU_SYS2BTH_DATA4_DONE_SET                      (1 << 4)
#define BTH_CMU_SYS2BTH_DATA5_DONE_SET                      (1 << 5)
#define BTH_CMU_SYS2BTH_DATA6_DONE_SET                      (1 << 6)
#define BTH_CMU_SYS2BTH_DATA7_DONE_SET                      (1 << 7)
#define BTH_CMU_SYS2BTH_DATA8_DONE_SET                      (1 << 8)
#define BTH_CMU_SYS2BTH_DATA9_DONE_SET                      (1 << 9)
#define BTH_CMU_SYS2BTH_DATA10_DONE_SET                     (1 << 10)
#define BTH_CMU_SYS2BTH_DATA11_DONE_SET                     (1 << 11)
#define BTH_CMU_SYS2BTH_DATA12_DONE_SET                     (1 << 12)
#define BTH_CMU_SYS2BTH_DATA13_DONE_SET                     (1 << 13)
#define BTH_CMU_SYS2BTH_DATA14_DONE_SET                     (1 << 14)
#define BTH_CMU_SYS2BTH_DATA15_DONE_SET                     (1 << 15)
#define BTH_CMU_BTH2SYS_DATA_IND_SET                        (1 << 16)
#define BTH_CMU_BTH2SYS_DATA1_IND_SET                       (1 << 17)
#define BTH_CMU_BTH2SYS_DATA2_IND_SET                       (1 << 18)
#define BTH_CMU_BTH2SYS_DATA3_IND_SET                       (1 << 19)
#define BTH_CMU_BTH2SYS_DATA4_IND_SET                       (1 << 20)
#define BTH_CMU_BTH2SYS_DATA5_IND_SET                       (1 << 21)
#define BTH_CMU_BTH2SYS_DATA6_IND_SET                       (1 << 22)
#define BTH_CMU_BTH2SYS_DATA7_IND_SET                       (1 << 23)
#define BTH_CMU_BTH2SYS_DATA8_IND_SET                       (1 << 24)
#define BTH_CMU_BTH2SYS_DATA9_IND_SET                       (1 << 25)
#define BTH_CMU_BTH2SYS_DATA10_IND_SET                      (1 << 26)
#define BTH_CMU_BTH2SYS_DATA11_IND_SET                      (1 << 27)
#define BTH_CMU_BTH2SYS_DATA12_IND_SET                      (1 << 28)
#define BTH_CMU_BTH2SYS_DATA13_IND_SET                      (1 << 29)
#define BTH_CMU_BTH2SYS_DATA14_IND_SET                      (1 << 30)
#define BTH_CMU_BTH2SYS_DATA15_IND_SET                      (1 << 31)

// reg_138
#define BTH_CMU_SYS2BTH_DATA_DONE_CLR                       (1 << 0)
#define BTH_CMU_SYS2BTH_DATA1_DONE_CLR                      (1 << 1)
#define BTH_CMU_SYS2BTH_DATA2_DONE_CLR                      (1 << 2)
#define BTH_CMU_SYS2BTH_DATA3_DONE_CLR                      (1 << 3)
#define BTH_CMU_SYS2BTH_DATA4_DONE_CLR                      (1 << 4)
#define BTH_CMU_SYS2BTH_DATA5_DONE_CLR                      (1 << 5)
#define BTH_CMU_SYS2BTH_DATA6_DONE_CLR                      (1 << 6)
#define BTH_CMU_SYS2BTH_DATA7_DONE_CLR                      (1 << 7)
#define BTH_CMU_SYS2BTH_DATA8_DONE_CLR                      (1 << 8)
#define BTH_CMU_SYS2BTH_DATA9_DONE_CLR                      (1 << 9)
#define BTH_CMU_SYS2BTH_DATA10_DONE_CLR                     (1 << 10)
#define BTH_CMU_SYS2BTH_DATA11_DONE_CLR                     (1 << 11)
#define BTH_CMU_SYS2BTH_DATA12_DONE_CLR                     (1 << 12)
#define BTH_CMU_SYS2BTH_DATA13_DONE_CLR                     (1 << 13)
#define BTH_CMU_SYS2BTH_DATA14_DONE_CLR                     (1 << 14)
#define BTH_CMU_SYS2BTH_DATA15_DONE_CLR                     (1 << 15)
#define BTH_CMU_BTH2SYS_DATA_IND_CLR                        (1 << 16)
#define BTH_CMU_BTH2SYS_DATA1_IND_CLR                       (1 << 17)
#define BTH_CMU_BTH2SYS_DATA2_IND_CLR                       (1 << 18)
#define BTH_CMU_BTH2SYS_DATA3_IND_CLR                       (1 << 19)
#define BTH_CMU_BTH2SYS_DATA4_IND_CLR                       (1 << 20)
#define BTH_CMU_BTH2SYS_DATA5_IND_CLR                       (1 << 21)
#define BTH_CMU_BTH2SYS_DATA6_IND_CLR                       (1 << 22)
#define BTH_CMU_BTH2SYS_DATA7_IND_CLR                       (1 << 23)
#define BTH_CMU_BTH2SYS_DATA8_IND_CLR                       (1 << 24)
#define BTH_CMU_BTH2SYS_DATA9_IND_CLR                       (1 << 25)
#define BTH_CMU_BTH2SYS_DATA10_IND_CLR                      (1 << 26)
#define BTH_CMU_BTH2SYS_DATA11_IND_CLR                      (1 << 27)
#define BTH_CMU_BTH2SYS_DATA12_IND_CLR                      (1 << 28)
#define BTH_CMU_BTH2SYS_DATA13_IND_CLR                      (1 << 29)
#define BTH_CMU_BTH2SYS_DATA14_IND_CLR                      (1 << 30)
#define BTH_CMU_BTH2SYS_DATA15_IND_CLR                      (1 << 31)

// reg_13c
#define BTH_CMU_BTH2SYS_INTISR_MASK0(n)                     (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_BTH2SYS_INTISR_MASK0_MASK                   (0xFFFFFFFF << 0)
#define BTH_CMU_BTH2SYS_INTISR_MASK0_SHIFT                  (0)

// reg_140
#define BTH_CMU_BTH2SYS_INTISR_MASK1(n)                     (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_BTH2SYS_INTISR_MASK1_MASK                   (0xFFFFFFFF << 0)
#define BTH_CMU_BTH2SYS_INTISR_MASK1_SHIFT                  (0)

// reg_144
#define BTH_CMU_BT_TOG_TRIG0_INTR                           (1 << 0)
#define BTH_CMU_BT_TOG_TRIG1_INTR                           (1 << 1)
#define BTH_CMU_BT_TOG_TRIG2_INTR                           (1 << 2)
#define BTH_CMU_BT_TOG_TRIG3_INTR                           (1 << 3)
#define BTH_CMU_BT_TOG_TRIG0_INTR_MSK                       (1 << 4)
#define BTH_CMU_BT_TOG_TRIG1_INTR_MSK                       (1 << 5)
#define BTH_CMU_BT_TOG_TRIG2_INTR_MSK                       (1 << 6)
#define BTH_CMU_BT_TOG_TRIG3_INTR_MSK                       (1 << 7)

// reg_148
#define BTH_CMU_BT_TOG_TRIG0_INTR_CLR                       (1 << 0)
#define BTH_CMU_BT_TOG_TRIG1_INTR_CLR                       (1 << 1)
#define BTH_CMU_BT_TOG_TRIG2_INTR_CLR                       (1 << 2)
#define BTH_CMU_BT_TOG_TRIG3_INTR_CLR                       (1 << 3)

// reg_14c
#define BTH_CMU_ADMA_CH0_REQ_IDX(n)                         (((n) & 0x3F) << 0)
#define BTH_CMU_ADMA_CH0_REQ_IDX_MASK                       (0x3F << 0)
#define BTH_CMU_ADMA_CH0_REQ_IDX_SHIFT                      (0)
#define BTH_CMU_ADMA_CH1_REQ_IDX(n)                         (((n) & 0x3F) << 6)
#define BTH_CMU_ADMA_CH1_REQ_IDX_MASK                       (0x3F << 6)
#define BTH_CMU_ADMA_CH1_REQ_IDX_SHIFT                      (6)
#define BTH_CMU_ADMA_CH2_REQ_IDX(n)                         (((n) & 0x3F) << 12)
#define BTH_CMU_ADMA_CH2_REQ_IDX_MASK                       (0x3F << 12)
#define BTH_CMU_ADMA_CH2_REQ_IDX_SHIFT                      (12)
#define BTH_CMU_ADMA_CH3_REQ_IDX(n)                         (((n) & 0x3F) << 18)
#define BTH_CMU_ADMA_CH3_REQ_IDX_MASK                       (0x3F << 18)
#define BTH_CMU_ADMA_CH3_REQ_IDX_SHIFT                      (18)
#define BTH_CMU_ADMA_CH4_REQ_IDX(n)                         (((n) & 0x3F) << 24)
#define BTH_CMU_ADMA_CH4_REQ_IDX_MASK                       (0x3F << 24)
#define BTH_CMU_ADMA_CH4_REQ_IDX_SHIFT                      (24)

// reg_150
#define BTH_CMU_ADMA_CH5_REQ_IDX(n)                         (((n) & 0x3F) << 0)
#define BTH_CMU_ADMA_CH5_REQ_IDX_MASK                       (0x3F << 0)
#define BTH_CMU_ADMA_CH5_REQ_IDX_SHIFT                      (0)
#define BTH_CMU_ADMA_CH6_REQ_IDX(n)                         (((n) & 0x3F) << 6)
#define BTH_CMU_ADMA_CH6_REQ_IDX_MASK                       (0x3F << 6)
#define BTH_CMU_ADMA_CH6_REQ_IDX_SHIFT                      (6)
#define BTH_CMU_ADMA_CH7_REQ_IDX(n)                         (((n) & 0x3F) << 12)
#define BTH_CMU_ADMA_CH7_REQ_IDX_MASK                       (0x3F << 12)
#define BTH_CMU_ADMA_CH7_REQ_IDX_SHIFT                      (12)
#define BTH_CMU_ADMA_CH8_REQ_IDX(n)                         (((n) & 0x3F) << 18)
#define BTH_CMU_ADMA_CH8_REQ_IDX_MASK                       (0x3F << 18)
#define BTH_CMU_ADMA_CH8_REQ_IDX_SHIFT                      (18)
#define BTH_CMU_ADMA_CH9_REQ_IDX(n)                         (((n) & 0x3F) << 24)
#define BTH_CMU_ADMA_CH9_REQ_IDX_MASK                       (0x3F << 24)
#define BTH_CMU_ADMA_CH9_REQ_IDX_SHIFT                      (24)

// reg_154
#define BTH_CMU_ADMA_CH10_REQ_IDX(n)                        (((n) & 0x3F) << 0)
#define BTH_CMU_ADMA_CH10_REQ_IDX_MASK                      (0x3F << 0)
#define BTH_CMU_ADMA_CH10_REQ_IDX_SHIFT                     (0)
#define BTH_CMU_ADMA_CH11_REQ_IDX(n)                        (((n) & 0x3F) << 6)
#define BTH_CMU_ADMA_CH11_REQ_IDX_MASK                      (0x3F << 6)
#define BTH_CMU_ADMA_CH11_REQ_IDX_SHIFT                     (6)
#define BTH_CMU_ADMA_CH12_REQ_IDX(n)                        (((n) & 0x3F) << 12)
#define BTH_CMU_ADMA_CH12_REQ_IDX_MASK                      (0x3F << 12)
#define BTH_CMU_ADMA_CH12_REQ_IDX_SHIFT                     (12)
#define BTH_CMU_ADMA_CH13_REQ_IDX(n)                        (((n) & 0x3F) << 18)
#define BTH_CMU_ADMA_CH13_REQ_IDX_MASK                      (0x3F << 18)
#define BTH_CMU_ADMA_CH13_REQ_IDX_SHIFT                     (18)
#define BTH_CMU_ADMA_CH14_REQ_IDX(n)                        (((n) & 0x3F) << 24)
#define BTH_CMU_ADMA_CH14_REQ_IDX_MASK                      (0x3F << 24)
#define BTH_CMU_ADMA_CH14_REQ_IDX_SHIFT                     (24)

// reg_158
#define BTH_CMU_WF2MCU_DATA_DONE_SET                        (1 << 0)
#define BTH_CMU_WF2MCU_DATA1_DONE_SET                       (1 << 1)
#define BTH_CMU_MCU2WF_DATA_IND_SET                         (1 << 2)
#define BTH_CMU_MCU2WF_DATA1_IND_SET                        (1 << 3)
#define BTH_CMU_WF2MCU_DATA_MSK_SET                         (1 << 4)
#define BTH_CMU_WF2MCU_DATA1_MSK_SET                        (1 << 5)
#define BTH_CMU_MCU2WF_DATA_MSK_SET                         (1 << 6)
#define BTH_CMU_MCU2WF_DATA1_MSK_SET                        (1 << 7)
#define BTH_CMU_WF_ALLIRQ_MASK_SET                          (1 << 8)
#define BTH_CMU_WF2MCU_DATA_INTR                            (1 << 9)
#define BTH_CMU_WF2MCU_DATA1_INTR                           (1 << 10)
#define BTH_CMU_MCU2WF_DATA_INTR                            (1 << 11)
#define BTH_CMU_MCU2WF_DATA1_INTR                           (1 << 12)
#define BTH_CMU_WF2MCU_DATA_INTR_MSK                        (1 << 13)
#define BTH_CMU_WF2MCU_DATA1_INTR_MSK                       (1 << 14)
#define BTH_CMU_MCU2WF_DATA_INTR_MSK                        (1 << 15)
#define BTH_CMU_MCU2WF_DATA1_INTR_MSK                       (1 << 16)

#ifndef CMU_WIFI2MCU_DATA_DONE_SET
#define CMU_WIFI2MCU_DATA_DONE_SET                          BTH_CMU_WF2MCU_DATA_DONE_SET
#define CMU_WIFI2MCU_DATA1_DONE_SET                         BTH_CMU_WF2MCU_DATA1_DONE_SET
#define CMU_MCU2WIFI_DATA_IND_SET                           BTH_CMU_MCU2WF_DATA_IND_SET
#define CMU_MCU2WIFI_DATA1_IND_SET                          BTH_CMU_MCU2WF_DATA1_IND_SET
#define CMU_WIFI2MCU_DATA_MSK_SET                           BTH_CMU_WF2MCU_DATA_MSK_SET
#define CMU_WIFI2MCU_DATA1_MSK_SET                          BTH_CMU_WF2MCU_DATA1_MSK_SET
#define CMU_MCU2WIFI_DATA_MSK_SET                           BTH_CMU_MCU2WF_DATA_MSK_SET
#define CMU_MCU2WIFI_DATA1_MSK_SET                          BTH_CMU_MCU2WF_DATA1_MSK_SET
#define CMU_WIFI2MCU_DATA_INTR                              BTH_CMU_WF2MCU_DATA_INTR
#define CMU_WIFI2MCU_DATA1_INTR                             BTH_CMU_WF2MCU_DATA1_INTR
#define CMU_MCU2WIFI_DATA_INTR                              BTH_CMU_MCU2WF_DATA_INTR
#define CMU_MCU2WIFI_DATA1_INTR                             BTH_CMU_MCU2WF_DATA1_INTR
#define CMU_WIFI2MCU_DATA_INTR_MSK                          BTH_CMU_WF2MCU_DATA_INTR_MSK
#define CMU_WIFI2MCU_DATA1_INTR_MSK                         BTH_CMU_WF2MCU_DATA1_INTR_MSK
#define CMU_MCU2WIFI_DATA_INTR_MSK                          BTH_CMU_MCU2WF_DATA_INTR_MSK
#define CMU_MCU2WIFI_DATA1_INTR_MSK                         BTH_CMU_MCU2WF_DATA1_INTR_MSK
#endif

// reg_15c
#define BTH_CMU_WF2MCU_DATA_DONE_CLR                        (1 << 0)
#define BTH_CMU_WF2MCU_DATA1_DONE_CLR                       (1 << 1)
#define BTH_CMU_MCU2WF_DATA_IND_CLR                         (1 << 2)
#define BTH_CMU_MCU2WF_DATA1_IND_CLR                        (1 << 3)
#define BTH_CMU_WF2MCU_DATA_MSK_CLR                         (1 << 4)
#define BTH_CMU_WF2MCU_DATA1_MSK_CLR                        (1 << 5)
#define BTH_CMU_MCU2WF_DATA_MSK_CLR                         (1 << 6)
#define BTH_CMU_MCU2WF_DATA1_MSK_CLR                        (1 << 7)
#define BTH_CMU_WF_ALLIRQ_MASK_CLR                          (1 << 8)

#ifndef CMU_WIFI2MCU_DATA_DONE_CLR
#define CMU_WIFI2MCU_DATA_DONE_CLR                          BTH_CMU_WF2MCU_DATA_DONE_CLR
#define CMU_WIFI2MCU_DATA1_DONE_CLR                         BTH_CMU_WF2MCU_DATA1_DONE_CLR
#define CMU_MCU2WIFI_DATA_IND_CLR                           BTH_CMU_MCU2WF_DATA_IND_CLR
#define CMU_MCU2WIFI_DATA1_IND_CLR                          BTH_CMU_MCU2WF_DATA1_IND_CLR
#define CMU_WIFI2MCU_DATA_MSK_CLR                           BTH_CMU_WF2MCU_DATA_MSK_CLR
#define CMU_WIFI2MCU_DATA1_MSK_CLR                          BTH_CMU_WF2MCU_DATA1_MSK_CLR
#define CMU_MCU2WIFI_DATA_MSK_CLR                           BTH_CMU_MCU2WF_DATA_MSK_CLR
#define CMU_MCU2WIFI_DATA1_MSK_CLR                          BTH_CMU_MCU2WF_DATA1_MSK_CLR
#endif

// reg_160
#define BTH_CMU_MCU2WF_INTISR_MASK0(n)                      (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MCU2WF_INTISR_MASK0_MASK                    (0xFFFFFFFF << 0)
#define BTH_CMU_MCU2WF_INTISR_MASK0_SHIFT                   (0)

// reg_164
#define BTH_CMU_MCU2WF_INTISR_MASK1(n)                      (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MCU2WF_INTISR_MASK1_MASK                    (0xFFFFFFFF << 0)
#define BTH_CMU_MCU2WF_INTISR_MASK1_SHIFT                   (0)

// reg_168
#define BTH_CMU_SYS2BTH_DATA_MSK_SET                        (1 << 0)
#define BTH_CMU_SYS2BTH_DATA1_MSK_SET                       (1 << 1)
#define BTH_CMU_SYS2BTH_DATA2_MSK_SET                       (1 << 2)
#define BTH_CMU_SYS2BTH_DATA3_MSK_SET                       (1 << 3)
#define BTH_CMU_SYS2BTH_DATA4_MSK_SET                       (1 << 4)
#define BTH_CMU_SYS2BTH_DATA5_MSK_SET                       (1 << 5)
#define BTH_CMU_SYS2BTH_DATA6_MSK_SET                       (1 << 6)
#define BTH_CMU_SYS2BTH_DATA7_MSK_SET                       (1 << 7)
#define BTH_CMU_SYS2BTH_DATA8_MSK_SET                       (1 << 8)
#define BTH_CMU_SYS2BTH_DATA9_MSK_SET                       (1 << 9)
#define BTH_CMU_SYS2BTH_DATA10_MSK_SET                      (1 << 10)
#define BTH_CMU_SYS2BTH_DATA11_MSK_SET                      (1 << 11)
#define BTH_CMU_SYS2BTH_DATA12_MSK_SET                      (1 << 12)
#define BTH_CMU_SYS2BTH_DATA13_MSK_SET                      (1 << 13)
#define BTH_CMU_SYS2BTH_DATA14_MSK_SET                      (1 << 14)
#define BTH_CMU_SYS2BTH_DATA15_MSK_SET                      (1 << 15)
#define BTH_CMU_BTH2SYS_DATA_MSK_SET                        (1 << 16)
#define BTH_CMU_BTH2SYS_DATA1_MSK_SET                       (1 << 17)
#define BTH_CMU_BTH2SYS_DATA2_MSK_SET                       (1 << 18)
#define BTH_CMU_BTH2SYS_DATA3_MSK_SET                       (1 << 19)
#define BTH_CMU_BTH2SYS_DATA4_MSK_SET                       (1 << 20)
#define BTH_CMU_BTH2SYS_DATA5_MSK_SET                       (1 << 21)
#define BTH_CMU_BTH2SYS_DATA6_MSK_SET                       (1 << 22)
#define BTH_CMU_BTH2SYS_DATA7_MSK_SET                       (1 << 23)
#define BTH_CMU_BTH2SYS_DATA8_MSK_SET                       (1 << 24)
#define BTH_CMU_BTH2SYS_DATA9_MSK_SET                       (1 << 25)
#define BTH_CMU_BTH2SYS_DATA10_MSK_SET                      (1 << 26)
#define BTH_CMU_BTH2SYS_DATA11_MSK_SET                      (1 << 27)
#define BTH_CMU_BTH2SYS_DATA12_MSK_SET                      (1 << 28)
#define BTH_CMU_BTH2SYS_DATA13_MSK_SET                      (1 << 29)
#define BTH_CMU_BTH2SYS_DATA14_MSK_SET                      (1 << 30)
#define BTH_CMU_BTH2SYS_DATA15_MSK_SET                      (1 << 31)

// reg_16c
#define BTH_CMU_SYS2BTH_DATA_MSK_CLR                        (1 << 0)
#define BTH_CMU_SYS2BTH_DATA1_MSK_CLR                       (1 << 1)
#define BTH_CMU_SYS2BTH_DATA2_MSK_CLR                       (1 << 2)
#define BTH_CMU_SYS2BTH_DATA3_MSK_CLR                       (1 << 3)
#define BTH_CMU_SYS2BTH_DATA4_MSK_CLR                       (1 << 4)
#define BTH_CMU_SYS2BTH_DATA5_MSK_CLR                       (1 << 5)
#define BTH_CMU_SYS2BTH_DATA6_MSK_CLR                       (1 << 6)
#define BTH_CMU_SYS2BTH_DATA7_MSK_CLR                       (1 << 7)
#define BTH_CMU_SYS2BTH_DATA8_MSK_CLR                       (1 << 8)
#define BTH_CMU_SYS2BTH_DATA9_MSK_CLR                       (1 << 9)
#define BTH_CMU_SYS2BTH_DATA10_MSK_CLR                      (1 << 10)
#define BTH_CMU_SYS2BTH_DATA11_MSK_CLR                      (1 << 11)
#define BTH_CMU_SYS2BTH_DATA12_MSK_CLR                      (1 << 12)
#define BTH_CMU_SYS2BTH_DATA13_MSK_CLR                      (1 << 13)
#define BTH_CMU_SYS2BTH_DATA14_MSK_CLR                      (1 << 14)
#define BTH_CMU_SYS2BTH_DATA15_MSK_CLR                      (1 << 15)
#define BTH_CMU_BTH2SYS_DATA_MSK_CLR                        (1 << 16)
#define BTH_CMU_BTH2SYS_DATA1_MSK_CLR                       (1 << 17)
#define BTH_CMU_BTH2SYS_DATA2_MSK_CLR                       (1 << 18)
#define BTH_CMU_BTH2SYS_DATA3_MSK_CLR                       (1 << 19)
#define BTH_CMU_BTH2SYS_DATA4_MSK_CLR                       (1 << 20)
#define BTH_CMU_BTH2SYS_DATA5_MSK_CLR                       (1 << 21)
#define BTH_CMU_BTH2SYS_DATA6_MSK_CLR                       (1 << 22)
#define BTH_CMU_BTH2SYS_DATA7_MSK_CLR                       (1 << 23)
#define BTH_CMU_BTH2SYS_DATA8_MSK_CLR                       (1 << 24)
#define BTH_CMU_BTH2SYS_DATA9_MSK_CLR                       (1 << 25)
#define BTH_CMU_BTH2SYS_DATA10_MSK_CLR                      (1 << 26)
#define BTH_CMU_BTH2SYS_DATA11_MSK_CLR                      (1 << 27)
#define BTH_CMU_BTH2SYS_DATA12_MSK_CLR                      (1 << 28)
#define BTH_CMU_BTH2SYS_DATA13_MSK_CLR                      (1 << 29)
#define BTH_CMU_BTH2SYS_DATA14_MSK_CLR                      (1 << 30)
#define BTH_CMU_BTH2SYS_DATA15_MSK_CLR                      (1 << 31)

// reg_170
#define BTH_CMU_BTH2SYS_DATA_INTR                           (1 << 0)
#define BTH_CMU_BTH2SYS_DATA1_INTR                          (1 << 1)
#define BTH_CMU_BTH2SYS_DATA2_INTR                          (1 << 2)
#define BTH_CMU_BTH2SYS_DATA3_INTR                          (1 << 3)
#define BTH_CMU_BTH2SYS_DATA4_INTR                          (1 << 4)
#define BTH_CMU_BTH2SYS_DATA5_INTR                          (1 << 5)
#define BTH_CMU_BTH2SYS_DATA6_INTR                          (1 << 6)
#define BTH_CMU_BTH2SYS_DATA7_INTR                          (1 << 7)
#define BTH_CMU_BTH2SYS_DATA8_INTR                          (1 << 8)
#define BTH_CMU_BTH2SYS_DATA9_INTR                          (1 << 9)
#define BTH_CMU_BTH2SYS_DATA10_INTR                         (1 << 10)
#define BTH_CMU_BTH2SYS_DATA11_INTR                         (1 << 11)
#define BTH_CMU_BTH2SYS_DATA12_INTR                         (1 << 12)
#define BTH_CMU_BTH2SYS_DATA13_INTR                         (1 << 13)
#define BTH_CMU_BTH2SYS_DATA14_INTR                         (1 << 14)
#define BTH_CMU_BTH2SYS_DATA15_INTR                         (1 << 15)
#define BTH_CMU_BTH2SYS_DATA_INTR_MSK                       (1 << 16)
#define BTH_CMU_BTH2SYS_DATA1_INTR_MSK                      (1 << 17)
#define BTH_CMU_BTH2SYS_DATA2_INTR_MSK                      (1 << 18)
#define BTH_CMU_BTH2SYS_DATA3_INTR_MSK                      (1 << 19)
#define BTH_CMU_BTH2SYS_DATA4_INTR_MSK                      (1 << 20)
#define BTH_CMU_BTH2SYS_DATA5_INTR_MSK                      (1 << 21)
#define BTH_CMU_BTH2SYS_DATA6_INTR_MSK                      (1 << 22)
#define BTH_CMU_BTH2SYS_DATA7_INTR_MSK                      (1 << 23)
#define BTH_CMU_BTH2SYS_DATA8_INTR_MSK                      (1 << 24)
#define BTH_CMU_BTH2SYS_DATA9_INTR_MSK                      (1 << 25)
#define BTH_CMU_BTH2SYS_DATA10_INTR_MSK                     (1 << 26)
#define BTH_CMU_BTH2SYS_DATA11_INTR_MSK                     (1 << 27)
#define BTH_CMU_BTH2SYS_DATA12_INTR_MSK                     (1 << 28)
#define BTH_CMU_BTH2SYS_DATA13_INTR_MSK                     (1 << 29)
#define BTH_CMU_BTH2SYS_DATA14_INTR_MSK                     (1 << 30)
#define BTH_CMU_BTH2SYS_DATA15_INTR_MSK                     (1 << 31)

// reg_174
#define BTH_CMU_SYS2BTH_DATA_INTR                           (1 << 0)
#define BTH_CMU_SYS2BTH_DATA1_INTR                          (1 << 1)
#define BTH_CMU_SYS2BTH_DATA2_INTR                          (1 << 2)
#define BTH_CMU_SYS2BTH_DATA3_INTR                          (1 << 3)
#define BTH_CMU_SYS2BTH_DATA4_INTR                          (1 << 4)
#define BTH_CMU_SYS2BTH_DATA5_INTR                          (1 << 5)
#define BTH_CMU_SYS2BTH_DATA6_INTR                          (1 << 6)
#define BTH_CMU_SYS2BTH_DATA7_INTR                          (1 << 7)
#define BTH_CMU_SYS2BTH_DATA8_INTR                          (1 << 8)
#define BTH_CMU_SYS2BTH_DATA9_INTR                          (1 << 9)
#define BTH_CMU_SYS2BTH_DATA10_INTR                         (1 << 10)
#define BTH_CMU_SYS2BTH_DATA11_INTR                         (1 << 11)
#define BTH_CMU_SYS2BTH_DATA12_INTR                         (1 << 12)
#define BTH_CMU_SYS2BTH_DATA13_INTR                         (1 << 13)
#define BTH_CMU_SYS2BTH_DATA14_INTR                         (1 << 14)
#define BTH_CMU_SYS2BTH_DATA15_INTR                         (1 << 15)
#define BTH_CMU_SYS2BTH_DATA_INTR_MSK                       (1 << 16)
#define BTH_CMU_SYS2BTH_DATA1_INTR_MSK                      (1 << 17)
#define BTH_CMU_SYS2BTH_DATA2_INTR_MSK                      (1 << 18)
#define BTH_CMU_SYS2BTH_DATA3_INTR_MSK                      (1 << 19)
#define BTH_CMU_SYS2BTH_DATA4_INTR_MSK                      (1 << 20)
#define BTH_CMU_SYS2BTH_DATA5_INTR_MSK                      (1 << 21)
#define BTH_CMU_SYS2BTH_DATA6_INTR_MSK                      (1 << 22)
#define BTH_CMU_SYS2BTH_DATA7_INTR_MSK                      (1 << 23)
#define BTH_CMU_SYS2BTH_DATA8_INTR_MSK                      (1 << 24)
#define BTH_CMU_SYS2BTH_DATA9_INTR_MSK                      (1 << 25)
#define BTH_CMU_SYS2BTH_DATA10_INTR_MSK                     (1 << 26)
#define BTH_CMU_SYS2BTH_DATA11_INTR_MSK                     (1 << 27)
#define BTH_CMU_SYS2BTH_DATA12_INTR_MSK                     (1 << 28)
#define BTH_CMU_SYS2BTH_DATA13_INTR_MSK                     (1 << 29)
#define BTH_CMU_SYS2BTH_DATA14_INTR_MSK                     (1 << 30)
#define BTH_CMU_SYS2BTH_DATA15_INTR_MSK                     (1 << 31)

// reg_178
#define BTH_CMU_CORE0TO1_DATA_DONE_SET                      (1 << 0)
#define BTH_CMU_CORE0TO1_DATA1_DONE_SET                     (1 << 1)
#define BTH_CMU_CORE1TO0_DATA_IND_SET                       (1 << 2)
#define BTH_CMU_CORE1TO0_DATA1_IND_SET                      (1 << 3)
#define BTH_CMU_CORE0TO1_DATA2_DONE_SET                     (1 << 4)
#define BTH_CMU_CORE0TO1_DATA3_DONE_SET                     (1 << 5)
#define BTH_CMU_CORE1TO0_DATA2_IND_SET                      (1 << 6)
#define BTH_CMU_CORE1TO0_DATA3_IND_SET                      (1 << 7)

#ifndef CMU_MCU2CP_DATA_DONE_SET
#define CMU_MCU2CP_DATA_DONE_SET                            BTH_CMU_CORE0TO1_DATA_DONE_SET
#define CMU_MCU2CP_DATA1_DONE_SET                           BTH_CMU_CORE0TO1_DATA1_DONE_SET
#define CMU_MCU2CP_DATA2_DONE_SET                           BTH_CMU_CORE0TO1_DATA2_DONE_SET
#define CMU_MCU2CP_DATA3_DONE_SET                           BTH_CMU_CORE0TO1_DATA3_DONE_SET
#define CMU_CP2MCU_DATA_IND_SET                             BTH_CMU_CORE1TO0_DATA_IND_SET
#define CMU_CP2MCU_DATA1_IND_SET                            BTH_CMU_CORE1TO0_DATA1_IND_SET
#define CMU_CP2MCU_DATA2_IND_SET                            BTH_CMU_CORE1TO0_DATA2_IND_SET
#define CMU_CP2MCU_DATA3_IND_SET                            BTH_CMU_CORE1TO0_DATA3_IND_SET
#endif

// reg_17c
#define BTH_CMU_CORE0TO1_DATA_DONE_CLR                      (1 << 0)
#define BTH_CMU_CORE0TO1_DATA1_DONE_CLR                     (1 << 1)
#define BTH_CMU_CORE1TO0_DATA_IND_CLR                       (1 << 2)
#define BTH_CMU_CORE1TO0_DATA1_IND_CLR                      (1 << 3)
#define BTH_CMU_CORE0TO1_DATA2_DONE_CLR                     (1 << 4)
#define BTH_CMU_CORE0TO1_DATA3_DONE_CLR                     (1 << 5)
#define BTH_CMU_CORE1TO0_DATA2_IND_CLR                      (1 << 6)
#define BTH_CMU_CORE1TO0_DATA3_IND_CLR                      (1 << 7)

#ifndef CMU_MCU2CP_DATA_DONE_CLR
#define CMU_MCU2CP_DATA_DONE_CLR                            BTH_CMU_CORE0TO1_DATA_DONE_CLR
#define CMU_MCU2CP_DATA1_DONE_CLR                           BTH_CMU_CORE0TO1_DATA1_DONE_CLR
#define CMU_MCU2CP_DATA2_DONE_CLR                           BTH_CMU_CORE0TO1_DATA2_DONE_CLR
#define CMU_MCU2CP_DATA3_DONE_CLR                           BTH_CMU_CORE0TO1_DATA3_DONE_CLR
#define CMU_CP2MCU_DATA_IND_CLR                             BTH_CMU_CORE1TO0_DATA_IND_CLR
#define CMU_CP2MCU_DATA1_IND_CLR                            BTH_CMU_CORE1TO0_DATA1_IND_CLR
#define CMU_CP2MCU_DATA2_IND_CLR                            BTH_CMU_CORE1TO0_DATA2_IND_CLR
#define CMU_CP2MCU_DATA3_IND_CLR                            BTH_CMU_CORE1TO0_DATA3_IND_CLR
#endif

// reg_180
#define BTH_CMU_CORE1TO0_DATA_DONE_SET                      (1 << 0)
#define BTH_CMU_CORE1TO0_DATA1_DONE_SET                     (1 << 1)
#define BTH_CMU_CORE0TO1_DATA_IND_SET                       (1 << 2)
#define BTH_CMU_CORE0TO1_DATA1_IND_SET                      (1 << 3)
#define BTH_CMU_CORE1TO0_DATA2_DONE_SET                     (1 << 4)
#define BTH_CMU_CORE1TO0_DATA3_DONE_SET                     (1 << 5)
#define BTH_CMU_CORE0TO1_DATA2_IND_SET                      (1 << 6)
#define BTH_CMU_CORE0TO1_DATA3_IND_SET                      (1 << 7)

#ifndef CMU_CP2MCU_DATA_DONE_SET
#define CMU_CP2MCU_DATA_DONE_SET                            BTH_CMU_CORE1TO0_DATA_DONE_SET
#define CMU_CP2MCU_DATA1_DONE_SET                           BTH_CMU_CORE1TO0_DATA1_DONE_SET
#define CMU_CP2MCU_DATA2_DONE_SET                           BTH_CMU_CORE1TO0_DATA2_DONE_SET
#define CMU_CP2MCU_DATA3_DONE_SET                           BTH_CMU_CORE1TO0_DATA3_DONE_SET
#define CMU_MCU2CP_DATA_IND_SET                             BTH_CMU_CORE0TO1_DATA_IND_SET
#define CMU_MCU2CP_DATA1_IND_SET                            BTH_CMU_CORE0TO1_DATA1_IND_SET
#define CMU_MCU2CP_DATA2_IND_SET                            BTH_CMU_CORE0TO1_DATA2_IND_SET
#define CMU_MCU2CP_DATA3_IND_SET                            BTH_CMU_CORE0TO1_DATA3_IND_SET
#endif

// reg_184
#define BTH_CMU_CORE1TO0_DATA_DONE_CLR                      (1 << 0)
#define BTH_CMU_CORE1TO0_DATA1_DONE_CLR                     (1 << 1)
#define BTH_CMU_CORE0TO1_DATA_IND_CLR                       (1 << 2)
#define BTH_CMU_CORE0TO1_DATA1_IND_CLR                      (1 << 3)
#define BTH_CMU_CORE1TO0_DATA2_DONE_CLR                     (1 << 4)
#define BTH_CMU_CORE1TO0_DATA3_DONE_CLR                     (1 << 5)
#define BTH_CMU_CORE0TO1_DATA2_IND_CLR                      (1 << 6)
#define BTH_CMU_CORE0TO1_DATA3_IND_CLR                      (1 << 7)

#ifndef CMU_CP2MCU_DATA_DONE_CLR
#define CMU_CP2MCU_DATA_DONE_CLR                            BTH_CMU_CORE1TO0_DATA_DONE_CLR
#define CMU_CP2MCU_DATA1_DONE_CLR                           BTH_CMU_CORE1TO0_DATA1_DONE_CLR
#define CMU_CP2MCU_DATA2_DONE_CLR                           BTH_CMU_CORE1TO0_DATA2_DONE_CLR
#define CMU_CP2MCU_DATA3_DONE_CLR                           BTH_CMU_CORE1TO0_DATA3_DONE_CLR
#define CMU_MCU2CP_DATA_IND_CLR                             BTH_CMU_CORE0TO1_DATA_IND_CLR
#define CMU_MCU2CP_DATA1_IND_CLR                            BTH_CMU_CORE0TO1_DATA1_IND_CLR
#define CMU_MCU2CP_DATA2_IND_CLR                            BTH_CMU_CORE0TO1_DATA2_IND_CLR
#define CMU_MCU2CP_DATA3_IND_CLR                            BTH_CMU_CORE0TO1_DATA3_IND_CLR
#endif

// reg_190
#define BTH_CMU_MCU2BT_INTISR_MASK2(n)                      (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MCU2BT_INTISR_MASK2_MASK                    (0xFFFFFFFF << 0)
#define BTH_CMU_MCU2BT_INTISR_MASK2_SHIFT                   (0)

// reg_194
#define BTH_CMU_MCU2BT_INTISR_MASK3(n)                      (((n) & 0x7FFFFFFF) << 0)
#define BTH_CMU_MCU2BT_INTISR_MASK3_MASK                    (0x7FFFFFFF << 0)
#define BTH_CMU_MCU2BT_INTISR_MASK3_SHIFT                   (0)

// reg_198
#define BTH_CMU_MCU2WF_INTISR_MASK2(n)                      (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MCU2WF_INTISR_MASK2_MASK                    (0xFFFFFFFF << 0)
#define BTH_CMU_MCU2WF_INTISR_MASK2_SHIFT                   (0)

// reg_19c
#define BTH_CMU_MCU2WF_INTISR_MASK3(n)                      (((n) & 0x7FFFFFFF) << 0)
#define BTH_CMU_MCU2WF_INTISR_MASK3_MASK                    (0x7FFFFFFF << 0)
#define BTH_CMU_MCU2WF_INTISR_MASK3_SHIFT                   (0)

// reg_1a0
#define BTH_CMU_BTH2SYS_INTISR_MASK2(n)                     (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_BTH2SYS_INTISR_MASK2_MASK                   (0xFFFFFFFF << 0)
#define BTH_CMU_BTH2SYS_INTISR_MASK2_SHIFT                  (0)

// reg_1a4
#define BTH_CMU_BTH2SYS_INTISR_MASK3(n)                     (((n) & 0x7FFFFFFF) << 0)
#define BTH_CMU_BTH2SYS_INTISR_MASK3_MASK                   (0x7FFFFFFF << 0)
#define BTH_CMU_BTH2SYS_INTISR_MASK3_SHIFT                  (0)

// reg_1a8
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE00(n)                (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE00_MASK              (0xFFFFFFFF << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE00_SHIFT             (0)

// reg_1ac
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE01(n)                (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE01_MASK              (0xFFFFFFFF << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE01_SHIFT             (0)

// reg_1b0
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE02(n)                (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE02_MASK              (0xFFFFFFFF << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE02_SHIFT             (0)

// reg_1b4
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE03(n)                (((n) & 0x7FFFFFFF) << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE03_MASK              (0x7FFFFFFF << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE03_SHIFT             (0)
#define BTH_CMU_INTNMI_MSK_CORE0                            (1 << 31)

// reg_1b8
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE10(n)                (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE10_MASK              (0xFFFFFFFF << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE10_SHIFT             (0)

// reg_1bc
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE11(n)                (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE11_MASK              (0xFFFFFFFF << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE11_SHIFT             (0)

// reg_1c0
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE12(n)                (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE12_MASK              (0xFFFFFFFF << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE12_SHIFT             (0)

// reg_1c4
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE13(n)                (((n) & 0x7FFFFFFF) << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE13_MASK              (0x7FFFFFFF << 0)
#define BTH_CMU_WAKEUP_INTISR_MASK_CORE13_SHIFT             (0)
#define BTH_CMU_INTNMI_MSK_CORE1                            (1 << 31)

// reg_1c8
#define BTH_CMU_POL_CLK_I2S0_OUT                            (1 << 0)
#define BTH_CMU_EN_CLK_I2S0_OUT                             (1 << 1)
#define BTH_CMU_POL_CLK_I2S1_OUT                            (1 << 2)
#define BTH_CMU_EN_CLK_I2S1_OUT                             (1 << 3)
#define BTH_CMU_SEL_OSC_I2C                                 (1 << 4)
#define BTH_CMU_SEL_OSCX2_I2C                               (1 << 5)
#define BTH_CMU_SEL_PLL_I2C                                 (1 << 6)
#define BTH_CMU_CFG_DIV_I2C(n)                              (((n) & 0xFF) << 7)
#define BTH_CMU_CFG_DIV_I2C_MASK                            (0xFF << 7)
#define BTH_CMU_CFG_DIV_I2C_SHIFT                           (7)
#define BTH_CMU_EN_PLL_I2C                                  (1 << 15)
#define BTH_CMU_SEL_OSCX4_SPI0                              (1 << 16)
#define BTH_CMU_SEL_OSCX2_SPI0                              (1 << 17)
#define BTH_CMU_SEL_PLL_SPI0                                (1 << 18)
#define BTH_CMU_CFG_DIV_SPI0(n)                             (((n) & 0x3) << 19)
#define BTH_CMU_CFG_DIV_SPI0_MASK                           (0x3 << 19)
#define BTH_CMU_CFG_DIV_SPI0_SHIFT                          (19)
#define BTH_CMU_EN_PLL_SPI0                                 (1 << 21)
#define BTH_CMU_SEL_OSCX4_SPI1                              (1 << 22)
#define BTH_CMU_SEL_OSCX2_SPI1                              (1 << 23)
#define BTH_CMU_SEL_PLL_SPI1                                (1 << 24)
#define BTH_CMU_CFG_DIV_SPI1(n)                             (((n) & 0x3) << 25)
#define BTH_CMU_CFG_DIV_SPI1_MASK                           (0x3 << 25)
#define BTH_CMU_CFG_DIV_SPI1_SHIFT                          (25)
#define BTH_CMU_EN_PLL_SPI1                                 (1 << 27)
#define BTH_CMU_SEL_OSCX4_SPI2                              (1 << 28)
#define BTH_CMU_SEL_RC1M_I2C                                (1 << 29)
#define BTH_CMU_SEL_OSCX4_I2C                               (1 << 30)

// reg_1d0
#define BTH_CMU_SEL_I2S0_CLKIN                              (1 << 0)
#define BTH_CMU_POL_CLK_I2S0_IN                             (1 << 1)
#define BTH_CMU_SEL_I2S1_CLKIN                              (1 << 2)
#define BTH_CMU_POL_CLK_I2S1_IN                             (1 << 3)
#define BTH_CMU_SEL_I2S0_OSC                                (1 << 4)
#define BTH_CMU_SEL_I2S0_IN                                 (1 << 5)
#define BTH_CMU_EN_CLK_PLL_I2S0                             (1 << 6)
#define BTH_CMU_SEL_I2S1_OSC                                (1 << 7)
#define BTH_CMU_SEL_I2S1_IN                                 (1 << 8)
#define BTH_CMU_EN_CLK_PLL_I2S1                             (1 << 9)
#define BTH_CMU_SENS_ENG0_SLEEP_MASK                        (1 << 10)
#define BTH_CMU_SENS_ENG1_SLEEP_MASK                        (1 << 11)
#define BTH_CMU_SENS_ENG2_SLEEP_MASK                        (1 << 12)
#define BTH_CMU_SENS_ENG3_SLEEP_MASK                        (1 << 13)
#define BTH_CMU_FORCE_PU_ON                                 (1 << 14)
#define BTH_CMU_CFG_PU_MODE                                 (1 << 15)
#define BTH_CMU_BYPASS_DIV_I2S0                             (1 << 16)
#define BTH_CMU_BYPASS_DIV_I2S1                             (1 << 17)
#define BTH_CMU_BYPASS_DIV_SPI0                             (1 << 18)
#define BTH_CMU_BYPASS_DIV_SPI1                             (1 << 19)

// reg_1d4
#define BTH_CMU_CFG_DIV_PWM0(n)                             (((n) & 0xFFF) << 0)
#define BTH_CMU_CFG_DIV_PWM0_MASK                           (0xFFF << 0)
#define BTH_CMU_CFG_DIV_PWM0_SHIFT                          (0)
#define BTH_CMU_SEL_OSC_PWM0                                (1 << 12)
#define BTH_CMU_EN_OSC_PWM0                                 (1 << 13)
#define BTH_CMU_CFG_DIV_PWM1(n)                             (((n) & 0xFFF) << 14)
#define BTH_CMU_CFG_DIV_PWM1_MASK                           (0xFFF << 14)
#define BTH_CMU_CFG_DIV_PWM1_SHIFT                          (14)
#define BTH_CMU_SEL_OSC_PWM1                                (1 << 26)
#define BTH_CMU_EN_OSC_PWM1                                 (1 << 27)

// reg_1d8
#define BTH_CMU_CFG_DIV_PWM2(n)                             (((n) & 0xFFF) << 0)
#define BTH_CMU_CFG_DIV_PWM2_MASK                           (0xFFF << 0)
#define BTH_CMU_CFG_DIV_PWM2_SHIFT                          (0)
#define BTH_CMU_SEL_OSC_PWM2                                (1 << 12)
#define BTH_CMU_EN_OSC_PWM2                                 (1 << 13)
#define BTH_CMU_CFG_DIV_PWM3(n)                             (((n) & 0xFFF) << 14)
#define BTH_CMU_CFG_DIV_PWM3_MASK                           (0xFFF << 14)
#define BTH_CMU_CFG_DIV_PWM3_SHIFT                          (14)
#define BTH_CMU_SEL_OSC_PWM3                                (1 << 26)
#define BTH_CMU_EN_OSC_PWM3                                 (1 << 27)

// reg_1dc
#define BTH_CMU_MANUAL_QCLK_ENABLE(n)                       (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MANUAL_QCLK_ENABLE_MASK                     (0xFFFFFFFF << 0)
#define BTH_CMU_MANUAL_QCLK_ENABLE_SHIFT                    (0)

// reg_1e0
#define BTH_CMU_MANUAL_QCLK_DISABLE(n)                      (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MANUAL_QCLK_DISABLE_MASK                    (0xFFFFFFFF << 0)
#define BTH_CMU_MANUAL_QCLK_DISABLE_SHIFT                   (0)

// reg_1e4
#define BTH_CMU_MODE_QCLK(n)                                (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_MODE_QCLK_MASK                              (0xFFFFFFFF << 0)
#define BTH_CMU_MODE_QCLK_SHIFT                             (0)

// reg_1e8
#define BTH_CMU_QRESETN_PULSE(n)                            (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_QRESETN_PULSE_MASK                          (0xFFFFFFFF << 0)
#define BTH_CMU_QRESETN_PULSE_SHIFT                         (0)

// reg_1ec
#define BTH_CMU_QRESETN_SET(n)                              (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_QRESETN_SET_MASK                            (0xFFFFFFFF << 0)
#define BTH_CMU_QRESETN_SET_SHIFT                           (0)

// reg_1f0
#define BTH_CMU_QRESETN_CLR(n)                              (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_QRESETN_CLR_MASK                            (0xFFFFFFFF << 0)
#define BTH_CMU_QRESETN_CLR_SHIFT                           (0)

// reg_1f4
#define BTH_CMU_CFG_OSC_EXT_TIMER(n)                        (((n) & 0xFFFF) << 0)
#define BTH_CMU_CFG_OSC_EXT_TIMER_MASK                      (0xFFFF << 0)
#define BTH_CMU_CFG_OSC_EXT_TIMER_SHIFT                     (0)
#define BTH_CMU_CFG_SLEEP_MODE                              (1 << 16)
#define BTH_CMU_CFG_ENABLE_CPU_WAKE                         (1 << 17)
#define BTH_CMU_CFG_ENABLE_INT_WAKE                         (1 << 18)

// reg_1f8
#define BTH_CMU_CFG_SLEEP_INTR_CLR(n)                       (((n) & 0x3) << 0)
#define BTH_CMU_CFG_SLEEP_INTR_CLR_MASK                     (0x3 << 0)
#define BTH_CMU_CFG_SLEEP_INTR_CLR_SHIFT                    (0)
#define BTH_CMU_RB_COUNT_DONE                               (1 << 2)
#define BTH_CMU_RB_INTR_PENDING(n)                          (((n) & 0x3) << 3)
#define BTH_CMU_RB_INTR_PENDING_MASK                        (0x3 << 3)
#define BTH_CMU_RB_INTR_PENDING_SHIFT                       (3)
#define BTH_CMU_RB_STATE_26M(n)                             (((n) & 0xF) << 5)
#define BTH_CMU_RB_STATE_26M_MASK                           (0xF << 5)
#define BTH_CMU_RB_STATE_26M_SHIFT                          (5)
#define BTH_CMU_RB_STATE_32K(n)                             (((n) & 0xF) << 9)
#define BTH_CMU_RB_STATE_32K_MASK                           (0xF << 9)
#define BTH_CMU_RB_STATE_32K_SHIFT                          (9)

// reg_1fc
#define BTH_CMU_CFG_CALIB_TARGET(n)                         (((n) & 0xFF) << 0)
#define BTH_CMU_CFG_CALIB_TARGET_MASK                       (0xFF << 0)
#define BTH_CMU_CFG_CALIB_TARGET_SHIFT                      (0)
#define BTH_CMU_CFG_CALIB_START                             (1 << 8)
#define BTH_CMU_CFG_CALIB_MODE                              (1 << 9)
#define BTH_CMU_CFG_SLEEP_INTR_MASK(n)                      (((n) & 0x3) << 10)
#define BTH_CMU_CFG_SLEEP_INTR_MASK_MASK                    (0x3 << 10)
#define BTH_CMU_CFG_SLEEP_INTR_MASK_SHIFT                   (10)
#define BTH_CMU_CFG_INTR_PULSE_WIDTH(n)                     (((n) & 0x7) << 12)
#define BTH_CMU_CFG_INTR_PULSE_WIDTH_MASK                   (0x7 << 12)
#define BTH_CMU_CFG_INTR_PULSE_WIDTH_SHIFT                  (12)
#define BTH_CMU_RB_INTR_SLEEP(n)                            (((n) & 0x3) << 15)
#define BTH_CMU_RB_INTR_SLEEP_MASK                          (0x3 << 15)
#define BTH_CMU_RB_INTR_SLEEP_SHIFT                         (15)

// reg_200
#define BTH_CMU_RB_LP_TIMER26M_VALUE(n)                     (((n) & 0xFFFF) << 0)
#define BTH_CMU_RB_LP_TIMER26M_VALUE_MASK                   (0xFFFF << 0)
#define BTH_CMU_RB_LP_TIMER26M_VALUE_SHIFT                  (0)
#define BTH_CMU_RB_CALIB_TIMER_VALUE(n)                     (((n) & 0xFFFF) << 16)
#define BTH_CMU_RB_CALIB_TIMER_VALUE_MASK                   (0xFFFF << 16)
#define BTH_CMU_RB_CALIB_TIMER_VALUE_SHIFT                  (16)

// reg_204
#define BTH_CMU_CFG_SLEEP_TARGET(n)                         (((n) & 0xFFFFFF) << 0)
#define BTH_CMU_CFG_SLEEP_TARGET_MASK                       (0xFFFFFF << 0)
#define BTH_CMU_CFG_SLEEP_TARGET_SHIFT                      (0)

// reg_208
#define BTH_CMU_RB_LP_TIMER32K_VALUE(n)                     (((n) & 0xFFFFFF) << 0)
#define BTH_CMU_RB_LP_TIMER32K_VALUE_MASK                   (0xFFFFFF << 0)
#define BTH_CMU_RB_LP_TIMER32K_VALUE_SHIFT                  (0)

// reg_20c
#define BTH_CMU_CFG_DIV_I2S0(n)                             (((n) & 0x1FFF) << 0)
#define BTH_CMU_CFG_DIV_I2S0_MASK                           (0x1FFF << 0)
#define BTH_CMU_CFG_DIV_I2S0_SHIFT                          (0)
#define BTH_CMU_CFG_DIV_I2S1(n)                             (((n) & 0x1FFF) << 13)
#define BTH_CMU_CFG_DIV_I2S1_MASK                           (0x1FFF << 13)
#define BTH_CMU_CFG_DIV_I2S1_SHIFT                          (13)

// reg_210
#define BTH_CMU_CFG_DIV_SPDIF0(n)                           (((n) & 0x1FFF) << 0)
#define BTH_CMU_CFG_DIV_SPDIF0_MASK                         (0x1FFF << 0)
#define BTH_CMU_CFG_DIV_SPDIF0_SHIFT                        (0)
#define BTH_CMU_EN_CLK_PLL_SPDIF0                           (1 << 13)
#define BTH_CMU_SEL_SPDIF0_OSCX4                            (1 << 14)

// reg_214
#define BTH_CMU_RD_TIMER_TRIG_I2S0(n)                       (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_RD_TIMER_TRIG_I2S0_MASK                     (0xFFFFFFFF << 0)
#define BTH_CMU_RD_TIMER_TRIG_I2S0_SHIFT                    (0)

// reg_218
#define BTH_CMU_RD_TIMER_TRIG_I2S1(n)                       (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_RD_TIMER_TRIG_I2S1_MASK                     (0xFFFFFFFF << 0)
#define BTH_CMU_RD_TIMER_TRIG_I2S1_SHIFT                    (0)

// reg_21c
#define BTH_CMU_RD_TIMER_TRIG_I2S2(n)                       (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_RD_TIMER_TRIG_I2S2_MASK                     (0xFFFFFFFF << 0)
#define BTH_CMU_RD_TIMER_TRIG_I2S2_SHIFT                    (0)

// reg_220
#define BTH_CMU_RD_TIMER_TRIG_I2S3(n)                       (((n) & 0xFFFFFFFF) << 0)
#define BTH_CMU_RD_TIMER_TRIG_I2S3_MASK                     (0xFFFFFFFF << 0)
#define BTH_CMU_RD_TIMER_TRIG_I2S3_SHIFT                    (0)

// reg_224
#define BTH_CMU_RD_TIMER_SEL0(n)                            (((n) & 0x1F) << 0)
#define BTH_CMU_RD_TIMER_SEL0_MASK                          (0x1F << 0)
#define BTH_CMU_RD_TIMER_SEL0_SHIFT                         (0)
#define BTH_CMU_RD_TIMER_SEL1(n)                            (((n) & 0x1F) << 5)
#define BTH_CMU_RD_TIMER_SEL1_MASK                          (0x1F << 5)
#define BTH_CMU_RD_TIMER_SEL1_SHIFT                         (5)
#define BTH_CMU_RD_TIMER_SEL2(n)                            (((n) & 0x1F) << 10)
#define BTH_CMU_RD_TIMER_SEL2_MASK                          (0x1F << 10)
#define BTH_CMU_RD_TIMER_SEL2_SHIFT                         (10)
#define BTH_CMU_RD_TIMER_SEL3(n)                            (((n) & 0x1F) << 15)
#define BTH_CMU_RD_TIMER_SEL3_MASK                          (0x1F << 15)
#define BTH_CMU_RD_TIMER_SEL3_SHIFT                         (15)

// reg_240
#define BTH_CMU_SPI_SLV_EN_WINTR                            (1 << 0)
#define BTH_CMU_SPI_SLV_EN_RINTR                            (1 << 1)
#define BTH_CMU_SPI_SLV_CLR_WINTR                           (1 << 2)
#define BTH_CMU_SPI_SLV_CLR_RINTR                           (1 << 3)
#define BTH_CMU_SPI_SLV_MASK_WINTR                          (1 << 4)
#define BTH_CMU_SPI_SLV_MASK_RINTR                          (1 << 5)
#define BTH_CMU_SPI_SLV_RAW_WINTR                           (1 << 6)
#define BTH_CMU_SPI_SLV_RAW_RINTR                           (1 << 7)
#define BTH_CMU_SPI_SLV_MASKED_WINTR                        (1 << 8)
#define BTH_CMU_SPI_SLV_MASKED_RINTR                        (1 << 9)

// reg_244
#define BTH_CMU_PVT_RO_EN                                   (1 << 0)
#define BTH_CMU_PVT_COUNT_START_EN                          (1 << 1)
#define BTH_CMU_PVT_OSC_CLK_EN                              (1 << 2)
#define BTH_CMU_PVT_RSTN                                    (1 << 3)
#define BTH_CMU_PVT_REG_TIMESET(n)                          (((n) & 0x3FF) << 4)
#define BTH_CMU_PVT_REG_TIMESET_MASK                        (0x3FF << 4)
#define BTH_CMU_PVT_REG_TIMESET_SHIFT                       (4)
#define BTH_CMU_SEL_SENSOR0_SPI0                            (1 << 14)
#define BTH_CMU_SEL_SENSOR1_SPI0                            (1 << 15)
#define BTH_CMU_SEL_SENSOR2_SPI0                            (1 << 16)
#define BTH_CMU_SEL_SENSOR3_SPI0                            (1 << 17)

// reg_248
#define BTH_CMU_PVT_COUNT_VALUE(n)                          (((n) & 0x3FFFF) << 0)
#define BTH_CMU_PVT_COUNT_VALUE_MASK                        (0x3FFFF << 0)
#define BTH_CMU_PVT_COUNT_VALUE_SHIFT                       (0)
#define BTH_CMU_PVT_COUNT_DONE                              (1 << 18)

// MCU System AHB Clocks:
#define BTH_HCLK_CORE0                                      (1 << 0)
#define BTH_HRST_CORE0                                      (1 << 0)
#define BTH_HCLK_CORE1                                      (1 << 1)
#define BTH_HRST_CORE1                                      (1 << 1)
#define BTH_HCLK_CACHE0                                     (1 << 2)
#define BTH_HRST_CACHE0                                     (1 << 2)
#define BTH_HCLK_FLASH0                                     (1 << 3)
#define BTH_HRST_FLASH0                                     (1 << 3)
#define BTH_HCLK_FLASH1                                     (1 << 4)
#define BTH_HRST_FLASH1                                     (1 << 4)
#define BTH_HCLK_GDMA                                       (1 << 5)
#define BTH_HRST_GDMA                                       (1 << 5)
#define BTH_HCLK_ADMA                                       (1 << 6)
#define BTH_HRST_ADMA                                       (1 << 6)
#define BTH_HCLK_AHB0                                       (1 << 7)
#define BTH_HRST_AHB0                                       (1 << 7)
#define BTH_HCLK_AHB1                                       (1 << 8)
#define BTH_HRST_AHB1                                       (1 << 8)
#define BTH_HCLK_AH2H_BT                                    (1 << 9)
#define BTH_HRST_AH2H_BT                                    (1 << 9)
#define BTH_HCLK_AH2H_WF                                    (1 << 10)
#define BTH_HRST_AH2H_WF                                    (1 << 10)
#define BTH_HCLK_AH2H_WFDMA                                 (1 << 11)
#define BTH_HRST_AH2H_WFDMA                                 (1 << 11)
#define BTH_HCLK_CACHE1                                     (1 << 12)
#define BTH_HRST_CACHE1                                     (1 << 12)
#define BTH_HCLK_BT_TPORT                                   (1 << 13)
#define BTH_HRST_BT_TPORT                                   (1 << 13)
#define BTH_HCLK_BT_DUMP                                    (1 << 14)
#define BTH_HRST_BT_DUMP                                    (1 << 14)
#define BTH_HCLK_CODEC                                      (1 << 15)
#define BTH_HRST_CODEC                                      (1 << 15)
#define BTH_HCLK_SRAM0                                      (1 << 16)
#define BTH_HRST_SRAM0                                      (1 << 16)
#define BTH_HCLK_SRAM1                                      (1 << 17)
#define BTH_HRST_SRAM1                                      (1 << 17)
#define BTH_HCLK_SRAM2                                      (1 << 18)
#define BTH_HRST_SRAM2                                      (1 << 18)
#define BTH_HCLK_SRAM3                                      (1 << 19)
#define BTH_HRST_SRAM3                                      (1 << 19)
#define BTH_HCLK_SRAM4                                      (1 << 20)
#define BTH_HRST_SRAM4                                      (1 << 20)
#define BTH_HCLK_SRAM5                                      (1 << 21)
#define BTH_HRST_SRAM5                                      (1 << 21)
#define BTH_HCLK_SRAM6                                      (1 << 22)
#define BTH_HRST_SRAM6                                      (1 << 22)
#define BTH_HCLK_AH2H_SYS                                   (1 << 23)
#define BTH_HRST_AH2H_SYS                                   (1 << 23)
#define BTH_HCLK_SEN_ENG0                                   (1 << 24)
#define BTH_HRST_SEN_ENG0                                   (1 << 24)
#define BTH_HCLK_SEN_ENG1                                   (1 << 25)
#define BTH_HRST_SEN_ENG1                                   (1 << 25)
#define BTH_HCLK_SEN_ENG2                                   (1 << 26)
#define BTH_HRST_SEN_ENG2                                   (1 << 26)
#define BTH_HCLK_SEN_ENG3                                   (1 << 27)
#define BTH_HRST_SEN_ENG3                                   (1 << 27)
#define BTH_HCLK_SPI_SLV                                    (1 << 28)
#define BTH_HRST_SPI_SLV                                    (1 << 28)
#define BTH_HCLK_AH2H_AON                                   (1 << 29)
#define BTH_HRST_AH2H_AON                                   (1 << 29)
#define BTH_HCLK_CORDIC                                     (1 << 30)
#define BTH_HRST_CORDIC                                     (1 << 30)
#define BTH_HCLK_I3C0                                       (1 << 31)
#define BTH_HRST_I3C0                                       (1 << 31)

// MCU System AHB Clocks2:
#define BTH_QCLK_BECO0                                      (1 << 0)
#define BTH_QRST_BECO0                                      (1 << 0)
#define BTH_QCLK_BECO1                                      (1 << 1)
#define BTH_QRST_BECO1                                      (1 << 1)
#define BTH_QCLK_WF_TSF                                     (1 << 2)
#define BTH_QRST_WF_TSF                                     (1 << 2)
#define BTH_QCLK_SDMMC                                      (1 << 3)
#define BTH_QRST_SDMMC                                      (1 << 3)
#define BTH_QCLK_DUMP_CPU                                   (1 << 4)
#define BTH_QRST_DUMP_CPU                                   (1 << 4)
#define BTH_QCLK_SRAM7                                      (1 << 5)
#define BTH_QRST_SRAM7                                      (1 << 5)
#define BTH_QCLK_SRAM8                                      (1 << 6)
#define BTH_QRST_SRAM8                                      (1 << 6)
#define BTH_QCLK_CACHE_BRIDGE                               (1 << 7)
#define BTH_QRST_CACHE_BRIDGE                               (1 << 7)
#define BTH_QCLK_BUS_BRIDGE                                 (1 << 8)
#define BTH_QRST_BUS_BRIDGE                                 (1 << 8)

// MCU System APB Clocks:
#define BTH_PCLK_CMU                                        (1 << 0)
#define BTH_PRST_CMU                                        (1 << 0)
#define BTH_PCLK_WDT                                        (1 << 1)
#define BTH_PRST_WDT                                        (1 << 1)
#define BTH_PCLK_TIMER0                                     (1 << 2)
#define BTH_PRST_TIMER0                                     (1 << 2)
#define BTH_PCLK_TIMER1                                     (1 << 3)
#define BTH_PRST_TIMER1                                     (1 << 3)
#define BTH_PCLK_TIMER2                                     (1 << 4)
#define BTH_PRST_TIMER2                                     (1 << 4)
#define BTH_PCLK_TIMER3                                     (1 << 5)
#define BTH_PRST_TIMER3                                     (1 << 5)
#define BTH_PCLK_I2C0                                       (1 << 6)
#define BTH_PRST_I2C0                                       (1 << 6)
#define BTH_PCLK_I2C1                                       (1 << 7)
#define BTH_PRST_I2C1                                       (1 << 7)
#define BTH_PCLK_I2C2                                       (1 << 8)
#define BTH_PRST_I2C2                                       (1 << 8)
#define BTH_PCLK_SPI_ITN                                    (1 << 9)
#define BTH_PRST_SPI_ITN                                    (1 << 9)
#define BTH_PCLK_I2C3                                       (1 << 10)
#define BTH_PRST_I2C3                                       (1 << 10)
#define BTH_PCLK_UART0                                      (1 << 11)
#define BTH_PRST_UART0                                      (1 << 11)
#define BTH_PCLK_UART1                                      (1 << 12)
#define BTH_PRST_UART1                                      (1 << 12)
#define BTH_PCLK_I2C4                                       (1 << 13)
#define BTH_PRST_I2C4                                       (1 << 13)
#define BTH_PCLK_PCM                                        (1 << 14)
#define BTH_PRST_PCM                                        (1 << 14)
#define BTH_PCLK_I2S0                                       (1 << 15)
#define BTH_PRST_I2S0                                       (1 << 15)
#define BTH_PCLK_SPI0                                       (1 << 16)
#define BTH_PRST_SPI0                                       (1 << 16)
#define BTH_PCLK_SPI1                                       (1 << 17)
#define BTH_PRST_SPI1                                       (1 << 17)
#define BTH_PCLK_RSV0                                       (1 << 18)
#define BTH_PRST_RSV0                                       (1 << 18)
#define BTH_PCLK_RSV1                                       (1 << 19)
#define BTH_PRST_RSV1                                       (1 << 19)
#define BTH_PCLK_TZC                                        (1 << 20)
#define BTH_PRST_TZC                                        (1 << 20)
#define BTH_PCLK_RSV2                                       (1 << 21)
#define BTH_PRST_RSV2                                       (1 << 21)
#define BTH_PCLK_UART2                                      (1 << 22)
#define BTH_PRST_UART2                                      (1 << 22)
#define BTH_PCLK_PWM0                                       (1 << 23)
#define BTH_PRST_PWM0                                       (1 << 23)
#define BTH_PCLK_LM0                                        (1 << 24)
#define BTH_PRST_LM0                                        (1 << 24)
#define BTH_PCLK_WDT1                                       (1 << 25)
#define BTH_PRST_WDT1                                       (1 << 25)
#define BTH_PCLK_I2S1                                       (1 << 26)
#define BTH_PRST_I2S1                                       (1 << 26)
#define BTH_PCLK_SPDIF0                                     (1 << 27)
#define BTH_PRST_SPDIF0                                     (1 << 27)

// MCU System Other Clocks:
#define BTH_OCLK_SLEEP                                      (1 << 0)
#define BTH_ORST_SLEEP                                      (1 << 0)
#define BTH_OCLK_FLASH1                                     (1 << 1)
#define BTH_ORST_FLASH1                                     (1 << 1)
#define BTH_OCLK_WDT                                        (1 << 2)
#define BTH_ORST_WDT                                        (1 << 2)
#define BTH_OCLK_TIMER0                                     (1 << 3)
#define BTH_ORST_TIMER0                                     (1 << 3)
#define BTH_OCLK_TIMER1                                     (1 << 4)
#define BTH_ORST_TIMER1                                     (1 << 4)
#define BTH_OCLK_TIMER2                                     (1 << 5)
#define BTH_ORST_TIMER2                                     (1 << 5)
#define BTH_OCLK_TIMER3                                     (1 << 6)
#define BTH_ORST_TIMER3                                     (1 << 6)
#define BTH_OCLK_I2C0                                       (1 << 7)
#define BTH_ORST_I2C0                                       (1 << 7)
#define BTH_OCLK_I2C1                                       (1 << 8)
#define BTH_ORST_I2C1                                       (1 << 8)
#define BTH_OCLK_I2C2                                       (1 << 9)
#define BTH_ORST_I2C2                                       (1 << 9)
#define BTH_OCLK_SPI_ITN                                    (1 << 10)
#define BTH_ORST_SPI_ITN                                    (1 << 10)
#define BTH_OCLK_I2C3                                       (1 << 11)
#define BTH_ORST_I2C3                                       (1 << 11)
#define BTH_OCLK_UART0                                      (1 << 12)
#define BTH_ORST_UART0                                      (1 << 12)
#define BTH_OCLK_UART1                                      (1 << 13)
#define BTH_ORST_UART1                                      (1 << 13)
#define BTH_OCLK_I2C4                                       (1 << 14)
#define BTH_ORST_I2C4                                       (1 << 14)
#define BTH_OCLK_PCM                                        (1 << 15)
#define BTH_ORST_PCM                                        (1 << 15)
#define BTH_OCLK_I2S0                                       (1 << 16)
#define BTH_ORST_I2S0                                       (1 << 16)
#define BTH_OCLK_SPI0                                       (1 << 17)
#define BTH_ORST_SPI0                                       (1 << 17)
#define BTH_OCLK_SPI1                                       (1 << 18)
#define BTH_ORST_SPI1                                       (1 << 18)
#define BTH_OCLK_UART2                                      (1 << 19)
#define BTH_ORST_UART2                                      (1 << 19)
#define BTH_OCLK_PWM0                                       (1 << 20)
#define BTH_ORST_PWM0                                       (1 << 20)
#define BTH_OCLK_PWM1                                       (1 << 21)
#define BTH_ORST_PWM1                                       (1 << 21)
#define BTH_OCLK_PWM2                                       (1 << 22)
#define BTH_ORST_PWM2                                       (1 << 22)
#define BTH_OCLK_PWM3                                       (1 << 23)
#define BTH_ORST_PWM3                                       (1 << 23)
#define BTH_OCLK_WDT1                                       (1 << 24)
#define BTH_ORST_WDT1                                       (1 << 24)
#define BTH_OCLK_I2S1                                       (1 << 25)
#define BTH_ORST_I2S1                                       (1 << 25)
#define BTH_OCLK_SPDIF0                                     (1 << 26)
#define BTH_ORST_SPDIF0                                     (1 << 26)
#define BTH_OCLK_CAL32K                                     (1 << 27)
#define BTH_ORST_CAL32K                                     (1 << 27)
#define BTH_OCLK_CAL26M                                     (1 << 28)
#define BTH_ORST_CAL26M                                     (1 << 28)
#define BTH_OCLK_I3C0                                       (1 << 29)
#define BTH_ORST_I3C0                                       (1 << 29)
#define BTH_OCLK_WF_TSF                                     (1 << 30)
#define BTH_ORST_WF_TSF                                     (1 << 30)
#define BTH_OCLK_SDMMC                                      (1 << 31)
#define BTH_ORST_SDMMC                                      (1 << 31)

#endif
