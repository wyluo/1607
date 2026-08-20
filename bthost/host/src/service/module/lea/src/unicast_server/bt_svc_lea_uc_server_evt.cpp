/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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

/*****************************header include********************************/
#include "bluetooth_ble_api.h"
#include "nvrecord_extension.h"

#include "nvrecord_ble.h"
#include "bthost_logger.h"
#include "aob_stream_handler.h"
#include "bes_aob_api.h"

#include "bt_svc_lea_uc_server_api.h"
#include "bt_svc_lea_uc_server.h"
#include "bt_svc_lea_uc_server_evt.h"
#include "bt_svc_lea_uc_server_stm.h"

#include "bt_svc_lea_uc_client.h"
#include "bt_svc_lea_uc_client_api.h"
#include "bt_svc_lea_uc_client_conn_stm.h"

#if defined (BT_SVC_FW_PRODUCT_EARBUDS)
#include "bta_tws_ux_api.h"
#endif

/************************private macro defination***************************/
#define CASES(s) case s:return "["#s"]";

/************************private type defination****************************/

/*********************extern variable/function declaration******************/

/**********************private function declaration*************************/

/************************private variable defination************************/

/****************************function defination****************************/
/*
* API of is_slave_initiate_security_request to configure whether slave initiates security 
* request on ble connection is created
*/
static bool bt_svc_lea_uc_is_slave_initiate_security_request = false;
extern "C" bool bt_svc_lea_uc_server_is_slave_security_request_enabled(void)
{
    return bt_svc_lea_uc_is_slave_initiate_security_request;
}

extern "C" void bt_svc_lea_uc_server_set_slave_security_request_enabled_flag(bool isEnabled)
{
    bt_svc_lea_uc_is_slave_initiate_security_request = isEnabled;
}

static void bt_svc_lea_uc_server_evt_connect(ble_event_t *event)
{
    ble_event_handled_t *ble_event = &event->p;
    uint8_t conidx = ble_event->connect_handled.conidx;
    POSSIBLY_UNUSED ble_bdaddr_t *peer_bdaddr = &ble_event->connect_handled.peer_bdaddr;

#ifdef __GATT_OVER_BR_EDR__
    if (app_btgatt_is_connected_by_conidx(gap_zero_based_conidx_to_ble_conidx(conidx)))
    {
        LOG_I("%s fake conidx(%d) for btgatt, not report", __func__, conidx);
        return;
    }
#endif

    LOG_I("%s conidx %d,type = %d addr:%02x:%02x:*:*:*:%02x", __func__, conidx,peer_bdaddr->addr_type,
        peer_bdaddr->addr[0], peer_bdaddr->addr[1], peer_bdaddr->addr[5]);

    if (event->p.connect_handled.role)
    {
#if BLE_BUDS
        if (ble_audio_tws_stm_check_is_peer_addr(peer_bdaddr->addr))
        {
            ble_audio_tws_stm_send_msg(BLE_EVT_TWS_CONNECTED, conidx, 0, 0);
        }
#endif
    }
#ifdef AOB_MOBILE_ENABLED
    else
    {
        bt_svc_lea_uc_cli_conn_send_event(peer_bdaddr, EVT_BLE_CONNECTED, conidx, 0);
    }

    // Why here is in AOB_MOBILE_ENABLED = 1, because in board to board test
    // cewa stack need slave to send security request to trigger central enc-
    // rypt the link, tester build one binary use AOB_MOBILE_ENABLED = 1 nor-
    // mally for mobile board and earbud board, so AOB_MOBILE_ENABLED = 1 and
    // (!is_mobile) inidcate that this board is a peripheral board for test.
    if (event->p.connect_handled.role)
    {
        if (bt_svc_lea_uc_is_slave_initiate_security_request)
        {
            uint8_t sec_level = 0xFF;
            bes_ble_gap_sec_send_security_req(event->p.connect_handled.conidx, sec_level); // smp start authentication
        }
    }

#endif /* AOB_MOBILE_ENABLED*/
}

static void bt_svc_lea_uc_server_evt_connect_bond(ble_event_t *event)
{
    ble_event_handled_t *ble_event = &event->p;
    uint8_t conidx = ble_event->connect_bond_handled.conidx;
    AOB_MOBILE_INFO_T *p_info = bt_svc_lea_uc_server_info_get_mobile_info(conidx);

    LOG_D("%s conidx %d", __func__, conidx);
    bt_svc_lea_uc_server_stm_t* mobile_sm = bt_svc_lea_uc_server_find_ble_mobile_sm_by_conidx(conidx);
    if (mobile_sm != NULL)
    {
        if (ble_event->connect_bond_handled.success)
        {
            bt_svc_lea_uc_server_link_send_message(mobile_sm,EVT_MOBILE_BOND_SUCCESS,0,0);
        }
        else
        {
            bt_svc_lea_uc_server_link_send_message(
                mobile_sm,EVT_MOBILE_BOND_FAILURE,ble_event->connect_bond_handled.reason,0);
        }
    }

    //After the pairing is successful, the volume will be assigned the default
    //value when the peer information is saved, so a forced refresh is required.
    if (p_info)
    {
        p_info->nv_vol_invalid = true;
        bt_svc_lea_uc_server_info_cache_vol_to_nv(conidx);
    }
}

