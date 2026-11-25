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

#pragma once

#include "bt_base_types.h"

typedef enum {
    BT_CONN_STATE_DISCONNECTED = 0,
    BT_CONN_STATE_CONNECTED,
} bt_connection_state_t;

typedef enum {
    BT_NOT_ACCESSIBLE        = 0x00,
    BT_DISCOVERABLE_ONLY     = 0x01,
    BT_CONNECTABLE_ONLY      = 0x02,
    BT_GENERAL_ACCESSIBLE    = 0x03,
    BT_LIMITED_ACCESSIBLE    = 0x13,
} bt_access_mode_t;

typedef enum {
    BT_LINK_ACTIVE_MODE = 0x00,
    BT_LINK_HOLD_MODE   = 0x01,
    BT_LINK_SNIFF_MODE  = 0x02,
    BT_LINK_PARK_MODE   = 0x03,
} bt_link_mode_t;

typedef struct {
    uint8_t version;
    uint16_t company_id;
    uint16_t subversion;
} bt_remote_version_t;

typedef struct {
    uint16_t maxInterval;
    uint16_t minInterval;
    uint16_t attempt;
    uint16_t timeout;
} bt_sniff_info_t;

typedef struct
{
    uint8_t error_code;
    uint8_t codec;
    uint16_t sco_handle;
    uint8_t interval;
    uint8_t window;
} bt_sco_param_t;

typedef enum
{
    BT_ROLE_CENTRAL     = 0x00,
    BT_ROLE_PERIPHERAL  = 0x01,
    BT_ROLE_UNKNOWN     = 0xff,
} bt_role_t;

typedef enum
{
    BT_SCAN_TYPE_PAGE_SCAN = 1,
    BT_SCAN_TYPE_INQUIRY_SCAN,
} bt_scan_type_t;

typedef enum
{
    BT_AUDIO_CHANNEL_SELECT_STEREO,
    BT_AUDIO_CHANNEL_SELECT_LRMERGE,
    BT_AUDIO_CHANNEL_SELECT_LCHNL,
    BT_AUDIO_CHANNEL_SELECT_RCHNL,
} bt_audio_channel_select_t;

typedef struct
{
    uint8_t page_scan_repeat_mode;
    int8_t rssi;
    uint16_t clock_offset;
    uint32_t class_of_device;
    uint8_t *eir;// Extended Inquiry response
} bt_inquiry_result_params_t;

typedef struct {
    uint8_t data[240];
} bt_extended_inquiry_response_t;

/**
 ****************************************************************************************
 * @brief       Uniform callback user (registration) enum for the generic
 *              Bluetooth callbacks (bta_bt_*).
 *              Slot names/order are aligned with the per-profile user enums
 *              (bt_a2dp_sink_callback_user_t / bt_hfp_hf_callback_user_t /
 *              bt_avrcp_callback_user_t) so a single module name maps to the
 *              same slot across every profile.
 *              A copyable registration template using these slots is in the
 *              profile app demo
 *              (bthost/apps/bta_apps/config/profile_app_demo/bt_profile_demo.h).
 ****************************************************************************************
 */
typedef enum
{
    BT_PROFILE_CB_USER_BTA        = 0,
    BT_PROFILE_CB_USER_APP        = 1,
    BT_PROFILE_CB_USER_DEPRECATED = 2,
    BT_PROFILE_CB_USER_GFPS       = 3,
    BT_PROFILE_CB_USER_CUSTOMER   = 4,
    BT_PROFILE_CB_USER_TEST       = 5,
    BT_PROFILE_CB_USER_AUDIO      = 6,
    BT_PROFILE_CB_USER_MODULE_1   = 7,  /* reserved internal module (e.g. profile app demo hooks) */
    /* New slots MUST be appended before BT_PROFILE_CB_USER_MAX with explicit
     * values; existing values are fixed and must never be renumbered
     * (ABI/persistence). */
    BT_PROFILE_CB_USER_BTH_IF     = 8,
    BT_PROFILE_CB_USER_BT_WATCH   = 9,
    BT_PROFILE_CB_USER_MAX        = 10,
} bt_callback_user_t;

typedef void (*bt_inquiry_result_cb)(const bt_bdaddr_t *address, const bt_inquiry_result_params_t *params);

typedef void (*bt_inquiry_complete_cb)(const bt_bdaddr_t *address, uint8_t error_code);

typedef void (*bt_access_mode_changed_cb)(bt_access_mode_t mode);

typedef void (*bt_acl_connection_state_cb)(const bt_bdaddr_t *address, bt_connection_state_t state, uint8_t error_code);

typedef void (*bt_sco_connection_state_cb)(const bt_bdaddr_t *address, bt_connection_state_t state, bt_sco_param_t *param);

typedef void (*bt_link_mode_changed_cb)(const bt_bdaddr_t *address, bt_link_mode_t mode, uint16_t interval, uint8_t error_code);

typedef void (*bt_role_discovered_cb)(const bt_bdaddr_t *address, bt_role_t role, uint8_t error_code);

typedef void (*bt_role_changed_cb)(const bt_bdaddr_t *address, bt_role_t role, uint8_t error_code);

typedef void (*bt_authenticated_cb)(const bt_bdaddr_t *address, uint8_t error_code);

typedef void (*bt_encrypt_changed_cb)(const bt_bdaddr_t *address, bool encrypted, uint8_t error_code);

typedef void (*bt_bond_changed_cb)(const bt_bdaddr_t *address, bool bonded, uint8_t error_code);

typedef void (*bt_remote_name_cb)(const bt_bdaddr_t *address, const uint8_t *name, uint8_t len);

typedef struct
{
    bt_inquiry_result_cb        inquiry_result_cb;
    bt_inquiry_complete_cb      inquiry_complete_cb;
    bt_access_mode_changed_cb   access_mode_changed_cb;
    bt_acl_connection_state_cb  acl_connection_state_cb;
    bt_sco_connection_state_cb  sco_connection_state_cb;
    bt_link_mode_changed_cb     link_mode_changed_cb;
    bt_role_discovered_cb       role_discovered_cb;
    bt_role_changed_cb          role_changed_cb;
    bt_authenticated_cb         authenticated_cb;
    bt_encrypt_changed_cb       encrypt_changed_cb;
    bt_bond_changed_cb          bond_changed_cb;
    bt_remote_name_cb           remote_name_cb;
} bt_callbacks_t;
