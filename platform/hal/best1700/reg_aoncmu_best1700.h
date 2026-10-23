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
#ifndef __REG_AONCMU_BEST1700_H__
#define __REG_AONCMU_BEST1700_H__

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
    __IO uint32_t RAM5_SLP0;        // 0x24
    __IO uint32_t RAM5_SLP1;        // 0x28
    __IO uint32_t RAM6_SLP0;        // 0x2C
    __IO uint32_t RAM6_SLP1;        // 0x30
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
    __IO uint32_t GPIO_RC1M_POL;    // 0x60
    __IO uint32_t TIMER_OSC_AON;    // 0x64
    __IO uint32_t TIMER_OSC_BT;     // 0x68
    __IO uint32_t TIMER_OSC_WF;     // 0x6C
    __IO uint32_t CLK_128M_192M;    // 0x70
    __IO uint32_t OSC_SEL;          // 0x74
    __IO uint32_t TIMER_OSC_SYS;    // 0x78
    __IO uint32_t SE_WLOCK;         // 0x7C
    __IO uint32_t SE_RLOCK;         // 0x80
    __IO uint32_t PD_STAB_TIMER;    // 0x84
    __IO uint32_t RAM_SLP0;         // 0x88
    __IO uint32_t RAM_SLP1;         // 0x8C
    __IO uint32_t RAM2_SLP0;        // 0x90
    __IO uint32_t RAM2_SLP1;        // 0x94
    __IO uint32_t RAM_CFG_SEL;      // 0x98
    __IO uint32_t RAM10_SLP;        // 0x9C
    __IO uint32_t TOP_CLK1_ENABLE;  // 0xA0
    __IO uint32_t TOP_CLK1_DISABLE; // 0xA4
    __IO uint32_t M55C0_VTOR;       // 0xA8
    __IO uint32_t WIFI_VTOR;        // 0xAC
    __IO uint32_t RAM3_SLP0;        // 0xB0
    __IO uint32_t M55C1_VTOR;       // 0xB4
    __IO uint32_t BTHC0_VTOR;       // 0xB8
    __IO uint32_t BTHC1_VTOR;       // 0xBC
    __IO uint32_t RAM_RTSEL;        // 0xC0
    __IO uint32_t GBL_RESET_PULSE;  // 0xC4
    __IO uint32_t GBL_RESET_SET;    // 0xC8
    __IO uint32_t GBL_RESET_CLR;    // 0xCC
    __IO uint32_t FLASH_IODRV;      // 0xD0
    __IO uint32_t RAM8_SLP0;  		// 0xD4
    __IO uint32_t RAM8_SLP1;  		// 0xD8
    __IO uint32_t SYS_RAM_SEL0;     // 0xDC
    __IO uint32_t SYS_RAM_SEL1;     // 0xE0
    __IO uint32_t RAM3_SLP1;        // 0xE4
    __IO uint32_t RAM4_SLP0;        // 0xE8
    __IO uint32_t RAM4_SLP1;        // 0xEC
    __IO uint32_t DEBUG_RESERVED;   // 0xF0
    __IO uint32_t SW_RESERVED_0F4;  // 0xF4
    __IO uint32_t SW_INFO;          // 0xF8
    __IO uint32_t CHIP_FEATURE;     // 0xFC
    __IO uint32_t MEMSC[16];        // 0x100
    __I  uint32_t MEMSC_STATUS;     // 0x140
    __IO uint32_t RAM9_SLP0;        // 0x144
    __IO uint32_t RAM9_SLP1;        // 0x148
    __IO uint32_t SW_RESERVED_14C;  // 0x14C
    __IO uint32_t PSRAM_PHY_CFG0;   // 0x150
    __IO uint32_t FLASH2_IODRV;     // 0x154
    __IO uint32_t CEN_MSK;          // 0x158
    __IO uint32_t M55_COREPREQ;     // 0x15C
    __IO uint32_t DSP_RUNSTALL;     // 0x160
    __IO uint32_t DSPC0_VTOR;       // 0x164
    __IO uint32_t BTC_VTOR;         // 0x168
    __IO uint32_t RAM7_SLP0;        // 0x16C
    __IO uint32_t RAM7_SLP1;        // 0x170
    __IO uint32_t DSPC1_VTOR;       // 0x174
    __IO uint32_t RAM_WASEN;        // 0x178
    __IO uint32_t SYS_RAM_SEL2;     // 0x17C
    __IO uint32_t OCLK_ENABLE;      // 0x180
    __IO uint32_t OCLK_DISABLE;     // 0x184
    __IO uint32_t OCLK_MODE;        // 0x188
    __IO uint32_t ORESET_PULSE;     // 0x18C
    __IO uint32_t ORESET_SET;       // 0x190
    __IO uint32_t ORESET_CLR;       // 0x194
    __IO uint32_t SYS_RAM_SEL3;     // 0x198
    __IO uint32_t SYS_RAM_SEL4;     // 0x19C
    __IO uint32_t SEL_JTAG;         // 0x1A0
    __IO uint32_t CORE_WAIT;        // 0x1A4
    __IO uint32_t PSRAM_PHY_CFG1;   // 0x1A8
    __IO uint32_t SYS_RAM_SEL5;     // 0x1AC
    __IO uint32_t EMMC_CFG;         // 0x1B0
    __IO uint32_t RESERVED_1B4;     // 0x1B4
    __IO uint32_t LAST_PC0;         // 0x1B8
    __IO uint32_t LAST_PC1;         // 0x1BC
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
#define AON_CMU_EN_CLK_TOP_OSCX2_ENABLE                     (1 << 1)
#define AON_CMU_EN_CLK_TOP_OSC_ENABLE                       (1 << 2)
#define AON_CMU_EN_CLK_TOP_PLLSYS_ENABLE                    (1 << 3)
#define AON_CMU_EN_CLK_PSRAM0X2_ENABLE                      (1 << 4)
#define AON_CMU_EN_CLK_PSRAM0D2_ENABLE                      (1 << 5)
#define AON_CMU_EN_CLK_32K_MCU_ENABLE                       (1 << 6)
#define AON_CMU_EN_CLK_32K_BTH_ENABLE                       (1 << 7)
#define AON_CMU_EN_CLK_32K_BT_ENABLE                        (1 << 8)
#define AON_CMU_EN_CLK_DCDC0_ENABLE                         (1 << 9)
#define AON_CMU_EN_CLK_TOP_RCX2_ENABLE                      (1 << 10)
#define AON_CMU_EN_CLK_TOP_RCX4_ENABLE                      (1 << 11)
#define AON_CMU_EN_X2_DIG_ENABLE                            (1 << 12)
#define AON_CMU_EN_X4_DIG_ENABLE                            (1 << 13)
#define AON_CMU_PU_PLLBB_ENABLE                             (1 << 14)
#define AON_CMU_PU_PLLSYS_ENABLE                            (1 << 15)
#define AON_CMU_PU_RC_AON_ENABLE                            (1 << 16)
#define AON_CMU_PU_OSC_AON_ENABLE                           (1 << 17)
#define AON_CMU_EN_CLK_TOP_OSCX4_ENABLE                     (1 << 18)
#define AON_CMU_EN_BT_CLK_SYS_ENABLE                        (1 << 19)
#define AON_CMU_SEL_CLK_OSC_MCU_ENABLE                      (1 << 20)
#define AON_CMU_EN_CLK_TOP_RC_ENABLE                        (1 << 21)
#define AON_CMU_SEL_CLK_OSC_CODEC_ENABLE                    (1 << 22)
#define AON_CMU_SEL_CLK_OSC_BTH_ENABLE                      (1 << 23)
#define AON_CMU_SEL_CLK_OSC_BTC_ENABLE                      (1 << 24)
#define AON_CMU_SEL_CLK_OSC_AON_ENABLE                      (1 << 25)
#define AON_CMU_SEL_CLK_OSC_WF_ENABLE                       (1 << 26)
#define AON_CMU_EN_CLK_TOP_RCX8_ENABLE                      (1 << 27)
#define AON_CMU_EN_SYS_CLK_SYS_ENABLE                       (1 << 28)
#define AON_CMU_EN_BTH_CLK_SYS_ENABLE                       (1 << 29)
#define AON_CMU_EN_WF_CLK_SYS_ENABLE                        (1 << 30)
#define AON_CMU_EN_CLK_RC1M_ENABLE                          (1 << 31)

