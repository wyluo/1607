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
#ifndef __BTHCI_USB_IO_WIN_H__
#define __BTHCI_USB_IO_WIN_H__

#include "hal_usb.h"

#ifdef __cplusplus
extern "C" {
#endif

int bthci_win_usb_sco_start(void);
void bthci_win_usb_req_sco_stop(void);
void bthci_win_usb_sco_stop(void);
int bthci_win_usb_rx_start(void);
void bthci_win_usb_register_io(void);

#ifdef __cplusplus
}
#endif

#endif