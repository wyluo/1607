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

#include "bta_normal_device.h"
#include "bta_normal_page_and_scan.h"

#include <algorithm>

#include "btm_i.h"
#include "bluetooth_bt_api.h"
#include "bluetooth_nv_mgr.h"

#include "bes_gap_api.h"
#include "bts_ble_api.h"
#include "ble_aob_common.h"

#include "bta_normal_audio_api.h"
#include "app_audio_active_device_manager.h"

#define BT_ACTIVITY_NUM_MAX (1 + BT_LINK_NUM_MAX)
#define LE_ACTIVITY_NUM_MAX (1 + LE_LINK_NUM_MAX)

#define DEVICE_CONTEXT_NUM_MAX (BT_ACTIVITY_NUM_MAX + LE_ACTIVITY_NUM_MAX)

static void accept_req(const struct bdaddr_t *addr, const uint8_t *cod)
{
    struct btm_conn_item_t *conn = btm_conn_search(addr);
    if (!conn)
    {
        conn = btm_conn_add_new(addr);
        if (!conn)
        {
            LOG_W("ndevice: %s %s full", __func__, bdaddr2sstr(addr));
            return;
        }

        conn->positive = 0;
        conn->btm_bt_role = BCR_SLAVE;
        memcpy(conn->cod, cod, sizeof(uint8_t[3]));
        conn->state = BTM_ACL_ST_IN_CON1;
    }

    bes_bt_me_response_acl_conn_req((bt_bdaddr_t *)addr, true);
}

static void reject_req(const bt_bdaddr_t *addr)
{
    bes_bt_me_response_acl_conn_req((bt_bdaddr_t *)addr, false);
}

static void disc_bt(const bt_bdaddr_t *addr)
{
    btif_cmgr_remove_data_link(addr);
}

static void disc_lea(const bt_bdaddr_t *addr)
{
    ble_bdaddr_t le_addr = {0};
    memcpy(le_addr.addr, addr->address, BT_BD_ADDR_LEN);
    le_addr.addr_type = BT_ADDR_TYPE_PUBLIC;
    bts_ble_gap_disconnect_by_addr(&le_addr);
}

typedef struct
{
    bt_bdaddr_t addr;
    uint8_t priority;
} candidate_t;

typedef enum
{
    DEVICE_BT,
    DEVICE_LEA,
    // DEVICE_LE,
    // DEVICE_BIS,

    DEVICE_FLAG_MAX,
} device_flag_t;

typedef enum
{
    DEVICE_DISCONNECTED = 0,
    DEVICE_DISCONNECTING,
    DEVICE_INCOMING_REJECTED,
    DEVICE_INCOMING_PENDING,
    DEVICE_INCOMING_ACCEPTED,
    DEVICE_CONNECTED,
} device_state_t;

typedef struct
{
    bt_bdaddr_t addr;
    device_state_t states[DEVICE_FLAG_MAX];

    bool unbinding;
    bool bt_incoming;
    uint8_t connected_order;
} device_context_t;

typedef struct
{
    uint8_t incoming_cod[3];
    device_context_t devices[DEVICE_CONTEXT_NUM_MAX];

    uint8_t device_num_max;
    uint8_t device_flag_num_maxs[DEVICE_FLAG_MAX];
} context_t;

static context_t g_context;
static bta_accept_connection_request_callback_t g_accept_connection_request_callback;
static bta_lea_connection_admitted_callback_t g_lea_connection_admitted_callback;

void device_init()
{
    g_context.device_num_max = BT_LINK_NUM_MAX;
    g_context.device_flag_num_maxs[DEVICE_BT] = BT_LINK_NUM_MAX;
    g_context.device_flag_num_maxs[DEVICE_LEA] = LE_LINK_NUM_MAX;
}

void bta_set_accept_connection_request_callback(bta_accept_connection_request_callback_t callback)
{
    g_accept_connection_request_callback = callback;
}

void bta_set_lea_connection_admitted_callback(bta_lea_connection_admitted_callback_t callback)
{
    g_lea_connection_admitted_callback = callback;
}

