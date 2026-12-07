/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __RM_CTRL_H__
#define __RM_CTRL_H__

#include "bes_gap_api.h"
#include "co_hci.h"
#include "hal_trace.h"
#include "bt_drv_interface.h"

/** @brief Payload carried in the BIS (ISO) remote control packet. */
#define BIS_CTRL_DATA            "\x01\x02\x03\x04"

/** @brief Payload carried in the ACL remote control packet. */
#define ACL_CTRL_DATA            "\x05\x06\x07\x08"

/** @brief Fixed payload length (bytes) of a remote control packet. */
#define RM_CTRL_DATA_LEN         4

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Registers the remote control RX path on the common HCI transport
 *        interface (see hci_transport_if.h) and opens the transport.
 *
 * This function must be called once before any rm_ctrl_send_data() call.
 * Received HCI ACL/ISO packets are dispatched to the module-internal
 * handler rm_ctrl_data_cb().
 */
void rm_ctrl_register_data_callback(void);

/**
 * @brief Sends a raw HCI packet (ACL or ISO, starting with the HCI packet
 *        type byte) over the HCI transport interface opened by
 *        rm_ctrl_register_data_callback().
 *
 * @param[in] buf  Pointer to the packet buffer, with the HCI packet type byte
 *                 as the first byte.
 * @param[in] size Size of the packet in bytes.
 * @return int 0 on success, negative error code on failure (e.g. the
 *         transport has not been opened yet).
 */
int rm_ctrl_send_data(const uint8_t *buf, uint16_t size);

/**
 * @brief Initializes the GPIOs used by the remote control test:
 *        one output trigger pin driven when a control packet is received,
 *        and two button input pins (with falling-edge IRQ) to send the
 *        ACL/BIS control packets.
 */
void rm_ctrl_gpio_init(void);

/**
 * @brief Initializes the remote control test environment: raises the system
 *        frequency and registers the "RM_CTRL" test command handler on the
 *        trace RX channel (effective only when APP_TRACE_RX_ENABLE is on).
 */
void app_rm_ctrl_test_init(void);

/**
 * @brief Deinitializes the remote control test environment: deregisters the
 *        "RM_CTRL" test command handler from the trace RX channel.
 */
void app_rm_ctrl_test_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* __RM_CTRL_H__ */
