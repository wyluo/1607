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

#pragma once

#include "bt_base_types.h"
#include "bt_types.h"

#ifdef BT_HID_HOST

#ifdef __cplusplus
extern "C" {
#endif

void app_hid_host_demo_init(void);

void app_hid_host_demo_connect(const bt_bdaddr_t *addr);

void app_hid_host_demo_disconnect(const bt_bdaddr_t *addr);

void app_hid_host_demo_send_virtual_cable_unplug(const bt_bdaddr_t *addr);

#ifdef __cplusplus
}
#endif

#endif /* BT_HID_HOST */
