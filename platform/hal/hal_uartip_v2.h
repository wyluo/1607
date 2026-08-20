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
#ifndef __HAL_UARTIP_V2_H__
#define __HAL_UARTIP_V2_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "reg_uartip_v2.h"

enum HAL_UART_IID_T {
    HAL_UART_MODEM_STS          = 0,
    HAL_UART_NO_INT_PENDING     = 1,
    HAL_UART_THR_EMPTY          = 2,
    HAL_UART_RXDATA_AVAILABLE   = 4,
    HLA_UART_RXLINE_STATUS      = 6,
    HAL_UART_BUSY_DETECT        = 7,
    HAL_UART_CHARACTER_TIMEOUT  = 12,
};

// UART Irq Bit Mask Define For Compatibility
#define UARTIP_IRQ_RIM_MASK          (1 << 0)
#define UARTIP_IRQ_CTSM_MASK         (1 << 1)
#define UARTIP_IRQ_DCDM_MASK         (1 << 2)
#define UARTIP_IRQ_DSRM_MASK         (1 << 3)
#define UARTIP_IRQ_RX_MASK           (1 << 4)
#define UARTIP_IRQ_TX_MASK           (1 << 5)
#define UARTIP_IRQ_RT_MASK           (1 << 6)
#define UARTIP_IRQ_FE_MASK           (1 << 7)
#define UARTIP_IRQ_PE_MASK           (1 << 8)
#define UARTIP_IRQ_BE_MASK           (1 << 9)
#define UARTIP_IRQ_OE_MASK           (1 << 10)

// UART Irq Bit Shift Define For Compatibility
#define UARTIP_IRQ_RIM_SHIFT         (0)
#define UARTIP_IRQ_CTSM_SHIFT        (1)
#define UARTIP_IRQ_DCDM_SHIFT        (2)
#define UARTIP_IRQ_DSRM_SHIFT        (3)
#define UARTIP_IRQ_RX_SHIFT          (4)
#define UARTIP_IRQ_TX_SHIFT          (5)
#define UARTIP_IRQ_RT_SHIFT          (6)
#define UARTIP_IRQ_FE_SHIFT          (7)
#define UARTIP_IRQ_PE_SHIFT          (8)
#define UARTIP_IRQ_BE_SHIFT          (9)
#define UARTIP_IRQ_OE_SHIFT          (10)

// UART Flag Bit Shift Define For Compatibility
#define UARTIP_FLAG_CTS_SHIFT        (0)
#define UARTIP_FLAG_DSR_SHIFT        (1)
#define UARTIP_FLAG_DCD_SHIFT        (2)
#define UARTIP_FLAG_BUSY_SHIFT       (3)
#define UARTIP_FLAG_RXFE_SHIFT       (4)
#define UARTIP_FLAG_TXFF_SHIFT       (5)
#define UARTIP_FLAG_RXFF_SHIFT       (6)
#define UARTIP_FLAG_TXFE_SHIFT       (7)
#define UARTIP_FLAG_RI_SHIFT         (8)

// UART Status Bit Shift Define For Compatibility
#define UARTIP_STATUS_FE_SHIFT       (0)
#define UARTIP_STATUS_PE_SHIFT       (1)
#define UARTIP_STATUS_BE_SHIFT       (2)
#define UARTIP_STATUS_OE_SHIFT       (3)

#if (CHIP_UART_VER >= 3)
#define SAMPLE_MIDPOINT_IN_DIV16     (9)
#define SAMPLE_MIDPOINT_IN_DIV8      (5)
#endif