// reg_008
#define AON_CMU_EN_CLK_TOP_PLLBB_DISABLE                    (1 << 0)
#define AON_CMU_EN_CLK_TOP_OSCX2_DISABLE                    (1 << 1)
#define AON_CMU_EN_CLK_TOP_OSC_DISABLE                      (1 << 2)
#define AON_CMU_EN_CLK_TOP_PLLSYS_DISABLE                   (1 << 3)
#define AON_CMU_EN_CLK_PSRAM0X2_DISABLE                     (1 << 4)
#define AON_CMU_EN_CLK_PSRAM0D2_DISABLE                     (1 << 5)
#define AON_CMU_EN_CLK_32K_MCU_DISABLE                      (1 << 6)
#define AON_CMU_EN_CLK_32K_BTH_DISABLE                      (1 << 7)
#define AON_CMU_EN_CLK_32K_BT_DISABLE                       (1 << 8)
#define AON_CMU_EN_CLK_DCDC0_DISABLE                        (1 << 9)
#define AON_CMU_EN_CLK_TOP_RCX2_DISABLE                     (1 << 10)
#define AON_CMU_EN_CLK_TOP_RCX4_DISABLE                     (1 << 11)
#define AON_CMU_EN_X2_DIG_DISABLE                           (1 << 12)
#define AON_CMU_EN_X4_DIG_DISABLE                           (1 << 13)
#define AON_CMU_PU_PLLBB_DISABLE                            (1 << 14)
#define AON_CMU_PU_PLLSYS_DISABLE                           (1 << 15)
#define AON_CMU_PU_RC_AON_DISABLE                           (1 << 16)
#define AON_CMU_PU_OSC_AON_DISABLE                          (1 << 17)
#define AON_CMU_EN_CLK_TOP_OSCX4_DISABLE                    (1 << 18)
#define AON_CMU_EN_BT_CLK_SYS_DISABLE                       (1 << 19)
#define AON_CMU_SEL_CLK_OSC_MCU_DISABLE                     (1 << 20)
#define AON_CMU_EN_CLK_TOP_RC_DISABLE                       (1 << 21)
#define AON_CMU_SEL_CLK_OSC_CODEC_DISABLE                   (1 << 22)
#define AON_CMU_SEL_CLK_OSC_BTH_DISABLE                     (1 << 23)
#define AON_CMU_SEL_CLK_OSC_BTC_DISABLE                     (1 << 24)
#define AON_CMU_SEL_CLK_OSC_AON_DISABLE                     (1 << 25)
#define AON_CMU_SEL_CLK_OSC_WF_DISABLE                      (1 << 26)
#define AON_CMU_EN_CLK_TOP_RCX8_DISABLE                     (1 << 27)
#define AON_CMU_EN_SYS_CLK_SYS_DISABLE                      (1 << 28)
#define AON_CMU_EN_BTH_CLK_SYS_DISABLE                      (1 << 29)
#define AON_CMU_EN_WF_CLK_SYS_DISABLE                       (1 << 30)
#define AON_CMU_EN_CLK_RC1M_DISABLE                         (1 << 31)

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
#define AON_CMU_SEL_OSCX2_DIG                               (1 << 0)
#define AON_CMU_SEL_X2_PHASE(n)                             (((n) & 0x1F) << 1)
#define AON_CMU_SEL_X2_PHASE_MASK                           (0x1F << 1)
#define AON_CMU_SEL_X2_PHASE_SHIFT                          (1)
#define AON_CMU_SEL_X4_PHASE(n)                             (((n) & 0x1F) << 6)
#define AON_CMU_SEL_X4_PHASE_MASK                           (0x1F << 6)
#define AON_CMU_SEL_X4_PHASE_SHIFT                          (6)
#define AON_CMU_SEL_X4_DIG                                  (1 << 11)
#define AON_CMU_LPU_AUTO_SWITCH26                           (1 << 12)
#define AON_CMU_EN_MCU_WDG_RESET                            (1 << 13)
#define AON_CMU_OSC_READY_MODE_SYS                          (1 << 14)
#define AON_CMU_SEL_PU_OSC_READY_ANA                        (1 << 15)
#define AON_CMU_EN_WF_WDG_RESET                             (1 << 16)
#define AON_CMU_OSC_READY_BYPASS_SYNC                       (1 << 17)
#define AON_CMU_SEL_SLOW_SYS_BYPASS                         (1 << 18)
#define AON_CMU_EN_BTH_WDG_RESET                            (1 << 19)
#define AON_CMU_EN_BTC_WDG_RESET                            (1 << 20)
#define AON_CMU_EN_OSC_READY_MODE                           (1 << 21)
#define AON_CMU_EN_RC_READY_MODE                            (1 << 22)
#define AON_CMU_BYPASS_OSC_CNT_SYS                          (1 << 23)
#define AON_CMU_BYPASS_OSC_CNT_BTH                          (1 << 24)
#define AON_CMU_BYPASS_OSC_CNT_BTC                          (1 << 25)
#define AON_CMU_BYPASS_OSC_CNT_WF                           (1 << 26)
#define AON_CMU_RF_INTF_AUTO_MODE(n)                        (((n) & 0x3) << 27)
#define AON_CMU_RF_INTF_AUTO_MODE_MASK                      (0x3 << 27)
#define AON_CMU_RF_INTF_AUTO_MODE_SHIFT                     (27)
#define AON_CMU_RF_ADDA_AUTO_MODE(n)                        (((n) & 0x3) << 29)
#define AON_CMU_RF_ADDA_AUTO_MODE_MASK                      (0x3 << 29)
#define AON_CMU_RF_ADDA_AUTO_MODE_SHIFT                     (29)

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
#define AON_CMU_CLK_DCDC_DRV(n)                             (((n) & 0xF) << 13)
#define AON_CMU_CLK_DCDC_DRV_MASK                           (0xF << 13)
#define AON_CMU_CLK_DCDC_DRV_SHIFT                          (13)
#define AON_CMU_SEL_TIMER_FAST(n)                           (((n) & 0x3) << 18)
#define AON_CMU_SEL_TIMER_FAST_MASK                         (0x3 << 18)
#define AON_CMU_SEL_TIMER_FAST_SHIFT                        (18)
#define AON_CMU_SEL_HCLK_OSC_AON                            (1 << 17)
#define AON_CMU_OSC_READY_MODE_BTH                          (1 << 18)
#define AON_CMU_OSC_READY_MODE_BTC                          (1 << 19)

// reg_020
#define AON_CMU_WRITE_UNLOCK_H                              (1 << 0)
#define AON_CMU_WRITE_UNLOCK_STATUS                         (1 << 1)

// reg_024
#define AON_CMU_RAM5_DSLP0(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM5_DSLP0_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM5_DSLP0_SHIFT                            (0)
#define AON_CMU_RAM5_SD0(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM5_SD0_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM5_SD0_SHIFT                              (16)

// reg_028
#define AON_CMU_RAM5_DSLP1(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM5_DSLP1_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM5_DSLP1_SHIFT                            (0)
#define AON_CMU_RAM5_SD1(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM5_SD1_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM5_SD1_SHIFT                              (16)

// reg_02c
#define AON_CMU_RAM6_DSLP0(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM6_DSLP0_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM6_DSLP0_SHIFT                            (0)
#define AON_CMU_RAM6_SD0(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM6_SD0_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM6_SD0_SHIFT                              (16)

// reg_030
#define AON_CMU_RAM6_DSLP1(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM6_DSLP1_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM6_DSLP1_SHIFT                            (0)
#define AON_CMU_RAM6_SD1(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM6_SD1_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM6_SD1_SHIFT                              (16)

// reg_034
#define AON_CMU_PU_OSC_SYS                                  (1 << 0)
#define AON_CMU_PU_OSC_BTH                                  (1 << 1)
#define AON_CMU_PU_OSC_BTC                                  (1 << 2)
#define AON_CMU_PU_OSC_WF                                   (1 << 3)
#define AON_CMU_PU_OSC_OTHER                                (1 << 4)
#define AON_CMU_PU_OSC_PSC                                  (1 << 5)
#define AON_CMU_PU_OSCX2_BT                                 (1 << 6)
#define AON_CMU_PU_OSCX2_BTH                                (1 << 7)
#define AON_CMU_PU_OSCX2_SYS                                (1 << 8)
#define AON_CMU_PU_OSCX4_BTH                                (1 << 9)
#define AON_CMU_PU_OSCX4_SYS                                (1 << 10)
#define AON_CMU_PU_RC1M                                     (1 << 11)
#define AON_CMU_PU_OSC                                      (1 << 12)
#define AON_CMU_PU_OSCX2                                    (1 << 13)
#define AON_CMU_PU_OSCX4                                    (1 << 14)
#define AON_CMU_PU_RC                                       (1 << 15)
#define AON_CMU_PU_RC_OTHER                                 (1 << 16)
#define AON_CMU_PU_RC_PSC                                   (1 << 17)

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
#define AON_CMU_SEL_CODEC_DMA_SENS                          (1 << 9)
#define AON_CMU_PU_FLASH1_IO                                (1 << 10)
#define AON_CMU_SEL_PLLSYS_BTH                              (1 << 11)
#define AON_CMU_SEL_PLLSYS_CODEC                            (1 << 12)
#define AON_CMU_SEL_RCX8_CODEC                              (1 << 13)
#define AON_CMU_SEL_CLK_RC1M_AON                            (1 << 14)
#define AON_CMU_SEL_CLK_OSC_2                               (1 << 15)
#define AON_CMU_SEL_CLK_OSC_4                               (1 << 16)
#define AON_CMU_EN_CLK_SPI_ARB                              (1 << 17)
#define AON_CMU_SEL_CLK_RCX8_WF                             (1 << 18)
#define AON_CMU_EN_CLK_OSCX4_WF                             (1 << 19)
#define AON_CMU_EN_CLK_OSCX4_BTC                            (1 << 20)
#define AON_CMU_POWER_MODE_BT_DR                            (1 << 21)
#define AON_CMU_SEL_PLLSRC_PSRAM0                           (1 << 22)
#define AON_CMU_SEL_PLL_PSRAM0                              (1 << 23)
#define AON_CMU_SEL_PSRAM0_OSCX2                            (1 << 24)
#define AON_CMU_SEL_PSRAM0_OSCX4                            (1 << 25)
#define AON_CMU_SEL_RCX8_PSRAM0                             (1 << 26)
#define AON_CMU_SEL_CLK_OSCX2                               (1 << 27)
#define AON_CMU_SEL_CLK_OSCX4                               (1 << 28)
#define AON_CMU_SEL_PSRAM0_OSCD2                            (1 << 29)
#define AON_CMU_SEL_PSRAM0_OSCD4                            (1 << 30)
#define AON_CMU_SEL_TIMER_32K                               (1 << 31)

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
#define AON_CMU_SEL_CLK_RC1M_BTH                            (1 << 1)
#define AON_CMU_DLY_EN_RC                                   (1 << 2)
#define AON_CMU_TIMER_WTRC(n)                               (((n) & 0xF) << 3)
#define AON_CMU_TIMER_WTRC_MASK                             (0xF << 3)
#define AON_CMU_TIMER_WTRC_SHIFT                            (3)
#define AON_CMU_PU_PLLBB_DIV_MCU_MASK                       (1 << 7)
#define AON_CMU_SEL_SLEEP_CLK                               (1 << 8)
#define AON_CMU_EN_DLY2PU                                   (1 << 9)
#define AON_CMU_SEL_I2S0_WS_CODEC_OUT                       (1 << 10)
#define AON_CMU_SEL_I2S0_RX_DATA_CODEC                      (1 << 11)
#define AON_CMU_SEL_CODEC_DMA_RX_ACK                        (1 << 12)
#define AON_CMU_SEL_CODEC_DMA_RX_ACK_SND                    (1 << 13)
#define AON_CMU_SEL_CODEC_DMA_TX_ACK                        (1 << 14)
#define AON_CMU_SEL_CODEC_DMA_TX_ACK_SND                    (1 << 15)
#define AON_CMU_SEL_CODEC_DMA_TX_ACK_TRI                    (1 << 16)
#define AON_CMU_SEL_CODEC_DMA_RX_ACK_TRI                    (1 << 17)
#define AON_CMU_EN_PU_RC1M_AUTO                             (1 << 18)
#define AON_CMU_EN_PU_FAST_GPIO                             (1 << 19)
#define AON_CMU_EN_PU_FAST_TIMER                            (1 << 20)
#define AON_CMU_SEL_CODEC_HCLK_SENS_AON                     (1 << 21)
#define AON_CMU_EN_BT_RC_WKUP                               (1 << 22)
#define AON_CMU_RESTORE_IRQ_MASK                            (1 << 23)
#define AON_CMU_RC_SEL_EN                                   (1 << 24)
#define AON_CMU_EN_PU_RC1M_FAST                             (1 << 25)
#define AON_CMU_EN_PU_RC_FAST                               (1 << 26)
#define AON_CMU_SEL_CLK_RC1M(n)                             (((n) & 0x3) << 27)
#define AON_CMU_SEL_CLK_RC1M_MASK                           (0x3 << 27)
#define AON_CMU_SEL_CLK_RC1M_SHIFT                          (27)
#define AON_CMU_OSC_READY_AON_SYNC                          (1 << 29)

