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

#include "page_and_scan.h"
#include "internal_of_apply.h"

#include <algorithm>
#include "bt_apply.h"

#include "bts_bt_if.h"
#include "bts_tws_api.h"
#include "bts_bt_conn.h"
#include "bts_tws_conn.h"
#include "bts_ibrt_conn.h"
#include "bt_service_thread.h"
#include "bts_am_api.h"
#include "app_bt.h"

#if BLE_AUDIO_ENABLED
#include "aob_stream_handler.h"
#endif

struct scan_snapshot_t
{
    uint8_t iscan_type;
    uint16_t iscan_window;
    uint16_t iscan_interval;

    uint8_t pscan_type;
    uint16_t pscan_window;
    uint16_t pscan_interval;
};

struct context_t
{
    osTimerId_t timer;

    uint8_t next;
    bool locks[PAGE_ENTRY_NUM_MAX];
    struct page_and_scan_policy_t pattern;

    enum scan_enable_t scan_enable;
    struct scan_snapshot_t scan_status_quo;

    uint32_t latest_connected;
    uint32_t latest_initiate_time;
    struct bdaddr_t latest_initiate_addr;

    uint32_t latest_page_timeout_time;
    struct bdaddr_t latest_page_timeout_addr;

    bool block;
    bool block_tws_when_streaming;
    bool block_device_when_streaming;

    bool preempt;
    bool preempt_when_hfp_streaming;
    bool preempt_when_a2dp_streaming;

    uint16_t pscan_interval_default;
    uint16_t pscan_interval_during_tws_syncing;
    uint16_t pscan_interval_during_reconnecting;
    uint16_t pscan_interval_during_a2dp_streaming;
    uint16_t pscan_interval_during_sco;
    uint16_t pscan_interval_during_lea_streaming;
};

static struct context_t g_context;

enum page_state_t
{
    STATE_IDLE, STATE_DELAYING, STATE_PAGING, STATE_CANCELING,
};

struct statemachine_t
{
    enum page_state_t state;

    struct bdaddr_t addr;

    uint32_t delay;
};

static struct statemachine_t g_statemachine;

#define DEFAULT_SCAN_WINDOW 0x12
#define DEFAULT_SCAN_INTERVAL 0x400

#define WIDE_SCAN_INTERVAL 0x800

// With a denser Pscan interval, the NV Master is more likely to be connected.
#define RADICAL_SCAN_INTERVAL_L 0x200
#define RADICAL_SCAN_INTERVAL_R (RADICAL_SCAN_INTERVAL_L - 0x48)
#define RADICAL_SCAN_INTERVAL (bts_tws_if_is_nv_master() ? RADICAL_SCAN_INTERVAL_R : RADICAL_SCAN_INTERVAL_L)

static void timeout(void *argument);
void page_and_scan_init()
{
    g_context.timer = osTimerNew(timeout, osTimerOnce, NULL, NULL);

    g_context.scan_status_quo.iscan_type = 0xff;
    g_context.scan_status_quo.pscan_type = 0xff;

    g_context.block_tws_when_streaming = false;
    g_context.block_device_when_streaming = true;

    g_context.preempt_when_hfp_streaming = false;
    g_context.preempt_when_a2dp_streaming = true;

    g_context.pscan_interval_default = DEFAULT_SCAN_INTERVAL;
    g_context.pscan_interval_during_tws_syncing = WIDE_SCAN_INTERVAL;
    g_context.pscan_interval_during_reconnecting = WIDE_SCAN_INTERVAL;
    g_context.pscan_interval_during_a2dp_streaming = WIDE_SCAN_INTERVAL;
    g_context.pscan_interval_during_sco = WIDE_SCAN_INTERVAL;
    g_context.pscan_interval_during_lea_streaming = WIDE_SCAN_INTERVAL;
}

static bool any_streaming()
{
    bool ret = bts_am_count_streaming_a2dp() || bts_am_count_connected_sco();

#if BLE_AUDIO_ENABLED
    ret = ret || app_ble_audio_count_music_streaming_device();
#endif

    return ret;
}

