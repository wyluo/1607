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
#ifndef __REG_SPICAMIP_V1_H__
#define __REG_SPICAMIP_V1_H__

#include "plat_types.h"

struct SPICAM_T {
    __IO uint32_t SPICAM_00_CTRL;
    __IO uint32_t SPICAM_04_SPICTRL;
    __IO uint32_t SPICAM_08_PICSIZE;
    __IO uint32_t SPICAM_0C_DMABURST;
    __IO uint32_t SPICAM_10_ADDR0;
    __IO uint32_t SPICAM_14_ADDR1;
    __I uint32_t SPICAM_18_INTR;
};

struct SAVED_SPICAM_REGS_T {
    uint32_t SPICAM_00_CTRL;
    uint32_t SPICAM_04_SPICTRL;
    uint32_t SPICAM_08_PICSIZE;
    uint32_t SPICAM_0C_DMABURST;
    uint32_t SPICAM_10_ADDR0;
    uint32_t SPICAM_14_ADDR1;
};

#define SPICAMIP_REG_NX_BURST_VAL           0x01

/* reg_00 debug monitor register definitions, intr mask register definitions, ip enable register definitions*/
#define SPICAMIP_REG_DB_MUX(n)              (((n)&0xF) << SPICAMIP_REG_DB_MUX_SHIFT)
#define SPICAMIP_REG_DB_MUX_MASK            (0xF << SPICAMIP_REG_DB_MUX_SHIFT)
#define SPICAMIP_REG_DB_MUX_SHIFT           (12)
#define SPICAMIP_REG_IRQ_MODE_MASK          (1 << SPICAMIP_REG_IRQ_MODE_SHIFT)
#define SPICAMIP_REG_IRQ_MODE_SHIFT         (10)
#define SPICAMIP_INT_MASK_TIME_OUT_MASK     (1 << SPICAMIP_INT_MASK_TIME_OUT_SHIFT)
#define SPICAMIP_INT_MASK_TIME_OUT_SHIFT    (9)
#define SPICAMIP_INT_MASK_CRC_ERR_MASK      (1 << SPICAMIP_INT_MASK_CRC_ERR_SHIFT)
#define SPICAMIP_INT_MASK_CRC_ERR_SHIFT     (8)
#define SPICAMIP_INT_MASK_OVERFLOW_MASK     (1 << SPICAMIP_INT_MASK_OVERFLOW_SHIFT)
#define SPICAMIP_INT_MASK_OVERFLOW_SHIFT    (7)
#define SPICAMIP_INT_MASK_RESP_ERR_MASK     (1 << SPICAMIP_INT_MASK_RESP_ERR_SHIFT)
#define SPICAMIP_INT_MASK_RESP_ERR_SHIFT    (6)
#define SPICAMIP_INT_MASK_FRM_ERR_MASK      (1 << SPICAMIP_INT_MASK_FRM_ERR_SHIFT)
#define SPICAMIP_INT_MASK_FRM_ERR_SHIFT     (5)
#define SPICAMIP_INT_MASK_FRM_DONE_MASK     (1 << SPICAMIP_INT_MASK_FRM_DONE_SHIFT)
#define SPICAMIP_INT_MASK_FRM_DONE_SHIFT    (4)
#define SPICAMIP_REG_ERR_CLR_MASK           (1 << SPICAMIP_REG_ERR_CLR_SHIFT)
#define SPICAMIP_REG_ERR_CLR_SHIFT          (3)
#define SPICAMIP_REG_FRM_DONE_CLR_MASK      (1 << SPICAMIP_REG_FRM_DONE_CLR_SHIFT)
#define SPICAMIP_REG_FRM_DONE_CLR_SHIFT     (2)
#define SPICAMIP_REG_CLR_MASK               (1 << SPICAMIP_REG_CLR_SHIFT)
#define SPICAMIP_REG_CLR_SHIFT              (1)
#define SPICAMIP_REG_ENB_MASK               (1 << SPICAMIP_REG_ENB_SHIFT)
#define SPICAMIP_REG_ENB_SHIFT              (0)
#define SPICAMIP_INT_CLR_ALL \
    (SPICAMIP_REG_ERR_CLR_MASK | \
     SPICAMIP_REG_FRM_DONE_CLR_MASK)