// reg_05c
#define AON_CMU_MASK_GPIO_PU_RC1M(n)                        (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_MASK_GPIO_PU_RC1M_MASK                      (0xFFFFFFFF << 0)
#define AON_CMU_MASK_GPIO_PU_RC1M_SHIFT                     (0)

// reg_060
#define AON_CMU_POL_GPIO_PU_RC1M(n)                         (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_POL_GPIO_PU_RC1M_MASK                       (0xFFFFFFFF << 0)
#define AON_CMU_POL_GPIO_PU_RC1M_SHIFT                      (0)

// reg_064
#define AON_CMU_TIMER_WT24(n)                               (((n) & 0x7FFF) << 0)
#define AON_CMU_TIMER_WT24_MASK                             (0x7FFF << 0)
#define AON_CMU_TIMER_WT24_SHIFT                            (0)
#define AON_CMU_TIMER_WT24_EN                               (1 << 15)
#define AON_CMU_EN_PU_FAST_SYS_PSC                          (1 << 16)
#define AON_CMU_EN_PU_FAST_BTH_PSC                          (1 << 17)
#define AON_CMU_EN_PU_FAST_BTC_PSC                          (1 << 18)
#define AON_CMU_EN_PU_FAST_WF_PSC                           (1 << 19)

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
#define AON_CMU_SEL_128_BTH                                 (1 << 2)
#define AON_CMU_SEL_192_BTH                                 (1 << 3)
#define AON_CMU_SEL_128_CODEC                               (1 << 4)
#define AON_CMU_SEL_192_CODEC                               (1 << 5)
#define AON_CMU_SEL_128_WF                                  (1 << 6)
#define AON_CMU_SEL_192_WF                                  (1 << 7)

// reg_074
#define AON_CMU_OSC_MCU_ON                                  (1 << 0)
#define AON_CMU_OSC_WF_ON                                   (1 << 1)
#define AON_CMU_OSC_BTH_ON                                  (1 << 2)
#define AON_CMU_OSC_BTC_ON                                  (1 << 3)
#define AON_CMU_OSCX4_BTC_ON                                (1 << 4)
#define AON_CMU_OSC_PSC_ON                                  (1 << 5)
#define AON_CMU_OSCX2_PSC_ON                                (1 << 6)
#define AON_CMU_OSCX4_PSC_ON                                (1 << 7)
#define AON_CMU_OSC_OTHR_ON                                 (1 << 8)
#define AON_CMU_OSCX2_OTHR_ON                               (1 << 9)
#define AON_CMU_OSCX4_OTHR_ON                               (1 << 10)
#define AON_CMU_OSCX4_WF_ON                                 (1 << 11)

// reg_078
#define AON_CMU_TIMER_WT24_SYS(n)                           (((n) & 0x1FFF) << 0)
#define AON_CMU_TIMER_WT24_SYS_MASK                         (0x1FFF << 0)
#define AON_CMU_TIMER_WT24_SYS_SHIFT                        (0)
#define AON_CMU_TIMER_WT24_BTH(n)                           (((n) & 0x1FFF) << 13)
#define AON_CMU_TIMER_WT24_BTH_MASK                         (0x1FFF << 13)
#define AON_CMU_TIMER_WT24_BTH_SHIFT                        (13)
#define AON_CMU_SEL_SLEEP_CLK_SYS                           (1 << 26)
#define AON_CMU_SEL_SLEEP_CLK_BTH                           (1 << 27)
#define AON_CMU_EN_PU_FAST_SYS                              (1 << 28)
#define AON_CMU_EN_PU_FAST_BTH                              (1 << 29)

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
#define AON_CMU_SEL_32K_PSC                                 (1 << 4)

// reg_088
#define AON_CMU_RAM_DSLP0(n)                                (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM_DSLP0_MASK                              (0xFFFF << 0)
#define AON_CMU_RAM_DSLP0_SHIFT                             (0)
#define AON_CMU_RAM_SD0(n)                                  (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM_SD0_MASK                                (0xFFFF << 16)
#define AON_CMU_RAM_SD0_SHIFT                               (16)

// reg_08c
#define AON_CMU_RAM_DSLP1(n)                                (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM_DSLP1_MASK                              (0xFFFF << 0)
#define AON_CMU_RAM_DSLP1_SHIFT                             (0)
#define AON_CMU_RAM_SD1(n)                                  (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM_SD1_MASK                                (0xFFFF << 16)
#define AON_CMU_RAM_SD1_SHIFT                               (16)

// reg_090
#define AON_CMU_RAM2_DSLP0(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM2_DSLP0_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM2_DSLP0_SHIFT                            (0)
#define AON_CMU_RAM2_SD0(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM2_SD0_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM2_SD0_SHIFT                              (16)

// reg_094
#define AON_CMU_RAM2_DSLP1(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM2_DSLP1_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM2_DSLP1_SHIFT                            (0)
#define AON_CMU_RAM2_SD1(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM2_SD1_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM2_SD1_SHIFT                              (16)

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
#define AON_CMU_SRAM9_CFG_SEL(n)                            (((n) & 0x3) << 18)
#define AON_CMU_SRAM9_CFG_SEL_MASK                          (0x3 << 18)
#define AON_CMU_SRAM9_CFG_SEL_SHIFT                         (18)
#define AON_CMU_SRAM10_CFG_SEL(n)                           (((n) & 0x3) << 20)
#define AON_CMU_SRAM10_CFG_SEL_MASK                         (0x3 << 20)
#define AON_CMU_SRAM10_CFG_SEL_SHIFT                        (20)
#define AON_CMU_SRAM11_CFG_SEL(n)                           (((n) & 0x3) << 22)
#define AON_CMU_SRAM11_CFG_SEL_MASK                         (0x3 << 22)
#define AON_CMU_SRAM11_CFG_SEL_SHIFT                        (22)
#define AON_CMU_SRAM12_CFG_SEL(n)                           (((n) & 0x3) << 24)
#define AON_CMU_SRAM12_CFG_SEL_MASK                         (0x3 << 24)
#define AON_CMU_SRAM12_CFG_SEL_SHIFT                        (24)
#define AON_CMU_SRAM13_CFG_SEL(n)                           (((n) & 0x3) << 26)
#define AON_CMU_SRAM13_CFG_SEL_MASK                         (0x3 << 26)
#define AON_CMU_SRAM13_CFG_SEL_SHIFT                        (26)
#define AON_CMU_SRAM14_CFG_SEL(n)                           (((n) & 0x3) << 28)
#define AON_CMU_SRAM14_CFG_SEL_MASK                         (0x3 << 28)
#define AON_CMU_SRAM14_CFG_SEL_SHIFT                        (28)
#define AON_CMU_SRAM15_CFG_SEL(n)                           (((n) & 0x3) << 30)
#define AON_CMU_SRAM15_CFG_SEL_MASK                         (0x3 << 30)
#define AON_CMU_SRAM15_CFG_SEL_SHIFT                        (30)

// reg_09c
#define AON_CMU_RAM10_DSLP1(n)                              (((n) & 0xFF) << 0)
#define AON_CMU_RAM10_DSLP1_MASK                            (0xFF << 0)
#define AON_CMU_RAM10_DSLP1_SHIFT                           (0)
#define AON_CMU_RAM10_SD1(n)                                (((n) & 0xFF) << 8)
#define AON_CMU_RAM10_SD1_MASK                              (0xFF << 8)
#define AON_CMU_RAM10_SD1_SHIFT                             (8)
#define AON_CMU_RAM10_DSLP0(n)                              (((n) & 0xFF) << 16)
#define AON_CMU_RAM10_DSLP0_MASK                            (0xFF << 16)
#define AON_CMU_RAM10_DSLP0_SHIFT                           (16)
#define AON_CMU_RAM10_SD0(n)                                (((n) & 0xFF) << 24)
#define AON_CMU_RAM10_SD0_MASK                              (0xFF << 24)
#define AON_CMU_RAM10_SD0_SHIFT                             (24)

// reg_0a0
#define AON_CMU_EN_CLK_32K_WF_ENABLE                        (1 << 0)
#define AON_CMU_EN_CLK_OSC_CODEC_ENABLE                     (1 << 1)
#define AON_CMU_EN_CLK_OSCX2_CODEC_ENABLE                   (1 << 2)
#define AON_CMU_EN_CLK_OSCX4_CODEC_ENABLE                   (1 << 3)
#define AON_CMU_EN_CLK_PLL_CODEC_ENABLE                     (1 << 4)
#define AON_CMU_EN_CLK_RC1M_MCU_ENABLE                      (1 << 5)
#define AON_CMU_EN_CLK_RC1M_BTH_ENABLE                      (1 << 6)
#define AON_CMU_PU_PLLBB_DIV_WF_ENABLE                      (1 << 7)
#define AON_CMU_PU_PLLBB_DIV_MCU_ENABLE                     (1 << 8)
#define AON_CMU_RC1M_AUTO_SYS_ENABLE                        (1 << 9)
#define AON_CMU_RC1M_AUTO_BTH_ENABLE                        (1 << 10)
#define AON_CMU_EN_CLK_AON_SYS_ENABLE                       (1 << 11)
#define AON_CMU_EN_CLK_AON_BTH_ENABLE                       (1 << 12)
#define AON_CMU_EN_CLK_AON_BTC_ENABLE                       (1 << 13)
#define AON_CMU_EN_CLK_AON_WF_ENABLE                        (1 << 14)
#define AON_CMU_EN_HCLK_SYS_AON_ENABLE                      (1 << 15)
#define AON_CMU_EN_HCLK_BTH_AON_ENABLE                      (1 << 16)
#define AON_CMU_PU_RC1M_AON_ENABLE                          (1 << 17)
#define AON_CMU_EN_64_DIG_ENABLE                            (1 << 18)
#define AON_CMU_EN_128_DIG_ENABLE                           (1 << 19)
#define AON_CMU_OSC_AUTO_SYS_ENABLE                         (1 << 20)
#define AON_CMU_OSC_AUTO_BTH_ENABLE                         (1 << 21)
#define AON_CMU_EN_CLK_OSCD2_ENABLE                         (1 << 22)