uint8_t bt_apply_count_link_status_quo();
static bool any_ibrt_establishing()
{
    if (bt_apply_count_link_status_quo() < g_context.pattern.ibrt_expected_num)
    {
        return true;
    }

    if (g_context.pattern.ibrt_expected_num)
    {
        struct bdaddr_t addrs[BT_LINK_NUM_MAX] = {};
        uint8_t count = bts_bt_if_get_dev_list(addrs);
        for (uint8_t index = 0; index < count; ++index)
        {
            if (bt_is_allzero_bdaddr(addrs[index].address))
            {
                continue;
            }

            bool acl_connected = bts_bt_if_is_dev_link_connected(&addrs[index]);
            bool profile_exchanged = bts_ibrt_if_is_profile_exchanged(&addrs[index]);
            if (acl_connected && !profile_exchanged)
            {
                return true;
            }
        }
    }

    return false;
}

static void get_expected_scan_snapshot(struct scan_snapshot_t *out)
{
    bool tws_connected = bts_tws_if_is_tws_link_connected();
    bool any_connected = bt_apply_count_link_status_quo();

    out->iscan_type = BTIF_INTERLACED_SCAN;
    out->iscan_window = DEFAULT_SCAN_WINDOW;
    if (tws_connected || any_connected)
    {
        out->iscan_interval = WIDE_SCAN_INTERVAL;
    }
    else
    {
        out->iscan_interval = RADICAL_SCAN_INTERVAL;
    }

    out->pscan_type = BTIF_INTERLACED_SCAN;
    out->pscan_window = DEFAULT_SCAN_WINDOW;
    out->pscan_interval = g_context.pscan_interval_default;

    if (!tws_connected || g_context.pattern.scan_enable >= SCAN_DISCOVERABLE_CONNECTABLE)
    {
        out->pscan_interval = RADICAL_SCAN_INTERVAL;
    }

    if (apply_check_syncing())
    {
        out->pscan_interval = MAX(out->pscan_interval, g_context.pscan_interval_during_tws_syncing);
    }

    bool paging_device = tws_connected && g_statemachine.state >= STATE_PAGING && !bts_tws_if_is_tws_addr(g_statemachine.addr.address);
    if (paging_device || any_ibrt_establishing())
    {
        out->pscan_interval = MAX(out->pscan_interval, g_context.pscan_interval_during_reconnecting);
    }

    if (bts_am_count_streaming_a2dp())
    {
        out->pscan_interval = MAX(out->pscan_interval, g_context.pscan_interval_during_a2dp_streaming);
    }

    if (bts_am_count_connected_sco())
    {
        out->pscan_interval = MAX(out->pscan_interval, g_context.pscan_interval_during_sco);
    }

#if BLE_AUDIO_ENABLED
    if (app_ble_audio_count_music_streaming_device())
    {
        out->pscan_interval = MAX(out->pscan_interval, g_context.pscan_interval_during_lea_streaming);
    }
#endif

    LOG_I("scan: config 0x%02x-0x%02x-0x%02x-0x%02x-0x%02x-0x%02x",
    g_context.pscan_interval_default, g_context.pscan_interval_during_tws_syncing, g_context.pscan_interval_during_reconnecting,
    g_context.pscan_interval_during_a2dp_streaming, g_context.pscan_interval_during_sco, g_context.pscan_interval_during_lea_streaming);
}

static enum scan_enable_t get_expected_scan_enable(enum scan_enable_t raw)
{
    bool tws_connected = bts_tws_if_is_tws_link_connected();
    uint8_t connected_count = bt_apply_count_link_status_quo();

    uint8_t activity_count = connected_count + tws_connected + (g_statemachine.state >= STATE_PAGING);
    if (activity_count >= 1 + BT_LINK_NUM_MAX && !g_ui_attribute->dedicated_activity_for_scan)
    {
        return SCAN_DISABLED;
    }

    if (!tws_connected)
    {
        return raw;
    }

