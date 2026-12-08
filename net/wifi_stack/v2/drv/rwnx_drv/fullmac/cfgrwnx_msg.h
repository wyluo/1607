/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef _CFGRWNX_MSG_H_
#define _CFGRWNX_MSG_H_

#include "rtos_def.h"
#include "rwnx_defs.h"
#include "rwnx_debug.h"

struct wpa_driver_scan_params;

/// UDP port for CFGRWNX connection
#define CFGRWNX_PORT 1630

/// CFGRWNX index message
enum cfgrwnx_msg_index {
/// Messages interacting with Supplicant

    /// Get the type of an virtual interface (param: @ref cfgrwnx_vif_cmd)
    CFGRWNX_GET_VIF_TYPE_CMD = 1,
    /// Response to CFGRWNX_GET_VIF_TYPE_CMD (param: @ref cfgrwnx_vif_type_resp)
    CFGRWNX_GET_VIF_TYPE_RESP,
    /// Set the type of an virtual interface (param: @ref cfgrwnx_vif_type_cmd)
    /// We should configure interface to a valid type before enable it to use;
    /// and reset it to %RWNX_IFTYPE_UNKNOWN if not using anymore.
    /// Runtime change vif type is also supported to switch working mode.
    CFGRWNX_SET_VIF_TYPE_CMD,
    /// Response to CFGRWNX_SET_VIF_TYPE_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SET_VIF_TYPE_RESP,
    /// Enable an virtual interface at MAC level. (param: @ref cfgrwnx_vif_cmd)
    CFGRWNX_ENABLE_VIF_CMD,                         // 5
    /// Response to CFGRWNX_ENABLE_VIF_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_ENABLE_VIF_RESP,
    /// Disable an virtual interface at MAC level. (param: @ref cfgrwnx_vif_cmd)
    CFGRWNX_DISABLE_VIF_CMD,
    /// Response to CFGRWNX_DISABLE_VIF_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_DISABLE_VIF_RESP,
    /// Get the filter for received management frame on an interface (param: @ref cfgrwnx_vif_cmd)
    CFGRWNX_GET_RX_FILTER_CMD,
    /// Response to CFGRWNX_GET_RX_FILTER_CMD (param: @ref cfgrwnx_rx_filter_resp)
    CFGRWNX_GET_RX_FILTER_RESP,                     // 10
    /// Set the filter for received management frame on an interface (param: @ref cfgrwnx_rx_filter_cmd)
    /// The filter is a bitmap of management subtypes that should be forwarded to Supplicant.
    CFGRWNX_SET_RX_FILTER_CMD,
    /// Response to CFGRWNX_SET_RX_FILTER_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SET_RX_FILTER_RESP,

    /// Retrieve HW capabilities (param: @ref cfgrwnx_cmd)
    CFGRWNX_GET_HW_FEATURE_CMD,
    /// Response to CFGRWNX_HW_FEATURE_CMD (param: @ref cfgrwnx_hw_feature_resp)
    CFGRWNX_GET_HW_FEATURE_RESP,
    /// Retrieve FW capabilities (param: @ref cfgrwnx_cmd)
    CFGRWNX_GET_CAPA_CMD,                           // 15
    /// Response to CFGRWNX_GET_CAPA_CMD (param: @ref cfgrwnx_capab_resp)
    CFGRWNX_GET_CAPA_RESP,
    /// Install/remove a key with given parameters. (param: @ref cfgrwnx_set_key_cmd)
    CFGRWNX_SET_KEY_CMD,
    /// Response to CFGRWNX_SET_KEY_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SET_KEY_RESP,
    /// Retrieve key information: e.g. sequence number. (param: @ref cfgrwnx_get_key_cmd)
    CFGRWNX_GET_KEY_CMD,
    /// Response to CFGRWNX_GET_KEY_CMD (param: @ref cfgrwnx_key_info_resp)
    CFGRWNX_GET_KEY_RESP,                           // 20
    /// Start a scan (param: @ref cfgrwnx_scan_cmd)
    CFGRWNX_SCAN_CMD,
    /// Response to CFGRWNX_SCAN_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SCAN_RESP,
    /// Event sent when scan is started (param: @ref cfgrwnx_scan_started)
    CFGRWNX_SCAN_START_EVENT,
    /// Event sent when scan is done (param: @ref cfgrwnx_scan_completed)
    CFGRWNX_SCAN_DONE_EVENT,
    /// Event sent when a new AP is found (param: @ref cfgrwnx_scan_result)
    CFGRWNX_SCAN_RESULT_EVENT,                      // 25
    /// Initiate a connection (param: @ref cfgrwnx_connect_cmd)
    CFGRWNX_CONNECT_CMD,
    /// Response to CFGRWNX_CONNECT_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_CONNECT_RESP,
    /// Event sent when connection finished (param: @ref cfgrwnx_connect_event)
    CFGRWNX_CONNECT_EVENT,
    /// End a connection (param: @ref cfgrwnx_disconnect_cmd)
    CFGRWNX_DISCONNECT_CMD,
    /// Response to CFGRWNX_DISCONNECT_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_DISCONNECT_RESP,                        // 30
    /// Event sent if connection is lost (param: @ref cfgrwnx_disconnect_event)
    CFGRWNX_DISCONNECT_EVENT,
    /// Open or close a control port (param: @ref cfgrwnx_ctrl_port_cmd)
    CFGRWNX_CTRL_PORT_CMD,
    /// Response to CFGRWNX_CTRL_PORT_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_CTRL_PORT_RESP,
    /// Event sent if a Michael MIC failure is detected (param: @ref cfgrwnx_mic_failure_event)
    CFGRWNX_MIC_FAILURE_EVENT,
    /// Send an encapsulated management frame to MAC driver (param: @ref cfgrwnx_tx_mgmt_cmd)
    CFGRWNX_TX_MGMT_CMD,                            // 35
    /// Response to CFGRWNX_TX_MGMT_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_TX_MGMT_RESP,
    /// Cancel the wait time for off-channel TX if it is no longer necessary (param: @ref cfgrwnx_vif_cmd)
    CFGRWNX_TX_MGMT_WAIT_CANCEL_CMD,
    /// Response to CFGRWNX_TX_MGMT_WAIT_CANEL_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_TX_MGMT_WAIT_CANCEL_RESP,
    /// Event to report the TX status of a concerned frame (param: @ref cfgrwnx_tx_status_event)
    CFGRWNX_TX_STATUS_EVENT,
    /// Forward a received management frame to Supplicant (param: @ref cfgrwnx_rx_mgmt_event)
    CFGRWNX_RX_MGMT_EVENT,                          // 40
    /// Forward a received unprotected management frame to Supplicant for MLME operation
    /// when MFP is enabled (param: @ref cfgrwnx_rx_unprot_mgmt_event)
    /// e.g. unprotected Deauth/Disassoc to trigger SA Query.
    CFGRWNX_RX_UNPROT_MGMT_EVENT,
    /// Event sent to request external authentication by MAC driver (param: @ref cfgrwnx_external_auth_event)
    /// Supplicant will do the authentication procedure instead, used for SAE.
    CFGRWNX_EXTERNAL_AUTH_EVENT,
    /// Supplicant pass external authentication status to MAC driver (param: @ref cfgrwnx_external_auth_status_cmd)
    CFGRWNX_EXTERNAL_AUTH_STATUS_CMD,
    /// Response to CFGRWNX_EXTERNAL_AUTH_STATUS_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_EXTERNAL_AUTH_STATUS_RESP,
    /// Retrieve channel survey information (param: @ref cfgrwnx_cmd)
    CFGRWNX_GET_SURVEY_CMD,                         // 45
    /// Response to CFGRWNX_GET_SURVEY_CMD (param: @ref cfgrwnx_survey_resp)
    CFGRWNX_GET_SURVEY_RESP,
    /// Request to update ft_ies (param: @ref cfgrwnx_update_ft_ies)
    CFGRWNX_UPDATE_FT_IES_CMD,
    /// Response to CFGRWNX_UPDATE_FT_IES_CMD
    CFGRWNX_UPDATE_FT_IES_RESP,
    /// Event when ft_auth start
    CFGRWNX_FT_EVENT,

