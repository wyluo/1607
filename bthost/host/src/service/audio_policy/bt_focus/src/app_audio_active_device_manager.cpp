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
#include "hal_trace.h"
#include "list.h"
#include "bluetooth_bt_api.h"
#include "btapp.h"
#include "audio_policy.h"
#include "app_audio_bt_device.h"
#include "app_audio_active_device_manager_ut.h"
#include "app_audio_active_device_manager.h"
#if BLE_AUDIO_ENABLED
#include "bluetooth_ble_api.h"
#include "aob_call_api.h"
#endif
#if defined(BLE_AUDIO_CENTRAL_APP_ENABLED)
#include "ble_audio_core_api.h"
#else
#include "bes_aob_api.h"
#endif
#if defined(BT_SVC_MODULE_BT_ENABLED)
#include "bts_bt_if.h"
#endif
#include "bts_am_api.h"
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#include "app_ibrt_tws_ext_cmd.h"
#include "app_tws_ibrt.h"
#endif
#include "app_audio_control.h"
#include "bthost_logger.h"

#include "app_bt.h"
#include "bts_bt_api.h"

#if defined(ENHANCED_TWS_UI_ENABLED) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
#include "if.h"
#endif

/*
 * The active device manager is responsible for keeping track of the
 * connected A2DP/HFP/BLE Audio devices and select which device is active.
 *
 * Current policy:
 * If the maximum number of connected devices is one,this device is active device.
 * Only if the maximum number of connected devices is more than one, the rules below
 * will apply.
 * 1) If there is no any streaming device,last connected device is active device.
 * 2) Active device manager alway listen connection change,if active device
 *    disconnected,other device will select as active device.
 * 3) If there is a device have a media playback or phone call,this device will be
 *    select as active device until it disconnected or other device play music or
      initiate phone call.
*/

#define MAX_ACTIVE_DEVICE   4  /* (A2DP + CIS MUSIC) * 2(max connected device count) */

struct Active_device_manager_t
{
    BT_AUDIO_DEVICE_T active_device;

    BT_AUDIO_DEVICE_T music_streaming_device;
    BT_AUDIO_DEVICE_T call_streaming_device;
    BT_AUDIO_DEVICE_T media_streaming_device;
    struct list_t* connected_device_lst;
};

struct Active_device_manager_t active_device_mgr;

osPoolDef (app_connected_device_mempool, MAX_ACTIVE_DEVICE, sizeof(BT_AUDIO_DEVICE_T));
static osPoolId app_connected_device_mempool = NULL;

static void app_audio_adm_changed_set_bt_playback_state(uint8_t device_id, uint8_t device_type)
{
    if(device_type == AUDIO_TYPE_BT)
    {
#ifndef BLE_ONLY_ENABLED
        struct BT_DEVICE_T *active_device = app_bt_get_device(device_id);
        app_audio_bt_update_call_state(device_id,false);
        if(active_device->avrcp_playback_status == BTIF_AVRCP_MEDIA_PLAYING)
        {
            app_audio_ctrl_update_bt_music_state(device_id,AVRCP_PLAYING);
        }
        else if(active_device->avrcp_playback_status == BTIF_AVRCP_MEDIA_PAUSED || active_device->avrcp_playback_status == BTIF_AVRCP_MEDIA_STOPPED)
        {
            app_audio_ctrl_update_bt_music_state(device_id,AVRCP_PAUSED);
        }
#endif
    }
    else if(device_type == AUDIO_TYPE_LE_AUDIO)
    {
        BT_AUDIO_DEVICE_T* audio_device = app_audio_adm_get_music_stream_device();
        uint8_t call_id = 0;
        uint8_t call_state = CALL_STATE_IDLE;
#if BLE_AUDIO_ENABLED
        call_state = bes_ble_aob_call_if_get_any_call_by_conidx(device_id, &call_id);
#endif
        app_audio_ctrl_le_update_call_state(device_id, call_id, call_state);
        if(audio_device)
        {
            DEBUG_INFO(3,"%s, device_id:%d, device_type:%d", __func__, audio_device->device_id, audio_device->device_type);
            if(audio_device->device_id == device_id &&
               audio_device->device_type == AUDIO_TYPE_LE_AUDIO)
            {
                app_audio_ctrl_update_ble_audio_music_state(device_id, STRAEMING_START);
            }
        }
        else
        {
            app_audio_ctrl_update_ble_audio_music_state(device_id, STRAEMING_STOP);
        }
    }
    DEBUG_INFO(1,"app_adm:d%x active device changed set state", device_id);
}


static inline void app_audio_adm_reset_device(BT_AUDIO_DEVICE_T* device)
{
    device->device_type = UNKNOWN_DEVICE;
    device->device_id = BT_DEVICE_INVALID_ID;
}

