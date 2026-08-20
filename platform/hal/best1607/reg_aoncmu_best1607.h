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
#ifndef __REG_AONCMU_BEST1607_H__
#define __REG_AONCMU_BEST1607_H__

#include "plat_types.h"

struct AONCMU_T {
    __I  uint32_t CHIP_ID;          // 0x00
    __IO uint32_t TOP_CLK_ENABLE;   // 0x04
    __IO uint32_t TOP_CLK_DISABLE;  // 0x08
    __IO uint32_t ARESET_PULSE;     // 0x0C
    __IO uint32_t ARESET_SET;       // 0x10
    __IO uint32_t ARESET_CLR;       // 0x14
    __IO uint32_t CLK_SELECT;       // 0x18
    __IO uint32_t CLK_OUT;          // 0x1C
    __IO uint32_t WRITE_UNLOCK;     // 0x20
    __IO uint32_t RESERVED_024;     // 0x24
    __IO uint32_t RESERVED_028;     // 0x28
    __IO uint32_t RESERVED_02C;     // 0x2C
    __IO uint32_t RESERVED_030;     // 0x30
    __IO uint32_t OSC_PU_STATUS;    // 0x34
    __IO uint32_t BOOTMODE;         // 0x38
    __IO uint32_t RESERVED_03C;     // 0x3C
    __IO uint32_t ACLK_ENABLE;      // 0x40
    __IO uint32_t ACLK_DISABLE;     // 0x44
    __IO uint32_t ACLK_MODE;        // 0x48
    __IO uint32_t AON_CLK;          // 0x4C
    __IO uint32_t FREE_TIMER;       // 0x50
    __IO uint32_t FREE_TIMER_HI;    // 0x54
    __IO uint32_t TIMER_RC_AON;     // 0x58
    __IO uint32_t GPIO_RC1M_MASK;   // 0x5C
    __IO uint32_t GPIO_RC1M_MASK1;  // 0x60
    __IO uint32_t TIMER_OSC_AON;    // 0x64
    __IO uint32_t TIMER_OSC_BT;     // 0x68
    __IO uint32_t TIMER_OSC_WF;     // 0x6C
    __IO uint32_t CLK_128M_192M;    // 0x70
    __IO uint32_t OSC_SEL;          // 0x74
    __IO uint32_t TIMER_OSC_SYS;    // 0x78
    __IO uint32_t SE_WLOCK;         // 0x7C
    __IO uint32_t SE_RLOCK;         // 0x80
    __IO uint32_t PD_STAB_TIMER;    // 0x84
    __IO uint32_t REG_TIMER_NORMAL2SLEEP; // 0x88
    __IO uint32_t REG_TIMER_EN;     // 0x8C
    __IO uint32_t REG_WAKEUP_INTR_CLR; // 0x90
    __IO uint32_t RESERVED_094;     // 0x94
    __IO uint32_t RESERVED_098;     // 0x98
    __IO uint32_t COEX_CFG;         // 0x9C
    __IO uint32_t TOP_CLK1_ENABLE;  // 0xA0
    __IO uint32_t TOP_CLK1_DISABLE; // 0xA4
    __IO uint32_t M55C0_VTOR;       // 0xA8
    __IO uint32_t RESERVED_0AC;     // 0xAC
    __IO uint32_t RESERVED_0B0;     // 0xB0
    __IO uint32_t M55C1_VTOR;       // 0xB4
    __IO uint32_t APSRAM_CFG;       // 0xB8
    __IO uint32_t PU_RF_INTERFACE;  // 0xBC
    __IO uint32_t SRAM_SP;          // 0xC0
    __IO uint32_t GBL_RESET_PULSE;  // 0xC4
    __IO uint32_t GBL_RESET_SET;    // 0xC8
    __IO uint32_t GBL_RESET_CLR;    // 0xCC
    __IO uint32_t FLASH_IODRV;      // 0xD0
    __IO uint32_t SHAREMEM_C_SEL;  	// 0xD4
    __IO uint32_t TIMER_OSC_BTC;  	// 0xD8
    __IO uint32_t SHAREMEM_A0_SEL;  // 0xDC
    __IO uint32_t SHAREMEM_A1_SEL;  // 0xE0
    __IO uint32_t RESERVED_0E4;     // 0xE4
    __IO uint32_t RESERVED_0E8;     // 0xE8
    __IO uint32_t RESERVED_0EC;     // 0xEC
    __IO uint32_t DEBUG_RESERVED;   // 0xF0
    __IO uint32_t SW_RESERVED_0F4;  // 0xF4
    __IO uint32_t SW_INFO;          // 0xF8
    __IO uint32_t CHIP_FEATURE;     // 0xFC
    __IO uint32_t MEMSC[16];        // 0x100
    __I  uint32_t MEMSC_STATUS;     // 0x140
    __IO uint32_t RESERVED_144;     // 0x144
    __IO uint32_t RESERVED_148;     // 0x148
    __IO uint32_t WF_BT_COEX_0_1;  // 0x14C
    __IO uint32_t SHAREMEM_B_SEL;   // 0x150
    __IO uint32_t RESERVED_154;     // 0x154
    __IO uint32_t RESERVED_158;     // 0x158
    __IO uint32_t M55_WICCONTROL;   // 0x15C
    __IO uint32_t WF_CLK_CFG;       // 0x160
    __IO uint32_t WF_VTOR;          // 0x164
    __IO uint32_t BTC_VTOR;         // 0x168
    __IO uint32_t VAD_RF_SP;        // 0x16C
    __IO uint32_t VAD_ROM;          // 0x170
    __IO uint32_t M55C2_VTOR;       // 0x174
    __IO uint32_t RAM_RF_SP;        // 0x178
    __IO uint32_t RAM_RF_SP1;       // 0x17C
    __IO uint32_t OCLK_ENABLE;      // 0x180
    __IO uint32_t OCLK_DISABLE;     // 0x184
    __IO uint32_t OCLK_MODE;        // 0x188
    __IO uint32_t ORESET_PULSE;     // 0x18C
    __IO uint32_t ORESET_SET;       // 0x190
    __IO uint32_t ORESET_CLR;       // 0x194
    __IO uint32_t RESERVED_198;     // 0x198
    __IO uint32_t RESERVED_19C;     // 0x19C
    __IO uint32_t SEL_JTAG;         // 0x1A0
    __IO uint32_t CORE_WAIT;        // 0x1A4
    __IO uint32_t RESERVED_1A8;     // 0x1A8
    __IO uint32_t RESERVED_1AC;     // 0x1AC
    __IO uint32_t RESERVED_1B0;     // 0x1B0
    __IO uint32_t WF_LAST_PC ;      // 0x1B4
    __IO uint32_t SYS_LAST_PC;      // 0x1B8
    __IO uint32_t BTC_LAST_PC;      // 0x1BC
    __IO uint32_t VAD_CFG;          // 0x1C0
    __IO uint32_t M55_INITL1RSTDIS; // 0x1C4
    __IO uint32_t BT_AON_DEEPSLTIME;// 0x1C8
    __IO uint32_t BT_AON_TWEXT;     // 0x1CC
    __IO uint32_t BT_AON_TWRM;      // 0x1D0
    __IO uint32_t M55_COREPREQ;     // 0x1D4
    __IO uint32_t EN_RC;            // 0x1D8
    __IO uint32_t WF_WCI;           // 0x1DC
    __IO uint32_t CODEC_EN;         // 0x1E0
    __IO uint32_t CODEC_RX_THRESHOLD; // 0x1E4
    __IO uint32_t CODEC_MASK;       // 0x1E8
    __IO uint32_t CODEC_ADC_MODE;   // 0x1EC
    __IO uint32_t CODEC_SRADC_EN;   // 0x1F0
    __IO uint32_t WF_BT_COEX_2_B[10]; // 0x1F4
    __IO uint32_t RESERVED_21C;     // 0x21C
    __IO uint32_t WF_SLEEP_CTRL;   // 0x220
    __IO uint32_t CODEC_SARADC_DC;  // 0x224
    __IO uint32_t CODEC_ADC_EN;     // 0x228
    __IO uint32_t WF_BT_COEX_C;    // 0x22C
    __IO uint32_t WF_BT_COEX_D;   // 0x230
    __IO uint32_t CODEC_PDM_CFG;    // 0x234
    __IO uint32_t CODEC_RESAMPLE_EN;// 0x238
    __IO uint32_t RESERVED_23C;     // 0x23C
    __IO uint32_t WF_BT_COEX_E_F; // 0x240
    __IO uint32_t PLL_CFG;         // 0x244
    __IO uint32_t VAD_CLK;         // 0x248
    __IO uint32_t CLK_ARB;         // 0x24C
    __IO uint32_t CODEC_BUFFER;    // 0x250
    __IO uint32_t SEL_FLASH_X8;    // 0x254
};

// reg_000
#define AON_CMU_CHIP_ID(n)                                  (((n) & 0xFFFF) << 0)
#define AON_CMU_CHIP_ID_MASK                                (0xFFFF << 0)
#define AON_CMU_CHIP_ID_SHIFT                               (0)
#define AON_CMU_REVISION_ID(n)                              (((n) & 0xFFFF) << 16)
#define AON_CMU_REVISION_ID_MASK                            (0xFFFF << 16)
#define AON_CMU_REVISION_ID_SHIFT                           (16)

// reg_004
#define AON_CMU_EN_CLK_TOP_PLLBB_ENABLE                     (1 << 0)
#define AON_CMU_EN_CLK_TOP_PLLUSB_ENABLE                    (1 << 1)
#define AON_CMU_EN_CLK_TOP_OSC_ENABLE                       (1 << 2)
#define AON_CMU_EN_CLK_TOP_OSCX2_ENABLE                     (1 << 3)
#define AON_CMU_EN_CLK_TOP_OSCX4_ENABLE                     (1 << 4)
#define AON_CMU_EN_CLK_TOP_OSCX8_ENABLE                     (1 << 5)
#define AON_CMU_EN_CLK_32K_SYS_ENABLE                       (1 << 6)
#define AON_CMU_EN_CLK_32K_WF_ENABLE                        (1 << 7)
#define AON_CMU_EN_CLK_32K_BT_ENABLE                        (1 << 8)
#define AON_CMU_EN_CLK_TOP_RC_ENABLE                        (1 << 9)
#define AON_CMU_EN_CLK_TOP_RCX2_ENABLE                      (1 << 10)
#define AON_CMU_EN_CLK_TOP_RCX4_ENABLE                      (1 << 11)
#define AON_CMU_EN_CLK_TOP_RCX8_ENABLE                      (1 << 12)
#define AON_CMU_PU_PLLBB_ENABLE                             (1 << 13)
#define AON_CMU_PU_PLLUSB_ENABLE                            (1 << 14)
#define AON_CMU_PU_RC_AON_ENABLE                            (1 << 15)
#define AON_CMU_PU_OSC_AON_ENABLE                           (1 << 16)
#define AON_CMU_PU_OSCX2_AON_ENABLE                         (1 << 17)
#define AON_CMU_PU_OSCX4_AON_ENABLE                         (1 << 18)
#define AON_CMU_PU_OSCX8_AON_ENABLE                         (1 << 19)
#define AON_CMU_EN_BT_CLK_SYS_ENABLE                        (1 << 20)
#define AON_CMU_EN_CLK_DCDC0_ENABLE                         (1 << 21)
#define AON_CMU_SEL_CLK_OSC_SYS_ENABLE                      (1 << 22)
#define AON_CMU_SEL_CLK_OSC_CODEC_ENABLE                    (1 << 23)
#define AON_CMU_SEL_CLK_OSC_BTC_ENABLE                      (1 << 24)
#define AON_CMU_SEL_CLK_OSC_AON_ENABLE                      (1 << 25)
#define AON_CMU_EN_SYS_CLK_SYS_ENABLE                       (1 << 26)
#define AON_CMU_EN_CLK_RC1M_ENABLE                          (1 << 27)

