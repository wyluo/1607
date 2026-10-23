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
#ifndef __REG_WIFICMU_BEST1700_H__
#define __REG_WIFICMU_BEST1700_H__

#include "plat_types.h"

#if defined(CHIP_SUBSYS_BTH) && !defined(WIFI_HOST_BTH)
#define WIFI_HOST_BTH
#endif

struct WIFICMU_T {
    __IO uint32_t HCLK_ENABLE;              // 0x000
    __IO uint32_t HCLK_DISABLE;             // 0x004
    __IO uint32_t PCLK_ENABLE;              // 0x008
    __IO uint32_t PCLK_DISABLE;             // 0x00C
    __IO uint32_t OCLK_ENABLE;              // 0x010
    __IO uint32_t OCLK_DISABLE;             // 0x014
    __IO uint32_t MPCLK0_ENABLE;            // 0x018
    __IO uint32_t MPCLK0_DISABLE;           // 0x01C
    __IO uint32_t MPCLK1_ENABLE;            // 0x020
    __IO uint32_t MPCLK1_DISABLE;           // 0x024
    __IO uint32_t PVT_CFG;                  // 0x028
    __IO uint32_t RESERVED_02C;             // 0x02C
    __IO uint32_t RESERVED_030[2];          // 0x030
    __IO uint32_t HCLK_MODE;                // 0x038
    __IO uint32_t PCLK_MODE;                // 0x03C
    __IO uint32_t OCLK_MODE;                // 0x040
    __IO uint32_t MPCLK0_MODE;              // 0x044
    __IO uint32_t MPCLK1_MODE;              // 0x048
    __IO uint32_t RESERVED_04C[2];          // 0x04C
    __IO uint32_t HRESET_PULSE;             // 0x054
    __IO uint32_t PRESET_PULSE;             // 0x058
    __IO uint32_t ORESET_PULSE;             // 0x05C
    __IO uint32_t HRESET_SET;               // 0x060
    __IO uint32_t HRESET_CLR;               // 0x064
    __IO uint32_t PRESET_SET;               // 0x068
    __IO uint32_t PRESET_CLR;               // 0x06C
    __IO uint32_t ORESET_SET;               // 0x070
    __IO uint32_t ORESET_CLR;               // 0x074
    __IO uint32_t RESERVED_078[24];         // 0x078
    __IO uint32_t CLK_OUT;                  // 0x0D8
    __IO uint32_t RESERVED_0DC[3];          // 0x0DC
    __IO uint32_t WIFI2MCU_IRQ_SET;         // 0x0E8
    __IO uint32_t WIFI2MCU_IRQ_CLR;         // 0x0EC
};

// reg_000
#define WLAN_CMU_MANUAL_HCLK_ENABLE(n)                      (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MANUAL_HCLK_ENABLE_MASK                    (0xFFFFFFFF << 0)
#define WLAN_CMU_MANUAL_HCLK_ENABLE_SHIFT                   (0)

// reg_004
#define WLAN_CMU_MANUAL_HCLK_DISABLE(n)                     (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MANUAL_HCLK_DISABLE_MASK                   (0xFFFFFFFF << 0)
#define WLAN_CMU_MANUAL_HCLK_DISABLE_SHIFT                  (0)

// reg_008
#define WLAN_CMU_MANUAL_PCLK_ENABLE(n)                      (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MANUAL_PCLK_ENABLE_MASK                    (0xFFFFFFFF << 0)
#define WLAN_CMU_MANUAL_PCLK_ENABLE_SHIFT                   (0)

// reg_00c
#define WLAN_CMU_MANUAL_PCLK_DISABLE(n)                     (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MANUAL_PCLK_DISABLE_MASK                   (0xFFFFFFFF << 0)
#define WLAN_CMU_MANUAL_PCLK_DISABLE_SHIFT                  (0)

// reg_010
#define WLAN_CMU_MANUAL_OCLK_ENABLE(n)                      (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MANUAL_OCLK_ENABLE_MASK                    (0xFFFFFFFF << 0)
#define WLAN_CMU_MANUAL_OCLK_ENABLE_SHIFT                   (0)

// reg_014
#define WLAN_CMU_MANUAL_OCLK_DISABLE(n)                     (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MANUAL_OCLK_DISABLE_MASK                   (0xFFFFFFFF << 0)
#define WLAN_CMU_MANUAL_OCLK_DISABLE_SHIFT                  (0)

// reg_018
#define WLAN_CMU_MANUAL_MPCLK0_ENABLE(n)                    (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MANUAL_MPCLK0_ENABLE_MASK                  (0xFFFFFFFF << 0)
#define WLAN_CMU_MANUAL_MPCLK0_ENABLE_SHIFT                 (0)

// reg_01c
#define WLAN_CMU_MANUAL_MPCLK0_DISABLE(n)                   (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MANUAL_MPCLK0_DISABLE_MASK                 (0xFFFFFFFF << 0)
#define WLAN_CMU_MANUAL_MPCLK0_DISABLE_SHIFT                (0)

// reg_020
#define WLAN_CMU_MANUAL_MPCLK1_ENABLE(n)                    (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MANUAL_MPCLK1_ENABLE_MASK                  (0xFFFFFFFF << 0)
#define WLAN_CMU_MANUAL_MPCLK1_ENABLE_SHIFT                 (0)

// reg_024
#define WLAN_CMU_MANUAL_MPCLK1_DISABLE(n)                   (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MANUAL_MPCLK1_DISABLE_MASK                 (0xFFFFFFFF << 0)
#define WLAN_CMU_MANUAL_MPCLK1_DISABLE_SHIFT                (0)

// reg_028
#define WLAN_CMU_PVT_RO_EN                                  (1 << 0)
#define WLAN_CMU_PVT_COUNT_START_EN                         (1 << 1)
#define WLAN_CMU_PVT_OSC_CLK_EN                             (1 << 2)
#define WLAN_CMU_PVT_RSTN                                   (1 << 3)
#define WLAN_CMU_PVT_REG_TIMESET                            (1 << 4)

// reg_02c
#define WLAN_CMU_REG_02C(n)                                 (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_REG_02C_MASK                               (0xFFFFFFFF << 0)
#define WLAN_CMU_REG_02C_SHIFT                              (0)

// reg_038
#define WLAN_CMU_MODE_HCLK(n)                               (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MODE_HCLK_MASK                             (0xFFFFFFFF << 0)
#define WLAN_CMU_MODE_HCLK_SHIFT                            (0)

// reg_03c
#define WLAN_CMU_MODE_PCLK(n)                               (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MODE_PCLK_MASK                             (0xFFFFFFFF << 0)
#define WLAN_CMU_MODE_PCLK_SHIFT                            (0)

// reg_040
#define WLAN_CMU_MODE_OCLK(n)                               (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MODE_OCLK_MASK                             (0xFFFFFFFF << 0)
#define WLAN_CMU_MODE_OCLK_SHIFT                            (0)

// reg_044
#define WLAN_CMU_MODE_MPCLK0(n)                             (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MODE_MPCLK0_MASK                           (0xFFFFFFFF << 0)
#define WLAN_CMU_MODE_MPCLK0_SHIFT                          (0)

// reg_048
#define WLAN_CMU_MODE_MPCLK1(n)                             (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_MODE_MPCLK1_MASK                           (0xFFFFFFFF << 0)
#define WLAN_CMU_MODE_MPCLK1_SHIFT                          (0)

// reg_054
#define WLAN_CMU_HRESETN_PULSE(n)                           (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_HRESETN_PULSE_MASK                         (0xFFFFFFFF << 0)
#define WLAN_CMU_HRESETN_PULSE_SHIFT                        (0)

