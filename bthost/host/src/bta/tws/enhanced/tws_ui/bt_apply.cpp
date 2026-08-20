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

#include "bt_apply.h"
#include "internal_of_apply.h"

#include "page_and_scan.h"

#include "btm_i.h"
#include "bts_bt_if.h"
#include "bts_bt_conn.h"
#include "bts_tws_api.h"
#include "bts_ibrt_conn.h"
#include "bts_ibrt_tws_switch.h"
#include "bts_tws_role_switch_ble.h"

#include "factory_section.h"
#include "bluetooth_nv_mgr.h"

enum incoming_state_t
{
    INCOMING_STATE_NONE, // i.e. acl connected or ibrt connected (if disconnted, link_status_quo will be removed)
    INCOMING_PENDING, INCOMING_ACCEPTED, INCOMING_REJECTED,
};

struct link_status_quo_t
{
    struct bdaddr_t addr;
    enum incoming_state_t incoming_state;
    bool encrypted;
    uint8_t transaction_waiting;
    bool unbinding;
};
#define BT_LINK_STATUS_QUO_NUM_MAX (BT_LINK_NUM_MAX + CONSENSUS_ID_MAX)

struct context_t
{
    uint8_t transaction_id;

    uint8_t incoming_cod[3];
    struct link_status_quo_t links[BT_LINK_STATUS_QUO_NUM_MAX];

    struct bdaddr_t ibrt_whitelist[WHITELIST_SLOT_MAX];
};

static struct ui_target_t g_target;
static struct context_t g_context;

void bt_apply_init()
{
    page_and_scan_init();
    g_context.transaction_id = 0xff;
}

static uint8_t find_unused_link_status_quo()
{
    uint8_t index = 0;

    for (; index < BT_LINK_STATUS_QUO_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(g_context.links[index].addr.address))
        {
            break;
        }
    }

    ASSERT(BT_LINK_STATUS_QUO_NUM_MAX != index, "%s overflow", __func__);

    return index;
}

static uint8_t find_link_status_quo_by_addr(const struct bdaddr_t *addr)
{
    uint8_t index = 0;
    for (; index < BT_LINK_STATUS_QUO_NUM_MAX; ++index)
    {
        if (bdaddrcmp(&g_context.links[index].addr, addr))
        {
            break;
        }
    }
    return index;
}

uint8_t bt_apply_count_link_status_quo()
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < BT_LINK_STATUS_QUO_NUM_MAX; ++index)
    {
        if (!bt_is_allzero_bdaddr(g_context.links[index].addr.address))
        {
            ++count;
        }
    }
    return count;
}

static void stop_ibrt(const struct bdaddr_t *addr)
{
    const mobile_statemachine_t *mobile_sm = bts_bt_sink_conn_get_mobile_sm_by_addr(addr);
    if (!mobile_sm || mobile_sm->wait_role_switch_complete)
    {
        LOG_I("apply: %s pending %p %d", __func__, mobile_sm, mobile_sm ? mobile_sm->wait_role_switch_complete : 0);
        return;
    }

    bts_ibrt_if_dev_disconnect_ibrt_link(addr);
}