// reg_008
#define AON_CMU_EN_CLK_TOP_PLLBB_DISABLE                    (1 << 0)
#define AON_CMU_EN_CLK_TOP_PLLUSB_DISABLE                   (1 << 1)
#define AON_CMU_EN_CLK_TOP_OSC_DISABLE                      (1 << 2)
#define AON_CMU_EN_CLK_TOP_OSCX2_DISABLE                    (1 << 3)
#define AON_CMU_EN_CLK_TOP_OSCX4_DISABLE                    (1 << 4)
#define AON_CMU_EN_CLK_TOP_OSCX8_DISABLE                    (1 << 5)
#define AON_CMU_EN_CLK_32K_SYS_DISABLE                      (1 << 6)
#define AON_CMU_EN_CLK_32K_WF_DISABLE                       (1 << 7)
#define AON_CMU_EN_CLK_32K_BT_DISABLE                       (1 << 8)
#define AON_CMU_EN_CLK_TOP_RC_DISABLE                       (1 << 9)
#define AON_CMU_EN_CLK_TOP_RCX2_DISABLE                     (1 << 10)
#define AON_CMU_EN_CLK_TOP_RCX4_DISABLE                     (1 << 11)
#define AON_CMU_EN_CLK_TOP_RCX8_DISABLE                     (1 << 12)
#define AON_CMU_PU_PLLBB_DISABLE                            (1 << 13)
#define AON_CMU_PU_PLLUSB_DISABLE                           (1 << 14)
#define AON_CMU_PU_RC_AON_DISABLE                           (1 << 15)
#define AON_CMU_PU_OSC_AON_DISABLE                          (1 << 16)
#define AON_CMU_PU_OSCX2_AON_DISABLE                        (1 << 17)
#define AON_CMU_PU_OSCX4_AON_DISABLE                        (1 << 18)
#define AON_CMU_PU_OSCX8_AON_DISABLE                        (1 << 19)
#define AON_CMU_EN_CLK_DCDC0_DISABLE                        (1 << 20)
#define AON_CMU_EN_BT_CLK_SYS_DISABLE                       (1 << 21)
#define AON_CMU_SEL_CLK_OSC_SYS_DISABLE                     (1 << 22)
#define AON_CMU_SEL_CLK_OSC_CODEC_DISABLE                   (1 << 23)
#define AON_CMU_SEL_CLK_OSC_BTC_DISABLE                     (1 << 24)
#define AON_CMU_SEL_CLK_OSC_AON_DISABLE                     (1 << 25)
#define AON_CMU_EN_SYS_CLK_SYS_DISABLE                      (1 << 26)
#define AON_CMU_EN_CLK_RC1M_DISABLE                         (1 << 27)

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
#define AON_CMU_LPU_AUTO_SWITCH26                           (1 << 0)
#define AON_CMU_EN_SYS_WDG_RESET                            (1 << 1)
#define AON_CMU_OSC_READY_MODE_SYS                          (1 << 2)
#define AON_CMU_SEL_PU_OSC_READY_ANA                        (1 << 3)
#define AON_CMU_OSC_READY_BYPASS_SYNC                       (1 << 4)
#define AON_CMU_SEL_SLOW_SYS_BYPASS                         (1 << 5)
#define AON_CMU_EN_BTC_WDG_RESET                            (1 << 6)
#define AON_CMU_EN_OSC_READY_MODE                           (1 << 7)
#define AON_CMU_EN_RC_READY_MODE                            (1 << 8)
#define AON_CMU_BYPASS_OSC_CNT_SYS                          (1 << 9)
#define AON_CMU_BYPASS_OSC_CNT_BTC                          (1 << 10)
#define AON_CMU_EN_WF_WDG_RESET                             (1 << 11)

// reg_01c
#define AON_CMU_EN_CLK_OUT                                  (1 << 0)
#define AON_CMU_SEL_CLK_OUT(n)                              (((n) & 0x7) << 1)
#define AON_CMU_SEL_CLK_OUT_MASK                            (0x7 << 1)
#define AON_CMU_SEL_CLK_OUT_SHIFT                           (1)
#define AON_CMU_CFG_CLK_OUT(n)                              (((n) & 0x3F) << 4)
#define AON_CMU_CFG_CLK_OUT_MASK                            (0x3F << 4)
#define AON_CMU_CFG_CLK_OUT_SHIFT                           (4)
#define AON_CMU_CFG_DIV_DCDC(n)                             (((n) & 0xF) << 10)
#define AON_CMU_CFG_DIV_DCDC_MASK                           (0xF << 10)
#define AON_CMU_CFG_DIV_DCDC_SHIFT                          (10)
#define AON_CMU_BYPASS_DIV_DCDC                             (1 << 14)
#define AON_CMU_CLK_DCDC_DRV(n)                             (((n) & 0xF) << 15)
#define AON_CMU_CLK_DCDC_DRV_MASK                           (0xF << 15)
#define AON_CMU_CLK_DCDC_DRV_SHIFT                          (15)
#define AON_CMU_SEL_TIMER_FAST(n)                           (((n) & 0x3) << 18)
#define AON_CMU_SEL_TIMER_FAST_MASK                         (0x3 << 18)
#define AON_CMU_SEL_TIMER_FAST_SHIFT                        (18)
#define AON_CMU_SEL_HCLK_OSC_AON                            (1 << 19)
#define AON_CMU_OSC_READY_MODE_BTC                          (1 << 20)
#define AON_CMU_PU_PLLADDA_AON                              (1 << 21)
#define AON_CMU_SEL_WF_PU_PLLADDA                           (1 << 22)

// reg_020
#define AON_CMU_WRITE_UNLOCK_H                              (1 << 0)
#define AON_CMU_WRITE_UNLOCK_STATUS                         (1 << 1)

// reg_034
#define AON_CMU_PU_OSC_SYS                                  (1 << 0)
#define AON_CMU_PU_OSC_BTC                                  (1 << 1)
#define AON_CMU_PU_OSC_WF                                   (1 << 2)
#define AON_CMU_PU_OSC_OTHER                                (1 << 3)
#define AON_CMU_PU_OSC_PSC                                  (1 << 4)
#define AON_CMU_PU_OSCX2_BT                                 (1 << 5)
#define AON_CMU_PU_OSCX2_SYS                                (1 << 6)
#define AON_CMU_PU_OSCX4_SYS                                (1 << 7)
#define AON_CMU_PU_OSCX4_BT                                 (1 << 8)
#define AON_CMU_PU_OSCX8_SYS                                (1 << 9)
#define AON_CMU_PU_OSCX8_BT                                 (1 << 10)
#define AON_CMU_PU_RC1M                                     (1 << 11)
#define AON_CMU_PU_OSC                                      (1 << 12)
#define AON_CMU_PU_OSCX2                                    (1 << 13)
#define AON_CMU_PU_OSCX4                                    (1 << 14)
#define AON_CMU_PU_OSCX8                                    (1 << 15)
#define AON_CMU_PU_RC                                       (1 << 16)
#define AON_CMU_PU_RC_OTHER                                 (1 << 17)
#define AON_CMU_PU_RC_PSC                                   (1 << 18)

// reg_038
#define AON_CMU_WATCHDOG_RESET                              (1 << 0)
#define AON_CMU_SOFT_GLOBLE_RESET                           (1 << 1)
#define AON_CMU_RTC_INTR_H                                  (1 << 2)
#define AON_CMU_CHG_INTR_H                                  (1 << 3)
#define AON_CMU_SOFT_BOOT_MODE(n)                           (((n) & 0xFFFFFFF) << 4)
#define AON_CMU_SOFT_BOOT_MODE_MASK                         (0xFFFFFFF << 4)
#define AON_CMU_SOFT_BOOT_MODE_SHIFT                        (4)

// reg_03c
#define AON_CMU_RESERVED(n)                                 (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_RESERVED_MASK                               (0xFFFFFFFF << 0)
#define AON_CMU_RESERVED_SHIFT                              (0)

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
#define AON_CMU_POL_SPI_CS(n)                               (((n) & 0x7) << 1)
#define AON_CMU_POL_SPI_CS_MASK                             (0x7 << 1)
#define AON_CMU_POL_SPI_CS_SHIFT                            (1)
#define AON_CMU_CFG_SPI_ARB(n)                              (((n) & 0x7) << 4)
#define AON_CMU_CFG_SPI_ARB_MASK                            (0x7 << 4)
#define AON_CMU_CFG_SPI_ARB_SHIFT                           (4)
#define AON_CMU_PU_FLASH_IO(n)                              (((n) & 0x3) << 7)
#define AON_CMU_PU_FLASH_IO_MASK                            (0x3 << 7)
#define AON_CMU_PU_FLASH_IO_SHIFT                           (7)
#define AON_CMU_PU_FLASH1_IO                                (1 << 9)
#define AON_CMU_SEL_USBPLL_CODEC                            (1 << 10)
#define AON_CMU_SEL_CLK_RC1M_AON                            (1 << 11)
#define AON_CMU_SEL_CLK_OSC_2                               (1 << 12)
#define AON_CMU_SEL_CLK_OSC_4                               (1 << 13)
#define AON_CMU_EN_CLK_SPI_ARB                              (1 << 14)
#define AON_CMU_POWER_MODE_BT_DR                            (1 << 15)
#define AON_CMU_SEL_CLK_OSCX2                               (1 << 16)
#define AON_CMU_SEL_CLK_OSCX4                               (1 << 17)
#define AON_CMU_SEL_TIMER_32K                               (1 << 18)
#define AON_CMU_PU_OSC_SYS_SEL                              (1 << 19)
#define AON_CMU_PU_OSC_WF_SEL                               (1 << 20)
#define AON_CMU_PU_OSC_BTC_SEL                              (1 << 21)
#define AON_CMU_RF_ACCESS_MODE                              (1 << 22)
#define AON_CMU_SEL_AON_MEM_PM_CTRL_AUTO_MODE               (1 << 23)
#define AON_CMU_SEL_AON_MEM_PM_CTRL_DR                      (1 << 24)
#define AON_CMU_SEL_AON_MEM_PM_CTRL_REG                     (1 << 25)
#define AON_CMU_RF_ACCESS_MODE_DR                           (1 << 26)

// reg_050
#define AON_CMU_FREE_TIMER_32K0(n)                          (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_FREE_TIMER_32K0_MASK                        (0xFFFFFFFF << 0)
#define AON_CMU_FREE_TIMER_32K0_SHIFT                       (0)

// reg_054
#define AON_CMU_FREE_TIMER_32K1(n)                          (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_FREE_TIMER_32K1_MASK                        (0xFFFFFFFF << 0)
#define AON_CMU_FREE_TIMER_32K1_SHIFT                       (0)

// reg_058
#define AON_CMU_SEL_CLK_RC1M_SYS                            (1 << 0)
#define AON_CMU_DLY_EN_RC                                   (1 << 1)
#define AON_CMU_TIMER_WTRC(n)                               (((n) & 0xF) << 2)
#define AON_CMU_TIMER_WTRC_MASK                             (0xF << 2)
#define AON_CMU_TIMER_WTRC_SHIFT                            (2)
#define AON_CMU_SEL_SLEEP_CLK                               (1 << 6)
#define AON_CMU_EN_DLY2PU                                   (1 << 7)
#define AON_CMU_EN_PU_RC1M_AUTO                             (1 << 8)
#define AON_CMU_EN_PU_FAST_GPIO                             (1 << 9)
#define AON_CMU_EN_PU_FAST_TIMER                            (1 << 10)
#define AON_CMU_SEL_CODEC_HCLK_SENS_AON                     (1 << 11)
#define AON_CMU_EN_BT_RC_WKUP                               (1 << 12)
#define AON_CMU_RESTORE_IRQ_MASK                            (1 << 13)
#define AON_CMU_RC_SEL_EN                                   (1 << 14)
#define AON_CMU_EN_PU_RC1M_FAST                             (1 << 15)
#define AON_CMU_EN_PU_RC_FAST                               (1 << 16)
#define AON_CMU_SEL_CLK_RC1M(n)                             (((n) & 0x3) << 17)
#define AON_CMU_SEL_CLK_RC1M_MASK                           (0x3 << 17)
#define AON_CMU_SEL_CLK_RC1M_SHIFT                          (17)
#define AON_CMU_OSC_READY_AON_SYNC                          (1 << 19)
#define AON_CMU_REG_BTAON_SAMP_NEW                          (1 << 20)
#define AON_CMU_EN_OSCX2_SRC_CLK_DR                         (1 << 21)
#define AON_CMU_EN_OSCX4_SRC_CLK_DR                         (1 << 22)
#define AON_CMU_EN_OSCX2_SRC_CLK_REG                        (1 << 23)
#define AON_CMU_EN_OSCX4_SRC_CLK_REG                        (1 << 24)
#define AON_CMU_GPIO_LEVEL_INTR_SEL_LOW                     (1 << 25)

// reg_05c
#define AON_CMU_MASK_GPIO_PU_RC1M_PART0(n)                  (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MASK_GPIO_PU_RC1M_PART0_MASK                (0xFFFFFFFF << 0)
#define AON_CMU_MASK_GPIO_PU_RC1M_PART0_SHIFT               (0)

