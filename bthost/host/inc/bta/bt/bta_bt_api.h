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
#include "bt_a2dp_types.h"
#include "bt_avrcp_types.h"
#include "bt_dip_types.h"
#include "bt_hfp_types.h"
#include "bt_pbap_types.h"
#include "bt_hid_types.h"
#include "bt_spp_types.h"
#include "bt_iap2_types.h"

#include "bta_types.h"

#include "bta_a2dp_sink.h"
#include "bta_a2dp_src.h"
#include "bta_avrcp.h"
#include "bta_dip.h"
#include "bta_hfp_ag.h"
#include "bta_hfp_hf.h"
#include "bta_spp.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 ****************************************************************************************
 * @brief       Callback function type for SCO/eSCO connection requests.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      true to allow the request and proceed with further processing
 *              (typically by the audio manager);
 *              false to immediately reject the SCO/eSCO connection.
 ****************************************************************************************
 */
typedef bool (*bta_sco_connection_reqeust_callback_t)(const bt_bdaddr_t *addr);

typedef void (*BSIR_event_callback_t)(uint8_t is_in_band_ring);
typedef void (*bta_l2cap_process_echo_req_cb)(const bt_bdaddr_t *addr, uint8_t sigid, const uint8_t *data, uint8_t data_len);
typedef void (*bta_l2cap_process_echo_rsp_cb)(const bt_bdaddr_t *addr, uint8_t sigid, const uint8_t *data, uint8_t data_len);
typedef void (*bta_l2cap_fill_in_echo_req_cb)(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Config checker logging in main loop.
 * @param[in]   interval: Logging interval in milliseconds. Set to 0 to disable.
 ****************************************************************************************
 */
void bta_bt_config_checker_logging(uint32_t interval);

void bta_bt_register_callbacks(bt_callback_user_t user, bt_callbacks_t *callbacks);

bool bta_bt_get_addr_by_conhdl(uint16_t conhdl, bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Convert the device id to address.
 * @param[in]   device_id: Bluetooth device local id.
 * @param[out]  addr: Pointer to the Bluetooth address of peer device.
 * @return      Whether successful or not.
 ****************************************************************************************
 */
bool bta_get_addr_by_device_id(uint8_t device_id, bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Convert the address to device id.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      Bluetooth device local id.
 ****************************************************************************************
 */
uint8_t bta_get_device_id_by_addr(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Convert the address to connection handle.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      Bluetooth device connection handle.
 ****************************************************************************************
 */
uint16_t bta_get_conhdl_by_addr(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Check if a real ACL connection exists with the peer device.
 *
 * @note        This function checks the actual BT ACL link status only.
 *              It does NOT consider the TWS snoop link as a valid ACL connection.
 *
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      true if a real ACL connection exists, false otherwise.
 ****************************************************************************************
 */
bool bta_bt_acl_is_connected(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Check if the real ACL link with the peer device is encrypted.
 *
 * @note        This function checks the encryption status of the actual BT ACL link only.
 *              It does NOT consider the TWS snoop link as a valid ACL connection.
 *
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      true if the real ACL link is encrypted, false otherwise.
 ****************************************************************************************
 */
bool bta_bt_acl_is_encrypted(const bt_bdaddr_t *addr);

int bta_bt_acl_connect(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Disconnect Bluetooth ACL.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      0: Success. Otherwise, failed.
 ****************************************************************************************
 */
int bta_bt_acl_disconnect(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Cancel connecting Bluetooth ACL.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      0: Success. Otherwise, failed.
 ****************************************************************************************
 */
int bta_bt_acl_cancel_connect(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Write Extended Inquiry Response.
 * @param[in]   eir: eir data
 * @return      0: Success. Otherwise, failed.
 ****************************************************************************************
 */
int bta_bt_write_eir(const bt_extended_inquiry_response_t *eir);

/**
 ****************************************************************************************
 * @brief       Read remote name (will send hci command).
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      0: Success. Otherwise, failed.
 *
 * Will be reported to bt callback if received.
 ****************************************************************************************
 */
int bta_bt_read_remote_name(const bt_bdaddr_t *addr);

/**
 * @brief       Set ACL link supervision timeout.
 *
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   timeout_slot: slot number of timeout (each slot 0.625ms)
 * @return int  0: Success. Otherwise, failed.
 */
int bta_bt_set_link_supervision_timeout(const bt_bdaddr_t *addr, uint16_t timeout_slot);

/**
 * @brief       Set scan activity.
 *
 * @param[in]   scan_type: page scan or inquiry scan
 * @param[in]   scan_interval: slot number of scan interval (each slot 0.625ms)
 * @param[in]   scan_window: slot number of scan window (each slot 0.625ms)
 * @return int  0: Success. Otherwise, failed.
 */
int bta_bt_set_scan_activity(bt_scan_type_t scan_type, uint16_t scan_interval, uint16_t scan_window);

/**
 * @brief       Set access mode.
 *
 * @param[in]   mode: access mode
 * @return int  0: Success. Otherwise, failed.
 */
int bta_bt_set_access_mode(bt_access_mode_t mode);

/**
 ****************************************************************************************
 * @brief       Get bt access mode.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      Bluetooth device connection handle.
 ****************************************************************************************
 */
bt_access_mode_t bta_get_access_mode();

/**
 ****************************************************************************************
 *@ brief linearly maps unsigned values from one range to another range
 *@ param [in] from_val : from the input value to be mapped to val
 *@ param [in] from_min : from minimum value of input range
 *@ param [in] from_max : maximum value of input range from _max
 *@ param [in] to_min : The minimum value of the output range
 *@ param [in] to_max : The maximum value of the output range
 *@ return     The unsigned integer value after  mapping (if the input value exceeds the range,
               it is usually clamped or calculated in linear proportion)
****************************************************************************************
*/
uint32_t bta_unsigned_range_value_map(uint32_t from_val, uint32_t from_min, uint32_t from_max, uint32_t to_min, uint32_t to_max);

/**
 ****************************************************************************************
 * @brief       Get remote lmp version.
 * @param[in]   addr: Bluetooth device local id.
 * @param[in]   remote_version: Bluetooth device local id.
 * @return      Bluetooth device connection handle.
 ****************************************************************************************
 */
bool bta_get_remote_version(const bt_bdaddr_t *addr, bt_remote_version_t *remote_version);

/**
 ****************************************************************************************
 * @brief       Register l2cap enco callback.
 * @param[in]   process_echo_req: Process echo req callback.
 * @param[in]   process_echo_rsp: Process echo rsp callback.
 * @param[in]   fill_in_echo_req: Fill echo req data callback when send echo req.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_l2cap_echo_init(bta_l2cap_process_echo_req_cb process_echo_req,
                        bta_l2cap_process_echo_rsp_cb process_echo_rsp,
                        bta_l2cap_fill_in_echo_req_cb fill_in_echo_req);

/**
 ****************************************************************************************
 * @brief       Send l2cap echo req.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   data: Echo req data.
 * @param[in]   data_len: Echo req data len.
 * @param[out]  sigid: Pointer to store the signaling identifier of the echo request.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_l2cap_send_echo_req(const bt_bdaddr_t *addr, const uint8_t *data, uint16_t data_len, uint8_t *sigid);

/**
 ****************************************************************************************
 * @brief       Send l2cap echo rsp.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   sigid: l2cap signal id, see@bta_l2cap_process_echo_req_cb.
 * @param[in]   data: Echo rsp data.
 * @param[in]   data_len: Echo rsp data.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_l2cap_send_echo_rsp(const bt_bdaddr_t *addr, uint8_t sigid, const uint8_t *data, uint16_t data_len);

/**
 ****************************************************************************************
 * @brief       Set BR/EDR local name.
 * @param[in]   name: Pointer to the name.
 * @param[in]   len: name len.
 * @note        This function not write back to factory.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_bt_set_local_name(const char *name, uint8_t len);

/**
 ****************************************************************************************
 * @brief       Get BR/EDR local name.
 * @param[out]  name_buf: Pointer to the name buffer.
 * @param[in]   buf_len: buffer len.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_bt_get_local_name(char *name_buf, uint8_t buf_len);

/**
 ****************************************************************************************
 * @brief       Set BR/EDR local address.
 * @param[in]   addr: Pointer to the Bluetooth address of local device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_bt_set_local_addr(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Get BR/EDR local address.
 * @param[out]  addr: Pointer to the Bluetooth address of local device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_bt_get_local_addr(bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Register callback for fill manufacture eir data.
 * @note        eir_manufacture_data_callback will be call.
 ****************************************************************************************
 */
void bta_register_eir_manufacture_data_callback(void (*cb)(uint8_t *buff, uint32_t *offset));

bool bta_is_bt_initiator(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Check connection is central.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      Central or not.
 ****************************************************************************************
 */
bool bta_is_bt_central(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       enable/exit bt sleep mode.
 * @param[in]   user: user type.
 * @param[in]   enable: enable/disable.
 ****************************************************************************************
 */
void bta_bt_write_sleep_enable(uint8_t user, bool enable);

/**
 ****************************************************************************************
 * @brief       Check connection is in sniff.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      In sniff mode or not.
 ****************************************************************************************
 */
bool bta_is_in_sniff_mode(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Update connection qos.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   tpoll_slot:
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_update_bt_device_qos(const bt_bdaddr_t *addr, uint8_t tpoll_slot);

/**
 ****************************************************************************************
 * @brief       Exit sniff mode.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_exit_sniff(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Exit mhdt mode.
 * @param[in]   bdaddr: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_request_exit_mhdt_mode(const bt_bdaddr_t *bdaddr);

/**
 ****************************************************************************************
 * @brief       Enter mhdt mode.
 * @param[in]   bdaddr: Pointer to the Bluetooth address of peer device.
 * @param[in]   tx_rates: Pointer to the Bluetooth address of peer device.
 * @param[in]   rx_rates: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_request_enter_mhdt_mode(const bt_bdaddr_t *bdaddr, uint8_t tx_rates, uint8_t rx_rates);

/**
 ****************************************************************************************
 * @brief       set link policy prevent evnet.
 * @param[in]   enable: true:prevent sniff   false:allow sniff
 *              addr: mobile device address.
 ****************************************************************************************
 */
int bta_prevent_sniff_set(const bt_bdaddr_t *bdaddr, bool enable);

/**
 ****************************************************************************************
 * @brief       Register bt sniff config callback.
 * @param[in]   cb: Pointer to the sniff config callback.
 ****************************************************************************************
 */
void bta_register_bt_sniff_config_callback(bool (*cb)(bt_sniff_info_t *));

/**
 ****************************************************************************************
 * @brief       Register mhdt mode changed callback.
 * @param[in]   cb: Pointer to the mhdt mode changed callback.
 ****************************************************************************************
 */
void bta_register_mhdt_mode_change_callback(void (*cb)(struct bdaddr_t remote, bool isIn_mhdt_mode));

/**
 ****************************************************************************************
 * @brief       Register hci log report callback.
 * @param[in]   cb: Pointer to the hci log report callback. direction 0:tx 1:rx
 ****************************************************************************************
 */
void bta_register_hci_log_report_callback(bool (*cb)(uint8_t direction, const uint8_t *buf, uint16_t len));

/**
 ****************************************************************************************
 * @brief       Set ACL link monitor.
 * @param[in]   remote: Pointer to the Bluetooth address of peer device.
 * @param[in]   control_flag:
 * @param[in]   report_format:
 * @param[in]   data_format:
 * @param[in]   report_unit:
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_bt_set_acl_link_monitor(const bt_bdaddr_t *remote, uint8_t control_flag, uint8_t report_format,
                                uint32_t data_format, uint8_t report_unit);

/**
 ****************************************************************************************
 * @brief       Retrieves the PSM associated with a given CID.
 *
 * @param[in]   conhdl  Connection handle identifying the ACL link.
 * @param[in]   scid    Set to true if `cid` is a Source CID, false if it is a Destination CID.
 * @param[in]   cid     Channel Identifier (either SCID or DCID based on `scid`).
 *
 * @return      The PSM value corresponding to the specified CID. Returns 0 if not found.
 ****************************************************************************************
 */
uint16_t bta_l2cap_get_psm_by_cid(uint16_t conhdl, bool scid, uint16_t cid);

/**
 ****************************************************************************************
 * @brief       APP get pts test device addr.
 * @return      addr: Pointer to the Bluetooth address of the pts device.
 ****************************************************************************************
 */
bt_bdaddr_t *bta_get_pts_address(void);

/**
 ****************************************************************************************
 * @brief       Set BT AFH Host channel classification to controller.
 * @return      Status of sending BT Host channel classification cmd.
 ****************************************************************************************
 */
int bta_bt_set_afh_chn_classification(bta_bt_chn_map_t channel_map);

/**
 ****************************************************************************************
 * @brief       Start inquiry devices.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_bt_start_inquiry(void);

/**
 ****************************************************************************************
 * @brief       Cancel inquiry devices process.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_bt_cancel_inquiry(void);

/**
 ****************************************************************************************
 * @brief       Get the BT role used for voice report
 * @return      bt voice report role
 ****************************************************************************************
 */
bt_role_t bta_bt_get_report_bt_role(void);

/**
 ****************************************************************************************
 * @brief       To get voice report channel
 * @return      channel num
 ****************************************************************************************
 */
uint32_t bta_bt_get_voice_report_channel(void);

/**
 ****************************************************************************************
 *    ____ _______         _____  ____          _____             _____ _____
 *   |  _ \__   __|/\     |  __ \|  _ \   /\   |  __ \      /\   |  __ \_   _|
 *   | |_) | | |  /  \    | |__) | |_) | /  \  | |__) |    /  \  | |__) || |
 *   |  _ <  | | / /\ \   |  ___/|  _ < / /\ \ |  ___/    / /\ \ |  ___/ | |
 *   | |_) | | |/ ____ \  | |    | |_) / ____ \| |       / ____ \| |    _| |_
 *   |____/  |_/_/    \_\ |_|    |____/_/    \_\_|      /_/    \_\_|   |_____|
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief       Register the pbap event callbacks.
 * @param[in]   user: Registered user.
 * @param[in]   callbacks: Pointer to callbacks for handling pbap hf events.
 ****************************************************************************************
 */
void bta_pbap_register_callbacks(bt_pbap_callback_user_t user, bt_pbap_callbacks_t *callbacks);

/**
 ****************************************************************************************
 * @brief       Get the size of the phonebook from the remote PBAP server
 * @param[in]   remote: Pointer to the Bluetooth address of the remote device
 * @param[in]   search_param: Pointer to the PBAP search parameter structure for filtering
 * @return      None
 ****************************************************************************************
 */
void bta_pbap_client_get_phonebook_size(const bt_bdaddr_t *remote, bt_pbap_request_search_param_t *search_param);

/**
 ****************************************************************************************
 * @brief       Get the phonebook data (PB) from the remote PBAP server
 * @param[in]   remote: Pointer to the Bluetooth address of the remote device
 * @param[in]   search_param: Pointer to the PBAP search parameter structure for filtering
 * @return      None
 ****************************************************************************************
 */
void bta_pbap_client_get_phonebook_pb(const bt_bdaddr_t *remote, bt_pbap_request_search_param_t *search_param);

/**
 ****************************************************************************************
 * @brief       Search vCard entries by telephone number from the remote PBAP server
 * @param[in]   remote: Pointer to the Bluetooth address of the remote device
 * @param[in]   search_param: Pointer to the PBAP search parameter structure for filtering
 * @return      True if the search request is sent successfully, False otherwise
 ****************************************************************************************
 */
bool bta_pbap_client_list_search_vcard_by_telephone(const bt_bdaddr_t *remote, bt_pbap_request_search_param_t *search_param);

/**
 ****************************************************************************************
 * @brief       Check if a remote BT/BLE device supports LE Audio (LEA)
 * @param[in]   addr  Remote BT/BLE device address
 * @return      true if the device supports LE Audio, false otherwise
 ****************************************************************************************
 */
bool bta_is_remote_support_lea(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief Check whether the profile corresponding to the specified UUID allows SDP query from target device
 *
 * @param addr Pointer to remote Bluetooth device address
 *             - If NULL: The judgment takes effect globally for all connected devices
 *             - If valid non-NULL address: Only judge permission for this specific device
 * @param uuid_data Pointer to buffer storing binary UUID data of target profile
 * @param uuid_len Byte length of the UUID binary data
 *
 * @return bool Permission status
 *             true: The profile is discoverable via SDP by the target device
 *             false: SDP query of this profile is blocked for the target device
 *                   or the UUID corresponding SDP record is not registered.
 ****************************************************************************************
 */
bool bta_sdp_get_profile_discoverable(const bt_bdaddr_t *addr, const uint8_t *uuid_data, uint8_t uuid_len);

/**
 ****************************************************************************************
 * @brief Set the SDP discoverable state of the profile matched by target UUID
 *
 * The undiscoverable state is used to prevent remote devices from connecting to the corresponding profile.
 * Common supported profiles include HFP HF, HFP AG, A2DP SRC, A2DP SINK, HID DEVICE, AVRCP CT, AVRCP TG.
 * HFP HF UUID           0x11,0x1E
 * HFP AG UUID           0x11,0x1F
 * A2DP SRC UUID         0x11,0x0A
 * A2DP SINK UUID        0x11,0x0B
 * AVRCP CT UUID         0x11,0x0E
 * AVRCP TG UUID         0x11,0x0C
 * HID DEVICE UUID       0x11,0x24
 *
 * @param addr Pointer to remote Bluetooth device address
 *             - NULL: Configuration applies globally to all remote devices
 *             - Valid non-NULL address: Configuration only takes effect for this single specified device
 *               Logic when discoverable = false:
 *               1. addr == NULL: The target profile cannot be connected by ANY remote device
 *               2. valid non-NULL addr: The target profile cannot be connected only by this specific device
 * @param uuid_data Pointer to binary UUID data of the target profile
 * @param uuid_len Byte length of the UUID binary data buffer
 * @param discoverable Profile SDP discoverable flag
 *             true: SDK default value of discoverable flag for registered UUID SDP records is true, the profile
 *                   is visible via SDP query; Setting true for an existing UUID will clear all restricted
 *                   non-discoverable device addresses forcibly
 *             false: Hide this profile from SDP queries of matched devices
 *
 ****************************************************************************************
 */
void bta_sdp_set_profile_discoverable(const bt_bdaddr_t *addr, const uint8_t *uuid_data,
                                      uint8_t uuid_len, bool discoverable);

/**
 ****************************************************************************************
 * @brief       Set the maximum DAC volume level for Bluetooth audio path
 * @param[in]   max_level: Maximum DAC volume index value obtained from codec HAL
 * @return      None
 ****************************************************************************************
 */
void bta_bt_set_max_dac_volume_level(uint8_t max_level);

/**
 ****************************************************************************************
 * @brief       Get the configured minimum DAC volume level of Bluetooth audio
 * @return      Configured minimum DAC volume index
 ****************************************************************************************
 */
uint8_t bta_bt_get_min_dac_volume_level(void);

/**
 ****************************************************************************************
 * @brief       Get the configured maximum DAC volume level of Bluetooth audio
 * @return      Configured maximum DAC volume index
 ****************************************************************************************
 */
uint8_t bta_bt_get_max_dac_volume_level(void);

/**
 ****************************************************************************************
@brief        Get class of device(COD) information of remote BT/BLE device
@param[in]    addr  Remote BT device address
@return       0 if connection failed or address invalid; other values, lower 3 bytes are device COD
*/
uint32_t bta_bt_get_remote_class_of_device(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
@brief        Get class of device(COD) information of local BT/BLE device

@details      Returns the local device's Class of Device (CoD) that was written to the
              controller via HCI_WRITE_CLASS_OF_DEVICE during BT stack initialization.
              The CoD is composed of:
              - Major service class bits (bits 13-23): e.g. Audio, Rendering, LE Audio
              - Major device class bits (bits 8-12): e.g. Audio/Video, Peripheral
              - Minor device class bits (bits 2-7): e.g. Headset, Loudspeaker
              The product type (headset/watch/speaker/glasses) determines the major/minor
              class combination via app_bt_get_class_of_device_xxx() functions.

@return       Local device CoD value; lower 3 bytes are the actual CoD written to HCI.
              Returns 0 if the CoD callback is not registered or BT stack not initialized.
*/
uint32_t bta_bt_get_local_class_of_device(void);

#ifdef __cplusplus
}
#endif
