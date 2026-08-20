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

#include "common.h"

#include "bthost_logger.h"
#include "bluetooth_bt_api.h"

#define SSTR_MAX 6

struct _sstr_t
{
    char data[SSTR_MAX];
};

struct _sstr_t _bdaddr2sstr(const struct bdaddr_t *addr);
#define bdaddr2sstr(p) _bdaddr2sstr(p).data

void assert_thread();
bool bdaddrcmp(const struct bdaddr_t *a, const struct bdaddr_t *b);

extern const struct ui_attribute_t *const g_ui_attribute;


// In this context, R and L are independent of the physical earbud orientation.
// In terms of functionality, R serves as the Master and L as the Slave.
// To draw an analogy, R behaves like a Server, while L behaves like a Client.
enum consensus_id_t : uint8_t
{
    CONSENSUS_R,
    CONSENSUS_L,

    CONSENSUS_ID_MAX,
};

struct device_target_context_t
{
    struct bdaddr_t addr;
    uint8_t flags;

    uint8_t order;
    uint16_t page_reason_map[PAGE_REASON_NUM_MAX];
} __attribute__ ((__packed__));

struct consensus_bt_state_t
{
    struct bdaddr_t addr;
    bool disconnecting;
} __attribute__ ((__packed__));

struct consensus_le_state_t
{
    struct bdaddr_t addr;
    bool acl_raw_connected[CONSENSUS_ID_MAX];
} __attribute__ ((__packed__));

struct target_context_t
{
    enum tws_unsync_state_t unsync_state;
    enum ui_access_mode_t access_mode;
    enum consensus_id_t master_expected;
    enum box_state_t box_states[CONSENSUS_ID_MAX];

    uint8_t configs[UI_CONFIG_ID_MAX];
    uint8_t device_num_maxs[UI_DEVICE_FLAG_MAX];

    enum ui_stream_type_t streaming_type[CONSENSUS_ID_MAX];
    struct bdaddr_t streaming[CONSENSUS_ID_MAX];

    struct bdaddr_t preferred;
    uint16_t tws_page_reason_map[PAGE_REASON_NUM_MAX];
    struct device_target_context_t devices[DEVICE_TARGET_CONTEXT_NUM_MAX];
    struct consensus_bt_state_t bt_links[BOTH_SIDE_BT_LINK_NUM_MAX];
    struct consensus_le_state_t le_links[BOTH_SIDE_LE_LINK_NUM_MAX];
    struct cod_pair_t latest_cods[CONSENSUS_ID_MAX];
} __attribute__ ((__packed__));



#define TRANSACTION_NUM_MAX 16

#define PAGE_TIMEOUT_DEFAULT 0x2000

#define REASON_PAGE_TIMEOUT 0x04
#define REASON_SUPERVISION_TIMEOUT 0x08

enum scan_enable_t : uint8_t
{
    SCAN_DISABLED,
    SCAN_JUST_CONNECTABLE,
    SCAN_DISCOVERABLE_CONNECTABLE,
    SCAN_LIMITED,
};

enum target_bt_link_state_t : uint8_t
{
    TARGET_BT_LINK_STATE_NONE,
    TARGET_BT_ACL_ENCRYPTED,
    // TARGET_IBRT_STABILIZED,
};

enum target_le_link_state_t : uint8_t
{
    TARGET_LE_LINK_STATE_NONE,
    TARGET_LE_DISCONNECTED,
    TARGET_LE_CONNECTED,
};

struct bt_link_target_t
{
    enum page_executor_t page_executor;
    struct bdaddr_t addr;
    enum target_bt_link_state_t bt_link_state;
};

struct le_link_target_t
{
    struct bdaddr_t addr;
    enum target_le_link_state_t le_link_state;
};

enum adv_type_t : uint8_t
{
    ADV_DISABLED,
    ADV_JUST_CONNECTABLE,
    ADV_EAGERLY_CONNECTABLE,
    ADV_DISCOVERABLE_CONNECTABLE,
};

