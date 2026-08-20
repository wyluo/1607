/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "bthost_logger.h"

#include "bluetooth_bt_api.h"
#include "nvrecord_bt.h"
#include "app_bt_func.h"
#include "hal_timer.h"
#include "nvrecord_ble.h"
#include "app_ble.h"
#include "ble_seemless.h"
#include "co_hci.h"

#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "bts_bt_if.h"
#include "bts_tws_api.h"
#endif

#ifdef FINDMY_ENABLED
#include "ble_findmy.h"
#endif

#if (BLE_LEGACY_APP_ENABLED)
#include "ble_legacy_app.h"
#endif

typedef struct
{
    const uint8_t   *adv_data;
    const uint8_t   *scan_rsp_data;
    uint16_t        adv_data_len;
    uint16_t        scan_rsp_len;
} app_ble_adv_data_param_t;

ble_adv_data_report_cb_t g_ble_scan_result_callback[BLE_SCAN_RESULT_USER_MAX] = {NULL,};
ble_link_event_report_cb_t g_ble_link_event_callback = NULL;
ble_resolving_list_fill_cb_t g_ble_resol_list_fill_cbs[APP_CUSTOM_RES_LIST_FILL_USER_MAX] = {NULL};

typedef struct
{
    bool ble_custom_inited;
    uint32_t registed_bf;
    CUSTOMER_ADV_PARAM_T param[BLE_ADV_ACTIVITY_USER_NUM];
    ble_adv_usage_e usage[BLE_ADV_ACTIVITY_USER_NUM];
    app_ble_custom_adv_event_func adv_evt_func;
} CUSTOMER_ADV_ENV_T;

static CUSTOMER_ADV_ENV_T customer_adv_env = {0};

extern void app_ble_disable_advertising(uint8_t adv_handle);

static void app_ble_cusotm_register_adv_activity(BLE_ADV_ACTIVITY_USER_E actv_user);

static void app_ble_customif_connect_event_handler(ble_event_t *event, void *output)
{
    POSSIBLY_UNUSED connect_handled_t *conn_handled_param = &event->p.connect_handled;

#ifdef BT_SVC_MODULE_TWS_ENABLED
    if (bts_bt_if_is_dev_link_connected(NULL))
    {
        bts_tws_if_prepare_user_sync_tws_info();
        // inform peer to update the common info
        //bts_tws_if_user_sync_tws_info(TWS_SYNC_USER_BLE_INFO);
        bts_tws_if_user_sync_tws_info(TWS_SYNC_USER_OTA);
        // bts_tws_if_user_sync_tws_info(TWS_SYNC_USER_AI_CONNECTION);
        bts_tws_if_user_sync_tws_info(TWS_SYNC_USER_GFPS_INFO);
        bts_tws_if_flush_user_sync_tws_info();
    }
#endif

    if (g_ble_link_event_callback)
    {
        g_ble_link_event_callback(event->p, event->evt_type);
    }
}

static void app_ble_customif_connect_bond_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_connect_nc_exch_event_handler(ble_event_t *event, void *output)
{
    if (g_ble_link_event_callback)
    {
        g_ble_link_event_callback(event->p, event->evt_type);
    }
}

static void app_ble_customif_connect_encrypt_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_stopped_connecting_event_handler(ble_event_t *event, void *output)
{
}

static void app_ble_customif_connecting_failed_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_disconnect_event_handler(ble_event_t *event, void *output)
{
    if (g_ble_link_event_callback)
    {
        g_ble_link_event_callback(event->p, event->evt_type);
    }
}

static void app_ble_customif_conn_param_update_req_event_handler(ble_event_t *event, void *output)
{
}

static void app_ble_customif_conn_param_update_failed_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_conn_param_update_successful_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_set_random_bd_addr_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_adv_state_event_handler(bool started, BLE_ADV_ACTIVITY_USER_E actv_user,
                                                     BLE_ADV_USER_E adv_user, uint8_t err_code)
{
    if (customer_adv_env.adv_evt_func == NULL)
    {
        return;
    }

    CUSTOMER_ADV_EVENT_T adv_evt = {.evt = started ? BLE_CUSTOM_ADV_STATE_STARTED : BLE_CUSTOM_ADV_STATE_STOPPED};

    adv_evt.started.err_code = err_code;
    adv_evt.started.adv_user = adv_user;
    adv_evt.started.actv_user = actv_user;
    customer_adv_env.adv_evt_func(&adv_evt);
}

