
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
#include "bt_common_define.h"
#include "bts_ble_api.h"
#include "bt_drv_reg_op.h"
#include "app_ble.h"
#include "ble_gfps.h"
#include "ble_gfps_common.h"
#include "gap_service.h"
#include "bthost_logger.h"

#if defined(BLE_BATT_ENABLE)
#include "ble_batt.h"
#endif

#define BTS_BLE_CHECK_SIZE_TYPE(dataType, nBytes)       typedef POSSIBLY_UNUSED char bts_##dataType[(sizeof(dataType) == (nBytes)) ? 1 : -1]

/**
 * FUNCTIONS
 */
void bts_ble_set_device_config(const bt_ble_dev_cfg_t *p_cfg)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bt_ble_dev_cfg_t, sizeof(ble_dev_cfg_t));

    app_ble_set_device_config((ble_dev_cfg_t *)p_cfg);
#endif
}

void bts_ble_set_local_name(const char *name, uint8_t len)
{
#ifdef BLE_HOST_SUPPORT
    ble_dev_cfg_t cfg = {0};
    cfg.p_dev_name = (uint8_t *)name;
    cfg.dev_name_len = len;
    app_ble_set_device_config(&cfg);
#endif
}

uint8_t bts_ble_get_local_name(char *name_buf, uint8_t buf_len)
{
    uint8_t ble_name_len = 0;
#ifdef BLE_HOST_SUPPORT
    const char *ble_name = NULL;
    if (name_buf == NULL || buf_len == 0)
    {
        DEBUG_ERROR(0, "%s invalid params!", __func__);
    }
    else
    {
        ble_name = app_ble_get_local_name();
        ble_name_len = strlen(ble_name);
        ble_name_len = ble_name_len > (buf_len - 1) ? (buf_len - 1) : ble_name_len;
        memcpy(name_buf, ble_name, ble_name_len);
        name_buf[ble_name_len] = '\0';
    }
#endif
    return ble_name_len;
}

void bts_ble_get_local_addr(ble_bdaddr_t *p_addr)
{
#ifdef BLE_HOST_SUPPORT
    if (p_addr != NULL)
    {
        *p_addr = app_get_current_ble_addr();
    }
#endif
}

int bts_ble_gap_start_connect(ble_bdaddr_t *addr, bts_ble_gap_own_type_e own_type)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_start_connect(addr, (uint8_t)own_type);
#else
    return BTS_ST_FAILED;
#endif
}

void bts_ble_gap_cancel_connecting(void)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_cancel_connecting();
#endif
}

bool bts_ble_gap_is_connection_on(uint8_t conidx)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_is_connection_on(conidx);
#else
    return false;
#endif
}

bool bts_ble_gap_is_any_connection_on(void)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_is_any_connection_exist();
#else
    return false;
#endif
}

uint8_t bts_ble_gap_connection_count(void)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_connection_count();
#else
    return 0;
#endif
}

uint16_t bts_ble_gap_get_conhdl_by_conidx(uint8_t conidx)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_get_conhdl_from_conidx(conidx);
#else
    return BT_INVALID_HANDLE;
#endif
}

uint8_t bts_ble_gap_get_conidx_by_conhdl(uint16_t connhdl)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_get_conidx_from_conhdl(connhdl);
#else
    return BTS_BLE_INVALID_CONIDX;
#endif
}

void bts_ble_gap_update_conn_param(uint8_t conidx, uint32_t min_intv_ms, uint32_t max_intv_ms,
                                   uint32_t superv_timeout_ms, uint16_t max_peripheral_latency)
{
#ifdef BLE_HOST_SUPPORT
    uint16_t connhdl = app_ble_get_conhdl_from_conidx(conidx);

    if (BT_INVALID_HANDLE == connhdl)
    {
        return;
    }

    uint16_t interval_min_1_25ms = (min_intv_ms * 100) / 125; // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
    uint16_t interval_max_1_25ms = (max_intv_ms * 100) / 125; // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms

    ble_con_param_set_prefer_range(connhdl, interval_min_1_25ms, interval_max_1_25ms,
                                   (superv_timeout_ms / 10), max_peripheral_latency);
#endif
}

uint16_t bts_ble_gap_get_conn_interval(uint8_t conidx)
{
#ifdef BLE_HOST_SUPPORT
    uint16_t interval_1_25_ms = app_ble_get_connection_interval_1_25_ms(conidx);
    return ((interval_1_25_ms * 125) / 100);
#else
    return 0;
#endif
}

void bts_ble_gap_update_conn_param_mode(bts_ble_conn_param_mode_e mode, bool enable_all)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_update_conn_param_mode((BLE_CONN_PARAM_MODE_E)mode, enable_all);
#endif
}

