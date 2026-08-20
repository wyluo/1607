/***************************************************************************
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

//ap mean audio policy
#include "hal_aud.h"
#include "hal_trace.h"
#include "btapp.h"
#include "app_bt.h"
#include "ap_porting.h"
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#include "app_tws_ibrt.h"
#include "app_tws_profile_sync.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "bta_bt_api.h"
#include "bta_tws_ux_api.h"
#include "bts_module_if.h"
#include "bts_tws_channel.h"
#include "bts_ibrt_tws_switch.h"
#include "app_ibrt_tws_ext_cmd.h"
#include "app_ibrt_keyboard.h"
#endif
#include "app_bt_media_manager.h"
#include "app_bt_stream.h"
#include "a2dp_decoder.h"

bool ap_is_profile_exchanged(const bt_bdaddr_t *addr)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    return bts_ibrt_if_is_profile_exchanged(addr);
#endif
    return true;
}

uint8_t ap_get_dev_acl_state(const bt_bdaddr_t* addr)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    return bts_bt_if_get_dev_acl_state(addr);
#endif
    return 0;
}

bool ap_is_acl_disconnecting(const bt_bdaddr_t* addr)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    return bts_bt_if_get_dev_acl_state(addr) == IBRT_CONN_ACL_DISCONNECTING;
#endif
    return false;
}

void ap_ext_cmd_send_focus_info(uint8_t* param, uint16_t length, bool is_response)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    return app_ibrt_send_ext_cmd_sync_focus_info(param, length, is_response);
#endif
}

bool ap_tws_is_connected(void)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    return bts_tws_channel_is_connected();
#endif
    return false;
}

bool ap_is_mobile_link_connected(const bt_bdaddr_t* addr)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    return bts_bt_if_is_dev_link_connected(addr);
#endif
    return app_bt_is_acl_connected_byaddr(addr);
}

bool ap_is_a2dp_profile_exchanged(const bt_bdaddr_t* addr)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    return bts_ibrt_if_a2dp_profile_is_exchanged(addr);
#endif
    return true;
}

bool ap_disconnect_a2dp_prfoile(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    bts_bt_if_profile_disconnect(device_id, APP_IBRT_A2DP_PROFILE_ID);
    return true;
#endif
    app_bt_disconnect_a2dp_profile(curr_device->a2dp_connected_stream);
    return true;
}

bool ap_connect_a2dp_prfoile(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    bts_bt_if_profile_connect(device_id, APP_IBRT_A2DP_PROFILE_ID, 0);
    return true;
#endif
    app_bt_reconnect_a2dp_profile(&curr_device->remote, A2DP_ROLE_SNK);
    return true;
}

void ap_ext_send_a2dp_playing_device(uint8_t device_id, bool is_rsp)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    app_ibrt_send_ext_cmd_a2dp_playing_device(device_id, is_rsp);
    return;
#endif
    return;
}

void ap_hold_active_call(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
#if defined(BT_SVC_MODULE_IBRT_ENABLED) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
    bta_hf_call_hold(&curr_device->remote);
#else
    btif_hf_call_hold(curr_device->hf_channel, BTIF_HF_HOLD_HOLD_ACTIVE_CALLS, 0);
#endif
}

bool ap_is_role_switch_on(void)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    return bts_ibrt_conn_any_role_switch_running();
#else
    return false;
#endif
}

void ap_a2dp_stream_modify_tws_bandwith(bool enable)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_A2DP, enable);
#endif
}

void ap_a2dp_send_allow_init(bool(*send_allow)(void *remote))
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    app_tws_ibrt_allow_send_profile_init(send_allow);
#endif
}

void ap_start_switch_a2dp_action(uint32_t btclk, uint8_t error_code)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
    struct ibrt_if_action_header action_header = {0};
    action_header.action = IBRT_ACTION_SWITCH_A2DP;
    action_header.remote = app_bt_get_device(0)->remote;
    action_header.param = btclk;
    action_header.param2 = error_code;
    bts_tws_if_send_user_action((uint8_t *)&action_header, (uint16_t)sizeof(action_header));
#endif
}

void ap_start_toggle_a2dp_cis_action(uint32_t btclk, uint8_t error_code)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
    struct ibrt_if_action_header action_header = {0};
    action_header.action = IBRT_ACTION_TOGGLE_A2DP_CIS;
    action_header.remote = app_bt_get_device(0)->remote;
    action_header.param = btclk;
    action_header.param2 = error_code;
    bts_tws_if_send_user_action((uint8_t *)&action_header, (uint16_t)sizeof(action_header));
#endif
}

void ap_start_switch_sco_action()
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
    app_ibrt_if_start_user_action_v2(0, IBRT_ACTION_SWITCH_SCO, 0, 0);
#endif
}

extern uint8_t bt_media_current_sco_get(void);
uint8_t ap_media_manager_get_current_sco()
{
#ifndef BTH_SUBSYS_ONLY
    return bt_media_current_sco_get();
#else
    return BT_DEVICE_INVALID_ID;
#endif
}

extern uint8_t bt_media_current_music_get(void);
uint8_t ap_media_manager_get_current_music()
{
#ifndef BTH_SUBSYS_ONLY
    return bt_media_current_music_get();
#else
    return BT_DEVICE_INVALID_ID;
#endif
}

bool ap_media_manager_is_device_media_active(uint8_t device_id)
{
#ifndef BTH_SUBSYS_ONLY
    return bt_media_is_media_active_by_device(BT_STREAM_MEDIA, device_id);
#else
    return false;
#endif
}

bool ap_media_manager_is_media_playing()
{
#ifndef BTH_SUBSYS_ONLY
    return bt_media_cur_is_bt_stream_media();
#else
    return false;
#endif  
}

void ap_a2dp_player_sysfreq_update_normalfreq()
{
#ifndef BTH_SUBSYS_ONLY
#ifdef BT_A2DP_SUPPORT
    a2dp_audio_sysfreq_update_normalfreq();
#endif
#endif  
}

void ap_sco_player_switch_trigger_init(bool (*func)(void))
{
#ifndef BTH_SUBSYS_ONLY
    app_bt_sco_switch_trigger_init((app_bt_sco_switch_trigger_t)func);
#endif 
}

void ap_sco_player_switch_trigger_deinit()
{
#ifndef BTH_SUBSYS_ONLY
    app_bt_sco_switch_trigger_deinit();
#endif 
}

void ap_disconnect_acl(const bt_bdaddr_t* addr)
{
#if defined(BT_SVC_FW_PRODUCT_EARBUDS)
    bta_tws_remove_bt_device(addr);
#else
    app_bt_disconnect_link_byaddr((bt_bdaddr_t *)addr);
#endif
}

void ap_connect_acl(const bt_bdaddr_t* addr)
{
#if defined(BT_SVC_FW_PRODUCT_EARBUDS)
    bta_tws_connect_bt_device(addr, 1);
#else
    app_bt_reconnect_a2dp_profile(addr, A2DP_ROLE_SNK);
#endif
}