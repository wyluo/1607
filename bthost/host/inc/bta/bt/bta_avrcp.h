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

#include "bt_avrcp_types.h"
#include "bta_types.h"

/**
 ****************************************************************************************
 *      ____ _____  _         ___     ______   ____ ____
 *     | __ )_   _|/ \       / \ \   / /  _ \ / ___|  _ \
 *     |  _ \ | | / _ \     / _ \ \ / /| |_) | |   | |_) |
 *     | |_) || |/ ___ \   / ___ \ V / |  _ <| |___|  __/
 *     |____/ |_/_/   \_\ /_/   \_\_/  |_| \_\\____|_|
 *
 ****************************************************************************************
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    BTA_AVRCP_DISCONNECTED   = 0,
    BTA_AVRCP_CONNECTED      = 1,
    BTA_AVRCP_PLAYING        = 2,
    BTA_AVRCP_PAUSED         = 3,
    BTA_AVRCP_VOLUME_UPDATED = 4,
} bta_avrcp_state_t;

/**
 ****************************************************************************************
 * @brief       Register avrcp event callbacks
 * @param[in]   user: Indicate who registered
 * @param[in]   callbacks: Pointer to callbacks for handling avrcp events.
 ****************************************************************************************
 */
void bta_avrcp_register_callbacks(bt_avrcp_callback_user_t user, bt_avrcp_callbacks_t *callbacks);

/**
 ****************************************************************************************
 * @brief       Initiate avrcp connection.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_connect(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Initiate disconnection.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_disconnect(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Determine whether the avrcp is connected.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      Whether connected.
 ****************************************************************************************
 */
bool bta_avrcp_is_connected(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Send media play command.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_send_play(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Send media pause command.
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_send_pause(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Send media forward command.
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_send_forward(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Send media backward command.
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_send_backward(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Send media volume up command.
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_send_volume_up(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Send media volume down command.
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_send_volume_down(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Send media fast forward command.
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @param[in]   press:   true to send a "press" (key down) event, false to send a "release" (key up) event.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_send_fast_forward(const bt_bdaddr_t *addr, bool press);

/**
 ****************************************************************************************
 * @brief       Send media rewind command.
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @param[in]   press:   true to send a "press" (key down) event, false to send a "release" (key up) event.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_send_rewind(const bt_bdaddr_t *addr, bool press);

/**
 ****************************************************************************************
 * @brief       CT send set absolute volume command
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @param[in]   volume:
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_send_set_abs_volume(const bt_bdaddr_t *addr, uint8_t volume);

/**
 ****************************************************************************************
 * @brief       Get AVRCP playback state of specific mobile device address.
 * @param[in]   addr: Specify the mobile device address to get AVRCP palyback state.
 * @param[out]  avrcp_state: Pointer AVRCP palyback state.
 * @return      Error status
 ****************************************************************************************
 */
bta_profile_status_t bta_get_avrcp_state(const bt_bdaddr_t *addr, bta_avrcp_state_t *avrcp_state);

int bta_avrcp_ct_register_notification(const bt_bdaddr_t *addr, bt_avrcp_event_id_t event_id, uint32_t interval);

/**
 ****************************************************************************************
 * @brief       AVRCP init, configure SDP attribute arrays for CT and/or TG
 * @param[in]   params: init parameters, NULL for default config
 ****************************************************************************************
 */
void bta_avrcp_init(const bt_avrcp_init_params_t *params);

#ifdef __cplusplus
}
#endif