void bts_ble_gap_conn_subrate_request(uint8_t conidx, uint16_t subrate_min, uint16_t subrate_max,
                                      uint16_t latency_max, uint16_t cont_num, uint16_t timeout)
{
#ifdef BLE_HOST_SUPPORT
    gap_subrate_params_t param = {0};
    param.subrate_factor_min = subrate_min;
    param.subrate_factor_max = subrate_max;
    param.max_peripheral_latency = latency_max;
    param.conn_continuation_number = cont_num;
    param.superv_timeout_10ms = timeout;
    if (conidx == BTS_BLE_INVALID_CONIDX)
    {
        gap_set_default_subrate(&param);
    }
    else
    {
        gap_update_subrate_parameters(gap_zero_based_ble_conidx_as_hdl(conidx), &param);
    }
#endif
}

bool bts_ble_gap_is_remote_dev_connected(const ble_bdaddr_t *p_addr)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_is_remote_dev_connected(p_addr);
#else
    return false;
#endif
}

int8_t bts_ble_gap_get_rssi(uint8_t conidx)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_get_rssi(conidx);
#else
    return 127;
#endif
}

void bts_ble_gap_set_white_list(const ble_bdaddr_t *bdaddr, uint8_t size)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_set_white_list(BLE_WHITE_LIST_USER_MOBILE, bdaddr, size);
#endif
}

void bts_ble_gap_clear_white_list(void)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_clear_white_list(BLE_WHITE_LIST_USER_MOBILE);
#endif
}

void bts_ble_gap_start_disconnect(uint8_t conidx)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_start_disconnect(conidx);
#endif
}

void bts_ble_gap_disconnect_all(void)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_disconnect_all();
#endif
}

uint8_t bts_ble_get_conidx_by_addr(const ble_bdaddr_t *peer_addr)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_get_conidx_from_addr(peer_addr);
#else
    return BTS_BLE_INVALID_CONIDX;
#endif
}

int bts_ble_gap_disconnect_by_addr(const ble_bdaddr_t *peer_addr)
{
#ifdef BLE_HOST_SUPPORT
    uint8_t conidx = bts_ble_get_conidx_by_addr(peer_addr);

    if (conidx != 0xFF)
    {
        bts_ble_gap_start_disconnect(conidx);
        return BTS_ST_SUCCESS;
    }
#endif

    return BTS_ST_FAILED;
}

void bts_ble_gap_clear_rpa_list(void)
{
#ifdef BLE_HOST_SUPPORT
    gap_resolving_list_clear(false);
#endif
}

void bts_ble_gap_set_rpa_list(uint8_t count, const bt_ble_resolving_item_t *item)
{
#ifdef BLE_HOST_SUPPORT
    uint8_t index = 0;

    if (item == NULL || count == 0)
    {
        gap_resolving_list_clear(false);
        return;
    }

    for (index = 0; index < count; index++)
    {
        gap_resolving_list_add((bt_addr_type_t)item[index].peer_addr.addr_type,
                               (bt_bdaddr_t *)item[index].peer_addr.addr,
                               item[index].peer_irk.data, false, false);
    }

    for (index = 0; index < count; index++)
    {
        if (item[index].device_privacy_mode)
        {

            gap_set_device_privacy_mode((bt_addr_type_t)item[index].peer_addr.addr_type,
                                        (bt_bdaddr_t *)item[index].peer_addr.addr, false, false);
        }
        else
        {
            gap_set_network_privacy_mode((bt_addr_type_t)item[index].peer_addr.addr_type,
                                         (bt_bdaddr_t *)item[index].peer_addr.addr, false, false);
        }
    }
#endif
}

void bts_ble_gap_set_bonded_devs_rpa_list(void)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_add_devices_info_to_resolving();
#endif
}

void bts_ble_gap_set_adv_param(bts_ble_gap_adv_param_p_t *param)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_gap_adv_param_p_t, sizeof(BLE_ADV_PARAM_T));
    app_ble_adv_set_param((BLE_ADV_PARAM_T *)param);
#endif
}

void bts_ble_gap_adv_data_set_flags(bts_ble_gap_adv_param_t *adv_param, bool simu_bredr_support)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_gap_adv_param_t, sizeof(gap_adv_param_t));

    app_ble_dt_set_flags((gap_adv_param_t *)adv_param, simu_bredr_support);
#endif
}

bool bts_ble_gap_adv_data_set_local_name(bts_ble_gap_adv_param_t *adv_param, const char *cust_le_name)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_gap_adv_param_t, sizeof(gap_adv_param_t));

    app_ble_dt_set_local_name((gap_adv_param_t *)adv_param, cust_le_name);
    return true;
#else
    return false;
#endif
}