// reg_058
#define WLAN_CMU_PRESETN_PULSE(n)                           (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_PRESETN_PULSE_MASK                         (0xFFFFFFFF << 0)
#define WLAN_CMU_PRESETN_PULSE_SHIFT                        (0)
#define WLAN_CMU_GLOBAL_RESETN_PULSE                        (1 << (WF_PRST_NUM+1-1))

// reg_05c
#define WLAN_CMU_ORESETN_PULSE(n)                           (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_ORESETN_PULSE_MASK                         (0xFFFFFFFF << 0)
#define WLAN_CMU_ORESETN_PULSE_SHIFT                        (0)

// reg_060
#define WLAN_CMU_HRESETN_SET(n)                             (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_HRESETN_SET_MASK                           (0xFFFFFFFF << 0)
#define WLAN_CMU_HRESETN_SET_SHIFT                          (0)

// reg_064
#define WLAN_CMU_HRESETN_CLR(n)                             (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_HRESETN_CLR_MASK                           (0xFFFFFFFF << 0)
#define WLAN_CMU_HRESETN_CLR_SHIFT                          (0)

// reg_068
#define WLAN_CMU_PRESETN_SET(n)                             (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_PRESETN_SET_MASK                           (0xFFFFFFFF << 0)
#define WLAN_CMU_PRESETN_SET_SHIFT                          (0)
#define WLAN_CMU_GLOBAL_RESETN_SET                          (1 << (WF_PRST_NUM+1-1))

// reg_06c
#define WLAN_CMU_PRESETN_CLR(n)                             (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_PRESETN_CLR_MASK                           (0xFFFFFFFF << 0)
#define WLAN_CMU_PRESETN_CLR_SHIFT                          (0)
#define WLAN_CMU_GLOBAL_RESETN_CLR                          (1 << (WF_PRST_NUM+1-1))

// reg_070
#define WLAN_CMU_ORESETN_SET(n)                             (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_ORESETN_SET_MASK                           (0xFFFFFFFF << 0)
#define WLAN_CMU_ORESETN_SET_SHIFT                          (0)

// reg_074
#define WLAN_CMU_ORESETN_CLR(n)                             (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_ORESETN_CLR_MASK                           (0xFFFFFFFF << 0)
#define WLAN_CMU_ORESETN_CLR_SHIFT                          (0)

// reg_0a4
#define WLAN_CMU_CLK_DIV_HCLK(n)                            (((n) & 0xF) << 0)
#define WLAN_CMU_CLK_DIV_HCLK_MASK                          (0xF << 0)
#define WLAN_CMU_CLK_DIV_HCLK_SHIFT                         (0)
#define WLAN_CMU_CLK_DIV_PCLK(n)                            (((n) & 0x3) << 4)
#define WLAN_CMU_CLK_DIV_PCLK_MASK                          (0x3 << 4)
#define WLAN_CMU_CLK_DIV_PCLK_SHIFT                         (4)

// reg_0a8
#define WLAN_CMU_WATCHDOG_RESET                             (1 << 0)
#define WLAN_CMU_SOFT_GLOBLE_RESET                          (1 << 1)
#define WLAN_CMU_REG_0A8(n)                                 (((n) & 0xFFFFFFF) << 2)
#define WLAN_CMU_REG_0A8_MASK                               (0xFFFFFFF << 2)
#define WLAN_CMU_REG_0A8_SHIFT                              (2)

// reg_0ac
#define WLAN_CMU_EN_CLK_PLL_SET                             (1 << 0)
#define WLAN_CMU_SEL_OSCX2_UART_SET                         (1 << 1)
#define WLAN_CMU_SEL_OSCX2_SPI_SET                          (1 << 2)
#define WLAN_CMU_POL_CLK_ADC_SET                            (1 << 3)
#define WLAN_CMU_POL_CLK_TX_DAC_SET                         (1 << 4)
#define WLAN_CMU_POL_CLK_TXD_SET                            (1 << 5)
#define WLAN_CMU_POL_CLK_RXD_SET                            (1 << 6)
#define WLAN_CMU_REG_0AC_07_SET                             (1 << 7)
#define WLAN_CMU_REG_0AC_08_SET                             (1 << 8)
#define WLAN_CMU_REG_0AC_09_SET                             (1 << 9)
#define WLAN_CMU_REG_0AC_10_SET                             (1 << 10)
#define WLAN_CMU_REG_0AC_11_SET                             (1 << 11)
#define WLAN_CMU_REG_0AC_12_SET                             (1 << 12)
#define WLAN_CMU_REG_0AC_13_SET                             (1 << 13)
#define WLAN_CMU_REG_0AC_14_SET                             (1 << 14)
#define WLAN_CMU_REG_0AC_15_SET                             (1 << 15)
#define WLAN_CMU_REG_0AC_16_SET                             (1 << 16)
#define WLAN_CMU_REG_0AC_17_SET                             (1 << 17)
#define WLAN_CMU_REG_0AC_18_SET                             (1 << 18)
#define WLAN_CMU_REG_0AC_19_SET                             (1 << 19)
#define WLAN_CMU_REG_0AC_20_SET                             (1 << 20)
#define WLAN_CMU_REG_0AC_21_SET                             (1 << 21)
#define WLAN_CMU_REG_0AC_22_SET                             (1 << 22)
#define WLAN_CMU_REG_0AC_23_SET                             (1 << 23)
#define WLAN_CMU_WF2WFCPU_DATA_IND_SET                      (1 << 24)

// reg_0b0
#define WLAN_CMU_EN_CLK_PLL_CLR                             (1 << 0)
#define WLAN_CMU_SEL_OSCX2_UART_CLR                         (1 << 1)
#define WLAN_CMU_SEL_OSCX2_SPI_CLR                          (1 << 2)
#define WLAN_CMU_POL_CLK_ADC_CLR                            (1 << 3)
#define WLAN_CMU_POL_CLK_TX_DAC_CLR                         (1 << 4)
#define WLAN_CMU_POL_CLK_TXD_CLR                            (1 << 5)
#define WLAN_CMU_POL_CLK_RXD_CLR                            (1 << 6)
#define WLAN_CMU_REG_0AC_07_CLR                             (1 << 7)
#define WLAN_CMU_REG_0AC_08_CLR                             (1 << 8)
#define WLAN_CMU_REG_0AC_09_CLR                             (1 << 9)
#define WLAN_CMU_REG_0AC_10_CLR                             (1 << 10)
#define WLAN_CMU_REG_0AC_11_CLR                             (1 << 11)
#define WLAN_CMU_REG_0AC_12_CLR                             (1 << 12)
#define WLAN_CMU_REG_0AC_13_CLR                             (1 << 13)
#define WLAN_CMU_REG_0AC_14_CLR                             (1 << 14)
#define WLAN_CMU_REG_0AC_15_CLR                             (1 << 15)
#define WLAN_CMU_REG_0AC_16_CLR                             (1 << 16)
#define WLAN_CMU_REG_0AC_17_CLR                             (1 << 17)
#define WLAN_CMU_REG_0AC_18_CLR                             (1 << 18)
#define WLAN_CMU_REG_0AC_19_CLR                             (1 << 19)
#define WLAN_CMU_REG_0AC_20_CLR                             (1 << 20)
#define WLAN_CMU_REG_0AC_21_CLR                             (1 << 21)
#define WLAN_CMU_REG_0AC_22_CLR                             (1 << 22)
#define WLAN_CMU_REG_0AC_23_CLR                             (1 << 23)
#define WLAN_CMU_WF2WFCPU_DATA_IND_CLR                      (1 << 24)

