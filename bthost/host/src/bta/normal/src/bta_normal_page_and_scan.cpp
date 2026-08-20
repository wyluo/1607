#include "bta_normal_page_and_scan.h"
#include "bta_normal_device.h"

#include <algorithm>

#include "bluetooth_bt_api.h"
#include "bthost_logger.h"

#include "app_bt.h"
#include "bes_me_api.h"
#include "audio_policy.h"
#include "bts_am_api.h"
#ifdef BLE_HOST_SUPPORT
#include "aob_stream_handler.h"
#endif

typedef struct
{
    uint8_t iscan_type;
    uint16_t iscan_window;
    uint16_t iscan_interval;

    uint8_t pscan_type;
    uint16_t pscan_window;
    uint16_t pscan_interval;
} scan_snapshot_t;

typedef struct
{
    bt_bdaddr_t addr;
    uint16_t reason_map[PAGE_REASON_NUM_MAX];
    uint16_t timeout_map[PAGE_REASON_NUM_MAX];
} page_entry_t;

typedef struct
{
    uint16_t delay_page_after_page_timeout;

    osTimerId_t timer;

    uint8_t next;
    page_and_scan_policy_t pattern;
    page_entry_t entries[PAGE_ENTRY_NUM_MAX];

    scan_enable_t scan_enable;
    scan_snapshot_t scan_status_quo;
    scan_snapshot_t scan_expected;

    uint32_t latest_connected;
    uint32_t latest_initiate_time;
    struct bdaddr_t latest_initiate_addr;

    uint32_t latest_page_timeout_time;
    struct bdaddr_t latest_page_timeout_addr;

    bool block_page;
    bool block_page_when_streaming;
} context_t;

typedef enum
{
    STATE_IDLE, STATE_DELAYING, STATE_PAGING, STATE_CANCELING,
} page_state_t;

typedef struct
{
    page_state_t state;

    bt_bdaddr_t addr;

    uint8_t reason;
    uint32_t delay;
} statemachine_t;

static context_t g_context;
static statemachine_t g_statemachine;

static bool any_streaming()
{
    bool ret = bts_am_count_streaming_a2dp() || bts_am_count_connected_sco();

#if BLE_AUDIO_ENABLED
    ret = ret || app_ble_audio_count_music_streaming_device();
#endif

    return ret;
}

static void start_page(const bt_bdaddr_t *addr, uint16_t timeout)
{
    bt_exec_async_3(true, btif_create_acl_to_slave_with_page_timeout, bt_alloc_param(addr),
                                                                      bt_fixed_param(timeout),
                                                                      bt_fixed_param(0));
}

static bool cancel_page(const bt_bdaddr_t *addr)
{
    BTIF_BT_ACTIVITY_STOP_E status = btif_me_stop_pending_page_activity(addr);
    if (BTIF_STOP_IN_PENDING_SUCESS == status || BTIF_STOP_IN_ONGOING_SUCESS == status)
    {
        return false;
    }
    else
    {
        btif_hci_cancel_create_connection(addr);
        return true;
    }
}

static void refresh_scan_snapshot(const scan_snapshot_t *expected)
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
    const scan_enable_t &scan_enable = g_context.pattern.scan_enable;
    const scan_snapshot_t &expected = g_context.scan_expected;

    bool scan_snapshot_reached = 0 == memcmp(&g_context.scan_status_quo, &expected, sizeof(scan_snapshot_t));
    bool scan_enable_reached = g_context.scan_enable == scan_enable;
    if (scan_snapshot_reached && scan_enable_reached)
    {
        LOG_I("nscan: scan_snapshot reached");
        return;
    }

    LOG_I("nscan: s%d i%d-0x%x-0x%x p%d-0x%x-0x%x", scan_enable,
    expected.iscan_type, expected.iscan_window, expected.iscan_interval,
    expected.pscan_type, expected.pscan_window, expected.pscan_interval);

    if (!scan_snapshot_reached)
    {
        refresh_scan_snapshot(&expected);
    }

    btif_accessible_mode_t map[] =
    {
        [SCAN_DISABLED] = BTIF_BAM_NOT_ACCESSIBLE,
        [SCAN_CONNECTABLE_ONLY] = BTIF_BAM_CONNECTABLE_ONLY,
        [SCAN_DISCOVERABLE_CONNECTABLE] = BTIF_BAM_GENERAL_ACCESSIBLE,
        [SCAN_LIMITED] = BTIF_BAM_LIMITED_ACCESSIBLE,
    };
    btif_me_set_accessible_mode(map[scan_enable], NULL);

    g_context.scan_enable = scan_enable;
}

