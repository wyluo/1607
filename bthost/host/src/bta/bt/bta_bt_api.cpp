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

#include "bta_bt_api.h"
#include "bts_api.h"
#include "hci_api.h"
#include "bthost_logger.h"
// TODO: this include need remove
#include "app_ibrt_keyboard.h"

#include "cmsis_os2.h"
#include "adapter_service.h"
#include "app_bt.h"
#include "app_a2dp.h"
#include "btapp.h"
#include "app_tws_ibrt.h"
#include "app_bt_func.h"
#include "app_ibrt_keyboard.h"
#include "besux_cfg.h"
#include "audio_policy.h"
#include "bthost_logger.h"
#include "bts_core_if.h"
#include "bts_bt_if.h"
#include "bts_tws_api.h"
#include "l2cap_api.h"
#include "bt_drv_interface.h"
#include "adapter_service.h"
#if defined(BT_SVC_MODULE_BT_ENABLED)
#include "bts_bt_conn.h"
#endif

#ifdef ENHANCED_TWS_UI_ENABLED
#include "if.h"
#endif

#include "bts_iap2_api.h"
#include "app_pts_bthost.h"

#include "bts_bt_api.h"

#define EARBUD_PROFILE_REJECT_SNIFF_TIMEOUT (10000)

void bta_bt_config_checker_logging(uint32_t interval)
{
    bt_host_config_checker_logging(interval);
}

void bta_bt_register_callbacks(bt_callback_user_t user, bt_callbacks_t *callbacks)
{
    bts_bt_register_callbacks(user, callbacks);
}

bool bta_bt_get_addr_by_conhdl(uint16_t conhdl, bt_bdaddr_t *addr)
{
    bts_status_t status = bts_bt_get_device_addr_by_conhdl(conhdl, addr);
    return status == BTS_ST_SUCCESS;
}

bool bta_get_addr_by_device_id(uint8_t device_id, bt_bdaddr_t *addr)
{
    bts_status_t status = bts_bt_get_device_address(device_id, addr);
    if (status != BTS_ST_SUCCESS)
    {
        return false;
    }
    return true;
}

uint32_t bta_unsigned_range_value_map(uint32_t from_val, uint32_t from_min, uint32_t from_max, uint32_t to_min, uint32_t to_max)
{
    return app_bth_unsigned_range_value_map(from_val, from_min, from_max, to_min, to_max);
}

uint8_t bta_get_device_id_by_addr(const bt_bdaddr_t *addr)
{
    return bts_bt_get_device_id(addr);
}

uint16_t bta_get_conhdl_by_addr(const bt_bdaddr_t *addr)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    if (bts_tws_if_is_tws_addr(addr->address))
    {
        return bts_tws_if_get_tws_acl_handle();
    }
    else
#endif
    {
        return bts_bt_get_device_conhdl(addr);
    }
}

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
bool bta_bt_acl_is_connected(const bt_bdaddr_t *addr)
{
    return bts_bt_if_is_dev_link_connected(addr);
}

bool bta_bt_acl_is_encrypted(const bt_bdaddr_t *addr)
{
    const mobile_statemachine_t* sm = bts_bt_sink_conn_get_mobile_sm_by_addr(addr);
    return sm && sm->mobile_dev_info.mobile_conhandle != BT_INVALID_CONN_HANDLE && sm->is_acl_auth_success;
}
#else
bool bta_bt_acl_is_connected(const bt_bdaddr_t *addr)
{
    return bts_bt_is_connected(addr);
}

bool bta_bt_acl_is_encrypted(const bt_bdaddr_t *addr)
{
    return bts_bt_is_encrypted(addr);
}
#endif

int bta_bt_acl_connect(const bt_bdaddr_t *addr)
{
    return bts_bt_acl_connect(addr);
}

int bta_bt_acl_disconnect(const bt_bdaddr_t *addr)
{
    return bts_bt_acl_disconnect(addr);
}

int bta_bt_acl_cancel_connect(const bt_bdaddr_t *addr)
{
    return bts_bt_acl_cancel_connect(addr);
}

int bta_bt_write_eir(const bt_extended_inquiry_response_t *eir)
{
    return bts_bt_write_extended_inquiry_response(eir);
}

int bta_bt_read_remote_name(const bt_bdaddr_t *addr)
{
    return bts_bt_get_remote_name(addr);
}

int bta_bt_set_link_supervision_timeout(const bt_bdaddr_t *addr, uint16_t timeout_slot)
{
    return bts_bt_write_link_supervision_timeout(addr, timeout_slot);
}

int bta_bt_set_scan_activity(bt_scan_type_t scan_type, uint16_t scan_interval, uint16_t scan_window)
{
    bts_bt_set_scan_activity(scan_type, scan_interval, scan_window);
    return 0;
}

int bta_bt_set_access_mode(bt_access_mode_t mode)
{
    return bts_bt_write_access_mode(mode);
}

bt_access_mode_t bta_get_access_mode()
{
    return bts_bt_read_access_mode();
}

