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

#include "bluetooth_bt_api.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_queues.h"

#include "bthost_logger.h"
#include "app_ui_le_device.h"

#if BLE_AUDIO_ENABLED
#include "bluetooth_ble_api.h"
#include "bts_tws_types.h"
#include "app_ui_api.h"
#include "bt_svc_lea_gap.h"
#include "ble_audio_core_api.h"

const char *le_device_state_to_string(LE_DEVICE_SM_STATE_E state)
{
    switch (state)
    {
    case LE_DISCONNECTED:
        return "LE_DISCONNECTED";
    case LE_CONNECTED:
        return "LE_CONNECTED";
    case LE_DISCONNECTING:
        return "LE_DISCONNECTING";
    default:
        LOG_D("MOBLE-SM: unknown event, please check");
    }
    return "LE_UNKNOWN_EVENT";
}

static inline void STATE_TRANSITION(le_device_sm *me, LE_DEVICE_SM_STATE_E state)
{
    LOG_I("MOBLE-SM STATE(%d/%d) state trans %s -> %s", me->id, me->conidx,
          le_device_state_to_string(me->state), le_device_state_to_string(state));
    me->state = state;
}

static inline void le_device_sm_run_complete(le_device_sm *me)
{
    if (me->active_evt != APP_UI_EV_NONE)
    {
        LOG_I("[MOBLE-SM(%d/%d)] %s(0x%x) run complete, latest evt is %s", me->id, me->conidx,
            app_ui_event_to_string(me->active_evt),me->active_evt,
            app_ui_event_to_string(me->latest_evt));
        me->run_complete = true;
    }
    else
    {
        LOG_I("[MOBLE-SM(%d/%d)] active evt %s(0x%x) invalid, latest evt is %s", me->id, me->conidx,
                    app_ui_event_to_string(me->active_evt),me->active_evt,
                    app_ui_event_to_string(me->latest_evt));
    }
}

static bool le_device_sm_disconnected_state_on_evt(le_device_sm *me, uint32_t event, uint32_t param0, uint32_t param1)
{
    app_ui_evt_t evt = (app_ui_evt_t)event;
    LOG_I("[MOBLE-SM(%d/%d)] DISCONNECT state on %s [current running %s]", me->id, me->conidx,
          app_ui_event_to_string(evt),
          app_ui_event_to_string(me->active_evt));

    switch (evt)
    {
        case APP_UI_EV_LE_MOB_CONNECTED:
            STATE_TRANSITION(me, LE_CONNECTED);
            break;
        case APP_UI_EV_FREE_MAN_MODE:
            bes_ble_aob_csip_if_use_temporary_sirk();
            le_device_sm_run_complete(me);
            break;
        default:
            le_device_sm_run_complete(me);
            break;
    }
    return true;
}

static bool le_device_sm_connected_state_on_evt(le_device_sm *me, uint32_t event, uint32_t param0, uint32_t param1)
{
    app_ui_evt_t evt = (app_ui_evt_t)event;
    LOG_I("[MOBLE-SM(%d/%d)] CONNECT state on %s [current running %s]", me->id, me->conidx,
          app_ui_event_to_string(evt),
          app_ui_event_to_string(me->active_evt));
    switch (evt)
    {
        case APP_UI_EV_CASE_CLOSE:
        case APP_UI_EV_ALL_DISCONNECT_SIG:
        case APP_UI_EV_SYS_SHUTDOWN:
        case APP_UI_EV_FREE_MAN_MODE:
        case APP_UI_EV_EXIT_EARBUD_MODE:
            ble_audio_mobile_req_disconnect((ble_bdaddr_t *)&me->address);
            STATE_TRANSITION(me, LE_DISCONNECTING);
            break;
        case APP_UI_EV_TWS_PAIRING:
            le_device_sm_run_complete(me);
            break;
        case APP_UI_EV_LE_MOB_ENCRYPT:
            me->bond_success = true;
            break;
        case APP_UI_EV_LE_MOB_ENCRYPT_FAILURE:
            me->bond_success = false;
            break;
        case APP_UI_EV_LE_MOB_AUD_ATTR_BOND:
            me->using_ble_audio = true;
            LOG_D("[MOBLE-SM(%d/%d)] this ble use bleaudio", me->id, me->conidx);
            break;
        case APP_UI_EV_LE_MOB_DISCONNECTED:
        {
            LOG_I("[MOBLE-SM(%d/%d)] disc reason = 0x%x, bond status = %d", me->id, me->conidx,param0,me->bond_success);
            STATE_TRANSITION(me, LE_DISCONNECTED);
            /*
             * LE ACL can't initiate reconnect,once receive disconnect event,it 
             * means this link life termited.
            */
            me->used = false;
            // Send this event to le adv manager
            // ble_audio_lea_adv_strategy_manager(BLE_AUDIO_ADV_EVT_LE_ACL_DISCONNECTED,
            //                                 (ble_bdaddr_t*)&me->address, ((param0 << 8) | me->bond_success));
        }
            break;
        default:
            le_device_sm_run_complete(me);
            break;
    }
    return true;
}

