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
#include "app_ble_adv.h"
#include "bthost_logger.h"

#include "hci_i.h"
#include "besbt.h"
#include "bt_drv_reg_op.h"
#include "bes_me_api.h"

#ifndef ADV_DATA_LEN
#define ADV_DATA_LEN                    (0x1F)
#endif
#ifndef BLE_ADV_FLAG_PART_LEN
#define BLE_ADV_FLAG_PART_LEN           (0x03)
#endif
#ifndef BLE_ADV_DATA_WITHOUT_FLAG_LEN
#define BLE_ADV_DATA_WITHOUT_FLAG_LEN   (ADV_DATA_LEN)
#endif
#ifndef BLE_ADV_DATA_WITH_FLAG_LEN
#define BLE_ADV_DATA_WITH_FLAG_LEN      (ADV_DATA_LEN - BLE_ADV_FLAG_PART_LEN)
#endif
#ifndef SCAN_RSP_DATA_LEN
#define SCAN_RSP_DATA_LEN               (0x1F)
#endif

typedef struct
{
    // External params
    union
    {
        // Adv instant param info
        ble_adv_activity_t adv_info;
        // Same as ble_adv_activity_t
        struct
        {
            /// Adv info provided by internal
            uint8_t adv_handle;
            /// Adv param to be filled by external
            BLE_ADV_USER_E user;
            uint32_t custom_adv_interval_ms;
            gap_adv_param_t adv_param;
        };
    };
    // Internal params
    bool adv_is_started;
    app_ble_adv_activity_func adv_activity_func;
    bt_bdaddr_t local_rpa;
#ifdef BLE_WATCH_ADAPTER
    bool adv_from_adapter;
#endif
} ble_adv_actv_int_t;

typedef struct
{
    ble_adv_actv_int_t adv[BLE_ADV_ACTV_ENV_NUM_MAX];
    uint32_t adv_force_disabled;
    uint8_t adv_force_switch_by_upper : 1;
    app_ble_enable_adv_cb_func enable_adv_callback;
    app_ble_adv_mgr_cb_func adv_mgr_callback;
} app_ble_adv_env_t;

static app_ble_adv_env_t app_ble_adv_env;

void app_ble_stop_adv_generic(void);
static void app_ble_impl_refresh_adv(void);
static ble_adv_actv_int_t *app_ble_find_adv_activity(uint8_t adv_handle);
extern bool app_is_arrive_at_max_ble_connections(void);
extern bt_addr_type_t app_ble_get_own_addr_type(bool use_rpa_gen);
extern int app_ble_server_callback(uintptr_t connhdl, gap_adv_event_t event, gap_adv_callback_param_t param);
extern void app_ble_global_handle(ble_event_t *event, void *output);

static app_ble_adv_env_t *app_ble_adv_get_env()
{
    return &app_ble_adv_env;
}

void app_ble_adv_init(app_ble_adv_mgr_cb_func cb)
{
    uint8_t i = 0;
    ble_adv_actv_int_t *adv = NULL;
    app_ble_adv_env_t *g = app_ble_adv_get_env();
    int max_size = ARRAY_SIZE(g->adv);

    memset(g, 0, sizeof(app_ble_adv_env_t));

    for (i = 0; i < max_size; i += 1)
    {
        adv = g->adv + i;
        memset(adv, 0, sizeof(ble_adv_actv_int_t));
        adv->adv_handle = GAP_INVALID_ADV_HANDLE;
    }

    g->adv_mgr_callback = cb;
}

void app_ble_adv_deinit(void)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();

    app_ble_stop_adv_generic();

    memset(g, 0, sizeof(app_ble_adv_env_t));
}

void app_ble_enable_adv_cb_register(app_ble_enable_adv_cb_func cb)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();

    g->enable_adv_callback = cb;
}

const uint8_t *app_ble_get_local_rpa_by_adv_hdl(uint8_t adv_hdl)
{
    ble_adv_actv_int_t *p_actv = app_ble_find_adv_activity(adv_hdl);

    if (p_actv == NULL)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_ADV_HANDLE, adv_hdl);
        return NULL;
    }

    if (p_actv->adv_param.own_addr_type != BT_ADDR_TYPE_PUB_IA &&
            p_actv->adv_param.own_addr_type != BT_ADDR_TYPE_RND_IA)
    {
        CO_LOG_ERR_2(BT_STS_INVALID_TYPE, adv_hdl,
                     p_actv->adv_param.own_addr_type);
    }

    return p_actv->local_rpa.address;
}

static void app_ble_read_local_rpa_cmpl(uint16_t cmd_opcode, struct hci_cmd_evt_param_t *param)
{
    struct hci_le_read_local_rpa_cmpl *cmpl = (struct hci_le_read_local_rpa_cmpl *)param->cmpl_event;
    ble_adv_actv_int_t *p_actv = (ble_adv_actv_int_t *)param->priv;

    if (cmpl->status == HCI_ERROR_NO_ERROR && p_actv)
    {
        CO_LOG_INFO_S_3(*(cmpl->local_rpa), ARPA, *(cmpl->local_rpa + 1), *(cmpl->local_rpa + 3), *(cmpl->local_rpa + 5));
        memcpy(p_actv->local_rpa.address, cmpl->local_rpa, sizeof(cmpl->local_rpa));
    }
    else
    {
        CO_LOG_ERR_2(BT_STS_INVALID_STATUS, cmpl->status, p_actv);
        memset(&p_actv->local_rpa, 0, sizeof(p_actv->local_rpa));
    }
}

