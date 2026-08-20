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
#include "cmsis_os.h"
#include "hal_timer.h"
#include "bluetooth_bt_api.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_queues.h"
#include "app_ui_event_handler.h"
#include "app_ui_bt_device.h"
#include "app_ui_le_device.h"
#include "app_ui_evt_thread.h"
#include "app_ui_entry.h"
#include "bthost_logger.h"
#include "app_ui_mobile_cache_event.h"
#include "app_ui_devices_mgr.h"

#if BLE_AUDIO_ENABLED
#include "bluetooth_ble_api.h"
#include "bt_svc_lea_api.h"
#endif

typedef struct
{
    app_ui_evt_t evt;
    app_ui_evt_t extra_evt;
    uint8_t link_id;
} app_ui_next_event_t;

static app_ui_evt_t app_ibrt_mgr_map_tws_pairing_evt(ibrt_conn_event_packet *pairing_pkt)
{
    ibrt_conn_pairing_state tws_pairing_state = pairing_pkt->tws_pairing_state.pairing_state;

    switch(tws_pairing_state)
    {
        case IBRT_CONN_PAIRING_IN_PROGRESS:
            return APP_UI_EV_TW_CONNECTING;
        case IBRT_CONN_PAIRING_COMPLETE:
            return APP_UI_EV_TWS_PAIRING_COMPLETE;
        case IBRT_CONN_PAIRING_TIMEOUT:
            return APP_UI_EV_TW_CONNECTING_FAILURE;
        default:
            break;
    }

    return APP_UI_EV_UI_IGNORE;
}

static app_ui_evt_t app_ibrt_mgr_map_tws_connection_evt(ibrt_conn_event_packet *tws_pkt)
{
    ibrt_conn_acl_state tws_acl_state = tws_pkt->tws_conn_state.state.acl_state;

    switch(tws_acl_state)
    {
        case IBRT_CONN_ACL_DISCONNECTED:
            return APP_UI_EV_TW_DISCONNECTED;
        case IBRT_CONN_ACL_CONNECTING:
            return APP_UI_EV_TW_CONNECTING;
        case IBRT_CONN_ACL_CONNECTING_FAILURE:
            return APP_UI_EV_TW_CONNECTING_FAILURE;
        case IBRT_CONN_ACL_CONNECTED:
            return APP_UI_EV_TW_CONNECTED;
        case IBRT_CONN_ACL_PROFILES_CONNECTED:
            return APP_UI_EV_BESAUD_CONNECTED;
        default:
            break;
    }

    return APP_UI_EV_UI_IGNORE;
}

static app_ui_evt_t app_ibrt_mgr_map_mobile_connection_evt(ibrt_conn_event_packet *host_pkt)
{
    ibrt_conn_acl_state mobile_acl_state = host_pkt->mobile_conn_state.state.acl_state;

    switch(mobile_acl_state)
    {
        case IBRT_CONN_ACL_CONNECTING_CANCELED:
            return APP_UI_EV_NO_USED_PARAM_IGNORE;
        case IBRT_CONN_ACL_DISCONNECTED:
            return APP_UI_EV_MOBILE_DISCONNECTED;
        case IBRT_CONN_ACL_CONNECTING:
            return APP_UI_EV_MOBILE_CONNECTING;
        case IBRT_CONN_ACL_CONNECTING_FAILURE:
            return APP_UI_EV_MOBILE_CONNECTING_FAILURE;
        case IBRT_CONN_ACL_CONNECTED:
            return APP_UI_EV_MOBILE_CONNECTED;
        case IBRT_CONN_ACL_RAW_CONNECTED:
            return APP_UI_EV_MOBILE_ACL_CONNECTED;
        case IBRT_CONN_ACL_AUTH_COMPLETE:
            return APP_UI_EV_MOBILE_AUTH_COMPLETE;
        case IBRT_CONN_ACL_SIMPLE_PIARING_COMPLETE:
            return APP_UI_EV_MOBILE_SIMPLE_PIARING_COMPLETE;
        default:
            break;
    }

    return APP_UI_EV_UI_IGNORE;
}

