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
#ifndef __REG_AONCMU_BEST1505_H__
#define __REG_AONCMU_BEST1505_H__

#include "plat_types.h"

struct AONCMU_T {
    __I  uint32_t CHIP_ID;          // 0x00
    __IO uint32_t TOP_CLK_ENABLE;   // 0x04
    __IO uint32_t TOP_CLK_DISABLE;  // 0x08
    __IO uint32_t RESET_PULSE;      // 0x0C
    __IO uint32_t RESET_SET;        // 0x10
    __IO uint32_t RESET_CLR;        // 0x14
    __IO uint32_t CLK_SELECT;       // 0x18
    __IO uint32_t CLK_OUT;          // 0x1C
    __IO uint32_t WRITE_UNLOCK;     // 0x20
    __IO uint32_t MEMSC[4];         // 0x24
    __I  uint32_t MEMSC_STATUS;     // 0x34
    __IO uint32_t BOOTMODE;         // 0x38
    __IO uint32_t RESERVED_03C;     // 0x3C
    __IO uint32_t MOD_CLK_ENABLE;   // 0x40
    __IO uint32_t MOD_CLK_DISABLE;  // 0x44
    __IO uint32_t MOD_CLK_MODE;     // 0x48
    __IO uint32_t AON_CLK;          // 0x4C
    __IO uint32_t TIMER0_CLK;       // 0x50
    __IO uint32_t FLASH_SO;         // 0x54
    __IO uint32_t TIMER_OSC_MCU;    // 0x58
    __IO uint32_t RAM_CFG;          // 0x5C
    __IO uint32_t TIMER1_CLK;       // 0x60
    __IO uint32_t MCU_PWR_MODE;     // 0x64
    __IO uint32_t RAM_LP_TIMER;     // 0x68
    __IO uint32_t SLEEP_TIMER_OSC;  // 0x6C
    __IO uint32_t MASK_GPIO_WKUP_RC0; // 0x70
    __IO uint32_t MASK_GPIO_WKUP_RC1;// 0x74
    __IO uint32_t MCU_VTOR;         // 0x78
    __IO uint32_t SE_WLOCK;         // 0x7C
    __IO uint32_t SE_RLOCK;         // 0x80
    __IO uint32_t PD_STAB_TIMER;    // 0x84
    __IO uint32_t RAM2_CFG0;        // 0x88
    __IO uint32_t RAM2_CFG1;        // 0x8C
    __IO uint32_t RAM3_CFG0;        // 0x90
    __IO uint32_t RAM3_CFG1;        // 0x94
    __IO uint32_t RAM_CFG_SEL;      // 0x98
    __IO uint32_t BTPHY_CFG;        // 0x9C
    __IO uint32_t TOP_CLK1_ENABLE;  // 0xA0
    __IO uint32_t TOP_CLK1_DISABLE; // 0xA4
    __IO uint32_t MCU_STROE_INFO;   // 0xA8
    __IO uint32_t HWRST_DGB;        // 0xAC
    __IO uint32_t RAM4_CFG;         // 0xB0
    __IO uint32_t BT_RAM_CFG;       // 0xB4
    __IO uint32_t TIMER_OSC_BTC;    // 0xB8
    __IO uint32_t CODEC_RAM_CFG;    // 0xBC
    __IO uint32_t REG_RAM_CFG;      // 0xC0
    __IO uint32_t GBL_RESET_PULSE;  // 0xC4
    __IO uint32_t GBL_RESET_SET;    // 0xC8
    __IO uint32_t GBL_RESET_CLR;    // 0xCC
    __IO uint32_t FLASH_IODRV;      // 0xD0
    __IO uint32_t ORESET_PULSE;     // 0xD4
    __IO uint32_t ORESET_SET;       // 0xD8
    __IO uint32_t ORESET_CLR;       // 0xDC
    __IO uint32_t OCLK_ENABLE;      // 0xE0
    __IO uint32_t OCLK_DISABLE;     // 0xE4
    __IO uint32_t OCLK_MODE;        // 0xE8
    __IO uint32_t RESERVED_0EC;     // 0xEC
    __IO uint32_t WAKEUP_PC;        // 0xF0
    __IO uint32_t DEBUG_RES;        // 0xF4
    __IO uint32_t SW_INFO;          // 0xF8
    __IO uint32_t CHIP_FEATURE;     // 0xFC
    __IO uint32_t WAKEUP_FAST_INTR_MAK0;// 0x100
    __IO uint32_t WAKEUP_FAST_INTR_MAK1;// 0x104
    __IO uint32_t WAKEUP_FAST_INTR_MAK2;// 0x108
    __IO uint32_t FREE_TIMER;       // 0x10C
    __IO uint32_t CP_VTOR;          // 0x110
    __IO uint32_t BTC_VTOR;         // 0x114
    __IO uint32_t BT_RAM_CFG1;      // 0x118
    __IO uint32_t PSRAM_CFG;        // 0x11C
    __IO uint32_t BTAON_TW_SEL;     // 0x120
    __IO uint32_t TWEXT;            // 0x124
    __IO uint32_t DEEPSLTIME;       // 0x128
    __IO uint32_t M33C2_VTOR;       // 0x12c
    __IO uint32_t SW_REG[8];        // 0x130
    __IO uint32_t XTAL_READY_RFANA; // 0x150
    __IO uint32_t SPI_SLV_MONI;     // 0x154
    __IO uint32_t OSCX8_CFG;        // 0x158
    __IO uint32_t WINTR;            // 0x15C
    __IO uint32_t VOL_ARB;          // 0x160
    __IO uint32_t GPIO_LVL_WKUP_RC0;// 0x164
    __IO uint32_t GPIO_LVL_WKUP_RC1;// 0x168
};

// reg_000
#define AON_CMU_CHIP_ID(n)                                  (((n) & 0xFFFFFF) << 0)
#define AON_CMU_CHIP_ID_MASK                                (0xFFFFFF << 0)
#define AON_CMU_CHIP_ID_SHIFT                               (0)
#define AON_CMU_REVISION_ID(n)                              (((n) & 0xFF) << 24)
#define AON_CMU_REVISION_ID_MASK                            (0xFF << 24)
#define AON_CMU_REVISION_ID_SHIFT                           (24)

// reg_004
#define AON_CMU_EN_CLK_TOP_PLLBB_ENABLE                     (1 << 0)
#define AON_CMU_EN_CLK_TOP_PLLAUD_ENABLE                    (1 << 1)
#define AON_CMU_EN_CLK_TOP_OSCX2_ENABLE                     (1 << 2)
#define AON_CMU_EN_CLK_TOP_OSC_ENABLE                       (1 << 3)
#define AON_CMU_EN_CLK_TOP_JTAG_ENABLE                      (1 << 4)
#define AON_CMU_SEL_AON_SLOW_CLK_ENABLE                     (1 << 5)
#define AON_CMU_EN_CLK_32K_CODEC_ENABLE                     (1 << 6)
#define AON_CMU_EN_CLK_32K_MCU_ENABLE                       (1 << 7)
#define AON_CMU_EN_CLK_32K_BT_ENABLE                        (1 << 8)
#define AON_CMU_EN_CLK_DCDC0_ENABLE                         (1 << 9)
#define AON_CMU_EN_CLK_TOP_PLLDSI_ENABLE                    (1 << 10)
#define AON_CMU_EN_CLK_TOP_PLLUSB_ENABLE                    (1 << 11)
#define AON_CMU_SEL_MCU_RCXM_ENABLE                         (1 << 12)
#define AON_CMU_SEL_RC6M_ENABLE                             (1 << 13)
#define AON_CMU_PU_PLLBB_ENABLE                             (1 << 14)
#define AON_CMU_PU_PLLUSB_ENABLE                            (1 << 15)
#define AON_CMU_PU_PLLAUD_ENABLE                            (1 << 16)
#define AON_CMU_PU_OSC_ENABLE                               (1 << 17)
#define AON_CMU_EN_CLK_TOP_OSCX4_ENABLE                     (1 << 18)
#define AON_CMU_EN_BT_CLK_SYS_ENABLE                        (1 << 19)
#define AON_CMU_PU_RC_ENABLE                                (1 << 20)
#define AON_CMU_SEL_CLK_OSC_MCU_ENABLE                      (1 << 21)
#define AON_CMU_EN_RCX8_ENABLE                              (1 << 22)
#define AON_CMU_SEL_CLK_OSC_CDC_ENABLE                      (1 << 23)
#define AON_CMU_SEL_CLK_OSC_BTC_ENABLE                      (1 << 24)
#define AON_CMU_SEL_CLK_OSC_PRE_ENABLE                      (1 << 25)
#define AON_CMU_EN_CLK_DCDC1_ENABLE                         (1 << 26)
#define AON_CMU_EN_CLK_DCDC2_ENABLE                         (1 << 27)
#define AON_CMU_EN_CLK_OSC_ENABLE                           (1 << 28)
#define AON_CMU_EN_RC_ENABLE                                (1 << 29)
#define AON_CMU_EN_RCX2_ENABLE                              (1 << 30)
#define AON_CMU_EN_RCX4_ENABLE                              (1 << 31)

// reg_008
#define AON_CMU_EN_CLK_TOP_PLLBB_DISABLE                    (1 << 0)
#define AON_CMU_EN_CLK_TOP_PLLAUD_DISABLE                   (1 << 1)
#define AON_CMU_EN_CLK_TOP_OSCX2_DISABLE                    (1 << 2)
#define AON_CMU_EN_CLK_TOP_OSC_DISABLE                      (1 << 3)
#define AON_CMU_EN_CLK_TOP_JTAG_DISABLE                     (1 << 4)
#define AON_CMU_SEL_AON_SLOW_CLK_DISABLE                    (1 << 5)
#define AON_CMU_EN_CLK_32K_CODEC_DISABLE                    (1 << 6)
#define AON_CMU_EN_CLK_32K_MCU_DISABLE                      (1 << 7)
#define AON_CMU_EN_CLK_32K_BT_DISABLE                       (1 << 8)
#define AON_CMU_EN_CLK_DCDC0_DISABLE                        (1 << 9)
#define AON_CMU_EN_CLK_TOP_PLLDSI_DISABLE                   (1 << 10)
#define AON_CMU_EN_CLK_TOP_PLLUSB_DISABLE                   (1 << 11)
#define AON_CMU_SEL_MCU_RCXM_DISABLE                        (1 << 12)
#define AON_CMU_SEL_RC6M_DISABLE                            (1 << 13)
#define AON_CMU_PU_PLLBB_DISABLE                            (1 << 14)
#define AON_CMU_PU_PLLUSB_DISABLE                           (1 << 15)
#define AON_CMU_PU_PLLAUD_DISABLE                           (1 << 16)
#define AON_CMU_PU_OSC_DISABLE                              (1 << 17)
#define AON_CMU_EN_CLK_TOP_OSCX4_DISABLE                    (1 << 18)
#define AON_CMU_EN_BT_CLK_SYS_DISABLE                       (1 << 19)
#define AON_CMU_PU_RC_DISABLE                               (1 << 20)
#define AON_CMU_SEL_CLK_OSC_MCU_DISABLE                     (1 << 21)
#define AON_CMU_EN_RCX8_DISABLE                             (1 << 22)
#define AON_CMU_SEL_CLK_OSC_CDC_DISABLE                     (1 << 23)
#define AON_CMU_SEL_CLK_OSC_BTC_DISABLE                     (1 << 24)
#define AON_CMU_SEL_CLK_OSC_PRE_DISABLE                     (1 << 25)
#define AON_CMU_EN_CLK_DCDC1_DISABLE                        (1 << 26)
#define AON_CMU_EN_CLK_DCDC2_DISABLE                        (1 << 27)
#define AON_CMU_EN_CLK_OSC_DISABLE                          (1 << 28)
#define AON_CMU_EN_RC_DISABLE                               (1 << 29)
#define AON_CMU_EN_RCX2_DISABLE                             (1 << 30)
#define AON_CMU_EN_RCX4_DISABLE                             (1 << 31)