POSSIBLY_UNUSED static const char *app_adm_change_act_dev_evt_to_str(uint8_t event)
{
    switch (event)
    {
        case FORCE_SET_ACT_DEVICE:
            return "force_set_act_device";
        case A2DP_STREAMING_CHANGED:
            return "a2dp_streaming_changed";
        case HFP_STREAMING_CHANGED:
            return "hfp_streaming_changed";
        case  LE_MUSIC_STREAMING_CHANGED:
            return "le_music_streaming_changed";
        case LE_CALL_STREAMING_CHANGED:
            return "le_call_straming_changed";
        case RINGTONE_CHANGED:
            return "ringtone_changed";
        case DEVICE_CONN_STATUS_CHANGED:
            return "device_conn_status_changed";
    }

    return "Unknown";
}

static inline const char * app_adm_device_type_to_str(uint8_t device_type)
{
    if (device_type == AUDIO_TYPE_BT)
    {
        return "AUDIO_TYPE_BT";
    }
    else if (device_type == AUDIO_TYPE_LE_AUDIO )
    {
        return "LE_AUDIO_DEVICE";
    }
    else
    {
        return "UNKNOWN_DEVICE";
    }
}

POSSIBLY_UNUSED static uint8_t app_audio_adm_connected_device_count()
{
    return list_length(active_device_mgr.connected_device_lst);
}

static void app_audio_adm_connected_device_free(void* data)
{
    osPoolFree (app_connected_device_mempool, data);
}

static list_t* app_audio_adm_connected_list_new()
{
    if (NULL == app_connected_device_mempool)
    {
        app_connected_device_mempool = osPoolCreate(osPool(app_connected_device_mempool));
    }
    list_t *list = list_new(app_audio_adm_connected_device_free, NULL, NULL);

    return list;
}

void app_audio_adm_update_active_device_to_slave(BT_AUDIO_DEVICE_T * device)
{
    BT_AUDIO_DEVICE_T * active_device = app_audio_adm_get_active_device();
    if(active_device == NULL)
    {
        DEBUG_INFO(0,"app_adm:update_active_device_to_slave fail");
        return;
    }

#ifdef BT_SVC_MODULE_IBRT_ENABLED
    struct BT_DEVICE_T *curr_device = NULL;
    curr_device = app_bt_get_device(device->device_id);
    if(bts_bt_if_is_dev_link_connected(&curr_device->remote))
    {
        DEBUG_INFO(1,"app_adm: update_active_device_to_slave,id:%d", device->device_id);
        app_ibrt_send_ext_cmd_set_active_device(device->device_id,device->device_type);
    }
#endif
}

static void _get_addr_by_audio_device(const BT_AUDIO_DEVICE_T *device, bt_bdaddr_t *addr)
{
    switch (device->device_type)
    {
        case AUDIO_TYPE_BT:
            bts_bt_get_device_address(device->device_id, addr);
        break;
#if BLE_AUDIO_ENABLED
        case AUDIO_TYPE_LE_AUDIO:
        {
            ble_bdaddr_t ble_bdaddr = {0};
            if (bes_ble_gap_get_peer_solved_addr(device->device_id, &ble_bdaddr))
            {
                memcpy(addr->address, ble_bdaddr.addr, BTIF_BD_ADDR_SIZE);
            }
        }
        break;
#endif
    }
}

static void _update_active_device(const BT_AUDIO_DEVICE_T *device)
{
    bt_bdaddr_t addr = {0};
    BT_AUDIO_DEVICE_T* curr_active_device = &active_device_mgr.active_device;
    if (device)
    {
        *curr_active_device = *device;
        _get_addr_by_audio_device(device, &addr);
    }
    else
    {
        app_audio_adm_reset_device(curr_active_device);
    }

#if defined(ENHANCED_TWS_UI_ENABLED) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
    preview_ui_request_active_device(NULL, &addr);
#endif
}

static void app_adm_set_bt_active_device(DEVICE_CHANGED_ACTION action_type,BT_AUDIO_DEVICE_T *device)
{
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device->device_id);

    if(bts_bt_if_is_dev_link_connected(&curr_device->remote))
    {
        app_audio_adm_update_active_device_to_slave(device);
        _update_active_device(device);
        app_audio_adm_changed_set_bt_playback_state(device->device_id, AUDIO_TYPE_BT);
        DEBUG_INFO(2,"app_adm:%s set %s d(%d) as the active device",app_adm_change_act_dev_evt_to_str(action_type),
            app_adm_device_type_to_str(device->device_type),device->device_id);
    }
    else
    {
        if(app_audio_adm_connected_device_count() <= 1)
        {
            _update_active_device(device);
            app_audio_adm_changed_set_bt_playback_state(device->device_id, AUDIO_TYPE_BT);
            DEBUG_INFO(3,"app_adm:%s set %s d(%d) as the active device,con_count=1",app_adm_change_act_dev_evt_to_str(action_type),
            app_adm_device_type_to_str(device->device_type),device->device_id);
        }
        else
        {
            DEBUG_INFO(0,"app_adm:ibrt_slave_set_active_not_here");
        }
    }
#else
    app_audio_adm_update_active_device_to_slave(device);
    _update_active_device(device);
    app_audio_adm_changed_set_bt_playback_state(device->device_id, AUDIO_TYPE_BT);
    DEBUG_INFO(2,"app_adm:%s set %s d(%d) as the active device",app_adm_change_act_dev_evt_to_str(action_type),
        app_adm_device_type_to_str(device->device_type),device->device_id);
