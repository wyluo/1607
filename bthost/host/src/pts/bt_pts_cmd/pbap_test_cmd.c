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

#include "bthost_logger.h"
#include "app_pts_bthost.h"

#if defined(BQB_PROFILE_TEST) && defined(BT_PBAP_SUPPORT)
#include "pbap_api.h"

static struct btif_pbap_channel_t *app_pts_pbap_get_channel(void)
{
    return btif_get_pbap_channel_byaddr((uint8_t *)app_bt_get_pts_address());
}

static void app_pts_pbap_create_channel(const char* param, uint32_t len)
{
    btif_pbap_connect(app_bt_get_pts_address());
}

// static void app_bt_pbap_obex_connected_handler_auth_conn_req(uint8_t device_t, struct btif_pbap_channel_t *pbap_ctl)
// {
//     btif_pbap_set_auth_connect_req(pbap_ctl, true);
//     g_app_bt_pbap_obex_connected_handler = NULL;
// }

static void app_pts_pbap_send_auth_conn_req(const char* param, uint32_t len)
{
    // g_app_bt_pbap_obex_connected_handler = app_bt_pbap_obex_connected_handler_auth_conn_req;
    btif_pbap_connect(app_bt_get_pts_address());
}

static void app_pts_pbap_disconnect_channel(const char* param, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    // app_bt_disconnect_pbap_profile(pbap_channel);
}

static void app_pts_pbap_send_obex_disc_req(const char* param, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    btif_pbap_send_obex_disconnect_req(pbap_channel);
}

static void app_pts_pbap_send_obex_get_req(const char* param, uint32_t len)
{
    if (bt_defer_curr_func_0(app_pts_pbap_send_obex_get_req))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_phonebook_parameters parameters= {0};
    parameters.dont_use_default_max_list_count = true;
    parameters.max_list_count = 1;
    btif_pbap_pull_phonebook(pbap_channel, PBAP_MAIN_PHONEBOOK_OBJECT_PATH_NAME, &parameters);
}

static void app_pts_pbap_send_abort(const char* param, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    btif_pbap_send_abort_req(pbap_channel);
}

static void app_pts_pbap_client_test(const char* param, uint32_t len)
{
    // app_bt_pbap_client_test();
}

static void app_pts_pbap_pull_phonebook_pb(const char* param, uint32_t len)
{
    if (bt_defer_curr_func_0(app_pts_pbap_pull_phonebook_pb))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    btif_pbap_pull_phonebook(pbap_channel, PBAP_MAIN_PHONEBOOK_OBJECT_PATH_NAME, NULL);
}

static void app_pts_pbap_get_phonebook_size(const char* param, uint32_t len)
{
    if (bt_defer_curr_func_0(app_pts_pbap_get_phonebook_size))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_phonebook_parameters parameters = {0};
    parameters.dont_use_default_max_list_count = true;
    parameters.max_list_count = 0;
    btif_pbap_pull_phonebook(pbap_channel, PBAP_MAIN_PHONEBOOK_OBJECT_PATH_NAME, &parameters);
}

static void app_pts_pbap_set_path_to_root(const char* param, uint32_t len)
{
    if (bt_defer_curr_func_0(app_pts_pbap_set_path_to_root))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    btif_pbap_set_phonebook_to_root(pbap_channel);
}

static void app_pts_pbap_set_path_to_parent(const char* param, uint32_t len)
{
    if (bt_defer_curr_func_0(app_pts_pbap_set_path_to_parent))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    btif_pbap_set_phonebook_to_parent(pbap_channel);
}

static void app_pts_pbap_enter_path_to_telecom(const char* param, uint32_t len)
{
    if (bt_defer_curr_func_0(app_pts_pbap_enter_path_to_telecom))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_TELECOM_FOLDER_NAME);
}

static void app_pts_pbap_list_phonebook_pb(const char* param, uint32_t len)
{
    if (bt_defer_curr_func_0(app_pts_pbap_list_phonebook_pb))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    btif_pbap_set_phonebook_to_root(pbap_channel);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_TELECOM_FOLDER_NAME);
    btif_pbap_pull_vcard_listing(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME, NULL);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME);
}

