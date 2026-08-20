#include "bta_normal_ux_api.h"
#include "bta_tws_ux_api.h"

#include "bta_normal_device.h"
#include "bta_normal_page_and_scan.h"
#include "bta_normal_lea_advertiser.h"

#include <algorithm>
#include "bthost_logger.h"
#include "bluetooth_nv_mgr.h"

#include "bluetooth_bt_api.h"
#include "nvrecord_bt.h"
#include "nvrecord_ble.h"
#include "nvrecord_env.h"
#include "nvrecord_extension.h"
#include "bt_drv_reg_op.h"

#include "btm_i.h"
#include "app_bt.h"
#include "bts_bt_api.h"
#include "bts_hfp_api.h"
#include "bts_a2dp_api.h"
#include "audio_policy.h"
#include "btapp.h"

#include "app_ble.h"
#include "bts_ble_api.h"
#include "bts_lea_api.h"

#if BLE_AUDIO_ENABLED
#include "aob_stream_handler.h"
#endif

#include "bts_am_api.h"
#define PAGE_REASON_CONNECTION_TIMEOUT 1
#define PAGE_REASON_OPEN 2
#define PAGE_REASON_CONNECT_ALL 3

#define PAGE_TIMEOUT 0x04
#define CONNECTION_TIMEOUT 0x08
#define REMOTE_USER_TERMINATED_CONNECTION 0x13

typedef struct
{
    uint8_t multipoint_mode : 4;
    uint8_t leaudio_mode : 4;
} nv_conn_mode_t;

typedef struct
{
    bt_bdaddr_t addr;
    bool page;
    bool lea;
    uint8_t disconnected_order;
} reconnect_entry_t;

typedef struct
{
    bool afh_assess;
    uint8_t bis_count;

    bool accessible;
    bool pairing_mode;
    uint16_t pairing_conhdl;

    // valid range [0, device_get_device_num_max())
    reconnect_entry_t reconnects[DEVICE_NUM_MAX];

    bool open;
    bool lea_advertiser;
    bool br_edr_supported;

    bool preempt;
    bool preempt_when_hfp_streaming;
    bool preempt_when_a2dp_streaming;
} context_t;

static context_t g_context;
static bta_ux_attributes_t g_attributes;
static bta_security_check_override_callbacks_t g_security_check_override_callbacks[BTA_UX_USER_MAX];

void bta_register_security_check_override_callback(bta_ux_user_t user, const bta_security_check_override_callbacks_t *callbacks)
{
    g_security_check_override_callbacks[user] = *callbacks;
}

static uint8_t find_reconnect_entry_by_addr(const bt_bdaddr_t *addr)
{
    uint8_t index = 0;
    for (; index < DEVICE_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(g_context.reconnects[index].addr.address))
        {
            continue;
        }

        if (bdaddrcmp(addr, &g_context.reconnects[index].addr))
        {
            break;
        }
    }
    return index;
}

static bool bt_preempt_allowed()
{
    bool reached = device_check_bt_device_num_max_reached();
    if (reached && !g_context.preempt)
    {
        return false;
    }

    if (reached && !g_context.preempt_when_hfp_streaming && bts_am_count_connected_sco())
    {
        return false;
    }

    if (reached && !g_context.preempt_when_a2dp_streaming && bts_am_count_streaming_a2dp())
    {
        return false;
    }

    return true;
}

static uint8_t reconnects_get_priority(const bt_bdaddr_t *addr, uint8_t disconnected_order)
{
    uint8_t priority = device_get_priority(addr);
    if (priority)
    {
        return priority;
    }

    return disconnected_order;
}

static void update_policy_of_page_and_scan()
{
    page_and_scan_policy_t policy = {};
    bool enable = g_context.open && g_context.br_edr_supported;

    LOG_I("normal_ui: bt_enable %d accessible %d preempt %d-%d-%d", enable, g_context.accessible,
    g_context.preempt, g_context.preempt_when_hfp_streaming, g_context.preempt_when_a2dp_streaming);

    if (enable && g_context.accessible && bt_preempt_allowed())
    {
        policy.scan_enable = g_context.pairing_mode ? SCAN_DISCOVERABLE_CONNECTABLE : SCAN_CONNECTABLE_ONLY;
    }
    else
    {
        policy.scan_enable = SCAN_DISABLED;
    }

    if (enable && !g_context.pairing_mode)
    {
        uint8_t indexes[DEVICE_NUM_MAX] = {};
        for (uint8_t index = 0; index < DEVICE_NUM_MAX; ++index)
        {
            indexes[index] = index;
        }

        std::sort(indexes, indexes + DEVICE_NUM_MAX, [](const uint8_t &a_index, const uint8_t &b_index) -> bool
        {
            const reconnect_entry_t *a = &g_context.reconnects[a_index];
            const reconnect_entry_t *b = &g_context.reconnects[b_index];
            return reconnects_get_priority(&b->addr, b->disconnected_order) < reconnects_get_priority(&a->addr, a->disconnected_order);
        });

        uint8_t count = 0;
        for (uint8_t index = 0; index < DEVICE_NUM_MAX && count < PAGE_ENTRY_NUM_MAX; ++index)
        {
            uint8_t entry_index = indexes[index];
            const reconnect_entry_t *entry = &g_context.reconnects[entry_index];
            if (entry->page)
            {
                policy.addrs[count] = entry->addr;
                ++count;
            }
        }
    }

    page_and_scan_set_policy(&policy);
}