    if (apply_check_syncing())
    {
        return SCAN_DISABLED;
    }

    bool preempt_reached = connected_count >= g_context.pattern.bt_connected_limited;
    if (preempt_reached && !g_context.preempt)
    {
        return SCAN_DISABLED;
    }

    bool hfp_streaming = bts_am_count_streaming_a2dp();
    if (preempt_reached && hfp_streaming && !g_context.preempt_when_hfp_streaming)
    {
        return SCAN_DISABLED;
    }

    bool a2dp_streaming = bts_am_count_connected_sco();
    if (preempt_reached && a2dp_streaming && !g_context.preempt_when_a2dp_streaming)
    {
        return SCAN_DISABLED;
    }

    return raw;
}

static void refresh_scan_snapshot(const struct scan_snapshot_t *expected)
{
    btif_me_set_accessible_mode(BTIF_BAM_NOT_ACCESSIBLE, NULL);

    if (g_context.scan_status_quo.iscan_type != expected->iscan_type)
    {
        btif_me_write_bt_inquiry_scan_type(expected->iscan_type);
    }

    if (g_context.scan_status_quo.iscan_window != expected->iscan_window ||
        g_context.scan_status_quo.iscan_interval != expected->iscan_interval)
    {
        btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_INQ_SCAN_ACTIVITY,
            expected->iscan_interval, expected->iscan_window);
    }

    if (g_context.scan_status_quo.pscan_type != expected->pscan_type)
    {
        btif_me_write_bt_page_scan_type(expected->pscan_type);
    }

    if (g_context.scan_status_quo.pscan_window != expected->pscan_window ||
        g_context.scan_status_quo.pscan_interval != expected->pscan_interval)
    {
        btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_PAGE_SCAN_ACTIVITY,
            expected->pscan_interval, expected->pscan_window);
    }

    g_context.scan_status_quo = *expected;
}

static void scan_run()
{
    struct scan_snapshot_t expected = {};
    get_expected_scan_snapshot(&expected);
    enum scan_enable_t scan_enable = get_expected_scan_enable(g_context.pattern.scan_enable);

    LOG_I("scan: s%d %d-%d i%d-0x%x-0x%x p%d-0x%x-0x%x", scan_enable,
    g_context.preempt_when_hfp_streaming, g_context.preempt_when_a2dp_streaming,
    expected.iscan_type, expected.iscan_window, expected.iscan_interval,
    expected.pscan_type, expected.pscan_window, expected.pscan_interval);

    bool scan_snapshot_reached = 0 == memcmp(&g_context.scan_status_quo, &expected, sizeof(struct scan_snapshot_t));
    bool scan_enable_reached = g_context.scan_enable == scan_enable;
    if (scan_snapshot_reached && scan_enable_reached)
    {
        LOG_I("scan: scan_snapshot reached");
        return;
    }

    if (!scan_snapshot_reached)
    {
        refresh_scan_snapshot(&expected);
    }

    btif_accessible_mode_t map[] =
    {
        [SCAN_DISABLED] = BTIF_BAM_NOT_ACCESSIBLE,
        [SCAN_JUST_CONNECTABLE] = BTIF_BAM_CONNECTABLE_ONLY,
        [SCAN_DISCOVERABLE_CONNECTABLE] = BTIF_BAM_GENERAL_ACCESSIBLE,
        [SCAN_LIMITED] = BTIF_BAM_LIMITED_ACCESSIBLE,
    };
    btif_me_set_accessible_mode(map[scan_enable], NULL);

    g_context.scan_enable = scan_enable;
}

static uint8_t find_entry_by_addr(const struct bdaddr_t *addr)
{
    uint8_t index = 0;
    for (; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        const struct page_entry_t *entry = &g_context.pattern.entries[index];
        if (bdaddrcmp(&entry->addr, addr))
        {
            break;
        }
    }
    return index;
}

static bool find_lock_by_addr(const struct bdaddr_t *addr)
{
    uint8_t entry = find_entry_by_addr(addr);
    if (PAGE_ENTRY_NUM_MAX == entry)
    {
        return false;
    }

    return g_context.locks[entry];
}

