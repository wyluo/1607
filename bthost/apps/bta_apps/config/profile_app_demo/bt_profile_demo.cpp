/****************************************************************************
 *  Copyright (C) 2025 BES
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 ***************************************************************************/

/**
 * @file    bt_profile_demo.cpp
 * @brief   Copyable classic-BT profile registration template.
 *
 * This file shows how a product application registers the classic BT profiles
 * either one by one (per-profile app_bt_profile_xxx_register()) or in a single
 * call (app_bt_profile_register_all_callback()). The special profiles
 * (dip/iap2/panu/sdp/spp) are kept in app_bt_profile_register_special_profiles()
 * as a copyable template.
 *
 * The per-device context *types* are declared in bt_profile_demo.h; this file
 * only holds the static instances and the per-profile singletons.
 */

#include "bt_profile_demo.h"
#include "bta_bt_api.h"
#include "bta_a2dp_sink.h"
#include "bta_avrcp.h"
#include "bta_hfp_hf.h"
#include "bthost_logger.h"
#include <string.h>
#include <stdbool.h>

#if defined(APP_BT_PROFILE_DEMO_ENABLE)

/**
 ****************************************************************************************
 * @brief       Map a Bluetooth address to a device id (0xFF if addr is NULL).
 *              Used to index the per-device contexts.
 * @param[in]   addr: Pointer to the Bluetooth address of the remote device.
 * @return      Device id (0xFF if addr is NULL).
 ****************************************************************************************
 */
static uint8_t app_bt_profile_dev(const bt_bdaddr_t *addr)
{
    return (addr == NULL) ? (uint8_t)0xFF : bta_get_device_id_by_addr(addr);
}

/* =========================================================================
 * Generic BT (device / link layer)
 * ========================================================================= */

static app_bt_profile_ctx_t s_app_bt_profile_ctx[BT_DEVICE_NUM];

/* Single global callback object of its own (no aggregated type). */
static bt_callbacks_t s_app_bt_profile_acl_cbs = {0};

static void app_bt_profile_acl_connection_cb(const bt_bdaddr_t *addr, bt_connection_state_t state, uint8_t error_code)
{
    uint8_t id = app_bt_profile_dev(addr);
    (void)error_code;
    if (id < BT_DEVICE_NUM)
    {
        s_app_bt_profile_ctx[id].connected = (state == BT_CONN_STATE_CONNECTED);
        if (s_app_bt_profile_ctx[id].connected)
        {
            s_app_bt_profile_ctx[id].address = *addr;
        }
        else
        {
            memset(&s_app_bt_profile_ctx[id].address, 0, sizeof(s_app_bt_profile_ctx[id].address));
        }
    }
    DEBUG_INFO(2, "[app_bt] acl=%d dev=%u", (int)state, id);
}

/**
 * @brief   Register the generic BT (ACL) callbacks to the given slot.
 * @param[in] user: User slot (BT_PROFILE_CB_USER_*).
 * @return  none.
 */
void app_bt_profile_register_acl_callback(bt_callback_user_t user)
{
    static bool inited[BT_PROFILE_CB_USER_MAX] = {0};

    if (user >= BT_PROFILE_CB_USER_MAX || inited[user])
    {
        return;
    }

    s_app_bt_profile_acl_cbs.acl_connection_state_cb = app_bt_profile_acl_connection_cb;
    bta_bt_register_callbacks(user, &s_app_bt_profile_acl_cbs);
    inited[user] = true;
}

bool app_bt_profile_is_acl_connected(const bt_bdaddr_t *addr)
{
    uint8_t id = app_bt_profile_dev(addr);
    return (id < BT_DEVICE_NUM) ? s_app_bt_profile_ctx[id].connected : false;
}

/* =========================================================================
 * A2DP sink profile
 * ========================================================================= */

static app_bt_profile_a2dp_ctx_t s_app_bt_profile_a2dp_ctx[BT_DEVICE_NUM];

static bt_a2dp_sink_callbacks_t s_app_bt_profile_a2dp_cbs = {0};