#define AON_ARST_NUM                                        21
#define AON_ORST_NUM                                        19
#define AON_ACLK_NUM                                        AON_ARST_NUM
#define AON_OCLK_NUM                                        AON_ORST_NUM

// reg_00c
#define AON_CMU_ARESETN_PULSE(n)                            (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_ARESETN_PULSE_MASK                          (0xFFFFFFFF << 0)
#define AON_CMU_ARESETN_PULSE_SHIFT                         (0)

// reg_010
#define AON_CMU_ARESETN_SET(n)                              (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_ARESETN_SET_MASK                            (0xFFFFFFFF << 0)
#define AON_CMU_ARESETN_SET_SHIFT                           (0)

// reg_014
#define AON_CMU_ARESETN_CLR(n)                              (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_ARESETN_CLR_MASK                            (0xFFFFFFFF << 0)
#define AON_CMU_ARESETN_CLR_SHIFT                           (0)

// reg_018
#define AON_CMU_HOLE(n)                                     (((n) & 0x1F) << 0)
#define AON_CMU_HOLE_MASK                                   (0x1F << 0)
#define AON_CMU_HOLE_SHIFT                                  (0)
#define AON_CMU_EN_RCOSC_DIV2                               (1 << 5)
#define AON_CMU_LPU_AUTO_SWITCH26                           (1 << 6)
#define AON_CMU_EN_MCU_WDG_RESET                            (1 << 7)
#define AON_CMU_TIMER_WT24(n)                               (((n) & 0x3FFF) << 8)
#define AON_CMU_TIMER_WT24_MASK                             (0x3FFF << 8)
#define AON_CMU_TIMER_WT24_SHIFT                            (8)
#define AON_CMU_TIMER_WT24_EN                               (1 << 22)
#define AON_CMU_OSC_READY_MODE                              (1 << 23)
#define AON_CMU_SEL_PU_OSC_READY_ANA                        (1 << 24)
#define AON_CMU_EN_SENS_WDG_RESET                           (1 << 25)
#define AON_CMU_OSC_READY_BYPASS_SYNC                       (1 << 26)
#define AON_CMU_SEL_SLOW_SYS_BYPASS                         (1 << 27)
#define AON_CMU_EN_OSC_READY_MODE                           (1 << 28)
#define AON_CMU_SEL_X4_RC                                   (1 << 29)
#define AON_CMU_EN_BT_WDG_RESET                             (1 << 30)
#define AON_CMU_BT_TIMER_WT26_EN                            (1 << 31)

// reg_01c
#define AON_CMU_EN_CLK_OUT                                  (1 << 0)
#define AON_CMU_SEL_CLK_OUT(n)                              (((n) & 0x7) << 1)
#define AON_CMU_SEL_CLK_OUT_MASK                            (0x7 << 1)
#define AON_CMU_SEL_CLK_OUT_SHIFT                           (1)
#define AON_CMU_CFG_CLK_OUT(n)                              (((n) & 0xF) << 4)
#define AON_CMU_CFG_CLK_OUT_MASK                            (0xF << 4)
#define AON_CMU_CFG_CLK_OUT_SHIFT                           (4)
#define AON_CMU_CFG_DIV_DCDC(n)                             (((n) & 0xF) << 8)
#define AON_CMU_CFG_DIV_DCDC_MASK                           (0xF << 8)
#define AON_CMU_CFG_DIV_DCDC_SHIFT                          (8)
#define AON_CMU_BYPASS_DIV_DCDC                             (1 << 12)
#define AON_CMU_CLK_DCDC_DRV(n)                             (((n) & 0x3) << 13)
#define AON_CMU_CLK_DCDC_DRV_MASK                           (0x3 << 13)
#define AON_CMU_CLK_DCDC_DRV_SHIFT                          (13)
#define AON_CMU_SEL_32K_TIMER(n)                            (((n) & 0x3) << 15)
#define AON_CMU_SEL_32K_TIMER_MASK                          (0x3 << 15)
#define AON_CMU_SEL_32K_TIMER_SHIFT                         (15)
#define AON_CMU_SEL_32K_WDT                                 (1 << 17)
#define AON_CMU_SEL_TIMER_FAST(n)                           (((n) & 0x3) << 18)
#define AON_CMU_SEL_TIMER_FAST_MASK                         (0x3 << 18)
#define AON_CMU_SEL_TIMER_FAST_SHIFT                        (18)
#define AON_CMU_CFG_TIMER_FAST(n)                           (((n) & 0x3) << 20)
#define AON_CMU_CFG_TIMER_FAST_MASK                         (0x3 << 20)
#define AON_CMU_CFG_TIMER_FAST_SHIFT                        (20)
#define AON_CMU_SEL_HCLK_OSC_AON                            (1 << 22)
#define AON_CMU_SEL_CODEC_HCLK_SENS_AON                     (1 << 23)
#define AON_CMU_CFG_DIV_PLLBB(n)                            (((n) & 0x3) << 24)
#define AON_CMU_CFG_DIV_PLLBB_MASK                          (0x3 << 24)
#define AON_CMU_CFG_DIV_PLLBB_SHIFT                         (24)
#define AON_CMU_SEL_PLLBB_BYPASS                            (1 << 26)
#define AON_CMU_SEL_RC_PLLBB                                (1 << 27)
#define AON_CMU_OSC_READY_MODE_BT                           (1 << 28)
#define AON_CMU_TIMER_WT24_EN_BT                            (1 << 29)
#define AON_CMU_REG_NEW_WKUP_MODE                           (1 << 30)
#define AON_CMU_SEL_OSC_PLLBB                               (1 << 31)

// reg_020
#define AON_CMU_WRITE_UNLOCK_H                              (1 << 0)
#define AON_CMU_WRITE_UNLOCK_STATUS                         (1 << 1)

// reg_024
#define AON_CMU_MEMSC0                                      (1 << 0)

// reg_028
#define AON_CMU_MEMSC1                                      (1 << 0)

// reg_02c
#define AON_CMU_MEMSC2                                      (1 << 0)

// reg_030
#define AON_CMU_MEMSC3                                      (1 << 0)

// reg_034
#define AON_CMU_MEMSC_STATUS0                               (1 << 0)
#define AON_CMU_MEMSC_STATUS1                               (1 << 1)
#define AON_CMU_MEMSC_STATUS2                               (1 << 2)
#define AON_CMU_MEMSC_STATUS3                               (1 << 3)

// reg_038
#define AON_CMU_WATCHDOG_RESET                              (1 << 0)
#define AON_CMU_SOFT_GLOBLE_RESET                           (1 << 1)
#define AON_CMU_RTC_INTR_H                                  (1 << 2)
#define AON_CMU_CHG_INTR_H                                  (1 << 3)
#define AON_CMU_SOFT_BOOT_MODE(n)                           (((n) & 0xFFFFFFF) << 4)
#define AON_CMU_SOFT_BOOT_MODE_MASK                         (0xFFFFFFF << 4)
#define AON_CMU_SOFT_BOOT_MODE_SHIFT                        (4)

// reg_03c
#define AON_CMU_SRAM0_BLK_RET_AUTO(n)                       (((n) & 0x3) << 1)
#define AON_CMU_SRAM0_BLK_RET_AUTO_MASK                     (0x3 << 1)
#define AON_CMU_SRAM0_BLK_RET_AUTO_SHIFT                    (1)
#define AON_CMU_SRAM1_BLK_RET_AUTO(n)                       (((n) & 0x3) << 3)
#define AON_CMU_SRAM1_BLK_RET_AUTO_MASK                     (0x3 << 3)
#define AON_CMU_SRAM1_BLK_RET_AUTO_SHIFT                    (3)
#define AON_CMU_SRAM2_BLK_RET_AUTO(n)                       (((n) & 0x3) << 5)
#define AON_CMU_SRAM2_BLK_RET_AUTO_MASK                     (0x3 << 5)
#define AON_CMU_SRAM2_BLK_RET_AUTO_SHIFT                    (5)
#define AON_CMU_SRAM3_BLK_RET_AUTO(n)                       (((n) & 0x3) << 7)
#define AON_CMU_SRAM3_BLK_RET_AUTO_MASK                     (0x3 << 7)
#define AON_CMU_SRAM3_BLK_RET_AUTO_SHIFT                    (7)
#define AON_CMU_SRAM4_BLK_RET_AUTO(n)                       (((n) & 0x3) << 9)
#define AON_CMU_SRAM4_BLK_RET_AUTO_MASK                     (0x3 << 9)
#define AON_CMU_SRAM4_BLK_RET_AUTO_SHIFT                    (9)
#define AON_CMU_SRAM5_BLK_RET_AUTO(n)                       (((n) & 0x3) << 11)
#define AON_CMU_SRAM5_BLK_RET_AUTO_MASK                     (0x3 << 11)
#define AON_CMU_SRAM5_BLK_RET_AUTO_SHIFT                    (11)
#define AON_CMU_SRAM6_BLK_RET_AUTO(n)                       (((n) & 0x3) << 13)
#define AON_CMU_SRAM6_BLK_RET_AUTO_MASK                     (0x3 << 13)
#define AON_CMU_SRAM6_BLK_RET_AUTO_SHIFT                    (13)
#define AON_CMU_SRAM7_BLK_RET_AUTO_1                        (1 << 15)
#define AON_CMU_RESERVED_CODEC_DMA_SEL(n)                   (((n) & 0x7) << 16)
#define AON_CMU_RESERVED_CODEC_DMA_SEL_MASK                 (0x7 << 16)
#define AON_CMU_RESERVED_CODEC_DMA_SEL_SHIFT                (16)
#define AON_CMU_SRAM7_BLK_RET_AUTO_2                        (1 << 19)
#define AON_CMU_SRAM8_BLK_RET_AUTO(n)                       (((n) & 0x3) << 20)
#define AON_CMU_SRAM8_BLK_RET_AUTO_MASK                     (0x3 << 20)
#define AON_CMU_SRAM8_BLK_RET_AUTO_SHIFT                    (20)
#define AON_CMU_SENS_SRAM_BLK_RET_AUTO                      (1 << 23)
#define AON_CMU_SRAM_AUTO_EN_MODES_24                       (1 << 24)
#define AON_CMU_SRAM_AUTO_EN_MODES_25                       (1 << 25)
#define AON_CMU_SRAM_AUTO_EN_MODES(n)                       (((n) & 0xF) << 28)
#define AON_CMU_SRAM_AUTO_EN_MODES_MASK                     (0xF << 28)
#define AON_CMU_SRAM_AUTO_EN_MODES_SHIFT                    (28)