// reg_0b4
#define WLAN_CMU_WRITE_UNLOCK_H                             (1 << 0)
#define WLAN_CMU_WRITE_UNLOCK_STATUS                        (1 << 1)

// reg_0b8
#define WLAN_CMU_WAKEUP_IRQ_MASK(n)                         (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_WAKEUP_IRQ_MASK_MASK                       (0xFFFFFFFF << 0)
#define WLAN_CMU_WAKEUP_IRQ_MASK_SHIFT                      (0)

// reg_0bc
#define WLAN_CMU_INTR2MCU_MASK_SET(n)                       (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_INTR2MCU_MASK_SET_MASK                     (0xFFFFFFFF << 0)
#define WLAN_CMU_INTR2MCU_MASK_SET_SHIFT                    (0)

// reg_0c0
#define WLAN_CMU_INTR2MCU_MASK_CLR(n)                       (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_INTR2MCU_MASK_CLR_MASK                     (0xFFFFFFFF << 0)
#define WLAN_CMU_INTR2MCU_MASK_CLR_SHIFT                    (0)

// reg_0c4
#define WLAN_CMU_MEMSC0                                     (1 << 0)

// reg_0c8
#define WLAN_CMU_MEMSC1                                     (1 << 0)

// reg_0cc
#define WLAN_CMU_MEMSC2                                     (1 << 0)

// reg_0d0
#define WLAN_CMU_MEMSC3                                     (1 << 0)

// reg_0d4
#define WLAN_CMU_MEMSC_STATUS0                              (1 << 0)
#define WLAN_CMU_MEMSC_STATUS1                              (1 << 1)
#define WLAN_CMU_MEMSC_STATUS2                              (1 << 2)
#define WLAN_CMU_MEMSC_STATUS3                              (1 << 3)

// reg_0d8
#define WLAN_CMU_CFG_CLK_OUT(n)                             (((n) & 0xF) << 0)
#define WLAN_CMU_CFG_CLK_OUT_MASK                           (0xF << 0)
#define WLAN_CMU_CFG_CLK_OUT_SHIFT                          (0)
#define WLAN_CMU_FORCE_CLK_OSC_ON                           (1 << 4)
#define WLAN_CMU_FORCE_CLK_OSCX2_ON                         (1 << 5)
#define WLAN_CMU_FORCE_CLK_PLL_ON                           (1 << 6)
#define WLAN_CMU_REG_0D8_BIT7                               (1 << 7)
#define WLAN_CMU_CFG_AX_CRM_CLK_OUT(n)                      (((n) & 0xF) << 8)
#define WLAN_CMU_CFG_AX_CRM_CLK_OUT_MASK                    (0xF << 8)
#define WLAN_CMU_CFG_AX_CRM_CLK_OUT_SHIFT                   (8)

// reg_0dc
#define WLAN_CMU_CFG_DIV_TIMER00(n)                         (((n) & 0xFFFF) << 0)
#define WLAN_CMU_CFG_DIV_TIMER00_MASK                       (0xFFFF << 0)
#define WLAN_CMU_CFG_DIV_TIMER00_SHIFT                      (0)
#define WLAN_CMU_CFG_DIV_TIMER01(n)                         (((n) & 0xFFFF) << 16)
#define WLAN_CMU_CFG_DIV_TIMER01_MASK                       (0xFFFF << 16)
#define WLAN_CMU_CFG_DIV_TIMER01_SHIFT                      (16)

// reg_0e0
#define WLAN_CMU_CFG_DIV_TIMER10(n)                         (((n) & 0xFFFF) << 0)
#define WLAN_CMU_CFG_DIV_TIMER10_MASK                       (0xFFFF << 0)
#define WLAN_CMU_CFG_DIV_TIMER10_SHIFT                      (0)
#define WLAN_CMU_CFG_DIV_TIMER11(n)                         (((n) & 0xFFFF) << 16)
#define WLAN_CMU_CFG_DIV_TIMER11_MASK                       (0xFFFF << 16)
#define WLAN_CMU_CFG_DIV_TIMER11_SHIFT                      (16)

// reg_0e4
#define WLAN_CMU_SEL_32K_WDT                                (1 << 0)
#define WLAN_CMU_SEL_32K_TIMER(n)                           (((n) & 0x3) << 1)
#define WLAN_CMU_SEL_32K_TIMER_MASK                         (0x3 << 1)
#define WLAN_CMU_SEL_32K_TIMER_SHIFT                        (1)
#define WLAN_CMU_SEL_TIMER_FAST(n)                          (((n) & 0x3) << 3)
#define WLAN_CMU_SEL_TIMER_FAST_MASK                        (0x3 << 3)
#define WLAN_CMU_SEL_TIMER_FAST_SHIFT                       (3)
#define WLAN_CMU_CFG_TIMER_FAST(n)                          (((n) & 0x3) << 5)
#define WLAN_CMU_CFG_TIMER_FAST_MASK                        (0x3 << 5)
#define WLAN_CMU_CFG_TIMER_FAST_SHIFT                       (5)
#define WLAN_CMU_MASK_FAULT_FLAG(n)                         (((n) & 0x3F) << 7)
#define WLAN_CMU_MASK_FAULT_FLAG_MASK                       (0x3F << 7)
#define WLAN_CMU_MASK_FAULT_FLAG_SHIFT                      (7)
#define WLAN_CMU_EN_WATCHDOG_RESET                          (1 << 13)

// reg_e8
#define WLAN_CMU_WF2MCU_DATA_IND_SET                        (1 << 0)
#define WLAN_CMU_WF2MCU_DATA1_IND_SET                       (1 << 1)
#define WLAN_CMU_WF2SYS_DATA_IND_SET                        (1 << 2)
#define WLAN_CMU_WF2SYS_DATA1_IND_SET                       (1 << 3)
#define WLAN_CMU_MCU2WF_DATA_DONE_SET                       (1 << 4)
#define WLAN_CMU_MCU2WF_DATA1_DONE_SET                      (1 << 5)
#define WLAN_CMU_SYS2WF_DATA_DONE_SET                       (1 << 6)
#define WLAN_CMU_SYS2WF_DATA1_DONE_SET                      (1 << 7)
#define WLAN_CMU_WF2MCU_DATA_MSK_SET                        (1 << 8)
#define WLAN_CMU_WF2MCU_DATA1_MSK_SET                       (1 << 9)
#define WLAN_CMU_WF2SYS_DATA_MSK_SET                        (1 << 10)
#define WLAN_CMU_WF2SYS_DATA1_MSK_SET                       (1 << 11)
#define WLAN_CMU_MCU2WF_DATA_MSK_SET                        (1 << 12)
#define WLAN_CMU_MCU2WF_DATA1_MSK_SET                       (1 << 13)
#define WLAN_CMU_SYS2WF_DATA_MSK_SET                        (1 << 14)
#define WLAN_CMU_SYS2WF_DATA1_MSK_SET                       (1 << 15)
#define WLAN_CMU_WF2MCU_DATA_INTR                           (1 << 16)
#define WLAN_CMU_WF2MCU_DATA1_INTR                          (1 << 17)
#define WLAN_CMU_WF2SYS_DATA_INTR                           (1 << 18)
#define WLAN_CMU_WF2SYS_DATA1_INTR                          (1 << 19)
#define WLAN_CMU_WF2MCU_DATA_INTR_MSK                       (1 << 20)
#define WLAN_CMU_WF2MCU_DATA1_INTR_MSK                      (1 << 21)
#define WLAN_CMU_WF2SYS_DATA_INTR_MSK                       (1 << 22)
#define WLAN_CMU_WF2SYS_DATA1_INTR_MSK                      (1 << 23)
#define WLAN_CMU_MCU2WF_DATA_INTR                           (1 << 24)
#define WLAN_CMU_MCU2WF_DATA1_INTR                          (1 << 25)
#define WLAN_CMU_SYS2WF_DATA_INTR                           (1 << 26)
#define WLAN_CMU_SYS2WF_DATA1_INTR                          (1 << 27)
#define WLAN_CMU_MCU2WF_DATA_INTR_MSK                       (1 << 28)
#define WLAN_CMU_MCU2WF_DATA1_INTR_MSK                      (1 << 29)
#define WLAN_CMU_SYS2WF_DATA_INTR_MSK                       (1 << 30)
#define WLAN_CMU_SYS2WF_DATA1_INTR_MSK                      (1 << 31)

