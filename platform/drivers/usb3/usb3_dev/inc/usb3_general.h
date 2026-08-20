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
#ifndef USB3_GENERAL_H
#define USB3_GENERAL_H
#include "dwc_usb3_pcd.h"
#include "dwc_usb3_gadget.h"
#include "dwc_usb3_intf.h"

#define USB3_EP1_INT_IN                     0
#define USB3_EP2_BULK_IN                    1
#define USB3_EP2_BULK_OUT                   2

usb_ep_t *usb3_general_get_ep(uint8_t dir);

int usb3_general_get_maxp(void);

int usb3_general_recv_epn(uint8_t *buffer, uint32_t size, DWC_USB3_CMPL_CALLBACK cb);

int usb3_general_send_epn(uint8_t *buffer, uint32_t size, DWC_USB3_CMPL_CALLBACK cb);

void usb3_general_open(void);

#endif

