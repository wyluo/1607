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
#ifndef __RM_CTRL_ACL_H__
#define __RM_CTRL_ACL_H__

#include "rm_ctrl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Starts BLE scanning as the ACL source role. When a peer advertising
 *        with the RM_CTRL_ACL_SERVICE_UUID is found, the scan stops
 *        automatically and a BLE ACL connection is initiated toward it.
 */
void rm_ctrl_acl_start_scan(void);

/**
 * @brief Sends the ACL remote control packet (\c ACL_CTRL_DATA payload,
 *        RM_CTRL_DATA_LEN bytes) to the connected peer over the HCI
 *        transport, as an L2CAP packet on the current ACL connection.
 *        Does nothing if no ACL connection is established.
 */
void rm_ctrl_acl_send_data(void);

/**
 * @brief Starts BLE advertising as the ACL sink role with the
 *        RM_CTRL_ACL_SERVICE_UUID in the advertising data, waiting for the
 *        ACL source to connect. Re-opens the advertising automatically when
 *        the connection drops with a supervision timeout.
 */
void rm_ctrl_acl_start_adv(void);

/**
 * @note Declared but not implemented (reserved interface). The ACL RX
 *       callback is registered by rm_ctrl_register_data_callback() instead.
 */
void rm_ctrl_acl_register_data_callback(void);

#ifdef __cplusplus
}
#endif

#endif /* __RM_CTRL_ACL_H__ */