#ifndef WIFI_CMU_WIFI2MCU_DATA_IND_SET
#ifdef WIFI_HOST_BTH
#define WIFI_CMU_WIFI2MCU_DATA_IND_SET                      WLAN_CMU_WF2MCU_DATA_IND_SET
#define WIFI_CMU_WIFI2MCU_DATA1_IND_SET                     WLAN_CMU_WF2MCU_DATA1_IND_SET
#define WIFI_CMU_MCU2WIFI_DATA_DONE_SET                     WLAN_CMU_MCU2WF_DATA_DONE_SET
#define WIFI_CMU_MCU2WIFI_DATA1_DONE_SET                    WLAN_CMU_MCU2WF_DATA1_DONE_SET
#define WIFI_CMU_WIFI2MCU_DATA_MSK_SET                      WLAN_CMU_WF2MCU_DATA_MSK_SET
#define WIFI_CMU_WIFI2MCU_DATA1_MSK_SET                     WLAN_CMU_WF2MCU_DATA1_MSK_SET
#define WIFI_CMU_MCU2WIFI_DATA_MSK_SET                      WLAN_CMU_MCU2WF_DATA_MSK_SET
#define WIFI_CMU_MCU2WIFI_DATA1_MSK_SET                     WLAN_CMU_MCU2WF_DATA1_MSK_SET
#define WIFI_CMU_WIFI2MCU_DATA_INTR                         WLAN_CMU_WF2MCU_DATA_INTR
#define WIFI_CMU_WIFI2MCU_DATA1_INTR                        WLAN_CMU_WF2MCU_DATA1_INTR
#define WIFI_CMU_MCU2WIFI_DATA_INTR                         WLAN_CMU_MCU2WF_DATA_INTR
#define WIFI_CMU_MCU2WIFI_DATA1_INTR                        WLAN_CMU_MCU2WF_DATA1_INTR
#define WIFI_CMU_WIFI2MCU_DATA_INTR_MSK                     WLAN_CMU_WF2MCU_DATA_INTR_MSK
#define WIFI_CMU_WIFI2MCU_DATA1_INTR_MSK                    WLAN_CMU_WF2MCU_DATA1_INTR_MSK
#define WIFI_CMU_MCU2WIFI_DATA_INTR_MSK                     WLAN_CMU_MCU2WF_DATA_INTR_MSK
#define WIFI_CMU_MCU2WIFI_DATA1_INTR_MSK                    WLAN_CMU_MCU2WF_DATA1_INTR_MSK
#else
#define WIFI_CMU_WIFI2MCU_DATA_IND_SET                      WLAN_CMU_WF2SYS_DATA_IND_SET
#define WIFI_CMU_WIFI2MCU_DATA1_IND_SET                     WLAN_CMU_WF2SYS_DATA1_IND_SET
#define WIFI_CMU_MCU2WIFI_DATA_DONE_SET                     WLAN_CMU_SYS2WF_DATA_DONE_SET
#define WIFI_CMU_MCU2WIFI_DATA1_DONE_SET                    WLAN_CMU_SYS2WF_DATA1_DONE_SET
#define WIFI_CMU_WIFI2MCU_DATA_MSK_SET                      WLAN_CMU_WF2SYS_DATA_MSK_SET
#define WIFI_CMU_WIFI2MCU_DATA1_MSK_SET                     WLAN_CMU_WF2SYS_DATA1_MSK_SET
#define WIFI_CMU_MCU2WIFI_DATA_MSK_SET                      WLAN_CMU_SYS2WF_DATA_MSK_SET
#define WIFI_CMU_MCU2WIFI_DATA1_MSK_SET                     WLAN_CMU_SYS2WF_DATA1_MSK_SET
#define WIFI_CMU_WIFI2MCU_DATA_INTR                         WLAN_CMU_WF2SYS_DATA_INTR
#define WIFI_CMU_WIFI2MCU_DATA1_INTR                        WLAN_CMU_WF2SYS_DATA1_INTR
#define WIFI_CMU_MCU2WIFI_DATA_INTR                         WLAN_CMU_SYS2WF_DATA_INTR
#define WIFI_CMU_MCU2WIFI_DATA1_INTR                        WLAN_CMU_SYS2WF_DATA1_INTR
#define WIFI_CMU_WIFI2MCU_DATA_INTR_MSK                     WLAN_CMU_WF2SYS_DATA_INTR_MSK
#define WIFI_CMU_WIFI2MCU_DATA1_INTR_MSK                    WLAN_CMU_WF2SYS_DATA1_INTR_MSK
#define WIFI_CMU_MCU2WIFI_DATA_INTR_MSK                     WLAN_CMU_SYS2WF_DATA_INTR_MSK
#define WIFI_CMU_MCU2WIFI_DATA1_INTR_MSK                    WLAN_CMU_SYS2WF_DATA1_INTR_MSK
#endif
#endif

// reg_ec
#define WLAN_CMU_WF2MCU_DATA_IND_CLR                        (1 << 0)
#define WLAN_CMU_WF2MCU_DATA1_IND_CLR                       (1 << 1)
#define WLAN_CMU_WF2SYS_DATA_IND_CLR                        (1 << 2)
#define WLAN_CMU_WF2SYS_DATA1_IND_CLR                       (1 << 3)
#define WLAN_CMU_MCU2WF_DATA_DONE_CLR                       (1 << 4)
#define WLAN_CMU_MCU2WF_DATA1_DONE_CLR                      (1 << 5)
#define WLAN_CMU_SYS2WF_DATA_DONE_CLR                       (1 << 6)
#define WLAN_CMU_SYS2WF_DATA1_DONE_CLR                      (1 << 7)
#define WLAN_CMU_WF2MCU_DATA_MSK_CLR                        (1 << 8)
#define WLAN_CMU_WF2MCU_DATA1_MSK_CLR                       (1 << 9)
#define WLAN_CMU_WF2SYS_DATA_MSK_CLR                        (1 << 10)
#define WLAN_CMU_WF2SYS_DATA1_MSK_CLR                       (1 << 11)
#define WLAN_CMU_MCU2WF_DATA_MSK_CLR                        (1 << 12)
#define WLAN_CMU_MCU2WF_DATA1_MSK_CLR                       (1 << 13)
#define WLAN_CMU_SYS2WF_DATA_MSK_CLR                        (1 << 14)
#define WLAN_CMU_SYS2WF_DATA1_MSK_CLR                       (1 << 15)

