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
#ifdef BT_NATIVE_SUPPORT
#ifndef BLE_ONLY_ENABLED
#include "stdlib.h"
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "app_wifi_bt_coex.h"
#include "app_bt_coex_adapter.h"

#ifdef IBRT
#include "app_tws_ibrt.h"
#include "bts_module_if.h"
#endif

typedef struct {
    bool tws_link_state;
    bool tws_active_mode;
    uint8_t access_mode;
    bt_mobile_link_state_t mobile_link_state[BT_DEVICE_NUM];
    uint8_t page_state;
} bt_link_state_mgr_t;

static bt_link_state_mgr_t bt_link_state_mgr = {0};
// BT_SOURCE_DEVICE_NUM
bt_link_state_mgr_t *app_bt_coex_adapter_get_link_state_mgr(void)
{
    return &bt_link_state_mgr;
}

uint8_t app_bt_coex_adapter_find_record_index(bt_bdaddr_t *addr)
{
    uint8_t index = 0;
    bt_mobile_link_state_t *p_mobile_link = NULL;
    bt_link_state_mgr_t *p_link_mgr = app_bt_coex_adapter_get_link_state_mgr();
    for (index = 0; index < BT_DEVICE_NUM; index++)
    {
        p_mobile_link = &p_link_mgr->mobile_link_state[index];
        if (memcmp(&p_mobile_link->remote_addr, addr, sizeof(bt_bdaddr_t)) == 0)
        {
            return index;
        }
    }

    for (index = 0; index < BT_DEVICE_NUM; index++)
    {
        p_mobile_link = &p_link_mgr->mobile_link_state[index];
        if (!p_mobile_link->is_used)
        {
            return index;
        }
    }
    return BT_DEVICE_INVALID_ID;
}

static void app_bt_coex_adapter_updata_audio_state(bt_bdaddr_t *addr, uint8_t evt_type, uint8_t value)
{
    uint8_t id = app_bt_coex_adapter_find_record_index(addr);
    bt_link_state_mgr_t *p_link_mgr = app_bt_coex_adapter_get_link_state_mgr();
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
        wifi_bt_coex_ts_request(evt_type, value, false);
    }
}

static void app_bt_coex_adapter_updata_bt_state_handle(bt_bdaddr_t *addr, uint8_t evt_type, uint8_t value)
{
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    ibrt_link_type_e link_type = NO_LINK_TYPE;
    if(evt_type != BT_COEX_EVENT_ACCESSIBLE_CHANGE)
    {
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
        link_type = app_tws_ibrt_get_link_type_by_addr((const bt_bdaddr_t *)addr);
#endif
    }
#endif
    bt_link_state_mgr_t *p_link_mgr = app_bt_coex_adapter_get_link_state_mgr();
    uint8_t id = BT_DEVICE_INVALID_ID;
    bool need_request_fdd = false;

    /***************************************
    *
    * Events that do not require recognition of link type
    **/
    if (evt_type == BT_COEX_EVENT_ACCESSIBLE_CHANGE)
    {
        p_link_mgr->access_mode = value;
        wifi_bt_coex_ts_request(evt_type, value, false);
        return;
    }

    /***************************************
    *
    * Audio event handling
    **/
    if (evt_type >= BT_COEX_EVENT_A2DP_STREAMING_CHANGE)
    {
        app_bt_coex_adapter_updata_audio_state(addr, evt_type, value);
        return;
    }

    /***************************************
    *
    * Events that need to recognize link types
    **/
    if (0)
    {

    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    else if (link_type == TWS_LINK)
    {
        if (evt_type == BT_COEX_EVENT_ACL_DISCONNECTED)
        {
            p_link_mgr->tws_link_state = false;
            need_request_fdd = true;
        }
        else if (evt_type == BT_COEX_EVENT_ACL_CONNECTED)
        {
            p_link_mgr->tws_link_state = true;
            need_request_fdd = true;
        }
        else if (evt_type == BT_COEX_EVENT_MODE_CHANGE)
        {
            if (value)
            {
                p_link_mgr->tws_active_mode = false;
            }
            else
            {
                p_link_mgr->tws_active_mode = true;
            }
            need_request_fdd = true;
        }
    }
#endif
    else
    {
        id = app_bt_coex_adapter_find_record_index(addr);
        if (evt_type == BT_COEX_EVENT_ACL_DISCONNECTED)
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
        else if (evt_type == BT_COEX_EVENT_IBRT_LINK_CONNECTED)
        {
            if (value)
            {
                p_link_mgr->mobile_link_state[id].ibrt_link_state = true;
            }
            else
            {
                p_link_mgr->mobile_link_state[id].ibrt_link_state = false;
            }
            need_request_fdd = true;
        }
    }
    if (need_request_fdd)
    {
        wifi_bt_coex_ts_request(evt_type, value, false);
    }
}
void app_bt_coex_adapter_global_handle(const btif_event_t *event)
{
    uint8_t error_code = btif_me_get_callback_event_err_code(event);
    btif_event_type_t etype = btif_me_get_callback_event_type(event);
    btif_remote_device_t *p_remote_dev = btif_me_get_callback_event_rem_dev(event);
    bt_bdaddr_t *p_remote_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
    if(p_remote_addr == NULL)
    {
        TRACE(1, "%s WARNING: addr is null", __func__);
    }
    TRACE(2, "%s event:%d ", __func__, etype);
    switch (etype)
    {
        case BTIF_BTEVENT_LINK_CONNECT_REQ:
            app_bt_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_ACL_CONNECTE_REQ, 0);
            break;
        case BTIF_BTEVENT_LINK_CONNECT_IND:
        case BTIF_BTEVENT_LINK_CONNECT_CNF:
            if (error_code == BTIF_BEC_NO_ERROR)
            {
                app_bt_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_ACL_CONNECTED, 0);
            }
            else
            {
                app_bt_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_ACL_DISCONNECTED, 0);
            }
            break;
        case BTIF_BTEVENT_LINK_DISCONNECT:
            app_bt_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_ACL_DISCONNECTED, 0);
            break;
        case BTIF_BTEVENT_MODE_CHANGE:
            {
                uint8_t cur_mode = btif_me_get_callback_event_mode_change_curMode(event);
                if (error_code == BTIF_BEC_NO_ERROR)
                {
                    app_bt_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_MODE_CHANGE, cur_mode);
                }
            }
            break;
        case BTIF_BTEVENT_ACCESSIBLE_CHANGE:
            if (error_code == BTIF_BEC_NO_ERROR)
            {
                uint8_t access_mode = btif_me_get_callback_event_a_mode(event);
                TRACE(3, "%s ::BTEVENT_ACCESSIBLE_CHANGE %x accessible %d", __func__, error_code, access_mode);
                app_bt_coex_adapter_updata_bt_state_handle(p_remote_addr, BT_COEX_EVENT_ACCESSIBLE_CHANGE, access_mode);
            }
            break;