bool bta_get_remote_version(const bt_bdaddr_t *addr, bt_remote_version_t *remote_version)
{
    bts_status_t status = bts_bt_get_remote_version(addr, remote_version);
    return (status == BTS_ST_SUCCESS ? true : false);
}

int bta_l2cap_echo_init(bta_l2cap_process_echo_req_cb process_echo_req,
                        bta_l2cap_process_echo_rsp_cb process_echo_rsp,
                        bta_l2cap_fill_in_echo_req_cb fill_in_echo_req)
{
    btif_l2cap_echo_init(process_echo_req, process_echo_rsp, fill_in_echo_req);
    return 0;
}

int bta_l2cap_send_echo_req(const bt_bdaddr_t *addr, const uint8_t *data, uint16_t data_len, uint8_t *sigid)
{
    bt_adapter_echo_req_send(addr, data, data_len, sigid);
    return 0;
}

int bta_l2cap_send_echo_rsp(const bt_bdaddr_t *addr, uint8_t sigid, const uint8_t *data, uint16_t data_len)
{
    bt_adapter_echo_rsp_send(addr, data, data_len, sigid);
    return 0;
}

int bta_bt_set_local_name(const char *name, uint8_t len)
{
    return bts_bt_set_local_name(name, len);
}

int bta_bt_get_local_name(char *name_buf, uint8_t buf_len)
{
    return bts_bt_get_local_name(name_buf, buf_len);
}

int bta_bt_set_local_addr(const bt_bdaddr_t *addr)
{
    return bts_bt_set_local_address(addr);
}

int bta_bt_get_local_addr(bt_bdaddr_t *addr)
{
    return bts_bt_get_local_address(addr);
}

void bta_register_eir_manufacture_data_callback(void (*cb)(uint8_t *buff, uint32_t *offset))
{
    bt_adapter_register_eir_manufacture_data_callback(cb);
}

bool bta_is_bt_initiator(const bt_bdaddr_t *addr)
{
#if defined(BT_SVC_MODULE_BT_ENABLED)
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(addr);
    if (NULL == p_mobile_info)
    {
        return false;
    }
    return !app_tws_ibrt_get_phone_connect_happened(p_mobile_info);
#else
    return false;
#endif
}

bool bta_is_bt_central(const bt_bdaddr_t *addr)
{
    return bes_bt_get_link_bt_role(addr) == BTIF_BCR_MASTER;
}

int bta_update_bt_device_qos(const bt_bdaddr_t *addr, uint8_t tpoll_slot)
{
    if (!bts_bt_if_is_dev_link_connected(addr))
    {
        return -1;
    }

    uint8_t conhdl = bta_get_conhdl_by_addr(addr);
    app_bt_call_func_in_bt_thread(conhdl, tpoll_slot, QOS_SETUP_SERVICE_TYPE_BEST_EFFORT, 0,
                                  (uint32_t)btif_me_qos_setup_with_tpoll_generic);

    return 0;
}

int bta_request_exit_mhdt_mode(const bt_bdaddr_t *bdaddr)
{
    bts_bt_request_exit_mhdt_mode(bdaddr);

    return 0;
}

int bta_request_enter_mhdt_mode(const bt_bdaddr_t *bdaddr, uint8_t tx_rates, uint8_t rx_rates)
{
    bts_bt_request_enter_mhdt_mode(bdaddr, tx_rates, rx_rates);

    return 0;
}

bt_bdaddr_t *bta_get_pts_address(void)
{
    return app_bt_get_pts_address();
}

int bta_bt_set_afh_chn_classification(bta_bt_chn_map_t channel_map)
{
    app_bt_set_chnl_classification(channel_map.bt_chn_map);
    return 0;
}

void bta_pbap_register_callbacks(bt_pbap_callback_user_t user, bt_pbap_callbacks_t *callbacks)
{
    bts_pbap_register_callbacks(user, callbacks);
}

void bta_pbap_client_get_phonebook_size(const bt_bdaddr_t *remote, bt_pbap_request_search_param_t *search_param)
{
    bts_pbap_client_get_phonebook_size(remote, search_param);
}

void bta_pbap_client_get_phonebook_pb(const bt_bdaddr_t *remote, bt_pbap_request_search_param_t *search_param)
{
    bts_pbap_client_get_phonebook_pb(remote, search_param);
}

bool bta_pbap_client_list_search_vcard_by_telephone(const bt_bdaddr_t *remote, bt_pbap_request_search_param_t *search_param)
{
    return bts_pbap_client_list_search_vcard_by_telephone(remote, search_param);
}

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
bool bta_is_in_sniff_mode(const bt_bdaddr_t *addr)
{
    if (bts_tws_if_is_tws_addr(addr->address))
    {
        return bts_tws_if_get_tws_link_mode() == IBRT_SNIFF_MODE;
    }
    else
    {
        return bts_bt_if_get_dev_link_mode((void *)addr) == IBRT_SNIFF_MODE;
    }
}

