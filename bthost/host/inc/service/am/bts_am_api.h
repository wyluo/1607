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

#ifndef __BTS_AM_API_H__
#define __BTS_AM_API_H__

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "bt_base_attributes.h"
#include "bt_am_types.h"
#ifdef __cplusplus
extern "C" {
#endif

/**
 ****************************************************************************************
 *       _             _    __  __                 _          _ 
 *      / \  _   _  __| |  |  \/  | __ _ _ __     / \   _ __ (_)
 *     / _ \| | | |/ _` |  | |\/| |/ _` | '__|   / _ \ | '_ \| |
 *    / ___ \ |_| | (_| |  | |  | | (_| | |     / ___ \| |_) | |
 *   /_/   \_\__,_|\__,_|  |_|  |_|\__, |_|    /_/   \_\ .__/|_|
 *                                 |___/               |_|
 ****************************************************************************************
 */

/* ================================ Device Query ================================ */

/**
 ****************************************************************************************
 * @brief       Get the number of streaming devices.
 * @return      Number of streaming devices.
 ****************************************************************************************
 */
uint8_t bts_am_get_streaming_device_num(void);

/**
 ****************************************************************************************
 * @brief       Get current audio focus type.
 * @return      Current audio focus type, see@bta_audio_focus_type_t.
 ****************************************************************************************
 */
uint8_t bts_am_get_curr_audio_focus_type(void);

/**
 ****************************************************************************************
 * @brief       Get the device id for user action.
 * @return      Device id for user action.
 ****************************************************************************************
 */
uint8_t bts_am_get_device_for_user_action(void);

/**
 ****************************************************************************************
 * @brief       Get current playing A2DP device id.
 * @return      Device id of the current playing A2DP stream.
 ****************************************************************************************
 */
uint8_t bts_am_get_curr_playing_a2dp(void);

/**
 ****************************************************************************************
 * @brief       Get current playing SCO device id.
 * @return      Device id of the current playing SCO stream.
 ****************************************************************************************
 */
uint8_t bts_am_get_curr_playing_sco(void);

/**
 ****************************************************************************************
 * @brief       Get current active A2DP device id.
 * @return      Device id of the current A2DP device.
 ****************************************************************************************
 */
uint8_t bts_am_get_curr_a2dp_device(void);

/**
 ****************************************************************************************
 * @brief       Get current active HFP device id.
 * @return      Device id of the current HFP device.
 ****************************************************************************************
 */
uint8_t bts_am_get_curr_hfp_device(void);

/**
 ****************************************************************************************
 * @brief       Get current active SCO device id.
 * @return      Device id of the current SCO device.
 ****************************************************************************************
 */
uint8_t bts_am_get_curr_sco_device(void);

/* ================================== Count ==================================== */

/**
 ****************************************************************************************
 * @brief       Count the number of streaming A2DP devices.
 * @return      Number of streaming A2DP devices.
 ****************************************************************************************
 */
uint8_t bts_am_count_streaming_a2dp(void);

/**
 ****************************************************************************************
 * @brief       Count the number of connected HFP devices.
 * @return      Number of connected HFP devices.
 ****************************************************************************************
 */
uint8_t bts_am_count_connected_hfp(void);

/**
 ****************************************************************************************
 * @brief       Count the number of connected SCO devices.
 * @return      Number of connected SCO devices.
 ****************************************************************************************
 */
uint8_t bts_am_count_connected_sco(void);

/* ============================== SCO Streaming ================================ */

/**
 ****************************************************************************************
 * @brief       Switch the streaming SCO to another device.
 * @return      none
 ****************************************************************************************
 */
void bts_am_switch_streaming_sco(void);

/**
 ****************************************************************************************
 * @brief       Handler for switching streaming SCO.
 * @return      none
 ****************************************************************************************
 */
void bts_am_switch_streaming_sco_handler(void);

/**
 ****************************************************************************************
 * @brief       Select another device to create SCO link.
 * @param[in]   curr_device_id: Current device id to exclude from selection.
 * @return      Device id of the selected device, BT_INVALID_DEVICE_ID if none available.
 ****************************************************************************************
 */
uint8_t bts_am_select_another_device_to_create_sco(uint8_t curr_device_id);

/**
 ****************************************************************************************
 * @brief       Get the HFP device id for user action.
 * @return      Device id of the HFP device for user action.
 ****************************************************************************************
 */
uint8_t bts_am_get_hfp_device_for_user_action(void);

/**
 ****************************************************************************************
 * @brief       Get another HFP device id for user action, excluding the specified device.
 * @param[in]   curr_device_id: Current device id to exclude from selection.
 * @return      Device id of another HFP device, BT_INVALID_DEVICE_ID if none available.
 ****************************************************************************************
 */
uint8_t bts_am_get_another_hfp_device_for_user_action(uint8_t curr_device_id);

/**
 ****************************************************************************************
 * @brief       Trigger a switch with mute for streaming SCO.
 * @param[in]   btclk: Bluetooth clock value used as a reference for timing.
 * @return      Result of the trigger operation.
 ****************************************************************************************
 */
uint32_t bts_am_trigger_switch_mute_streaming_sco(uint32_t btclk);

/* ============================= A2DP Streaming =============================== */

/**
 ****************************************************************************************
 * @brief       Switch the streaming A2DP to another device.
 * @return      none
 ****************************************************************************************
 */
void bts_am_switch_streaming_a2dp(void);

/**
 ****************************************************************************************
 * @brief       Handler for switching streaming A2DP.
 * @param[in]   btclk:       Bluetooth clock value at the time of the event.
 * @param[in]   error_code:  Error code from the switch operation.
 * @return      none
 ****************************************************************************************
 */
void bts_am_switch_streaming_a2dp_handler(uint32_t btclk, uint8_t error_code);

/**
 ****************************************************************************************
 * @brief       Check whether to switch streaming A2DP.
 * @return      none
 ****************************************************************************************
 */
void bts_am_check_switch_streaming_a2dp(void);

/**
 ****************************************************************************************
 * @brief       Register callback for streaming A2DP switch completion.
 * @param[in]   cb: Callback function invoked when A2DP switch completes.
 * @return      none
 ****************************************************************************************
 */
void bts_am_register_switch_streaming_a2dp_cmp_cb(void (*cb)(uint8_t device_id));

/**
 ****************************************************************************************
 * @brief       Start playing the A2DP stream for the specified device.
 * @param[in]   device_id: Device id to play A2DP stream.
 * @return      none
 ****************************************************************************************
 */
void bts_am_play_a2dp_stream(uint8_t device_id);

/**
 ****************************************************************************************
 * @brief       Pause the A2DP stream for the specified device.
 * @param[in]   device_id: Device id to pause A2DP stream.
 * @return      none
 ****************************************************************************************
 */
void bts_am_pause_a2dp_stream(uint8_t device_id);

/**
 ****************************************************************************************
 * @brief       Resume the A2DP music player for the specified device.
 * @param[in]   device_id: Device id to resume A2DP music player.
 * @return      none
 ****************************************************************************************
 */
void bts_am_resume_a2dp_music_player(uint8_t device_id);

/* ============================ A2DP/CIS Toggle ============================== */

/**
 ****************************************************************************************
 * @brief       Toggle the audio stream between A2DP and CIS.
 * @return      none
 ****************************************************************************************
 */
void bts_am_toggle_a2dp_cis(void);

/**
 ****************************************************************************************
 * @brief       Handler for toggling A2DP and CIS.
 * @param[in]   btclk:       Bluetooth clock value at the time of the event.
 * @param[in]   error_code:  Error code from the toggle operation.
 * @return      none
 ****************************************************************************************
 */
void bts_am_toggle_a2dp_cis_handler(uint32_t btclk, uint8_t error_code);

/**
 ****************************************************************************************
 * @brief       Check whether to toggle A2DP and CIS.
 * @return      none
 ****************************************************************************************
 */
void bts_am_check_toggle_a2dp_cis(void);

/**
 ****************************************************************************************
 * @brief       Register callback for A2DP/CIS toggle completion.
 * @param[in]   cb: Callback function invoked when A2DP/CIS toggle completes.
 * @return      none
 ****************************************************************************************
 */
void bts_am_register_toggle_a2dp_cis_cmp_cb(void (*cb)(uint8_t device_id));

/* =============================== LE Audio ================================== */

/**
 ****************************************************************************************
 * @brief       Get the active LE Audio connection id.
 * @return      Active LE Audio connection id, BT_INVALID_DEVICE_ID if none.
 ****************************************************************************************
 */
uint8_t bts_am_lea_get_active_conlid(void);

/**
 ****************************************************************************************
 * @brief       Get the current playing LE Audio connection id.
 * @return      Current playing LE Audio connection id, BT_INVALID_DEVICE_ID if none.
 ****************************************************************************************
 */
uint8_t bts_am_lea_get_curr_playing_conlid(void);

/**
 ****************************************************************************************
 * @brief       Get the music streaming LE Audio connection id.
 * @return      Music streaming LE Audio connection id, BT_INVALID_DEVICE_ID if none.
 ****************************************************************************************
 */
uint8_t bts_am_lea_get_music_streaming_conlid(void);

uint8_t bts_am_select_last_paused_a2dp_device(void);

void bts_am_stop_a2dp_player(void);

void bts_am_stop_sco_player(void);

/* ============================= Audio Focus ================================= */

/**
 ****************************************************************************************
 * @brief       Get current focus audio type.
 * @return      Current audio type, see@bta_audio_type_t.
 ****************************************************************************************
 */
int bts_am_get_curr_focus_audio_type(void);

/**
 ****************************************************************************************
 * @brief       Check if the specified device is the background-to-foreground device.
 * @param[in]   address: Pointer to the Bluetooth address of the device to check.
 * @return      -true: the device is the background-to-foreground device.
 *              -false: the device is not the background-to-foreground device.
 ****************************************************************************************
 */
bool bts_am_current_is_bg_to_fg_device(const bt_bdaddr_t *address);

/**
 ****************************************************************************************
 * @brief       Request audio focus for the specified device and audio type.
 * @param[in]   info: Pointer to the focus request info.
 * @return      -true: audio focus request granted.
 *              -false: audio focus request denied.
 ****************************************************************************************
 */
bool bts_am_request_audio_focus(const bta_focus_info_t *info);

/**
 ****************************************************************************************
 * @brief       Abandon audio focus for the specified device and audio type.
 * @param[in]   info: Pointer to the focus info to abandon.
 * @return      -true: audio focus abandoned successfully.
 *              -false: failed to abandon audio focus.
 ****************************************************************************************
 */
bool bts_am_abandon_audio_focus(const bta_focus_info_t *info);

/**
 ****************************************************************************************
 * @brief       Register callback for allowing focus switch.
 * @param[in]   cb: Callback function to determine whether focus switch is allowed.
 * @return      none
 ****************************************************************************************
 */
void bts_am_register_allow_focus_switch_cb(cust_base_allow_focus_switch cb);

const bt_bdaddr_t *bts_am_get_device_addr_by_device_id(uint8_t device_id);
#ifdef __cplusplus
}
#endif

#endif /* __BTS_AM_API_H__ */