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

#include "lea_advertiser.h"

#if BLE_AUDIO_ENABLED

#include <limits.h>
#include <algorithm>

#include "nvrecord_ble.h"
#include "bluetooth_nv_mgr.h"
#include "bt_service_thread.h"

#include "lea_adv_api.h"
#include "bt_svc_lea_uc_server_api.h"

struct lea_advertiser_snapshot_t
{
    enum adv_type_t type;
    struct bdaddr_t addrs[ADV_ENTRY_NUM_MAX];
};

struct lea_advertiser_entry_t
{
    struct bdaddr_t addr;
    uint32_t reason_map[PAGE_REASON_NUM_MAX];
};

struct context_t
{
    osTimerId_t timer;

    struct lea_advertiser_policy_t pattern;
    struct lea_advertiser_snapshot_t status_quo;

    struct lea_advertiser_entry_t entries[ADV_ENTRY_NUM_MAX];

    bool preempt;
};

static struct context_t g_context;

static void return2idle(const struct lea_advertiser_snapshot_t *status_quo)
{
    uint8_t count = std::count_if(status_quo->addrs, status_quo->addrs + ADV_ENTRY_NUM_MAX,
    [](const struct bdaddr_t &addr) -> bool { return !bt_is_allzero_bdaddr(addr.address); } );

    switch (status_quo->type)
    {
    case ADV_DISABLED:
        if (count)
        {
            lea_adv_api_stop_reconnect();
        }
        else
        {
            lea_adv_api_enter_conenctable(true, 0);
        }
    break;
    case ADV_JUST_CONNECTABLE:
    case ADV_EAGERLY_CONNECTABLE:
        if (count)
        {
            lea_adv_api_stop_reconnect();
        }
        // else already idle
    break;
    case ADV_DISCOVERABLE_CONNECTABLE:
        lea_adv_api_enter_pairing(false);
    break;
    }
}

#define DESIRE_INTERVAL 30
static void act_on_idle(const struct lea_advertiser_snapshot_t *expected)
{
    uint8_t count = std::count_if(expected->addrs, expected->addrs + ADV_ENTRY_NUM_MAX,
    [](const struct bdaddr_t &addr) -> bool { return !bt_is_allzero_bdaddr(addr.address); } );

    switch (expected->type)
    {
    case ADV_DISABLED:
        if (count)
        {
            lea_adv_api_start_reconnect(expected->addrs, count);
        }
        else
        {
            lea_adv_api_enter_conenctable(false, 0);
        }
    break;
    case ADV_JUST_CONNECTABLE:
        if (count)
        {
            lea_adv_api_start_mix_reconnect(expected->addrs, count);
        }
        else
        {
            lea_adv_api_enter_conenctable(true, 0);
        }
    break;
    case ADV_EAGERLY_CONNECTABLE:
        if (count)
        {
            lea_adv_api_start_mix_reconnect(expected->addrs, count);
        }
        else
        {
            lea_adv_api_enter_conenctable(true, DESIRE_INTERVAL);
        }
    break;
    case ADV_DISCOVERABLE_CONNECTABLE:
        lea_adv_api_enter_pairing(true);
    break;
    }
}

#define NVREC_BLE_NUM_MAX 5

static void refresh_bonded()
{
    return2idle(&g_context.status_quo);

    uint8_t le_count = 0;
    struct bdaddr_t le_addrs[NVREC_BLE_NUM_MAX] = {};

    BleDevicePairingInfo record;
    uint8_t le_records_num = nv_record_get_paired_ble_dev_info_list_num();
    for (uint8_t index = 0; index < le_records_num ; ++index)
    {
        memset(&record, 0, sizeof(record));
        if (!nv_record_get_ble_pairing_info_through_list_index(index, &record))
        {
            break;
        }

        memcpy(&le_addrs[le_count], record.peer_addr.addr, sizeof(struct bdaddr_t));
        ++le_count;
    }
    lea_adv_api_bonded_update(le_addrs, le_count);

    act_on_idle(&g_context.status_quo);
}

static void timeout(void *argument)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        LOG_I("adv: timeout");

        lea_advertiser_run();
    }, NULL, 0);
}