static void link_should_disconnected(uint8_t link)
{
    const struct bdaddr_t *addr = &g_context.links[link].addr;

    LOG_I("apply: %s %s", __func__, bdaddr2sstr(addr));

    if (g_context.links[link].transaction_waiting != 0xff)
    {
        LOG_I("apply: %s transaction_waiting", bdaddr2sstr(addr));
        return;
    }

    switch (g_context.links[link].incoming_state)
    {
    case INCOMING_STATE_NONE:
    {
        bool acl_connected = bts_bt_if_is_dev_link_connected(addr);
        bool snoop_connected = bts_ibrt_conn_is_ibrt_connected(addr);

        // ASSERT(acl_connected || snoop_connected,  "%s if disconnted, link_status_quo shall be removed", __func__);
        // TODO: bts_bt_if_is_dev_link_connected: mobile_conhandle is cleared in BT thread

        if (!acl_connected && !snoop_connected)
        {
            LOG_I("apply: disconnected event must be reported later.");
            break;
        }

        if (!acl_connected)
        {
            // ibrt slave do nothing
            break;
        }

        if (snoop_connected)
        {
            stop_ibrt(addr);
        }
        else
        {
            bts_bt_if_dev_disconnect_acl_link(addr);
        }
    }
    break;
    case INCOMING_PENDING:
        g_context.links[link].incoming_state = INCOMING_REJECTED;
        bes_bt_me_response_acl_conn_req((bt_bdaddr_t *)addr, false);
        memset(&g_context.links[link], 0, sizeof(g_context.links[link]));
    break;
    case INCOMING_ACCEPTED:
        LOG_I("apply: %s do nothing and wait for connection", __func__);
    break;
    case INCOMING_REJECTED:
        ASSERT(0, "if INCOMING_REJECTED, link_status_quo shall be removed");
    break;
    }
}

static void accept_req(const struct bdaddr_t *addr, const uint8_t *cod)
{
    struct btm_conn_item_t *conn = btm_conn_search(addr);
    if (!conn)
    {
        conn = btm_conn_add_new(addr);
        if (!conn)
        {
            LOG_I("apply: %s %s full", __func__, bdaddr2sstr(addr));
            return;
        }

        conn->positive = 0;
        conn->btm_bt_role = BCR_SLAVE;
        memcpy(conn->cod, cod, sizeof(uint8_t[3]));
        conn->state = BTM_ACL_ST_IN_CON1;
    }

    bes_bt_me_response_acl_conn_req((bt_bdaddr_t *)addr, true);
}

static void link_should_ibrt_stabilized(uint8_t link);
static void link_should_acl_raw_connected(uint8_t link)
{
    const struct bdaddr_t *addr = &g_context.links[link].addr;

    LOG_I("apply: %s %s", __func__, bdaddr2sstr(addr));

    switch (g_context.links[link].incoming_state)
    {
    case INCOMING_STATE_NONE:
    {
        bool acl_connected = bts_bt_if_is_dev_link_connected(addr);
        bool snoop_connected = bts_ibrt_conn_is_ibrt_connected(addr);

        // ASSERT(acl_connected || snoop_connected,  "%s if disconnted, link_status_quo shall be removed", __func__);
        // TODO: bts_bt_if_is_dev_link_connected: mobile_conhandle is set in BT thread

        if (acl_connected)
        {
            if (g_target.master_expected)
            {
                if (snoop_connected)
                {
                    stop_ibrt(addr);
                }
            }
            else
            {
                link_should_ibrt_stabilized(link);
            }
        }
    }
    break;
    case INCOMING_PENDING:
    {
        bool paging = page_peek_paging_device();
        uint8_t connected_count = bt_apply_count_link_status_quo();
        if (connected_count + paging <= g_target.bt_connected_limited)
        {
            g_context.links[link].incoming_state = INCOMING_ACCEPTED;
            bt_thread_call_func_2(accept_req,
                bt_alloc_param(addr),
                bt_alloc_param_size(g_context.incoming_cod, sizeof(uint8_t[3])));
        }
        else
        {
            LOG_I("apply: INCOMING_PENDING bacause of %d + %d ? %d", connected_count, paging, g_target.bt_connected_limited);
        }
    }
    break;
    case INCOMING_ACCEPTED:
        LOG_I("apply: INCOMING_ACCEPTED wait for connection");
    break;
    case INCOMING_REJECTED:
        ASSERT(0, "if INCOMING_REJECTED, link_status_quo shall be removed");
    break;
    }
}

static bool any_roleswitching()
{
    for (uint8_t index = 0; index < BT_LINK_STATUS_QUO_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(g_context.links[index].addr.address))
        {
            continue;
        }

        const mobile_statemachine_t *mobile_sm = bts_bt_sink_conn_get_mobile_sm_by_addr(&g_context.links[index].addr);
        if (mobile_sm && mobile_sm->wait_role_switch_complete)
        {
            return true;
        }
    }

    return false;
}

