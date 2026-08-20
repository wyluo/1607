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

#include "bta_normal_audio_api.h"
#include "audio_policy.h"
#include "bthost_logger.h"
// TODO: this include need remove
#include "app_ibrt_keyboard.h"
#include "bts_bt_if.h"
#include "bts_bt_api.h"
#include "bts_ble_api.h"
#include "app_hfp.h"
#include "app_a2dp.h"
#include "bts_am_api.h"
#include "app_audio_focus_control.h"
#include "app_ibrt_tws_ext_cmd.h"
#include "app_audio_active_device_manager.h"

int bta_get_curr_audio_focus_type(void)
{
    return app_audio_get_curr_audio_focus_type();
}

void bta_switch_streaming_sco(void)
{
    bts_am_switch_streaming_sco();
}

void bta_switch_streaming_a2dp(void)
{
    bts_am_switch_streaming_a2dp();
}

void bta_toggle_a2dp_cis(void)
{
    bts_am_toggle_a2dp_cis();
}

void bta_hold_background_switch(void)
{
    bts_bt_if_hold_background_switch();
}

void bta_set_local_volume_up(void)
{
    app_bt_call_func_in_bt_thread((uint32_t)BT_DEVICE_ID_1, (uint32_t)IBRT_ACTION_LOCAL_VOLUP, 0, 0, \
        (uint32_t)app_ibrt_if_start_user_action_v2);
}

void bta_set_local_volume_down(void)
{
    app_bt_call_func_in_bt_thread((uint32_t)BT_DEVICE_ID_1, (uint32_t)IBRT_ACTION_LOCAL_VOLDN, 0, 0, \
        (uint32_t)app_ibrt_if_start_user_action_v2);
}

bool bta_is_sco_active(void)
{
    bool playing = (bts_am_get_curr_playing_sco() != BT_DEVICE_INVALID_ID);
    return playing;
}

bool bta_is_music_active(void)
{
    bool playing = (bts_am_get_curr_playing_a2dp() != BT_DEVICE_INVALID_ID);
    return playing;
}

bt_bdaddr_t* bta_get_curr_playing_sco(void)
{
    uint8_t device_id = bts_am_get_curr_playing_sco();
    struct BT_DEVICE_T * curr_device = app_bt_get_device(device_id);
    if(device_id != BT_DEVICE_INVALID_ID)
    {
        return &curr_device->remote;
    }
    return NULL;
}

bt_bdaddr_t* bta_get_curr_playing_a2dp(void)
{
    uint8_t device_id = bts_am_get_curr_playing_a2dp();
    struct BT_DEVICE_T * curr_device = app_bt_get_device(device_id);
    if(device_id != BT_DEVICE_INVALID_ID)
    {
        return &curr_device->remote;
    }
    return NULL;
}

void bta_audio_callback_init(int(*app_bt_audio_event_cb)(bt_bdaddr_t *addr, enum app_bt_base_event_t event, uint32_t data))
{
    app_bt_audio_event_callback_init(app_bt_audio_event_cb);
}

uint8_t bta_get_last_paused_a2dp_device(void)
{
    return app_bt_audio_select_last_paused_a2dp_device();
}

void bta_stop_a2dp_player(void)
{
    bts_am_stop_a2dp_player();
}

void bta_stop_sco_player(void)
{
    bts_am_stop_a2dp_player();
}

bool bta_get_active_device(bt_bdaddr_t *out_addr)
{
    BT_AUDIO_DEVICE_T* active_device = app_audio_adm_get_active_device();

    if (BT_INVALID_DEVICE_ID == active_device->device_id)
    {
        return false;
    }

#if BLE_AUDIO_ENABLED
    if (AUDIO_TYPE_LE_AUDIO == active_device->device_type)
    {
        ble_bdaddr_t addr = {0};
        bool status = bts_ble_gap_get_peer_solved_addr(active_device->device_id, &addr);
        memcpy(out_addr, addr.addr, BT_BD_ADDR_LEN);
        return status;
    }
    else
#endif
    if (AUDIO_TYPE_BT == active_device->device_type)
    {
        return bts_bt_get_device_address(active_device->device_id, out_addr) == BTS_ST_SUCCESS;
    }

    return false;
}
