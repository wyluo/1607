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

#define DMA0_CHAN_NUM                           6
#define DMA1_CHAN_NUM                           6
#ifdef BTH_AS_MAIN_MCU
#define DMA2_CHAN_NUM                           5
#else
#define DMA2_CHAN_NUM                           6
#endif

#define DMA0_CHAN_START                         (0)
#define DMA1_CHAN_START                         (0)
#define DMA2_CHAN_START                         (0)

#ifdef DMA0_BASE
static const uint32_t dma0_fifo_addr[DMA0_PERIPH_NUM] = {
    CODEC_BASE + 0x01C,     // CODEC RX
    CODEC_BASE + 0x01C,     // CODEC TX
    I2S0_BASE + 0x200,      // I2S0 RX
    I2S0_BASE + 0x240,      // I2S0 TX
    0,                      // FIR RX
    0,                      // FIR TX
    SPDIF0_BASE + 0x1C0,    // SPDIF0 RX
    SPDIF0_BASE + 0x1C8,    // SPDIF0 TX
    CODEC_BASE + 0x03C,     // MC RX
    CODEC_BASE + 0x71C,     // CODEC TX2
    CODEC_BASE + 0x034,     // DSD RX
    CODEC_BASE + 0x034,     // DSD TX
#ifdef ALT_BOOT_FLASH
    // flash0 is BTH flash
    FLASH1_CTRL_BASE + 0x08, // FLASH
#else
    FLASH_CTRL_BASE + 0x08, // FLASH
#endif
    SDMMC0_BASE + 0x200,    // SDMMC0
    I2C0_BASE + 0x010,      // I2C0 RX
    I2C0_BASE + 0x010,      // I2C0 TX
};

static const enum HAL_DMA_PERIPH_T dma0_fifo_periph[DMA0_PERIPH_NUM] = {
    HAL_AUDMA_CODEC_RX,
    HAL_AUDMA_CODEC_TX,
    HAL_AUDMA_I2S0_RX,
    HAL_AUDMA_I2S0_TX,
    HAL_AUDMA_FIR_RX,
    HAL_AUDMA_FIR_TX,
    HAL_AUDMA_SPDIF0_RX,
    HAL_AUDMA_SPDIF0_TX,
    HAL_AUDMA_MC_RX,
    HAL_AUDMA_CODEC_TX2,
    HAL_AUDMA_DSD_RX,
    HAL_AUDMA_DSD_TX,
#ifdef ALT_BOOT_FLASH
    HAL_GPDMA_FLASH1,
#else
    HAL_GPDMA_FLASH0,
#endif
    HAL_GPDMA_SDMMC0,
    HAL_GPDMA_I2C0_RX,
    HAL_GPDMA_I2C0_TX,
};
#endif

#ifdef DMA1_BASE
static const uint32_t dma1_fifo_addr[DMA1_PERIPH_NUM] = {
    SPI_BASE + 0x008,       // SPI RX
    SPI_BASE + 0x008,       // SPI TX
    UART0_BASE + 0x000,     // UART0 RX
    UART0_BASE + 0x000,     // UART0 TX
    UART1_BASE + 0x000,     // UART1 RX
    UART1_BASE + 0x000,     // UART1 TX
    ISPI_BASE + 0x008,      // ISPI RX
    ISPI_BASE + 0x008,      // ISPI TX
    I2S1_BASE + 0x200,      // I2S1 RX
    I2S1_BASE + 0x240,      // I2S1 TX
    I2C1_BASE + 0x010,      // I2C1 RX
    I2C1_BASE + 0x010,      // I2C1 TX
    SPILCD_BASE + 0x008,    // SPILCD RX
    SPILCD_BASE + 0x008,    // SPILCD TX
    JPEG_BASE + 0xC000,     // JPEG PIX BUFFER
    JPEG_BASE + 0x3000,     // JPEG ECS BUFFER
};

static const enum HAL_DMA_PERIPH_T dma1_fifo_periph[DMA1_PERIPH_NUM] = {
    HAL_GPDMA_SPI_RX,
    HAL_GPDMA_SPI_TX,
    HAL_GPDMA_UART0_RX,
    HAL_GPDMA_UART0_TX,
    HAL_GPDMA_UART1_RX,
    HAL_GPDMA_UART1_TX,
    HAL_GPDMA_ISPI_RX,
    HAL_GPDMA_ISPI_TX,
    HAL_AUDMA_I2S1_RX,
    HAL_AUDMA_I2S1_TX,
    HAL_GPDMA_I2C1_RX,
    HAL_GPDMA_I2C1_TX,
    HAL_GPDMA_SPILCD_RX,
    HAL_GPDMA_SPILCD_TX,
    HAL_GPDMA_JPEG_PIX,
    HAL_GPDMA_JPEG_ECS,
};
#endif

#ifdef DMA2_BASE
static const uint32_t dma2_fifo_addr[DMA2_PERIPH_NUM] = {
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
    0,
    0,
};

static const enum HAL_DMA_PERIPH_T dma2_fifo_periph[DMA2_PERIPH_NUM] = {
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
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
};
#endif

#endif