static const char *states_str[] =
{
    [DEVICE_DISCONNECTED] = "DISCONNECTED",
    [DEVICE_DISCONNECTING] = "DISCONNECTING",
    [DEVICE_INCOMING_REJECTED] = "INCOMING_REJECTED",
    [DEVICE_INCOMING_PENDING] = "INCOMING_PENDING",
    [DEVICE_INCOMING_ACCEPTED] = "INCOMING_ACCEPTED",
    [DEVICE_CONNECTED] = "CONNECTED",
};

static void sm_trans(device_context_t *device, device_flag_t flag, device_state_t state)
{
    LOG_I("ndevice: %s %d %s -> %s", bdaddr2sstr(&device->addr), flag, states_str[device->states[flag]], states_str[state]);

    device->states[flag] = state;
}

typedef enum
{
    REQUEST_REMOVE,
    REQUEST_ADD,

    EVENT_INCOMING,
    EVENT_CONNECTED,
    EVENT_DISCONNECTED,

    EVENT_MAX,
} device_event_t;

typedef void (*sm_handler_t)(device_context_t *device);

static void sm_BT_handle_REQUEST_REMOVE(device_context_t *device)
{
    switch (device->states[DEVICE_BT])
    {
        case DEVICE_DISCONNECTED:
        break;
        case DEVICE_DISCONNECTING:
        break;
        case DEVICE_INCOMING_REJECTED:
        break;
        case DEVICE_INCOMING_PENDING:
            reject_req(&device->addr);
            sm_trans(device, DEVICE_BT, DEVICE_DISCONNECTED);
        break;
        case DEVICE_INCOMING_ACCEPTED:
            sm_trans(device, DEVICE_BT, DEVICE_DISCONNECTING);
        break;
        case DEVICE_CONNECTED:
            disc_bt(&device->addr);
            sm_trans(device, DEVICE_BT, DEVICE_DISCONNECTING);
        break;
    }
}

static void sm_BT_handle_REQUEST_ADD(device_context_t *device)
{
    switch (device->states[DEVICE_BT])
    {
        case DEVICE_DISCONNECTED:
        break;
        case DEVICE_DISCONNECTING:
        break;
        case DEVICE_INCOMING_REJECTED:
        break;
        case DEVICE_INCOMING_PENDING:
            bt_exec_async_2(true, accept_req,
                bt_alloc_param(&device->addr),
                bt_alloc_param_size(g_context.incoming_cod, sizeof(uint8_t[3])));
            sm_trans(device, DEVICE_BT, DEVICE_INCOMING_ACCEPTED);
        break;
        case DEVICE_INCOMING_ACCEPTED:
        break;
        case DEVICE_CONNECTED:
        break;
    }
}

static void sm_BT_handle_EVENT_INCOMING(device_context_t *device)
{
    switch (device->states[DEVICE_BT])
    {
        case DEVICE_DISCONNECTED:
        // fall through
        case DEVICE_DISCONNECTING:
        // fall through
        case DEVICE_INCOMING_REJECTED:
        // fall through
        case DEVICE_INCOMING_PENDING:
        // fall through
        case DEVICE_INCOMING_ACCEPTED:
        // fall through
        case DEVICE_CONNECTED:
            sm_trans(device, DEVICE_BT, DEVICE_INCOMING_PENDING);
        break;
    }
}

static void sm_BT_handle_EVENT_CONNECTED(device_context_t *device)
{
    switch (device->states[DEVICE_BT])
    {
        case DEVICE_DISCONNECTING:
            disc_bt(&device->addr);
        break;
        case DEVICE_DISCONNECTED:
        // fall through
        case DEVICE_INCOMING_REJECTED:
        // fall through
        case DEVICE_INCOMING_PENDING:
        // fall through
        case DEVICE_INCOMING_ACCEPTED:
        // fall through
        case DEVICE_CONNECTED:
            sm_trans(device, DEVICE_BT, DEVICE_CONNECTED);
        break;
    }
}