struct ui_target_t
{
    bool ibrt_required;
    bool master_expected; // ibrt_master
    struct bt_link_target_t bt_links_expected[BT_LINK_NUM_MAX];
    struct le_link_target_t le_links_expected[LE_LINK_NUM_MAX];

    bool keep_tws;
    enum page_executor_t tws_page_executor;

    enum scan_enable_t scan_enable;
    enum adv_type_t adv_type;
    bool block_ibrt;

    uint8_t bt_connected_limited;
    uint8_t lea_connected_limited;
};

enum whitelist_slot_t
{
    SLOT_ACTIVE,
    SLOT_TRIGGERED,

    WHITELIST_SLOT_MAX,
};

enum tws_msg_opcode_t : uint8_t
{
    SYNC_TWS, SYNC_TWS_REPLY,
    SYNC_NVREC, SYNC_NVREC_REPLY,
    SYNC_NVREC_MINIMAL, SYNC_NVREC_MINIMAL_REPLY,
    UI_REQUEST, CONSENSUS_NOTIFICATION,

    UNSYNC_ACK, DBG_SYNC_NVREC, DBG_SECURITY_CHECK, DBG_SECURITY_CHECK_REPLY,

    TWS_MSG_OPCODE_MAX,
};

struct tws_msg_header_t
{
    enum consensus_id_t id;
    enum tws_msg_opcode_t opcode;
} __attribute__ ((__packed__));

enum ui_request_opcode_t : uint8_t
{
    REQUEST_CONFIG,
    REQUEST_DEVICE_NUM_MAX,
    REQUEST_DEVICE_FLAG_NUM_MAX,

    REQUEST_BOX_STATE_WITH_ADDRS,
    REQUEST_BOX_STATE,
    REQUEST_ACCESS_MODE,
    REQUEST_ROLESWITCH,

    REQUEST_TOUCH_DEVICE, REQUEST_PREFER_DEVICE,
    REQUEST_ADD_DEVICE_SOFT, REQUEST_ADD_DEVICE_HARD,
    REQUEST_REMOVE_DEVICE, REQUEST_REMOVE_ALL_DEVICE,

    REQUEST_REMOVE_TWS,

    REQUEST_PAGE_ALL, REQUEST_PAGE_TWS, REQUEST_ADV_ALL,
    REQUEST_CLEAR_ALL_DEVICE_PAGE, REQUEST_CLEAR_TWS_PAGE,

    REQUEST_REMOVE_BOND,
    REQUEST_STREAMING_DEVICE,



    REQUEST_TWS_UNSYNC_CHECKING_TIMEOUT, REQUEST_TWS_UNSYNC_DELAYING_TIMEOUT,

    REQUEST_BT_ACL_RAW_CONNECTED, REQUEST_BT_ACL_AUTH,
    REQUEST_BT_ACL_DISCONNECTED, REQUEST_DEVICE_PAGE_TIMEOUT, REQUEST_TWS_PAGE_TIMEOUT,
    REQUEST_LE_ACL_CONNECTED, REQUEST_LE_ACL_DISCONNECTED,

    REQUEST_BT_INCOMING,

    CONSENSUS_TWS_SYNCED, CONSENSUS_TWS_UNSYNCED,

    UI_REQUEST_OPCODE_MAX,
};

struct ui_request_header_t
{
    struct tws_msg_header_t tws_msg_header;

    uint8_t transaction_id;
    enum ui_request_opcode_t opcode;
} __attribute__ ((__packed__));

#define consensus_header_t ui_request_header_t

struct consensus_tws_synced_packet_t
{
    struct consensus_header_t consensus_header;
    struct target_context_t target_context;
    bool restart_pairing_timer;
} __attribute__ ((__packed__));

struct consensus_tws_unsynced_packet_t
{
    struct consensus_header_t consensus_header;
    enum consensus_id_t master_expected;
    uint8_t reason;
    struct bdaddr_t reserved_addrs[BT_LINK_NUM_MAX];
} __attribute__ ((__packed__));

struct request_config_msg_t
{
    struct ui_request_header_t ui_request_header;
    enum ui_config_id_t id;
    uint8_t value;
} __attribute__ ((__packed__));