static bool page_allowed(const struct bdaddr_t *addr)
{
    uint8_t entry = find_entry_by_addr(addr);
    if (PAGE_ENTRY_NUM_MAX == entry || g_context.locks[entry])
    {
        return false;
    }

    bool tws = bts_tws_if_is_tws_addr(addr->address);
    bool block_when_streaming = tws ? g_context.block_tws_when_streaming :
                                      g_context.block_device_when_streaming;
    if (any_streaming() && block_when_streaming)
    {
        return false;
    }

    bool connected = false;
    if (tws)
    {
        connected = bts_tws_if_is_tws_link_connected();
    }
    else
    {
        connected = bts_bt_if_is_dev_link_connected(addr) || bts_ibrt_conn_is_ibrt_connected(addr);
    }

    return !connected;
}

static uint32_t calc_diff(uint32_t now, uint32_t mark, uint32_t delta)
{
    uint32_t diff = 0;
    uint64_t expect = (uint64_t)mark + delta;
    if (expect > now)
    {
        diff = (uint32_t)(expect - now);
    }
    return diff;
}

static uint32_t calc_delay(const struct bdaddr_t *addr)
{
    uint64_t now = hal_sys_timer_get();
    uint32_t delay_of_initiate = 0;
    uint32_t delay_of_page_timeout = 0;
    uint32_t delay_of_connected = 0;
    uint32_t delay_of_page_tws = 0;

    if (bdaddrcmp(&g_context.latest_initiate_addr, addr))
    {
        delay_of_initiate = calc_diff(now, g_context.latest_initiate_time, MS_TO_TICKS(200));
    }

    if (!bts_tws_if_is_tws_addr(addr->address) && bdaddrcmp(&g_context.latest_page_timeout_addr, addr))
    {
        delay_of_page_timeout = calc_diff(now, g_context.latest_page_timeout_time, MS_TO_TICKS(g_ui_attribute->delay_page_after_page_timeout * 1000));
    }

    delay_of_connected = calc_diff(now, g_context.latest_connected, MS_TO_TICKS(800));

    if (bts_tws_if_is_tws_addr(addr->address) && bts_tws_if_is_nv_master())
    {
        delay_of_page_tws = MS_TO_TICKS(50);
    }

    return std::max({ delay_of_initiate, delay_of_page_timeout, delay_of_connected, delay_of_page_tws });
}

static bool get_next_page(struct bdaddr_t *out_addr, uint32_t *out_delay)
{
    uint8_t bound = g_context.next + PAGE_ENTRY_NUM_MAX;
    for (uint8_t counter = g_context.next; counter < bound; ++counter)
    {
        uint8_t index = counter % PAGE_ENTRY_NUM_MAX;
        const struct bdaddr_t *addr = &g_context.pattern.entries[index].addr;
        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        if (page_allowed(addr))
        {
            *out_addr = *addr;
            *out_delay = calc_delay(addr);
            g_context.next = index;
            return true;
        }
    }

    return false;
}

static const char *PAGE_STATE_STRs[] =
{
    [STATE_IDLE] = "IDLE",
    [STATE_DELAYING] = "DELAYING",
    [STATE_PAGING] = "PAGING",
    [STATE_CANCELING] = "CANCELING",
};

static void sm_trans(enum page_state_t target_state)
{
    if (g_statemachine.state == target_state)
    {
        return;
    }

    LOG_I("page: statemachine %s -> %s", PAGE_STATE_STRs[g_statemachine.state], PAGE_STATE_STRs[target_state]);

    g_statemachine.state = target_state;
}

enum page_event_opcode_t : uint8_t
{
    EVENT_NONE,
    REQUEST_PAGE,
    EVENT_EXPIRE,
    REQUEST_CANCEL,
    EVENT_PAGE_END,
    EVENT_PAGE_DISMISSED,
};