// reg_060
#define AON_CMU_MASK_GPIO_PU_RC1M_PART1(n)                  (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MASK_GPIO_PU_RC1M_PART1_MASK                (0xFFFFFFFF << 0)
#define AON_CMU_MASK_GPIO_PU_RC1M_PART1_SHIFT               (0)

// reg_064
#define AON_CMU_TIMER_WT24(n)                               (((n) & 0x7FFF) << 0)
#define AON_CMU_TIMER_WT24_MASK                             (0x7FFF << 0)
#define AON_CMU_TIMER_WT24_SHIFT                            (0)
#define AON_CMU_TIMER_WT24_EN                               (1 << 15)
#define AON_CMU_EN_PU_FAST_SYS_PSC                          (1 << 16)
#define AON_CMU_EN_PU_FAST_WF_PSC                           (1 << 17)
#define AON_CMU_EN_PU_FAST_BTC_PSC                          (1 << 18)

// reg_068
#define AON_CMU_TIMER_PU_OSC_BT(n)                          (((n) & 0x7FFF) << 0)
#define AON_CMU_TIMER_PU_OSC_BT_MASK                        (0x7FFF << 0)
#define AON_CMU_TIMER_PU_OSC_BT_SHIFT                       (0)
#define AON_CMU_TIMER_EN_OSC_BT(n)                          (((n) & 0x7FFF) << 15)
#define AON_CMU_TIMER_EN_OSC_BT_MASK                        (0x7FFF << 15)
#define AON_CMU_TIMER_EN_OSC_BT_SHIFT                       (15)
#define AON_CMU_BT_TIMER_WT26_EN                            (1 << 30)

// reg_06c
#define AON_CMU_TIMER_PU_OSC_WF(n)                          (((n) & 0x7FFF) << 0)
#define AON_CMU_TIMER_PU_OSC_WF_MASK                        (0x7FFF << 0)
#define AON_CMU_TIMER_PU_OSC_WF_SHIFT                       (0)
#define AON_CMU_TIMER_EN_OSC_WF(n)                          (((n) & 0x7FFF) << 15)
#define AON_CMU_TIMER_EN_OSC_WF_MASK                        (0x7FFF << 15)
#define AON_CMU_TIMER_EN_OSC_WF_SHIFT                       (15)

// reg_070
#define AON_CMU_SEL_128_MCU                                 (1 << 0)
#define AON_CMU_SEL_192_MCU                                 (1 << 1)
#define AON_CMU_SEL_128_CODEC                               (1 << 2)
#define AON_CMU_SEL_192_CODEC                               (1 << 3)
#define AON_CMU_SEL_192_AON_SRC                             (1 << 4)
#define AON_CMU_SEL_VAD_CLK_SRC                             (1 << 5)
#define AON_CMU_CFG_DIV_SARADC_CLK(n)                       (((n) & 0x7) << 6)
#define AON_CMU_CFG_DIV_SARADC_CLK_MASK                     (0x7 << 6)
#define AON_CMU_CFG_DIV_SARADC_CLK_SHIFT                    (6)
#define AON_CMU_BYPASS_DIV_VAD_SARADC_CLK                   (1 << 9)
#define AON_CMU_EN_AON_VAD_CLK                              (1 << 10)
#define AON_CMU_SEL_VAD_I2S                                 (1 << 11)
#define AON_CMU_CODEC_I2S_OENB_DR                           (1 << 12)
#define AON_CMU_CODEC_I2S_OENB_REG                          (1 << 13)
#define AON_CMU_EN_CLK_SPI_ARB_WFRF                         (1 << 14)
#define AON_CMU_CFG_SPI_ARB_WFRF(n)                         (((n) & 0x7) << 15)
#define AON_CMU_CFG_SPI_ARB_WFRF_MASK                       (0x7 << 15)
#define AON_CMU_CFG_SPI_ARB_WFRF_SHIFT                      (15)
#define AON_CMU_SEL_CLK_SPI_ARB_WFRF_OSCX2                  (1 << 18)
#define AON_CMU_SEL_CLK_SPI_ARB_WFRF_OSCX4                  (1 << 19)
#define AON_CMU_CODEC_I2S_OENB_1_DR                         (1 << 20)
#define AON_CMU_CODEC_I2S_OENB_1_REG                        (1 << 21)
#define AON_CMU_NOR_SPIFLASH0_RCLK_DLY_RANGE_PATCH          (1 << 22)
#define AON_CMU_NOR_SPIFLASH1_RCLK_DLY_RANGE_PATCH          (1 << 23)

// reg_074
#define AON_CMU_OSC_MCU_ON                                  (1 << 0)
#define AON_CMU_OSC_WF_ON                                   (1 << 1)
#define AON_CMU_OSC_BTC_ON                                  (1 << 2)
#define AON_CMU_OSCX4_BTC_ON                                (1 << 3)
#define AON_CMU_OSCX2_PSC_ON                                (1 << 4)
#define AON_CMU_OSCX4_PSC_ON                                (1 << 5)
#define AON_CMU_OSCX2_OTHR_ON                               (1 << 6)
#define AON_CMU_OSCX4_OTHR_ON                               (1 << 7)
#define AON_CMU_OSCX8_OTHR_ON                               (1 << 8)
#define AON_CMU_SEL_32K_PSC                                 (1 << 9)
#define AON_CMU_SYS_SPI_ACCESS_BTRF_CSN_SEL                 (1 << 10)
#define AON_CMU_SYS_SPI_ACCESS_WFRF_CSN_SEL                 (1 << 11)
#define AON_CMU_SYS_SPI_ACCESS_PMU_CSN_SEL                  (1 << 12)
#define AON_CMU_POL_SPI_CS_WF_PMU                           (1 << 13)
#define AON_CMU_CFG_SPI_ARB_PMU(n)                          (((n) & 0x7) << 14)
#define AON_CMU_CFG_SPI_ARB_PMU_MASK                        (0x7 << 14)
#define AON_CMU_CFG_SPI_ARB_PMU_SHIFT                       (14)

// reg_078
#define AON_CMU_TIMER_WT24_SYS(n)                           (((n) & 0x1FFF) << 0)
#define AON_CMU_TIMER_WT24_SYS_MASK                         (0x1FFF << 0)
#define AON_CMU_TIMER_WT24_SYS_SHIFT                        (0)
#define AON_CMU_SEL_SLEEP_CLK_SYS                           (1 << 13)
#define AON_CMU_EN_PU_FAST_SYS                              (1 << 14)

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

// reg_088
#define AON_CMU_REG_TIMER_NORMAL2SLEEP(n)                   (((n) & 0xFFFF) << 0)
#define AON_CMU_REG_TIMER_NORMAL2SLEEP_MASK                 (0xFFFF << 0)
#define AON_CMU_REG_TIMER_NORMAL2SLEEP_SHIFT                (0)
#define AON_CMU_REG_TIMER_SLEEP2NORMAL(n)                   (((n) & 0xFFFF) << 16)
#define AON_CMU_REG_TIMER_SLEEP2NORMAL_MASK                 (0xFFFF << 16)
#define AON_CMU_REG_TIMER_SLEEP2NORMAL_SHIFT                (16)

// reg_08c
#define AON_CMU_REG_TIMER_EN                                (1 << 0)
#define AON_CMU_REG_WAKEUP_INTR_EN                          (1 << 1)
#define AON_CMU_REG_WAKEUP_INTR_AUTO_CLR_EN                 (1 << 2)
#define AON_CMU_CFG_DIV_AON_WAKEUP_WF(n)                    (((n) & 0x1F) << 3)
#define AON_CMU_CFG_DIV_AON_WAKEUP_WF_MASK                  (0x1F << 3)
#define AON_CMU_CFG_DIV_AON_WAKEUP_WF_SHIFT                 (3)
#define AON_CMU_BYPASS_DIV_AON_WAKEUP_WF                    (1 << 8)
#define AON_CMU_CURRENT_WAKEUP_STATUS                       (1 << 9)
#define AON_CMU_CURRENT_TIMER_COUNT(n)                      (((n) & 0xFFFF) << 10)
#define AON_CMU_CURRENT_TIMER_COUNT_MASK                    (0xFFFF << 10)
#define AON_CMU_CURRENT_TIMER_COUNT_SHIFT                   (10)

// reg_090
#define AON_CMU_REG_WAKEUP_INTR_CLR                         (1 << 0)

// reg_09c
#define AON_CMU_COEX_RF_DIS_FROM_IOMUX                      (1 << 0)
#define AON_CMU_COEX_RF_DIS_BT_IN_AON                       (1 << 1)
#define AON_CMU_COEX_EXT_BT_STATUS_EN                       (1 << 2)
#define AON_CMU_COEX_EXT_DIS_2G4_DR                         (1 << 3)
#define AON_CMU_COEX_EXT_DIS_2G4_VAL                        (1 << 4)
#define AON_CMU_COEX_EXT_DIS_5G_DR                          (1 << 5)
#define AON_CMU_COEX_EXT_DIS_5G_VAL                         (1 << 6)
#define AON_CMU_CFG_EXT_LTE_COEX_EN                         (1 << 7)
#define AON_CMU_CFG_DIS_BT_WHEN_DIS2G4                      (1 << 8)
#define AON_CMU_CFG_DIS_BT_WHEN_LTETX                       (1 << 9)
#define AON_CMU_CFG_DIS_BT_WHEN_LTERX                       (1 << 10)

// reg_0a0
#define AON_CMU_EN_CLK_OSC_CODEC_ENABLE                     (1 << 0)
#define AON_CMU_EN_CLK_OSCX2_CODEC_ENABLE                   (1 << 1)
#define AON_CMU_EN_CLK_OSCX4_CODEC_ENABLE                   (1 << 2)
#define AON_CMU_EN_CLK_OSCX8_CODEC_ENABLE                   (1 << 3)
#define AON_CMU_EN_CLK_PLL_CODEC_ENABLE                     (1 << 4)
#define AON_CMU_EN_CLK_RC1M_SYS_ENABLE                      (1 << 5)
#define AON_CMU_RC1M_AUTO_SYS_ENABLE                        (1 << 6)
#define AON_CMU_EN_CLK_AON_SYS_ENABLE                       (1 << 7)
#define AON_CMU_EN_CLK_AON_BTC_ENABLE                       (1 << 8)
#define AON_CMU_EN_HCLK_SYS_AON_ENABLE                      (1 << 9)
#define AON_CMU_PU_RC1M_AON_ENABLE                          (1 << 10)
#define AON_CMU_EN_64_DIG_ENABLE                            (1 << 11)
#define AON_CMU_EN_128_DIG_ENABLE                           (1 << 12)
#define AON_CMU_OSC_AUTO_SYS_ENABLE                         (1 << 13)
#define AON_CMU_EN_CLK_OSCD2_ENABLE                         (1 << 14)
#define AON_CMU_EN_CLK_AON_WF_ENABLE                        (1 << 15)
#define AON_CMU_EN_CLK_BBPLL_1_ENABLE                       (1 << 16)
#define AON_CMU_EN_CLK_USBPLL_1_ENABLE                      (1 << 17)
#define AON_CMU_EN_CLK_RC_1_ENABLE                          (1 << 18)
#define AON_CMU_EN_CLK_BBPLL_HS_SYS_ENABLE                  (1 << 19)
#define AON_CMU_EN_CLK_USBPLL_HS_SYS_ENABLE                 (1 << 20)
#define AON_CMU_EN_CLK_RC_HS_SYS_ENABLE                     (1 << 21)
#define AON_CMU_EN_CLK_PLL_HS_SYS_ENABLE                    (1 << 22)