// reg_0a4
#define AON_CMU_EN_CLK_32K_WF_DISABLE                       (1 << 0)
#define AON_CMU_EN_CLK_OSC_CODEC_DISABLE                    (1 << 1)
#define AON_CMU_EN_CLK_OSCX2_CODEC_DISABLE                  (1 << 2)
#define AON_CMU_EN_CLK_OSCX4_CODEC_DISABLE                  (1 << 3)
#define AON_CMU_EN_CLK_PLL_CODEC_DISABLE                    (1 << 4)
#define AON_CMU_EN_CLK_RC1M_MCU_DISABLE                     (1 << 5)
#define AON_CMU_EN_CLK_RC1M_BTH_DISABLE                     (1 << 6)
#define AON_CMU_PU_PLLBB_DIV_WF_DISABLE                     (1 << 7)
#define AON_CMU_PU_PLLBB_DIV_MCU_DISABLE                    (1 << 8)
#define AON_CMU_RC1M_AUTO_SYS_DISABLE                       (1 << 9)
#define AON_CMU_RC1M_AUTO_BTH_DISABLE                       (1 << 10)
#define AON_CMU_EN_CLK_AON_SYS_DISABLE                      (1 << 11)
#define AON_CMU_EN_CLK_AON_BTH_DISABLE                      (1 << 12)
#define AON_CMU_EN_CLK_AON_BTC_DISABLE                      (1 << 13)
#define AON_CMU_EN_CLK_AON_WF_DISABLE                       (1 << 14)
#define AON_CMU_EN_HCLK_SYS_AON_DISABLE                     (1 << 15)
#define AON_CMU_EN_HCLK_BTH_AON_DISABLE                     (1 << 16)
#define AON_CMU_PU_RC1M_AON_DISABLE                         (1 << 17)
#define AON_CMU_EN_64_DIG_DISABLE                           (1 << 18)
#define AON_CMU_EN_128_DIG_DISABLE                          (1 << 19)
#define AON_CMU_OSC_AUTO_SYS_DISABLE                        (1 << 20)
#define AON_CMU_OSC_AUTO_BTH_DISABLE                        (1 << 21)
#define AON_CMU_EN_CLK_OSCD2_DISABLE                        (1 << 22)

// reg_0a8
#define AON_CMU_VTOR_RESERVED0(n)                           (((n) & 0x7F) << 0)
#define AON_CMU_VTOR_RESERVED0_MASK                         (0x7F << 0)
#define AON_CMU_VTOR_RESERVED0_SHIFT                        (0)
#define AON_CMU_VTOR_CORE_SYS(n)                            (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_CORE_SYS_MASK                          (0x1FFFFFF << 7)
#define AON_CMU_VTOR_CORE_SYS_SHIFT                         (7)

// reg_0ac
#define AON_CMU_VTOR_CORE_WF(n)                             (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_CORE_WF_MASK                           (0x1FFFFFF << 7)
#define AON_CMU_VTOR_CORE_WF_SHIFT                          (7)

// reg_0b0
#define AON_CMU_RAM3_DSLP0(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM3_DSLP0_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM3_DSLP0_SHIFT                            (0)
#define AON_CMU_RAM3_SD0(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM3_SD0_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM3_SD0_SHIFT                              (16)

// reg_0b4
#define AON_CMU_VTOR_RESERVED1(n)                           (((n) & 0x7F) << 0)
#define AON_CMU_VTOR_RESERVED1_MASK                         (0x7F << 0)
#define AON_CMU_VTOR_RESERVED1_SHIFT                        (0)
#define AON_CMU_VTOR_CORE1_SYS(n)                           (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_CORE1_SYS_MASK                         (0x1FFFFFF << 7)
#define AON_CMU_VTOR_CORE1_SYS_SHIFT                        (7)

// reg_0b8
#define AON_CMU_VTOR_RESERVED2(n)                           (((n) & 0x7F) << 0)
#define AON_CMU_VTOR_RESERVED2_MASK                         (0x7F << 0)
#define AON_CMU_VTOR_RESERVED2_SHIFT                        (0)
#define AON_CMU_VTOR_CORE_BTH(n)                            (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_CORE_BTH_MASK                          (0x1FFFFFF << 7)
#define AON_CMU_VTOR_CORE_BTH_SHIFT                         (7)

// reg_0bc
#define AON_CMU_VTOR_RESERVED3(n)                           (((n) & 0x7F) << 0)
#define AON_CMU_VTOR_RESERVED3_MASK                         (0x7F << 0)
#define AON_CMU_VTOR_RESERVED3_SHIFT                        (0)
#define AON_CMU_VTOR_CORE1_BTH(n)                           (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_CORE1_BTH_MASK                         (0x1FFFFFF << 7)
#define AON_CMU_VTOR_CORE1_BTH_SHIFT                        (7)

// reg_0c0
#define AON_CMU_RAM_RTSEL(n)                                (((n) & 0x3) << 0)
#define AON_CMU_RAM_RTSEL_MASK                              (0x3 << 0)
#define AON_CMU_RAM_RTSEL_SHIFT                             (0)
#define AON_CMU_RAM_WTSEL(n)                                (((n) & 0x3) << 2)
#define AON_CMU_RAM_WTSEL_MASK                              (0x3 << 2)
#define AON_CMU_RAM_WTSEL_SHIFT                             (2)
#define AON_CMU_RF_RTSEL(n)                                 (((n) & 0x3) << 4)
#define AON_CMU_RF_RTSEL_MASK                               (0x3 << 4)
#define AON_CMU_RF_RTSEL_SHIFT                              (4)
#define AON_CMU_RF_WTSEL(n)                                 (((n) & 0x3) << 6)
#define AON_CMU_RF_WTSEL_MASK                               (0x3 << 6)
#define AON_CMU_RF_WTSEL_SHIFT                              (6)
#define AON_CMU_BT_RAM_RTSEL(n)                             (((n) & 0x3) << 8)
#define AON_CMU_BT_RAM_RTSEL_MASK                           (0x3 << 8)
#define AON_CMU_BT_RAM_RTSEL_SHIFT                          (8)
#define AON_CMU_BT_RAM_WTSEL(n)                             (((n) & 0x3) << 10)
#define AON_CMU_BT_RAM_WTSEL_MASK                           (0x3 << 10)
#define AON_CMU_BT_RAM_WTSEL_SHIFT                          (10)
#define AON_CMU_BT_RF_RTSEL(n)                              (((n) & 0x3) << 12)
#define AON_CMU_BT_RF_RTSEL_MASK                            (0x3 << 12)
#define AON_CMU_BT_RF_RTSEL_SHIFT                           (12)
#define AON_CMU_BT_RF_WTSEL(n)                              (((n) & 0x3) << 14)
#define AON_CMU_BT_RF_WTSEL_MASK                            (0x3 << 14)
#define AON_CMU_BT_RF_WTSEL_SHIFT                           (14)
#define AON_CMU_WF_RAM_RTSEL(n)                             (((n) & 0x3) << 16)
#define AON_CMU_WF_RAM_RTSEL_MASK                           (0x3 << 16)
#define AON_CMU_WF_RAM_RTSEL_SHIFT                          (16)
#define AON_CMU_WF_RAM_WTSEL(n)                             (((n) & 0x3) << 18)
#define AON_CMU_WF_RAM_WTSEL_MASK                           (0x3 << 18)
#define AON_CMU_WF_RAM_WTSEL_SHIFT                          (18)
#define AON_CMU_WF_RF_RTSEL(n)                              (((n) & 0x3) << 20)
#define AON_CMU_WF_RF_RTSEL_MASK                            (0x3 << 20)
#define AON_CMU_WF_RF_RTSEL_SHIFT                           (20)
#define AON_CMU_WF_RF_WTSEL(n)                              (((n) & 0x3) << 22)
#define AON_CMU_WF_RF_WTSEL_MASK                            (0x3 << 22)
#define AON_CMU_WF_RF_WTSEL_SHIFT                           (22)
#define AON_CMU_BTH_RAM_RTSEL(n)                            (((n) & 0x3) << 24)
#define AON_CMU_BTH_RAM_RTSEL_MASK                          (0x3 << 24)
#define AON_CMU_BTH_RAM_RTSEL_SHIFT                         (24)
#define AON_CMU_BTH_RAM_WTSEL(n)                            (((n) & 0x3) << 26)
#define AON_CMU_BTH_RAM_WTSEL_MASK                          (0x3 << 26)
#define AON_CMU_BTH_RAM_WTSEL_SHIFT                         (26)
#define AON_CMU_BTH_RF_RTSEL(n)                             (((n) & 0x3) << 28)
#define AON_CMU_BTH_RF_RTSEL_MASK                           (0x3 << 28)
#define AON_CMU_BTH_RF_RTSEL_SHIFT                          (28)
#define AON_CMU_BTH_RF_WTSEL(n)                             (((n) & 0x3) << 30)
#define AON_CMU_BTH_RF_WTSEL_MASK                           (0x3 << 30)
#define AON_CMU_BTH_RF_WTSEL_SHIFT                          (30)

