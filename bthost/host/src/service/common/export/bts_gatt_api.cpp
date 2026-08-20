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
#include "bts_gatt_api.h"
#include "gatt_service.h"
#include "bt_if.h"

#include "app_bt.h"

#if defined (__GATT_OVER_BR_EDR__)
#include "app_btgatt.h"
#endif

#define BTS_GATT_CHECK_SIZE_TYPE(dataType, nBytes)      typedef POSSIBLY_UNUSED char bts_##dataType[(sizeof(dataType) == (nBytes)) ? 1 : -1]

#if defined (__GATT_OVER_BR_EDR__) || defined (BLE_HOST_SUPPORT)
#define BTS_GATT_MODULE_ENABLED     (1)
#else
#define BTS_GATT_MODULE_ENABLED     (0)
#endif

/*
 * Functions
 */

bt_gatt_attr_t bts_gatts_build_attribute(bt_attr_type_t type, const bt_attr_info_t *info, bt_attr_mem_t *attr_mem)
{
    bt_gatt_attr_t attr_build = {0};

#if (BTS_GATT_MODULE_ENABLED)

    BTS_GATT_CHECK_SIZE_TYPE(bt_attr_t, sizeof(attr_byte_array_t));

    uint8_t *attr_data = NULL;
    uint8_t attr_len = 0;

    if (type >= BT_ATTR_TYPE_MAX || attr_mem == NULL || info == NULL)
    {
        return attr_build;
    }

    attr_data = attr_mem->attr_mem;
    attr_len = info->is_128_bits_attr_uuid ? BT_GATT_UUID_128_LEN : BT_GATT_UUID_16_LEN;

    switch (type)
    {
        case BT_ATTR_TYPE_PRI_SERVICE:
        {
            attr_data[0] = 0; // flag
            attr_data[1] = BTS_ATT_RD_PERM;
            attr_data[2] = BTS_UINT8_VALUE(BTS_GATT_UUID_PRI_SERVICE);
            attr_data[3] = BTS_UINT8_VALUE(BTS_GATT_UUID_PRI_SERVICE >> 8);
            memcpy(&attr_data[4], &(info->attr_uuid), attr_len);
            attr_len += 4;
        }
        break;
        case BT_ATTR_TYPE_CHARACTER:
        {
            attr_data[0] = 0; // flag
            attr_data[1] = BTS_ATT_RD_PERM;
            attr_data[2] = BTS_UINT8_VALUE(BTS_GATT_UUID_CHAR_DECLARE);
            attr_data[3] = BTS_UINT8_VALUE(BTS_GATT_UUID_CHAR_DECLARE >> 8);

            attr_data[4] = BTS_UINT8_VALUE(info->attr_prop); // char prop
            attr_data[5] = info->is_128_bits_attr_uuid; // flag;
            attr_data[6] = BTS_ATT_RW_PERM_FROM_PROP(info->attr_prop) | BTS_UINT8_VALUE(info->attr_perm);
            memcpy(&attr_data[7], &(info->attr_uuid), attr_len);
            attr_len += 7;
        }
        break;
        case BT_ATTR_TYPE_DESCRIPTOR:
        {
            attr_data[0] = info->is_128_bits_attr_uuid; // flag
            attr_data[1] = BTS_ATT_RW_PERM_FROM_PROP(info->attr_prop) | BTS_UINT8_VALUE(info->attr_perm);
            memcpy(&attr_data[2], &(info->attr_uuid), attr_len);
            attr_len += 2;
        }
        break;
        case BT_ATTR_TYPE_SEC_SERVICE:
        case BT_ATTR_TYPE_INC_SERVICE:
        default:
            return attr_build;
    }

    attr_build.attr_data = &(attr_mem->attr_header);
    attr_build.inst_id = 0;
    attr_build.data_len = attr_len;
#endif

    return attr_build;
}