// reg_0a4
#define AON_CMU_EN_CLK_OSC_CODEC_DISABLE                    (1 << 0)
#define AON_CMU_EN_CLK_OSCX2_CODEC_DISABLE                  (1 << 1)
#define AON_CMU_EN_CLK_OSCX4_CODEC_DISABLE                  (1 << 2)
#define AON_CMU_EN_CLK_OSCX8_CODEC_DISABLE                  (1 << 3)
#define AON_CMU_EN_CLK_PLL_CODEC_DISABLE                    (1 << 4)
#define AON_CMU_EN_CLK_RC1M_SYS_DISABLE                     (1 << 5)
#define AON_CMU_RC1M_AUTO_SYS_DISABLE                       (1 << 6)
#define AON_CMU_EN_CLK_AON_SYS_DISABLE                      (1 << 7)
#define AON_CMU_EN_CLK_AON_BTC_DISABLE                      (1 << 8)
#define AON_CMU_EN_HCLK_SYS_AON_DISABLE                     (1 << 9)
#define AON_CMU_PU_RC1M_AON_DISABLE                         (1 << 10)
#define AON_CMU_EN_64_DIG_DISABLE                           (1 << 11)
#define AON_CMU_EN_128_DIG_DISABLE                          (1 << 12)
#define AON_CMU_OSC_AUTO_SYS_DISABLE                        (1 << 13)
#define AON_CMU_EN_CLK_OSCD2_DISABLE                        (1 << 14)
#define AON_CMU_EN_CLK_AON_WF_DISABLE                       (1 << 15)
#define AON_CMU_EN_CLK_BBPLL_1_DISABLE                      (1 << 16)
#define AON_CMU_EN_CLK_USBPLL_1_DISABLE                     (1 << 17)
#define AON_CMU_EN_CLK_RC_1_DISABLE                         (1 << 18)
#define AON_CMU_EN_CLK_BBPLL_HS_SYS_DISABLE                 (1 << 19)
#define AON_CMU_EN_CLK_USBPLL_HS_SYS_DISABLE                (1 << 20)
#define AON_CMU_EN_CLK_RC_HS_SYS_DISABLE                    (1 << 21)
#define AON_CMU_EN_CLK_PLL_HS_SYS_DISABLE                   (1 << 22)

// reg_0a8
#define AON_CMU_VTOR_M55_CORE0(n)                           (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_M55_CORE0_MASK                         (0x1FFFFFF << 7)
#define AON_CMU_VTOR_M55_CORE0_SHIFT                        (7)

// reg_0b4
#define AON_CMU_VTOR_M55_CORE1(n)                           (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_M55_CORE1_MASK                         (0x1FFFFFF << 7)
#define AON_CMU_VTOR_M55_CORE1_SHIFT                        (7)

// reg_0b8
#define AON_CMU_APSRAM_DRAM_PDN(n)                          (((n) & 0x3) << 0)
#define AON_CMU_APSRAM_DRAM_PDN_MASK                        (0x3 << 0)
#define AON_CMU_APSRAM_DRAM_PDN_SHIFT                       (0)
#define AON_CMU_APSRAM_DRAM_RESETB                          (1 << 2)
#define AON_CMU_APSRAM_DRAM_WLACT(n)                        (((n) & 0xFF) << 3)
#define AON_CMU_APSRAM_DRAM_WLACT_MASK                      (0xFF << 3)
#define AON_CMU_APSRAM_DRAM_WLACT_SHIFT                     (3)
#define AON_CMU_APSRAM_DRAM_PDN_DR                          (1 << 11)
#define AON_CMU_APSRAM_DRAM_RESETB_DR                       (1 << 12)
#define AON_CMU_APSRAM_DRAM_WLACT_DR                        (1 << 13)

// reg_0bc
#define AON_CMU_PU_RF_INTERFACE_DR                          (1 << 0)
#define AON_CMU_PU_RF_INTERFACE_REG                         (1 << 1)
#define AON_CMU_REG_WFRF_INTF_AUTO_MODE(n)                  (((n) & 0x3) << 2)
#define AON_CMU_REG_WFRF_INTF_AUTO_MODE_MASK                (0x3 << 2)
#define AON_CMU_REG_WFRF_INTF_AUTO_MODE_SHIFT               (2)
#define AON_CMU_REG_WFRF_INTF_PSW_EN                        (1 << 4)
#define AON_CMU_MDLL_ERROR                                  (1 << 5)

// reg_0c0
#define AON_CMU_SYS_SRAM_SP_MCS(n)                          (((n) & 0x7) << 0)
#define AON_CMU_SYS_SRAM_SP_MCS_MASK                        (0x7 << 0)
#define AON_CMU_SYS_SRAM_SP_MCS_SHIFT                       (0)
#define AON_CMU_SYS_SRAM_SP_MCSW(n)                         (((n) & 0x3) << 3)
#define AON_CMU_SYS_SRAM_SP_MCSW_MASK                       (0x3 << 3)
#define AON_CMU_SYS_SRAM_SP_MCSW_SHIFT                      (3)
#define AON_CMU_SYS_SRAM_SP_ADME(n)                         (((n) & 0x7) << 5)
#define AON_CMU_SYS_SRAM_SP_ADME_MASK                       (0x7 << 5)
#define AON_CMU_SYS_SRAM_SP_ADME_SHIFT                      (5)
#define AON_CMU_SYS_SRAM_SP_WRME(n)                         (((n) & 0x3) << 8)
#define AON_CMU_SYS_SRAM_SP_WRME_MASK                       (0x3 << 8)
#define AON_CMU_SYS_SRAM_SP_WRME_SHIFT                      (8)
#define AON_CMU_BTC_SRAM_SP_MCS(n)                          (((n) & 0x7) << 10)
#define AON_CMU_BTC_SRAM_SP_MCS_MASK                        (0x7 << 10)
#define AON_CMU_BTC_SRAM_SP_MCS_SHIFT                       (10)
#define AON_CMU_BTC_SRAM_SP_MCSW(n)                         (((n) & 0x3) << 13)
#define AON_CMU_BTC_SRAM_SP_MCSW_MASK                       (0x3 << 13)
#define AON_CMU_BTC_SRAM_SP_MCSW_SHIFT                      (13)
#define AON_CMU_BTC_SRAM_SP_ADME(n)                         (((n) & 0x7) << 15)
#define AON_CMU_BTC_SRAM_SP_ADME_MASK                       (0x7 << 15)
#define AON_CMU_BTC_SRAM_SP_ADME_SHIFT                      (15)
#define AON_CMU_BTC_SRAM_SP_WRME(n)                         (((n) & 0x3) << 18)
#define AON_CMU_BTC_SRAM_SP_WRME_MASK                       (0x3 << 18)
#define AON_CMU_BTC_SRAM_SP_WRME_SHIFT                      (18)
#define AON_CMU_WF_SRAM_SP_MCS(n)                           (((n) & 0x7) << 20)
#define AON_CMU_WF_SRAM_SP_MCS_MASK                         (0x7 << 20)
#define AON_CMU_WF_SRAM_SP_MCS_SHIFT                        (20)
#define AON_CMU_WF_SRAM_SP_MCSW(n)                          (((n) & 0x3) << 23)
#define AON_CMU_WF_SRAM_SP_MCSW_MASK                        (0x3 << 23)
#define AON_CMU_WF_SRAM_SP_MCSW_SHIFT                       (23)
#define AON_CMU_WF_SRAM_SP_ADME(n)                          (((n) & 0x7) << 25)
#define AON_CMU_WF_SRAM_SP_ADME_MASK                        (0x7 << 25)
#define AON_CMU_WF_SRAM_SP_ADME_SHIFT                       (25)
#define AON_CMU_WF_SRAM_SP_WRME(n)                          (((n) & 0x3) << 28)
#define AON_CMU_WF_SRAM_SP_WRME_MASK                        (0x3 << 28)
#define AON_CMU_WF_SRAM_SP_WRME_SHIFT                       (28)

// reg_0c4
#define AON_CMU_SOFT_RSTN_MCU_PULSE                         (1 << 0)
#define AON_CMU_SOFT_RSTN_CODEC_PULSE                       (1 << 1)
#define AON_CMU_SOFT_RSTN_BT_PULSE                          (1 << 2)
#define AON_CMU_SOFT_RSTN_MCUCPU0_PULSE                     (1 << 3)
#define AON_CMU_SOFT_RSTN_MCUCPU1_PULSE                     (1 << 4)
#define AON_CMU_SOFT_RSTN_BTCPU_PULSE                       (1 << 5)
#define AON_CMU_SOFT_RSTN_WF_PULSE                          (1 << 6)
#define AON_CMU_SOFT_RSTN_MCUCPU2_PULSE                     (1 << 7)
#define AON_CMU_SOFT_RSTN_WF_CPU_PULSE                      (1 << 8)
#define AON_CMU_SOFT_RSTN_VAD_PULSE                         (1 << 9)
#define AON_CMU_GLOBAL_RESETN_PULSE                         (1 << 10)

// reg_0c8
#define AON_CMU_SOFT_RSTN_MCU_SET                           (1 << 0)
#define AON_CMU_SOFT_RSTN_CODEC_SET                         (1 << 1)
#define AON_CMU_SOFT_RSTN_BT_SET                            (1 << 2)
#define AON_CMU_SOFT_RSTN_MCUCPU0_SET                       (1 << 3)
#define AON_CMU_SOFT_RSTN_MCUCPU1_SET                       (1 << 4)
#define AON_CMU_SOFT_RSTN_BTCPU_SET                         (1 << 5)
#define AON_CMU_SOFT_RSTN_WF_SET                            (1 << 6)
#define AON_CMU_SOFT_RSTN_MCUCPU2_SET                       (1 << 7)
#define AON_CMU_SOFT_RSTN_WF_CPU_SET                        (1 << 8)
#define AON_CMU_SOFT_RSTN_VAD_SET                           (1 << 9)
#define AON_CMU_GLOBAL_RESETN_SET                           (1 << 10)

// reg_0cc
#define AON_CMU_SOFT_RSTN_MCU_CLR                           (1 << 0)
#define AON_CMU_SOFT_RSTN_CODEC_CLR                         (1 << 1)
#define AON_CMU_SOFT_RSTN_BT_CLR                            (1 << 2)
#define AON_CMU_SOFT_RSTN_MCUCPU0_CLR                       (1 << 3)
#define AON_CMU_SOFT_RSTN_MCUCPU1_CLR                       (1 << 4)
#define AON_CMU_SOFT_RSTN_BTCPU_CLR                         (1 << 5)
#define AON_CMU_SOFT_RSTN_WF_CLR                            (1 << 6)
#define AON_CMU_SOFT_RSTN_MCUCPU2_CLR                       (1 << 7)
#define AON_CMU_SOFT_RSTN_WF_CPU_CLR                        (1 << 8)
#define AON_CMU_SOFT_RSTN_VAD_CLR                           (1 << 9)
#define AON_CMU_GLOBAL_RESETN_CLR                           (1 << 10)

// reg_0d0
#define AON_CMU_FLASH0_IODRV(n)                             (((n) & 0x7) << 0)
#define AON_CMU_FLASH0_IODRV_MASK                           (0x7 << 0)
#define AON_CMU_FLASH0_IODRV_SHIFT                          (0)
#define AON_CMU_FLASH0_IOEN_DR                              (1 << 7)
#define AON_CMU_FLASH0_IOEN(n)                              (((n) & 0xFF) << 8)
#define AON_CMU_FLASH0_IOEN_MASK                            (0xFF << 8)
#define AON_CMU_FLASH0_IOEN_SHIFT                           (8)
#define AON_CMU_FLASH1_IODRV(n)                             (((n) & 0x7) << 16)
#define AON_CMU_FLASH1_IODRV_MASK                           (0x7 << 16)
#define AON_CMU_FLASH1_IODRV_SHIFT                          (16)
#define AON_CMU_FLASH1_IOEN_DR                              (1 << 23)
#define AON_CMU_FLASH1_IOEN(n)                              (((n) & 0xFF) << 24)
#define AON_CMU_FLASH1_IOEN_MASK                            (0xFF << 24)
#define AON_CMU_FLASH1_IOEN_SHIFT                           (24)

// reg_0d4
#define AON_CMU_SHAREMEM_C_0_CFG_SEL(n)                     (((n) & 0x7) << 0)
#define AON_CMU_SHAREMEM_C_0_CFG_SEL_MASK                   (0x7 << 0)
#define AON_CMU_SHAREMEM_C_0_CFG_SEL_SHIFT                  (0)
#define AON_CMU_SHAREMEM_C_1_CFG_SEL(n)                     (((n) & 0x7) << 3)
#define AON_CMU_SHAREMEM_C_1_CFG_SEL_MASK                   (0x7 << 3)
#define AON_CMU_SHAREMEM_C_1_CFG_SEL_SHIFT                  (3)
#define AON_CMU_SHAREMEM_C_2_CFG_SEL(n)                     (((n) & 0x7) << 6)
#define AON_CMU_SHAREMEM_C_2_CFG_SEL_MASK                   (0x7 << 6)
#define AON_CMU_SHAREMEM_C_2_CFG_SEL_SHIFT                  (6)
#define AON_CMU_SHAREMEM_C_3_CFG_SEL(n)                     (((n) & 0x7) << 9)
#define AON_CMU_SHAREMEM_C_3_CFG_SEL_MASK                   (0x7 << 9)
#define AON_CMU_SHAREMEM_C_3_CFG_SEL_SHIFT                  (9)
#define AON_CMU_SHAREMEM_C_4_CFG_SEL(n)                     (((n) & 0x7) << 12)
#define AON_CMU_SHAREMEM_C_4_CFG_SEL_MASK                   (0x7 << 12)
#define AON_CMU_SHAREMEM_C_4_CFG_SEL_SHIFT                  (12)

