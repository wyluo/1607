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

#include "le_apply.h"

#include "lea_advertiser.h"

#if BLE_AUDIO_ENABLED

#include "ble_audio_core_api.h"

#define LE_LINK_STATUS_QUO_NUM_MAX (LE_LINK_NUM_MAX * CONSENSUS_ID_MAX)

struct link_status_quo_t
{
    struct bdaddr_t addr;
    uint8_t transaction_waiting;
};

struct context_t
{
    uint8_t transaction_id;

    struct link_status_quo_t links[LE_LINK_STATUS_QUO_NUM_MAX];
};

static struct ui_target_t g_target;
static struct context_t g_context;

void le_apply_init()
{
    lea_advertiser_init();
    g_context.transaction_id = 0xff;
}

static uint8_t find_target_by_addr(const struct bdaddr_t *addr)
{
    uint8_t index = 0;
    for (; index < LE_LINK_NUM_MAX; ++index)
    {
        if (bdaddrcmp(&g_target.le_links_expected[index].addr, addr))
        {
            break;
        }
    }
    return index;
}

static uint8_t find_link_status_quo_by_addr(const struct bdaddr_t *addr)
{
    uint8_t index = 0;
    for (; index < LE_LINK_STATUS_QUO_NUM_MAX; ++index)
    {
        if (bdaddrcmp(&g_context.links[index].addr, addr))
        {
            break;
        }
    }
    return index;
}

static uint8_t find_unused_link_status_quo()
{
    uint8_t index = 0;

    for (; index < LE_LINK_STATUS_QUO_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(g_context.links[index].addr.address))
        {
            break;
        }
    }

    ASSERT(index < LE_LINK_STATUS_QUO_NUM_MAX, "%s overflow", __func__);

    return index;
}

static uint8_t count_link_status_quo()
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < LE_LINK_STATUS_QUO_NUM_MAX; ++index)
    {
        if (!bt_is_allzero_bdaddr(g_context.links[index].addr.address))
        {
            ++count;
        }
    }
    return count;
}

static void update_adv_policy()
{
    struct lea_advertiser_policy_t policy =
    {
        .lea_connected_limited = g_target.lea_connected_limited,
        .type = g_target.adv_type,
    };

    uint8_t connected_count = count_link_status_quo();
    bool discoverable = g_target.adv_type == ADV_DISCOVERABLE_CONNECTABLE;
    if (connected_count < LE_LINK_NUM_MAX && !discoverable)
    {
        uint8_t count = 0;
        for (uint8_t index = 0; index < LE_LINK_NUM_MAX && count < ADV_ENTRY_NUM_MAX; ++index)
        {
            const struct le_link_target_t *link_target = &g_target.le_links_expected[index];
            const struct bdaddr_t *addr = &link_target->addr;

            if (bt_is_allzero_bdaddr(addr->address))
            {
                continue;
            }

            if (link_target->le_link_state < TARGET_LE_CONNECTED)
            {
                continue;
            }

            // target - status_quo
            // if (find_link_status_quo_by_addr(addr) == LE_LINK_STATUS_QUO_NUM_MAX)
            {
                policy.addrs[count] = *addr;
                ++count;
            }
        }
    }
    else
    {
        LOG_I("apply: adv pending bacause of %d %d", connected_count, discoverable);
    }

    lea_advertiser_set_policy(&policy);
}

void le_apply_set_target(const struct ui_target_t *target, uint8_t transaction_id)
{
    g_target = *target;

    if (transaction_id != 0xff)
    {
        g_context.transaction_id = transaction_id;
        // next_transaction_id(&g_context.transaction_id);
        // ASSERT(g_context.transaction_id == transaction_id, "%s transaction_id mismatch %d %d", __func__, g_context.transaction_id, transaction_id);

        for (uint8_t index = 0; index < LE_LINK_STATUS_QUO_NUM_MAX; ++index)
        {
            if (g_context.links[index].transaction_waiting == g_context.transaction_id)
            {
                g_context.links[index].transaction_waiting = 0xff;
            }
        }
    }

    update_adv_policy();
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

    ble_audio_mobile_req_disconnect((ble_bdaddr_t *)addr);
}