#define DEFAULT_SCAN_WINDOW 0x12
#define DEFAULT_SCAN_INTERVAL 0x800

static void timeout(void *argument);
void page_and_scan_init(uint16_t delay_page_after_page_timeout)
{
    g_context.delay_page_after_page_timeout = delay_page_after_page_timeout;

    g_context.block_page_when_streaming = false;
    g_context.timer = osTimerNew(timeout, osTimerOnce, NULL, NULL);

    g_context.scan_expected.iscan_type = BTIF_INTERLACED_SCAN;
    g_context.scan_expected.iscan_window = DEFAULT_SCAN_WINDOW;
    g_context.scan_expected.iscan_interval = DEFAULT_SCAN_INTERVAL;
    g_context.scan_expected.pscan_type = BTIF_INTERLACED_SCAN;
    g_context.scan_expected.pscan_window = DEFAULT_SCAN_WINDOW;
    g_context.scan_expected.pscan_interval = DEFAULT_SCAN_INTERVAL;
}

static uint8_t find_entry_by_addr(const bt_bdaddr_t *addr)
{
    uint8_t index = 0;
    for (; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        if (bdaddrcmp(addr, &g_context.entries[index].addr))
        {
            break;
        }
    }
    return index;
}

static void dump()
{
    uint8_t count = 0;
    for (uint8_t pattern_index = 0; pattern_index < PAGE_ENTRY_NUM_MAX; ++pattern_index)
    {
        const bt_bdaddr_t *addr = &g_context.pattern.addrs[pattern_index];
        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }
        ++count;

        uint8_t entry_index = find_entry_by_addr(addr);
        ASSERT(entry_index < PAGE_ENTRY_NUM_MAX, "page_entry missing");
        const page_entry_t *entry = &g_context.entries[entry_index];

        LOG_I("npage: %s %d [ %d, %d, %d, %d ]", bdaddr2sstr(addr), pattern_index,
            entry->reason_map[0], entry->reason_map[1], entry->reason_map[2], entry->reason_map[3]);
    }

    LOG_I("npage: pattern %d next %d", count, g_context.next);
}

static uint8_t reason_map_exist(const bt_bdaddr_t *addr)
{
    uint8_t entry_index = find_entry_by_addr(addr);
    if (PAGE_ENTRY_NUM_MAX == entry_index)
    {
        return 0xff;
    }

    const page_entry_t *entry = &g_context.entries[entry_index];
    for (uint8_t index = 0; index < PAGE_REASON_NUM_MAX; ++index)
    {
        if (entry->reason_map[index])
        {
            return index;
        }
    }

    return 0xff;
}

static void reason_map_consume(const bt_bdaddr_t *addr, uint8_t reason)
{
    uint8_t entry_index = find_entry_by_addr(addr);
    if (PAGE_ENTRY_NUM_MAX == entry_index)
    {
        return;
    }

    page_entry_t *entry = &g_context.entries[entry_index];
    if (entry->reason_map[reason])
    {
        --entry->reason_map[reason];
    }

    dump();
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

    if (bdaddrcmp(&g_context.latest_initiate_addr, addr))
    {
        delay_of_initiate = calc_diff(now, g_context.latest_initiate_time, MS_TO_TICKS(200));
    }

    if (bdaddrcmp(&g_context.latest_page_timeout_addr, addr))
    {
        delay_of_page_timeout = calc_diff(now, g_context.latest_page_timeout_time, MS_TO_TICKS(g_context.delay_page_after_page_timeout * 1000));
    }

    delay_of_connected = calc_diff(now, g_context.latest_connected, MS_TO_TICKS(800));

    return std::max({ delay_of_initiate, delay_of_page_timeout, delay_of_connected });
}

