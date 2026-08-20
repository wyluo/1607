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

#include "target.h"

#include <algorithm>

struct candidate_t
{
    struct bdaddr_t addr;
    uint8_t priority;
};

static struct target_context_t g_context;

void target_init(enum consensus_id_t master_expected)
{
    g_context.access_mode = ACCESS_GENERAL;
    g_context.master_expected = master_expected;

    g_context.configs[CONFIG_ACCESSIABLE] = true;
    g_context.configs[CONFIG_DEVICE_NUM_MAX] = BT_LINK_NUM_MAX;
    g_context.device_num_maxs[DEVICE_BT] = BT_LINK_NUM_MAX;
    g_context.device_num_maxs[DEVICE_LEA] = BT_LINK_NUM_MAX;
}

void get_target_context(struct target_context_t *out)
{
    *out = g_context;
}

static bool any_box_open()
{
    return g_context.box_states[CONSENSUS_R] > BOX_IN_CLOSED ||
           g_context.box_states[CONSENSUS_L] > BOX_IN_CLOSED;
}

static uint8_t find_device_by_addr(const struct bdaddr_t *addr)
{
    uint8_t index = 0;
    for (; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        if (bdaddrcmp(&g_context.devices[index].addr, addr))
        {
            break;
        }
    }
    return index;
}

static uint8_t find_bt_link_by_addr(const struct bdaddr_t *addr, const struct target_context_t *context)
{
    uint8_t index = 0;
    for (; index < BOTH_SIDE_BT_LINK_NUM_MAX; ++index)
    {
        if (bdaddrcmp(&context->bt_links[index].addr, addr))
        {
            break;
        }
    }
    return index;
}

static uint8_t find_le_link_by_addr(const struct bdaddr_t *addr, const struct target_context_t *context)
{
    uint8_t index = 0;
    for (; index < BOTH_SIDE_LE_LINK_NUM_MAX; ++index)
    {
        if (bdaddrcmp(&context->le_links[index].addr, addr))
        {
            break;
        }
    }
    return index;
}

static uint8_t count_bt_link()
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < BOTH_SIDE_BT_LINK_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(g_context.bt_links[index].addr.address))
        {
            continue;
        }

        ++count;
    }
    return count;
}

static uint8_t count_le_link()
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < BOTH_SIDE_LE_LINK_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(g_context.le_links[index].addr.address))
        {
            continue;
        }

        ++count;
    }
    return count;
}

static uint8_t count_bt_disconnecting()
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < BOTH_SIDE_BT_LINK_NUM_MAX; ++index)
    {
        const struct consensus_bt_state_t *link = &g_context.bt_links[index];
        if (bt_is_allzero_bdaddr(link->addr.address) || !link->disconnecting)
        {
            continue;
        }

        ++count;
    }
    return count;
}

static bool tws_synced()
{
    return g_context.box_states[CONSENSUS_R] != BOX_UNKNOWN && g_context.box_states[CONSENSUS_L] != BOX_UNKNOWN;
}

static bool bt_connected(const struct bdaddr_t *addr, const struct target_context_t *context)
{
    return find_bt_link_by_addr(addr, context) != BOTH_SIDE_BT_LINK_NUM_MAX;
}

static bool bt_disconnecting(const struct bdaddr_t *addr)
{
    uint8_t link_index = find_bt_link_by_addr(addr, &g_context);
    if (BOTH_SIDE_BT_LINK_NUM_MAX == link_index)
    {
        return false;
    }
    return g_context.bt_links[link_index].disconnecting;
}

static bool any_streaming(enum ui_stream_type_t type)
{
    for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
    {
        if (type == g_context.streaming_type[id] &&
            !bt_is_allzero_bdaddr(g_context.streaming[id].address))
        {
            return true;
        }
    }

    return false;
}

static bool any_le_connected(const struct bdaddr_t *addr, const struct target_context_t *context)
{
    uint8_t link_index = find_le_link_by_addr(addr, context);
    if (BOTH_SIDE_LE_LINK_NUM_MAX == link_index)
    {
        return false;
    }
    const struct consensus_le_state_t *link = &context->le_links[link_index];

    for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
    {
        if (link->acl_raw_connected[id])
        {
            return true;
        }
    }

    return false;
}

static bool peer_le_connected_but_local_not(enum consensus_id_t id)
{
    for (uint8_t index = 0; index < BOTH_SIDE_LE_LINK_NUM_MAX; ++index)
    {
        const struct consensus_le_state_t *link = &g_context.le_links[index];
        if (bt_is_allzero_bdaddr(link->addr.address))
        {
            continue;
        }

        if (!link->acl_raw_connected[id])
        {
            return true;
        }
    }
    return false;
}

static bool connected_if_flag(const struct bdaddr_t *addr, enum ui_device_flag_t flag,
                              const struct target_context_t *context)
{
    bool ret = false;
    switch (flag)
    {
    case DEVICE_BT:
        ret = bt_connected(addr, context);
    break;
    case DEVICE_LEA:
        ret = any_le_connected(addr, context);
    break;
    default:
    break;
    }
    return ret;
}

static bool any_connected(const struct bdaddr_t *addr, const struct target_context_t *context)
{
    for (uint8_t index = 0; index < UI_DEVICE_FLAG_MAX; ++index)
    {
        if (connected_if_flag(addr, (enum ui_device_flag_t)index, context))
        {
            return true;
        }
    }

    return false;
}

static bool check_flag(uint8_t value, enum ui_device_flag_t flag)
{
    return value & (1 << flag);
}

static uint8_t count_device()
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const struct device_target_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }
        ++count;
    }
    return count;
}

static uint8_t count_device_if_flag(enum ui_device_flag_t flag)
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const struct device_target_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (check_flag(device->flags, flag))
        {
            ++count;
        }
    }
    return count;
}

static void set_tws_page_count(uint8_t reason, uint16_t count)
{
    g_context.tws_page_reason_map[reason] = count;
}

static void set_device_page_count(const struct bdaddr_t *addr, uint8_t reason, uint16_t count)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_TARGET_CONTEXT_NUM_MAX == device_index)
    {
        return;
    }

    struct device_target_context_t *device = &g_context.devices[device_index];
    device->page_reason_map[reason] = count;
}

static void set_all_devices_page_count(uint8_t reason, uint16_t count)
{
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        struct device_target_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        device->page_reason_map[reason] = count;
    }
}

static void remove_device(const struct bdaddr_t *addr, uint8_t flags)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_TARGET_CONTEXT_NUM_MAX == device_index)
    {
        return;
    }
    struct device_target_context_t *device = &g_context.devices[device_index];
    device->flags &= ~flags;

    if (0 == device->flags)
    {
        memset(device, 0, sizeof(*device));
    }
}

static void remove_multiple_device(const struct bdaddr_t *addrs, uint8_t count, uint8_t flags)
{
    for (uint8_t index = 0; index < count; ++index)
    {
        if (bt_is_allzero_bdaddr(addrs[index].address))
        {
            continue;
        }

        remove_device(&addrs[index], flags);
    }
}

static void touch_order(const struct bdaddr_t *addr)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_TARGET_CONTEXT_NUM_MAX == device_index)
    {
        return;
    }
    struct device_target_context_t *device = &g_context.devices[device_index];

    constexpr uint8_t LOWER_BOUND = 1;
    constexpr uint8_t UPPER_BOUND = DEVICE_TARGET_CONTEXT_NUM_MAX;

    auto find_with_order = [](uint8_t order) -> uint8_t
    {
        uint8_t index = 0;
        for (; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
        {
            if (g_context.devices[index].order == order)
            {
                break;
            }
        }
        return index;
    };

    uint8_t count = 0;
    for (uint8_t order = LOWER_BOUND; order <= UPPER_BOUND; ++order)
    {
        uint8_t device_with_order = find_with_order(order);
        if (device_with_order == DEVICE_TARGET_CONTEXT_NUM_MAX ||
            device_with_order == device_index)
        {
            continue;
        }

        g_context.devices[device_with_order].order = LOWER_BOUND + count;
        ++count;
    }
    device->order = LOWER_BOUND + count;
}