static void app_ble_customif_adv_started_event_handler(ble_event_t *event, void *output)
{
    adv_started_handled_t *p_adv_started = (adv_started_handled_t *) & (event->p);

    BLE_ADV_ACTIVITY_USER_E actv_user = app_ble_param_get_actv_user_from_adv_user(p_adv_started->adv_user);

    if (actv_user < BLE_ADV_ACTIVITY_USER_NUM)
    {
        app_ble_customif_adv_state_event_handler(true, actv_user, p_adv_started->adv_user, 0);
    }
}

static void app_ble_customif_adv_starting_failed_event_handler(ble_event_t *event, void *output)
{
    adv_starting_failed_handled_t *p_adv_failed = (adv_starting_failed_handled_t *) & (event->p);

    BLE_ADV_ACTIVITY_USER_E actv_user = app_ble_param_get_actv_user_from_adv_user(p_adv_failed->adv_user);

    if (actv_user < BLE_ADV_ACTIVITY_USER_NUM)
    {
        app_ble_customif_adv_state_event_handler(true, actv_user, p_adv_failed->adv_user, p_adv_failed->err_code);
    }
}

static void app_ble_customif_adv_stopped_event_handler(ble_event_t *event, void *output)
{
    adv_stopped_handled_t *p_adv_stopped = (adv_stopped_handled_t *) & (event->p);

    BLE_ADV_ACTIVITY_USER_E actv_user = app_ble_param_get_actv_user_from_adv_user(p_adv_stopped->adv_user);

    if (actv_user < BLE_ADV_ACTIVITY_USER_NUM)
    {
        app_ble_customif_adv_state_event_handler(false, actv_user, p_adv_stopped->adv_user, 0);
    }
}

static void app_ble_customif_scan_started_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_scan_data_report_event_handler(ble_event_t *event, void *output)
{
    scan_data_report_handled_t *report = &event->p.scan_data_report_handled;
    const gap_adv_report_t *adv = report->adv;
    uint8_t evt_type = 0;
    ble_bdaddr_t peer_addr;

    // Use bit manipulation approach similar to the selected code pattern
    if (adv->adv.connectable)
    {
        evt_type |= HCI_ADV_TYPE_BIT_CONNECTABLE;
    }

    if (adv->adv.scannable)
    {
        evt_type |= HCI_ADV_TYPE_BIT_SCANNABLE;
    }

    if (adv->adv.directed)
    {
        evt_type |= HCI_ADV_TYPE_BIT_DIRECTED;
    }

    if (adv->adv.scan_rsp)
    {
        evt_type |= HCI_ADV_TYPE_BIT_SCAN_RSP;
    }

    if (adv->adv.legacy_pdu)
    {
        evt_type |= HCI_ADV_TYPE_BIT_LEGACY_PDU;
    }

    peer_addr.addr_type = adv->peer_type;
    memcpy(peer_addr.addr, adv->peer_addr.address, sizeof(bt_bdaddr_t));

    for (int i = 0; i < BLE_SCAN_RESULT_USER_MAX; i++)
    {
        if (g_ble_scan_result_callback[i])
        {
            g_ble_scan_result_callback[i](&peer_addr, adv->rssi, evt_type, (uint8_t *)report->data, report->length);
        }
    }
}

static void app_ble_customif_scan_starting_failed_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_scan_stopped_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_credit_based_conn_req_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_encrypt_ltk_report_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_mtu_exechange_event_handler(ble_event_t *event, void *output)
{

}

static void app_ble_customif_pair_complete_event_handler(ble_event_t *event, void *output)
{
#ifdef FINDMY_ENABLED
    uint8_t conidx = event->p.pair_cmp_handled.conidx;
    uint8_t *addr = event->p.pair_cmp_handled.initiator.identity_address.addr;;
    ble_findmy_notify_pair_complete_handler(conidx, addr);
#endif
    if (g_ble_link_event_callback)
    {
        g_ble_link_event_callback(event->p, event->evt_type);
    }
}

void app_ble_customif_adv_report_callback_register(BLE_SCAN_RESULT_USER_ID_T id, ble_adv_data_report_cb_t cb)
{
    if (id >= BLE_SCAN_RESULT_USER_MAX)
    {
        return;
    }
    g_ble_scan_result_callback[id] = cb;
}

void app_ble_customif_adv_report_callback_get(BLE_SCAN_RESULT_USER_ID_T id, ble_adv_data_report_cb_t *p_cb)
{
    if (id >= BLE_SCAN_RESULT_USER_MAX || p_cb == NULL)
    {
        return;
    }
    *p_cb = g_ble_scan_result_callback[id];
}

