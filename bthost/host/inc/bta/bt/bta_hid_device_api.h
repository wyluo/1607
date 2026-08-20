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
 *    ____  _          _   _ ___ ____  ____       _    ____ ___
 *   | __ )| |_ __ _  | | | |_ _|  _ \ |  _ \    / \  |  _ \_ _|
 *   |  _ \| __/ _` | | |_| || || | | || | | |  / _ \ | |_) | |
 *   | |_) | || (_| | |  _  || || |_| || |_| | / ___ \|  __/| |
 *   |____/ \__\__,_| |_| |_|___|____/ |____/ /_/   \_\_|  |___|
 *
 ****************************************************************************************
 */

#ifdef BT_HID_DEVICE

/**
 * @brief Initialize HID Device module
 *
 * Initializes the HID Device module with the provided parameters.
 *
 * @param params: HID Device initialization parameters (descriptor, subclass, etc.)
 * @return int: 0 on success, non-zero on failure
 *
 * **Example:**
 * @code
 * bt_hidd_init_params_t init_params = {
 *     .descriptor = my_hid_descriptor,
 *     .subclass = HID_SUBCLASS_BOOT_INTERFACE,
 *     .protocol_mode = HID_PROTOCOL_MODE_REPORT,
 * };
 * if (bta_hid_device_init(&init_params) == 0) {
 *     // HID Device initialized successfully
 * }
 * @endcode
 */
int bta_hid_device_init(const bt_hidd_init_params_t *params);

/**
 * @brief Register HID Device callbacks
 *
 * Registers the callback functions to handle HID device events.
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
 * bta_hid_device_register_callbacks(&callbacks);
 * @endcode
 */
void bta_hid_device_register_callbacks(bt_hid_callbacks_t *callbacks);

/**
 * @brief Deregister HID Device callbacks
 *
 * Deregisters the HID device callbacks.
 *
 * @param : void
 * @return void
 *
 * **Example:**
 * @code
 * bta_hid_device_deregister_callbacks();
 * @endcode
 */
void bta_hid_device_deregister_callbacks(void);

/**
 * @brief Connect to HID Host
 *
 * Initiates a connection to the specified HID host device.
 *
 * @param addr: Peer Bluetooth address
 * @return 0: success, non-0: failed
 *
 * **Example:**
 * @code
 * bt_bdaddr_t host_addr = {0}; // Initialize with actual address
 * if (bta_hid_device_connect(&host_addr) == 0) {
 *     // Connection initiated successfully
 * }
 * @endcode
 */
int bta_hid_device_connect(const bt_bdaddr_t *addr);

/**
 * @brief Disconnect from HID Host
 *
 * Terminates the connection with the specified HID host device.
 *
 * @param addr: Peer Bluetooth address
 * @return 0: success, non-0: failed
 *
 * **Example:**
 * @code
 * bt_bdaddr_t host_addr = {0}; // Initialize with actual address
 * if (bta_hid_device_disconnect(&host_addr) == 0) {
 *     // Disconnection initiated successfully
 * }
 * @endcode
 */
int bta_hid_device_disconnect(const bt_bdaddr_t *addr);

/**
 * @brief Send HID report to HID Host
 *
 * Sends a HID report of the specified type to the connected HID host.
 * Supported report types: sensor, keyboard, mouse, mouse control,
 * capture, consumer control, virtual cable unplug.
 *
 * @param addr: Peer Bluetooth address
 * @param report: Report type and data (see bt_hid_report_data_t)
 * @return 0: success, non-0: failed
 *
 * **Example:**
 * @code
 * bt_hid_report_data_t report = {
 *     .type = BT_HID_REPORT_TYPE_KEYBOARD,
 *     .data.keyboard = { .modifier_key = 0, .key_code = KEY_CODE_A }
 * };
 * bt_bdaddr_t host_addr = {0}; // Initialize with actual address
 * if (bta_hid_device_send_report(&host_addr, &report) == 0) {
 *     // Report sent successfully
 * }
 * @endcode
 */
int bta_hid_device_send_report(const bt_bdaddr_t *addr,
                                const bt_hid_report_data_t *report);

#endif /* BT_HID_DEVICE */

#ifdef __cplusplus
}
#endif
