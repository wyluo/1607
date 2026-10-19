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
#ifndef __REG_SEC_BEST1605_H__
#define __REG_SEC_BEST1605_H__

#include "plat_types.h"

struct SEC_T {
    __IO uint32_t REG_000;
    __IO uint32_t REG_004;
    __IO uint32_t REG_008;
};

// reg_04
#define SEC_PPC_IRQ_BTH_X2H                                 (1 << 0)
#define SEC_PPC_IRQ_BTC_X2H                                 (1 << 1)
#define SEC_PPC_IRQ_SES_X2H                                 (1 << 2)
#define SEC_PPC_IRQ_M55_S                                   (1 << 3)
#define SEC_PPC_IRQ_CODEC                                   (1 << 4)
#define SEC_PPC_IRQ_DMA_S                                   (1 << 5)
#define SEC_PPC_IRQ_DSP_S                                   (1 << 6)
#define SEC_MPC_IRQ_FLASH                                   (1 << 7)
#define SEC_MPC_IRQ_PSRAM_S0                                (1 << 8)
#define SEC_MPC_IRQ_PSRAM_S1                                (1 << 9)
#define SEC_MPC_IRQ_SRAM0                                   (1 << 10)
#define SEC_MPC_IRQ_SRAM1                                   (1 << 11)
#define SEC_MPC_IRQ_SRAM2                                   (1 << 12)
#define SEC_MPC_IRQ_SRAM3                                   (1 << 13)
#define SEC_MPC_IRQ_PSRAM1_S0                               (1 << 14)
#define SEC_MPC_IRQ_PSRAM1_S1                               (1 << 15)

// reg_08
#define SEC_SPY_IRQ_BTH_X2H                                 (1 << 0)
#define SEC_SPY_IRQ_BTC_X2H                                 (1 << 1)
#define SEC_SPY_IRQ_SES_X2H                                 (1 << 2)
#define SEC_SPY_IRQ_M55_S                                   (1 << 3)
#define SEC_SPY_IRQ_CODEC                                   (1 << 4)
#define SEC_SPY_IRQ_DMA_S                                   (1 << 5)
#define SEC_SPY_IRQ_DSP_S                                   (1 << 6)
#define SEC_SPY_IRQ_FLASH                                   (1 << 7)
#define SEC_SPY_IRQ_PSRAM_S0                                (1 << 8)
#define SEC_SPY_IRQ_PSRAM_S1                                (1 << 9)
#define SEC_SPY_IRQ_SRAM0                                   (1 << 10)
#define SEC_SPY_IRQ_SRAM1                                   (1 << 11)
#define SEC_SPY_IRQ_SRAM2                                   (1 << 12)
#define SEC_SPY_IRQ_SRAM3                                   (1 << 13)
#define SEC_SPY_IRQ_PSRAM1_S0                               (1 << 14)
#define SEC_SPY_IRQ_PSRAM1_S1                               (1 << 15)

#endif

