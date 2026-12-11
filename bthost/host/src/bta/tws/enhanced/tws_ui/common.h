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

#include "bt_common_define.h"

struct ui_attribute_t
{
    bool adv_module;
    bool le_seamless;
    bool ibrt_whitelist;
    // bool standalone_hfp_streaming_master_expected;
    bool dedicated_activity_for_scan;
    bool disable_scan_when_all_record_connected;
    bool sync_nvrec_minimal;

    bool enter_pairing_mode_when_all_disconnected;
    bool enter_pairing_mode_when_reconnect_fail;
    bool enter_pairing_mode_when_record_empty;
    bool enter_pairing_mode_with_roleswitch;
    bool enter_pairing_mode_with_reserve_slot;
    bool enter_pairing_mode_with_disconnect_all;

    bool allow_pairing_mode_only_when_tws_synced_and_both_box_open;

    uint16_t pairing_mode_timeout;
    uint16_t delay_remove_tws_when_box_closed;
    uint16_t no_delay_remove_tws_when_single_closed;
    uint16_t page_count_when_tws_supervision_timeout;
    uint16_t page_count_when_device_supervision_timeout;
    uint16_t ms_delay_page_next_when_device_bt_connected;
    uint16_t lea_reconnect_duration_when_device_supervision_timeout;

    uint16_t delay_page_after_page_timeout;

    bool preserve_record_when_auth_failed;
};

enum box_state_t : uint8_t
{
    BOX_UNKNOWN,
    BOX_IN_CLOSED,
    BOX_IN_OPEN,
    BOX_OUT,
    BOX_OUT_WEARED,
};

#define BT_LINK_NUM_MAX BT_DEVICE_NUM
#define LE_LINK_NUM_MAX BT_DEVICE_NUM
#define DEVICE_TARGET_CONTEXT_NUM_MAX BT_DEVICE_NUM


enum ui_access_mode_t : uint8_t
{
    ACCESS_GENERAL,
    ACCESS_PAIRING,
    ACCESS_RENDEZVOUS,
};

enum ui_product_mode_t : uint8_t
{
    PRODUCT_TWS,
    PRODUCT_FREEMAN,
};

enum ui_stream_type_t : uint8_t
{
    STREAM_ANY,
    STREAM_HFP,
    STREAM_A2DP,
};

enum ui_config_id_t : uint8_t
{
    CONFIG_PRODUCT_MODE     = 0,
    CONFIG_RESERVED_1       = 1, // was CONFIG_ACCESSIABLE, access enable is applied locally now (bt/le apply).
                                 // keep the slot: the id is carried over TWS in request_config_msg_t
    CONFIG_BLOCK_ROLESWITCH = 2,
    CONFIG_DEVICE_NUM_MAX   = 3,

    UI_CONFIG_ID_MAX,
};

enum ui_device_flag_t : uint8_t
{
    DEVICE_BT,
    DEVICE_LEA,
    DEVICE_LE_ACL,
    DEVICE_BIS,

    UI_DEVICE_FLAG_MAX,
};

#define BOTH_SIDE_BT_LINK_NUM_MAX (BT_LINK_NUM_MAX * 2)
#define BOTH_SIDE_LE_LINK_NUM_MAX (LE_LINK_NUM_MAX * 2)


enum tws_unsync_state_t : uint8_t
{
    TWS_UNSYNC_STATE_NONE,
    TWS_UNSYNC_CHECKING,
    TWS_UNSYNC_DELAYING,
    TWS_UNSYNC_DECIDED,
};

struct cod_pair_t
{
    struct bdaddr_t addr;
    uint8_t cod[3];
};

struct ui_summary_t
{
    enum tws_unsync_state_t unsync_state;
    enum ui_access_mode_t access_mode;
    bool roleswitch_blocked;
    bool master_expected;
    enum box_state_t local_box_state;
    enum box_state_t peer_box_state;
    uint8_t configs[UI_CONFIG_ID_MAX];
    uint8_t device_num_maxs[UI_DEVICE_FLAG_MAX];
    struct cod_pair_t local_latest_cods;
    struct cod_pair_t peer_latest_cods;

    struct bdaddr_t devices_by_priority[DEVICE_TARGET_CONTEXT_NUM_MAX];
    uint8_t devices_count;
};

enum page_executor_t : uint8_t
{
    PAGE_EXECUTOR_ALREADY_CONNECTED,
    PAGE_EXECUTOR_PEER,
    PAGE_EXECUTOR_EXHAUSTED,
    PAGE_EXECUTOR_LOCAL_FINAL,
    PAGE_EXECUTOR_LOCAL_CONTINUOUS,
};

#define PAGE_REASON_NUM_MAX 0x04
#define PAGE_REASON_SUPERVISION_TIMEOUT 0x03
#define PAGE_REASON_BOX_STATE_WITH_ADDRS 0x02
#define PAGE_REASON_BOX_STATE 0x01

#define _COUNT_VA_ARGS_(\
     _0, _1,  _2,  _3,  _4,  _5,  _6,  _7,  \
     _8, _9,  _10, _11, _12, _13, _14, _15, \
    _16, _17, _18, _19, _20, _21, _22, _23, \
    _24, _25, _26, _27, _28, _29, _30, _31, \
    _32, _33, _34, _35, _36, _37, _38, _39, \
    _40, _41, _42, _43, _44, _45, _46, _47, \
    _48, _49, _50, _51, _52, _53, _54, _55, \
    _56, _57, _58, _59, _60, _61, _62, _63, \
    N, ...) N

#define COUNT_VA_ARGS(...) _COUNT_VA_ARGS_( \
    0, ##__VA_ARGS__,\
    63, 62, 61, 60, 59, 58, 57, 56, \
    55, 54, 53, 52, 51, 50, 49, 48, \
    47, 46, 45, 44, 43, 42, 41, 40, \
    39, 38, 37, 36, 35, 34, 33, 32, \
    31, 30, 29, 28, 27, 26, 25, 24, \
    23, 22, 21, 20, 19, 18, 17, 16, \
    15, 14, 13, 12, 11, 10,  9,  8, \
     7,  6,  5,  4,  3,  2,  1,  0)

#define _EXPAND_CONCAT(a, b) a##b
#define EXPAND_CONCAT(a, b) _EXPAND_CONCAT(a, b)

#define MAKE_FLAGS_1(a) (1 << (a))
#define MAKE_FLAGS_2(a, b) (1 << (a) | 1 << (b))
#define MAKE_FLAGS_3(a, b, c) (1 << (a) | 1 << (b) | 1 << (c))
#define MAKE_FLAGS_4(a, b, c, d) (1 << (a) | 1 << (b) | 1 << (c) | 1 << (d))
#define MAKE_FLAGS_5(a, b, c, d, e) (1 << (a) | 1 << (b) | 1 << (c) | 1 << (d) | 1 << (e))
#define MAKE_FLAGS_6(a, b, c, d, e, f) (1 << (a) | 1 << (b) | 1 << (c) | 1 << (d) | 1 << (e) | 1 << (f))
#define MAKE_FLAGS_7(a, b, c, d, e, f, g) (1 << (a) | 1 << (b) | 1 << (c) | 1 << (d) | 1 << (e) | 1 << (f) | 1 << (g))

#define MAKE_FLAGS(...) EXPAND_CONCAT(MAKE_FLAGS_, COUNT_VA_ARGS(__VA_ARGS__))(__VA_ARGS__)