static const char *PAGE_EVENT_STRs[] =
{
    [EVENT_NONE] = "NONE",
    [REQUEST_PAGE] = "REQUEST_PAGE",
    [EVENT_EXPIRE] = "EXPIRE",
    [REQUEST_CANCEL] = "CANCEL_PAGE",
    [EVENT_PAGE_END] = "PAGE_END",
    [EVENT_PAGE_DISMISSED] = "PAGE_DISMISSED",
};

static void event_handler(enum page_event_opcode_t opcode);
static void start_page()
{
    ASSERT(!bt_is_allzero_bdaddr(g_statemachine.addr.address), "page invalid addr");

    scan_run();

    if (bts_tws_if_is_tws_addr(g_statemachine.addr.address))
    {
        bts_tws_if_connect_acl_link(PAGE_TIMEOUT_DEFAULT, 0);
    }
    else
    {
        bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
        {
            ibrt_status_t status = app_ibrt_conn_remote_dev_connect_request((struct bdaddr_t *)buf, OUTGOING_CONNECTION_REQ, true, PAGE_TIMEOUT_DEFAULT, 0);
            if (status != IBRT_STATUS_SUCCESS)
            {
                event_handler(EVENT_PAGE_DISMISSED);
            }
        }, (uint8_t *)&g_statemachine.addr, sizeof(g_statemachine.addr));
    }

    uint32_t ticks = hal_sys_timer_get();
    g_context.latest_initiate_time = ticks;
    g_context.latest_initiate_addr = g_statemachine.addr;
}

static void cancel_page()
{
    if (bts_tws_if_is_tws_addr(g_statemachine.addr.address))
    {
        bts_tws_cancel_page();
    }
    else
    {
        bts_bt_if_dev_cancel_create_connection(&g_statemachine.addr);
    }
}

static void handle_event_when_IDLE(enum page_event_opcode_t opcode)
{
    switch (opcode)
    {
    case REQUEST_PAGE:
    {
        if (g_statemachine.delay)
        {
            sm_trans(STATE_DELAYING);
            osTimerStart(g_context.timer, TICKS_TO_MS(g_statemachine.delay));
        }
        else
        {
            sm_trans(STATE_PAGING);
            start_page();
        }
    }
    break;
    default:
    break;
    }
}

static void handle_event_when_DELAYING(enum page_event_opcode_t opcode)
{
    switch (opcode)
    {
    case REQUEST_CANCEL:
    case EVENT_PAGE_END:
        sm_trans(STATE_IDLE);
        osTimerStop(g_context.timer);
    break;
    case EVENT_EXPIRE:
        sm_trans(STATE_PAGING);
        start_page();
    break;
    default:
    break;
    }
}

static void handle_event_when_PAGING(enum page_event_opcode_t opcode)
{
    switch (opcode)
    {
    case REQUEST_CANCEL:
    {
        sm_trans(STATE_CANCELING);
        cancel_page();
    }
    break;
    case EVENT_PAGE_END:
        sm_trans(STATE_IDLE);

        if (!g_context.pattern.entries[g_context.next].continuous)
        {
            g_context.locks[g_context.next] = true;
        }

        if (bdaddrcmp(&g_context.pattern.entries[g_context.next].addr, &g_statemachine.addr))
        {
            ++g_context.next;
            g_context.next %= PAGE_ENTRY_NUM_MAX;
        }
    break;
    case EVENT_PAGE_DISMISSED:
        sm_trans(STATE_IDLE);
    break;
    default:
    break;
    }
}

static void handle_event_when_CANCELING(enum page_event_opcode_t opcode)
{
    switch (opcode)
    {
    case EVENT_PAGE_END:
        sm_trans(STATE_IDLE);
    break;
    default:
    break;
    }
}

typedef void (*statemachine_handler_t)(enum page_event_opcode_t opcode);

