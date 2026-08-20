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
#undef MODULE_TAG
#define MODULE_TAG  "test"


#include "app_trace_rx.h"

#include "test.h"
#include "test_bt.h"
#include "test_a2dp_sink.h"
#include "test_a2dp_src.h"
#include "test_avrcp.h"
#include "test_hfp_hf.h"
#include "test_hfp_ag.h"
#include "test_spp.h"
#include "test_dip.h"

#include "bta_bt_api.h"


 /* Get the valid range after trimming leading and trailing spaces */
static void trim_range(const char *str,
                       const char **start,
                       const char **end)
{
    const char *s = str;
    const char *e;

    /* Skip leading whitespace */
    while (*s && isspace((unsigned char)*s))
    {
        s++;
    }

    /* Find the end of the string */
    e = s + strlen(s);

    /* Remove trailing whitespace */
    while (e > s && isspace((unsigned char)*(e - 1)))
    {
        e--;
    }

    *start = s;
    *end = e;
}

/* Compare two strings while ignoring leading and trailing whitespace */
int strcmp_trim(const char *a, const char *b)
{
    const char *a_start, *a_end;
    const char *b_start, *b_end;

    trim_range(a, &a_start, &a_end);
    trim_range(b, &b_start, &b_end);

    size_t a_len = a_end - a_start;
    size_t b_len = b_end - b_start;

    /* Strings with different lengths are not equal */
    if (a_len != b_len)
    {
        return 1;
    }

    /* Compare the valid content */
    return strncmp(a_start, b_start, a_len);
}


bt_bdaddr_t g_test_btAddr;
ble_bdaddr_t g_test_bleAddr;

bool get_test_btAddr(bt_bdaddr_t *p_btAddr)
{
    memcpy(p_btAddr, &g_test_btAddr, sizeof(bt_bdaddr_t));
    return true;
}

bool get_test_bleAddr(ble_bdaddr_t *p_bleAddr)
{
    memcpy(p_bleAddr, &g_test_bleAddr, sizeof(ble_bdaddr_t));
    return true;
}

static void cmd_test_init(const char *p, uint32_t p_len)
{
    cmd_bta_bt_init();
    cmd_bta_a2dp_sink_init();
    cmd_bta_a2dp_src_init();
    cmd_bta_avrcp_init();
    cmd_bta_hfp_hf_init();
    cmd_bta_hfp_ag_init();
    cmd_bta_spp_init();
    cmd_bta_dip_init();
}

bool parse_btAddr(const char *p, uint32_t p_len, bt_bdaddr_t *p_btAddr)
{
    if (NULL == p_btAddr) return false;

    bt_bdaddr_t btAddr;

    const field_desc_t schema [ ] = {
        { "btAddr", TYPE_HEX_STREAM, &btAddr, sizeof(bt_bdaddr_t) },
    };

    int schema_count = ARRAY_SIZE(schema);

    parse_config_t log_conf = { .kv_sep = "\r\n", .assigner = "=" };

    // Execute and Validate
    int parsed_count = universal_parser(p, schema, schema_count, log_conf);

    if (parsed_count == schema_count)
    {
        LOG_I("%s [Success] Parsed all %d parameters.\n", __func__, parsed_count);
        memcpy(p_btAddr, &btAddr, sizeof(bt_bdaddr_t));
    }
    else
    {
        LOG_E("%s [Error] Parameter mismatch! Expected %d, but parsed %d.\n", __func__, schema_count, parsed_count);
        // Handle error (e.g., send error response to UART)
    }

    return true;
}

bool parse_bleAddr(const char *p, uint32_t p_len, ble_bdaddr_t *p_bleAddr)
{
    if (NULL == p_bleAddr) return false;

    ble_bdaddr_t bleAddr;

    const field_desc_t schema [ ] = {
        { "bleAddr", TYPE_HEX_STREAM, &bleAddr, sizeof(ble_bdaddr_t)},
    };

    int schema_count = ARRAY_SIZE(schema);

    parse_config_t log_conf = { .kv_sep = "\r\n", .assigner = "=" };

    // Execute and Validate
    int parsed_count = universal_parser(p, schema, schema_count, log_conf);

    if (parsed_count == schema_count)
    {
        LOG_I("%s [Success] Parsed all %d parameters.\n", __func__, parsed_count);
        memcpy(p_bleAddr, &bleAddr, sizeof(ble_bdaddr_t));
    }
    else
    {
        LOG_E("%s [Error] Parameter mismatch! Expected %d, but parsed %d.\n", __func__, schema_count, parsed_count);
        // Handle error (e.g., send error response to UART)
    }

    return true;
}

/*
BTA:set_test_btAddr|btAddr=0x123456789abb
 */
static void cmd_set_test_btAddr(const char *p, uint32_t p_len)
{
    parse_btAddr(p, p_len, &g_test_btAddr);
}

/*
BTA:set_test_bleAddr|bleAddr=0x123456789abb
 */
static void cmd_set_test_bleAddr(const char *p, uint32_t p_len)
{
    parse_bleAddr(p, p_len, &g_test_bleAddr);
}