static void apply()
{
    for (uint8_t index = 0; index < LE_LINK_STATUS_QUO_NUM_MAX; ++index)
    {
        const struct bdaddr_t *addr = &g_context.links[index].addr;

        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        uint8_t target = find_target_by_addr(addr);

        if (LE_LINK_NUM_MAX == target)
        {
            link_should_disconnected(index);
        }
        else // target < LE_LINK_NUM_MAX
        {
            switch (g_target.le_links_expected[target].le_link_state)
            {
            case TARGET_LE_LINK_STATE_NONE:
            break;
            case TARGET_LE_DISCONNECTED:
                link_should_disconnected(index);
            break;
            case TARGET_LE_CONNECTED:
                // adv
            break;
            }
        }
    }
}

static void handle_le_acl_connected(const struct bdaddr_t *addr)
{
    uint8_t existing = find_link_status_quo_by_addr(addr);
    ASSERT(LE_LINK_STATUS_QUO_NUM_MAX == existing, "%s if disconnected, link_status_quo shall be removed", __func__);

    uint8_t selected = find_unused_link_status_quo();
    memcpy(g_context.links[selected].addr.address, addr->address, sizeof(struct bdaddr_t));
}

static void handle_le_acl_disconnected(const struct bdaddr_t *addr)
{
    uint8_t existing = find_link_status_quo_by_addr(addr);
    ASSERT(existing < LE_LINK_STATUS_QUO_NUM_MAX, "%s link_status_quo shall be added when connected", __func__);

    memset(&g_context.links[existing], 0, sizeof(g_context.links[existing]));
}

void le_apply_run()
{
    apply();
    lea_advertiser_run();
}

void le_apply_set_transaction_waiting(const struct bdaddr_t *addr, uint8_t transaction_id)
{
    uint8_t selected = find_link_status_quo_by_addr(addr);
    if (selected < LE_LINK_STATUS_QUO_NUM_MAX)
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

void ui_event_le_acl_connected(const struct bdaddr_t *addr)
{
    handle_le_acl_connected(addr);
}

void ui_event_le_acl_disconnected(const struct bdaddr_t *addr)
{
    handle_le_acl_disconnected(addr);
}

void le_apply_set_adv(const struct bdaddr_t *addr, uint16_t duration, uint8_t reason)
{
    lea_advertiser_set_duration(addr, duration, reason);
}

void le_apply_set_all_adv(uint8_t duration, uint8_t reason)
{
    lea_advertiser_set_all_duration(duration, reason);
}

void le_apply_compensate_all_adv_by_box_state()
{
    lea_advertiser_compensate_all_duration_by_box_state();
}

void le_apply_set_preempt(bool value)
{
    lea_advertiser_set_preempt(value);
}

#else // BLE_AUDIO_ENABLED

void le_apply_init()
{
    // pass
}

void le_apply_set_target(const struct ui_target_t *target, uint8_t transaction_id)
{
    // pass
}

void le_apply_run()
{
    // pass
}

void le_apply_set_transaction_waiting(const struct bdaddr_t *addr, uint8_t transaction_id)
{
    // pass
}

void ui_event_le_acl_connected(const struct bdaddr_t *addr)
{
    // pass
}

void ui_event_le_acl_disconnected(const struct bdaddr_t *addr)
{
    // pass
}

void le_apply_set_adv(const struct bdaddr_t *addr, uint16_t duration, uint8_t reason)
{
    // pass
}

void le_apply_set_all_adv(uint8_t duration, uint8_t reason)
{
    // pass
}

void le_apply_compensate_all_adv_by_box_state()
{
    // pass
}

void le_apply_set_preempt(bool value)
{
    // pass
}

#endif // BLE_AUDIO_ENABLED