int bts_gatts_register_service(const bt_gatt_attr_t *service, uint16_t attr_count, bt_gatt_server_cb cb, const bt_gatts_cfg_t *cfg)
{
#if (BTS_GATT_MODULE_ENABLED)
    BTS_GATT_CHECK_SIZE_TYPE(bt_gatt_attr_t, sizeof(gatt_attribute_t));

    gatts_cfg_t svc_cfg = {0};

    if (cfg != NULL)
    {
        /// Preferred mtu size
        svc_cfg.preferred_mtu = cfg->preferred_mtu;
        /// EATT preferred
        svc_cfg.eatt_preferred = cfg->eatt_preferred;
        /// Add sdp record for btgatt
        svc_cfg.btgatt_add_sdp = cfg->btgatt_add_sdp;
        /// Activate service only when is accessed
        svc_cfg.activate_only_accessed = cfg->activate_only_accessed;
        /// Service instant id when same service
        svc_cfg.service_inst_id = cfg->service_inst_id;
        /// Specified service start handle
        svc_cfg.custom_svc_start_hdl = cfg->custom_svc_start_hdl;
    };

    return gatts_register_service((gatt_attribute_t *)service, attr_count, (gatt_server_callback_t)cb, &svc_cfg);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gatts_unregister_service(const bt_gatt_attr_t *service)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatts_unregister_service((gatt_attribute_t *)service);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

bt_gatt_svc_t *bts_gatts_get_service(uint16_t connhdl, const uint8_t *service, uint8_t service_inst_id)
{
#if (BTS_GATT_MODULE_ENABLED)
    return (bt_gatt_svc_t *)gatts_get_service(connhdl, service, service_inst_id);
#else
    return NULL;
#endif
}

int bts_gatts_control_service(const bt_gatt_attr_t *service, uint16_t service_uuid_16, bool visible, uint16_t connhdl)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatts_control_service((gatt_attribute_t *)service, service_uuid_16, visible, connhdl);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gatts_send_read_rsp(uint16_t connhdl, uint32_t token, uint8_t error_code, const uint8_t *rsp_data, uint16_t data_len)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatts_send_read_rsp(connhdl, token, error_code, rsp_data, data_len);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gatts_send_write_rsp(uint16_t connhdl, uint32_t token, uint8_t error_code)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatts_send_write_rsp(connhdl, token, error_code);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

#if (BTS_GATT_MODULE_ENABLED)
static uint32_t bts_gatts_build_conbf(uint16_t connhdl)
{
    return gatt_build_conn_bf(connhdl);
}

static int bts_gatts_send_value_indication(uint32_t con_bfs, const bt_gatt_char_notify_t *character, const uint8_t *data, uint16_t len)
{
    gatt_char_notify_t notify = {0};
    // Do not copy all members in gatt_char_notify_t
    memcpy(&notify, character, sizeof(bt_gatt_char_notify_t));

    return gatts_send_value_indication(con_bfs, &notify, data, len);
}

static int bts_gatts_send_value_notification(uint32_t con_bfs, const bt_gatt_char_notify_t *character, const uint8_t *data, uint16_t len)
{
    gatt_char_notify_t notify = {0};
    // Do not copy all members in gatt_char_notify_t
    memcpy(&notify, character, sizeof(bt_gatt_char_notify_t));

    return gatts_send_value_notification(con_bfs, &notify, data, len);
}

static int bts_gatts_send_indication_by_handle(uint32_t con_bfs, const bt_gatt_char_ntf_hdl_t *character)
{
    BTS_GATT_CHECK_SIZE_TYPE(bt_gatt_char_ntf_hdl_t, sizeof(gatt_char_notify_by_handle_t));

    return gatts_send_indication_by_handle(con_bfs, (gatt_char_notify_by_handle_t *)character);
}

static int bts_gatts_send_notification_by_handle(uint32_t con_bfs, const bt_gatt_char_ntf_hdl_t *character)
{
    return gatts_send_notification_by_handle(con_bfs, (gatt_char_notify_by_handle_t *)character);
}
#endif

int bts_gatts_send_character_value(uint16_t connhdl, bool is_ntf, const bt_gatt_char_notify_t *character, const uint8_t *data, uint16_t len)
{
#if (BTS_GATT_MODULE_ENABLED)
    if (character == NULL)
    {
        return BT_STS_INVALID_PARAMS;
    }

    uint32_t con_bfs = bts_gatts_build_conbf(connhdl);

    if (con_bfs == 0)
    {
        return BT_STS_NOT_FOUND;
    }

    if (is_ntf)
    {
        return bts_gatts_send_value_notification(con_bfs, character, data, len);
    }
    else
    {
        return bts_gatts_send_value_indication(con_bfs, character, data, len);
    }
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gatts_send_char_value_by_handle(uint16_t connhdl, bool is_ntf, const bt_gatt_char_ntf_hdl_t *character)
{
#if (BTS_GATT_MODULE_ENABLED)
    uint32_t con_bfs = bts_gatts_build_conbf(connhdl);

    if (con_bfs == 0)
    {
        return BT_STS_NOT_FOUND;
    }

    if (is_ntf)
    {
        return bts_gatts_send_notification_by_handle(con_bfs, character);
    }
    else
    {
        return bts_gatts_send_indication_by_handle(con_bfs, character);
    }
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

uint16_t bts_gatts_get_char_value_handle(const uint8_t *service, uint8_t service_inst_id, const uint8_t *character, uint8_t char_inst_id)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatts_get_char_value_handle(service, service_inst_id, character, char_inst_id);
#else
    return 0;
#endif
}

uint8_t bts_gattc_register_profile(bt_gatt_client_cb cb, const bt_gattc_cfg_t *cfg)
{
#if (BTS_GATT_MODULE_ENABLED)
    gattc_cfg_t prf_cfg = {0};

    if (cfg != NULL)
    {
        /// Preferred mtu size
        prf_cfg.preferred_mtu = cfg->preferred_mtu;
        /// EATT preferred
        prf_cfg.eatt_preferred = cfg->eatt_preferred;
        /// Encryption required when LE Central role
        prf_cfg.enc_required = cfg->enc_required;
    }

    return gattc_register_profile((gatt_profile_callback_t)cb, &prf_cfg);
#else
    return 0;
#endif
}

int bts_gattc_unregister_profile(uint8_t prf_id)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_unregister_profile(prf_id);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

bt_gatt_prf_t *bts_gattc_get_profile(uint8_t prf_id, uint16_t connhdl)
{
#if (BTS_GATT_MODULE_ENABLED)
    return (bt_gatt_prf_t *)gattc_get_profile(prf_id, connhdl);
#else
    return NULL;
#endif
}

void bts_gattc_get_character_uuid(const bt_gatt_peer_char_t *c, bt_gatt_peer_char_uuid_t *param)
{
#if (BTS_GATT_MODULE_ENABLED)
    BTS_GATT_CHECK_SIZE_TYPE(bt_gatt_peer_char_t, sizeof(gatt_peer_character_t));
    BTS_GATT_CHECK_SIZE_TYPE(bt_gatt_peer_char_uuid_t, sizeof(gatt_peer_character_uuid_t));

    gattc_get_character_uuid((gatt_peer_character_t *)c, (gatt_peer_character_uuid_t *)param);
#endif
}

void bts_gattc_get_service_uuid(const bt_gatt_peer_serv_t *s, bt_gatt_peer_serv_uuid_t *param)
{
#if (BTS_GATT_MODULE_ENABLED)
    BTS_GATT_CHECK_SIZE_TYPE(bt_gatt_peer_serv_t, sizeof(gatt_peer_service_t));
    BTS_GATT_CHECK_SIZE_TYPE(bt_gatt_peer_serv_uuid_t, sizeof(gatt_peer_service_uuid_t));

    gattc_get_service_uuid((gatt_peer_service_t *)s, (gatt_peer_service_uuid_t *)param);
#endif
}

int bts_gattc_discover_all_primary_services(bt_gatt_prf_t *prf)
{
#if (BTS_GATT_MODULE_ENABLED)
    BTS_GATT_CHECK_SIZE_TYPE(bt_gatt_prf_t, sizeof(gatt_prf_t));

    if (prf == NULL)
    {
        return BT_STS_INVALID_PARAMS;
    }

    return gattc_discover_all_primary_services(prf->prf_id, prf->connhdl);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_discover_service(bt_gatt_prf_t *prf, uint16_t service_uuid, const uint8_t *uuid_128_le)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_discover_service((gatt_prf_t *)prf, service_uuid, uuid_128_le);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_discover_all_include_services(bt_gatt_prf_t *prf, bt_gatt_peer_serv_t *s)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_discover_all_include_of_service((gatt_prf_t *)prf, (gatt_peer_service_t *)s);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_discover_all_characters(bt_gatt_prf_t *prf, bt_gatt_peer_serv_t *s)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_discover_all_characters((gatt_prf_t *)prf, (gatt_peer_service_t *)s);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_discover_all_descriptors(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_discover_descriptor_by_character((gatt_prf_t *)prf, (gatt_peer_character_t *)c);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_read_character_value(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_read_character_value((gatt_prf_t *)prf, (gatt_peer_character_t *)c);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_write_character_value(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, const uint8_t *data, uint16_t len)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_write_character_value((gatt_prf_t *)prf, (gatt_peer_character_t *)c, data, len);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_write_character_command(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, const uint8_t *data, uint16_t len, bool signed_write)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_write_character_command((gatt_prf_t *)prf, (gatt_peer_character_t *)c, data, len, signed_write);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_reliable_write_character(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, uint16_t offset, const uint8_t *data, uint16_t len)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_reliable_write_character((gatt_prf_t *)prf, (gatt_peer_character_t *)c, offset, data, len);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_reliable_write_execute(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, bool execute)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_reliable_write_execute((gatt_prf_t *)prf, (gatt_peer_character_t *)c, execute);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_write_descriptor_value(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, uint16_t desc_uuid, const uint8_t *data, uint16_t len)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_write_descriptor_value((gatt_prf_t *)prf, (gatt_peer_character_t *)c, desc_uuid, data, len);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_read_descriptor_value(bt_gatt_prf_t *prf, bt_gatt_peer_char_t *c, uint16_t desc_uuid)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_read_descriptor_value((gatt_prf_t *)prf, (gatt_peer_character_t *)c, desc_uuid);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_read_character_by_handle(bt_gatt_prf_t *prf, uint16_t char_value_handle, bool long_value)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_read_character_by_handle((gatt_prf_t *)prf, char_value_handle, long_value);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_read_character_by_uuid(bt_gatt_prf_t *prf, uint16_t serv_shd, uint16_t serv_ehdl, uint16_t char_uuid, const uint8_t *uuid_128_le)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_read_character_by_uuid_of_service((gatt_prf_t *)prf, serv_shd, serv_ehdl, char_uuid, uuid_128_le);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_read_descriptor_by_handle(bt_gatt_prf_t *prf, uint16_t desc_handle, bool long_value)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_read_descriptor_by_handle((gatt_prf_t *)prf, desc_handle, long_value);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_read_multi_char_values(bt_gatt_prf_t *prf, bool multi_var_req, uint16_t count, uint16_t *handles, uint16_t *value_lens)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_read_multi_char_values((gatt_prf_t *)prf, multi_var_req, count, handles, value_lens);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_write_character_by_handle(bt_gatt_prf_t *prf, uint16_t char_value_handle, const uint8_t *data, uint16_t len, bool write_cmd)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_write_character_by_handle((gatt_prf_t *)prf, char_value_handle, data, len, write_cmd);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_write_descriptor_by_handle(bt_gatt_prf_t *prf, uint16_t desc_handle, const uint8_t *data, uint16_t len)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_write_descriptor_by_handle((gatt_prf_t *)prf, desc_handle, data, len);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_prepare_write_by_handle(bt_gatt_prf_t *prf, uint16_t attr_handle, uint16_t offset, const uint8_t *data, uint16_t len)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_prepare_write_by_handle((gatt_prf_t *)prf, attr_handle, offset, data, len);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_prepare_write_execute(bt_gatt_prf_t *prf, bool execute)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gattc_prepare_write_execute((gatt_prf_t *)prf, execute);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gattc_restore_service(uint16_t connhdl, uint8_t svc_count, const bt_gattc_cache_svc_t *p_svc_list)
{
#if (BTS_GATT_MODULE_ENABLED)
    BTS_GATT_CHECK_SIZE_TYPE(bt_gattc_cache_svc_t, sizeof(gattc_cache_svc_t));

    return gatts_client_restore_service(connhdl, svc_count, (gattc_cache_svc_t *)p_svc_list);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gatt_start_att_mtu_exchange(uint16_t connhdl, uint16_t pref_mtu_size)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatt_start_att_mtu_exchange(connhdl, pref_mtu_size);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gatt_send_mtu_exchange_rsp(uint16_t connhdl, uint16_t pref_mtu_size)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatt_send_mtu_exchange_response(connhdl, pref_mtu_size);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gatt_create_att_bearer_over_bredr(uint16_t connhdl)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatt_create_att_bearer_over_bredr(connhdl);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

bool bts_gatt_is_over_bredr_enabled(void)
{
#if (BTS_GATT_MODULE_ENABLED)
    return btif_is_gatt_over_br_edr_enabled();
#else
    return false;
#endif
}

bool bts_gatt_is_att_bearer_over_bredr_connected(uint16_t connhdl)
{
#ifndef BLE_ONLY_ENABLED
    return gatt_over_bredr_is_profile_connected(connhdl);
#else
    return false;
#endif
}

int bts_gatt_disconnect_att_bearers_over_bredr(uint16_t connhdl, bool include_no_initiator_att, uint8_t reason)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatt_disconnect_att_bearers_over_bredr(connhdl, include_no_initiator_att, reason);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gatt_create_eatt_bearer(uint16_t connhdl)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatt_create_eatt_bearer(connhdl);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gatt_disconnect_eatt_bearers(uint16_t connhdl, bool include_no_initiator_eatt)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatt_disconnect_eatt_bearers(connhdl, include_no_initiator_eatt);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

void bts_gatt_over_bredr_register_state_cb(void (*cb)(const bt_bdaddr_t *addr, bool is_connected, uint8_t reason))
{
#ifdef __GATT_OVER_BR_EDR__
    app_btgatt_state_callback_register(cb);
#endif
}

int bts_gatt_over_bredr_connect(const bt_bdaddr_t *addr)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatt_create_att_bearer_over_bredr(app_bt_get_handle_byaddr(addr));
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

int bts_gatt_over_bredr_disconnect(const bt_bdaddr_t *addr)
{
#if (BTS_GATT_MODULE_ENABLED)
    return gatt_disconnect_att_bearers_over_bredr(app_bt_get_handle_byaddr(addr), true, 0);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}