bool bts_ble_gap_adv_data_service_data(bts_ble_gap_dt_buf_t *buf, uint16_t service_uuid, const uint8_t *data, uint8_t len)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_gap_adv_param_t, sizeof(gap_adv_param_t));

    return gap_dt_add_service_data((gap_dt_buf_t *)buf, service_uuid, data, len);
#else
    return false;
#endif
}

bool bts_ble_gap_adv_data_tx_power(bts_ble_gap_dt_buf_t *buf, uint8_t tx_power_level)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_gap_adv_param_t, sizeof(gap_adv_param_t));

    return gap_dt_add_tx_power((gap_dt_buf_t *)buf, tx_power_level);
#else
    return false;
#endif
}

bool bts_ble_gap_adv_data_data_type(bts_ble_gap_dt_buf_t *buf, uint8_t type, const uint8_t *data, uint16_t len)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_gap_adv_param_t, sizeof(gap_adv_param_t));

    return gap_dt_add_data_type((gap_dt_buf_t *)buf, type, data, len);
#else
    return false;
#endif
}

bool bts_ble_gap_adv_data_raw_data(bts_ble_gap_dt_buf_t *buf, const uint8_t *data, uint16_t len)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_gap_adv_param_t, sizeof(gap_adv_param_t));

    return gap_dt_add_raw_data((gap_dt_buf_t *)buf, data, len);
#else
    return false;
#endif
}

void bts_ble_gap_set_rpa_timeout(uint16_t rpa_timeout)
{
#ifdef BLE_HOST_SUPPORT
    gap_set_rpa_timeout(rpa_timeout);
#endif
}

void bts_ble_gap_update_rpa_when(uint8_t adv_handle, bool adv_data_change, bool scan_rsp_change)
{
#ifdef BLE_HOST_SUPPORT
    gap_update_advertising_rpa_when(adv_handle, adv_data_change, scan_rsp_change);
#endif
}

void bts_ble_gap_force_switch_adv(bts_ble_adv_switch_user_e user, bool isToEnableAdv)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_force_switch_adv((enum BLE_ADV_SWITCH_USER_E)user, isToEnableAdv);
#endif
}

bool bts_ble_gap_adv_check_ibrt_allow(bt_ble_gap_adv_user_t user)
{
#if defined(IBRT) && defined(BLE_HOST_SUPPORT)
    return app_ble_check_ibrt_allow_adv((BLE_ADV_USER_E)user);
#else
    return true;
#endif
}

void bts_ble_gap_deregister_adv(bt_ble_gap_adv_user_t user)
{
#ifdef BLE_HOST_SUPPORT
    uint8_t hdl = app_ble_get_adv_hdl_by_user((BLE_ADV_USER_E)user);
    app_ble_unregister_advertising(hdl);
#endif
}

bool bts_ble_gap_adv_is_allowed(void)
{
#ifdef BLE_HOST_SUPPORT
    return ble_adv_is_allowed();
#else
    return false;
#endif
}

void bts_ble_gap_refresh_adv(void)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_refresh_adv_state_generic();
#endif
}

void bts_ble_gap_custom_adv_write_data(bt_ble_gap_cus_adv_param_t *param)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_custom_adv_write_param((BLE_ADV_ACTIVITY_USER_E)param->actv_user,
                                   (BLE_ADV_USER_E)param->adv_user, param->is_custom_adv_flags,
                                   (BLE_ADV_ADDR_TYPE_E)param->own_addr_type, param->local_addr,
                                   param->peer_addr, param->adv_interval_ms,
                                   (BLE_ADV_TYPE_E)param->adv_type, (ADV_MODE_E)param->adv_mode, param->tx_power_dbm,
                                   param->adv_data, param->adv_data_size, param->scan_rsp_data,
                                   param->scan_rsp_data_size, (ble_adv_usage_e)param->adv_usage,
                                   param->duration_10ms);
    app_ble_custom_adv_set_filter_policy((BLE_ADV_ACTIVITY_USER_E)param->actv_user, param->filter_policy);
#endif
}

void bts_ble_gap_custom_adv_set_filter_policy(bt_ble_gap_adv_activity_t actv_user, uint8_t filter_policy)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_custom_adv_set_filter_policy((BLE_ADV_ACTIVITY_USER_E)actv_user, filter_policy);
#endif
}

void bts_ble_gap_custom_adv_start(bt_ble_gap_adv_activity_t actv_user)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_custom_adv_start((BLE_ADV_ACTIVITY_USER_E)actv_user);
#endif
}

void bts_ble_gap_custom_adv_stop(bt_ble_gap_adv_activity_t actv_user)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_custom_adv_stop((BLE_ADV_ACTIVITY_USER_E)actv_user);
#endif
}

