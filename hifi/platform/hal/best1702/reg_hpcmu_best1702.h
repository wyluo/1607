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
#ifndef __REG_HPCMU_BEST1702_H__
#define __REG_HPCMU_BEST1702_H__

#include "plat_types.h"

struct HPCMU_T {
    __IO uint32_t SYS_CLK_CFG;      // 0x00
    __IO uint32_t DSP_CLK_CFG;      // 0x04
    __IO uint32_t M55_CLK_CFG;      // 0x08
    __IO uint32_t U55_CLK_CFG;      // 0x0C
    __IO uint32_t CVA_CLK_CFG;      // 0x10
    __IO uint32_t M55_TCM_CFG;      // 0x14
    __IO uint32_t BECO_CFG;         // 0x18
    __IO uint32_t HP_RAM_SD;        // 0x1C
    __IO uint32_t RESERVED_020[2];  // 0x20
    __IO uint32_t M55C32DSP_IRQ_SET;// 0x28
    __IO uint32_t M55C32DSP_IRQ_CLR;// 0x2C
    __IO uint32_t RESERVED_030[3];  // 0x30
    __IO uint32_t SOFT_RESET;       // 0x3C
    __IO uint32_t MANUAL_GT;        // 0x40
    __IO uint32_t RAM_RTSEL;        // 0x44
    __IO uint32_t RESERVED_048;     // 0x48
    __IO uint32_t PVT_CFG;          // 0x4C
    __IO uint32_t PVT_COUNT;        // 0x50
    __IO uint32_t RESERVED_054;     // 0x54
    __IO uint32_t PCK_SEL;          // 0x58
    __IO uint32_t RESERVED_05C;     // 0x5C
    __IO uint32_t PCK_CLK_FORCE;    // 0x60
    __IO uint32_t M55C3_WAKEUP_MASK0;// 0x64
    __IO uint32_t M55C3_WAKEUP_MASK1;// 0x68
    __IO uint32_t M55C3_WAKEUP_MASK2;// 0x6C
    __IO uint32_t M55C3_WAKEUP_MASK3;// 0x70
    __IO uint32_t CPU_IDLE_MSK;      // 0x74
    __IO uint32_t CVA_MANUAL_GATE;   // 0x78
    __IO uint32_t SLEEP_TIMER;       // 0x7C
    __IO uint32_t LP_NOPD_START;     // 0x80
    __IO uint32_t DSP_WAKEUP_MASK0;  // 0x84
    __IO uint32_t DSP_WAKEUP_MASK1;  // 0x88
    __IO uint32_t DSP_WAKEUP_MASK2;  // 0x8C
    __IO uint32_t DSP_WAKEUP_MASK3;  // 0x90
    __IO uint32_t DATA_SMP;          // 0x94
    __IO uint32_t SOFT_RESET_PLUS;   // 0x98
    __IO uint32_t RESERVED_09C;      // 0x9C
    __IO uint32_t HP2SYS_MASK_SET;   // 0xA0
    __IO uint32_t HP2SYS_MASK_CLR;   // 0xA4
    __IO uint32_t HP2SYS_IRQ_TX_STATUS;// 0xA8
    __IO uint32_t HP2SYS_IRQ_RX_STATUS;// 0xAC
    __IO uint32_t M55C3_COREPACCEPT; // 0xB0
    __IO uint32_t RESERVED_0B4[22];  // 0xB4
    __IO uint32_t RESERVED_10C;      // 0x10C
    __IO uint32_t RESERVED_110;      // 0x110
    __IO uint32_t HP2SYS_IRQ_SET;    // 0x114
    __IO uint32_t HP2SYS_IRQ_CLR;    // 0x118
};

struct SAVED_HPCMU_REGS_T {
    uint32_t SYS_CLK_CFG;
    uint32_t DSP_CLK_CFG;
    uint32_t M55_CLK_CFG;
    uint32_t U55_CLK_CFG;
    uint32_t CVA_CLK_CFG;
    uint32_t M55_TCM_CFG;
    uint32_t BECO_CFG;
    int32_t HP_RAM_SD;
    uint32_t M55C32DSP_IRQ_SET;
    uint32_t MANUAL_GT;
    uint32_t RAM_RTSEL;
    uint32_t PVT_CFG;
    uint32_t PVT_COUNT;
    uint32_t PCK_SEL;
    uint32_t PCK_CLK_FORCE;
    uint32_t M55C3_WAKEUP_MASK0;
    uint32_t M55C3_WAKEUP_MASK1;
    uint32_t M55C3_WAKEUP_MASK2;
    uint32_t M55C3_WAKEUP_MASK3;
    uint32_t CPU_IDLE_MSK;
    uint32_t CVA_MANUAL_GATE;
    uint32_t SLEEP_TIMER;
    uint32_t LP_NOPD_START;
    uint32_t DSP_WAKEUP_MASK0;
    uint32_t DSP_WAKEUP_MASK1;
    uint32_t DSP_WAKEUP_MASK2;
    uint32_t DSP_WAKEUP_MASK3;
    uint32_t DATA_SMP;
    uint32_t HP2SYS_MASK_SET;
    uint32_t M55C3_COREPACCEPT;
    uint32_t HP2SYS_IRQ_SET;
};

// reg_000
#define HPCMU_TIMER_WTOSC(n)                                  (((n) & 0xFF) << 0)
#define HPCMU_TIMER_WTOSC_MASK                                (0xFF << 0)
#define HPCMU_TIMER_WTOSC_SHIFT                               (0)
#define HPCMU_LPU_AUTO_SWITCHOSC                              (1 << 8)
#define HPCMU_EN_OSCX2                                        (1 << 9)
#define HPCMU_PU_OSCX2                                        (1 << 10)
#define HPCMU_EN_OSCX4                                        (1 << 11)
#define HPCMU_PU_OSCX4                                        (1 << 12)
#define HPCMU_EN_OSCX8                                        (1 << 13)
#define HPCMU_PU_OSCX8                                        (1 << 14)
#define HPCMU_PU_OSC_R                                        (1 << 15)
#define HPCMU_EN_PLL                                          (1 << 16)
#define HPCMU_PU_PLL                                          (1 << 17)
#define HPCMU_EN_RC                                           (1 << 18)
#define HPCMU_FORCE_PU_OFF                                    (1 << 19)
#define HPCMU_CFG_CLK_OUT(n)                                  (((n) & 0x1F) << 20)
#define HPCMU_CFG_CLK_OUT_MASK                                (0x1F << 20)
#define HPCMU_CFG_CLK_OUT_SHIFT                               (20)
#define HPCMU_LP_NOPD_START_EN                                (1 << 25)
#define HPCMU_LP_NOPD_MODE_EN                                 (1 << 26)

// reg_004
#define HPCMU_HP_DSP_RSTN_DIV_MCU                             (1 << 0)
#define HPCMU_HP_DSP_SEL_MCU_OSC_2                            (1 << 1)
#define HPCMU_HP_DSP_SEL_MCU_OSC_4                            (1 << 2)
#define HPCMU_HP_DSP_SEL_MCU_OSC_8                            (1 << 3)
#define HPCMU_HP_DSP_SEL_MCU_OSCX2                            (1 << 4)
#define HPCMU_HP_DSP_SEL_MCU_OSCX8                            (1 << 5)
#define HPCMU_HP_DSP_SEL_MCU_FAST                             (1 << 6)
#define HPCMU_HP_DSP_SEL_PLL_MCU                              (1 << 7)
#define HPCMU_HP_DSP_BYPASS_DIV_MCU                           (1 << 8)
#define HPCMU_HP_DSP_SEL_PLL_SYS(n)                           (((n) & 0x3) << 9)
#define HPCMU_HP_DSP_SEL_PLL_SYS_MASK                         (0x3 << 9)
#define HPCMU_HP_DSP_SEL_PLL_SYS_SHIFT                        (9)
#define HPCMU_HP_DSP_CFG_DIV_MCU(n)                           (((n) & 0x7) << 11)
#define HPCMU_HP_DSP_CFG_DIV_MCU_MASK                         (0x7 << 11)
#define HPCMU_HP_DSP_CFG_DIV_MCU_SHIFT                        (11)
#define HPCMU_HP_DSP_SEL_SYS_GT(n)                            (((n) & 0x3) << 14)
#define HPCMU_HP_DSP_SEL_SYS_GT_MASK                          (0x3 << 14)
#define HPCMU_HP_DSP_SEL_SYS_GT_SHIFT                         (14)