static inline uint32_t hal_uartip_r_iir_reg(struct UART_T *reg_base)
{
    return reg_base->UARTIIR;
}
static inline uint32_t hal_uartip_r_lcr_reg(struct UART_T *reg_base)
{
    return reg_base->UARTLCR;
}
static inline uint32_t hal_uartip_r_lsr_reg(struct UART_T *reg_base)
{
    return reg_base->UARTLSR;
}
static inline uint32_t hal_uartip_r_msr_reg(struct UART_T *reg_base)
{
    return reg_base->UARTMSR;
}
static inline uint32_t hal_uartip_r_usr_reg(struct UART_T *reg_base)
{
    return reg_base->UARTUSR;
}
static inline uint32_t hal_uartip_r_fifo_en_status(struct UART_T *reg_base)
{
    return reg_base->UARTSFE & UARTSFE_FIFO_EN;
}
static inline uint32_t hal_uartip_r_busy_status(struct UART_T *reg_base)
{
    return reg_base->UARTUSR & UARTUSR_BUSY;
}
static inline int hal_uartip_r_readable_status(struct UART_T *reg_base)
{
    return reg_base->UARTUSR & UARTUSR_RFNE;
}
static inline int hal_uartip_r_writable_status(struct UART_T *reg_base)
{
    return reg_base->UARTUSR & UARTUSR_TFNF;
}
static inline uint8_t hal_uartip_r_single_char(struct UART_T *reg_base)
{
    return reg_base->UARTRBR & UARTRBR_LSB_MASK;
}
static inline uint32_t hal_uartip_r_irq_en_status(struct UART_T *reg_base)
{
    return reg_base->UARTIER;
}
static inline uint32_t hal_uartip_r_rx_level(struct UART_T *reg_base)
{
    return GET_BITFIELD(reg_base->UARTSRT, UARTSRT_RXFIFO_LEVEL);
}
static inline uint32_t hal_uartip_r_tx_level(struct UART_T *reg_base)
{
    return GET_BITFIELD(reg_base->UARTSTET, UARTSTET_TXFIFO_LEVEL);
}
static inline uint32_t hal_uartip_r_uart_flag(struct UART_T *reg_base)
{
    uint32_t usr;
    uint32_t flag = 0;

    usr = reg_base->UARTUSR;

    flag |= ((!!(usr & UARTUSR_BUSY)) << UARTIP_FLAG_BUSY_SHIFT);
    flag |= (( !(usr & UARTUSR_RFNE)) << UARTIP_FLAG_RXFE_SHIFT);
    flag |= (( !(usr & UARTUSR_TFNF)) << UARTIP_FLAG_TXFF_SHIFT);
    flag |= ((!!(usr & UARTUSR_RFF))  << UARTIP_FLAG_RXFF_SHIFT);
    flag |= ((!!(usr & UARTUSR_TFE))  << UARTIP_FLAG_TXFE_SHIFT);

    return flag;
}
static inline uint32_t hal_uartip_r_uart_status(struct UART_T *reg_base)
{
    uint32_t lsr;
    uint32_t status = 0;

    lsr = reg_base->UARTLSR;

    status |= ((!!(lsr & UARTLSR_OE)) << UARTIP_STATUS_OE_SHIFT);
    status |= ((!!(lsr & UARTLSR_PE)) << UARTIP_STATUS_PE_SHIFT);
    status |= ((!!(lsr & UARTLSR_FE)) << UARTIP_STATUS_FE_SHIFT);
    status |= ((!!(lsr & UARTLSR_BE)) << UARTIP_STATUS_BE_SHIFT);

    return status;
}
static inline uint32_t hal_uartip_r_irq_mask_status(struct UART_T *reg_base)
{
    uint32_t ier;
    uint32_t mask = 0;

    ier = reg_base->UARTIER;

    if (ier & UARTIER_ELSI) {
        mask |= UARTIP_IRQ_OE_MASK;
        mask |= UARTIP_IRQ_BE_MASK;
        mask |= UARTIP_IRQ_PE_MASK;
        mask |= UARTIP_IRQ_FE_MASK;
    }
    if (ier & UARTIER_ERBTO) {
        mask |= UARTIP_IRQ_RT_MASK;
    }
    if (ier & UARTIER_ERBFI) {
        mask |= UARTIP_IRQ_RX_MASK;
    }
    if ((ier & UARTIER_PTIME) && (ier & UARTIER_ETBEI)) {
        mask |= UARTIP_IRQ_TX_MASK;
    }
    if (ier & UARTIER_EDSSI) {
        mask |= UARTIP_IRQ_DSRM_MASK;
        mask |= UARTIP_IRQ_DCDM_MASK;
        mask |= UARTIP_IRQ_CTSM_MASK;
        mask |= UARTIP_IRQ_RIM_MASK;
    }

    return mask;
}
static inline uint32_t hal_uartip_r_irq_status(struct UART_T *reg_base)
{
    uint32_t iir, lsr;
    uint32_t irq = 0;

    iir = reg_base->UARTIIR;
    lsr = reg_base->UARTLSR;

    irq |= ((!!(lsr & UARTLSR_OE))  << UARTIP_IRQ_OE_SHIFT);
    irq |= ((!!(lsr & UARTLSR_PE))  << UARTIP_IRQ_PE_SHIFT);
    irq |= ((!!(lsr & UARTLSR_FE))  << UARTIP_IRQ_FE_SHIFT);
    irq |= ((!!(lsr & UARTLSR_BE))  << UARTIP_IRQ_BE_SHIFT);

    if ((iir & UARTIIR_IID_MASK) == HAL_UART_CHARACTER_TIMEOUT) {
        irq |= (UARTIIR_IID_RT << UARTIP_IRQ_RT_SHIFT);
    } else if ((iir & UARTIIR_IID_MASK) == HAL_UART_THR_EMPTY) {
        irq |= (UARTIIR_IID_TX << UARTIP_IRQ_TX_SHIFT);
    } else if ((iir & UARTIIR_IID_MASK) == HAL_UART_RXDATA_AVAILABLE){
        irq |= (UARTIIR_IID_RX << UARTIP_IRQ_RX_SHIFT);
    }

    return irq;
}
static inline uint32_t hal_uartip_w_clk_div(struct UART_T *reg_base, uint32_t over_sample_ratio, uint32_t ibrd)
{
    uint32_t bit_time;
    (void)ibrd;

    bit_time = reg_base->UARTBITTIME;
    if (over_sample_ratio == 16) {
        bit_time |= UARTBITTIME_TX_16 | UARTBITTIME_RX_16;
#if (CHIP_UART_VER >= 3)
        reg_base->UARTRX_SAMPLE = SAMPLE_MIDPOINT_IN_DIV16;
#endif
    } else if (over_sample_ratio == 8) {
        bit_time &= ~(UARTBITTIME_TX_16 | UARTBITTIME_RX_16);
#if (CHIP_UART_VER >= 3)
        reg_base->UARTRX_SAMPLE = SAMPLE_MIDPOINT_IN_DIV8;
#endif
    }

    reg_base->UARTBITTIME = bit_time;

    return 0;
}
static inline uint32_t hal_uartip_r_clk_div(struct UART_T *reg_base)
{
    uint32_t bit_time;

    bit_time = reg_base->UARTBITTIME;
    if (bit_time & UARTBITTIME_TX_16) {
        bit_time = 16;
    } else {
        bit_time = 8;
    }

    return bit_time;
}
static inline uint32_t hal_uartip_w_baudrate_cfg(struct UART_T *reg_base, uint32_t div_int, uint32_t div_float)
{
    reg_base->UARTDLF = div_float;
    reg_base->UARTLCR |= UARTLCR_H_DLAB;
    reg_base->UARTDLL = div_int & UARTDLL_LSB_MASK;
    reg_base->UARTDLH = (div_int >> 8) & UARTDLH_LSB_MASK;
    reg_base->UARTLCR &= ~UARTLCR_H_DLAB;
    return 0;
}
static inline uint32_t hal_uartip_w_en_flow_controller(struct UART_T *reg_base, bool en)
{
    if (en) {
        reg_base->UARTBITTIME |= UARTBITTIME_FLOW_CTRL;
    } else {
        reg_base->UARTBITTIME &= ~UARTBITTIME_FLOW_CTRL;
    }
    return 0;
}
static inline uint32_t hal_uartip_w_fifo_enable(struct UART_T *reg_base, bool en)
{
    if (en) {
        reg_base->UARTSFE = UARTSFE_FIFOE;
    } else {
        reg_base->UARTSFE = ~UARTSFE_FIFOE;
    }
    return 0;
}
static inline uint32_t hal_uartip_w_fifo_reset(struct UART_T *reg_base)
{
    reg_base->UARTSFE = ~UARTSFE_FIFOE;
    reg_base->UARTSRR = UARTSRR_XFR | UARTSRR_RFR;
    return 0;
}

