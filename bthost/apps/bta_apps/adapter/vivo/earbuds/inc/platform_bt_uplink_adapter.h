
/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __PLATFORM_BT_UPLINK_ADAPTER_H__
#define __PLATFORM_BT_UPLINK_ADAPTER_H__
#if defined(__cplusplus)
extern "C" {
#endif
#include "platform_bt_types.h"
#include "earbud_profiles_api.h"
typedef struct {
    int last_call_state;
    int last_call_setup_state;
} call_state_tracker_t;
typedef void (*custom_report_a2dp_profile_connected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_a2dp_profile_disconnected)(custom_base_bt_std_addr_t bdaddr,uint8_t reason_code);
typedef void (*custom_update_avdtp_media_type)(custom_base_bt_std_addr_t bdaddr, uint8_t *payload, uint8_t len);
typedef void (*custom_report_avrcp_avdtp_start)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_avrcp_avdtp_suspend)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_avrcp_playing_status)(custom_base_bt_std_addr_t bdaddr, uint8_t play_status);
typedef void (*custom_report_hfp_profile_connected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_hfp_profile_disconnected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_hfp_audio_connected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_hfp_audio_disconnected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_hfp_call_state_change)(custom_base_bt_std_addr_t bdaddr, custom_ibrt_conn_call_state state);
typedef void (*custom_report_hfp_slc_connected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_hfp_slc_disconnected)(custom_base_bt_std_addr_t bdaddr,uint8_t reason_code);
typedef void (*custom_report_hfp_call_num_get)(custom_base_bt_std_addr_t bdaddr,char *number_payload,uint8_t size);
typedef void (*custom_report_hfp_not_support_at_cmd)(custom_base_bt_std_addr_t bdaddr,uint8_t *number_payload,uint16 size);
typedef void (*custom_report_hfp_rfcomm_disconnected)(custom_base_bt_std_addr_t addr, uint32 num);
typedef void (*custom_report_hfp_rfcomm_connected)(custom_base_bt_std_addr_t addr, uint16 num);
typedef void (*custom_report_avrcp_profile_connected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_avrcp_profile_disconnected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_mobile_acl_connected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_mobile_acl_disconnected)(custom_base_bt_std_addr_t bdaddr,uint8_t reson_code);
typedef void (*custom_report_mobile_acl_remote_name)(custom_base_bt_std_addr_t bdaddr,char *name,uint8_t len);
typedef void (*custom_report_mobile_acl_link_key_generate)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_cod_value)(custom_base_bt_std_addr_t bdaddr, uint32_t cod);
typedef void (*custom_report_auth_reslut)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_link_key_first_generate)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_tws_acl_connected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_tws_acl_disconnected)(custom_base_bt_std_addr_t bdaddr,uint8_t reason_code);
typedef void (*custom_report_tws_role_switch_start)(void);
typedef void (*custom_report_tws_role_switch_finish)(void);
typedef void (*custom_report_tws_profile_connected)(custom_base_bt_std_addr_t bdaddr);
typedef void (*custom_report_tws_recv_sync_data)(uint16_t rsp_seq, uint8_t *buff, uint16_t len);
typedef struct {
    custom_report_avrcp_profile_connected report_avrcp_profile_connected;
    custom_report_avrcp_profile_disconnected report_avrcp_profile_disconnected;
    custom_report_avrcp_playing_status report_avrcp_playing_status;
} custom_avrcp_callback_fn_t;
typedef struct {
    custom_report_hfp_profile_connected report_hfp_profile_connected;
    custom_report_hfp_profile_disconnected report_hfp_profile_disconnected;
    custom_report_hfp_audio_connected   report_hfp_audio_connected;
    custom_report_hfp_audio_disconnected report_hfp_audio_disconnected;
    custom_report_hfp_call_state_change report_hfp_call_state_change;
    custom_report_hfp_slc_connected report_hfp_slc_connected;
    custom_report_hfp_slc_disconnected report_hfp_slc_disconnected;
    custom_report_hfp_call_num_get report_hfp_call_num_get;
    custom_report_hfp_not_support_at_cmd report_hfp_not_support_at_cmd;
    custom_report_hfp_rfcomm_disconnected report_hfp_rfcomm_disconnectd;
    custom_report_hfp_rfcomm_connected report_hfp_rfcomm_connectd;
} custom_hfp_callback_fn_t;
typedef struct {
    custom_report_a2dp_profile_connected report_a2dp_profile_connected;
    custom_report_a2dp_profile_disconnected report_a2dp_profile_disconnected;
    custom_update_avdtp_media_type update_avdtp_media_type;
    custom_report_avrcp_avdtp_start report_avrcp_avdtp_start;
    custom_report_avrcp_avdtp_suspend report_avrcp_avdtp_suspend;
} custom_a2dp_callback_fn_t;
typedef struct {
    custom_report_mobile_acl_connected report_mobile_acl_connected;
    custom_report_mobile_acl_disconnected report_mobile_acl_disconnected;
    custom_report_mobile_acl_remote_name report_mobile_acl_remote_name;
    custom_report_mobile_acl_link_key_generate report_mobile_acl_link_key_generate;
    custom_report_cod_value report_cod_value;
    custom_report_auth_reslut report_auth_success_result;
    custom_report_auth_reslut report_auth_fail_result;
    custom_report_link_key_first_generate report_link_key_first_generate;
} custom_mobile_acl_callback_fn_t;
typedef struct {
    custom_report_tws_acl_connected report_tws_acl_connected;
    custom_report_tws_acl_disconnected report_tws_acl_disconnected;
    custom_report_tws_role_switch_start report_tws_role_switch_start;
    custom_report_tws_role_switch_finish report_tws_role_switch_finish;
    custom_report_tws_profile_connected report_tws_profile_connected;
    custom_report_tws_recv_sync_data report_tws_recv_sync_data;
} custom_tws_callback_fn_t;
custom_a2dp_callback_fn_t *custom_bt_get_a2dp_fn(void);
custom_hfp_callback_fn_t *custom_bt_get_hfp_fn(void);
custom_avrcp_callback_fn_t *custom_bt_get_avrcp_fn(void);
custom_mobile_acl_callback_fn_t *custom_bt_get_acl_fn(void);
custom_tws_callback_fn_t *custom_bt_get_tws_fn(void);
void custom_bt_register_callbacks(void* connected_callback,void* disconnected_callback,void* media_type_callback,custom_bt_protocol_t profile_id);
/**
 * Reports the failure reason when an ACL connection attempt fails.
 *
 * @param acl_conn_fail A custom error code indicating the reason for the ACL connection failure.
 * @return The custom error code indicating the reason for the ACL connection failure.
 */