#endif
}

static void app_audio_adm_set_active_device(DEVICE_CHANGED_ACTION action_type,BT_AUDIO_DEVICE_T * device)
{
    BT_AUDIO_DEVICE_T* curr_active_device = &active_device_mgr.active_device;

    if (device == NULL)
    {
        _update_active_device(NULL);
        app_audio_adm_reset_device(&active_device_mgr.call_streaming_device);
        app_audio_adm_reset_device(&active_device_mgr.music_streaming_device);
        DEBUG_INFO(1,"app_adm: %s set null as the active device",app_adm_change_act_dev_evt_to_str(action_type));
        return;
    }

    if ((action_type == DEVICE_CONN_STATUS_CHANGED)
            && (device->device_type == AUDIO_TYPE_LE_AUDIO))
    {
        if (!app_audio_adm_is_any_device_is_streaming())
        {
            _update_active_device(device);
            app_audio_adm_changed_set_bt_playback_state(device->device_id, AUDIO_TYPE_LE_AUDIO);
            DEBUG_INFO(2,"app_adm:%s set %s d(%d) as the active device",app_adm_change_act_dev_evt_to_str(action_type),
            app_adm_device_type_to_str(curr_active_device->device_type),device->device_id);
            return;
        }

        DEBUG_INFO(1,"app_adm: Le audio conn status changed,don't update");
        return;
    }

    if ((action_type == LE_MUSIC_STREAMING_CHANGED)
        || (action_type == LE_CALL_STREAMING_CHANGED))
    {
        _update_active_device(device);
        app_audio_adm_changed_set_bt_playback_state(device->device_id, AUDIO_TYPE_LE_AUDIO);
        DEBUG_INFO(2,"app_adm:%s set %s d(%d) as the active device",app_adm_change_act_dev_evt_to_str(action_type),
            app_adm_device_type_to_str(curr_active_device->device_type),device->device_id);
        return;
    }
    if (device->device_type == AUDIO_TYPE_BT)
    {
        app_adm_set_bt_active_device(action_type,device);
    }
}

void app_adm_force_set_active_device(BT_AUDIO_DEVICE_T *device)
{
    if (device == NULL)
    {
        return;
    }

    if (device->device_type == AUDIO_TYPE_BT)
    {
        DEBUG_INFO(0,"app_adm:force set active device as bt");
        app_adm_set_bt_active_device(FORCE_SET_ACT_DEVICE,device);
    }
    else if (device->device_type == AUDIO_TYPE_LE_AUDIO)
    {
        DEBUG_INFO(0,"app_adm:force set active device as ble audio");
        _update_active_device(device);
    }
}

static void _update_streaming_device(const BT_AUDIO_DEVICE_T *device)
{
#if defined(ENHANCED_TWS_UI_ENABLED) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
    bt_bdaddr_t addr = {0};
    _get_addr_by_audio_device(device, &addr);

    enum ui_stream_type_t type = STREAM_ANY;
    if (AUDIO_TYPE_BT == device->device_type)
    {
        if (device == &active_device_mgr.call_streaming_device)
        {
            type = STREAM_HFP;
        }
        else
        {
            type = STREAM_A2DP;
        }
    }

    preview_ui_request_streaming_device(NULL, &addr, type);
#endif
}

static void app_audio_adm_set_stream_device(DEVICE_CHANGED_ACTION action_type,BT_AUDIO_DEVICE_T * device,int state)
{
    BT_AUDIO_DEVICE_T* curr_stream_device = NULL;
    POSSIBLY_UNUSED bool music_stream = false;

    if( (action_type == A2DP_STREAMING_CHANGED) || (action_type == LE_MUSIC_STREAMING_CHANGED))
    {
        curr_stream_device = &active_device_mgr.music_streaming_device;
        music_stream = true;
    }
    else if(action_type == MEDIA_STREAMING_CHANGED || action_type == RINGTONE_CHANGED)
    {
        curr_stream_device = &active_device_mgr.media_streaming_device;
    }
    else
    {
        curr_stream_device = &active_device_mgr.call_streaming_device;
    }

    if(state == STRAEMING_START)
    {
        memcpy((uint8_t*)curr_stream_device,device,sizeof(BT_AUDIO_DEVICE_T));
        _update_streaming_device(curr_stream_device);
        DEBUG_INFO(2,"app_adm:set %s stream device as %d,%d",
                    music_stream ? "music":"call",device->device_type,device->device_id);
    }
    else if(state == STRAEMING_STOP)
    {
        if((device->device_type == curr_stream_device->device_type)
            && (device->device_id == curr_stream_device->device_id))
        {
            DEBUG_INFO(2,"app_adm:device %d,%d, %s streaming stop device as",
                        device->device_type,device->device_id,music_stream ? "music":"call");
            app_audio_adm_reset_device(curr_stream_device);
            _update_streaming_device(curr_stream_device);
        }
    }
}

