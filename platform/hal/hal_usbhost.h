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
#ifndef __HAL_USBHOST_H__
#define __HAL_USBHOST_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"
#include "stdbool.h"

/*
 * USB_SG_DMA macro description
 * If defined the macro of USB_SG_DMA, the driver uses the SCATTER/GATHE mode. Otherwise,
 * used the DMA buffer mode.
 */

#ifndef MAX_USBHOST_PACKET_RX_SIZE
#define MAX_USBHOST_PACKET_RX_SIZE              1024
#endif

#ifndef MAX_USBHOST_PACKET_TX_SIZE
#define MAX_USBHOST_PACKET_TX_SIZE              512
#endif

#define HAL_USBHOST_NO_TIMEOUTS                 0xFFFF

#define HAL_USBHOST_CHAN_NONE                   0xFF

#define HAL_USBC_QTD_LIST_MEM_ALIGN             (512)
/* The max number of iso type channel */
#define HAL_USBHOST_MAX_ISO_CHAN_NUM            (2)
#define HAL_USBHOST_MAX_ISO_XFER_NUM            (8)

enum HAL_USBHOST_SPEED_T {
    HAL_USBHOST_SPEED_FULL,
    HAL_USBHOST_SPEED_HIGH,

    HAL_USBHOST_SPEED_QTY
};

enum HAL_USBHOST_EP_TYPE_T {
    HAL_USBHOST_EP_CTRL,
    HAL_USBHOST_EP_ISO,
    HAL_USBHOST_EP_BULK,
    HAL_USBHOST_EP_INT,

    HAL_USBHOST_EP_QTY
};

enum HAL_USBHOST_PID_TYPE_T {
    HAL_USBHOST_PID_DATA0 = 0,
    HAL_USBHOST_PID_DATA2 = 1,
    HAL_USBHOST_PID_DATA1 = 2,
    HAL_USBHOST_PID_MDATA = 3,
    HAL_USBHOST_PID_SETUP = 3,

    HAL_USBHOST_PID_QTY,
    HAL_USBHOST_PID_AUTO = 0xFF,
};

enum HAL_USBHOST_XFER_TIME_T {
    HAL_USBHOST_XFER_NEXT_FRAME = 0,
    HAL_USBHOST_XFER_CUR_FRAME,
};

enum HAL_USBHOST_PORT_EVENT_T {
    HAL_USBHOST_PORT_CONN,
    HAL_USBHOST_PORT_EN_LS,
    HAL_USBHOST_PORT_EN_FS,
    HAL_USBHOST_PORT_EN_HS,
    HAL_USBHOST_PORT_EN_BAD,
    HAL_USBHOST_PORT_DISCONN,

    HAL_USBHOST_PORT_QTY
};

enum HAL_USBHOST_SETUP_STAGE_T {
    HAL_USBHOST_SETUP_DATA_IN,
    HAL_USBHOST_SETUP_DATA_OUT,
    HAL_USBHOST_SETUP_STATUS_IN,
    HAL_USBHOST_SETUP_STATUS_OUT,
    HAL_USBHOST_SETUP_DONE,
    HAL_USBHOST_SETUP_ERROR,

    HAL_USBHOST_SETUP_STAGE_QTY
};

enum HAL_USBHOST_XFER_ERR_T {
    HAL_USBHOST_XFER_ERR_NONE,
    HAL_USBHOST_XFER_ERR_AHB,
    HAL_USBHOST_XFER_ERR_STALL,
    HAL_USBHOST_XFER_ERR_TRANSACTION,
    HAL_USBHOST_XFER_ERR_BABBLE,
    HAL_USBHOST_XFER_ERR_FRAME_OVERRUN,
    HAL_USBHOST_XFER_ERR_DATA_TOGGLE,
    HAL_USBHOST_XFER_ERR_TIMEOUT,
    HAL_USBHOST_XFER_ERR_DISCONN,
    HAL_USBHOST_XFER_ERR_BNA,
    HAL_USBHOST_XFER_ERR_XCS_XACT,
    HAL_USBHOST_XFER_ERR_NO_FREE_QTD,

    HAL_USBHOST_XFER_ERR_QTY
};

struct HAL_USBHOST_SETUP_XFER_T;
struct HAL_USBHOST_ISO_XFER_RESULT_T;
struct HAL_USBHOST_ISO_XFER_UPDATE_T;


typedef void (*HAL_USBHOST_DELAY_FUNC)(uint32_t ms);
typedef void (*HAL_USBHOST_PORT_HANDLER)(enum HAL_USBHOST_PORT_EVENT_T evt);
typedef void (*HAL_USBHOST_XFER_COMPL_HANDLER)(uint8_t chan, uint8_t *buf, uint32_t len,
            enum HAL_USBHOST_XFER_ERR_T error);
typedef void (*HAL_USBHOST_SETUP_COMPL_HANDLER)(struct HAL_USBHOST_SETUP_XFER_T *setup, int error);
typedef void (*HAL_USBHOST_ISO_COMPL_HANDLER)(uint8_t chan,
            const struct HAL_USBHOST_ISO_XFER_RESULT_T *iso_result, uint32_t num, enum HAL_USBHOST_XFER_ERR_T error,
            struct HAL_USBHOST_ISO_XFER_UPDATE_T *xfer_update);

enum HAL_USBHOST_PLUG_STATUS_T {
    HAL_USBHOST_PLUG_UNKNOWN,
    HAL_USBHOST_PLUG_IN,
    HAL_USBHOST_PLUG_OUT,
};

