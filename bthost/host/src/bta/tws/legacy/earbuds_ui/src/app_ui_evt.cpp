/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include <stdio.h>
#include <stdlib.h>
#include "bluetooth_bt_api.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "bthost_logger.h"

typedef struct {
    app_ui_evt_t ev;
    const char* name;
} app_ui_event_string;

#define EVENT(prefix, suffix) \
    { (app_ui_evt_t) prefix##_##suffix, #suffix }

static const app_ui_event_string event_string_mapping[] = {
    /**********Device State Events**********/
    EVENT(APP_UI_EV, NONE),
    EVENT(APP_UI_EV, CASE_OPEN),
    EVENT(APP_UI_EV, CASE_CLOSE),
    EVENT(APP_UI_EV, DOCK),
    EVENT(APP_UI_EV, UNDOCK),
    EVENT(APP_UI_EV, WEAR_UP),
    EVENT(APP_UI_EV, WEAR_DOWN),

    /**********Peer Device State Events**********/
    EVENT(APP_UI_EV, PEER_EV_NONE),
    EVENT(APP_UI_EV, PEER_CASE_OPEN),
    EVENT(APP_UI_EV, PEER_CASE_CLOSE),
    EVENT(APP_UI_EV, PEER_DOCK),
    EVENT(APP_UI_EV, PEER_UNDOCK),
    EVENT(APP_UI_EV, PEER_WEAR_UP),
    EVENT(APP_UI_EV, PEER_WEAR_DOWN),

    /**********TWS Connection Events**********/
    EVENT(APP_UI_EV, TW_CONNECTED),
    EVENT(APP_UI_EV, TW_DISCONNECTED),
    EVENT(APP_UI_EV, TW_CONNECTING),
    EVENT(APP_UI_EV, TW_CONNECTING_FAILURE),
    EVENT(APP_UI_EV, BESAUD_CONNECTED),

    /**********TWS Pairing Events**********/
    EVENT(APP_UI_EV, TWS_PAIRING_COMPLETE),
    EVENT(APP_UI_EV, TW_CANCEL_PAGE),

    /**********Mobile Device Connection and Encryption Events**********/
    EVENT(APP_UI_EV, MOBILE_CONNECTED),
    EVENT(APP_UI_EV, MOBILE_DISCONNECTED),
    EVENT(APP_UI_EV, MOBILE_CONNECTING),
    EVENT(APP_UI_EV, MOBILE_CONNECTING_FAILURE),
    EVENT(APP_UI_EV, MOBILE_SIMPLE_PIARING_COMPLETE),
    EVENT(APP_UI_EV, MOBILE_AUTH_COMPLETE),
    EVENT(APP_UI_EV, MOBILE_RUN_COMPLETE),
    EVENT(APP_UI_EV, MOBILE_CANCEL),
    EVENT(APP_UI_EV, MOBILE_ACL_CONNECTED),

    /**********reload complete Events**********/
    EVENT(APP_UI_EV, PEER_RELOAD_COMPLETE),

    /**********IBRT Connection Events**********/
    EVENT(APP_UI_EV, IBRT_CONNECTING_FAILURE),
    EVENT(APP_UI_EV, IBRT_CONNECTED),
    EVENT(APP_UI_EV, IBRT_DISCONNECTED),
    EVENT(APP_UI_EV, IBRT_ACL_CONNECTED),

    /**********Deletion Related Events**********/
    EVENT(APP_UI_EV, DESTROY_DEVICE_SUCCESS),
    EVENT(APP_UI_EV, DELETE_RECORD_SUCCESS),

    /**********Role Switch Events**********/
    EVENT(APP_UI_EV, ROLE_SWITCH_COMPLETE),
    EVENT(APP_UI_EV, ROLE_STATUS_CHANGED),


    /**********Information Exchange Events**********/
    EVENT(APP_UI_EV, EXCHANG_INFO_COMPLETE),
    EVENT(APP_UI_EV, EXCHANG_INFO_FAIL),
    EVENT(APP_UI_EV, EXCHANGE_INFO_RESTART),

    /**********Ignore Events**********/
    EVENT(APP_UI_EV, TWS_FSM_IGNORE),
    EVENT(APP_UI_EV, UI_IGNORE),
    EVENT(APP_UI_EV, NO_USED_PARAM_IGNORE),

    /**********Active Events**********/
    EVENT(APP_UI_EV, TWS_CONNECT_SIG),
    EVENT(APP_UI_EV, AUTO_CONNECT_SIG),
    EVENT(APP_UI_EV, PEER_AUTO_CONNECT_SIG),
    EVENT(APP_UI_EV, TWS_PAIRING),
    EVENT(APP_UI_EV, DELETE_RECORD),
    EVENT(APP_UI_EV, FREE_MAN_MODE),
    EVENT(APP_UI_EV, MOBILE_RECONNECT),
    EVENT(APP_UI_EV, PHONE_CONNECT),
    EVENT(APP_UI_EV, TWS_RECONNECT),
    EVENT(APP_UI_EV, PEER_MOBILE_RECONNECT),
    EVENT(APP_UI_EV, USER_SWITCH2MASTER),
    EVENT(APP_UI_EV, USER_SWITCH2SLAVE),
    EVENT(APP_UI_EV, KEEP_ONLY_MOB_LINK),
    EVENT(APP_UI_EV, ALL_DISCONNECT_SIG),
    EVENT(APP_UI_EV, ALL_BT_DISCONNECT_SIG),
    EVENT(APP_UI_EV, SYS_SHUTDOWN),
    EVENT(APP_UI_EV, EXIT_EARBUD_MODE),
    EVENT(APP_UI_EV, DESTROY_DEVICE),
/**********LE Audio Related Events**********/
#if BLE_AUDIO_ENABLED
    /****** LE conn*********/
    EVENT(APP_UI_EV, LE_MOB_CONNECTED),
    EVENT(APP_UI_EV, LE_MOB_DISCONNECTED),
    /****** LE encrypt*********/
    EVENT(APP_UI_EV, LE_MOB_ENCRYPT_FAILURE),
    EVENT(APP_UI_EV, LE_MOB_ENCRYPT),
    EVENT(APP_UI_EV, LE_MOB_AUD_ATTR_BOND),
    EVENT(APP_UI_EV, SMP_IA_EXCHED),
#endif
};


static int compare(const void* x, const void* y)
{
    return (((app_ui_event_string*)x)->ev - ((app_ui_event_string*)y)->ev);
}

const char* app_ui_event_to_string(app_ui_evt_t type)
{
    app_ui_event_string key = {type, NULL};
    app_ui_event_string* ev = (app_ui_event_string*)bsearch(
        &key, event_string_mapping,
        sizeof(event_string_mapping) / sizeof(app_ui_event_string),
        sizeof(app_ui_event_string), compare);

    if (ev) {
        return ev->name;
    } else {
        LOG_D("err evt type:0x%x", type);
        return "Unknow CMD";
    }
}

// TODO:: move to budevent
const char* app_ui_box_state_to_string(bud_box_state box_state)
{
    switch (box_state) {
        case IBRT_BOX_UNKNOWN:
            return "BOX_UNKNOWN";
        case IBRT_IN_BOX_CLOSED:
            return "IN_BOX_CLOSED";
        case IBRT_IN_BOX_OPEN:
            return "IN_BOX_OPEN";
        case IBRT_OUT_BOX:
            return "OUT_BOX";
        case IBRT_OUT_BOX_WEARED:
            return "OUT_BOX_WEARED";
        default:
            LOG_D("convert box state to str error = 0x%x", box_state);
            return "UNKNOWN_STATE";
    }

    return NULL;
}

bool app_ui_is_user_action_event(app_ui_evt_t evt)
{
    if ((APP_UI_EV_TWS_FSM_IGNORE == evt) || (APP_UI_EV_UI_IGNORE == evt)) {
        return false;
    }

    if ((evt & IBRT_MGR_BOX_EVT_MASK) == IBRT_MGR_BOX_EVT_MASK) {
        return true;
    } else if ((evt & IBRT_MGR_PEER_BOX_EVT_MASK) == IBRT_MGR_PEER_BOX_EVT_MASK) {
        return true;
    } else if ((evt & IBRT_MGR_IBRT_ACTION) == IBRT_MGR_IBRT_ACTION) {
        return true;
    } else {
        return false;
    }
}

bool app_ui_is_peer_box_event(app_ui_evt_t evt)
{
    if ((evt & IBRT_MGR_PEER_BOX_EVT_MASK) == IBRT_MGR_PEER_BOX_EVT_MASK) {
        return true;
    }

    return false;
}

bool app_ui_is_peer_event(app_ui_evt_t evt)
{
    if ((evt & IBRT_MGR_PEER_BOX_EVT_MASK) == IBRT_MGR_PEER_BOX_EVT_MASK) {
        return true;
    }

    if ((evt == APP_UI_EV_PEER_MOBILE_RECONNECT)) {
        return true;
    }

    if (evt == APP_UI_EV_PEER_AUTO_CONNECT_SIG) {
        return true;
    }

    return false;
}

bool app_ui_is_box_event(app_ui_evt_t evt)
{
    if ((evt & IBRT_MGR_PEER_BOX_EVT_MASK) == IBRT_MGR_PEER_BOX_EVT_MASK) {
        return true;
    }

    if ((evt & IBRT_MGR_BOX_EVT_MASK) == IBRT_MGR_BOX_EVT_MASK) {
        return true;
    }

    return false;
}

bool app_ui_is_high_priority_event(app_ui_evt_t event)
{
    switch (event) {
        case APP_UI_EV_CASE_CLOSE:
        case APP_UI_EV_TWS_PAIRING:
        case APP_UI_EV_FREE_MAN_MODE:
        case APP_UI_EV_DESTROY_DEVICE:
        case APP_UI_EV_DELETE_RECORD:
        case APP_UI_EV_KEEP_ONLY_MOB_LINK:
        case APP_UI_EV_ALL_DISCONNECT_SIG:
        case APP_UI_EV_ALL_BT_DISCONNECT_SIG:
        case APP_UI_EV_SYS_SHUTDOWN:
        case APP_UI_EV_EXIT_EARBUD_MODE:
        case APP_UI_EV_USER_SWITCH2MASTER:
        case APP_UI_EV_USER_SWITCH2SLAVE:
            return true;
        default:;
    }
    return false;
}


app_ui_evt_group_type_t app_ui_get_event_group_type(app_ui_evt_t evt)
{
    switch (evt)
    {
        case APP_UI_EV_CASE_OPEN:
        case APP_UI_EV_CASE_CLOSE:
            return EVT_OPEN_CLOSE_GROUP;
        case APP_UI_EV_DOCK:
        case APP_UI_EV_UNDOCK:
            return EVT_OUT_IN_GROUP;
        case APP_UI_EV_WEAR_UP:
        case APP_UI_EV_WEAR_DOWN:
            return EVT_UP_DOWN_GROUP;
        default:
            return EVT_GROUP_MAX;
    }
}

bool app_ui_is_event_group(app_ui_evt_t event_a, app_ui_evt_t event_b)
{
    if (event_a != event_b)
    {
        app_ui_evt_group_type_t group_a = app_ui_get_event_group_type(event_a);
        app_ui_evt_group_type_t group_b = app_ui_get_event_group_type(event_b);

        if ((group_a != EVT_GROUP_MAX) && (group_a == group_b))
        {
            return true;
        }
    }
    return false;
}


/*
 * This function should not in this file.
 */
const char* app_ui_req_type_to_string(ibrt_ui_req_info_type_t type)
{
    switch (type) {
        case REQ_NONE:
            return "REQ_NONE";
        case REQ_LOCAL_RUN:
            return "REQ_LOCAL_RUN";
        case REQ_WAIT_DECISION:
            return "REQ_WAIT_DECISION";
        case NOTIFY_LINK_IDLE:
            return "NOTIFY_LINK_IDLE";
        case NOTIFY_PEER_EVENT_COMPLETE:
            return "NOTIFY_PEER_EVENT_COMPLETE";
        case RSP_LOCAL_RUN:
            return "RSP_LOCAL_RUN";
        case RSP_PEER_RUN:
            return "RSP_PEER_RUN";
        case RSP_RESTART:
            return "RSP_RESTART";
        default:
            LOG_D("error req type=%d", type);
            break;
    }

    return "Unknown_Type";
}

app_ui_evt_t app_ui_local_evt_convert_to_peer_evt(app_ui_evt_t evt)
{
    if ((evt & IBRT_MGR_BOX_EVT_MASK) == IBRT_MGR_BOX_EVT_MASK)
    {
        uint16_t offset = evt - IBRT_MGR_BOX_EVT_MASK;
        return (app_ui_evt_t)(IBRT_MGR_PEER_BOX_EVT_MASK + offset);
    }

    if (evt == APP_UI_EV_MOBILE_RECONNECT)
    {
        return APP_UI_EV_PEER_MOBILE_RECONNECT;
    }

    if (evt == APP_UI_EV_AUTO_CONNECT_SIG)
    {
        return APP_UI_EV_PEER_AUTO_CONNECT_SIG;
    }

    return APP_UI_EV_NONE;
}

app_ui_evt_t app_ui_peer_evt_convert_to_local_evt(app_ui_evt_t evt)
{
    if ((evt & IBRT_MGR_PEER_BOX_EVT_MASK) == IBRT_MGR_PEER_BOX_EVT_MASK)
    {
        uint16_t offset = evt - IBRT_MGR_PEER_BOX_EVT_MASK;
        return (app_ui_evt_t)(IBRT_MGR_BOX_EVT_MASK + offset);
    }

    if (evt == APP_UI_EV_PEER_MOBILE_RECONNECT)
    {
        return APP_UI_EV_MOBILE_RECONNECT;
    }

    if (evt == APP_UI_EV_PEER_AUTO_CONNECT_SIG)
    {
        return APP_UI_EV_AUTO_CONNECT_SIG;
    }

    return APP_UI_EV_NONE;
}