static app_ui_evt_t app_ibrt_mgr_map_ibrt_connection_evt(ibrt_conn_event_packet *host_pkt)
{
    ibrt_conn_ibrt_connection_state ibrt_state = host_pkt->ibrt_conn_state.state;

    switch(ibrt_state.ibrt_state)
    {
        case IBRT_CONN_IBRT_DISCONNECTED:
            return APP_UI_EV_IBRT_DISCONNECTED;
        case IBRT_CONN_IBRT_CONNECTED:
            return APP_UI_EV_IBRT_CONNECTED;
        case IBRT_CONN_IBRT_ACL_CONNECTED:
            return APP_UI_EV_IBRT_ACL_CONNECTED;
        default:
            break;
    }

    return APP_UI_EV_UI_IGNORE;
}

static app_ui_evt_t app_ibrt_mgr_map_role_switch_evt(ibrt_conn_event_packet *rs_pkt)
{
    switch(rs_pkt->role_change_state.role_state)
    {
        case IBRT_CONN_ROLE_CHANGE_COMPLETE:
        case IBRT_CONN_ROLE_SWAP_INITIATED:
        case IBRT_CONN_ROLE_SWAP_DISALLOW:
            return APP_UI_EV_ROLE_STATUS_CHANGED;
        case IBRT_CONN_ROLE_SWAP_LE_DONE:
        case IBRT_CONN_ROLE_SWAP_COMPLETE:
            return APP_UI_EV_ROLE_SWITCH_COMPLETE;
        default:
            break;
    }

    return APP_UI_EV_UI_IGNORE;
}

static app_ui_evt_t app_ibrt_mgr_map_exchange_info_evt(app_ui_evt_pkt *ibrt_evt_pkt)
{
    app_ui_link_info_pkt *ibrt_mgr_info_pkt = &ibrt_evt_pkt->ibrt_link_info;

    switch (ibrt_mgr_info_pkt->status)
    {
        case EXCHANGE_INFO_SUCCESS:
            return APP_UI_EV_EXCHANG_INFO_COMPLETE;
        case EXCHANGE_INFO_FAILED:
            return APP_UI_EV_EXCHANG_INFO_FAIL;
        case EXCHANGE_INFO_TIMEOUT:
            return APP_UI_EV_EXCHANG_INFO_FAIL;
        case EXCHANGE_INFO_RESTART:
            return APP_UI_EV_EXCHANGE_INFO_RESTART;
        default:
            RUNTIME_ASSERT(0, "unknown exchange info event");
            return APP_UI_EV_NONE;
    }
}

static app_ui_evt_t app_ibrt_mgr_map_ibrt_core_event(ibrt_conn_event_type event_type,ibrt_conn_event_packet* ev_pkt)
{
    switch(event_type)
    {
        case IBRT_CONN_EVENT_AVRCP_STATE:
        case IBRT_CONN_EVENT_A2DP_STATE:
        case IBRT_CONN_EVENT_HFP_STATE:
        case IBRT_CONN_EVENT_GLOBAL_STATE:
        case IBRT_CONN_EVENT_ACCESS_MODE:
        case IBRT_CONN_EVENT_SCO_CONNECTION_STATE:
            return APP_UI_EV_NO_USED_PARAM_IGNORE;
        case IBRT_CONN_EVENT_TW_PAIRING_STATE:
            return app_ibrt_mgr_map_tws_pairing_evt(ev_pkt);
        case IBRT_CONN_EVENT_TW_CONNECTION_STATE:
            return app_ibrt_mgr_map_tws_connection_evt(ev_pkt);
        case IBRT_CONN_EVENT_TW_ROLE_CHANGE_STATE:
            return app_ibrt_mgr_map_role_switch_evt(ev_pkt);
        case IBRT_CONN_EVENT_HOST_PAIRING_STATE:
            return APP_UI_EV_UI_IGNORE;
        case IBRT_CONN_EVENT_MOBILE_CONNECTION_STATE:
            return app_ibrt_mgr_map_mobile_connection_evt(ev_pkt);
        case IBRT_CONN_EVENT_IBRT_CONNECTION_STATE:
            return app_ibrt_mgr_map_ibrt_connection_evt(ev_pkt);
#if BLE_AUDIO_ENABLED
         case IBRT_CONN_EVENT_SMP_IA_EXCH_CMP:
            return APP_UI_EV_SMP_IA_EXCHED;
#endif
        default:
            return APP_UI_EV_UI_IGNORE;
    }
}