#if (CHIP_UART_VER >= 3)
static inline uint8_t hal_uartip_r_rx_dma_en(struct UART_T *reg_base)
{
    return reg_base->UARTOPEN & UARTOPEN_DMARX_EN;
}
static inline uint8_t hal_uartip_r_tx_dma_en(struct UART_T *reg_base)
{
    return reg_base->UARTOPEN & UARTOPEN_DMATX_EN;
}
static inline uint32_t hal_uartip_w_uart_enable(struct UART_T *reg_base, bool en)
{
    if (en) {
        reg_base->UARTOPEN |= UARTOPEN_EN | UARTOPEN_RX_EN | UARTOPEN_TX_EN;
    } else {
        reg_base->UARTOPEN &= ~(UARTOPEN_EN | UARTOPEN_RX_EN | UARTOPEN_TX_EN);
    }
    return 0;
}
static inline uint32_t hal_uartip_w_uart_dma_enable(struct UART_T *reg_base, bool dmatx_en, bool dmarx_en)
{
    if (dmatx_en) {
        reg_base->UARTOPEN |= UARTOPEN_DMATX_EN;
    } else {
        reg_base->UARTOPEN &= ~UARTOPEN_DMATX_EN;
    }
    if (dmarx_en) {
        reg_base->UARTOPEN |= UARTOPEN_DMARX_EN;
    } else {
        reg_base->UARTOPEN &= ~UARTOPEN_DMARX_EN;
    }
    return 0;
}
static inline uint32_t hal_uartip_w_uart_rx_timeout(struct UART_T *reg_base, uint32_t timeout)
{
    reg_base->UARTRX_TIMEOUT = timeout;
    return 0;
}
#endif

