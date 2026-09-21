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
#ifndef __HAL_SPICAMIP_V1_H__
#define __HAL_SPICAMIP_V1_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "plat_types.h"
#include "reg_spicamip_v1.h"

static inline uint8_t spicamip_w_ctrl_reg(struct SPICAM_T *reg_base, uint32_t ctrl)
{
    reg_base->SPICAM_00_CTRL |= ctrl;
    return 0;
}

static inline uint32_t spicamip_r_ctrl_reg(struct SPICAM_T *reg_base)
{
    return (reg_base->SPICAM_00_CTRL & ~SPICAMIP_REG_ENB_MASK);
}

static inline uint8_t spicamip_w_debug_monitor(struct SPICAM_T *reg_base, int debug)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_CTRL;
    val &= ~SPICAMIP_REG_DB_MUX_MASK;
    val |= SPICAMIP_REG_DB_MUX(debug);
    reg_base->SPICAM_00_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_irqmode(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_CTRL;
    if (enable)
        val |= SPICAMIP_REG_IRQ_MODE_MASK;
    else
        val &= ~SPICAMIP_REG_IRQ_MODE_MASK;
    reg_base->SPICAM_00_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_set_intrmask(struct SPICAM_T *reg_base, uint32_t mask)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_CTRL;
    val |= mask;
    reg_base->SPICAM_00_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_clear_intrmask(struct SPICAM_T *reg_base, uint32_t mask)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_CTRL;
    val &= ~mask;
    reg_base->SPICAM_00_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_clr_errintr(struct SPICAM_T *reg_base)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_CTRL;
    val |= SPICAMIP_REG_ERR_CLR_MASK;
    reg_base->SPICAM_00_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_clr_framdoneintr(struct SPICAM_T *reg_base)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_CTRL;
    val |= SPICAMIP_REG_FRM_DONE_CLR_MASK;
    reg_base->SPICAM_00_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_clr_allintr(struct SPICAM_T *reg_base)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_CTRL;
    val |= SPICAMIP_INT_CLR_ALL;
    reg_base->SPICAM_00_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_clrreg(struct SPICAM_T *reg_base)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_CTRL;
    val |= SPICAMIP_REG_CLR_MASK;
    reg_base->SPICAM_00_CTRL = val;
    return 0;
}

static inline bool spicamip_r_enable_ip(struct SPICAM_T *reg_base)
{
    return !!(reg_base->SPICAM_00_CTRL & SPICAMIP_REG_ENB_MASK);
}