static void link_should_ibrt_stabilized(uint8_t link)
{
    const struct bdaddr_t *addr = &g_context.links[link].addr;

    LOG_I("apply: %s %s", __func__, bdaddr2sstr(addr));

    bool acl_connected = bts_bt_if_is_dev_link_connected(addr);
    bool snoop_connected = bts_ibrt_conn_is_ibrt_connected(addr);

    if (snoop_connected)
    {
        // local should not be ibrt master
        if (acl_connected && !g_target.master_expected && !any_roleswitching())
        {
            bts_ibrt_conn_tws_role_switch(addr);
        }
    }
    else
    {
        if (acl_connected)
        {
            // BTC require: start ibrt after encryption
            if (g_context.links[link].encrypted && !g_target.block_ibrt)
            {
                bts_ibrt_if_dev_connect_ibrt_link(addr);
            }
            else
            {
                LOG_I("apply: wait for encryption");
            }
        }
        else
        {
            // ASSERT(0, "%s if disconnted, link_status_quo shall be removed", __func__);
            // TODO: bts_bt_if_is_dev_link_connected: mobile_conhandle is cleared in BT thread

            link_should_acl_raw_connected(link);
        }
    }
}

static void remove_link_status_quo(uint8_t link)
{
    if (g_context.links[link].unbinding)
    {
        bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_DESTROY_DEV, g_context.links[link].addr.address);
        bluetooth_nv_mgr_ble_record_del(BLE_NV_REC_DEL_BT_NV_REC_CHG, g_context.links[link].addr.address);
    }
    memset(&g_context.links[link], 0, sizeof(g_context.links[link]));
}

static uint8_t find_target_by_addr(const struct bdaddr_t *addr)
{
    uint8_t index = 0;
    for (; index < BT_LINK_NUM_MAX; ++index)
    {
        if (bdaddrcmp(&g_target.bt_links_expected[index].addr, addr))
        {
            break;
        }
    }
    return index;
}

static bool whitelist_exist(const struct bdaddr_t *addr)
{
    for (uint8_t index = 0; index < WHITELIST_SLOT_MAX; ++index)
    {
        if (bdaddrcmp(&g_context.ibrt_whitelist[index], addr))
        {
            return true;
        }
    }

    return false;
}

static void dump_whitelist()
{
    LOG_I("apply: whitelist %s %s", bdaddr2sstr(&g_context.ibrt_whitelist[SLOT_ACTIVE]),
                                    bdaddr2sstr(&g_context.ibrt_whitelist[SLOT_TRIGGERED]));
}

static void apply_devices()
{
    // status_quo - target
    for (uint8_t index = 0; index < BT_LINK_STATUS_QUO_NUM_MAX; ++index)
    {
        const struct bdaddr_t *addr = &g_context.links[index].addr;

        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        uint8_t target = find_target_by_addr(addr);

        if (BT_LINK_NUM_MAX == target)
        {
            link_should_disconnected(index);
        }
    }

    // status_quo & target
    for (uint8_t index = 0; index < BT_LINK_NUM_MAX; ++index)
    {
        const struct bdaddr_t *addr = &g_target.bt_links_expected[index].addr;

        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        uint8_t link = find_link_status_quo_by_addr(addr);
        if (BT_LINK_STATUS_QUO_NUM_MAX == link)
        {
            continue;
        }
        g_context.links[link].unbinding = false;

        switch (g_target.bt_links_expected[index].bt_link_state)
        {
        case TARGET_BT_LINK_STATE_NONE:
        break;
        case TARGET_BT_ACL_ENCRYPTED:
            bool ibrt_required = g_target.ibrt_required;

            if (ibrt_required && g_ui_attribute->ibrt_whitelist)
            {
                dump_whitelist();
                ibrt_required = whitelist_exist(addr);
            }

            if (ibrt_required)
            {
                link_should_ibrt_stabilized(link);
            }
            else
            {
                link_should_acl_raw_connected(link);
            }
        break;
        }
    }
}