// reg_040
#define AON_CMU_MANUAL_ACLK_ENABLE(n)                       (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MANUAL_ACLK_ENABLE_MASK                     (0xFFFFFFFF << 0)
#define AON_CMU_MANUAL_ACLK_ENABLE_SHIFT                    (0)

// reg_044
#define AON_CMU_MANUAL_ACLK_DISABLE(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MANUAL_ACLK_DISABLE_MASK                    (0xFFFFFFFF << 0)
#define AON_CMU_MANUAL_ACLK_DISABLE_SHIFT                   (0)

// reg_048
#define AON_CMU_MODE_ACLK(n)                                (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MODE_ACLK_MASK                              (0xFFFFFFFF << 0)
#define AON_CMU_MODE_ACLK_SHIFT                             (0)

// reg_04c
#define AON_CMU_SEL_CLK_OSC                                 (1 << 0)
#define AON_CMU_BYPASS_LOCK_PLLUSB                          (1 << 1)
#define AON_CMU_BYPASS_LOCK_PLLBB                           (1 << 2)
#define AON_CMU_BYPASS_LOCK_PLLAUD                          (1 << 3)
#define AON_CMU_POL_SPI_CS(n)                               (((n) & 0x7) << 4)
#define AON_CMU_POL_SPI_CS_MASK                             (0x7 << 4)
#define AON_CMU_POL_SPI_CS_SHIFT                            (4)
#define AON_CMU_CFG_SPI_ARB(n)                              (((n) & 0x7) << 7)
#define AON_CMU_CFG_SPI_ARB_MASK                            (0x7 << 7)
#define AON_CMU_CFG_SPI_ARB_SHIFT                           (7)
#define AON_CMU_PU_FLASH_IO                                 (1 << 10)
#define AON_CMU_POR_SLEEP_MODE                              (1 << 11)
#define AON_CMU_LOCK_PLLBB                                  (1 << 12)
#define AON_CMU_LOCK_PLLUSB                                 (1 << 13)
#define AON_CMU_LOCK_PLLAUD                                 (1 << 14)
#define AON_CMU_LOCK_PLLDSI                                 (1 << 15)
#define AON_CMU_SEL_CODEC_DMA_SENS                          (1 << 16)
#define AON_CMU_SEL_BT_PCM_SENS                             (1 << 17)
#define AON_CMU_BYPASS_LOCK_PLLDSI                          (1 << 18)
#define AON_CMU_PU_FLASH1_IO                                (1 << 19)
#define AON_CMU_SEL_I2S_MCLK(n)                             (((n) & 0x3) << 20)
#define AON_CMU_SEL_I2S_MCLK_MASK                           (0x3 << 20)
#define AON_CMU_SEL_I2S_MCLK_SHIFT                          (20)
#define AON_CMU_EN_I2S_MCLK                                 (1 << 22)
#define AON_CMU_EN_CLK_SPI_ARB                              (1 << 23)
#define AON_CMU_SEL_PDM_CLKOUT0_SENS                        (1 << 24)
#define AON_CMU_SEL_PDM_CLKOUT1_SENS                        (1 << 25)
#define AON_CMU_OSC_READY_AON_SYNC                          (1 << 26)
#define AON_CMU_SEL_CLK_OSC_2                               (1 << 27)
#define AON_CMU_SEL_CLK_OSC_4                               (1 << 28)
#define AON_CMU_BT_OSC_AUTOSW                               (1 << 29)

// reg_050
#define AON_CMU_CFG_DIV_TIMER00(n)                          (((n) & 0xFFFF) << 0)
#define AON_CMU_CFG_DIV_TIMER00_MASK                        (0xFFFF << 0)
#define AON_CMU_CFG_DIV_TIMER00_SHIFT                       (0)
#define AON_CMU_CFG_DIV_TIMER01(n)                          (((n) & 0xFFFF) << 16)
#define AON_CMU_CFG_DIV_TIMER01_MASK                        (0xFFFF << 16)
#define AON_CMU_CFG_DIV_TIMER01_SHIFT                       (16)

// reg_054
#define AON_CMU_REG_FLASH0_SO_DR                            (1 << 0)
#define AON_CMU_REG_FLASH1_SO_DR                            (1 << 1)
#define AON_CMU_REG_FLASH0_SO(n)                            (((n) & 0xFF) << 2)
#define AON_CMU_REG_FLASH0_SO_MASK                          (0xFF << 2)
#define AON_CMU_REG_FLASH0_SO_SHIFT                         (2)
#define AON_CMU_REG_FLASH1_SO(n)                            (((n) & 0xF) << 10)
#define AON_CMU_REG_FLASH1_SO_MASK                          (0xF << 10)
#define AON_CMU_REG_FLASH1_SO_SHIFT                         (10)

// reg_058
#define AON_CMU_TIMER_WT24_MCU(n)                           (((n) & 0x3FFF) << 0)
#define AON_CMU_TIMER_WT24_MCU_MASK                         (0x3FFF << 0)
#define AON_CMU_TIMER_WT24_MCU_SHIFT                        (0)

// reg_05c
#define AON_CMU_RAM_EMA(n)                                  (((n) & 0x7) << 0)
#define AON_CMU_RAM_EMA_MASK                                (0x7 << 0)
#define AON_CMU_RAM_EMA_SHIFT                               (0)
#define AON_CMU_RAM_EMAW(n)                                 (((n) & 0x3) << 3)
#define AON_CMU_RAM_EMAW_MASK                               (0x3 << 3)
#define AON_CMU_RAM_EMAW_SHIFT                              (3)
#define AON_CMU_RAM_WABL                                    (1 << 5)
#define AON_CMU_RAM_WABLM(n)                                (((n) & 0x7) << 6)
#define AON_CMU_RAM_WABLM_MASK                              (0x7 << 6)
#define AON_CMU_RAM_WABLM_SHIFT                             (6)
#define AON_CMU_RAM_RET1N0(n)                               (((n) & 0x7) << 9)
#define AON_CMU_RAM_RET1N0_MASK                             (0x7 << 9)
#define AON_CMU_RAM_RET1N0_SHIFT                            (9)
#define AON_CMU_RAM_RET2N0(n)                               (((n) & 0x7) << 12)
#define AON_CMU_RAM_RET2N0_MASK                             (0x7 << 12)
#define AON_CMU_RAM_RET2N0_SHIFT                            (12)
#define AON_CMU_RAM_PGEN0(n)                                (((n) & 0x7) << 15)
#define AON_CMU_RAM_PGEN0_MASK                              (0x7 << 15)
#define AON_CMU_RAM_PGEN0_SHIFT                             (15)
#define AON_CMU_RAM_RET1N1(n)                               (((n) & 0x7) << 18)
#define AON_CMU_RAM_RET1N1_MASK                             (0x7 << 18)
#define AON_CMU_RAM_RET1N1_SHIFT                            (18)
#define AON_CMU_RAM_RET2N1(n)                               (((n) & 0x7) << 21)
#define AON_CMU_RAM_RET2N1_MASK                             (0x7 << 21)
#define AON_CMU_RAM_RET2N1_SHIFT                            (21)
#define AON_CMU_RAM_PGEN1(n)                                (((n) & 0x7) << 24)
#define AON_CMU_RAM_PGEN1_MASK                              (0x7 << 24)
#define AON_CMU_RAM_PGEN1_SHIFT                             (24)
#define AON_CMU_RAM_EMAS                                    (1 << 27)
#define AON_CMU_RAM_RAWL                                    (1 << 28)
#define AON_CMU_RAM_RAWLM(n)                                (((n) & 0x3) << 29)
#define AON_CMU_RAM_RAWLM_MASK                              (0x3 << 29)
#define AON_CMU_RAM_RAWLM_SHIFT                             (29)

// reg_060
#define AON_CMU_CFG_DIV_TIMER10(n)                          (((n) & 0xFFFF) << 0)
#define AON_CMU_CFG_DIV_TIMER10_MASK                        (0xFFFF << 0)
#define AON_CMU_CFG_DIV_TIMER10_SHIFT                       (0)
#define AON_CMU_CFG_DIV_TIMER11(n)                          (((n) & 0xFFFF) << 16)
#define AON_CMU_CFG_DIV_TIMER11_MASK                        (0xFFFF << 16)
#define AON_CMU_CFG_DIV_TIMER11_SHIFT                       (16)

// reg_064
#define AON_CMU_POWER_MODE_MCU(n)                           (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_POWER_MODE_MCU_MASK                         (0xFFFFFFFF << 0)
#define AON_CMU_POWER_MODE_MCU_SHIFT                        (0)

// reg_068
#define AON_CMU_TIMER1_MCU_REG(n)                           (((n) & 0xF) << 0)
#define AON_CMU_TIMER1_MCU_REG_MASK                         (0xF << 0)
#define AON_CMU_TIMER1_MCU_REG_SHIFT                        (0)
#define AON_CMU_TIMER2_MCU_REG(n)                           (((n) & 0xF) << 4)
#define AON_CMU_TIMER2_MCU_REG_MASK                         (0xF << 4)
#define AON_CMU_TIMER2_MCU_REG_SHIFT                        (4)
#define AON_CMU_TIMER3_MCU_REG(n)                           (((n) & 0xF) << 8)
#define AON_CMU_TIMER3_MCU_REG_MASK                         (0xF << 8)
#define AON_CMU_TIMER3_MCU_REG_SHIFT                        (8)
#define AON_CMU_PG_AUTO_EN_MCU_REG                          (1 << 12)
#define AON_CMU_POWER_MODE_BT_DR                            (1 << 13)
#define AON_CMU_DEEPSLEEP_MODE_BT_EN_REG                    (1 << 14)
#define AON_CMU_PG_AUTO_EN_BT_REG                           (1 << 15)
#define AON_CMU_PG_AUTO_EN_SENS_REG                         (1 << 16)
#define AON_CMU_USB_EN_RFS                                  (1 << 17)
#define AON_CMU_USB_EN_R15K                                 (1 << 18)
#define AON_CMU_USB_FS_LS_SEL                               (1 << 19)
#define AON_CMU_USB_POL_RX_DP                               (1 << 20)
#define AON_CMU_USB_POL_RX_DM                               (1 << 21)
#define AON_CMU_USB_DEBOUNCE_EN                             (1 << 22)
#define AON_CMU_USB_INSERT_DET_EN                           (1 << 23)
#define AON_CMU_USB_INSERT_INTR_EN                          (1 << 24)
#define AON_CMU_USB_INTR_CLR                                (1 << 25)
#define AON_CMU_USB_NOLS_MODE                               (1 << 26)
#define AON_CMU_CFG_FS_EN_RFS_DR                            (1 << 27)
#define AON_CMU_MEM_SYNC_MODE_MCU                           (1 << 28)
#define AON_CMU_MEM_SYNC_MODE_BT                            (1 << 29)
#define AON_CMU_USB_STAT_RX_DP                              (1 << 30)
#define AON_CMU_USB_STAT_RX_DM                              (1 << 31)

