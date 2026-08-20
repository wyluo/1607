/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef __USB_CDC_H__
#define __USB_CDC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "dwc_usb3_intf.h"

#define MSC_REQUEST_RESET                   0xFF
#define MSC_REQUEST_GET_MAX_LUN             0xFE
#define USB3_VENDOR_READ                    (1)
#define USB3_VENDOR_WRITE                   (2)

#ifndef USB_SERIAL_DIRECT_XFER_SIZE
#define USB_SERIAL_DIRECT_XFER_SIZE         1024*1
#endif

#ifndef USB_CDC_VENDOR_ID
#define USB_CDC_VENDOR_ID                   0xBE57
#endif
#define USB_CDC_PRODUCT_ID_BASE             0x0120

#ifndef USB_CDC_PRODUCT_ID
#define USB_CDC_PRODUCT_ID                  (USB_CDC_PRODUCT_ID_BASE + 0x01)
#endif

//one descriptor per endpoint addr
#define USB3_EP1_INT_IN                     0
#define USB3_EP2_BULK_IN                    1   // wlan RX 1
#define USB3_EP2_BULK_OUT                   2   // wlan TX 2

#define USB3_EPNUM_MAX                      3
#define DWC_USB3_EP_NUM                     2
#define DWC_USB3_VENDOR_ID                  USB_CDC_VENDOR_ID
#define DWC_USB3_PRODUCT_ID                 USB_CDC_PRODUCT_ID

enum USB_SERIAL_API_MODE {
    USB_SERIAL_API_NONBLOCKING,
    USB_SERIAL_API_BLOCKING,
};

enum USB_SERIAL_STATE_EVENT_T {
    USB_SERIAL_STATE_RESET, // RESET event should be processed as quickly as possible
    USB_SERIAL_STATE_DISCONNECT,
    USB_SERIAL_STATE_SLEEP,
    USB_SERIAL_STATE_WAKEUP,
    USB_SERIAL_STATE_CONFIG,
    USB_SERIAL_STATE_STALL_RECV,
    USB_SERIAL_STATE_STALL_SEND,
    USB_SERIAL_STATE_STALL_INTR,
    USB_SERIAL_STATE_UNSTALL_RECV,
    USB_SERIAL_STATE_UNSTALL_SEND,
    USB_SERIAL_STATE_UNSTALL_INTR,
    USB_SERIAL_STATE_TERMINAL_CONNECTED,
    USB_SERIAL_STATE_TERMINAL_DISCONNECTED,
};

enum USB_SERIAL_RET_VALUE {
    USB_ERR_OK                          = 0,
    USB_ERR_RXTX_DATA                   = -1,
    USB_ERR_NOT_DONE                    = -2,
    USB_ERR_NOT_IDLE                    = -3,
    USB_ERR_NOT_LOCK                    = -9,
    USB_ERR_NOT_CONNECT                 = -10,
    USB_ERR_INV_PARAM                   = -11,
    USB_ERR_UNALIGNED                   = -12,
    USB_ERR_RX_SIZE                     = -13,
    USB_ERR_RXTX_CANCEL                 = -14,
};

enum USB_SERIAL_XFER_TYPE_TYPE_T {
    USB_SERIAL_XFER_TYPE_ALL,
    USB_SERIAL_XFER_TYPE_RX,
    USB_SERIAL_XFER_TYPE_TX,
    USB_SERIAL_XFER_TYPE_NOTIF,
};

enum USB_SERIAL_STOP_BITS_T {
    USB_SERIAL_STOP_BITS_1              = 0,
    USB_SERIAL_STOP_BITS_1P5            = 1,
    USB_SERIAL_STOP_BITS_2              = 2,
};

enum USB_SERIAL_PARITY_T {
    USB_SERIAL_PARITY_NONE              = 0,
    USB_SERIAL_PARITY_ODD               = 1,
    USB_SERIAL_PARITY_EVEN              = 2,
    USB_SERIAL_PARITY_MARK              = 3,
    USB_SERIAL_PARITY_SPACE             = 4,
};

enum USB_SERIAL_LINE_STATE_T {
    USB_SERIAL_LINE_STATE_DCD           = (1 << 0),
    USB_SERIAL_LINE_STATE_DSR           = (1 << 1),
    USB_SERIAL_LINE_STATE_BREAK         = (1 << 2),
    USB_SERIAL_LINE_STATE_RING          = (1 << 3),
    USB_SERIAL_LINE_STATE_FRAMING_ERR   = (1 << 4),
    USB_SERIAL_LINE_STATE_PARITY_ERR    = (1 << 5),
    USB_SERIAL_LINE_STATE_OVERRUN_ERR   = (1 << 6),
};

struct USB_SERIAL_LINE_CODING_T {
    uint32_t rate;
    uint8_t stop_bits;
    uint8_t parity;
    uint8_t data_bits;
};

typedef void (*USB_SERIAL_STATE_CALLBACK)(enum USB_SERIAL_STATE_EVENT_T event);
typedef void (*USB_SERIAL_BREAK_CALLBACK)(uint16_t ms);
typedef int (*USB_SERIAL_GET_LINE_CODING_CALLBACK)(struct USB_SERIAL_LINE_CODING_T *coding);
typedef int (*USB_SERIAL_SET_LINE_CODING_CALLBACK)(const struct USB_SERIAL_LINE_CODING_T *coding);
typedef void (*USB_SERIAL_XFER_CALLBACK)(const void *data, uint32_t size, int error);

struct USB_SERIAL_CFG_T {
    USB_SERIAL_STATE_CALLBACK state_callback;
    USB_SERIAL_BREAK_CALLBACK break_callback;
    USB_SERIAL_GET_LINE_CODING_CALLBACK get_line_coding_callback;
    USB_SERIAL_SET_LINE_CODING_CALLBACK set_line_coding_callback;
    enum USB_SERIAL_API_MODE mode;
};

enum EP_DIR {
    EP_OUT,
    EP_IN,
};

enum XFER_COMPL_STATE {
    XFER_COMPL_SUCCESS,
    XFER_COMPL_ERROR,
};

int usb3_serial_open(const struct USB_SERIAL_CFG_T *cfg);

int usb3_serial_reopen(USB_SERIAL_BREAK_CALLBACK break_handler);

void usb3_serial_close(void);

int usb3_serial_ready(void);

int usb3_serial_connected(void);

void usb3_serial_init_xfer(enum USB_SERIAL_XFER_TYPE_TYPE_T type);

int usb3_serial_irq_run(void);

void usb3_serial_cancel_recv(void);

int usb3_serial_flush_recv_buffer(void);

int usb3_serial_recv(void *buf, uint32_t size);

int usb3_serial_direct_recv(void *dma_buf, uint32_t size, uint32_t expect, uint32_t *recv,
                           USB_SERIAL_XFER_CALLBACK callback);

void usb3_serial_cancel_send(void);

int usb3_serial_send(const void *buf, uint32_t size);

int usb3_serial_direct_send(const void *dma_buf, uint32_t size, USB_SERIAL_XFER_CALLBACK callback);

int usb3_serial_state_notif_busy(void);

void usb3_serial_cancel_state_notif(void);

int usb3_serial_break_set(void);

int usb3_serial_break_clear(void);

void usb3_serial_loopback_test(void);

// Auto clear break signal
int usb3_serial_send_break(void);

int usb3_bulk_epn_recv(uint8_t *buffer, uint32_t size);

int usb3_bulk_epn_send(const uint8_t *buffer, uint32_t size);

int usb3_int_epn_send(const uint8_t *buffer, uint32_t size);

#ifdef __cplusplus
}
#endif

#endif

