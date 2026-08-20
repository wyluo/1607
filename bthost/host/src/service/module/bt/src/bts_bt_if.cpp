/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "app_bt.h"
#include "bts_bt_if.h"
#include "bts_bt_conn.h"
#include "bts_tws_conn.h"
#include "bt_if.h"
#include "bthost_logger.h"
#include "audio_policy.h"
#include "factory_section.h"
#include "nvrecord_env.h"

bool bts_bt_if_has_any_dev_link_connecting(void)
{
    return bts_bt_conn_any_dev_connecting();
}

bool bts_bt_if_is_dev_link_connecting(const bt_bdaddr_t* addr)
{
    return bts_bt_conn_is_dev_connecting(addr);
}

bool bts_bt_if_is_any_profile_connecting(void)
{
    return bts_bt_conn_is_any_profile_connecting();
}

bool bts_bt_if_is_profile_connecting(const bt_bdaddr_t *addr)
{
    return bts_bt_conn_is_profile_connecting(addr);
}

bool bts_bt_if_has_any_dev_link_connected(void)
{
    return bts_bt_conn_has_any_dev_acl_link_connected();
}

ibrt_status_t bts_bt_if_dev_connect_all_profiles(const bt_bdaddr_t *addr)
{
    return bts_bt_conn_dev_connect_all_profiles(addr);
}

bool bts_bt_if_dev_any_basic_profiles_exits(const bt_bdaddr_t *addr)
{
    return bts_bt_conn_dev_any_basic_profiles_exits(addr);
}

ibrt_link_mode_e bts_bt_if_get_dev_link_mode(void* addr)
{
    return bts_bt_conn_get_dev_link_mode(addr);
}

bool bts_bt_if_is_dev_link_connected(const bt_bdaddr_t *p_dev_addr)
{
    return bts_bt_conn_dev_acl_link_connected(p_dev_addr);
}

uint8_t bts_bt_if_get_dev_list(bt_bdaddr_t *addr_list)
{
    return bts_bt_conn_get_dev_list(addr_list);
}

uint8_t bts_bt_if_get_dev_connected_list(bt_bdaddr_t *addr_list)
{
    return bts_bt_conn_get_dev_connected_list(addr_list);
}

uint8_t bts_bt_if_get_dev_acl_connected_count()
{
    return bts_bt_conn_get_dev_acl_connected_count();
}

uint8_t bts_bt_if_get_dev_acl_connecting_count()
{
    return bts_bt_conn_get_dev_acl_connecting_count();
}



uint32_t bts_bt_if_get_dev_constate(const bt_bdaddr_t *addr)
{
    return bts_bt_conn_get_dev_constate(addr);
}

uint16_t bts_bt_if_get_dev_acl_handle(const bt_bdaddr_t* addr)
{
    return app_ibrt_conn_get_dev_acl_handle(addr);
}

void bts_bt_if_dev_disconnect_all_links()
{
    bts_bt_conn_dev_disconnect_all_links();
}

ibrt_status_t bts_bt_if_dev_cancel_create_connection(const bt_bdaddr_t *addr)
{
    return bts_bt_conn_dev_cancel_create_connection(addr);
}

ibrt_status_t bts_bt_if_dev_disconnect_acl_link(const bt_bdaddr_t *addr)
{
    return bts_bt_conn_dev_disconnect_acl_link(addr, NULL);
}

bt_status_t bts_bt_if_dev_link_exit_sniff_mode(const bt_bdaddr_t *p_dev_addr)
{
    return bts_bt_conn_dev_link_exit_sniff_mode(p_dev_addr);
}

ibrt_conn_acl_state bts_bt_if_get_dev_acl_state(const bt_bdaddr_t* addr)
{
    return bts_bt_conn_get_dev_acl_state(addr);
}

void bts_bt_if_register_vender_ll_monitor_handle(void (*fn)(uint16_t handle, uint8_t ser))
{
    app_hci_vender_register_ll_monitor_handle(fn);
}

void bts_bt_if_register_gfps_cbs(const bts_bt_to_gfps_cbs_t *cb)
{
    bts_bt_conn_register_gfps_cbs(cb);
}

void bts_bt_if_a2dp_foreward_streaming_set_delay(uint16_t delayMs)
{
#ifdef BT_A2DP_SUPPORT
    uint8_t device_id = app_bt_audio_get_curr_a2dp_device();
    if(BT_DEVICE_INVALID_ID == device_id){
        device_id = BT_DEVICE_ID_1;
    }

    app_bt_call_func_in_bt_thread((uint32_t) device_id, (uint32_t) delayMs, 0, 0,\
            (uint32_t) btif_a2dp_set_sink_delay);
#endif
}

void app_ibrt_if_prevent_sniff_set(uint8_t *p_mobile_addr, uint16_t prv_sniff_bit)
{
    struct bt_defer_param_t param_a = bt_alloc_param_size(p_mobile_addr, 6);
    struct bt_defer_param_t param_b = bt_fixed_param((uint32_t)prv_sniff_bit);
    bt_exec_async_2(false, (uint32_t)bts_bt_conn_prevent_sniff_set, param_a, param_b);
}

void app_ibrt_if_prevent_sniff_clear(uint8_t *p_mobile_addr, uint16_t prv_sniff_bit)
{
    struct bt_defer_param_t param_a = bt_alloc_param_size(p_mobile_addr, 6);
    struct bt_defer_param_t param_b = bt_fixed_param((uint32_t)prv_sniff_bit);
    bt_exec_async_2(false, (uint32_t)bts_bt_conn_prevent_sniff_clear, param_a, param_b);
}