void app_ble_customif_adv_report_callback_deregister(BLE_SCAN_RESULT_USER_ID_T id)
{
    if (id >= BLE_SCAN_RESULT_USER_MAX)
    {
        return;
    }
    g_ble_scan_result_callback[id] = NULL;
}

void app_ble_customif_link_event_callback_register(ble_link_event_report_cb_t cb)
{
    g_ble_link_event_callback = cb;
}

void app_ble_customif_link_event_callback_deregister(void)
{
    g_ble_link_event_callback = NULL;
}

void app_ble_customif_resol_list_fill_cb_register(uint8_t user, ble_resolving_list_fill_cb_t cb)
{
    if (user >= APP_CUSTOM_RES_LIST_FILL_USER_MAX)
    {
        return;
    }

    g_ble_resol_list_fill_cbs[user] = cb;
}

void app_ble_customif_global_handler_ind(ble_event_t *event, void *output)
{
    switch (event->evt_type)
    {
        case BLE_LINK_CONNECTED_EVENT:
            app_ble_customif_connect_event_handler(event, output);
            break;
        case BLE_CONNECT_BOND_EVENT:
            app_ble_customif_connect_bond_event_handler(event, output);
            break;
        case BLE_CONNECT_NC_EXCH_EVENT:
            app_ble_customif_connect_nc_exch_event_handler(event, output);
            break;
        case BLE_CONNECT_ENCRYPT_EVENT:
            app_ble_customif_connect_encrypt_event_handler(event, output);
            break;
        case BLE_CONNECTING_STOPPED_EVENT:
            app_ble_customif_stopped_connecting_event_handler(event, output);
            break;
        case BLE_CONNECTING_FAILED_EVENT:
            app_ble_customif_connecting_failed_event_handler(event, output);
            break;
        case BLE_DISCONNECT_EVENT:
            app_ble_customif_disconnect_event_handler(event, output);
            break;
        case BLE_CONN_PARAM_UPDATE_REQ_EVENT:
            app_ble_customif_conn_param_update_req_event_handler(event, output);
            break;
        case BLE_CONN_PARAM_UPDATE_FAILED_EVENT:
            app_ble_customif_conn_param_update_failed_event_handler(event, output);
            break;
        case BLE_CONN_PARAM_UPDATE_SUCCESSFUL_EVENT:
            app_ble_customif_conn_param_update_successful_event_handler(event, output);
            break;
        case BLE_SET_RANDOM_BD_ADDR_EVENT:
            app_ble_customif_set_random_bd_addr_event_handler(event, output);
            break;
        case BLE_ADV_STARTED_EVENT:
            app_ble_customif_adv_started_event_handler(event, output);
            break;
        case BLE_ADV_STARTING_FAILED_EVENT:
            app_ble_customif_adv_starting_failed_event_handler(event, output);
            break;
        case BLE_ADV_STOPPED_EVENT:
            app_ble_customif_adv_stopped_event_handler(event, output);
            break;
        case BLE_SCAN_STARTED_EVENT:
            app_ble_customif_scan_started_event_handler(event, output);
            break;
        case BLE_SCAN_DATA_REPORT_EVENT:
            app_ble_customif_scan_data_report_event_handler(event, output);
            break;
        case BLE_SCAN_STARTING_FAILED_EVENT:
            app_ble_customif_scan_starting_failed_event_handler(event, output);
            break;
        case BLE_SCAN_STOPPED_EVENT:
            app_ble_customif_scan_stopped_event_handler(event, output);
            break;
        case BLE_CREDIT_BASED_CONN_REQ_EVENT:
            app_ble_customif_credit_based_conn_req_event_handler(event, output);
            break;
        case BLE_ENCRYPT_LTK_REPORT_EVENT:
            app_ble_customif_encrypt_ltk_report_event_handler(event, output);
            break;
        case BLE_MTU_EXECHANGE_EVENT:
            app_ble_customif_mtu_exechange_event_handler(event, output);
            break;
        case BLE_SMP_PAIRING_CMP_EVENT:
            app_ble_customif_pair_complete_event_handler(event, output);
            break;
        default:
            break;
    }
}

