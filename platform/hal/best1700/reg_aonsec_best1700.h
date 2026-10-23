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
#ifndef __REG_AONSEC_BEST1700_H__
#define __REG_AONSEC_BEST1700_H__

#include "plat_types.h"

struct AONSEC_T {
    __IO uint32_t NONSEC_I2C;           // 0x00
    __IO uint32_t NONSEC_PROT;          // 0x04
    __IO uint32_t NONSEC_BYPASS_PROT;   // 0x08
    __IO uint32_t SEC2NSEC_PROT;        // 0x0C
    __IO uint32_t SEC_BOOT_ACC;         // 0x10
    __IO uint32_t CORE_VTOR;            // 0x14
    __IO uint32_t CORE1_VTOR;           // 0x18
    __IO uint32_t RESERVED_01C;         // 0x1C
    __IO uint32_t NONSEC_APB0;          // 0x20
    __IO uint32_t NONSEC_BYPASS_APB0;   // 0x24
    __IO uint32_t SEC2NSEC_APB0;        // 0x28
    __IO uint32_t NONSEC_AHB1;          // 0x2C
    __IO uint32_t NONSEC_BYPASS_AHB1;   // 0x30
    __IO uint32_t SEC2NSEC_AHB1;        // 0x34
    __IO uint32_t NONSEC_AHB2;          // 0x38
    __IO uint32_t NONSEC_BYPASS_AHB2;   // 0x3C
    __IO uint32_t SEC2NSEC_AHB2;        // 0x40
    __IO uint32_t NONSEC_SEC_ENG;       // 0x44
    __IO uint32_t NONSEC_DMA;           // 0x48
    __IO uint32_t PPC_IRQ;              // 0x4C
    __IO uint32_t SPY_IRQ;              // 0x50
    __IO uint32_t IDAU_CAL_ADDR;        // 0x54
    __IO uint32_t IDAU_EN;              // 0x58
    __IO uint32_t RESERVED_05C;         // 0x5C
    __IO uint32_t BTH_NONSEC_APB0;      // 0x60
    __IO uint32_t BTH_NONSEC_BYPASS_APB0; // 0x64
    __IO uint32_t BTH_SEC2NSEC_APB0;    // 0x68
    __IO uint32_t BTH_NONSEC_AHB1;      // 0x6C
    __IO uint32_t BTH_NONSEC_BYPASS_AHB1; // 0x70
    __IO uint32_t BTH_SEC2NSEC_AHB1;    // 0x74
    __IO uint32_t BTH_NONSEC_DMA;       // 0x78
    __IO uint32_t BTH_IDAU_CAL_ADDR;    // 0x7C
    __IO uint32_t BTH_IDAU_EN;          // 0x80
    __IO uint32_t BTH_CORE_VTOR;        // 0x84
    __IO uint32_t BTH_CORE1_VTOR;       // 0x88
    __IO uint32_t BTH_MPC_IRQ;          // 0x8C
    __IO uint32_t CORE_VTOR_SEL;        // 0x90
    __IO uint32_t PPC_EN;               // 0x94
    __IO uint32_t SECURE_DUMP;          // 0x98
    __IO uint32_t NONSEC_AHB3;          // 0x9C
    __IO uint32_t NONSEC_BYPASS_AHB3;   // 0xA0
    __IO uint32_t SEC2NSEC_AHB3;        // 0xA4
    __IO uint32_t AON_SRAM_CFG;         // 0xA8
};

// reg_00
#define AON_SEC_CFG_NONSEC_I2C_SLV                          (1 << 0)
#define AON_SEC_CFG_NONSEC_WF                               (1 << 1)
#define AON_SEC_CFG_NONSEC_BTH                              (1 << 2)
#define AON_SEC_CFG_NONSEC_BTC                              (1 << 3)
#define AON_SEC_CFG_NONSEC_SYS                              (1 << 4)
#define AON_SEC_SEL_NONSEC_SYS_DR                           (1 << 5)
#define AON_SEC_SEL_NONSEC_BTH_DR                           (1 << 6)
#define AON_SEC_CFG_NONSEC_BYPASS_PROT_M55TCM               (1 << 7)
#define AON_SEC_CFG_SEC2NSEC_PROT_M55TCM                    (1 << 8)
#define AON_SEC_SYS_CFG_PPROT_BYPASS                        (1 << 9)
#define AON_SEC_BTH_CFG_PPROT_BYPASS                        (1 << 10)