// reg_008
#define HPCMU_HP_M55_CORE_RSTN_DIV_MCU                        (1 << 0)
#define HPCMU_HP_M55_CORE_SEL_MCU_OSC_2                       (1 << 1)
#define HPCMU_HP_M55_CORE_SEL_MCU_OSC_4                       (1 << 2)
#define HPCMU_HP_M55_CORE_SEL_MCU_OSC_8                       (1 << 3)
#define HPCMU_HP_M55_CORE_SEL_MCU_OSCX2                       (1 << 4)
#define HPCMU_HP_M55_CORE_SEL_MCU_OSCX8                       (1 << 5)
#define HPCMU_HP_M55_CORE_SEL_MCU_FAST                        (1 << 6)
#define HPCMU_HP_M55_CORE_SEL_PLL_MCU                         (1 << 7)
#define HPCMU_HP_M55_CORE_BYPASS_DIV_MCU                      (1 << 8)
#define HPCMU_HP_M55_CORE_SEL_PLL_SYS(n)                      (((n) & 0x3) << 9)
#define HPCMU_HP_M55_CORE_SEL_PLL_SYS_MASK                    (0x3 << 9)
#define HPCMU_HP_M55_CORE_SEL_PLL_SYS_SHIFT                   (9)
#define HPCMU_HP_M55_CORE_CFG_DIV_MCU(n)                      (((n) & 0x7) << 11)
#define HPCMU_HP_M55_CORE_CFG_DIV_MCU_MASK                    (0x7 << 11)
#define HPCMU_HP_M55_CORE_CFG_DIV_MCU_SHIFT                   (11)
#define HPCMU_HP_M55_CORE_SEL_SYS_GT(n)                       (((n) & 0x3) << 14)
#define HPCMU_HP_M55_CORE_SEL_SYS_GT_MASK                     (0x3 << 14)
#define HPCMU_HP_M55_CORE_SEL_SYS_GT_SHIFT                    (14)

// reg_00c
#define HPCMU_HP_U55_RSTN_DIV_MCU                             (1 << 0)
#define HPCMU_HP_U55_SEL_MCU_OSC_2                            (1 << 1)
#define HPCMU_HP_U55_SEL_MCU_OSC_4                            (1 << 2)
#define HPCMU_HP_U55_SEL_MCU_OSC_8                            (1 << 3)
#define HPCMU_HP_U55_SEL_MCU_OSCX2                            (1 << 4)
#define HPCMU_HP_U55_SEL_MCU_OSCX8                            (1 << 5)
#define HPCMU_HP_U55_SEL_MCU_FAST                             (1 << 6)
#define HPCMU_HP_U55_SEL_PLL_MCU                              (1 << 7)
#define HPCMU_HP_U55_BYPASS_DIV_MCU                           (1 << 8)
#define HPCMU_HP_U55_SEL_PLL_SYS(n)                           (((n) & 0x3) << 9)
#define HPCMU_HP_U55_SEL_PLL_SYS_MASK                         (0x3 << 9)
#define HPCMU_HP_U55_SEL_PLL_SYS_SHIFT                        (9)
#define HPCMU_HP_U55_CFG_DIV_MCU(n)                           (((n) & 0x7) << 11)
#define HPCMU_HP_U55_CFG_DIV_MCU_MASK                         (0x7 << 11)
#define HPCMU_HP_U55_CFG_DIV_MCU_SHIFT                        (11)
#define HPCMU_HP_U55_SEL_SYS_GT(n)                            (((n) & 0x3) << 14)
#define HPCMU_HP_U55_SEL_SYS_GT_MASK                          (0x3 << 14)
#define HPCMU_HP_U55_SEL_SYS_GT_SHIFT                         (14)

// reg_010
#define HPCMU_HP_CVA_RSTN_DIV_MCU                             (1 << 0)
#define HPCMU_HP_CVA_SEL_MCU_OSC_2                            (1 << 1)
#define HPCMU_HP_CVA_SEL_MCU_OSC_4                            (1 << 2)
#define HPCMU_HP_CVA_SEL_MCU_OSC_8                            (1 << 3)
#define HPCMU_HP_CVA_SEL_MCU_OSCX2                            (1 << 4)
#define HPCMU_HP_CVA_SEL_MCU_OSCX8                            (1 << 5)
#define HPCMU_HP_CVA_SEL_MCU_FAST                             (1 << 6)
#define HPCMU_HP_CVA_SEL_PLL_MCU                              (1 << 7)
#define HPCMU_HP_CVA_BYPASS_DIV_MCU                           (1 << 8)
#define HPCMU_HP_CVA_SEL_PLL_SYS(n)                           (((n) & 0x3) << 9)
#define HPCMU_HP_CVA_SEL_PLL_SYS_MASK                         (0x3 << 9)
#define HPCMU_HP_CVA_SEL_PLL_SYS_SHIFT                        (9)
#define HPCMU_HP_CVA_CFG_DIV_MCU(n)                           (((n) & 0x7) << 11)
#define HPCMU_HP_CVA_CFG_DIV_MCU_MASK                         (0x7 << 11)
#define HPCMU_HP_CVA_CFG_DIV_MCU_SHIFT                        (11)
#define HPCMU_HP_CVA_SEL_SYS_GT(n)                            (((n) & 0x3) << 14)
#define HPCMU_HP_CVA_SEL_SYS_GT_MASK                          (0x3 << 14)
#define HPCMU_HP_CVA_SEL_SYS_GT_SHIFT                         (14)

// reg_014
#define HPCMU_HP_M55_DTCMSZ(n)                                (((n) & 0xF) << 0)
#define HPCMU_HP_M55_DTCMSZ_MASK                              (0xF << 0)
#define HPCMU_HP_M55_DTCMSZ_SHIFT                             (0)
#define HPCMU_HP_M55_FPU                                      (1 << 4)
#define HPCMU_HP_M55_IDR_TYPE_SEL                             (1 << 5)
#define HPCMU_HP_M55_MVE(n)                                   (((n) & 0x3) << 6)
#define HPCMU_HP_M55_MVE_MASK                                 (0x3 << 6)
#define HPCMU_HP_M55_MVE_SHIFT                                (6)
#define HPCMU_HP_M55_INITTCMEN(n)                             (((n) & 0x3) << 8)
#define HPCMU_HP_M55_INITTCMEN_MASK                           (0x3 << 8)
#define HPCMU_HP_M55_INITTCMEN_SHIFT                          (8)
#define HPCMU_HP_M55_ITCMSZ(n)                                (((n) & 0xF) << 10)
#define HPCMU_HP_M55_ITCMSZ_MASK                              (0xF << 10)
#define HPCMU_HP_M55_ITCMSZ_SHIFT                             (10)
#define HPCMU_HP_M55_MEMALIAS(n)                              (((n) & 0x1F) << 14)
#define HPCMU_HP_M55_MEMALIAS_MASK                            (0x1F << 14)
#define HPCMU_HP_M55_MEMALIAS_SHIFT                           (14)
#define HPCMU_HP_M55_NOCDECP(n)                               (((n) & 0xFF) << 19)
#define HPCMU_HP_M55_NOCDECP_MASK                             (0xFF << 19)
#define HPCMU_HP_M55_NOCDECP_SHIFT                            (19)
#define HPCMU_HP_M55_PAHBSZ(n)                                (((n) & 0x7) << 27)
#define HPCMU_HP_M55_PAHBSZ_MASK                              (0x7 << 27)
#define HPCMU_HP_M55_PAHBSZ_SHIFT                             (27)
#define HPCMU_HP_M55_INITL1RSTDIS                             (1 << 30)
#define HPCMU_HP_M55_INITPAHBEN                               (1 << 31)