static void app_bt_profile_a2dp_conn_cb(const bt_bdaddr_t *addr, bt_a2dp_conn_state_t st, uint8_t error_code)
{
    uint8_t id = app_bt_profile_dev(addr);
    (void)error_code;
    if (id < BT_DEVICE_NUM)
    {
        s_app_bt_profile_a2dp_ctx[id].connected = (st == BT_A2DP_CONN_STATE_CONNECTED);
        if (s_app_bt_profile_a2dp_ctx[id].connected)
        {
            s_app_bt_profile_a2dp_ctx[id].address = *addr;
        }
        else
        {
            memset(&s_app_bt_profile_a2dp_ctx[id].address, 0, sizeof(s_app_bt_profile_a2dp_ctx[id].address));
            s_app_bt_profile_a2dp_ctx[id].streaming = false;
        }
    }
}

static void app_bt_profile_a2dp_audio_cb(const bt_bdaddr_t *addr, bt_a2dp_audio_state_t st, uint8_t error_code)
{
    uint8_t id = app_bt_profile_dev(addr);
    (void)error_code;
    if (id < BT_DEVICE_NUM)
    {
        s_app_bt_profile_a2dp_ctx[id].streaming = (st == BT_A2DP_AUDIO_STATE_STARTED);
    }
}

static void app_bt_profile_a2dp_config_cb(const bt_bdaddr_t *addr, const bt_a2dp_audio_config_t *cfg)
{
    (void)addr;
    (void)cfg;
}

/**
 * @brief   Register the A2DP sink callbacks to the given slot.
 * @param[in] user: the user slot (BT_PROFILE_CB_USER_*).
 * @return  none.
 */
void app_bt_profile_a2dp_register(bt_callback_user_t user)
{
    static bool inited[BT_PROFILE_CB_USER_MAX] = {0};

    if (user >= BT_PROFILE_CB_USER_MAX || inited[user])
    {
        return;
    }

    s_app_bt_profile_a2dp_cbs.connection_state_cb = app_bt_profile_a2dp_conn_cb;
    s_app_bt_profile_a2dp_cbs.audio_state_cb      = app_bt_profile_a2dp_audio_cb;
    s_app_bt_profile_a2dp_cbs.audio_config_cb     = app_bt_profile_a2dp_config_cb;

    bta_a2dp_sink_register_callbacks(user, &s_app_bt_profile_a2dp_cbs);
    inited[user] = true;
}

bool app_bt_profile_a2dp_is_connected(const bt_bdaddr_t *addr)
{
    uint8_t id = app_bt_profile_dev(addr);
    return (id < BT_DEVICE_NUM) ? s_app_bt_profile_a2dp_ctx[id].connected : false;
}

bool app_bt_profile_a2dp_is_streaming(const bt_bdaddr_t *addr)
{
    uint8_t id = app_bt_profile_dev(addr);
    return (id < BT_DEVICE_NUM) ? s_app_bt_profile_a2dp_ctx[id].streaming : false;
}

/* =========================================================================
 * AVRCP profile
 * ========================================================================= */

static app_bt_profile_avrcp_ctx_t s_app_bt_profile_avrcp_ctx[BT_DEVICE_NUM];

static bt_avrcp_callbacks_t s_app_bt_profile_avrcp_cbs = {0};

static void app_bt_profile_avrcp_conn_cb(const bt_bdaddr_t *addr, bt_avrcp_conn_state_t st, uint8_t error_code)
{
    uint8_t id = app_bt_profile_dev(addr);
    (void)error_code;
    if (id < BT_DEVICE_NUM)
    {
        s_app_bt_profile_avrcp_ctx[id].connected = (st == BT_AVRCP_CONN_STATE_CONNECTED);
        if (s_app_bt_profile_avrcp_ctx[id].connected)
        {
            s_app_bt_profile_avrcp_ctx[id].address = *addr;
        }
        else
        {
            memset(&s_app_bt_profile_avrcp_ctx[id].address, 0, sizeof(s_app_bt_profile_avrcp_ctx[id].address));
        }
    }
}

static void app_bt_profile_avrcp_notification_rsp_cb(const bt_bdaddr_t *addr, bool changed,
                                                     const bt_avrcp_notification_params_t *params)
{
    (void)addr;
    (void)changed;
    (void)params;
}

/**
 * @brief   Register the AVRCP callbacks to the given slot.
 * @param[in] user: the user slot (BT_PROFILE_CB_USER_*).
 * @return  none.
 */
void app_bt_profile_avrcp_register(bt_callback_user_t user)
{
    static bool inited[BT_PROFILE_CB_USER_MAX] = {0};

    if (user >= BT_PROFILE_CB_USER_MAX || inited[user])
    {
        return;
    }

    s_app_bt_profile_avrcp_cbs.connection_state_cb = app_bt_profile_avrcp_conn_cb;
    s_app_bt_profile_avrcp_cbs.notification_rsp_cb = app_bt_profile_avrcp_notification_rsp_cb;

    bta_avrcp_register_callbacks(user, &s_app_bt_profile_avrcp_cbs);
    inited[user] = true;
}