static uint8_t app_ble_customif_resolving_list_fill_callback(void)
{
    uint8_t resolving_list_cnt = 0;
    ble_bdaddr_t peer_addr = {{0}};
    uint8_t peer_irk[GAP_KEY_LEN] = {0};
    uint8_t local_irk[GAP_KEY_LEN] = {0};

#if (BLE_SEEMLESS_ENABLED) && (BLE_AUDIO_ENABLED)
    resolving_list_cnt += ble_seemless_add_resolving_list_item();
#endif

    uint8_t i = 0;

    for (i = 0; i < APP_CUSTOM_RES_LIST_FILL_USER_MAX; i++)
    {
        if (g_ble_resol_list_fill_cbs[i] != NULL)
        {
            g_ble_resol_list_fill_cbs[i](&peer_addr, peer_irk, local_irk);
            resolving_list_cnt += (gap_resolving_list_add_item(peer_addr.addr_type,
                                                               (bt_bdaddr_t *)peer_addr.addr,
                                                               peer_irk,
                                                               local_irk,
                                                               false, false)
                                   == BT_STS_SUCCESS);
        }
    }

    return resolving_list_cnt;
}

void app_ble_customif_init(void)
{
    DEBUG_INFO(0, "%s", __func__);
    app_ble_core_register_global_handler_ind(app_ble_customif_global_handler_ind);
    app_ble_resolving_list_fill_callback_register(app_ble_customif_resolving_list_fill_callback);
}

void app_ble_customif_deinit(void)
{
    DEBUG_INFO(0, "%s", __func__);
    app_ble_core_unregister_global_handler_ind(app_ble_customif_global_handler_ind);
    app_ble_resolving_list_fill_callback_register(NULL);
}

void app_ble_start_connectable_adv_by_custom_adv(uint16_t advInterval)
{
    app_ble_refresh_adv_state_generic();
}

void app_ble_refresh_adv_state_by_custom_adv(uint16_t advInterval)
{
    app_ble_refresh_adv_state_generic();
}

CUSTOMER_ADV_PARAM_T *app_ble_custom_adv_param_ptr(BLE_ADV_ACTIVITY_USER_E actv_user)
{
    if (actv_user >= BLE_ADV_ACTIVITY_USER_NUM)
    {
        return NULL;
    }

    return &customer_adv_env.param[actv_user];
}

app_ble_custom_adv_event_func app_ble_custom_adv_evt_func_get(void)
{
    return customer_adv_env.adv_evt_func;
}

static void app_ble_custom_clear_param(CUSTOMER_ADV_PARAM_T *param)
{
    gap_dt_buf_clear(&param->adv_data);
    gap_dt_buf_clear(&param->scan_rsp_data);
    memset(param, 0, sizeof(CUSTOMER_ADV_PARAM_T));
}

BLE_ADV_ACTIVITY_USER_E app_ble_param_get_actv_user_from_adv_user(BLE_ADV_USER_E user)
{
    uint8_t actv_user = 0;

    for (actv_user = 0; actv_user < BLE_ADV_ACTIVITY_USER_NUM; actv_user++)
    {
        if (customer_adv_env.param[actv_user].adv_user == user)
        {
            return actv_user;
        }
    }

    return BLE_ADV_ACTIVITY_USER_NUM;
}

/**
 * app_ble_custom_adv_write_data
 *
 *    actv_user: The user of the adv activity
 *    is_custom_adv_flags: If this flag was set, custom can set adv flag by himself
 *    type : adv addr type
 *               BLE_ADV_PUBLIC_STATIC   Don't care about local_addr, just use identity ble addr.
 *               BLE_ADV_PRIVATE_STATIC  Just use local_addr.
 *               BLE_ADV_RPA_OR_PUB    local_addr shall be set to ff:ff:ff:ff:ff:ff. If the resolving list contains
 *                              no matching entry, use rpa generated by host;otherwise use rpa generated by control.
 *    local_addr: The local address of this adv. ff:ff:ff:ff:ff:ff when rpa.
 *    peer_addr: If adv_type is direct adv, this param is the address of peer ble
 *    adv_interval: Adv interval
 *    adv_type: Adv type
 *    adv_mode: Adv mode
 *    tx_power_dbm: Adv tx power in dbm, range: -3~16
 *    adv_data: Adv data
 *    adv_data_size: Adv data size
 *    scan_rsp_data: Scan response data
 *    scan_rsp_data_size: Scan response data size
 */
static void app_ble_custom_adv_write_param_impl(const CUSTOMER_ADV_PARAM_T *param)
{
    CUSTOMER_ADV_PARAM_T *custom = customer_adv_env.param + param->adv_actv_user;

    if (custom->adv_user != USER_INUSE && custom->adv_user != param->adv_user)
    {
        DEBUG_WARNING(0, "%s adv_user changed %d %d", __func__, custom->adv_user, param->adv_user);
    }

    app_ble_custom_clear_param(custom);

    *custom = *param;
}