// reg_06c
#define AON_CMU_TIMER_PU_OSC_BT(n)                          (((n) & 0xFF) << 0)
#define AON_CMU_TIMER_PU_OSC_BT_MASK                        (0xFF << 0)
#define AON_CMU_TIMER_PU_OSC_BT_SHIFT                       (0)
#define AON_CMU_TIMER_EN_OSC_BT(n)                          (((n) & 0xFF) << 8)
#define AON_CMU_TIMER_EN_OSC_BT_MASK                        (0xFF << 8)
#define AON_CMU_TIMER_EN_OSC_BT_SHIFT                       (8)
#define AON_CMU_OSCX2_OTHR_ON                               (1 << 16)
#define AON_CMU_OSCX4_OTHR_ON                               (1 << 17)
#define AON_CMU_OSCX4_BTC_ON                                (1 << 18)
#define AON_CMU_OSCX2_PSC_ON                                (1 << 19)
#define AON_CMU_OSCX4_PSC_ON                                (1 << 20)
#define AON_CMU_USB_LS_MODE                                 (1 << 21)
#define AON_CMU_USB_EN_RLS                                  (1 << 22)
#define AON_CMU_USB_RESETB_PHY                              (1 << 23)
#define AON_CMU_USB_LOOP_BACK                               (1 << 24)
#define AON_CMU_USB_RX_PD                                   (1 << 25)
#define AON_CMU_USB_VREF_FSRX_H(n)                          (((n) & 0x7) << 26)
#define AON_CMU_USB_VREF_FSRX_H_MASK                        (0x7 << 26)
#define AON_CMU_USB_VREF_FSRX_H_SHIFT                       (26)
#define AON_CMU_USB_VREF_FSRX_L(n)                          (((n) & 0x7) << 29)
#define AON_CMU_USB_VREF_FSRX_L_MASK                        (0x7 << 29)
#define AON_CMU_USB_VREF_FSRX_L_SHIFT                       (29)

// reg_070
#define AON_CMU_MASK_GPIO_WKUP_RC_0(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MASK_GPIO_WKUP_RC_0_MASK                    (0xFFFFFFFF << 0)
#define AON_CMU_MASK_GPIO_WKUP_RC_0_SHIFT                   (0)

// reg_074
#define AON_CMU_MASK_GPIO_WKUP_RC_1(n)                      (((n) & 0xFFFFFF) << 0)
#define AON_CMU_MASK_GPIO_WKUP_RC_1_MASK                    (0xFFFFFF << 0)
#define AON_CMU_MASK_GPIO_WKUP_RC_1_SHIFT                   (0)
#define AON_CMU_EN_PU_FAST_AON_WKUP                         (1 << 25)
#define AON_CMU_EN_PU_FAST_GPIO                             (1 << 26)
#define AON_CMU_EN_PU_RC2M_AUTO                             (1 << 27)
#define AON_CMU_EN_PU_RC2M_FAST                             (1 << 28)
#define AON_CMU_PU_RC2M_AON                                 (1 << 29)
#define AON_CMU_EN_PU_RC_FAST                               (1 << 30)
#define AON_CMU_EN_PU_OSC_RC                                (1 << 31)

// reg_078
#define AON_CMU_VTOR_CORE0_MCU(n)                           (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_CORE0_MCU_MASK                         (0x1FFFFFF << 7)
#define AON_CMU_VTOR_CORE0_MCU_SHIFT                        (7)

// reg_07c
#define AON_CMU_OTP_WR_LOCK(n)                              (((n) & 0xFFFF) << 0)
#define AON_CMU_OTP_WR_LOCK_MASK                            (0xFFFF << 0)
#define AON_CMU_OTP_WR_LOCK_SHIFT                           (0)
#define AON_CMU_OTP_WR_UNLOCK                               (1 << 31)

// reg_080
#define AON_CMU_OTP_RD_LOCK(n)                              (((n) & 0xFFFF) << 0)
#define AON_CMU_OTP_RD_LOCK_MASK                            (0xFFFF << 0)
#define AON_CMU_OTP_RD_LOCK_SHIFT                           (0)
#define AON_CMU_OTP_RD_UNLOCK                               (1 << 31)

// reg_084
#define AON_CMU_CFG_PD_STAB_TIMER(n)                        (((n) & 0xF) << 0)
#define AON_CMU_CFG_PD_STAB_TIMER_MASK                      (0xF << 0)
#define AON_CMU_CFG_PD_STAB_TIMER_SHIFT                     (0)
#define AON_CMU_SEL_PSC_FAST                                (1 << 4)
#define AON_CMU_SEL_32K_PSC                                 (1 << 5)
#define AON_CMU_CFG_DIV_PSC(n)                              (((n) & 0xFF) << 6)
#define AON_CMU_CFG_DIV_PSC_MASK                            (0xFF << 6)
#define AON_CMU_CFG_DIV_PSC_SHIFT                           (6)
#define AON_CMU_SEL_PU_OSC_PMU(n)                           (((n) & 0x3) << 14)
#define AON_CMU_SEL_PU_OSC_PMU_MASK                         (0x3 << 14)
#define AON_CMU_SEL_PU_OSC_PMU_SHIFT                        (14)
#define AON_CMU_SEL_PU_OSC_PMU1(n)                          (((n) & 0x3) << 16)
#define AON_CMU_SEL_PU_OSC_PMU1_MASK                        (0x3 << 16)
#define AON_CMU_SEL_PU_OSC_PMU1_SHIFT                       (16)
#define AON_CMU_SEL_PU_OSC_DELAY_PMU1(n)                    (((n) & 0x3) << 18)
#define AON_CMU_SEL_PU_OSC_DELAY_PMU1_MASK                  (0x3 << 18)
#define AON_CMU_SEL_PU_OSC_DELAY_PMU1_SHIFT                 (18)
#define AON_CMU_SEL_PU_OSC_RF(n)                            (((n) & 0x3) << 20)
#define AON_CMU_SEL_PU_OSC_RF_MASK                          (0x3 << 20)
#define AON_CMU_SEL_PU_OSC_RF_SHIFT                         (20)
#define AON_CMU_SEL_PU_OSC_DPA(n)                           (((n) & 0x3) << 22)
#define AON_CMU_SEL_PU_OSC_DPA_MASK                         (0x3 << 22)
#define AON_CMU_SEL_PU_OSC_DPA_SHIFT                        (22)
#define AON_CMU_OSC_MCU_ON                                  (1 << 24)
#define AON_CMU_OSC_SENS_ON                                 (1 << 25)
#define AON_CMU_OSC_OTHR_ON                                 (1 << 26)
#define AON_CMU_OSC_BTC_ON                                  (1 << 27)
#define AON_CMU_OSC_PSC_ON                                  (1 << 28)
#define AON_CMU_SEL_RCX8_BYP                                (1 << 29)
#define AON_CMU_SEL_RCX4_BYP                                (1 << 30)
#define AON_CMU_SEL_PLLI2S_BYP                              (1 << 31)

// reg_088
#define AON_CMU_RAM2_RET1N0(n)                              (((n) & 0x3FF) << 0)
#define AON_CMU_RAM2_RET1N0_MASK                            (0x3FF << 0)
#define AON_CMU_RAM2_RET1N0_SHIFT                           (0)
#define AON_CMU_RAM2_RET2N0(n)                              (((n) & 0x3FF) << 10)
#define AON_CMU_RAM2_RET2N0_MASK                            (0x3FF << 10)
#define AON_CMU_RAM2_RET2N0_SHIFT                           (10)
#define AON_CMU_RAM2_PGEN0(n)                               (((n) & 0x3FF) << 20)
#define AON_CMU_RAM2_PGEN0_MASK                             (0x3FF << 20)
#define AON_CMU_RAM2_PGEN0_SHIFT                            (20)

// reg_08c
#define AON_CMU_RAM2_RET1N1(n)                              (((n) & 0x3FF) << 0)
#define AON_CMU_RAM2_RET1N1_MASK                            (0x3FF << 0)
#define AON_CMU_RAM2_RET1N1_SHIFT                           (0)
#define AON_CMU_RAM2_RET2N1(n)                              (((n) & 0x3FF) << 10)
#define AON_CMU_RAM2_RET2N1_MASK                            (0x3FF << 10)
#define AON_CMU_RAM2_RET2N1_SHIFT                           (10)
#define AON_CMU_RAM2_PGEN1(n)                               (((n) & 0x3FF) << 20)
#define AON_CMU_RAM2_PGEN1_MASK                             (0x3FF << 20)
#define AON_CMU_RAM2_PGEN1_SHIFT                            (20)

// reg_090
#define AON_CMU_BT_RAM_RET1N0                               (1 << 7)
#define AON_CMU_BT_RAM_RET2N0                               (1 << 17)
#define AON_CMU_BT_RAM_PGEN0                                (1 << 27)

// reg_094
#define AON_CMU_BT_RAM_RET1N1                               (1 << 7)
#define AON_CMU_BT_RAM_RET2N1                               (1 << 17)
#define AON_CMU_BT_EM_RET2N1                                (1 << 23)
#define AON_CMU_BT_RAM_PGEN1                                (1 << 27)