    /// Sent by Supplicant to start an AP (param: @ref cfgrwnx_start_ap)
    CFGRWNX_START_AP_CMD,                           // 50
    /// Response to CFGRWNX_START_AP_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_START_AP_RESP,
    /// Sent by Supplicant to stop an AP (param: @ref cfgrwnx_stop_ap)
    CFGRWNX_STOP_AP_CMD,
    /// Response to CFGRWNX_STOP_AP_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_STOP_AP_RESP,
    /// Sent by Supplicant to configure EDCA parameter for one AC (param: @ref cfgrwnx_set_edca)
    CFGRWNX_SET_EDCA_CMD,
    /// Response to CFGRWNX_SET_EDCA_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SET_EDCA_RESP,                          // 55
    /// Sent by Supplicant to update the beacon (param: @ref cfgrwnx_bcn_update)
    CFGRWNX_BCN_UPDATE_CMD,
    /// Response to CFGRWNX_BCN_UPDATE (param: @ref cfgrwnx_resp)
    CFGRWNX_BCN_UPDATE_RESP,
    /// Send to supplicant to register a new Station (param: @ref cfgrwnx_sta_add)
    CFGRWNX_STA_ADD_CMD,
    /// Response to CFGRWNX_STA_ADD_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_STA_ADD_RESP,
    /// Send to supplicant to un-register a Station (param: @ref cfgrwnx_sta_remove)
    CFGRWNX_STA_REMOVE_CMD,                         // 60
    /// Response to CFGRWNX_STA_REMOVE_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_STA_REMOVE_RESP,
    /// Request statistics information for a station (param: @ref cfgrwnx_get_sta_info)
    CFGRWNX_GET_STA_INFO_CMD,
    /// Response to CFGRWNX_GET_STA_INFO_CMD with statistics of the station
    /// (param: @ref cfgrwnx_get_sta_info_resp)
    CFGRWNX_GET_STA_INFO_RESP,
    /// Request to probe if a client is still present (param: @ref cfgrwnx_probe_client)
    CFGRWNX_PROBE_CLIENT_CMD,
    /// Response to CFGRWNX_PROBE_CLIENT_CMD. Only indicates if request was valid or not.
    /// The actual status will be in CFGRWNX_PROBE_CLIENT_EVENT (param: @ref cfgrwnx_resp)
    CFGRWNX_PROBE_CLIENT_RESP,                      // 65
    /// Event sent after receiving CFGRWNX_PROBE_CLIENT_CMD, to indicate the actual client
    /// status (param: @ref cfgrwnx_probe_client_event)
    CFGRWNX_PROBE_CLIENT_EVENT,
    /// Request to switch channel (param: @ref cfgrwnx_switch_channel_cmd)
    CFGRWNX_SWITCH_CHANNEL_CMD,
    /// Response to CFGRWNX_SWITCH_CHANNEL_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SWITCH_CHANNEL_RESP,
    /// Event when chanel switch started or finished (param: @ref cfgrwnx_switch_channel_notify_event)
    CFGRWNX_SWITCH_CHANNEL_NOTIFY_EVENT,
    /// Request by Application to set CSA mode (param: @ref cfgrwnx_set_csa_mode_cmd)
    CFGRWNX_SET_CSA_MODE_CMD,                       // 70
    /// Response to CFGRWNX_SET_CSA_MODE_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SET_CSA_MODE_RESP,
    /// Request to remain on specific channel (param: @ref cfgrwnx_remain_on_channel)
    CFGRWNX_REMAIN_ON_CHANNEL_CMD,
    /// Response to CFGRWNX_REMAIN_ON_CHANNEL_CMD. Only indicates if request was valid or not.
    /// The actual status will be in CFGRWNX_REMAIN_ON_CHANNEL_EVENT (param: @ref cfgrwnx_resp)
    CFGRWNX_REMAIN_ON_CHANNEL_RESP,
    /// Event sent after receiving CFGRWNX_REMAIN_ON_CHANNEL_CMD, to indicate that the
    /// procedure is completed (param: @ref cfgrwnx_remain_on_channel_event)
    CFGRWNX_REMAIN_ON_CHANNEL_EVENT,
    /// Request to cancel remain on channel (param: @ref cfgrwnx_cancel_remain_on_channel)
    CFGRWNX_CANCEL_REMAIN_ON_CHANNEL_CMD,           // 75
    /// Response to CFGRWNX_CANCEL_REMAIN_ON_CHANNEL_CMD. Only indicates if request was valid or not.
    /// The actual status will be in CFGRWNX_CANCEL_REMAIN_ON_CHANNEL_EVENT (param: @ref cfgrwnx_resp)
    CFGRWNX_CANCEL_REMAIN_ON_CHANNEL_RESP,
    /// Event sent after receiving CFGRWNX_CANCEL_REMAIN_ON_CHANNEL_CMD, to indicate that
    /// the procedure is completed (param: @ref cfgrwnx_remain_on_channel_event)
    CFGRWNX_REMAIN_ON_CHANNEL_EXP_EVENT,
    /// Request to join a mesh network (param: @ref cfgrwnx_join_mesh)
    CFGRWNX_JOIN_MESH_CMD,
    /// Response to CFGRWNX_JOIN_MESH_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_JOIN_MESH_RESP,
    /// Request to leave a mesh network (param: @ref cfgrwnx_join_mesh)
    CFGRWNX_LEAVE_MESH_CMD,                         // 80
    /// Response to CFGRWNX_LEAVE_MESH_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_LEAVE_MESH_RESP,
    /// Notification that a connection has been established or lost (param: @ref cfgrwnx_mesh_peer_update_ntf)
    CFGRWNX_MESH_PEER_UPDATE_NTF_CMD,
    /// Response to CFGRWNX_MESH_PEER_UPDATE_NTF_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_MESH_PEER_UPDATE_NTF_RESP,
    /// Notification of a new peer candidate MESH (param: @ref cfgrwnx_new_peer_candidate_event)
    CFGRWNX_NEW_PEER_CANDIDATE_EVENT,
    /// Request by WPA supplicant vendor_cmd (param: @ref cfgrwnx_wpa_vendor_cmd)
    CFGRWNX_WPA_VENDOR_CMD,                         // 85
    /// Response to CFGRWNX_WPA_VENDOR_CMD (param: @ref cfgrwnx_wpa_vendor_resp)
    CFGRWNX_WPA_VENDOR_RESP,
    /// Request to start a scheduled scan
    /// (param: @ref cfgrwnx_sched_scan_start_cmd)
    CFGRWNX_SCHED_SCAN_START_CMD,
    /// Response to CFGRWNX_SCHED_SCAN_START_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SCHED_SCAN_START_RESP,
    /// Request to stop the running scheduled scan
    /// (param: @ref cfgrwnx_sched_scan_stop_cmd)
    CFGRWNX_SCHED_SCAN_STOP_CMD,
    /// Response to CFGRWNX_SCHED_SCAN_STOP_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SCHED_SCAN_STOP_RESP,                   // 90
    /// Event on driver notify sched scan results are available
    /// (param: @ref cfgrwnx_sched_scan_result_event)
    CFGRWNX_SCHED_SCAN_RESULT_EVENT,

/// Messages interacting with Application directly