#define SPICAMIP_INT_MASK_ALL \
    (SPICAMIP_INT_MASK_TIME_OUT_MASK | \
     SPICAMIP_INT_MASK_CRC_ERR_MASK | \
     SPICAMIP_INT_MASK_OVERFLOW_MASK | \
     SPICAMIP_INT_MASK_RESP_ERR_MASK | \
     SPICAMIP_INT_MASK_FRM_ERR_MASK | \
     SPICAMIP_INT_MASK_FRM_DONE_MASK)
#define SPICAMIP_INT_MASK_ERROR_MASK \
    (SPICAMIP_INT_MASK_TIME_OUT_MASK | \
     SPICAMIP_INT_MASK_CRC_ERR_MASK | \
     SPICAMIP_INT_MASK_OVERFLOW_MASK | \
     SPICAMIP_INT_MASK_RESP_ERR_MASK | \
     SPICAMIP_INT_MASK_FRM_ERR_MASK)

/* reg_04 spi camera control register definitions*/
#define SPICAMIP_REG_FRM_MODE_MASK          (1 << SPICAMIP_REG_FRM_MODE_SHIFT)
#define SPICAMIP_REG_FRM_MODE_SHIFT         (10)
#define SPICAMIP_REG_PIX_FMT(n)             (((n)&0x3) << SPICAMIP_REG_PIX_FMT_SHIFT)
#define SPICAMIP_REG_PIX_FMT_MASK           (0x3 << SPICAMIP_REG_PIX_FMT_SHIFT)
#define SPICAMIP_REG_PIX_FMT_SHIFT          (8)
#define SPICAMIP_REG_DATA_SEQUENCE_MASK     (1 << SPICAMIP_REG_DATA_SEQUENCE_SHIFT)
#define SPICAMIP_REG_DATA_SEQUENCE_SHIFT    (7)
#define SPICAMIP_REG_MSB_FIRST_MASK         (1 << SPICAMIP_REG_MSB_FIRST_SHIFT)
#define SPICAMIP_REG_MSB_FIRST_SHIFT        (6)
#define SPICAMIP_REG_WIRE_NUM(n)            (((n)&0x3) << SPICAMIP_REG_WIRE_NUM_SHIFT)
#define SPICAMIP_REG_WIRE_NUM_MASK          (0x3 << SPICAMIP_REG_WIRE_NUM_SHIFT)
#define SPICAMIP_REG_WIRE_NUM_SHIFT         (4)
#define SPICAMIP_REG_SPI_CPHA_MASK          (1 << SPICAMIP_REG_SPI_CPHA_SHIFT)
#define SPICAMIP_REG_SPI_CPHA_SHIFT         (3)
#define SPICAMIP_REG_SPI_CPOL_MASK          (1 << SPICAMIP_REG_SPI_CPOL_SHIFT)
#define SPICAMIP_REG_SPI_CPOL_SHIFT         (2)
#define SPICAMIP_REG_DDR_MODE_MASK          (1 << SPICAMIP_REG_DDR_MODE_SHIFT)
#define SPICAMIP_REG_DDR_MODE_SHIFT         (1)
#define SPICAMIP_REG_START_FRM_MASK         (1 << SPICAMIP_REG_START_FRM_SHIFT)
#define SPICAMIP_REG_START_FRM_SHIFT        (0)

/* reg_08 receiver picture width high register definitions*/
#define SPICAMIP_REG_PIC_HIGT(n)            (((n)&0xFFFF) << SPICAMIP_REG_PIC_HIGT_SHIFT)
#define SPICAMIP_REG_PIC_HIGT_MASK          (0xFFFF << SPICAMIP_REG_PIC_HIGT_SHIFT)
#define SPICAMIP_REG_PIC_HIGT_SHIFT         (16)
#define SPICAMIP_REG_PIC_WID(n)             (((n)&0xFFFF) << SPICAMIP_REG_PIC_WID_SHIFT)
#define SPICAMIP_REG_PIC_WID_MASK           (0xFFFF << SPICAMIP_REG_PIC_WID_SHIFT)
#define SPICAMIP_REG_PIC_WID_SHIFT          (0)