void bts_bt_if_update_audio_chnl_sel(uint32_t audio_chnl)
{
    bts_bt_conn_get_ctrl()->audio_chnl_sel = audio_chnl;
}

uint32_t bts_bt_if_get_audio_chnl_sel(void)
{
    return bts_bt_conn_get_ctrl()->audio_chnl_sel;
}

bt_status_t bts_bt_if_update_local_bt_addr(uint8_t* pBtAddr)
{
    return app_tws_update_local_bt_addr(pBtAddr);
}

void  bts_bt_if_big_little_switch(uint8_t *in, uint8_t *out, uint8_t len)
{
    for (int i = 0; i < len; i++)
    {
        out[i] = in[len - i - 1];
    }
}

void bts_bt_if_write_bt_local_big_little_switch_address(uint8_t* btAddr)
{
    bt_bdaddr_t tmpBtAddr;
    bts_bt_if_big_little_switch(btAddr, tmpBtAddr.address, 6);
    btAddr = tmpBtAddr.address;

    uint8_t* currentBtAddr = factory_section_get_bt_address();
    RUNTIME_ASSERT(currentBtAddr, "%s: Bad bt address", __func__);
    if (memcmp(currentBtAddr, btAddr, BD_ADDR_LEN))
    {
        nv_record_rebuild(NV_REBUILD_SDK_ONLY);
        uint8_t *bt_local_addr = bts_tws_get_ctrl()->local_addr.address;
        memcpy(bt_local_addr, btAddr, BD_ADDR_LEN);
        factory_section_set_bt_address(btAddr);

        app_tws_update_local_bt_addr(btAddr);
    }
}

void bts_bt_if_write_ble_local_big_little_switch_address(uint8_t* bleAddr)
{
    bt_bdaddr_t tmpBleAddr;
    bts_bt_if_big_little_switch(bleAddr, tmpBleAddr.address, 6);
    bleAddr = tmpBleAddr.address;

    uint8_t* currentBleAddr = factory_section_get_ble_address();
    RUNTIME_ASSERT(currentBleAddr, "%s: Bad ble address", __func__);
    if (memcmp(currentBleAddr, bleAddr, BD_ADDR_LEN))
    {
        nv_record_rebuild(NV_REBUILD_SDK_ONLY);
        uint8_t *bt_local_addr = bts_tws_get_ctrl()->local_addr.address;
        memcpy(bt_local_addr, bleAddr, BD_ADDR_LEN);
        factory_section_set_ble_address(bleAddr);

        app_tws_update_local_ble_addr(bleAddr);
    }
}

static bt_bdaddr_t tmpLocalBtAddr;
static bt_bdaddr_t tmpPeerBtAddr;
static bt_bdaddr_t tmpLocalBleAddr;

uint8_t *bts_bt_if_get_bt_local_big_little_switch_address(void)
{
    uint8_t* localBtAddr = factory_section_get_bt_address();
    bts_bt_if_big_little_switch(localBtAddr, tmpLocalBtAddr.address, 6);
    return tmpLocalBtAddr.address;
}

uint8_t *bts_bt_if_get_ble_local_big_little_switch_address(void)
{
    uint8_t* localBleAddr = factory_section_get_ble_address();
    bts_bt_if_big_little_switch(localBleAddr, tmpLocalBleAddr.address, 6);
    return tmpLocalBleAddr.address;
}

uint8_t *bts_bt_if_get_bt_peer_big_little_switch_address(void)
{
    struct nvrecord_env_t *nvrecord_env;
    nv_record_env_get(&nvrecord_env);
    bts_bt_if_big_little_switch(nvrecord_env->ibrt_mode.record.bdAddr.address, tmpPeerBtAddr.address, 6);
    return tmpPeerBtAddr.address;
}

void bts_bt_if_profile_connect(uint8_t device_id, int profile_id, uint32_t extra_data)
{
    app_ibrt_internal_profile_connect(device_id, profile_id, extra_data);
}

void bts_bt_if_profile_disconnect(uint8_t device_id, int profile_id)
{
    app_ibrt_internal_profile_disconnect(device_id, profile_id);
}

void bts_bt_if_hold_background_switch(void)
{
#ifdef BT_HFP_SUPPORT
    bts_bt_conn_hold_background_switch();
#endif
}

#ifndef BT_SVC_MODULE_TWS_ENABLED
bool bts_ui_role_is_slave(void)
{
    return false;
}

void bts_core_set_ui_role(uint8_t ui_role)
{

}

btif_connection_role_t bts_tws_if_get_tws_link_bt_role(void)
{
    return BTIF_BCR_UNKNOWN;
}

bool bts_tws_if_is_tws_link_connected(void)
{
    return false;
}

bool bts_tws_if_is_tws_addr(const uint8_t* pBdAddr)
{
    return false;
}

#endif

#ifndef BT_SVC_MODULE_IBRT_ENABLED
bool bts_ibrt_conn_is_profile_exchanged(const bt_bdaddr_t *addr)
{
    return false;
}

bool bts_ibrt_conn_is_ibrt_connected(const bt_bdaddr_t *addr)
{
    return false;
}

bool bts_ibrt_conn_is_ibrt_link_connected(const bt_bdaddr_t *p_dev_addr)
{
    return false;
}

bool app_ibrt_sync_a2dp_status_onprocess(const bt_bdaddr_t *p_mobile_addr)
{
    return false;
}
#endif