static bool get_next_page()
{
    uint8_t bound = g_context.next + PAGE_ENTRY_NUM_MAX;
    for (uint8_t counter = g_context.next; counter < bound; ++counter)
    {
        uint8_t index = counter % PAGE_ENTRY_NUM_MAX;
        const bt_bdaddr_t *addr = &g_context.pattern.addrs[index];
        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        uint8_t reason = reason_map_exist(addr);
        if (0xff == reason)
        {
            continue;
        }

        if (device_check_bt_disconnected(addr))
        {
            g_statemachine.addr = *addr;
            g_statemachine.delay = calc_delay(addr);
            g_statemachine.reason = reason;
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

static void sm_trans(page_state_t target_state)
{
    if (g_statemachine.state == target_state)
    {
        return;
    }

    LOG_I("npage: %s -> %s", PAGE_STATE_STRs[g_statemachine.state], PAGE_STATE_STRs[target_state]);

    bool page_started_before = STATE_PAGING == g_statemachine.state;
    bool page_started_after = STATE_PAGING == target_state;

    g_statemachine.state = target_state;

    if (page_started_before != page_started_after)
    {
        report_page_state_change(&g_statemachine.addr, page_started_after);
    }
}

typedef enum
{
    EVENT_NONE,
    REQUEST_PAGE,
    EVENT_EXPIRE,
    REQUEST_CANCEL,
    EVENT_PAGE_END,
    EVENT_PAGE_DISMISSED,
} page_event_opcode_t;

static const char *PAGE_EVENT_STRs[] =
{
    [EVENT_NONE] = "NONE",
    [REQUEST_PAGE] = "REQUEST_PAGE",
    [EVENT_EXPIRE] = "EXPIRE",
    [REQUEST_CANCEL] = "CANCEL_PAGE",
    [EVENT_PAGE_END] = "PAGE_END",
    [EVENT_PAGE_DISMISSED] = "PAGE_DISMISSED",
};

#define PAGE_TIMEOUT_MIN 0x2000
static uint16_t find_timeout(const bt_bdaddr_t *addr, uint8_t reason)
{
    uint8_t entry = find_entry_by_addr(addr);
    if (PAGE_ENTRY_NUM_MAX == entry)
    {
        return PAGE_TIMEOUT_MIN;
    }

    uint16_t timeout = g_context.entries[entry].timeout_map[reason];
    return MAX(timeout, PAGE_TIMEOUT_MIN);
}

static void handle_event_when_IDLE(page_event_opcode_t opcode)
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
            start_page(&g_statemachine.addr, find_timeout(&g_statemachine.addr, g_statemachine.reason));
        }
    }
    break;
    default:
    break;
    }
}

static void handle_event_when_DELAYING(page_event_opcode_t opcode)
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
        start_page(&g_statemachine.addr, find_timeout(&g_statemachine.addr, g_statemachine.reason));
    break;
    default:
    break;
    }
}

static void handle_event_when_PAGING(page_event_opcode_t opcode)
{
    switch (opcode)
    {
    case REQUEST_CANCEL:
    {
        if (cancel_page(&g_statemachine.addr))
        {
            sm_trans(STATE_CANCELING);
        }
        else
        {
            sm_trans(STATE_IDLE);
        }
    }
    break;
    case EVENT_PAGE_END:
        sm_trans(STATE_IDLE);
        if (bdaddrcmp(&g_context.pattern.addrs[g_context.next], &g_statemachine.addr))
        {
            ++g_context.next;
            g_context.next %= PAGE_ENTRY_NUM_MAX;
        }
        reason_map_consume(&g_statemachine.addr, g_statemachine.reason);
    break;
    case EVENT_PAGE_DISMISSED:
        sm_trans(STATE_IDLE);
    break;
    default:
    break;
    }
}

static void handle_event_when_CANCELING(page_event_opcode_t opcode)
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

typedef void (*sm_handler_t)(page_event_opcode_t opcode);

static void event_handler(page_event_opcode_t opcode)
{
    LOG_I("npage: %s handle %s", PAGE_STATE_STRs[g_statemachine.state], PAGE_EVENT_STRs[opcode]);

    static sm_handler_t handler[] =
    {
        [STATE_IDLE] = handle_event_when_IDLE,
        [STATE_DELAYING] = handle_event_when_DELAYING,
        [STATE_PAGING] = handle_event_when_PAGING,
        [STATE_CANCELING] = handle_event_when_CANCELING,
    };

    handler[g_statemachine.state](opcode);
}