static void app_ble_read_local_rpa_addr_impl(const ble_adv_actv_int_t *p_actv)
{
    if (p_actv && p_actv->adv_is_started &&
            p_actv->adv_param.own_addr_type >= BT_ADDR_TYPE_PUB_IA)
    {
        gap_read_local_rpa(p_actv->adv_param.peer_type,
                           &p_actv->adv_param.peer_addr,
                           app_ble_read_local_rpa_cmpl, (void *)p_actv);
    }
    else if (p_actv == NULL || p_actv->adv_is_started == false)
    {
        CO_LOG_ERR_2(BT_STS_INVALID_ADV_HANDLE, p_actv ? p_actv->adv_is_started : 0,
                     p_actv ? p_actv->adv_param.own_addr_type : 0xFF);
    }
}

void app_ble_adv_on_state_changed(uint8_t adv_hdl, bool started, uint8_t err_code)
{
    ble_event_t cb_event;
    ble_adv_actv_int_t *p_actv = app_ble_find_adv_activity(adv_hdl);

    if (p_actv == NULL)
    {
        return;
    }

    memset(&cb_event, 0, sizeof(ble_event_t));

    if (started == true)
    {
        CO_LOG_INFO_S_3(BT_STS_ADV_STATUS, ADVS, adv_hdl, p_actv->user, err_code);

        if (err_code != 0)
        {
            cb_event.evt_type = BLE_ADV_STARTING_FAILED_EVENT;
            cb_event.p.adv_starting_failed_handled.adv_user = p_actv->user;
            cb_event.p.adv_starting_failed_handled.err_code = err_code;
            app_ble_global_handle(&cb_event, NULL);
            return;
        }

        p_actv->adv_is_started = true;
        // Read RPA addr when adv is started
        if (p_actv->adv_param.own_addr_type >= BT_ADDR_TYPE_PUB_IA)
        {
            app_ble_read_local_rpa_addr_impl(p_actv);
        }
        else
        {
            memset(&p_actv->local_rpa, 0, sizeof(p_actv->local_rpa));
        }

        cb_event.evt_type = BLE_ADV_STARTED_EVENT;
        cb_event.p.adv_started_handled.adv_user = p_actv->user;
        app_ble_global_handle(&cb_event, NULL);
    }
    else
    {
        CO_LOG_INFO_S_2(BT_STS_ADV_STATUS, ADVT, adv_hdl, p_actv->user);

        p_actv->adv_is_started = false;

        cb_event.evt_type = BLE_ADV_STOPPED_EVENT;
        cb_event.p.adv_stopped_handled.adv_user = p_actv->user;
        app_ble_global_handle(&cb_event, NULL);
    }
}

void app_ble_read_local_rpa_by_adv_hdl(uint8_t adv_hdl)
{
    if (bt_defer_curr_func_1(app_ble_read_local_rpa_by_adv_hdl,
                             bt_fixed_param(adv_hdl)))
    {
        return;
    }

    app_ble_read_local_rpa_addr_impl(app_ble_find_adv_activity(adv_hdl));
}

bool ble_adv_is_allowed(void)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();

    if (!gap_stack_is_ready())
    {
        return false;
    }

    if (!g->adv_force_switch_by_upper && g->adv_force_disabled)
    {
        CO_LOG_ERR_1(BT_STS_ADV_FORCE_DISABLED, g->adv_force_disabled);
        return false;
    }

    if (app_is_arrive_at_max_ble_connections())
    {
        CO_LOG_WAR_1(BT_STS_REACH_MAX_NUMBER, BLE_CONNECTION_MAX);
        return false;
    }

    return true;
}

void app_ble_dt_set_flags(gap_adv_param_t *adv_param, bool simu_bredr_support)
{
    uint8_t discoverable_mode = GAP_FLAGS_LE_NON_DISCOVERABLE_MODE;

    if (adv_param->connectable || adv_param->scannable)
    {
        discoverable_mode = GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE | GAP_FLAGS_SIMU_LE_BREDR_TO_SAME_DEVICE;
    }
    else
    {
        discoverable_mode = GAP_FLAGS_LE_NON_DISCOVERABLE_MODE;
    }

    if (discoverable_mode && adv_param->start_bg_advertising)
    {
        discoverable_mode = GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE | GAP_FLAGS_SIMU_LE_BREDR_TO_SAME_DEVICE;
    }

    gap_dt_add_flags(&adv_param->adv_data, discoverable_mode, simu_bredr_support);
}

void app_ble_dt_set_local_name(gap_adv_param_t *adv_param, const char *cust_le_name)
{
    if (!gap_dt_buf_find_type(&adv_param->adv_data, GAP_DT_SHORT_LOCAL_NAME, GAP_DT_COMPLETE_LOCAL_NAME))
    {
        gap_dt_add_local_le_name(&adv_param->adv_data, adv_param->use_legacy_pdu, cust_le_name);
    }
}

void app_ble_clean_adv_param(gap_adv_param_t *adv_param)
{
    gap_dt_buf_clear(&adv_param->adv_data);
    gap_dt_buf_clear(&adv_param->scan_rsp_data);
    memset(adv_param, 0, sizeof(gap_adv_param_t));
}

static ble_adv_actv_int_t *app_ble_find_adv_activity(uint8_t adv_handle)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();
    ble_adv_actv_int_t *adv = NULL;
    int activity_count = ARRAY_SIZE(g->adv);
    int i = 0;

    if (adv_handle == GAP_INVALID_ADV_HANDLE)
    {
        return NULL;
    }

    for (; i < activity_count; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_handle == adv_handle)
        {
            return adv;
        }
    }

    return NULL;
}

static void app_ble_free_adv_param_buf(const gap_adv_param_t *param)
{
    gap_dt_buf_clear((gap_dt_buf_t *)&param->adv_data);
    gap_dt_buf_clear((gap_dt_buf_t *)&param->scan_rsp_data);
}