static void update_policy_of_lea_advertiser()
{
    lea_advertiser_policy_t policy = {};
    bool enable = g_context.open && g_context.lea_advertiser;
    policy.br_edr_supported = g_context.br_edr_supported;

    if (enable)
    {
        if (g_context.pairing_mode)
        {
            policy.type = LEA_ADVERTISER_DISCOVERABLE_CONNECTABLE;
        }
        else
        {
            policy.type = LEA_ADVERTISER_CONNECTABLE_ONLY;
        }
    }
    else
    {
        policy.type = LEA_ADVERTISER_DISABLED;
    }

    if (enable && !g_context.pairing_mode)
    {
        uint8_t count= 0;
        for (uint8_t index = 0; index < DEVICE_NUM_MAX && count < ADV_ENTRY_NUM_MAX; ++index)
        {
            const reconnect_entry_t *entry = &g_context.reconnects[index];
            if (entry->lea)
            {
                policy.addrs[count] = entry->addr;
                ++count;
            }
        }
    }

    lea_advertiser_set_policy(&policy);
}

static void reconnects_touch_order(const bt_bdaddr_t *addr)
{
    constexpr uint8_t LOWER_BOUND = 1;
    constexpr uint8_t UPPER_BOUND = DEVICE_NUM_MAX;

    uint8_t entry_index = find_reconnect_entry_by_addr(addr);
    if (DEVICE_NUM_MAX == entry_index)
    {
        return;
    }
    reconnect_entry_t *entry = &g_context.reconnects[entry_index];

    auto find_with_order_equal_to = [](uint8_t order) -> uint8_t
    {
        uint8_t index = 0;
        for (; index < DEVICE_NUM_MAX; ++index)
        {
            if (g_context.reconnects[index].disconnected_order == order)
            {
                break;
            }
        }
        return index;
    };

    uint8_t count = 0;
    for (uint8_t order = LOWER_BOUND; order <= UPPER_BOUND; ++order)
    {
        uint8_t entry_with_order_equal = find_with_order_equal_to(order);
        if (entry_with_order_equal == DEVICE_NUM_MAX)
        {
            continue;
        }

        if (&g_context.reconnects[entry_with_order_equal] == entry)
        {
            continue;
        }

        g_context.reconnects[entry_with_order_equal].disconnected_order = LOWER_BOUND + count;
        LOG_I("normal_ui: %s disconnected_order %d", bdaddr2sstr(&g_context.reconnects[entry_with_order_equal].addr), g_context.reconnects[entry_with_order_equal].disconnected_order);
        ++count;
    }
    entry->disconnected_order = LOWER_BOUND + count;
    LOG_I("normal_ui: %s disconnected_order %d", bdaddr2sstr(&entry->addr), entry->disconnected_order);

    update_policy_of_page_and_scan();
}

static bool reconnects_add_bt(const bt_bdaddr_t *addr)
{
    const uint8_t device_num_max = device_get_device_num_max();

    uint8_t index = 0;
    uint8_t selected = device_num_max;
    for (; index < device_num_max; ++index)
    {
        reconnect_entry_t *entry = &g_context.reconnects[index];
        if (bdaddrcmp(addr, &entry->addr))
        {
            // already exist
            selected = index;
            break;
        }

        if (device_num_max == selected && !device_check_any_connected(&g_context.reconnects[index].addr))
        {
            selected = index;
        }
    }

    if (device_num_max == selected)
    {
        LOG_W("normal_ui: %s overflow", __func__);
        return false;
    }

    g_context.reconnects[selected].addr = *addr;
    g_context.reconnects[selected].page = true;
    update_policy_of_page_and_scan();
    return true;
}

static bool reconnects_add_lea(const bt_bdaddr_t *addr)
{
    const uint8_t device_num_max = device_get_device_num_max();

    uint8_t index = 0;
    uint8_t selected = device_num_max;
    for (; index < device_num_max; ++index)
    {
        reconnect_entry_t *entry = &g_context.reconnects[index];
        if (bdaddrcmp(addr, &entry->addr))
        {
            // already exist
            selected = index;
            break;
        }

        if (device_num_max == selected && !device_check_any_connected(&g_context.reconnects[index].addr))
        {
            selected = index;
        }
    }

    if (device_num_max == selected)
    {
        LOG_W("normal_ui: %s overflow", __func__);
        return false;
    }

    g_context.reconnects[selected].addr = *addr;
    g_context.reconnects[selected].lea = true;
    update_policy_of_lea_advertiser();
    return true;
}

static void reconnects_remove_bt(const bt_bdaddr_t *addr)
{
    const uint8_t device_num_max = device_get_device_num_max();

    bool update = false;
    for (uint8_t index = 0; index < device_num_max; ++index)
    {
        reconnect_entry_t *entry = &g_context.reconnects[index];
        if (bdaddrcmp(addr, &entry->addr))
        {
            update = update || entry->page;
            entry->page = false;
        }

        if (!entry->page && !entry->lea)
        {
            memset(entry, 0, sizeof(*entry));
        }
    }

    if (update)
    {
        update_policy_of_page_and_scan();
    }
}

static void reconnects_remove_lea(const bt_bdaddr_t *addr)
{
    const uint8_t device_num_max = device_get_device_num_max();

    bool update = false;
    for (uint8_t index = 0; index < device_num_max; ++index)
    {
        reconnect_entry_t *entry = &g_context.reconnects[index];
        if (bdaddrcmp(addr, &entry->addr))
        {
            update = update || entry->lea;
            entry->lea = false;
        }

        if (!entry->page && !entry->lea)
        {
            memset(entry, 0, sizeof(*entry));
        }
    }

    if (update)
    {
        update_policy_of_lea_advertiser();
    }
}

