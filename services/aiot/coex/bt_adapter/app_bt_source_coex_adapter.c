/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#if defined(BT_SOURCE) && defined(BT_NATIVE_SUPPORT)
#include <stdio.h>
#include "hal_trace.h"
#include "bt_source.h"
#include "bluetooth_bt_api.h"
#include "app_bt_coex_adapter.h"
#include "app_wifi_bt_coex.h"

typedef struct {
    uint8_t access_mode;
    bt_mobile_link_state_t mobile_link_state[BT_SOURCE_DEVICE_NUM];
} bt_source_link_state_mgr_t;

static bt_source_link_state_mgr_t bt_source_link_state_mgr = {0};

bt_source_link_state_mgr_t *app_bt_src_coex_adapter_get_link_state_mgr(void)
{
    return &bt_source_link_state_mgr;
}

static uint8_t app_bt_src_coex_adapter_find_record_index(bt_bdaddr_t *addr)
{
    uint8_t index = BT_DEVICE_INVALID_ID;
    bt_mobile_link_state_t *p_mobile_link = NULL;
    bt_source_link_state_mgr_t *p_link_mgr = app_bt_src_coex_adapter_get_link_state_mgr();
    if (!addr)
    {
        return BT_DEVICE_INVALID_ID;
    }
    for (index = 0; index < BT_SOURCE_DEVICE_NUM; index++)
    {
        p_mobile_link = &p_link_mgr->mobile_link_state[index];
        if (memcmp(&p_mobile_link->remote_addr, addr, sizeof(bt_bdaddr_t)) == 0)
        {
            return index;
        }
    }

    for (index = 0; index < BT_SOURCE_DEVICE_NUM; index++)
    {
        p_mobile_link = &p_link_mgr->mobile_link_state[index];
        if (!p_mobile_link->is_used)
        {
            return index;
        }
    }
    return BT_DEVICE_INVALID_ID;
}

static void app_bt_src_coex_adapter_updata_audio_state(bt_bdaddr_t *addr, uint8_t evt_type, uint8_t value)
{
    uint8_t id = app_bt_src_coex_adapter_find_record_index(addr);
    bt_source_link_state_mgr_t *p_link_mgr = app_bt_src_coex_adapter_get_link_state_mgr();
    bool need_request_fdd = false;
    if (id == BT_DEVICE_INVALID_ID)
    {
        return;
    }
    switch (evt_type)
    {
        case BT_COEX_EVENT_A2DP_STREAMING_CHANGE:
            if (p_link_mgr->mobile_link_state[id].a2dp_streaming_state != value)
            {
                p_link_mgr->mobile_link_state[id].a2dp_streaming_state = value;
                need_request_fdd = true;
            }
            break;
        case BT_COEX_EVENT_SCO_AUDIO_CHANGE:
            if (p_link_mgr->mobile_link_state[id].sco_state != value)
            {
                p_link_mgr->mobile_link_state[id].sco_state = value;
                need_request_fdd = true;
            }
            break;
        case BT_COEX_EVENT_HFP_CALL_CHANGE:
            if (p_link_mgr->mobile_link_state[id].hfp_call_state != value)
            {
                p_link_mgr->mobile_link_state[id].hfp_call_state = value;
                need_request_fdd = true;
            }
            break;
        default:
            break;
    }
    if (need_request_fdd)
    {
        wifi_bt_coex_ts_request(evt_type, value,true);
    }
}