static void apply_tws()
{
    if (g_target.keep_tws)
    {
        return;
    }

    if (!apply_check_unsync_initiator())
    {
        return;
    }

    if (!bts_tws_if_is_tws_link_connected())
    {
        return;
    }

    if (g_target.master_expected)
    {
        if (apply_check_unsync_blocked())
        {
            return;
        }

        for (uint8_t index = 0; index < BT_LINK_STATUS_QUO_NUM_MAX; ++index)
        {
            const struct bdaddr_t *addr = &g_context.links[index].addr;
            if (bt_is_allzero_bdaddr(addr->address))
            {
                continue;
            }

            if (bts_ibrt_conn_is_ibrt_connected(addr))
            {
                return;
            }
        }

        for (uint8_t index = 0; index < BT_LINK_NUM_MAX; ++index)
        {
            const struct bdaddr_t *addr = &g_target.bt_links_expected[index].addr;
            if (bt_is_allzero_bdaddr(addr->address))
            {
                continue;
            }

            // i.e. peer connected
            if (PAGE_EXECUTOR_ALREADY_CONNECTED == g_target.bt_links_expected[index].page_executor &&
                !bts_bt_if_is_dev_link_connected(addr))
            {
                return;
            }
        }
    }
    else // ui_slave
    {
        if (bt_apply_count_link_status_quo() > 0 || bt_svc_tws_ble_switch_link_check())
        {
            return;
        }
    }

    bts_tws_if_disconnect_acl_link();
}

static void apply_seamless()
{
    if (!g_target.master_expected && bt_svc_tws_ble_switch_link_check())
    {
        bt_svc_tws_ble_switch_role_change(TWS_ROLE_SECONDARY);
    }
}

static void apply()
{
    apply_devices();
    apply_tws();
    apply_seamless();
}

static uint8_t count_bt_connected_by_target()
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < BT_LINK_NUM_MAX; ++index)
    {
        const struct bdaddr_t *addr = &g_target.bt_links_expected[index].addr;
        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        if (PAGE_EXECUTOR_ALREADY_CONNECTED == g_target.bt_links_expected[index].page_executor)
        {
            ++count;
        }
    }
    return count;
}

static void update_page_policy()
{
    struct page_and_scan_policy_t page_policy =
    {
        .bt_connected_limited = g_target.bt_connected_limited,
        .ibrt_expected_num = g_target.ibrt_required ? count_bt_connected_by_target() : (uint8_t)0,
        .scan_enable = g_target.scan_enable,
    };

    uint8_t count = 0;
    if (g_target.tws_page_executor > PAGE_EXECUTOR_EXHAUSTED)
    {
        page_policy.entries[count].addr = *(struct bdaddr_t *)bts_tws_if_get_peer_addr();
        page_policy.entries[count].continuous = PAGE_EXECUTOR_LOCAL_CONTINUOUS == g_target.tws_page_executor;
        ++count;
    }

    for (uint8_t index = 0; index < BT_LINK_NUM_MAX && count < PAGE_ENTRY_NUM_MAX; ++index)
    {
        const struct bt_link_target_t *link_target = &g_target.bt_links_expected[index];
        const struct bdaddr_t *addr = &link_target->addr;

        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        if (TARGET_BT_LINK_STATE_NONE == link_target->bt_link_state)
        {
            continue;
        }

        if (link_target->page_executor > PAGE_EXECUTOR_EXHAUSTED)
        {
            page_policy.entries[count].addr = *addr;
            page_policy.entries[count].continuous = PAGE_EXECUTOR_LOCAL_CONTINUOUS == link_target->page_executor;
            ++count;
        }
    }

    page_and_scan_set_policy(&page_policy);
}

void bt_apply_set_target(const struct ui_target_t *target, uint8_t transaction_id)
{
    g_target = *target;

    if (transaction_id != 0xff)
    {
        g_context.transaction_id = transaction_id;
        // next_transaction_id(&g_context.transaction_id);
        // ASSERT(g_context.transaction_id == transaction_id, "%s transaction_id mismatch %d %d", __func__, g_context.transaction_id, transaction_id);

        for (uint8_t index = 0; index < BT_LINK_STATUS_QUO_NUM_MAX; ++index)
        {
            if (g_context.links[index].transaction_waiting == g_context.transaction_id)
            {
                g_context.links[index].transaction_waiting = 0xff;
            }
        }
    }

    update_page_policy();
}

