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

#include "bta_gatt_api.h"

#include "bts_gatt_api.h"
#include "bts_bt_api.h"

int bta_gatt_connect_eatt_bearer(uint16_t connhdl)
{
    return bts_gatt_create_eatt_bearer(connhdl);
}

int bta_gatt_disconnect_eatt_bearer(uint16_t connhdl, bool include_no_initiator_eatt)
{
    return bts_gatt_disconnect_eatt_bearers(connhdl, include_no_initiator_eatt);
}

bool bta_gatt_over_bredr_is_enabled()
{
    return bts_gatt_is_over_bredr_enabled();
}

void bta_gatt_over_bredr_register_state_cb(void (*cb)(const bt_bdaddr_t *addr, bool is_connected, uint8_t reason))
{
    bts_gatt_over_bredr_register_state_cb(cb);
}

int bta_gatt_over_bredr_connect(const bt_bdaddr_t *addr)
{
    return bts_gatt_over_bredr_connect(addr);
}

int bta_gatt_over_bredr_disconnect(const bt_bdaddr_t *addr)
{
    return bts_gatt_over_bredr_disconnect(addr);
}

bool bta_gatt_over_bredr_is_connected(const bt_bdaddr_t *addr)
{
    // get bredr connection handle
    uint16_t conhdl = bts_bt_get_device_conhdl(addr);
    return bts_gatt_is_att_bearer_over_bredr_connected(conhdl);
}

int bta_gatt_send_mtu_exchange_req(uint16_t connhdl, uint16_t pref_mtu_size)
{
    return bts_gatt_start_att_mtu_exchange(connhdl, pref_mtu_size);
}

int bta_gatt_send_mtu_exchange_rsp(uint16_t connhdl, uint16_t pref_mtu_size)
{
    return bts_gatt_send_mtu_exchange_rsp(connhdl, pref_mtu_size);
}

bt_gatt_attr_t bta_gatts_build_attr(bt_attr_type_t type, const bt_attr_info_t *info, bt_attr_mem_t *attr_mem)
{
    return bts_gatts_build_attribute(type, info, attr_mem);
}

int bta_gatts_register_service(const bt_gatt_attr_t *service, uint8_t attr_count, bt_gatt_server_cb cb, const bt_gatts_cfg_t *cfg)
{
    return bts_gatts_register_service(service, (uint8_t)attr_count, cb, cfg);
}

int bta_gatts_unregister_service(const bt_gatt_attr_t *service)
{
    return bts_gatts_unregister_service(service);
}

bt_gatt_svc_t *bta_gatts_get_service(uint16_t connhdl, const uint8_t *service, uint8_t service_inst_id)
{
    return bts_gatts_get_service(connhdl, service, service_inst_id);
}

int bta_gatts_control_service(const bt_gatt_attr_t *service, uint16_t service_uuid_16, bool visible, uint16_t connhdl)
{
    return bts_gatts_control_service(service, service_uuid_16, visible, connhdl);
}

int bta_gatts_send_read_rsp(uint16_t connhdl, uint32_t token, uint8_t error_code, const uint8_t *rsp_data, uint16_t data_len)
{
    return bts_gatts_send_read_rsp(connhdl, token, error_code, rsp_data, data_len);
}

int bta_gatts_send_write_rsp(uint16_t connhdl, uint32_t token, uint8_t error_code)
{
    return bts_gatts_send_write_rsp(connhdl, token, error_code);
}

int bta_gatts_send_character_value(uint16_t connhdl, bool is_ntf, const bt_gatt_char_notify_t *character, const uint8_t *data, uint16_t len)
{
    return bts_gatts_send_character_value(connhdl, is_ntf, character, data, len);
}

int bta_gatts_send_character_value_by_handle(uint16_t connhdl, bool is_ntf, const bt_gatt_char_ntf_hdl_t *character)
{
    return bts_gatts_send_char_value_by_handle(connhdl, is_ntf, character);
}

uint16_t bta_gatts_get_character_value_handle(const uint8_t *service, uint8_t service_inst_id, const uint8_t *character, uint8_t char_inst_id)
{
    return bts_gatts_get_char_value_handle(service, service_inst_id, character, char_inst_id);
}

uint8_t bta_gattc_register_profile(bt_gatt_client_cb cb, const bt_gattc_cfg_t *cfg)
{
    return bts_gattc_register_profile(cb, cfg);
}

int bta_gattc_unregister_profile(uint8_t prf_id)
{
    return bts_gattc_unregister_profile(prf_id);
}

bt_gatt_prf_t *bta_gattc_get_profile(uint8_t prf_id, uint16_t connhdl)
{
    return bts_gattc_get_profile(prf_id, connhdl);
}