void lea_advertiser_init()
{
    g_context.timer = osTimerNew(timeout, osTimerOnce, NULL, NULL);
    g_context.preempt = true;

    static bluetooth_nv_mgr_del_cb_t nv_callback =
    {
        .nv_mgr_add_ble_record = [](const uint8_t *addr) -> void { refresh_bonded(); },
        .nv_mgr_del_ble_record = [](const uint8_t *addr) -> void { refresh_bonded(); },
    };
    bluetooth_nv_mgr_register_callback(&nv_callback);

    lea_adv_api_enter_conenctable(false, 0);

    refresh_bonded();
}

static uint8_t find_entry_by_addr(const struct bdaddr_t *addr)
{
    uint8_t index = 0;
    for (; index < ADV_ENTRY_NUM_MAX; ++index)
    {
        if (bdaddrcmp(addr, &g_context.entries[index].addr))
        {
            break;
        }
    }
    return index;
}

static uint32_t reason_map_exist(const uint32_t reason_map[PAGE_REASON_NUM_MAX], uint32_t now)
{
    uint32_t ret = UINT32_MAX;
    for (uint8_t index = 0; index < PAGE_REASON_NUM_MAX; ++index)
    {
        if (reason_map[index] <= now)
        {
            continue;
        }

        ret = MIN(ret, reason_map[index]);
    }

    if (ret < UINT32_MAX)
    {
        return ret;
    }

    return 0;
}

static bool exist_in_pattern(const struct bdaddr_t *addr)
{
    for (uint8_t index = 0; index < ADV_ENTRY_NUM_MAX; ++index)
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
    for (uint8_t index = 0; index < ADV_ENTRY_NUM_MAX; ++index)
    {
        const struct bdaddr_t *addr = &g_context.entries[index].addr;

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
    for (uint8_t pattern_index = 0; pattern_index < ADV_ENTRY_NUM_MAX; ++pattern_index)
    {
        const struct bdaddr_t *addr = &g_context.pattern.addrs[pattern_index];

        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        uint8_t index = 0;
        uint8_t unused = ADV_ENTRY_NUM_MAX;
        for (; index < ADV_ENTRY_NUM_MAX; ++index)
        {
            struct lea_advertiser_entry_t *entry = &g_context.entries[index];
            if (bt_is_allzero_bdaddr(entry->addr.address))
            {
                if (ADV_ENTRY_NUM_MAX == unused)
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

        if (ADV_ENTRY_NUM_MAX == index)
        {
            ASSERT(unused < ADV_ENTRY_NUM_MAX, "%s overflow", __func__);
            struct lea_advertiser_entry_t *entry = &g_context.entries[unused];
            entry->addr = *addr;
        }
    }
}

void lea_advertiser_set_policy(const struct lea_advertiser_policy_t *policy)
{
    g_context.pattern = *policy;

    clean_entries();
    fill_entries();
}

void lea_advertiser_set_duration(const struct bdaddr_t *addr, uint16_t duration, uint8_t reason)
{
    if (bt_is_allzero_bdaddr(addr->address))
    {
        return;
    }

    uint8_t entry = find_entry_by_addr(addr);
    if (entry < ADV_ENTRY_NUM_MAX)
    {
        uint32_t now = hal_sys_timer_get();
        g_context.entries[entry].reason_map[reason] = now + MS_TO_TICKS(duration * 1000);
    }
}

void lea_advertiser_set_all_duration(uint16_t duration, uint8_t reason)
{
    uint32_t now = hal_sys_timer_get();
    for (uint8_t index = 0; index < ADV_ENTRY_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(g_context.entries[index].addr.address))
        {
            continue;
        }

        g_context.entries[index].reason_map[reason] = now + MS_TO_TICKS(duration * 1000);
    }
}

static uint32_t pattern2expected(uint32_t now, struct lea_advertiser_snapshot_t *expected)
{
    expected->type = g_context.pattern.type;

    if (ADV_DISCOVERABLE_CONNECTABLE == expected->type)
    {
        return 0;
    }

    uint8_t count = 0;
    uint32_t checkpoint = UINT32_MAX;
    for (uint8_t index = 0; index < ADV_ENTRY_NUM_MAX; ++index)
    {
        const struct lea_advertiser_entry_t *entry = &g_context.entries[index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }

        uint32_t latest = reason_map_exist(entry->reason_map, now);
        if (!latest)
        {
            continue;
        }
        checkpoint = MIN(checkpoint, latest);

        expected->addrs[count] = entry->addr;
        ++count;
    }
    RUNTIME_ASSERT(count <= ADV_ENTRY_NUM_MAX, "%s %d illegal", __func__, count);

    std::sort(expected->addrs, expected->addrs + count,
    [](const struct bdaddr_t &a, const struct bdaddr_t &b) -> bool
    {
        return memcmp(a.address, b.address, BTIF_BD_ADDR_SIZE) > 0;
    });

    if (count && ADV_EAGERLY_CONNECTABLE == expected->type)
    {
        expected->type = ADV_JUST_CONNECTABLE;
    }

    if (!g_context.preempt &&
    bt_svc_lea_uc_server_count_mobile_acl_connection() >= g_context.pattern.lea_connected_limited)
    {
        expected->type = ADV_DISABLED;
    }

    if (checkpoint < UINT32_MAX)
    {
        return checkpoint;
    }
    return 0;
}

static void clear_if_not_required()
{
    for (uint8_t index = 0; index < ADV_ENTRY_NUM_MAX; ++index)
    {
        struct lea_advertiser_entry_t *entry = &g_context.entries[index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }

        ble_bdaddr_t ble_addr = { .addr_type = BT_ADDR_TYPE_PUBLIC };
        memcpy(ble_addr.addr, entry->addr.address, BTIF_BD_ADDR_SIZE);
        if (bt_svc_lea_uc_server_is_mobile_link_connected(&ble_addr))
        {
            memset(entry->reason_map, 0, sizeof(entry->reason_map));
        }
    }
}

static void dump(uint32_t checkpoint)
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < ADV_ENTRY_NUM_MAX; ++index)
    {
        const struct lea_advertiser_entry_t *entry = &g_context.entries[index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }
        ++count;

        LOG_I("adv: %s [ %d, %d, %d, %d ]", bdaddr2sstr(&entry->addr),
            TICKS_TO_MS(entry->reason_map[0]), TICKS_TO_MS(entry->reason_map[1]),
            TICKS_TO_MS(entry->reason_map[2]), TICKS_TO_MS(entry->reason_map[3]));
    }

    LOG_I("adv: %d pattern %d checkpoint %d", g_context.pattern.type, count, TICKS_TO_MS(checkpoint));
}