#ifndef WIFI_CMU_WIFI2MCU_DATA_IND_CLR
#ifdef WIFI_HOST_BTH
#define WIFI_CMU_WIFI2MCU_DATA_IND_CLR                      WLAN_CMU_WF2MCU_DATA_IND_CLR
#define WIFI_CMU_WIFI2MCU_DATA1_IND_CLR                     WLAN_CMU_WF2MCU_DATA1_IND_CLR
#define WIFI_CMU_MCU2WIFI_DATA_DONE_CLR                     WLAN_CMU_MCU2WF_DATA_DONE_CLR
#define WIFI_CMU_MCU2WIFI_DATA1_DONE_CLR                    WLAN_CMU_MCU2WF_DATA1_DONE_CLR
#define WIFI_CMU_WIFI2MCU_DATA_MSK_CLR                      WLAN_CMU_WF2MCU_DATA_MSK_CLR
#define WIFI_CMU_WIFI2MCU_DATA1_MSK_CLR                     WLAN_CMU_WF2MCU_DATA1_MSK_CLR
#define WIFI_CMU_MCU2WIFI_DATA_MSK_CLR                      WLAN_CMU_MCU2WF_DATA_MSK_CLR
#define WIFI_CMU_MCU2WIFI_DATA1_MSK_CLR                     WLAN_CMU_MCU2WF_DATA1_MSK_CLR
#else
#define WIFI_CMU_WIFI2MCU_DATA_IND_CLR                      WLAN_CMU_WF2SYS_DATA_IND_CLR
#define WIFI_CMU_WIFI2MCU_DATA1_IND_CLR                     WLAN_CMU_WF2SYS_DATA1_IND_CLR
#define WIFI_CMU_MCU2WIFI_DATA_DONE_CLR                     WLAN_CMU_SYS2WF_DATA_DONE_CLR
#define WIFI_CMU_MCU2WIFI_DATA1_DONE_CLR                    WLAN_CMU_SYS2WF_DATA1_DONE_CLR
#define WIFI_CMU_WIFI2MCU_DATA_MSK_CLR                      WLAN_CMU_WF2SYS_DATA_MSK_CLR
#define WIFI_CMU_WIFI2MCU_DATA1_MSK_CLR                     WLAN_CMU_WF2SYS_DATA1_MSK_CLR
#define WIFI_CMU_MCU2WIFI_DATA_MSK_CLR                      WLAN_CMU_SYS2WF_DATA_MSK_CLR
#define WIFI_CMU_MCU2WIFI_DATA1_MSK_CLR                     WLAN_CMU_SYS2WF_DATA1_MSK_CLR
#endif
#endif

// reg_0f4
#define WLAN_CMU_INTR2BT_MASK_SET(n)                        (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_INTR2BT_MASK_SET_MASK                      (0xFFFFFFFF << 0)
#define WLAN_CMU_INTR2BT_MASK_SET_SHIFT                     (0)

// reg_0f8
#define WLAN_CMU_INTR2BT_MASK_CLR(n)                        (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_INTR2BT_MASK_CLR_MASK                      (0xFFFFFFFF << 0)
#define WLAN_CMU_INTR2BT_MASK_CLR_SHIFT                     (0)

// reg_104
#define WLAN_CMU_RB_INTR_SLEEP_CALIB                        (1 << 0)
#define WLAN_CMU_RB_INTR_PENDING                            (1 << 1)
#define WLAN_CMU_RB_STATE_32K(n)                            (((n) & 0x3) << 2)
#define WLAN_CMU_RB_STATE_32K_MASK                          (0x3 << 2)
#define WLAN_CMU_RB_STATE_32K_SHIFT                         (2)
#define WLAN_CMU_RB_STATE_26M(n)                            (((n) & 0x7) << 4)
#define WLAN_CMU_RB_STATE_26M_MASK                          (0x7 << 4)
#define WLAN_CMU_RB_STATE_26M_SHIFT                         (4)
#define WLAN_CMU_RB_STATE_SLEEP(n)                          (((n) & 0x7) << 7)
#define WLAN_CMU_RB_STATE_SLEEP_MASK                        (0x7 << 7)
#define WLAN_CMU_RB_STATE_SLEEP_SHIFT                       (7)
#define WLAN_CMU_REG_104(n)                                 (((n) & 0x3F) << 10)
#define WLAN_CMU_REG_104_MASK                               (0x3F << 10)
#define WLAN_CMU_REG_104_SHIFT                              (10)
#define WLAN_CMU_RB_STATE_SLEEP1(n)                         (((n) & 0xFFFF) << 16)
#define WLAN_CMU_RB_STATE_SLEEP1_MASK                       (0xFFFF << 16)
#define WLAN_CMU_RB_STATE_SLEEP1_SHIFT                      (16)

// reg_110
#define WLAN_CMU_RB_CALIB_TIMER_VALUE(n)                    (((n) & 0xFFFF) << 0)
#define WLAN_CMU_RB_CALIB_TIMER_VALUE_MASK                  (0xFFFF << 0)
#define WLAN_CMU_RB_CALIB_TIMER_VALUE_SHIFT                 (0)

// reg_114
#define WLAN_CMU_CFG_CALIB_TARGET(n)                        (((n) & 0x3FFF) << 0)
#define WLAN_CMU_CFG_CALIB_TARGET_MASK                      (0x3FFF << 0)
#define WLAN_CMU_CFG_CALIB_TARGET_SHIFT                     (0)
#define WLAN_CMU_CFG_CALIB_START                            (1 << 14)
#define WLAN_CMU_CFG_CALIB_MODE                             (1 << 15)
#define WLAN_CMU_CFG_PU_BBPLL_DR                            (1 << 16)
#define WLAN_CMU_CFG_PU_BBPLL                               (1 << 17)
#define WLAN_CMU_CFG_EN_BBPLL_DR                            (1 << 18)
#define WLAN_CMU_CFG_EN_BBPLL                               (1 << 19)
#define WLAN_CMU_CFG_SLEEP_CALIB_INTR_MASK                  (1 << 20)
#define WLAN_CMU_CFG_SLEEP_CALIB_INTR_CLR                   (1 << 21)

// reg_118
#define WLAN_CMU_CFG_WAIT_OSC_CYCLE(n)                      (((n) & 0x3FF) << 0)
#define WLAN_CMU_CFG_WAIT_OSC_CYCLE_MASK                    (0x3FF << 0)
#define WLAN_CMU_CFG_WAIT_OSC_CYCLE_SHIFT                   (0)
#define WLAN_CMU_CFG_WAIT_PLL_CYCLE(n)                      (((n) & 0x3FF) << 10)
#define WLAN_CMU_CFG_WAIT_PLL_CYCLE_MASK                    (0x3FF << 10)
#define WLAN_CMU_CFG_WAIT_PLL_CYCLE_SHIFT                   (10)
#define WLAN_CMU_CFG_SLEEP_AT_OSC                           (1 << 20)
#define WLAN_CMU_CFG_PLATFORM_WAKE_UP_DR                    (1 << 21)
#define WLAN_CMU_CFG_PLATFORM_WAKE_UP                       (1 << 22)
#define WLAN_CMU_CFG_MAC_PHY_AUTO_RETN_SEL                  (1 << 23)
#define WLAN_CMU_CFG_CPU_AUTO_RETN_SEL                      (1 << 24)
#define WLAN_CMU_CFG_CPUMEM_SLEEP_TRIG_SEL(n)               (((n) & 0x3) << 25)
#define WLAN_CMU_CFG_CPUMEM_SLEEP_TRIG_SEL_MASK             (0x3 << 25)
#define WLAN_CMU_CFG_CPUMEM_SLEEP_TRIG_SEL_SHIFT            (25)
#define WLAN_CMU_CFG_MPMEM_SLEEP_TRIG_SEL(n)                (((n) & 0x3) << 27)
#define WLAN_CMU_CFG_MPMEM_SLEEP_TRIG_SEL_MASK              (0x3 << 27)
#define WLAN_CMU_CFG_MPMEM_SLEEP_TRIG_SEL_SHIFT             (27)
#define WLAN_CMU_CFG_AUTORET_SLEEP_TRIG_SEL(n)              (((n) & 0x3) << 29)
#define WLAN_CMU_CFG_AUTORET_SLEEP_TRIG_SEL_MASK            (0x3 << 29)
#define WLAN_CMU_CFG_AUTORET_SLEEP_TRIG_SEL_SHIFT           (29)

