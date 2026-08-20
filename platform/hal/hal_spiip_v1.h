/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#if (CHIP_SPI_VER <= 19)

#ifndef __HAL_SPIIP_V1_H__
#define __HAL_SPIIP_V1_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "reg_spiip_v1.h"

__STATIC_FORCEINLINE uint32_t spiip_w_enable(struct SPI_T *reg_base, int enable)
{
    uint32_t val;

    val = reg_base->SSPCR1;
    if (enable) {
        val |= SPI_SSPCR1_SSE;
    } else {
        val &= ~SPI_SSPCR1_SSE;
    }

    reg_base->SSPCR1 = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_enable(struct SPI_T *reg_base)
{
    return (reg_base->SSPCR1 & SPI_SSPCR1_SSE);
}

__STATIC_FORCEINLINE uint32_t spiip_w_xfer_enable(struct SPI_T *reg_base)
{
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_sph(struct SPI_T *reg_base)
{
    return (reg_base->SSPCR0 & SPI_SSPCR0_SPH);
}

__STATIC_FORCEINLINE uint32_t spiip_r_databit(struct SPI_T *reg_base)
{
    uint32_t val;

    val = GET_BITFIELD(reg_base->SSPCR0, SPI_SSPCR0_DSS);
    return val;
}

__STATIC_FORCEINLINE uint32_t spiip_r_mstorslv(struct SPI_T *reg_base)
{
    return (reg_base->SSPCR1 & SPI_SSPCR1_MS);
}

__STATIC_FORCEINLINE uint32_t spiip_w_data_mode(struct SPI_T *reg_base)
{
    reg_base->SSPCR1 |= SPI_SSPCR1_LCD_DC_DATA;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_cmd_mode(struct SPI_T *reg_base)
{
    reg_base->SSPCR1 &= ~SPI_SSPCR1_LCD_DC_DATA;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_rxflush(struct SPI_T *reg_base, int enable)
{
    if (reg_base->SSPSR & SPI_SSPSR_RNE) {
        if (enable) {
            reg_base->SSPDMACR &= ~SPI_SSPDMACR_RXDMAE;
        }
        do {
            reg_base->SSPDR;
            reg_base->SSPDR;
        } while (reg_base->SSPSR & SPI_SSPSR_RNE);
        if (enable) {
            reg_base->SSPDMACR |= SPI_SSPDMACR_RXDMAE;
        }
    }

    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_cs(struct SPI_T *reg_base, uint32_t cs)
{
    uint32_t val;

    val = reg_base->SSPCR1;
    val = SET_BITFIELD(val, SPI_SSPCR1_SLAVE_ID, cs);
    reg_base->SSPCR1 = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_busy(struct SPI_T *reg_base)
{
    return (reg_base->SSPSR & SPI_SSPSR_BSY);
}

__STATIC_FORCEINLINE uint32_t spiip_w_slave_output(struct SPI_T *reg_base, int enable)
{
    uint32_t val;

    val = reg_base->SSPCR1;
    if (enable) {
        val &= ~SPI_SSPCR1_SOD;
    } else {
        val |= SPI_SSPCR1_SOD;
    }

    reg_base->SSPCR1 = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_txfifo_status(struct SPI_T *reg_base)
{
    return (reg_base->SSPSR & SPI_SSPSR_TNF);
}

__STATIC_FORCEINLINE uint32_t spiip_w_data(struct SPI_T *reg_base, uint32_t data)
{
    reg_base->SSPDR = data;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_data(struct SPI_T *reg_base)
{
    return (reg_base->SSPDR);
}

__STATIC_FORCEINLINE uint32_t spiip_r_rxfifo_status(struct SPI_T *reg_base)
{
    return (reg_base->SSPSR & SPI_SSPSR_RNE);
}

__STATIC_FORCEINLINE uint32_t spiip_w_clearint(struct SPI_T *reg_base)
{
    uint32_t val;

    val = ~0UL;
    reg_base->SSPICR = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_cr0(struct SPI_T *reg_base, uint32_t cr0)
{
    reg_base->SSPCR0 = cr0;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_cr1(struct SPI_T *reg_base, uint32_t cr1)
{
    reg_base->SSPCR1 = cr1;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_rxcr(struct SPI_T *reg_base, uint32_t rxcr)
{
    reg_base->SSPRXCR = rxcr;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_cpsr(struct SPI_T *reg_base, uint32_t cpsr)
{
    reg_base->SSPCPSR = cpsr;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_dmacr(struct SPI_T *reg_base, uint32_t dmacr)
{
    reg_base->SSPDMACR = dmacr;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_maxdly(struct SPI_T *reg_base, uint32_t maxdly)
{
    reg_base->SSPSRCNT = maxdly;
    return 0;
}

#if (CHIP_SPI_VER >= 6)
__STATIC_FORCEINLINE uint32_t spiip_w_dlycr(struct SPI_T *reg_base, uint32_t dlycr)
{
    uint32_t val;

    if (dlycr) {
        val = reg_base->SSPDLYCR;
        val = SET_BITFIELD(val, SPI_SSPDLYCR_DLY_FINE, dlycr) | SPI_SSPDLYCR_DLY_SAMP_EN;
    } else {
        val = 0;
    }

    reg_base->SSPDLYCR = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_sampledly(struct SPI_T *reg_base)
{
    uint32_t val;

    val = GET_BITFIELD(reg_base->SSPDLYCR, SPI_SSPDLYCR_DLY_FINE);
    return val;
}
#endif

#if (CHIP_SPI_VER >= 7)
__STATIC_FORCEINLINE uint32_t spiip_w_txwaterlevel(struct SPI_T *reg_base, uint32_t waterlevel)
{
    uint32_t val;

    val = reg_base->SSPTXFL;
    val = SET_BITFIELD(val, SPI_SSPTXFL_SSPTXFL, waterlevel);
    reg_base->SSPTXFL = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_rxwaterlevel(struct SPI_T *reg_base, uint32_t waterlevel)
{
    uint32_t val;

    val = reg_base->SSPRXFL;
    val = SET_BITFIELD(val, SPI_SSPRXFL_SSPRXFL, waterlevel);
    reg_base->SSPRXFL = val;
    return 0;
}
#endif

__STATIC_FORCEINLINE uint32_t spiip_w_tranmode(struct SPI_T *reg_base, int tx_en, int rx_en, uint32_t rxcnt)
{
    POSSIBLY_UNUSED uint32_t tx_val, rx_val;

    tx_val = reg_base->SSPCR0;
    if (tx_en && rx_en) {    //tx_en=1 && rx_en=1
#if (CHIP_SPI_VER >= 7)
#if (CHIP_SPI_VER >= 8)
        tx_val &= ~SPI_SSPCR0_RX_BYPASS;
#endif
        reg_base->SSPRXONLY = 0;
#endif
    } else if (tx_en) {    //tx only
#if (CHIP_SPI_VER >= 7)
#if (CHIP_SPI_VER >= 8)
        tx_val |= SPI_SSPCR0_RX_BYPASS;
#endif
        reg_base->SSPRXONLY = 0;
#endif
    } else if (rx_en) {    //rx only
#if (CHIP_SPI_VER >= 7)
        rx_val = reg_base->SSPRXONLY;
        rx_val = SET_BITFIELD(rx_val, SPI_SSPRXONLY_RXCNT, rxcnt);
        reg_base->SSPRXONLY = rx_val;
        rx_val |= SPI_SSPRXONLY_RXONLY;
        reg_base->SSPRXONLY = rx_val;
#endif
    } else {   //tx_en=0 && rx_en=0
        //not supported this mode
    }

#if (CHIP_SPI_VER >= 8)
    reg_base->SSPCR0 = tx_val;
#endif

    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_cr0(struct SPI_T *reg_base)
{
    return (reg_base->SSPCR0);
}

__STATIC_FORCEINLINE uint32_t spiip_r_cr1(struct SPI_T *reg_base)
{
    return (reg_base->SSPCR1);
}

__STATIC_FORCEINLINE uint32_t spiip_r_cpsr(struct SPI_T *reg_base)
{
    return (reg_base->SSPCPSR);
}

__STATIC_FORCEINLINE uint32_t spiip_r_dmacr(struct SPI_T *reg_base)
{
    return (reg_base->SSPDMACR);
}

__STATIC_FORCEINLINE uint32_t spiip_r_rxcr(struct SPI_T *reg_base)
{
    return (reg_base->SSPRXCR);
}

__STATIC_FORCEINLINE uint32_t spiip_r_srcnt(struct SPI_T *reg_base)
{
    return (reg_base->SSPSRCNT);
}

__STATIC_FORCEINLINE uint32_t spiip_w_srcnt(struct SPI_T *reg_base, uint32_t srcnt)
{
    reg_base->SSPSRCNT = srcnt;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_dlycr(struct SPI_T *reg_base)
{
    return (reg_base->SSPDLYCR);
}

#ifdef CORE_SLEEP_POWER_DOWN
__STATIC_FORCEINLINE uint32_t spiip_w_sleep_reg(struct SPI_T *reg_base, struct SAVED_SPI_REGS_T *saved_spi_regs, uint32_t id)
{
    saved_spi_regs[id].SSPCR0   = reg_base->SSPCR0;
    saved_spi_regs[id].SSPCR1   = reg_base->SSPCR1;
    saved_spi_regs[id].SSPCPSR  = reg_base->SSPCPSR;
    saved_spi_regs[id].SSPDMACR = reg_base->SSPDMACR;
    saved_spi_regs[id].SSPRXCR  = reg_base->SSPRXCR;
#if (CHIP_SPI_VER >= 6)
    saved_spi_regs[id].SSPSRCNT = reg_base->SSPSRCNT;
    saved_spi_regs[id].SSPDLYCR = reg_base->SSPDLYCR;
#endif
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_wakeup_reg(struct SPI_T *reg_base, struct SAVED_SPI_REGS_T *saved_spi_regs, uint32_t id)
{
    reg_base->SSPCR0     = saved_spi_regs[id].SSPCR0;
    reg_base->SSPCR1     = saved_spi_regs[id].SSPCR1;
    reg_base->SSPCPSR    = saved_spi_regs[id].SSPCPSR;
    reg_base->SSPDMACR   = saved_spi_regs[id].SSPDMACR;
    reg_base->SSPRXCR    = saved_spi_regs[id].SSPRXCR;
#if (CHIP_SPI_VER >= 6)
    reg_base->SSPSRCNT   = saved_spi_regs[id].SSPSRCNT;
    reg_base->SSPDLYCR   = saved_spi_regs[id].SSPDLYCR;
#endif
#if (CHIP_SPI_VER >= 7)
#if (SPI_DMA_TX_FIFO_LEVEL != (SPI_TX_FIFO_DEPTH / 2))
    reg_base->SSPTXFL    = SPI_SSPTXFL_SSPTXFL((SPI_RX_FIFO_DEPTH / 2));
#endif
#if (SPI_DMA_RX_FIFO_LEVEL != (SPI_RX_FIFO_DEPTH / 2))
    reg_base->SSPRXFL    = SPI_SSPRXFL_SSPRXFL((SPI_RX_FIFO_DEPTH / 2));
#endif
#endif
    return 0;
}

#endif
#ifdef __cplusplus
}
#endif

#endif /* __HAL_SPIIP_V1_H__ */
#endif /* CHIP_SPI_VER */
