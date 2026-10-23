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
int bta_tws_get_curr_audio_focus_type(void);

/**
 ****************************************************************************************
 * @brief       Switch streaming sco.
 * @return      none
 ****************************************************************************************
 */
void bta_tws_switch_streaming_sco(void);

/**
 ****************************************************************************************
 * @brief       Switch streaming a2dp.
 * @return      none
 ****************************************************************************************
 */
void bta_tws_switch_streaming_a2dp(void);

/**
 ****************************************************************************************
 * @brief       Switch the audio stream from a2dp to cis.
 * @return      none
 ****************************************************************************************
 */
void bta_tws_toggle_a2dp_cis(void);

/**
 ****************************************************************************************
 * @brief       Switch the audio stream from a2dp to cis.
 * @return      none
 ****************************************************************************************
 */
void bta_tws_hold_background_switch(void);

/**
 ****************************************************************************************
 * @brief       Local volume up.
 * @return      none
 ****************************************************************************************
 */
void bta_tws_set_local_volume_up(void);

/**
 ****************************************************************************************
 * @brief       Local volume down.
 * @return      none
 ****************************************************************************************
 */
void bta_tws_set_local_volume_down(void);

/**
 ****************************************************************************************
 * @brief       Local volume up by volume step.
 * @note        vol_step is the step to increase volume.
 * @return      none
 ****************************************************************************************
 */
void bta_tws_set_local_volume_up_by_step(uint8_t vol_step);

/**
 ****************************************************************************************
 * @brief       Local volume down by volume step.
 * @note        vol_step is the step to decrease volume.
 * @return      none
 ****************************************************************************************
 */
void bta_tws_set_local_volume_down_by_step(uint8_t vol_step);

/**
 ****************************************************************************************
 * @brief       Check if there are any sco connections.
 * @return      -true: has sco connected.
 *              -false: not any sco.
 ****************************************************************************************
 */
bool bta_tws_is_sco_active(void);

/**
 ****************************************************************************************
 * @brief       Check if there are any call active.
 * @return      -true: has call active.
 *              -false: not any call active.
 ****************************************************************************************
 */
bool bta_tws_is_call_active(void);

/**
 ****************************************************************************************
 * @brief       Check if there are any music active.
 * @return      -true: has call active.
 *              -false: not any call active.
 ****************************************************************************************
 */
bool bta_tws_is_music_active(void);

/**
 ****************************************************************************************
 * @brief       Get current playing sco device id.
 * @return      addr
 ****************************************************************************************
 */
bt_bdaddr_t* bta_tws_get_curr_playing_sco(void);

/**
 ****************************************************************************************
 * @brief       Get current playing a2dp device id.
 * @return      addr
 ****************************************************************************************
 */
bt_bdaddr_t* bta_tws_get_curr_playing_a2dp(void);

/**
 ****************************************************************************************
 * @brief       Update local focus and remote
 * @note        Update focus to the new addr's device,old device loss the focus.
 * @return      none
 ****************************************************************************************
 */
void bta_tws_update_focus(bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       audio event callback for user
 * @return      none
 ****************************************************************************************
 */
void bta_tws_audio_callback_init(int(*bta_am_audio_event_cb)(bt_bdaddr_t *addr, enum app_bt_base_event_t event, uint32_t data));

/**
 ****************************************************************************************
 * @brief       get last paused a2dp device
 * @return      device id
 ****************************************************************************************
 */
uint8_t bta_tws_get_last_paused_a2dp_device(void);

/**
 ****************************************************************************************
 * @brief       Stop a2dp player
 * @return      /
 ****************************************************************************************
 */
void bta_tws_stop_a2dp_player(void);

/**
 ****************************************************************************************
 * @brief       Stop sco player
 * @return      /
 ****************************************************************************************
 */
void bta_tws_stop_sco_player(void);

/**
 ****************************************************************************************
 * @brief       Get current focus audio type.
 * @return      Current audio type, see@bta_audio_type_t.
 ****************************************************************************************
 */
int bta_tws_get_curr_focus_audio_type(void);

/**
 ****************************************************************************************
 * @brief       Check if the specified device is the background-to-foreground device.
 * @param[in]   address: Pointer to the Bluetooth address of the device to check.
 * @return      -true: the device is the background-to-foreground device.
 *              -false: the device is not the background-to-foreground device.
 ****************************************************************************************
 */
bool bta_tws_current_is_bg_to_fg_device(const bt_bdaddr_t *address);

/**
 ****************************************************************************************
 * @brief       Request audio focus for the specified device and audio type.
 * @param[in]   info: Pointer to the focus request info, see@bta_focus_info_t.
 * @return      -true: audio focus request granted.
 *              -false: audio focus request denied.
 ****************************************************************************************
 */
bool bta_tws_request_audio_focus(const bta_focus_info_t *info);

/**
 ****************************************************************************************
 * @brief       Abandon audio focus for the specified device and audio type.
 * @param[in]   info: Pointer to the focus info to abandon, see@bta_focus_info_t.
 * @return      -true: audio focus abandoned successfully.
 *              -false: failed to abandon audio focus.
 ****************************************************************************************
 */
bool bta_tws_abandon_audio_focus(bta_focus_info_t *info);
#ifdef __cplusplus
}
#endif