#ifdef BLE_AUDIO_CENTRAL_APP_ENABLED
// A2DP_STREAMING_CHANGED,LE_MUSIC_STREAMING_CHANGED
#define ADM_AUDIO_CONTEXT_TYPE_CONVERSATIONAL  0x0002
#define ADM_AUDIO_CONTEXT_TYPE_MEDIA           0x0004
POSSIBLY_UNUSED static void app_adm_update_le_audio_availble_context(DEVICE_CHANGED_ACTION action_type, BT_AUDIO_DEVICE_T * device,int state)
{
    uint8_t con_lid_1 = INVALID_CONNECTION_INDEX;
    uint8_t con_lid_2 = INVALID_CONNECTION_INDEX;
    uint16_t sink_ava_audio_ctxt = 0;
    uint16_t src_ava_audio_ctxt = 0;
    bool is_music_stream = false;
    bool is_call_stream = false;

    /* only update media */
    is_music_stream = ((action_type == A2DP_STREAMING_CHANGED) || (action_type == LE_MUSIC_STREAMING_CHANGED));
    is_call_stream = ((action_type == HFP_STREAMING_CHANGED) || (action_type == LE_CALL_STREAMING_CHANGED));
    if ((!is_music_stream) && (!is_call_stream))
    {
        return;
    }

    uint8_t con_lid_list[2] = {INVALID_CONNECTION_INDEX, INVALID_CONNECTION_INDEX};
    ble_audio_get_mobile_connected_dev_lids(con_lid_list);
    DEBUG_INFO(1,"app_adm: update_le_audio_availble_context by state = %d, %d", action_type,state);
    if (con_lid_list[0] != INVALID_CONNECTION_INDEX)
    {
        bes_ble_bap_capa_srv_get_ava_context_bf(con_lid_1, &sink_ava_audio_ctxt, &src_ava_audio_ctxt);
        if(is_music_stream)
        {
            if ( state == STRAEMING_START)
            {
                sink_ava_audio_ctxt &= ~(ADM_AUDIO_CONTEXT_TYPE_MEDIA);
                src_ava_audio_ctxt &= ~(ADM_AUDIO_CONTEXT_TYPE_MEDIA);
            }
            else
            {
                sink_ava_audio_ctxt |= (ADM_AUDIO_CONTEXT_TYPE_MEDIA);
                src_ava_audio_ctxt |= (ADM_AUDIO_CONTEXT_TYPE_MEDIA);
            }
        }
        else if(is_call_stream)
        {
            if ( state == STRAEMING_START)
            {
                sink_ava_audio_ctxt &= ~(ADM_AUDIO_CONTEXT_TYPE_CONVERSATIONAL | ADM_AUDIO_CONTEXT_TYPE_MEDIA);
                src_ava_audio_ctxt &= ~(ADM_AUDIO_CONTEXT_TYPE_CONVERSATIONAL | ADM_AUDIO_CONTEXT_TYPE_MEDIA);
            }
            else
            {
                sink_ava_audio_ctxt |= (ADM_AUDIO_CONTEXT_TYPE_CONVERSATIONAL | ADM_AUDIO_CONTEXT_TYPE_MEDIA);
                src_ava_audio_ctxt |= (ADM_AUDIO_CONTEXT_TYPE_CONVERSATIONAL | ADM_AUDIO_CONTEXT_TYPE_MEDIA);
            }
        }
        bes_ble_bap_capa_srv_set_ava_context_bf(con_lid_1,sink_ava_audio_ctxt,src_ava_audio_ctxt);
        DEBUG_INFO(3,"app_adm:update le dev (%d) available context = 0x%x,0x%x",con_lid_1, sink_ava_audio_ctxt, src_ava_audio_ctxt);
    }

    if (con_lid_list[1] != INVALID_CONNECTION_INDEX)
    {
        bes_ble_bap_capa_srv_get_ava_context_bf(con_lid_2, &sink_ava_audio_ctxt, &src_ava_audio_ctxt);
        if(is_music_stream)
        {
            if ( state == STRAEMING_START)
            {
                sink_ava_audio_ctxt &= ~(ADM_AUDIO_CONTEXT_TYPE_MEDIA);
                src_ava_audio_ctxt &= ~(ADM_AUDIO_CONTEXT_TYPE_MEDIA);
            }
            else
            {
                sink_ava_audio_ctxt |= (ADM_AUDIO_CONTEXT_TYPE_MEDIA);
                src_ava_audio_ctxt |= (ADM_AUDIO_CONTEXT_TYPE_MEDIA);
            }
        }
        else if(is_call_stream)
        {
            if ( state == STRAEMING_START)
            {
                sink_ava_audio_ctxt &= ~(ADM_AUDIO_CONTEXT_TYPE_CONVERSATIONAL | ADM_AUDIO_CONTEXT_TYPE_MEDIA);
                src_ava_audio_ctxt &= ~(ADM_AUDIO_CONTEXT_TYPE_CONVERSATIONAL | ADM_AUDIO_CONTEXT_TYPE_MEDIA);
            }
            else
            {
                sink_ava_audio_ctxt |= (ADM_AUDIO_CONTEXT_TYPE_CONVERSATIONAL | ADM_AUDIO_CONTEXT_TYPE_MEDIA);
                src_ava_audio_ctxt |= (ADM_AUDIO_CONTEXT_TYPE_CONVERSATIONAL | ADM_AUDIO_CONTEXT_TYPE_MEDIA);
            }
        }
        bes_ble_bap_capa_srv_set_ava_context_bf(con_lid_2,sink_ava_audio_ctxt,src_ava_audio_ctxt);
        DEBUG_INFO(3,"app_adm:update le dev (%d) available context = 0x%x,0x%x",con_lid_2, sink_ava_audio_ctxt, src_ava_audio_ctxt);
    }
}
#endif