static void app_ble_refresh_advertising(uint8_t adv_handle, gap_adv_param_t *adv_param)
{
    bt_bdaddr_t zero_addr = {{0}};

    //------------------------------own addr type---------------------------
    // Do not use random address and do not use_custom_local_addr
    if ((adv_param->use_custom_local_addr == false &&
            adv_param->own_addr_type != BT_ADDR_TYPE_RANDOM) ||
            // No custom local address
            memcmp(&adv_param->custom_local_addr, &zero_addr, sizeof(bt_bdaddr_t)) == 0)
    {
        adv_param->own_addr_type = app_ble_get_own_addr_type(adv_param->own_addr_use_rpa);
    }

    //----------------------------peer type/addr ---------------------------
    /*
     * Check rpa addr needed whenever peer addr not set, if peer addr is set:
     *
     * 1.Directed adv use peer addr to ensure target AdvA fill with peer addr, and
     *
     * 2.Adv use peer addr to specific resolving list item irk to generate rpa:
     *   If Own_Address_Type equals 0x02 or 0x03, the Peer_Address parameter
     *   contains the peer??s Identity Address and the Peer_Address_Type parameter
     *   contains the peer??s Identity Type (i.e., 0x00 or 0x01). These parameters are
     *   used to locate the corresponding local IRK in the resolving list; this IRK is used
     *   to generate their own address used in the advertisement.
     *
     */
    do
    {
        // Directed adv can not use fake rpa because should specifc peer addr and can not change
        if (adv_param->directed_adv == true)
        {
            break;
        }
        // Public or random addr use 01 72 fc or 01 35 20 to specific own addr, not use peer addr
        if (adv_param->own_addr_type < BT_ADDR_TYPE_PUB_IA)
        {
            break;
        }
        // If peer addr is not specifified and want to use fake rpa
        if (memcmp(&adv_param->peer_addr, &zero_addr, sizeof(bt_bdaddr_t)) == 0 &&
                adv_param->use_fake_btc_rpa_when_no_irk_exist == true)
        {
            // Fake rpa list item added, so use this to generate rpa
            adv_param->peer_type = BT_ADDR_TYPE_PUBLIC;
            adv_param->peer_addr = *(bt_bdaddr_t *)bt_get_ble_local_address();
        }
    } while (0);

    gap_refresh_advertising(adv_handle, adv_param, app_ble_server_callback);

    app_ble_free_adv_param_buf(adv_param);
}

bool app_ble_is_in_advertising_state(void)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();
    ble_adv_actv_int_t *adv = NULL;
    int max_size = ARRAY_SIZE(g->adv);
    int i = 0;

    for (i = 0; i < max_size; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_is_started)
        {
            return true;
        }
    }

    return false;
}

bool app_ble_is_adv_advertising(uint8_t adv_hdl)
{
    ble_adv_actv_int_t *adv = NULL;

    if (adv_hdl == GAP_INVALID_ADV_HANDLE)
    {
        return false;
    }

    adv = app_ble_find_adv_activity(adv_hdl);

    return adv && adv->adv_is_started == true;
}

ble_adv_activity_t *app_ble_register_normal_adv(uint8_t adv_handle, app_ble_adv_activity_func adv_activity_func)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();
    ble_adv_actv_int_t *adv = NULL;
    ble_adv_actv_int_t *found = NULL;
    int max_size = ARRAY_SIZE(g->adv);
    int i = 0;

#ifndef BLE_WATCH_ADAPTER
    if (adv_activity_func == NULL)
    {
        CO_LOG_ERR_0(BT_STS_INVALID_PARAMS);
        return NULL;
    }
#endif

    if (adv_handle >= BLE_MAX_FIXED_ADV_HANDLE)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_ADV_HANDLE, adv_handle);
        return NULL;
    }

    adv = app_ble_find_adv_activity(adv_handle);
    if (adv)
    {
        adv->adv_activity_func = adv_activity_func;
        found = adv;
        goto label_found_and_return;
    }

    for (i = 0; i < max_size; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_handle == GAP_INVALID_ADV_HANDLE)
        {
            adv->adv_activity_func = adv_activity_func;
            adv->adv_handle = adv_handle;
            found = adv;
            break;
        }
    }

label_found_and_return:
    if (found)
    {
        CO_LOG_INFO_1(adv_handle, adv_activity_func);
        app_ble_clean_adv_param(&adv->adv_param);
        return &(found->adv_info);
    }

    return NULL;
}

void app_ble_unregister_normal_adv(uint8_t adv_handle)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();
    ble_adv_actv_int_t *adv = NULL;
    int max_size = ARRAY_SIZE(g->adv);
    int i = 0;

    if (adv_handle >= BLE_MAX_FIXED_ADV_HANDLE)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_ADV_HANDLE, adv_handle);
        return;
    }

    for (i = 0; i < max_size; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_handle == adv_handle)
        {
            gap_disable_advertising(adv_handle, true, GAP_ADV_DISABLE_BY_APP_BLE);
            app_ble_clean_adv_param(&adv->adv_param);
            adv->adv_activity_func = NULL;
            adv->adv_handle = GAP_INVALID_ADV_HANDLE;
            adv->adv_is_started = false;
            break;
        }
    }

    return;
}

ble_adv_activity_t *app_ble_get_advertising_by_user(BLE_ADV_USER_E user)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();
    ble_adv_actv_int_t *adv = NULL;
    int max_size = ARRAY_SIZE(g->adv);
    int i = 0;

    for (i = 0; i < max_size; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_activity_func && adv->user == user)
        {
            return &(adv->adv_info);
        }
    }

    return NULL;
}

