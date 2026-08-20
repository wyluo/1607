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

#ifdef BT_HID_DEVICE

#ifdef __cplusplus
extern "C" {
#endif

void app_hid_device_demo_init(void);

void app_hid_device_demo_connect(const bt_bdaddr_t *addr);

void app_hid_device_demo_disconnect(const bt_bdaddr_t *addr);

void app_hid_device_demo_send_keyboard_report(const bt_bdaddr_t *addr, uint8_t modifier_key, uint8_t key_code);

void app_hid_device_demo_send_mouse_control_report(const bt_bdaddr_t *addr, int8_t x_pos, int8_t y_pos, uint8_t clk_buttons);

void app_hid_device_demo_send_consumer_ctrl_request(const bt_bdaddr_t *addr);

#ifdef __cplusplus
}
#endif

#endif /* BT_HID_DEVICE */