static uint8_t get_priority(uint8_t device_index, bool page,
                            const struct target_context_t *context)
{
    const auto device = &context->devices[device_index];
    if (bt_is_allzero_bdaddr(device->addr.address))
    {
        return 0;
    }

    bool streaming = bdaddrcmp(&context->streaming[g_context.master_expected], &device->addr);
    if (streaming)
    {
        return 0xf0;
    }

    bool connected = any_connected(&device->addr, context);
    uint8_t ret = connected ? 0x40 : 0x00;
    if (bdaddrcmp(&context->preferred, &device->addr))
    {
        ret += 0x0f;
    }
    else if (!page && device->order)
    {
        ret += 0x09 + device->order;
    }
    else
    {
        ret += DEVICE_TARGET_CONTEXT_NUM_MAX - device_index;
    }

    ASSERT(ret, "%s %s ret zero", __func__, bdaddr2sstr(&device->addr));
    return ret;
}

static uint8_t add_bt_link(const struct bdaddr_t *addr)
{
    uint8_t link_index = find_bt_link_by_addr(addr, &g_context);
    if (link_index < BOTH_SIDE_BT_LINK_NUM_MAX)
    {
        return link_index;
    }

    for (link_index = 0; link_index < BOTH_SIDE_BT_LINK_NUM_MAX; ++link_index)
    {
        if (bt_is_allzero_bdaddr(g_context.bt_links[link_index].addr.address))
        {
            break;
        }
    }
    ASSERT(link_index < BOTH_SIDE_BT_LINK_NUM_MAX, "%s overflow", __func__);

    g_context.bt_links[link_index].addr = *addr;
    return link_index;
}

static void remove_bt_link(const struct bdaddr_t *addr)
{
    uint8_t link_index = find_bt_link_by_addr(addr, &g_context);
    if (BOTH_SIDE_BT_LINK_NUM_MAX == link_index)
    {
        return;
    }

    memset(&g_context.bt_links[link_index], 0, sizeof(g_context.bt_links[link_index]));
}

static uint8_t set_le_link_connected(enum consensus_id_t id, const struct bdaddr_t *addr)
{
    uint8_t link_index = find_le_link_by_addr(addr, &g_context);

    if (BOTH_SIDE_LE_LINK_NUM_MAX == link_index)
    {
        for (link_index = 0; link_index < BOTH_SIDE_LE_LINK_NUM_MAX; ++link_index)
        {
            if (bt_is_allzero_bdaddr(g_context.le_links[link_index].addr.address))
            {
                break;
            }
        }

        ASSERT(link_index < BOTH_SIDE_LE_LINK_NUM_MAX, "%s overflow", __func__);
        g_context.le_links[link_index].addr = *addr;
    }

    g_context.le_links[link_index].acl_raw_connected[id] = true;
    return link_index;
}

static void set_le_link_disconnected(enum consensus_id_t id, const struct bdaddr_t *addr)
{
    uint8_t link_index = find_le_link_by_addr(addr, &g_context);
    if (BOTH_SIDE_LE_LINK_NUM_MAX == link_index)
    {
        return;
    }
    struct consensus_le_state_t *link = &g_context.le_links[link_index];

    link->acl_raw_connected[id] = false;
    if (!any_le_connected(addr, &g_context))
    {
        memset(link, 0, sizeof(*link));
    }
}

static bool roleswitch_required_by_box_states()
{
    bool any_closed = g_context.box_states[CONSENSUS_R] <= BOX_IN_CLOSED ||
                      g_context.box_states[CONSENSUS_L] <= BOX_IN_CLOSED;

    bool block_by_unsync_state = TWS_UNSYNC_CHECKING == g_context.unsync_state ||
                                 TWS_UNSYNC_DELAYING == g_context.unsync_state;

    return any_closed && !block_by_unsync_state;
}

static bool roleswitch_required_by_hfp()
{
    return any_streaming(STREAM_HFP);
}

static void update_master_expected(enum consensus_id_t id)
{
    ASSERT(g_context.box_states[CONSENSUS_R] != BOX_UNKNOWN || g_context.box_states[CONSENSUS_L] != BOX_UNKNOWN, "local box_state shall not be BOX_UNKNOWN");

    bool roleswitch_required = roleswitch_required_by_box_states();
    if (!g_context.configs[CONFIG_BLOCK_ROLESWITCH])
    {
        g_context.master_expected = id;
        roleswitch_required = roleswitch_required || roleswitch_required_by_hfp();
    }

    if (roleswitch_required)
    {
        if (g_context.box_states[CONSENSUS_R] > g_context.box_states[CONSENSUS_L])
        {
            g_context.master_expected = CONSENSUS_R;
        }
        else if (g_context.box_states[CONSENSUS_L] > g_context.box_states[CONSENSUS_R])
        {
            g_context.master_expected = CONSENSUS_L;
        }
    }
}

static void set_streaming_type(enum consensus_id_t id, enum ui_stream_type_t type)
{
    g_context.streaming_type[id] = type;

    update_master_expected(g_context.master_expected);
}

static void set_streaming_device(enum consensus_id_t id, enum ui_stream_type_t type, const struct bdaddr_t *addr)
{
    if (!addr || bt_is_allzero_bdaddr(addr->address))
    {
        type = STREAM_ANY;
    }
    set_streaming_type(id, type);

    if (addr)
    {
        g_context.streaming[id] = *addr;
    }
    else
    {
        memset(&g_context.streaming[id], 0, sizeof(g_context.streaming[id]));
    }
}

static uint8_t count_box_closed()
{
    uint8_t closed_count = 0;
    for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
    {
        if (BOX_IN_CLOSED == g_context.box_states[id])
        {
            ++closed_count;
        }
    }
    return closed_count;
}

static void set_box_state(enum consensus_id_t id, enum box_state_t box_state)
{
    g_context.box_states[id] = box_state;
    if (!any_box_open())
    {
        memset(g_context.devices, 0, sizeof(g_context.devices));
        memset(g_context.tws_page_reason_map, 0, sizeof(g_context.tws_page_reason_map));
        g_context.access_mode = MIN(ACCESS_GENERAL, g_context.access_mode);
    }

    if (tws_synced() && g_context.unsync_state != TWS_UNSYNC_DECIDED)
    {
        uint8_t closed_count = count_box_closed();

        switch (closed_count)
        {
        case 0:
            g_context.unsync_state = TWS_UNSYNC_STATE_NONE;
        break;
        case 1:
            g_context.unsync_state = TWS_UNSYNC_CHECKING;
        break;
        case 2:
            if (g_ui_attribute->delay_remove_tws_when_box_closed)
            {
                g_context.unsync_state = TWS_UNSYNC_DELAYING;
            }
            else
            {
                g_context.unsync_state = TWS_UNSYNC_DECIDED;
            }
        break;
        }
    }

    update_master_expected(g_context.master_expected);
}

static void check_preempt(const struct bdaddr_t *addr, enum ui_device_flag_t flag, bool *out_preempt_device, bool *out_preemt_flag)
{
    uint8_t device_index = find_device_by_addr(addr);

    bool device_require = DEVICE_TARGET_CONTEXT_NUM_MAX == device_index;
    *out_preempt_device = device_require && count_device() == g_context.configs[CONFIG_DEVICE_NUM_MAX];

    bool flag_require = DEVICE_TARGET_CONTEXT_NUM_MAX == device_index || !check_flag(g_context.devices[device_index].flags, flag);
    *out_preemt_flag = flag_require && count_device_if_flag(flag) == g_context.device_num_maxs[flag];
}