void app_bt_src_coex_adapter_updata_bt_state_handle(bt_bdaddr_t *addr, uint8_t evt_type, uint8_t value)
{
    bool need_request_fdd = false;
    uint8_t id = app_bt_src_coex_adapter_find_record_index(addr);
    bt_source_link_state_mgr_t *p_link_mgr = app_bt_src_coex_adapter_get_link_state_mgr();
    /***************************************
    *
    * Events that do not require recognition of link type
    **/
    if (evt_type == BT_COEX_EVENT_ACCESSIBLE_CHANGE)
    {
        p_link_mgr->access_mode = value;
        need_request_fdd = true;
    }
    else if (evt_type == BT_COEX_EVENT_ACL_DISCONNECTED)
    {
        memset(&p_link_mgr->mobile_link_state[id], 0, sizeof(bt_mobile_link_state_t));
        p_link_mgr->mobile_link_state[id].is_used = false;
        need_request_fdd = true;
    }
    else if (evt_type == BT_COEX_EVENT_ACL_CONNECTED)
    {
        p_link_mgr->mobile_link_state[id].is_used = true;
        p_link_mgr->mobile_link_state[id].acl_connected_state = true;
        memcpy(&p_link_mgr->mobile_link_state[id].remote_addr, addr, sizeof(bt_bdaddr_t));
        need_request_fdd = true;
    }
    else if (evt_type == BT_COEX_EVENT_MODE_CHANGE)
    {
        if (value)
        {
            p_link_mgr->mobile_link_state[id].link_active_mode = false;
        }
        else
        {
            p_link_mgr->mobile_link_state[id].link_active_mode = true;
        }
        need_request_fdd = true;
    }
    if (need_request_fdd)
    {
        wifi_bt_coex_ts_request(evt_type, value, true);
    }
}

void app_bt_src_coex_adapter_global_handle(const btif_event_t* event)
{
    uint8_t etype = btif_me_get_callback_event_type(event);
    uint8_t err_code = btif_me_get_callback_event_err_code(event);
    bt_bdaddr_t *p_remote_addr = btif_me_get_callback_event_address(event);
    switch (etype)
    {
        case BTIF_BTEVENT_LINK_CONNECT_CNF:
        case BTIF_BTEVENT_LINK_CONNECT_IND:
            if (err_code == BTIF_BEC_NO_ERROR)
            {
                app_bt_src_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_ACL_CONNECTED, 0);
            }
            else
            {
                app_bt_src_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_ACL_DISCONNECTED, 0);
            }
            break;
        case BTIF_BTEVENT_LINK_DISCONNECT:
            app_bt_src_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_ACL_DISCONNECTED, 0);
            break;
        case BTIF_BTEVENT_SCO_CONNECT_IND:
            break;
        case BTIF_BTEVENT_SCO_DISCONNECT:
            break;
        case BTIF_BTEVENT_ACCESSIBLE_CHANGE:
            TRACE(3, "%s ::BTEVENT_ACCESSIBLE_CHANGE %x accessible %d", __func__, err_code, btif_me_get_callback_event_a_mode(event));
            if (err_code == BTIF_BEC_NO_ERROR)
            {
                uint8_t access_mode = btif_me_get_callback_event_a_mode(event);
                app_bt_src_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_ACCESSIBLE_CHANGE, access_mode);
            }
            break;
        case BTIF_BTEVENT_MODE_CHANGE:
            if (err_code == BTIF_BEC_NO_ERROR)
            {
                uint8_t cur_mode = btif_me_get_callback_event_mode_change_curMode(event);
                app_bt_src_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_MODE_CHANGE, cur_mode);
            }
            break;
        default:
            break;
    }
}