static void bt_svc_lea_uc_server_evt_connect_encrypt(ble_event_t *event)
{
    ble_event_handled_t *ble_event = &event->p;
    uint8_t conidx = ble_event->connect_encrypt_handled.conidx;

    LOG_D("%s conidx %d", __func__, conidx);
    bt_svc_lea_uc_server_stm_t* mobile_sm = bt_svc_lea_uc_server_find_ble_mobile_sm_by_conidx(conidx);
    if (mobile_sm != NULL)
    {
        bt_svc_lea_uc_server_link_send_message(mobile_sm,EVT_MOBILE_ENCRYPT,0,0);
    }

#if defined(AOB_MOBILE_ENABLED) && defined(BLE_AUDIO_ENABLED)
    bt_svc_lea_uc_client_start_ble_audio(conidx);
#endif
}

static void bt_svc_lea_uc_server_evt_connecting_stoped(ble_event_t *event)
{
    LOG_I("%s", __func__);
    ble_event_handled_t *ble_event = &event->p;
    ble_bdaddr_t ble_addr = {0};

    ble_addr.addr_type = ble_event->stopped_connecting_handled.peer_type;
    memcpy(ble_addr.addr, ble_event->stopped_connecting_handled.peer_bdaddr, sizeof(ble_addr.addr));
#if BLE_BUDS
    if (ble_audio_tws_stm_check_is_peer_addr(ble_addr.addr))
    {
        // aob_tws_cancel_connection_handler();
        ble_audio_tws_stm_send_msg(BLE_EVT_TWS_CANCELED_COMPLETE, 0, 0, 0);
    }
#endif
    {
        bt_svc_lea_uc_server_mobile_sm_send_event_by_addr(&ble_addr,EVT_MOBILE_CONNECTING_CANCELLED,0,0);
    }

#ifdef AOB_MOBILE_ENABLED
    bt_svc_lea_uc_cli_conn_send_event(&ble_addr, EVT_BLE_RECONNECT_FAILED,
        ble_event->stopped_connecting_handled.err_code, 0);
#endif
}

static void bt_svc_lea_uc_server_evt_connecting_failed(ble_event_t *event)
{
    LOG_I("%s", __func__);
#ifdef AOB_MOBILE_ENABLED
    ble_event_handled_t *ble_event = &event->p;

    bt_svc_lea_uc_cli_conn_send_event(&ble_event->connecting_failed_handled.peer_bdaddr, 
        EVT_BLE_RECONNECT_FAILED, ble_event->connecting_failed_handled.err_code, 0);
#endif
}

static void bt_svc_lea_uc_server_evt_disconnect(ble_event_t *event)
{

    ble_event_handled_t *ble_event = &event->p;
    uint8_t conidx = ble_event->disconnect_handled.conidx;

#ifdef __GATT_OVER_BR_EDR__
    if (app_btgatt_is_connected_by_conidx(gap_zero_based_conidx_to_ble_conidx(conidx)))
    {
        LOG_I("%s fake conidx(%d) for btgatt, not report", __func__, conidx);
        return;
    }
#endif

    if (bt_svc_lea_uc_server_is_ux_master() || bt_svc_lea_uc_server_is_ux_slave())
    {
        bt_svc_lea_uc_server_info_set_acc_bond_status(conidx, BLE_CORE_ACC_MCC, false);
        bt_svc_lea_uc_server_info_set_acc_bond_status(conidx, BLE_CORE_ACC_TBC, false);
    }

#if BLE_BUDS
    if (ble_audio_tws_stm_check_is_peer_addr(ble_event->disconnect_handled.peer_bdaddr.addr))
    {
        ble_audio_tws_stm_send_msg(BLE_EVT_TWS_DISCONNECTED, ble_event->disconnect_handled.errCode, 0, 0);
    }
    else
#endif
    {
        bt_svc_lea_uc_server_mobile_sm_send_event_by_conidx(conidx,EVT_MOBILE_BLE_DISCONNECTED,ble_event->disconnect_handled.errCode,0);
        app_ble_audio_sink_streaming_handle_event(conidx, 0, BES_BLE_GAF_DIRECTION_MAX, BLE_AUDIO_LE_LINK_DISCONCETED_IND);
    }
#ifdef AOB_MOBILE_ENABLED
    bt_svc_lea_uc_cli_conn_send_event(&ble_event->disconnect_handled.peer_bdaddr,
        EVT_BLE_DISCONNECTED, ble_event->disconnect_handled.errCode, 0);
#endif
    bt_svc_lea_uc_server_info_disconnected_clear(conidx);
}