// reg_04
#define AON_SEC_CFG_NONSEC_PROT_APB0(n)                     (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_CFG_NONSEC_PROT_APB0_MASK                   (0xFFFFFFFF << 0)
#define AON_SEC_CFG_NONSEC_PROT_APB0_SHIFT                  (0)

// reg_08
#define AON_SEC_CFG_NONSEC_BYPASS_PROT_APB0(n)              (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_CFG_NONSEC_BYPASS_PROT_APB0_MASK            (0xFFFFFFFF << 0)
#define AON_SEC_CFG_NONSEC_BYPASS_PROT_APB0_SHIFT           (0)

// reg_0c
#define AON_SEC_CFG_SEC2NSEC_PROT_APB0(n)                   (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_CFG_SEC2NSEC_PROT_APB0_MASK                 (0xFFFFFFFF << 0)
#define AON_SEC_CFG_SEC2NSEC_PROT_APB0_SHIFT                (0)

// reg_10
#define AON_SEC_SECURE_BOOT_JTAG                            (1 << 0)
#define AON_SEC_SECURE_BOOT_I2C                             (1 << 1)
#define AON_SEC_SECURE_BOOT_SPISLV                          (1 << 2)
#define AON_SEC_CFG_NONSEC_APB_PROT                         (1 << 3)
#define AON_SEC_SECURE_BOOT_I2C_DR                          (1 << 4)
#define AON_SEC_CFG_NONSEC_APB_PROT_PSC                     (1 << 5)
#define AON_SEC_CFG_NONSEC_APB_PROT_EFUSE                   (1 << 6)

// reg_14
#define AON_SEC_VTOR_CORE_SYS(n)                            (((n) & 0x1FFFFFF) << 7)
#define AON_SEC_VTOR_CORE_SYS_MASK                          (0x1FFFFFF << 7)
#define AON_SEC_VTOR_CORE_SYS_SHIFT                         (7)

// reg_18
#define AON_SEC_VTOR_CORE1_SYS(n)                           (((n) & 0x1FFFFFF) << 7)
#define AON_SEC_VTOR_CORE1_SYS_MASK                         (0x1FFFFFF << 7)
#define AON_SEC_VTOR_CORE1_SYS_SHIFT                        (7)

// reg_20
#define AON_SEC_SYS_CFG_NONSEC_APB0(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_APB0_MASK                    (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_APB0_SHIFT                   (0)