void app_ble_param_set_adv_interval(BLE_ADV_INTERVALREQ_USER_E adv_intv_user,
                                    BLE_ADV_USER_E adv_user, uint32_t interval_ms)
{
    ble_adv_actv_int_t *adv = (ble_adv_actv_int_t *)app_ble_get_advertising_by_user(adv_user);

    if (adv && (adv->custom_adv_interval_ms != interval_ms))
    {
        adv->custom_adv_interval_ms = interval_ms;
        // Adv is started and need to refresh its param
        if (adv->adv_is_started == true)
        {
            app_ble_refresh_adv_state_generic();
        }
    }
}

static void app_ble_set_adv_interval(ble_adv_activity_t *adv)
{
    uint32_t min_custom_adv_interval_ms = 0;

    if (adv->custom_adv_interval_ms == 0)
    {
        return;
    }

    // An range value for more reasonable interval selected by controller, min is 20ms
    min_custom_adv_interval_ms = CO_MAX_VALUE(adv->custom_adv_interval_ms - 10, 20);

    adv->adv_param.has_custom_adv_timing = true;

    if (adv->custom_adv_interval_ms < 100)
    {
        adv->adv_param.fast_advertising = true;
        adv->adv_param.adv_timing.min_adv_fast_interval_slot = min_custom_adv_interval_ms * 8 / 5;
        adv->adv_param.adv_timing.max_adv_fast_interval_slot = adv->custom_adv_interval_ms * 8 / 5;
        adv->adv_param.adv_timing.min_adv_fast_interval_coded_slot = min_custom_adv_interval_ms * 8 / 5;
        adv->adv_param.adv_timing.max_adv_fast_interval_coded_slot = adv->custom_adv_interval_ms * 8 / 5;
    }
    else
    {
        adv->adv_param.fast_advertising = false;
        adv->adv_param.adv_timing.min_adv_slow_interval_slot = min_custom_adv_interval_ms * 8 / 5;
        adv->adv_param.adv_timing.max_adv_slow_interval_slot = adv->custom_adv_interval_ms * 8 / 5;
        adv->adv_param.adv_timing.min_adv_slow_interval_coded_slot = min_custom_adv_interval_ms * 8 / 5;
        adv->adv_param.adv_timing.max_adv_slow_interval_coded_slot = adv->custom_adv_interval_ms * 8 / 5;
    }
}

void app_ble_set_adv_tx_power_dbm(ble_adv_activity_t *adv, int8_t tx_power_dbm)
{
    if (tx_power_dbm != -127 && tx_power_dbm != 127)
    {
        adv->adv_param.has_prefer_adv_tx_power = true;
        adv->adv_param.adv_tx_power = tx_power_dbm;
    }
    else
    {
        adv->adv_param.has_prefer_adv_tx_power = false;
        adv->adv_param.adv_tx_power = GAP_UNKNOWN_TX_POWER;
    }
}

void app_ble_set_adv_tx_power_level(ble_adv_activity_t *adv, BLE_ADV_TX_POWER_LEVEL_E tx_power_level)
{
    app_ble_set_adv_tx_power_dbm(adv, btdrv_reg_op_txpwr_idx_to_rssidbm(tx_power_level));
}

static uint16_t app_ble_parse_out_service_uuid(uint8_t *data, uint16_t len, gap_dt_buf_t *out_uuid_16, gap_dt_buf_t *out_uuid_128)
{
    gap_dt_head_t *curr = (gap_dt_head_t *)data;
    const uint8_t *data_type_ptr = NULL;
    uint16_t removed_len = 0;
    uint16_t left = len;
    uint16_t item_data_len = 0;
    uint16_t data_type_len = 0;
    bool remove_data_type = false;

    if (data == NULL || len <= sizeof(gap_dt_head_t) || len > EXT_ADV_DATA_LEN)
    {
        return 0;
    }

    while (curr->length && left >= curr->length + 1)
    {
        item_data_len = curr->length + 1;
        data_type_len = curr->length - 1;
        data_type_ptr = ((uint8_t *)curr) + 2;
        remove_data_type = false;
        if (curr->ad_type == GAP_DT_SRVC_UUID_16_INCP_LIST || curr->ad_type == GAP_DT_SRVC_UUID_16_CMPL_LIST)
        {
            if (data_type_len && (data_type_len % 2) == 0)
            {
                gap_dt_add_raw_data(out_uuid_16, data_type_ptr, data_type_len);
            }
            else
            {
                CO_LOG_ERR_2(BT_STS_INVALID_ADV_DATA, curr->ad_type, data_type_len);
            }
            remove_data_type = true;
        }
        else if (curr->ad_type == GAP_DT_SRVC_UUID_128_INCP_LIST || curr->ad_type == GAP_DT_SRVC_UUID_128_CMPL_LIST)
        {
            if (data_type_len && (data_type_len % 16) == 0)
            {
                gap_dt_add_raw_data(out_uuid_128, data_type_ptr, data_type_len);
            }
            else
            {
                CO_LOG_ERR_2(BT_STS_INVALID_ADV_DATA, curr->ad_type, data_type_len);
            }
            remove_data_type = true;
        }
        else if (curr->ad_type == GAP_DT_FLAGS || curr->ad_type == GAP_DT_APPEARANCE)
        {
            remove_data_type = true;
        }
        if (remove_data_type)
        {
            removed_len += item_data_len;
            left -= item_data_len;
            if (left)
            {
                memmove(curr, ((uint8_t *)curr) + item_data_len, left);
            }
        }
        else
        {
            left -= item_data_len;
            curr = (gap_dt_head_t *)(((uint8_t *)curr) + item_data_len);
        }
    }

    return len - removed_len;
}

