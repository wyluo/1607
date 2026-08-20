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

/*
 * BT + BLE Audio connected same device.
 * User switch BT Call/BLE CALL to BLE CALL/BT CALL but no call state change notify
 * to earbud.
*/
#include "hal_trace.h"
#include "app_audio_call_mediator.h"
#include "bluetooth_bt_api.h"
#ifndef BLE_ONLY_ENABLED
#include "audio_policy.h"
#endif
#include "app_audio_focus_control.h"
#include "app_bt.h"
#include "btapp.h"
#include "app_audio_bt_device.h"
#include "bthost_logger.h"
#if BLE_AUDIO_ENABLED
#include "bluetooth_ble_api.h"
#include "ble_audio_earphone_info.h"
#include "aob_stream_handler.h"
#include "ble_audio_core_api.h"
/*
 * BES SDK support LE and BT connected simultaneous.
 * When user switch ble audio to bt audio,no any status or event indicated
 * that bt call is end.
*/
static ble_bdaddr_t app_audio_get_ble_remote_identify_addr(uint8_t device_id)
{
    ble_bdaddr_t remote_addr = {{0}};
    ble_bdaddr_t *p_bdaddr = bes_ble_aob_conn_get_remote_address(device_id);

    if (!p_bdaddr || p_bdaddr->addr_type == BLE_PEER_RANDOM)
    {
       bes_ble_gap_get_peer_solved_addr(device_id, &remote_addr);
    }
    else
    {
       remote_addr = *p_bdaddr;
    }

    return remote_addr;
}

/*
 *  BT Call switch to Le Audio Call on same device
*/
void app_audio_bt_switch_to_le_call_check(uint8_t device_id)
{
#ifndef BLE_ONLY_ENABLED
    POSSIBLY_UNUSED ble_bdaddr_t remote_addr = app_audio_get_ble_remote_identify_addr(device_id);
    ble_bdaddr_t *p_bdaddr = bes_ble_aob_conn_get_remote_address(device_id);

    //DUMP8_I("%02x ",remote_addr.addr, BT_ADDR_OUTPUT_PRINT_NUM);
    // Indentify address equal bt address
    uint8_t bt_dev_id = bt_adapter_get_device_id_byaddr((bt_bdaddr_t*)p_bdaddr);
    if (app_audio_get_curr_audio_stream_type(AUDIO_TYPE_BT,bt_dev_id) == USAGE_CALL)
    {
        DEBUG_INFO(0,"mix_call_check:route call to le audio");
        app_bt_audio_event_handler(bt_dev_id, APP_BT_AUDIO_EVENT_ROUTE_CALL_TO_LE, 0);
    }
#endif
}

/*
 *  LE Call switch to bt Audio Call on same device
*/
void app_audio_le_switch_to_bt_call_check(uint8_t device_id)
{
#ifndef BLE_ONLY_ENABLED
    struct BT_ADAPTER_DEVICE_T *curr_device = bt_adapter_get_device(device_id);
    uint8_t con_lid = ble_audio_get_mobile_lid_by_pub_address(curr_device->remote.address);
    DEBUG_INFO(0,"device (%d)le_switch_to_bt",con_lid);

    if (app_audio_get_curr_audio_stream_type(AUDIO_TYPE_LE_AUDIO,con_lid) == USAGE_CALL)
    {
        DEBUG_INFO(0,"mix_call_check:route call to bt audio");
        bes_ble_audio_sink_streaming_handle_event(con_lid,0, BES_BLE_GAF_DIRECTION_MAX, BLE_AUDIO_EVENT_ROUTE_CALL_TO_BT);
    }

    app_bt_audio_event_handler(device_id, APP_BT_AUDIO_EVENT_HFP_SCO_CONNECTED, 0);
#endif
}

/*
 * SDK should compatible different ringtone type.
 * One device case:
 * BT inband ringtone  + LE inband ringtone
 * BT inband ringtone  + LE outband ringtone
 * BT outband ringtone + LE outband ringtone
 * BT outband ringtone + LE inband ringtone
*/

/*
 * currentlly only hanlde outband ringone case.
*/
void app_audio_bt_ringtone_request(uint8_t device_id)
{
#ifndef BLE_ONLY_ENABLED
    struct BT_ADAPTER_DEVICE_T *curr_device = bt_adapter_get_device(device_id);
    uint8_t conidx = ble_audio_get_mobile_sm_index_by_addr((ble_bdaddr_t*)&curr_device->remote);
    //DUMP8_I("%02x ",curr_device->remote.address, BT_ADDR_OUTPUT_PRINT_NUM);
    if(app_audio_get_curr_audio_stream_type(AUDIO_TYPE_LE_AUDIO,conidx) == USAGE_RINGTONE)
    {
        DEBUG_INFO(0,"mix_call_check:same le device same is ringing,return");
    }
    else
    {
        app_bt_audio_event_handler(device_id, APP_BT_AUDIO_EVENT_HFP_RING_IND, 0);
    }
#endif
}

void app_audio_ble_audio_ringtone_request(uint8_t device_id,uint8_t ase_lid)
{
#ifndef BLE_ONLY_ENABLED
    ble_bdaddr_t *p_bdaddr = bes_ble_aob_conn_get_remote_address(device_id);

    uint8_t bt_dev_id = bt_adapter_get_device_id_byaddr((bt_bdaddr_t*)p_bdaddr);
    if(app_audio_get_curr_audio_stream_type(AUDIO_TYPE_BT,bt_dev_id) == USAGE_RINGTONE)
    {
        DEBUG_INFO(0,"mix_call_check:same bt device is ringing,return");
    }
    else
#endif
    {
        bes_ble_audio_sink_streaming_handle_event(
            device_id, 0, BES_BLE_GAF_DIRECTION_MAX, BLE_AUDIO_CALL_RINGING_IND);
    }
}

void app_audio_clear_le_call_state_by_device_id(uint8_t device_id)
{
#ifndef BLE_ONLY_ENABLED
    struct BT_ADAPTER_DEVICE_T *curr_device = bt_adapter_get_device(device_id);
    uint8_t call_id = AOB_COMMON_CALL_INVALID_IDS;
    uint8_t con_id = ble_audio_get_mobile_lid_by_pub_address(curr_device->remote.address);
    if(con_id != INVALID_CONNECTION_INDEX)
    {
        call_id = bes_ble_aob_get_call_id_by_conidx(con_id);
        if(call_id != AOB_COMMON_CALL_INVALID_IDS)
        {
            DEBUG_INFO(1,"[d%x]bt hungup clear le call info",device_id);
            ble_audio_earphone_info_clear_call_info(con_id, call_id);
        }
    }
#endif
}
#endif
