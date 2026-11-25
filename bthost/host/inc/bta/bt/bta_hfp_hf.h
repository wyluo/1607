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

#include "bta_types.h"
#include "bta_hfp.h"


/**
 ****************************************************************************************
 *  ____ _____  _      _   _ _____ ____    _   _ _____
 * | __ )_   _|/ \    | | | |  ___|  _ \  | | | |  ___|
 * |  _ \ | | / _ \   | |_| | |_  | |_) | | |_| | |_
 * | |_) || |/ ___ \  |  _  |  _| |  __/  |  _  |  _|
 * |____/ |_/_/   \_\ |_| |_|_|   |_|     |_| |_|_|
 *
 ****************************************************************************************
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 ****************************************************************************************
 * @brief       Register the hf event callbacks.
 * @param[in]   user: Registered user.
 * @param[in]   callbacks: Pointer to callbacks for handling hfp hf events.
 ****************************************************************************************
 */
void bta_hfp_hf_register_callbacks(bt_hfp_hf_callback_user_t user, bt_hfp_hf_callbacks_t *callbacks);

/**
 ****************************************************************************************
 * @brief       Ddinit the hfp profile.
 ****************************************************************************************
 */
void bta_hf_deinit(void);

/**
 ****************************************************************************************
 * @brief       Get the local HFP HF capabilities and configuration.
 * @param[out]  out_caps: Pointer to struct where local capabilities will be filled.
 *                        Must not be NULL.
 * @return      none
 ****************************************************************************************
 */
void bta_hf_get_local_caps(bt_hfp_local_caps_t *out_caps);

/**
 ****************************************************************************************
 * @brief       Connect to an audio gateway device.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 *              - Must not be NULL.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_connect(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Disconnect from an audio gateway device.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_disconnect(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Determine whether the hf is connected.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
bool bta_hf_is_connected(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Establish an audio connection(eSCO/SCO) with an audio gateway.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_connect_audio_link(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Terminate the audio connection with an audio gateway.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_disconnect_audio_link(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Check whether SCO/eSCO is connected.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      Whether connected.
 ****************************************************************************************
 */
bool bta_hf_is_audio_link_connected(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Place a call using the last number
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_call_redial(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Answer call
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_call_answer(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Hung up call
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_call_hangup(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Hold call.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_call_hold(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Hungup incoming when 3way incoming.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_3way_hungup_incoming(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Hold call.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_3way_hungup_active_accept_incomming(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Report battery level.
 * @param[in]   level: battery level.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_battery_report(uint8_t level);

/**
 ****************************************************************************************
 * @brief       Get ciev call state.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      Call status.
 ****************************************************************************************
 */
bt_hfp_call_state_t bta_hf_get_ciev_call_state(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Get ciev call setup state.
 * @return      Call setup status.
 ****************************************************************************************
 */
bt_hfp_callsetup_state_t bta_hf_get_ciev_callsetup_state(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Get ciev call held state.
 * @return      Call held status.
 ****************************************************************************************
 */
bt_hfp_callheld_state_t bta_hf_get_ciev_callheld_state(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Get HFP state iof specific mobile device address.
 * @param[in]   addr:Specify the mobile device address to get HFP state
 * @param[out]  hfp_state:Pointer at which pointer to indicate HFP state
 * @return      An error status
 ****************************************************************************************
 */
bta_profile_status_t bta_hf_get_hfp_state(const bt_bdaddr_t *addr, bta_hfp_state_t *hfp_state);

/**
 ****************************************************************************************
 * @brief       Get HFP call status of specific mobile device address.
 * @param[in]   addr:Specify the mobile device address to get HFP Call status.
 * @param[out]  call_status:Pointer at which pointer to indicate HFP Call status.
 * @return      An error status
 ****************************************************************************************
 */
bta_profile_status_t bta_hf_get_hfp_call_status(const bt_bdaddr_t *addr, bta_call_status_t *call_status);

/**
 ****************************************************************************************
 * @brief       HFP send battery level to specific mobile device address.
 * @param[in]   addr:Specify the mobile device address to get HFP Call status.
 * @param[out]  level:Battery level(0~100).
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hfp_hf_send_battery_level(const bt_bdaddr_t *addr, uint8_t level);

/**
 ****************************************************************************************
 * @brief       Send AT commands to the mobile phone at the specified address
 * @param[in]   addr:Specify the mobile device's address
 * @param[out]  at_cmd_str:The command string to be sent.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_hf_send_at_cmd(const bt_bdaddr_t *bd_addr, const char *at_cmd_str);

/**
 ****************************************************************************************
 * @brief       Determine whether the hf voice reconization is active.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      true if enable, false disable.
 ****************************************************************************************
 */
bool bta_hf_is_voice_rec_active(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       enable the hf voice reconization.
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device & ebale: true enable, false disable.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
 int bta_hf_voice_rec_active_enable(const bt_bdaddr_t *addr, bool enable);

/**
 ****************************************************************************************
 * @brief       Determine whether the call is virtual call
 * @param[in]   addr: Pointer to the Bluetooth address of the AG device.
 * @return      true is yes, false no.
 ****************************************************************************************
 */
bool bta_hf_current_is_virtual_call(const bt_bdaddr_t *addr);

#ifdef __cplusplus
}
#endif