bool app_bt_profile_avrcp_is_connected(const bt_bdaddr_t *addr)
{
    uint8_t id = app_bt_profile_dev(addr);
    return (id < BT_DEVICE_NUM) ? s_app_bt_profile_avrcp_ctx[id].connected : false;
}

/* =========================================================================
 * HFP HF profile
 * ========================================================================= */

static app_bt_profile_hfp_ctx_t s_app_bt_profile_hfp_ctx[BT_DEVICE_NUM];

static bt_hfp_hf_callbacks_t s_app_bt_profile_hfp_cbs = {0};

static void app_bt_profile_hfp_connection_cb(const bt_bdaddr_t *addr, bt_hfp_conn_state_t state, uint8_t error_code)
{
    uint8_t id = app_bt_profile_dev(addr);
    (void)error_code;
    if (id < BT_DEVICE_NUM)
    {
        s_app_bt_profile_hfp_ctx[id].conn_connected = (state == BT_HFP_CONN_STATE_CONNECTED);
        if (s_app_bt_profile_hfp_ctx[id].conn_connected)
        {
            s_app_bt_profile_hfp_ctx[id].address = *addr;
        }
        else
        {
            memset(&s_app_bt_profile_hfp_ctx[id].address, 0, sizeof(s_app_bt_profile_hfp_ctx[id].address));
            s_app_bt_profile_hfp_ctx[id].audio_connected = false;
            s_app_bt_profile_hfp_ctx[id].call_present    = false;
        }
    }
    DEBUG_INFO(2, "[app_bt_hfp] conn=%d dev=%u", (int)state, id);
}

static void app_bt_profile_hfp_audio_cb(const bt_bdaddr_t *addr, bt_hfp_audio_state_t state,
                                        bt_hfp_audio_codec_t codec, uint8_t error_code)
{
    uint8_t id = app_bt_profile_dev(addr);
    (void)codec;
    (void)error_code;
    if (id < BT_DEVICE_NUM)
    {
        s_app_bt_profile_hfp_ctx[id].audio_connected = (state == BT_HFP_AUDIO_STATE_CONNECTED);
    }
}

static void app_bt_profile_hfp_call_cb(const bt_bdaddr_t *addr, bt_hfp_call_state_t call)
{
    uint8_t id = app_bt_profile_dev(addr);
    if (id < BT_DEVICE_NUM)
    {
        s_app_bt_profile_hfp_ctx[id].call_present = (call == BT_HFP_CALL_PRESENT);
    }
}

/**
 * @brief   Register the HFP HF callbacks to the given slot.
 * @param[in] user: the user slot (BT_PROFILE_CB_USER_*).
 * @return  none.
 */
void app_bt_profile_hfp_register(bt_callback_user_t user)
{
    static bool inited[BT_PROFILE_CB_USER_MAX] = {0};

    if (user >= BT_PROFILE_CB_USER_MAX || inited[user])
    {
        return;
    }

    s_app_bt_profile_hfp_cbs.connection_state_cb = app_bt_profile_hfp_connection_cb;
    s_app_bt_profile_hfp_cbs.audio_status_cb     = app_bt_profile_hfp_audio_cb;
    s_app_bt_profile_hfp_cbs.call_status_cb      = app_bt_profile_hfp_call_cb;

    bta_hfp_hf_register_callbacks(user, &s_app_bt_profile_hfp_cbs);
    inited[user] = true;
}

bool app_bt_profile_hfp_is_audio_active(const bt_bdaddr_t *addr)
{
    uint8_t id = app_bt_profile_dev(addr);
    return (id < BT_DEVICE_NUM) ? s_app_bt_profile_hfp_ctx[id].audio_connected : false;
}

bool app_bt_profile_hfp_is_call_present(const bt_bdaddr_t *addr)
{
    uint8_t id = app_bt_profile_dev(addr);
    return (id < BT_DEVICE_NUM) ? s_app_bt_profile_hfp_ctx[id].call_present : false;
}

/* =========================================================================
 * PBAP client profile
 * ========================================================================= */

static app_bt_profile_pbap_ctx_t s_app_bt_profile_pbap_ctx[BT_DEVICE_NUM];

