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
#ifndef __BT_PROFILE_DEMO_H__
#define __BT_PROFILE_DEMO_H__

#include "bt_types.h"
#include "bt_base_types.h"
#include "bt_a2dp_types.h"
#include "bt_avrcp_types.h"
#include "bt_hfp_types.h"
#include "bt_pbap_types.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef APP_BT_PROFILE_DEMO_ENABLE

/* =========================================================================
 * Per-device context types (kept in the demo header so customers see the data
 * layout of the copyable template).
 * ========================================================================= */
typedef struct
{
    bt_bdaddr_t address;    /**< remote device address (all-zero when disconnected) */
    bool        connected;
} app_bt_profile_ctx_t;

typedef struct
{
    bt_bdaddr_t address;    /**< remote device address (all-zero when disconnected) */
    bool        connected;
    bool        streaming;
} app_bt_profile_a2dp_ctx_t;

typedef struct
{
    bt_bdaddr_t address;    /**< remote device address (all-zero when disconnected) */
    bool        connected;
} app_bt_profile_avrcp_ctx_t;

typedef struct
{
    bt_bdaddr_t address;        /**< remote device address (all-zero when disconnected) */
    bool        conn_connected;
    bool        audio_connected;
    bool        call_present;
} app_bt_profile_hfp_ctx_t;

typedef struct
{
    bt_bdaddr_t address;    /**< remote device address (all-zero when disconnected) */
    bool        connected;
} app_bt_profile_pbap_ctx_t;

/* =========================================================================
 * Generic BT (device / link layer)
 * -------------------------------------------------------------------------
 * Functions of this copyable module consistently use the "app_bt_profile_"
 * prefix (including the connection/ACL callbacks and the dev helper).
 * ========================================================================= */

/**
 ****************************************************************************************
 * @brief       Register the generic BT (ACL/link) callbacks to the given user slot.
 * @param[in]   user: User slot (BT_PROFILE_CB_USER_*).
 * @return      none
 ****************************************************************************************
 */
void app_bt_profile_register_acl_callback(bt_callback_user_t user);

/**
 ****************************************************************************************
 * @brief       Query whether the ACL link tracked by this module is connected.
 * @param[in]   addr: Pointer to the Bluetooth address of the remote device.
 * @return      true if connected, false otherwise.
 ****************************************************************************************
 */
bool app_bt_profile_is_acl_connected(const bt_bdaddr_t *addr);

/* =========================================================================
 * Profile registration
 * ========================================================================= */

/**
 ****************************************************************************************
 * @brief       One-call registration of all classic profiles on the given slot.
 *              Registers generic BT as well as the A2DP sink / AVRCP / HFP HF /
 *              PBAP client callbacks. Each per-profile callback object is a
 *              single global of its own (no aggregated callback type is used).
 * @param[in]   user: User slot (BT_PROFILE_CB_USER_*).
 * @return      none
 ****************************************************************************************
 */
void app_bt_profile_register_all_callback(bt_callback_user_t user);

/**
 ****************************************************************************************
 * @brief       Template for the special profiles (dip/iap2/panu/sdp/spp) that
 *              do NOT fit the "user slot + callbacks struct" model. Copy the
 *              per-profile bta_*_init/_register_*() snippet that the product
 *              actually uses and move it into this function.
 * @return      none
 ****************************************************************************************
 */
void app_bt_profile_register_special_profiles(void);

/* =========================================================================
 * A2DP (sink) profile
 * ========================================================================= */

/**
 ****************************************************************************************
 * @brief       Register the A2DP sink callbacks on the given slot.
 * @param[in]   user: User slot (BT_PROFILE_CB_USER_*).
 * @return      none
 ****************************************************************************************
 */
void app_bt_profile_a2dp_register(bt_callback_user_t user);

bool app_bt_profile_a2dp_is_connected(const bt_bdaddr_t *addr);

bool app_bt_profile_a2dp_is_streaming(const bt_bdaddr_t *addr);

/* =========================================================================
 * AVRCP profile
 * ========================================================================= */

void app_bt_profile_avrcp_register(bt_callback_user_t user);

bool app_bt_profile_avrcp_is_connected(const bt_bdaddr_t *addr);

/* =========================================================================
 * HFP HF profile
 * ========================================================================= */

void app_bt_profile_hfp_register(bt_callback_user_t user);

bool app_bt_profile_hfp_is_audio_active(const bt_bdaddr_t *addr);

bool app_bt_profile_hfp_is_call_present(const bt_bdaddr_t *addr);

/* =========================================================================
 * PBAP client profile
 * ========================================================================= */

void app_bt_profile_pbap_register(bt_callback_user_t user);

bool app_bt_profile_pbap_is_connected(const bt_bdaddr_t *addr);

#endif /* APP_BT_PROFILE_DEMO_ENABLE */

#ifdef __cplusplus
}
#endif

#endif /* __BT_PROFILE_DEMO_H__ */