static void reconnects_remove(const bt_bdaddr_t *addr)
{
    const uint8_t device_num_max = device_get_device_num_max();

    bool update_page = false;
    bool update_lea = false;

    for (uint8_t index = 0; index < device_num_max; ++index)
    {
        reconnect_entry_t *entry = &g_context.reconnects[index];
        if (bdaddrcmp(addr, &entry->addr))
        {
            update_page = update_page || entry->page;
            update_lea = update_lea || entry->lea;
            memset(entry, 0, sizeof(*entry));
        }
    }

    if (update_page)
    {
        update_policy_of_page_and_scan();
    }

    if (update_lea)
    {
        update_policy_of_lea_advertiser();
    }
}

static void reconnects_clean(const uint8_t device_num_max_before, const uint8_t device_num_max_after)
{
    if (device_num_max_before <= device_num_max_after)
    {
        return;
    }

    uint8_t count = 0;
    for (uint8_t index = 0; index < device_num_max_before; ++index)
    {
        const reconnect_entry_t *entry = &g_context.reconnects[index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }
        ++count;
    }

    bool update_page = false;
    bool update_lea = false;
    int diff = count - device_num_max_after;
    for (uint8_t index = device_num_max_before - 1; index >= 0 && diff > 0; --index)
    {
        reconnect_entry_t *entry = &g_context.reconnects[index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }

        if (device_check_any_connected(&entry->addr))
        {
            continue;
        }

        update_page = update_page || entry->page;
        update_lea = update_lea || entry->lea;
        memset(entry, 0, sizeof(*entry));
        --diff;
    }

    uint8_t slow = 0;
    for (uint8_t index = 0; index < device_num_max_before; ++index)
    {
        reconnect_entry_t *entry = &g_context.reconnects[index];
        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }

        g_context.reconnects[slow] = *entry;
        ++slow;
    }
    RUNTIME_ASSERT(slow <= device_num_max_after, "%s failed %d %d", __func__, slow, device_num_max_after);

    for (uint8_t index = device_num_max_after; index < DEVICE_NUM_MAX; ++index)
    {
        reconnect_entry_t *entry = &g_context.reconnects[index];
        memset(entry, 0, sizeof(*entry));
    }

    if (update_page)
    {
        update_policy_of_page_and_scan();
    }

    if (update_lea)
    {
        update_policy_of_lea_advertiser();
    }
}

static void _remove_bt_device(const bt_bdaddr_t *addr)
{
    device_remove_bt_device(addr);
    reconnects_remove_bt(addr);
}

static void _remove_lea_device(const bt_bdaddr_t *addr)
{
    device_remove_lea_device(addr);
    reconnects_remove_lea(addr);
}

static void _remove_device(const bt_bdaddr_t *addr)
{
    device_remove_device(addr);
    reconnects_remove(addr);
}

static void _remove_bond(const bt_bdaddr_t *addr)
{
    device_remove_bond(addr);
    reconnects_remove(addr);
}

static void switch_role(const bt_bdaddr_t *addr, connection_role role_expected)
{
    osapi_lock_stack();
    btlib_hcicmd_switch_role((bt_bdaddr_t *)addr, role_expected);
    osapi_unlock_stack();
}

static bool security_check(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req)
{
    uint16_t conhdl = BT_INVALID_HANDLE;
    if (is_bt_acl)
    {
        conhdl = bts_bt_get_device_conhdl((struct bdaddr_t *)bdaddr);
    }
#if BLE_HOST_SUPPORT
    else
    {
        conhdl = app_ble_get_conhdl_from_conidx(app_ble_get_conidx_from_addr((struct ble_bdaddr_t *)bdaddr));
    }
#endif

    LOG_I("normal_ui: %s %s 0x%04x %d-%d pairing_mode %d pairing_conhdl 0x%04x",
    __func__, bdaddr2sstr((bdaddr_t *)bdaddr), conhdl,
    is_bt_acl, conn_req, g_context.pairing_mode, g_context.pairing_conhdl);

    if (g_context.pairing_mode && (BT_INVALID_HANDLE == g_context.pairing_conhdl || conhdl == g_context.pairing_conhdl))
    {
        if (!conn_req)
        {
            g_context.pairing_conhdl = conhdl;
            LOG_I("normal_ui: pairing_conhdl set 0x%04x", g_context.pairing_conhdl);
        }
        return true;
    }

    for (uint8_t user = 0; user < BTA_UX_USER_MAX; ++user)
    {
        bool pass = false;

        if (conn_req)
        {
            if (g_security_check_override_callbacks[user].connection_request &&
                g_security_check_override_callbacks[user].connection_request((bdaddr_t *)bdaddr))
            {
                pass = true;
            }
        }
        else if (is_bt_acl)
        {
            if (g_security_check_override_callbacks[user].bt_pairing &&
                g_security_check_override_callbacks[user].bt_pairing((bdaddr_t *)bdaddr))
            {
                pass = true;
            }
        }
        else
        {
            if (g_security_check_override_callbacks[user].le_smp_pairing &&
                g_security_check_override_callbacks[user].le_smp_pairing((ble_bdaddr_t *)bdaddr))
            {
                pass = true;
            }
        }

        if (pass)
        {
            LOG_I("normal_ui: %s pass user %d", __func__, user);
            return true;
        }
    }

    LOG_I("normal_ui: %s failed", __func__);
    return false;
}