void app_bt_src_coex_adapter_audio_event_handler(bt_bdaddr_t *addr, enum app_bt_source_audio_event_t event,
                                    struct app_bt_source_audio_event_param_t *event_param)
{
    switch (event)
    {
        case APP_BT_SOURCE_AUDIO_EVENT_HF_SCO_CONNECTED:
            app_bt_src_coex_adapter_updata_audio_state(addr, BT_COEX_EVENT_SCO_AUDIO_CHANGE, true);
            break;
        case APP_BT_SOURCE_AUDIO_EVENT_HF_SCO_DISCONNECTED:
            app_bt_src_coex_adapter_updata_audio_state(addr, BT_COEX_EVENT_SCO_AUDIO_CHANGE, false);
            break;
        case APP_BT_SOURCE_AUDIO_EVENT_AG_SERVICE_CONNECTED:
            break;
        case APP_BT_SOURCE_AUDIO_EVENT_AG_SCO_CONNECTED:
            app_bt_src_coex_adapter_updata_audio_state(addr, BT_COEX_EVENT_SCO_AUDIO_CHANGE, true);
            break;
        case APP_BT_SOURCE_AUDIO_EVENT_AG_SERVICE_DISCONNECTED:
            break;
        case APP_BT_SOURCE_AUDIO_EVENT_AG_SCO_DISCONNECTED:
            app_bt_src_coex_adapter_updata_audio_state(addr, BT_COEX_EVENT_SCO_AUDIO_CHANGE, false);
            break;
        case APP_BT_SOURCE_AUDIO_EVENT_SRC_CONNECT_FAIL:
            break;
        case APP_BT_SOURCE_AUDIO_EVENT_SRC_STREAM_OPEN:
            break;
        case APP_BT_SOURCE_AUDIO_EVENT_SRC_STREAM_START:
            app_bt_src_coex_adapter_updata_audio_state(addr, BT_COEX_EVENT_A2DP_STREAMING_CHANGE, true);
            break;
        case APP_BT_SOURCE_AUDIO_EVENT_SRC_STREAM_CLOSE:
            app_bt_src_coex_adapter_updata_audio_state(addr, BT_COEX_EVENT_A2DP_STREAMING_CHANGE, false);
            break;
        case APP_BT_SOURCE_AUDIO_EVENT_SRC_STREAM_SUSPEND:
            app_bt_src_coex_adapter_updata_audio_state(addr, BT_COEX_EVENT_A2DP_STREAMING_CHANGE, false);
            break;
        default:
            break;
    }
}

void app_bt_src_coex_adapter_init(void)
{
    app_bt_source_register_coex_global_event_handle(app_bt_src_coex_adapter_global_handle);
    app_bt_source_register_coex_audio_event_handler(app_bt_src_coex_adapter_audio_event_handler);
}

/*
* bit 0-1:BT_COEX_EVENT_ACCESSIBLE_CHANGE,        00：Non-discoverable or connectable
*                                                 10：Connectable but not discoverable
*                                                 11：General discoverable and connectable
* bit 2-3:                                        bt sink link connected num
* bit 4:BT_COEX_EVENT_MODE_CHANGE,                1：Indicates that there is a link in active mode
*                                                 0：No links in active mode
* bit 5:BT_COEX_EVENT_A2DP_STREAMING_CHANGE,      1：Indicates that there is a link playing music
*                                                 0：No links playing music
* bit 6:BT_COEX_EVENT_HFP_CALL_CHANGE,            1：Indicates that there is a link on the call
*                                                 0：No link call (with call sound, the bin may not be on the Bluetooth end)
* bit 7:BT_COEX_EVENT_SCO_AUDIO_CHANGE,           1：Indicates that a link has established a SCO call
*                                                 0：No sco link calls
*/

void app_bt_coex_adapter_get_src_status(uint8_t *data)
{
    bt_source_link_state_mgr_t *p_link_mgr = app_bt_src_coex_adapter_get_link_state_mgr();
    uint8_t index = 0;
    uint8_t temp = 0;
    uint8_t data_temp = p_link_mgr->access_mode;

    for (index = 0; index < BT_DEVICE_NUM; index++)
    {
        if (p_link_mgr->mobile_link_state[index].acl_connected_state)
        {
            temp++;
        }
    }
    data_temp |= (temp<<2);
    if (temp == 0)
    {
        *data = data_temp;
        return;
    }

    for (index = 0; index < BT_DEVICE_NUM; index++)
    {
        if (p_link_mgr->mobile_link_state[index].link_active_mode)
        {
            data_temp |= 0x10;
        }
    }
    for (index = 0; index < BT_DEVICE_NUM; index++)
    {
        if (p_link_mgr->mobile_link_state[index].a2dp_streaming_state)
        {
            data_temp |= 0x20;
        }
    }

    for (index = 0; index < BT_DEVICE_NUM; index++)
    {
        if (p_link_mgr->mobile_link_state[index].hfp_call_state)
        {
            data_temp |= 0x40;
            break;
        }
    }

    for (index = 0; index < BT_DEVICE_NUM; index++)
    {
        if (p_link_mgr->mobile_link_state[index].sco_state)
        {
            data_temp |= 0x80;
        }
    }
    *data = data_temp;
}
#endif
