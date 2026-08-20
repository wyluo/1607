/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __HAL_UARTIP_V1_H__
#define __HAL_UARTIP_V1_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "reg_uartip_v1.h"

static inline uint32_t hal_uartip_r_masked_irq_reg(struct UART_T *reg_base)
{
    return reg_base->UARTMIS;
}
static inline uint32_t hal_uartip_r_irq_status(struct UART_T *reg_base)
{
    return reg_base->UARTRIS;
}
static inline uint32_t hal_uartip_r_irq_mask_status(struct UART_T *reg_base)
{
    return reg_base->UARTIMSC;
}
static inline uint32_t hal_uartip_r_fifo_en_status(struct UART_T *reg_base)
{
    return reg_base->UARTLCR_H | UARTLCR_H_FEN;
}
static inline uint32_t hal_uartip_r_busy_status(struct UART_T *reg_base)
{
    return reg_base->UARTFR & UARTFR_BUSY;
}
static inline uint32_t hal_uartip_r_uart_enable(struct UART_T *reg_base)
{
    return reg_base->UARTCR & UARTCR_UARTEN;
}
static inline uint32_t hal_uartip_r_uart_flag(struct UART_T *reg_base)
{
    return reg_base->UARTFR;
}
static inline int hal_uartip_r_readable_status(struct UART_T *reg_base)
{
    return !(reg_base->UARTFR & UARTFR_RXFE);
}
static inline int hal_uartip_r_writable_status(struct UART_T *reg_base)
{
    return !(reg_base->UARTFR & UARTFR_TXFF);
}
static inline uint8_t hal_uartip_r_single_char(struct UART_T *reg_base)
{
    return reg_base->UARTDR & UARTDR_LSB_MASK;
}
static inline uint8_t hal_uartip_r_rx_dma_en(struct UART_T *reg_base)
{
    return reg_base->UARTDMACR & UARTDMACR_RXDMAE;
}
static inline uint8_t hal_uartip_r_tx_dma_en(struct UART_T *reg_base)
{
    return reg_base->UARTDMACR & UARTDMACR_TXDMAE;
}
static inline uint32_t hal_uartip_r_uart_status(struct UART_T *reg_base)
{
    return reg_base->UARTRSR;
}
static inline uint32_t hal_uartip_r_rx_level(struct UART_T *reg_base)
{
    return GET_BITFIELD(reg_base->UARTIFLS, UARTIFLS_RXFIFO_LEVEL);
}
static inline uint32_t hal_uartip_r_tx_level(struct UART_T *reg_base)
{
    return GET_BITFIELD(reg_base->UARTIFLS, UARTIFLS_TXFIFO_LEVEL);
}
static inline uint32_t hal_uartip_w_back_lcr_h_reg(struct UART_T *reg_base)
{
    reg_base->UARTLCR_H = reg_base->UARTLCR_H;
    return 0;
}
static inline uint32_t hal_uartip_w_irq_clear_reg(struct UART_T *reg_base, uint32_t state)
{
    reg_base->UARTICR = state;
    return 0;
}
static inline uint32_t hal_uartip_w_irq_mask_status(struct UART_T *reg_base, uint32_t mask)
{
    reg_base->UARTIMSC = mask;
    return 0;
}
static inline uint32_t hal_uartip_w_clk_div(struct UART_T *reg_base, uint32_t over_sample_ratio, uint32_t ibrd)
{
    uint32_t over_sample_value;
    uint32_t over_sample_start;

    /* make sure the chip supports the UARTOVSAMP function */
    over_sample_value = reg_base->UARTOVSAMP;
    if (over_sample_value == 0) {
        /* Not supported, return directly */
        return 0;
    }

    if (over_sample_ratio == 16) {
        over_sample_start = over_sample_ratio / 2;
    } else {
        if (ibrd >= 2) {
            over_sample_start = over_sample_ratio / 2 - 1;
        } else {
            /* ibrd = 1 and will not be equal to 0, because the upper layer has judged */
            over_sample_start = over_sample_ratio / 2 - 2;
        }
    }
    reg_base->UARTOVSAMP = SET_BITFIELD(over_sample_value, UARTOVSAMP_RATIO, over_sample_ratio - 1);
    reg_base->UARTOVSAMPST = SET_BITFIELD(reg_base->UARTOVSAMPST, UARTOVSAMPST_START, over_sample_start);
    return 0;
}
static inline uint32_t hal_uartip_r_clk_div(struct UART_T *reg_base)
{
    uint32_t start_value;

    /* make sure the chip supports the UARTOVSAMP function */
    start_value = GET_BITFIELD(reg_base->UARTOVSAMP, UARTOVSAMP_RATIO);
    if (start_value == 0) {
        /* Not supported, restore to default value */
        start_value = 0xF;
    }
    return start_value + 1;
}
static inline uint32_t hal_uartip_w_baudrate_cfg(struct UART_T *reg_base, uint32_t div_int, uint32_t div_float)
{
    reg_base->UARTIBRD = div_int;
    reg_base->UARTFBRD = div_float;
    return 0;
}
static inline uint32_t hal_uartip_w_fifo_enable(struct UART_T *reg_base, bool en)
{
    if (en) {
        reg_base->UARTLCR_H |= UARTLCR_H_FEN;
    } else {
        reg_base->UARTLCR_H &= ~UARTLCR_H_FEN;
    }
    return 0;
}
static inline uint32_t hal_uartip_w_fifo_reset(struct UART_T *reg_base)
{
    reg_base->UARTLCR_H &= ~UARTLCR_H_FEN;
    return 0;
}
static inline uint32_t hal_uartip_w_uart_enable(struct UART_T *reg_base, bool en)
{
    if (en) {
        reg_base->UARTCR |= UARTCR_UARTEN;
    } else {
        reg_base->UARTCR &= ~UARTCR_UARTEN;
    }
    return 0;
}
static inline uint32_t hal_uartip_w_err_clear(struct UART_T *reg_base, uint32_t val)
{
    reg_base->UARTECR = val;
    return 0;
}
static inline uint32_t hal_uartip_w_mask_clear(struct UART_T *reg_base, uint32_t val)
{
    reg_base->UARTIMSC = val;
    return 0;
}
static inline uint32_t hal_uartip_w_irq_clear(struct UART_T *reg_base, uint32_t val)
{
    reg_base->UARTICR = val;
    return 0;
}
static inline uint32_t hal_uartip_w_rxext_reg(struct UART_T *reg_base, uint32_t val)
{
    reg_base->UARTRXEXT = val;
    return 0;
}
static inline uint32_t hal_uartip_w_lcr_reg(struct UART_T *reg_base, uint32_t lcr)
{
    reg_base->UARTLCR_H = lcr;
    return 0;
}
static inline uint32_t hal_uartip_w_dmacr_reg(struct UART_T *reg_base, uint32_t dmacr)
{
    reg_base->UARTDMACR = dmacr;
    return 0;
}
static inline uint32_t hal_uartip_w_fifo_level_reg(struct UART_T *reg_base, uint32_t tx_level, uint32_t rx_level)
{
    reg_base->UARTIFLS = UARTIFLS_TXFIFO_LEVEL(tx_level) | UARTIFLS_RXFIFO_LEVEL(rx_level);
    return 0;
}
static inline uint32_t hal_uartip_w_cr_reg(struct UART_T *reg_base, uint32_t cr)
{
    reg_base->UARTCR = cr;
    return 0;
}
static inline uint32_t hal_uartip_w_uart_pause(struct UART_T *reg_base, uint32_t type)
{
    uint32_t val = 0;

    if (type & UART_XFER_TYPE_TX) {
        val |= UARTCR_TXE;
    }
    if (type & UART_XFER_TYPE_RX) {
        val |= UARTCR_RXE;
    }
    reg_base->UARTCR &= ~val;

    return 0;
}
static inline uint32_t hal_uartip_w_uart_continue(struct UART_T *reg_base, uint32_t type)
{
    uint32_t val = 0;

    if (type & UART_XFER_TYPE_TX) {
        val |= UARTCR_TXE;
    }
    if (type & UART_XFER_TYPE_RX) {
        val |= UARTCR_RXE;
    }
    reg_base->UARTCR |= val;

    return 0;
}
static inline int hal_uartip_w_single_char(struct UART_T *reg_base, uint8_t val)
{
    reg_base->UARTDR = val;
    return 0;
}
static inline uint32_t hal_uartip_w_break_status(struct UART_T *reg_base, bool en)
{
    if (en) {
        reg_base->UARTLCR_H |= UARTLCR_H_BRK;
    } else {
        reg_base->UARTLCR_H &= ~UARTLCR_H_BRK;
    }
    return 0;
}
static inline uint32_t hal_uartip_w_sleep_reg(struct UART_T *reg_base, struct SAVED_UART_REGS_T *saved_uart_regs, uint32_t id)
{
    saved_uart_regs[id].UARTCR       = reg_base->UARTCR;
    saved_uart_regs[id].UARTLCR_H    = reg_base->UARTLCR_H;
    saved_uart_regs[id].UARTIMSC     = reg_base->UARTIMSC;
    saved_uart_regs[id].UARTIBRD     = reg_base->UARTIBRD;
    saved_uart_regs[id].UARTFBRD     = reg_base->UARTFBRD;
    saved_uart_regs[id].UARTIFLS     = reg_base->UARTIFLS;
    saved_uart_regs[id].UARTDMACR    = reg_base->UARTDMACR;
    saved_uart_regs[id].UARTILPR     = reg_base->UARTILPR;
    saved_uart_regs[id].UARTOVSAMP   = reg_base->UARTOVSAMP;
    saved_uart_regs[id].UARTOVSAMPST = reg_base->UARTOVSAMPST;
    saved_uart_regs[id].UARTRXEXT    = reg_base->UARTRXEXT;
    return 0;
}
static inline uint32_t hal_uartip_w_wakeup_reg(struct UART_T *reg_base, struct SAVED_UART_REGS_T *saved_uart_regs, uint32_t id)
{
    reg_base->UARTIMSC               = saved_uart_regs[id].UARTIMSC;
    reg_base->UARTIBRD               = saved_uart_regs[id].UARTIBRD;
    reg_base->UARTFBRD               = saved_uart_regs[id].UARTFBRD;
    reg_base->UARTIFLS               = saved_uart_regs[id].UARTIFLS;
    reg_base->UARTDMACR              = saved_uart_regs[id].UARTDMACR;
    reg_base->UARTILPR               = saved_uart_regs[id].UARTILPR;
    reg_base->UARTOVSAMP             = saved_uart_regs[id].UARTOVSAMP;
    reg_base->UARTOVSAMPST           = saved_uart_regs[id].UARTOVSAMPST;
    reg_base->UARTRXEXT              = saved_uart_regs[id].UARTRXEXT;
    // UARTLCR_H should be set after baud rate is set
    reg_base->UARTLCR_H              = saved_uart_regs[id].UARTLCR_H;
    // UARTCR should be set at last
    reg_base->UARTCR                 = saved_uart_regs[id].UARTCR;
    return 0;
}

#ifdef __cplusplus
}
#endif

#endif