static void handle_bt_acl_incoming(const bt_bdaddr_t *addr, const uint8_t *cod)
{
    if (!bt_preempt_allowed())
    {
        btif_me_response_acl_conn_req((struct bdaddr_t *)addr, false, BTIF_BEC_LIMITED_RESOURCE);
        return;
    }

    nvrec_btdevicerecord *record = NULL;
    if (nv_record_btdevicerecord_find(addr, &record) && !security_check((void *)addr, 0, true, true))
    {
        btif_me_response_acl_conn_req((struct bdaddr_t *)addr, false, BTIF_BEC_SECURITY_ERROR);
        return;
    }

    page_update_state_on_bt_acl_incoming(addr);
    device_handle_bt_acl_incoming(addr, cod);
    update_policy_of_page_and_scan();
}

static void bt_sink_callback(const btif_event_t *event)
{
    uint8_t evt = btif_me_get_callback_event_type(event);
    uint8_t reason = btif_me_get_callback_event_err_code(event);
    btif_remote_device_t *rdev = btif_me_get_callback_event_rem_dev(event);
    const bt_bdaddr_t *addr = btif_me_get_remote_device_bdaddr(rdev);

    switch (evt)
    {
    case BTIF_BTEVENT_LINK_CONNECT_REQ:
    {
        uint8_t cod[3] = {0};
        btif_me_get_remote_device_cod(rdev, cod);
        handle_bt_acl_incoming(addr, cod);
    }
    break;
    case BTIF_BTEVENT_LINK_CONNECT_CNF:
        if (!reason)
        {
            app_bt_reconnect_a2dp_profile(addr, A2DP_ROLE_SNK);
            app_bt_reconnect_hfp_profile(addr);
        }
    break;
    case BTIF_BTEVENT_ROLE_DISCOVERED:
        btif_me_set_link_policy(rdev, BTIF_BLP_MASTER_SLAVE_SWITCH | BTIF_BLP_SNIFF_MODE);
        if (app_bt_get_link_bt_role(addr) != BCR_SLAVE)
        {
            switch_role(addr, BCR_SLAVE);
        }
    break;
    }
}

static void _enable_access_mode(bool enable)
{
    g_context.accessible = enable;
    update_policy_of_page_and_scan();
    update_policy_of_lea_advertiser();
}

static void _enable_pairing_mode(bool enable)
{
    bool pairing_mode_before = g_context.pairing_mode;

    g_context.pairing_mode = enable && g_context.open;

    if (g_context.pairing_mode)
    {
        switch (g_attributes.paring_with_disc_mob_num)
        {
        case BTA_PAIRING_DISC_NONE:
        break;
        case BTA_PAIRING_DISC_ALL_MOB:
            device_remove_all_devices();
        break;
        case BTA_PAIRING_DISC_ONE_MOB:
            if (device_check_bt_device_num_max_reached() ||
                device_check_lea_device_num_max_reached())
            {
                device_remove_lowest_priority(1, NULL, 0);
            }
        break;
        }
    }

    if (pairing_mode_before != g_context.pairing_mode)
    {
        g_context.pairing_conhdl = BT_INVALID_HANDLE;
        report_pairing_mode_changed(g_context.pairing_mode);
    }

    update_policy_of_page_and_scan();
    update_policy_of_lea_advertiser();
}

static void _set_device_num_max(uint8_t device_num_max, const bt_bdaddr_t reserved_hint[], uint8_t reserved_hint_count)
{
    uint8_t device_num_max_before = device_get_device_num_max();
    device_set_device_num_max(device_num_max, reserved_hint, reserved_hint_count);

    reconnects_clean(device_num_max_before, device_num_max);

    if (device_num_max_before != device_num_max)
    {
        nv_conn_mode_t conn_mode =
        {
            .multipoint_mode = device_num_max,
            .leaudio_mode = 1,
        };
        auto conn_mode_raw = (const uint8_t *)&conn_mode;
        nv_record_update_conn_mode(*conn_mode_raw);
    }
}

static void check_reconnect_fail()
{
    if (!g_attributes.enter_pairing_on_reconnect_mobile_failed)
    {
        return;
    }

    if (page_exist())
    {
        return;
    }

    if (0 == device_find_all_connected_bt_devices(NULL) &&
        0 == device_find_all_connected_lea_devices(NULL))
    {
        _enable_pairing_mode(true);
    }
}