static void app_ble_dt_add_adv_data(ble_adv_activity_t *adv, BLE_ADV_PARAM_T *a)
{
    gap_dt_buf_t adv_data_uuid_16_list = {0};
    gap_dt_buf_t adv_data_uuid_128_list = {0};
    gap_dt_buf_t scan_rsp_uuid_16_list = {0};
    gap_dt_buf_t scan_rsp_uuid_128_list = {0};
    gap_dt_buf_t *dest_adv_data = &adv->adv_param.adv_data;
    gap_dt_buf_t *dest_scan_rsp = &adv->adv_param.scan_rsp_data;
    gap_dt_buf_t adv_buf_b = {0};
    gap_dt_buf_t scan_buf_b = {0};
    const uint8_t *left_adv_data_a = NULL;
    const uint8_t *left_adv_data_b = NULL;
    const uint8_t *left_scan_rsp_a = NULL;
    const uint8_t *left_scan_rsp_b = NULL;
    uint8_t left_adv_data_len_a = 0;
    uint8_t left_adv_data_len_b = 0;
    uint8_t left_scan_rsp_len_a = 0;
    uint8_t left_scan_rsp_len_b = 0;

    left_adv_data_len_a = app_ble_parse_out_service_uuid(a->advData, a->advDataLen, &adv_data_uuid_16_list, &adv_data_uuid_128_list);
    left_adv_data_a = a->advData;

    left_scan_rsp_len_a = app_ble_parse_out_service_uuid(a->scanRspData, a->scanRspDataLen, &scan_rsp_uuid_16_list, &scan_rsp_uuid_128_list);
    left_scan_rsp_a = a->scanRspData;

    /**
     * adv data
     *
     */
    if (adv_data_uuid_16_list.ppb && adv_data_uuid_16_list.ppb->len)
    {
        gap_dt_head_t head;
        head.length = adv_data_uuid_16_list.ppb->len + 1;
        head.ad_type = GAP_DT_SRVC_UUID_16_CMPL_LIST;
        gap_dt_add_raw_data(dest_adv_data, (uint8_t *)&head, sizeof(head));
        gap_dt_add_raw_data(dest_adv_data, ppb_get_data(adv_data_uuid_16_list.ppb), adv_data_uuid_16_list.ppb->len);
    }

    if (adv_data_uuid_128_list.ppb && adv_data_uuid_128_list.ppb->len)
    {
        gap_dt_head_t head;
        head.length = adv_data_uuid_128_list.ppb->len + 1;
        head.ad_type = GAP_DT_SRVC_UUID_128_CMPL_LIST;
        gap_dt_add_raw_data(dest_adv_data, (uint8_t *)&head, sizeof(head));
        gap_dt_add_raw_data(dest_adv_data, ppb_get_data(adv_data_uuid_128_list.ppb), adv_data_uuid_128_list.ppb->len);
    }

    if (left_adv_data_a && left_adv_data_len_a)
    {
        gap_dt_add_raw_data(dest_adv_data, left_adv_data_a, left_adv_data_len_a);
    }

    if (left_adv_data_b && left_adv_data_len_b)
    {
        gap_dt_add_raw_data(dest_adv_data, left_adv_data_b, left_adv_data_len_b);
    }

    /**
     * scan rsp data
     *
     */
    if (adv->adv_param.scannable || (adv->adv_param.use_legacy_pdu && adv->adv_param.connectable))
    {
        if (scan_rsp_uuid_16_list.ppb && scan_rsp_uuid_16_list.ppb->len)
        {
            gap_dt_head_t head;
            head.length = scan_rsp_uuid_16_list.ppb->len + 1;
            head.ad_type = GAP_DT_SRVC_UUID_16_CMPL_LIST;
            gap_dt_add_raw_data(dest_scan_rsp, (uint8_t *)&head, sizeof(head));
            gap_dt_add_raw_data(dest_scan_rsp, ppb_get_data(scan_rsp_uuid_16_list.ppb), scan_rsp_uuid_16_list.ppb->len);
        }

        if (scan_rsp_uuid_128_list.ppb && scan_rsp_uuid_128_list.ppb->len)
        {
            gap_dt_head_t head;
            head.length = scan_rsp_uuid_128_list.ppb->len + 1;
            head.ad_type = GAP_DT_SRVC_UUID_128_CMPL_LIST;
            gap_dt_add_raw_data(dest_scan_rsp, (uint8_t *)&head, sizeof(head));
            gap_dt_add_raw_data(dest_scan_rsp, ppb_get_data(scan_rsp_uuid_128_list.ppb), scan_rsp_uuid_128_list.ppb->len);
        }

        if (left_scan_rsp_a && left_scan_rsp_len_a)
        {
            gap_dt_add_raw_data(dest_scan_rsp, left_scan_rsp_a, left_scan_rsp_len_a);
        }

        if (left_scan_rsp_b && left_scan_rsp_len_b)
        {
            gap_dt_add_raw_data(dest_scan_rsp, left_scan_rsp_b, left_scan_rsp_len_b);
        }
    }

    gap_dt_buf_clear(&adv_data_uuid_16_list);
    gap_dt_buf_clear(&adv_data_uuid_128_list);
    gap_dt_buf_clear(&scan_rsp_uuid_16_list);
    gap_dt_buf_clear(&scan_rsp_uuid_128_list);
    gap_dt_buf_clear(&adv_buf_b);
    gap_dt_buf_clear(&scan_buf_b);
}

static uint8_t app_ble_get_ad_flags(BLE_ADV_PARAM_T *adv_param)
{
    uint8_t ltv_pos = 0;
    // Fetch out ad flags
    if ((adv_param->advData[ltv_pos++] == 2)
            && (adv_param->advData[ltv_pos++] == GAP_DT_FLAGS))
    {
        return adv_param->advData[ltv_pos];
    }

    return 0;
}

