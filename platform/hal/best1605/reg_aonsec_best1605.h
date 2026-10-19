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
#ifndef __REG_AONSEC_BEST1605_H__
#define __REG_AONSEC_BEST1605_H__

#include "plat_types.h"

struct AONSEC_T {
    __IO uint32_t NONSEC_I2C;           // 0x00
    __IO uint32_t NONSEC_PROT;          // 0x04
    __IO uint32_t NONSEC_BYPASS_PROT;   // 0x08
    __IO uint32_t SEC2NSEC_PROT;        // 0x0C
    __IO uint32_t SEC_BOOT_ACC;         // 0x10
    __IO uint32_t CORE_VTOR;            // 0x14
    __IO uint32_t NONSEC_APB0;          // 0x18
    __IO uint32_t NONSEC_BYPASS_APB0;   // 0x1C
    __IO uint32_t SEC2NSEC_APB0;        // 0x20
    __IO uint32_t NONSEC_AHB1;          // 0x24
    __IO uint32_t NONSEC_BYPASS_AHB1;   // 0x28
    __IO uint32_t SEC2NSEC_AHB1;        // 0x2C
    __IO uint32_t NONSEC_AHB2;          // 0x30
    __IO uint32_t NONSEC_BYPASS_AHB2;   // 0x34
    __IO uint32_t SEC2NSEC_AHB2;        // 0x38
    __IO uint32_t NONSEC_SEC_ENG;       // 0x3C
    __IO uint32_t NONSEC_DMA;           // 0x40
    __IO uint32_t RESERVED_044;         // 0x44
    __IO uint32_t RESERVED_048;         // 0x48
    __IO uint32_t IDAU_CAL_ADDR;        // 0x4C
    __IO uint32_t IDAU_EN;              // 0x50
};

// reg_00
#define AON_SEC_CFG_NONSEC_I2C_SLV                          (1 << 0)
#define AON_SEC_CFG_NONSEC_BTC                              (1 << 1)
#define AON_SEC_CFG_NONSEC_BTH                              (1 << 2)
#define AON_SEC_CFG_NONSEC_APB_PROT                         (1 << 3)
#define AON_SEC_M55_CFG_NONSEC_BYPASS                       (1 << 4)
#define AON_SEC_M55_CFG_SEC2NSEC                            (1 << 5)
#define AON_SEC_U55_SEC_PORPL                               (1 << 6)
#define AON_SEC_U55_SEC_PORSL                               (1 << 7)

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
#define AON_SEC_SECURE_BOOT_I2C_REG                         (1 << 1)
#define AON_SEC_SECURE_BOOT_I2C_DR                          (1 << 2)
#define AON_SEC_SECURE_BOOT_BTH_SPISLV                      (1 << 3)
#define AON_SEC_SECURE_BOOT_SYS_SPISLV                      (1 << 4)
#define AON_SEC_SYS_SECURE_DUMP                             (1 << 5)

// reg_14
#define AON_SEC_VTOR_CORE_SYS(n)                            (((n) & 0x1FFFFFF) << 7)
#define AON_SEC_VTOR_CORE_SYS_MASK                          (0x1FFFFFF << 7)
#define AON_SEC_VTOR_CORE_SYS_SHIFT                         (7)

// reg_18
#define AON_SEC_SYS_CFG_NONSEC_APB0(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_APB0_MASK                    (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_APB0_SHIFT                   (0)

// reg_1c
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_APB0(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_APB0_MASK             (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_APB0_SHIFT            (0)

// reg_20
#define AON_SEC_SYS_CFG_SEC2NSEC_APB0(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_APB0_MASK                  (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_APB0_SHIFT                 (0)

// reg_24
#define AON_SEC_SYS_CFG_NONSEC_AHB1(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_AHB1_MASK                    (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_AHB1_SHIFT                   (0)

// reg_28
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB1(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB1_MASK             (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB1_SHIFT            (0)

// reg_2c
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB1(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB1_MASK                  (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB1_SHIFT                 (0)

// reg_30
#define AON_SEC_SYS_CFG_NONSEC_AHB2(n)                      (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_AHB2_MASK                    (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_AHB2_SHIFT                   (0)

// reg_34
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB2(n)               (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB2_MASK             (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB2_SHIFT            (0)

// reg_38
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB2(n)                    (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB2_MASK                  (0xFFFFFFFF << 0)
#define AON_SEC_SYS_CFG_SEC2NSEC_AHB2_SHIFT                 (0)

// reg_3c
#define AON_SEC_SYS_CFG_NONSEC_BCM                          (1 << 0)
#define AON_SEC_SYS_CFG_NONSEC_USB                          (1 << 1)
#define AON_SEC_SYS_CFG_NONSEC_BTH_FLS                      (1 << 2)

// reg_40
#define AON_SEC_SYS_HNONSEC_BTH_H2X                         (1 << 0)
#define AON_SEC_SYS_HNONSEC_BTC_H2X                         (1 << 1)
#define AON_SEC_SYS_ANONSEC_DSP_M                           (1 << 2)
#define AON_SEC_SYS_ANONSEC_DISPLAY_M                       (1 << 3)
#define AON_SEC_SYS_ANONSEC_DMA2D_M                         (1 << 4)
#define AON_SEC_SYS_ANONSEC_GPU_M                           (1 << 5)
#define AON_SEC_SYS_HNONSEC_HDMA0_M                         (1 << 6)
#define AON_SEC_SYS_HNONSEC_HDMA1_M                         (1 << 7)
#define AON_SEC_SYS_HNONSEC_SES_H2X                         (1 << 8)
#define AON_SEC_SYS_HNONSEC_CAMERA_M                        (1 << 9)
#define AON_SEC_SYS_HNONSEC_I3C_M                           (1 << 10)
#define AON_SEC_SYS_HNONSEC_SPI_SLV                         (1 << 11)
#define AON_SEC_SYS_CFG_WR_SEC_DMA(n)                       (((n) & 0x3) << 12)
#define AON_SEC_SYS_CFG_WR_SEC_DMA_MASK                     (0x3 << 12)
#define AON_SEC_SYS_CFG_WR_SEC_DMA_SHIFT                    (12)
#define AON_SEC_SYS_CFG_RD_SEC_DMA(n)                       (((n) & 0x3) << 14)
#define AON_SEC_SYS_CFG_RD_SEC_DMA_MASK                     (0x3 << 14)
#define AON_SEC_SYS_CFG_RD_SEC_DMA_SHIFT                    (14)

// reg_4c
#define AON_SEC_SYS_IDAU_CALL_ADDR(n)                       (((n) & 0xFFFFFFFF) << 0)
#define AON_SEC_SYS_IDAU_CALL_ADDR_MASK                     (0xFFFFFFFF << 0)
#define AON_SEC_SYS_IDAU_CALL_ADDR_SHIFT                    (0)

// reg_50
#define AON_SEC_SYS_IDAU_EN                                 (1 << 0)
#define AON_SEC_SYS_XDMA_GLOBAL_SECURE_ENABLE               (1 << 1)
#define AON_SEC_SYS_XDMA_CHL_SECURE(n)                      (((n) & 0xFFFF) << 2)
#define AON_SEC_SYS_XDMA_CHL_SECURE_MASK                    (0xFFFF << 2)
#define AON_SEC_SYS_XDMA_CHL_SECURE_SHIFT                   (2)

#endif