void bts_ble_gap_custom_adv_evt_cb_register(bt_ble_custom_adv_event_func cb)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bt_ble_custom_adv_evt_t, sizeof(CUSTOMER_ADV_EVENT_T));
    BTS_BLE_CHECK_SIZE_TYPE(bt_ble_custom_adv_started_t, sizeof(CUSTOMER_ADV_STARTED_T));
    BTS_BLE_CHECK_SIZE_TYPE(bt_ble_custom_adv_stopped_t, sizeof(CUSTOMER_ADV_STOPPED_T));
    BTS_BLE_CHECK_SIZE_TYPE(bt_ble_custom_adv_refresh_t, sizeof(CUSTOMER_ADV_REFRESH_T));

    app_ble_custom_adv_evt_cb_register((app_ble_custom_adv_event_func)cb);
#endif
}

bool bts_ble_gap_custom_adv_is_enabled(bt_ble_gap_adv_activity_t actv_user)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_custom_adv_is_enabled((BLE_ADV_ACTIVITY_USER_E)actv_user);
#else
    return false;
#endif
}

void bts_ble_gap_set_adv_interval(bt_ble_gap_adv_user_t adv_user, uint32_t interval_ms)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_param_set_adv_interval((BLE_ADV_INTERVALREQ_USER_E)0, (BLE_ADV_USER_E)adv_user, interval_ms);
#endif
}

void bts_ble_gap_set_adv_tx_pwr_lvl(bts_ble_gap_adv_actv_t *adv, bts_ble_gap_adv_tx_pwr_lvl_e tx_pwr_lvl)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_gap_adv_actv_t, sizeof(ble_adv_activity_t));

    app_ble_set_adv_tx_power_dbm((ble_adv_activity_t *)adv, btdrv_reg_op_txpwr_idx_to_rssidbm(tx_pwr_lvl));
#endif
}

void bts_ble_gap_start_scan(bts_ble_scan_param_t *param)
{
#ifdef BLE_HOST_SUPPORT
    // CHECK_SIZE_TYPE(bts_ble_scan_param_t, sizeof(BLE_SCAN_PARAM_T));

    BLE_SCAN_PARAM_T scan_param =
    {
        .scanFolicyType = param->scanFolicyType,
        .phys = BTS_BLE_GAP_PHY_LE_1M,
        .scanType = param->scanType,
        .scanIntervalMs = param->scanIntervalMs,
        .scanWindowMs = param->scanWindowMs,
        .filter_duplicates = true,
        .scanDurationMs = param->scanDurationMs,
    };

    app_ble_start_scan(&scan_param);
#endif
}

void bts_ble_gap_stop_scan(void)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_stop_scan();
#endif
}

void bts_ble_gap_adv_report_callback_register(bts_ble_scan_result_user_id_e id, bts_ble_adv_data_report_cb cb)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_customif_adv_report_callback_register((BLE_SCAN_RESULT_USER_ID_T)id, (ble_adv_data_report_cb_t)cb);
#endif
}

void bts_ble_gap_adv_report_callback_deregister(bts_ble_scan_result_user_id_e id)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_customif_adv_report_callback_deregister((BLE_SCAN_RESULT_USER_ID_T)id);
#endif
}

void bts_ble_gap_conn_event_handler_register(bts_ble_conn_evt_report_cb cb)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_customif_link_event_callback_register((ble_link_event_report_cb_t)cb);
#endif
}

void bts_ble_gap_conn_event_handler_deregister(void)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_customif_link_event_callback_deregister();
#endif
}

void bts_ble_set_tx_rx_pref_phy(uint32_t tx_pref_phy, uint32_t rx_pref_phy)
{
    // app_ble_set_tx_rx_pref_phy(tx_pref_phy, rx_pref_phy);
}