static void sm_BT_handle_EVENT_DISCONNECTED(device_context_t *device)
{
    switch (device->states[DEVICE_BT])
    {
        case DEVICE_DISCONNECTED:
        // fall through
        case DEVICE_DISCONNECTING:
        // fall through
        case DEVICE_INCOMING_REJECTED:
        // fall through
        case DEVICE_INCOMING_PENDING:
        // fall through
        case DEVICE_INCOMING_ACCEPTED:
        // fall through
        case DEVICE_CONNECTED:
            sm_trans(device, DEVICE_BT, DEVICE_DISCONNECTED);
        break;
    }
}

static void sm_LEA_handle_REQUEST_REMOVE(device_context_t *device)
{
    switch (device->states[DEVICE_LEA])
    {
        case DEVICE_DISCONNECTED:
        break;
        case DEVICE_DISCONNECTING:
        break;
        case DEVICE_INCOMING_REJECTED:
        break;
        case DEVICE_INCOMING_PENDING:
        break;
        case DEVICE_INCOMING_ACCEPTED:
        break;
        case DEVICE_CONNECTED:
            disc_lea(&device->addr);
            sm_trans(device, DEVICE_LEA, DEVICE_DISCONNECTING);
        break;
    }
}

static void sm_LEA_handle_EVENT_CONNECTED(device_context_t *device)
{
    switch (device->states[DEVICE_LEA])
    {
        case DEVICE_DISCONNECTED:
        // fall through
        case DEVICE_DISCONNECTING:
        // fall through
        case DEVICE_INCOMING_REJECTED:
        // fall through
        case DEVICE_INCOMING_PENDING:
        // fall through
        case DEVICE_INCOMING_ACCEPTED:
        // fall through
        case DEVICE_CONNECTED:
            sm_trans(device, DEVICE_LEA, DEVICE_CONNECTED);
        break;
    }
}

static void sm_LEA_handle_EVENT_DISCONNECTED(device_context_t *device)
{
    switch (device->states[DEVICE_LEA])
    {
        case DEVICE_DISCONNECTED:
        // fall through
        case DEVICE_DISCONNECTING:
        // fall through
        case DEVICE_INCOMING_REJECTED:
        // fall through
        case DEVICE_INCOMING_PENDING:
        // fall through
        case DEVICE_INCOMING_ACCEPTED:
        // fall through
        case DEVICE_CONNECTED:
            sm_trans(device, DEVICE_LEA, DEVICE_DISCONNECTED);
        break;
    }
}

static sm_handler_t g_sm_handlers[DEVICE_FLAG_MAX][EVENT_MAX] =
{
    { sm_BT_handle_REQUEST_REMOVE,  sm_BT_handle_REQUEST_ADD, sm_BT_handle_EVENT_INCOMING, sm_BT_handle_EVENT_CONNECTED,  sm_BT_handle_EVENT_DISCONNECTED  },
    { sm_LEA_handle_REQUEST_REMOVE, NULL,                     NULL,                        sm_LEA_handle_EVENT_CONNECTED, sm_LEA_handle_EVENT_DISCONNECTED },
};

static uint8_t find_device_by_addr(const bt_bdaddr_t *addr)
{
    uint8_t index = 0;
    for (; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(g_context.devices[index].addr.address))
        {
            continue;
        }

        if (bdaddrcmp(addr, &g_context.devices[index].addr))
        {
            break;
        }
    }
    return index;
}

static bool check_unused(const device_context_t *device)
{
    if (bt_is_allzero_bdaddr(device->addr.address))
    {
        return true;
    }

    for (uint8_t index = 0; index < DEVICE_FLAG_MAX; ++index)
    {
        if (device->states[index])
        {
            return false;
        }
    }

    return true;
}

static uint8_t find_unused_device()
{
    uint8_t index = 0;
    for (; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        if (check_unused(&g_context.devices[index]))
        {
            break;
        }
    }
    ASSERT(index < DEVICE_CONTEXT_NUM_MAX, "%s overflow", __func__);
    return index;
}

static uint8_t add_device(const bt_bdaddr_t *addr)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_CONTEXT_NUM_MAX == device_index)
    {
        device_index = find_unused_device();
        LOG_I("ndevice: %s %s", __func__, bdaddr2sstr(addr));
    }

    g_context.devices[device_index].addr = *addr;
    return device_index;
}