static void clear_if_not_required()
{
    bool clear_directly = device_check_bt_device_num_max_reached();
    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        page_entry_t *entry = &g_context.entries[index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }

        if (clear_directly || device_check_bt_connected(&entry->addr))
        {
            memset(entry->reason_map, 0, sizeof(entry->reason_map));
        }
    }
}

static void clear_if_pairing_mode()
{
    if (SCAN_DISCOVERABLE_CONNECTABLE != g_context.scan_enable)
    {
        return;
    }

    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        page_entry_t *entry = &g_context.entries[index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }

        uint16_t bak = entry->reason_map[0];
        memset(entry->reason_map, 0, sizeof(entry->reason_map));
        entry->reason_map[0] = bak;
    }
}

static bool block()
{
    uint8_t activity = device_count_bt_activity();
    bool block_by_activity = activity >= BT_LINK_NUM_MAX;

    bool streaming = any_streaming();
    bool block_by_streaming = g_context.block_page_when_streaming && streaming;

    if (g_context.block_page || block_by_activity || block_by_streaming)
    {
        LOG_I("npage: %s %d %d %d %d", __func__,
        g_context.block_page, activity, g_context.block_page_when_streaming, streaming);
        return true;
    }

    return false;
}

static void page_run()
{
    clear_if_not_required();
    clear_if_pairing_mode();

    if (block())
    {
        if (STATE_IDLE != g_statemachine.state)
        {
            event_handler(REQUEST_CANCEL);
        }
        return;
    }

    if (STATE_IDLE != g_statemachine.state && reason_map_exist(&g_statemachine.addr) == 0xff)
    {
        event_handler(REQUEST_CANCEL);
    }

    if (STATE_DELAYING == g_statemachine.state && !osTimerIsRunning(g_context.timer))
    {
        event_handler(EVENT_EXPIRE);
    }

    if (STATE_IDLE == g_statemachine.state && get_next_page())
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
    LOG_I("npage: %s", __func__);
    bt_exec_async_0(true, page_run);
}

static void update_latest_connected(uint32_t ticks)
{
    g_context.latest_connected = ticks;
}

#define REASON_PAGE_TIMEOUT 0x04
void page_update_state_on_bt_acl_connect_fail(const bt_bdaddr_t *addr, uint8_t reason)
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

void page_update_state_on_bt_acl_connected(const bt_bdaddr_t *addr)
{
    uint32_t ticks = hal_sys_timer_get();
    update_latest_connected(ticks);

    if (bdaddrcmp(addr, &g_statemachine.addr))
    {
        event_handler(EVENT_PAGE_END);
    }
}

void page_update_state_on_bt_acl_incoming(const bt_bdaddr_t *addr)
{
    uint32_t ticks = hal_sys_timer_get();
    update_latest_connected(ticks);

    if (bdaddrcmp(addr, &g_statemachine.addr))
    {
        event_handler(EVENT_PAGE_END);
    }
}

static bool exist_in_pattern(const bt_bdaddr_t *addr)
{
    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        if (bdaddrcmp(addr, &g_context.pattern.addrs[index]))
        {
            return true;
        }
    }

    return false;
}

static void clean_entries()
{
    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        const bt_bdaddr_t *addr = &g_context.entries[index].addr;

        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        if (!exist_in_pattern(addr))
        {
            memset(&g_context.entries[index], 0, sizeof(g_context.entries[index]));
        }
    }
}

static void fill_entries()
{
    for (uint8_t pattern_index = 0; pattern_index < PAGE_ENTRY_NUM_MAX; ++pattern_index)
    {
        const bt_bdaddr_t *addr = &g_context.pattern.addrs[pattern_index];

        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        uint8_t index = 0;
        uint8_t unused = PAGE_ENTRY_NUM_MAX;
        for (; index < PAGE_ENTRY_NUM_MAX; ++index)
        {
            page_entry_t *entry = &g_context.entries[index];
            if (bt_is_allzero_bdaddr(entry->addr.address))
            {
                if (PAGE_ENTRY_NUM_MAX == unused)
                {
                    unused = index;
                }
                continue;
            }

            if (bdaddrcmp(addr, &entry->addr))
            {
                break;
            }
        }

        if (PAGE_ENTRY_NUM_MAX == index)
        {
            ASSERT(unused < PAGE_ENTRY_NUM_MAX, "%s overflow", __func__);
            page_entry_t *entry = &g_context.entries[unused];
            entry->addr = *addr;
        }
    }
}

