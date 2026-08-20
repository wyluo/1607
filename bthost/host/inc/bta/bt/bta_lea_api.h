
/****************************************************************************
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

#pragma once

#include "bt_le_types.h"
#include "bt_lea_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 ****************************************************************************************
 *         ____  _           _     _____    _         _    ____ ___
 *        | __ )| |_ __ _   | |   | ____|  / \       / \  |  _ \_ _|
 *        |  _ \| __/ _` |  | |   |  _|   / _ \     / _ \ | |_) | |
 *        | |_) | || (_| |  | |___| |___ / ___ \   / ___ \|  __/| |
 *        |____/ \__\__,_|  |_____|_____/_/   \_\ /_/   \_\_|  |___|
 *
 ****************************************************************************************
 */

/* --------------------------------------------------------------------------
 * LE Audio / Media / Call / Volume / Microphone
 * ------------------------------------------------------------------------*/

/**
 * @brief       Register LE Audio event callback
 * @param[in]   cb  Callback function
 */
void bta_lea_register_event_callback(bt_lea_evt_callback cb);

/**
 * @brief       Check if any LE Audio device is connected
 * @return      true if any LEA device connected, false otherwise
 */
bool bta_lea_is_any_lea_device_connected(void);

/**
 * @brief       Check if LE Audio device is connected
 * @param[in]   addr Device address
 * @return      true if LEA device connected, false otherwise
 */
bool bta_lea_is_lea_connected(const ble_bdaddr_t *addr);

/**
 * @brief       Get the number of connected LE Audio device.
 *
 * @return uint8_t the number of connected LE Audio device
 */
uint8_t bta_lea_get_connected_dev_num(void);

/**
 * @brief       Media control functions (play, pause, forward, backward, fast forward/reverse)
 * @param[in]   addr  Device address
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_mcp_media_play(const ble_bdaddr_t *addr);
int bta_lea_mcp_media_pause(const ble_bdaddr_t *addr);
int bta_lea_mcp_media_next_track(const ble_bdaddr_t *addr);
int bta_lea_mcp_media_prev_track(const ble_bdaddr_t *addr);
int bta_lea_mcp_media_fast_fw(const ble_bdaddr_t *addr);
int bta_lea_mcp_media_fast_rw(const ble_bdaddr_t *addr);

/**
 * @brief       Get MCP playback state
 * @param[in]   addr  Device address
 * @return      MCP playback state @see bt_lea_mcp_playback_state_t
 */
uint8_t bta_lea_mcp_get_media_state(const ble_bdaddr_t *addr);

/**
 * @brief       Call control functions (answer, terminate, hold, retrieve, originate, join)
 * @param[in]   addr     Device address
 * @param[in]   call_id  Call identifier
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_ccp_call_answer(const ble_bdaddr_t *addr, uint8_t call_id);
int bta_lea_ccp_call_terminate(const ble_bdaddr_t *addr, uint8_t call_id);
int bta_lea_ccp_call_hold(const ble_bdaddr_t *addr, uint8_t call_id);
int bta_lea_ccp_call_retrieve(const ble_bdaddr_t *addr, uint8_t call_id);
int bta_lea_ccp_call_originate(const ble_bdaddr_t *addr, uint8_t *uri, uint8_t uri_len);
int bta_lea_ccp_call_join(const ble_bdaddr_t *addr, uint8_t *call_ids, uint8_t call_num);

/**
 * @brief       Get call state and call state info
 * @param[in]   addr Device address
 * @return      call state @see bt_lea_com_call_state_e
 */
uint8_t bta_lea_ccp_get_call_state(const ble_bdaddr_t *addr, bt_lea_call_info_t calls[BT_LEA_CALL_LIST_SIZE_MAX]);

/**
 * @brief       Volume control functions
 * @param[in]   addr  Device address
 * @param[in]   le_vol  0 - 255
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_vcp_volume_mute(void);
int bta_lea_vcp_volume_unmute(void);
int bta_lea_vcp_volume_up(const ble_bdaddr_t *addr);
int bta_lea_vcp_volume_down(const ble_bdaddr_t *addr);
int bta_lea_vcp_volume_set_abs(const ble_bdaddr_t *addr, uint8_t le_vol);

/**
 * @brief       Convert LE volume to local volume
 * @param[in]   le_vol  LE volume
 * @return      Local volume
 */
uint8_t bta_lea_vcp_convert_le_vol_to_local_vol(uint8_t le_vol);

/**
 * @brief       Get real-time volume of remote device
 * @param[in]   addr  Device address
 * @return      Current volume
 */
uint8_t bta_lea_vcp_get_real_time_volume(const ble_bdaddr_t *addr);

/**
 * @brief       Get microphone state of a device
 * @param[in]   addr  Device address
 * @return      Microphone state
 */
uint8_t bta_lea_micp_get_mic_state(const ble_bdaddr_t *addr);