void app_ble_disable_advertising(uint8_t adv_handle)
{
    POSSIBLY_UNUSED uint32_t ca = CO_LR_ADDRESS;
    ble_adv_actv_int_t *adv = NULL;

    if (bt_defer_curr_func_1(app_ble_disable_advertising, bt_fixed_param(adv_handle)))
    {
        return;
    }

    if (adv_handle == GAP_INVALID_ADV_HANDLE)
    {
        return;
    }

    CO_LOG_INFO_S_2(BT_STS_TERMINATE, TADV, adv_handle, ca);

    gap_disable_advertising(adv_handle, true, GAP_ADV_DISABLE_BY_APP_BLE);

    adv = app_ble_find_adv_activity(adv_handle);
    if (adv)
    {
        adv->adv_is_started = false;
    }
}

uint16_t app_ble_adv_find_appearance_type(const uint8_t *data, uint16_t data_len)
{
    uint16_t appearance = 0;
    gap_dt_buf_t adv_data_buf = {0};
    const gap_dt_head_t *appearance_data = NULL;

    gap_dt_add_raw_data(&adv_data_buf, data, data_len);
    appearance_data = gap_dt_buf_find_type(&adv_data_buf, GAP_DT_APPEARANCE, 0);
    if (appearance_data)
    {
        appearance = *(uint16_t *)(appearance_data + 1);
    }
    gap_dt_buf_clear(&adv_data_buf);

    return appearance;
}

uint8_t app_ble_get_adv_hdl_by_user(BLE_ADV_USER_E user)
{
    uint8_t advHdl;
    switch (user)
    {
        case USER_GFPS:
            advHdl = BLE_GFPS_ADV_HANDLE;
            break;

        case USER_SWIFT:
            advHdl = BLE_SWIFT_ADV_HANDLE;
            break;

        case USER_BLE_AUDIO:
            advHdl = BLE_AUDIO_ADV_HANDLE;
            break;

        case USER_AI:
            advHdl = BLE_AI_ADV_HANDLE;
            break;

        case USER_INTERCONNECTION:
        case USER_TILE:
            advHdl = BLE_BASIC_ADV_HANDLE;
            break;

        case USER_BLE_CUSTOMER_0:
            advHdl = BLE_CUSTOMER0_ADV_HANDLE;
            break;
        case USER_BLE_CUSTOMER_1:
            advHdl = BLE_CUSTOMER1_ADV_HANDLE;
            break;
        case USER_BLE_CUSTOMER_2:
            advHdl = BLE_CUSTOMER2_ADV_HANDLE;
            break;
        case USER_BLE_CUSTOMER_3:
            advHdl = BLE_CUSTOMER3_ADV_HANDLE;
            break;

        default:
            advHdl = BLE_BASIC_ADV_HANDLE;
            break;
    }
    return advHdl;
}

uint8_t app_ble_filter_duplicate_data(uint8_t *ori, uint8_t oriLen, uint8_t *data, uint8_t dataLen)
{
    uint8_t leftLen = 0;
    uint8_t totalLen = dataLen;
    uint8_t tempOriLen = 0;
    uint8_t tempData[dataLen];
    gap_dt_head_t *oriHeader = NULL;
    gap_dt_head_t *dataHeader = NULL;
    uint8_t *oriPtr = ori;
    uint8_t *dataPtr = data;
    bool isFilter = false;

    while (dataLen)
    {
        dataHeader = (gap_dt_head_t *)dataPtr;
        oriPtr = ori;
        tempOriLen = oriLen;
        isFilter = false;
        while (tempOriLen)
        {
            oriHeader = (gap_dt_head_t *)oriPtr;
            if (!memcmp(oriPtr, dataPtr, dataHeader->length + 1))
            {
                isFilter = true;
                break;
            }
            tempOriLen -= oriHeader->length + 1;
            oriPtr += oriHeader->length + 1;
        }

        if (!isFilter)
        {
            memcpy(tempData + leftLen, dataPtr, dataHeader->length + 1);
            leftLen += dataHeader->length + 1;
        }
        dataPtr += dataHeader->length + 1;
        dataLen -= dataHeader->length + 1;
    }

    if (totalLen != leftLen)
    {
        memcpy(data, tempData, leftLen);
    }
    return leftLen;
}