static uint8_t find_next_by_addr(const page_and_scan_policy_t *policy)
{
    const struct bdaddr_t *addr = &g_context.pattern.addrs[g_context.next];
    if (bt_is_allzero_bdaddr(addr->address))
    {
        return PAGE_ENTRY_NUM_MAX;
    }

    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        if (bdaddrcmp(&policy->addrs[index], addr))
        {
            return index;
        }
    }

    return PAGE_ENTRY_NUM_MAX;
}

static uint8_t find_next_by_prefix(const page_and_scan_policy_t *policy)
{
    for (uint8_t index = 0; index < g_context.next; ++index)
    {
        if (!bdaddrcmp(&policy->addrs[index], &g_context.pattern.addrs[index]))
        {
            break;
        }
    }
    return PAGE_ENTRY_NUM_MAX;
}

static void merge_pattern(const page_and_scan_policy_t *policy)
{
    uint8_t next_reset = find_next_by_addr(policy);
    if (PAGE_ENTRY_NUM_MAX == next_reset)
    {
        next_reset = find_next_by_prefix(policy);
    }
    g_context.next = next_reset;

    g_context.pattern = *policy;
}

void page_and_scan_set_policy(const page_and_scan_policy_t *policy)
{
    merge_pattern(policy);

    clean_entries();
    fill_entries();

    dump();
    page_and_scan_run();
}

void page_set_count(const bt_bdaddr_t *addr, uint8_t reason, uint16_t count, uint16_t timeout)
{
    if (bt_is_allzero_bdaddr(addr->address))
    {
        return;
    }

    uint8_t entry = find_entry_by_addr(addr);
    if (entry < PAGE_ENTRY_NUM_MAX)
    {
        g_context.entries[entry].reason_map[reason] = count;
        g_context.entries[entry].timeout_map[reason] = timeout;
    }

    dump();
    page_and_scan_run();
}

void page_set_all_count(uint8_t reason, uint16_t count, uint16_t timeout)
{
    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(g_context.entries[index].addr.address))
        {
            continue;
        }

        g_context.entries[index].reason_map[reason] = count;
        g_context.entries[index].timeout_map[reason] = timeout;
    }

    dump();
    page_and_scan_run();
}

void page_clear_all_count()
{
    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        page_entry_t *entry = &g_context.entries[index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }

        memset(entry->reason_map, 0, sizeof(entry->reason_map));
    }

    dump();
    page_and_scan_run();
}

bool page_idle()
{
    return STATE_IDLE == g_statemachine.state;
}

bool page_exist()
{
    for (uint8_t reason = 0; reason < PAGE_REASON_NUM_MAX; ++reason)
    {
        if (page_exist_by_reason(reason))
        {
            return true;
        }
    }

    return false;
}

bool page_exist_by_reason(uint8_t reason)
{
    for (uint8_t index = 0; index < PAGE_ENTRY_NUM_MAX; ++index)
    {
        const page_entry_t *entry = &g_context.entries[index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }

        if (entry->reason_map[reason])
        {
            return true;
        }
    }

    return false;
}

void page_block_page(bool block)
{
    g_context.block_page = block;
    page_run();
}

void page_block_page_when_streaming(bool block)
{
    g_context.block_page_when_streaming = block;
    page_run();
}

void scan_set_iscan_type_and_activity(uint8_t type, uint16_t interval, uint16_t window)
{
    g_context.scan_expected.iscan_type = type;
    g_context.scan_expected.iscan_interval = interval;
    g_context.scan_expected.iscan_window = window;

    scan_run();
}

void scan_set_pscan_type_and_activity(uint8_t type, uint16_t interval, uint16_t window)
{
    g_context.scan_expected.pscan_type = type;
    g_context.scan_expected.pscan_interval = interval;
    g_context.scan_expected.pscan_window = window;

    scan_run();
}
