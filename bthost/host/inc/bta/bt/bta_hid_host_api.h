/****************************************************************************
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

#include "bt_types.h"
#include "bt_common_addr.h"
#include "bt_hid_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 ****************************************************************************************
 *    ____  _          _   _ ___ ____   _   _       _    ____ ___
 *   | __ )| |_ __ _  | | | |_ _|  _ \ | | |_|     / \  |  _ \_ _|
 *   |  _ \| __/ _` | | |_| || || | | || |_| |    / _ \ | |_) | |
 *   | |_) | || (_| | |  _  || || |_| ||  _  |   / ___ \|  __/| |
 *   |____/ \__\__,_| |_| |_|___|____/ |_| |_|  /_/   \_\_|   |__|
 *
 ****************************************************************************************
 */

#ifdef BT_HID_HOST

/**
 * @brief Initialize HID Host module
 *
 * Initializes the HID Host module.
 *
 * @return int: 0 on success, non-zero on failure
 *
 * **Example:**
 * @code
 * if (bta_hid_host_init() == 0) {
 *     // HID Host initialized successfully
 * }
 * @endcode
 */
int bta_hid_host_init(void);

/**
 * @brief Register HID Host callbacks
 *
 * Registers the callback functions to handle HID host events.
 *
 * @param callbacks: HID event callback functions
 * @return void
 *
 * **Example:**
 * @code
 * bt_hid_callbacks_t callbacks = {
 *     .connection_state_cb = my_connection_state_callback,
 *     .report_cb = my_report_callback,
 * };
 * bta_hid_host_register_callbacks(&callbacks);
 * @endcode
 */
void bta_hid_host_register_callbacks(bt_hid_callbacks_t *callbacks);

/**
 * @brief Deregister HID Host callbacks
 *
 * Deregisters the HID host callbacks.
 *
 * @param : void
 * @return void
 *
 * **Example:**
 * @code
 * bta_hid_host_deregister_callbacks();
 * @endcode
 */
void bta_hid_host_deregister_callbacks(void);

/**
 * @brief Connect to HID Device
 *
 * Initiates a connection to the specified HID device.
 *
 * @param addr: Peer Bluetooth address
 * @return 0: success, non-0: failed
 *
 * **Example:**
 * @code
 * bt_bdaddr_t device_addr = {0}; // Initialize with actual address
 * if (bta_hid_host_connect(&device_addr) == 0) {
 *     // Connection initiated successfully
 * }
 * @endcode
 */
int bta_hid_host_connect(const bt_bdaddr_t *addr);

/**
 * @brief Disconnect from HID Device
 *
 * Terminates the connection with the specified HID device.
 *
 * @param addr: Peer Bluetooth address
 * @return 0: success, non-0: failed
 *
 * **Example:**
 * @code
 * bt_bdaddr_t device_addr = {0}; // Initialize with actual address
 * if (bta_hid_host_disconnect(&device_addr) == 0) {
 *     // Disconnection initiated successfully
 * }
 * @endcode
 */
int bta_hid_host_disconnect(const bt_bdaddr_t *addr);

/**
 * @brief Send virtual cable unplug event to HID Device
 *
 * Indicates that the virtual cable has been unplugged to the connected HID device.
 *
 * @param addr: Peer Bluetooth address
 * @return 0: success, non-0: failed
 *
 * **Example:**
 * @code
 * bt_bdaddr_t device_addr = {0}; // Initialize with actual address
 * if (bta_hid_host_send_virtual_cable_unplug(&device_addr) == 0) {
 *     // Virtual cable unplug sent successfully
 * }
 * @endcode
 */
int bta_hid_host_send_virtual_cable_unplug(const bt_bdaddr_t *addr);

#endif /* BT_HID_HOST */

#ifdef __cplusplus
}
#endif
