/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#undef MODULE_TAG
#define MODULE_TAG "bt"


#include "test.h"
#include "test_bt.h"

#include "bta_bt_api.h"


static void cmd_bt_acl_connect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_bt_acl_connect(&btAddr);
}

static void cmd_bt_acl_disconnect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_bt_acl_disconnect(&btAddr);
}

static void cmd_bt_acl_cancel_connect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_bt_acl_cancel_connect(&btAddr);
}

static void cmd_bt_write_eir(const char *p, uint32_t p_len)
{
    bt_extended_inquiry_response_t eir;

    const field_desc_t schema[] = {
        {"eir", TYPE_HEX_STREAM, &eir, sizeof(bt_extended_inquiry_response_t)},
    };

    int schema_count = ARRAY_SIZE(schema);

    parse_config_t log_conf = { .kv_sep = "\r\n", .assigner = "=" };

    // Execute and Validate
    int parsed_count = universal_parser(p, schema, schema_count, log_conf);

    if (parsed_count == schema_count) {
        LOG_I("%s [Success] Parsed all %d parameters.\n", __func__, parsed_count);
        bta_bt_write_eir(&eir);
    } else {
        LOG_E("%s [Error] Parameter mismatch! Expected %d, but parsed %d.\n", __func__, schema_count, parsed_count);
        // Handle error (e.g., send error response to UART)
    }
}

#define BTA_NAME_MAX_LEN (248)
static void cmd_bt_set_local_name(const char *p, uint32_t p_len)
{
    char name[BTA_NAME_MAX_LEN]= { 0 };

    if (p_len >= BTA_NAME_MAX_LEN)
    {
        LOG_E("%s exceed max %d", __func__, p_len);
        return;
    }

    memcpy(name, p, p_len);

    bta_bt_set_local_name(name, p_len);
}

static void cmd_bt_set_local_addr(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;

    if (parse_btAddr(p, p_len, &btAddr))
    {
        bta_bt_set_local_addr(&btAddr);
    }
}

static void cmd_bt_read_remote_name(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;

    if (parse_btAddr(p, p_len, &btAddr))
    {
        bta_bt_read_remote_name(&btAddr);
    }
}

static void cmd_bt_set_link_supervision_timeout(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);

    uint16_t timeout_slot;

    const field_desc_t schema[] = {
        { "timeout_slot",       TYPE_U16,               &timeout_slot },
    };

    int schema_count = ARRAY_SIZE(schema);

    parse_config_t log_conf = { .kv_sep = "\r\n", .assigner = "=" };

    // Execute and Validate
    int parsed_count = universal_parser(p, schema, schema_count, log_conf);

    if (parsed_count == schema_count) {
        LOG_I("%s [Success] Parsed all %d parameters.\n", __func__, parsed_count);
        bta_bt_set_link_supervision_timeout(&btAddr, timeout_slot);
    } else {
        LOG_E("%s [Error] Parameter mismatch! Expected %d, but parsed %d.\n", __func__, schema_count, parsed_count);
        // Handle error (e.g., send error response to UART)
    }
}

static void cmd_bt_set_scan_activity(const char *p, uint32_t p_len)
{
    uint8_t scan_type;
    uint16_t scan_interval;
    uint16_t scan_window;

    const field_desc_t schema[] = {
        { "scan_type",          TYPE_U8,        &scan_type },
        { "scan_interval",      TYPE_U16,       &scan_interval },
        { "scan_window",        TYPE_U16,       &scan_window },
    };

    int schema_count = ARRAY_SIZE(schema);

    parse_config_t log_conf = { .kv_sep = "\r\n", .assigner = "=" };

    // Execute and Validate
    int parsed_count = universal_parser(p, schema, schema_count, log_conf);

    if (parsed_count == schema_count) {
        LOG_I("%s [Success] Parsed all %d parameters.\n", __func__, parsed_count);
        bta_bt_set_scan_activity((bt_scan_type_t)scan_type, scan_interval, scan_window);
    } else {
        LOG_E("%s [Error] Parameter mismatch! Expected %d, but parsed %d.\n", __func__, schema_count, parsed_count);
        // Handle error (e.g., send error response to UART)
    }
}

static void cmd_bt_set_access_mode(const char *p, uint32_t p_len)
{
    uint8_t access_mode;

    const field_desc_t schema[] = {
        { "access_mode",        TYPE_U8,        &access_mode },
    };

    int schema_count = ARRAY_SIZE(schema);

    parse_config_t log_conf = { .kv_sep = "\r\n", .assigner = "=" };

    // Execute and Validate
    int parsed_count = universal_parser(p, schema, schema_count, log_conf);

    if (parsed_count == schema_count) {
        LOG_I("%s [Success] Parsed all %d parameters.\n", __func__, parsed_count);
        bta_bt_set_access_mode((bt_access_mode_t)access_mode);
    } else {
        LOG_E("%s [Error] Parameter mismatch! Expected %d, but parsed %d.\n", __func__, schema_count, parsed_count);
        // Handle error (e.g., send error response to UART)
    }
}