// reg_11c
#define WLAN_CMU_CFG_PU_STAY_OSC_CYCLE(n)                   (((n) & 0x3FF) << 0)
#define WLAN_CMU_CFG_PU_STAY_OSC_CYCLE_MASK                 (0x3FF << 0)
#define WLAN_CMU_CFG_PU_STAY_OSC_CYCLE_SHIFT                (0)
#define WLAN_CMU_CFG_PD_STAY_OSC_CYCLE(n)                   (((n) & 0x3FF) << 10)
#define WLAN_CMU_CFG_PD_STAY_OSC_CYCLE_MASK                 (0x3FF << 10)
#define WLAN_CMU_CFG_PD_STAY_OSC_CYCLE_SHIFT                (10)
#define WLAN_CMU_CFG_WAIT_SWITCH_OSC(n)                     (((n) & 0x3FF) << 20)
#define WLAN_CMU_CFG_WAIT_SWITCH_OSC_MASK                   (0x3FF << 20)
#define WLAN_CMU_CFG_WAIT_SWITCH_OSC_SHIFT                  (20)

// reg_120
#define WLAN_CMU_CFG_DR_CPU_RAM_TSMC22(n)                   (((n) & 0xFFFF) << 0)
#define WLAN_CMU_CFG_DR_CPU_RAM_TSMC22_MASK                 (0xFFFF << 0)
#define WLAN_CMU_CFG_DR_CPU_RAM_TSMC22_SHIFT                (0)
#define WLAN_CMU_CFG_DR_PHY_RAM_TSMC22(n)                   (((n) & 0xFFFF) << 16)
#define WLAN_CMU_CFG_DR_PHY_RAM_TSMC22_MASK                 (0xFFFF << 16)
#define WLAN_CMU_CFG_DR_PHY_RAM_TSMC22_SHIFT                (16)

// reg_124
#define WLAN_CMU_CFG_DR_ROM_TSMC22(n)                       (((n) & 0xFF) << 0)
#define WLAN_CMU_CFG_DR_ROM_TSMC22_MASK                     (0xFF << 0)
#define WLAN_CMU_CFG_DR_ROM_TSMC22_SHIFT                    (0)
#define WLAN_CMU_CFG_DR_MAC_DP_TSMC22(n)                    (((n) & 0x3FF) << 8)
#define WLAN_CMU_CFG_DR_MAC_DP_TSMC22_MASK                  (0x3FF << 8)
#define WLAN_CMU_CFG_DR_MAC_DP_TSMC22_SHIFT                 (8)

// reg_128
#define WLAN_CMU_CFG_REG_CPU_ROM_CNTL(n)                    (((n) & 0xFF) << 0)
#define WLAN_CMU_CFG_REG_CPU_ROM_CNTL_MASK                  (0xFF << 0)
#define WLAN_CMU_CFG_REG_CPU_ROM_CNTL_SHIFT                 (0)
#define WLAN_CMU_CFG_REG_CPU_RAM_CNTL(n)                    (((n) & 0x1FFFF) << 8)
#define WLAN_CMU_CFG_REG_CPU_RAM_CNTL_MASK                  (0x1FFFF << 8)
#define WLAN_CMU_CFG_REG_CPU_RAM_CNTL_SHIFT                 (8)
#define WLAN_CMU_BYPASS_ROM_CG                              (1 << 25)
#define WLAN_CMU_BYPASS_SRAM_CG                             (1 << 26)

// reg_12c
#define WLAN_CMU_CFG_REG_PHY_RFSP_CNTL(n)                   (((n) & 0xFFFF) << 0)
#define WLAN_CMU_CFG_REG_PHY_RFSP_CNTL_MASK                 (0xFFFF << 0)
#define WLAN_CMU_CFG_REG_PHY_RFSP_CNTL_SHIFT                (0)

// reg_130
#define WLAN_CMU_CFG_REG_PHY_RF2P_CNTL(n)                   (((n) & 0x3F) << 0)
#define WLAN_CMU_CFG_REG_PHY_RF2P_CNTL_MASK                 (0x3F << 0)
#define WLAN_CMU_CFG_REG_PHY_RF2P_CNTL_SHIFT                (0)

// reg_134
#define WLAN_CMU_TPORTS_SEL_WLAN(n)                         (((n) & 0xFF) << 0)
#define WLAN_CMU_TPORTS_SEL_WLAN_MASK                       (0xFF << 0)
#define WLAN_CMU_TPORTS_SEL_WLAN_SHIFT                      (0)
#define WLAN_CMU_TPORTS_SEL_MACPHY(n)                       (((n) & 0xFF) << 8)
#define WLAN_CMU_TPORTS_SEL_MACPHY_MASK                     (0xFF << 8)
#define WLAN_CMU_TPORTS_SEL_MACPHY_SHIFT                    (8)
#define WLAN_CMU_TPORTS_SEL_APB(n)                          (((n) & 0xFF) << 16)
#define WLAN_CMU_TPORTS_SEL_APB_MASK                        (0xFF << 16)
#define WLAN_CMU_TPORTS_SEL_APB_SHIFT                       (16)
#define WLAN_CMU_TPORT_SEL(n)                               (((n) & 0xFF) << 24)
#define WLAN_CMU_TPORT_SEL_MASK                             (0xFF << 24)
#define WLAN_CMU_TPORT_SEL_SHIFT                            (24)

// reg_138
#define WLAN_CMU_TPORTS_MUX0700(n)                          (((n) & 0x3) << 0)
#define WLAN_CMU_TPORTS_MUX0700_MASK                        (0x3 << 0)
#define WLAN_CMU_TPORTS_MUX0700_SHIFT                       (0)
#define WLAN_CMU_TPORTS_MUX1508(n)                          (((n) & 0x3) << 2)
#define WLAN_CMU_TPORTS_MUX1508_MASK                        (0x3 << 2)
#define WLAN_CMU_TPORTS_MUX1508_SHIFT                       (2)
#define WLAN_CMU_TPORTS_MUX2316(n)                          (((n) & 0x3) << 4)
#define WLAN_CMU_TPORTS_MUX2316_MASK                        (0x3 << 4)
#define WLAN_CMU_TPORTS_MUX2316_SHIFT                       (4)
#define WLAN_CMU_TPORTS_MUX3124(n)                          (((n) & 0x3) << 6)
#define WLAN_CMU_TPORTS_MUX3124_MASK                        (0x3 << 6)
#define WLAN_CMU_TPORTS_MUX3124_SHIFT                       (6)
#define WLAN_CMU_REG_138_15_8(n)                            (((n) & 0xFF) << 8)
#define WLAN_CMU_REG_138_15_8_MASK                          (0xFF << 8)
#define WLAN_CMU_REG_138_15_8_SHIFT                         (8)
#define WLAN_CMU_REG_138_23_16(n)                           (((n) & 0xFF) << 16)
#define WLAN_CMU_REG_138_23_16_MASK                         (0xFF << 16)
#define WLAN_CMU_REG_138_23_16_SHIFT                        (16)
#define WLAN_CMU_REG_138_31_24(n)                           (((n) & 0xFF) << 24)
#define WLAN_CMU_REG_138_31_24_MASK                         (0xFF << 24)
#define WLAN_CMU_REG_138_31_24_SHIFT                        (24)

