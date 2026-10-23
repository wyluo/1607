/***************************************************************************
 *
 * Copyright 2020-2023 BES.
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
#ifndef __HAL_DMACFG_BTH_BEST1700_H__
#define __HAL_DMACFG_BTH_BEST1700_H__

#define DMA0_PERIPH_NUM                         16

#define DMA0_CHAN_NUM                           6

#define DMA0_CHAN_START                         (0)

static const uint32_t dma0_fifo_addr[DMA0_PERIPH_NUM] = {
    UART2_BASE + 0x000,     // UART2 RX
    UART2_BASE + 0x000,     // UART2 TX
    I2S1_BASE + 0x200,      // I2S1 RX
    I2S1_BASE + 0x240,      // I2S1 TX
    SPI_BASE + 0x008,       // SPI RX
    SPI_BASE + 0x008,       // SPI TX
    SPILCD_BASE + 0x008,    // SPILCD RX
    SPILCD_BASE + 0x008,    // SPILCD TX
    I2C0_BASE + 0x010,      // I2C0 RX
    I2C0_BASE + 0x010,      // I2C0 TX
    I2C1_BASE + 0x010,      // I2C1 RX
    I2C1_BASE + 0x010,      // I2C1 TX
    I2C2_BASE + 0x010,      // I2C2 RX
    I2C2_BASE + 0x010,      // I2C2 TX
    I2C3_BASE + 0x010,      // I2C3 RX
    I2C3_BASE + 0x010,      // I2C3 TX
};

static const enum HAL_DMA_PERIPH_T dma0_fifo_periph[DMA0_PERIPH_NUM] = {
    HAL_GPDMA_UART2_RX,
    HAL_GPDMA_UART2_TX,
    HAL_AUDMA_I2S1_RX,
    HAL_AUDMA_I2S1_TX,
    HAL_GPDMA_SPI_RX,
    HAL_GPDMA_SPI_TX,
    HAL_GPDMA_SPILCD_RX,
    HAL_GPDMA_SPILCD_TX,
    HAL_GPDMA_I2C0_RX,
    HAL_GPDMA_I2C0_TX,
    HAL_GPDMA_I2C1_RX,
    HAL_GPDMA_I2C1_TX,
    HAL_GPDMA_I2C2_RX,
    HAL_GPDMA_I2C2_TX,
    HAL_GPDMA_I2C3_RX,
    HAL_GPDMA_I2C3_TX,
};

#endif
