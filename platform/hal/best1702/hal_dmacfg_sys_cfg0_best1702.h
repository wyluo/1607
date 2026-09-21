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
#define DMA1_PERIPH_NUM                         16

#define DMA0_CHAN_NUM                           8
#define DMA1_CHAN_NUM                           8

#define DMA0_CHAN_START                         (0)
#define DMA1_CHAN_START                         (0)

#ifdef DMA0_BASE
#ifdef CHIP_SUBSYS_M55C1
static const uint32_t dma0_fifo_addr[DMA0_PERIPH_NUM] = {
    SPILCD_BASE + 0x008,    // SPILCD RX
    SPILCD_BASE + 0x008,    // SPILCD TX
    SDMMC0_BASE + 0x200,    // SDMMC
    SDMMC1_BASE + 0x200,    // SDMMC1
    CODEC_BASE + 0x740,     // CODEC RX3
    CODEC_BASE + 0x740,     // CODEC TX3
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    UART0_BASE + 0x000,     // UART0 RX
    UART0_BASE + 0x000,     // UART0 TX
};

static const enum HAL_DMA_PERIPH_T dma0_fifo_periph[DMA0_PERIPH_NUM] = {
    HAL_GPDMA_SPILCD_RX,
    HAL_GPDMA_SPILCD_TX,
    HAL_GPDMA_SDMMC0,
    HAL_GPDMA_SDMMC1,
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
    HAL_GPDMA_UART0_RX,
    HAL_GPDMA_UART0_TX,
};
#elif defined(CHIP_SUBSYS_M55C2)
static const uint32_t dma0_fifo_addr[DMA0_PERIPH_NUM] = {
    I2C0_BASE + 0x010,      // I2C0 RX
    I2C0_BASE + 0x010,      // I2C0 TX
    I2C1_BASE + 0x010,      // I2C1 RX
    I2C1_BASE + 0x010,      // I2C1 TX
    I2C2_BASE + 0x010,      // I2C2 RX
    I2C2_BASE + 0x010,      // I2C2 TX
    I2C3_BASE + 0x010,      // I2C3 RX
    I2C3_BASE + 0x010,      // I2C3 TX
#ifdef DMA_AUDIO_APP
    CODEC_BASE + 0x740,     // CODEC RX3
    CODEC_BASE + 0x740,     // CODEC TX3
#else
    I2C4_BASE + 0x010,      // I2C4 RX
    I2C4_BASE + 0x010,      // I2C4 TX
#endif
    SPI_BASE + 0x008,       // SPI RX
    SPI_BASE + 0x008,       // SPI TX
    SPILCD_BASE + 0x008,    // SPILCD RX
    SPILCD_BASE + 0x008,    // SPILCD TX
    UART0_BASE + 0x000,     // UART0 RX
    UART0_BASE + 0x000,     // UART0 TX
};

static const enum HAL_DMA_PERIPH_T dma0_fifo_periph[DMA0_PERIPH_NUM] = {
    HAL_GPDMA_I2C0_RX,
    HAL_GPDMA_I2C0_TX,
    HAL_GPDMA_I2C1_RX,
    HAL_GPDMA_I2C1_TX,
    HAL_GPDMA_I2C2_RX,
    HAL_GPDMA_I2C2_TX,
    HAL_GPDMA_I2C3_RX,
    HAL_GPDMA_I2C3_TX,
#ifdef DMA_AUDIO_APP
    HAL_AUDMA_CODEC_RX3,
    HAL_AUDMA_CODEC_TX3,
#else
    HAL_GPDMA_I2C4_RX,
    HAL_GPDMA_I2C4_TX,
#endif
    HAL_GPDMA_SPI_RX,
    HAL_GPDMA_SPI_TX,
    HAL_GPDMA_SPILCD_RX,
    HAL_GPDMA_SPILCD_TX,
    HAL_GPDMA_UART0_RX,
    HAL_GPDMA_UART0_TX,
};
#elif defined(CHIP_SUBSYS_M55C3)
static const uint32_t dma0_fifo_addr[DMA0_PERIPH_NUM] = {
    CODEC_BASE + 0x740,     // CODEC RX3
    CODEC_BASE + 0xBC0,     // CODEC TX4
    CODEC_BASE + 0x740,     // CODEC TX3
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    0,                      //
    UART0_BASE + 0x000,     // UART0 RX
    UART0_BASE + 0x000,     // UART0 TX
};