static app_ui_evt_t app_ibrt_mgr_map_ibrt_mgr_event(app_ui_event_type event_type,app_ui_evt_pkt* ev_pkt)
{
    switch(event_type)
    {
        case APP_UI_EVENT_BOX_STATE:
            return ev_pkt->box_state.box_evt;
        case APP_UI_EVENT_EXCHANGE_LINK_INFO:
            return app_ibrt_mgr_map_exchange_info_evt(ev_pkt);
        case APP_UI_EVENT_OPERATION_STATE:
            return (app_ui_evt_t)ev_pkt->ibrt_event.ibrt_evt;
        case APP_UI_MOBILE_SM_RUN_COMPLETE:
            return APP_UI_EV_MOBILE_RUN_COMPLETE;
        default:
            return APP_UI_EV_UI_IGNORE;
    }
}

app_ui_evt_t app_ui_map_event(ibrt_conn_evt_header* ev_pkt)
{
    if((ev_pkt->type & IBRT_CONN_EVENT_FIRST) == IBRT_CONN_EVENT_FIRST)
    {
        return app_ibrt_mgr_map_ibrt_core_event(ev_pkt->type,(ibrt_conn_event_packet*)ev_pkt);
    }

    if((ev_pkt->type & APP_UI_EVENT_FIRST) == APP_UI_EVENT_FIRST)
    {
        return app_ibrt_mgr_map_ibrt_mgr_event((app_ui_event_type)ev_pkt->type,(app_ui_evt_pkt*)ev_pkt);
    }

    return APP_UI_EV_UI_IGNORE;
}

static app_ui_next_event_t ready_next_event;

void static app_ui_mgr_reset_ready_evt(app_ui_next_event_t *ready_evt)
{
    ready_evt->evt = APP_UI_EV_NONE;
    ready_evt->extra_evt = APP_UI_EV_NONE;
    ready_evt->link_id = MOBILE_LINK_ID_INVALID;
}

void app_ui_evt_set_next_event(app_ui_evt_t evt,app_ui_evt_t extra_evt,uint8_t link_id)
{
    ready_next_event.evt = evt;
    ready_next_event.extra_evt = extra_evt;
    ready_next_event.link_id = link_id;
}

static bool app_ui_mgr_has_next_event(app_ui_next_event_t *next_event)
{
    next_event->evt = ready_next_event.evt;
    next_event->extra_evt = ready_next_event.extra_evt;
    next_event->link_id = ready_next_event.link_id;

    app_ui_mgr_reset_ready_evt(&ready_next_event);

    if (next_event->evt != APP_UI_EV_NONE) {
        return true;
    }

    return false;
}

void app_ui_bt_event_handler(ibrt_conn_evt_header *pkt)
{
    uint8_t loop_count = 0;
    app_ui_next_event_t next_evt = {APP_UI_EV_NONE, APP_UI_EV_NONE, MOBILE_LINK_ID_INVALID};

    app_ui_handle_event(pkt);

    while (app_ui_mgr_has_next_event(&next_evt)) {
        ++loop_count;
        LOG_D("EVT-LOOP:start loop evt:%s,%d", app_ui_event_to_string(next_evt.evt), loop_count);
        app_ui_super_state_machine_on_event(next_evt.evt, next_evt.extra_evt, next_evt.link_id);
        app_ui_mgr_reset_ready_evt(&next_evt);
    }

    app_ui_mobile_handle_cache_event();
#if BLE_AUDIO_ENABLED
    /* UI Event run complete,trigger ble audio device state machine */
    app_ui_handle_le_device_cache_event();
#endif
}

void app_ui_le_audio_event_handler(void *event)
{
#if BLE_AUDIO_ENABLED
    app_ui_handle_le_event(event);

    app_ui_handle_le_device_cache_event();
#endif
}


void app_ui_event_handler_init()
{
    app_ui_mgr_reset_ready_evt(&ready_next_event);
    app_ui_register_bt_event_handler(app_dev_mgr_bt_event_handler);
#if BLE_AUDIO_ENABLED
    bts_lea_register_ui_cb(app_ui_notify_le_core_event);
    app_ui_register_le_event_handler(app_dev_mgr_le_audio_event_handler);
#endif
}