// reg_0d8
#define AON_CMU_TIMER_WT26_BTC(n)                           (((n) & 0xFF) << 0)
#define AON_CMU_TIMER_WT26_BTC_MASK                         (0xFF << 0)
#define AON_CMU_TIMER_WT26_BTC_SHIFT                        (0)

// reg_0dc
#define AON_CMU_SHAREMEM_A_RAM_BLK00_SEL(n)                 (((n) & 0x7) << 0)
#define AON_CMU_SHAREMEM_A_RAM_BLK00_SEL_MASK               (0x7 << 0)
#define AON_CMU_SHAREMEM_A_RAM_BLK00_SEL_SHIFT              (0)
#define AON_CMU_SHAREMEM_A_RAM_BLK01_SEL(n)                 (((n) & 0x7) << 3)
#define AON_CMU_SHAREMEM_A_RAM_BLK01_SEL_MASK               (0x7 << 3)
#define AON_CMU_SHAREMEM_A_RAM_BLK01_SEL_SHIFT              (3)
#define AON_CMU_SHAREMEM_A_RAM_BLK02_SEL(n)                 (((n) & 0x7) << 6)
#define AON_CMU_SHAREMEM_A_RAM_BLK02_SEL_MASK               (0x7 << 6)
#define AON_CMU_SHAREMEM_A_RAM_BLK02_SEL_SHIFT              (6)
#define AON_CMU_SHAREMEM_A_RAM_BLK03_SEL(n)                 (((n) & 0x7) << 9)
#define AON_CMU_SHAREMEM_A_RAM_BLK03_SEL_MASK               (0x7 << 9)
#define AON_CMU_SHAREMEM_A_RAM_BLK03_SEL_SHIFT              (9)
#define AON_CMU_SHAREMEM_A_RAM_BLK04_SEL(n)                 (((n) & 0x7) << 12)
#define AON_CMU_SHAREMEM_A_RAM_BLK04_SEL_MASK               (0x7 << 12)
#define AON_CMU_SHAREMEM_A_RAM_BLK04_SEL_SHIFT              (12)
#define AON_CMU_SHAREMEM_A_RAM_BLK05_SEL(n)                 (((n) & 0x7) << 15)
#define AON_CMU_SHAREMEM_A_RAM_BLK05_SEL_MASK               (0x7 << 15)
#define AON_CMU_SHAREMEM_A_RAM_BLK05_SEL_SHIFT              (15)
#define AON_CMU_SHAREMEM_A_RAM_BLK06_SEL(n)                 (((n) & 0x7) << 18)
#define AON_CMU_SHAREMEM_A_RAM_BLK06_SEL_MASK               (0x7 << 18)
#define AON_CMU_SHAREMEM_A_RAM_BLK06_SEL_SHIFT              (18)
#define AON_CMU_SHAREMEM_A_RAM_BLK07_SEL(n)                 (((n) & 0x7) << 21)
#define AON_CMU_SHAREMEM_A_RAM_BLK07_SEL_MASK               (0x7 << 21)
#define AON_CMU_SHAREMEM_A_RAM_BLK07_SEL_SHIFT              (21)

// reg_0e0
#define AON_CMU_SHAREMEM_A_RAM_BLK10_SEL(n)                 (((n) & 0x7) << 0)
#define AON_CMU_SHAREMEM_A_RAM_BLK10_SEL_MASK               (0x7 << 0)
#define AON_CMU_SHAREMEM_A_RAM_BLK10_SEL_SHIFT              (0)
#define AON_CMU_SHAREMEM_A_RAM_BLK11_SEL(n)                 (((n) & 0x7) << 3)
#define AON_CMU_SHAREMEM_A_RAM_BLK11_SEL_MASK               (0x7 << 3)
#define AON_CMU_SHAREMEM_A_RAM_BLK11_SEL_SHIFT              (3)
#define AON_CMU_SHAREMEM_A_RAM_BLK12_SEL(n)                 (((n) & 0x7) << 6)
#define AON_CMU_SHAREMEM_A_RAM_BLK12_SEL_MASK               (0x7 << 6)
#define AON_CMU_SHAREMEM_A_RAM_BLK12_SEL_SHIFT              (6)
#define AON_CMU_SHAREMEM_A_RAM_BLK13_SEL(n)                 (((n) & 0x7) << 9)
#define AON_CMU_SHAREMEM_A_RAM_BLK13_SEL_MASK               (0x7 << 9)
#define AON_CMU_SHAREMEM_A_RAM_BLK13_SEL_SHIFT              (9)
#define AON_CMU_SHAREMEM_A_RAM_BLK14_SEL(n)                 (((n) & 0x7) << 12)
#define AON_CMU_SHAREMEM_A_RAM_BLK14_SEL_MASK               (0x7 << 12)
#define AON_CMU_SHAREMEM_A_RAM_BLK14_SEL_SHIFT              (12)
#define AON_CMU_SHAREMEM_A_RAM_BLK15_SEL(n)                 (((n) & 0x7) << 15)
#define AON_CMU_SHAREMEM_A_RAM_BLK15_SEL_MASK               (0x7 << 15)
#define AON_CMU_SHAREMEM_A_RAM_BLK15_SEL_SHIFT              (15)
#define AON_CMU_SHAREMEM_A_RAM_BLK16_SEL(n)                 (((n) & 0x7) << 18)
#define AON_CMU_SHAREMEM_A_RAM_BLK16_SEL_MASK               (0x7 << 18)
#define AON_CMU_SHAREMEM_A_RAM_BLK16_SEL_SHIFT              (18)
#define AON_CMU_SHAREMEM_A_RAM_BLK17_SEL(n)                 (((n) & 0x7) << 21)
#define AON_CMU_SHAREMEM_A_RAM_BLK17_SEL_MASK               (0x7 << 21)
#define AON_CMU_SHAREMEM_A_RAM_BLK17_SEL_SHIFT              (21)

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

// reg_0fc
#define AON_CMU_EFUSE(n)                                    (((n) & 0xFFFF) << 0)
#define AON_CMU_EFUSE_MASK                                  (0xFFFF << 0)
#define AON_CMU_EFUSE_SHIFT                                 (0)
#define AON_CMU_EFUSE_LOCK                                  (1 << 31)

// reg_100
#define AON_CMU_MEMSC0                                      (1 << 0)

// reg_104
#define AON_CMU_MEMSC1                                      (1 << 0)

// reg_108
#define AON_CMU_MEMSC2                                      (1 << 0)

// reg_10c
#define AON_CMU_MEMSC3                                      (1 << 0)

// reg_110
#define AON_CMU_MEMSC4                                      (1 << 0)

// reg_114
#define AON_CMU_MEMSC5                                      (1 << 0)

// reg_118
#define AON_CMU_MEMSC6                                      (1 << 0)

// reg_11c
#define AON_CMU_MEMSC7                                      (1 << 0)

// reg_120
#define AON_CMU_MEMSC8                                      (1 << 0)

// reg_124
#define AON_CMU_MEMSC9                                      (1 << 0)

// reg_128
#define AON_CMU_MEMSC10                                     (1 << 0)

// reg_12c
#define AON_CMU_MEMSC11                                     (1 << 0)

// reg_130
#define AON_CMU_MEMSC12                                     (1 << 0)

// reg_134
#define AON_CMU_MEMSC13                                     (1 << 0)

// reg_138
#define AON_CMU_MEMSC14                                     (1 << 0)

// reg_13c
#define AON_CMU_MEMSC15                                     (1 << 0)

// reg_140
#define AON_CMU_MEMSC_STATUS0                               (1 << 0)
#define AON_CMU_MEMSC_STATUS1                               (1 << 1)
#define AON_CMU_MEMSC_STATUS2                               (1 << 2)
#define AON_CMU_MEMSC_STATUS3                               (1 << 3)
#define AON_CMU_MEMSC_STATUS4                               (1 << 4)
#define AON_CMU_MEMSC_STATUS5                               (1 << 5)
#define AON_CMU_MEMSC_STATUS6                               (1 << 6)
#define AON_CMU_MEMSC_STATUS7                               (1 << 7)
#define AON_CMU_MEMSC_STATUS8                               (1 << 8)
#define AON_CMU_MEMSC_STATUS9                               (1 << 9)
#define AON_CMU_MEMSC_STATUS10                              (1 << 10)
#define AON_CMU_MEMSC_STATUS11                              (1 << 11)
#define AON_CMU_MEMSC_STATUS12                              (1 << 12)
#define AON_CMU_MEMSC_STATUS13                              (1 << 13)
#define AON_CMU_MEMSC_STATUS14                              (1 << 14)
#define AON_CMU_MEMSC_STATUS15                              (1 << 15)

// reg_14c
#define AON_CMU_DEBUG3(n)                                   (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_DEBUG3_MASK                                 (0xFFFFFFFF << 0)
#define AON_CMU_DEBUG3_SHIFT                                (0)

// reg_150
#define AON_CMU_SHAREMEM_B_RAM_BLK00_SEL(n)                 (((n) & 0x7) << 0)
#define AON_CMU_SHAREMEM_B_RAM_BLK00_SEL_MASK               (0x7 << 0)
#define AON_CMU_SHAREMEM_B_RAM_BLK00_SEL_SHIFT              (0)
#define AON_CMU_SHAREMEM_B_RAM_BLK01_SEL(n)                 (((n) & 0x7) << 3)
#define AON_CMU_SHAREMEM_B_RAM_BLK01_SEL_MASK               (0x7 << 3)
#define AON_CMU_SHAREMEM_B_RAM_BLK01_SEL_SHIFT              (3)
#define AON_CMU_SHAREMEM_B_RAM_BLK02_SEL(n)                 (((n) & 0x7) << 6)
#define AON_CMU_SHAREMEM_B_RAM_BLK02_SEL_MASK               (0x7 << 6)
#define AON_CMU_SHAREMEM_B_RAM_BLK02_SEL_SHIFT              (6)
#define AON_CMU_SHAREMEM_B_RAM_BLK03_SEL(n)                 (((n) & 0x7) << 9)
#define AON_CMU_SHAREMEM_B_RAM_BLK03_SEL_MASK               (0x7 << 9)
#define AON_CMU_SHAREMEM_B_RAM_BLK03_SEL_SHIFT              (9)

// reg_15c
#define AON_CMU_M55_WICCONTROL(n)                           (((n) & 0x3) << 0)
#define AON_CMU_M55_WICCONTROL_MASK                         (0x3 << 0)
#define AON_CMU_M55_WICCONTROL_SHIFT                        (0)

// reg_160
#define AON_CMU_SEL_WF_PLL_DIV_BYPASS                       (1 << 0)
#define AON_CMU_SEL_WF_PLL_SRC                              (1 << 1)
#define AON_CMU_CFG_DIV_WF_PLL(n)                           (((n) & 0x3) << 2)
#define AON_CMU_CFG_DIV_WF_PLL_MASK                         (0x3 << 2)
#define AON_CMU_CFG_DIV_WF_PLL_SHIFT                        (2)
#define AON_CMU_EN_WF_REF_CLK                               (1 << 4)
#define AON_CMU_EN_WF_USBPLL_CLK                            (1 << 5)
#define AON_CMU_EN_PLL_WF_AON                               (1 << 6)
#define AON_CMU_EN_PLLUSB_WF_MASK                           (1 << 7)

// reg_164
#define AON_CMU_VTOR_WF(n)                                  (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_WF_MASK                                (0x1FFFFFF << 7)
#define AON_CMU_VTOR_WF_SHIFT                               (7)

// reg_168
#define AON_CMU_VTOR_BTC(n)                                 (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_BTC_MASK                               (0x1FFFFFF << 7)
#define AON_CMU_VTOR_BTC_SHIFT                              (7)

// reg_16c
#define AON_CMU_VAD_ROM_PDE                                 (1 << 0)
#define AON_CMU_VAD_RF_SP_PDE                               (1 << 1)
#define AON_CMU_VAD_RF_SP_RET                               (1 << 2)
#define AON_CMU_VAD_RF_2P_PDE                               (1 << 3)
#define AON_CMU_VAD_RF_2P_RET                               (1 << 4)