static void cmd_bt_start_inquiry(const char *p, uint32_t p_len)
{
    bta_bt_start_inquiry();
}

static void cmd_bt_stop_inquiry(const char *p, uint32_t p_len)
{
    bta_bt_cancel_inquiry();
}

static void cmd_bt_set_cod(const char *p, uint32_t p_len)
{
    uint8_t cod[3];

    const field_desc_t schema[ ] = {
        {"cod", TYPE_HEX_STREAM, cod, sizeof(cod)},
    };

    int schema_count = ARRAY_SIZE(schema);

    parse_config_t log_conf = { .kv_sep = "\r\n", .assigner = "=" };

    // Execute and Validate
    int parsed_count = universal_parser(p, schema, schema_count, log_conf);

    if (parsed_count == schema_count) {
        LOG_I("%s [Success] Parsed all %d parameters.\n", __func__, parsed_count);
        // TODO
        // bta_bt_set_class_of_device(cod);
    } else {
        LOG_E("%s [Error] Parameter mismatch! Expected %d, but parsed %d.\n", __func__, schema_count, parsed_count);
        // Handle error (e.g., send error response to UART)
    }
}

static void cmd_bt_get_cod(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    uint8_t cod[3] = { 0 };

    if (parse_btAddr(p, p_len, &btAddr))
    {
        // bta_bt_get_class_of_device(&btAddr, cod); // TODO
        LOG_I("%s COD: 0x%02X%02X%02X", __func__, cod[2], cod[1], cod[0]);
    }
}

static const cmd_table_item_t cmd_item[  ] = {
    { "bt_acl_connect", cmd_bt_acl_connect },
    { "bt_acl_disconnect", cmd_bt_acl_disconnect },
    { "bt_acl_cancel_connect", cmd_bt_acl_cancel_connect },
    { "bt_write_eir", cmd_bt_write_eir },
    { "bt_set_local_name", cmd_bt_set_local_name },
    { "bt_set_local_addr", cmd_bt_set_local_addr },
    { "bt_read_remote_name", cmd_bt_read_remote_name },
    { "bt_set_link_supervision_timeout", cmd_bt_set_link_supervision_timeout },
    { "bt_set_scan_activity", cmd_bt_set_scan_activity },
    { "bt_set_access_mode", cmd_bt_set_access_mode },
    { "bt_start_inquiry", cmd_bt_start_inquiry },
    { "bt_stop_inquiry", cmd_bt_stop_inquiry },
    { "bt_set_cod", cmd_bt_set_cod },
    { "bt_get_cod", cmd_bt_get_cod },
};


static void bta_test_inquiry_result_cb(const bt_bdaddr_t *address, const bt_inquiry_result_params_t *params)
{
    LOG_I(
        "%s inquiry result {addr:0x%02x%02x%02x%02x%02x%02x,pscan_repeat_mode:%d,rssi:%d,clock_offset:%d,cod:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        params->page_scan_repeat_mode, params->rssi, params->clock_offset, params->class_of_device
    );
}

static void bta_test_inquiry_complete_cb(const bt_bdaddr_t *address, uint8_t error_code)
{
    LOG_I(
        "%s inquiry cmpl {addr:0x%02x%02x%02x%02x%02x%02x,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        error_code
    );
}

static void bta_test_access_mode_changed_cb(bt_access_mode_t mode)
{
    LOG_I(
        "%s access mode changed {mode:%d}", LOG_TAG,
        mode
    );
}

static void bta_test_acl_connection_state_cb(const bt_bdaddr_t *address, bt_connection_state_t state, uint8_t error_code)
{
    const char *p_state_s = "UNKNOWN";

    switch (state)
    {
    case BT_CONN_STATE_DISCONNECTED: p_state_s = "DISCONNECTED"; break;
    case BT_CONN_STATE_CONNECTED:    p_state_s = "CONNECTED"; break;
    default: break;
    }

    LOG_I(
        "%s acl connection state {addr:0x%02x%02x%02x%02x%02x%02x,state:%s,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_state_s, error_code
    );
}