static bool check_connected(device_state_t state)
{
    return state >= DEVICE_INCOMING_PENDING;
}

static bool check_any_connected(const device_context_t *device)
{
    if (bt_is_allzero_bdaddr(device->addr.address))
    {
        return false;
    }

    for (uint8_t index = 0; index < DEVICE_FLAG_MAX; ++index)
    {
        if (check_connected(device->states[index]))
        {
            return true;
        }
    }

    return false;
}

static uint8_t count_connected_device()
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        const device_context_t *device = &g_context.devices[index];
        if (check_any_connected(device))
        {
            ++count;
        }
    }
    return count;
}

static uint8_t count_connected_device_if_flag(device_flag_t flag)
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        const device_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (check_connected(device->states[flag]))
        {
            ++count;
        }
    }
    return count;
}

static void touch_order(device_context_t *device)
{
    constexpr uint8_t LOWER_BOUND = 1;
    constexpr uint8_t UPPER_BOUND = DEVICE_CONTEXT_NUM_MAX;

    auto find_with_order_equal_to = [](uint8_t order) -> uint8_t
    {
        uint8_t index = 0;
        for (; index < DEVICE_CONTEXT_NUM_MAX; ++index)
        {
            if (g_context.devices[index].connected_order == order)
            {
                break;
            }
        }
        return index;
    };

    uint8_t count = 0;
    for (uint8_t order = LOWER_BOUND; order <= UPPER_BOUND; ++order)
    {
        uint8_t device_with_order_equal = find_with_order_equal_to(order);
        if (device_with_order_equal == DEVICE_CONTEXT_NUM_MAX)
        {
            continue;
        }

        if (&g_context.devices[device_with_order_equal] == device)
        {
            continue;
        }

        g_context.devices[device_with_order_equal].connected_order = LOWER_BOUND + count;
        ++count;
    }
    device->connected_order = LOWER_BOUND + count;
}

static uint8_t get_priority(const device_context_t *device)
{
    if (!check_any_connected(device))
    {
        return 0;
    }
    ASSERT(device->connected_order, "missing connected_order");

    bt_bdaddr_t addr = {};
    if (app_audio_adm_is_any_device_is_streaming() &&
        bta_get_active_device(&addr) && bdaddrcmp(&addr, &device->addr))
    {
        return 0x0f;
    }

    return device->connected_order;
}

uint8_t device_get_priority(const bt_bdaddr_t *addr)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_CONTEXT_NUM_MAX == device_index)
    {
        return 0;
    }

    return get_priority(&g_context.devices[device_index]);
}

static void dump_connected_order()
{
    for (uint8_t index = 0; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        const device_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        LOG_I("ndevice: %s connected_order %d", bdaddr2sstr(&device->addr), device->connected_order);
    }
}

static void event_handler(const bt_bdaddr_t *addr, bool add_if_not_exist, device_flag_t flag, device_event_t event)
{
    const char *events_str[] =
    {
        [REQUEST_REMOVE] = "REQUEST_REMOVE",
        [REQUEST_ADD] = "REQUEST_ADD",
        [EVENT_INCOMING] = "EVENT_INCOMING",
        [EVENT_CONNECTED] = "EVENT_CONNECTED",
        [EVENT_DISCONNECTED] = "EVENT_DISCONNECTED",
    };

    sm_handler_t handler = g_sm_handlers[flag][event];
    if (NULL == handler)
    {
        LOG_I("ndevice: %s %d %s dropped: missing handler", bdaddr2sstr(addr), flag, events_str[event]);
        return;
    }

    uint8_t device_index = DEVICE_CONTEXT_NUM_MAX;
    if (add_if_not_exist)
    {
        device_index = add_device(addr);
    }
    else
    {
        device_index = find_device_by_addr(addr);
    }

    if (DEVICE_CONTEXT_NUM_MAX == device_index)
    {
        LOG_I("ndevice: %s %d %s dropped: missing device", bdaddr2sstr(addr), flag, events_str[event]);
        return;
    }

    device_context_t *device = &g_context.devices[device_index];
    LOG_I("ndevice: %s %d %s handle %s", bdaddr2sstr(addr), flag, states_str[device->states[flag]], events_str[event]);

    bool connected_before = check_any_connected(device);
    handler(device);
    bool connected_after = check_any_connected(device);

    if (!connected_before && connected_after)
    {
        touch_order(device);
        dump_connected_order();
    }

    if (connected_after)
    {
        device->unbinding = false;
    }
    else
    {
        device->bt_incoming = false;
        device->connected_order = 0;
    }

    if (device->unbinding && check_unused(device))
    {
        device->unbinding = false;
        bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_DESTROY_DEV, addr->address);
        bluetooth_nv_mgr_ble_record_del(BLE_NV_REC_DEL_BT_NV_REC_CHG, addr->address);
    }
}

