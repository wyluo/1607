/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#ifndef __HAL_DMACFG_BEST1600_H__
#define __HAL_DMACFG_BEST1600_H__

#include "plat_addr_map.h"

#ifdef CHIP_SUBSYS_SENS

#include CHIP_SPECIFIC_HDR(hal_dmacfg_sens)

#else

#define AUDMA_PERIPH_NUM                        16
#define GPDMA_PERIPH_NUM                        16

#define AUDMA_CHAN_NUM                          6
#define GPDMA_CHAN_NUM                          4

#define AUDMA_CHAN_START                        (0)
#define GPDMA_CHAN_START                        (0)

#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 1)
static const uint32_t audma_fifo_addr[AUDMA_PERIPH_NUM] = {
    UART0_BASE + 0x000,     // UART0 RX
    UART0_BASE + 0x000,     // UART0 TX
#ifdef CODEC_DSD
    CODEC_BASE + 0x034,     // DSD RX
    CODEC_BASE + 0x034,     // DSD TX
#else
    0,//BTPCM_BASE + 0x1C0,     // BTPCM RX
    0,//BTPCM_BASE + 0x1C8,     // BTPCM TX
#endif
    I2S0_BASE + 0x200,      // I2S0 RX
    I2S0_BASE + 0x240,      // I2S0 TX
    0,                      // FIR RX
    0,                      // FIR TX

    0,
    CODEC_BASE + 0x740,     // CODEC TX3

    CODEC_BASE + 0x71C,     // CODEC RX2
    0,
    0,
    CODEC_BASE + 0x03C,     // MC RX
    UART1_BASE + 0x000,     // UART1 RX
    UART1_BASE + 0x000,     // UART1 TX
};

#else /* CHIP_DMA_CFG_IDX != 1 */
static const uint32_t audma_fifo_addr[AUDMA_PERIPH_NUM] = {
};
#endif

#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 1)
static const enum HAL_DMA_PERIPH_T audma_fifo_periph[AUDMA_PERIPH_NUM] = {
    HAL_GPDMA_UART0_RX,
    HAL_GPDMA_UART0_TX,
#ifdef CODEC_DSD
    HAL_AUDMA_DSD_RX,
    HAL_AUDMA_DSD_TX,
#else
    //HAL_AUDMA_BTPCM_RX,
    //HAL_AUDMA_BTPCM_TX,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
#endif
    HAL_AUDMA_I2S0_RX,
    HAL_AUDMA_I2S0_TX,
    HAL_AUDMA_FIR_RX,
    HAL_AUDMA_FIR_TX,
    HAL_DMA_PERIPH_NULL,
    HAL_AUDMA_CODEC_TX3,
    HAL_AUDMA_CODEC_RX2,
    HAL_DMA_PERIPH_NULL,
    HAL_DMA_PERIPH_NULL,
    HAL_AUDMA_MC_RX,
    HAL_GPDMA_UART1_RX,
    HAL_GPDMA_UART1_TX,
};
#else
static const enum HAL_DMA_PERIPH_T audma_fifo_periph[AUDMA_PERIPH_NUM] = {
};
#endif

static const uint32_t gpdma_fifo_addr[GPDMA_PERIPH_NUM] = {

    UART0_BASE + 0x000,     // UART0 RX
    UART0_BASE + 0x000,     // UART0 TX

    I2S0_BASE + 0x200,      // I2S0 RX
    I2S0_BASE + 0x240,      // I2S0 TX

    I2S1_BASE + 0x200,      // I2S1 RX
    I2S1_BASE + 0x240,      // I2S1 TX

    UART1_BASE + 0x000,     // UART1 RX
    UART1_BASE + 0x000,     // UART1 TX

    SPI0_BASE + 0x008,      // SPI RX
    SPI0_BASE + 0x008,      // SPI TX

    CODEC_BASE + 0x01C,     // CODEC RX
    CODEC_BASE + 0x01C,     // CODEC TX

};

static const enum HAL_DMA_PERIPH_T gpdma_fifo_periph[GPDMA_PERIPH_NUM] = {

	HAL_GPDMA_UART0_RX,
    HAL_GPDMA_UART0_TX,

    HAL_AUDMA_I2S0_RX,
    HAL_AUDMA_I2S0_TX,

    HAL_AUDMA_I2S1_RX,
    HAL_AUDMA_I2S1_TX,

    HAL_GPDMA_UART1_RX,
    HAL_GPDMA_UART1_TX,

    HAL_GPDMA_SPI_RX,
    HAL_GPDMA_SPI_TX,

    HAL_AUDMA_CODEC_RX,
    HAL_AUDMA_CODEC_TX,
};

#endif

#endif