static void fill_device(const struct bdaddr_t *addr, enum ui_device_flag_t flag)
{
    bool preempt_device = false, preemt_flag = false;
    check_preempt(addr, flag, &preempt_device, &preemt_flag);
    if (preempt_device || preemt_flag)
    {
        return;
    }

    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_TARGET_CONTEXT_NUM_MAX == device_index)
    {
        for (device_index = 0; device_index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++device_index)
        {
            if (bt_is_allzero_bdaddr(g_context.devices[device_index].addr.address))
            {
                break;
            }
        }

        ASSERT(device_index < DEVICE_TARGET_CONTEXT_NUM_MAX, "%s overflow", __func__);
        g_context.devices[device_index].addr = *addr;
    }

    g_context.devices[device_index].flags |= MAKE_FLAGS(flag);
}

static uint8_t select_preempt(const struct bdaddr_t *addr, enum ui_device_flag_t flag, bool hard,
                       const struct bdaddr_t *preempt_hint, const struct bdaddr_t *reserve_hint,
                       struct bdaddr_t *out_addr)
{
    bool preempt_device = false, preemt_flag = false;
    check_preempt(addr, flag, &preempt_device, &preemt_flag);

    if (!preempt_device && !preemt_flag)
    {
        return 0;
    }

    uint8_t candidates_count = 0;
    struct candidate_t candidates[DEVICE_TARGET_CONTEXT_NUM_MAX] = {};
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const auto *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (preemt_flag && !check_flag(device->flags, flag))
        {
            continue;
        }

        if (!hard)
        {
            if (preempt_device && any_connected(&device->addr, &g_context))
            {
                continue;
            }

            if (preemt_flag && check_flag(device->flags, flag) &&
                connected_if_flag(&device->addr, flag, &g_context))
            {
                continue;
            }
        }

        candidates[candidates_count].addr = device->addr;
        if (reserve_hint && bdaddrcmp(reserve_hint, &device->addr))
        {
            candidates[candidates_count].priority = 0xff;
        }
        else if (preempt_hint && bdaddrcmp(preempt_hint, &device->addr))
        {
            candidates[candidates_count].priority = 0;
        }
        else
        {
            candidates[candidates_count].priority = get_priority(index, false, &g_context);
        }

        ++candidates_count;
    }

    if (0 == candidates_count)
    {
        return 0;
    }

    const struct candidate_t *min = std::min_element(candidates, candidates + candidates_count,
    [](const struct candidate_t &a, const struct candidate_t &b) -> bool
    {
        return a.priority < b.priority;
    });

    *out_addr = min->addr;
    return preempt_device ? 0xff : MAKE_FLAGS(flag);
}

static void add_device(const struct bdaddr_t *addr, enum ui_device_flag_t flag, bool hard,
                       const struct bdaddr_t *preempt_hint, const struct bdaddr_t *reserve_hint)
{
    struct bdaddr_t preempt = {};
    uint8_t preempt_flags = select_preempt(addr, flag, hard, preempt_hint, reserve_hint, &preempt);

    if (preempt_flags)
    {
        remove_device(&preempt, preempt_flags);
    }

    fill_device(addr, flag);
}

static void merge_bt_links(const struct target_context_t target_contexts[CONSENSUS_ID_MAX], struct target_context_t *out)
{
    uint8_t count = 0;
    for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
    {
        for (uint8_t link_index = 0; link_index < BOTH_SIDE_BT_LINK_NUM_MAX; ++link_index)
        {
            const struct bdaddr_t *addr = &target_contexts[id].bt_links[link_index].addr;
            if (bt_is_allzero_bdaddr(addr->address))
            {
                continue;
            }

            ASSERT(count < BOTH_SIDE_BT_LINK_NUM_MAX, "%s overflow", __func__);
            out->bt_links[count] = target_contexts[id].bt_links[link_index];
            ++count;
        }
    }
}

static void merge_le_links(const struct target_context_t target_contexts[CONSENSUS_ID_MAX], struct target_context_t *out)
{
    auto find_in_out = [out](const struct bdaddr_t *addr) -> uint8_t
    {
        uint8_t link_index = 0;
        for (; link_index < BOTH_SIDE_LE_LINK_NUM_MAX; ++link_index)
        {
            if (bdaddrcmp(addr, &out->le_links[link_index].addr))
            {
                break;
            }
        }
        return link_index;
    };

    uint8_t count = 0;
    for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
    {
        for (uint8_t link_index = 0; link_index < BOTH_SIDE_LE_LINK_NUM_MAX; ++link_index)
        {
            const struct bdaddr_t *addr = &target_contexts[id].le_links[link_index].addr;
            if (bt_is_allzero_bdaddr(addr->address))
            {
                continue;
            }

            ASSERT(target_contexts[id].le_links[link_index].acl_raw_connected[id], "%s %d link %s shall not exist if disconnected", __func__, id, bdaddr2sstr(addr));

            uint8_t existing = find_in_out(addr);
            if (BOTH_SIDE_LE_LINK_NUM_MAX == existing)
            {
                ASSERT(count < BOTH_SIDE_LE_LINK_NUM_MAX, "%s overflow", __func__);
                out->le_links[count] = target_contexts[id].le_links[link_index];
                ++count;
            }
            else
            {
                out->le_links[existing].acl_raw_connected[id] = true;
            }

        }
    }
}

static void merge_devices(const struct device_target_context_t devices[CONSENSUS_ID_MAX], struct device_target_context_t *out)
{
    if (!bt_is_allzero_bdaddr(devices[CONSENSUS_R].addr.address))
    {
        out->addr = devices[CONSENSUS_R].addr;
    }
    else if (!bt_is_allzero_bdaddr(devices[CONSENSUS_L].addr.address))
    {
        out->addr = devices[CONSENSUS_L].addr;
    }
    ASSERT(!bt_is_allzero_bdaddr(out->addr.address), "%s invalid addr", __func__);

    out->flags = devices[CONSENSUS_R].flags | devices[CONSENSUS_L].flags;
    out->order = 0; // update later

    for (uint8_t reason = 0; reason < PAGE_REASON_NUM_MAX; ++reason)
    {
        out->page_reason_map[reason] = MAX(devices[CONSENSUS_R].page_reason_map[reason],
                                           devices[CONSENSUS_L].page_reason_map[reason]);
    }
}

static void select_and_merge_devices(const struct target_context_t target_contexts[CONSENSUS_ID_MAX],
                                     enum consensus_id_t master_expected, struct target_context_t *out)
{
    constexpr uint8_t NUM_MAX = DEVICE_TARGET_CONTEXT_NUM_MAX;

    uint8_t all_devices_count = 0;
    struct candidate_t all_devices[NUM_MAX * CONSENSUS_ID_MAX] = {};
    for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
    {
        for (uint8_t device_index = 0; device_index < NUM_MAX; ++device_index)
        {
            const auto device = &target_contexts[id].devices[device_index];
            if (bt_is_allzero_bdaddr(device->addr.address))
            {
                continue;
            }

            uint8_t select = 0;
            for (; select < all_devices_count; ++select)
            {
                if (bdaddrcmp(&device->addr, &all_devices[select].addr))
                {
                    break;
                }
            }

            if (select == all_devices_count)
            {
                ++all_devices_count;
            }

            all_devices[select].addr = device->addr;
            uint8_t priority = get_priority(device_index, false, &target_contexts[id]);
            all_devices[select].priority = MAX(all_devices[select].priority, priority);
        }
    }
    RUNTIME_ASSERT(all_devices_count <= NUM_MAX * CONSENSUS_ID_MAX, "%s %d illegal", __func__, all_devices_count);

    std::sort(all_devices, all_devices + all_devices_count,
    [](const struct candidate_t &a, const struct candidate_t &b) -> bool
    {
        return b.priority < a.priority;
    });