static void bta_test_sco_connection_state_cb(const bt_bdaddr_t *address, bt_connection_state_t state, bt_sco_param_t *param)
{
    const char *p_state_s = "UNKNOWN";

    switch (state)
    {
    case BT_CONN_STATE_DISCONNECTED: p_state_s = "DISCONNECTED"; break;
    case BT_CONN_STATE_CONNECTED:    p_state_s = "CONNECTED"; break;
    default: break;
    }

    LOG_I(
        "%s sco connection state {addr:0x%02x%02x%02x%02x%02x%02x,state:%s,status:%d,codec:%d,sco_hdl:%d,interval:%d,window:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_state_s, param->error_code, param->codec, param->sco_handle, param->interval, param->window
    );
}

static void bta_test_link_mode_changed_cb(const bt_bdaddr_t *address, bt_link_mode_t mode, uint16_t interval, uint8_t error_code)
{
    LOG_I(
        "%s link mode changed {addr:0x%02x%02x%02x%02x%02x%02x,mode:%d,interval:%d,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        mode, interval, error_code
    );
}

static void bta_test_role_discovered_cb(const bt_bdaddr_t *address, bt_role_t role, uint8_t error_code)
{
    LOG_I(
        "%s link role discovered {addr:0x%02x%02x%02x%02x%02x%02x,role:%d,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        role, error_code
    );
}

static void bta_test_role_changed_cb(const bt_bdaddr_t *address, bt_role_t role, uint8_t error_code)
{
    LOG_I(
        "%s link role changed {addr:0x%02x%02x%02x%02x%02x%02x,role:%d,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        role, error_code
    );
}

static void bta_test_bt_authenticated_cb(const bt_bdaddr_t *address, uint8_t error_code)
{
    LOG_I(
        "%s bt authenticated {addr:0x%02x%02x%02x%02x%02x%02x,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        error_code
    );
}

static void bta_test_bt_encrypted_changed_cb(const bt_bdaddr_t *address, bool encrypted, uint8_t error_code)
{
    LOG_I(
        "%s bt encrypted changed {addr:0x%02x%02x%02x%02x%02x%02x,encrypted:%d,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        encrypted, error_code
    );
}

static void bta_test_bt_bond_changed_cb(const bt_bdaddr_t *address, bool bonded, uint8_t error_code)
{
    if (bonded)
    {
        LOG_I(
            "%s bt bond changed {addr:0x%02x%02x%02x%02x%02x%02x,status:%d}", LOG_TAG,
            address->address[0], address->address[1], address->address[2],
            address->address[3], address->address[4], address->address[5],
            error_code
        );
    }
}

#if 0
static void bta_test_bt_link_key_ntf_cb(const bt_bdaddr_t *address, const uint8_t link_key[16], uint8_t key_type)
{
    LOG_I(
        "%s bt link key ntf {addr:0x%02x%02x%02x%02x%02x%02x,key_type:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        key_type
    );
    DUMP8_I(link_key, 16);
}
#endif

static void bta_test_bt_remote_name_cb(const bt_bdaddr_t *address, const uint8_t *name, uint8_t len)
{
    LOG_I(
        "%s recv remote bt name {addr:0x%02x%02x%02x%02x%02x%02x,name:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        name
    );
}

#if 0
static bool bta_test_bt_acl_conn_req_cb(const bt_bdaddr_t *address, uint8_t *cod)
{
    LOG_I(
        "%s recv acl conn req {addr:0x%02x%02x%02x%02x%02x%02x,cod:0x%02x%02x%02x}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        cod[2], cod[1], cod[0]
    );
    return true;
}
#endif

void cmd_bta_bt_init(void)
{
    static bt_callbacks_t callbacks = {
        .inquiry_result_cb = bta_test_inquiry_result_cb,
        .inquiry_complete_cb = bta_test_inquiry_complete_cb,
        .access_mode_changed_cb = bta_test_access_mode_changed_cb,
        .acl_connection_state_cb = bta_test_acl_connection_state_cb,
        .sco_connection_state_cb = bta_test_sco_connection_state_cb,
        .link_mode_changed_cb = bta_test_link_mode_changed_cb,
        .role_discovered_cb = bta_test_role_discovered_cb,
        .role_changed_cb = bta_test_role_changed_cb,
        .authenticated_cb = bta_test_bt_authenticated_cb,
        .encrypt_changed_cb = bta_test_bt_encrypted_changed_cb,
        .bond_changed_cb = bta_test_bt_bond_changed_cb,
        // .link_key_ntf_cb = bta_test_bt_link_key_ntf_cb, // TODO
        .remote_name_cb = bta_test_bt_remote_name_cb,
    };
    bta_bt_register_callbacks(BT_PROFILE_CB_USER_TEST, &callbacks);
    // bta_bt_register_acl_conn_req_cb(bta_test_bt_acl_conn_req_cb); // TODO
    test_register_cmd_table(MODULE_TAG, cmd_item, ARRAY_SIZE(cmd_item));
}