static inline uint32_t hal_uartip_w_lcr_reg(struct UART_T *reg_base, uint32_t lcr)
{
    reg_base->UARTLCR = lcr;
    return 0;
}
static inline uint32_t hal_uartip_w_fcr_reg(struct UART_T *reg_base, uint32_t fcr)
{
    reg_base->UARTFCR = fcr;
    return 0;
}
static inline uint32_t hal_uartip_w_irq_en_reg(struct UART_T *reg_base, uint32_t irq_en)
{
    reg_base->UARTIER = irq_en;
    return 0;
}
static inline uint32_t hal_uartip_w_flow_ctrl_en(struct UART_T *reg_base, bool en)
{
    if (en) {
        reg_base->UARTMCR |= (UARTMCR_AFCE | UARTMCR_RTS);
    } else {
        reg_base->UARTMCR &= ~(UARTMCR_AFCE | UARTMCR_RTS);
    }
    return 0;
}
static inline int hal_uartip_w_single_char(struct UART_T *reg_base, uint8_t w_val)
{
    reg_base->UARTTHR = w_val;
    return 0;
}
static inline uint32_t hal_uartip_w_break_status(struct UART_T *reg_base, bool en)
{
    if (en) {
        reg_base->UARTLCR |= UARTLCR_H_BREAK;
    } else {
        reg_base->UARTLCR &= ~UARTLCR_H_BREAK;
    }
    return 0;
}
static inline uint32_t hal_uartip_w_fifo_level_reg(struct UART_T *reg_base, uint32_t tx_level, uint32_t rx_level)
{
    reg_base->UARTSRT = rx_level;
    reg_base->UARTSTET = tx_level;
    return 0;
}
static inline uint32_t hal_uartip_w_sleep_reg(struct UART_T *reg_base, struct SAVED_UART_REGS_T *saved_uart_regs, uint32_t id)
{
    saved_uart_regs[id].UARTMCR   = reg_base->UARTMCR;
    saved_uart_regs[id].UARTLCR   = reg_base->UARTLCR;
    saved_uart_regs[id].UARTIER   = reg_base->UARTIER;
    reg_base->UARTLCR = saved_uart_regs[id].UARTLCR | UARTLCR_H_DLAB;
    saved_uart_regs[id].UARTDLL   = reg_base->UARTDLL;
    saved_uart_regs[id].UARTDLH   = reg_base->UARTDLH;
    reg_base->UARTLCR = saved_uart_regs[id].UARTLCR;
    saved_uart_regs[id].UARTDLF   = reg_base->UARTDLF;
    saved_uart_regs[id].UARTSRT   = reg_base->UARTSRT;
    saved_uart_regs[id].UARTSTET  = reg_base->UARTSTET;
    saved_uart_regs[id].UARTSDMAM = reg_base->UARTSDMA;
    saved_uart_regs[id].UARTSFE   = reg_base->UARTSFE;
    saved_uart_regs[id].UARTBITTIME = reg_base->UARTBITTIME;
#if (CHIP_UART_VER >= 3)
    saved_uart_regs[id].UARTOPEN = reg_base->UARTOPEN;
    saved_uart_regs[id].UARTRX_TIMEOUT = reg_base->UARTRX_TIMEOUT;
    saved_uart_regs[id].UARTRX_SAMPLE = reg_base->UARTRX_SAMPLE;
#endif
    return 0;
}
static inline uint32_t hal_uartip_w_wakeup_reg(struct UART_T *reg_base, struct SAVED_UART_REGS_T *saved_uart_regs, uint32_t id)
{
    reg_base->UARTMCR  = saved_uart_regs[id].UARTMCR;
    reg_base->UARTLCR  = saved_uart_regs[id].UARTLCR | UARTLCR_H_DLAB;
    reg_base->UARTSRT  = saved_uart_regs[id].UARTSRT;
    reg_base->UARTSTET = saved_uart_regs[id].UARTSTET;
    reg_base->UARTSDMA = saved_uart_regs[id].UARTSDMAM;
    reg_base->UARTSFE  = saved_uart_regs[id].UARTSFE;
    reg_base->UARTDLL  = saved_uart_regs[id].UARTDLL;
    reg_base->UARTDLH  = saved_uart_regs[id].UARTDLH;
    reg_base->UARTLCR  = saved_uart_regs[id].UARTLCR;
    reg_base->UARTDLF  = saved_uart_regs[id].UARTDLF;
    reg_base->UARTIER  = saved_uart_regs[id].UARTIER;
    reg_base->UARTBITTIME  = saved_uart_regs[id].UARTBITTIME;
#if (CHIP_UART_VER >= 3)
    reg_base->UARTOPEN  = saved_uart_regs[id].UARTOPEN;
    reg_base->UARTRX_TIMEOUT  = saved_uart_regs[id].UARTRX_TIMEOUT;
    reg_base->UARTRX_SAMPLE  = saved_uart_regs[id].UARTRX_SAMPLE;
#endif
    return 0;
}
static inline uint32_t hal_uartip_w_irq_clear_reg(struct UART_T *reg_base, uint32_t irq)
{
    if (irq & UARTIP_IRQ_OE_MASK || irq & UARTIP_IRQ_BE_MASK || irq & UARTIP_IRQ_PE_MASK || irq & UARTIP_IRQ_FE_MASK) {
        reg_base->UARTLSR;
    }
    if (irq & UARTIP_IRQ_RT_MASK || irq & UARTIP_IRQ_RX_MASK || irq & UARTIP_IRQ_TX_MASK) {
        reg_base->UARTIIR;
    }
    if (irq & UARTIP_IRQ_DSRM_MASK || irq & UARTIP_IRQ_DCDM_MASK || irq & UARTIP_IRQ_CTSM_MASK || irq & UARTIP_IRQ_RIM_MASK) {
        reg_base->UARTMSR;
    }

    return 0;
}
static inline uint32_t hal_uartip_w_irq_mask_status(struct UART_T *reg_base, uint32_t mask)
{
    uint32_t ier = 0;

    if (mask & UARTIP_IRQ_OE_MASK || mask & UARTIP_IRQ_BE_MASK || mask & UARTIP_IRQ_PE_MASK || mask & UARTIP_IRQ_FE_MASK) {
        ier |= UARTIER_ELSI;
    }
    if (mask & UARTIP_IRQ_RT_MASK) {
        ier |= UARTIER_ERBTO;
    }
    if (mask & UARTIP_IRQ_RX_MASK) {
        ier |= UARTIER_ERBFI;
    }
    if (mask & UARTIP_IRQ_TX_MASK) {
        ier |= UARTIER_ETBEI;
    }
    if (mask & UARTIP_IRQ_DSRM_MASK || mask & UARTIP_IRQ_DCDM_MASK || mask & UARTIP_IRQ_CTSM_MASK || mask & UARTIP_IRQ_RIM_MASK) {
        ier |= UARTIER_EDSSI;
    }

    ier |= UARTIER_PTIME;
    reg_base->UARTIER = ier;

    return 0;
}

#ifdef __cplusplus
}
#endif

#endif
