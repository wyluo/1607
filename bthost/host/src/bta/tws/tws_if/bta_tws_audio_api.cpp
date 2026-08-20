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

#include "bta_tws_audio_api.h"
#include "audio_policy.h"
#include "bthost_logger.h"
// TODO: this include need remove
#include "app_ibrt_keyboard.h"
#include "bts_bt_if.h"
#include "app_hfp.h"
#include "app_a2dp.h"
#include "bts_am_api.h"
#include "app_audio_focus_control.h"
#include "app_ibrt_tws_ext_cmd.h"

int bta_tws_get_curr_audio_focus_type(void)
{
    return app_audio_get_curr_audio_focus_type();
}

void bta_tws_switch_streaming_sco(void)
{
    bts_am_switch_streaming_sco();
}

void bta_tws_switch_streaming_a2dp(void)
{
    bts_am_switch_streaming_a2dp();
}

void bta_tws_toggle_a2dp_cis(void)
{
    bts_am_toggle_a2dp_cis();
}

void bta_tws_hold_background_switch(void)
{
    bts_bt_if_hold_background_switch();
}

void bta_tws_set_local_volume_up(void)
{
    app_bt_call_func_in_bt_thread((uint32_t)BT_DEVICE_ID_1, (uint32_t)IBRT_ACTION_LOCAL_VOLUP, 0, 0, \
        (uint32_t)app_ibrt_if_start_user_action_v2);
}

void bta_tws_set_local_volume_down(void)
{
    app_bt_call_func_in_bt_thread((uint32_t)BT_DEVICE_ID_1, (uint32_t)IBRT_ACTION_LOCAL_VOLDN, 0, 0, \
        (uint32_t)app_ibrt_if_start_user_action_v2);
}

void bta_tws_set_local_volume_up_by_step(uint8_t vol_step)
{
    app_bt_call_func_in_bt_thread((uint32_t)BT_DEVICE_ID_1, (uint32_t)IBRT_ACTION_LOCAL_VOLUP, vol_step, 0, \
        (uint32_t)app_ibrt_if_start_user_action_v2);
}

void bta_tws_set_local_volume_down_by_step(uint8_t vol_step)
{
    app_bt_call_func_in_bt_thread((uint32_t)BT_DEVICE_ID_1, (uint32_t)IBRT_ACTION_LOCAL_VOLDN, vol_step, 0, \
        (uint32_t)app_ibrt_if_start_user_action_v2);
}

bool bta_tws_is_sco_active(void)
{
#ifdef BT_HFP_SUPPORT
    return btapp_hfp_is_sco_active();
#else
    return false;
#endif
}

bool bta_tws_is_call_active(void)
{
#ifdef BT_HFP_SUPPORT
    return btapp_hfp_is_call_active();
#else
    return false;
#endif
}

bool bta_tws_is_music_active(void)
{
#ifdef BT_A2DP_SUPPORT
    return a2dp_is_music_ongoing();
#else
    return false;
#endif
}

bt_bdaddr_t* bta_tws_get_curr_playing_sco(void)
{
#ifdef BT_HFP_SUPPORT
    uint8_t device_id = app_bt_audio_get_curr_playing_sco();
    struct BT_DEVICE_T * curr_device = app_bt_get_device(device_id);
    if(device_id != BT_DEVICE_INVALID_ID)
    {
        return &curr_device->remote;
    }
#endif
    return NULL;
}

bt_bdaddr_t* bta_tws_get_curr_playing_a2dp(void)
{
#ifdef BT_A2DP_SUPPORT
    uint8_t device_id = app_bt_audio_get_curr_playing_a2dp();
    struct BT_DEVICE_T * curr_device = app_bt_get_device(device_id);
    if(device_id != BT_DEVICE_INVALID_ID)
    {
        return &curr_device->remote;
    }
#endif
    return NULL;
}

void bta_tws_update_focus(bt_bdaddr_t *addr)
{
    app_tws_send_update_focus_info(addr);
}

void bta_tws_audio_callback_init(int(*app_bt_audio_event_cb)(bt_bdaddr_t *addr, enum app_bt_base_event_t event, uint32_t data))
{
    app_bt_audio_event_callback_init(app_bt_audio_event_cb);
}

uint8_t bta_tws_get_last_paused_a2dp_device(void)
{
    return app_bt_audio_select_last_paused_a2dp_device();
}

void bta_tws_stop_a2dp_player(void)
{
#ifdef BT_A2DP_SUPPORT
    uint8_t device_id = app_bt_audio_get_curr_playing_a2dp();
    app_bt_audio_stop_a2dp_playing(device_id);
#endif
}

void bta_tws_stop_sco_player(void)
{
#ifdef BT_HFP_SUPPORT
    uint8_t device_id = app_bt_audio_get_curr_playing_sco();
    app_bt_audio_stop_sco_playing(device_id);
#endif
}