/***************************************************************************
Function    :  app_audio_adm_get_active_device
Parameters:
Return: BT_AUDIO_DEVICE_T
        device_id
        device_type
Description:
    get phone active device
****************************************************************************/


BT_AUDIO_DEVICE_T* app_audio_adm_get_active_device()
{
    return &active_device_mgr.active_device;
}

uint8_t app_audio_adm_get_bt_active_device()
{
    BT_AUDIO_DEVICE_T* act_device = app_audio_adm_get_active_device();

    if (act_device->device_type == AUDIO_TYPE_BT)
    {
        return act_device->device_id;
    }

    return BT_DEVICE_INVALID_ID;
}

uint8_t app_audio_adm_get_le_audio_active_device()
{
    BT_AUDIO_DEVICE_T* act_device = app_audio_adm_get_active_device();

    if (act_device->device_type == AUDIO_TYPE_LE_AUDIO)
    {
        return act_device->device_id;
    }

    return BT_DEVICE_INVALID_ID;
}

BT_AUDIO_DEVICE_T* app_audio_adm_get_music_stream_device(void)
{
    if(active_device_mgr.music_streaming_device.device_type == UNKNOWN_DEVICE)
    {
        return NULL;
    }
    else
    {
        return &active_device_mgr.music_streaming_device;
    }
}

BT_AUDIO_DEVICE_T* app_audio_adm_get_call_stream_device(void)
{
    if(active_device_mgr.call_streaming_device.device_type == UNKNOWN_DEVICE)
    {
        return NULL;
    }
    else
    {
        return &active_device_mgr.call_streaming_device;
    }
}

bool app_audio_adm_is_any_device_is_streaming()
{
    if ((app_audio_adm_get_music_stream_device() != NULL)
        || (app_audio_adm_get_call_stream_device() != NULL))
    {
        return true;
    }
    else
    {
        return false;
    }
}

POSSIBLY_UNUSED static bool app_audio_adm_is_any_device_is_ringtone()
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = NULL;
    for(uint8_t i = 0; i<BT_DEVICE_NUM; i++)
    {
        curr_device = app_bt_get_device(i);
        if(curr_device->bt_policy.ignore_ring_and_play_tone_self)
        {
            return true;
        }
    }
#endif
    return false;
}

uint8_t  app_audio_adm_get_le_audio_music_stream_device()
{
    if(active_device_mgr.music_streaming_device.device_type == UNKNOWN_DEVICE)
    {
        return BT_DEVICE_INVALID_ID;
    }

    if(active_device_mgr.music_streaming_device.device_type != AUDIO_TYPE_LE_AUDIO)
    {
        return BT_DEVICE_INVALID_ID;
    }

    return active_device_mgr.music_streaming_device.device_id;
}

uint8_t  app_audio_adm_get_le_audio_call_stream_device()
{
    if(active_device_mgr.call_streaming_device.device_type == UNKNOWN_DEVICE)
    {
        return BT_DEVICE_INVALID_ID;
    }

    if(active_device_mgr.call_streaming_device.device_type != AUDIO_TYPE_LE_AUDIO)
    {
        return BT_DEVICE_INVALID_ID;
    }

    return active_device_mgr.call_streaming_device.device_id;
}


void app_audio_adm_slave_set_active_device_handler(uint8_t device_id, uint8_t device_type)
{
    BT_AUDIO_DEVICE_T adm_device =
    {
        .device_type = device_type,
        .device_id = device_id,
    };
    _update_active_device(&adm_device);

    if(device_type == AUDIO_TYPE_BT)
    {
        bool media_streaming = app_audio_adm_music_stream_is_active(device_id, device_type);
        bool call_streaming = app_audio_adm_call_stream_is_active(device_id, device_type);
        bool current_streaming = (media_streaming || call_streaming);
        if(app_audio_adm_is_any_device_is_streaming() && (!current_streaming))
        {
            DEBUG_INFO(1,"remote changed active device error,igore,streamig = %d", current_streaming);
            return;
        }
#ifdef BT_HFP_SUPPORT
        app_audio_bt_update_call_state(device_id, false);
#endif
#if defined(BT_AVRCP_SUPPORT)
        bt_avrcp_state_t avrcp_state = bes_bt_avrcp_get_state(device_id);
        if(avrcp_state.avrcp_playback_status == BT_AVRCP_PLAY_STATUS_PLAYING)
        {
            app_audio_ctrl_update_bt_music_state(device_id,AVRCP_PLAYING);
        }
        else if(avrcp_state.avrcp_playback_status == BT_AVRCP_PLAY_STATUS_PAUSED || avrcp_state.avrcp_playback_status == BT_AVRCP_PLAY_STATUS_STOPPED)
        {
            app_audio_ctrl_update_bt_music_state(device_id,AVRCP_PAUSED);
        }
#endif
    }
}