static void bt_acl_connection_state_handler(const bt_bdaddr_t *addr, bt_connection_state_t state, uint8_t error_code)
{
    switch (state)
    {
    case BT_CONN_STATE_DISCONNECTED:
    {
        bool any_connected_before = device_check_any_connected(addr);
        device_handle_bt_acl_disconnected(addr);
        bool any_connected_after = device_check_any_connected(addr);

        if (any_connected_before && !any_connected_after)
        {
            reconnects_touch_order(addr);
        }

        if (CONNECTION_TIMEOUT == error_code)
        {
            page_set_count(addr, PAGE_REASON_CONNECTION_TIMEOUT, g_attributes.reconnect_mobile_max_times, 0);
        }

        uint16_t conhdl = bts_bt_get_device_conhdl(addr);
        if (g_context.pairing_conhdl == conhdl)
        {
            LOG_I("normal_ui: pairing_conhdl clear");
            g_context.pairing_conhdl = BT_INVALID_HANDLE;
        }
    }
    break;
    case BT_CONN_STATE_CONNECTED:
        if (error_code)
        {
            page_update_state_on_bt_acl_connect_fail(addr, error_code);
            device_handle_bt_acl_connect_fail(addr);
        }
        else
        {
            page_update_state_on_bt_acl_connected(addr);
            device_handle_bt_acl_connected(addr);
            if (device_check_bt_connected(addr))
            {
                bool ret = reconnects_add_bt(addr);
                RUNTIME_ASSERT(ret, "normal_ui: reconnects_add_bt failed");
            }
        }

        if (PAGE_TIMEOUT == error_code)
        {
            check_reconnect_fail();
        }

        update_policy_of_page_and_scan();
    break;
    }
}

static void check_empty_record()
{
    if (!g_attributes.enter_pairing_on_empty_record)
    {
        return;
    }

    bool bt_device_records = nv_record_get_paired_dev_count() > 0;

    bool le_device_records = false;
#if BLE_AUDIO_ENABLED
    le_device_records = nv_record_get_paired_ble_dev_info_list_num() > 0;
#endif

    if (!bt_device_records && !le_device_records)
    {
        _enable_pairing_mode(true);
    }
}

static void bt_authenticated_handler(const bt_bdaddr_t *addr, uint8_t error_code)
{
    if (error_code)
    {
        _remove_bt_device(addr);
        check_empty_record();

        if (device_check_bt_initiator(addr))
        {
            check_reconnect_fail();
        }
    }
}

static void bt_encrypt_changed_handler(const bt_bdaddr_t *addr, bool encrypted, uint8_t error_code)
{
    if (encrypted && !error_code)
    {
        _enable_pairing_mode(false);
    }
}

static void check_afh_assess_en()
{
    bool expected = g_context.bis_count || app_bt_audio_count_streaming_a2dp() || app_bt_audio_count_connected_sco();

#if BLE_AUDIO_ENABLED
    expected = expected || app_ble_audio_count_music_streaming_device();
#endif

    LOG_I("normal_ui: %s bis %d expected %d", __func__, g_context.bis_count, expected);

    if (g_context.afh_assess != expected)
    {
        bt_drv_reg_op_afh_assess_en(expected);
        g_context.afh_assess = expected;
    }
}

static void a2dp_audio_state_changed_handler(const bt_bdaddr_t *addr, bt_a2dp_audio_state_t state, uint8_t error_code)
{
    check_afh_assess_en();

    update_policy_of_page_and_scan();
    update_policy_of_lea_advertiser();
}

static void hfp_audio_status_changed_handler(const bt_bdaddr_t *addr, bt_hfp_audio_state_t state, bt_hfp_audio_codec_t codec, uint8_t error_code)
{
    check_afh_assess_en();

    update_policy_of_page_and_scan();
    update_policy_of_lea_advertiser();
}

static void lea_connection_state_handler(const bt_lea_evt_mob_state_t *evt)
{
    auto addr = (const bt_bdaddr_t *)evt->peer_bdaddr.addr;

    switch (evt->state.acl_state)
    {
        case BT_LEA_ACL_DISCONNECTED:
        {
            bool any_connected_before = device_check_any_connected(addr);
            device_handle_lea_acl_disconnected(addr);
            bool any_connected_after = device_check_any_connected(addr);

            if (any_connected_before && !any_connected_after)
            {
                reconnects_touch_order(addr);
            }

            if (CONNECTION_TIMEOUT == evt->state.err_code)
            {
                lea_advertiser_set_duration(addr, PAGE_REASON_CONNECTION_TIMEOUT, g_attributes.lea_reconnect_adv_duration_on_link_loss / 1000);
            }
        }
        break;
        case BT_LEA_ACL_FAILED:
            device_handle_lea_acl_connect_fail(addr);
        break;
        case BT_LEA_ACL_CONNECTED:
        {
            device_handle_lea_acl_connected(addr);
            bool ret = reconnects_add_lea(addr);
            RUNTIME_ASSERT(ret, "normal_ui: reconnects_add_lea failed");
            _enable_pairing_mode(false);
        }
        break;
        default:
        break;
    }
}

static void lea_callback(const bt_lea_evt_packet_t *evt_pkt)
{
    auto header = (const bt_lea_evt_header_t *)evt_pkt;

    if (header->type != BT_LEA_EVT_MOB_CONNECTION_STATE &&
        header->type != BT_LEA_EVT_STREAM_STATUS_CHANGED)
    {
        return;
    }

    switch (header->type)
    {
        case BT_LEA_EVT_MOB_CONNECTION_STATE:
            lea_connection_state_handler(&evt_pkt->lea_mob_connection_state);
            update_policy_of_lea_advertiser();
        break;
        case BT_LEA_EVT_STREAM_STATUS_CHANGED:
            check_afh_assess_en();

            update_policy_of_page_and_scan();
            update_policy_of_lea_advertiser();
        break;
        case BT_LEA_EVT_BIS_SINK_STREAM_START_IND:
            ++g_context.bis_count;
            check_afh_assess_en();
        break;
        case BT_LEA_EVT_BIS_SINK_STREAM_STOP_IND:
            if (g_context.bis_count)
            {
                --g_context.bis_count;
            }
            check_afh_assess_en();
        break;
        default:
        break;
    }
}