static void remove_device_flag(const bt_bdaddr_t *addr, device_flag_t flag)
{
    event_handler(addr, false, flag, REQUEST_REMOVE);
}

static void remove_device(const bt_bdaddr_t *addr)
{
    for (uint8_t index = 0; index < DEVICE_FLAG_MAX; ++index)
    {
        remove_device_flag(addr, (device_flag_t)index);
    }
}

void device_remove_bt_device(const bt_bdaddr_t *addr)
{
    remove_device_flag(addr, DEVICE_BT);
}

void device_remove_lea_device(const bt_bdaddr_t *addr)
{
    remove_device_flag(addr, DEVICE_LEA);
}

void device_remove_device(const bt_bdaddr_t *addr)
{
    remove_device(addr);
}

void device_remove_bond(const bt_bdaddr_t *addr)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_CONTEXT_NUM_MAX == device_index)
    {
        return;
    }
    g_context.devices[device_index].unbinding = true;

    remove_device(addr);
}

void device_remove_all_devices()
{
    for (uint8_t index = 0; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        const device_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        remove_device(&device->addr);
    }
}

static bool select_preempt(const bt_bdaddr_t *addr, device_flag_t flag,
                           const bt_bdaddr_t *preempt_hint,
                           bool *out_preempt_device, bt_bdaddr_t *out_addr)
{
    bool preempt_device = count_connected_device() > g_context.device_num_max;
    bool preemt_flag = count_connected_device_if_flag(flag) > g_context.device_flag_num_maxs[flag];

    if (!preempt_device && !preemt_flag)
    {
        return false;
    }

    candidate_t candidates[DEVICE_CONTEXT_NUM_MAX] = {};
    uint8_t candidates_count = 0;
    for (uint8_t index = 0; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        const device_context_t *device = &g_context.devices[index];
        if (!check_any_connected(device))
        {
            continue;
        }

        if (preemt_flag && !check_connected(device->states[flag]))
        {
            continue;
        }

        if (bdaddrcmp(addr, &device->addr))
        {
            continue;
        }

        candidates[candidates_count].addr = device->addr;
        if (preempt_hint && bdaddrcmp(preempt_hint, &device->addr))
        {
            candidates[candidates_count].priority = 0;
        }
        else
        {
            candidates[candidates_count].priority = get_priority(device);
        }

        ++candidates_count;
    }

    if (0 == candidates_count)
    {
        return false;
    }

    const candidate_t *min = std::min_element(candidates, candidates + candidates_count,
    [](const candidate_t &a, const candidate_t &b) -> bool
    {
        return a.priority < b.priority;
    });

    *out_preempt_device = preempt_device;
    *out_addr = min->addr;
    return true;
}

uint8_t device_count_bt_activity()
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        const device_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (device->states[DEVICE_BT])
        {
            ++count;
        }
    }
    return count;
}

static void check_incoming_pending()
{
#ifdef BLE_HOST_SUPPORT
    if (bes_ble_gap_is_any_connection_pairing())
    {
        LOG_I("device: incoming pending because of smp");
        return;
    }
#endif

    if (device_count_bt_activity() + !page_idle() > BT_LINK_NUM_MAX)
    {
        return;
    }

    for (uint8_t index = 0; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        device_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (DEVICE_INCOMING_PENDING == device->states[DEVICE_BT])
        {
            event_handler(&device->addr, false, DEVICE_BT, REQUEST_ADD);
            break;
        }
    }
}