static void app_pts_pbap_list_phonebook_pb_size(const char* param, uint32_t len)
{
    if (bt_defer_curr_func_0(app_pts_pbap_list_phonebook_pb_size))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_vcard_listing_parameters parameters = {0};
    parameters.dont_use_default_max_list_count = true;
    parameters.max_list_count = 0;
    btif_pbap_set_phonebook_to_root(pbap_channel);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_TELECOM_FOLDER_NAME);
    btif_pbap_pull_vcard_listing(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME, &parameters);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME);
}

// static void app_pts_pbap_list_phonebook_pb_callback_get_n_tel(uint8_t device_t, struct btif_pbap_channel_t *pbap_ctl, const struct pbap_vcard_listing_item_t *item)
// {
//     struct pbap_pull_vcard_entry_parameters param = {0};
//     param.has_property_selector_paramter = true;
//     param.property_selector_parameter_byte0 = PBAP_PROPERTY_BYTE0_N | PBAP_PROPERTY_BYTE0_TEL;
//     btif_pbap_pull_vcard_entry(pbap_ctl, item->vcard_entry_name, &param);
//     g_app_bt_pbap_vcard_listing_item_handler = NULL;
// }

static void app_pts_pbap_pull_pb_entry_n_tel(const char* param, uint32_t len)
{
    if (bt_defer_curr_func_0(app_pts_pbap_pull_pb_entry_n_tel))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_vcard_listing_parameters parameters = {0};
    parameters.dont_use_default_max_list_count = true;
    parameters.max_list_count = 1;
    // g_app_bt_pbap_vcard_listing_item_handler = app_pts_pbap_list_phonebook_pb_callback_get_n_tel;
    btif_pbap_set_phonebook_to_root(pbap_channel);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_TELECOM_FOLDER_NAME);
    btif_pbap_pull_vcard_listing(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME, &parameters);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME);
}

// static void app_pts_pbap_vcard_entry_item_handler_uid(uint8_t device_t, struct btif_pbap_channel_t *pbap_ctl, const struct pbap_vcard_entry_item_t *item)
// {
//     g_app_bt_pbap_vcard_entry_item_handler = NULL;
//     btif_pbap_pull_vcard_entry(pbap_ctl, item->context_x_bt_uid_start, NULL);
// }

// static void app_pts_pbap_list_phonebook_pb_callback_uid(uint8_t device_t, struct btif_pbap_channel_t *pbap_ctl, const struct pbap_vcard_listing_item_t *item)
// {
//     struct pbap_pull_vcard_entry_parameters param = {0};
//     g_app_bt_pbap_vcard_listing_item_handler = NULL;
//     g_app_bt_pbap_vcard_entry_item_handler = app_pts_pbap_vcard_entry_item_handler_uid;
//     param.has_property_selector_paramter = true;
//     param.property_selector_parameter_byte3 = PBAP_PROPERTY_BYTE3_X_BT_UID;
//     btif_pbap_pull_vcard_entry(pbap_ctl, item->vcard_entry_name, &param);
// }

static void app_pts_pbap_pull_uid_entry(const char* param, uint32_t len)
{
    if (bt_defer_curr_func_0(app_pts_pbap_pull_uid_entry))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_vcard_listing_parameters parameters = {0};
    parameters.dont_use_default_max_list_count = true;
    parameters.max_list_count = 1;
    parameters.has_vcard_selector_parameter = true;
    parameters.vcard_selector_parameter_byte3 = PBAP_PROPERTY_BYTE3_X_BT_UID;
    // g_app_bt_pbap_vcard_listing_item_handler = app_pts_pbap_list_phonebook_pb_callback_uid;
    btif_pbap_set_phonebook_to_root(pbap_channel);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_TELECOM_FOLDER_NAME);
    btif_pbap_pull_vcard_listing(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME, &parameters);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME);
}

static void app_pts_pbap_set_path_to(const char* name, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    if (name == NULL || len == 0 || len > 7)
    {
        DEBUG_VERBOSE(3, "%s invalid param %p %d", __func__, name, len);
        return;
    }

    DEBUG_VERBOSE(2, "%s %s", __func__, name);
    btif_pbap_set_phonebook_to_child(pbap_channel, name);
}