static void ble_core_evt_handler(bt_ble_conn_evt_t *evt, void *)
{
    switch (evt->evt_type)
    {
    case BT_BLE_DISCONNECT_EVENT:
        if (g_context.pairing_conhdl == evt->p.disconnect_handled.connhdl)
        {
            LOG_I("normal_ui: pairing_conhdl clear");
            g_context.pairing_conhdl = BT_INVALID_HANDLE;
        }
        device_handle_le_acl_disconnected();
    break;
    case BT_BLE_SMP_PAIRING_CMP_EVENT:
        device_handle_smp_completed();
    break;
    default:
    break;
    }
}


void bta_normal_init(const bt_am_attributes_t *am_attributes, const bta_ux_attributes_t *ux_attributes)
{
    btif_me_register_accept_handler(NULL);

    app_bt_init_config(am_attributes);
    g_attributes = *ux_attributes;

    g_context.lea_advertiser = true;
    g_context.br_edr_supported = true;

    g_context.preempt = true;
    g_context.preempt_when_hfp_streaming = true;
    g_context.preempt_when_a2dp_streaming = true;

    device_init();
    page_and_scan_init(g_attributes.reconnect_mobile_wait_response_timeout / 1000);
    lea_advertiser_init();

    uint8_t conn_mode_raw = nv_record_get_conn_mode();
    auto conn_mode = (const nv_conn_mode_t *)&conn_mode_raw;
    _set_device_num_max(conn_mode->multipoint_mode, NULL, 0);

    static bts_bt_sink_cb_t bts_bt_sink_cbs =
    {
        .global_callback = bt_sink_callback,
    };
    app_bt_register_bt_sink_callback(&bts_bt_sink_cbs);

    bt_adapter_set_extra_acl_conn_req_update([](uint8_t *addr, uint8_t *cod) -> bool { handle_bt_acl_incoming((bt_bdaddr_t *)addr, cod); return false; });

    static bt_callbacks_t bt_callbacks =
    {
        .acl_connection_state_cb = bt_acl_connection_state_handler,
        .authenticated_cb = bt_authenticated_handler,
        .encrypt_changed_cb = bt_encrypt_changed_handler,
    };
    bts_bt_register_callbacks(BT_CB_USER_BTA, &bt_callbacks);

    static bt_a2dp_sink_callbacks_t a2dp_sink_callbacks =
    {
        .audio_state_cb = a2dp_audio_state_changed_handler,
    };
    bts_a2dp_sink_register_callbacks(BT_A2DP_SINK_CB_USER_BTA, &a2dp_sink_callbacks);

    static bt_hfp_hf_callbacks_t hfp_hf_callbacks =
    {
        .audio_status_cb = hfp_audio_status_changed_handler,
    };
    bts_hfp_hf_register_callbacks(BT_HFP_HF_CB_USER_BTA, &hfp_hf_callbacks);

    bts_ble_gap_core_event_handler_register(ble_core_evt_handler);

    bts_lea_event_callback_register(lea_callback);

    bts_ble_force_switch_adv(BT_BLE_ADV_SWITCH_USER_BOX, false);

    nv_record_all_ddbrec_print();
}

void bta_enable_access_mode(bool enable)
{
    LOG_I(":%s %d %p", __func__, enable, __builtin_return_address(0));
    bt_exec_async_1(true, _enable_access_mode, bt_fixed_param(enable));
}

bool bta_is_access_mode_enabled(void)
{
    return g_context.accessible;
}

void bta_enable_pairing_mode(bool enable)
{
    LOG_I(":%s %d", __func__, enable);
    bt_exec_async_1(true, _enable_pairing_mode, bt_fixed_param(enable));
}

bool bta_is_pairing_mode_enabled(void)
{
    return g_context.pairing_mode;
}

void bta_set_iscan_type_and_activity(uint8_t type, uint16_t interval, uint16_t window)
{
    bt_exec_async_3(true, scan_set_iscan_type_and_activity,
        bt_fixed_param(type), bt_fixed_param(interval), bt_fixed_param(window));
}

void bta_set_pscan_type_and_activity(uint8_t type, uint16_t interval, uint16_t window)
{
    bt_exec_async_3(true, scan_set_pscan_type_and_activity,
        bt_fixed_param(type), bt_fixed_param(interval), bt_fixed_param(window));
}

void bta_clear_all_page(void)
{
    LOG_I(":%s", __func__);
    bt_exec_async_0(true, page_clear_all_count);
}

void bta_block_page(bool block)
{
    bt_exec_async_1(true, page_block_page, bt_fixed_param(block));
}

void bta_block_page_when_streaming(bool block)
{
    bt_exec_async_1(true, page_block_page_when_streaming, bt_fixed_param(block));
}

static void _config_preempt(bool allow_preempt)
{
    g_context.preempt = allow_preempt;
    update_policy_of_page_and_scan();
}


void bta_config_preempt(bool allow_preempt)
{
    bt_exec_async_1(true, _config_preempt, bt_fixed_param(allow_preempt));
}

static void _config_preempt_during_streaming(bool allow_preempt_during_hfp, bool allow_preempt_during_a2dp)
{
    g_context.preempt_when_hfp_streaming = allow_preempt_during_hfp;
    g_context.preempt_when_a2dp_streaming = allow_preempt_during_a2dp;
    update_policy_of_page_and_scan();
}