void device_handle_bt_acl_incoming(const bt_bdaddr_t *addr, const uint8_t *cod)
{
    memcpy(g_context.incoming_cod, cod, sizeof(uint8_t[3]));
    event_handler(addr, true, DEVICE_BT, EVENT_INCOMING);

    bool preempt_device = false;
    bt_bdaddr_t preempt_hint = {};
    bool preempt = select_preempt(addr, DEVICE_BT, NULL, &preempt_device, &preempt_hint);

    bool accept = true;
    if (g_accept_connection_request_callback)
    {
        accept = g_accept_connection_request_callback(addr, cod, preempt ? &preempt_hint : NULL);
    }

    if (accept)
    {
        bt_bdaddr_t preempt_addr = {};
        if (preempt)
        {
            preempt = select_preempt(addr, DEVICE_BT, &preempt_hint, &preempt_device, &preempt_addr);
        }

        if (preempt)
        {
            if (preempt_device)
            {
                remove_device(&preempt_addr);
            }
            else
            {
                remove_device_flag(&preempt_addr, DEVICE_BT);
            }
        }

        check_incoming_pending();
    }
    else
    {
        event_handler(addr, false, DEVICE_BT, REQUEST_REMOVE);
    }

    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_CONTEXT_NUM_MAX == device_index)
    {
        return;
    }

    g_context.devices[device_index].bt_incoming = true;
}

void device_handle_bt_acl_connect_fail(const struct bdaddr_t *addr)
{
    event_handler(addr, false, DEVICE_BT, EVENT_DISCONNECTED);
    check_incoming_pending();
}

static bool check_bt_device_num_max_overflowed()
{
    return count_connected_device() > g_context.device_num_max ||
           count_connected_device_if_flag(DEVICE_BT) > g_context.device_flag_num_maxs[DEVICE_BT];
}

void device_handle_bt_acl_connected(const struct bdaddr_t *addr)
{
    event_handler(addr, true, DEVICE_BT, EVENT_CONNECTED);

    if (check_bt_device_num_max_overflowed())
    {
        remove_device_flag(addr, DEVICE_BT);
    }
}

void device_handle_bt_acl_disconnected(const struct bdaddr_t *addr)
{
    event_handler(addr, false, DEVICE_BT, EVENT_DISCONNECTED);

    check_incoming_pending();
}

void device_handle_lea_acl_connect_fail(const struct bdaddr_t *addr)
{
    event_handler(addr, false, DEVICE_LEA, EVENT_DISCONNECTED);
}

void device_handle_lea_acl_connected(const struct bdaddr_t *addr)
{
    event_handler(addr, true, DEVICE_LEA, EVENT_CONNECTED);

    bool preempt_device = false;
    bt_bdaddr_t preempt_hint = {};
    bool preempt = select_preempt(addr, DEVICE_LEA, NULL, &preempt_device, &preempt_hint);

    bool accept = true;
    if (g_lea_connection_admitted_callback)
    {
        accept = g_lea_connection_admitted_callback(addr, preempt ? &preempt_hint : NULL);
    }

    if (accept && preempt)
    {
        bt_bdaddr_t preempt_addr = {};
        preempt = select_preempt(addr, DEVICE_LEA, &preempt_hint, &preempt_device, &preempt_addr);

        if (preempt_device)
        {
            remove_device(&preempt_addr);
        }
        else
        {
            remove_device_flag(&preempt_addr, DEVICE_LEA);
        }
    }

    LOG_I("ndevice: %s accept %d", bdaddr2sstr(addr), accept);
    if (!accept)
    {
        event_handler(addr, false, DEVICE_LEA, REQUEST_REMOVE);
    }
}

void device_handle_lea_acl_disconnected(const struct bdaddr_t *addr)
{
    event_handler(addr, false, DEVICE_LEA, EVENT_DISCONNECTED);
}