    for (uint8_t index = 0; index < all_devices_count; ++index)
    {
        LOG_I("test: %s %s %d/%d %d", __func__, bdaddr2sstr(&all_devices[index].addr),
        index, all_devices_count, all_devices[index].priority);
    }

    auto find_devices = [&target_contexts]
    (const struct bdaddr_t *addr, struct device_target_context_t dev_out[CONSENSUS_ID_MAX]) -> void
    {
        for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
        {
            for (uint8_t device_index = 0; device_index < NUM_MAX; ++device_index)
            {
                const auto device = &target_contexts[id].devices[device_index];
                if (bdaddrcmp(&device->addr, addr))
                {
                    dev_out[id] = *device;
                    break;
                }
            }
        }
    };

    uint8_t count = 0;
    for (uint8_t index = 0; index < all_devices_count && count < NUM_MAX; ++index, ++count)
    {
        const struct bdaddr_t *addr = &all_devices[index].addr;

        struct device_target_context_t device_contexts[CONSENSUS_ID_MAX] = {};
        find_devices(addr, device_contexts);
        merge_devices(device_contexts, &out->devices[count]);

        for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
        {
            if (!device_contexts[id].order)
            {
                continue;
            }

            uint8_t order = 0;
            if (id == master_expected)
            {
                order = device_contexts[id].order * 2;
            }
            else
            {
                order = device_contexts[id].order * 2 + 1;
            }

            if (out->devices[count].order)
            {
                order = MIN(out->devices[count].order, order);
            }

            out->devices[count].order = order;
        }
    }
}

static enum consensus_id_t select_master_expected(const struct target_context_t target_contexts[CONSENSUS_ID_MAX])
{
    auto sum_priority = [](const struct target_context_t *target_context) -> uint16_t
    {
        uint16_t sum = 0;
        for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
        {
            sum += get_priority(index, false, target_context);
        }
        return sum;
    };

    uint16_t sums[CONSENSUS_ID_MAX] = {};
    for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
    {
        sums[id] = sum_priority(&target_contexts[id]);
    }

    enum consensus_id_t selected = CONSENSUS_R;
    for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
    {
        if (sums[id] > sums[selected])
        {
            selected = (enum consensus_id_t)id;
        }
    }

    return selected;
}

static void merge_device_num_maxs(const struct target_context_t target_contexts[CONSENSUS_ID_MAX], struct target_context_t *out)
{
    for (uint8_t index = 0; index < UI_DEVICE_FLAG_MAX; ++index)
    {
        out->device_num_maxs[index] = MAX(target_contexts[CONSENSUS_R].device_num_maxs[index], target_contexts[CONSENSUS_L].device_num_maxs[index]);
    }
}

void merge_target_contexts(const struct target_context_t target_contexts[CONSENSUS_ID_MAX], struct target_context_t *out)
{
    out->unsync_state = TWS_UNSYNC_STATE_NONE;
    out->access_mode = MAX(target_contexts[CONSENSUS_R].access_mode, target_contexts[CONSENSUS_L].access_mode);
    out->master_expected = select_master_expected(target_contexts);
    out->box_states[CONSENSUS_R] = target_contexts[CONSENSUS_R].box_states[CONSENSUS_R];
    out->box_states[CONSENSUS_L] = target_contexts[CONSENSUS_L].box_states[CONSENSUS_L];
    memcpy(out->configs, target_contexts[out->master_expected].configs, sizeof(uint8_t[UI_CONFIG_ID_MAX]));
    merge_device_num_maxs(target_contexts, out);

    out->streaming_type[CONSENSUS_R] = target_contexts[CONSENSUS_R].streaming_type[CONSENSUS_R];
    out->streaming_type[CONSENSUS_L] = target_contexts[CONSENSUS_L].streaming_type[CONSENSUS_L];
    out->streaming[CONSENSUS_R] = target_contexts[CONSENSUS_R].streaming[CONSENSUS_R];
    out->streaming[CONSENSUS_L] = target_contexts[CONSENSUS_L].streaming[CONSENSUS_L];
    out->preferred = target_contexts[out->master_expected].preferred;

    memset(out->tws_page_reason_map, 0, sizeof(out->tws_page_reason_map));
    select_and_merge_devices(target_contexts, out->master_expected, out);
    merge_bt_links(target_contexts, out);
    merge_le_links(target_contexts, out);

    out->latest_cods[CONSENSUS_R] = target_contexts[CONSENSUS_R].latest_cods[CONSENSUS_R];
    out->latest_cods[CONSENSUS_L] = target_contexts[CONSENSUS_L].latest_cods[CONSENSUS_L];
}

static uint16_t tws_reason_map_count()
{
    uint16_t sum = 0;
    for (uint8_t reason = 0; reason < PAGE_REASON_NUM_MAX; ++reason)
    {
        sum += g_context.tws_page_reason_map[reason];
    }
    return sum;
}

static uint16_t reason_map_count(const struct bdaddr_t *addr)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_TARGET_CONTEXT_NUM_MAX == device_index)
    {
        return 0;
    }

    uint16_t sum = 0;
    const auto device = &g_context.devices[device_index];
    for (uint8_t reason = 0; reason < PAGE_REASON_NUM_MAX; ++reason)
    {
        sum += device->page_reason_map[reason];
    }
    return sum;
}

static bool reason_map_exist(uint8_t reason)
{
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const struct device_target_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (device->page_reason_map[reason])
        {
            return true;
        }
    }

    return false;
}

bool reason_map_any_exist()
{
    for (uint8_t reason = 0; reason < PAGE_REASON_NUM_MAX; ++reason)
    {
        if (reason_map_exist(reason))
        {
            return true;
        }
    }

    return false;
}

static const char *BOX_STATE_STRs[] =
{
    [BOX_UNKNOWN] = "UNKNOWN",
    [BOX_IN_CLOSED] = "CLOSED",
    [BOX_IN_OPEN] = "OPEN",
    [BOX_OUT] = "OUT",
    [BOX_OUT_WEARED] = "WEARED",
};

static void dump_target_context()
{
    uint8_t count_of_tws_page = tws_reason_map_count();
    LOG_I("target: %s-%s/%d %d d%d/%d bt%d-%d lea%d u%d a%d-%d b%d",
    BOX_STATE_STRs[g_context.box_states[CONSENSUS_R]],
    BOX_STATE_STRs[g_context.box_states[CONSENSUS_L]],
    g_context.master_expected, count_of_tws_page,
    count_device(), g_context.configs[CONFIG_DEVICE_NUM_MAX],
    count_bt_link(), count_bt_disconnecting(), count_le_link(),
    g_context.unsync_state, g_context.access_mode, g_context.configs[CONFIG_ACCESSIABLE],
    g_context.configs[CONFIG_BLOCK_ROLESWITCH]);

    LOG_I("target: pf%s s%s-%d s%s-%d", bdaddr2sstr(&g_context.preferred),
    bdaddr2sstr(&g_context.streaming[CONSENSUS_R]), g_context.streaming_type[CONSENSUS_R],
    bdaddr2sstr(&g_context.streaming[CONSENSUS_L]), g_context.streaming_type[CONSENSUS_L]);

    for (uint8_t index = 0; index < BOTH_SIDE_BT_LINK_NUM_MAX; ++index)
    {
        const struct consensus_bt_state_t *link = &g_context.bt_links[index];
        if (bt_is_allzero_bdaddr(link->addr.address) || !link->disconnecting)
        {
            continue;
        }

        LOG_I("target: disconnecting %s", bdaddr2sstr(&g_context.bt_links[index].addr));
    }

    if (count_of_tws_page)
    {
        LOG_I("target: [ %d, %d, %d, %d ] tws", g_context.tws_page_reason_map[0], g_context.tws_page_reason_map[1],
                                                g_context.tws_page_reason_map[2], g_context.tws_page_reason_map[3]);
    }

    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const struct device_target_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        LOG_I("target: [ %d, %d, %d, %d ] %s 0x%x o%d",
        device->page_reason_map[0], device->page_reason_map[1], device->page_reason_map[2], device->page_reason_map[3],
        bdaddr2sstr(&device->addr), device->flags, device->order);
    }
}