// reg_0c4
#define AON_CMU_SOFT_RSTN_MCU_PULSE                         (1 << 0)
#define AON_CMU_SOFT_RSTN_CODEC_PULSE                       (1 << 1)
#define AON_CMU_SOFT_RSTN_SENS_PULSE                        (1 << 2)
#define AON_CMU_SOFT_RSTN_BT_PULSE                          (1 << 3)
#define AON_CMU_SOFT_RSTN_WF_PULSE                          (1 << 4)
#define AON_CMU_SOFT_RSTN_MCUCPU0_PULSE                     (1 << 5)
#define AON_CMU_SOFT_RSTN_MCUCPU1_PULSE                     (1 << 6)
#define AON_CMU_SOFT_RSTN_BTCPU_PULSE                       (1 << 7)
#define AON_CMU_SOFT_RSTN_BTH_PULSE                         (1 << 8)
#define AON_CMU_SOFT_RSTN_BTHCPU0_PULSE                     (1 << 9)
#define AON_CMU_SOFT_RSTN_MCUDSP0_PULSE                     (1 << 10)
#define AON_CMU_SOFT_RSTN_WFCPU_PULSE                       (1 << 11)
#define AON_CMU_SOFT_RSTN_BTHCPU1_PULSE                     (1 << 12)
#define AON_CMU_SOFT_RSTN_MCUDSP1_PULSE                     (1 << 13)
#define AON_CMU_GLOBAL_RESETN_PULSE                         (1 << 14)

// reg_0c8
#define AON_CMU_SOFT_RSTN_MCU_SET                           (1 << 0)
#define AON_CMU_SOFT_RSTN_CODEC_SET                         (1 << 1)
#define AON_CMU_SOFT_RSTN_SENS_SET                          (1 << 2)
#define AON_CMU_SOFT_RSTN_BT_SET                            (1 << 3)
#define AON_CMU_SOFT_RSTN_WF_SET                            (1 << 4)
#define AON_CMU_SOFT_RSTN_MCUCPU0_SET                       (1 << 5)
#define AON_CMU_SOFT_RSTN_MCUCPU1_SET                       (1 << 6)
#define AON_CMU_SOFT_RSTN_BTCPU_SET                         (1 << 7)
#define AON_CMU_SOFT_RSTN_BTH_SET                           (1 << 8)
#define AON_CMU_SOFT_RSTN_BTHCPU0_SET                       (1 << 9)
#define AON_CMU_SOFT_RSTN_MCUDSP0_SET                       (1 << 10)
#define AON_CMU_SOFT_RSTN_WFCPU_SET                         (1 << 11)
#define AON_CMU_SOFT_RSTN_BTHCPU1_SET                       (1 << 12)
#define AON_CMU_SOFT_RSTN_MCUDSP1_SET                       (1 << 13)
#define AON_CMU_GLOBAL_RESETN_SET                           (1 << 14)

// reg_0cc
#define AON_CMU_SOFT_RSTN_MCU_CLR                           (1 << 0)
#define AON_CMU_SOFT_RSTN_CODEC_CLR                         (1 << 1)
#define AON_CMU_SOFT_RSTN_SENS_CLR                          (1 << 2)
#define AON_CMU_SOFT_RSTN_BT_CLR                            (1 << 3)
#define AON_CMU_SOFT_RSTN_WF_CLR                            (1 << 4)
#define AON_CMU_SOFT_RSTN_MCUCPU0_CLR                       (1 << 5)
#define AON_CMU_SOFT_RSTN_MCUCPU1_CLR                       (1 << 6)
#define AON_CMU_SOFT_RSTN_BTCPU_CLR                         (1 << 7)
#define AON_CMU_SOFT_RSTN_BTH_CLR                           (1 << 8)
#define AON_CMU_SOFT_RSTN_BTHCPU0_CLR                       (1 << 9)
#define AON_CMU_SOFT_RSTN_MCUDSP0_CLR                       (1 << 10)
#define AON_CMU_SOFT_RSTN_WFCPU_CLR                         (1 << 11)
#define AON_CMU_SOFT_RSTN_BTHCPU1_CLR                       (1 << 12)
#define AON_CMU_SOFT_RSTN_MCUDSP1_CLR                       (1 << 13)
#define AON_CMU_GLOBAL_RESETN_CLR                           (1 << 14)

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
#define AON_CMU_RAM8_DSLP0(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM8_DSLP0_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM8_DSLP0_SHIFT                            (0)
#define AON_CMU_RAM8_SD0(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM8_SD0_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM8_SD0_SHIFT                              (16)

// reg_0d8
#define AON_CMU_RAM8_DSLP1(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM8_DSLP1_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM8_DSLP1_SHIFT                            (0)
#define AON_CMU_RAM8_SD1(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM8_SD1_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM8_SD1_SHIFT                              (16)

// reg_0dc
#define AON_CMU_SYS_RAM_BLK0_SEL(n)                         (((n) & 0x7) << 0)
#define AON_CMU_SYS_RAM_BLK0_SEL_MASK                       (0x7 << 0)
#define AON_CMU_SYS_RAM_BLK0_SEL_SHIFT                      (0)
#define AON_CMU_SYS_RAM_BLK1_SEL(n)                         (((n) & 0x7) << 3)
#define AON_CMU_SYS_RAM_BLK1_SEL_MASK                       (0x7 << 3)
#define AON_CMU_SYS_RAM_BLK1_SEL_SHIFT                      (3)
#define AON_CMU_SYS_RAM_BLK2_SEL(n)                         (((n) & 0x7) << 6)
#define AON_CMU_SYS_RAM_BLK2_SEL_MASK                       (0x7 << 6)
#define AON_CMU_SYS_RAM_BLK2_SEL_SHIFT                      (6)
#define AON_CMU_SYS_RAM_BLK3_SEL(n)                         (((n) & 0x7) << 9)
#define AON_CMU_SYS_RAM_BLK3_SEL_MASK                       (0x7 << 9)
#define AON_CMU_SYS_RAM_BLK3_SEL_SHIFT                      (9)
#define AON_CMU_SYS_RAM_BLK4_SEL(n)                         (((n) & 0x7) << 12)
#define AON_CMU_SYS_RAM_BLK4_SEL_MASK                       (0x7 << 12)
#define AON_CMU_SYS_RAM_BLK4_SEL_SHIFT                      (12)
#define AON_CMU_SYS_RAM_BLK5_SEL(n)                         (((n) & 0x7) << 15)
#define AON_CMU_SYS_RAM_BLK5_SEL_MASK                       (0x7 << 15)
#define AON_CMU_SYS_RAM_BLK5_SEL_SHIFT                      (15)
#define AON_CMU_SYS_RAM_BLK6_SEL(n)                         (((n) & 0x7) << 18)
#define AON_CMU_SYS_RAM_BLK6_SEL_MASK                       (0x7 << 18)
#define AON_CMU_SYS_RAM_BLK6_SEL_SHIFT                      (18)
#define AON_CMU_SYS_RAM_BLK7_SEL(n)                         (((n) & 0x7) << 21)
#define AON_CMU_SYS_RAM_BLK7_SEL_MASK                       (0x7 << 21)
#define AON_CMU_SYS_RAM_BLK7_SEL_SHIFT                      (21)

// reg_0e0
#define AON_CMU_SYS_RAM_BLK8_SEL(n)                         (((n) & 0x7) << 0)
#define AON_CMU_SYS_RAM_BLK8_SEL_MASK                       (0x7 << 0)
#define AON_CMU_SYS_RAM_BLK8_SEL_SHIFT                      (0)
#define AON_CMU_SYS_RAM_BLK9_SEL(n)                         (((n) & 0x7) << 3)
#define AON_CMU_SYS_RAM_BLK9_SEL_MASK                       (0x7 << 3)
#define AON_CMU_SYS_RAM_BLK9_SEL_SHIFT                      (3)
#define AON_CMU_SYS_RAM_BLK10_SEL(n)                        (((n) & 0x7) << 6)
#define AON_CMU_SYS_RAM_BLK10_SEL_MASK                      (0x7 << 6)
#define AON_CMU_SYS_RAM_BLK10_SEL_SHIFT                     (6)
#define AON_CMU_SYS_RAM_BLK11_SEL(n)                        (((n) & 0x7) << 9)
#define AON_CMU_SYS_RAM_BLK11_SEL_MASK                      (0x7 << 9)
#define AON_CMU_SYS_RAM_BLK11_SEL_SHIFT                     (9)
#define AON_CMU_SYS_RAM_BLK12_SEL(n)                        (((n) & 0x7) << 12)
#define AON_CMU_SYS_RAM_BLK12_SEL_MASK                      (0x7 << 12)
#define AON_CMU_SYS_RAM_BLK12_SEL_SHIFT                     (12)
#define AON_CMU_SYS_RAM_BLK13_SEL(n)                        (((n) & 0x7) << 15)
#define AON_CMU_SYS_RAM_BLK13_SEL_MASK                      (0x7 << 15)
#define AON_CMU_SYS_RAM_BLK13_SEL_SHIFT                     (15)
#define AON_CMU_SYS_RAM_BLK14_SEL(n)                        (((n) & 0x7) << 18)
#define AON_CMU_SYS_RAM_BLK14_SEL_MASK                      (0x7 << 18)
#define AON_CMU_SYS_RAM_BLK14_SEL_SHIFT                     (18)
#define AON_CMU_SYS_RAM_BLK15_SEL(n)                        (((n) & 0x7) << 21)
#define AON_CMU_SYS_RAM_BLK15_SEL_MASK                      (0x7 << 21)
#define AON_CMU_SYS_RAM_BLK15_SEL_SHIFT                     (21)

// reg_0e4
#define AON_CMU_RAM3_DSLP1(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM3_DSLP1_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM3_DSLP1_SHIFT                            (0)
#define AON_CMU_RAM3_SD1(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM3_SD1_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM3_SD1_SHIFT                              (16)

// reg_0e8
#define AON_CMU_RAM4_DSLP0(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM4_DSLP0_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM4_DSLP0_SHIFT                            (0)
#define AON_CMU_RAM4_SD0(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM4_SD0_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM4_SD0_SHIFT                              (16)

// reg_0ec
#define AON_CMU_RAM4_DSLP1(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM4_DSLP1_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM4_DSLP1_SHIFT                            (0)
#define AON_CMU_RAM4_SD1(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM4_SD1_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM4_SD1_SHIFT                              (16)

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