struct request_device_num_max_msg_t
{
    struct ui_request_header_t ui_request_header;
    uint8_t device_num_max;
    struct bdaddr_t reserved_addrs[DEVICE_TARGET_CONTEXT_NUM_MAX];
} __attribute__ ((__packed__));

struct request_device_flag_num_max_msg_t
{
    struct ui_request_header_t ui_request_header;
    enum ui_device_flag_t flag;
    uint8_t value;
} __attribute__ ((__packed__));

struct request_box_state_with_addrs_msg_t
{
    struct ui_request_header_t ui_request_header;
    enum box_state_t box_state;
    uint16_t device_page_count;
    uint16_t tws_page_count;

    // derived from struct request_box_state_msg_t
    struct bdaddr_t bt_addrs[BT_LINK_NUM_MAX];
    struct bdaddr_t le_addrs[LE_LINK_NUM_MAX];
} __attribute__ ((__packed__));

struct request_box_state_msg_t
{
    struct ui_request_header_t ui_request_header;
    enum box_state_t box_state;
    uint16_t device_page_count;
    uint16_t tws_page_count;
} __attribute__ ((__packed__));

struct request_access_mode_msg_t
{
    struct ui_request_header_t ui_request_header;
    enum ui_access_mode_t access_mode;
} __attribute__ ((__packed__));

struct request_roleswitch_msg_t
{
    struct ui_request_header_t ui_request_header;
    bool master_expected;
} __attribute__ ((__packed__));

struct request_add_device_msg_t
{
    struct ui_request_header_t ui_request_header;
    struct bdaddr_t addr;
    enum ui_device_flag_t flag;

    uint8_t reason;
    uint16_t page_count;
    uint16_t adv_duration;
} __attribute__ ((__packed__));

struct request_device_flags_msg_t
{
    struct ui_request_header_t ui_request_header;
    struct bdaddr_t addrs[DEVICE_TARGET_CONTEXT_NUM_MAX];
    uint8_t flags;
} __attribute__ ((__packed__));

struct request_page_count_msg_t
{
    struct ui_request_header_t ui_request_header;
    uint8_t count;
    uint8_t reason;
} __attribute__ ((__packed__));

struct request_adv_all_msg_t
{
    struct ui_request_header_t ui_request_header;
    uint8_t duration;
    uint8_t reason;
} __attribute__ ((__packed__));

struct request_with_addrs_msg_t
{
    struct ui_request_header_t ui_request_header;
    struct bdaddr_t addrs[DEVICE_TARGET_CONTEXT_NUM_MAX];
} __attribute__ ((__packed__));

struct request_with_addr_msg_t
{
    struct ui_request_header_t ui_request_header;
    struct bdaddr_t addr;
} __attribute__ ((__packed__));

struct request_bt_acl_auth_msg_t
{
    struct ui_request_header_t ui_request_header;
    struct bdaddr_t addr;
    bool initiator;
    uint8_t reason;
    uint8_t lk[16];
} __attribute__ ((__packed__));

struct request_with_addr_and_reason_msg_t
{
    struct ui_request_header_t ui_request_header;
    struct bdaddr_t addr;
    uint8_t reason;
} __attribute__ ((__packed__));

struct request_streaming_msg_t
{
    struct ui_request_header_t ui_request_header;
    struct bdaddr_t addr;
    enum ui_stream_type_t type;
} __attribute__ ((__packed__));

struct request_bt_incoming_msg_t
{
    struct ui_request_header_t ui_request_header;
    struct bdaddr_t addr;
    uint8_t cod[3];

    bool accept;
    struct bdaddr_t preempt_hint;
    struct bdaddr_t reserve_hint;
} __attribute__ ((__packed__));

struct request_lea_incoming_msg_t
{
    struct ui_request_header_t ui_request_header;
    struct bdaddr_t addr;

    bool accept;
    struct bdaddr_t preempt_hint;
    struct bdaddr_t reserve_hint;
} __attribute__ ((__packed__));