/* status 2 is reserved according to hardware */
enum HAL_USBHOST_TRANS_STATUS_T {
    HAL_USBHOST_TRANS_STATUS_SUCCESS = 0,
    HAL_USBHOST_TRANS_STATUS_PKTERR,
    HAL_USBHOST_TRANS_STATUS_BUFFER = 3,
    HAL_USBHOST_TRANS_STATUS_NOT_EXECUTED,

    HAL_USBHOST_TRANS_STATUS_QTY
};

typedef void (*HAL_USBHOST_PLUG_HANDLER)(enum HAL_USBHOST_PLUG_STATUS_T status);

struct HAL_USBHOST_CHAN_TYPE_T {
    uint16_t mps;
    uint8_t ep_num;
    uint8_t ep_in;
    enum HAL_USBHOST_EP_TYPE_T ep_type;
    uint8_t dev_addr;
    uint8_t interval; /* mainly for periodic transfer */
};

struct HAL_USBHOST_ISO_XFER_RESULT_T {
    uint8_t *buf;                            /* The start buf address of Nth packet */
    uint32_t len;                            /* The buf length */
    uint32_t actual_num_bytes;               /* Actual number of bytes transmitted/received in the packet */
    enum HAL_USBHOST_TRANS_STATUS_T status;  /* Status of the packet */
};

struct HAL_USBHOST_XFER_T {
    uint8_t *buf;
    uint32_t size;
    HAL_USBHOST_XFER_COMPL_HANDLER handler;
    uint16_t timeout_ms;
    uint8_t multi_cnt;
    enum HAL_USBHOST_PID_TYPE_T pid;
    enum HAL_USBHOST_XFER_TIME_T time;

    /* only relevant to isoc. Number of service isoc(i.e.,intervals) to transfer data buffer over. */
    uint16_t num_isoc_packets;
    /* the callback handler for iso transfer */
    HAL_USBHOST_ISO_COMPL_HANDLER iso_handler;
};

struct HAL_USBHOST_ISO_XFER_UPDATE_T {
    uint8_t *buf;
    uint32_t size;
};

struct HAL_USBHOST_SETUP_PKT_T {
    uint8_t  bmRequestType;
    uint8_t  bRequest;
    uint16_t wValue;
    uint16_t wIndex;
    uint16_t wLength;
};

struct HAL_USBHOST_SETUP_XFER_T {
    struct HAL_USBHOST_SETUP_PKT_T setup_pkt;
    enum HAL_USBHOST_SETUP_STAGE_T next_stage;
    HAL_USBHOST_SETUP_COMPL_HANDLER handler;
    uint8_t chan_out;
    uint8_t chan_in;
    uint8_t *data_buf;
    uint16_t buf_len;
    uint16_t rx_len;
};

int hal_usbhost_open(HAL_USBHOST_PORT_HANDLER port_cb, HAL_USBHOST_DELAY_FUNC delay_fn);

void hal_usbhost_close(void);

void hal_usbhost_halt_chan(uint8_t chan);

void hal_usbhost_port_reset(uint32_t ms);

#ifndef USB_SG_DMA
int hal_usbhost_get_chan(uint8_t *chan);

int hal_usbhost_free_chan(uint8_t chan);

int hal_usbhost_init_chan(uint8_t chan, const struct HAL_USBHOST_CHAN_TYPE_T *type);

int hal_usbhost_start_xfer(uint8_t chan, const struct HAL_USBHOST_XFER_T *xfer);
#endif

int hal_usbhost_update_chan_dev_addr(uint8_t chan, uint8_t dev_addr);

int hal_usbhost_update_chan_mps(uint8_t chan, uint16_t mps);

int hal_usbhost_xfer_busy(uint8_t chan);

int hal_usbhost_start_setup_xfer(const struct HAL_USBHOST_SETUP_XFER_T *setup, uint32_t *recv_len);

void hal_usbhost_detect(enum HAL_USBHOST_PLUG_STATUS_T status, HAL_USBHOST_PLUG_HANDLER handler);

void hal_usbhost_sleep(void);

void hal_usbhost_wakeup(void);

/* for sg dma mode below */

/* function: according to ep type get the size of qtd memory needed to alloc
 * return: the size of allocated memory(Bytes). The size is more than zero.
 */
int hal_usbhost_calc_qtd_size(enum HAL_USBHOST_EP_TYPE_T ep_type);

/* qtd_list allocation requirements:
 * 1. Aligned according to macro HAL_USBC_QTD_LIST_MEM_ALIGN; Default it needs 512 aligned.
 * 2. Size of allocated qtd can be acquired according to hal_usbhost_calc_qtd_size();
 * 3. The allocated memory of qtd needs to be uncached.
 */
int hal_usbhost_sg_alloc_chan(uint8_t *chan, const struct HAL_USBHOST_CHAN_TYPE_T *type, void *qtd_list);

int hal_usbhost_sg_free_chan(uint8_t chan);

int hal_usbhost_sg_non_isoc_start_xfer(uint8_t chan, const struct HAL_USBHOST_XFER_T *xfer);

/* xfer must point to at least xfer num elements. The max xfer_num is HAL_USBHOST_MAX_ISO_XFER_NUM */
int hal_usbhost_sg_isoc_start_xfer(uint8_t chan, const struct HAL_USBHOST_XFER_T xfer[], uint8_t xfer_num);

#ifdef __cplusplus
}
#endif

#endif