static void app_pts_pbap_list_phonebook(const char* name, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_vcard_listing_parameters param = {0};

    if (name == NULL || len == 0 || len > 5)
    {
        DEBUG_VERBOSE(3, "%s invalid param %p %d", __func__, name, len);
        return;
    }

    param.dont_use_default_max_list_count = true;
    param.max_list_count = 1;

    DEBUG_VERBOSE(2, "%s %s", __func__, name);
    btif_pbap_set_phonebook_to_root(pbap_channel);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_TELECOM_FOLDER_NAME);
    btif_pbap_pull_vcard_listing(pbap_channel, name, &param);
    btif_pbap_set_phonebook_to_child(pbap_channel, name);
}

static void app_pts_pbap_list_reset_missed_call(const char* name, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_vcard_listing_parameters param = {0};

    param.dont_use_default_max_list_count = true;
    param.max_list_count = 1;
    param.reset_new_missed_calls = true;

    if (name == NULL || len == 0 || len > 5)
    {
        DEBUG_VERBOSE(3, "%s invalid param %p %d", __func__, name, len);
        return;
    }

    DEBUG_VERBOSE(2, "%s %s", __func__, name);
    btif_pbap_set_phonebook_to_root(pbap_channel);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_TELECOM_FOLDER_NAME);
    btif_pbap_pull_vcard_listing(pbap_channel, name, &param);
    btif_pbap_set_phonebook_to_child(pbap_channel, name);
}

static void app_pts_pbap_list_vcard_select(const char* name, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_vcard_listing_parameters param = {0};

    param.dont_use_default_max_list_count = true;
    param.max_list_count = 1;
    param.has_vcard_selector_parameter = true;
    param.vcard_selector_parameter_byte0 = PBAP_PROPERTY_BYTE0_N | PBAP_PROPERTY_BYTE0_TEL;
    param.vcard_selector_operator = PBAP_VCARD_SELECTOR_OPERATOR_AND;

    if (name == NULL || len == 0 || len > 5)
    {
        DEBUG_VERBOSE(3, "%s invalid param %p %d", __func__, name, len);
        return;
    }

    DEBUG_VERBOSE(2, "%s %s", __func__, name);
    btif_pbap_set_phonebook_to_root(pbap_channel);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_TELECOM_FOLDER_NAME);
    btif_pbap_pull_vcard_listing(pbap_channel, name, &param);
    btif_pbap_set_phonebook_to_child(pbap_channel, name);
}

static void app_pts_pbap_list_vcard_search(const char* name, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_vcard_listing_parameters param = {0};

    param.dont_use_default_max_list_count = true;
    param.max_list_count = 1;
    param.use_search_property_to_filter_vcard = true;
    param.search_property = PBAP_SEARCH_PROPERTY_NAME;
    param.search_text = "PTS";

    if (name == NULL || len == 0 || len > 5)
    {
        DEBUG_VERBOSE(3, "%s invalid param %p %d", __func__, name, len);
        return;
    }

    DEBUG_VERBOSE(2, "%s %s", __func__, name);
    btif_pbap_set_phonebook_to_root(pbap_channel);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_TELECOM_FOLDER_NAME);
    btif_pbap_pull_vcard_listing(pbap_channel, name, &param);
    btif_pbap_set_phonebook_to_child(pbap_channel, name);
}

static void app_pts_pbap_pull_phonebook(const char* name, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_phonebook_parameters param = {0};
    char phonebook_object_path[64] = {0};
    param.dont_use_default_max_list_count = true;
    param.max_list_count = 1;
    if (name == NULL || len == 0 || len > 8)
    {
        DEBUG_VERBOSE(3, "%s invalid param %p %d", __func__, name, len);
        return;
    }
    DEBUG_VERBOSE(2, "%s %s", __func__, name);
    if (strncmp(name, "sim_", 4) == 0)
    {
        snprintf(phonebook_object_path, 60, "SIM1/telecom/%s.vcf", name+4);
    }
    else
    {
        snprintf(phonebook_object_path, 60, "telecom/%s.vcf", name);
    }
    btif_pbap_pull_phonebook(pbap_channel, phonebook_object_path, &param);
}

static void app_pts_pbap_pull_reset_missed_call(const char* name, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_phonebook_parameters param = {0};
    char phonebook_object_path[64] = {0};
    param.dont_use_default_max_list_count = true;
    param.max_list_count = 1;
    param.reset_new_missed_calls = true;
    if (name == NULL || len == 0 || len > 8)
    {
        DEBUG_VERBOSE(3, "%s invalid param %p %d", __func__, name, len);
        return;
    }
    DEBUG_VERBOSE(2, "%s %s", __func__, name);
    if (strncmp(name, "sim_", 4) == 0)
    {
        snprintf(phonebook_object_path, 60, "SIM1/telecom/%s.vcf", name+4);
    }
    else
    {
        snprintf(phonebook_object_path, 60, "telecom/%s.vcf", name);
    }
    btif_pbap_pull_phonebook(pbap_channel, phonebook_object_path, &param);
}

