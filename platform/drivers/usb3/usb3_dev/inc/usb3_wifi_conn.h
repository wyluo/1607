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
#ifndef __USB_WIFI_CONN_H__
#define __USB_WIFI_CONN_H__

#include "dwc_usb3_pcd.h"
#include "dwc_usb3_gadget.h"
#include "dwc_usb3_intf.h"

//one descriptor per endpoint addr
#define USB3_EP1_INT_IN                     0
#define USB3_EP2_BULK_IN                    1    // wlan RX 1
#define USB3_EP2_BULK_OUT                   2   // wlan TX 2
#define USB3_EP3_BULK_IN                    3   // bluetooth RX
#define USB3_EP3_BULK_OUT                   4   // bluetooth TX
#define USB3_WIFICONN_EPNUM_MAX             5

enum EP_DIR {
    EP_OUT,
    EP_IN,
};

enum XFER_COMPL_STATE {
    XFER_COMPL_SUCCESS,
    XFER_COMPL_ERROR,
};

typedef struct USB3_WIFI_CONTEXT_ST {
    usb_ep_t *ep[USB3_WIFICONN_EPNUM_MAX];
    int speed, maxp;
    uint8_t cfg, ifc, next0;
}USB3_WIFI_CONTEXT_T;

void usb3_wifi_conn_open(void);
int usb3_wifi_conn_send_epn(const uint8_t *buffer, uint32_t size);
int usb3_wifi_conn_recv_epn(uint8_t *buffer, uint32_t size);
usb_ep_t *dwc_usb3_get_usb_ep(uint8_t index);
void usb3_wifi_dump_ep_reg(uint8_t ep);

extern USB3_WIFI_CONTEXT_T g_function;
static inline USB3_WIFI_CONTEXT_T *dwc_usb3_get_fuction(void)
{
    return &g_function;
}

#endif