// reg_018
#define HPCMU_HP_M55_CPPRESENT                                (1 << 0)
#define HPCMU_HP_M55_CORE0_BECO_BYPASS_CMD_BUF_CORE           (1 << 1)
#define HPCMU_HP_M55_CORE0_BECO_CLK_AUTO_EN_CORE              (1 << 2)
#define HPCMU_HP_M55_CORE0_BECO_INT_CLR_CORE                  (1 << 3)
#define HPCMU_HP_M55_CORE0_BECO_INT_EN_CORE                   (1 << 4)
#define HPCMU_HP_M55_CORE1_BECO_BYPASS_CMD_BUF_CORE           (1 << 5)
#define HPCMU_HP_M55_CORE1_BECO_CLK_AUTO_EN_CORE              (1 << 6)
#define HPCMU_HP_M55_CORE1_BECO_INT_CLR_CORE                  (1 << 7)
#define HPCMU_HP_M55_CORE1_BECO_INT_EN_CORE                   (1 << 8)
#define HPCMU_JTAG_SEL(n)                                     (((n) & 0x3) << 9)
#define HPCMU_JTAG_SEL_MASK                                   (0x3 << 9)
#define HPCMU_JTAG_SEL_SHIFT                                  (9)
#define HPCMU_U55_CLK_FORCE                                   (1 << 11)
#define HPCMU_U55_ENTRY_DELAY(n)                              (((n) & 0xFF) << 12)
#define HPCMU_U55_ENTRY_DELAY_MASK                            (0xFF << 12)
#define HPCMU_U55_ENTRY_DELAY_SHIFT                           (12)
#define HPCMU_DSP_SLV_CLK_FORCE                               (1 << 20)
#define HPCMU_NIC_HP_ENTRY_DELAY(n)                           (((n) & 0xFF) << 21)
#define HPCMU_NIC_HP_ENTRY_DELAY_MASK                         (0xFF << 21)
#define HPCMU_NIC_HP_ENTRY_DELAY_SHIFT                        (21)

// reg_01c
#define HPCMU_HP_MEM_SD(n)                                    (((n) & 0x1F) << 0)
#define HPCMU_HP_MEM_SD_MASK                                  (0x1F << 0)
#define HPCMU_HP_MEM_SD_SHIFT                                 (0)
#define HPCMU_HP_MEM_DSLP(n)                                  (((n) & 0x1F) << 5)
#define HPCMU_HP_MEM_DSLP_MASK                                (0x1F << 5)
#define HPCMU_HP_MEM_DSLP_SHIFT                               (5)
#define HPCMU_HP_NPU_2P_UHD_RTSEL(n)                          (((n) & 0x7) << 10)
#define HPCMU_HP_NPU_2P_UHD_RTSEL_MASK                        (0x7 << 10)
#define HPCMU_HP_NPU_2P_UHD_RTSEL_SHIFT                       (10)
#define HPCMU_HP_NPU_2P_UHD_WTSEL(n)                          (((n) & 0x7) << 13)
#define HPCMU_HP_NPU_2P_UHD_WTSEL_MASK                        (0x7 << 13)
#define HPCMU_HP_NPU_2P_UHD_WTSEL_SHIFT                       (13)
#define HPCMU_HP_NPU_2P_UHD_MTSEL(n)                          (((n) & 0x3) << 16)
#define HPCMU_HP_NPU_2P_UHD_MTSEL_MASK                        (0x3 << 16)
#define HPCMU_HP_NPU_2P_UHD_MTSEL_SHIFT                       (16)
#define HPCMU_AWQOS_DSP_SLV(n)                                (((n) & 0xF) << 18)
#define HPCMU_AWQOS_DSP_SLV_MASK                              (0xF << 18)
#define HPCMU_AWQOS_DSP_SLV_SHIFT                             (18)
#define HPCMU_ARQOS_DSP_SLV(n)                                (((n) & 0xF) << 22)
#define HPCMU_ARQOS_DSP_SLV_MASK                              (0xF << 22)
#define HPCMU_ARQOS_DSP_SLV_SHIFT                             (22)

// reg_020
#define HPCMU_DSPC0_2_M55C2_DATA_DONE_SET                     (1 << 0)
#define HPCMU_DSPC0_2_M55C2_DATA1_DONE_SET                    (1 << 1)
#define HPCMU_DSPC0_2_M55C2_DATA2_DONE_SET                    (1 << 2)
#define HPCMU_M55C2_2_DSPC0_DATA_IND_SET                      (1 << 3)
#define HPCMU_M55C2_2_DSPC0_DATA1_IND_SET                     (1 << 4)
#define HPCMU_M55C2_2_DSPC0_DATA2_IND_SET                     (1 << 5)
#define HPCMU_M55C2_2_DSPC0_DATA_DONE_SET                     (1 << 6)
#define HPCMU_M55C2_2_DSPC0_DATA1_DONE_SET                    (1 << 7)
#define HPCMU_M55C2_2_DSPC0_DATA2_DONE_SET                    (1 << 8)
#define HPCMU_DSPC0_2_M55C2_DATA_IND_SET                      (1 << 9)
#define HPCMU_DSPC0_2_M55C2_DATA1_IND_SET                     (1 << 10)
#define HPCMU_DSPC0_2_M55C2_DATA2_IND_SET                     (1 << 11)
#define HPCMU_M55C3_2_M55C2_DATA_DONE_SET                     (1 << 12)
#define HPCMU_M55C3_2_M55C2_DATA1_DONE_SET                    (1 << 13)
#define HPCMU_M55C3_2_M55C2_DATA2_DONE_SET                    (1 << 14)
#define HPCMU_M55C2_2_M55C3_DATA_IND_SET                      (1 << 15)
#define HPCMU_M55C2_2_M55C3_DATA1_IND_SET                     (1 << 16)
#define HPCMU_M55C2_2_M55C3_DATA2_IND_SET                     (1 << 17)
#define HPCMU_M55C2_2_M55C3_DATA_DONE_SET                     (1 << 18)
#define HPCMU_M55C2_2_M55C3_DATA1_DONE_SET                    (1 << 19)
#define HPCMU_M55C2_2_M55C3_DATA2_DONE_SET                    (1 << 20)
#define HPCMU_M55C3_2_M55C2_DATA_IND_SET                      (1 << 21)
#define HPCMU_M55C3_2_M55C2_DATA1_IND_SET                     (1 << 22)
#define HPCMU_M55C3_2_M55C2_DATA2_IND_SET                     (1 << 23)