/* reg_0C dma burst register definitions*/
#define SPICAMIP_REG_NX_BURST(n)            (((n)&0x7) << SPICAMIP_REG_NX_BURST_SHIFT)
#define SPICAMIP_REG_NX_BURST_MASK          (0x7 << SPICAMIP_REG_NX_BURST_SHIFT)
#define SPICAMIP_REG_NX_BURST_SHIFT         (0)

/* reg_10 receiver dma adders0 register definitions*/
#define SPICAMIP_REG_DMA_ADDR0(n)           (((n)&0xFFFFFFFF) << SPICAMIP_REG_DMA_ADDR0_SHIFT)
#define SPICAMIP_REG_DMA_ADDR0_MASK         (0xFFFFFFFF << SPICAMIP_REG_DMA_ADDR0_SHIFT)
#define SPICAMIP_REG_DMA_ADDR0_SHIFT        (0)

/* reg_14 receiver dma adders1 register definitions*/
#define SPICAMIP_REG_DMA_ADDR1(n)           (((n)&0xFFFFFFFF) << SPICAMIP_REG_DMA_ADDR1_SHIFT)
#define SPICAMIP_REG_DMA_ADDR1_MASK         (0xFFFFFFFF << SPICAMIP_REG_DMA_ADDR1_SHIFT)
#define SPICAMIP_REG_DMA_ADDR1_SHIFT        (0)

/* reg_18 intr register definitions*/
#define SPICAMIP_REG_CRC_ERR_LINE(n)        (((n)&0xFFFF) << SPICAMIP_REG_CRC_ERR_LINE_SHIFT)
#define SPICAMIP_REG_CRC_ERR_LINE_MASK      (0xFFFF << SPICAMIP_REG_CRC_ERR_LINE_SHIFT)
#define SPICAMIP_REG_CRC_ERR_LINE_SHIFT     (9)
#define SPICAMIP_REG_WHICH_CRC_ERR_MASK     (1 << SPICAMIP_REG_WHICH_CRC_ERR_SHIFT)
#define SPICAMIP_REG_WHICH_CRC_ERR_SHIFT    (8)
#define SPICAMIP_INT_CRC_ERR_MASK           (1 << SPICAMIP_INT_CRC_ERR_SHIFT)
#define SPICAMIP_INT_CRC_ERR_SHIFT          (7)
#define SPICAMIP_INT_TIME_OUT_MASK          (1 << SPICAMIP_INT_TIME_OUT_SHIFT)
#define SPICAMIP_INT_TIME_OUT_SHIFT         (6)
#define SPICAMIP_INT_OVERFLOW_MASK          (1 << SPICAMIP_INT_OVERFLOW_SHIFT)
#define SPICAMIP_INT_OVERFLOW_SHIFT         (5)
#define SPICAMIP_INT_WHICH_FRM_ERR_MASK     (1 << SPICAMIP_INT_WHICH_FRM_ERR_SHIFT)
#define SPICAMIP_INT_WHICH_FRM_ERR_SHIFT    (4)
#define SPICAMIP_INT_FRM_ERR_MASK           (1 << SPICAMIP_INT_FRM_ERR_SHIFT)
#define SPICAMIP_INT_FRM_ERR_SHIFT          (3)
#define SPICAMIP_INT_RESP_ERR_MASK          (1 << SPICAMIP_INT_RESP_ERR_SHIFT)
#define SPICAMIP_INT_RESP_ERR_SHIFT         (2)
#define SPICAMIP_REG_WHICH_FRM_DONE_MASK    (1 << SPICAMIP_REG_WHICH_FRM_DONE_SHIFT)
#define SPICAMIP_REG_WHICH_FRM_DONE_SHIFT   (1)
#define SPICAMIP_INT_FRM_DONE_MASK          (1 << SPICAMIP_INT_FRM_DONE_SHIFT)
#define SPICAMIP_INT_FRM_DONE_SHIFT         (0)

#endif  //__REG_SPICAMIP_V1_H__