static void just_make_bt_link_targets(enum consensus_id_t local_id, struct bt_link_target_t out[BT_LINK_NUM_MAX])
{
    uint8_t candidate_count = 0;
    struct candidate_t candidates[DEVICE_TARGET_CONTEXT_NUM_MAX] = {};
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const auto device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (bt_disconnecting(&device->addr) || !check_flag(device->flags, DEVICE_BT))
        {
            continue;
        }

        candidates[candidate_count].addr = device->addr;
        candidates[candidate_count].priority = get_priority(index, true, &g_context);
        ++candidate_count;
    }
    RUNTIME_ASSERT(candidate_count <= DEVICE_TARGET_CONTEXT_NUM_MAX, "%s %d illegal", __func__, candidate_count);

    std::sort(candidates, candidates + candidate_count,
    [](const struct candidate_t &a, const struct candidate_t &b) -> bool
    {
        return b.priority < a.priority;
    });

    uint8_t count = 0;
    for (uint8_t index = 0; index < candidate_count && count < BT_LINK_NUM_MAX; ++index, ++count)
    {
        struct bt_link_target_t *link = &out[count];
        const struct bdaddr_t *addr = &candidates[index].addr;

        link->addr = *addr;
        link->bt_link_state = TARGET_BT_ACL_ENCRYPTED;

        if (bt_connected(addr, &g_context))
        {
            link->page_executor = PAGE_EXECUTOR_ALREADY_CONNECTED;
        }
        else if (local_id != g_context.master_expected)
        {
            link->page_executor = PAGE_EXECUTOR_PEER;
        }
        else
        {
            uint16_t sum = reason_map_count(addr);
            switch (sum)
            {
            case 0:
                link->page_executor = PAGE_EXECUTOR_EXHAUSTED;
            break;
            case 1:
                link->page_executor = PAGE_EXECUTOR_LOCAL_FINAL;
            break;
            default: // i.e. > 1
                link->page_executor = PAGE_EXECUTOR_LOCAL_CONTINUOUS;
            break;
            }
        }
    }
}

static void just_make_le_link_targets(enum consensus_id_t local_id, struct le_link_target_t out[LE_LINK_NUM_MAX])
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX && count < LE_LINK_NUM_MAX; ++index)
    {
        const struct device_target_context_t *device = &g_context.devices[index];
        struct le_link_target_t *link_target = &out[count];

        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (!check_flag(device->flags, DEVICE_LEA))
        {
            continue;
        }

        link_target->addr = device->addr;

        if (g_context.box_states[local_id] > BOX_IN_CLOSED)
        {
            link_target->le_link_state = TARGET_LE_CONNECTED;
        }

        ++count;
    }
}

static enum page_executor_t just_make_tws_page_executor()
{
    if (tws_synced())
    {
        return PAGE_EXECUTOR_ALREADY_CONNECTED;
    }

    uint16_t sum = tws_reason_map_count();
    switch (sum)
    {
    case 0:
        return PAGE_EXECUTOR_EXHAUSTED;
    break;
    case 1:
        return PAGE_EXECUTOR_LOCAL_FINAL;
    break;
    default: // i.e. > 1
        return PAGE_EXECUTOR_LOCAL_CONTINUOUS;
    break;
    }
}

static enum ui_access_mode_t just_make_effective_access_mode()
{
    bool tws_synced_and_both_box_open = tws_synced() && 0 == count_box_closed();
    if (!tws_synced_and_both_box_open &&
        ACCESS_PAIRING == g_context.access_mode &&
        g_ui_attribute->allow_pairing_mode_only_when_tws_synced_and_both_box_open)
    {
        LOG_I("target: allow_pairing_mode_only_when_tws_synced_and_both_box_open");
        return ACCESS_GENERAL;
    }

    return g_context.access_mode;
}

// shall not modify target_context
void just_make_target(enum consensus_id_t local_id, struct ui_target_t *out_target)
{
    dump_target_context();

    out_target->master_expected = local_id == g_context.master_expected;

    // link related
    out_target->ibrt_required = g_context.box_states[CONSENSUS_R] > BOX_IN_CLOSED &&
                                g_context.box_states[CONSENSUS_L] > BOX_IN_CLOSED &&
                                g_context.unsync_state != TWS_UNSYNC_DECIDED;
    out_target->ibrt_required = out_target->ibrt_required ||
                                TWS_UNSYNC_CHECKING == g_context.unsync_state ||
                                TWS_UNSYNC_DELAYING == g_context.unsync_state;

    if (any_box_open())
    {
        just_make_bt_link_targets(local_id, out_target->bt_links_expected);
        just_make_le_link_targets(local_id, out_target->le_links_expected);
    }
    out_target->tws_page_executor = just_make_tws_page_executor();
    out_target->keep_tws = g_context.unsync_state != TWS_UNSYNC_DECIDED &&
                           g_context.configs[CONFIG_PRODUCT_MODE] == PRODUCT_TWS;

    enum consensus_id_t access_side = g_context.master_expected;
    enum ui_access_mode_t effective_access_mode = just_make_effective_access_mode();

    if (access_side != local_id ||
        !g_context.configs[CONFIG_ACCESSIABLE] ||
        g_context.box_states[local_id] <= BOX_IN_CLOSED)
    {
        out_target->scan_enable = SCAN_DISABLED;
    }
    else
    {
        const enum scan_enable_t map[] =
        {
            [ACCESS_GENERAL] = SCAN_JUST_CONNECTABLE,
            [ACCESS_PAIRING] = SCAN_DISCOVERABLE_CONNECTABLE,
            [ACCESS_RENDEZVOUS] = SCAN_LIMITED,
        };
        out_target->scan_enable = map[effective_access_mode];
    }

    if (g_context.box_states[local_id] <= BOX_IN_CLOSED || !g_context.configs[CONFIG_ACCESSIABLE])
    {
        out_target->adv_type = ADV_DISABLED;
    }
    else
    {
        const enum adv_type_t map[] =
        {
            [ACCESS_GENERAL] = peer_le_connected_but_local_not((enum consensus_id_t)local_id) ?
                               ADV_EAGERLY_CONNECTABLE : ADV_JUST_CONNECTABLE,
            [ACCESS_PAIRING] = ADV_DISCOVERABLE_CONNECTABLE,
            [ACCESS_RENDEZVOUS] = ADV_DISABLED,
        };

        out_target->adv_type = map[effective_access_mode];
    }

    out_target->block_ibrt = count_bt_link() > BT_LINK_NUM_MAX;
    out_target->bt_connected_limited = MIN(g_context.configs[CONFIG_DEVICE_NUM_MAX], g_context.device_num_maxs[DEVICE_BT]);
    out_target->lea_connected_limited = MIN(g_context.configs[CONFIG_DEVICE_NUM_MAX], g_context.device_num_maxs[DEVICE_LEA]);
}

void just_make_summary(enum consensus_id_t local_id, struct ui_summary_t *out_summary)
{
    out_summary->unsync_state = g_context.unsync_state;
    out_summary->access_mode = just_make_effective_access_mode();
    out_summary->master_expected = g_context.master_expected == local_id;

    for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
    {
        if (id == local_id)
        {
            out_summary->local_box_state = g_context.box_states[id];
            out_summary->local_latest_cods = g_context.latest_cods[id];
        }
        else
        {
            out_summary->peer_box_state = g_context.box_states[id];
            out_summary->peer_latest_cods = g_context.latest_cods[id];
        }
    }

    memcpy(out_summary->configs, g_context.configs, sizeof(uint8_t[UI_CONFIG_ID_MAX]));
    memcpy(out_summary->device_num_maxs, g_context.device_num_maxs, sizeof(uint8_t[UI_DEVICE_FLAG_MAX]));

    uint8_t candidate_count = 0;
    struct candidate_t candidates[DEVICE_TARGET_CONTEXT_NUM_MAX] = {};
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const auto device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        candidates[candidate_count].addr = device->addr;
        candidates[candidate_count].priority = get_priority(index, false, &g_context);
        ++candidate_count;
    }

    const struct candidate_t *min = std::min_element(candidates, candidates + candidate_count,
    [](const struct candidate_t &a, const struct candidate_t &b) -> bool
    {
        return a.priority < b.priority;
    });

    out_summary->lowest_priority = min->addr;
}