bool app_audio_adm_music_stream_is_active(uint8_t device_id, uint8_t device_type)
{
    BT_AUDIO_DEVICE_T* adm_device = app_audio_adm_get_music_stream_device();
    if(adm_device == NULL)
    {
        return false;
    }
    else
    {
        if(adm_device->device_id == device_id && adm_device->device_type == device_type)
        {
            return true;
        }
    }
    return false;
}

bool app_audio_adm_call_stream_is_active(uint8_t device_id, uint8_t device_type)
{
    BT_AUDIO_DEVICE_T* adm_device = app_audio_adm_get_call_stream_device();
    if(adm_device == NULL)
    {
        return false;
    }
    else
    {
        if(adm_device->device_id == device_id && adm_device->device_type == device_type)
        {
            return true;
        }
    }
    return false;
}

bool app_audio_adm_media_stream_is_active(void)
{
    if(active_device_mgr.media_streaming_device.device_type == UNKNOWN_DEVICE)
    {
        return false;
    }
    return true;
}


POSSIBLY_UNUSED bool app_audio_adm_is_media_active_by_device(uint16_t media_type, uint8_t device_id)
{
    return 0;
}

#if BLE_AUDIO_ENABLED
bool app_audio_adm_is_this_device_cis_setup(bt_bdaddr_t *remote_addr)
{
#if 0
    uint8_t con_lid = ble_audio_get_mobile_lid_by_pub_address(remote_addr);

    if (con_lid == INVALID_CONNECTION_INDEX)
    {
        return false;
    }

    if (app_bap_uc_srv_get_streaming_ase_lid(con_lid,BES_BLE_GAF_DIRECTION_SINK) != GAF_INVALID_LID)
    {
        return true;
    }
    else
    {
        DEBUG_INFO(0,"ibrt_sniff_mgr: iso data patch not setup = %d");
        return false;
    }
#else
    return app_audio_adm_is_any_device_is_streaming();
#endif
}
#endif

static bool app_audio_adm_is_same_device(BT_AUDIO_DEVICE_T* d_0,BT_AUDIO_DEVICE_T* d_1)
{
    if((d_0 == NULL) || (d_1 == NULL))
    {
        return false;
    }
    if((d_0->device_type == d_1->device_type)
        && (d_0->device_id == d_1->device_id))
    {
        return true;
    }
    else
    {
        return false;
    }
}

static bool app_audio_adm_find_target(const void* device_iter,const void* tgt_device)
{
    BT_AUDIO_DEVICE_T* src_device = (BT_AUDIO_DEVICE_T*)device_iter;
    BT_AUDIO_DEVICE_T* target_device = (BT_AUDIO_DEVICE_T*)tgt_device;

    if(app_audio_adm_is_same_device(src_device,target_device))
    {
        return true;
    }

    return false;
}

static bool app_audio_adm_add_device(list_t* list,BT_AUDIO_DEVICE_T* device)
{
    if((list  == NULL) || (device == NULL))
    {
        return false;
    }

    BT_AUDIO_DEVICE_T* allocate_device = (BT_AUDIO_DEVICE_T*)osPoolCAlloc(app_connected_device_mempool);
    if (NULL == allocate_device)
    {
        DEBUG_INFO(1, "app_adm:add d(%d) in music connected lst fail",device->device_id);
        return false;
    }

    memcpy((uint8_t *)allocate_device,  (uint8_t *)device, sizeof(BT_AUDIO_DEVICE_T));

    return list_prepend(list, (void*)allocate_device);
}

static bool app_audio_adm_remove_device(list_t* list,BT_AUDIO_DEVICE_T* device)
{
    if((list  == NULL) || (device == NULL))
    {
        return false;
    }
    BT_AUDIO_DEVICE_T* find_device = (BT_AUDIO_DEVICE_T*)list_find(list,app_audio_adm_find_target,device);
    if( find_device != NULL)
    {
         return list_remove(list, find_device);
    }
    else
    {
        return false;
    }
}

static bool app_audio_adm_contains_device(list_t* list,BT_AUDIO_DEVICE_T* device)
{
    if(list_find(list,app_audio_adm_find_target,device) != NULL)
    {
        return true;
    }
    else
    {
        return false;
    }
}

static BT_AUDIO_DEVICE_T* app_audio_adm_latest_connectd_device(list_t* list)
{
    if(list == NULL)
    {
        return NULL;
    }

    if(list_is_empty(list))
    {
        return NULL;
    }

    return (BT_AUDIO_DEVICE_T*)list_front(list);
}

