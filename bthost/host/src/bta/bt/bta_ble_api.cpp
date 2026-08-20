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
#ifdef BLE_HOST_SUPPORT

#include "bta_ble_api.h"

#include "bts_ble_api.h"

#include "gap_service.h"
#include "bthost_logger.h"
#include "bluetooth_nv_mgr.h"

/*
 * ENVIRONMENT
*/

/*
 * FUNCTIONS
*/
void bta_ble_register_event_callback(bt_ble_core_evt_handler_func cb)
{
    bts_ble_gap_core_event_handler_register(cb);
}

void bta_ble_unregister_event_callback(bt_ble_core_evt_handler_func cb)
{
    bts_ble_gap_core_event_handler_unregister(cb);
}

bool bta_ble_get_addr_by_conidx(uint8_t conidx, ble_bdaddr_t *addr)
{
    return bts_ble_gap_get_peer_solved_addr(conidx, addr);
}

bool bta_ble_get_addr_by_conhdl(uint16_t conhdl, ble_bdaddr_t *addr)
{
    uint8_t conidx = bts_ble_gap_get_conidx_by_conhdl(conhdl);
    return bts_ble_gap_get_peer_solved_addr(conidx, addr);
}

uint16_t bta_ble_get_conhdl_by_conidx(uint8_t conidx)
{
    return bts_ble_gap_get_conhdl_by_conidx(conidx);
}

bool bta_ble_is_connection_on_by_addr(const ble_bdaddr_t *addr)
{
    uint8_t conidx = bts_ble_get_conidx_by_addr(addr);
    return bts_ble_gap_is_connection_on(conidx);
}

int bta_ble_disconnect(const ble_bdaddr_t *addr)
{
    uint8_t conidx = bts_ble_get_conidx_by_addr(addr);
    bts_ble_gap_start_disconnect(conidx);
    return 0;
}

int bta_ble_disconnect_all(void)
{
    bts_ble_gap_disconnect_all();
    return 0;
}

int bta_ble_set_device_config(const bt_ble_dev_cfg_t *p_cfg)
{
    bts_ble_set_device_config(p_cfg);
    return 0;
}

int bta_ble_set_local_name(const char *name, uint8_t len)
{
    bts_ble_set_local_name(name, len);
    return 0;
}

int bta_ble_get_local_name(char *name_buf, uint8_t buf_len)
{
    bts_ble_get_local_name(name_buf, buf_len);
    return 0;
}

int bta_ble_set_local_addr(const ble_bdaddr_t *addr)
{
    bts_ble_gap_set_public_address((bt_bdaddr_t *)addr);
    return 0;
}

int bta_ble_get_local_addr(ble_bdaddr_t *addr)
{
    bts_ble_get_local_addr(addr);
    return 0;
}

int bta_ble_custom_adv_write_info(bt_ble_gap_cus_adv_param_t *param)
{
    bts_ble_gap_custom_adv_write_data(param);
    return 0;
}

int bta_ble_custom_adv_start(bt_ble_gap_adv_activity_t actv_user)
{
    bts_ble_gap_custom_adv_start(actv_user);
    return 0;
}

int bta_ble_custom_adv_stop(bt_ble_gap_adv_activity_t actv_user)
{
    bts_ble_gap_custom_adv_stop(actv_user);
    return 0;
}

int bta_ble_custom_adv_evt_cb_register(bt_ble_custom_adv_event_func cb)
{
    bts_ble_gap_custom_adv_evt_cb_register(cb);
    return 0;
}

bool bta_ble_custom_adv_is_enabled(bt_ble_gap_adv_activity_t actv_user)
{
    return bts_ble_gap_custom_adv_is_enabled(actv_user);
}

int bta_ble_get_local_irk(bt_ble_gap_irk_t *irk)
{
    DEBUG_VERBOSE(0, "%s", __func__);
    bts_ble_gap_get_local_irk(irk);
    return 0;
}

int bta_ble_get_peer_irk_by_addr(const ble_bdaddr_t *addr, bt_ble_gap_irk_t *irk)
{
    DEBUG_VERBOSE(0, "%s", __func__);
    bts_ble_gap_get_peer_irk_by_addr(addr, irk);
    return 0;
}