void switch_consensus_id()
{
    ASSERT(g_context.master_expected < CONSENSUS_ID_MAX, "%s master_expected invalid", __func__);
    g_context.master_expected = CONSENSUS_R == g_context.master_expected ? CONSENSUS_L : CONSENSUS_R;

    std::swap(g_context.box_states[CONSENSUS_R], g_context.box_states[CONSENSUS_L]);
    std::swap(g_context.streaming_type[CONSENSUS_R], g_context.streaming_type[CONSENSUS_L]);
    std::swap(g_context.streaming[CONSENSUS_R], g_context.streaming[CONSENSUS_L]);
    std::swap(g_context.latest_cods[CONSENSUS_R], g_context.latest_cods[CONSENSUS_L]);

    for (uint8_t index = 0; index < BOTH_SIDE_LE_LINK_NUM_MAX; ++index)
    {
        struct consensus_le_state_t *link = &g_context.le_links[index];
        std::swap(link->acl_raw_connected[CONSENSUS_R], link->acl_raw_connected[CONSENSUS_L]);
    }
}

bool consensus_check_flag(const struct bdaddr_t *addr, enum ui_device_flag_t flag)
{
    uint8_t device_index = find_device_by_addr(addr);
    if (DEVICE_TARGET_CONTEXT_NUM_MAX == device_index)
    {
        return false;
    }
    struct device_target_context_t *device = &g_context.devices[device_index];
    return check_flag(device->flags, flag);
}

bool consensus_bt_connected(const struct bdaddr_t *addr)
{
    return bt_connected(addr, &g_context);
}

bool consensus_any_le_connected(const struct bdaddr_t *addr)
{
    return any_le_connected(addr, &g_context);
}

uint8_t consensus_peek_devices(struct bdaddr_t out[BT_LINK_NUM_MAX])
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const auto device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (!device->order)
        {
            continue;
        }

        out[count] = device->addr;
        ++count;
    }

    return count;
}

uint8_t consensus_peek_count_of_devices()
{
    return count_device();
}

uint8_t consensus_peek_count_of_bt_links()
{
    return count_bt_link();
}

static void remove_lowest_priority(uint8_t count, const struct bdaddr_t *reserved_hint, uint8_t reserved_count)
{
    auto exist_in_reserved = [reserved_hint, reserved_count]
    (const struct bdaddr_t *addr) -> bool
    {
        for (uint8_t index = 0; index < reserved_count; ++index)
        {
            if (bdaddrcmp(addr, &reserved_hint[index]))
            {
                return true;
            }
        }
        return false;
    };

    uint8_t candidates_count = 0;
    struct candidate_t candidates[DEVICE_TARGET_CONTEXT_NUM_MAX] = {};
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const auto device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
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
            candidates[candidates_count].priority = get_priority(index, false, &g_context);
        }
        ++candidates_count;
    }

    std::nth_element(candidates, candidates + count, candidates + candidates_count,
    [](const struct candidate_t &a, const struct candidate_t &b) -> bool
    {
        return a.priority < b.priority;
    });

    for (uint8_t index = 0; index < count; ++index)
    {
        remove_device(&candidates[index].addr, 0xff);
    }
}

static void remove_lowest_priority_if_flag(uint8_t count, enum ui_device_flag_t flag)
{
    uint8_t candidates_count = 0;
    struct candidate_t candidates[DEVICE_TARGET_CONTEXT_NUM_MAX] = {};
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const auto device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        if (!check_flag(device->flags, flag))
        {
            continue;
        }

        candidates[candidates_count].addr = device->addr;
        candidates[candidates_count].priority = get_priority(index, false, &g_context);
        ++candidates_count;
    }

    std::nth_element(candidates, candidates + count, candidates + candidates_count,
    [](const struct candidate_t &a, const struct candidate_t &b) -> bool
    {
        return a.priority < b.priority;
    });

    for (uint8_t index = 0; index < count; ++index)
    {
        remove_device(&candidates[index].addr, MAKE_FLAGS(flag));
    }
}

static bool tws_page_required()
{
    bool check_connected = tws_synced() && g_context.unsync_state != TWS_UNSYNC_DECIDED;
    return !check_connected && PRODUCT_TWS == g_context.configs[CONFIG_PRODUCT_MODE];
}

static void clean_tws_page_count()
{
    if (tws_page_required())
    {
        return;
    }

    memset(g_context.tws_page_reason_map, 0, sizeof(g_context.tws_page_reason_map));
}

static bool device_page_required(const struct bdaddr_t *addr)
{
    bool check_connected = bt_connected(addr, &g_context) && !bt_disconnecting(addr);
    if (g_context.access_mode > ACCESS_GENERAL || check_connected)
    {
        return false;
    }

    return consensus_check_flag(addr, DEVICE_BT);
}

static void clean_device_page_count()
{
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        struct device_target_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address) || device_page_required(&device->addr))
        {
            continue;
        }

        memset(device->page_reason_map, 0, sizeof(device->page_reason_map));
    }
}

static void mark_bt_disconnecting()
{
    for (uint8_t index = 0; index < BOTH_SIDE_BT_LINK_NUM_MAX; ++index)
    {
        struct consensus_bt_state_t *link = &g_context.bt_links[index];
        if (bt_is_allzero_bdaddr(link->addr.address))
        {
            continue;
        }

        if (consensus_check_flag(&link->addr, DEVICE_BT))
        {
            continue;
        }

        link->disconnecting = true;
    }
}

void handle_consensus_completed()
{
    mark_bt_disconnecting();

    clean_tws_page_count();
    clean_device_page_count();

    g_context.configs[CONFIG_DEVICE_NUM_MAX] = MIN(DEVICE_TARGET_CONTEXT_NUM_MAX, g_context.configs[CONFIG_DEVICE_NUM_MAX]);
}

static void compensate_page_by_box_state()
{
    uint16_t max_between_BOX_STATE_WITH_ADDRS = 0;
    uint16_t max_between_BOX_STATE = 0;

    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const struct device_target_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        max_between_BOX_STATE_WITH_ADDRS = MAX(max_between_BOX_STATE_WITH_ADDRS,
            device->page_reason_map[PAGE_REASON_BOX_STATE_WITH_ADDRS]);
        max_between_BOX_STATE = MAX(max_between_BOX_STATE,
            device->page_reason_map[PAGE_REASON_BOX_STATE]);
    }

    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        struct device_target_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        device->page_reason_map[PAGE_REASON_BOX_STATE_WITH_ADDRS] = max_between_BOX_STATE_WITH_ADDRS;
        device->page_reason_map[PAGE_REASON_BOX_STATE] = max_between_BOX_STATE;
    }
}