void bta_config_preempt_during_streaming(bool allow_preempt_during_hfp, bool allow_preempt_during_a2dp)
{
    bt_exec_async_2(true, _config_preempt_during_streaming, bt_fixed_param(allow_preempt_during_hfp), bt_fixed_param(allow_preempt_during_a2dp));
}

uint8_t bta_find_all_connected_bt_device(bt_bdaddr_list_t *p_dev_addr_l)
{
    return device_find_all_connected_bt_devices(p_dev_addr_l ? p_dev_addr_l->addrs : NULL);
}

void bta_remove_bt_device(const bt_bdaddr_t *addr)
{
    LOG_I(":%s %s", __func__, bdaddr2sstr(addr));
    bt_exec_async_1(true, _remove_bt_device, bt_alloc_param(addr));
}

void bta_remove_lea_device(const bt_bdaddr_t *addr)
{
    LOG_I(":%s %s", __func__, bdaddr2sstr(addr));
    bt_exec_async_1(true, _remove_lea_device, bt_alloc_param(addr));
}

void bta_remove_device(const bt_bdaddr_t *addr)
{
    LOG_I(":%s %s", __func__, bdaddr2sstr(addr));
    bt_exec_async_1(true, _remove_device, bt_alloc_param(addr));
}

void bta_remove_bond(const bt_bdaddr_t *addr)
{
    LOG_I(":%s %s", __func__, bdaddr2sstr(addr));
    bt_exec_async_1(true, _remove_bond, bt_alloc_param(addr));
}

void bta_remove_all_devices(void)
{
    LOG_I(":%s", __func__);
    bt_exec_async_0(true, device_remove_all_devices);
}

uint8_t bta_get_device_num_max(void)
{
    return device_get_device_num_max();
}

void bta_set_device_num_max(uint8_t device_num_max, const bt_bdaddr_t reserved_hint[], uint8_t reserved_hint_count)
{
    LOG_I(":%s %d", __func__, device_num_max);

    bt_exec_async_3(true, _set_device_num_max,
        bt_fixed_param(device_num_max),
        bt_alloc_param_size(reserved_hint, sizeof(bt_bdaddr_t) * reserved_hint_count),
        bt_fixed_param(reserved_hint_count));
}

static bool is_allzero_link_key(const uint8_t array[BTIF_LINK_KEY_SIZE])
{
    uint8_t allzero[BTIF_LINK_KEY_SIZE] = {};
    return 0 == memcmp(allzero, array, BTIF_LINK_KEY_SIZE);
}

static bool load_addrs(uint8_t num)
{
    num = MIN(num, device_get_device_num_max());
    memset(g_context.reconnects, 0, sizeof(g_context.reconnects));

    uint8_t count = 0;
    nvrec_btdevicerecord *records = NULL;
    int bt_records_num = nv_record_get_paired_dev_list(&records); // can be -1

    for (int index = 0; index < bt_records_num && count < num; ++index)
    {
        if (is_allzero_link_key(records[index].record.linkKey))
        {
            continue;
        }

        g_context.reconnects[count].addr = records[index].record.bdAddr;
        g_context.reconnects[count].page = true;
        ++count;
    }

#if BLE_AUDIO_ENABLED
    for (int index = 0; index < count; ++index)
    {
        if (nv_record_blerec_is_paired_from_addr(g_context.reconnects[index].addr.address))
        {
            g_context.reconnects[index].lea = true;
        }
    }

    auto exist = [num](const struct bdaddr_t *addr) -> bool
    {
        for (int index = 0; index < num; ++index)
        {
            if (bdaddrcmp(addr, &g_context.reconnects[index].addr))
            {
                return true;
            }
        }
        return false;
    };

    BleDevicePairingInfo record = {};
    uint8_t le_records_num = nv_record_get_paired_ble_dev_info_list_num();
    for (int index = 0; index < le_records_num && count < num; ++index)
    {
        memset(&record, 0, sizeof(record));
        if (!nv_record_get_ble_pairing_info_through_list_index(index, &record))
        {
            break;
        }

        if (exist((const struct bdaddr_t *)record.peer_addr.addr))
        {
            continue;
        }

        memcpy(g_context.reconnects[count].addr.address, record.peer_addr.addr, sizeof(struct bdaddr_t));
        g_context.reconnects[count].lea = true;
        ++count;
    }
#endif

    return count;
}

static void _switch_adv_enable()
{
    bts_ble_force_switch_adv(BT_BLE_ADV_SWITCH_USER_BOX, true);
}

static void _ux_open(uint8_t num_of_loaded_addrs, uint16_t page_count_of_each_addr, uint16_t page_timeout, uint32_t lea_adv_duration)
{
    g_context.open = true;

    _enable_access_mode(true);

    if (load_addrs(num_of_loaded_addrs))
    {
        update_policy_of_page_and_scan();
        update_policy_of_lea_advertiser();
        page_set_all_count(PAGE_REASON_OPEN, page_count_of_each_addr, page_timeout);
        lea_advertiser_set_all_duration(PAGE_REASON_OPEN, lea_adv_duration / 1000);
    }

    if (num_of_loaded_addrs)
    {
        check_empty_record();
    }

    bt_exec_async_0(true, _switch_adv_enable);
}

void bta_ux_open(uint8_t num_of_loaded_addrs, uint16_t page_count_of_each_addr, uint16_t page_timeout, uint32_t lea_adv_duration)
{
    LOG_I(":%s", __func__);

    bt_exec_async_4(true, _ux_open,
        bt_fixed_param(num_of_loaded_addrs),
        bt_fixed_param(page_count_of_each_addr),
        bt_fixed_param(page_timeout),
        bt_fixed_param(lea_adv_duration));
}