int bta_exit_sniff(const bt_bdaddr_t *addr)
{
    if (bts_tws_if_is_tws_addr(addr->address))
    {
        return bts_tws_if_tws_link_exit_sniff_mode();
    }
    else
    {
        return bts_bt_if_dev_link_exit_sniff_mode(addr);
    }
}

int bta_prevent_sniff_set(const bt_bdaddr_t *bdaddr, bool enable)
{
    if (enable)
    {
        app_ibrt_if_prevent_sniff_set((uint8_t *)bdaddr, AVRCP_STATUS_CHANING);
    }
    else
    {
        app_ibrt_if_prevent_sniff_clear((uint8_t *)bdaddr, AVRCP_STATUS_CHANING);
    }

    return 0;
}
#else
bool bta_is_in_sniff_mode(const bt_bdaddr_t *addr)
{
    return btif_me_is_in_sniff_mode((bt_bdaddr_t *)addr);
}

int bta_exit_sniff(const bt_bdaddr_t *addr)
{
    uint16_t conhdl = bts_bt_get_device_conhdl(addr);
    if (BT_INVALID_HANDLE == conhdl)
    {
        return BTS_ST_FAILED;
    }

    return bes_bt_me_acl_stop_sniff(conhdl);
}

int bta_prevent_sniff_set(const bt_bdaddr_t *bdaddr, bool enable)
{
    uint8_t device_id = bts_bt_get_device_id(bdaddr);
    if (BT_DEVICE_INVALID_ID == device_id)
    {
        return BTS_ST_FAILED;
    }

    if (enable)
    {
        app_bt_active_mode_set(BT_ACTIVE_MODE_KEEP_USER_SPP, device_id);
    }
    else
    {
        app_bt_active_mode_clear(BT_ACTIVE_MODE_KEEP_USER_SPP, device_id);
    }

    return BTS_ST_SUCCESS;
}
#endif

void bta_register_bt_sniff_config_callback(bool (*cb)(bt_sniff_info_t *))
{
    bts_register_bt_sniff_config_callback(cb);
}

void bta_register_mhdt_mode_change_callback(void (*cb)(struct bdaddr_t remote, bool isIn_mhdt_mode))
{
    bts_register_mhdt_mode_change_callback(cb);
}

bool bta_is_remote_support_lea(const bt_bdaddr_t *addr)
{
#ifdef ENHANCED_TWS_UI_ENABLED
    auto ui_summary = preview_ui_peek_summary();
    if (0 == memcmp(addr->address, ui_summary->local_latest_cods.addr.address, BTIF_BD_ADDR_SIZE))
    {
        return ui_summary->local_latest_cods.cod[1] & 0x40;
    }

    if (0 == memcmp(addr->address, ui_summary->peer_latest_cods.addr.address, BTIF_BD_ADDR_SIZE))
    {
        return ui_summary->peer_latest_cods.cod[1] & 0x40;
    }
#endif

    return app_bt_is_remote_device_support_le_audio(addr);
}

void bta_register_hci_log_report_callback(bool (*cb)(uint8_t direction, const uint8_t *buf, uint16_t len))
{
    btif_hci_data_report_register(cb);
}

uint16_t bta_l2cap_get_psm_by_cid(uint16_t conhdl, bool scid, uint16_t cid)
{
    return btif_l2cap_get_psm_by_cid(conhdl, scid, cid);
}

int bta_bt_start_inquiry(void)
{
    return bts_bt_start_inquiry();
}

int bta_bt_cancel_inquiry(void)
{
    return bts_bt_cancel_inquiry();
}

void bta_bt_write_sleep_enable(uint8_t user, bool enable)
{
    if (user > BTA_BT_SLEEP_MAX_USER)
    {
        DEBUG_WARNING(0, "%s invalid user type:%d", __func__, user);
        return;
    }
    bt_exec_async_2(false, app_bt_write_sleep_enable, bt_fixed_param(user), bt_fixed_param(enable));
}


int bta_bt_set_acl_link_monitor(const bt_bdaddr_t *remote, uint8_t control_flag, uint8_t report_format,
                                uint32_t data_format, uint8_t report_unit)
{
    return (bts_bt_set_acl_link_monitor(remote, control_flag, report_format, data_format, report_unit) == BTS_ST_SUCCESS) ? 0 : -1;
}

uint8_t bta_bt_get_min_dac_volume_level(void)
{
    return bts_bt_get_min_dac_volume_level();
}

void bta_bt_set_max_dac_volume_level(uint8_t max_level)
{
    bts_bt_set_max_dac_volume_level(max_level);
}

uint8_t bta_bt_get_max_dac_volume_level(void)
{
    return bts_bt_get_max_dac_volume_level();
}

uint32_t bta_bt_get_remote_class_of_device(const bt_bdaddr_t *addr)
{
    return bts_bt_get_remote_class_of_device(addr);
}

bt_role_t bta_bt_get_report_bt_role(void)
{
    return bts_bt_get_report_bt_role();
}

uint32_t bta_bt_get_voice_report_channel(void)
{
    return bts_bt_if_get_audio_chnl_sel();
}