// reg_098
#define AON_CMU_SRAM0_CFG_SEL(n)                            (((n) & 0x3) << 0)
#define AON_CMU_SRAM0_CFG_SEL_MASK                          (0x3 << 0)
#define AON_CMU_SRAM0_CFG_SEL_SHIFT                         (0)
#define AON_CMU_SRAM1_CFG_SEL(n)                            (((n) & 0x3) << 2)
#define AON_CMU_SRAM1_CFG_SEL_MASK                          (0x3 << 2)
#define AON_CMU_SRAM1_CFG_SEL_SHIFT                         (2)
#define AON_CMU_SRAM2_CFG_SEL(n)                            (((n) & 0x3) << 4)
#define AON_CMU_SRAM2_CFG_SEL_MASK                          (0x3 << 4)
#define AON_CMU_SRAM2_CFG_SEL_SHIFT                         (4)
#define AON_CMU_SRAM3_CFG_SEL(n)                            (((n) & 0x3) << 6)
#define AON_CMU_SRAM3_CFG_SEL_MASK                          (0x3 << 6)
#define AON_CMU_SRAM3_CFG_SEL_SHIFT                         (6)
#define AON_CMU_SRAM4_CFG_SEL(n)                            (((n) & 0x3) << 8)
#define AON_CMU_SRAM4_CFG_SEL_MASK                          (0x3 << 8)
#define AON_CMU_SRAM4_CFG_SEL_SHIFT                         (8)
#define AON_CMU_SRAM5_CFG_SEL(n)                            (((n) & 0x3) << 10)
#define AON_CMU_SRAM5_CFG_SEL_MASK                          (0x3 << 10)
#define AON_CMU_SRAM5_CFG_SEL_SHIFT                         (10)
#define AON_CMU_SRAM6_CFG_SEL(n)                            (((n) & 0x3) << 12)
#define AON_CMU_SRAM6_CFG_SEL_MASK                          (0x3 << 12)
#define AON_CMU_SRAM6_CFG_SEL_SHIFT                         (12)
#define AON_CMU_SRAM7_CFG_SEL(n)                            (((n) & 0x3) << 14)
#define AON_CMU_SRAM7_CFG_SEL_MASK                          (0x3 << 14)
#define AON_CMU_SRAM7_CFG_SEL_SHIFT                         (14)
#define AON_CMU_SRAM8_CFG_SEL(n)                            (((n) & 0x3) << 16)
#define AON_CMU_SRAM8_CFG_SEL_MASK                          (0x3 << 16)
#define AON_CMU_SRAM8_CFG_SEL_SHIFT                         (16)
#define AON_CMU_SEL_DCDC_PHASE0(n)                          (((n) & 0x1F) << 18)
#define AON_CMU_SEL_DCDC_PHASE0_MASK                        (0x1F << 18)
#define AON_CMU_SEL_DCDC_PHASE0_SHIFT                       (18)
#define AON_CMU_SEL_DCDC_PHASE1(n)                          (((n) & 0x1F) << 23)
#define AON_CMU_SEL_DCDC_PHASE1_MASK                        (0x1F << 23)
#define AON_CMU_SEL_DCDC_PHASE1_SHIFT                       (23)

// reg_09c
#define AON_CMU_BTPHY_RET1N0                                (1 << 0)
#define AON_CMU_BTPHY_RET2N0                                (1 << 1)
#define AON_CMU_BTPHY_PGEN0                                 (1 << 2)
#define AON_CMU_BTPHY_RET1N1                                (1 << 3)
#define AON_CMU_BTPHY_RET2N1                                (1 << 4)
#define AON_CMU_BTPHY_PGEN1                                 (1 << 5)
#define AON_CMU_SRAM_BTPHY_AUTO_EN_MODES                    (1 << 6)
#define AON_CMU_CFG_DIV_2M_32K(n)                           (((n) & 0x7F) << 7)
#define AON_CMU_CFG_DIV_2M_32K_MASK                         (0x7F << 7)
#define AON_CMU_CFG_DIV_2M_32K_SHIFT                        (7)
#define AON_CMU_REG_FAST_RC_CYCLE(n)                        (((n) & 0x1F) << 14)
#define AON_CMU_REG_FAST_RC_CYCLE_MASK                      (0x1F << 14)
#define AON_CMU_REG_FAST_RC_CYCLE_SHIFT                     (14)
#define AON_CMU_REG_2M_TURN_ON_EN                           (1 << 19)
#define AON_CMU_REG_SEL_RC_DIV_32K                          (1 << 20)
#define AON_CMU_TIMER_WT24_BT(n)                            (((n) & 0xFF) << 21)
#define AON_CMU_TIMER_WT24_BT_MASK                          (0xFF << 21)
#define AON_CMU_TIMER_WT24_BT_SHIFT                         (21)
#define AON_CMU_RF_ACCESS_MODE                              (1 << 29)
#define AON_CMU_RF_ACCESS_MODE_DR                           (1 << 30)

// reg_0a0
#define AON_CMU_EN_CLK_PLLBB_MCU_ENABLE                     (1 << 0)
#define AON_CMU_EN_CLK_PLLDSI_MCU_ENABLE                    (1 << 1)
#define AON_CMU_EN_CLK_PLLUSB_MCU_ENABLE                    (1 << 2)
#define AON_CMU_EN_CLK_PLLAUD_MCU_ENABLE                    (1 << 3)
#define AON_CMU_EN_CLK_OSCX4_BT_ENABLE                      (1 << 4)
#define AON_CMU_EN_CLK_PLLBB_BT_ENABLE                      (1 << 5)
#define AON_CMU_EN_CLK_OSC_CODEC_ENABLE                     (1 << 6)
#define AON_CMU_EN_CLK_OSCX2_CODEC_ENABLE                   (1 << 7)
#define AON_CMU_EN_CLK_OSCX4_CODEC_ENABLE                   (1 << 8)
#define AON_CMU_EN_CLK_PLLBB_CODEC_ENABLE                   (1 << 9)
#define AON_CMU_EN_CLK_PLLUSB_CODEC_ENABLE                  (1 << 10)
#define AON_CMU_EN_CLK_PLLAUD_CODEC_ENABLE                  (1 << 11)
#define AON_CMU_EN_CLK_32K_SENS_ENABLE                      (1 << 12)
#define AON_CMU_EN_CLK_PLLBB_SENS_ENABLE                    (1 << 13)
#define AON_CMU_EN_CLK_PLLAUD_SENS_ENABLE                   (1 << 14)
#define AON_CMU_EN_CLK_PLLPSRAM_MCU_ENABLE                  (1 << 15)
#define AON_CMU_EN_CLK_FREE_TIMER0_ENABLE                   (1 << 16)
#define AON_CMU_EN_CLK_RC2M_ENBALE                          (1 << 17)
#define AON_CMU_EN_CLK_RCX8_ENABLE                          (1 << 18)
#define AON_CMU_EN_CLK_RCX16_ENABLE                         (1 << 19)
#define AON_CMU_EN_CLK_OSCX8_CODEC_ENABLE                   (1 << 20)

// reg_0a4
#define AON_CMU_EN_CLK_PLLBB_MCU_DISABLE                    (1 << 0)
#define AON_CMU_EN_CLK_PLLDSI_MCU_DISABLE                   (1 << 1)
#define AON_CMU_EN_CLK_PLLUSB_MCU_DISABLE                   (1 << 2)
#define AON_CMU_EN_CLK_PLLAUD_MCU_DISABLE                   (1 << 3)
#define AON_CMU_EN_CLK_OSCX4_BT_DISABLE                     (1 << 4)
#define AON_CMU_EN_CLK_PLLBB_BT_DISABLE                     (1 << 5)
#define AON_CMU_EN_CLK_OSC_CODEC_DISABLE                    (1 << 6)
#define AON_CMU_EN_CLK_OSCX2_CODEC_DISABLE                  (1 << 7)
#define AON_CMU_EN_CLK_OSCX4_CODEC_DISABLE                  (1 << 8)
#define AON_CMU_EN_CLK_PLLBB_CODEC_DISABLE                  (1 << 9)
#define AON_CMU_EN_CLK_PLLUSB_CODEC_DISABLE                 (1 << 10)
#define AON_CMU_EN_CLK_PLLAUD_CODEC_DISABLE                 (1 << 11)
#define AON_CMU_EN_CLK_32K_SENS_DISABLE                     (1 << 12)
#define AON_CMU_EN_CLK_PLLBB_SENS_DISABLE                   (1 << 13)
#define AON_CMU_EN_CLK_PLLAUD_SENS_DISABLE                  (1 << 14)
#define AON_CMU_EN_CLK_PLLPSRAM_MCU_DISABLE                  (1 << 15)
#define AON_CMU_EN_CLK_FREE_TIMER0_DISABLE                   (1 << 16)
#define AON_CMU_EN_CLK_RC2M_DISABLE                         (1 << 17)
#define AON_CMU_EN_CLK_RCX8_DISABLE                         (1 << 18)
#define AON_CMU_EN_CLK_RCX16_DISABLE                        (1 << 19)
#define AON_CMU_EN_CLK_OSCX8_CODEC_DISABLE                  (1 << 20)

// reg_0a8
#define AON_CMU_MCU_STORE_PC_ADDR(n)                        (((n) & 0x7FF) << 0)
#define AON_CMU_MCU_STORE_PC_ADDR_MASK                      (0x7FF << 0)
#define AON_CMU_MCU_STORE_PC_ADDR_SHIFT                     (0)
#define AON_CMU_MCU_STORE_READY                             (1 << 11)
#define AON_CMU_BT_STORE_PC_ADDR(n)                         (((n) & 0x7FF) << 12)
#define AON_CMU_BT_STORE_PC_ADDR_MASK                       (0x7FF << 12)
#define AON_CMU_BT_STORE_PC_ADDR_SHIFT                      (12)
#define AON_CMU_BT_STORE_READY                              (1 << 23)

// reg_0ac
#define AON_CMU_HWRST_DBG_REG(n)                            (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_HWRST_DBG_REG_MASK                          (0xFFFFFFFF << 0)
#define AON_CMU_HWRST_DBG_REG_SHIFT                         (0)

// reg_0b0
#define AON_CMU_BT_EM_RET1N0                                (1 << 3)
#define AON_CMU_BT_EM_RET2N0                                (1 << 8)
#define AON_CMU_BT_EM_PGEN0                                 (1 << 13)
#define AON_CMU_BT_EM_RET1N1                                (1 << 18)
#define AON_CMU_BT_EM_PGEN1                                 (1 << 28)