#if defined(IBRT)
        case BTIF_BTEVENT_IBRT_CONNECT_EVENT:
            {
                event_t *evt = (event_t *)event;
                app_bt_coex_adapter_updata_bt_state_handle(&evt->bdAddr, BT_COEX_EVENT_IBRT_LINK_CONNECTED, 1);
            }
            break;
        case BTIF_BTEVENT_IBRT_DISCONNECT_EVENT:
            {
                event_t *evt = (event_t *)event;
                app_bt_coex_adapter_updata_bt_state_handle(&evt->bdAddr, BT_COEX_EVENT_IBRT_LINK_CONNECTED, 0);
            }
            break;
#endif
        default:
            break;
    }
}

void app_bt_coex_adapter_audio_event_handler(bt_bdaddr_t* addr, enum app_bt_audio_event_t event, uint32_t data)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr((const bt_bdaddr_t *)addr);
    if (!curr_device)
    {
        return;
    }
    switch (event)
    {
        case APP_BT_AUDIO_EVENT_A2DP_STREAM_OPEN:
            break;

        case APP_BT_AUDIO_EVENT_PROFILE_EXCHANGED:
            break;

        case APP_BT_AUDIO_EVENT_IBRT_STARTED:
            break;

        case APP_BT_AUDIO_EVENT_A2DP_STREAM_MOCK_START:
        case APP_BT_AUDIO_EVENT_A2DP_STREAM_START:
            app_bt_coex_adapter_updata_bt_state_handle(addr, BT_COEX_EVENT_A2DP_STREAMING_CHANGE, true);
            break;

        case APP_BT_AUDIO_EVENT_A2DP_STREAM_CLOSE:
            app_bt_coex_adapter_updata_bt_state_handle(addr, BT_COEX_EVENT_A2DP_STREAMING_CHANGE, false);
            break;

        case APP_BT_AUDIO_EVENT_A2DP_STREAM_SUSPEND:
            app_bt_coex_adapter_updata_bt_state_handle(addr, BT_COEX_EVENT_A2DP_STREAMING_CHANGE, false);
            break;

        case APP_BT_AUDIO_EVENT_A2DP_STREAM_SWITCH:
            break;

        case APP_BT_AUDIO_EVENT_AVRCP_CONNECTED:
            break;

        case APP_BT_AUDIO_EVENT_AVRCP_IS_REALLY_PAUSED:
            break;

        case APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS:
        case APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS_MOCK:
            break;

        case APP_BT_AUDIO_EVENT_HFP_SERVICE_CONNECTED:
        case APP_BT_AUDIO_EVENT_HFP_SERVICE_MOCK_CONNECTED:
            break;

        case APP_BT_AUDIO_EVENT_HFP_SCO_CONNECTED:
            app_bt_coex_adapter_updata_bt_state_handle(addr, BT_COEX_EVENT_SCO_AUDIO_CHANGE, true);
            break;

        case APP_BT_AUDIO_EVENT_HFP_SERVICE_DISCONNECTED:
            break;

        case APP_BT_AUDIO_EVENT_HFP_SCO_DISCONNECTED:
            app_bt_coex_adapter_updata_bt_state_handle(addr, BT_COEX_EVENT_SCO_AUDIO_CHANGE, false);
            break;

        case APP_BT_AUDIO_EVENT_HFP_CCWA_IND:
        case APP_BT_AUDIO_EVENT_HFP_RING_IND:
        case APP_BT_AUDIO_EVENT_HFP_CLCC_IND:
            break;

        case APP_BT_AUDIO_EVENT_HFP_CALLSETUP_IND:
        case APP_BT_AUDIO_EVENT_HFP_CALLSETUP_MOCK:
            if (curr_device->hfchan_callSetup == data)
            {
                break;
            }
            if (curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN || curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_OUT)
            {
                app_bt_coex_adapter_updata_bt_state_handle(addr, BT_COEX_EVENT_HFP_CALL_CHANGE, true);
            }
            else if (curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_NONE)
            {
                if(curr_device->hfchan_call == BT_HFP_CALL_NONE)
                {
                    app_bt_coex_adapter_updata_bt_state_handle(addr, BT_COEX_EVENT_HFP_CALL_CHANGE, false);
                }
            }
            break;

        case APP_BT_AUDIO_EVENT_HFP_CALL_IND:
        case APP_BT_AUDIO_EVENT_HFP_CALL_MOCK:
            if (curr_device->hfchan_call == data)
            {
                break;
            }
            if (curr_device->hfchan_call == BT_HFP_CALL_ACTIVE)
            {
                app_bt_coex_adapter_updata_bt_state_handle(addr, BT_COEX_EVENT_HFP_CALL_CHANGE, true);
            }
            else
            {
                app_bt_coex_adapter_updata_bt_state_handle(addr, BT_COEX_EVENT_HFP_CALL_CHANGE, false);
            }
            break;

        case APP_BT_AUDIO_EVENT_HFP_CALLHELD_IND:
        case APP_BT_AUDIO_EVENT_HFP_CALLHOLD_MOCK:
        case APP_BT_AUDIO_EVENT_ROUTE_CALL_TO_LE:
        case APP_BT_AUDIO_EVENT_HUNGUP_ACTIVE_CALL:
        case APP_BT_AUDIO_EVENT_HUNGUP_INCOMING_CALL:
        case APP_BT_AUDIO_HOLD_SWICTH_BACKGROUND:
        case APP_BT_AUDIO_BG_TO_FG_COMPLETE:
        case APP_BT_AUDIO_EVENT_ACL_CONNECTED:
        case APP_BT_AUDIO_EVENT_ACL_DISC:
        case APP_BT_AUDIO_EVENT_AUTHENTICATED:
        default:
            break;
    }
}