static void app_audio_adm_handle_action(BT_AUDIO_DEVICE_T* device, enum DEVICE_CHANGED_ACTION action, uint8_t state)
{
    list_t* device_connected_lst = NULL;
    BT_AUDIO_DEVICE_T* curr_active_device = NULL;

    if (!device) {
        return;
    }

    DEBUG_INFO(4,"app_adm: %s d(%d) %s %d",app_adm_device_type_to_str(device->device_type),
        device->device_id,app_adm_change_act_dev_evt_to_str(action),state);
    app_audio_adm_active_device_dump();
    switch (action)
    {
        case DEVICE_CONN_STATUS_CHANGED:
            device_connected_lst = active_device_mgr.connected_device_lst;
            curr_active_device = &active_device_mgr.active_device;

            if (state == STATE_CONNECTED)
            {
                if (app_audio_adm_contains_device(device_connected_lst, device))
                {
                    DEBUG_INFO(0,"app_adm: device is already in list");
                    break; // The device is already connected
                }

                if((device->device_type == curr_active_device->device_type)
                    && (device->device_id == curr_active_device->device_id))
                {
                    break;
                }

                if (app_audio_adm_add_device(device_connected_lst, device))
                {
                    DEBUG_INFO(0,"app_adm: add device is in list");
#if defined(BT_SET_FRIST_CONNECT_ACTIVE_DEVICE)
                    if(app_audio_adm_connected_device_count() <= 1)
                    {
                        DEBUG_INFO(0,"app_adm:frist connected as active device");
                        app_audio_adm_set_active_device(action, device);
                    }
#else
                    if(app_audio_adm_connected_device_count() <= 1)
                    {
                        DEBUG_INFO(0,"app_adm:frist connected as active device");
                        app_audio_adm_set_active_device(action, device);
                    }
                    if(!app_audio_adm_get_music_stream_device() &&
                       !app_audio_adm_get_call_stream_device() &&
                       !app_audio_adm_is_any_device_is_ringtone())
                    {
                        DEBUG_INFO(0,"app_adm:latest connected as active device");
                        // New connected device and no other streaming device: select it as active
                        app_audio_adm_set_active_device(action, device);
                    }
#endif
               }
            }
            else if(state == STATE_DISCONNECTED)
            {
                if(app_audio_adm_remove_device(device_connected_lst,device))
                {
                    DEBUG_INFO(1,"app_adm: d(%d) was removed from list",device->device_id);
                    if(app_audio_adm_is_same_device(curr_active_device,device))
                    {
                        app_audio_adm_set_active_device(
                            action,app_audio_adm_latest_connectd_device(device_connected_lst));
                    }
                    if(app_audio_adm_latest_connectd_device(device_connected_lst) == NULL)
                    {
                        app_audio_adm_set_active_device(action, NULL);
                    }
                }
                else
                {
                    if(app_audio_adm_latest_connectd_device(device_connected_lst) == NULL)
                    {
                        app_audio_adm_set_active_device(action, NULL);
                    }
                    DEBUG_INFO(1,"app_adm: d(%d) remove from list fail",device->device_id);
                }
            }
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
            else if(state == IBRT_CONNECTED)
            {
                if(app_audio_adm_contains_device(device_connected_lst, device))
                {
                    app_audio_adm_update_active_device_to_slave(curr_active_device);
                }
                else
                {
                    app_audio_adm_add_device(device_connected_lst, device);
#if defined(BT_SET_FRIST_CONNECT_ACTIVE_DEVICE)
                    if(app_audio_adm_connected_device_count() <= 1)
                    {
                        DEBUG_INFO(0,"app_adm:frist connected as active device");
                        app_audio_adm_set_active_device(action, device);
                    }
#else
                    if(!app_audio_adm_get_music_stream_device() &&
                       !app_audio_adm_get_call_stream_device() &&
                       !app_audio_adm_is_any_device_is_ringtone())
                    {
                        DEBUG_INFO(0,"app_adm:latest connected as active device");
                        // New connected device and no other streaming device: select it as active
                        app_audio_adm_set_active_device(action, device);
                    }
#endif
                }
            }
#endif
            break;
        case A2DP_STREAMING_CHANGED:
        case LE_MUSIC_STREAMING_CHANGED:
        case HFP_STREAMING_CHANGED:
        case LE_CALL_STREAMING_CHANGED:
        case RINGTONE_CHANGED:
            if (state == STRAEMING_START || state == RINGTONE_START)
            {
                app_audio_adm_set_active_device(action, device);
            }
            else
            {
                curr_active_device = app_audio_adm_get_call_stream_device();
                if(!curr_active_device)
                {
                    curr_active_device = app_audio_adm_get_music_stream_device();
                }
                if(curr_active_device)
                {
                    if(curr_active_device->device_id != device->device_id ||
                       curr_active_device->device_type != device->device_type)
                    {
                        app_audio_adm_set_active_device(action,curr_active_device);
                    }
                }
            }
            app_audio_adm_set_stream_device(action,device,state);
            break;
         case MEDIA_STREAMING_CHANGED:
            app_audio_adm_set_stream_device(action,device,state);
         break;
         default:
            break;
    }
}