// reg_170
#define AON_CMU_VAD_ROM_MCS(n)                              (((n) & 0x3) << 0)
#define AON_CMU_VAD_ROM_MCS_MASK                            (0x3 << 0)
#define AON_CMU_VAD_ROM_MCS_SHIFT                           (0)
#define AON_CMU_VAD_ROM_KCS                                 (1 << 2)

// reg_174
#define AON_CMU_VTOR_M55_CORE2(n)                           (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_M55_CORE2_MASK                         (0x1FFFFFF << 7)
#define AON_CMU_VTOR_M55_CORE2_SHIFT                        (7)

// reg_178
#define AON_CMU_SYS_RF_SP_MCS(n)                            (((n) & 0x7) << 0)
#define AON_CMU_SYS_RF_SP_MCS_MASK                          (0x7 << 0)
#define AON_CMU_SYS_RF_SP_MCS_SHIFT                         (0)
#define AON_CMU_SYS_RF_SP_MCSW(n)                           (((n) & 0x3) << 3)
#define AON_CMU_SYS_RF_SP_MCSW_MASK                         (0x3 << 3)
#define AON_CMU_SYS_RF_SP_MCSW_SHIFT                        (3)
#define AON_CMU_SYS_RF_SP_ADME(n)                           (((n) & 0x7) << 5)
#define AON_CMU_SYS_RF_SP_ADME_MASK                         (0x7 << 5)
#define AON_CMU_SYS_RF_SP_ADME_SHIFT                        (5)
#define AON_CMU_SYS_RF_SP_WRME(n)                           (((n) & 0x3) << 8)
#define AON_CMU_SYS_RF_SP_WRME_MASK                         (0x3 << 8)
#define AON_CMU_SYS_RF_SP_WRME_SHIFT                        (8)
#define AON_CMU_BTC_RF_SP_MCS(n)                            (((n) & 0x7) << 10)
#define AON_CMU_BTC_RF_SP_MCS_MASK                          (0x7 << 10)
#define AON_CMU_BTC_RF_SP_MCS_SHIFT                         (10)
#define AON_CMU_BTC_RF_SP_MCSW(n)                           (((n) & 0x3) << 13)
#define AON_CMU_BTC_RF_SP_MCSW_MASK                         (0x3 << 13)
#define AON_CMU_BTC_RF_SP_MCSW_SHIFT                        (13)
#define AON_CMU_BTC_RF_SP_ADME(n)                           (((n) & 0x7) << 15)
#define AON_CMU_BTC_RF_SP_ADME_MASK                         (0x7 << 15)
#define AON_CMU_BTC_RF_SP_ADME_SHIFT                        (15)
#define AON_CMU_BTC_RF_SP_WRME(n)                           (((n) & 0x3) << 18)
#define AON_CMU_BTC_RF_SP_WRME_MASK                         (0x3 << 18)
#define AON_CMU_BTC_RF_SP_WRME_SHIFT                        (18)
#define AON_CMU_WF_RF_SP_MCS(n)                             (((n) & 0x7) << 20)
#define AON_CMU_WF_RF_SP_MCS_MASK                           (0x7 << 20)
#define AON_CMU_WF_RF_SP_MCS_SHIFT                          (20)
#define AON_CMU_WF_RF_SP_MCSW(n)                            (((n) & 0x3) << 23)
#define AON_CMU_WF_RF_SP_MCSW_MASK                          (0x3 << 23)
#define AON_CMU_WF_RF_SP_MCSW_SHIFT                         (23)
#define AON_CMU_WF_RF_SP_ADME(n)                            (((n) & 0x7) << 25)
#define AON_CMU_WF_RF_SP_ADME_MASK                          (0x7 << 25)
#define AON_CMU_WF_RF_SP_ADME_SHIFT                         (25)
#define AON_CMU_WF_RF_SP_WRME(n)                            (((n) & 0x3) << 28)
#define AON_CMU_WF_RF_SP_WRME_MASK                          (0x3 << 28)
#define AON_CMU_WF_RF_SP_WRME_SHIFT                         (28)

// reg_17c
#define AON_CMU_WF_RF_2P_MCSRD(n)                           (((n) & 0x7) << 0)
#define AON_CMU_WF_RF_2P_MCSRD_MASK                         (0x7 << 0)
#define AON_CMU_WF_RF_2P_MCSRD_SHIFT                        (0)
#define AON_CMU_WF_RF_2P_MCSWR(n)                           (((n) & 0x7) << 3)
#define AON_CMU_WF_RF_2P_MCSWR_MASK                         (0x7 << 3)
#define AON_CMU_WF_RF_2P_MCSWR_SHIFT                        (3)
#define AON_CMU_WF_RF_2P_ADME(n)                            (((n) & 0x7) << 6)
#define AON_CMU_WF_RF_2P_ADME_MASK                          (0x7 << 6)
#define AON_CMU_WF_RF_2P_ADME_SHIFT                         (6)
#define AON_CMU_WF_RF_2P_WRME                               (1 << 9)
#define AON_CMU_WF_RF_2P_KCS                                (1 << 10)
#define AON_CMU_VAD_RF_2P_MCSRD(n)                          (((n) & 0x7) << 11)
#define AON_CMU_VAD_RF_2P_MCSRD_MASK                        (0x7 << 11)
#define AON_CMU_VAD_RF_2P_MCSRD_SHIFT                       (11)
#define AON_CMU_VAD_RF_2P_MCSWR(n)                          (((n) & 0x7) << 14)
#define AON_CMU_VAD_RF_2P_MCSWR_MASK                        (0x7 << 14)
#define AON_CMU_VAD_RF_2P_MCSWR_SHIFT                       (14)
#define AON_CMU_VAD_RF_2P_ADME(n)                           (((n) & 0x7) << 17)
#define AON_CMU_VAD_RF_2P_ADME_MASK                         (0x7 << 17)
#define AON_CMU_VAD_RF_2P_ADME_SHIFT                        (17)
#define AON_CMU_VAD_RF_2P_WRME                              (1 << 20)
#define AON_CMU_VAD_RF_2P_KCS                               (1 << 21)
#define AON_CMU_VAD_RF_SP_MCS(n)                            (((n) & 0x7) << 22)
#define AON_CMU_VAD_RF_SP_MCS_MASK                          (0x7 << 22)
#define AON_CMU_VAD_RF_SP_MCS_SHIFT                         (22)
#define AON_CMU_VAD_RF_SP_MCSW(n)                           (((n) & 0x3) << 25)
#define AON_CMU_VAD_RF_SP_MCSW_MASK                         (0x3 << 25)
#define AON_CMU_VAD_RF_SP_MCSW_SHIFT                        (25)
#define AON_CMU_VAD_RF_SP_ADME(n)                           (((n) & 0x7) << 27)
#define AON_CMU_VAD_RF_SP_ADME_MASK                         (0x7 << 27)
#define AON_CMU_VAD_RF_SP_ADME_SHIFT                        (27)
#define AON_CMU_VAD_RF_SP_WRME(n)                           (((n) & 0x3) << 30)
#define AON_CMU_VAD_RF_SP_WRME_MASK                         (0x3 << 30)
#define AON_CMU_VAD_RF_SP_WRME_SHIFT                        (30)

// reg_180
#define AON_CMU_MANUAL_OCLK_ENABLE(n)                       (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MANUAL_OCLK_ENABLE_MASK                     (0xFFFFFFFF << 0)
#define AON_CMU_MANUAL_OCLK_ENABLE_SHIFT                    (0)

// reg_184
#define AON_CMU_MANUAL_OCLK_DISABLE(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MANUAL_OCLK_DISABLE_MASK                    (0xFFFFFFFF << 0)
#define AON_CMU_MANUAL_OCLK_DISABLE_SHIFT                   (0)

// reg_188
#define AON_CMU_MODE_OCLK(n)                                (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MODE_OCLK_MASK                              (0xFFFFFFFF << 0)
#define AON_CMU_MODE_OCLK_SHIFT                             (0)

// reg_18c
#define AON_CMU_ORESETN_PULSE(n)                            (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_ORESETN_PULSE_MASK                          (0xFFFFFFFF << 0)
#define AON_CMU_ORESETN_PULSE_SHIFT                         (0)

// reg_190
#define AON_CMU_ORESETN_SET(n)                              (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_ORESETN_SET_MASK                            (0xFFFFFFFF << 0)
#define AON_CMU_ORESETN_SET_SHIFT                           (0)

// reg_194
#define AON_CMU_ORESETN_CLR(n)                              (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_ORESETN_CLR_MASK                            (0xFFFFFFFF << 0)
#define AON_CMU_ORESETN_CLR_SHIFT                           (0)

// reg_1a0
#define AON_CMU_EN_CLK_TOP_JTAG                             (1 << 0)
#define AON_CMU_EN_CLK_JTAG_BT                              (1 << 1)
#define AON_CMU_EN_CLK_JTAG_SYS                             (1 << 2)
#define AON_CMU_EN_CLK_JTAG_WF                              (1 << 3)

// reg_1a4
#define AON_CMU_SYS_M55_CORE0_WAIT                          (1 << 0)
#define AON_CMU_SYS_M55_CORE1_WAIT                          (1 << 1)
#define AON_CMU_SYS_M55_CORE2_WAIT                          (1 << 2)

// reg_1b4
#define AON_CMU_WF_LAST_PC_ADDR(n)                          (((n) & 0x7FF) << 0)
#define AON_CMU_WF_LAST_PC_ADDR_MASK                        (0x7FF << 0)
#define AON_CMU_WF_LAST_PC_ADDR_SHIFT                       (0)
#define AON_CMU_WF_LAST_PC_EN                               (1 << 11)

// reg_1b8
#define AON_CMU_SYS_LAST_PC_ADDR(n)                         (((n) & 0x7FF) << 0)
#define AON_CMU_SYS_LAST_PC_ADDR_MASK                       (0x7FF << 0)
#define AON_CMU_SYS_LAST_PC_ADDR_SHIFT                      (0)
#define AON_CMU_SYS_LAST_PC_EN                              (1 << 11)

// reg_1bc
#define AON_CMU_BTC_LAST_PC_ADDR(n)                         (((n) & 0xFF) << 0)
#define AON_CMU_BTC_LAST_PC_ADDR_MASK                       (0xFF << 0)
#define AON_CMU_BTC_LAST_PC_ADDR_SHIFT                      (0)
#define AON_CMU_BTC_LAST_PC_EN                              (1 << 8)

// reg_1c0
#define AON_CMU_EN_VAD_DIG_MIC                              (1 << 0)
#define AON_CMU_SEL_VAD_PDM_DATAIN0                         (1 << 1)
#define AON_CMU_SEL_VAD_PDM_DATAIN1                         (1 << 2)
#define AON_CMU_SEL_VAD_PDM_DATAIN2                         (1 << 3)
#define AON_CMU_SEL_VAD_PDM_DATAIN3                         (1 << 4)
#define AON_CMU_SEL_VAD_PDM_DATAIN4                         (1 << 5)
#define AON_CMU_VAD_CLK_SW_RSTN                             (1 << 6)
#define AON_CMU_EN_OSC_VAD                                  (1 << 7)
#define AON_CMU_SEL_CLK_OSC_VAD                             (1 << 8)

// reg_1c4
#define AON_CMU_AON_M55_C0_INITL1RSTDIS                     (1 << 0)
#define AON_CMU_AON_M55_C1_INITL1RSTDIS                     (1 << 1)
#define AON_CMU_AON_M55_C2_INITL1RSTDIS                     (1 << 2)

// reg_1c8
#define AON_CMU_BT_AON_DEEPSLTIME(n)                        (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_BT_AON_DEEPSLTIME_MASK                      (0xFFFFFFFF << 0)
#define AON_CMU_BT_AON_DEEPSLTIME_SHIFT                     (0)

// reg_1cc
#define AON_CMU_BT_AON_TWEXT(n)                             (((n) & 0x7FF) << 0)
#define AON_CMU_BT_AON_TWEXT_MASK                           (0x7FF << 0)
#define AON_CMU_BT_AON_TWEXT_SHIFT                          (0)
#define AON_CMU_BT_AON_TWOSC(n)                             (((n) & 0x7FF) << 11)
#define AON_CMU_BT_AON_TWOSC_MASK                           (0x7FF << 11)
#define AON_CMU_BT_AON_TWOSC_SHIFT                          (11)
#define AON_CMU_BT_AON_TWRC(n)                              (((n) & 0x1F) << 22)
#define AON_CMU_BT_AON_TWRC_MASK                            (0x1F << 22)
#define AON_CMU_BT_AON_TWRC_SHIFT                           (22)

