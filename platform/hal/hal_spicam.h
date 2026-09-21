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
#ifndef __HAL_SPICAM_H__
#define __HAL_SPICAM_H__

#include "plat_addr_map.h"
#include "plat_types.h"

enum HAL_SPICAM_BIT_ORDER_T {
    HAL_SPICAM_LSB_FIRST,
    HAL_SPICAM_MSB_FIRST,
};

enum HAL_SPICAM_WIRE_NUM_T {
    HAL_SPICAM_WIRE_ONE,
    HAL_SPICAM_WIRE_TWO,
    HAL_SPICAM_WIRE_FOUR,
};

enum HAL_SPICAM_FRAME_FORMAT_T {
    HAL_SPICAM_FRAME_FORMAT_MTK,
    HAL_SPICAM_FRAME_FORMAT_BT656,
    HAL_SPICAM_FRAME_FORMAT_ST,
};

enum HAL_SPICAM_PIXEL_FORMAT_T {
    HAL_SPICAM_PIXEL_FORMAT_YUV422      = 0x0,
    HAL_SPICAM_PIXEL_FORMAT_RGB565      = 0x1,
    HAL_SPICAM_PIXEL_FORMAT_RAWBAYER8   = 0x2,
    HAL_SPICAM_PIXEL_FORMAT_RAWBAYER10  = 0x11,
    HAL_SPICAM_PIXEL_FORMAT_RAWBAYER12  = 0x12,
};

union HAL_SPICAM_IRQ_MASK_T {
    struct {
        uint32_t FD : 1; // FRAME_DONE
        uint32_t RE : 1; // RESP_ERR
        uint32_t FE : 1; // FRAME_ERR
        uint32_t OF : 1; // OVER_FLOW
        uint32_t TO : 1; // TIME_OUT
        uint32_t CE : 1; // CRC_ERR
    };
    uint32_t reg;
};

union HAL_SPICAM_STATUS_T {
    // spicamip status definitions
    struct {
        uint32_t FRAME_DONE : 1; // [0]One frame is transmitted
        uint32_t RESP_ERR   : 1; // [1]dma response error,dma addr error, clear the corresponding interrupt after reconfiguration
        uint32_t FRAME_ERR  : 1; // [2]format error in the frame parsing process. can check the specific type error through the 0x40 register
        uint32_t OVER_FLOW  : 1; // [3]fifo overflow during image frame transmission
        uint32_t TIME_OUT   : 1; // [4]A normal frame cannot be received for a long time
        uint32_t CRC_ERR    : 1; // [5]CRC_ERR
        uint32_t RESERVE    : 2; // [7:6]RESERVE
        uint32_t PICWIDERR  : 1; // [8]Image width validation error
        uint32_t PICHIGTERR : 1; // [9]Image HIGH validation error
        uint32_t DATAIDERR  : 1; // [10]DATA id validation error
        uint32_t LINESTAERR : 1; // [11]line start validation error
        uint32_t LINEENDERR : 1; // [12]line end validation error
        uint32_t FRMENDERR  : 1; // [13]frame end validation error
        uint32_t LINEIDERR  : 1; // [14]line id validation error
        uint32_t PKTSIZEERR : 1; // [15]packet size validation error
        uint32_t CRCERRNUM  : 16; // [31:16]Number of rows with CRC errors
    };
    uint32_t reg;
};

#define HAL_SPICAM_ERRCODE_INVALID_ID       1
#define HAL_SPICAM_ERRCODE_NULL_PTR         2
#define HAL_SPICAM_ERRCODE_NOT_INIT         3
#define HAL_SPICAM_ERRCODE_ALREADY_INIT     4
#define HAL_SPICAM_ERRCODE_INVALID_PIXFREQ  5

typedef void (*SPICAM_IOMUX_SET)(void);
typedef void (*HAL_SPICAM_IRQ_HANDLER_T)(union HAL_SPICAM_STATUS_T irq_state, uint32_t frmdoneaddr);

enum HAL_SPICAM_ID_T {
    HAL_SPICAM_ID_0 = 0,
#ifdef SPICAM1_BASE
    HAL_SPICAM_ID_1,
#endif
#ifdef SPICAM2_BASE
    HAL_SPICAM_ID_2,
#endif

    HAL_SPICAM_ID_QTY,
};

struct HAL_SPICAM_T {
    bool state;
    IRQn_Type irq;
    struct SPICAM_T *base;
    SPICAM_IOMUX_SET iomux_func_spi;
    SPICAM_IOMUX_SET iomux_func_dvp;
    SPICAM_IOMUX_SET iomux_func_mclk;
    HAL_SPICAM_IRQ_HANDLER_T hal_spicam_irq_handler;
};

struct HAL_SPICAM_CONFIG_T {
    uint8_t pp_mode;
    uint16_t test_pixel;
    uint32_t sync_id;
    uint32_t sync_code;
    uint32_t time_thid;
    uint32_t dump_type;
    uint32_t shift_bits;
    uint32_t stride_len;
};

struct HAL_SPICAM_CTRL_T {
    uint8_t     dvp_sel;
    uint8_t     crc_enb;
    uint16_t    pic_wid;
    uint16_t    pic_higt;
    uint8_t     spi_cpol;
    uint8_t     spi_cpha;
    uint8_t     data_seq;
    uint8_t     ddr_mode;
    uint8_t     lineid_bypass;
    uint32_t    dma_addr0;
    uint32_t    dma_addr1;
    uint32_t    data_size;
    enum HAL_SPICAM_FRAME_FORMAT_T  frm_mode;
    enum HAL_SPICAM_PIXEL_FORMAT_T  pix_fmt;
    enum HAL_SPICAM_WIRE_NUM_T      wire_num;
    enum HAL_SPICAM_BIT_ORDER_T     bit_order;
    HAL_SPICAM_IRQ_HANDLER_T        irq_handler;
};

uint32_t hal_spicam_enable_mclk(enum HAL_SPICAM_ID_T id, uint32_t freq_mhz);

uint32_t hal_spicam_disable_mclk(enum HAL_SPICAM_ID_T id);

uint32_t hal_spicam_open(enum HAL_SPICAM_ID_T id, const struct HAL_SPICAM_CTRL_T *ctrl);

uint32_t hal_spicam_update_dmaaddr(enum HAL_SPICAM_ID_T id, uint32_t frame_buf);

uint32_t hal_spicam_close(enum HAL_SPICAM_ID_T id);

void hal_spicam_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode);

void hal_spicam_wakeup(enum HAL_CMU_LPU_SLEEP_MODE_T mode);

uint32_t hal_spicam_default_config_get(enum HAL_SPICAM_ID_T id, struct HAL_SPICAM_CONFIG_T *cfg);

uint32_t hal_spicam_default_config_set(enum HAL_SPICAM_ID_T id, struct HAL_SPICAM_CONFIG_T *cfg);

void hal_spicam_reg_dump(enum HAL_SPICAM_ID_T id);

#endif