static bt_pbap_callbacks_t s_app_bt_profile_pbap_cbs = {0};

static void app_bt_profile_pbap_conn_cb(const bt_bdaddr_t *addr, bt_pbap_conn_state_t state,
                                        bt_pbap_report_param_t *param)
{
    uint8_t id = app_bt_profile_dev(addr);
    (void)param;
    if (id < BT_DEVICE_NUM)
    {
        s_app_bt_profile_pbap_ctx[id].connected = (state == BT_PBAP_CONN_STATE_CONNECTED);
        if (s_app_bt_profile_pbap_ctx[id].connected)
        {
            s_app_bt_profile_pbap_ctx[id].address = *addr;
        }
        else
        {
            memset(&s_app_bt_profile_pbap_ctx[id].address, 0, sizeof(s_app_bt_profile_pbap_ctx[id].address));
        }
    }
}

static void app_bt_profile_pbap_search_result_cb(const bt_bdaddr_t *addr, bt_pbap_search_state_t state,
                                                 bt_pbap_report_param_t *param)
{
    (void)addr;
    (void)state;
    (void)param;
}

/**
 * @brief   Register the PBAP client callbacks to the given slot.
 * @param[in] user: the slot (BT_PROFILE_CB_USER_*).
 * @return  none.
 */
void app_bt_profile_pbap_register(bt_callback_user_t user)
{
    static bool inited[BT_PROFILE_CB_USER_MAX] = {0};

    if (user >= BT_PROFILE_CB_USER_MAX || inited[user])
    {
        return;
    }

    s_app_bt_profile_pbap_cbs.connection_state_cb = app_bt_profile_pbap_conn_cb;
    s_app_bt_profile_pbap_cbs.search_result_cb    = app_bt_profile_pbap_search_result_cb;

    bta_pbap_register_callbacks(user, &s_app_bt_profile_pbap_cbs);
    inited[user] = true;
}

bool app_bt_profile_pbap_is_connected(const bt_bdaddr_t *addr)
{
    uint8_t id = app_bt_profile_dev(addr);
    return (id < BT_DEVICE_NUM) ? s_app_bt_profile_pbap_ctx[id].connected : false;
}

/* =========================================================================
 * One-call registration of the classic profiles (no aggregated callback type).
 *
 * Each per-profile callback object is a single global of its own; this helper
 * simply registers all of them on the given user slot so a customer can call a
 * single entry when all profiles are wanted.
 * ========================================================================= */
void app_bt_profile_register_all_callback(bt_callback_user_t user)
{
    app_bt_profile_register_acl_callback(user);
    app_bt_profile_a2dp_register(user);
    app_bt_profile_avrcp_register(user);
    app_bt_profile_hfp_register(user);
    app_bt_profile_pbap_register(user);
}

/**
 ****************************************************************************************
 * @brief       Template for the special profiles (dip/iap2/pan/sdp/spp) that
 *              do NOT fit the "user slot + callbacks struct" model: each needs
 *              its own bta API with different arguments. Copy the snippet for
 *              the profile actually used, fill in the real callback handlers /
 *              init parameters, and move it into this function.
 ****************************************************************************************
 */
void app_bt_profile_register_special_profiles(void)
{
    /* Example (SPP; enable when a product uses SPP). The callback must be
     * defined at FILE SCOPE -- C/C++ forbids defining a function inside
     * another function body -- then only the registration below goes here.
     *
     *     // file scope, above app_bt_profile_register_special_profiles():
     *     static void my_spp_evt_cb(const bt_bdaddr_t *addr, bta_spp_event_t evt,
     *                               const bt_spp_event_params_t *p)
     *     {
     *         (void)addr;
     *         (void)evt;
     *         (void)p;
     *     }
     *
     *     // inside this helper:
     *     bt_spp_callbacks_t spp_cb = {0};
     *     spp_cb.client_event_cb = my_spp_evt_cb;
     *     spp_cb.server_event_cb = my_spp_evt_cb;
     *     bta_spp_init(BT_RFCOMM_CHANNEL_FP, NULL, &spp_cb, NULL, "profile", 4, 1024);
     *     bta_register_dip_info_queried_callback(my_dip_evt_cb);
     *     bta_panu_register_callbacks(&my_panu_cb);
     *     bta_iap2_service_register(&my_iap2_info, &my_iap2_cb);
     */
    (void)0;
}

#endif /* APP_BT_PROFILE_DEMO_ENABLE */