/**
 * @brief       Set microphone mute state
 * @param[in]   mute  true to mute, false to unmute
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_micp_set_mute(uint8_t mute);

/**
 * @brief       Get the RSI for CSIP (Coordinated Set Identification Profile)
 * @param[out]  rsi  Pointer to RSI structure to fill
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_csip_get_rsi(bt_lea_rsi_t *rsi);

/**
 * @brief       Set whether the SIRK (Set Identity Resolving Key) is encrypted for CSIP
 * @param[in]   encrypted  true to enable encrypted sirk, false plain text sirk
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_csip_set_sirk_encrypted(bool encrypted);

/**
 * @brief       Set codec configuration for a BAP ASE
 * @param[in]   ase_lid       ASE local identifier
 * @param[in]   codec_id      Codec identifier structure
 * @param[in]   ntf_qos_req   Pointer to QoS request for notification
 * @param[in]   ntf_codec_cfg Pointer to codec configuration for notification
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_bap_set_codec_config(uint8_t ase_lid, const bt_lea_codec_id_t *codec_id,
                                 const bt_lea_qos_req_t *ntf_qos_req,
                                 const bt_lea_codec_cfg_t *ntf_codec_cfg);

/**
 * @brief       Get ASE (Audio Stream Endpoint) information for a given ASE LID
 * @param[in]   ase_lid    ASE local identifier
 * @param[out]  ase_info   Pointer to ASE information structure to fill
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_bap_get_ase_info(uint8_t ase_lid, bt_lea_ascs_ase_t *ase_info);

/**
 * @brief       Get the current LE Audio context type by ASE LID
 * @param[in]   ase_lid  ASE local identifier
 * @return      Current context type for the ASE
 */
bt_lea_context_type_t bta_lea_get_curr_context_bf_by_ase_lid(uint8_t ase_lid);

/**
 * @brief       Delete cached LEA GATT service data on a device
 * @param[in]   addr      BLE device address
 * @param[in]   svc_uuid  Service UUID to delete from cache
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_gattc_delete_cache(const ble_bdaddr_t *addr, uint32_t svc_uuid);

/**
 * @brief       Delete all cached LEA GATT services for all devices
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_gattc_delete_all_cache(void);

/**
 * @brief       Enable or Disable LEA Feature.
 *
 * @param[in]   enable Enable or Disable
 *
 * @return       0 if successful, non-zero otherwise
 */
int bta_lea_enable_le_audio_feature(bool enable);

#define bta_lea_switch(enable)  bta_lea_enable_le_audio_feature(enable)

/**
 * @brief Allow specified device to access to LEA service when lea is disabled
 *
 * @param[in]   addr Pointer to connected device address
 *
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_allow_access_to_lea_services(const ble_bdaddr_t *addr);

/**
 * @brief Enable and choose to start BIS scan procedure, including scan
 *        and select with location bf and broadcast code preset.
 *
 * @param[in]   select_loc_bf  Bitfield indicating the selected Broadcast Sink
 *              locations (e.g. left, right, stereo).
 * @param[in]   p_bcast_code  Pointer to the Broadcast Code used to decrypt
 *              encrypted BIS streams.
 * @param[in]   enable_scan  Enable broadcast source scan procedure.
 * @param[in]   p_cbs  Event callback set used to notify BIS Sink related
 *              scan, PA, and BIG state changes.
 *
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_bis_set_sink_param(uint32_t select_loc_bf, const uint8_t *p_bcast_code,
                               bool enable_scan, bt_ble_bis_sink_evt_cbs_t *p_cbs);

/**
 * @brief Enable or disable BIS source scan for BIS sink procedure,
 *        should set sink param first.
 *
 * @param[in]   enable  Enable or disable broadcast source scan procedure.
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_bis_enable_sink_scan(bool enable);

/**
 * @brief Start BIS synchronization procedure. Initiates synchronization to a
 *        Broadcast Isochronous Group (BIG) for a given broadcaster. Should set
 *        sink param first.
 *
 * @param[in]   enable  Enable bis sync or stop (cancel optinal) sync.
 * @param[in]   cancel  Cancel bis sync first before stop sync.
 * @param[in]   p_src_addr  Pointer to the broadcaster device address.
 * @param[in]   src_adv_sid  Extended Advertising SID associated with the broadcaster.
 * @param[in]   sync_timeout_s  BIG synchronization timeout, in seconds.
 *
 * @return      0 on success, or a negative error code on failure.
 */
int bta_lea_bis_enable_bis_sync(bool enable, bool cancel, ble_bdaddr_t *p_src_addr,
                                uint8_t src_adv_sid, uint16_t sync_timeout_s);

/**
 * @brief Send PA synchronization info to peer tws device procedure.
 *
 * @param[in]   sync_hdl  Periodic Advertising Train local handle
 *
 * @return      0 on success, or a negative error code on failure.
 */
int bta_lea_bis_scan_past_info_send(uint16_t sync_hdl);

/**
 * @brief Register a callback to prepare the customer data for advertising.
 *
 * @param[in]   cb  Callback to prepare the customer data for advertising.
 *                  p_data[out]
 *                  max_len[in]
 *
 * @return      None.
 */
void bta_lea_adv_customer_data_prepare_cb_register(uint8_t (*cb)(uint8_t *p_data, uint8_t max_len));

/**
 * @brief Send the user confirmation to the peer device.
 *
 * @param[in]   addr  Peer device address.
 * @param[in]   cfm   User confirmation.
 *
 * @return      0 on success, or a negative error code on failure.
 */
int bta_lea_send_user_cfm(const ble_bdaddr_t *addr,
                          bt_lea_user_cfm_type_e type, const bt_lea_user_cfm_t *p_cfm);

/**
 * @brief       Set local LEA device configurations
 * @param[in]   p_cfg configurations
 * @return      0 if successful, non-zero otherwise
 */
int bta_lea_set_device_config(const bt_lea_dev_cfg_t *p_cfg);

#ifdef __cplusplus
}
#endif