void handle_consensus_TWS_SYNCED(const struct consensus_header_t *consensus)
{
    auto msg = (const struct consensus_tws_synced_packet_t *)consensus;
    g_context = msg->target_context;

    dump_target_context();

    uint8_t indexes[DEVICE_TARGET_CONTEXT_NUM_MAX] = {};
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        indexes[index] = index;
    }

    std::sort(indexes, indexes + DEVICE_TARGET_CONTEXT_NUM_MAX,
    [](const uint8_t &a_index, const uint8_t &b_index) -> bool
    {
        const auto a = &g_context.devices[a_index];
        const auto b = &g_context.devices[b_index];
        return a->order < b->order;
    });

    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        uint8_t device_index = indexes[index];
        const auto device = &g_context.devices[device_index];
        if (!device->order)
        {
            continue;
        }
        touch_order(&device->addr);
    }

    for (uint8_t flag = 0; flag < UI_DEVICE_FLAG_MAX; ++flag)
    {
        uint8_t flag_count = count_device_if_flag((enum ui_device_flag_t)flag);
        if (flag_count > g_context.device_num_maxs[flag])
        {
            remove_lowest_priority_if_flag(flag_count - g_context.device_num_maxs[flag], (enum ui_device_flag_t)flag);
        }
    }

    uint8_t device_count = count_device();
    if (device_count > g_context.configs[CONFIG_DEVICE_NUM_MAX])
    {
        remove_lowest_priority(device_count - g_context.configs[CONFIG_DEVICE_NUM_MAX], NULL, 0);
    }

    compensate_page_by_box_state();
    update_master_expected(g_context.master_expected);
}

#define LL_RESPONSE_TIMEOUT 0x22
void handle_consensus_TWS_UNSYNCED(const struct consensus_header_t *consensus)
{
    auto msg = (const struct consensus_tws_unsynced_packet_t *)consensus;

    auto exist_in_reserved = [msg](const struct bdaddr_t *addr) -> bool
    {
        for (uint8_t index = 0; index < BT_LINK_NUM_MAX; ++index)
        {
            if (bdaddrcmp(addr, &msg->reserved_addrs[index]))
            {
                return true;
            }
        }

        return false;
    };

    g_context.unsync_state = TWS_UNSYNC_STATE_NONE;

    if (g_context.box_states[msg->master_expected] <= BOX_IN_CLOSED)
    {
        memset(g_context.devices, 0, sizeof(g_context.devices));
    }

    for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
    {
        if (msg->master_expected == id)
        {
            continue;
        }

        set_box_state((enum consensus_id_t)id, BOX_UNKNOWN);
        set_streaming_device((enum consensus_id_t)id, STREAM_ANY, NULL);
    }

    for (uint8_t index = 0; index < BOTH_SIDE_BT_LINK_NUM_MAX; ++index)
    {
        const struct bdaddr_t addr = g_context.bt_links[index].addr;
        if (bt_is_allzero_bdaddr(addr.address))
        {
            continue;
        }

        if (!exist_in_reserved(&addr))
        {
            remove_bt_link(&addr);
        }
    }

    for (uint8_t index = 0; index < BOTH_SIDE_LE_LINK_NUM_MAX; ++index)
    {
        const struct bdaddr_t addr = g_context.le_links[index].addr;
        if (bt_is_allzero_bdaddr(addr.address))
        {
            continue;
        }

        for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
        {
            if (msg->master_expected == id)
            {
                continue;
            }

            set_le_link_disconnected((enum consensus_id_t)id, &addr);
        }
    }

    if (REASON_SUPERVISION_TIMEOUT == msg->reason ||
        LL_RESPONSE_TIMEOUT == msg->reason)
    {
        set_tws_page_count(PAGE_REASON_SUPERVISION_TIMEOUT, g_ui_attribute->page_count_when_tws_supervision_timeout);
    }
}

void handle_consensus_CONFIG(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_config_msg_t *)consensus;
    g_context.configs[msg->id] = msg->value;
}

void handle_consensus_DEVICE_NUM_MAX(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_device_num_max_msg_t *)consensus;

    uint8_t count = count_device();
    if (msg->device_num_max < count)
    {
        remove_lowest_priority(count - msg->device_num_max, msg->reserved_addrs, DEVICE_TARGET_CONTEXT_NUM_MAX);
    }

    g_context.configs[CONFIG_DEVICE_NUM_MAX] = msg->device_num_max;
}

void handle_consensus_DEVICE_FLAG_NUM_MAX(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_device_flag_num_max_msg_t *)consensus;

    uint8_t count = count_device_if_flag(msg->flag);
    if (msg->value < count)
    {
        remove_lowest_priority_if_flag(count - msg->value, msg->flag);
    }

    g_context.device_num_maxs[msg->flag] = msg->value;
}

void handle_consensus_BOX_STATE_WITH_ADDRS(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_box_state_with_addrs_msg_t *)consensus;

    for (uint8_t index = 0; index < BT_LINK_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(msg->bt_addrs[index].address))
        {
            continue;
        }

        fill_device(&msg->bt_addrs[index], DEVICE_BT);
    }

    for (uint8_t index = 0; index < LE_LINK_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(msg->le_addrs[index].address))
        {
            continue;
        }

        fill_device(&msg->le_addrs[index], DEVICE_LEA);
    }

    set_box_state(consensus->tws_msg_header.id, msg->box_state);

    if (msg->device_page_count)
    {
        set_all_devices_page_count(PAGE_REASON_BOX_STATE_WITH_ADDRS, msg->device_page_count);
    }

    if (msg->tws_page_count)
    {
        set_tws_page_count(PAGE_REASON_BOX_STATE_WITH_ADDRS, msg->tws_page_count);
    }
}

void handle_consensus_BOX_STATE(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_box_state_msg_t *)consensus;
    set_box_state(consensus->tws_msg_header.id, msg->box_state);

    if (msg->device_page_count)
    {
        set_all_devices_page_count(PAGE_REASON_BOX_STATE, msg->device_page_count);
    }

    if (msg->tws_page_count)
    {
        set_tws_page_count(PAGE_REASON_BOX_STATE, msg->tws_page_count);
    }
}

void handle_consensus_ACCESS_MODE(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_access_mode_msg_t *)consensus;

    if (any_box_open())
    {
        g_context.access_mode = msg->access_mode;
    }

    if (ACCESS_PAIRING == g_context.access_mode &&
        g_ui_attribute->enter_pairing_mode_with_roleswitch)
    {
        update_master_expected(CONSENSUS_R);
    }
}

void handle_consensus_ROLESWITCH(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_roleswitch_msg_t *)consensus;

    if (msg->master_expected)
    {
        update_master_expected(consensus->tws_msg_header.id);
    }
    else
    {
        for (uint8_t id = 0; id < CONSENSUS_ID_MAX; ++id)
        {
            if (consensus->tws_msg_header.id != id)
            {
                update_master_expected((enum consensus_id_t)id);
                break;
            }
        }
    }
}

void handle_consensus_TOUCH_DEVICE(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_with_addr_msg_t *)consensus;
    touch_order(&msg->addr);
}

void handle_consensus_PREFER_DEVICE(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_with_addr_msg_t *)consensus;
    g_context.preferred = msg->addr;
}

void handle_consensus_ADD_DEVICE_SOFT(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_add_device_msg_t *)consensus;
    add_device(&msg->addr, msg->flag, false, NULL, NULL);

    if (msg->page_count)
    {
        set_device_page_count(&msg->addr, msg->reason, msg->page_count);
    }
}

void handle_consensus_ADD_DEVICE_HARD(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_add_device_msg_t *)consensus;
    add_device(&msg->addr, msg->flag, true, NULL, NULL);

    if (msg->page_count)
    {
        set_device_page_count(&msg->addr, msg->reason, msg->page_count);
    }
}

void handle_consensus_REMOVE_DEVICE(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_device_flags_msg_t *)consensus;
    remove_multiple_device(msg->addrs, DEVICE_TARGET_CONTEXT_NUM_MAX, msg->flags);
}

void handle_consensus_REMOVE_ALL_DEVICE(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_device_flags_msg_t *)consensus;
    auto exist_in_reserved = [msg](const struct bdaddr_t *addr) -> bool
    {
        for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
        {
            if (bdaddrcmp(addr, &msg->addrs[index]))
            {
                return true;
            }
        }

        return false;
    };

    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const struct bdaddr_t *addr = &g_context.devices[index].addr;

        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        if (exist_in_reserved(addr))
        {
            continue;
        }

        remove_device(addr, msg->flags);
    }
}