static void bt_svc_lea_uc_server_evt_rpa_parsed(ble_event_t *event)
{
    ble_event_handled_t *ble_event = &event->p;
    uint8_t conidx = ble_event->connect_encrypt_handled.conidx;

    //If the volume has been synchronized before the connection is successful,
    //the volume data needs to be stored in the NV after the connection is successful
    bt_svc_lea_uc_server_info_cache_vol_to_nv(conidx);
}

static void _bt_svc_lea_uc_evt_scan_data_report(ble_event_t *event)
{
#ifdef AOB_MOBILE_ENABLED
    const BLE_AUD_MOB_CORE_EVT_CB_T *p_mobile_evt_cb = bt_svc_lea_uc_client_get_evt_cb();
    if(p_mobile_evt_cb!=NULL)
    {
        p_mobile_evt_cb->scan_data_report(event);
    }
    else
    {
        LOG_W("_bt_svc_lea_uc_evt_scan_data_report evt_cb NULL");
    }

#endif
}

static void bt_svc_lea_uc_server_evt_pairing_cmp(ble_event_t *event)
{
    ble_event_handled_t *ble_event = &event->p;

    LOG_I("%s d(%d) smp pairing cmp", __func__, ble_event->pair_cmp_handled.conidx);

#if defined (BT_SVC_FW_PRODUCT_EARBUDS)
    bta_tws_enable_pairing_mode(false);
#endif
}

void bt_svc_lea_uc_server_core_evt_handle(ble_event_t *event)
{
    LOG_D("ble_audio_core_evt_handle event type = 0x%x", event->evt_type);

    switch(event->evt_type)
    {
        case BLE_LINK_CONNECTED_EVENT:
            bt_svc_lea_uc_server_evt_connect(event);
            break;
        case BLE_CONNECT_BOND_EVENT:
            bt_svc_lea_uc_server_evt_connect_bond(event);
            break;
        case BLE_CONNECT_ENCRYPT_EVENT:
            bt_svc_lea_uc_server_evt_connect_encrypt(event);
            break;
        case BLE_CONNECTING_STOPPED_EVENT:
            bt_svc_lea_uc_server_evt_connecting_stoped(event);
            break;
        case BLE_CONNECTING_FAILED_EVENT:
            bt_svc_lea_uc_server_evt_connecting_failed(event);
            break;
        case BLE_DISCONNECT_EVENT:
            bt_svc_lea_uc_server_evt_disconnect(event);
            break;
        case BLE_SCAN_DATA_REPORT_EVENT:
            _bt_svc_lea_uc_evt_scan_data_report(event);
            break;
        case BLE_SCAN_STARTING_FAILED_EVENT:
            break;
        case BLE_SCAN_STOPPED_EVENT:
            break;
        case BLE_ADV_STARTED_EVENT:
        case BLE_ADV_STARTING_FAILED_EVENT:
        case BLE_ADV_STOPPED_EVENT:
            break;
        case BLE_RPA_ADDR_PARSED_EVENT:
            bt_svc_lea_uc_server_evt_rpa_parsed(event);
            break;
        case BLE_MTU_EXECHANGE_EVENT:
            break;
        case BLE_SMP_PAIRING_CMP_EVENT:
            bt_svc_lea_uc_server_evt_pairing_cmp(event);
            break;
        default:
            break;
    }
}


/**
 * @brief report core event to upper layer
 *
 */
const char* bt_svc_lea_uc_server_event_to_string(int event)
{
    switch(event)
    {
        /// TWS EVENT
        CASES(BLE_TWS_CONNECTING)
        CASES(BLE_TWS_CANCEL_CONNECTION)
        CASES(BLE_TWS_CONNECTION_CANCELED)
        CASES(BLE_TWS_CONNECTION_FAILED)
        CASES(BLE_TWS_CONNECTION_TIMEOUT)
        CASES(BLE_TWS_CONNECTED)
        CASES(BLE_TWS_DISCONNECTING)
        CASES(BLE_TWS_DISCONNECTED)

        /// MOB EVENT
        CASES(BLE_MOB_CONNECTING)
        CASES(BLE_MOB_CANCEL_CONNECTION)
        CASES(BLE_MOB_CONNECTION_CANCELED)
        CASES(BLE_MOB_CONNECTION_FAILED)
        CASES(BLE_MOB_CONNECTION_TIMEOUT)
        CASES(BLE_MOB_BOND_SUCCESS)
        CASES(BLE_MOB_BOND_FAIL)
        CASES(BLE_MOB_ENCRYPT)
        CASES(BLE_MOB_CONNECTED)
        CASES(BLE_MOB_AUD_ATTR_BOND)
        CASES(BLE_MOB_DISCONNECTING)
        CASES(BLE_MOB_DISCONNECTED)

    }
    return "[UNDEFINE EVENT]";
}