static void event_handler(enum page_event_opcode_t opcode)
{
    LOG_I("page: %s handle %s", PAGE_STATE_STRs[g_statemachine.state], PAGE_EVENT_STRs[opcode]);

    static statemachine_handler_t handler[] =
    {
        [STATE_IDLE] = handle_event_when_IDLE,
        [STATE_DELAYING] = handle_event_when_DELAYING,
        [STATE_PAGING] = handle_event_when_PAGING,
        [STATE_CANCELING] = handle_event_when_CANCELING,
    };

    handler[g_statemachine.state](opcode);
}

static void dump()
{
    uint8_t count = 0;
    for (uint8_t pattern_index = 0; pattern_index < PAGE_ENTRY_NUM_MAX; ++pattern_index)
    {
        const struct page_entry_t *entry = &g_context.pattern.entries[pattern_index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }
        ++count;

        LOG_I("page: %d %s continuous %d lock %d", pattern_index, bdaddr2sstr(&entry->addr),
        entry->continuous, g_context.locks[pattern_index]);
    }

    LOG_I("page: %s count %d next %d b%d-%d-%d", PAGE_STATE_STRs[g_statemachine.state], count, g_context.next,
    g_context.block, g_context.block_tws_when_streaming, g_context.block_device_when_streaming);
}

static bool any_unlocked_entry_exist()
{
    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        const struct page_entry_t *entry = &g_context.pattern.entries[index];

        if (!g_context.locks[index] &&
            !bt_is_allzero_bdaddr(entry->addr.address))
        {
            return true;
        }
    }
    return false;
}

static void page_run()
{
    dump();

    if (!any_unlocked_entry_exist())
    {
        g_context.next = 0;
    }

    if (apply_check_syncing() || apply_check_unsyncing() ||
        g_context.block || bt_apply_count_link_status_quo() >= g_context.pattern.bt_connected_limited)
    {
        if (STATE_IDLE != g_statemachine.state)
        {
            event_handler(REQUEST_CANCEL);
        }
        return;
    }

    if (STATE_IDLE != g_statemachine.state && !page_allowed(&g_statemachine.addr))
    {
        event_handler(REQUEST_CANCEL);
    }

    if (STATE_DELAYING == g_statemachine.state && !osTimerIsRunning(g_context.timer))
    {
        event_handler(EVENT_EXPIRE);
    }

    if (STATE_IDLE == g_statemachine.state && get_next_page(&g_statemachine.addr, &g_statemachine.delay))
    {
        event_handler(REQUEST_PAGE);
    }
}

void page_and_scan_run()
{
    page_run();
    scan_run();
}

static void timeout(void *argument)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        LOG_I("page: timeout");

        page_run();
        bt_apply_run();
    }, NULL, 0);
}

void page_handle_tws_connect_fail()
{
    if (bts_tws_if_is_tws_addr(g_statemachine.addr.address))
    {
        event_handler(EVENT_PAGE_END);
    }
}

void page_handle_tws_raw_connected()
{
    if (bts_tws_if_is_tws_addr(g_statemachine.addr.address))
    {
        event_handler(EVENT_PAGE_END);
    }
}

static void update_latest_connected(uint32_t ticks)
{
    g_context.latest_connected = ticks;
}

void page_handle_bt_acl_connect_fail(const struct bdaddr_t *addr, uint8_t reason)
{
    if (REASON_PAGE_TIMEOUT == reason)
    {
        uint32_t ticks = hal_sys_timer_get();
        g_context.latest_page_timeout_addr = *addr;
        g_context.latest_page_timeout_time = ticks;
    }

    if (bdaddrcmp(addr, &g_statemachine.addr))
    {
        event_handler(EVENT_PAGE_END);
    }
}

void page_handle_bt_acl_connected(const struct bdaddr_t *addr)
{
    uint32_t ticks = hal_sys_timer_get();
    update_latest_connected(ticks);

    if (bdaddrcmp(addr, &g_statemachine.addr))
    {
        event_handler(EVENT_PAGE_END);
    }
}

void page_handle_bt_acl_incoming(const struct bdaddr_t *addr)
{
    uint32_t ticks = hal_sys_timer_get();
    update_latest_connected(ticks);

    if (bdaddrcmp(addr, &g_statemachine.addr))
    {
        event_handler(EVENT_PAGE_END);
    }
}