void bt_apply_set_transaction_waiting(const struct bdaddr_t *addr, uint8_t transaction_id)
{
    uint8_t selected = find_link_status_quo_by_addr(addr);
    if (selected < BT_LINK_STATUS_QUO_NUM_MAX)
    {
        if (g_context.transaction_id == transaction_id)
        {
            g_context.links[selected].transaction_waiting = 0xff;
        }
        else
        {
            g_context.links[selected].transaction_waiting = transaction_id;
        }
    }
}

static void handle_acl_incoming(const struct bdaddr_t *addr, const uint8_t *cod)
{
    uint8_t selected = find_link_status_quo_by_addr(addr);

    if (BT_LINK_STATUS_QUO_NUM_MAX == selected)
    {
        selected = find_unused_link_status_quo();
    }

    g_context.links[selected].addr = *addr;
    g_context.links[selected].incoming_state = INCOMING_PENDING;
    memcpy(g_context.incoming_cod, cod, sizeof(uint8_t[3]));
}

static void handle_acl_raw_connected(const struct bdaddr_t *addr)
{
    uint8_t selected = find_link_status_quo_by_addr(addr);

    if (BT_LINK_STATUS_QUO_NUM_MAX == selected)
    {
        selected = find_unused_link_status_quo();
    }

    g_context.links[selected].addr = *addr;
    g_context.links[selected].incoming_state = INCOMING_STATE_NONE;
    g_context.links[selected].transaction_waiting = 0xff;
}

static void handle_acl_encrypted(const struct bdaddr_t *addr)
{
    uint8_t selected = find_link_status_quo_by_addr(addr);

    ASSERT(selected < BT_LINK_STATUS_QUO_NUM_MAX, "%s link_status_quo shall exist", __func__);

    g_context.links[selected].encrypted = true;
}

static void handle_acl_disconnected(const struct bdaddr_t *addr)
{
    uint8_t link = find_link_status_quo_by_addr(addr);

    // ASSERT(link < BT_LINK_STATUS_QUO_NUM_MAX, "%s link_status_quo shall be added when connected", __func__);
    // TODO: bts_bt_if_is_dev_link_connected: mobile_conhandle is cleared in BT thread. when handle_ibrt_disconnected, link_status_quo has been removed
    if (BT_LINK_STATUS_QUO_NUM_MAX == link)
    {
        return;
    }

    ASSERT(g_context.links[link].incoming_state == INCOMING_STATE_NONE, "incoming_state can only be INCOMING_STATE_NONE when disconnected");

    remove_link_status_quo(link);
}

static void handle_ibrt_connected(const struct bdaddr_t *addr)
{
    uint8_t selected = find_link_status_quo_by_addr(addr);

    if (BT_LINK_STATUS_QUO_NUM_MAX == selected)
    {
        selected = find_unused_link_status_quo();
    }

    g_context.links[selected].addr = *addr;
    g_context.links[selected].incoming_state = INCOMING_STATE_NONE;
    g_context.links[selected].transaction_waiting = 0xff;
}

static void handle_ibrt_disconnected(const struct bdaddr_t *addr)
{
    uint8_t link = find_link_status_quo_by_addr(addr);

    // ASSERT(link < BT_LINK_STATUS_QUO_NUM_MAX, "%s link_status_quo shall be added when connected", __func__);
    // ibrt_core report ibrt_connect_fail as ibrt_disconnected
    if (BT_LINK_STATUS_QUO_NUM_MAX == link)
    {
        return;
    }

    ASSERT(g_context.links[link].incoming_state == INCOMING_STATE_NONE, "incoming_state can only be CONNECTING_TYPE_NONE when disconnected");

    if (!bts_bt_if_is_dev_link_connected(addr))
    {
        remove_link_status_quo(link);
    }
}