static inline uint8_t spicamip_w_enable_ip(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_CTRL;
    if (enable)
        val |= SPICAMIP_REG_ENB_MASK;
    else
        val &= ~SPICAMIP_REG_ENB_MASK;
    reg_base->SPICAM_00_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_spictrl_reg(struct SPICAM_T *reg_base, uint32_t spictrl)
{
    reg_base->SPICAM_04_SPICTRL = spictrl;
    return 0;
}

static inline uint32_t spicamip_r_spictrl_reg(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_04_SPICTRL;
}

static inline uint8_t spicamip_w_frameformat(struct SPICAM_T *reg_base, int format)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_SPICTRL;
    if (format)
        val |= SPICAMIP_REG_FRM_MODE_MASK;
    else
        val &= ~SPICAMIP_REG_FRM_MODE_MASK;
    reg_base->SPICAM_04_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_pixelformat(struct SPICAM_T *reg_base, int pix_frm)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_SPICTRL;
    val &= ~SPICAMIP_REG_PIX_FMT_MASK;
    val |= SPICAMIP_REG_PIX_FMT(pix_frm);
    reg_base->SPICAM_04_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_datasequence(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_SPICTRL;
    if (enable)
        val &= ~SPICAMIP_REG_DATA_SEQUENCE_MASK;
    else
        val |= SPICAMIP_REG_DATA_SEQUENCE_MASK;
    reg_base->SPICAM_04_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_bitorder(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_SPICTRL;
    if (enable)
        val |= SPICAMIP_REG_MSB_FIRST_MASK;
    else
        val &= ~SPICAMIP_REG_MSB_FIRST_MASK;
    reg_base->SPICAM_04_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_wirenum(struct SPICAM_T *reg_base, int wire_num)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_SPICTRL;
    val &= ~SPICAMIP_REG_WIRE_NUM_MASK;
    val |= SPICAMIP_REG_WIRE_NUM(wire_num);
    reg_base->SPICAM_04_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_spicpha(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_SPICTRL;
    if (enable)
        val |= SPICAMIP_REG_SPI_CPHA_MASK;
    else
        val &= ~SPICAMIP_REG_SPI_CPHA_MASK;
    reg_base->SPICAM_04_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_spicpol(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_SPICTRL;
    if (enable)
        val |= SPICAMIP_REG_SPI_CPOL_MASK;
    else
        val &= ~SPICAMIP_REG_SPI_CPOL_MASK;
    reg_base->SPICAM_04_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_ddrmode(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_SPICTRL;
    if (enable)
        val |= SPICAMIP_REG_DDR_MODE_MASK;
    else
        val &= ~SPICAMIP_REG_DDR_MODE_MASK;
    reg_base->SPICAM_04_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_startframe(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_SPICTRL;
    if (enable)
        val |= SPICAMIP_REG_START_FRM_MASK;
    else
        val &= ~SPICAMIP_REG_START_FRM_MASK;
    reg_base->SPICAM_04_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_picsize_reg(struct SPICAM_T *reg_base, uint32_t picsize)
{
    reg_base->SPICAM_08_PICSIZE = picsize;
    return 0;
}

static inline uint32_t spicamip_r_picsize_reg(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_08_PICSIZE;
}

static inline uint8_t spicamip_w_picsizewid(struct SPICAM_T *reg_base, int wid)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_PICSIZE;
    val &= ~SPICAMIP_REG_PIC_WID_MASK;
    val |= SPICAMIP_REG_PIC_WID(wid);
    reg_base->SPICAM_08_PICSIZE = val;
    return 0;
}

static inline uint8_t spicamip_w_picsizehigh(struct SPICAM_T *reg_base, int high)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_PICSIZE;
    val &= ~SPICAMIP_REG_PIC_HIGT_MASK;
    val |= SPICAMIP_REG_PIC_HIGT(high);
    reg_base->SPICAM_08_PICSIZE = val;
    return 0;
}

static inline uint16_t spicamip_r_picsizewid(struct SPICAM_T *reg_base)
{
    return (uint16_t)(reg_base->SPICAM_08_PICSIZE & SPICAMIP_REG_PIC_WID_MASK);
}

static inline uint16_t spicamip_r_picsizehigh(struct SPICAM_T *reg_base)
{
    return (uint16_t)(reg_base->SPICAM_08_PICSIZE >> SPICAMIP_REG_PIC_HIGT_SHIFT);
}

static inline uint32_t spicamip_r_dmaburst(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_0C_DMABURST;
}

static inline uint8_t spicamip_w_dmaburst(struct SPICAM_T *reg_base, int burst)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_0C_DMABURST;
    val &= ~SPICAMIP_REG_NX_BURST_MASK;
    val |= SPICAMIP_REG_NX_BURST(burst);
    reg_base->SPICAM_0C_DMABURST = val;
    return 0;
}

static inline uint8_t spicamip_w_dmaaddr0(struct SPICAM_T *reg_base, int addr)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_10_ADDR0;
    val &= ~SPICAMIP_REG_DMA_ADDR0_MASK;
    val |= SPICAMIP_REG_DMA_ADDR0(addr);
    reg_base->SPICAM_10_ADDR0 = val;
    return 0;
}

static inline uint32_t spicamip_r_dmaaddr0(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_10_ADDR0;
}

static inline uint8_t spicamip_w_dmaaddr1(struct SPICAM_T *reg_base, int addr)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_14_ADDR1;
    val &= ~SPICAMIP_REG_DMA_ADDR1_MASK;
    val |= SPICAMIP_REG_DMA_ADDR1(addr);
    reg_base->SPICAM_14_ADDR1 = val;
    return 0;
}

static inline uint32_t spicamip_r_dmaaddr1(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_14_ADDR1;
}

static inline uint8_t spicamip_r_masked_intrstatus(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_18_INTR;
}

#ifdef __cplusplus
}
#endif

#endif /* __HAL_SPICAMIP_V1_H__ */
