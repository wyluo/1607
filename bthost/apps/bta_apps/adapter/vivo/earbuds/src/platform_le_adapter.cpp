/***************************************************************************
 *
 * Copyright 2023-2030 BES.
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
#if (BLE_HOST_SUPPORT)
#include "platform_le_adapter.h"
#include "platform_lea_adapter.h"
#include "nvrecord_ble.h"
#include "bt_drv_reg_op.h"
#include "bta_ble_api.h"
ada_le_env_t ada_le_env = {0};
/* INTERNAL CALLBACKS */
static custom_base_bt_std_addr_t ada_le_get_bdaddr_by_conidx(uint8_t conidx)
{
    ble_bdaddr_t addr_le = {{0}};
    custom_base_bt_std_addr_t hanset_addr = {0};
    bta_ble_get_addr_by_conidx(conidx, &addr_le);
    custom_base_little_endian_to_bdaddr(&hanset_addr,addr_le.addr);
    return hanset_addr;
}
void ada_le_adapter_ble_global_handler_ind(bt_ble_conn_evt_t *event, void *)
{
    if (BT_BLE_LINK_CONNECTED_EVENT == event->evt_type)
    {
        uint8_t conidx = (event->p.connect_handled.conidx & 0xF);
        ada_le_env.rpa_addr_used[conidx] = event->p.connect_handled.peer_bdaddr.addr_type != 0;
        custom_base_little_endian_to_bdaddr(&ada_le_env.rpa_addr,event->p.connect_handled.peer_bdaddr.addr);
        if (ada_le_env.ada_evt_cb.le_acl_connected_event_report != NULL)
        {
            ada_le_env.ada_evt_cb.le_acl_connected_event_report(event->p.connect_handled.peer_bdaddr.addr_type,
                                                                ada_le_env.rpa_addr);
        }
    }
    else if (BT_BLE_DISCONNECT_EVENT  == event->evt_type)
    {
        uint8_t conidx = (event->p.disconnect_handled.conidx & 0xF);
        ada_le_env.rpa_addr_used[conidx] = false;
        custom_base_little_endian_to_bdaddr(&ada_le_env.rpa_addr,event->p.disconnect_handled.peer_bdaddr.addr);
        if (ada_le_env.ada_evt_cb.le_acl_disconnected_event_report != NULL)
        {
            ada_le_env.ada_evt_cb.le_acl_disconnected_event_report(event->p.disconnect_handled.peer_bdaddr.addr_type,
                                                                   ada_le_env.rpa_addr,
                                                                   (custom_base_bt_hci_result_e)event->p.disconnect_handled.errCode);
        }
    }
    else if (BT_BLE_CONNECT_ENCRYPT_EVENT == event->evt_type)
    {
        if (ada_le_env.ada_evt_cb.le_acl_encrypted_event_report != NULL)
        {
            ada_le_env.ada_evt_cb.le_acl_encrypted_event_report();
        }
    }
    else if (BT_BLE_CONN_PARAM_UPDATE_REQ_EVENT == event->evt_type)
    {
        if (ada_le_env.ada_evt_cb.le_acl_conn_intv_updated_by_phone_event_report != NULL)
        {
            ada_le_env.ada_evt_cb.le_acl_conn_intv_updated_by_phone_event_report(ada_le_get_bdaddr_by_conidx(event->p.conn_param_update_req_handled.conidx),
                                                                                 event->p.conn_param_update_req_handled.intv_min);
        }
    }
    else if (BT_BLE_RPA_ADDR_PARSED_EVENT == event->evt_type)
    {
        if (ada_le_env.ada_evt_cb.le_acl_addr_resolved_event_report != NULL)
        {
            custom_base_bt_std_addr_t random_addr = {0};
            custom_base_bt_std_addr_t public_addr = {0};
            custom_base_little_endian_to_bdaddr(&random_addr,event->p.random_addr_resolved_handled.random_addr.address);
            custom_base_little_endian_to_bdaddr(&public_addr,event->p.random_addr_resolved_handled.resolved_addr.address);
            ada_le_env.ada_evt_cb.le_acl_addr_resolved_event_report(random_addr, public_addr);
        }
    }
    else if (BT_BLE_SMP_PAIRING_CMP_EVENT == event->evt_type)
    {
        if (ada_le_env.ada_evt_cb.le_acl_addr_resolved_event_report != NULL)
        {
            uint8_t conidx = (event->p.pairing_cmp_handled.conidx & 0xF);
            if (ada_le_env.rpa_addr_used[conidx] == true)
            {
                custom_base_bt_std_addr_t public_addr = {0};
                custom_base_little_endian_to_bdaddr(&public_addr,event->p.pairing_cmp_handled.responde.identity_address.addr);
                ada_le_env.ada_evt_cb.le_acl_addr_resolved_event_report(ada_le_env.rpa_addr,public_addr);
            }
        }
    }
    else if (BT_BLE_CREDIT_BASED_CONN_REQ_EVENT == event->evt_type)
    {
        if (ada_le_env.ada_evt_cb.le_acl_eatt_connected_event_report != NULL)
        {
            ada_le_env.ada_evt_cb.le_acl_eatt_connected_event_report();
        }
    }
}
uint8_t ada_bt_le_get_conidx_by_addr(custom_base_bt_std_addr_t addr)
{
    uint8_t conidx = BT_INVALID_DEVICE_ID;
    custom_bt_arry_addr_type_t handset_addr = {{0}};
    custom_base_bdaddr_to_little_endian(&addr,handset_addr.addr);

    ble_bdaddr_t addr_le = {{0}};

    for (conidx = 0; conidx < BLE_CONNECTION_MAX; conidx++)
    {
        bta_ble_get_addr_by_conidx(conidx, &addr_le);

        if (memcmp(&addr_le, &handset_addr, sizeof(addr_le)) == 0)
        {
            return conidx;
        }
    }

    return BT_INVALID_DEVICE_ID;
}
// 以下为执行 sdk的函数
/**
 * @Description: LE 设置广播相关的参数，包括广播类型、广播类容等  【入参： 1、广播相关参数，详情看结构体 BLE_ADV_PARAM_T】
 * @brief:根据参数param的成员adv_user，来确定当前这个广播设置属于什么广播类型，比如adv_user为USER_VIVO_FASTPAIR，
 * 意味着当前的广播是vfp广播，需要在SDK中新增/维护一个对应的广播实例，并填充param数据，当再调用vivo_adp_bt_le_adv_start的参数为USER_VIVO_FASTPAIR时，
 * 将此广播打开。如果再次调用此函数，当adv_user为USER_SWIFT时，需要在SDK中新增/维护一个对应的广播实例。如果也start这个广播。
 * USER_VIVO_FASTPAIR和USER_SWIFT这两个广播，需要交替同时执行。
 * @param  BLE_ADV_PARAM_T *param
 * @参数类型解释
 *
 * @return {*}
 */