static void app_ble_custom_adv_enable_impl(BLE_ADV_ACTIVITY_USER_E actv_user, bool enable)
{
    CUSTOMER_ADV_PARAM_T *custom = customer_adv_env.param + actv_user;

    if (customer_adv_env.usage[actv_user] >= BLE_GAP_ADV_USAGE_MAX)
    {
        DEBUG_ERROR(0, "%s actv %d has no adv param", __func__, actv_user);
        return;
    }

    custom->user_enable = enable;

    if (enable == true)
    {
        app_ble_cusotm_register_adv_activity(actv_user);
    }
    else
    {
        app_ble_disable_advertising(BLE_CUSTOMER0_ADV_HANDLE + actv_user);
    }

    app_ble_refresh_adv_state_generic();
}

static void app_ble_custom_adv_set_policy_impl(BLE_ADV_ACTIVITY_USER_E actv_user, uint8_t policy)
{
    CUSTOMER_ADV_PARAM_T *custom = customer_adv_env.param + actv_user;

    custom->filter_pol = policy;
}

void app_ble_custom_adv_write_param(BLE_ADV_ACTIVITY_USER_E actv_user, BLE_ADV_USER_E adv_user,
                                    bool is_custom_adv_flags,
                                    BLE_ADV_ADDR_TYPE_E type,
                                    const uint8_t *local_addr,
                                    const ble_bdaddr_t *peer_addr,
                                    uint32_t adv_interval,
                                    BLE_ADV_TYPE_E adv_type,
                                    ADV_MODE_E adv_mode,
                                    int8_t tx_power_dbm,
                                    const uint8_t *adv_data, uint8_t adv_data_size,
                                    const uint8_t *scan_rsp_data, uint8_t scan_rsp_data_size, ble_adv_usage_e usage)
{
    CUSTOMER_ADV_PARAM_T custom_input = {0};
    CUSTOMER_ADV_PARAM_T *custom = &custom_input;

    DEBUG_VERBOSE(0, "%s user %d, ADV ADDR TYPE %d", __func__, actv_user, type);

    if (local_addr)
    {
        DUMP8_D(local_addr, 6);
    }

    if (actv_user >= BLE_ADV_ACTIVITY_USER_NUM)
    {
        return;
    }

    if (adv_user == USER_INUSE)
    {
        DEBUG_ERROR(0, "%s actv %d user is invalid", __func__, actv_user);
        return;
    }
    else if (adv_user == USER_BLE_AUDIO)
    {
        customer_adv_env.usage[actv_user] = BLE_ADV_USAGE_LE_AUDIO;
    }
    // All SDK adv user usage should control by itself
    else if (adv_user <= USER_CONST_MAX)
    {
        customer_adv_env.usage[actv_user] = BLE_ADV_USAGE_LE_TRANSPARENT;
    }
    else
    {
        customer_adv_env.usage[actv_user] = usage >= BLE_GAP_ADV_USAGE_MAX ? BLE_ADV_USAGE_LE_TRANSPARENT : usage;
    }

    custom->adv_actv_user = actv_user;
    custom->adv_user = adv_user;
    custom->withFlags = !(is_custom_adv_flags);

    switch (type)
    {
        case BLE_ADV_PUBLIC_STATIC:
        {
            custom->localAddrType = BLE_OWN_PUBLIC;
            break;
        }
        case BLE_ADV_PRIVATE_STATIC:
        {
            custom->localAddrType = BLE_OWN_RANDOM;
            if (local_addr)
            {
                custom->localAddr = *((bt_bdaddr_t *)local_addr);
            }
            break;
        }
        case BLE_ADV_RPA_OR_PUB:
        case BLE_ADV_RPA_OR_RND:
        {
            custom->localAddrType = type + (BLE_ADV_PUBLIC_STATIC - BLE_OWN_PUBLIC);
            if (local_addr)
            {
                custom->localAddr = *((bt_bdaddr_t *)local_addr);
            }
            break;
        }
        default:
        {
            RUNTIME_ASSERT(0, "UNKNOWN ADDR TYPE %d", type);
            break;
        }
    }

    if (peer_addr)
    {
        custom->peerAddr = *peer_addr;
    }

    custom->tx_power_dbm = tx_power_dbm;
    custom->advUserInterval = adv_interval;
    custom->PeriodicIntervalMin = 0;
    custom->PeriodicIntervalMax = 0;
    custom->advType = adv_type;
    custom->advMode = adv_mode;

    if (adv_data && adv_data_size)
    {
        gap_dt_add_raw_data(&custom->adv_data, adv_data, adv_data_size);
    }

    if (scan_rsp_data && scan_rsp_data_size)
    {
        gap_dt_add_raw_data(&custom->scan_rsp_data, scan_rsp_data, scan_rsp_data_size);
    }

    bt_exec_async_1(false, app_ble_custom_adv_write_param_impl, bt_alloc_param(custom));
}