void app_audio_adm_ibrt_handle_action(uint8_t device_id,enum DEVICE_CHANGED_ACTION action,uint8_t state)
{
    BT_AUDIO_DEVICE_T ibrt_device;

    ibrt_device.device_id = device_id;
    ibrt_device.device_type = AUDIO_TYPE_BT;

    app_audio_adm_handle_action(&ibrt_device,action,state);
}

void app_audio_adm_le_audio_handle_action(uint8_t device_id,enum DEVICE_CHANGED_ACTION action,uint8_t state)
{
    BT_AUDIO_DEVICE_T ibrt_device;

    ibrt_device.device_id = device_id;
    ibrt_device.device_type = AUDIO_TYPE_LE_AUDIO;

    app_audio_adm_handle_action(&ibrt_device,action,state);
}

void app_audio_adm_init()
{
    //DEBUG_INFO(0, "audio manager %s", BTH_VERSION);
    app_audio_adm_reset_device(&active_device_mgr.active_device);
    app_audio_adm_reset_device(&active_device_mgr.music_streaming_device);
    app_audio_adm_reset_device(&active_device_mgr.call_streaming_device);

    if (active_device_mgr.connected_device_lst == NULL)
    {
        active_device_mgr.connected_device_lst = app_audio_adm_connected_list_new();
    }
}

#if BLE_AUDIO_ENABLED
bool app_audio_adm_curr_le_music_data_need_receive()
{
    bool ret = false;
    BLE_AUDIO_POLICY_CONFIG_T *ap = bes_ble_audio_get_policy_config();

    if(!ap->pause_new_music_stream)
    {
        return true;
    }

    ret =
#if (A2DP_DECODER_VER < 2)
        app_bt_stream_isrun(APP_BT_STREAM_A2DP_SBC) &&
#endif
        (BT_DEVICE_INVALID_ID == bts_am_get_curr_playing_a2dp()) &&

        (BT_DEVICE_INVALID_ID == bts_am_get_curr_playing_sco());

    return ret;
}
#endif

BT_AUDIO_DEVICE_T* app_audio_auto_select_other_active_device(BT_AUDIO_DEVICE_T *device)
{
#ifndef BLE_AUDIO_CENTRAL_APP_ENABLED
#if BLE_AUDIO_ENABLED
#ifdef BLE_HOST_SUPPORT
    uint8_t call_id = 0;
    uint8_t lea_state = AOB_CALL_STATE_IDLE;
    for (uint8_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        if(device->device_id == i && device->device_type == AUDIO_TYPE_LE_AUDIO)
        {
            continue;
        }
        lea_state = aob_call_if_get_combo_call_state_by_conid(i, &call_id);
        if(lea_state != AOB_CALL_STATE_IDLE)
        {
            active_device_mgr.active_device.device_id = i;
            active_device_mgr.active_device.device_type = AUDIO_TYPE_LE_AUDIO;
            return &active_device_mgr.active_device;
        }
    }
#endif
#endif
#endif
#ifdef BT_HFP_SUPPORT
    for(uint8_t i=0; i < BT_DEVICE_NUM; i++)
    {
        if(device->device_id == i && device->device_type == AUDIO_TYPE_BT)
        {
            continue;
        }
        if(app_bt_audio_current_device_is_hfp_idle_state(i) == false)
        {
            active_device_mgr.active_device.device_id = i;
            active_device_mgr.active_device.device_type = AUDIO_TYPE_BT;
            return &active_device_mgr.active_device;
        }
    }
#endif
    return NULL;
}

POSSIBLY_UNUSED
static bool app_audio_adm_print_trace(void *data,void* ctx)
{
    POSSIBLY_UNUSED BT_AUDIO_DEVICE_T* active_device = (BT_AUDIO_DEVICE_T*)data;

    DEBUG_INFO(2,"app_adm: %s,%s,id = %d",(char*)ctx,app_adm_device_type_to_str(active_device->device_type),active_device->device_id);

    return true;
}

void app_audio_adm_active_device_dump()
{
    //DEBUG_INFO(1,"app_adm:device connected count = %d",app_audio_adm_connected_device_count());
    //list_foreach(active_device_mgr.connected_device_lst,app_audio_adm_print_trace,(void*)"device");
    DEBUG_INFO(2,"app adm:active device: %s ,%d",
        app_adm_device_type_to_str(active_device_mgr.active_device.device_type),active_device_mgr.active_device.device_id);

     DEBUG_INFO(2,"app adm:music stream device: %s ,%d",
        app_adm_device_type_to_str(active_device_mgr.music_streaming_device.device_type),active_device_mgr.music_streaming_device.device_id);
    DEBUG_INFO(2,"app adm:phone stream device: %s ,%d",
        app_adm_device_type_to_str(active_device_mgr.call_streaming_device.device_type),active_device_mgr.call_streaming_device.device_id);
}