// reg_0b4
#define AON_CMU_BT_RAM_EMA(n)                               (((n) & 0x7) << 0)
#define AON_CMU_BT_RAM_EMA_MASK                             (0x7 << 0)
#define AON_CMU_BT_RAM_EMA_SHIFT                            (0)
#define AON_CMU_BT_RAM_EMAW(n)                              (((n) & 0x3) << 3)
#define AON_CMU_BT_RAM_EMAW_MASK                            (0x3 << 3)
#define AON_CMU_BT_RAM_EMAW_SHIFT                           (3)
#define AON_CMU_BT_RAM_WABL                                 (1 << 5)
#define AON_CMU_BT_RAM_WABLM(n)                             (((n) & 0x7) << 6)
#define AON_CMU_BT_RAM_WABLM_MASK                           (0x7 << 6)
#define AON_CMU_BT_RAM_WABLM_SHIFT                          (6)
#define AON_CMU_BT_RAM_EMAS                                 (1 << 9)
#define AON_CMU_BT_RAM_RAWL                                 (1 << 10)
#define AON_CMU_BT_RAM_RAWLM(n)                             (((n) & 0x3) << 11)
#define AON_CMU_BT_RAM_RAWLM_MASK                           (0x3 << 11)
#define AON_CMU_BT_RAM_RAWLM_SHIFT                          (11)
#define AON_CMU_BT_RF_EMA(n)                                (((n) & 0x7) << 13)
#define AON_CMU_BT_RF_EMA_MASK                              (0x7 << 13)
#define AON_CMU_BT_RF_EMA_SHIFT                             (13)
#define AON_CMU_BT_RF_EMAW(n)                               (((n) & 0x3) << 16)
#define AON_CMU_BT_RF_EMAW_MASK                             (0x3 << 16)
#define AON_CMU_BT_RF_EMAW_SHIFT                            (16)
#define AON_CMU_BT_RF_WABL                                  (1 << 18)
#define AON_CMU_BT_RF_WABLM(n)                              (((n) & 0x3) << 19)
#define AON_CMU_BT_RF_WABLM_MASK                            (0x3 << 19)
#define AON_CMU_BT_RF_WABLM_SHIFT                           (19)
#define AON_CMU_BT_RF_EMAS                                  (1 << 21)
#define AON_CMU_BT_RF_RAWL                                  (1 << 22)
#define AON_CMU_BT_RF_RAWLM(n)                              (((n) & 0x3) << 23)
#define AON_CMU_BT_RF_RAWLM_MASK                            (0x3 << 23)
#define AON_CMU_BT_RF_RAWLM_SHIFT                           (23)
#define AON_CMU_SEL_DCDC_PHASE2(n)                          (((n) & 0x1F) << 25)
#define AON_CMU_SEL_DCDC_PHASE2_MASK                        (0x1F << 25)
#define AON_CMU_SEL_DCDC_PHASE2_SHIFT                       (25)
#define AON_CMU_SEL_BT_SLEEP_STAT_MODE                      (1 << 30)
#define AON_CMU_REG_PSRAM_REMAP_EN                          (1 << 31)

// reg_0b8
#define AON_CMU_BT_TIMER_WT26_AON(n)                        (((n) & 0x3FFF) << 0)
#define AON_CMU_BT_TIMER_WT26_AON_MASK                      (0x3FFF << 0)
#define AON_CMU_BT_TIMER_WT26_AON_SHIFT                     (0)
#define AON_CMU_BT_TIMER_WT26_AON_GPIO(n)                   (((n) & 0x3FFF) << 14)
#define AON_CMU_BT_TIMER_WT26_AON_GPIO_MASK                 (0x3FFF << 14)
#define AON_CMU_BT_TIMER_WT26_AON_GPIO_SHIFT                (14)

// reg_0bc
#define AON_CMU_CODEC_RAM_EMA(n)                            (((n) & 0x7) << 0)
#define AON_CMU_CODEC_RAM_EMA_MASK                          (0x7 << 0)
#define AON_CMU_CODEC_RAM_EMA_SHIFT                         (0)
#define AON_CMU_CODEC_RAM_EMAW(n)                           (((n) & 0x3) << 3)
#define AON_CMU_CODEC_RAM_EMAW_MASK                         (0x3 << 3)
#define AON_CMU_CODEC_RAM_EMAW_SHIFT                        (3)
#define AON_CMU_CODEC_RAM_WABL                              (1 << 5)
#define AON_CMU_CODEC_RAM_WABLM(n)                          (((n) & 0x7) << 6)
#define AON_CMU_CODEC_RAM_WABLM_MASK                        (0x7 << 6)
#define AON_CMU_CODEC_RAM_WABLM_SHIFT                       (6)
#define AON_CMU_CODEC_RAM_EMAS                              (1 << 9)
#define AON_CMU_CODEC_RAM_RAWL                              (1 << 10)
#define AON_CMU_CODEC_RAM_RAWLM(n)                          (((n) & 0x3) << 11)
#define AON_CMU_CODEC_RAM_RAWLM_MASK                        (0x3 << 11)
#define AON_CMU_CODEC_RAM_RAWLM_SHIFT                       (11)
#define AON_CMU_CODEC_RF_EMA(n)                             (((n) & 0x7) << 13)
#define AON_CMU_CODEC_RF_EMA_MASK                           (0x7 << 13)
#define AON_CMU_CODEC_RF_EMA_SHIFT                          (13)
#define AON_CMU_CODEC_RF_EMAW(n)                            (((n) & 0x3) << 16)
#define AON_CMU_CODEC_RF_EMAW_MASK                          (0x3 << 16)
#define AON_CMU_CODEC_RF_EMAW_SHIFT                         (16)
#define AON_CMU_CODEC_RF_WABL                               (1 << 18)
#define AON_CMU_CODEC_RF_WABLM(n)                           (((n) & 0x3) << 19)
#define AON_CMU_CODEC_RF_WABLM_MASK                         (0x3 << 19)
#define AON_CMU_CODEC_RF_WABLM_SHIFT                        (19)
#define AON_CMU_CODEC_RF_EMAS                               (1 << 21)
#define AON_CMU_CODEC_RF_RAWL                               (1 << 22)
#define AON_CMU_CODEC_RF_RAWLM(n)                           (((n) & 0x3) << 23)
#define AON_CMU_CODEC_RF_RAWLM_MASK                         (0x3 << 23)
#define AON_CMU_CODEC_RF_RAWLM_SHIFT                        (23)

// reg_0c0
#define AON_CMU_RF_EMA(n)                                   (((n) & 0x7) << 0)
#define AON_CMU_RF_EMA_MASK                                 (0x7 << 0)
#define AON_CMU_RF_EMA_SHIFT                                (0)
#define AON_CMU_RF_EMAW(n)                                  (((n) & 0x3) << 3)
#define AON_CMU_RF_EMAW_MASK                                (0x3 << 3)
#define AON_CMU_RF_EMAW_SHIFT                               (3)
#define AON_CMU_RF_WABL                                     (1 << 5)
#define AON_CMU_RF_WABLM(n)                                 (((n) & 0x3) << 6)
#define AON_CMU_RF_WABLM_MASK                               (0x3 << 6)
#define AON_CMU_RF_WABLM_SHIFT                              (6)
#define AON_CMU_RF_EMAS                                     (1 << 8)
#define AON_CMU_RF_RAWL                                     (1 << 9)
#define AON_CMU_RF_RAWLM(n)                                 (((n) & 0x3) << 10)
#define AON_CMU_RF_RAWLM_MASK                               (0x3 << 10)
#define AON_CMU_RF_RAWLM_SHIFT                              (10)
#define AON_CMU_SRAM_AUTO_EN_MODES_BT_EXT(n)                (((n) & 0x3) << 12)
#define AON_CMU_SRAM_AUTO_EN_MODES_BT_EXT_MASK              (0x3 << 12)
#define AON_CMU_SRAM_AUTO_EN_MODES_BT_EXT_SHIFT             (12)
#define AON_CMU_RAM5_PGEN0(n)                               (((n) & 0x3) << 14)
#define AON_CMU_RAM5_PGEN0_MASK                             (0x3 << 14)
#define AON_CMU_RAM5_PGEN0_SHIFT                            (14)
#define AON_CMU_RAM5_RET1N0(n)                              (((n) & 0x3) << 16)
#define AON_CMU_RAM5_RET1N0_MASK                            (0x3 << 16)
#define AON_CMU_RAM5_RET1N0_SHIFT                           (16)
#define AON_CMU_RAM5_RET2N0(n)                              (((n) & 0x3) << 18)
#define AON_CMU_RAM5_RET2N0_MASK                            (0x3 << 18)
#define AON_CMU_RAM5_RET2N0_SHIFT                           (18)
#define AON_CMU_RAM5_PGEN1(n)                               (((n) & 0x3) << 20)
#define AON_CMU_RAM5_PGEN1_MASK                             (0x3 << 20)
#define AON_CMU_RAM5_PGEN1_SHIFT                            (20)
#define AON_CMU_RAM5_RET1N1(n)                              (((n) & 0x3) << 22)
#define AON_CMU_RAM5_RET1N1_MASK                            (0x3 << 22)
#define AON_CMU_RAM5_RET1N1_SHIFT                           (22)
#define AON_CMU_RAM5_RET2N1(n)                              (((n) & 0x3) << 24)
#define AON_CMU_RAM5_RET2N1_MASK                            (0x3 << 24)
#define AON_CMU_RAM5_RET2N1_SHIFT                           (24)

// reg_0c4
#define AON_CMU_SOFT_RSTN_MCU_PULSE                         (1 << 0)
#define AON_CMU_SOFT_RSTN_CODEC_PULSE                       (1 << 1)
#define AON_CMU_SOFT_RSTN_SENS_PULSE                        (1 << 2)
#define AON_CMU_SOFT_RSTN_BT_PULSE                          (1 << 3)
#define AON_CMU_SOFT_RSTN_MCUCPU_PULSE                      (1 << 4)
#define AON_CMU_SOFT_RSTN_SENSCPU_PULSE                     (1 << 5)
#define AON_CMU_SOFT_RSTN_BTCPU_PULSE                       (1 << 6)
#define AON_CMU_GLOBAL_RESETN_PULSE                         (1 << 7)

// reg_0c8
#define AON_CMU_SOFT_RSTN_MCU_SET                           (1 << 0)
#define AON_CMU_SOFT_RSTN_CODEC_SET                         (1 << 1)
#define AON_CMU_SOFT_RSTN_SENS_SET                          (1 << 2)
#define AON_CMU_SOFT_RSTN_BT_SET                            (1 << 3)
#define AON_CMU_SOFT_RSTN_MCUCPU_SET                        (1 << 4)
#define AON_CMU_SOFT_RSTN_SENSCPU_SET                       (1 << 5)
#define AON_CMU_SOFT_RSTN_BTCPU_SET                         (1 << 6)
#define AON_CMU_GLOBAL_RESETN_SET                           (1 << 7)

// reg_0cc
#define AON_CMU_SOFT_RSTN_MCU_CLR                           (1 << 0)
#define AON_CMU_SOFT_RSTN_CODEC_CLR                         (1 << 1)
#define AON_CMU_SOFT_RSTN_SENS_CLR                          (1 << 2)
#define AON_CMU_SOFT_RSTN_BT_CLR                            (1 << 3)
#define AON_CMU_SOFT_RSTN_MCUCPU_CLR                        (1 << 4)
#define AON_CMU_SOFT_RSTN_SENSCPU_CLR                       (1 << 5)
#define AON_CMU_SOFT_RSTN_BTCPU_CLR                         (1 << 6)
#define AON_CMU_GLOBAL_RESETN_CLR                           (1 << 7)