void app_ble_adv_set_param(BLE_ADV_PARAM_T *param)
{
    if (!param || (param->adv_actv_user >= BLE_ADV_ACTIVITY_USER_NUM))
    {
        DEBUG_VERBOSE(0, "%s invalid param!!!", __func__);
        return;
    }

    uint8_t adv_hdl = app_ble_get_adv_hdl_by_user(param->advUser);

    ble_adv_activity_t *defaultAdv = app_ble_get_advertising_by_user(param->advUser);

#ifdef BLE_WATCH_ADAPTER
    if (defaultAdv == NULL)
    {
        defaultAdv = app_ble_register_normal_adv(adv_hdl, NULL);
    }

    ble_adv_actv_int_t *adv_int = app_ble_find_adv_activity(adv_hdl);

    if (adv_int != NULL)
    {
        adv_int->adv_from_adapter = true;
    }
#endif

    if (defaultAdv == NULL)
    {
        DEBUG_VERBOSE(0, "%s invalid adv user %d!!!", __func__, param->advUser);
        return;
    }

    bool legacy_adv = false;
    bool connectable = false;
    bool scannable = false;
    bool directed = false;
    bt_bdaddr_t zero_addr = {{0}};

    param->advDataLen = app_ble_filter_duplicate_data((uint8_t *)gap_dt_buf_data(&defaultAdv->adv_param.adv_data),
                                                      gap_dt_buf_len(&defaultAdv->adv_param.adv_data),
                                                      param->advData, param->advDataLen);

    param->scanRspDataLen = app_ble_filter_duplicate_data((uint8_t *)gap_dt_buf_data(&defaultAdv->adv_param.scan_rsp_data),
                                                          gap_dt_buf_len(&defaultAdv->adv_param.scan_rsp_data),
                                                          param->scanRspData, param->scanRspDataLen);

    if (gap_filter_list_user_item_exist(BLE_WHITE_LIST_USER_MOBILE) || gap_filter_list_user_item_exist(BLE_WHITE_LIST_USER_TWS))
    {
        defaultAdv->adv_param.policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS_IN_LIST;
    }
    else
    {
        defaultAdv->adv_param.policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    }

    legacy_adv = (param->advMode == ADV_MODE_LEGACY);
    connectable = (param->advType != ADV_TYPE_NON_CONN_SCAN && param->advType != ADV_TYPE_NON_CONN_NON_SCAN);
    scannable = (param->advType == ADV_TYPE_UNDIRECT || param->advType == ADV_TYPE_NON_CONN_SCAN || param->advType == ADV_TYPE_CONN_EXT_ADV);
    directed = (param->advType == ADV_TYPE_DIRECT_LDC || param->advType == ADV_TYPE_DIRECT_HDC);

    defaultAdv->user = param->advUser;
    defaultAdv->adv_handle = adv_hdl;
    defaultAdv->adv_param.connectable = connectable;
    defaultAdv->adv_param.scannable = scannable;
    defaultAdv->adv_param.directed_adv = directed;
    defaultAdv->adv_param.high_duty_directed_adv = (param->advType == ADV_TYPE_DIRECT_HDC);
    defaultAdv->adv_param.use_legacy_pdu = legacy_adv;
    defaultAdv->adv_param.include_tx_power_data = true;
    defaultAdv->adv_param.own_addr_use_rpa = (param->localAddrType >= BLE_ADV_RPA_OR_PUB);
    defaultAdv->adv_param.peer_type = (bt_addr_type_t)param->peerAddr.addr_type;
    defaultAdv->adv_param.peer_addr = *(bt_bdaddr_t *)param->peerAddr.addr;

    if (memcmp(&param->localAddr, &zero_addr, sizeof(bt_bdaddr_t)) != 0)
    {
        defaultAdv->adv_param.use_custom_local_addr = true;
        memcpy(&defaultAdv->adv_param.custom_local_addr, param->localAddr, 6);
    }

    if (param->advInterval)
    {
        defaultAdv->custom_adv_interval_ms = param->advInterval;
    }
    app_ble_set_adv_tx_power_dbm(defaultAdv, btdrv_reg_op_txpwr_idx_to_rssidbm(param->advTxPwr));

    uint8_t ad_flags = app_ble_get_ad_flags(param);
    if (param->isBleFlagsAdvDataConfiguredByAppLayer && ad_flags && \
            !gap_dt_buf_find_type(&defaultAdv->adv_param.adv_data, GAP_DT_FLAGS, 0))
    {
        gap_dt_add_data_type(&defaultAdv->adv_param.adv_data, GAP_DT_FLAGS, &ad_flags, sizeof(ad_flags));
    }

    uint16_t appearance = 0;
    //find adv data appearance type
    appearance = app_ble_adv_find_appearance_type(param->advData, param->advDataLen);
    if (appearance)
    {
        gap_dt_add_data_type(&defaultAdv->adv_param.adv_data, GAP_DT_APPEARANCE, (uint8_t *)&appearance, sizeof(uint16_t));
        appearance = 0;
    }

    //find scan rsp data appearance type
    appearance = app_ble_adv_find_appearance_type(param->scanRspData, param->scanRspDataLen);
    if (appearance)
    {
        gap_dt_add_data_type(&defaultAdv->adv_param.scan_rsp_data, GAP_DT_APPEARANCE, (uint8_t *)&appearance, sizeof(uint16_t));
        appearance = 0;
    }

    app_ble_dt_add_adv_data(defaultAdv, param);

    DEBUG_INFO(0, "[ADV_LEN] %d [DATA]:", gap_dt_buf_len(&defaultAdv->adv_param.adv_data));
    DUMP8_I(gap_dt_buf_data(&defaultAdv->adv_param.adv_data), gap_dt_buf_len(&defaultAdv->adv_param.adv_data));
    DEBUG_INFO(0, "[SCAN_RSP_LEN] %d [DATA]:", gap_dt_buf_len(&defaultAdv->adv_param.scan_rsp_data));
    DUMP8_I(gap_dt_buf_data(&defaultAdv->adv_param.scan_rsp_data), gap_dt_buf_len(&defaultAdv->adv_param.scan_rsp_data));

    if (legacy_adv)
    {
        RUNTIME_ASSERT(BLE_ADV_DATA_WITHOUT_FLAG_LEN >= gap_dt_buf_len(&defaultAdv->adv_param.adv_data), "[BLE][ADV]adv data exceed");
        RUNTIME_ASSERT(SCAN_RSP_DATA_LEN >= gap_dt_buf_len(&defaultAdv->adv_param.scan_rsp_data), "[BLE][ADV]scan response data exceed");
    }

    param->advDataLen = gap_dt_buf_len(&defaultAdv->adv_param.adv_data);
    memcpy(param->advData, gap_dt_buf_data(&defaultAdv->adv_param.adv_data), param->advDataLen);
    param->scanRspDataLen = gap_dt_buf_len(&defaultAdv->adv_param.scan_rsp_data);
    memcpy(param->scanRspData, gap_dt_buf_data(&defaultAdv->adv_param.scan_rsp_data), param->scanRspDataLen);
}