// reg_024
#define HPCMU_DSPC0_2_M55C2_DATA_DONE_CLR                     (1 << 0)
#define HPCMU_DSPC0_2_M55C2_DATA1_DONE_CLR                    (1 << 1)
#define HPCMU_DSPC0_2_M55C2_DATA2_DONE_CLR                    (1 << 2)
#define HPCMU_M55C2_2_DSPC0_DATA_IND_CLR                      (1 << 3)
#define HPCMU_M55C2_2_DSPC0_DATA1_IND_CLR                     (1 << 4)
#define HPCMU_M55C2_2_DSPC0_DATA2_IND_CLR                     (1 << 5)
#define HPCMU_M55C2_2_DSPC0_DATA_DONE_CLR                     (1 << 6)
#define HPCMU_M55C2_2_DSPC0_DATA1_DONE_CLR                    (1 << 7)
#define HPCMU_M55C2_2_DSPC0_DATA2_DONE_CLR                    (1 << 8)
#define HPCMU_DSPC0_2_M55C2_DATA_IND_CLR                      (1 << 9)
#define HPCMU_DSPC0_2_M55C2_DATA1_IND_CLR                     (1 << 10)
#define HPCMU_DSPC0_2_M55C2_DATA2_IND_CLR                     (1 << 11)
#define HPCMU_M55C3_2_M55C2_DATA_DONE_CLR                     (1 << 12)
#define HPCMU_M55C3_2_M55C2_DATA1_DONE_CLR                    (1 << 13)
#define HPCMU_M55C3_2_M55C2_DATA2_DONE_CLR                    (1 << 14)
#define HPCMU_M55C2_2_M55C3_DATA_IND_CLR                      (1 << 15)
#define HPCMU_M55C2_2_M55C3_DATA1_IND_CLR                     (1 << 16)
#define HPCMU_M55C2_2_M55C3_DATA2_IND_CLR                     (1 << 17)
#define HPCMU_M55C2_2_M55C3_DATA_DONE_CLR                     (1 << 18)
#define HPCMU_M55C2_2_M55C3_DATA1_DONE_CLR                    (1 << 19)
#define HPCMU_M55C2_2_M55C3_DATA2_DONE_CLR                    (1 << 20)
#define HPCMU_M55C3_2_M55C2_DATA_IND_CLR                      (1 << 21)
#define HPCMU_M55C3_2_M55C2_DATA1_IND_CLR                     (1 << 22)
#define HPCMU_M55C3_2_M55C2_DATA2_IND_CLR                     (1 << 23)

// reg_028
#define HPCMU_DSPC0_2_M55C3_DATA_DONE_SET                     (1 << 0)
#define HPCMU_DSPC0_2_M55C3_DATA1_DONE_SET                    (1 << 1)
#define HPCMU_DSPC0_2_M55C3_DATA2_DONE_SET                    (1 << 2)
#define HPCMU_M55C3_2_DSPC0_DATA_IND_SET                      (1 << 3)
#define HPCMU_M55C3_2_DSPC0_DATA1_IND_SET                     (1 << 4)
#define HPCMU_M55C3_2_DSPC0_DATA2_IND_SET                     (1 << 5)
#define HPCMU_M55C3_2_DSPC0_DATA_DONE_SET                     (1 << 6)
#define HPCMU_M55C3_2_DSPC0_DATA1_DONE_SET                    (1 << 7)
#define HPCMU_M55C3_2_DSPC0_DATA2_DONE_SET                    (1 << 8)
#define HPCMU_DSPC0_2_M55C3_DATA_IND_SET                      (1 << 9)
#define HPCMU_DSPC0_2_M55C3_DATA1_IND_SET                     (1 << 10)
#define HPCMU_DSPC0_2_M55C3_DATA2_IND_SET                     (1 << 11)

// reg_02c
#define HPCMU_DSPC0_2_M55C3_DATA_DONE_CLR                     (1 << 0)
#define HPCMU_DSPC0_2_M55C3_DATA1_DONE_CLR                    (1 << 1)
#define HPCMU_DSPC0_2_M55C3_DATA2_DONE_CLR                    (1 << 2)
#define HPCMU_M55C3_2_DSPC0_DATA_IND_CLR                      (1 << 3)
#define HPCMU_M55C3_2_DSPC0_DATA1_IND_CLR                     (1 << 4)
#define HPCMU_M55C3_2_DSPC0_DATA2_IND_CLR                     (1 << 5)
#define HPCMU_M55C3_2_DSPC0_DATA_DONE_CLR                     (1 << 6)
#define HPCMU_M55C3_2_DSPC0_DATA1_DONE_CLR                    (1 << 7)
#define HPCMU_M55C3_2_DSPC0_DATA2_DONE_CLR                    (1 << 8)
#define HPCMU_DSPC0_2_M55C3_DATA_IND_CLR                      (1 << 9)
#define HPCMU_DSPC0_2_M55C3_DATA1_IND_CLR                     (1 << 10)
#define HPCMU_DSPC0_2_M55C3_DATA2_IND_CLR                     (1 << 11)

// reg_03c
#define HPCMU_SOFT_RESETN(n)                                  (((n) & 0x1FFF) << 0)
#define HPCMU_SOFT_RESETN_MASK                                (0x1FFF << 0)
#define HPCMU_SOFT_RESETN_SHIFT                               (0)
#define HPCMU_SOFT_RESETN_GLOBAL                              (1 << 13)

// reg_040
#define HPCMU_MANUAL_GT_HP_DSP                                (1 << 0)
#define HPCMU_MANUAL_GT_HP_AHB                                (1 << 1)
#define HPCMU_MANUAL_GT_HP_M55_CORE0                          (1 << 2)
#define HPCMU_MANUAL_GT_HP_M55_CORE0_DBG                      (1 << 3)
#define HPCMU_MANUAL_GT_HP_BECO_CORE0                         (1 << 4)
#define HPCMU_MANUAL_GT_HP_M55_CORE1                          (1 << 5)
#define HPCMU_MANUAL_GT_HP_M55_CORE1_DBG                      (1 << 6)
#define HPCMU_MANUAL_GT_HP_BECO_CORE1                         (1 << 7)
#define HPCMU_MANUAL_GT_HP_U55_0                              (1 << 8)
#define HPCMU_MANUAL_GT_HP_U55_1                              (1 << 9)
#define HPCMU_MANUAL_GT_HP_CVA                                (1 << 10)
#define HPCMU_STATIC_MODE_HP_DSP                              (1 << 11)
#define HPCMU_STATIC_MODE_HP_AHB                              (1 << 12)
#define HPCMU_STATIC_MODE_HP_M55_CORE0                        (1 << 13)
#define HPCMU_STATIC_MODE_HP_M55_CORE0_DBG                    (1 << 14)
#define HPCMU_STATIC_MODE_HP_BECO_CORE0                       (1 << 15)
#define HPCMU_STATIC_MODE_HP_M55_CORE1                        (1 << 16)
#define HPCMU_STATIC_MODE_HP_M55_CORE1_DBG                    (1 << 17)
#define HPCMU_STATIC_MODE_HP_BECO_CORE1                       (1 << 18)
#define HPCMU_STATIC_MODE_HP_U55_0                            (1 << 19)
#define HPCMU_STATIC_MODE_HP_U55_1                            (1 << 20)
#define HPCMU_STATIC_MODE_HP_CVA                              (1 << 21)
#define HPCMU_STATIC_CKGT_SLEEP_EN                            (1 << 22)
#define HPCMU_MANUAL_SYS2HP_EH2H_GATE_EN                      (1 << 23)