// reg_144
#define AON_CMU_RAM9_DSLP0(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM9_DSLP0_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM9_DSLP0_SHIFT                            (0)
#define AON_CMU_RAM9_SD0(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM9_SD0_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM9_SD0_SHIFT                              (16)

// reg_148
#define AON_CMU_RAM9_DSLP1(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM9_DSLP1_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM9_DSLP1_SHIFT                            (0)
#define AON_CMU_RAM9_SD1(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM9_SD1_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM9_SD1_SHIFT                              (16)

// reg_14c
#define AON_CMU_DEBUG3(n)                                   (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_DEBUG3_MASK                                 (0xFFFFFFFF << 0)
#define AON_CMU_DEBUG3_SHIFT                                (0)

// reg_150
#define AON_CMU_REG_PSRAM_PHY_P2S_BYPASS                    (1 << 0)
#define AON_CMU_REG_PSRAM_PHY_ANA_BYPASS                    (1 << 1)
#define AON_CMU_REG_PSRAM_PHY_P2S_BYPASS2                   (1 << 2)
#define AON_CMU_REG_PSRAM_PHY_ANA_BYPASS2                   (1 << 3)
#define AON_CMU_REG_PSRAM_LDO_PU                            (1 << 4)
#define AON_CMU_REG_PSRAM_LDO_PRECHARGE                     (1 << 5)
#define AON_CMU_REG_PSRAM_PU_AVDDQ                          (1 << 6)
#define AON_CMU_REG_PSRAM_PU_DVDD                           (1 << 7)
#define AON_CMU_REG_PSRAM_PU_VCORE                          (1 << 8)
#define AON_CMU_REG_PSRAM_PU_CEB                            (1 << 9)
#define AON_CMU_REG_PSRAM_PAD_EN_SEL                        (1 << 10)
#define AON_CMU_REG_PSRAM_PU_AVDDQ2                         (1 << 11)
#define AON_CMU_REG_PSRAM_PU_DVDD2                          (1 << 12)
#define AON_CMU_REG_PSRAM_PU_VCORE2                         (1 << 13)
#define AON_CMU_REG_PSRAM_PU_CEB2                           (1 << 14)
#define AON_CMU_REG_PSRAM_PAD_EN_SEL2                       (1 << 15)
#define AON_CMU_REG_PSRAM_DLL_CK_RDY                        (1 << 16)
#define AON_CMU_REG_PSRAM_DLL_RESETB                        (1 << 17)
#define AON_CMU_REG_PSRAM_PHY_RSTN                          (1 << 18)
#define AON_CMU_REG_PSRAM_PHY_RSTN2                         (1 << 19)

// reg_154
#define AON_CMU_REG_SPIFLASH1_SCLK_EDGE                     (1 << 0)
#define AON_CMU_REG_SPIFLASH2_SCLK_EDGE                     (1 << 1)
#define AON_CMU_PU_FLASH2_IO                                (1 << 2)
#define AON_CMU_FLASH2_IODRV(n)                             (((n) & 0x7) << 3)
#define AON_CMU_FLASH2_IODRV_MASK                           (0x7 << 3)
#define AON_CMU_FLASH2_IODRV_SHIFT                          (3)
#define AON_CMU_FLASH2_IOEN_DR                              (1 << 6)
#define AON_CMU_FLASH2_IOEN(n)                              (((n) & 0xFF) << 7)
#define AON_CMU_FLASH2_IOEN_MASK                            (0xFF << 7)
#define AON_CMU_FLASH2_IOEN_SHIFT                           (7)
#define AON_CMU_FLASH0_X16_SEL                              (1 << 15)
#define AON_CMU_FLASH_BTC_SEL                               (1 << 16)
#define AON_CMU_FLASH0_X8_SEL                               (1 << 17)
#define AON_CMU_FLASH1_X8_SEL                               (1 << 18)
#define AON_CMU_FLASH2_X8_SEL                               (1 << 19)
#define AON_CMU_FLASH0_WP_SEL                               (1 << 20)
#define AON_CMU_FLASH1_WP_SEL                               (1 << 21)
#define AON_CMU_FLASH2_WP_SEL                               (1 << 22)
#define AON_CMU_FLASH2_GPIO_SEL                             (1 << 23)
#define AON_CMU_SPIFLASH1_ECS                               (1 << 24)
#define AON_CMU_SPIFLASH2_ECS                               (1 << 25)

// reg_158
#define AON_CMU_SYS_CEN_MSK_EN                              (1 << 0)
#define AON_CMU_BTH_CEN_MSK_EN                              (1 << 1)
#define AON_CMU_BTC_CEN_MSK_EN                              (1 << 2)
#define AON_CMU_SES_CEN_MSK_EN                              (1 << 3)
#define AON_CMU_DSLP_FORCE_ON_BT                            (1 << 4)
#define AON_CMU_DSLP_FORCE_ON_SYS                           (1 << 5)
#define AON_CMU_DSLP_FORCE_ON_BTH                           (1 << 6)
#define AON_CMU_DSLP_FORCE_ON_WF                            (1 << 7)
#define AON_CMU_SEL_BT_SLEEP_STAT_MODE                      (1 << 8)

// reg_15c
#define AON_CMU_M55_COREPREQ                                (1 << 0)
#define AON_CMU_M55_COREPSTATE(n)                           (((n) & 0x1F) << 1)
#define AON_CMU_M55_COREPSTATE_MASK                         (0x1F << 1)
#define AON_CMU_M55_COREPSTATE_SHIFT                        (1)
#define AON_CMU_M55_WICCONTROL(n)                           (((n) & 0x3) << 6)
#define AON_CMU_M55_WICCONTROL_MASK                         (0x3 << 6)
#define AON_CMU_M55_WICCONTROL_SHIFT                        (6)
#define AON_CMU_M55_C1_COREPREQ                             (1 << 8)
#define AON_CMU_M55_C1_COREPSTATE(n)                        (((n) & 0x1F) << 9)
#define AON_CMU_M55_C1_COREPSTATE_MASK                      (0x1F << 9)
#define AON_CMU_M55_C1_COREPSTATE_SHIFT                     (9)
#define AON_CMU_M55_C1_WICCONTROL(n)                        (((n) & 0x3) << 14)
#define AON_CMU_M55_C1_WICCONTROL_MASK                      (0x3 << 14)
#define AON_CMU_M55_C1_WICCONTROL_SHIFT                     (14)

// reg_160
#define AON_CMU_DSP_C0_RUNSTALL                             (1 << 0)
#define AON_CMU_DSP_C0_STATVECTORSEL                        (1 << 1)
#define AON_CMU_DSP_C1_RUNSTALL                             (1 << 2)
#define AON_CMU_DSP_C1_STATVECTORSEL                        (1 << 3)

// reg_164
#define AON_CMU_DSP_C0_VTOR(n)                              (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_DSP_C0_VTOR_MASK                            (0xFFFFFFFF << 0)
#define AON_CMU_DSP_C0_VTOR_SHIFT                           (0)

// reg_168
#define AON_CMU_VTOR_CORE_BTC(n)                            (((n) & 0x1FFFFFF) << 7)
#define AON_CMU_VTOR_CORE_BTC_MASK                          (0x1FFFFFF << 7)
#define AON_CMU_VTOR_CORE_BTC_SHIFT                         (7)

// reg_16c
#define AON_CMU_RAM7_DSLP0(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM7_DSLP0_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM7_DSLP0_SHIFT                            (0)
#define AON_CMU_RAM7_SD0(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM7_SD0_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM7_SD0_SHIFT                              (16)

// reg_170
#define AON_CMU_RAM7_DSLP1(n)                               (((n) & 0xFFFF) << 0)
#define AON_CMU_RAM7_DSLP1_MASK                             (0xFFFF << 0)
#define AON_CMU_RAM7_DSLP1_SHIFT                            (0)
#define AON_CMU_RAM7_SD1(n)                                 (((n) & 0xFFFF) << 16)
#define AON_CMU_RAM7_SD1_MASK                               (0xFFFF << 16)
#define AON_CMU_RAM7_SD1_SHIFT                              (16)

// reg_174
#define AON_CMU_DSP_C1_VTOR(n)                              (((n) & 0xFFFFFFFF) << 0)
#define AON_CMU_DSP_C1_VTOR_MASK                            (0xFFFFFFFF << 0)
#define AON_CMU_DSP_C1_VTOR_SHIFT                           (0)

// reg_178
#define AON_CMU_RAM_WASEN                                   (1 << 0)
#define AON_CMU_RAM_WASSEL(n)                               (((n) & 0x3) << 1)
#define AON_CMU_RAM_WASSEL_MASK                             (0x3 << 1)
#define AON_CMU_RAM_WASSEL_SHIFT                            (1)
#define AON_CMU_BTC_RAM_WASEN                               (1 << 3)
#define AON_CMU_BTC_RAM_WASSEL(n)                           (((n) & 0x3) << 4)
#define AON_CMU_BTC_RAM_WASSEL_MASK                         (0x3 << 4)
#define AON_CMU_BTC_RAM_WASSEL_SHIFT                        (4)
#define AON_CMU_BTH_RAM_WASEN                               (1 << 6)
#define AON_CMU_BTH_RAM_WASSEL(n)                           (((n) & 0x3) << 7)
#define AON_CMU_BTH_RAM_WASSEL_MASK                         (0x3 << 7)
#define AON_CMU_BTH_RAM_WASSEL_SHIFT                        (7)
#define AON_CMU_WF_RAM_WASEN                                (1 << 9)
#define AON_CMU_WF_RAM_WASSEL(n)                            (((n) & 0x3) << 10)
#define AON_CMU_WF_RAM_WASSEL_MASK                          (0x3 << 10)
#define AON_CMU_WF_RAM_WASSEL_SHIFT                         (10)
#define AON_CMU_CODEC_RAM_WASEN                             (1 << 12)
#define AON_CMU_CODEC_RAM_WASSEL(n)                         (((n) & 0x3) << 13)
#define AON_CMU_CODEC_RAM_WASSEL_MASK                       (0x3 << 13)
#define AON_CMU_CODEC_RAM_WASSEL_SHIFT                      (13)
#define AON_CMU_CODEC_RAM_RTSEL(n)                          (((n) & 0x3) << 15)
#define AON_CMU_CODEC_RAM_RTSEL_MASK                        (0x3 << 15)
#define AON_CMU_CODEC_RAM_RTSEL_SHIFT                       (15)
#define AON_CMU_CODEC_RAM_WTSEL(n)                          (((n) & 0x3) << 17)
#define AON_CMU_CODEC_RAM_WTSEL_MASK                        (0x3 << 17)
#define AON_CMU_CODEC_RAM_WTSEL_SHIFT                       (17)
#define AON_CMU_CODEC_RF_RTSEL(n)                           (((n) & 0x3) << 19)
#define AON_CMU_CODEC_RF_RTSEL_MASK                         (0x3 << 19)
#define AON_CMU_CODEC_RF_RTSEL_SHIFT                        (19)
#define AON_CMU_CODEC_RF_WTSEL(n)                           (((n) & 0x3) << 21)
#define AON_CMU_CODEC_RF_WTSEL_MASK                         (0x3 << 21)
#define AON_CMU_CODEC_RF_WTSEL_SHIFT                        (21)
#define AON_CMU_RAM_DSLPLV                                  (1 << 23)