// reg_0d0
#define AON_CMU_FLASH0_IODRV(n)                             (((n) & 0x7) << 0)
#define AON_CMU_FLASH0_IODRV_MASK                           (0x7 << 0)
#define AON_CMU_FLASH0_IODRV_SHIFT                          (0)
#define AON_CMU_FLASH0_IORES(n)                             (((n) & 0xF) << 3)
#define AON_CMU_FLASH0_IORES_MASK                           (0xF << 3)
#define AON_CMU_FLASH0_IORES_SHIFT                          (3)
#define AON_CMU_FLASH0_IOEN_DR                              (1 << 7)
#define AON_CMU_FLASH0_IOEN(n)                              (((n) & 0xFF) << 8)
#define AON_CMU_FLASH0_IOEN_MASK                            (0xFF << 8)
#define AON_CMU_FLASH0_IOEN_SHIFT                           (8)
#define AON_CMU_FLASH1_IODRV(n)                             (((n) & 0x7) << 16)
#define AON_CMU_FLASH1_IODRV_MASK                           (0x7 << 16)
#define AON_CMU_FLASH1_IODRV_SHIFT                          (16)
#define AON_CMU_FLASH1_IORES(n)                             (((n) & 0xF) << 19)
#define AON_CMU_FLASH1_IORES_MASK                           (0xF << 19)
#define AON_CMU_FLASH1_IORES_SHIFT                          (19)
#define AON_CMU_FLASH1_IOEN_DR                              (1 << 23)
#define AON_CMU_FLASH1_IOEN(n)                              (((n) & 0xFF) << 24)
#define AON_CMU_FLASH1_IOEN_MASK                            (0xFF << 24)
#define AON_CMU_FLASH1_IOEN_SHIFT                           (24)

// reg_0d4
#define AON_CMU_ORESETN_PULSE(n)                            (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_ORESETN_PULSE_MASK                          (0xFFFFFFFF << 0)
#define AON_CMU_ORESETN_PULSE_SHIFT                         (0)

// reg_0d8
#define AON_CMU_ORESETN_SET(n)                              (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_ORESETN_SET_MASK                            (0xFFFFFFFF << 0)
#define AON_CMU_ORESETN_SET_SHIFT                           (0)

// reg_0dc
#define AON_CMU_ORESETN_CLR(n)                              (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_ORESETN_CLR_MASK                            (0xFFFFFFFF << 0)
#define AON_CMU_ORESETN_CLR_SHIFT                           (0)

// reg_0e0
#define AON_CMU_MANUAL_OCLK_ENABLE(n)                       (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MANUAL_OCLK_ENABLE_MASK                     (0xFFFFFFFF << 0)
#define AON_CMU_MANUAL_OCLK_ENABLE_SHIFT                    (0)

// reg_0e4
#define AON_CMU_MANUAL_OCLK_DISABLE(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MANUAL_OCLK_DISABLE_MASK                    (0xFFFFFFFF << 0)
#define AON_CMU_MANUAL_OCLK_DISABLE_SHIFT                   (0)

// reg_0e8
#define AON_CMU_MODE_OCLK(n)                                (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MODE_OCLK_MASK                              (0xFFFFFFFF << 0)
#define AON_CMU_MODE_OCLK_SHIFT                             (0)

// reg_0f0
#define AON_CMU_DEBUG0(n)                                   (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_DEBUG0_MASK                                 (0xFFFFFFFF << 0)
#define AON_CMU_DEBUG0_SHIFT                                (0)

// reg_0f4
#define AON_CMU_DEBUG1(n)                                   (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_DEBUG1_MASK                                 (0xFFFFFFFF << 0)
#define AON_CMU_DEBUG1_SHIFT                                (0)

// reg_0f8
#define AON_CMU_DEBUG2(n)                                   (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_DEBUG2_MASK                                 (0xFFFFFFFF << 0)
#define AON_CMU_DEBUG2_SHIFT                                (0)
#define AON_CMU_PU_OSC_BT_ON_PU_RC                          (1 << 1)
#define AON_CMU_SUBSYS_METAL_ID(n)                          (((n) & 0xFFFF) << 16)
#define AON_CMU_SUBSYS_METAL_ID_MASK                        (0xFFFF << 16)
#define AON_CMU_SUBSYS_METAL_ID_SHIFT                       (16)

// reg_0fc
#define AON_CMU_EFUSE(n)                                    (((n) & 0x1FFFF) << 0)
#define AON_CMU_EFUSE_MASK                                  (0x1FFFF << 0)
#define AON_CMU_EFUSE_SHIFT                                 (0)
#define AON_CMU_EFUSE_LOCK                                  (1 << 31)

// reg_100
#define AON_CMU_WAKEUP_FAST_INTR_MSK_0(n)                   (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_WAKEUP_FAST_INTR_MSK_0_MASK                 (0xFFFFFFFF << 0)
#define AON_CMU_WAKEUP_FAST_INTR_MSK_0_SHIFT                (0)

// reg_104
#define AON_CMU_WAKEUP_FAST_INTR_MSK_1(n)                   (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_WAKEUP_FAST_INTR_MSK_1_MASK                 (0xFFFFFFFF << 0)
#define AON_CMU_WAKEUP_FAST_INTR_MSK_1_SHIFT                (0)

// reg_108
#define AON_CMU_WAKEUP_FAST_INTR_MSK_2(n)                   (((n) & 0x1FFFFFF) << 0)
#define AON_CMU_WAKEUP_FAST_INTR_MSK_2_MASK                 (0x1FFFFFF << 0)
#define AON_CMU_WAKEUP_FAST_INTR_MSK_2_SHIFT                (0)
#define AON_CMU_TIMER0_INTR_MSK                             (1 << 16)
#define AON_CMU_MCU2AON_ALLIRQ_INTR_MSK                     (1 << 17)
#define AON_CMU_WDT_INTR_MSK                                (1 << 18)
#define AON_CMU_PMU_INTR_MSK                                (1 << 19)
#define AON_CMU_BT_ON_OSC_EN                                (1 << 22)
#define AON_CMU_TIMER1_INTR_MSK                             (1 << 23)

// reg_10c
#define AON_CMU_FREE_TIMER0(n)                              (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_FREE_TIMER0_MASK                            (0xFFFFFFFF << 0)
#define AON_CMU_FREE_TIMER0_SHIFT                           (0)

// reg_110
#define AON_CMU_VTOR_CORE1_MCU(n)                           (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_CORE1_MCU_MASK                         (0x1FFFFFF << 7)
#define AON_CMU_VTOR_CORE1_MCU_SHIFT                        (7)

// reg_114
#define AON_CMU_VTOR_CORE_BTC(n)                            (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_CORE_BTC_MASK                          (0x1FFFFFF << 7)
#define AON_CMU_VTOR_CORE_BTC_SHIFT                         (7)

// reg_118
#define AON_CMU_BTC_RF2P_WABLM(n)                           (((n) & 0x3) << 0)
#define AON_CMU_BTC_RF2P_WABLM_MASK                         (0x3 << 0)
#define AON_CMU_BTC_RF2P_WABLM_SHIFT                        (0)
#define AON_CMU_BTC_RF2P_EMAB(n)                            (((n) & 0x7) << 2)
#define AON_CMU_BTC_RF2P_EMAB_MASK                          (0x7 << 2)
#define AON_CMU_BTC_RF2P_EMAB_SHIFT                         (2)
#define AON_CMU_BTC_RF2P_EMAA(n)                            (((n) & 0x7) << 5)
#define AON_CMU_BTC_RF2P_EMAA_MASK                          (0x7 << 5)
#define AON_CMU_BTC_RF2P_EMAA_SHIFT                         (5)
#define AON_CMU_BTC_RF2P_EMASA                              (1 << 8)
#define AON_CMU_BTC_RF2P_WABL                               (1 << 9)

// reg_11c
#define AON_CMU_PSRAM_PD_DR                                 (1 << 0)
#define AON_CMU_AON_REG_PSRAM_CEB1_PU                       (1 << 1)
#define AON_CMU_AON_REG_PSRAM_CEB2_PU                       (1 << 2)
#define AON_CMU_AON_REG_PSRAM_PU                            (1 << 3)
#define AON_CMU_AON_REG_PSRAM_SLEEP_EN                      (1 << 4)
#define AON_CMU_AON_REG_PSRAM_CS                            (1 << 5)
#define AON_CMU_AON_REG_PSRAM1_CS                           (1 << 6)

// reg_120
#define AON_CMU_REG_BTAON_TW_SEL                            (1 << 0)
#define AON_CMU_REG_BTAON_SAMP_NEW                          (1 << 1)
#define AON_CMU_REG_AON_TWRM(n)                             (((n) & 0x3FF) << 2)
#define AON_CMU_REG_AON_TWRM_MASK                           (0x3FF << 2)
#define AON_CMU_REG_AON_TWRM_SHIFT                          (2)
#define AON_CMU_REG_AON_TWRC(n)                             (((n) & 0x1F) << 12)
#define AON_CMU_REG_AON_TWRC_MASK                           (0x1F << 12)
#define AON_CMU_REG_AON_TWRC_SHIFT                          (12)
#define AON_CMU_REG_AON_TWOSC(n)                            (((n) & 0x7FF) << 17)
#define AON_CMU_REG_AON_TWOSC_MASK                          (0x7FF << 17)
#define AON_CMU_REG_AON_TWOSC_SHIFT                         (17)

// reg_124
#define AON_CMU_REG_AON_TWEXT(n)                            (((n) & 0x7FF) << 0)
#define AON_CMU_REG_AON_TWEXT_MASK                          (0x7FF << 0)
#define AON_CMU_REG_AON_TWEXT_SHIFT                         (0)
#define AON_CMU_REG_BT_RC_WKUP_EN                           (1 << 11)
#define AON_CMU_REG_RESTORE_IRQ_MASK                        (1 << 12)
#define AON_CMU_REG_RC_SEL_EN_BT                            (1 << 13)
#define AON_CMU_REG_SDIO_INN_TEST_EN                        (1 << 14)
#define AON_CMU_BYPASS_OSC_CNT_BT                           (1 << 15)
#define AON_CMU_SEL_CLK_RC1M_BTC                            (1 << 16)
#define AON_CMU_EN_CLK_RC1M_BTC                             (1 << 17)
#define AON_CMU_EN_BTC_PU_RC1M                              (1 << 18)

// reg_128
#define AON_CMU_REG_AON_DEEPSLTIME(n)                       (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_REG_AON_DEEPSLTIME_MASK                     (0xFFFFFFFF << 0)
#define AON_CMU_REG_AON_DEEPSLTIME_SHIFT                    (0)

// reg_12c
#define AON_CMU_VTOR_CORE2_MCU(n)                           (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_CORE2_MCU_MASK                         (0x1FFFFFF << 7)
#define AON_CMU_VTOR_CORE2_MCU_SHIFT                        (7)

// reg_130
#define AON_CMU_SW_REG0(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_SW_REG0_MASK                                (0xFFFFFFFF << 0)
#define AON_CMU_SW_REG0_SHIFT                               (0)

// reg_134
#define AON_CMU_SW_REG1(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_SW_REG1_MASK                                (0xFFFFFFFF << 0)
#define AON_CMU_SW_REG1_SHIFT                               (0)

// reg_138
#define AON_CMU_SW_REG2(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_SW_REG2_MASK                                (0xFFFFFFFF << 0)
#define AON_CMU_SW_REG2_SHIFT                               (0)