// reg_044
#define HPCMU_RF_SP_UHD_RTSEL(n)                              (((n) & 0x3) << 0)
#define HPCMU_RF_SP_UHD_RTSEL_MASK                            (0x3 << 0)
#define HPCMU_RF_SP_UHD_RTSEL_SHIFT                           (0)
#define HPCMU_RF_SP_UHD_WTSEL(n)                              (((n) & 0x3) << 2)
#define HPCMU_RF_SP_UHD_WTSEL_MASK                            (0x3 << 2)
#define HPCMU_RF_SP_UHD_WTSEL_SHIFT                           (2)
#define HPCMU_RF_SP_HDE_RTSEL(n)                              (((n) & 0x7) << 4)
#define HPCMU_RF_SP_HDE_RTSEL_MASK                            (0x7 << 4)
#define HPCMU_RF_SP_HDE_RTSEL_SHIFT                           (4)
#define HPCMU_RF_SP_HDE_WTSEL(n)                              (((n) & 0x7) << 7)
#define HPCMU_RF_SP_HDE_WTSEL_MASK                            (0x7 << 7)
#define HPCMU_RF_SP_HDE_WTSEL_SHIFT                           (7)
#define HPCMU_SRAM_SP_UHDE_RTSEL(n)                           (((n) & 0x7) << 10)
#define HPCMU_SRAM_SP_UHDE_RTSEL_MASK                         (0x7 << 10)
#define HPCMU_SRAM_SP_UHDE_RTSEL_SHIFT                        (10)
#define HPCMU_SRAM_SP_UHDE_WTSEL(n)                           (((n) & 0x7) << 13)
#define HPCMU_SRAM_SP_UHDE_WTSEL_MASK                         (0x7 << 13)
#define HPCMU_SRAM_SP_UHDE_WTSEL_SHIFT                        (13)
#define HPCMU_SRAM_SP_HDE_RTSEL(n)                            (((n) & 0x3) << 16)
#define HPCMU_SRAM_SP_HDE_RTSEL_MASK                          (0x3 << 16)
#define HPCMU_SRAM_SP_HDE_RTSEL_SHIFT                         (16)
#define HPCMU_SRAM_SP_HDE_WTSEL(n)                            (((n) & 0x3) << 18)
#define HPCMU_SRAM_SP_HDE_WTSEL_MASK                          (0x3 << 18)
#define HPCMU_SRAM_SP_HDE_WTSEL_SHIFT                         (18)
#define HPCMU_SRAM_SP_HDE_WASEN                               (1 << 20)
#define HPCMU_SRAM_SP_HDE_WASSEL(n)                           (((n) & 0x3) << 21)
#define HPCMU_SRAM_SP_HDE_WASSEL_MASK                         (0x3 << 21)
#define HPCMU_SRAM_SP_HDE_WASSEL_SHIFT                        (21)
#define HPCMU_ROM_CKHE                                        (1 << 23)
#define HPCMU_ROM_CKLE                                        (1 << 24)
#define HPCMU_ROM_SKP(n)                                      (((n) & 0x3) << 25)
#define HPCMU_ROM_SKP_MASK                                    (0x3 << 25)
#define HPCMU_ROM_SKP_SHIFT                                   (25)
#define HPCMU_ROM_DT(n)                                       (((n) & 0x3) << 27)
#define HPCMU_ROM_DT_MASK                                     (0x3 << 27)
#define HPCMU_ROM_DT_SHIFT                                    (27)

// reg_04c
#define HPCMU_PVT0_RO_EN                                      (1 << 0)
#define HPCMU_PVT0_COUNT_START_EN                             (1 << 1)
#define HPCMU_PVT0_OSC_CLK_EN                                 (1 << 2)
#define HPCMU_PVT0_RSTN                                       (1 << 3)
#define HPCMU_PVT0_REG_TIMESET(n)                             (((n) & 0x3FF) << 4)
#define HPCMU_PVT0_REG_TIMESET_MASK                           (0x3FF << 4)
#define HPCMU_PVT0_REG_TIMESET_SHIFT                          (4)

// reg_050
#define HPCMU_PVT0_COUNT_VALUE(n)                             (((n) & 0x3FFFF) << 0)
#define HPCMU_PVT0_COUNT_VALUE_MASK                           (0x3FFFF << 0)
#define HPCMU_PVT0_COUNT_VALUE_SHIFT                          (0)
#define HPCMU_PVT0_COUNT_DONE                                 (1 << 18)
#define HPCMU_LPU_SEL_OSC_SYNC_REG                            (1 << 19)

// reg_058
#define HPCMU_SEL_PCK_FAST                                    (1 << 0)
#define HPCMU_HP_DSP_SEL_MCU_SLOW                             (1 << 1)
#define HPCMU_HP_M55_CORE_SEL_MCU_SLOW                        (1 << 2)
#define HPCMU_HP_U55_SEL_MCU_SLOW                             (1 << 3)
#define HPCMU_HP_CVA_SEL_MCU_SLOW                             (1 << 4)

// reg_060
#define HPCMU_DBG_PCK_CLK_FORCE                               (1 << 0)
#define HPCMU_CORE_PCK_CLK_FORCE                              (1 << 1)
#define HPCMU_BECO_CLK_FORCE                                  (1 << 2)
#define HPCMU_PCK_ENTRY_DELAY(n)                              (((n) & 0xFF) << 3)
#define HPCMU_PCK_ENTRY_DELAY_MASK                            (0xFF << 3)
#define HPCMU_PCK_ENTRY_DELAY_SHIFT                           (3)

