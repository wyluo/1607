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

#include "platform_audio_types.h"
#include "platform_audio_adapter.h"
#include "app_audio_focus_control.h"
#include "earbud_profiles_api.h"
#include "app_bt_stream.h"
#ifdef __cplusplus
extern "C" {
#endif

static sdk_custom_allow_focus_switch vv_custom_allow_focus_switch = NULL;
static custom_report_bt_stream_start_callback_t vv_chain_start_cb = NULL;
static custom_report_bt_stream_stop_callback_t vv_chain_stop_cb = NULL;

static void custom_audio_chain_status_changed_handle(bt_bdaddr_t* addr, enum APP_BT_PLAYER_T player_status)
{
    if(vv_chain_start_cb == NULL || vv_chain_stop_cb == NULL)
    {
        TRACE(0,"custom_chain:callback failed!");
        return;
    }
    custom_base_bt_std_addr_t tmp_addr;
    convert_bt_little_addr_to_vivo_addr((bt_bdaddr_t*)addr, &tmp_addr);
    switch(player_status)
    {
        case APP_BT_A2DP_PLAYER_START:
            vv_chain_start_cb(tmp_addr, CUSTOM_AUDIO_PROFILE_A2DP);
        break;
        case APP_BT_A2DP_PLAYER_STOP:
            vv_chain_stop_cb(tmp_addr, CUSTOM_AUDIO_PROFILE_A2DP);
        break;
        case APP_BT_SCO_PLAYER_START:
            vv_chain_start_cb(tmp_addr, CUSTOM_AUDIO_PROFILE_HFP);
        break;
        case APP_BT_SCO_PLAYER_STOP:
            vv_chain_stop_cb(tmp_addr, CUSTOM_AUDIO_PROFILE_HFP);
        break;
        default:
        break;
    }
    TRACE(3,"custom_chain_addr:%x,%x....%x", addr->address[5], addr->address[4], addr->address[0]);
}

void custom_audio_chain_start_function_register(void* function)
{
    vv_chain_start_cb = (custom_report_bt_stream_start_callback_t)function;
    app_bt_audio_stream_changed_callback_register(custom_audio_chain_status_changed_handle);
}

void custom_audio_chain_stop_function_register(void* function)
{
    vv_chain_stop_cb = (custom_report_bt_stream_stop_callback_t)function;
    app_bt_audio_stream_changed_callback_register(custom_audio_chain_status_changed_handle);
}

static bool custom_audio_allow_switch_req_handle(bt_bdaddr_t* addr)
{
    custom_base_bt_std_addr_t tmp_addr;
    convert_bt_little_addr_to_vivo_addr((bt_bdaddr_t*)addr, &tmp_addr);
    if(vv_custom_allow_focus_switch)
    {
        return vv_custom_allow_focus_switch(&tmp_addr);
    }
    else
    {
        return true;
    }
}

void custom_audio_allow_switch_focus_request_callback(void *function)
{
    vv_custom_allow_focus_switch = (sdk_custom_allow_focus_switch)function;
    app_audio_allow_switch_focus_request_callback(custom_audio_allow_switch_req_handle);
}

void platform_audio_focus_update(bt_bdaddr_t *addr)
{
    bta_tws_update_focus(addr);
}
#ifdef __cplusplus
}
#endif