static bool le_device_sm_disconnecting_state_on_evt(le_device_sm *me, uint32_t event, uint32_t param0, uint32_t param1)
{
    app_ui_evt_t evt = (app_ui_evt_t)event;
    LOG_I("[MOBLE-SM(%d/%d)] DISCONNECTING state on %s [current running %s]",
          me->id, me->conidx,app_ui_event_to_string(evt),app_ui_event_to_string(me->active_evt));
    switch (evt)
    {
        case APP_UI_EV_LE_MOB_DISCONNECTED:
            STATE_TRANSITION(me, LE_DISCONNECTED);
            if (me->active_evt == APP_UI_EV_CASE_CLOSE || me->active_evt == APP_UI_EV_TWS_PAIRING ||
                me->active_evt == APP_UI_EV_SYS_SHUTDOWN ||
                me->active_evt == APP_UI_EV_EXIT_EARBUD_MODE || me->active_evt == APP_UI_EV_ALL_DISCONNECT_SIG) {
                le_device_sm_run_complete(me);
            } else if (me->active_evt == APP_UI_EV_FREE_MAN_MODE) {
                bes_ble_aob_csip_if_use_temporary_sirk();
                le_device_sm_run_complete(me);
            }
            break;
        default:
            le_device_sm_run_complete(me);
            break;
    }
    return true;
}

void le_device_set_active_evt(le_device_sm *me, app_ui_evt_t evt)
{
    LOG_I("[MOBLE-SM(%d/%d)] set active evt:%s", me->id, me->conidx, app_ui_event_to_string(evt));
    me->active_evt = evt;
}

bool le_device_is_run_complete(le_device_sm *me)
{
    return me->run_complete;
}

bool le_device_is_running(le_device_sm *me)
{
    return (me->active_evt != APP_UI_EV_NONE);
}

bool le_device_is_disconnected(le_device_sm *me)
{
    return (me->state == LE_DISCONNECTED);
}

bool le_device_using_audio(le_device_sm *me)
{
    return me->using_ble_audio;
}

void le_device_pop_run_complete_info(le_device_sm *me, app_ui_evt_t *active, app_ui_evt_t *latest)
{
    *active = me->active_evt;
    *latest = me->latest_evt;

    me->run_complete = false;
    me->active_evt = APP_UI_EV_NONE;
}

bool le_device_sm_on_evt(le_device_sm *device, uint32_t evt, uint32_t param0, uint32_t param1)
{
    switch (device->state)
    {
        case LE_DISCONNECTED:
            return le_device_sm_disconnected_state_on_evt(device, evt, param0, param1);
        case LE_CONNECTED:
            return le_device_sm_connected_state_on_evt(device, evt, param0, param1);
        case LE_DISCONNECTING:
            return le_device_sm_disconnecting_state_on_evt(device, evt, param0, param1);
    }

    if (((app_ui_evt_t)evt)== APP_UI_EV_NONE && device->state == LE_DISCONNECTED)
    {
        le_device_destroy(device);
    }

    return false;
}

void le_device_sm_init(uint8_t id, le_device_sm *device)
{
    device->id = id;
    device->used = false;
    device->destroying = false;
    device->state = LE_DISCONNECTED;
    device->active_evt = APP_UI_EV_NONE;
    device->run_complete = false;
    device->conidx = 0xFF;
    device->bond_success = false;
    device->using_ble_audio = false;
    app_ui_queue_init(&device->evt_que);
    memset((uint8_t *)&device->address, 0, sizeof(ble_addr_t));
}

void le_device_sm_start(le_device_sm *device)
{
    LOG_I("MOBLE-SM(%d) sm start", device->id);
    // RPA address
    LOG_I("MOBLE-SM:device_address:type=%d", device->address.addr_type);
    DUMP8_I(device->address.addr, BT_ADDR_OUTPUT_PRINT_NUM);
    device->used = true;
    device->destroying = false;
    device->state = LE_CONNECTED;
    device->active_evt = APP_UI_EV_NONE;
    device->run_complete = false;
    device->bond_success = false;
    device->using_ble_audio = false;
    app_ui_queue_init(&device->evt_que);
}

void le_device_destroy(le_device_sm *device)
{
    LOG_I("MOBLE-SM(%d) sm destroy", device->id);
    le_device_sm_init(device->id, device);
}

#endif