    /// Sent by Application to retrieve system statistics (param: none)
    CFGRWNX_SYS_STATS_CMD,
    /// Response to CFGRWNX_SYS_STATS_CMD (param: @ref cfgrwnx_sys_stats_info)
    CFGRWNX_SYS_STATS_RESP,
    /// Sent by Application to configure a monitor interface (param: @ref cfgrwnx_monitor_cfg)
    CFGRWNX_MONITOR_CFG_CMD,
    /// Response to CFGRWNX_MONITOR_CFG_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_MONITOR_CFG_RESP,                       // 95
    /// Enable Power Save (param: @ref cfgrwnx_set_ps_mode)
    CFGRWNX_SET_PS_MODE_CMD,
    /// Response to CFGRWNX_SET_PS_MODE_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SET_PS_MODE_RESP,
    /// Request RC statistics for a station (param: @ref cfgrwnx_rc_cmd)
    CFGRWNX_RC_CMD,
    /// Response to CFGRWNX_RC_CMD. Indicate the RC statisticts
    /// (param: @ref cfgrwnx_rc_resp)
    CFGRWNX_RC_RESP,
    /// Request by Application to setup NOA protocol (param: @ref cfgrwnx_p2p_noa_cmd)
    CFGRWNX_P2P_NOA_CMD,                            // 100
    /// Response to CFGRWNX_P2P_NOA_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_P2P_NOA_RESP,
    /// Request to set RC rate (param: @ref cfgrwnx_rc_set_rate)
    CFGRWNX_RC_SET_RATE_CMD,
    /// Response to CFGRWNX_RC_SET_RATE_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_RC_SET_RATE_RESP,
    /// Request by Application to setup a FTM measurement (param: @ref cfgrwnx_ftm_start_cmd)
    CFGRWNX_FTM_START_CMD,
    /// Response to CFGRWNX_FTM_START_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_FTM_START_RESP,                         // 105
    /// Event sent after receiving CFGRWNX_FTM_START_CMD, to indicate that the
    /// procedure is completed (param: @ref cfgrwnx_ftm_done_event)
    CFGRWNX_FTM_DONE_EVENT,
    /// Request by Application to abort scan (param: @ref cfgrwnx_abort_scan_cmd)
    CFGRWNX_ABORT_SCAN_CMD,
    /// Response to CFGRWNX_ABORT_SCAN_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_ABORT_SCAN_RESP,
    /// Request to set vifinfo cmd (param: @ref cfgrwnx_set_vif_info_cmd)
    CFGRWNX_SET_VIF_INFO_CMD,
    /// Response to CFGRWNX_SET_VIF_INFO_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SET_VIF_INFO_RESP,                      // 110
    /// Request by Application to get some MAC configs in MACSW (param: @ref cfgrwnx_cmd)
    CFGRWNX_GET_MAC_CAPA_CMD,
    /// Response to CFGRWNX_GET_MAC_CAPA_CMD (param: @ref cfgrwnx_get_mac_capa_resp)
    CFGRWNX_GET_MAC_CAPA_RESP,
    /// Request by Application to add softap entry (param: @ref cfgrwnx_ap_add_entry_cmd)
    CFGRWNX_AP_ADD_ENTRY_CMD,
    /// Response to CFGRWNX_AP_ADD_ENTRY_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_AP_ADD_ENTRY_RESP,
    /// Request by Application to change beacon transmission state
    /// (param: @ref cfgrwnx_ap_change_beaconing_cmd)
    CFGRWNX_AP_CHANGE_BEACONING_CMD,                // 115
    /// Response to CFGRWNX_AP_CHANGE_BEACONING_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_AP_CHANGE_BEACONING_RESP,
    /// Request by Application to switch channel bypass normal CSA
    /// (param: @ref cfgrwnx_switch_channel_bypass_csa_cmd)
    CFGRWNX_SWITCH_CHANNEL_BYPASS_CSA_CMD,
    /// Response to CFGRWNX_SWITCH_CHANNEL_BYPASS_CSA_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SWITCH_CHANNEL_BYPASS_CSA_RESP,
    /// Request by Application to config coex (param: @ref cfgrwnx_coex_cmd)
    CFGRWNX_COEX_CMD,
    /// Response to CFGRWNX_COEX_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_COEX_RESP,                              // 120
    /// Request by Application to set country code (param: @ref cfgrwnx_set_country_code_cmd)
    CFGRWNX_SET_COUNTRY_CODE_CMD,
    /// Response to CFGRWNX_SET_COUNTRY_CODE_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SET_COUNTRY_CODE_RESP,
    /// Request to start radar detect (param: @ref cfgrwnx_start_radar_cmd)
    CFGRWNX_RADAR_DETECT_CMD,
    /// Response to CFGRWNX_RADAR_DETECT_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_RADAR_DETECT_RESP,
    /// Event related to radar detection (param: @ref cfgrwnx_radar_event)
    CFGRWNX_RADAR_EVENT,                            // 125
    /// Request hostapd to disassociate of low_ack (param: @ref cfgrwnx_pktloss_event)
    CFGRWNX_PKTLOSS_EVENT,
    /// Request by Application to set hw bssid (param: @ref cfgrwnx_set_hw_bssid_cmd)
    CFGRWNX_SET_HW_BSSID_CMD,
    /// Response to CFGRWNX_SET_HW_BSSID_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_SET_HW_BSSID_RESP,
    /// Request by Application to do specific radio measure (param: @ref cfgrwnx_radio_measure_cmd)
    CFGRWNX_RADIO_MEASURE_CMD,
    /// Response to CFGRWNX_RADIO_MEASURE_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_RADIO_MEASURE_RESP,                     // 130
    /// Request by Application to set NAN cluster id and hop count (param: @ref cfgrwnx_nan_set_cluster_cmd)
    CFGRWNX_NAN_SET_CLUSTER_CMD,
    /// Response to CFGRWNX_NAN_SET_CLUSTER_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_CLUSTER_RESP,
    /// Request by Application to set NAN DW params (param: @ref cfgrwnx_nan_set_dw_cmd)
    CFGRWNX_NAN_SET_DW_CMD,
    /// Response to CFGRWNX_NAN_SET_DW_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_DW_RESP,
    /// Request by Application to enable/disable NAN (param: @ref cfgrwnx_nan_enable_cmd)
    CFGRWNX_NAN_ENABLE_CMD,
    /// Response to CFGRWNX_NAN_ENABLE_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_ENABLE_RESP,
    /// Request by Application to set NAN role (param: @ref cfgrwnx_nan_set_role_cmd)
    CFGRWNX_NAN_SET_ROLE_CMD,
    /// Response to CFGRWNX_NAN_SET_ROLE_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_ROLE_RESP,
    /// Request by Application to disable discovery beacon tx (param: @ref cfgrwnx_nan_disable_dbcn_tx_cmd)
    CFGRWNX_NAN_DISABLE_DBCN_TX_CMD,
    /// Response to CFGRWNX_NAN_DISABLE_DBCN_TX_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_DISABLE_DBCN_TX_RESP,
    /// Event on driver notify nan discovery window event
    CFGRWNX_NAN_DW_EVENT,
    /// Request by Application to add NAN peer with capabilities (param: @ref cfgrwnx_nan_add_peer_cmd)
    CFGRWNX_NAN_ADD_PEER_CMD,
    /// Response to CFGRWNX_NAN_ADD_PEER_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_ADD_PEER_RESP,
    /// Request by Application to delete NAN peer (param: @ref cfgrwnx_nan_del_peer_cmd)
    CFGRWNX_NAN_DEL_PEER_CMD,
    /// Response to CFGRWNX_NAN_DEL_PEER_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_DEL_PEER_RESP,
    /// Request by Application to set NAN local DW schedule (param: @ref cfgrwnx_nan_set_local_dw_cmd)
    CFGRWNX_NAN_SET_LOCAL_DW_CMD,
    /// Response to CFGRWNX_NAN_SET_LOCAL_DW_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_LOCAL_DW_RESP,
    /// Request by Application to set NAN peer DW schedule (param: @ref cfgrwnx_nan_set_peer_dw_cmd)
    CFGRWNX_NAN_SET_PEER_DW_CMD,
    /// Response to CFGRWNX_NAN_SET_PEER_DW_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_PEER_DW_RESP,
    /// Request by Application to set NAN local FAW schedule (param: @ref cfgrwnx_nan_set_local_faw_cmd)
    CFGRWNX_NAN_SET_LOCAL_FAW_CMD,
    /// Response to CFGRWNX_NAN_SET_LOCAL_FAW_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_LOCAL_FAW_RESP,
    /// Request by Application to set NAN peer FAW (NDL) schedule (param: @ref cfgrwnx_nan_set_peer_faw_cmd)
    CFGRWNX_NAN_SET_PEER_FAW_CMD,
    /// Response to CFGRWNX_NAN_SET_PEER_FAW_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_PEER_FAW_RESP,
    /// Request by Application to set NAN local S3 schedule (param: @ref cfgrwnx_nan_set_local_s3_cmd)
    CFGRWNX_NAN_SET_LOCAL_S3_CMD,
    /// Response to CFGRWNX_NAN_SET_LOCAL_S3_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_LOCAL_S3_RESP,
    /// Request by Application to set NAN peer S3 schedule (param: @ref cfgrwnx_nan_set_peer_s3_cmd)
    CFGRWNX_NAN_SET_PEER_S3_CMD,
    /// Response to CFGRWNX_NAN_SET_PEER_S3_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_PEER_S3_RESP,
    /// Request by Application to set NAN local ULW schedule (param: @ref cfgrwnx_nan_set_local_ulw_cmd)
    CFGRWNX_NAN_SET_LOCAL_ULW_CMD,
    /// Response to CFGRWNX_NAN_SET_LOCAL_ULW_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_LOCAL_ULW_RESP,
    /// Request by Application to set NAN peer ULW schedule (param: @ref cfgrwnx_nan_set_peer_ulw_cmd)
    CFGRWNX_NAN_SET_PEER_ULW_CMD,
    /// Response to CFGRWNX_NAN_SET_PEER_ULW_CMD (param: @ref cfgrwnx_resp)
    CFGRWNX_NAN_SET_PEER_ULW_RESP,
};