void lea_advertiser_run()
{
    if (!g_ui_attribute->adv_module)
    {
        return;
    }
    clear_if_not_required();

    uint32_t now = hal_sys_timer_get();

    struct lea_advertiser_snapshot_t expected = {};
    uint32_t checkpoint = pattern2expected(now, &expected);

    dump(checkpoint);

    osTimerStop(g_context.timer);
    if (checkpoint > now)
    {
        osTimerStart(g_context.timer, TICKS_TO_MS(checkpoint - now));
    }

    if (memcmp(&expected, &g_context.status_quo, sizeof(struct lea_advertiser_snapshot_t)) == 0)
    {
        LOG_I("adv: %s reached", __func__);
        return;
    }

    return2idle(&g_context.status_quo);
    act_on_idle(&expected);

    g_context.status_quo = expected;
}

void lea_advertiser_compensate_all_duration_by_box_state()
{
    uint32_t max_between_BOX_STATE_WITH_ADDRS = 0;
    uint32_t max_between_BOX_STATE = 0;

    for (uint8_t index = 0; index < ADV_ENTRY_NUM_MAX; ++index)
    {
        const struct bdaddr_t *addr = &g_context.entries[index].addr;
        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        max_between_BOX_STATE_WITH_ADDRS = MAX(max_between_BOX_STATE_WITH_ADDRS,
            g_context.entries[index].reason_map[PAGE_REASON_BOX_STATE_WITH_ADDRS]);

        max_between_BOX_STATE = MAX(max_between_BOX_STATE,
            g_context.entries[index].reason_map[PAGE_REASON_BOX_STATE]);
    }

    for (uint8_t index = 0; index < ADV_ENTRY_NUM_MAX; ++index)
    {
        const struct bdaddr_t *addr = &g_context.entries[index].addr;
        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        g_context.entries[index].reason_map[PAGE_REASON_BOX_STATE_WITH_ADDRS] = max_between_BOX_STATE_WITH_ADDRS;
        g_context.entries[index].reason_map[PAGE_REASON_BOX_STATE] = max_between_BOX_STATE;
    }
}

void lea_advertiser_set_preempt(bool value)
{
    g_context.preempt = value;
    lea_advertiser_run();
}

#endif // BLE_AUDIO_ENABLED