void device_handle_le_acl_disconnected()
{
    check_incoming_pending();
}

void device_handle_smp_completed()
{
    check_incoming_pending();
}

void device_remove_lowest_priority(uint8_t count, const bt_bdaddr_t *reserved_hint, uint8_t reserved_hint_count)
{
    auto exist_in_reserved = [reserved_hint, reserved_hint_count](const bt_bdaddr_t *addr) -> bool
    {
        for (uint8_t index = 0; index < reserved_hint_count; ++index)
        {
            if (bdaddrcmp(addr, &reserved_hint[index]))
            {
                return true;
            }
        }

        return false;
    };

    candidate_t candidates[DEVICE_CONTEXT_NUM_MAX] = {};
    uint8_t candidates_count = 0;

    for (uint8_t index = 0; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        const device_context_t *device = &g_context.devices[index];
        if (!check_any_connected(device))
        {
            continue;
        }

        candidates[candidates_count].addr = device->addr;
        if (exist_in_reserved(&candidates[candidates_count].addr))
        {
            candidates[candidates_count].priority = 0xff;
        }
        else
        {
            candidates[candidates_count].priority = get_priority(device);
        }
        ++candidates_count;
    }

    std::nth_element(candidates, candidates + count, candidates + candidates_count,
    [](const candidate_t &a, const candidate_t &b) -> bool
    {
        return a.priority < b.priority;
    });

    for (uint8_t index = 0; index < count; ++index)
    {
        remove_device(&candidates[index].addr);
    }
}

uint8_t device_get_device_num_max(void)
{
    return g_context.device_num_max;
}

void device_set_device_num_max(uint8_t device_num_max, const bt_bdaddr_t reserved_hint[], uint8_t reserved_hint_count)
{
    uint8_t current = count_connected_device();
    if (current > device_num_max)
    {
        device_remove_lowest_priority(current - device_num_max, reserved_hint, reserved_hint_count);
    }
    g_context.device_num_max = device_num_max;
}

bool device_check_bt_disconnected(const bt_bdaddr_t *addr)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_CONTEXT_NUM_MAX == device_index)
    {
        return true;
    }

    return !g_context.devices[device_index].states[DEVICE_BT];
}

bool device_check_bt_connected(const bt_bdaddr_t *addr)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_CONTEXT_NUM_MAX == device_index)
    {
        return false;
    }

    return check_connected(g_context.devices[device_index].states[DEVICE_BT]);
}

uint8_t device_find_all_connected_bt_devices(bt_bdaddr_t out_addrs[BT_LINK_NUM_MAX])
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        device_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (!check_connected(device->states[DEVICE_BT]))
        {
            continue;
        }

        if (out_addrs)
        {
            out_addrs[count] = device->addr;
        }
        ++count;
    }
    return count;
}

uint8_t device_find_all_connected_lea_devices(bt_bdaddr_t out_addrs[LE_LINK_NUM_MAX])
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < DEVICE_CONTEXT_NUM_MAX; ++index)
    {
        device_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (!check_connected(device->states[DEVICE_LEA]))
        {
            continue;
        }

        if (out_addrs)
        {
            out_addrs[count] = device->addr;
        }
        ++count;
    }
    return count;
}

bool device_check_bt_device_num_max_reached()
{
    return count_connected_device() >= g_context.device_num_max ||
           count_connected_device_if_flag(DEVICE_BT) >= g_context.device_flag_num_maxs[DEVICE_BT];
}

bool device_check_lea_device_num_max_reached()
{
    return count_connected_device_if_flag(DEVICE_LEA) >= g_context.device_flag_num_maxs[DEVICE_LEA];
}

bool device_check_any_connected(const bt_bdaddr_t *addr)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_CONTEXT_NUM_MAX == device_index)
    {
        return false;
    }

    return check_any_connected(&g_context.devices[device_index]);
}

bool device_check_bt_initiator(const bt_bdaddr_t *addr)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_CONTEXT_NUM_MAX == device_index || !g_context.devices[device_index].states[DEVICE_BT])
    {
        return false;
    }

    return !g_context.devices[device_index].bt_incoming;
}