// reg_13c
#define WLAN_CMU_CFG_REG_MAC_RFSP_CNTL(n)                   (((n) & 0xFFFF) << 0)
#define WLAN_CMU_CFG_REG_MAC_RFSP_CNTL_MASK                 (0xFFFF << 0)
#define WLAN_CMU_CFG_REG_MAC_RFSP_CNTL_SHIFT                (0)

// reg_140
#define WLAN_CMU_CFG_REG_MAC_RF2P_CNTL(n)                   (((n) & 0xFFFF) << 0)
#define WLAN_CMU_CFG_REG_MAC_RF2P_CNTL_MASK                 (0xFFFF << 0)
#define WLAN_CMU_CFG_REG_MAC_RF2P_CNTL_SHIFT                (0)

// reg_144
#define WLAN_CMU_RF_PC_EX_M4(n)                             (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_RF_PC_EX_M4_MASK                           (0xFFFFFFFF << 0)
#define WLAN_CMU_RF_PC_EX_M4_SHIFT                          (0)

// reg_148
#define WLAN_CMU_M4_LR(n)                                   (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_M4_LR_MASK                                 (0xFFFFFFFF << 0)
#define WLAN_CMU_M4_LR_SHIFT                                (0)

// reg_14c
#define WLAN_CMU_M4_SP(n)                                   (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_M4_SP_MASK                                 (0xFFFFFFFF << 0)
#define WLAN_CMU_M4_SP_SHIFT                                (0)

// reg_150
#define WLAN_CMU_RESERVED0(n)                               (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_RESERVED0_MASK                             (0xFFFFFFFF << 0)
#define WLAN_CMU_RESERVED0_SHIFT                            (0)

// reg_154
#define WLAN_CMU_RESERVED1(n)                               (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_RESERVED1_MASK                             (0xFFFFFFFF << 0)
#define WLAN_CMU_RESERVED1_SHIFT                            (0)

// reg_158
#define WLAN_CMU_RESERVED2(n)                               (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_RESERVED2_MASK                             (0xFFFFFFFF << 0)
#define WLAN_CMU_RESERVED2_SHIFT                            (0)

// reg_15c
#define WLAN_CMU_RESERVED3(n)                               (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_RESERVED3_MASK                             (0xFFFFFFFF << 0)
#define WLAN_CMU_RESERVED3_SHIFT                            (0)

// reg_160
#define WLAN_CMU_RESERVED4(n)                               (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_RESERVED4_MASK                             (0xFFFFFFFF << 0)
#define WLAN_CMU_RESERVED4_SHIFT                            (0)

// reg_164
#define WLAN_CMU_CFG_REG_CPU_RAM_DSLP1(n)                   (((n) & 0x3F) << 0)
#define WLAN_CMU_CFG_REG_CPU_RAM_DSLP1_MASK                 (0x3F << 0)
#define WLAN_CMU_CFG_REG_CPU_RAM_DSLP1_SHIFT                (0)
#define WLAN_CMU_CFG_REG_CPU_RAM_DSLP0(n)                   (((n) & 0x3F) << 6)
#define WLAN_CMU_CFG_REG_CPU_RAM_DSLP0_MASK                 (0x3F << 6)
#define WLAN_CMU_CFG_REG_CPU_RAM_DSLP0_SHIFT                (6)
#define WLAN_CMU_CFG_REG_CPU_RAM_SD1(n)                     (((n) & 0x3F) << 12)
#define WLAN_CMU_CFG_REG_CPU_RAM_SD1_MASK                   (0x3F << 12)
#define WLAN_CMU_CFG_REG_CPU_RAM_SD1_SHIFT                  (12)
#define WLAN_CMU_CFG_REG_CPU_RAM_SD0(n)                     (((n) & 0x3F) << 18)
#define WLAN_CMU_CFG_REG_CPU_RAM_SD0_MASK                   (0x3F << 18)
#define WLAN_CMU_CFG_REG_CPU_RAM_SD0_SHIFT                  (18)

// reg_170
#define WLAN_CMU_CFG_REG_PHY_RFSP_DSLP1                     (1 << 0)
#define WLAN_CMU_CFG_REG_PHY_RFSP_DSLP0                     (1 << 1)
#define WLAN_CMU_CFG_REG_PHY_RFSP_RET2N1                    (1 << 2)
#define WLAN_CMU_CFG_REG_PHY_RFSP_RET2N0                    (1 << 3)
#define WLAN_CMU_CFG_REG_PHY_RFSP_SD1                       (1 << 4)
#define WLAN_CMU_CFG_REG_PHY_RFSP_SD0                       (1 << 5)
#define WLAN_CMU_CFG_REG_PHY_RF2P_DSLP1                     (1 << 6)
#define WLAN_CMU_CFG_REG_PHY_RF2P_DSLP0                     (1 << 7)
#define WLAN_CMU_CFG_REG_PHY_RF2P_RET2N1                    (1 << 8)
#define WLAN_CMU_CFG_REG_PHY_RF2P_RET2N0                    (1 << 9)
#define WLAN_CMU_CFG_REG_PHY_RF2P_SD1                       (1 << 10)
#define WLAN_CMU_CFG_REG_PHY_RF2P_SD0                       (1 << 11)
#define WLAN_CMU_CFG_REG_MAC_RFSP_DSLP1                     (1 << 12)
#define WLAN_CMU_CFG_REG_MAC_RFSP_DSLP0                     (1 << 13)
#define WLAN_CMU_CFG_REG_MAC_RFSP_RET2N1                    (1 << 14)
#define WLAN_CMU_CFG_REG_MAC_RFSP_RET2N0                    (1 << 15)
#define WLAN_CMU_CFG_REG_MAC_RFSP_SD1                       (1 << 16)
#define WLAN_CMU_CFG_REG_MAC_RFSP_SD0                       (1 << 17)
#define WLAN_CMU_CFG_REG_MAC_RF2P_DSLP1                     (1 << 18)
#define WLAN_CMU_CFG_REG_MAC_RF2P_DSLP0                     (1 << 19)
#define WLAN_CMU_CFG_REG_MAC_RF2P_RET2N1                    (1 << 20)
#define WLAN_CMU_CFG_REG_MAC_RF2P_RET2N0                    (1 << 21)
#define WLAN_CMU_CFG_REG_MAC_RF2P_SD1                       (1 << 22)
#define WLAN_CMU_CFG_REG_MAC_RF2P_SD0                       (1 << 23)

// reg_174
#define WLAN_CMU_CFG_PG_AUTO_TIMER1(n)                      (((n) & 0xF) << 0)
#define WLAN_CMU_CFG_PG_AUTO_TIMER1_MASK                    (0xF << 0)
#define WLAN_CMU_CFG_PG_AUTO_TIMER1_SHIFT                   (0)
#define WLAN_CMU_CFG_PG_AUTO_TIMER2(n)                      (((n) & 0xF) << 4)
#define WLAN_CMU_CFG_PG_AUTO_TIMER2_MASK                    (0xF << 4)
#define WLAN_CMU_CFG_PG_AUTO_TIMER2_SHIFT                   (4)
#define WLAN_CMU_CFG_PG_AUTO_TIMER3(n)                      (((n) & 0xF) << 8)
#define WLAN_CMU_CFG_PG_AUTO_TIMER3_MASK                    (0xF << 8)
#define WLAN_CMU_CFG_PG_AUTO_TIMER3_SHIFT                   (8)
#define WLAN_CMU_CFG_PG_AUTO_EN                             (1 << 12)