// reg_17c
#define AON_CMU_SYS_RAM_BLK16_SEL(n)                        (((n) & 0x7) << 0)
#define AON_CMU_SYS_RAM_BLK16_SEL_MASK                      (0x7 << 0)
#define AON_CMU_SYS_RAM_BLK16_SEL_SHIFT                     (0)
#define AON_CMU_SYS_RAM_BLK17_SEL(n)                        (((n) & 0x7) << 3)
#define AON_CMU_SYS_RAM_BLK17_SEL_MASK                      (0x7 << 3)
#define AON_CMU_SYS_RAM_BLK17_SEL_SHIFT                     (3)
#define AON_CMU_SYS_RAM_BLK18_SEL(n)                        (((n) & 0x7) << 6)
#define AON_CMU_SYS_RAM_BLK18_SEL_MASK                      (0x7 << 6)
#define AON_CMU_SYS_RAM_BLK18_SEL_SHIFT                     (6)
#define AON_CMU_SYS_RAM_BLK19_SEL(n)                        (((n) & 0x7) << 9)
#define AON_CMU_SYS_RAM_BLK19_SEL_MASK                      (0x7 << 9)
#define AON_CMU_SYS_RAM_BLK19_SEL_SHIFT                     (9)
#define AON_CMU_SYS_RAM_BLK20_SEL(n)                        (((n) & 0x7) << 12)
#define AON_CMU_SYS_RAM_BLK20_SEL_MASK                      (0x7 << 12)
#define AON_CMU_SYS_RAM_BLK20_SEL_SHIFT                     (12)
#define AON_CMU_SYS_RAM_BLK21_SEL(n)                        (((n) & 0x7) << 15)
#define AON_CMU_SYS_RAM_BLK21_SEL_MASK                      (0x7 << 15)
#define AON_CMU_SYS_RAM_BLK21_SEL_SHIFT                     (15)
#define AON_CMU_SYS_RAM_BLK22_SEL(n)                        (((n) & 0x7) << 18)
#define AON_CMU_SYS_RAM_BLK22_SEL_MASK                      (0x7 << 18)
#define AON_CMU_SYS_RAM_BLK22_SEL_SHIFT                     (18)
#define AON_CMU_SYS_RAM_BLK23_SEL(n)                        (((n) & 0x7) << 21)
#define AON_CMU_SYS_RAM_BLK23_SEL_MASK                      (0x7 << 21)
#define AON_CMU_SYS_RAM_BLK23_SEL_SHIFT                     (21)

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

// reg_198
#define AON_CMU_SYS_RAM_BLK24_SEL(n)                        (((n) & 0x7) << 0)
#define AON_CMU_SYS_RAM_BLK24_SEL_MASK                      (0x7 << 0)
#define AON_CMU_SYS_RAM_BLK24_SEL_SHIFT                     (0)
#define AON_CMU_SYS_RAM_BLK25_SEL(n)                        (((n) & 0x7) << 3)
#define AON_CMU_SYS_RAM_BLK25_SEL_MASK                      (0x7 << 3)
#define AON_CMU_SYS_RAM_BLK25_SEL_SHIFT                     (3)
#define AON_CMU_SYS_RAM_BLK26_SEL(n)                        (((n) & 0x7) << 6)
#define AON_CMU_SYS_RAM_BLK26_SEL_MASK                      (0x7 << 6)
#define AON_CMU_SYS_RAM_BLK26_SEL_SHIFT                     (6)
#define AON_CMU_SYS_RAM_BLK27_SEL(n)                        (((n) & 0x7) << 9)
#define AON_CMU_SYS_RAM_BLK27_SEL_MASK                      (0x7 << 9)
#define AON_CMU_SYS_RAM_BLK27_SEL_SHIFT                     (9)
#define AON_CMU_SYS_RAM_BLK28_SEL(n)                        (((n) & 0x7) << 12)
#define AON_CMU_SYS_RAM_BLK28_SEL_MASK                      (0x7 << 12)
#define AON_CMU_SYS_RAM_BLK28_SEL_SHIFT                     (12)
#define AON_CMU_SYS_RAM_BLK29_SEL(n)                        (((n) & 0x7) << 15)
#define AON_CMU_SYS_RAM_BLK29_SEL_MASK                      (0x7 << 15)
#define AON_CMU_SYS_RAM_BLK29_SEL_SHIFT                     (15)
#define AON_CMU_SYS_RAM_BLK30_SEL(n)                        (((n) & 0x7) << 18)
#define AON_CMU_SYS_RAM_BLK30_SEL_MASK                      (0x7 << 18)
#define AON_CMU_SYS_RAM_BLK30_SEL_SHIFT                     (18)
#define AON_CMU_SYS_RAM_BLK31_SEL(n)                        (((n) & 0x7) << 21)
#define AON_CMU_SYS_RAM_BLK31_SEL_MASK                      (0x7 << 21)
#define AON_CMU_SYS_RAM_BLK31_SEL_SHIFT                     (21)

// reg_19c
#define AON_CMU_SYS_RAM_BLK32_SEL(n)                        (((n) & 0x7) << 0)
#define AON_CMU_SYS_RAM_BLK32_SEL_MASK                      (0x7 << 0)
#define AON_CMU_SYS_RAM_BLK32_SEL_SHIFT                     (0)
#define AON_CMU_SYS_RAM_BLK33_SEL(n)                        (((n) & 0x7) << 3)
#define AON_CMU_SYS_RAM_BLK33_SEL_MASK                      (0x7 << 3)
#define AON_CMU_SYS_RAM_BLK33_SEL_SHIFT                     (3)
#define AON_CMU_SYS_RAM_BLK34_SEL(n)                        (((n) & 0x7) << 6)
#define AON_CMU_SYS_RAM_BLK34_SEL_MASK                      (0x7 << 6)
#define AON_CMU_SYS_RAM_BLK34_SEL_SHIFT                     (6)
#define AON_CMU_SYS_RAM_BLK35_SEL(n)                        (((n) & 0x7) << 9)
#define AON_CMU_SYS_RAM_BLK35_SEL_MASK                      (0x7 << 9)
#define AON_CMU_SYS_RAM_BLK35_SEL_SHIFT                     (9)
#define AON_CMU_SYS_RAM_BLK36_SEL(n)                        (((n) & 0x7) << 12)
#define AON_CMU_SYS_RAM_BLK36_SEL_MASK                      (0x7 << 12)
#define AON_CMU_SYS_RAM_BLK36_SEL_SHIFT                     (12)
#define AON_CMU_SYS_RAM_BLK37_SEL(n)                        (((n) & 0x7) << 15)
#define AON_CMU_SYS_RAM_BLK37_SEL_MASK                      (0x7 << 15)
#define AON_CMU_SYS_RAM_BLK37_SEL_SHIFT                     (15)
#define AON_CMU_SYS_RAM_BLK38_SEL(n)                        (((n) & 0x7) << 18)
#define AON_CMU_SYS_RAM_BLK38_SEL_MASK                      (0x7 << 18)
#define AON_CMU_SYS_RAM_BLK38_SEL_SHIFT                     (18)
#define AON_CMU_SYS_RAM_BLK39_SEL(n)                        (((n) & 0x7) << 21)
#define AON_CMU_SYS_RAM_BLK39_SEL_MASK                      (0x7 << 21)
#define AON_CMU_SYS_RAM_BLK39_SEL_SHIFT                     (21)

// reg_1a0
#define AON_CMU_SEL_JTAG_SYS0                               (1 << 0)
#define AON_CMU_SEL_JTAG_SYS1                               (1 << 1)
#define AON_CMU_SEL_JTAG_SYS2                               (1 << 2)
#define AON_CMU_SEL_JTAG_SYS3                               (1 << 3)
#define AON_CMU_SEL_JTAG_BTH0                               (1 << 4)
#define AON_CMU_SEL_JTAG_BTH1                               (1 << 5)
#define AON_CMU_SEL_JTAG_BTC                                (1 << 6)
#define AON_CMU_SEL_JTAG_WF                                 (1 << 7)
#define AON_CMU_JTAG_SEL_SYS_DSP                            (1 << 8)
#define AON_CMU_JTAG_SEL_SYS_CORE1                          (1 << 9)
#define AON_CMU_JTAG_SEL_BTH_CORE1                          (1 << 10)
#define AON_CMU_SEL_SPI_SLV_SENB_BTH                        (1 << 11)
#define AON_CMU_MMU_MODE_PSRAM                              (1 << 12)
#define AON_CMU_MMU_MODE_DDR                                (1 << 13)
#define AON_CMU_EN_CLK_JTAG_SYS0                            (1 << 14)
#define AON_CMU_EN_CLK_JTAG_SYS1                            (1 << 15)
#define AON_CMU_EN_CLK_JTAG_SYS2                            (1 << 16)
#define AON_CMU_EN_CLK_JTAG_SYS3                            (1 << 17)
#define AON_CMU_EN_CLK_JTAG_BTH0                            (1 << 18)
#define AON_CMU_EN_CLK_JTAG_BTH1                            (1 << 19)
#define AON_CMU_EN_CLK_JTAG_BTC                             (1 << 20)
#define AON_CMU_EN_CLK_JTAG_WF                              (1 << 21)