int bta_ble_add_resolving_list(uint8_t count, const bt_ble_resolving_item_t *item_list)
{
    DEBUG_VERBOSE(0, "%s", __func__);
    bts_ble_gap_set_rpa_list(count, item_list);
    return 0;
}

int bta_ble_clear_resolving_list(void)
{
    DEBUG_VERBOSE(0, "%s", __func__);
    bts_ble_gap_clear_rpa_list();
    return 0;
}

int bta_ble_add_filter_accept_list(uint8_t count, const ble_bdaddr_t *addr_list)
{
    DEBUG_VERBOSE(0, "%s", __func__);
    bts_ble_gap_set_white_list(addr_list, count);
    return 0;
}

int bta_ble_clear_filter_accept_list(void)
{
    DEBUG_VERBOSE(0, "%s", __func__);
    bts_ble_gap_clear_white_list();
    return 0;
}

int bta_ble_update_conn_param(const ble_bdaddr_t *addr, uint32_t min_intv_ms, uint32_t max_intv_ms,
                              uint32_t superv_timeout_ms, uint16_t max_latency)
{
    uint8_t conidx = 0;

    if (addr == NULL)
    {
        for (conidx = 0; conidx < BLE_CONNECTION_MAX; conidx++)
        {
            bts_ble_gap_update_conn_param(conidx, min_intv_ms, max_intv_ms, superv_timeout_ms, max_latency);
        }
    }
    else
    {
        conidx = bts_ble_get_conidx_by_addr(addr);
        bts_ble_gap_update_conn_param(conidx, min_intv_ms, max_intv_ms, superv_timeout_ms, max_latency);
    }

    return 0;
}

uint16_t bta_ble_get_conn_interval(const ble_bdaddr_t *addr)
{
    uint8_t conidx = bts_ble_get_conidx_by_addr(addr);
    return bts_ble_gap_get_conn_interval(conidx);
}

int bta_ble_remove_bond_info(const ble_bdaddr_t *addr)
{
    bluetooth_nv_mgr_ble_record_del(BLE_NV_REC_DEL_BY_USER_BTA, addr->addr);
    return 0;
}

int bta_ble_send_pairing_rsp(const ble_bdaddr_t *addr, const bt_pairing_reqiure_t *require, uint8_t error)
{
    uint8_t conidx = bts_ble_get_conidx_by_addr(addr);
    return bts_ble_gap_send_pairing_response(conidx, require, error);
}

int bta_ble_start_authentication(const ble_bdaddr_t *addr, const bt_pairing_reqiure_t *require)
{
    uint8_t conidx = bts_ble_get_conidx_by_addr(addr);
    return bts_ble_gap_start_authentication(conidx, require);
}

int bta_ble_send_user_input_rsp(const ble_bdaddr_t *addr,
                                bt_ble_smp_input_type_e type, const bt_ble_smp_input_t *p_input)
{
    uint8_t conidx = bts_ble_get_conidx_by_addr(addr);
    return bts_ble_gap_send_input_data_confirm(conidx, type, p_input);
}

int bta_ble_deregister_adv(bt_ble_gap_adv_user_t user)
{
    DEBUG_INFO(0, "%s user %d", __func__, user);
    bts_ble_gap_deregister_adv(user);
    return 0;
}

int bta_ble_force_switch_adv(bt_ble_adv_switch_user_t user, bool enable)
{
    bts_ble_force_switch_adv(user, enable);
    return 0;
}

int bta_ble_gap_start_scan(bta_ble_scan_param_t *param)
{
    if (param == NULL)
    {
        return -1;
    }

    bts_ble_scan_param_t scan_param =
    {
        .scanType = 1,
        .scanWindowMs = param->scan_window_ms,
        .scanIntervalMs = param->scan_interval_ms,
        .scanDurationMs = param->scan_duration_ms,
    };

    bts_ble_gap_start_scan(&scan_param);
    return 0;
}

int bta_ble_gap_stop_scan(void)
{
    bts_ble_gap_stop_scan();
    return 0;
}

int bta_ble_gap_set_chn_classification(bta_ble_chn_map_t channel_map)
{
    return gap_set_host_channel_classification(*(gap_le_chn_map_t *)&channel_map);
}

#endif
