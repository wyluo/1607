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

#include "bt_base_types.h"
#include "bt_base_attributes.h"
#include "bt_am_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int(*bta_am_audio_event_cb)(bt_bdaddr_t *addr, enum app_bt_base_event_t event, uint32_t data);

/**
 ****************************************************************************************
 *    ____  _             _             _ _            _    ____ ___
 *   | __ )| |_ __ _     / \  _   _  __| (_) ___      / \  |  _ \_ _|
 *   |  _ \| __/ _` |   / _ \| | | |/ _` | |/ _ \    / _ \ | |_) | |
 *   | |_) | || (_| |  / ___ \ |_| | (_| | | (_) |  / ___ \|  __/| |
 *   |____/ \__\__,_| /_/   \_\__,_|\__,_|_|\___/  /_/   \_\_|  |___|
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief       Get current audio focus.
 * @return      see@bt_audio_focus_type_t
 ****************************************************************************************
 */
int bta_am_get_curr_audio_focus_type(void);

/**
 ****************************************************************************************
 * @brief       Switch streaming sco.
 * @return      none
 ****************************************************************************************
 */
void bta_am_switch_streaming_sco(void);

/**
 ****************************************************************************************
 * @brief       Switch streaming a2dp.
 * @return      none
 ****************************************************************************************
 */
void bta_am_switch_streaming_a2dp(void);

/**
 ****************************************************************************************
 * @brief       Switch the audio stream from a2dp to cis.
 * @return      none
 ****************************************************************************************
 */
void bta_am_toggle_a2dp_cis(void);

/**
 ****************************************************************************************
 * @brief       Switch the audio sco stream to background and hold it.
 * @return      none
 ****************************************************************************************
 */
void bta_am_hold_background_switch(void);

/**
 ****************************************************************************************
 * @brief       Local volume up.
 * @return      none
 ****************************************************************************************
 */
void bta_am_set_local_volume_up(void);

/**
 ****************************************************************************************
 * @brief       Local volume down.
 * @return      none
 ****************************************************************************************
 */
void bta_am_set_local_volume_down(void);

/**
 ****************************************************************************************
 * @brief       Local volume up by volume step.
 * @note        vol_step is the step to increase volume.
 * @param[in]   vol_step:1~15
 * @return      none
 ****************************************************************************************
 */
void bta_am_set_local_volume_up_by_step(uint8_t vol_step);

/**
 ****************************************************************************************
 * @brief       Local volume down by volume step.
 * @note        vol_step is the step to decrease volume.
 * @param[in]   vol_step:1~15
 * @return      none
 ****************************************************************************************
 */
void bta_am_set_local_volume_down_by_step(uint8_t vol_step);

/**
 ****************************************************************************************
 * @brief       Get current playing sco device addr.
 * @return      addr
 ****************************************************************************************
 */
const bt_bdaddr_t* bta_am_get_curr_playing_sco(void);

/**
 ****************************************************************************************
 * @brief       Get current playing a2dp device addr.
 * @return      addr
 ****************************************************************************************
 */
const bt_bdaddr_t* bta_am_get_curr_playing_a2dp(void);

/**
 ****************************************************************************************
 * @brief       Update local focus and remote
 * @note        Update focus to the new addr's device,old device loss the focus.
 * @return      none
 ****************************************************************************************
 */
void bta_am_update_focus(bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       audio event callback for user
 * @return      none
 ****************************************************************************************
 */
void bta_am_audio_callback_init(bta_am_audio_event_cb cb);

/**
 ****************************************************************************************
 * @brief       Stop a2dp player
 * @return      /
 ****************************************************************************************
 */
void bta_am_stop_a2dp_player(void);

/**
 ****************************************************************************************
 * @brief       Stop sco player
 * @return      /
 ****************************************************************************************
 */
void bta_am_stop_sco_player(void);

/**
 ****************************************************************************************
 * @brief       Get current focused audio type.
 * @return      audio type, see@bt_audio_focus_type_t
 ****************************************************************************************
 */
int bta_am_get_curr_focus_audio_type(void);

/**
 ****************************************************************************************
 * @brief       Check if the given device is the one being switched from background to foreground.
 * @param[in]   address  Bluetooth address of the device to check.
 * @return      -true: the device is the background-to-foreground device.
 *              -false: the device is not.
 ****************************************************************************************
 */
bool bta_am_current_is_bg_to_fg_device(const bt_bdaddr_t *address);

/**
 ****************************************************************************************
 * @brief       Request audio focus for a specific user and stream type.
 * @param[in]   info         Pointer to focus_info_t containing the user identifier,
 *                           stream type, Bluetooth address, and callback function.
 * @return      /
 ****************************************************************************************
 */
void bta_am_request_audio_focus(const bta_focus_info_t *info);

/**
 ****************************************************************************************
 * @brief       Abandon audio focus for a specific user and stream type.
 * @param[in]   info         Pointer to focus_info_t containing the user identifier,
 *                           stream type, and Bluetooth address.
 * @return       /
 ****************************************************************************************
 */
void bta_am_abandon_audio_focus(const bta_focus_info_t *info);

/**
 ****************************************************************************************
 * @brief       Get the a2dp device address.
 * @return      Pointer to the Bluetooth address of the current a2dp device, NULL if not available.
 ****************************************************************************************
 */
bt_bdaddr_t* bta_am_get_a2dp_device(void);

/**
 ****************************************************************************************
 * @brief       Get the hfp device address.
 * @return      Pointer to the Bluetooth address of the current hfp device, NULL if not available.
 ****************************************************************************************
 */
bt_bdaddr_t* bta_am_get_hfp_device(void);

/**
 ****************************************************************************************
 * @brief       custom allow focus switch callback for user register
 * @return      none
 ****************************************************************************************
 */
void bta_am_register_allow_focus_switch_cb(cust_base_allow_focus_switch cb);

#ifdef __cplusplus
}
#endif