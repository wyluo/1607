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
#ifndef __HAL_DMACFG_SYS_CFG0_BEST1700_H__
#define __HAL_DMACFG_SYS_CFG0_BEST1700_H__

#include "plat_addr_map.h"

#define DMA0_PERIPH_NUM                         16
#define DMA1_PERIPH_NUM                         16
#define DMA2_PERIPH_NUM                         16

#ifdef BTH_AS_MAIN_MCU
#define DMA0_CHAN_NUM                           5
#else
#define DMA0_CHAN_NUM                           6
#endif

#define DMA0_CHAN_START                         (0)
#define DMA1_CHAN_START                         (0)
#define DMA2_CHAN_START                         (0)

#ifdef DMA0_BASE
static const uint32_t dma0_fifo_addr[DMA0_PERIPH_NUM] = {
    CODEC_BASE + 0x740,     // CODEC TX3
    CODEC_BASE + 0x71C,     // CODEC RX2
    BTPCM_BASE + 0x1C0,     // BTPCM RX
    BTPCM_BASE + 0x1C8,     // BTPCM TX
    I2C2_BASE + 0x010,      // I2C2 RX
    I2C2_BASE + 0x010,      // I2C2 TX
    I2C3_BASE + 0x010,      // I2C3 RX
    I2C3_BASE + 0x010,      // I2C3 TX
    I2C4_BASE + 0x010,      // I2C4 RX
    I2C4_BASE + 0x010,      // I2C4 TX
    UART2_BASE + 0x000,     // UART2 RX
    UART2_BASE + 0x000,     // UART2 TX
#ifdef FLASH2_CTRL_BASE
    FLASH2_CTRL_BASE + 0x08, // FLASH
#else
    0,
#endif
    CODEC_BASE + 0x740,     // CODEC RX3
    CODEC_BASE + 0x01C,     // CODEC TX
    CODEC_BASE + 0x01C,     // CODEC RX
};

static const enum HAL_DMA_PERIPH_T dma0_fifo_periph[DMA0_PERIPH_NUM] = {
    HAL_AUDMA_CODEC_TX3,
    HAL_AUDMA_CODEC_RX2,
    HAL_AUDMA_BTPCM_RX,
    HAL_AUDMA_BTPCM_TX,
    HAL_GPDMA_I2C2_RX,
    HAL_GPDMA_I2C2_TX,
    HAL_GPDMA_I2C3_RX,
    HAL_GPDMA_I2C3_TX,
    HAL_GPDMA_I2C4_RX,
    HAL_GPDMA_I2C4_TX,
    HAL_GPDMA_UART2_RX,
    HAL_GPDMA_UART2_TX,
#ifdef FLASH2_CTRL_BASE
    HAL_GPDMA_FLASH2,
#else
    HAL_DMA_PERIPH_NULL,
#endif
    HAL_AUDMA_CODEC_RX3,
    HAL_AUDMA_CODEC_TX,
    HAL_AUDMA_CODEC_RX,
};
#endif

#endif