void app_bt_coex_adapter_page_state_handler(uint8_t is_page)
{
    TRACE(0,"%s is_page:%x",__func__,is_page);
    bt_link_state_mgr_t *p_link_mgr = app_bt_coex_adapter_get_link_state_mgr();
    bool need_request_fdd = false;

    if (p_link_mgr->page_state != is_page)
    {
        p_link_mgr->page_state = is_page;
        need_request_fdd = true;
    }

    if (need_request_fdd)
    {
        wifi_bt_coex_ts_request(BT_COEX_EVENT_PAGE_STATE_CHANGE, is_page, false);
    }
}

void app_bt_coex_adapter_init(void)
{
    app_bt_register_coex_sink_global_event_handle(app_bt_coex_adapter_global_handle);
    app_bt_register_coex_audio_sink_event_handler(app_bt_coex_adapter_audio_event_handler);
    app_bt_coex_register_page_event_handle(app_bt_coex_adapter_page_state_handler);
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
void app_bt_coex_adapter_get_sink_status(uint8_t *data)
{
    bt_link_state_mgr_t *p_link_mgr = app_bt_coex_adapter_get_link_state_mgr();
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
    if (p_link_mgr->tws_link_state)
    {
        temp++;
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

    if (p_link_mgr->tws_active_mode)
    {
        data_temp |= 0x10;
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

/*
* bit 0: BT_COEX_EVENT_IBRT_CONNECTED
* bit 1-7:reserve
*/
void app_bt_coex_adapter_get_ibrt_status(uint8_t *data)
{
    bt_link_state_mgr_t *p_link_mgr = app_bt_coex_adapter_get_link_state_mgr();
    uint8_t index = 0;
    uint8_t temp = 0;

    for (index = 0; index < BT_DEVICE_NUM; index++)
    {
        if (p_link_mgr->mobile_link_state[index].ibrt_link_state)
        {
            temp++;
        }
    }

    *data = temp;
}

/*
* bit 0: BT PAGE STATE 1/ON 0/OFF
* bit 1-7:reserve
*/
void app_bt_coex_adapter_get_page_state(uint8_t *data)
{
    bt_link_state_mgr_t *p_link_mgr = app_bt_coex_adapter_get_link_state_mgr();

    *data = p_link_mgr->page_state;
}
#endif
#endif