static uint8_t find_next_by_addr(const struct page_and_scan_policy_t *policy)
{
    const struct bdaddr_t *addr = &g_context.pattern.entries[g_context.next].addr;
    if (bt_is_allzero_bdaddr(addr->address))
    {
        return PAGE_ENTRY_NUM_MAX;
    }

    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        if (bdaddrcmp(&policy->entries[index].addr, addr))
        {
            return index;
        }
    }

    return PAGE_ENTRY_NUM_MAX;
}

static uint8_t find_next_by_prefix(const struct page_and_scan_policy_t *policy)
{
    uint8_t index = 0;
    for (; index < g_context.next; ++index)
    {
        if (!bdaddrcmp(&policy->entries[index].addr, &g_context.pattern.entries[index].addr))
        {
            break;
        }
    }
    return index;
}

static void merge_pattern(const struct page_and_scan_policy_t *policy)
{
    uint8_t next_reset = find_next_by_addr(policy);
    if (PAGE_ENTRY_NUM_MAX == next_reset)
    {
        next_reset = find_next_by_prefix(policy);
    }
    g_context.next = next_reset;

    g_context.pattern = *policy;
}

void page_and_scan_set_policy(const struct page_and_scan_policy_t *policy)
{
    bool locks[PAGE_ENTRY_NUM_MAX] = {};
    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(policy->entries[index].addr.address) ||
            policy->entries[index].continuous)
        {
            continue;
        }

        locks[index] = find_lock_by_addr(&policy->entries[index].addr);
    }
    memcpy(g_context.locks, locks, sizeof(bool[PAGE_ENTRY_NUM_MAX]));

    merge_pattern(policy);
}

void page_set_block(bool value)
{
    g_context.block = value;
    page_run();
}

void page_set_block_when_streaming(bool value4tws, bool value4device)
{
    g_context.block_tws_when_streaming = value4tws;
    g_context.block_device_when_streaming = value4device;
    page_run();
}

bool page_peek_paging_device()
{
    return g_statemachine.state != STATE_IDLE && !bts_tws_if_is_tws_addr(g_statemachine.addr.address);
}

bool page_peek_entry_exist(const struct bdaddr_t *addr)
{
    uint8_t entry = find_entry_by_addr(addr);
    return entry != PAGE_ENTRY_NUM_MAX && !g_context.locks[entry];
}

void scan_set_preempt(bool value)
{
    g_context.preempt = value;
    scan_run();
}

void scan_set_preempt_when_streaming(bool value4hfp, bool value4a2dp)
{
    g_context.preempt_when_hfp_streaming = value4hfp;
    g_context.preempt_when_a2dp_streaming = value4a2dp;
    scan_run();
}

void scan_set_pscan_interval_default(uint16_t value)
{
    g_context.pscan_interval_default = value;
    scan_run();
}

void scan_set_pscan_interval_during_tws_syncing(uint16_t value)
{
    g_context.pscan_interval_during_tws_syncing = value;
    scan_run();
}

void scan_set_pscan_interval_during_reconnecting(uint16_t value)
{
    g_context.pscan_interval_during_reconnecting = value;
    scan_run();
}

void scan_set_pscan_interval_during_a2dp_streaming(uint16_t value)
{
    g_context.pscan_interval_during_a2dp_streaming = value;
    scan_run();
}

void scan_set_pscan_interval_during_sco(uint16_t value)
{
    g_context.pscan_interval_during_sco = value;
    scan_run();
}

void scan_set_pscan_interval_during_lea_streaming(uint16_t value)
{
    g_context.pscan_interval_during_lea_streaming = value;
    scan_run();
}

bool scan_get_preempt()
{
    return g_context.preempt;
}

bool scan_get_preempt_when_hfp_streaming()
{
    return g_context.preempt_when_hfp_streaming;
}

bool scan_get_preempt_when_a2dp_streaming()
{
    return g_context.preempt_when_a2dp_streaming;
}