void app_ble_custom_adv_write_data(BLE_ADV_ACTIVITY_USER_E actv_user,
                                   bool is_custom_adv_flags,
                                   BLE_ADV_ADDR_TYPE_E type,
                                   const uint8_t *local_addr,
                                   const ble_bdaddr_t *peer_addr,
                                   uint32_t adv_interval,
                                   BLE_ADV_TYPE_E adv_type,
                                   ADV_MODE_E adv_mode,
                                   int8_t tx_power_dbm,
                                   const uint8_t *adv_data, uint8_t adv_data_size,
                                   const uint8_t *scan_rsp_data, uint8_t scan_rsp_data_size)
{
    app_ble_custom_adv_write_param(actv_user, USER_BLE_CUSTOMER_0 + (uint8_t)(actv_user - BLE_ADV_ACTIVITY_USER_0),
                                   is_custom_adv_flags, type, local_addr,
                                   peer_addr, adv_interval, adv_type, adv_mode,
                                   tx_power_dbm, adv_data, adv_data_size,
                                   scan_rsp_data, scan_rsp_data_size, BLE_ADV_USAGE_LE_TRANSPARENT);
}

void app_ble_custom_adv_set_filter_policy(BLE_ADV_ACTIVITY_USER_E actv_user, uint8_t filter_policy)
{
    DEBUG_VERBOSE(0, "%s user %d, filter policy %d", __func__, actv_user, filter_policy);

    if (actv_user >= BLE_ADV_ACTIVITY_USER_NUM)
    {
        return;
    }

    bt_exec_async_2(false, app_ble_custom_adv_set_policy_impl,
                    bt_fixed_param(actv_user), bt_fixed_param(filter_policy));
}

void app_ble_custom_adv_start(BLE_ADV_ACTIVITY_USER_E actv_user)
{
    DEBUG_VERBOSE(0, "%s user %d", __func__, actv_user);

    if (actv_user >= BLE_ADV_ACTIVITY_USER_NUM)
    {
        return;
    }

    bt_exec_async_2(false, app_ble_custom_adv_enable_impl,
                    bt_fixed_param(actv_user), bt_fixed_param(true));
}

void app_ble_custom_adv_stop(BLE_ADV_ACTIVITY_USER_E actv_user)
{
    DEBUG_VERBOSE(0, "%s user %d", __func__, actv_user);

    if (actv_user >= BLE_ADV_ACTIVITY_USER_NUM)
    {
        return;
    }

    bt_exec_async_2(false, app_ble_custom_adv_enable_impl,
                    bt_fixed_param(actv_user), bt_fixed_param(false));
}

bool app_ble_custom_adv_is_enabled(BLE_ADV_ACTIVITY_USER_E actv_user)
{
    return customer_adv_env.param[actv_user].user_enable;
}

void app_ble_custom_adv_clear_enabled_flag(BLE_ADV_ACTIVITY_USER_E actv_user)
{
    customer_adv_env.param[actv_user].user_enable = false;
}

void app_ble_custom_adv_evt_cb_register(app_ble_custom_adv_event_func cb)
{
    customer_adv_env.adv_evt_func = cb;
}