// reg_1d0
#define AON_CMU_BT_AON_TWRM(n)                              (((n) & 0x3FF) << 0)
#define AON_CMU_BT_AON_TWRM_MASK                            (0x3FF << 0)
#define AON_CMU_BT_AON_TWRM_SHIFT                           (0)
#define AON_CMU_BT_AON_TW_SEL                               (1 << 10)

// reg_1d4
#define AON_CMU_M55_C0_COREPREQ                             (1 << 0)
#define AON_CMU_M55_C0_COREPSTATE(n)                        (((n) & 0x1F) << 1)
#define AON_CMU_M55_C0_COREPSTATE_MASK                      (0x1F << 1)
#define AON_CMU_M55_C0_COREPSTATE_SHIFT                     (1)
#define AON_CMU_M55_C1_COREPREQ                             (1 << 6)
#define AON_CMU_M55_C1_COREPSTATE(n)                        (((n) & 0x1F) << 7)
#define AON_CMU_M55_C1_COREPSTATE_MASK                      (0x1F << 7)
#define AON_CMU_M55_C1_COREPSTATE_SHIFT                     (7)
#define AON_CMU_M55_C2_COREPREQ                             (1 << 12)
#define AON_CMU_M55_C2_COREPSTATE(n)                        (((n) & 0x1F) << 13)
#define AON_CMU_M55_C2_COREPSTATE_MASK                      (0x1F << 13)
#define AON_CMU_M55_C2_COREPSTATE_SHIFT                     (13)

// reg_1d8
#define AON_CMU_EN_RC_WHEN_SYS_OSC                          (1 << 0)
#define AON_CMU_EN_RC_WHEN_BTC_OSC                          (1 << 1)

// reg_1dc
#define AON_CMU_MWS_WCI_WLAN_CHOOSE                         (1 << 0)
#define AON_CMU_WF_WCI_SEL_IO                               (1 << 1)

// reg_1e0
#define AON_CMU_CODEC_IF_EN                                 (1 << 0)
#define AON_CMU_ADC_ENABLE                                  (1 << 1)
#define AON_CMU_ADC_ENABLE_CH0                              (1 << 2)
#define AON_CMU_DMACTRL_RX                                  (1 << 3)

// reg_1e4
#define AON_CMU_RX_FIFO_FLUSH_CH0                           (1 << 0)
#define AON_CMU_CODEC_RX_THRESHOLD(n)                       (((n) & 0x7FF) << 1)
#define AON_CMU_CODEC_RX_THRESHOLD_MASK                     (0x7FF << 1)
#define AON_CMU_CODEC_RX_THRESHOLD_SHIFT                    (1)
#define AON_CMU_CODEC_WAKEUP_THRESHOLD(n)                   (((n) & 0x7FF) << 12)
#define AON_CMU_CODEC_WAKEUP_THRESHOLD_MASK                 (0x7FF << 12)
#define AON_CMU_CODEC_WAKEUP_THRESHOLD_SHIFT                (12)

// reg_1e8
#define AON_CMU_CODEC_RX_OVERFLOW_MASK                      (1 << 0)
#define AON_CMU_CODEC_RX_UNDERFLOW_MASK                     (1 << 1)
#define AON_CMU_CODEC_VAD_CPU_WAKEUP_MASK                   (1 << 2)

// reg_1ec
#define AON_CMU_MODE_16BIT_ADC                              (1 << 0)
#define AON_CMU_MODE_24BIT_ADC                              (1 << 1)
#define AON_CMU_MODE_32BIT_ADC                              (1 << 2)
#define AON_CMU_MODE_HCLK_ACCESS                            (1 << 3)

// reg_1f0
#define AON_CMU_DIG_ANA_MIC_SEL                             (1 << 0)
#define AON_CMU_CODEC_SARADC_EN                             (1 << 1)
#define AON_CMU_CODEC_SARADC_IN_SIGNED                      (1 << 2)
#define AON_CMU_CODEC_SR_SEL_SARADC(n)                      (((n) & 0x7) << 3)
#define AON_CMU_CODEC_SR_SEL_SARADC_MASK                    (0x7 << 3)
#define AON_CMU_CODEC_SR_SEL_SARADC_SHIFT                   (3)
#define AON_CMU_CODEC_SARADC_INN_IIR_CNT(n)                 (((n) & 0x3) << 6)
#define AON_CMU_CODEC_SARADC_INN_IIR_CNT_MASK               (0x3 << 6)
#define AON_CMU_CODEC_SARADC_INN_IIR_CNT_SHIFT              (6)
#define AON_CMU_CODEC_SARADC_DCF_BYPASS                     (1 << 8)
#define AON_CMU_CODEC_SARADC_COEF_UDC(n)                    (((n) & 0xFFFFF) << 9)
#define AON_CMU_CODEC_SARADC_COEF_UDC_MASK                  (0xFFFFF << 9)
#define AON_CMU_CODEC_SARADC_COEF_UDC_SHIFT                 (9)

// reg_1f4
#define AON_CMU_CODEC_SARADC_COEF0_A1(n)                    (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_COEF0_A1_MASK                  (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_COEF0_A1_SHIFT                 (0)

// reg_1f8
#define AON_CMU_CODEC_SARADC_COEF0_A2(n)                    (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_COEF0_A2_MASK                  (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_COEF0_A2_SHIFT                 (0)

// reg_1fc
#define AON_CMU_CODEC_SARADC_COEF0_B0(n)                    (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_COEF0_B0_MASK                  (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_COEF0_B0_SHIFT                 (0)

// reg_200
#define AON_CMU_CODEC_SARADC_COEF0_B1(n)                    (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_COEF0_B1_MASK                  (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_COEF0_B1_SHIFT                 (0)

// reg_204
#define AON_CMU_CODEC_SARADC_COEF0_B2(n)                    (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_COEF0_B2_MASK                  (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_COEF0_B2_SHIFT                 (0)

// reg_208
#define AON_CMU_CODEC_SARADC_COEF1_A1(n)                    (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_COEF1_A1_MASK                  (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_COEF1_A1_SHIFT                 (0)

// reg_20c
#define AON_CMU_CODEC_SARADC_COEF1_A2(n)                    (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_COEF1_A2_MASK                  (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_COEF1_A2_SHIFT                 (0)

// reg_210
#define AON_CMU_CODEC_SARADC_COEF1_B0(n)                    (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_COEF1_B0_MASK                  (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_COEF1_B0_SHIFT                 (0)

// reg_214
#define AON_CMU_CODEC_SARADC_COEF1_B1(n)                    (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_COEF1_B1_MASK                  (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_COEF1_B1_SHIFT                 (0)

// reg_218
#define AON_CMU_CODEC_SARADC_COEF1_B2(n)                    (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_COEF1_B2_MASK                  (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_COEF1_B2_SHIFT                 (0)

// reg_21c
#define AON_CMU_EN_CLK_VAD_FREE                             (1 << 0)
#define AON_CMU_CODEC_ADC_RS_EN_DIN_PHASE(n)                (((n) & 0xF) << 1)
#define AON_CMU_CODEC_ADC_RS_EN_DIN_PHASE_MASK              (0xF << 1)
#define AON_CMU_CODEC_ADC_RS_EN_DIN_PHASE_SHIFT             (1)

// reg_220
#define AON_CMU_CODEC_SARADC_GAIN(n)                        (((n) & 0xFFFFF) << 0)
#define AON_CMU_CODEC_SARADC_GAIN_MASK                      (0xFFFFF << 0)
#define AON_CMU_CODEC_SARADC_GAIN_SHIFT                     (0)
#define AON_CMU_CODEC_SARADC_GAIN_SEL                       (1 << 20)
#define AON_CMU_CODEC_SARADC_GAIN_UPDATE                    (1 << 21)
#define AON_CMU_CODEC_DOWN_SEL_SARADC(n)                    (((n) & 0xF) << 22)
#define AON_CMU_CODEC_DOWN_SEL_SARADC_MASK                  (0xF << 22)
#define AON_CMU_CODEC_DOWN_SEL_SARADC_SHIFT                 (22)

// reg_224
#define AON_CMU_CODEC_SARADC_DC_DIN(n)                      (((n) & 0x1FFFF) << 0)
#define AON_CMU_CODEC_SARADC_DC_DIN_MASK                    (0x1FFFF << 0)
#define AON_CMU_CODEC_SARADC_DC_DIN_SHIFT                   (0)
#define AON_CMU_CODEC_SARADC_DC_UPDATE                      (1 << 17)

// reg_228
#define AON_CMU_CODEC_ADC_EN                                (1 << 0)
#define AON_CMU_CODEC_ADC_EN_CH0                            (1 << 1)

// reg_22c
#define AON_CMU_CODEC_ADC_SIGNED_CH0                        (1 << 0)
#define AON_CMU_CODEC_ADC_IN_SEL_CH0                        (1 << 1)
#define AON_CMU_CODEC_ADC_DOWN_SEL_CH0(n)                   (((n) & 0x3) << 2)
#define AON_CMU_CODEC_ADC_DOWN_SEL_CH0_MASK                 (0x3 << 2)
#define AON_CMU_CODEC_ADC_DOWN_SEL_CH0_SHIFT                (2)
#define AON_CMU_CODEC_ADC_HBF3_BYPASS_CH0                   (1 << 4)
#define AON_CMU_CODEC_ADC_HBF2_BYPASS_CH0                   (1 << 5)
#define AON_CMU_CODEC_ADC_HBF1_BYPASS_CH0                   (1 << 6)
#define AON_CMU_CODEC_ADC_GAIN_UPDATE_CH0                   (1 << 7)
#define AON_CMU_CODEC_ADC_GAIN_SEL_CH0                      (1 << 8)
#define AON_CMU_CODEC_ADC_GAIN_CH0(n)                       (((n) & 0xFFFFF) << 9)
#define AON_CMU_CODEC_ADC_GAIN_CH0_MASK                     (0xFFFFF << 9)
#define AON_CMU_CODEC_ADC_GAIN_CH0_SHIFT                    (9)
#define AON_CMU_CODEC_ADC_HBF3_SEL_CH0(n)                   (((n) & 0x3) << 29)
#define AON_CMU_CODEC_ADC_HBF3_SEL_CH0_MASK                 (0x3 << 29)
#define AON_CMU_CODEC_ADC_HBF3_SEL_CH0_SHIFT                (29)

// reg_230
#define AON_CMU_CODEC_ADC_DC_DIN_CH0(n)                     (((n) & 0xFFFF) << 0)
#define AON_CMU_CODEC_ADC_DC_DIN_CH0_MASK                   (0xFFFF << 0)
#define AON_CMU_CODEC_ADC_DC_DIN_CH0_SHIFT                  (0)
#define AON_CMU_CODEC_ADC_DC_UPDATE_CH0                     (1 << 16)
#define AON_CMU_CODEC_ADC_DC_SEL                            (1 << 17)
#define AON_CMU_CODEC_ADC_DCF_BYPASS_CH0                    (1 << 18)
#define AON_CMU_CODEC_ADC_UDC_CH0(n)                        (((n) & 0xF) << 19)
#define AON_CMU_CODEC_ADC_UDC_CH0_MASK                      (0xF << 19)
#define AON_CMU_CODEC_ADC_UDC_CH0_SHIFT                     (19)
#define AON_CMU_CODEC_ADC_SINC1_CAS_CH0(n)                  (((n) & 0x3) << 23)
#define AON_CMU_CODEC_ADC_SINC1_CAS_CH0_MASK                (0x3 << 23)
#define AON_CMU_CODEC_ADC_SINC1_CAS_CH0_SHIFT               (23)
#define AON_CMU_CODEC_ADC_SINC2_CAS_CH0(n)                  (((n) & 0x3) << 25)
#define AON_CMU_CODEC_ADC_SINC2_CAS_CH0_MASK                (0x3 << 25)
#define AON_CMU_CODEC_ADC_SINC2_CAS_CH0_SHIFT               (25)
#define AON_CMU_CODEC_ADC_SINC3_CAS_CH0(n)                  (((n) & 0x3) << 27)
#define AON_CMU_CODEC_ADC_SINC3_CAS_CH0_MASK                (0x3 << 27)
#define AON_CMU_CODEC_ADC_SINC3_CAS_CH0_SHIFT               (27)