static const enum HAL_DMA_PERIPH_T dma0_fifo_periph[DMA0_PERIPH_NUM] = {
    HAL_AUDMA_CODEC_RX3,
    HAL_AUDMA_CODEC_TX4,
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
    HAL_DMA_PERIPH_NULL,
    HAL_GPDMA_UART0_RX,
    HAL_GPDMA_UART0_TX,
};
#else//M55C0
static const uint32_t dma0_fifo_addr[DMA0_PERIPH_NUM] = {
    CODEC_BASE + 0x01C,     // CODEC RX
    CODEC_BASE + 0x01C,     // CODEC TX
#ifdef CODEC_DSD
    CODEC_BASE + 0x034,     // DSD RX
    CODEC_BASE + 0x034,     // DSD TX
#else
    BTPCM_BASE + 0x1C0,     // BTPCM RX
    BTPCM_BASE + 0x1C8,     // BTPCM TX
#endif
    0,                      //
    0,                      //
    UART2_BASE + 0x000,     // UART2 RX
    UART2_BASE + 0x000,     // UART2 TX
    I2C1_BASE + 0x010,      // I2C1 RX
    I2C1_BASE + 0x010,      // I2C1 TX
    CODEC_BASE + 0x740,     // CODEC RX3
    CODEC_BASE + 0x740,     // CODEC TX3
    BTDUMP_BASE + 0x34,     // BTDUMP
    CODEC_BASE + 0x03C,     // MC RX
    0,                      // FIR RX
    CODEC_BASE + 0xBC0,     // CODEC TX4
};

static const enum HAL_DMA_PERIPH_T dma0_fifo_periph[DMA0_PERIPH_NUM] = {
    HAL_AUDMA_CODEC_RX,
    HAL_AUDMA_CODEC_TX,
#ifdef CODEC_DSD
    HAL_AUDMA_DSD_RX,
    HAL_AUDMA_DSD_TX,
#else
    HAL_AUDMA_BTPCM_RX,
    HAL_AUDMA_BTPCM_TX,
#endif
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
    HAL_GPDMA_UART2_RX,
    HAL_GPDMA_UART2_TX,
    HAL_GPDMA_I2C1_RX,
    HAL_GPDMA_I2C1_TX,
    HAL_AUDMA_CODEC_RX3,
    HAL_AUDMA_CODEC_TX3,
    HAL_AUDMA_BTDUMP,
    HAL_AUDMA_MC_RX,
    HAL_AUDMA_FIR_RX,
    HAL_AUDMA_CODEC_TX4,
};
#endif
#endif

#ifdef DMA1_BASE
static const uint32_t dma1_fifo_addr[DMA1_PERIPH_NUM] = {
    CODEC_BASE + 0x71C,     // CODEC RX2
    CODEC_BASE + 0x71C,     // CODEC TX2
    UART0_BASE + 0x000,     // UART0 RX
    UART0_BASE + 0x000,     // UART0 TX
    UART1_BASE + 0x000,     // UART1 RX
    UART1_BASE + 0x000,     // UART1 TX
    FLASH_CTRL_BASE + 0x08, // FLASH
    0,
    I2S0_BASE + 0x200,      // I2S0 RX
    I2S0_BASE + 0x240,      // I2S0 TX
    I2S1_BASE + 0x200,      // I2S1 RX
    I2S1_BASE + 0x240,      // I2S1 TX
    SPDIF0_BASE + 0x1C0,    // SPDIF0 RX
    SPDIF0_BASE + 0x1C8,    // SPDIF0 TX
    SPI2_BASE + 0x008,
    SPI2_BASE + 0x008,
};

static const enum HAL_DMA_PERIPH_T dma1_fifo_periph[DMA1_PERIPH_NUM] = {
    HAL_AUDMA_CODEC_RX2,
    HAL_AUDMA_CODEC_TX2,
    HAL_GPDMA_UART0_RX,
    HAL_GPDMA_UART0_TX,
    HAL_GPDMA_UART1_RX,
    HAL_GPDMA_UART1_TX,
    HAL_GPDMA_FLASH0,
    HAL_DMA_PERIPH_NULL,
    HAL_AUDMA_I2S0_RX,
    HAL_AUDMA_I2S0_TX,
    HAL_AUDMA_I2S1_RX,
    HAL_AUDMA_I2S1_TX,
    HAL_AUDMA_SPDIF0_RX,
    HAL_AUDMA_SPDIF0_TX,
    HAL_GPDMA_SPI2_RX,
    HAL_GPDMA_SPI2_TX,
};
#endif
#endif