void bt_apply_run()
{
    apply();
    page_and_scan_run();
}

void ui_event_bt_acl_connect_fail(const struct bdaddr_t *addr, uint8_t reason)
{
    page_handle_bt_acl_connect_fail(addr, reason);
}

void ui_event_bt_acl_incoming(const struct bdaddr_t *addr, const uint8_t *cod)
{
    handle_acl_incoming(addr, cod);
    page_handle_bt_acl_incoming(addr);
}

void ui_event_bt_acl_raw_connected(const struct bdaddr_t *addr)
{
    handle_acl_raw_connected(addr);
    page_handle_bt_acl_connected(addr);
}

void ui_event_bt_acl_encrypted(const struct bdaddr_t *addr)
{
    handle_acl_encrypted(addr);
}

void ui_event_bt_acl_disconnected(const struct bdaddr_t *addr)
{
    handle_acl_disconnected(addr);
}

void ui_event_tws_connect_fail()
{
    page_handle_tws_connect_fail();
}

void ui_event_tws_raw_connected()
{
    page_handle_tws_raw_connected();
}

void ui_event_ibrt_connected(const struct bdaddr_t *addr)
{
    handle_ibrt_connected(addr);
    handle_acl_encrypted(addr);
}

void ui_event_ibrt_disconnected(const struct bdaddr_t *addr)
{
    handle_ibrt_disconnected(addr);
}

void bt_apply_set_ibrt_whitelist(enum whitelist_slot_t slot, const struct bdaddr_t *addr)
{
    g_context.ibrt_whitelist[slot] = *addr;
}

void bt_apply_set_block_page(bool value)
{
    page_set_block(value);
}

void bt_apply_set_block_page_when_streaming(bool value4tws, bool value4device)
{
    page_set_block_when_streaming(value4tws, value4device);
}

bool bt_apply_peek_entry_exist(const struct bdaddr_t *addr)
{
    return page_peek_entry_exist(addr);
}

void bt_apply_set_preempt(bool value)
{
    scan_set_preempt(value);
}

void bt_apply_set_preempt_when_streaming(bool value4hfp, bool value4a2dp)
{
    scan_set_preempt_when_streaming(value4hfp, value4a2dp);
}

void bt_apply_set_pscan_interval_default(uint16_t value)
{
    scan_set_pscan_interval_default(value);
}

void bt_apply_set_pscan_interval_during_tws_syncing(uint16_t value)
{
    return scan_set_pscan_interval_during_tws_syncing(value);
}

void bt_apply_set_pscan_interval_during_reconnecting(uint16_t value)
{
    scan_set_pscan_interval_during_reconnecting(value);
}

void bt_apply_set_pscan_interval_during_a2dp_streaming(uint16_t value)
{
    scan_set_pscan_interval_during_a2dp_streaming(value);
}

void bt_apply_set_pscan_interval_during_sco(uint16_t value)
{
    scan_set_pscan_interval_during_sco(value);
}

void bt_apply_set_pscan_interval_during_lea_streaming(uint16_t value)
{
    scan_set_pscan_interval_during_lea_streaming(value);
}

bool bt_apply_get_preempt()
{
    return scan_get_preempt();
}

bool bt_apply_get_preempt_when_hfp_streaming()
{
    return scan_get_preempt_when_hfp_streaming();
}

bool bt_apply_get_preempt_when_a2dp_streaming()
{
    return scan_get_preempt_when_a2dp_streaming();
}

void bt_apply_remove_bond(const struct bdaddr_t *addr)
{
    uint8_t link = find_link_status_quo_by_addr(addr);
    if (BT_LINK_STATUS_QUO_NUM_MAX == link)
    {
        bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_DESTROY_DEV, addr->address);
        bluetooth_nv_mgr_ble_record_del(BLE_NV_REC_DEL_BT_NV_REC_CHG, addr->address);
    }
    else
    {
        g_context.links[link].unbinding = true;
    }
}
