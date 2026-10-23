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

/**
 ****************************************************************************************
 * @brief       CT send register notification command
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @param[in]   event_id: Register notification event
 * @param[in]   interval: Specifies the time interval (in seconds) at which the change in playback position will be notified.
 *              - Applicable only for EventID EVENT_PLAYBACK_POS_CHANGED. For other events, value of this parameter is ignored.
 * @return      Status of the operation
 ****************************************************************************************
 */
int bta_avrcp_ct_register_notification(const bt_bdaddr_t *addr, bt_avrcp_event_id_t event_id, uint32_t interval);

/**
 ****************************************************************************************
 * @brief       Enable or disable AVRCP track changed handling.
 *
 *              When enabled, the SDK registers TRACK_CHANGED / PLAY_POS_CHANGED
 *              notifications during capability negotiation, and handles,
 *              re-registers, and reports playback position upon receiving them.
 *              When disabled, the SDK skips all track change related handling.
 *
 *              This option is also the parent switch of
 *              avrcp_get_element_attributes_enable; the latter only takes effect when
 *              this option is enabled.
 *
 * @param[in]   enable: true to enable, false to disable.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_enable_track_changed(bool enable);

/**
 ****************************************************************************************
 * @brief       Enable or disable automatic GetElementAttributes query by the SDK
 *              on track change.
 *
 *              When enabled, the SDK automatically sends a get element attributes
 *              query to the peer upon media status change or track change, and
 *              parses and reports the media information. When disabled, the SDK
 *              does not send this query automatically; the upper layer can call
 *              bta_avrcp_ct_get_element_attributes() to query on demand.
 *
 *              Note: this option only takes effect when
 *              avrcp_track_change_enable is enabled.
 *
 * @param[in]   enable: true to enable, false to disable.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_enable_get_element_attributes(bool enable);

/**
 ****************************************************************************************
 * @brief       CT send GetElementAttributes command to query the media element
 *              attributes of the currently playing media item.
 *
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 *
 * @param[in]   attr_mask: Bitmask of the media attributes to query.
 *              Each bit selects one attribute:
 *                bit0 (0x01): Title (M). Text field representing the title,
 *                             song name or content description.
 *                bit1 (0x02): Artist Name (O). Text field representing
 *                             artist(s), performer(s) or group.
 *                bit2 (0x04): Album Name (O). Text field representing the
 *                             title of the recording (source).
 *                bit3 (0x08): Track Number (O). Numeric ASCII string
 *                             containing the order number of the audio file.
 *                bit4 (0x10): Total Number of Tracks (O). Numeric ASCII
 *                             string containing the total number of tracks.
 *                bit5 (0x20): Genre (O). Text field representing the category
 *                             of the composition.
 *                bit6 (0x40): Playing Time (O). Numeric ASCII string
 *                             containing the length in milliseconds.
 *                bit7 (0x80): Default Cover Art (O). BIP image handle.
 *
 *              Multiple attributes can be requested by OR-ing the above
 *              bit values. Passing 0 requests all supported attributes.
 *
 *              The selected attributes are returned via
 *              recv_element_attrs_cb in bt_avrcp_callbacks_t.
 *
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_ct_get_element_attributes(const bt_bdaddr_t *addr, uint32_t attr_mask);

/**
 ****************************************************************************************
 * @brief       CT send get play status command
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_ct_get_play_status(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       AVRCP init, configure SDP attribute arrays for CT and/or TG
 * @param[in]   params: init parameters, NULL for default config
 ****************************************************************************************
 */
void bta_avrcp_init(const bt_avrcp_init_params_t *params);

/**
 ****************************************************************************************
 * @brief       TG notify the peer device (CT) of an absolute volume change.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   volume: Absolute volume value (range: 0-127).
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_tg_set_abs_volume(const bt_bdaddr_t *addr, uint8_t volume);

/**
 ****************************************************************************************
 * @brief       TG notify the peer device (CT) that the absolute volume has been increased by one step.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   step: Volume step value (range: 0-127).
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_tg_abs_volume_up(const bt_bdaddr_t *addr, uint8_t step);

/**
 ****************************************************************************************
 * @brief       TG notify the peer device (CT) that the absolute volume has been decreased by one step.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   step: Volume step value (range: 0-127).
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_tg_abs_volume_down(const bt_bdaddr_t *addr, uint8_t step);

/**
 ****************************************************************************************
 * @brief       Set the local volume and convert it to absolute volume for the peer device.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   volume: Local volume value.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_local_volume_set(const bt_bdaddr_t *addr, uint8_t volume);

/**
 ****************************************************************************************
 * @brief       Increase or decrease the absolute volume by the given local volume step.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   step: Local volume step value.
 * @param[in]   is_up: true to increase volume, false to decrease volume.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_avrcp_local_volume_updown(const bt_bdaddr_t *addr, uint8_t step, bool is_up);

#ifdef __cplusplus
}
#endif