static const cmd_table_item_t cmd_item [ ] = {
    { "init", cmd_test_init },
    { "set_test_btAddr", cmd_set_test_btAddr },
    { "set_test_bleAddr", cmd_set_test_bleAddr },
};


typedef struct {
    const char *p_name; /** module name (table name) */
    const cmd_table_item_t *p_item; /** array of items */
    uint16_t num; /** the number of items in the table */
} cmd_table_t;

static cmd_table_t cmd_table_l[TEST_MAX_TABLE_NUM] = { 0 };

bool test_register_cmd_table(const char *p_name, const cmd_table_item_t *p_item, uint16_t num)
{
    if (p_name == NULL || strcmp_trim(p_name, "") == 0)
    {
        LOG_E("%s: table name should not be empty", __func__);
        return false;
    }

    if (p_item == NULL || num == 0U)
    {
        LOG_E("%s: invalid table info {p_item:%p, num:%u}", __func__,
              (void *)p_item,
              num);
        return false;
    }

    /* Check duplicate table name */
    for (uint32_t i = 0; i < TEST_MAX_TABLE_NUM; i++)
    {
        if (cmd_table_l[i].p_name != NULL &&
            strcmp(cmd_table_l[i].p_name, p_name) == 0)
        {
            LOG_E("%s: duplicated table name '%s'",
                  __func__,
                  p_name);
            return false;
        }
    }

    /* Find empty slot */
    for (uint32_t i = 0; i < TEST_MAX_TABLE_NUM; i++)
    {
        if (cmd_table_l[i].p_item == NULL)
        {
            cmd_table_l[i].p_name = p_name;
            cmd_table_l[i].p_item = p_item;
            cmd_table_l[i].num = num;

            LOG_I("%s: register '%s' success {table:%p, size:%u}",
                  __func__,
                  p_name,
                  (void *)p_item,
                  num);

            return true;
        }
    }

    LOG_E("%s: register '%s' failed, no available space",
          __func__,
          p_name);

    return false;
}

bool test_unregister_cmd_table(const char *p_name)
{
    if (p_name == NULL ||
        strcmp_trim(p_name, "") == 0)
    {
        LOG_E("%s: table name should not be empty", __func__);
        return false;
    }

    for (uint32_t i = 0; i < TEST_MAX_TABLE_NUM; i++)
    {
        if (cmd_table_l[i].p_name != NULL &&
            strcmp_trim(cmd_table_l[i].p_name, p_name) == 0)
        {

            LOG_I("%s: unregister '%s' success {table:%p, size:%u}",
                  __func__,
                  cmd_table_l[i].p_name,
                  (void *)cmd_table_l[i].p_item,
                  cmd_table_l[i].num);

            cmd_table_l[i].p_name = NULL;
            cmd_table_l[i].p_item = NULL;
            cmd_table_l[i].num = 0U;

            return true;
        }
    }

    LOG_E("%s: unregister '%s' failed, not found",
          __func__,
          p_name);

    return false;
}

static bool mod_cmd_cb(int mod, unsigned char *buf, unsigned int len)
{
    if (buf == NULL || len == 0) {
        return false;
    }

    if (mod < 0 || mod >= TEST_MAX_TABLE_NUM) {
        LOG_E("invalid mod: %d", mod);
        return false;
    }

    const cmd_table_item_t *p_cmd_item = cmd_table_l[mod].p_item;
    uint16_t table_size = cmd_table_l[mod].num;

    if (p_cmd_item == NULL || table_size == 0) {
        return false;
    }

    char *cmd_buf = (char *)buf;

    for (uint16_t i = 0; i < table_size; i++) {

        const char *cmd = p_cmd_item[i].string;

        if (cmd == NULL) {
            continue;
        }

        size_t cmd_len = strlen(cmd);

        /* strict prefix match only */
        if (strncmp(cmd_buf, cmd, cmd_len) != 0) {
            continue;
        }

        char *p = strchr(cmd_buf, '|');
        const char *payload = NULL;
        uint32_t p_len = 0;

        if (p != NULL) {
            payload = p + 1;
            p_len = (uint32_t)(len - (payload - cmd_buf));
        }

        LOG_I("mod:%d cmd:%s", mod, cmd);

        if (p_cmd_item[i].cmd_function) {
            p_cmd_item[i].cmd_function(payload, p_len);
        }

        return true;
    }

    return false;
}

static unsigned int cmd_callback(unsigned char *buf, unsigned int len)
{
    if (buf == NULL || len == 0) {
        return 0;
    }

    LOG_I("bta_test: %.*s", len, buf);

    bool success = false;

    for (int mod = 0; mod < TEST_MAX_TABLE_NUM; ++mod)
    {
        if (mod_cmd_cb(mod, buf, len))
        {
            success = true;
            break;
        }
    }

    if (!success)
    {
        LOG_I("bta_test: command not found: %.*s", len, buf);
    }

    return success ? 1 : 0;
}

int bta_test_init(void)
{
    app_trace_rx_register("BTA", cmd_callback);
    test_register_cmd_table("core", cmd_item, ARRAY_SIZE(cmd_item));
    return 0;
}