static void _ux_close()
{
    g_context.open = false;

    uint8_t indexes[DEVICE_NUM_MAX] = {};
    for (uint8_t index = 0; index < DEVICE_NUM_MAX; ++index)
    {
        indexes[index] = index;
    }

    std::sort(indexes, indexes + DEVICE_NUM_MAX, [](const uint8_t &a_index, const uint8_t &b_index) -> bool
    {
        const reconnect_entry_t *a = &g_context.reconnects[a_index];
        const reconnect_entry_t *b = &g_context.reconnects[b_index];
        return reconnects_get_priority(&a->addr, a->disconnected_order) < reconnects_get_priority(&b->addr, b->disconnected_order);
    });

    for (uint8_t index = 0; index < DEVICE_NUM_MAX; ++index)
    {
        uint8_t entry_index = indexes[index];
        const reconnect_entry_t *entry = &g_context.reconnects[entry_index];

        if (bt_is_allzero_bdaddr(entry->addr.address))
        {
            continue;
        }

        nvrec_btdevicerecord record = {};
        nvrec_btdevicerecord *find = NULL;
        if (0 == nv_record_btdevicerecord_find(&entry->addr, &find)) // found
        {
            record = *find;
        }
        else
        {
            continue;
        }
        bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_UPD_DEV_TO_NV_TOP, (void *)&record);
    }

    nv_record_all_ddbrec_print();

    bts_ble_gap_disconnect_all();
    bts_ble_force_switch_adv(BT_BLE_ADV_SWITCH_USER_BOX, false);

    _enable_access_mode(false);
    _enable_pairing_mode(false);

    memset(g_context.reconnects, 0, sizeof(g_context.reconnects));
    update_policy_of_page_and_scan();
    update_policy_of_lea_advertiser();

    device_remove_all_devices();
}

void bta_ux_close()
{
    LOG_I(":%s", __func__);

    bt_exec_async_0(true, _ux_close);
}

static void _ux_enable_lea_advertiser(bool enable)
{
    g_context.lea_advertiser = enable;

    if (!g_context.lea_advertiser && !g_context.br_edr_supported)
    {
        _enable_pairing_mode(false);
    }
    else
    {
        update_policy_of_lea_advertiser();
    }
}

void bta_ux_enable_lea_advertiser(bool enable)
{
    LOG_I(":%s %d", __func__, enable);

    bt_exec_async_1(true, _ux_enable_lea_advertiser, bt_fixed_param(enable));
}

static void _ux_enable_br_edr_supported(bool enable)
{
    g_context.br_edr_supported = enable;

    if (!g_context.lea_advertiser && !g_context.br_edr_supported)
    {
        _enable_pairing_mode(false);
    }
    else
    {
        update_policy_of_page_and_scan();
        update_policy_of_lea_advertiser();
    }
}

void bta_ux_enable_br_edr_supported(bool enable)
{
    LOG_I(":%s %d", __func__, enable);

    bt_exec_async_1(true, _ux_enable_br_edr_supported, bt_fixed_param(enable));
}

static void _connect_bt_device(const bt_bdaddr_t *addr, uint8_t page_count, uint16_t page_timeout)
{
    reconnects_add_bt(addr);
    page_set_count(addr, 0, page_count, page_timeout);
}

void bta_connect_bt_device(const bt_bdaddr_t *addr, uint8_t page_count, uint16_t page_timeout)
{
    LOG_I(":%s %s %d 0x%04x", __func__, bdaddr2sstr(addr), page_count, page_timeout);

    bt_exec_async_3(true, _connect_bt_device,
        bt_alloc_param(addr),
        bt_fixed_param(page_count),
        bt_fixed_param(page_timeout));
}

void bta_connect_all_bt_devices(uint8_t page_count, uint16_t page_timeout)
{
    LOG_I(":%s %d 0x%04x", __func__, page_count, page_timeout);

    bt_exec_async_3(true, page_set_all_count,
        bt_fixed_param(PAGE_REASON_CONNECT_ALL),
        bt_fixed_param(page_count),
        bt_fixed_param(page_timeout));
}

static void _connect_lea_device(const bt_bdaddr_t *addr, uint32_t duration)
{
    reconnects_add_lea(addr);
    lea_advertiser_set_duration(addr, 0, duration / 1000);
}

void bta_connect_lea_device(const bt_bdaddr_t *addr, uint32_t duration)
{
    LOG_I(":%s %s 0x%08x", __func__, bdaddr2sstr(addr), duration);

    bt_exec_async_2(true, _connect_lea_device,
        bt_alloc_param(addr),
        bt_fixed_param(duration));
}

void bta_connect_all_lea_device(uint32_t duration)
{
    LOG_I(":%s 0x%08x", __func__,duration);

    bt_exec_async_2(true, lea_advertiser_set_all_duration,
        bt_fixed_param(PAGE_REASON_CONNECT_ALL),
        bt_fixed_param(duration / 1000));
}

// overwrite
extern "C" bool bts_bt_conn_io_capbility_request(void *bdaddr, uint8_t local_initiate, bool is_bt_acl)
{
    return security_check(bdaddr, local_initiate, is_bt_acl, false);
}

bta_tws_sync_state_t bta_tws_get_sync_state()
{
    return BTA_TWS_DISCONNECTED;
}