static void app_pts_pbap_pull_vcard_select(const char* name, uint32_t len)
{
    struct btif_pbap_channel_t *pbap_channel = app_pts_pbap_get_channel();
    if (!pbap_channel)
    {
        return;
    }

    struct pbap_pull_phonebook_parameters param = {0};
    char phonebook_object_path[64] = {0};
    param.dont_use_default_max_list_count = true;
    param.max_list_count = 1;
    param.has_vcard_selector_parameter = true;
    param.vcard_selector_parameter_byte0 = PBAP_PROPERTY_BYTE0_N | PBAP_PROPERTY_BYTE0_TEL;
    param.vcard_selector_operator = PBAP_VCARD_SELECTOR_OPERATOR_AND;
    if (name == NULL || len == 0 || len > 8)
    {
        DEBUG_VERBOSE(3, "%s invalid param %p %d", __func__, name, len);
        return;
    }
    DEBUG_VERBOSE(2, "%s %s", __func__, name);
    if (strncmp(name, "sim_", 4) == 0)
    {
        snprintf(phonebook_object_path, 60, "SIM1/telecom/%s.vcf", name+4);
    }
    else
    {
        snprintf(phonebook_object_path, 60, "telecom/%s.vcf", name);
    }
    btif_pbap_pull_phonebook(pbap_channel, phonebook_object_path, &param);
}

static app_bt_host_cmd_table_t app_pbap_test_cmd_table[] =
{
    {"pb_connect",              app_pts_pbap_create_channel},
    {"pb_disconnect",           app_pts_pbap_disconnect_channel},
    {"pb_obex_disc",            app_pts_pbap_send_obex_disc_req},
    {"pb_get_req",              app_pts_pbap_send_obex_get_req},
    {"pb_auth_req",             app_pts_pbap_send_auth_conn_req},
    {"pb_abort",                app_pts_pbap_send_abort},
    {"pb_client_test",          app_pts_pbap_client_test},
    {"pb_pull_pb",              app_pts_pbap_pull_phonebook_pb},
    {"pb_pull_size",            app_pts_pbap_get_phonebook_size},
    {"pb_to_root",              app_pts_pbap_set_path_to_root},
    {"pb_to_parent",            app_pts_pbap_set_path_to_parent},
    {"pb_to_telecom",           app_pts_pbap_enter_path_to_telecom},
    {"pb_list_pb",              app_pts_pbap_list_phonebook_pb},
    {"pb_list_size",            app_pts_pbap_list_phonebook_pb_size},
    {"pb_entry_n_tel",          app_pts_pbap_pull_pb_entry_n_tel},
    {"pb_entry_uid",            app_pts_pbap_pull_uid_entry},
    {"pb_to",                   app_pts_pbap_set_path_to},
    {"pb_list",                 app_pts_pbap_list_phonebook},
    {"pb_pull",                 app_pts_pbap_pull_phonebook},
    {"pb_reset",                app_pts_pbap_pull_reset_missed_call},
    {"pb_vcsel",                app_pts_pbap_pull_vcard_select},
    {"pb_list_reset",           app_pts_pbap_list_reset_missed_call},
    {"pb_list_vcsel",           app_pts_pbap_list_vcard_select},
    {"pb_list_vcsch",           app_pts_pbap_list_vcard_search},
};

void app_pts_pce_callback(uint8_t device_id, struct btif_pbap_channel_t *pbap_ctl, const struct pbap_callback_parm_t* params)
{
}

void app_pts_pbap_stack_init(void)
{
    btif_pbap_init(app_pts_pce_callback);
}

#endif /* BQB_PROFILE_TEST && BT_PBAP_SUPPORT */

void app_pts_pbap_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST) && defined(BT_PBAP_SUPPORT)
    app_bt_host_add_cmd_table(sizeof(app_pbap_test_cmd_table)/sizeof(app_pbap_test_cmd_table[0]),
        app_pbap_test_cmd_table);
#endif
}