void bts_ble_gap_core_event_handler_register(bt_ble_core_evt_handler_func handler)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bt_connect_handled_t, sizeof(connect_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_connect_bond_handled_t, sizeof(connect_bond_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_connect_nc_exch_handled_t, sizeof(connect_nc_exch_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_connect_encrypt_handled_t, sizeof(connect_encrypt_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_stopped_connecting_handled_t, sizeof(stopped_connecting_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_connecting_failed_handled_t, sizeof(connecting_failed_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_disconnect_handled_t, sizeof(disconnect_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_conn_param_update_req_handled_t, sizeof(conn_param_update_req_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_conn_param_update_failed_handled_t, sizeof(conn_param_update_failed_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_conn_param_update_successful_handled_t, sizeof(conn_param_update_successful_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_set_random_bd_addr_handled_t, sizeof(set_random_bd_addr_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_adv_started_handled_t, sizeof(adv_started_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_adv_starting_failed_handled_t, sizeof(adv_starting_failed_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_adv_stopped_handled_t, sizeof(adv_stopped_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_scan_data_report_handled_t, sizeof(scan_data_report_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_scan_starting_failed_handled_t, sizeof(scan_starting_failed_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_credit_based_conn_req_handled_t, sizeof(credit_based_conn_req_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_random_addr_resolved_handled_t, sizeof(random_addr_resolved_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_read_tx_pwr_handled_t, sizeof(read_tx_pwr_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_tx_pwr_change_reporting_handled_t, sizeof(tx_pwr_change_reporting_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_path_loss_report_handled_t, sizeof(path_loss_report_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_path_set_ral_cmp_handled_t, sizeof(path_set_ral_cmp_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_subrate_change_handled_t, sizeof(subrate_change_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_le_conn_encrypt_ltk_handled_t, sizeof(le_conn_encrypt_ltk_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_mtu_exechange_handled_t, sizeof(mtu_exechange_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_pair_complete_handled_t, sizeof(pair_complete_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_pair_request_handled_t, sizeof(pair_request_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_pair_response_handled_t, sizeof(pair_response_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_pair_passkey_handled_t, sizeof(pair_passkey_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_pair_passkey_handled_t, sizeof(pair_passkey_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_mtu_exechange_req_t, sizeof(mtu_exechange_req_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_smp_ctkd_key_derived_t, sizeof(smp_ctkd_key_derived_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_data_length_updated_t, sizeof(data_length_updated_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_phy_update_complete_t, sizeof(phy_update_complete_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_gatt_svc_changed_handled_t, sizeof(gatt_svc_changed_handled_t));
    BTS_BLE_CHECK_SIZE_TYPE(bt_remote_version_handled_t, sizeof(remote_version_handled_t));

    app_ble_core_register_global_handler_ind((APP_BLE_CORE_GLOBAL_HANDLER_FUNC)handler);
#endif
}

void bts_ble_gap_core_event_handler_unregister(bt_ble_core_evt_handler_func handler)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_core_unregister_global_handler_ind((APP_BLE_CORE_GLOBAL_HANDLER_FUNC)handler);
#endif
}

ble_bdaddr_t bts_ble_gap_get_local_identity_addr(uint8_t conidx)
{
    ble_bdaddr_t addr = {{0}};

#ifdef BLE_HOST_SUPPORT
    addr = app_ble_get_local_identity_addr(conidx);
#endif

    return addr;
}

const uint8_t *bts_ble_gap_get_adv_rpa_addr(uint8_t adv_hdl)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_get_local_rpa_by_adv_hdl(adv_hdl);
#else
    return NULL;
#endif
}

void bts_ble_gap_set_public_address(const bt_bdaddr_t *public_addr)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_set_public_address(public_addr);
#endif
}

uint8_t bts_ble_gap_set_le_tx_pwr(uint16_t connhdl, int8_t tx_pwr)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_set_le_tx_pwr(connhdl, tx_pwr);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_ble_gap_start_authentication(uint8_t conidx, const bt_pairing_reqiure_t *p_req)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bt_pairing_reqiure_t, sizeof(ble_smp_require_t));

    return app_ble_start_authentication(conidx, (ble_smp_require_t *)p_req);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_ble_gap_enable_link_encryption(uint8_t conidx, const uint8_t *ediv, const uint8_t *rand, const uint8_t *ltk)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_enable_link_encryption(conidx, ediv, rand, ltk);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_ble_gap_send_pairing_response(uint8_t conidx, const bt_pairing_reqiure_t *p_req, uint8_t error)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bt_pairing_reqiure_t, sizeof(ble_smp_require_t));

    return app_ble_send_smp_pairing_response(conidx, (ble_smp_require_t *)p_req, error);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_ble_gap_send_input_data_confirm(uint8_t conidx, bt_ble_smp_input_type_e type,
                                        const bt_ble_smp_input_t *p_input)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bt_ble_smp_input_t, sizeof(ble_smp_user_input_t));

    return app_ble_send_user_input_data_confirm(conidx, (ble_smp_input_type_e)type,
                                                (ble_smp_user_input_t *)p_input);
#else
    return BTS_ST_FAILED;
#endif
}

void bts_ble_gap_smp_require_modify_cb_register(void (*ble_smp_require_modify)(uint16_t, bt_pairing_reqiure_t *))
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bt_pairing_reqiure_t, sizeof(ble_smp_require_t));

    app_ble_smp_require_modify_callback_register((void (*)(uint16_t, ble_smp_require_t *))ble_smp_require_modify);
#endif
}

void bts_ble_gap_smp_pairing_request_cb_register(bool (*ble_smp_pairing_request)(uint16_t, const ble_bdaddr_t *, bool *))
{
#ifdef BLE_HOST_SUPPORT
    app_ble_smp_pairing_request_callback_register((bool (*)(uint16_t, const ble_bdaddr_t *, bool *))ble_smp_pairing_request);
#endif
}

void bts_ble_gap_set_local_irk(const bt_ble_gap_irk_t *irk)
{
#ifdef BLE_HOST_SUPPORT
    if (irk)
    {
        app_ble_set_local_irk(irk->data);
    }
#endif
}

void bts_ble_gap_get_local_irk(bt_ble_gap_irk_t *irk)
{
#ifdef BLE_HOST_SUPPORT
    if (irk)
    {
        app_ble_get_local_irk(irk->data);
    }
#endif
}

void bts_ble_gap_get_peer_irk_by_addr(const ble_bdaddr_t *addr, bt_ble_gap_irk_t *irk)
{
#ifdef BLE_HOST_SUPPORT
    if (addr && irk)
    {
        app_ble_get_peer_irk_by_addr(addr, irk->data);
    }
#endif
}

bool bts_ble_gap_get_peer_solved_addr(uint8_t conidx, ble_bdaddr_t *p_addr)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_get_peer_solved_addr(conidx, p_addr);
#else
    return false;
#endif
}

bts_ble_conn_timing_t bts_ble_get_connection_timing(uint8_t conidx)
{
#ifdef BLE_HOST_SUPPORT
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_conn_timing_t, sizeof(ble_conn_timing_t));

    ble_conn_timing_t curr_timing = app_ble_get_connection_curr_timing(conidx);
    return *(bts_ble_conn_timing_t *)&curr_timing;
#else
    bts_ble_conn_timing_t ret = {0};
    return ret;
#endif
}

const char *bts_ble_gap_get_peer_device_name(uint8_t conidx)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_get_peer_device_name(conidx);
#else
    return NULL;
#endif
}

uint16_t bts_ble_gap_get_peer_lmp_version(uint8_t conidx)
{
#ifdef BLE_HOST_SUPPORT
    return app_ble_get_peer_lmp_version(conidx);
#else
    return 0;
#endif
}

void bts_ble_gap_get_conn_tx_pwr(uint8_t conidx, bts_ble_tx_object_e obj, bts_ble_phy_pwr_value_e phy)
{
#ifdef BLE_HOST_SUPPORT
    if (obj == BTS_BLE_TX_LOCAL)
    {
        gap_read_conn_local_tx_power(gap_zero_based_ble_conidx_as_hdl(conidx), (gap_le_detail_phy_t)(phy + 1));
    }
    else
    {
        gap_read_conn_remote_tx_power(gap_zero_based_ble_conidx_as_hdl(conidx), (gap_le_detail_phy_t)(phy + 1));
    }
#endif
}

void bts_ble_gap_tx_power_report_enable(uint8_t conidx, bool local_enable, bool remote_enable)
{
#ifdef BLE_HOST_SUPPORT
    gap_set_conn_tx_power_report(gap_zero_based_ble_conidx_as_hdl(conidx), local_enable, remote_enable);
#endif
}

void bts_ble_gap_set_phy(uint8_t conidx, uint8_t tx_phy_bits, uint8_t rx_phy_bits, uint8_t phy_opt)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_set_phy_mode(conidx, tx_phy_bits, rx_phy_bits, phy_opt);
#endif
}

void bts_ble_gap_read_phy(uint8_t conidx)
{
#ifdef BLE_HOST_SUPPORT
    gap_read_le_conn_phy(gap_zero_based_ble_conidx_as_hdl(conidx));
#endif
}

void bts_ble_force_switch_adv(bt_ble_adv_switch_user_t user, bool enable)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_force_switch_adv((BLE_ADV_SWITCH_USER_E)user, enable);
#endif
}

#ifdef BLE_HOST_SUPPORT
int bts_walkie_gap_init(bts_ble_walkie_gap_callback *cb)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_init((ble_walkie_gap_callback *)cb);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_deinit(void)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_deinit();
#else
    return BTS_ST_FAILED;
#endif
}

uint8_t bts_walkie_gap_adv_create(bts_ble_walkie_gap_adv_param_t *param)
{
#ifdef BLE_WALKIE_TALKIE
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_walkie_gap_adv_param_t, sizeof(ble_walkie_gap_adv_param));

    return ble_walkie_gap_adv_creat((ble_walkie_gap_adv_param *)param);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_adv_start(uint8_t adv_handle, uint32_t duartion)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_adv_start(adv_handle, duartion);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_adv_stop(uint8_t adv_handle)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_adv_stop(adv_handle);
#else
    return BTS_ST_FAILED;
#endif
}

int bta_talkie_gap_adv_set_data(uint8_t adv_handle, uint8_t *data, uint8_t data_len)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_talkie_gap_adv_set_data(adv_handle, data, data_len);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_scan_creat(uint16_t interval_ms, uint16_t windows_ms, bool use_filter_list)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_scan_creat(interval_ms, windows_ms, use_filter_list);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_scan_start(bool filter_duplicates, uint32_t duration_ms)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_scan_start(filter_duplicates, duration_ms);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_scan_stop()
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_scan_stop();
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_pa_sync_create(const uint8_t *mac_addr)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_pa_sync_create(mac_addr);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_pa_sync_stop(uint16_t pa_sync_hdl)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_pa_sync_stop(pa_sync_hdl);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_pa_set_data(uint8_t adv_handle, const uint8_t *pa_data, uint8_t data_len)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_pa_set_data(adv_handle, pa_data, data_len);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_set_white_list(uint8_t *mac_addr, uint8_t count)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_set_white_list(mac_addr, count);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_clear_white_list()
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_clear_white_list();
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_set_mesh_list(uint8_t *mac_addr, uint8_t count)
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_set_mesh_list(mac_addr, count);
#else
    return BTS_ST_FAILED;
#endif
}

int bts_walkie_gap_clear_mesh_list()
{
#ifdef BLE_WALKIE_TALKIE
    return ble_walkie_gap_clear_mesh_list();
#else
    return BTS_ST_FAILED;
#endif
}

void bts_ble_ota_event_register(bts_ble_ota_event_cb cb)
{
#if (defined(BES_OTA) || defined(BES_OTA_BASIC)) && !defined(OTA_OVER_TOTA_ENABLED) && !defined(NUTTX_BLE_OTA)
    app_ota_event_reg((app_ota_event_callback)cb);
#endif
}

void bts_ble_ota_event_unregister(void)
{
#if (defined(BES_OTA) || defined(BES_OTA_BASIC)) && !defined(OTA_OVER_TOTA_ENABLED) && !defined(NUTTX_BLE_OTA)
    app_ota_event_unreg();
#endif
}

void bts_ble_ota_send_rx_cfm(uint8_t conidx)
{
#if (defined(BES_OTA) || defined(BES_OTA_BASIC)) && !defined(OTA_OVER_TOTA_ENABLED) && !defined(NUTTX_BLE_OTA)
    app_ota_send_rx_cfm(conidx);
#endif
}

bool bts_ble_ota_send_notification(uint8_t conidx, uint8_t *ptrData, uint32_t length)
{
#if (defined(BES_OTA) || defined(BES_OTA_BASIC)) && !defined(OTA_OVER_TOTA_ENABLED) && !defined(NUTTX_BLE_OTA)
    return app_ota_send_notification(conidx, ptrData, length);
#else
    return false;
#endif
}

bool bts_ble_ota_send_indication(uint8_t conidx, uint8_t *ptrData, uint32_t length)
{
#if (defined(BES_OTA) || defined(BES_OTA_BASIC)) && !defined(OTA_OVER_TOTA_ENABLED) && !defined(NUTTX_BLE_OTA)
    return app_ota_send_indication(conidx, ptrData, length);
#else
    return false;
#endif
}

void bts_ble_tota_event_register(bts_ble_tota_event_cb cb)
{
#ifdef BLE_TOTA_ENABLED
    app_tota_event_reg((app_tota_event_callback)cb);
#endif
}

void bts_ble_tota_event_unregister(void)
{
#ifdef BLE_TOTA_ENABLED
    app_tota_event_unreg();
#endif
}

bool bts_ble_tota_send_notification(uint8_t conidx, uint8_t *ptrData, uint32_t length)
{
#ifdef BLE_TOTA_ENABLED
    return app_tota_send_notification(conidx, ptrData, length);
#else
    return false;
#endif
}

bool bts_ble_tota_send_indication(uint8_t conidx, uint8_t *ptrData, uint32_t length)
{
#ifdef BLE_TOTA_ENABLED
    return app_tota_send_indication(conidx, ptrData, length);
#else
    return false;
#endif
}

void bts_ble_ai_gatt_event_register(bts_ble_ai_event_cb cb)
{
#ifdef __AI_VOICE_BLE_ENABLE__
    app_ai_event_reg((app_ble_ai_event_cb)cb);
#endif
}

void bts_ble_ai_gatt_data_send(bts_ble_ai_data_send_param_t *param)
{
#ifdef __AI_VOICE_BLE_ENABLE__
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_ai_data_send_param_t, sizeof(app_ble_ai_data_send_param_t));

    app_ai_data_send((app_ble_ai_data_send_param_t *) param);
#endif
}

void bts_ble_tile_event_cb_register(bts_ble_tile_event_cb cb)
{
#ifdef TILE_DATAPATH
    BTS_BLE_CHECK_SIZE_TYPE(bts_ble_tile_event_param_t, sizeof(app_ble_tile_event_param_t));
    app_tile_event_cb_reg((app_ble_tile_event_cb)cb);
#endif
}

void bts_ble_tile_send_via_notification(uint8_t conidx, uint8_t *ptrData, uint32_t length)
{
#ifdef TILE_DATAPATH
    app_tile_send_ntf(conidx, ptrData, length);
#endif
}

/**
 * DATAPATH_SERVER
 */
void bts_ble_datapath_server_event_handler_register(bts_ble_datapath_event_cb cb)
{
#ifdef CFG_APP_DATAPATH_SERVER
    app_datapath_server_register_event_cb((app_datapath_event_cb)cb);
#endif
}

void bts_ble_datapath_server_send_data_via_notification(uint8_t conidx, uint8_t *ptrData, uint32_t length)
{
#ifdef CFG_APP_DATAPATH_SERVER
    app_datapath_server_send_data_via_notification(conidx, ptrData, length);
#endif
}

void bts_ble_datapath_server_send_data_via_indication(uint8_t conidx, uint8_t *ptrData, uint32_t length)
{
#ifdef CFG_APP_DATAPATH_SERVER
    app_datapath_server_send_data_via_indication(conidx, ptrData, length);
#endif
}

/**
 * DATAPATH_CLIENT
 */
void bts_ble_datapath_client_control_notification(uint8_t conidx, bool isEnable)
{
#if (CFG_APP_DATAPATH_CLIENT)
    app_datapath_client_control_notification(conidx, isEnable);
#endif
}

void bts_ble_datapath_client_send_data_via_write_cmd(uint8_t conidx, uint8_t *ptrData, uint32_t length)
{
#if (CFG_APP_DATAPATH_CLIENT)
    app_datapath_client_send_data_via_write_command(conidx, ptrData, length);
#endif
}

void bts_ble_datapath_client_send_data_via_write_req(uint8_t conidx, uint8_t *ptrData, uint32_t length)
{
#if (CFG_APP_DATAPATH_CLIENT)
    app_datapath_client_send_data_via_write_request(conidx, ptrData, length);
#endif
}

void bts_ble_datapath_client_event_handler_register(void *callback)
{
#if (CFG_APP_DATAPATH_CLIENT)
    app_datapath_client_register_callback((app_datapath_client_event_cb_t *)callback);
#endif
}

/**
 * GFPS
 */
void bts_ble_gfps_init(bts_ble_gap_adv_actv_prepare_func func)
{
#ifdef GFPS_ENABLED
    ble_app_gfps_init((app_ble_adv_activity_func)func);
#endif
}

void bts_ble_gfps_register_event_callback(bts_ble_gfps_event_cb func)
{
#ifdef GFPS_ENABLED
    ble_app_gfps_register_event_callback((ble_app_gfps_event_cb)func);
#endif
}

void bts_ble_spot_init(bts_ble_gap_adv_actv_prepare_func func)
{
#ifdef SPOT_ENABLED
    ble_app_spot_init((app_ble_adv_activity_func)func);
#endif
}

void bts_ble_gfps_send_beacon_data(uint8_t conidx, uint8_t *data, uint16_t length)
{
#ifdef SPOT_ENABLED
    ble_app_gfps_send_beacon_data(conidx, data, length);
#endif
}

void bts_ble_gfps_send_passkey(uint8_t conidx, const uint8_t *data, uint32_t length)
{
#ifdef SPOT_ENABLED
    ble_app_gfps_send_passkey(conidx, data, length);
#endif
}

void bts_ble_gfps_send_additional_passkey(uint8_t conidx, const uint8_t *data, uint32_t length)
{
#ifdef SPOT_ENABLED
    ble_app_gfps_send_additional_passkey(conidx, data, length);
#endif
}

void bts_ble_gfps_send_naming_packet(uint8_t conidx, const uint8_t *data, uint32_t length)
{
#ifdef SPOT_ENABLED
    ble_app_gfps_send_naming_packet(conidx, data, length);
#endif
}

uint8_t bts_ble_gfps_l2cap_send(uint8_t conidx, uint8_t *ptrData, uint32_t length)
{
#ifdef GFPS_ENABLED
    return ble_app_gfps_l2cap_send(conidx, ptrData, length);
#else
    return BTS_ST_FAILED;
#endif
}

void bts_ble_gfps_l2cap_disconnect(uint8_t conidx)
{
#ifdef GFPS_ENABLED
    ble_app_gfps_l2cap_disconnect(conidx);
#endif
}

void bts_ble_gfps_send_keybase_pairing(uint8_t conidx, uint8_t *data, uint16_t length)
{
#ifdef GFPS_ENABLED
    ble_app_gfps_send_keybase_pairing(conidx, data, length);
#endif
}
#endif /* BLE_HOST_SUPPORT */