void bta_gattc_get_character_uuid(const bt_gatt_peer_char_t *c, bt_gatt_peer_char_uuid_t *param)
{
    bts_gattc_get_character_uuid(c, param);
}

void bta_gattc_get_service_uuid(const bt_gatt_peer_serv_t *s, bt_gatt_peer_serv_uuid_t *param)
{
    bts_gattc_get_service_uuid(s, param);
}

int bta_gattc_discover_all_primary_services(bt_gatt_prf_t *prf)
{
    return bts_gattc_discover_all_primary_services(prf);
}

int bta_gattc_discover_service(bt_gatt_prf_t *prf, uint16_t service_uuid, const uint8_t *uuid_128_le)
{
    return bts_gattc_discover_service(prf, service_uuid, uuid_128_le);
}

int bta_gattc_discover_all_include_services(bt_gatt_prf_t *prf, bt_gatt_peer_serv_t *s)
{
    return bts_gattc_discover_all_include_services(prf, s);
}

int bta_gattc_discover_all_characters(bt_gatt_prf_t *prf, bt_gatt_peer_serv_t *s)
{
    return bts_gattc_discover_all_characters(prf, s);
}

int bta_gattc_discover_all_descriptors(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c)
{
    return bts_gattc_discover_all_descriptors(prf, c);
}

int bta_gattc_read_character_value(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c)
{
    return bts_gattc_read_character_value(prf, c);
}

int bta_gattc_write_character_value(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, const uint8_t *data, uint16_t len)
{
    return bts_gattc_write_character_value(prf, c, data, len);
}

int bta_gattc_write_character_command(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, const uint8_t *data, uint16_t len, bool signed_write)
{
    return bts_gattc_write_character_command(prf, c, data, len, signed_write);
}

int bta_gattc_reliable_write_character(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, uint16_t offset, const uint8_t *data, uint16_t len)
{
    return bts_gattc_reliable_write_character(prf, c, offset, data, len);
}

int bta_gattc_reliable_write_execute(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, bool execute)
{
    return bts_gattc_reliable_write_execute(prf, c, execute);
}

int bta_gattc_write_descriptor_value(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, uint16_t desc_uuid, const uint8_t *data, uint16_t len)
{
    return bts_gattc_write_descriptor_value(prf, c, desc_uuid, data, len);
}

int bta_gattc_read_descriptor_value(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, uint16_t desc_uuid)
{
    return bts_gattc_read_descriptor_value(prf, c, desc_uuid);
}

int bta_gattc_read_character_by_handle(bt_gatt_prf_t *prf, uint16_t char_value_handle, bool long_value)
{
    return bts_gattc_read_character_by_handle(prf, char_value_handle, long_value);
}

int bta_gattc_read_character_by_uuid(bt_gatt_prf_t *prf, uint16_t serv_shd, uint16_t serv_ehdl, uint16_t char_uuid, const uint8_t *uuid_128_le)
{
    return bts_gattc_read_character_by_uuid(prf, serv_shd, serv_ehdl, char_uuid, uuid_128_le);
}

int bta_gattc_read_descriptor_by_handle(bt_gatt_prf_t *prf, uint16_t desc_handle, bool long_value)
{
    return bts_gattc_read_descriptor_by_handle(prf, desc_handle, long_value);
}

int bta_gattc_read_multi_character_values(bt_gatt_prf_t *prf, bool multi_var_req, uint16_t count, uint16_t *handles, uint16_t *value_lens)
{
    return bts_gattc_read_multi_char_values(prf, multi_var_req, count, handles, value_lens);
}

int bta_gattc_write_character_by_handle(bt_gatt_prf_t *prf, uint16_t char_value_handle, const uint8_t *data, uint16_t len, bool write_cmd)
{
    return bts_gattc_write_character_by_handle(prf, char_value_handle, data, len, write_cmd);
}

int bta_gattc_write_descriptor_by_handle(bt_gatt_prf_t *prf, uint16_t desc_handle, const uint8_t *data, uint16_t len)
{
    return bts_gattc_write_descriptor_by_handle(prf, desc_handle, data, len);
}

int bta_gattc_prepare_write_by_handle(bt_gatt_prf_t *prf, uint16_t attr_handle, uint16_t offset, const uint8_t *data, uint16_t len)
{
    return bts_gattc_prepare_write_by_handle(prf, attr_handle, offset, data, len);
}

int bta_gattc_prepare_write_execute(bt_gatt_prf_t *prf, bool execute)
{
    return bts_gattc_prepare_write_execute(prf, execute);
}

int bta_gattc_restore_service(uint16_t connhdl, uint8_t svc_count, const bt_gattc_cache_svc_t *p_svc_list)
{
    return bts_gattc_restore_service(connhdl, svc_count, p_svc_list);
}
