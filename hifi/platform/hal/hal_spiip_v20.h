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
#if (CHIP_SPI_VER >= 20)

#ifndef __HAL_SPIIP_V2_H__
#define __HAL_SPIIP_V2_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "plat_types.h"
#include "reg_spiip_v20.h"

__STATIC_FORCEINLINE uint32_t spiip_w_stop(struct SPI_T *reg_base)
{
    if (reg_base->SPI_SRBUSY & SPI_SRBUSY_SRBUSY) {
        reg_base->SPI_STOP = SPI_STOP_SPI_STOP;
        while (reg_base->SPI_SRBUSY & SPI_SRBUSY_SRBUSY);
    }
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_enable(struct SPI_T *reg_base, int enable)
{
    if (!enable) {
#if (CHIP_SPI_VER == 20)
        if (reg_base->SPI_SRRXFIFONUM > 0) {
            spiip_w_stop(reg_base);
            do {
                reg_base->SPI_DATA;
            } while (reg_base->SPI_SRRXFIFONUM > 0);
        }
#else
        spiip_w_stop(reg_base);
        reg_base->SPI_RXFLUSH = SPI_RXFLUSH_SPI_RXFIFOFLUSH;
#endif
    }

    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_enable(struct SPI_T *reg_base)
{
    return ((reg_base->SPI_SRBUSY & SPI_SRBUSY_SRBUSY) || (reg_base->SPI_SRRXFIFONUM > 0));
}

__STATIC_FORCEINLINE uint32_t spiip_w_xfer_enable(struct SPI_T *reg_base)
{
    reg_base->SPI_SPISTART = SPI_SPISTART_SPISTART;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_sph(struct SPI_T *reg_base)
{
    return (reg_base->SPI_SPICTRL & SPI_SPICTRL_SPICPHA);
}

__STATIC_FORCEINLINE uint32_t spiip_r_databit(struct SPI_T *reg_base)
{
    uint32_t val;

    val = GET_BITFIELD(reg_base->SPI_DATABITS, SPI_DATABITS_DATABITS);
    return val;
}

__STATIC_FORCEINLINE uint32_t spiip_r_mstorslv(struct SPI_T *reg_base)
{
    return (reg_base->SPI_SPIMODE & SPI_SPIMODE_MSTORSLV);
}

__STATIC_FORCEINLINE uint32_t spiip_w_data_mode(struct SPI_T *reg_base)
{
    spiip_w_stop(reg_base);
    reg_base->SPI_SPIMODE |= SPI_SPIMODE_DC;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_cmd_mode(struct SPI_T *reg_base)
{
    spiip_w_stop(reg_base);
    reg_base->SPI_SPIMODE &= ~SPI_SPIMODE_DC;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_rxflush(struct SPI_T *reg_base, int enable)
{
    if (reg_base->SPI_SRRXFIFONUM > 0) {
        spiip_w_stop(reg_base);
        if (enable) {
            reg_base->SPI_RXREQCTRL &= ~SPI_RXREQCTRL_RXDMAENB;
        }
#if (CHIP_SPI_VER == 20)
        do {
            reg_base->SPI_DATA;
        } while (reg_base->SPI_SRRXFIFONUM > 0);
#else
        reg_base->SPI_RXFLUSH = SPI_RXFLUSH_SPI_RXFIFOFLUSH;
#endif
        if (enable) {
            reg_base->SPI_RXREQCTRL |= SPI_RXREQCTRL_RXDMAENB;
        }
    }

    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_cs(struct SPI_T *reg_base, uint32_t cs)
{
    uint32_t val;

    val = reg_base->SPI_SPIMODE;
    val = SET_BITFIELD(val, SPI_SPIMODE_MSTCSMUX, cs);
    spiip_w_stop(reg_base);
    reg_base->SPI_SPIMODE = val;

    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_busy(struct SPI_T *reg_base)
{
    uint32_t ctrl;

    ctrl = reg_base->SPI_SPICTRL;
    if (ctrl & SPI_SPICTRL_DATALENBYPASS) {
#if (CHIP_SPI_VER == 20)
        if (reg_base->SPI_SPIMODE & SPI_SPIMODE_MSTORSLV) {
            return 0;
        }
#endif
        return (reg_base->SPI_SRBUSY & SPI_SRBUSY_BUSY);
    } else {
        return !(reg_base->SPI_RAWINTR & SPI_RAWINTR_RIQSPIDONE);
    }
}

__STATIC_FORCEINLINE uint32_t spiip_w_slave_output(struct SPI_T *reg_base, int enable)
{
    uint32_t val;

    val = reg_base->SPI_SPIMODE;
    if (enable) {
        val |= SPI_SPIMODE_SLVOUTENB;
    } else {
        val &= ~SPI_SPIMODE_SLVOUTENB;
    }
    spiip_w_stop(reg_base);
    reg_base->SPI_SPIMODE = val;

    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_txfifo_status(struct SPI_T *reg_base)
{
    return (reg_base->SPI_SRTXFIFONUM < SPI_TX_FIFO_DEPTH);
}

__STATIC_FORCEINLINE uint32_t spiip_w_data(struct SPI_T *reg_base, uint32_t data)
{
    reg_base->SPI_DATA = data;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_data(struct SPI_T *reg_base)
{
    return (reg_base->SPI_DATA);
}

__STATIC_FORCEINLINE uint32_t spiip_r_rxfifo_status(struct SPI_T *reg_base)
{
    return (reg_base->SPI_SRRXFIFONUM > 0);
}

__STATIC_FORCEINLINE uint32_t spiip_w_clearint(struct SPI_T *reg_base)
{
    uint32_t val;

    val = ~0UL;
    spiip_w_stop(reg_base);
    reg_base->SPI_INTRCLR = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_cr0(struct SPI_T *reg_base, uint32_t cr0)
{
    uint32_t val;

    spiip_w_stop(reg_base);
    if (cr0 & SPI_SPICTRL_SPICPHA) {
        reg_base->SPI_SPICTRL |= SPI_SPICTRL_SPICPHA;
    }

    if (cr0 & SPI_SPICTRL_SPICPOL) {
        reg_base->SPI_SPICTRL |= SPI_SPICTRL_SPICPOL;
    }

    val = GET_BITFIELD(cr0, SPI_SSPCR0_DSS);
    reg_base->SPI_DATABITS = val;

    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_cr1(struct SPI_T *reg_base, uint32_t cr1)
{
    uint32_t val;
    uint32_t cs_number;

    val = reg_base->SPI_SPIMODE;
    val = SET_BITFIELD(val, SPI_SPIMODE_TRANSMODE, 0x3);
    if (cr1 & SPI_SPIMODE_TXBYTEENDIAN)
        val |= SPI_SPIMODE_TXBYTEENDIAN;
    if (cr1 & SPI_SPIMODE_RXBYTEENDIAN)
        val |= SPI_SPIMODE_RXBYTEENDIAN;
    if (cr1 & SPI_SSPCR1_MS)
        val |= SPI_SPIMODE_MSTORSLV;
    if (cr1 & SPI_SPIMODE_SLVTMOBYPASS)
        val |= SPI_SPIMODE_SLVTMOBYPASS;

    cs_number = GET_BITFIELD(cr1, SPI_SPIMODE_MSTCSMUX);
    val |= SPI_SPIMODE_MSTCSMUX(cs_number);
    reg_base->SPI_SPIMODE = val;

    //add datelen bypass
    val = reg_base->SPI_SPICTRL;
    val |= SPI_SPICTRL_OVERFLOWBYPASS | SPI_SPICTRL_DATALENBYPASS;
    reg_base->SPI_SPICTRL = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_rxcr(struct SPI_T *reg_base, uint32_t rxcr)
{
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_cpsr(struct SPI_T *reg_base, uint32_t cpsr)
{
    spiip_w_stop(reg_base);
    reg_base->SPI_CLKFRQDIV = cpsr;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_dmacr(struct SPI_T *reg_base, uint32_t dmacr)
{
    if ((dmacr & SPI_TXREQCTRL_TXDMAENB) & (dmacr & SPI_RXREQCTRL_RXDMAENB)) {
        spiip_w_stop(reg_base);
        reg_base->SPI_TXREQCTRL |= SPI_TXREQCTRL_TXDMAENB;
        reg_base->SPI_RXREQCTRL |= SPI_RXREQCTRL_RXDMAENB;
    }

    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_maxdly(struct SPI_T *reg_base, uint32_t maxdly)
{
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_dlycr(struct SPI_T *reg_base, uint32_t dlycr)
{
    uint32_t val;

    val = reg_base->SPI_SPICTRL;
    if (dlycr) {
        val = SET_BITFIELD(val, SPI_SPICTRL_RXDLYNUM, dlycr);
    } else {
        val = SET_BITFIELD(val, SPI_SPICTRL_RXDLYNUM, 0);
    }

    spiip_w_stop(reg_base);
    reg_base->SPI_SPICTRL = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_sampledly(struct SPI_T *reg_base)
{
    uint32_t val;

    val = GET_BITFIELD(reg_base->SPI_SPICTRL, SPI_SPICTRL_RXDLYNUM);
    return val;
}

__STATIC_FORCEINLINE uint32_t spiip_w_txwaterlevel(struct SPI_T *reg_base, uint32_t waterlevel)
{
    uint32_t val;

    val = reg_base->SPI_TXREQCTRL;
    val = SET_BITFIELD(val, SPI_TXREQCTRL_TXREQTHLD, waterlevel);
    spiip_w_stop(reg_base);
    reg_base->SPI_TXREQCTRL = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_rxwaterlevel(struct SPI_T *reg_base, uint32_t waterlevel)
{
    uint32_t val;

    val = reg_base->SPI_RXREQCTRL;
    val = SET_BITFIELD(val, SPI_RXREQCTRL_RXREQTHLD, waterlevel);
    spiip_w_stop(reg_base);
    reg_base->SPI_RXREQCTRL = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_tx_only(struct SPI_T *reg_base, int enable)
{
    uint32_t val;

    val = reg_base->SPI_SPIMODE;
    spiip_w_stop(reg_base);
    if (enable) {
        val = SET_BITFIELD(val, SPI_SPIMODE_TRANSMODE, 0x1);
    } else {
        val = SET_BITFIELD(val, SPI_SPIMODE_TRANSMODE, 0x3);
    }

    reg_base->SPI_SPIMODE = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_rxonly(struct SPI_T *reg_base, uint32_t rxcnt, int enable)
{
    //set txdummy mode & recv only
    uint32_t val, ctrl;
    uint32_t data_len = 0;

    val = reg_base->SPI_SPIMODE;
    ctrl = reg_base->SPI_SPICTRL;
    spiip_w_stop(reg_base);
    if (enable) {
        val &= ~SPI_SPIMODE_TRANSMODE_MASK;
        val |= SPI_SPIMODE_TXDUMMYENB | SPI_SPIMODE_RXENB;
        ctrl &= ~SPI_SPICTRL_DATALENBYPASS;
        data_len = SPI_DATALEN_DATALEN(rxcnt - 1);
        reg_base->SPI_DATALEN = data_len;
        reg_base->SPI_TXDUMMYREG = SPI_DUMMYDATA;
    } else {
        ctrl |= SPI_SPICTRL_DATALENBYPASS;
        val &= ~SPI_SPIMODE_TXDUMMYENB;
    }

    reg_base->SPI_SPICTRL = ctrl;
    reg_base->SPI_SPIMODE = val;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_cr0(struct SPI_T *reg_base)
{
    uint32_t spimode, spictrl, databits;
    uint32_t val = 0;

    spimode = reg_base->SPI_SPIMODE;
    spictrl = reg_base->SPI_SPICTRL;
    databits = reg_base->SPI_DATABITS;

    if (spictrl & SPI_SPICTRL_SPICPHA)
        val |= SPI_SPICTRL_SPICPHA;
    if (spictrl & SPI_SPICTRL_SPICPOL)
        val |= SPI_SPICTRL_SPICPOL;

    val |= GET_BITFIELD(databits, SPI_SSPCR0_DSS);
    val |= GET_BITFIELD(spimode, SPI_SPIMODE_TRANSMODE);
    return val;
}

__STATIC_FORCEINLINE uint32_t spiip_r_cr1(struct SPI_T *reg_base)
{
    uint32_t spi_mode;
    uint32_t val = 0;

    spi_mode = reg_base->SPI_SPIMODE;
    if (spi_mode & SPI_SPIMODE_TXBYTEENDIAN)
        val |= SPI_SPIMODE_TXBYTEENDIAN;
    if (spi_mode & SPI_SPIMODE_RXBYTEENDIAN)
        val |= SPI_SPIMODE_RXBYTEENDIAN;
    if (spi_mode & SPI_SSPCR1_MS)
        val |= SPI_SPIMODE_MSTORSLV;
    if (spi_mode & SPI_SPIMODE_SLVTMOBYPASS)
        val |= SPI_SPIMODE_SLVTMOBYPASS;

    val |= GET_BITFIELD(spi_mode, SPI_SPIMODE_MSTCSMUX);
    return val;
}

__STATIC_FORCEINLINE uint32_t spiip_r_cpsr(struct SPI_T *reg_base)
{
    return reg_base->SPI_CLKFRQDIV;
}

__STATIC_FORCEINLINE uint32_t spiip_r_dmacr(struct SPI_T *reg_base)
{
    return (reg_base->SPI_TXREQCTRL & SPI_RXREQCTRL_RXDMAENB);
}

__STATIC_FORCEINLINE uint32_t spiip_r_rxcr(struct SPI_T *reg_base)
{
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_srcnt(struct SPI_T *reg_base)
{
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_r_dlycr(struct SPI_T *reg_base)
{
    return reg_base->SPI_SPICTRL;
}

#ifdef CORE_SLEEP_POWER_DOWN
__STATIC_FORCEINLINE uint32_t spiip_w_sleep_reg(struct SPI_T *reg_base, struct SAVED_SPI_REGS_T *saved_spi_regs, uint32_t id)
{
    saved_spi_regs[id].SPI_TXREQCTRL  = reg_base->SPI_TXREQCTRL;
    saved_spi_regs[id].SPI_RXREQCTRL  = reg_base->SPI_RXREQCTRL;
    saved_spi_regs[id].SPI_SPIMODE    = reg_base->SPI_SPIMODE;
    saved_spi_regs[id].SPI_SPICTRL    = reg_base->SPI_SPICTRL;
    saved_spi_regs[id].SPI_DATABITS   = reg_base->SPI_DATABITS;
    saved_spi_regs[id].SPI_CLKFRQDIV  = reg_base->SPI_CLKFRQDIV;
    saved_spi_regs[id].SPI_DATALEN    = reg_base->SPI_DATALEN;
    saved_spi_regs[id].SPI_TXDUMMYREG = reg_base->SPI_TXDUMMYREG;
    return 0;
}

__STATIC_FORCEINLINE uint32_t spiip_w_wakeup_reg(struct SPI_T *reg_base, struct SAVED_SPI_REGS_T *saved_spi_regs, uint32_t id)
{
    reg_base->SPI_TXREQCTRL  = saved_spi_regs[id].SPI_TXREQCTRL;
    reg_base->SPI_RXREQCTRL  = saved_spi_regs[id].SPI_RXREQCTRL;
    reg_base->SPI_SPIMODE    = saved_spi_regs[id].SPI_SPIMODE;
    reg_base->SPI_SPICTRL    = saved_spi_regs[id].SPI_SPICTRL;
    reg_base->SPI_DATABITS   = saved_spi_regs[id].SPI_DATABITS;
    reg_base->SPI_CLKFRQDIV  = saved_spi_regs[id].SPI_CLKFRQDIV;
    reg_base->SPI_DATALEN    = saved_spi_regs[id].SPI_DATALEN;
    reg_base->SPI_TXDUMMYREG = saved_spi_regs[id].SPI_TXDUMMYREG;
    return 0;
}
#endif

#ifdef __cplusplus
}
#endif

#endif /* __HAL_SPIIP_V2_H__ */
#endif /* CHIP_SPI_VER */