#if BLE_AUDIO_ENABLED
app_ui_evt_t app_ui_map_le_device_conn_event(void *evt)
{
    AOB_EVENT_MOB_STATE_T *pkt = (AOB_EVENT_MOB_STATE_T *)evt;
    switch (pkt->evt_type)
    {
        case BLE_MOB_CONNECTED:
            return APP_UI_EV_LE_MOB_CONNECTED;
        case BLE_MOB_BOND_SUCCESS:
            return APP_UI_EV_LE_MOB_ENCRYPT;
        case BLE_MOB_BOND_FAIL:
            return APP_UI_EV_LE_MOB_ENCRYPT_FAILURE;
        case BLE_MOB_ENCRYPT:
            return APP_UI_EV_LE_MOB_ENCRYPT;
        case BLE_MOB_AUD_ATTR_BOND:
            return APP_UI_EV_LE_MOB_AUD_ATTR_BOND;
        case BLE_MOB_DISCONNECTED:
            return APP_UI_EV_LE_MOB_DISCONNECTED;
        default:
            LOG_D("warning in %s! please check event type=%d", __func__, pkt->evt_type);
            break;
    }
    return APP_UI_EV_NONE;
}

app_ui_evt_t app_ui_map_le_event(void *evt)
{
    AOB_EVENT_HEADER_T *pkt = (AOB_EVENT_HEADER_T *)evt;
    switch (pkt->type)
    {
        case AOB_EVENT_SIRK_REFRESHED:
        case AOB_EVENT_ADV_STATE:
        case AOB_EVENT_STREAM_STATUS_CHANGED:
        case AOB_EVENT_MCP_MCC_CHAR_VALUE:
        case AOB_EVENT_CALL_STATE_CHANGE:
            return APP_UI_EV_NO_USED_PARAM_IGNORE;
        case AOB_EVENT_TW_CONNECTION_STATE:
            return APP_UI_EV_UI_IGNORE;
        case AOB_EVENT_MOB_CONNECTION_STATE:
            return app_ui_map_le_device_conn_event(pkt);
        case AOB_EVENT_VOL_CHANGED:
            return APP_UI_EV_UI_IGNORE;
        case AOB_EVENT_VOCS_OFFSET_CHANGED:
            return APP_UI_EV_UI_IGNORE;
        case AOB_EVENT_VOCS_BOND_DATA_CHANGED:
            return APP_UI_EV_UI_IGNORE;
        case AOB_EVENT_MEDIA_TRACK_CHANGED:
            return APP_UI_EV_UI_IGNORE;
        case AOB_EVENT_MIC_STATE:
            return APP_UI_EV_UI_IGNORE;
        case AOB_EVENT_CALL_SRV_SIG_STRENGTH_VALUE_IND:
        case AOB_EVENT_CALL_STATUS_FLAGS_IND:
        case AOB_EVENT_CALL_CCP_OPT_SUPPORTED_OPCODE_IND:
        case AOB_EVENT_CALL_TERMINATE_REASON_IND:
        case AOB_EVENT_CALL_INCOMING_NUM_INF_IND:
        case AOB_EVENT_CALL_SVC_CHANGED_IND:
        case AOB_EVENT_CALL_ACTION_RESULT_IND:
        case AOB_EVENT_ISO_LINK_QUALITY_IND:
        case AOB_EVENT_PACS_CCCD_WRITTEN_IND:
            return APP_UI_EV_UI_IGNORE;
        case AOB_EVENT_BIS_SINK_STATUS_IND:
        case AOB_EVENT_BIS_SINK_ENABLE_IND:
        case AOB_EVENT_BIS_SINK_DISABLE_IND:
        case AOB_EVENT_BIS_SINK_STREAM_START_IND:
        case AOB_EVENT_BIS_SINK_STREAM_STOP_IND:
        case AOB_EVENT_BIS_DELEGE_SOURCE_ADD_IND:
        case AOB_EVENT_BIS_DELEGE_SOURCE_RM_IND:
            return APP_UI_EV_UI_IGNORE;
        default:
            LOG_D("warning in %s! ignore this event type=%d", __func__, pkt->type);
            break;
    }

    return APP_UI_EV_UI_IGNORE;
}

#endif /* BLE_AUDIO_ENABLED */