// reg_13c
#define AON_CMU_SW_REG3(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_SW_REG3_MASK                                (0xFFFFFFFF << 0)
#define AON_CMU_SW_REG3_SHIFT                               (0)

// reg_140
#define AON_CMU_SW_REG4(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_SW_REG4_MASK                                (0xFFFFFFFF << 0)
#define AON_CMU_SW_REG4_SHIFT                               (0)

// reg_144
#define AON_CMU_SW_REG5(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_SW_REG5_MASK                                (0xFFFFFFFF << 0)
#define AON_CMU_SW_REG5_SHIFT                               (0)

// reg_148
#define AON_CMU_SW_REG6(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_SW_REG6_MASK                                (0xFFFFFFFF << 0)
#define AON_CMU_SW_REG6_SHIFT                               (0)

// reg_14c
#define AON_CMU_SW_REG7(n)                                  (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_SW_REG7_MASK                                (0xFFFFFFFF << 0)
#define AON_CMU_SW_REG7_SHIFT                               (0)

// reg_150
#define AON_CMU_XTAL_READY_RFANA                            (1 << 0)
#define AON_CMU_REG_INTER_SPI_MUX_SEL                       (1 << 1)
#define AON_CMU_REG_INTER_UART_MUX_SEL                      (1 << 2)
#define AON_CMU_REG_AON_SPI_SLV_MUX_SEL                     (1 << 3)
#define AON_CMU_REG_INTER_VOTE_MUX_SEL                      (1 << 4)
#define AON_CMU_CODEC_IO_I2S_SEL                            (1 << 5)
#define AON_CMU_CODEC_IO_I2S_RX_ISO                         (1 << 6)
#define AON_CMU_CODEC_IO_I2S_TX_EN                          (1 << 7)
#define AON_CMU_CODEC_IO_I2S_DRV(n)                         (((n) & 0xF) << 8)
#define AON_CMU_CODEC_IO_I2S_DRV_MASK                       (0xF << 8)
#define AON_CMU_CODEC_IO_I2S_DRV_SHIFT                      (8)
#define AON_CMU_REG_PD_B_SPI_0_INPUT                        (1 << 12)
#define AON_CMU_REG_PD_B_SPI_1_INPUT                        (1 << 13)
#define AON_CMU_REG_SPI_1_DRV_SEL(n)                        (((n) & 0x7) << 14)
#define AON_CMU_REG_SPI_1_DRV_SEL_MASK                      (0x7 << 14)
#define AON_CMU_REG_SPI_1_DRV_SEL_SHIFT                     (14)
#define AON_CMU_REG_EXT_SPI_MUX_SEL_PMU                     (1 << 17)

// reg_154
#define AON_CMU_REG_SPI_SLV_MONI(n)                         (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_REG_SPI_SLV_MONI_MASK                       (0xFFFFFFFF << 0)
#define AON_CMU_REG_SPI_SLV_MONI_SHIFT                      (0)

// reg_158
#define AON_CMU_EN_CLK_SLE_BT                               (1 << 0)
#define AON_CMU_SEL_192M_SLE                                (1 << 1)
#define AON_CMU_PU_OSCX8_AON_REG                            (1 << 2)
#define AON_CMU_OSCX8_OTHR_ON                               (1 << 3)
#define AON_CMU_OSCX8_PSC_ON                                (1 << 4)
#define AON_CMU_EN_OSCX8_MCU                                (1 << 5)
#define AON_CMU_PU_OSCX8_MCU                                (1 << 6)

// reg_15c
#define AON_CMU_EN_WINTR                                    (1 << 0)
#define AON_CMU_CLR_WINTR                                   (1 << 1)
#define AON_CMU_MASK_WINTR                                  (1 << 2)
#define AON_CMU_EN_RINTR                                    (1 << 3)
#define AON_CMU_CLR_RINTR                                   (1 << 4)
#define AON_CMU_MASK_RINTR                                  (1 << 5)
#define AON_CMU_EN_RXFIFO_FULL_INTR                         (1 << 6)
#define AON_CMU_CLR_RXFIFO_FULL_INTR                        (1 << 7)
#define AON_CMU_MASK_RXFIFO_FULL_INTR                       (1 << 8)
#define AON_CMU_RAW_WINTR                                   (1 << 9)
#define AON_CMU_MASKED_WINTR                                (1 << 10)
#define AON_CMU_RAW_RINTR                                   (1 << 11)
#define AON_CMU_MASKED_RINTR                                (1 << 12)
#define AON_CMU_RAW_RXFIFO_FULL_INTR                        (1 << 13)
#define AON_CMU_MASKED_RXFIFO_FULL_INTR                     (1 << 14)

// reg_160
#define AON_CMU_CFG_DIV_VOL_ARB(n)                          (((n) & 0x1F) << 0)
#define AON_CMU_CFG_DIV_VOL_ARB_MASK                        (0x1F << 0)
#define AON_CMU_CFG_DIV_VOL_ARB_SHIFT                       (0)
#define AON_CMU_SEL_OSC_VOL_ARB                             (1 << 5)
#define AON_CMU_EN_OSC_VOL_ARB                              (1 << 6)
#define AON_CMU_BYPASS_DIV_VOL_ARB                          (1 << 7)
#define AON_CMU_SEL_RC2M_VOL_ARB                            (1 << 8)
#define AON_CMU_EN_RC2M_VOL_ARB                             (1 << 9)

// reg_164
#define AON_CMU_GPIO_LVL_WKUP_RC_0(n)                       (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_GPIO_LVL_WKUP_RC_0_MASK                     (0xFFFFFFFF << 0)
#define AON_CMU_GPIO_LVL_WKUP_RC_0_SHIFT                    (0)

// reg_168
#define AON_CMU_GPIO_LVL_WKUP_RC_1(n)                       (((n) & 0xFFFFFF) << 0)
#define AON_CMU_GPIO_LVL_WKUP_RC_1_MASK                     (0xFFFFFF << 0)
#define AON_CMU_GPIO_LVL_WKUP_RC_1_SHIFT                    (0)

// APB and AHB Clocks:
#define AON_ACLK_CMU                                        (1 << 0)
#define AON_ARST_CMU                                        (1 << 0)
#define AON_ACLK_GPIO0                                      (1 << 1)
#define AON_ARST_GPIO0                                      (1 << 1)
#define AON_ACLK_GPIO0_INT                                  (1 << 2)
#define AON_ARST_GPIO0_INT                                  (1 << 2)
#define AON_ACLK_WDT                                        (1 << 3)
#define AON_ARST_WDT                                        (1 << 3)
#define AON_ACLK_PWM                                        (1 << 4)
#define AON_ARST_PWM                                        (1 << 4)
#define AON_ACLK_TIMER0                                     (1 << 5)
#define AON_ARST_TIMER0                                     (1 << 5)
#define AON_ACLK_PSC                                        (1 << 6)
#define AON_ARST_PSC                                        (1 << 6)
#define AON_ACLK_IOMUX                                      (1 << 7)
#define AON_ARST_IOMUX                                      (1 << 7)
#define AON_ACLK_APBC                                       (1 << 8)
#define AON_ARST_APBC                                       (1 << 8)
#define AON_ACLK_H2H_MCU                                    (1 << 9)
#define AON_ARST_H2H_MCU                                    (1 << 9)
#define AON_ACLK_H2H_BT                                    (1 << 10)
#define AON_ARST_H2H_BT                                    (1 << 10)
#define AON_ACLK_I2C_SLV                                    (1 << 11)
#define AON_ARST_I2C_SLV                                    (1 << 11)
#define AON_ACLK_TZC                                        (1 << 12)
#define AON_ARST_TZC                                        (1 << 12)
#define AON_ACLK_GPIO1                                      (1 << 13)
#define AON_ARST_GPIO1                                      (1 << 13)
#define AON_ACLK_GPIO1_INT                                  (1 << 14)
#define AON_ARST_GPIO1_INT                                  (1 << 14)
#define AON_ACLK_GPIO2                                      (1 << 15)
#define AON_ARST_GPIO2                                      (1 << 15)
#define AON_ACLK_GPIO2_INT                                  (1 << 16)
#define AON_ARST_GPIO2_INT                                  (1 << 16)
#define AON_ACLK_TIMER1                                     (1 << 17)
#define AON_ARST_TIMER1                                     (1 << 17)
#define AON_ACLK_PWM1                                       (1 << 18)
#define AON_ARST_PWM1                                       (1 << 18)
#define AON_ACLK_SPI_SLV                                    (1 << 19)
#define AON_ARST_SPI_SLV                                    (1 << 19)
#define AON_ACLK_VOLARB                                     (1 << 20)
#define AON_ARST_VOLARB                                     (1 << 20)

// AON other Clocks:
#define AON_OCLK_WDT                                        (1 << 0)
#define AON_ORST_WDT                                        (1 << 0)
#define AON_OCLK_TIMER0                                     (1 << 1)
#define AON_ORST_TIMER0                                     (1 << 1)
#define AON_OCLK_GPIO0                                      (1 << 2)
#define AON_ORST_GPIO0                                      (1 << 2)
#define AON_OCLK_PWM0                                       (1 << 3)
#define AON_ORST_PWM0                                       (1 << 3)
#define AON_OCLK_PWM1                                       (1 << 4)
#define AON_ORST_PWM1                                       (1 << 4)
#define AON_OCLK_PWM2                                       (1 << 5)
#define AON_ORST_PWM2                                       (1 << 5)
#define AON_OCLK_PWM3                                       (1 << 6)
#define AON_ORST_PWM3                                       (1 << 6)
#define AON_OCLK_IOMUX                                      (1 << 7)
#define AON_ORST_IOMUX                                      (1 << 7)
#define AON_OCLK_GPIO1                                      (1 << 8)
#define AON_ORST_GPIO1                                      (1 << 8)
#define AON_OCLK_BTAON                                      (1 << 9)
#define AON_ORST_BTAON                                      (1 << 9)
#define AON_OCLK_PSC                                        (1 << 10)
#define AON_ORST_PSC                                        (1 << 10)
#define AON_OCLK_GPIO2                                      (1 << 11)
#define AON_ORST_GPIO2                                      (1 << 11)
#define AON_OCLK_TIMER1                                     (1 << 12)
#define AON_ORST_TIMER1                                     (1 << 12)
#define AON_OCLK_PWM4                                       (1 << 13)
#define AON_ORST_PWM4                                       (1 << 13)
#define AON_OCLK_PWM5                                       (1 << 14)
#define AON_ORST_PWM5                                       (1 << 14)
#define AON_OCLK_PWM6                                       (1 << 15)
#define AON_ORST_PWM6                                       (1 << 15)
#define AON_OCLK_PWM7                                       (1 << 16)
#define AON_ORST_PWM7                                       (1 << 16)
#define AON_OCLK_USB                                        (1 << 17)
#define AON_ORST_USB                                        (1 << 17)
#define AON_OCLK_VOLARB                                     (1 << 18)
#define AON_ORST_VOLARB                                     (1 << 18)

#endif

