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
#ifndef __HAL_DMACFG_SYS_CFG0_BEST1702_H__
#define __HAL_DMACFG_SYS_CFG0_BEST1702_H__
#include "plat_addr_map.h"

#define DMA0_PERIPH_NUM                         16
#define DMA0_CHAN_NUM                           6
#define DMA0_CHAN_START                         (0)

#ifdef DMA0_BASE

static const uint32_t dma0_fifo_addr[DMA0_PERIPH_NUM] = {
    UART1_BASE + 0x000,     // UART1 RX
    UART1_BASE + 0x000,     // UART1 TX
    CODEC_BASE + 0x71C,     // CODEC RX2
    0,                      // reserve
    CODEC_BASE + 0x740,     // CODEC RX3
    CODEC_BASE + 0x740,     // CODEC TX3
    0,                      // reserve
    0,                      // reserve
    0,                      // reserve
    0,                      // reserve
    0,                      // reserve
    0,                      // reserve
    0,                      // reserve
    0,                      // reserve
    0,                      // reserve
    0,                      // reserve
};
static const enum HAL_DMA_PERIPH_T dma0_fifo_periph[DMA0_PERIPH_NUM] = {
    HAL_GPDMA_UART1_RX,
    HAL_GPDMA_UART1_TX,
    HAL_AUDMA_CODEC_RX2,
    HAL_DMA_PERIPH_NULL,
    HAL_AUDMA_CODEC_RX3,
    HAL_AUDMA_CODEC_TX3,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
};

#endif
#endif