// reg_24
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_APB0(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_APB0_MASK             (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_APB0_SHIFT            (0)

// reg_28
#define AON_SEC_SYS_CFG_SEC2NSEC_APB0(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_APB0_MASK                  (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_APB0_SHIFT                 (0)

// reg_2c
#define AON_SEC_SYS_CFG_NONSEC_AHB1(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_AHB1_MASK                    (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_AHB1_SHIFT                   (0)

// reg_30
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB1(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB1_MASK             (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB1_SHIFT            (0)

// reg_34
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB1(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB1_MASK                  (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB1_SHIFT                 (0)

// reg_38
#define AON_SEC_SYS_CFG_NONSEC_AHB2(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_AHB2_MASK                    (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_AHB2_SHIFT                   (0)

// reg_3c
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB2(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB2_MASK             (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB2_SHIFT            (0)

// reg_40
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB2(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB2_MASK                  (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB2_SHIFT                 (0)

// reg_44
#define AON_SEC_SYS_CFG_NONSEC_BCM                          (1 << 0)
#define AON_SEC_SYS_CFG_NONSEC_USB                          (1 << 1)
#define AON_SEC_SYS_CFG_NONSEC_EMMC                         (1 << 2)
#define AON_SEC_SYS_CFG_NONSEC_BTH_FLS                      (1 << 3)

// reg_48
#define AON_SEC_SYS_HNONSEC_BTH_H2X                         (1 << 0)
#define AON_SEC_SYS_HNONSEC_BTC_H2X                         (1 << 1)
#define AON_SEC_SYS_ANONSEC_DSP_C0_M                        (1 << 2)
#define AON_SEC_SYS_ANONSEC_DSP_C1_M                        (1 << 3)
#define AON_SEC_SYS_ANONSEC_DISPLAY_M                       (1 << 4)
#define AON_SEC_SYS_ANONSEC_DMA2D_M                         (1 << 5)
#define AON_SEC_SYS_ANONSEC_GPU_M                           (1 << 6)
#define AON_SEC_SYS_HNONSEC_HDMA0_M                         (1 << 7)
#define AON_SEC_SYS_HNONSEC_HDMA1_M                         (1 << 8)
#define AON_SEC_SYS_HNONSEC_HDMA2_M                         (1 << 9)
#define AON_SEC_SYS_HNONSEC_HDMA3_M                         (1 << 10)
#define AON_SEC_SYS_HNONSEC_WF_H2X                          (1 << 11)
#define AON_SEC_SYS_HNONSEC_SPI_SLV                         (1 << 12)
#define AON_SEC_SYS_HNONSEC_CRC                             (1 << 13)
#define AON_SEC_SYS_ANONSEC_CSI_M                           (1 << 14)
#define AON_SEC_SYS_ANONSEC_NPU_M                           (1 << 15)
#define AON_SEC_SYS_ANONSEC_WFDMA_M                         (1 << 16)
#define AON_SEC_SYS_ANONSEC_WFDUMP_M                        (1 << 17)
#define AON_SEC_SYS_ANONSEC_PNG_M                           (1 << 18)
#define AON_SEC_SYS_HNONSEC_I3C_M                           (1 << 19)
#define AON_SEC_SYS_ANONSEC_CORE0                           (1 << 20)
#define AON_SEC_SYS_ANONSEC_CORE1                           (1 << 21)
#define AON_SEC_SYS_CFG_WR_SEC_DMA(n)                       (((n) & 0x3) << 22)
#define AON_SEC_SYS_CFG_WR_SEC_DMA_MASK                     (0x3 << 22)
#define AON_SEC_SYS_CFG_WR_SEC_DMA_SHIFT                    (22)
#define AON_SEC_SYS_CFG_RD_SEC_DMA(n)                       (((n) & 0x3) << 24)
#define AON_SEC_SYS_CFG_RD_SEC_DMA_MASK                     (0x3 << 24)
#define AON_SEC_SYS_CFG_RD_SEC_DMA_SHIFT                    (24)

// reg_4c
#define AON_SEC_SYS_PPC_IRQ_BTH_X2H                         (1 << 0)
#define AON_SEC_SYS_PPC_IRQ_BTC_X2H                         (1 << 1)
#define AON_SEC_SYS_PPC_IRQ_WF_X2H                          (1 << 2)
#define AON_SEC_SYS_PPC_IRQ_CODEC                           (1 << 3)
#define AON_SEC_SYS_PPC_IRQ_DMA_S                           (1 << 4)
#define AON_SEC_SYS_PPC_IRQ_DSP_C0_S                        (1 << 5)
#define AON_SEC_SYS_PPC_IRQ_DSP_C1_S                        (1 << 6)
#define AON_SEC_SYS_PPC_IRQ_M55_C0_S                        (1 << 7)
#define AON_SEC_SYS_PPC_IRQ_M55_C1_S                        (1 << 8)
#define AON_SEC_SYS_MPC_IRQ_FLASH                           (1 << 9)
#define AON_SEC_SYS_MPC_IRQ_PSRAM0                          (1 << 10)
#define AON_SEC_SYS_MPC_IRQ_SRAM0                           (1 << 11)
#define AON_SEC_SYS_MPC_IRQ_SRAM1                           (1 << 12)
#define AON_SEC_SYS_MPC_IRQ_SRAM2                           (1 << 13)
#define AON_SEC_SYS_MPC_IRQ_SRAM3                           (1 << 14)
#define AON_SEC_SYS_MPC_IRQ_SRAM4                           (1 << 15)
#define AON_SEC_SYS_MPC_IRQ_SRAM5                           (1 << 16)
#define AON_SEC_SYS_MPC_IRQ_SRAM6                           (1 << 17)
#define AON_SEC_SYS_MPC_IRQ_PSRAM1                          (1 << 18)
#define AON_SEC_SYS_MPC_IRQ_SRAM7                           (1 << 19)

// reg_50
#define AON_SEC_SYS_SPY_IRQ_BTH_X2H                         (1 << 0)
#define AON_SEC_SYS_SPY_IRQ_BTC_X2H                         (1 << 1)
#define AON_SEC_SYS_SPY_IRQ_WF_X2H                          (1 << 2)
#define AON_SEC_SYS_SPY_IRQ_CODEC                           (1 << 3)
#define AON_SEC_SYS_SPY_IRQ_DMA_S                           (1 << 4)
#define AON_SEC_SYS_SPY_IRQ_DSP_C0_S                        (1 << 5)
#define AON_SEC_SYS_SPY_IRQ_DSP_C1_S                        (1 << 6)
#define AON_SEC_SYS_SPY_IRQ_M55_C0_S                        (1 << 7)
#define AON_SEC_SYS_SPY_IRQ_M55_C1_S                        (1 << 8)
#define AON_SEC_SYS_SPY_IRQ_FLASH                           (1 << 9)
#define AON_SEC_SYS_SPY_IRQ_PSRAM0                          (1 << 10)
#define AON_SEC_SYS_SPY_IRQ_SRAM0                           (1 << 11)
#define AON_SEC_SYS_SPY_IRQ_SRAM1                           (1 << 12)
#define AON_SEC_SYS_SPY_IRQ_SRAM2                           (1 << 13)
#define AON_SEC_SYS_SPY_IRQ_SRAM3                           (1 << 14)
#define AON_SEC_SYS_SPY_IRQ_SRAM4                           (1 << 15)
#define AON_SEC_SYS_SPY_IRQ_SRAM5                           (1 << 16)
#define AON_SEC_SYS_SPY_IRQ_SRAM6                           (1 << 17)
#define AON_SEC_SYS_SPY_IRQ_PSRAM1                          (1 << 18)
#define AON_SEC_SYS_SPY_IRQ_SRAM7                           (1 << 19)

// reg_54
#define AON_SEC_SYS_IDAU_CALL_ADDR(n)                       (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_IDAU_CALL_ADDR_MASK                     (0xFFFFFFFF << 0)
#define AON_SEC_SYS_IDAU_CALL_ADDR_SHIFT                    (0)

// reg_58
#define AON_SEC_SYS_IDAU_EN_CORE0                           (1 << 0)
#define AON_SEC_SYS_IDAU_EN_CORE1                           (1 << 1)
#define AON_SEC_SYS_IDAU_CALL_EN                            (1 << 2)
#define AON_SEC_SYS_DBGEN_CORE0                             (1 << 3)
#define AON_SEC_SYS_SPIDEN_CORE0                            (1 << 4)
#define AON_SEC_SYS_NIDEN_CORE0                             (1 << 5)
#define AON_SEC_SYS_SPNIDEN_CORE0                           (1 << 6)
#define AON_SEC_SYS_DAPEN_CORE0                             (1 << 7)
#define AON_SEC_SYS_DBGEN_CORE1                             (1 << 8)
#define AON_SEC_SYS_SPIDEN_CORE1                            (1 << 9)
#define AON_SEC_SYS_NIDEN_CORE1                             (1 << 10)
#define AON_SEC_SYS_SPNIDEN_CORE1                           (1 << 11)
#define AON_SEC_SYS_DAPEN_CORE1                             (1 << 12)
#define AON_SEC_XDMA_GLOBAL_SECURE_ENABLE                   (1 << 13)
#define AON_SEC_XDMA_CHL_SECURE(n)                          (((n) & 0xFFFF) << 14)
#define AON_SEC_XDMA_CHL_SECURE_MASK                        (0xFFFF << 14)
#define AON_SEC_XDMA_CHL_SECURE_SHIFT                       (14)

// reg_60
#define AON_SEC_BTH_CFG_NONSEC_APB0(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_BTH_CFG_NONSEC_APB0_MASK                    (0xFFFFFFFF << 0)
#define AON_SEC_BTH_CFG_NONSEC_APB0_SHIFT                   (0)

// reg_64
#define AON_SEC_BTH_CFG_NONSEC_BYPASS_APB0(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_BTH_CFG_NONSEC_BYPASS_APB0_MASK             (0xFFFFFFFF << 0)
#define AON_SEC_BTH_CFG_NONSEC_BYPASS_APB0_SHIFT            (0)

// reg_68
#define AON_SEC_BTH_CFG_SEC2NSEC_APB0(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_BTH_CFG_SEC2NSEC_APB0_MASK                  (0xFFFFFFFF << 0)
#define AON_SEC_BTH_CFG_SEC2NSEC_APB0_SHIFT                 (0)

// reg_6c
#define AON_SEC_BTH_CFG_NONSEC_AHB1(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_BTH_CFG_NONSEC_AHB1_MASK                    (0xFFFFFFFF << 0)
#define AON_SEC_BTH_CFG_NONSEC_AHB1_SHIFT                   (0)

// reg_70
#define AON_SEC_BTH_CFG_NONSEC_BYPASS_AHB1(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_BTH_CFG_NONSEC_BYPASS_AHB1_MASK             (0xFFFFFFFF << 0)
#define AON_SEC_BTH_CFG_NONSEC_BYPASS_AHB1_SHIFT            (0)

// reg_74
#define AON_SEC_BTH_CFG_SEC2NSEC_AHB1(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_BTH_CFG_SEC2NSEC_AHB1_MASK                  (0xFFFFFFFF << 0)
#define AON_SEC_BTH_CFG_SEC2NSEC_AHB1_SHIFT                 (0)

// reg_78
#define AON_SEC_BTH_CFG_NONSEC_ADMA                         (1 << 0)
#define AON_SEC_BTH_CFG_NONSEC_GDMA                         (1 << 1)
#define AON_SEC_BTH_CFG_NONSEC_SES_ENG0                     (1 << 2)
#define AON_SEC_BTH_CFG_NONSEC_SES_ENG1                     (1 << 3)
#define AON_SEC_BTH_CFG_NONSEC_SES_ENG2                     (1 << 4)
#define AON_SEC_BTH_CFG_NONSEC_SES_ENG3                     (1 << 5)
#define AON_SEC_BTH_CFG_NONSEC_SPI_SLV                      (1 << 6)
#define AON_SEC_BTH_CFG_NONSEC_BT_TP_DUMP                   (1 << 7)
#define AON_SEC_BTH_CFG_NONSEC_BTC2BTH                      (1 << 8)
#define AON_SEC_BTH_CFG_NONSEC_WF2BTH                       (1 << 9)
#define AON_SEC_BTH_CFG_NONSEC_AON2BTH                      (1 << 10)
#define AON_SEC_BTH_CFG_NONSEC_SYS2BTH                      (1 << 11)
#define AON_SEC_BTH_CFG_NONSEC_I3C                          (1 << 12)
#define AON_SEC_BTH_CFG_NONSEC_CORDIC                       (1 << 13)
#define AON_SEC_BTH_CFG_NONSEC_CORE0                        (1 << 14)
#define AON_SEC_BTH_CFG_NONSEC_CORE1                        (1 << 15)
#define AON_SEC_BTH_CFG_SECEXT_CORE0                        (1 << 16)
#define AON_SEC_BTH_CFG_SECEXT_CORE1                        (1 << 17)

// reg_7c
#define AON_SEC_BTH_IDAU_CALL_ADDR(n)                       (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_BTH_IDAU_CALL_ADDR_MASK                     (0xFFFFFFFF << 0)
#define AON_SEC_BTH_IDAU_CALL_ADDR_SHIFT                    (0)

// reg_80
#define AON_SEC_BTH_IDAU_EN_CORE0                           (1 << 0)
#define AON_SEC_BTH_IDAU_EN_CORE1                           (1 << 1)
#define AON_SEC_BTH_IDAU_CALL_EN                            (1 << 2)
#define AON_SEC_BTH_DBGEN_CORE0                             (1 << 3)
#define AON_SEC_BTH_SPIDEN_CORE0                            (1 << 4)
#define AON_SEC_BTH_NIDEN_CORE0                             (1 << 5)
#define AON_SEC_BTH_SPNIDEN_CORE0                           (1 << 6)
#define AON_SEC_BTH_DAPEN_CORE0                             (1 << 7)
#define AON_SEC_BTH_DBGEN_CORE1                             (1 << 8)
#define AON_SEC_BTH_SPIDEN_CORE1                            (1 << 9)
#define AON_SEC_BTH_NIDEN_CORE1                             (1 << 10)
#define AON_SEC_BTH_SPNIDEN_CORE1                           (1 << 11)
#define AON_SEC_BTH_DAPEN_CORE1                             (1 << 12)

// reg_84
#define AON_SEC_VTOR_CORE_BTH(n)                            (((n) & 0x1FFFFFF) << 7)
#define AON_SEC_VTOR_CORE_BTH_MASK                          (0x1FFFFFF << 7)
#define AON_SEC_VTOR_CORE_BTH_SHIFT                         (7)

// reg_88
#define AON_SEC_VTOR_CORE1_BTH(n)                           (((n) & 0x1FFFFFF) << 7)
#define AON_SEC_VTOR_CORE1_BTH_MASK                         (0x1FFFFFF << 7)
#define AON_SEC_VTOR_CORE1_BTH_SHIFT                        (7)

// reg_8c
#define AON_SEC_BTH_MPC_IRQ_SPINOR                          (1 << 0)
#define AON_SEC_BTH_MPC_IRQ_SPINOR1                         (1 << 1)
#define AON_SEC_BTH_MPC_IRQ_SRAM0                           (1 << 2)
#define AON_SEC_BTH_MPC_IRQ_SRAM1                           (1 << 3)
#define AON_SEC_BTH_MPC_IRQ_SRAM2                           (1 << 4)
#define AON_SEC_BTH_MPC_IRQ_SRAM3                           (1 << 5)
#define AON_SEC_BTH_MPC_IRQ_SRAM4                           (1 << 6)
#define AON_SEC_BTH_MPC_IRQ_SRAM5                           (1 << 7)
#define AON_SEC_BTH_MPC_IRQ_SRAM6                           (1 << 8)
#define AON_SEC_BTH_MPC_IRQ_SRAM7                           (1 << 9)
#define AON_SEC_BTH_MPC_IRQ_SRAM8                           (1 << 10)
#define AON_SEC_BTH_SPY_IRQ_SPINOR                          (1 << 11)
#define AON_SEC_BTH_SPY_IRQ_SPINOR1                         (1 << 12)
#define AON_SEC_BTH_SPY_IRQ_SRAM0                           (1 << 13)
#define AON_SEC_BTH_SPY_IRQ_SRAM1                           (1 << 14)
#define AON_SEC_BTH_SPY_IRQ_SRAM2                           (1 << 15)
#define AON_SEC_BTH_SPY_IRQ_SRAM3                           (1 << 16)
#define AON_SEC_BTH_SPY_IRQ_SRAM4                           (1 << 17)
#define AON_SEC_BTH_SPY_IRQ_SRAM5                           (1 << 18)
#define AON_SEC_BTH_SPY_IRQ_SRAM6                           (1 << 19)
#define AON_SEC_BTH_SPY_IRQ_SRAM7                           (1 << 20)
#define AON_SEC_BTH_SPY_IRQ_SRAM8                           (1 << 21)

// reg_90
#define AON_SEC_SYS_CORE0_VTOR_SEL                          (1 << 0)
#define AON_SEC_SYS_CORE1_VTOR_SEL                          (1 << 1)
#define AON_SEC_BTH_CORE0_VTOR_SEL                          (1 << 2)
#define AON_SEC_BTH_CORE1_VTOR_SEL                          (1 << 3)
#define AON_SEC_SYS_CORE0_SEC_SEL                           (1 << 4)
#define AON_SEC_SYS_CORE1_SEC_SEL                           (1 << 5)
#define AON_SEC_BTH_CORE0_SEC_SEL                           (1 << 6)
#define AON_SEC_BTH_CORE1_SEC_SEL                           (1 << 7)

// reg_94
#define AON_SEC_SYS_PPC_BTH_EN                              (1 << 0)
#define AON_SEC_SYS_PPC_BTC_EN                              (1 << 1)
#define AON_SEC_SYS_PPC_WF_EN                               (1 << 2)
#define AON_SEC_SYS_PPC_CODEC_EN                            (1 << 3)
#define AON_SEC_SYS_PPC_DMA_EN                              (1 << 4)
#define AON_SEC_SYS_PPC_DSPC0_EN                            (1 << 5)
#define AON_SEC_SYS_PPC_DSPC1_EN                            (1 << 6)
#define AON_SEC_SYS_PPC_M55C0_EN                            (1 << 7)
#define AON_SEC_SYS_PPC_M55C1_EN                            (1 << 8)
#define AON_SEC_SYS_MPC_FLASH0_EN                           (1 << 9)
#define AON_SEC_SYS_MPC_FLASH1_EN                           (1 << 10)
#define AON_SEC_SYS_MPC_PSRAM0_EN                           (1 << 11)
#define AON_SEC_SYS_MPC_PSRAM1_EN                           (1 << 12)
#define AON_SEC_SYS_MPC_SRAM6_EN                            (1 << 13)
#define AON_SEC_SYS_MPC_SRAM7_EN                            (1 << 14)
#define AON_SEC_SYS_MPC_SRAM0_EN                            (1 << 15)
#define AON_SEC_SYS_MPC_SRAM1_EN                            (1 << 16)
#define AON_SEC_SYS_MPC_SRAM2_EN                            (1 << 17)
#define AON_SEC_SYS_MPC_SRAM3_EN                            (1 << 18)
#define AON_SEC_SYS_MPC_SRAM4_EN                            (1 << 19)
#define AON_SEC_SYS_MPC_SRAM5_EN                            (1 << 20)
#define AON_SEC_BTH_MPC_FLASH_EN                            (1 << 21)
#define AON_SEC_BTH_MPC_FLASH1_EN                           (1 << 22)
#define AON_SEC_BTH_MPC_SRAM0_EN                            (1 << 23)
#define AON_SEC_BTH_MPC_SRAM1_EN                            (1 << 24)
#define AON_SEC_BTH_MPC_SRAM2_EN                            (1 << 25)
#define AON_SEC_BTH_MPC_SRAM3_EN                            (1 << 26)
#define AON_SEC_BTH_MPC_SRAM4_EN                            (1 << 27)
#define AON_SEC_BTH_MPC_SRAM5_EN                            (1 << 28)
#define AON_SEC_BTH_MPC_SRAM6_EN                            (1 << 29)
#define AON_SEC_BTH_MPC_SRAM7_EN                            (1 << 30)
#define AON_SEC_BTH_MPC_SRAM8_EN                            (1 << 31)

// reg_98
#define AON_SEC_SYS_SECURE_DUMP                             (1 << 0)
#define AON_SEC_BTH_SECURE_DUMP                             (1 << 1)

// reg_9c
#define AON_SEC_SYS_CFG_NONSEC_AHB3(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_AHB3_MASK                    (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_AHB3_SHIFT                   (0)

// reg_a0
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB3(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB3_MASK             (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB3_SHIFT            (0)

// reg_a4
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB3(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB3_MASK                  (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB3_SHIFT                 (0)

// reg_a8
#define AON_SEC_CFG_AP_AON_SRAM                             (1 << 0)
#define AON_SEC_CFG_NONSEC_AON_SRAM                         (1 << 1)
#define AON_SEC_CFG_SEC_RESP_AON_SRAM                       (1 << 2)
#define AON_SEC_CFG_NONSEC_BYPASS_AON_SRAM                  (1 << 3)
#define AON_SEC_CFG_SEC2NSEC_AON_SRAM                       (1 << 4)
#define AON_SEC_PPC_IRQ_CLEAR_AON_SRAM                      (1 << 5)
#define AON_SEC_PPC_IRQ_ENABLE_AON_SRAM                     (1 << 6)
#define AON_SEC_PPC_IRQ_AON_SRAM                            (1 << 7)

#endif