custom_acl_conn_fail_t platform_bt_acl_connected_fail(custom_acl_conn_fail_t acl_conn_fail);
/**
 * Returns the reason code for an AVRCP connection failure.
 *
 * @return A uint8_t value indicating the reason for the AVRCP connection failure.
 */
uint8_t platform_bt_avrcp_connected_fail(void);
/**
 * Returns the reason code for an HFP connection failure.
 *
 * @return A uint8_t value indicating the reason for the HFP connection failure.
 */
uint8_t platform_bt_hfp_connected_fail(void);
/**
 * Handles a TWS connection failure.
 * 
 * @param acl_conn_fail A structure containing details about the ACL connection failure.
 * @return custom_acl_conn_fail_t: The updated or processed failure information.
 */
custom_acl_conn_fail_t platform_tws_connected_fail(custom_acl_conn_fail_t acl_conn_fail);
/**
 * Handles an RFCOMM connection failure.
 * 
 * @return uint8_t: An error code indicating the reason for the connection failure.
 */
uint8_t platform_bt_rfcomm_connected_fail(void);
uint8_t ada_bt_le_get_conidx_by_addr(custom_base_bt_std_addr_t addr);
void ada_bt_lea_demo(void);
uint8_t ada_bt_lea_get_conidx_by_addr(custom_base_bt_std_addr_t addr);
void custom_adapter_setup_bluetooth_callbacks(void);
void custom_adapter_remote_name_state_changed(const bt_bdaddr_t *addr, const uint8_t* remote_name, uint8_t len);
/*!
  @brief OS调用，获取指定设备地址的通话状态
  @param[in] vivo_base_bt_std_addr_t* addr
  @param[in]
  @param[in]
  @return vivo_base_bt_hfp_call_state_e
  */
custom_base_bt_hfp_call_state_e vivo_adp_bt_hfp_get_call_status(const bt_bdaddr_t *remote);
custom_ibrt_conn_main_state vivo_adp_bt_get_bt_main_state(void);
bool is_call_hung_up(call_state_tracker_t *tracker,uint8_t current_call_state,uint8_t current_call_setup_state);
#ifdef __cplusplus
}
#endif
#endif//__PLATFORM_BT_UPLINK_ADAPTER_H__