void app_ble_process_adv_param(ble_adv_activity_t *src, ble_adv_activity_t *dst)
{
    app_ble_clean_adv_param(&dst->adv_param);

    gap_dt_buf_t adv_data = {0};
    gap_dt_buf_t scan_rsp_data = {0};

    gap_dt_add_raw_data(&adv_data, gap_dt_buf_data(&src->adv_param.adv_data), gap_dt_buf_len(&src->adv_param.adv_data));
    gap_dt_add_raw_data(&scan_rsp_data, gap_dt_buf_data(&src->adv_param.scan_rsp_data), gap_dt_buf_len(&src->adv_param.scan_rsp_data));

    gap_dt_buf_clear(&src->adv_param.adv_data);
    gap_dt_buf_clear(&src->adv_param.scan_rsp_data);

    memcpy(dst, src, sizeof(ble_adv_activity_t));

    if (!gap_dt_buf_find_type(&adv_data, GAP_DT_FLAGS, 0))
    {
        app_ble_dt_set_flags(&dst->adv_param, false);
    }

    gap_dt_add_raw_data(&src->adv_param.adv_data, gap_dt_buf_data(&adv_data), gap_dt_buf_len(&adv_data));
    gap_dt_add_raw_data(&src->adv_param.scan_rsp_data, gap_dt_buf_data(&scan_rsp_data), gap_dt_buf_len(&scan_rsp_data));
    gap_dt_add_raw_data(&dst->adv_param.adv_data, gap_dt_buf_data(&adv_data), gap_dt_buf_len(&adv_data));
    gap_dt_add_raw_data(&dst->adv_param.scan_rsp_data, gap_dt_buf_data(&scan_rsp_data), gap_dt_buf_len(&scan_rsp_data));

    gap_dt_buf_clear(&adv_data);
    gap_dt_buf_clear(&scan_rsp_data);
}

static void app_ble_impl_refresh_adv(void)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();
    ble_adv_actv_int_t *adv = NULL;
    int activity_count = ARRAY_SIZE(g->adv);
    int i = 0;
    POSSIBLY_UNUSED bool adv_enable = false;

    if (!ble_adv_is_allowed())
    {
        for (i = 0; i < activity_count; i += 1)
        {
            adv = g->adv + i;
            app_ble_disable_advertising(adv->adv_handle);
        }
        return;
    }

    // Check whether adding parsing list is in progress
    if (gap_is_refresh_adv_after_addr_reso_enable())
    {
        return;
    }

    for (i = 0; i < activity_count; i += 1)
    {
        adv = g->adv + i;

        if (adv->adv_param.own_addr_use_rpa && (!gap_address_reso_is_enabled()))
        {
            continue;
        }

#ifdef BLE_WATCH_ADAPTER
        if (adv->adv_from_adapter)
        {
            CO_LOG_INFO_1(adv->adv_handle, adv->user);

            if (g->enable_adv_callback && g->enable_adv_callback(adv->user))
            {
                CO_LOG_INFO_S_1(BT_STS_REFRESH_ADV, FAEN, adv->adv_handle);
                app_ble_set_adv_interval(&(adv->adv_info));
                app_ble_refresh_advertising(adv->adv_handle, &adv->adv_param);
            }
            else
            {
                CO_LOG_INFO_S_1(BT_STS_ADV_STATUS, FDIS, adv->adv_handle);
                app_ble_disable_advertising(adv->adv_handle);
            }
        }
#else

        if (adv->adv_activity_func == NULL)
        {
            continue;
        }

        app_ble_clean_adv_param(&adv->adv_param);

        if (g->adv_mgr_callback == NULL)
        {
            adv_enable = adv->adv_activity_func(&(adv->adv_info));
        }
        else
        {
            adv_enable = g->adv_mgr_callback(&(adv->adv_info), adv->adv_activity_func);
        }

        if (adv_enable)
        {
            CO_LOG_INFO_S_1(BT_STS_REFRESH_ADV, FAEN, adv->adv_handle);
            app_ble_set_adv_interval(&(adv->adv_info));
            app_ble_refresh_advertising(adv->adv_handle, &adv->adv_param);
        }
        else
        {
            CO_LOG_VBS_S_1(BT_STS_ADV_STATUS, FDIS, adv->adv_handle);
            app_ble_disable_advertising(adv->adv_handle);
        }
#endif
    }
}

void app_ble_impl_stop_adv(void)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();
    ble_adv_actv_int_t *adv = NULL;
    int i = 0;

    for (i = 0; i < ARRAY_SIZE(g->adv); i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_is_started)
        {
            app_ble_disable_advertising(adv->adv_handle);
        }
    }
}

void app_ble_stop_adv_generic(void)
{
    CO_LOG_VBS_S_1(BT_STS_TERMINATE, TADV, CO_LR_ADDRESS);
    bt_exec_async_0(false, app_ble_impl_stop_adv);
}

void app_ble_refresh_adv_state_generic(void)
{
    CO_LOG_INFO_S_1(BT_STS_REFRESH_ADV, FADV, CO_LR_ADDRESS);
    bt_exec_async_0(false, app_ble_impl_refresh_adv);
}

void app_ble_force_switch_adv(enum BLE_ADV_SWITCH_USER_E user, bool enable_adv)
{
    POSSIBLY_UNUSED uint32_t ca = CO_LR_ADDRESS;
    app_ble_adv_env_t *g = app_ble_adv_get_env();

    if (enable_adv)
    {
        g->adv_force_disabled &= ~(1 << user);
    }
    else
    {
        g->adv_force_disabled |= (1 << user);
    }

    CO_LOG_INFO_S_3(BT_STS_ADV_STATUS, SWTC, (user << 4) | enable_adv, g->adv_force_disabled, ca);

    app_ble_refresh_adv_state_generic();
}

bool app_ble_is_adv_registered(uint8_t adv_hdl)
{
    return app_ble_find_adv_activity(adv_hdl) != NULL;
}

void app_ble_adv_force_switch_by_upper(bool enable)
{
    app_ble_adv_env_t *g = app_ble_adv_get_env();

    g->adv_force_switch_by_upper = enable;
}