uint8_t ada_bt_le_get_actv_user_by_adv_user(custom_base_bt_ble_adv_user_e adv_user)
{
    uint8_t i = 0;
    for (i = 0; i < ADA_ACTV_ADV_MAX_NUM; i++)
    {
        if (ada_le_env.adv_actv_map[i] == adv_user)
        {
            return i;
        }
    }
    return ADA_ACTV_ADV_MAX_NUM;
}
uint8_t ada_bt_le_set_actv_user_by_adv_user(custom_base_bt_ble_adv_user_e adv_user)
{
    uint8_t i = ada_bt_le_get_actv_user_by_adv_user(adv_user);
    if (i < ADA_ACTV_ADV_MAX_NUM)
    {
        return i;
    }
    for (i = 0; i < ADA_ACTV_ADV_MAX_NUM; i++)
    {
        if (ada_le_env.adv_actv_map[i] == 0)
        {
            ada_le_env.adv_actv_map[i] = adv_user;
            return i;
        }
    }
    return ADA_ACTV_ADV_MAX_NUM;
}
void ada_le_adapter_init(void)
{
    if (ada_le_env.initilized == true)
    {
        return;
    }
    if ((int)BT_BLE_GAP_ADV_USER_NUM != (int)CUSTOM_BLE_ADV_USER_NUM)
    {
        return;
    }
    ada_le_env.initilized = true;
    bta_ble_register_event_callback(ada_le_adapter_ble_global_handler_ind);
    bta_ble_deregister_adv(BT_BLE_GAP_ADV_USER_INTERCONNECTION);
}
void ada_le_adapter_deinit(void)
{
    if (ada_le_env.initilized == false)
    {
        return;
    }
    ada_le_env.initilized = false;
    bta_ble_unregister_event_callback(ada_le_adapter_ble_global_handler_ind);
}
#endif /* BLE_HOST_SUPPORT */