// reg_178
#define WLAN_CMU_CFG_PG_AUTO_EN_MODE(n)                     (((n) & 0x3FFFFFF) << 0)
#define WLAN_CMU_CFG_PG_AUTO_EN_MODE_MASK                   (0x3FFFFFF << 0)
#define WLAN_CMU_CFG_PG_AUTO_EN_MODE_SHIFT                  (0)

// reg_17c
#define WLAN_CMU_CFG_PG_AUTO_POWER_MODE(n)                  (((n) & 0x3FFFFFF) << 0)
#define WLAN_CMU_CFG_PG_AUTO_POWER_MODE_MASK                (0x3FFFFFF << 0)
#define WLAN_CMU_CFG_PG_AUTO_POWER_MODE_SHIFT               (0)

// reg_180
#define WLAN_CMU_CFG_PG_AUTO_SD_REG(n)                      (((n) & 0x3FFFFFF) << 0)
#define WLAN_CMU_CFG_PG_AUTO_SD_REG_MASK                    (0x3FFFFFF << 0)
#define WLAN_CMU_CFG_PG_AUTO_SD_REG_SHIFT                   (0)

// reg_184
#define WLAN_CMU_CFG_PG_AUTO_DSLP_REG(n)                    (((n) & 0x3FFFFFF) << 0)
#define WLAN_CMU_CFG_PG_AUTO_DSLP_REG_MASK                  (0x3FFFFFF << 0)
#define WLAN_CMU_CFG_PG_AUTO_DSLP_REG_SHIFT                 (0)

// reg_188
#define WLAN_CMU_CFG_PG_AUTO_RET2N_REG(n)                   (((n) & 0x3FFFFFF) << 0)
#define WLAN_CMU_CFG_PG_AUTO_RET2N_REG_MASK                 (0x3FFFFFF << 0)
#define WLAN_CMU_CFG_PG_AUTO_RET2N_REG_SHIFT                (0)

// reg_18c
#define WLAN_CMU_CFG_PG_AUTO_CEN_MSK_DR(n)                  (((n) & 0x3FFFFFF) << 0)
#define WLAN_CMU_CFG_PG_AUTO_CEN_MSK_DR_MASK                (0x3FFFFFF << 0)
#define WLAN_CMU_CFG_PG_AUTO_CEN_MSK_DR_SHIFT               (0)

// reg_190
#define WLAN_CMU_CFG_PG_AUTO_CEN_MSK_REG(n)                 (((n) & 0x3FFFFFF) << 0)
#define WLAN_CMU_CFG_PG_AUTO_CEN_MSK_REG_MASK               (0x3FFFFFF << 0)
#define WLAN_CMU_CFG_PG_AUTO_CEN_MSK_REG_SHIFT              (0)

// reg_194
#define WLAN_CMU_CFG_INTR2MAC_WAKEUP_INV(n)                 (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_CFG_INTR2MAC_WAKEUP_INV_MASK               (0xFFFFFFFF << 0)
#define WLAN_CMU_CFG_INTR2MAC_WAKEUP_INV_SHIFT              (0)

// reg_198
#define WLAN_CMU_CFG_INTR2MAC_WAKEUP_MASK(n)                (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_CFG_INTR2MAC_WAKEUP_MASK_MASK              (0xFFFFFFFF << 0)
#define WLAN_CMU_CFG_INTR2MAC_WAKEUP_MASK_SHIFT             (0)

// reg_19c
#define WLAN_CMU_REG_19C_21_0(n)                            (((n) & 0x3FFFFF) << 0)
#define WLAN_CMU_REG_19C_21_0_MASK                          (0x3FFFFF << 0)
#define WLAN_CMU_REG_19C_21_0_SHIFT                         (0)

// reg_1a0
#define WLAN_CMU_CFG_REG_MAC_RAM_DSLP1(n)                   (((n) & 0xFFFFF) << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_DSLP1_MASK                 (0xFFFFF << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_DSLP1_SHIFT                (0)

// reg_1a4
#define WLAN_CMU_CFG_REG_MAC_RAM_DSLP0(n)                   (((n) & 0x3FFFFF) << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_DSLP0_MASK                 (0x3FFFFF << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_DSLP0_SHIFT                (0)

// reg_1a8
#define WLAN_CMU_CFG_REG_MAC_RAM_RET2N1(n)                  (((n) & 0x3FFFFF) << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_RET2N1_MASK                (0x3FFFFF << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_RET2N1_SHIFT               (0)

// reg_1ac
#define WLAN_CMU_CFG_REG_MAC_RAM_RET2N0(n)                  (((n) & 0x3FFFFF) << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_RET2N0_MASK                (0x3FFFFF << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_RET2N0_SHIFT               (0)

// reg_1b0
#define WLAN_CMU_CFG_REG_MAC_RAM_SD1(n)                     (((n) & 0x3FFFFF) << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_SD1_MASK                   (0x3FFFFF << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_SD1_SHIFT                  (0)

// reg_1b4
#define WLAN_CMU_CFG_REG_MAC_RAM_SD0(n)                     (((n) & 0x3FFFFF) << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_SD0_MASK                   (0x3FFFFF << 0)
#define WLAN_CMU_CFG_REG_MAC_RAM_SD0_SHIFT                  (0)

// reg_1c0
#define WLAN_CMU_CFG_SLEEP_EXTEND(n)                        (((n) & 0xFFFF) << 0)
#define WLAN_CMU_CFG_SLEEP_EXTEND_MASK                      (0xFFFF << 0)
#define WLAN_CMU_CFG_SLEEP_EXTEND_SHIFT                     (0)

// reg_1c4
#define WLAN_CMU_CFG_M4_INTR_MASK(n)                        (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_CFG_M4_INTR_MASK_MASK                      (0xFFFFFFFF << 0)
#define WLAN_CMU_CFG_M4_INTR_MASK_SHIFT                     (0)

// reg_1f0
#define WLAN_CMU_RESERVED(n)                                (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_RESERVED_MASK                              (0xFFFFFFFF << 0)
#define WLAN_CMU_RESERVED_SHIFT                             (0)

// reg_1f4
#define WLAN_CMU_RESERVED5(n)                               (((n) & 0xFFFFFFFF) << 0)
#define WLAN_CMU_RESERVED5_MASK                             (0xFFFFFFFF << 0)
#define WLAN_CMU_RESERVED5_SHIFT                            (0)

// reg_1fc
#define WLAN_CMU_SEL_WIFI_DMA_AXI_SYS                       (1 << 0)
#define WLAN_CMU_SEL_WIFI_DUMP_AXI_SYS                      (1 << 1)
#define WLAN_CMU_AWSPARSE_WIFI_SEL                          (1 << 2)
#define WLAN_CMU_AWSPARSE_WIFI_DUMP_SEL                     (1 << 3)
#define WLAN_CMU_HOST_IRQ2SYS_MASK                          (1 << 4)
#define WLAN_CMU_HOST_IRQ2BTH_MASK                          (1 << 5)
#define WLAN_CMU_MANUAL_EN_WF2BT                            (1 << 6)
#define WLAN_CMU_MANUAL_EN_BT2WF                            (1 << 7)

#endif