/// CFGRWNX status
enum cfgrwnx_status {
    /// Success status
    CFGRWNX_SUCCESS = 0,
    /// Generic error status
    CFGRWNX_ERROR,
    /// Error invalid VIF index parameter
    CFGRWNX_INVALID_VIF,
    /// Error invalid STA index parameter
    CFGRWNX_INVALID_STA,
    /// Error invalid parameter
    CFGRWNX_INVALID_PARAM,
    /// Error operation aborted
    CFGRWNX_ABORTED,
    /// Error operation not supported
    CFGRWNX_UNSUPPORTED,

    /// keep last
    /// Private error code from driver
    CFGRWNX_ERROR_PRIV,
};

/// CFGRWNX message header
struct cfgrwnx_msg_hdr {
    /// Link instance this message belongs to
    struct cfgrwnx_link *link;
    /// For CFGRWNX events, pointed to the dynamically allocated data
    void *malloc_data;
    /// Length, in bytes, of the message (including this header)
    u16 len;
    /// ID of the message.
    u16 id;
};

/// CFGRWNX generic command structure
struct cfgrwnx_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
};

/// CFGRWNX generic response structure
struct cfgrwnx_resp {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Status
    u32 status;
};

/// Structure for generic command to a specified interface
struct cfgrwnx_vif_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
};

/// Structure for @ref CFGRWNX_GET_VIF_TYPE_RESP
struct cfgrwnx_vif_type_resp {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Interface type
    enum rwnx_iftype vif_type;
};

/// Structure for @ref CFGRWNX_SET_VIF_TYPE_CMD
struct cfgrwnx_vif_type_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Type to set on the interface
    enum rwnx_iftype vif_type;
};

/// Structure for @ref CFGRWNX_GET_RX_FILTER_RESP
struct cfgrwnx_rx_filter_resp {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Bitmap of management subtypes that are subscribed
    u16 mgmt_rx_filter;
};

/// Structure for @ref CFGRWNX_SET_RX_FILTER_CMD
struct cfgrwnx_rx_filter_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Bitmap of management subtypes to subscribe
    u16 mgmt_rx_filter;
};

/// Structure for CFGRWNX_GET_HW_FEATURE_RESP
struct cfgrwnx_hw_feature_resp {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Supported interface types
    u16 supported_iftypes;
    /// Supported bands/channels/rates
    struct rwnx_supported_band *bands[PHY_BAND_MAX];
    /// Supported HT Capabilities
    struct mac_htcapability *ht_cap;
    /// Supported VHT Capabilities
    struct mac_vhtcapability *vht_cap;
    /// Supported HE Capabilities
    struct mac_hecapability *he_cap;
};

/// Structure for CFGRWNX_GET_CAPA_RESP
struct cfgrwnx_capab_resp {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Supported interface types
    u16 supported_iftypes;
    /// Array of supported cipher suites @ref mac_cipher_suite
    const u8 *ciphers;
    /// Number of elements in ciphers
    int cipher_cnt;
    /// Array of supported akm suites @ref mac_akm_suite
    const u8 *akms;
    /// Number of elements in akms
    int akm_cnt;
    /// Array of supported extended capabilities
    const u8 *extended_capa, *extended_capa_mask;
    /// Length of extended_capa array
    unsigned int extended_capa_len;

 /// Supported MAC params

    /// Maximum number of SSIDs can be probed with a single scan request.
    u8  max_scan_ssids;
    /// Maximum number of SSIDs can be probed with a single scheduled
    /// scan request.
    u8  max_sched_scan_ssids;
    /// Maximum number of match sets can be used for a scheduled scan.
    u8  max_sched_scan_match_sets;
    /// Maximum duration that can be requested with the remain-on-channel
    /// operation, in milliseconds.
    u32 max_remain_on_chan_duration;
    /// Maximum number of associated peer stations.
    u32 max_stations;
    /// Number of supported concurrent channels.
    u32 num_multichan_concurrent;
    /// Maximum number of supported CSA counters.
    u8  max_csa_counters;

/// Supported MAC features

    /// Driver supports scheduled scan (offload scanning).
    u32 scheduled_scan_supported:1;
    /// Device integrates AP SME internally.
    u32 device_ap_sme:1;
    /// Driver supports U-APSD in AP mode.
    u32 ap_uapsd_supported:1;
    /// Driver supports channel switch when beaconing.
    u32 channel_switch_supported:1;
    /// Driver supports dynamic channel bandwidth change
    /// (e.g. HT 20 <-> 40 MHz) in lifetime of a BSS.
    u32 channel_width_change_supported:1;
    /// Driver supports reporting Beacon from other BSSes in AP mode.
    u32 obss_report_supported:1;
    /// Driver expects userspace to perform OBSS scan and
    /// generate 20/40 BSS coex reports.
    u32 obss_scan_need_for_infra:1;
    /// Driver supports off-channel TX.
    u32 offchan_tx_supported:1;
    /// Driver supports SAE with userspace SME.
    u32 sae_supported:1;
    /// Driver supports TDLS operations.
    u32 tdls_supported:1;
    /// Driver requires external TDLS setup/discovery/teardown operations
    /// and transmit the TDLS management frame from upper layer.
    u32 tdls_external_setup_supported:1;
    /// Driver supports channel switch when operating as a TDLS peer.
    u32 tdls_channel_switch_supported:1;
    /// Driver supports update ft ies.
    u32 update_ft_ies_supported:1;
    /// Driver supports radar detect.
    u32 radar_supported:1;
};

/// Structure for CFGRWNX_SET_KEY_CMD
struct cfgrwnx_set_key_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// MAC addr (%NULL for group key)
    const u8 *addr;
    /// Cipher (%MAC_CIPHER_INVALID to delete key)
    u8  cipher_suite;
    /// Key index
    u8  key_idx;
    /// Key data
    const u8 *key;
    /// Key length
    int key_len;
    /// Initial Sequence number
    const u8 *seq;
    /// Sequence number length
    int seq_len;
};

/// Structure for CFGRWNX_GET_KEY_CMD
struct cfgrwnx_get_key_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// MAC addr (%NULL for group key)
    const u8 *addr;
    /// Key index
    u8  key_idx;
};

/// Structure for CFGRWNX_GET_KEY_RESP
struct cfgrwnx_key_info_resp {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Status
    u32 status;
    /// Current Sequence number
    const u8 *seq;
    /// Sequence number length
    int seq_len;
};

/// SSID representation in CFGRWNX msg
struct cfgrwnx_ssid {
    /// SSID string
    const u8 *ssid;
    /// Length of the SSID string
    size_t len;
};