static bool app_custom_adv_activity_prepare(BLE_ADV_ACTIVITY_USER_E actv_user, ble_adv_activity_t *adv)
{
    CUSTOMER_ADV_PARAM_T *custom = NULL;
    app_ble_adv_data_param_t custom_adv_data = {0};
    bt_bdaddr_t zero_addr = {{0}};
    bool legacy_adv = false;
    bool connectable = false;
    bool scannable = false;
    bool directed = false;

    custom = customer_adv_env.param + actv_user;

    if (!custom->user_enable)
    {
        return false;
    }

    if (custom->adv_user == USER_INUSE)
    {
        custom->adv_user = USER_BLE_CUSTOMER_0 + (actv_user - BLE_ADV_ACTIVITY_USER_0);
    }

    adv->user = custom->adv_user;

    if (custom->filter_pol != 0)
    {
        adv->adv_param.policy = custom->filter_pol;
    }
    else
    {
        adv->adv_param.policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    }

    legacy_adv = (custom->advMode == ADV_MODE_LEGACY);
    connectable = (custom->advType != ADV_TYPE_NON_CONN_SCAN && custom->advType != ADV_TYPE_NON_CONN_NON_SCAN);
    scannable = (custom->advType == ADV_TYPE_UNDIRECT || custom->advType == ADV_TYPE_NON_CONN_SCAN || custom->advType == ADV_TYPE_CONN_EXT_ADV);
    directed = (custom->advType == ADV_TYPE_DIRECT_LDC || custom->advType == ADV_TYPE_DIRECT_HDC);

    adv->adv_param.connectable = connectable;
    adv->adv_param.scannable = scannable;
    adv->adv_param.directed_adv = directed;
    adv->adv_param.high_duty_directed_adv = (custom->advType == ADV_TYPE_DIRECT_HDC);
    adv->adv_param.use_legacy_pdu = legacy_adv;
    adv->adv_param.include_tx_power_data = true;
    adv->adv_param.own_addr_use_rpa = (custom->localAddrType > BLE_OWN_RANDOM);
    adv->adv_param.use_fake_btc_rpa_when_no_irk_exist = true;
    adv->adv_param.peer_type = (bt_addr_type_t)custom->peerAddr.addr_type;
    adv->adv_param.peer_addr = *(bt_bdaddr_t *)custom->peerAddr.addr;
    adv->adv_param.duration_10ms = custom->duration / 10;
    adv->adv_param.max_ext_adv_evts = custom->max_adv_evts;

    if (custom->advUserInterval)
    {
        adv->custom_adv_interval_ms = custom->advUserInterval;
    }

    if (memcmp(&custom->localAddr, &zero_addr, sizeof(bt_bdaddr_t)) != 0)
    {
        adv->adv_param.use_custom_local_addr = true;
        adv->adv_param.custom_local_addr = custom->localAddr;
    }

    app_ble_set_adv_tx_power_dbm(adv, custom->tx_power_dbm);

    if (custom->withFlags && !gap_dt_buf_find_type(&custom->adv_data, GAP_DT_FLAGS, 0))
    {
        app_ble_dt_set_flags(&adv->adv_param, false); // add ad flags if custom does not provided
    }

    custom_adv_data.adv_data = gap_dt_buf_data(&custom->adv_data);
    custom_adv_data.adv_data_len = gap_dt_buf_len(&custom->adv_data);
    custom_adv_data.scan_rsp_data = gap_dt_buf_data(&custom->scan_rsp_data);
    custom_adv_data.scan_rsp_len = gap_dt_buf_len(&custom->scan_rsp_data);

    if (legacy_adv == true || connectable == true)
    {
        gap_dt_add_raw_data(&adv->adv_param.adv_data, custom_adv_data.adv_data, custom_adv_data.adv_data_len);

        if (custom->withName)
        {
            app_ble_dt_set_local_name(&adv->adv_param, NULL);
        }
    }

    if (legacy_adv == true || scannable == true)
    {
        gap_dt_add_raw_data(&adv->adv_param.scan_rsp_data, custom_adv_data.scan_rsp_data, custom_adv_data.scan_rsp_len);
    }

    return true;
}

static bool app_custom_0_user_adv_prepare(ble_adv_activity_t *adv)
{
    return app_custom_adv_activity_prepare(BLE_ADV_ACTIVITY_USER_0, adv);
}

static bool app_custom_1_user_adv_prepare(ble_adv_activity_t *adv)
{
    return app_custom_adv_activity_prepare(BLE_ADV_ACTIVITY_USER_1, adv);
}

static bool app_custom_2_user_adv_prepare(ble_adv_activity_t *adv)
{
    return app_custom_adv_activity_prepare(BLE_ADV_ACTIVITY_USER_2, adv);
}

#ifdef IS_BLE_ACTIVITY_COUNT_MORE_THAN_THREE
static bool app_custom_3_user_adv_prepare(ble_adv_activity_t *adv)
{
    return app_custom_adv_activity_prepare(BLE_ADV_ACTIVITY_USER_3, adv);
}
#endif