// reg_1a4
#define AON_CMU_SYS_M55_CORE0_WAIT                          (1 << 0)
#define AON_CMU_SYS_M55_CORE1_WAIT                          (1 << 1)
#define AON_CMU_SYS_DSP_CORE0_WAIT                          (1 << 2)
#define AON_CMU_SYS_DSP_CORE1_WAIT                          (1 << 3)
#define AON_CMU_DISPLAY_TO_PSRAM_DDR_REMAP(n)               (((n) & 0xF) << 4)
#define AON_CMU_DISPLAY_TO_PSRAM_DDR_REMAP_MASK             (0xF << 4)
#define AON_CMU_DISPLAY_TO_PSRAM_DDR_REMAP_SHIFT            (4)
#define AON_CMU_SYS_M55C0_FLASH_REMAP                       (1 << 8)
#define AON_CMU_SYS_M55C0_PSRAM_REMAP                       (1 << 9)
#define AON_CMU_SYS_M55C1_FLASH_REMAP                       (1 << 10)
#define AON_CMU_SYS_M55C1_PSRAM_REMAP                       (1 << 11)

// reg_1a8
#define AON_CMU_REG_PSRAM_PHY_P2S_BYPASS_DR                 (1 << 0)
#define AON_CMU_REG_PSRAM_PHY_ANA_BYPASS_DR                 (1 << 1)
#define AON_CMU_REG_PSRAM_PHY_P2S_BYPASS2_DR                (1 << 2)
#define AON_CMU_REG_PSRAM_PHY_ANA_BYPASS2_DR                (1 << 3)
#define AON_CMU_REG_PSRAM_LDO_PU_DR                         (1 << 4)
#define AON_CMU_REG_PSRAM_LDO_PRECHARGE_DR                  (1 << 5)
#define AON_CMU_REG_PSRAM_PU_AVDDQ_DR                       (1 << 6)
#define AON_CMU_REG_PSRAM_PU_DVDD_DR                        (1 << 7)
#define AON_CMU_REG_PSRAM_PU_VCORE_DR                       (1 << 8)
#define AON_CMU_REG_PSRAM_PU_CEB_DR                         (1 << 9)
#define AON_CMU_REG_PSRAM_PAD_EN_SEL_DR                     (1 << 10)
#define AON_CMU_REG_PSRAM_PU_AVDDQ2_DR                      (1 << 11)
#define AON_CMU_REG_PSRAM_PU_DVDD2_DR                       (1 << 12)
#define AON_CMU_REG_PSRAM_PU_VCORE2_DR                      (1 << 13)
#define AON_CMU_REG_PSRAM_PU_CEB2_DR                        (1 << 14)
#define AON_CMU_REG_PSRAM_PAD_EN_SEL2_DR                    (1 << 15)
#define AON_CMU_REG_PSRAM_DLL_CK_RDY_DR                     (1 << 16)
#define AON_CMU_REG_PSRAM_DLL_RESETB_DR                     (1 << 17)
#define AON_CMU_REG_PSRAM_PHY_RSTN_DR                       (1 << 18)
#define AON_CMU_REG_PSRAM_PHY_RSTN2_DR                      (1 << 19)
#define AON_CMU_PSRAM_IO_MUX(n)                             (((n) & 0x7) << 20)
#define AON_CMU_PSRAM_IO_MUX_MASK                           (0x7 << 20)
#define AON_CMU_PSRAM_IO_MUX_SHIFT                          (20)

// reg_1ac
#define AON_CMU_SYS_RAM_BLK40_SEL(n)                        (((n) & 0x7) << 0)
#define AON_CMU_SYS_RAM_BLK40_SEL_MASK                      (0x7 << 0)
#define AON_CMU_SYS_RAM_BLK40_SEL_SHIFT                     (0)
#define AON_CMU_SYS_RAM_BLK41_SEL(n)                        (((n) & 0x7) << 3)
#define AON_CMU_SYS_RAM_BLK41_SEL_MASK                      (0x7 << 3)
#define AON_CMU_SYS_RAM_BLK41_SEL_SHIFT                     (3)
#define AON_CMU_SYS_RAM_BLK42_SEL(n)                        (((n) & 0x7) << 6)
#define AON_CMU_SYS_RAM_BLK42_SEL_MASK                      (0x7 << 6)
#define AON_CMU_SYS_RAM_BLK42_SEL_SHIFT                     (6)
#define AON_CMU_SYS_RAM_BLK43_SEL(n)                        (((n) & 0x7) << 9)
#define AON_CMU_SYS_RAM_BLK43_SEL_MASK                      (0x7 << 9)
#define AON_CMU_SYS_RAM_BLK43_SEL_SHIFT                     (9)
#define AON_CMU_SYS_RAM_BLK44_SEL(n)                        (((n) & 0x7) << 12)
#define AON_CMU_SYS_RAM_BLK44_SEL_MASK                      (0x7 << 12)
#define AON_CMU_SYS_RAM_BLK44_SEL_SHIFT                     (12)
#define AON_CMU_SYS_RAM_BLK45_SEL(n)                        (((n) & 0x7) << 15)
#define AON_CMU_SYS_RAM_BLK45_SEL_MASK                      (0x7 << 15)
#define AON_CMU_SYS_RAM_BLK45_SEL_SHIFT                     (15)
#define AON_CMU_SYS_RAM_BLK46_SEL(n)                        (((n) & 0x7) << 18)
#define AON_CMU_SYS_RAM_BLK46_SEL_MASK                      (0x7 << 18)
#define AON_CMU_SYS_RAM_BLK46_SEL_SHIFT                     (18)
#define AON_CMU_SYS_RAM_BLK47_SEL(n)                        (((n) & 0x7) << 21)
#define AON_CMU_SYS_RAM_BLK47_SEL_MASK                      (0x7 << 21)
#define AON_CMU_SYS_RAM_BLK47_SEL_SHIFT                     (21)

// reg_1b0
#define AON_CMU_CFG_EMMC_LDO_PU                             (1 << 0)
#define AON_CMU_CFG_EMMC_LDO_PU_DR                          (1 << 1)
#define AON_CMU_CFG_EMMC_PHY_EN                             (1 << 2)
#define AON_CMU_CFG_EMMC_PHY_EN_DR                          (1 << 3)
#define AON_CMU_CFG_EMMC_PU                                 (1 << 4)
#define AON_CMU_CFG_EMMC_PU_DR                              (1 << 5)
#define AON_CMU_CFG_EMMC_PU1P8                              (1 << 6)
#define AON_CMU_CFG_EMMC_PU1P8_DR                           (1 << 7)
#define AON_CMU_CFG_EMMC_CORE_PU                            (1 << 8)
#define AON_CMU_CFG_EMMC_CORE_PU_DR                         (1 << 9)
#define AON_CMU_CFG_EMMC_CK_EN                              (1 << 10)
#define AON_CMU_CFG_EMMC_CK_EN_DR                           (1 << 11)

// reg_1b8
#define AON_CMU_SYS_LAST_PC_ADDR(n)                         (((n) & 0x7FF) << 0)
#define AON_CMU_SYS_LAST_PC_ADDR_MASK                       (0x7FF << 0)
#define AON_CMU_SYS_LAST_PC_ADDR_SHIFT                      (0)
#define AON_CMU_SYS_LAST_PC_EN                              (1 << 11)
#define AON_CMU_BTH_LAST_PC_ADDR(n)                         (((n) & 0x7FF) << 16)
#define AON_CMU_BTH_LAST_PC_ADDR_MASK                       (0x7FF << 16)
#define AON_CMU_BTH_LAST_PC_ADDR_SHIFT                      (16)
#define AON_CMU_BTH_LAST_PC_EN                              (1 << 27)

// reg_1bc
#define AON_CMU_BTC_LAST_PC_ADDR(n)                         (((n) & 0xFF) << 0)
#define AON_CMU_BTC_LAST_PC_ADDR_MASK                       (0xFF << 0)
#define AON_CMU_BTC_LAST_PC_ADDR_SHIFT                      (0)
#define AON_CMU_BTC_LAST_PC_EN                              (1 << 8)
#define AON_CMU_WF_LAST_PC_ADDR(n)                          (((n) & 0xFF) << 16)
#define AON_CMU_WF_LAST_PC_ADDR_MASK                        (0xFF << 16)
#define AON_CMU_WF_LAST_PC_ADDR_SHIFT                       (16)
#define AON_CMU_WF_LAST_PC_EN                               (1 << 24)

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
#define AON_ACLK_GPIO2                                      (1 << 14)
#define AON_ARST_GPIO2                                      (1 << 14)
#define AON_ACLK_GPIO2_INT                                  (1 << 15)
#define AON_ARST_GPIO2_INT                                  (1 << 15)
#define AON_ACLK_TIMER2                                     (1 << 16)
#define AON_ARST_TIMER2                                     (1 << 16)
#define AON_ACLK_TIMER3                                     (1 << 17)
#define AON_ARST_TIMER3                                     (1 << 17)
#define AON_ACLK_WF_AON                                     (1 << 18)
#define AON_ARST_WF_AON                                     (1 << 18)
#define AON_ACLK_EFUSE                                      (1 << 19)
#define AON_ARST_EFUSE                                      (1 << 19)
#define AON_ACLK_AON_RAM                                    (1 << 20)
#define AON_ARST_AON_RAM                                    (1 << 20)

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
#define AON_OCLK_GPIO2                                      (1 << 8)
#define AON_ORST_GPIO2                                      (1 << 8)
#define AON_OCLK_TIMER2                                     (1 << 9)
#define AON_ORST_TIMER2                                     (1 << 9)
#define AON_OCLK_TIMER3                                     (1 << 10)
#define AON_ORST_TIMER3                                     (1 << 10)
#define AON_OCLK_WF_AON_32K                                 (1 << 11)
#define AON_ORST_WF_AON_32K                                 (1 << 11)
#define AON_OCLK_WF_AON_24M                                 (1 << 12)
#define AON_ORST_WF_AON_24M                                 (1 << 12)
#define AON_OCLK_PSRAM0                                     (1 << 13)
#define AON_ORST_PSRAM0                                     (1 << 13)
#define AON_OCLK_EFUSE                                      (1 << 14)
#define AON_ORST_EFUSE                                      (1 << 14)
#define AON_OCLK_SEC                                        (1 << 15)
#define AON_ORST_SEC                                        (1 << 15)

#endif