/// Structure for CFGRWNX_SCAN_CMD
struct cfgrwnx_scan_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// SSID list to scan for
    struct cfgrwnx_ssid *ssids;
    /// Number of SSIDs, 0 indicates a passive scan
    int ssid_cnt;
    /// Extra IEs to add into Probe Request or %NULL
    const u8 *extra_ies;
    /// Length of the extra IEs, in bytes
    size_t extra_ies_len;
    /// Array of frequencies to scan or %NULL for all frequencies.
    /// The frequency is set in MHz. The array is zero-terminated.
    int *freqs;
    /// Do not use CCK rate
    bool no_cck;
    /// BSSID to scan for, or %NULL for wildcard BSSID
    const u8 *bssid;
    /// Scan duration on each channel, in TUs
    u16 duration;
    /// Socket used to send scan events
    int sock;
};

/// Structure for CFGRWNX_SCAN_START_EVENT
struct cfgrwnx_scan_started {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
};

/// Structure for CFGRWNX_SCAN_DONE_EVENT
struct cfgrwnx_scan_completed {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Execution Status for this scan request:
    /// %CFGRWNX_SUCCESS, %CFGRWNX_ERROR, or %CFGRWNX_ABORTED.
    u32 status;
};

/// Structure for CFGRWNX_SCAN_RESULT_EVENT
struct cfgrwnx_scan_result {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Frequency, in MHz
    int freq;
    /// RSSI of the received frame, in dBm
    s8  rssi;
    /// Length of the frame (Beacon or Probe Response)
    size_t length;
    /// Frame payload, must be freed when event has been processed.
    u8 *payload;
};

/// Structure for CFGRWNX_CONNECT_CMD
struct cfgrwnx_connect_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// BSSID to connect to
    const u8 *bssid;
    /// SSID to connect to
    struct cfgrwnx_ssid ssid;
    /// Frequency of target AP, in MHz
    int freq;
    /// Extra IEs to add to (Re)association request
    const u8 *ies;
    /// Length of the extra IEs, in bytes
    size_t ies_len;
    /// Authentication algorithm
    /// Set to 0xFFFF to let driver decide.
    u16 auth_alg;
    /// Selected pairwise cipher suite
    /// %MAC_CIPHER_INVALID means no cipher
    u8 pairwise_cipher;
    /// Selected group cipher suite
    /// %MAC_CIPHER_INVALID means no cipher
    u8 group_cipher;
    /// Selected key management suite
    /// %MAC_AKM_NONE means no security
    u8 key_mgmt;
    /// User space controls IEEE802.1X port or not
    bool ctrl_port_by_host;
    /// Control port Ethertype used for key negotiation
    u16 ctrl_port_ethertype;
    /// Don't encrypt the custom ethertype frames on control port
    bool ctrl_port_no_encrypt;
    /// WEP keys
    const u8 *wep_key[4];
    /// Length of WEP keys respectively
    size_t wep_key_len[4];
    /// Index of default WEP TX key
    int wep_tx_keyidx;
    /// MFP is required or not
    bool mfp_required;
    /// U-APSD queues (bit0: VO, bit1: VI, bit2: BK, bit3: BE).
    /// Set to -1 to use default config.
    int uapsd;
    /// Previously used BSSID in this ESS (for Reassociation)
    const u8 *prev_bssid;
    /// User space support external authentication or not.
    /// The driver may offload authentication processing to user space
    /// if this capability is set. This is used for SAE authentication.
    bool external_auth_support;
    /// Socket used to send connect/disconnect events
    int sock;
    /// Ie information of bss
    const u8 *bss_ie;
    size_t bss_ie_len;
};

/// Structure for CFGRWNX_CONNECT_EVENT
struct cfgrwnx_connect_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// BSSID we are connected
    u8 bssid[ETH_ALEN];
    /// Frequency of the operational channel in MHz
    int freq;
    /// Status code of the connection procedure
    u16 status_code;
    /// Length of the AssocReq IEs (in bytes)
    size_t assoc_req_ie_len;
    /// Length of the AssocRsp IEs (in bytes)
    size_t assoc_resp_ie_len;
    /// AssocReq IEs (assoc_req_ie_len) followed by AssocRsp IEs (assoc_resp_ie_len)
    /// Must be freed when event has been processed.
    u8 *req_resp_ies;
};

/// Structure for CFGRWNX_DISCONNECT_CMD
struct cfgrwnx_disconn_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Reason of the disconnection
    u16 reason_code;
};

/// Structure for CFGRWNX_DISCONNECT_EVENT
struct cfgrwnx_disconn_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Reason of the disconnection
    u16 reason_code;
};

/// structure for CFGRWNX_CTRL_PORT_CMD
struct cfgrwnx_ctrl_port_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Address of the STA managed by the port (Needed only for AP interface)
    const u8 *addr;
    /// Port status
    bool authorized;
};

/// structure for CFGRWNX_MIC_FAILURE_EVENT
struct cfgrwnx_mic_failure_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Address of the sending STA
    struct mac_addr addr;
    /// Indicate if the packet was a group or unicast one (true if group)
    bool group;
    /// Key index
    u8  key_idx;
};

#ifdef CONFIG_RWNX_RADAR
/**
 * enum cfgrwnx_radar_event_type - type of radar event for DFS operation
 *
 * Type of event to be used to inform
 * about detected radars or success of the channel available check (CAC)
 *
 * @CFGRWNX_RADAR_DETECTED: A radar pattern has been detected. The channel is
 *  now unusable.
 * @CFGRWNX_RADAR_CAC_FINISHED: Channel Availability Check has been finished,
 *  the channel is now available.
 * @CFGRWNX_RADAR_CAC_ABORTED: Channel Availability Check has been aborted, no
 *  change to the channel status.
 * @CFGRWNX_RADAR_NOP_FINISHED: The Non-Occupancy Period for this channel is
 *  over, channel becomes usable.
 * @CFGRWNX_RADAR_PRE_CAC_EXPIRED: Channel Availability Check done on this
 *  non-operating channel is expired and no longer valid. New CAC must
 *  be done on this channel before starting the operation. This is not
 *  applicable for ETSI dfs domain where pre-CAC is valid for ever.
 * @CFGRWNX_RADAR_CAC_STARTED: Channel Availability Check has been started,
 *  should be generated by HW if NL80211_EXT_FEATURE_DFS_OFFLOAD is enabled.
 */
enum cfgrwnx_radar_event_type {
    CFGRWNX_RADAR_DETECTED,
    CFGRWNX_RADAR_CAC_FINISHED,
    CFGRWNX_RADAR_CAC_ABORTED,
    CFGRWNX_RADAR_NOP_FINISHED,
    CFGRWNX_RADAR_PRE_CAC_EXPIRED,
    CFGRWNX_RADAR_CAC_STARTED,
};

struct cfgrwnx_radar_detect_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    int vif_idx;
    /// channel info
    struct mac_chan_op chan;
    /// CFGRWNX event socket (socket to upload CFGRWNX event)
    int sock;
};

struct cfgrwnx_radar_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// channel info
    struct mac_chan_op chanop;
    /// event type in detail, see cfgrwnx_radar_event_type
    enum cfgrwnx_radar_event_type event_type;
};
#endif /* CONFIG_RWNX_RADAR */

#ifdef CONFIG_RWNX_IEEE80211R
/// Structure for CFGRWNX_UPDATE_FT_IES_CMD
struct cfgrwnx_update_ft_ies_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// MDID
    const u8 *md;
    /// FT ies
    const u8 *ies;
    /// ies length
    size_t ies_len;
};

/// Structure for CFGRWNX_FT_EVENT
struct cfgrwnx_ft_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// FT ies
    const u8 *ies;
    /// FT ies length
    size_t ies_len;
    /// target ap bssid
    const u8 *target_ap;
    const u8 *ric_ies;
    size_t ric_ies_len;
};
#endif /* CONFIG_RWNX_IEEE80211R */