// reg_234
#define AON_CMU_CODEC_PDM_ENABLE                            (1 << 0)
#define AON_CMU_CODEC_PDM_DATA_INV                          (1 << 1)
#define AON_CMU_CODEC_PDM_RATE_SEL(n)                       (((n) & 0x3) << 2)
#define AON_CMU_CODEC_PDM_RATE_SEL_MASK                     (0x3 << 2)
#define AON_CMU_CODEC_PDM_RATE_SEL_SHIFT                    (2)
#define AON_CMU_CODEC_PDM_ADC_SEL_CH0                       (1 << 4)
#define AON_CMU_CODEC_PDM_MUX_CH0                           (1 << 5)
#define AON_CMU_CODEC_PDM_CAP_PHASE_CH0(n)                  (((n) & 0x3) << 6)
#define AON_CMU_CODEC_PDM_CAP_PHASE_CH0_MASK                (0x3 << 6)
#define AON_CMU_CODEC_PDM_CAP_PHASE_CH0_SHIFT               (6)
#define AON_CMU_CODEC_PDM_RATE_SEL_UPDATE                   (1 << 8)
#define AON_CMU_CODEC_PDM_SOFT_FLUSH                        (1 << 9)
#define AON_CMU_CODEC_PDM_FLUSH_MODE                        (1 << 10)
#define AON_CMU_CODEC_PDM_SW_L2H_MODE(n)                    (((n) & 0x3) << 11)
#define AON_CMU_CODEC_PDM_SW_L2H_MODE_MASK                  (0x3 << 11)
#define AON_CMU_CODEC_PDM_SW_L2H_MODE_SHIFT                 (11)

// reg_238
#define AON_CMU_CODEC_RESAMPLE_ADC_ENABLE                   (1 << 0)
#define AON_CMU_CODEC_RESAMPLE_ADC_PHASE_UPDATE             (1 << 1)

// reg_240
#define AON_CMU_CODEC_RESAMPLE_ADC_PHASE_INC(n)             (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_CODEC_RESAMPLE_ADC_PHASE_INC_MASK           (0xFFFFFFFF << 0)
#define AON_CMU_CODEC_RESAMPLE_ADC_PHASE_INC_SHIFT          (0)

// reg_244
#define AON_CMU_BYPASS_BBPLL_DIV                            (1 << 0)
#define AON_CMU_BYPASS_USBPLL_DIV                           (1 << 1)
#define AON_CMU_BYPASS_RC_DIV                               (1 << 2)
#define AON_CMU_SEL_BBPLL_HS_SYS                            (1 << 3)
#define AON_CMU_SEL_USBPLL_HS_SYS                           (1 << 4)

// reg_248
#define AON_CMU_SEL_CLK_RC1M_VAD                            (1 << 0)
#define AON_CMU_SEL_VAD_CLK0                                (1 << 1)
#define AON_CMU_SEL_VAD_CLK1                                (1 << 2)
#define AON_CMU_CFG_DIV_VAD(n)                              (((n) & 0x7) << 3)
#define AON_CMU_CFG_DIV_VAD_MASK                            (0x7 << 3)
#define AON_CMU_CFG_DIV_VAD_SHIFT                           (3)
#define AON_CMU_EN_CLK_VAD_CH0                              (1 << 6)
#define AON_CMU_EN_CLK_VAD_CH1                              (1 << 7)
#define AON_CMU_SEL_CLK_RC1M_RS_VAD                         (1 << 8)
#define AON_CMU_EN_CLK_RS_VAD                               (1 << 9)
#define AON_CMU_EN_CLK_RS_VAD_1                             (1 << 10)
#define AON_CMU_CFG_DIV_RS_VAD(n)                           (((n) & 0x1F) << 11)
#define AON_CMU_CFG_DIV_RS_VAD_MASK                         (0x1F << 11)
#define AON_CMU_CFG_DIV_RS_VAD_SHIFT                        (11)
#define AON_CMU_BYPASS_DIV_VAD                              (1 << 16)
#define AON_CMU_BYPASS_DIV_RS_VAD                           (1 << 17)
#define AON_CMU_POL_SARADC_ANA                              (1 << 18)
#define AON_CMU_EN_CLK_SARADC_ANA                           (1 << 19)

// reg_24c
#define AON_CMU_EN_CLK_RC1M_ARB                             (1 << 0)
#define AON_CMU_EN_CLK_32K_ARB                              (1 << 1)
#define AON_CMU_EN_CLK_OSC_ARB                              (1 << 2)
#define AON_CMU_CFG_DIV_ARB_OSC(n)                          (((n) & 0x1F) << 3)
#define AON_CMU_CFG_DIV_ARB_OSC_MASK                        (0x1F << 3)
#define AON_CMU_CFG_DIV_ARB_OSC_SHIFT                       (3)
#define AON_CMU_BYPASS_OSC_DIV_ARB                          (1 << 8)
#define AON_CMU_SEL_ARB_32K                                 (1 << 9)
#define AON_CMU_SEL_ARB_32K_1                               (1 << 10)
#define AON_CMU_EN_CLK_RC1M_ARB_PMIC                        (1 << 11)
#define AON_CMU_EN_CLK_32K_ARB_PMIC                         (1 << 12)
#define AON_CMU_EN_CLK_OSC_ARB_PMIC                         (1 << 13)
#define AON_CMU_CFG_DIV_ARB_PMIC_OSC(n)                     (((n) & 0x1F) << 14)
#define AON_CMU_CFG_DIV_ARB_PMIC_OSC_MASK                   (0x1F << 14)
#define AON_CMU_CFG_DIV_ARB_PMIC_OSC_SHIFT                  (14)
#define AON_CMU_BYPASS_OSC_DIV_ARB_PMIC                     (1 << 19)
#define AON_CMU_SEL_ARB_32K_PMIC                            (1 << 20)
#define AON_CMU_SEL_ARB_32K_PMIC_1                          (1 << 21)
#define AON_CMU_EN_CLK_OSC_PMU                              (1 << 22)

// reg_250
#define AON_CMU_IO_CODEC_BUFFER_CLK_26M_TX_EN               (1 << 0)
#define AON_CMU_IO_CODEC_BUFFER_CLK_26M_DRV_SEL(n)          (((n) & 0xF) << 1)
#define AON_CMU_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_MASK        (0xF << 1)
#define AON_CMU_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_SHIFT       (1)
#define AON_CMU_IO_PMU_BUFFER_PD_SPI_SDO_PMU(n)             (((n) & 0x3) << 5)
#define AON_CMU_IO_PMU_BUFFER_PD_SPI_SDO_PMU_MASK           (0x3 << 5)
#define AON_CMU_IO_PMU_BUFFER_PD_SPI_SDO_PMU_SHIFT          (5)
#define AON_CMU_IO_PMU_BUFFER_CLK_26M_DRV_SEL(n)            (((n) & 0xF) << 7)
#define AON_CMU_IO_PMU_BUFFER_CLK_26M_DRV_SEL_MASK          (0xF << 7)
#define AON_CMU_IO_PMU_BUFFER_CLK_26M_DRV_SEL_SHIFT         (7)

// reg_254
#define AON_CMU_SEL_PMIC_SIGNAL                             (1 << 0)
#define AON_CMU_SEL_SYS_FLASH_X8                            (1 << 1)

// APB and AHB Clocks:
#define AON_ACLK_CMU                                        (1 << 0)
#define AON_ARST_CMU                                        (1 << 0)
#define AON_ACLK_GPIO0                                      (1 << 1)
#define AON_ARST_GPIO0                                      (1 << 1)
#define AON_ACLK_GPIO0_INT                                  (1 << 2)
#define AON_ARST_GPIO0_INT                                  (1 << 2)
#define AON_ACLK_WDT                                        (1 << 3)
#define AON_ARST_WDT                                        (1 << 3)
#define AON_ACLK_TIMER0                                     (1 << 4)
#define AON_ARST_TIMER0                                     (1 << 4)
#define AON_ACLK_PSC                                        (1 << 5)
#define AON_ARST_PSC                                        (1 << 5)
#define AON_ACLK_IOMUX                                      (1 << 6)
#define AON_ARST_IOMUX                                      (1 << 6)
#define AON_ACLK_APBC                                       (1 << 7)
#define AON_ARST_APBC                                       (1 << 7)
#define AON_ACLK_H2H_MCU                                    (1 << 8)
#define AON_ARST_H2H_MCU                                    (1 << 8)
#define AON_ACLK_I2C_SLV                                    (1 << 9)
#define AON_ARST_I2C_SLV                                    (1 << 9)
#define AON_ACLK_TZC                                        (1 << 10)
#define AON_ARST_TZC                                        (1 << 10)
#define AON_ACLK_TIMER1                                     (1 << 11)
#define AON_ARST_TIMER1                                     (1 << 11)
#define AON_ACLK_GPIO1                                      (1 << 12)
#define AON_ARST_GPIO1                                      (1 << 12)
#define AON_ACLK_GPIO1_INT                                  (1 << 13)
#define AON_ARST_GPIO1_INT                                  (1 << 13)
#define AON_ACLK_BUSMATRIX                                  (1 << 14)
#define AON_ARST_BUSMATRIX                                  (1 << 14)
#define AON_ACLK_H2H_BTC2AON                                (1 << 15)
#define AON_ARST_H2H_BTC2AON                                (1 << 15)
#define AON_ACLK_TIMER2                                     (1 << 16)
#define AON_ARST_TIMER2                                     (1 << 16)
#define AON_ACLK_TIMER3                                     (1 << 17)
#define AON_ARST_TIMER3                                     (1 << 17)
#define AON_ACLK_EFUSE                                      (1 << 19)
#define AON_ARST_EFUSE                                      (1 << 19)
#define AON_ACLK_AON_RAM                                    (1 << 20)
#define AON_ARST_AON_RAM                                    (1 << 20)
#define AON_ACLK_AON_ACCESS_RF_INTF                         (1 << 21)
#define AON_ARST_AON_ACCESS_RF_INTF                         (1 << 21)
#define AON_ACLK_WCI                                        (1 << 22)
#define AON_ARST_WCI                                        (1 << 22)
#define AON_ACLK_WF_AON                                     (1 << 23)
#define AON_ARST_WF_AON                                     (1 << 23)
#define AON_ACLK_WDT1                                       (1 << 24)
#define AON_ARST_WDT1                                       (1 << 24)
#define AON_ACLK_WDT2                                       (1 << 25)
#define AON_ARST_WDT2                                       (1 << 25)
#define AON_ACLK_H2H_WF2AON                                 (1 << 26)
#define AON_ARST_H2H_WF2AON                                 (1 << 26)
#define AON_ACLK_VAD                                        (1 << 27)
#define AON_ARST_VAD                                        (1 << 27)

// AON other Clocks:
#define AON_OCLK_WDT                                        (1 << 0)
#define AON_ORST_WDT                                        (1 << 0)
#define AON_OCLK_TIMER0                                     (1 << 1)
#define AON_ORST_TIMER0                                     (1 << 1)
#define AON_OCLK_GPIO0                                      (1 << 2)
#define AON_ORST_GPIO0                                      (1 << 2)
#define AON_OCLK_IOMUX                                      (1 << 3)
#define AON_ORST_IOMUX                                      (1 << 3)
#define AON_OCLK_BTAON                                      (1 << 4)
#define AON_ORST_BTAON                                      (1 << 4)
#define AON_OCLK_PSC                                        (1 << 5)
#define AON_ORST_PSC                                        (1 << 5)
#define AON_OCLK_TIMER1                                     (1 << 6)
#define AON_ORST_TIMER1                                     (1 << 6)
#define AON_OCLK_GPIO1                                      (1 << 7)
#define AON_ORST_GPIO1                                      (1 << 7)
#define AON_OCLK_WDT1                                       (1 << 8)
#define AON_ORST_WDT1                                       (1 << 8)
#define AON_OCLK_TIMER2                                     (1 << 9)
#define AON_ORST_TIMER2                                     (1 << 9)
#define AON_OCLK_WDT2                                       (1 << 10)
#define AON_ORST_WDT2                                       (1 << 10)
#define AON_OCLK_EFUSE                                      (1 << 11)
#define AON_ORST_EFUSE                                      (1 << 11)
#define AON_OCLK_SEC                                        (1 << 12)
#define AON_ORST_SEC                                        (1 << 12)
#define AON_OCLK_WF_AON_24M                                 (1 << 13)
#define AON_ORST_WF_AON_24M                                 (1 << 13)
#define AON_OCLK_WF_AON_32K                                 (1 << 14)
#define AON_ORST_WF_AON_32K                                 (1 << 14)
#define AON_OCLK_AON_WAKEUP_WF                              (1 << 15)
#define AON_ORST_AON_WAKEUP_WF                              (1 << 15)

#endif