// reg_064
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_0(n)                     (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_0_MASK                   (0xFFFFFFFF << 0)
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_0_SHIFT                  (0)

// reg_068
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_1(n)                     (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_1_MASK                   (0xFFFFFFFF << 0)
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_1_SHIFT                  (0)

// reg_06c
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_2(n)                     (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_2_MASK                   (0xFFFFFFFF << 0)
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_2_SHIFT                  (0)

// reg_070
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_3(n)                     (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_3_MASK                   (0xFFFFFFFF << 0)
#define HPCMU_HP_M55_WAKEUP_IRQ_MASK_3_SHIFT                  (0)

// reg_074
#define HPCMU_HP_M55_IDLE_MASK                                (1 << 0)
#define HPCMU_HP_DSP_IDLE_MASK                                (1 << 1)
#define HPCMU_HP_DEEPSLEEP_RAM_EN                             (1 << 2)
#define HPCMU_HP_MANUAL_RAM_RETN                              (1 << 3)
#define HPCMU_RAM_RETN_UP_EARLY                               (1 << 4)

// reg_078
#define HPCMU_CVA_0_MANUAL_GATE                               (1 << 0)
#define HPCMU_CVA_1_MANUAL_GATE                               (1 << 1)
#define HPCMU_HP_INT_CVA_0                                    (1 << 2)
#define HPCMU_HP_INT_CVA_1                                    (1 << 3)

// reg_07c
#define HPCMU_LP_NOPD_SLEEP_TIMER_VALUE(n)                    (((n) & 0xFFFFFF) << 0)
#define HPCMU_LP_NOPD_SLEEP_TIMER_VALUE_MASK                  (0xFFFFFF << 0)
#define HPCMU_LP_NOPD_SLEEP_TIMER_VALUE_SHIFT                 (0)
#define HPCMU_LP_NOPD_SLEEP_TIMER_EN                          (1 << 24)
#define HPCMU_LP_NOPD_SLEEP_WAKEUP_IRQ_CLR                    (1 << 25)
#define HPCMU_LP_NOPD_RAMSEL_EN                               (1 << 26)

// reg_080
#define HPCMU_LP_NOPD_START                                   (1 << 0)
#define HPCMU_LP_NOPD_WAKEUP_INT                              (1 << 1)
#define HPCMU_REG_PU_EN                                       (1 << 2)
#define HPCMU_REG_SEL_OSC                                     (1 << 3)
#define HPCMU_EN_CLK_OSC                                      (1 << 4)
#define HPCMU_PU_CLK_OSC                                      (1 << 5)

// reg_084
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_0(n)                     (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_0_MASK                   (0xFFFFFFFF << 0)
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_0_SHIFT                  (0)

// reg_088
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_1(n)                     (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_1_MASK                   (0xFFFFFFFF << 0)
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_1_SHIFT                  (0)

// reg_08c
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_2(n)                     (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_2_MASK                   (0xFFFFFFFF << 0)
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_2_SHIFT                  (0)

// reg_090
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_3(n)                     (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_3_MASK                   (0xFFFFFFFF << 0)
#define HPCMU_HP_DSP_WAKEUP_IRQ_MASK_3_SHIFT                  (0)

// reg_094
#define HPCMU_DATA_SMP(n)                                     (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_DATA_SMP_MASK                                   (0xFFFFFFFF << 0)
#define HPCMU_DATA_SMP_SHIFT                                  (0)

// reg_0a0
#define HPCMU_SYS2HP_DATA_MSK_SET                             (1 << 0)
#define HPCMU_SYS2HP_DATA1_MSK_SET                            (1 << 1)
#define HPCMU_SYS2HP_DATA2_MSK_SET                            (1 << 2)
#define HPCMU_SYS2HP_DATA3_MSK_SET                            (1 << 3)
#define HPCMU_SYS2HP_DATA4_MSK_SET                            (1 << 4)
#define HPCMU_SYS2HP_DATA5_MSK_SET                            (1 << 5)
#define HPCMU_SYS2HP_DATA6_MSK_SET                            (1 << 6)
#define HPCMU_SYS2HP_DATA7_MSK_SET                            (1 << 7)
#define HPCMU_SYS2HP_DATA8_MSK_SET                            (1 << 8)
#define HPCMU_SYS2HP_DATA9_MSK_SET                            (1 << 9)
#define HPCMU_SYS2HP_DATA10_MSK_SET                           (1 << 10)
#define HPCMU_SYS2HP_DATA11_MSK_SET                           (1 << 11)
#define HPCMU_SYS2HP_DATA12_MSK_SET                           (1 << 12)
#define HPCMU_SYS2HP_DATA13_MSK_SET                           (1 << 13)
#define HPCMU_SYS2HP_DATA14_MSK_SET                           (1 << 14)
#define HPCMU_SYS2HP_DATA15_MSK_SET                           (1 << 15)
#define HPCMU_HP2SYS_DATA_MSK_SET                             (1 << 16)
#define HPCMU_HP2SYS_DATA1_MSK_SET                            (1 << 17)
#define HPCMU_HP2SYS_DATA2_MSK_SET                            (1 << 18)
#define HPCMU_HP2SYS_DATA3_MSK_SET                            (1 << 19)
#define HPCMU_HP2SYS_DATA4_MSK_SET                            (1 << 20)
#define HPCMU_HP2SYS_DATA5_MSK_SET                            (1 << 21)
#define HPCMU_HP2SYS_DATA6_MSK_SET                            (1 << 22)
#define HPCMU_HP2SYS_DATA7_MSK_SET                            (1 << 23)
#define HPCMU_HP2SYS_DATA8_MSK_SET                            (1 << 24)
#define HPCMU_HP2SYS_DATA9_MSK_SET                            (1 << 25)
#define HPCMU_HP2SYS_DATA10_MSK_SET                           (1 << 26)
#define HPCMU_HP2SYS_DATA11_MSK_SET                           (1 << 27)
#define HPCMU_HP2SYS_DATA12_MSK_SET                           (1 << 28)
#define HPCMU_HP2SYS_DATA13_MSK_SET                           (1 << 29)
#define HPCMU_HP2SYS_DATA14_MSK_SET                           (1 << 30)
#define HPCMU_HP2SYS_DATA15_MSK_SET                           (1 << 31)

// reg_0a4
#define HPCMU_SYS2HP_DATA_MSK_CLR                             (1 << 0)
#define HPCMU_SYS2HP_DATA1_MSK_CLR                            (1 << 1)
#define HPCMU_SYS2HP_DATA2_MSK_CLR                            (1 << 2)
#define HPCMU_SYS2HP_DATA3_MSK_CLR                            (1 << 3)
#define HPCMU_SYS2HP_DATA4_MSK_CLR                            (1 << 4)
#define HPCMU_SYS2HP_DATA5_MSK_CLR                            (1 << 5)
#define HPCMU_SYS2HP_DATA6_MSK_CLR                            (1 << 6)
#define HPCMU_SYS2HP_DATA7_MSK_CLR                            (1 << 7)
#define HPCMU_SYS2HP_DATA8_MSK_CLR                            (1 << 8)
#define HPCMU_SYS2HP_DATA9_MSK_CLR                            (1 << 9)
#define HPCMU_SYS2HP_DATA10_MSK_CLR                           (1 << 10)
#define HPCMU_SYS2HP_DATA11_MSK_CLR                           (1 << 11)
#define HPCMU_SYS2HP_DATA12_MSK_CLR                           (1 << 12)
#define HPCMU_SYS2HP_DATA13_MSK_CLR                           (1 << 13)
#define HPCMU_SYS2HP_DATA14_MSK_CLR                           (1 << 14)
#define HPCMU_SYS2HP_DATA15_MSK_CLR                           (1 << 15)
#define HPCMU_HP2SYS_DATA_MSK_CLR                             (1 << 16)
#define HPCMU_HP2SYS_DATA1_MSK_CLR                            (1 << 17)
#define HPCMU_HP2SYS_DATA2_MSK_CLR                            (1 << 18)
#define HPCMU_HP2SYS_DATA3_MSK_CLR                            (1 << 19)
#define HPCMU_HP2SYS_DATA4_MSK_CLR                            (1 << 20)
#define HPCMU_HP2SYS_DATA5_MSK_CLR                            (1 << 21)
#define HPCMU_HP2SYS_DATA6_MSK_CLR                            (1 << 22)
#define HPCMU_HP2SYS_DATA7_MSK_CLR                            (1 << 23)
#define HPCMU_HP2SYS_DATA8_MSK_CLR                            (1 << 24)
#define HPCMU_HP2SYS_DATA9_MSK_CLR                            (1 << 25)
#define HPCMU_HP2SYS_DATA10_MSK_CLR                           (1 << 26)
#define HPCMU_HP2SYS_DATA11_MSK_CLR                           (1 << 27)
#define HPCMU_HP2SYS_DATA12_MSK_CLR                           (1 << 28)
#define HPCMU_HP2SYS_DATA13_MSK_CLR                           (1 << 29)
#define HPCMU_HP2SYS_DATA14_MSK_CLR                           (1 << 30)
#define HPCMU_HP2SYS_DATA15_MSK_CLR                           (1 << 31)

// reg_0a8
#define HPCMU_HP2SYS_DATA_INTR                                (1 << 0)
#define HPCMU_HP2SYS_DATA1_INTR                               (1 << 1)
#define HPCMU_HP2SYS_DATA2_INTR                               (1 << 2)
#define HPCMU_HP2SYS_DATA3_INTR                               (1 << 3)
#define HPCMU_HP2SYS_DATA4_INTR                               (1 << 4)
#define HPCMU_HP2SYS_DATA5_INTR                               (1 << 5)
#define HPCMU_HP2SYS_DATA6_INTR                               (1 << 6)
#define HPCMU_HP2SYS_DATA7_INTR                               (1 << 7)
#define HPCMU_HP2SYS_DATA8_INTR                               (1 << 8)
#define HPCMU_HP2SYS_DATA9_INTR                               (1 << 9)
#define HPCMU_HP2SYS_DATA10_INTR                              (1 << 10)
#define HPCMU_HP2SYS_DATA11_INTR                              (1 << 11)
#define HPCMU_HP2SYS_DATA12_INTR                              (1 << 12)
#define HPCMU_HP2SYS_DATA13_INTR                              (1 << 13)
#define HPCMU_HP2SYS_DATA14_INTR                              (1 << 14)
#define HPCMU_HP2SYS_DATA15_INTR                              (1 << 15)
#define HPCMU_HP2SYS_DATA_INTR_MSK                            (1 << 16)
#define HPCMU_HP2SYS_DATA1_INTR_MSK                           (1 << 17)
#define HPCMU_HP2SYS_DATA2_INTR_MSK                           (1 << 18)
#define HPCMU_HP2SYS_DATA3_INTR_MSK                           (1 << 19)
#define HPCMU_HP2SYS_DATA4_INTR_MSK                           (1 << 20)
#define HPCMU_HP2SYS_DATA5_INTR_MSK                           (1 << 21)
#define HPCMU_HP2SYS_DATA6_INTR_MSK                           (1 << 22)
#define HPCMU_HP2SYS_DATA7_INTR_MSK                           (1 << 23)
#define HPCMU_HP2SYS_DATA8_INTR_MSK                           (1 << 24)
#define HPCMU_HP2SYS_DATA9_INTR_MSK                           (1 << 25)
#define HPCMU_HP2SYS_DATA10_INTR_MSK                          (1 << 26)
#define HPCMU_HP2SYS_DATA11_INTR_MSK                          (1 << 27)
#define HPCMU_HP2SYS_DATA12_INTR_MSK                          (1 << 28)
#define HPCMU_HP2SYS_DATA13_INTR_MSK                          (1 << 29)
#define HPCMU_HP2SYS_DATA14_INTR_MSK                          (1 << 30)
#define HPCMU_HP2SYS_DATA15_INTR_MSK                          (1 << 31)

// reg_0ac
#define HPCMU_SYS2HP_DATA_INTR                                (1 << 0)
#define HPCMU_SYS2HP_DATA1_INTR                               (1 << 1)
#define HPCMU_SYS2HP_DATA2_INTR                               (1 << 2)
#define HPCMU_SYS2HP_DATA3_INTR                               (1 << 3)
#define HPCMU_SYS2HP_DATA4_INTR                               (1 << 4)
#define HPCMU_SYS2HP_DATA5_INTR                               (1 << 5)
#define HPCMU_SYS2HP_DATA6_INTR                               (1 << 6)
#define HPCMU_SYS2HP_DATA7_INTR                               (1 << 7)
#define HPCMU_SYS2HP_DATA8_INTR                               (1 << 8)
#define HPCMU_SYS2HP_DATA9_INTR                               (1 << 9)
#define HPCMU_SYS2HP_DATA10_INTR                              (1 << 10)
#define HPCMU_SYS2HP_DATA11_INTR                              (1 << 11)
#define HPCMU_SYS2HP_DATA12_INTR                              (1 << 12)
#define HPCMU_SYS2HP_DATA13_INTR                              (1 << 13)
#define HPCMU_SYS2HP_DATA14_INTR                              (1 << 14)
#define HPCMU_SYS2HP_DATA15_INTR                              (1 << 15)
#define HPCMU_SYS2HP_DATA_INTR_MSK                            (1 << 16)
#define HPCMU_SYS2HP_DATA1_INTR_MSK                           (1 << 17)
#define HPCMU_SYS2HP_DATA2_INTR_MSK                           (1 << 18)
#define HPCMU_SYS2HP_DATA3_INTR_MSK                           (1 << 19)
#define HPCMU_SYS2HP_DATA4_INTR_MSK                           (1 << 20)
#define HPCMU_SYS2HP_DATA5_INTR_MSK                           (1 << 21)
#define HPCMU_SYS2HP_DATA6_INTR_MSK                           (1 << 22)
#define HPCMU_SYS2HP_DATA7_INTR_MSK                           (1 << 23)
#define HPCMU_SYS2HP_DATA8_INTR_MSK                           (1 << 24)
#define HPCMU_SYS2HP_DATA9_INTR_MSK                           (1 << 25)
#define HPCMU_SYS2HP_DATA10_INTR_MSK                          (1 << 26)
#define HPCMU_SYS2HP_DATA11_INTR_MSK                          (1 << 27)
#define HPCMU_SYS2HP_DATA12_INTR_MSK                          (1 << 28)
#define HPCMU_SYS2HP_DATA13_INTR_MSK                          (1 << 29)
#define HPCMU_SYS2HP_DATA14_INTR_MSK                          (1 << 30)
#define HPCMU_SYS2HP_DATA15_INTR_MSK                          (1 << 31)

// reg_0b0
#define HPCMU_CORE3_COREPACTIVE(n)                            (((n) & 0x1FFFFF) << 0)
#define HPCMU_CORE3_COREPACTIVE_MASK                          (0x1FFFFF << 0)
#define HPCMU_CORE3_COREPACTIVE_SHIFT                         (0)
#define HPCMU_CORE3_COREPDENY                                 (1 << 21)
#define HPCMU_CORE3_COREPACCEPT                               (1 << 22)

// reg_098
#define HPCMU_SOFT_RESETN_PLUS_REG(n)                         (((n) & 0x1FFF) << 0)
#define HPCMU_SOFT_RESETN_PLUS_REG_MASK                       (0x1FFF << 0)
#define HPCMU_SOFT_RESETN_PLUS_REG_SHIFT                      (0)
#define HPCMU_SOFT_RESETN_GLOBAL_PLUS_REG                     (1 << 13)

// reg_100
#define HPCMU_RESERVE_0(n)                                    (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_RESERVE_0_MASK                                  (0xFFFFFFFF << 0)
#define HPCMU_RESERVE_0_SHIFT                                 (0)

// reg_104
#define HPCMU_RESERVE_1(n)                                    (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_RESERVE_1_MASK                                  (0xFFFFFFFF << 0)
#define HPCMU_RESERVE_1_SHIFT                                 (0)

// reg_108
#define HPCMU_RESERVE_2(n)                                    (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_RESERVE_2_MASK                                  (0xFFFFFFFF << 0)
#define HPCMU_RESERVE_2_SHIFT                                 (0)

// reg_10c
#define HPCMU_RESERVE_3(n)                                    (((n) & 0xFFFFFFFF) << 0)
#define HPCMU_RESERVE_3_MASK                                  (0xFFFFFFFF << 0)
#define HPCMU_RESERVE_3_SHIFT                                 (0)

// reg_110
#define HPCMU_SYS2HP_DATA_IND                                 (1 << 0)
#define HPCMU_SYS2HP_DATA1_IND                                (1 << 1)
#define HPCMU_SYS2HP_DATA2_IND                                (1 << 2)
#define HPCMU_SYS2HP_DATA3_IND                                (1 << 3)
#define HPCMU_SYS2HP_DATA4_IND                                (1 << 4)
#define HPCMU_SYS2HP_DATA5_IND                                (1 << 5)
#define HPCMU_SYS2HP_DATA6_IND                                (1 << 6)
#define HPCMU_SYS2HP_DATA7_IND                                (1 << 7)
#define HPCMU_SYS2HP_DATA8_IND                                (1 << 8)
#define HPCMU_SYS2HP_DATA9_IND                                (1 << 9)
#define HPCMU_SYS2HP_DATA10_IND                               (1 << 10)
#define HPCMU_SYS2HP_DATA11_IND                               (1 << 11)
#define HPCMU_SYS2HP_DATA12_IND                               (1 << 12)
#define HPCMU_SYS2HP_DATA13_IND                               (1 << 13)
#define HPCMU_SYS2HP_DATA14_IND                               (1 << 14)
#define HPCMU_SYS2HP_DATA15_IND                               (1 << 15)
#define HPCMU_HP2SYS_DATA_DONE                                (1 << 16)
#define HPCMU_HP2SYS_DATA1_DONE                               (1 << 17)
#define HPCMU_HP2SYS_DATA2_DONE                               (1 << 18)
#define HPCMU_HP2SYS_DATA3_DONE                               (1 << 19)
#define HPCMU_HP2SYS_DATA4_DONE                               (1 << 20)
#define HPCMU_HP2SYS_DATA5_DONE                               (1 << 21)
#define HPCMU_HP2SYS_DATA6_DONE                               (1 << 22)
#define HPCMU_HP2SYS_DATA7_DONE                               (1 << 23)
#define HPCMU_HP2SYS_DATA8_DONE                               (1 << 24)
#define HPCMU_HP2SYS_DATA9_DONE                               (1 << 25)
#define HPCMU_HP2SYS_DATA10_DONE                              (1 << 26)
#define HPCMU_HP2SYS_DATA11_DONE                              (1 << 27)
#define HPCMU_HP2SYS_DATA12_DONE                              (1 << 28)
#define HPCMU_HP2SYS_DATA13_DONE                              (1 << 29)
#define HPCMU_HP2SYS_DATA14_DONE                              (1 << 30)
#define HPCMU_HP2SYS_DATA15_DONE                              (1 << 31)

// reg_114
#define HPCMU_SYS2HP_DATA_DONE_SET                            (1 << 0)
#define HPCMU_SYS2HP_DATA1_DONE_SET                           (1 << 1)
#define HPCMU_SYS2HP_DATA2_DONE_SET                           (1 << 2)
#define HPCMU_SYS2HP_DATA3_DONE_SET                           (1 << 3)
#define HPCMU_SYS2HP_DATA4_DONE_SET                           (1 << 4)
#define HPCMU_SYS2HP_DATA5_DONE_SET                           (1 << 5)
#define HPCMU_SYS2HP_DATA6_DONE_SET                           (1 << 6)
#define HPCMU_SYS2HP_DATA7_DONE_SET                           (1 << 7)
#define HPCMU_SYS2HP_DATA8_DONE_SET                           (1 << 8)
#define HPCMU_SYS2HP_DATA9_DONE_SET                           (1 << 9)
#define HPCMU_SYS2HP_DATA10_DONE_SET                          (1 << 10)
#define HPCMU_SYS2HP_DATA11_DONE_SET                          (1 << 11)
#define HPCMU_SYS2HP_DATA12_DONE_SET                          (1 << 12)
#define HPCMU_SYS2HP_DATA13_DONE_SET                          (1 << 13)
#define HPCMU_SYS2HP_DATA14_DONE_SET                          (1 << 14)
#define HPCMU_SYS2HP_DATA15_DONE_SET                          (1 << 15)
#define HPCMU_HP2SYS_DATA_IND_SET                             (1 << 16)
#define HPCMU_HP2SYS_DATA1_IND_SET                            (1 << 17)
#define HPCMU_HP2SYS_DATA2_IND_SET                            (1 << 18)
#define HPCMU_HP2SYS_DATA3_IND_SET                            (1 << 19)
#define HPCMU_HP2SYS_DATA4_IND_SET                            (1 << 20)
#define HPCMU_HP2SYS_DATA5_IND_SET                            (1 << 21)
#define HPCMU_HP2SYS_DATA6_IND_SET                            (1 << 22)
#define HPCMU_HP2SYS_DATA7_IND_SET                            (1 << 23)
#define HPCMU_HP2SYS_DATA8_IND_SET                            (1 << 24)
#define HPCMU_HP2SYS_DATA9_IND_SET                            (1 << 25)
#define HPCMU_HP2SYS_DATA10_IND_SET                           (1 << 26)
#define HPCMU_HP2SYS_DATA11_IND_SET                           (1 << 27)
#define HPCMU_HP2SYS_DATA12_IND_SET                           (1 << 28)
#define HPCMU_HP2SYS_DATA13_IND_SET                           (1 << 29)
#define HPCMU_HP2SYS_DATA14_IND_SET                           (1 << 30)
#define HPCMU_HP2SYS_DATA15_IND_SET                           (1 << 31)

// reg_118
#define HPCMU_SYS2HP_DATA_DONE_CLR                            (1 << 0)
#define HPCMU_SYS2HP_DATA1_DONE_CLR                           (1 << 1)
#define HPCMU_SYS2HP_DATA2_DONE_CLR                           (1 << 2)
#define HPCMU_SYS2HP_DATA3_DONE_CLR                           (1 << 3)
#define HPCMU_SYS2HP_DATA4_DONE_CLR                           (1 << 4)
#define HPCMU_SYS2HP_DATA5_DONE_CLR                           (1 << 5)
#define HPCMU_SYS2HP_DATA6_DONE_CLR                           (1 << 6)
#define HPCMU_SYS2HP_DATA7_DONE_CLR                           (1 << 7)
#define HPCMU_SYS2HP_DATA8_DONE_CLR                           (1 << 8)
#define HPCMU_SYS2HP_DATA9_DONE_CLR                           (1 << 9)
#define HPCMU_SYS2HP_DATA10_DONE_CLR                          (1 << 10)
#define HPCMU_SYS2HP_DATA11_DONE_CLR                          (1 << 11)
#define HPCMU_SYS2HP_DATA12_DONE_CLR                          (1 << 12)
#define HPCMU_SYS2HP_DATA13_DONE_CLR                          (1 << 13)
#define HPCMU_SYS2HP_DATA14_DONE_CLR                          (1 << 14)
#define HPCMU_SYS2HP_DATA15_DONE_CLR                          (1 << 15)
#define HPCMU_HP2SYS_DATA_IND_CLR                             (1 << 16)
#define HPCMU_HP2SYS_DATA1_IND_CLR                            (1 << 17)
#define HPCMU_HP2SYS_DATA2_IND_CLR                            (1 << 18)
#define HPCMU_HP2SYS_DATA3_IND_CLR                            (1 << 19)
#define HPCMU_HP2SYS_DATA4_IND_CLR                            (1 << 20)
#define HPCMU_HP2SYS_DATA5_IND_CLR                            (1 << 21)
#define HPCMU_HP2SYS_DATA6_IND_CLR                            (1 << 22)
#define HPCMU_HP2SYS_DATA7_IND_CLR                            (1 << 23)
#define HPCMU_HP2SYS_DATA8_IND_CLR                            (1 << 24)
#define HPCMU_HP2SYS_DATA9_IND_CLR                            (1 << 25)
#define HPCMU_HP2SYS_DATA10_IND_CLR                           (1 << 26)
#define HPCMU_HP2SYS_DATA11_IND_CLR                           (1 << 27)
#define HPCMU_HP2SYS_DATA12_IND_CLR                           (1 << 28)
#define HPCMU_HP2SYS_DATA13_IND_CLR                           (1 << 29)
#define HPCMU_HP2SYS_DATA14_IND_CLR                           (1 << 30)
#define HPCMU_HP2SYS_DATA15_IND_CLR                           (1 << 31)

// HP System Clocks:
#define HP_CLK_DSP                                       (1 << 0)
#define HP_CLK_M55_CORE0                                       (1 << 1)
#define HP_CLK_M55_CORE0_DBG                                       (1 << 2)
#define HP_CLK_BECO_CORE0                                       (1 << 3)
#define HP_CLK_M55_CORE1                                       (1 << 4)
#define HP_CLK_M55_CORE1_DBG                                   (1 << 5)
#define HP_CLK_BECO_CORE1                                      (1 << 6)
#define HP_CLK_U550                                      (1 << 7)
#define HP_CLK_U551                                       (1 << 8)
#define HP_CLK_CVA                                       (1 << 9)
#define HP_CLK_AHB                                      (1 << 10)

#endif