/// Structure for CFGRWNX_TX_MGMT_CMD
struct cfgrwnx_tx_mgmt_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Frequency on which to send the frame, in MHz
    /// Mandatory for off-channel transmission
    int freq;
    /// Indicate whether allow to send frame on another channel
    /// (leave vif working channel)
    bool offchanok;
    /// Wait time on another channel, in ms
    u32 wait_time;
    /// Don't use CCK rates for this frame
    bool no_cck;
    /// Don't wait for tx ack
    bool no_ack;
    /// Frame data to transmit
    const u8 *data;
    /// Frame length
    size_t data_len;
    /// Array of CSA offsets in the frame, or %NULL
    const u16 *csa_offsets;
    /// Number of elements in csa_offsets
    int csa_offsets_cnt;
    /// Indicate whether the frame is triggered by user application or not
    bool by_user;
    /// CFGRWNX event socket (socket to upload tx status event)
    int sock;
    #ifdef WIFI_NAN_SUPPORT
    u8 nan_type;
    #endif
};

/// Structure for CFGRWNX_TX_STATUS_EVENT
struct cfgrwnx_tx_status_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Indicate whether the frame is acked or not
    bool acknowledged;
    /// Indicate whether it is a eapol frame
    bool eapol;
    // dst addr (only for eapol)
    u8 dst_addr[ETH_ALEN];
    /// Length of the transmitted frame
    size_t data_len;
    /// Frame data, must be freed when event has been processed.
    u8 *data;
};

/// Structure for CFGRWNX_RX_MGMT_EVENT
struct cfgrwnx_rx_mgmt_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Frequency
    int freq;
    /// RSSI of the received frame, in dBm
    s8  rssi;
    /// Length of the received frame
    size_t data_len;
    /// Frame data, must be freed when event has been processed.
    u8 *data;
};

/// Structure for CFGRWNX_RX_UNPROT_MGMT_EVENT
struct cfgrwnx_rx_unprot_mgmt_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Length of the received frame
    size_t data_len;
    /// Frame data, must be freed when event has been processed.
    u8 *data;
};

/// Structure for CFGRWNX_EXTERNAL_AUTH_EVENT
struct cfgrwnx_external_auth_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// BSSID of the AP
    struct mac_addr bssid;
    /// SSID of the AP
    struct mac_ssid ssid;
    /// AKM suite of the respective authentication
    u32 akm_suite;
};

/// Structure for CFGRWNX_EXTERNAL_AUTH_STATUS_CMD
struct cfgrwnx_external_auth_status_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    /// Authentication status
    u16 status;
};

struct cfgrwnx_survey_info {
    /// Channel frequency
    int freq;
    /// Bitfield of flags from @ref survey_info_flags
    u32 filled;
    /// Amount of time the radio spent on this channel, in ms
    u32 chan_time;
    /// Amount of time the channel was sensed busy, in ms
    u32 chan_time_busy;
    /// Channel noise in dBm
    s8  noise;
};

/// Structure for CFGRWNX_GET_SURVEY_RESP
struct cfgrwnx_survey_resp {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Number of survey data
    u32 survey_cnt;
    /// Survey data (per channel), must be freed when response has been processed.
    struct cfgrwnx_survey_info *survey;
};

/// Structure for CFGRWNX_START_AP_CMD
struct cfgrwnx_start_ap_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    u16 vif_idx;
    /// Basic rates
    struct mac_rateset basic_rates;
    /// Operating Channel for the AP
    struct mac_chan_op chan;
    /// Buffer containing the Beacon
    u8 *bcn;
    /// Size, in bytes, of the Beacon buffer
    int bcn_len;
    /// Offset within the beacon of the TIM element (in bytes)
    int tim_oft;
    /// Size, in bytes, of the TIM element
    int tim_len;
    /// Beacon interval in TU
    int bcn_int;
    /// dtim period
    int dtim_per;
    /// Supported group cipher suite
    /// %MAC_CIPHER_INVALID means no cipher
    u8 group_cipher;
    /// User space controls IEEE802.1X port or not
    bool ctrl_port_by_host;
    /// Control port ethertype used for key negotiation
    u16 ctrl_port_ethertype;
    /// Don't encrypt the custom ethertype frames on control port
    bool ctrl_port_no_encrypt;
    /// CFGRWNX event socket (socket to upload CFGRWNX event)
    int sock;
};

/// Structure for CFGRWNX_STOP_AP_CMD
struct cfgrwnx_stop_ap_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
};

/// Structure for CFGRWNX_SET_EDCA_CMD
struct cfgrwnx_set_edca_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// HW queue
    uint8_t hw_queue;
    /// Arbitration InterFrame Space Number
    uint8_t aifsn;
    /// Contention Window minimum
    uint16_t cwmin;
    /// Contention Window maximum
    uint16_t cwmax;
    /// TXOP (in unit of 32us)
    uint16_t txop;
};

/// Structure for CFGRWNX_BCN_UPDATE_CMD
struct cfgrwnx_bcn_update_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// Buffer containing the Beacon
    uint8_t *bcn;
    /// Size, in bytes, of the Beacon buffer
    int bcn_len;
    /// Offset within the beacon of the TIM element (in bytes)
    int tim_oft;
    /// Size, in bytes, of the TIM element
    int tim_len;
    /// Offset of CSA (channel switch announcement) counters (0 means no counter)
    uint8_t csa_oft[BCN_MAX_CSA_CPT];
};

/// Structure for CFGRWNX_STA_ADD_CMD
struct cfgrwnx_sta_add_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// Association ID of the station
    uint16_t aid;
    /// MAC address of the station to be added
    const struct mac_addr *addr;
    /// Supported legacy rates
    struct mac_rateset rate_set;
    /// HT Capabilities
    struct mac_htcapability ht_cap;
    /// VHT Capabilities
    struct mac_vhtcapability vht_cap;
    /// HE capabilities
    struct mac_hecapability he_cap;
#if HE_6GHZ_CAP
    /// HE 6ghz capabilities
    struct mac_hecapability_6ghz he_6ghz_cap;
#endif
    /// STA flags (@ref mac_sta_flags)
    uint32_t flags;
    /// Bit field indicating which queues have U-APSD enabled
    uint8_t uapsd_queues;
    /// Maximum size, in frames, of a APSD service period
    uint8_t max_sp_len;
    /// Operation mode information (valid if bit @ref STA_OPMOD_NOTIF is
    /// set in the flags)
    uint8_t opmode;
    /// Listen interval, in number of beacon period
    int listen_interval;
};

/// Structure for CFGRWNX_STA_REMOVE_CMD
struct cfgrwnx_sta_remove_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// MAC address of the station
    const struct mac_addr *addr;
};

/// structure for CFGRWNX_GET_STA_INFO_CMD
struct cfgrwnx_get_sta_info_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// MAC address of the station
    const struct mac_addr *addr;
};

/// structure for CFGRWNX_GET_STA_INFO_RESP
struct cfgrwnx_get_sta_info_resp {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Station inactive time (msec)
    uint32_t inactive_msec;
};

/// structure for CFGRWNX_PROBE_CLIENT_CMD
struct cfgrwnx_probe_client_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// MAC address of the station
    const struct mac_addr *addr;
};

/// structure for CFGRWNX_PROBE_CLIENT_EVENT
struct cfgrwnx_probe_client_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// MAC address of the station
    const struct mac_addr *addr;
    /// Whether client is still present
    bool client_present;
};

#ifdef CONFIG_RWNX_CSA
/// structure for CFGRWNX_SWITCH_CHANNEL_CMD
struct cfgrwnx_switch_channel_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// Count in Beacon frames (TBTT) to perform the switch
    uint8_t cs_count;
    /// block transmission for CSA period
    uint8_t block_tx;
    /// Operating Channel for the AP
    struct mac_chan_op chan;
    /// Beacon/probe resp/asooc resp info for CSA period
    uint8_t *beacon_csa;
    /// Next beacon/probe resp/asooc resp info
    uint8_t *beacon_after;
    /// Offset to the count field in beacon's tail
    uint16_t counter_offset_beacon[2];
    /// Offset to the count field in probe resp
    uint16_t counter_offset_presp[2];
    /// csa offset len
    uint16_t csa_off_len;
};