void handle_consensus_REMOVE_TWS(const struct consensus_header_t *consensus)
{
    if (tws_synced())
    {
        g_context.unsync_state = TWS_UNSYNC_DECIDED;
        update_master_expected(g_context.master_expected);
    }
}

void handle_consensus_PAGE_ALL(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_page_count_msg_t *)consensus;
    set_all_devices_page_count(msg->reason, msg->count);
}

void handle_consensus_PAGE_TWS(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_page_count_msg_t *)consensus;
    set_tws_page_count(msg->reason, msg->count);
}

void handle_consensus_CLEAR_ALL_DEVICE_PAGE(const struct consensus_header_t *consensus)
{
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        struct device_target_context_t *device = &g_context.devices[index];
        if (bt_is_allzero_bdaddr(device->addr.address))
        {
            continue;
        }

        memset(device->page_reason_map, 0, sizeof(device->page_reason_map));
    }
}

void handle_consensus_CLEAR_TWS_PAGE(const struct consensus_header_t *consensus)
{
    memset(g_context.tws_page_reason_map, 0, sizeof(g_context.tws_page_reason_map));
}

void handle_consensus_REMOVE_BOND(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_with_addrs_msg_t *)consensus;
    remove_multiple_device(msg->addrs, DEVICE_TARGET_CONTEXT_NUM_MAX, 0xff);
}

void handle_consensus_STREAMING_DEVICE(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_streaming_msg_t *)consensus;
    enum consensus_id_t id = consensus->tws_msg_header.id;

    set_streaming_device(id, msg->type, &msg->addr);
}

void handle_consensus_TWS_UNSYNC_TIMEOUT(const struct consensus_header_t *consensus)
{
    if (g_context.unsync_state != TWS_UNSYNC_STATE_NONE)
    {
        g_context.unsync_state = TWS_UNSYNC_DECIDED;
        update_master_expected(g_context.master_expected);
    }
}

void handle_consensus_TWS_UNSYNC_CHECKING_TIMEOUT(const struct consensus_header_t *consensus)
{
    if (g_context.unsync_state != TWS_UNSYNC_CHECKING)
    {
        return;
    }

    g_context.unsync_state = TWS_UNSYNC_STATE_NONE;

    if (g_ui_attribute->no_delay_remove_tws_when_single_closed || !g_ui_attribute->delay_remove_tws_when_box_closed)
    {
        update_master_expected(g_context.master_expected);
        g_context.unsync_state = TWS_UNSYNC_DECIDED;
    }
    else
    {
        update_master_expected(g_context.master_expected);
        g_context.unsync_state = TWS_UNSYNC_DELAYING;
    }
}

void handle_consensus_TWS_UNSYNC_DELAYING_TIMEOUT(const struct consensus_header_t *consensus)
{
    if (g_context.unsync_state != TWS_UNSYNC_DELAYING)
    {
        return;
    }

    g_context.unsync_state = TWS_UNSYNC_DECIDED;
    update_master_expected(g_context.master_expected);
}

void handle_consensus_BT_ACL_RAW_CONNECTED(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_with_addr_msg_t *)consensus;
    bool any_connected_before = any_connected(&msg->addr, &g_context);

    add_bt_link(&msg->addr);
    if (!any_connected_before)
    {
        touch_order(&msg->addr);
    }
}

static bool connected_order_any_exist()
{
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const struct device_target_context_t *device = &g_context.devices[index];
        if (device->order)
        {
            return true;
        }
    }

    return false;
}

static void check_reconnect_fail()
{
    if (!g_ui_attribute->enter_pairing_mode_when_reconnect_fail)
    {
        return;
    }

    if (!any_box_open())
    {
        return;
    }

    if (connected_order_any_exist())
    {
        return;
    }

    if (reason_map_any_exist())
    {
        return;
    }

    g_context.access_mode = MAX(ACCESS_PAIRING, g_context.access_mode);
}

void handle_consensus_BT_ACL_AUTH(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_bt_acl_auth_msg_t *)consensus;
    if (!msg->reason) // success
    {
        g_context.access_mode = MIN(ACCESS_GENERAL, g_context.access_mode);
    }
    else
    {
        remove_device(&msg->addr, 0xff);

        if (msg->initiator)
        {
            check_reconnect_fail();
        }
    }
}

static void check_all_disconnected_and_supervision_timeout()
{
    if (!g_ui_attribute->enter_pairing_mode_when_all_disconnected)
    {
        return;
    }

    if (!any_box_open())
    {
        return;
    }

    if (reason_map_exist(PAGE_REASON_SUPERVISION_TIMEOUT))
    {
        return;
    }

    if (0 == count_bt_link() && 0 == count_le_link())
    {
        g_context.access_mode = MAX(ACCESS_PAIRING, g_context.access_mode);
    }
}

void handle_consensus_BT_ACL_DISCONNECTED(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_with_addr_and_reason_msg_t *)consensus;
    remove_bt_link(&msg->addr);

    if (REASON_SUPERVISION_TIMEOUT == msg->reason)
    {
        set_device_page_count(&msg->addr, PAGE_REASON_SUPERVISION_TIMEOUT, g_ui_attribute->page_count_when_device_supervision_timeout);
    }

    check_all_disconnected_and_supervision_timeout();
}

void handle_consensus_DEVICE_PAGE_TIMEOUT(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_with_addr_msg_t *)consensus;

    uint8_t device_index = find_device_by_addr(&msg->addr);
    if (DEVICE_TARGET_CONTEXT_NUM_MAX == device_index)
    {
        return;
    }
    struct device_target_context_t *device = &g_context.devices[device_index];

    for (uint8_t reason = 0; reason < PAGE_REASON_NUM_MAX; ++reason)
    {
        if (device->page_reason_map[reason])
        {
            --device->page_reason_map[reason];
            break;
        }
    }

    check_reconnect_fail();
}

void handle_consensus_TWS_PAGE_TIMEOUT(const struct consensus_header_t *consensus)
{
    for (uint8_t reason = 0; reason < PAGE_REASON_NUM_MAX; ++reason)
    {
        if (g_context.tws_page_reason_map[reason])
        {
            --g_context.tws_page_reason_map[reason];
            break;
        }
    }
}

void handle_consensus_LE_ACL_CONNECTED(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_lea_incoming_msg_t *)consensus;

    g_context.access_mode = MIN(ACCESS_GENERAL, g_context.access_mode);

    if (msg->accept)
    {
        add_device(&msg->addr, DEVICE_LEA, true, &msg->preempt_hint, &msg->reserve_hint);
    }
    else
    {
        remove_device(&msg->addr, MAKE_FLAGS(DEVICE_LEA));
    }

    bool any_connected_before = any_connected(&msg->addr, &g_context);
    set_le_link_connected(consensus->tws_msg_header.id, &msg->addr);
    if (!any_connected_before)
    {
        touch_order(&msg->addr);
    }
}

void handle_consensus_LE_ACL_DISCONNECTED(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_with_addr_and_reason_msg_t *)consensus;

    set_le_link_disconnected(consensus->tws_msg_header.id, &msg->addr);
    check_all_disconnected_and_supervision_timeout();
}

void handle_consensus_BT_INCOMING(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_bt_incoming_msg_t *)consensus;

    if (msg->accept)
    {
        add_device(&msg->addr, DEVICE_BT, true, &msg->preempt_hint, &msg->reserve_hint);
    }
    else
    {
        remove_device(&msg->addr, MAKE_FLAGS(DEVICE_BT));
    }

    struct cod_pair_t *cod_pair = &g_context.latest_cods[consensus->tws_msg_header.id];
    cod_pair->addr = msg->addr;
    memcpy(cod_pair->cod, msg->cod, sizeof(uint8_t[3]));
}