static void app_ble_cusotm_register_adv_activity(BLE_ADV_ACTIVITY_USER_E actv_user)
{
    ble_adv_activity_t *adv = NULL;

    if (customer_adv_env.registed_bf & CO_BIT_MASK(actv_user))
    {
        return;
    }

    app_ble_adv_activity_func adv_activity_func[4] = {app_custom_0_user_adv_prepare,
                                                      app_custom_1_user_adv_prepare,
                                                      app_custom_2_user_adv_prepare
                                                     };

#ifdef IS_BLE_ACTIVITY_COUNT_MORE_THAN_THREE
    adv_activity_func[3] = app_custom_3_user_adv_prepare;
#endif

    uint8_t adv_handle = app_ble_get_adv_hdl_by_user(customer_adv_env.param[actv_user].adv_user);

    if (adv_handle == BLE_BASIC_ADV_HANDLE)
    {
        adv_handle = BLE_CUSTOMER0_ADV_HANDLE + actv_user;
    }

    adv = app_ble_register_advertising(adv_handle, customer_adv_env.usage[actv_user],
                                       adv_activity_func[actv_user]);

    if (adv == NULL)
    {
        DEBUG_ERROR(0, "%s actv %d hdl %d", __func__, actv_user, adv_handle);
        return;
    }

    customer_adv_env.registed_bf |= CO_BIT_MASK(actv_user);
}

void app_ble_custom_init(void)
{
    if (customer_adv_env.ble_custom_inited == false)
    {
        memset(&customer_adv_env, 0, sizeof(customer_adv_env));
        memset(customer_adv_env.usage, BLE_GAP_ADV_USAGE_MAX,
               sizeof(customer_adv_env.usage));
        customer_adv_env.ble_custom_inited = true;
    }
}

void app_ble_custom_deinit(void)
{
    uint8_t actv_user = 0;

    if (customer_adv_env.ble_custom_inited == false)
    {
        return;
    }

    for (actv_user = 0; actv_user < BLE_ADV_ACTIVITY_USER_NUM; actv_user++)
    {
        app_ble_unregister_advertising(BLE_CUSTOMER0_ADV_HANDLE + actv_user);
    }

    customer_adv_env.ble_custom_inited = false;
}

#define APP_DEMO_DATA0 "\x02\x01\x06\x03\x18\x04\xFE"
#define APP_DEMO_DATA0_LEN (7)
#define APP_DEMO_DATA1 "\x02\x01\x06\x37\xFF\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00\x03\xFE\x00"
#define APP_DEMO_DATA1_LEN (59)
#define APP_DEMO_DATA2 "\x02\x01\x18\x03\x19\x03\xFE"
#define APP_DEMO_DATA2_LEN (7)

void app_ble_start_three_adv_test(void)
{
    uint8_t adv_addr_set[6]  = {0x66, 0x34, 0x33, 0x23, 0x22, 0x11};

    app_ble_custom_adv_write_data(BLE_ADV_ACTIVITY_USER_0,
                                  true,
                                  BLE_ADV_PUBLIC_STATIC,
                                  NULL,
                                  NULL,
                                  100,
                                  ADV_TYPE_UNDIRECT,
                                  ADV_MODE_LEGACY,
                                  -5,
                                  (uint8_t *)APP_DEMO_DATA0, APP_DEMO_DATA0_LEN,
                                  NULL, 0);
    app_ble_custom_adv_start(BLE_ADV_ACTIVITY_USER_0);

    app_ble_custom_adv_write_data(BLE_ADV_ACTIVITY_USER_1,
                                  true,
                                  BLE_ADV_PRIVATE_STATIC,
                                  (uint8_t *)adv_addr_set,
                                  NULL,
                                  160,
                                  ADV_TYPE_CONN_EXT_ADV,
                                  ADV_MODE_EXTENDED,
                                  12,
                                  (uint8_t *)APP_DEMO_DATA1, APP_DEMO_DATA1_LEN,
                                  (uint8_t *)APP_DEMO_DATA1, APP_DEMO_DATA1_LEN);
    app_ble_custom_adv_start(BLE_ADV_ACTIVITY_USER_1);

    app_ble_custom_adv_write_data(BLE_ADV_ACTIVITY_USER_2,
                                  true,
                                  BLE_ADV_RPA_OR_PUB,
                                  NULL,
                                  NULL,
                                  200,
                                  ADV_TYPE_UNDIRECT,
                                  ADV_MODE_LEGACY,
                                  12,
                                  (uint8_t *)APP_DEMO_DATA2, APP_DEMO_DATA2_LEN,
                                  NULL, 0);
    app_ble_custom_adv_start(BLE_ADV_ACTIVITY_USER_2);
}