/// structure for CFGRWNX_SWITCH_CHANNEL_NOTIFY_EVENT
struct cfgrwnx_switch_channel_notify_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// channel info
    struct mac_chan_op chan;
    /// csa count
    uint16_t count;
    /// notify started or finish
    uint8_t finished;
};
#endif // CONFIG_RWNX_CSA

/// structure for CFGRWNX_RC_CMD
struct cfgrwnx_rc {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Sta idx
    int sta_idx;
};

/// structure for CFGRWNX_RC_SET_RATE_CMD
struct cfgrwnx_rc_set_rate {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Sta idx
    int sta_idx;
    /// Fixed rate configuration
    uint16_t fixed_rate_cfg;
};

/// structure for CFGRWNX_SCAN_RESULT_EVENT
struct cfgrwnx_rc_result {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Status
    uint32_t status;
    /// RC statistics
    struct me_rc_stats_cfm cfm;
};

/// structure for CFGRWNX_SET_PS_MODE_CMD
struct cfgrwnx_set_ps_mode_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint8_t vif_idx;
    /// PS mode status
    uint8_t enabled;
};

/// structure for CFGRWNX_REMAIN_ON_CHANNEL_CMD
struct cfgrwnx_remain_on_channel_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif Index
    uint8_t fhost_vif_idx;
    /// Channel frequency in MHz
    unsigned int freq;
    /// Duration in ms
    unsigned int duration;
    /// CFGRWNX event socket (socket to upload CFGRWNX event)
    int sock;
};

/// structure for CFGRWNX_CANCEL_REMAIN_ON_CHANNEL_CMD
struct cfgrwnx_cancel_remain_on_channel_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif Index
    uint8_t fhost_vif_idx;
    /// CFGRWNX event socket (socket to upload CFGRWNX event)
    int sock;
};

/// Structure for CFGRWNX_REMAIN_ON_CHANNEL_EXP_EVENT
struct cfgrwnx_remain_on_channel_exp_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif Index
    uint8_t fhost_vif_idx;
    /// Channel frequency in MHz
    unsigned int freq;
    /// Duration in ms
    unsigned int duration;
};

/// Structure for CFGRWNX_REMAIN_ON_CHANNEL_EVENT
struct cfgrwnx_remain_on_channel_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif Index
    uint8_t fhost_vif_idx;
    /// Channel frequency in MHz
    unsigned int freq;
    /// Duration in ms
    unsigned int duration;
};

/// Structure for CFGRWNX_P2P_NOA_CMD
struct cfgrwnx_p2p_noa_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint8_t vif_idx;
    /// Count
    uint8_t count;
    /// Duration (in ms)
    uint16_t duration;
    /// Interval (in ms)
    uint16_t interval;
    /// Indicate if NoA can be paused for traffic reason
    bool dyn_noa;
};

/// Structure for CFGRWNX_PKTLOSS_EVENT
struct cfgrwnx_pktloss_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint8_t vif_idx;
    /// pktloss of noack
    uint32_t tx_pktloss;
    /// sta mac addr
    uint8_t mac_addr[ETH_ALEN];
};

/// structure for CFGRWNX_JOIN_MESH_CMD
struct cfgrwnx_join_mesh_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t fhost_vif_idx;
    /// DTIM period
    uint8_t dtim_period;
    /// Beacon interval
    uint16_t bcn_int;
    /// Length of the Mesh ID
    uint8_t mesh_id_len;
    /// Mesh ID
    const uint8_t *mesh_id;
    /// Length of the provided IEs (in bytes)
    uint8_t ie_len;
    /// IEs to download
    const uint8_t *ie;
    /// Legacy rate set
    struct mac_rateset rates;
    /// Indicate if Mesh Peering Management (MPM) protocol is handled in userspace
    bool user_mpm;
    /// Operating Channel for the MESH point
    struct mac_chan_op chan;
    /// Indicate if MESH Point is using authentication
    bool is_auth;
    /// Indicate which authentication method is used
    uint8_t auth_id;
    /// CFGRWNX event socket (socket to upload CFGRWNX event)
    int sock;
};

/// structure for CFGRWNX_LEAVE_MESH_CMD
struct cfgrwnx_leave_mesh_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif Index
    uint8_t fhost_vif_idx;
};

/// structure for CFGRWNX_MESH_PEER_UPDATE_NTF
struct cfgrwnx_mesh_peer_update_ntf {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t fhost_vif_idx;
    /// MAC address of the station
    const struct mac_addr *addr;
    /// Mesh Link State
    uint8_t state;
};

/// Structure for CFGRWNX_NEW_PEER_CANDIDATE_EVENT
struct cfgrwnx_new_peer_candidate_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif Index
    uint8_t fhost_vif_idx;
    /// Peer address. Must be freed (using rtos_free) when event has been processed
    uint8_t *peer;
    /// Beacon IEs. Must be freed (using rtos_free) when event has been processed
    uint8_t *ies;
    /// Length of ies (in bytes)
    uint16_t ie_len;
};

/// Structure for CFGRWNX_WPA_VENDOR_CMD
struct cfgrwnx_wpa_vendor_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    u8 vif_idx;
    /// Vendor id
    u32 vendor_id;
    /// Vendor subcommand id
    u32 subcmd;
    /// Vendor subcommand data (%NULL if no parameters)
    const u8 *data;
    /// Data length
    size_t data_len;
    /// Specifies if vendor subcommand uses nested attributes or not
    u8 nested_attr;
};

/// Structure for CFGRWNX_WPA_VENDOR_RESP
struct cfgrwnx_wpa_vendor_resp {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Status
    u32 status;
    /// Length of the response data
    size_t resp_len;
    /// Pointer to the response data (%NULL to ignore reply)
    u8 *resp_buf;
};

/// Structure for CFGRWNX_SCHED_SCAN_START_CMD
struct cfgrwnx_sched_scan_start_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Identifies this request
    uint32_t reqid;
    /// VIF index in driver
    uint8_t vif_idx;
    /// Socket the sched scan results are routed to
    int sock;
    /// Sched scan configuration, must stay valid until the response is
    /// received. Same-core, same-address-space pointer, the command is
    /// handled synchronously by the wifi task: do not send this message
    /// to a remote core and do not queue it asynchronously, the pointer
    /// would dangle in both cases
    struct wpa_driver_scan_params *params;
};

/// Structure for CFGRWNX_SCHED_SCAN_STOP_CMD
struct cfgrwnx_sched_scan_stop_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Request id of the running sched scan
    uint32_t reqid;
    /// VIF index in driver
    uint8_t vif_idx;
};

/// Structure for CFGRWNX_SCHED_SCAN_RESULT_EVENT
struct cfgrwnx_sched_scan_result_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Request id the results belong to
    uint32_t reqid;
    /// VIF index in driver
    uint8_t vif_idx;
};

/// Structure for CFGRWNX_SYS_STATS_RESP
struct cfgrwnx_sys_stats_info {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Statistics
    struct dbg_get_sys_stat_cfm stats;
};

#if 0
/// Structure for CFGRWNX_MONITOR_CFG_CMD
struct cfgrwnx_monitor_cfg {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t fhost_vif_idx;
    /// Interface configuration
    struct fhost_vif_monitor_cfg cfg;
};
#endif

#if NX_FTM_INITIATOR
/// structure for CFGRWNX_FTM_CMD
struct cfgrwnx_ftm_start_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif Index
    uint8_t fhost_vif_idx;
    /// Socket to use to send CFGRWNX events
    int sock;
};

/// structure for CFGRWNX_FTM_DONE_EVENT
struct cfgrwnx_ftm_done_event {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// parameters
    struct ftm_done_ind param;
};
#endif

/// structure for CFGRWNX_ABORT_SCAN_CMD
struct cfgrwnx_abort_scan_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    u32 vif_idx;
};

/// structure for CFGRWNX_SET_VIF_INFO_CMD
struct cfgrwnx_set_vif_info_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// VIF index in driver
    int vif_idx;
    size_t offset;
    size_t value_len;
    void *value;
};

/// structure for CFGRWNX_GET_MAC_CAPA_RESP
struct cfgrwnx_get_mac_capa_resp  {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Supported highest protocol type @ref ENUM_WIFI_PROTOCOL
    u8 protocol;
    /// Supported highest bandwidth @ref ENUM_WIFI_BAND_WIDTH
    u8 band_width;
    /// Maximum TX MCS
    u8 tx_mcs;
    /// Maximum RX MCS
    u8 rx_mcs;
    /// Status
    uint32 status;
};

/// structure for CFGRWNX_AP_ADD_ENTRY_CMD
struct cfgrwnx_ap_add_entry_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// MAC address of the entry
    const struct mac_addr *addr;
    /// Protocol type of the entry @ref BWIFI_PROTOCOL_TYPE_T
    uint8_t protocol_type;
    /// Bandwidth of the entry @ref BWIFI_BANDWIDTH_TYPE_T
    uint8_t band_width;
    /// Maximum TX MCS of the entry used
    uint8_t tx_mcs;
    /// Maximum RX MCS of the entry used
    uint8_t rx_mcs;
    /// Maximum NSS of the entry used
    uint8_t nss;
};

/// structure for CFGRWNX_SWITCH_CHANNEL_BYPASS_CSA_CMD
struct cfgrwnx_switch_channel_bypass_csa_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// Target channel switch list
    struct rwnx_ch_switch_target target[VIF_MAX_SCHED_CHAN_SWITCH];
    /// Number of target channel switch
    uint8_t cnt;
};

/// structure for CFGRWNX_AP_CHANGE_BEACONING_CMD
struct cfgrwnx_ap_change_beaconing_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// Enable or disable beacon transmission
    bool bcn_enable;
};

/// structure for CFGRWNX_COEX_CMD
struct cfgrwnx_coex_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Command id @ref RWNX_COEX_CMD_ID_T
    uint8_t id;
    /// Pointer to the array of command arguments
    uint32_t *value;
    /// Number of the arguments
    uint8_t len;
};

#ifdef CONFIG_BES_ADVANCED_CSA
/// structure for CFGRWNX_SET_CSA_MODE_CMD
struct cfgrwnx_set_csa_mode_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// CSA mode
    uint8_t csa_mode;
    /// time interval to switch channel from now, valid in AP/GO and specific CSA mode
    uint32_t sched_time;
};
#endif /* CONFIG_BES_ADVANCED_CSA */

/// structure for CFGRWNX_SET_COUNTRY_CODE_CMD
struct cfgrwnx_set_country_code_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// country code
    char *country_code;
};

/// structure for CFGRWNX_GET_COUNTRY_CODE_CMD
struct cfgrwnx_get_country_code_resp  {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// country code
    char *country_code;
    /// Status
    uint32 status;
};

/// structure for CFGRWNX_SET_HW_BSSID_CMD
struct cfgrwnx_set_hw_bssid_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// hw bssid
    uint8_t *hw_bssid;
};

/// structure for CFGRWNX_RADIO_MEASURE_CMD
struct cfgrwnx_radio_measure_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif index
    uint8_t vif_idx;
    /// RM parameters
    void *param;
};

/// structure for CFGRWNX_USER_SLEEP_CMD
struct cfgrwnx_user_sleep_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// sleep enable flag
    uint8_t sleep_en;
};

#ifdef WIFI_NAN_SUPPORT
/// structure for CFGRWNX_NAN_ADD_PEER_CMD
struct cfgrwnx_nan_add_peer_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// MAC address of the peer
    const struct mac_addr *addr;
    /// Bandwidth of the peer @ref BWIFI_BANDWIDTH_TYPE_T (0:20m 1:40m 2:80m)
    uint8_t band_width;
    /// HT Capabilities (NULL if not present)
    const struct mac_htcapability *ht_cap;
    /// VHT Capabilities (NULL if not present)
    const struct mac_vhtcapability *vht_cap;
    /// HE Capabilities (NULL if not present)
    const struct mac_hecapability *he_cap;
};

/// structure for CFGRWNX_NAN_DEL_PEER_CMD
struct cfgrwnx_nan_del_peer_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// MAC address of the peer
    const struct mac_addr *addr;
};

/// structure for CFGRWNX_NAN_SET_CLUSTER_CMD
struct cfgrwnx_nan_set_cluster_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Cluster id (3 uint16_t words, i.e. 6 bytes MAC address)
    uint16_t cluster_id[3];
    /// Hop count
    uint8_t hop_count;
};

/// structure for CFGRWNX_NAN_SET_DW_CMD
struct cfgrwnx_nan_set_dw_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// DW pre-time
    uint16_t dw_pre_time;
    /// DW duration
    uint16_t dw_duration;
    /// DW interval
    uint16_t dw_interval;
};

/// structure for CFGRWNX_NAN_ENABLE_CMD
struct cfgrwnx_nan_enable_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Vif idx
    uint16_t vif_idx;
    /// Enable (1) or disable (0) NAN
    uint8_t enable;
};

/// structure for CFGRWNX_NAN_SET_ROLE_CMD
struct cfgrwnx_nan_set_role_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Anchor master MAC address (3 uint16_t words, i.e. 6 bytes)
    uint16_t anchor_mac[3];
    /// Device role
    uint8_t role;
};

/// structure for CFGRWNX_NAN_DISABLE_DBCN_TX_CMD
struct cfgrwnx_nan_disable_dbcn_tx_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// Disable (1) or allow (0) discovery beacon tx
    uint8_t disable;
};

/// structure for CFGRWNX_NAN_SET_LOCAL_DW_CMD
struct cfgrwnx_nan_set_local_dw_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// DW channel info
    struct mac_chan_op chan;
    /// DW duration
    uint8_t dw_duration;
    /// DW period
    uint8_t dw_period;
};

/// structure for CFGRWNX_NAN_SET_PEER_DW_CMD
struct cfgrwnx_nan_set_peer_dw_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// DW channel info
    struct mac_chan_op chan;
    /// DW duration
    uint8_t dw_duration;
    /// DW period
    uint8_t dw_period;
    /// MAC address of the peer
    struct mac_addr addr;
};

/// structure for CFGRWNX_NAN_SET_LOCAL_FAW_CMD
struct cfgrwnx_nan_set_local_faw_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// FAW schedule params
    struct nan_faw_params faw_params;
};

/// structure for CFGRWNX_NAN_SET_PEER_FAW_CMD
struct cfgrwnx_nan_set_peer_faw_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// FAW schedule params
    struct nan_faw_params faw_params;
    /// MAC address of the peer
    struct mac_addr addr;
};

/// structure for CFGRWNX_NAN_SET_LOCAL_S3_CMD
struct cfgrwnx_nan_set_local_s3_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// S3 schedule params
    struct nan_s3_params s3_params;
};

/// structure for CFGRWNX_NAN_SET_PEER_S3_CMD
struct cfgrwnx_nan_set_peer_s3_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// S3 schedule params
    struct nan_s3_params s3_params;
    /// MAC address of the peer
    struct mac_addr addr;
};

/// structure for CFGRWNX_NAN_SET_LOCAL_ULW_CMD
struct cfgrwnx_nan_set_local_ulw_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// ULW schedule params
    struct nan_ulw_params ulw_params;
};

/// structure for CFGRWNX_NAN_SET_PEER_ULW_CMD
struct cfgrwnx_nan_set_peer_ulw_cmd {
    /// header
    struct cfgrwnx_msg_hdr hdr;
    /// ULW schedule params
    struct nan_ulw_params ulw_params;
    /// MAC address of the peer
    struct mac_addr addr;
};

struct cfgrwnx_nan_dw_event {
    struct cfgrwnx_msg_hdr hdr;
    uint16_t vif_idx;
    uint8_t dw_status;
};
#endif /* WIFI_NAN_SUPPORT */

#endif /* _CFGRWNX_MSG_H_ */
