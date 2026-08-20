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

#include "consensus.h"
#include "internal_of_apply.h"

#include "target.h"
#include "bt_apply.h"
#include "le_apply.h"

#include "bts_bt_if.h"
#include "bts_core_if.h"
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bluetooth_nv_mgr.h"

#if BLE_AUDIO_ENABLED
#include "app_ble.h"
#endif

enum consensus_sync_state_t : uint8_t
{
    CONSENSUS_UNSYNCED,
    CONSENSUS_UNSYNCING,
    CONSENSUS_SYNCING,
    CONSENSUS_SYNCED,
};

struct context_t
{
    enum consensus_sync_state_t sync_state;
    enum consensus_id_t local_id;
};

static consensus_tws_msg_sender_t g_tws_msg_sender;
static tws_synced_callback_t g_tws_synced_callback;
static request_destructor_t g_request_destructor;
static consensus_handled_callback_t g_consensus_handled_callback;
static preview_of_master_expected_t g_preview_of_master_expected;
static const struct request_entry_t *g_request_entries;
static struct context_t g_context;

static enum consensus_id_t load_local_id()
{
    if (bts_tws_if_is_nv_master())
    {
        return CONSENSUS_R;
    }

    return CONSENSUS_L;
}

static enum consensus_id_t find_peer_id()
{
    uint8_t id = 0;
    for (; id < CONSENSUS_ID_MAX; ++id)
    {
        if (g_context.local_id != id)
        {
            break;
        }
    }
    return (enum consensus_id_t)id;
}

void consensus_init(consensus_tws_msg_sender_t tws_msg_sender,
                    tws_synced_callback_t tws_synced_callback,
                    request_destructor_t request_destructor,
                    consensus_handled_callback_t consensus_handled_callback,
                    preview_of_master_expected_t preview_of_master_expected,
                    const struct request_entry_t *request_entries)
{
    g_tws_msg_sender = tws_msg_sender;
    g_tws_synced_callback = tws_synced_callback;
    g_request_destructor = request_destructor;
    g_consensus_handled_callback = consensus_handled_callback;
    g_preview_of_master_expected = preview_of_master_expected;
    g_request_entries = request_entries;

    g_context.sync_state = CONSENSUS_UNSYNCED;
    g_context.local_id = load_local_id();

    LOG_I("consensus: local_id %d", g_context.local_id);

    target_init(g_context.local_id);
    apply_update_unsync_initiator(CONSENSUS_L == g_context.local_id);
}

struct sync_tws_msg_t
{
    struct tws_msg_header_t header;
    struct target_context_t target_context;

    bool pairing;
} __attribute__ ((__packed__));

#define NVREC_NUM_MAX 8
#define NVREC_NUM_MAX_PER_MSG 4
struct sync_nvrec_msg_t
{
    struct tws_msg_header_t header;
    bool offset;
    bool end;
    nvrec_btdevicerecord nvrecs[NVREC_NUM_MAX_PER_MSG];
} __attribute__ ((__packed__));

struct sync_nvrec_minimal_msg_t
{
    struct tws_msg_header_t header;
    nvrec_btdevicerecord nvrecs[DEVICE_TARGET_CONTEXT_NUM_MAX];
} __attribute__ ((__packed__));

struct dbg_sync_nvrec_msg_t
{
    struct tws_msg_header_t header;
    nvrec_btdevicerecord nvrec;
} __attribute__ ((__packed__));

struct dbg_security_check_msg_t
{
    struct tws_msg_header_t header;
    struct bdaddr_t addr;
    uint16_t connhdl;
} __attribute__ ((__packed__));

struct tws_msg_entry_t
{
    const char *str;
    uint16_t len;
};

static const struct tws_msg_entry_t TWS_MSG_ENTRIES[TWS_MSG_OPCODE_MAX] =
{
    [SYNC_TWS] = { "SYNC_TWS", sizeof(struct sync_tws_msg_t) },
    [SYNC_TWS_REPLY] = { "SYNC_TWS_REPLY", sizeof(struct sync_tws_msg_t) },
    [SYNC_NVREC] = { "SYNC_NVREC", sizeof(struct sync_nvrec_msg_t) },
    [SYNC_NVREC_REPLY] = { "SYNC_NVREC_REPLY", sizeof(struct sync_nvrec_msg_t) },
    [SYNC_NVREC_MINIMAL] = { "SYNC_NVREC_MINIMAL", sizeof(struct sync_nvrec_minimal_msg_t) },
    [SYNC_NVREC_MINIMAL_REPLY] = { "SYNC_NVREC_MINIMAL_REPLY", sizeof(struct sync_nvrec_minimal_msg_t) },
    [UI_REQUEST] = { "UI_REQUEST", 0 },
    [CONSENSUS_NOTIFICATION] = { "CONSENSUS_NOTIFICATION", 0 },

    [UNSYNC_ACK] = { "UNSYNC_ACK", sizeof(struct tws_msg_header_t) },
    [DBG_SYNC_NVREC] = { "DBG_SYNC_NVREC", sizeof(struct dbg_sync_nvrec_msg_t) },
    [DBG_SECURITY_CHECK] = { "DBG_SECURITY_CHECK", sizeof(struct dbg_security_check_msg_t) },
    [DBG_SECURITY_CHECK_REPLY] = { "DBG_SECURITY_CHECK_REPLY", sizeof(struct dbg_security_check_msg_t) },
};

static void send_tws_msg(const struct tws_msg_header_t *buf, uint16_t len)
{
    // LOG_I("consensus: >>> %s", TWS_MSG_ENTRIES[buf->opcode].str);
    g_tws_msg_sender((uint8_t *)buf, len);
}

static void send_sync_tws_msg(bool reply, const struct target_context_t *target_context, bool pairing)
{
    struct sync_tws_msg_t msg = {};
    msg.header.id = g_context.local_id;
    msg.header.opcode = reply ? SYNC_TWS_REPLY : SYNC_TWS;
    msg.target_context = *target_context;
    msg.pairing = pairing;

    g_context.sync_state = CONSENSUS_SYNCING;
    send_tws_msg((struct tws_msg_header_t *)&msg, sizeof(msg));
}

static void _send_sync_nvrec_msg(bool reply, bool offset, bool end)
{
    struct sync_nvrec_msg_t msg = {};
    msg.header.id = g_context.local_id;
    msg.header.opcode = reply ? SYNC_NVREC_REPLY : SYNC_NVREC;
    msg.offset = offset;
    msg.end = end;

    nvrec_btdevicerecord *records = NULL;
    int records_num = nv_record_get_paired_dev_list(&records); // can be -1

    uint8_t begin = offset ? NVREC_NUM_MAX_PER_MSG : 0;
    if (records_num > begin)
    {
        uint8_t num = records_num - begin;
        num = MIN(num, NVREC_NUM_MAX_PER_MSG);
        memcpy(msg.nvrecs, records + begin, sizeof(nvrec_btdevicerecord) * num);
    }

    send_tws_msg((struct tws_msg_header_t *)&msg, sizeof(msg));
}

static void send_sync_nvrec_msg(bool reply)
{
    int records_num = nv_record_get_paired_dev_count();
    if (records_num > NVREC_NUM_MAX_PER_MSG)
    {
        _send_sync_nvrec_msg(reply, false, false);
        _send_sync_nvrec_msg(reply, true, true);
    }
    else
    {
        _send_sync_nvrec_msg(reply, false, true);
    }
}

static nvrec_btdevicerecord g_peer_nvrecs[NVREC_NUM_MAX];

static bool wait_sync_nvrec_msg(const struct sync_nvrec_msg_t *msg)
{
    if (msg->offset)
    {
        memcpy(g_peer_nvrecs + NVREC_NUM_MAX_PER_MSG, msg->nvrecs, sizeof(nvrec_btdevicerecord[NVREC_NUM_MAX_PER_MSG]));
    }
    else
    {
        memset(g_peer_nvrecs, 0, sizeof(g_peer_nvrecs));
        memcpy(g_peer_nvrecs, msg->nvrecs, sizeof(nvrec_btdevicerecord[NVREC_NUM_MAX_PER_MSG]));
    }

    return !msg->end;
}

static void find_nvrecs_by_loaded(nvrec_btdevicerecord nvrecs[DEVICE_TARGET_CONTEXT_NUM_MAX],
                                  const struct target_context_t *target_context)
{
    uint8_t count = 0;
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const struct bdaddr_t *addr = &target_context->devices[index].addr;
        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        nvrec_btdevicerecord *nvrec = NULL;
        if (-1 == nv_record_btdevicerecord_find(addr, &nvrec))
        {
            continue;
        }

        nvrecs[count] = *nvrec;
        ++count;
    }
}

static void send_sync_nvrec_minimal_msg(bool reply, const struct target_context_t *target_context)
{
    struct sync_nvrec_minimal_msg_t msg = {};
    msg.header.id = g_context.local_id;
    msg.header.opcode = reply ? SYNC_NVREC_MINIMAL_REPLY : SYNC_NVREC_MINIMAL;

    memset(g_peer_nvrecs, 0, sizeof(g_peer_nvrecs)); // buffer
    find_nvrecs_by_loaded(g_peer_nvrecs, target_context);
    memcpy(msg.nvrecs, g_peer_nvrecs, sizeof(nvrec_btdevicerecord[DEVICE_TARGET_CONTEXT_NUM_MAX]));
    send_tws_msg((struct tws_msg_header_t *)&msg, sizeof(msg));
}

void consensus_send_sync_tws_msg()
{
    struct target_context_t target_context = {};
    get_target_context(&target_context);

    send_sync_tws_msg(false, &target_context, target_context.access_mode > ACCESS_GENERAL);

    if (g_ui_attribute->sync_nvrec_minimal)
    {
        send_sync_nvrec_minimal_msg(false, &target_context);
    }
    else
    {
        send_sync_nvrec_msg(false);
    }
}

struct transaction_t
{
    struct ui_request_header_t *msg;
    uint16_t len;

    void *context;
};

static uint8_t g_transaction_waiting;
static struct transaction_t g_transactions[TRANSACTION_NUM_MAX];

void next_transaction_id(uint8_t *transaction_id)
{
    *transaction_id += 1;
    if (TRANSACTION_NUM_MAX == *transaction_id)
    {
        *transaction_id = 0;
    }
}

static void move_transaction(struct ui_request_header_t *msg, uint16_t len, void *context)
{
    static uint8_t transaction_id = 0xff;

    next_transaction_id(&transaction_id);
    msg->transaction_id = transaction_id;

    // LOG_I("consensus: %s %d", __func__, msg->transaction_id);

    ASSERT(g_transactions[msg->transaction_id].msg == NULL, "g_transactions overflow");

    g_transactions[msg->transaction_id].msg = msg;
    g_transactions[msg->transaction_id].len = len;
    g_transactions[msg->transaction_id].context = context;
}

static struct transaction_t *get_transaction(uint8_t transaction_id)
{
    // LOG_I("consensus: %s %d", __func__, transaction_id);
    if (0xff == transaction_id)
    {
        return NULL;
    }
    ASSERT(g_transactions[g_transaction_waiting].msg, "transaction not found");
    ASSERT(g_transaction_waiting == transaction_id, "%s transaction_id mismatch %d %d", __func__, g_transaction_waiting, transaction_id);
    return &g_transactions[g_transaction_waiting];
}

static void delete_transaction(struct transaction_t *transaction)
{
    g_request_destructor(transaction->msg, transaction->len);
    memset(transaction, 0, sizeof(*transaction));

    next_transaction_id(&g_transaction_waiting);
}

static void handle_local_ui_request(struct ui_request_header_t *msg, uint16_t len);
static void handle_all_nack_transaction()
{
    LOG_I("consensus: %s g_transaction_waiting %d", __func__, g_transaction_waiting);

    uint8_t mark = g_transaction_waiting;
    uint8_t index = g_transaction_waiting;
    while (g_transactions[index].msg)
    {
        LOG_I("consensus: %s %d", __func__, index);
        handle_local_ui_request(g_transactions[index].msg, g_transactions[index].len);
        next_transaction_id(&index);

        if (index == mark)
        {
            // g_transactions is full, and we have handled all
            break;
        }
    }
}

static const char *consensus2str(const struct ui_request_header_t *consensus)
{
    assert_thread();

    static char buf[64];

    memset(buf, 0, sizeof(buf));
    sprintf(buf, "%d-%d-%s", consensus->tws_msg_header.id, consensus->transaction_id, g_request_entries[consensus->opcode].str);

    return buf;
}

static void make_target_and_set(uint8_t transaction_id, const struct consensus_header_t *consensus, uint16_t len, void *context)
{
    LOG_I("consensus: ======== %s ========", consensus2str(consensus));

    if (g_request_entries[consensus->opcode].handle_consensus)
    {
        g_request_entries[consensus->opcode].handle_consensus(consensus);
    }
    handle_consensus_completed();

    struct ui_target_t target = {};
    just_make_target(g_context.local_id, &target);

    g_preview_of_master_expected(target.master_expected);

    bt_apply_set_target(&target, transaction_id);
    le_apply_set_target(&target, transaction_id);

    struct ui_summary_t summary = {};
    just_make_summary(g_context.local_id, &summary);

    if (g_request_entries[consensus->opcode].post_target)
    {
        g_request_entries[consensus->opcode].post_target(consensus, &summary);
    }

    if (TWS_UNSYNC_DECIDED == summary.unsync_state)
    {
        g_context.sync_state = CONSENSUS_UNSYNCING;
    }

    g_consensus_handled_callback(&summary, context);
}

void consensus_handle_tws_unsynced(uint8_t reason)
{
    g_context.sync_state = CONSENSUS_UNSYNCED;

    struct consensus_tws_unsynced_packet_t packet =
    {
        .consensus_header =
        {
            .opcode = CONSENSUS_TWS_UNSYNCED,
        },
        .master_expected = g_context.local_id,
        .reason = reason,
    };

    struct bdaddr_t addrs[BT_LINK_NUM_MAX] = {};
    bts_bt_if_get_dev_list(addrs);

    uint8_t count = 0;
    for (uint8_t index = 0; index < BT_LINK_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(addrs[index].address))
        {
            continue;
        }

        if (bts_bt_if_is_dev_link_connected(&addrs[index]))
        {
            ASSERT(count < BT_LINK_NUM_MAX, "%s overflow", __func__);
            packet.reserved_addrs[count] = addrs[index];
            ++count;
        }
    }

    make_target_and_set(0xff, (struct consensus_header_t *)&packet, sizeof(packet), NULL);
    handle_all_nack_transaction();
}

static void handle_tws_synced()
{
    g_context.sync_state = CONSENSUS_SYNCED;
    g_tws_synced_callback();
}

static void receive_sync_tws_msg(const struct sync_tws_msg_t *msg)
{
    ASSERT(g_context.sync_state == CONSENSUS_UNSYNCED, "%s with unexpected sync_state %d", __func__, g_context.sync_state);

    if (msg->header.id == g_context.local_id)
    {
        enum consensus_id_t peer = find_peer_id();
        LOG_I("consensus: local_id %d -> %d", g_context.local_id, peer);
        g_context.local_id = peer;
        switch_consensus_id();

        apply_update_unsync_initiator(CONSENSUS_L == g_context.local_id);
    }

    struct target_context_t inputs[CONSENSUS_ID_MAX] = {};
    get_target_context(&inputs[g_context.local_id]);
    inputs[msg->header.id] = msg->target_context;
    struct consensus_tws_synced_packet_t packet =
    {
        .consensus_header =
        {
            .opcode = CONSENSUS_TWS_SYNCED,
        },
        .restart_pairing_timer = !msg->pairing,
    };
    merge_target_contexts(inputs, &packet.target_context);
    send_sync_tws_msg(true, &packet.target_context, inputs[g_context.local_id].access_mode > ACCESS_GENERAL);

    make_target_and_set(0xff, (struct consensus_header_t *)&packet, sizeof(packet), NULL);
}

static void update_nvrecs(const nvrec_btdevicerecord results[NVREC_NUM_MAX])
{
    for (int index = NVREC_NUM_MAX - 1; index >= 0; --index)
    {
        if (bt_is_allzero_bdaddr(results[index].record.bdAddr.address))
        {
            continue;
        }

        bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_UPD_SHARE_DEV_INFO, (void *)&results[index]);
    }
}

static uint8_t find_nvrec_from(const struct bdaddr_t *addr, const nvrec_btdevicerecord *nvrecs, uint8_t count)
{
    if (!nvrecs)
    {
        return count;
    }

    uint8_t index = 0;
    for (; index < count; ++index)
    {
        if (bdaddrcmp(addr, &nvrecs[index].record.bdAddr))
        {
            break;
        }
    }

    return index;
}

static bool is_allzero_link_key(const uint8_t array[BTIF_LINK_KEY_SIZE])
{
    uint8_t allzero[BTIF_LINK_KEY_SIZE] = {};
    return 0 == memcmp(allzero, array, BTIF_LINK_KEY_SIZE);
}

static void merge_nvrecs(const nvrec_btdevicerecord *local_nvrecs, const nvrec_btdevicerecord *peer_nvrecs, uint8_t count,
                         nvrec_btdevicerecord results[NVREC_NUM_MAX])
{
    bool added[NVREC_NUM_MAX * 2] = {};

    uint8_t offset = 0;
    auto add = [&](const nvrec_btdevicerecord *nvrec) -> void
    {
        uint8_t local_index = find_nvrec_from(&nvrec->record.bdAddr, local_nvrecs, count);
        if (local_index < NVREC_NUM_MAX)
        {
            added[local_index * 2] = true;
        }

        uint8_t peer_index = find_nvrec_from(&nvrec->record.bdAddr, peer_nvrecs, count);
        if (peer_index < NVREC_NUM_MAX)
        {
            added[peer_index * 2 + 1] = true;
        }

        const nvrec_btdevicerecord *selected = nvrec;
        if (bts_tws_if_is_tws_addr(nvrec->record.bdAddr.address))
        {}
        else if (local_index < count &&
                 bts_bt_if_is_dev_link_connected(&nvrec->record.bdAddr))
        {
            selected = &local_nvrecs[local_index];
        }
        else if (peer_index < count &&
                 consensus_bt_connected(&nvrec->record.bdAddr))
        {
            selected = &peer_nvrecs[peer_index];
        }
        else if (local_index < count && peer_index < count &&
                 is_allzero_link_key(local_nvrecs[local_index].record.linkKey))
        {
            selected = &peer_nvrecs[peer_index];
        }

        results[offset] = *selected;
        ++offset;
    };

    enum stage_t
    {
        STAGE_CONNECTED, STAGE_LOADED, STAGE_FILL, STAGE_MAX,
    };

    auto check_stage = [](const struct bdaddr_t *addr, enum stage_t stage) -> bool
    {
        bool ret = true;
        switch (stage)
        {
        case STAGE_CONNECTED:
            ret = bts_tws_if_is_tws_addr(addr->address) || consensus_bt_connected(addr);
        break;
        case STAGE_LOADED:
            ret = consensus_check_flag(addr, DEVICE_BT);
        break;
        default:
        break;
        }

        return ret;
    };

    for (uint8_t stage = 0; stage < STAGE_MAX; ++stage)
    {
        for (uint8_t index = 0; index < count * 2 && offset < NVREC_NUM_MAX; ++index)
        {
            bool peer_switch = index % 2;
            uint8_t nvrec_index = index / 2;

            const nvrec_btdevicerecord *nvrecs = peer_switch ? peer_nvrecs: local_nvrecs;
            if (!nvrecs || added[index])
            {
                continue;
            }

            const nvrec_btdevicerecord *nvrec = &nvrecs[nvrec_index];
            if (bt_is_allzero_bdaddr(nvrec->record.bdAddr.address) ||
                !check_stage(&nvrec->record.bdAddr, (enum stage_t)stage))
            {
                continue;
            }

            add(nvrec);
        }
    }
}

static void receive_sync_nvrec_msg(const struct sync_nvrec_msg_t *msg)
{
    if (wait_sync_nvrec_msg(msg))
    {
        return;
    }

    nvrec_btdevicerecord *local = NULL;
    nv_record_get_paired_dev_list(&local); // can be -1

    nvrec_btdevicerecord results[NVREC_NUM_MAX] = {};
    merge_nvrecs(local, g_peer_nvrecs, NVREC_NUM_MAX, results);
    update_nvrecs(results);

    send_sync_nvrec_msg(true);
    handle_tws_synced();
    handle_all_nack_transaction();
}

static void receive_sync_nvrec_reply(const struct sync_nvrec_msg_t *msg)
{
    if (wait_sync_nvrec_msg(msg))
    {
        return;
    }

    update_nvrecs(g_peer_nvrecs);

    handle_tws_synced();
    handle_all_nack_transaction();
}

static void receive_sync_nvrec_minimal_msg(const struct sync_nvrec_minimal_msg_t *msg)
{
    struct target_context_t target_context = {};
    get_target_context(&target_context);

    nvrec_btdevicerecord nvrecs[DEVICE_TARGET_CONTEXT_NUM_MAX] = {};
    find_nvrecs_by_loaded(nvrecs, &target_context);

    memset(g_peer_nvrecs, 0, sizeof(g_peer_nvrecs));
    memcpy(g_peer_nvrecs, msg->nvrecs, sizeof(nvrec_btdevicerecord[DEVICE_TARGET_CONTEXT_NUM_MAX]));

    nvrec_btdevicerecord results[NVREC_NUM_MAX] = {};
    merge_nvrecs(nvrecs, g_peer_nvrecs, DEVICE_TARGET_CONTEXT_NUM_MAX, results);
    update_nvrecs(results);

    send_sync_nvrec_minimal_msg(true, &target_context);
    handle_tws_synced();
    handle_all_nack_transaction();
}

static void receive_sync_nvrec_minimal_reply(const struct sync_nvrec_minimal_msg_t *msg)
{
    memset(g_peer_nvrecs, 0, sizeof(g_peer_nvrecs));
    memcpy(g_peer_nvrecs, msg->nvrecs, sizeof(nvrec_btdevicerecord[DEVICE_TARGET_CONTEXT_NUM_MAX]));

    update_nvrecs(g_peer_nvrecs);

    handle_tws_synced();
    handle_all_nack_transaction();
}

static void receive_sync_tws_reply(const struct sync_tws_msg_t *msg)
{
    ASSERT(g_context.sync_state == CONSENSUS_SYNCING, "%s with unexpected sync_state %d", __func__, g_context.sync_state);
    ASSERT(g_context.local_id != msg->header.id, "duplicated id %d", msg->header.id);

    struct consensus_tws_synced_packet_t packet =
    {
        .consensus_header =
        {
            .opcode = CONSENSUS_TWS_SYNCED,
        },
        .target_context = msg->target_context,
        .restart_pairing_timer = !msg->pairing,
    };

    make_target_and_set(0xff, (struct consensus_header_t *)&packet, sizeof(packet), NULL);
}

static void handle_consensus(const struct consensus_header_t *consensus, uint16_t len)
{
    ASSERT(g_request_entries[consensus->opcode].len == len, "consensus len mismatch %d", consensus->opcode);

    uint8_t transaction_id = 0xff;
    if (g_context.local_id == consensus->tws_msg_header.id)
    {
        transaction_id = consensus->transaction_id;
    }

    struct transaction_t *transaction = get_transaction(transaction_id);
    if (transaction)
    {
        make_target_and_set(transaction_id, consensus, len, transaction->context);
        delete_transaction(transaction);
    }
    else
    {
        make_target_and_set(transaction_id, consensus, len, NULL);
    }
}

static void broadcast_consensus(struct consensus_header_t *consensus, uint16_t len)
{
    if (g_context.sync_state != CONSENSUS_UNSYNCED && g_context.sync_state != CONSENSUS_SYNCING)
    {
        ASSERT(g_context.local_id == CONSENSUS_R, "only CONSENSUS_R will %s", __func__);
        if (consensus->tws_msg_header.id == g_context.local_id || g_request_entries[consensus->opcode]._2consensus)
        {
            send_tws_msg((struct tws_msg_header_t *)consensus, len);
        }
        else
        {
            send_tws_msg((struct tws_msg_header_t *)consensus, sizeof(struct ui_request_header_t));
        }
    }

    handle_consensus(consensus, len);
}

static void handle_ui_request(struct ui_request_header_t *msg, uint16_t len)
{
    ASSERT(g_request_entries[msg->opcode].len == len, "ui_request len mismatch %d", msg->opcode);
    ASSERT(msg->tws_msg_header.opcode == UI_REQUEST, "%s unexpected tws_msg opcode %d", __func__, msg->tws_msg_header.opcode);

    if (g_context.sync_state == CONSENSUS_SYNCING)
    {
        LOG_I("consensus: %s %s ignored because of sync_state %d", __func__, consensus2str(msg), g_context.sync_state);
        return;
    }

    if (g_context.sync_state != CONSENSUS_UNSYNCED && g_context.local_id != CONSENSUS_R)
    {
        // LOG_I("consensus: %s %s redirected", __func__, consensus2str(msg));
        send_tws_msg((struct tws_msg_header_t *)msg, len);
        return;
    }

    if (g_request_entries[msg->opcode]._2consensus)
    {
        g_request_entries[msg->opcode]._2consensus(msg);
    }

    msg->tws_msg_header.opcode = CONSENSUS_NOTIFICATION;
    broadcast_consensus(msg, len);
}

static void handle_local_ui_request(struct ui_request_header_t *msg, uint16_t len)
{
    msg->tws_msg_header.id = g_context.local_id;
    handle_ui_request(msg, len);
}

static void handle_peer_ui_request(struct ui_request_header_t *msg, uint16_t len)
{
    msg->tws_msg_header.id = find_peer_id();
    handle_ui_request(msg, len);
}

void consensus_handle_tws_msg(const uint8_t *buf, uint16_t len)
{
    auto msg = (const struct tws_msg_header_t *)buf;
    // LOG_I("consensus: <<< %s", TWS_MSG_ENTRIES[msg->opcode].str);

    ASSERT(TWS_MSG_ENTRIES[msg->opcode].len == 0 || TWS_MSG_ENTRIES[msg->opcode].len == len, "consensus tws_msg len mismatch %d", msg->opcode);

    switch (msg->opcode)
    {
    case SYNC_TWS:
        receive_sync_tws_msg((struct sync_tws_msg_t *)msg);
    break;
    case SYNC_TWS_REPLY:
        receive_sync_tws_reply((struct sync_tws_msg_t *)msg);
    break;
    case SYNC_NVREC:
        receive_sync_nvrec_msg((struct sync_nvrec_msg_t *)msg);
    break;
    case SYNC_NVREC_REPLY:
        receive_sync_nvrec_reply((struct sync_nvrec_msg_t *)msg);
    break;
    case SYNC_NVREC_MINIMAL:
        receive_sync_nvrec_minimal_msg((struct sync_nvrec_minimal_msg_t *)msg);
    break;
    case SYNC_NVREC_MINIMAL_REPLY:
        receive_sync_nvrec_minimal_reply((struct sync_nvrec_minimal_msg_t *)msg);
    break;
    case UI_REQUEST:
        ASSERT(g_context.local_id == CONSENSUS_R, "only CONSENSUS_R will receive UI_REQUEST");
        handle_peer_ui_request((struct ui_request_header_t *)msg, len);
    break;
    case CONSENSUS_NOTIFICATION:
    {
        ASSERT(g_context.local_id == CONSENSUS_L, "only CONSENSUS_L will receive CONSENSUS_NOTIFICATION");
        auto consensus = (struct consensus_header_t *)msg;
        if (msg->id == g_context.local_id && !g_request_entries[consensus->opcode]._2consensus)
        {
            ASSERT(consensus->transaction_id == g_transaction_waiting, "%s transaction_id mismatch", __func__);
            handle_consensus(g_transactions[g_transaction_waiting].msg, g_transactions[g_transaction_waiting].len);
        }
        else
        {
            handle_consensus(consensus, len);
        }
    }
    break;
    case UNSYNC_ACK:
        apply_sync_state_trans(APPLY_UNSYNCING);
    break;
    case DBG_SYNC_NVREC:
    {
        auto dbg_sync_nvrec = (struct dbg_sync_nvrec_msg_t *)msg;
        bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_CTKD_OVER_LE, (void *)&dbg_sync_nvrec->nvrec);
    }
    break;
#if BLE_AUDIO_ENABLED
    case DBG_SECURITY_CHECK:
    {
        auto dbg_security_check_msg = (struct dbg_security_check_msg_t *)msg;
        consensus_dbg_security_check(true, dbg_security_check_msg->connhdl, &dbg_security_check_msg->addr);
    }
    break;
    case DBG_SECURITY_CHECK_REPLY:
    {
        auto dbg_security_check_msg = (struct dbg_security_check_msg_t *)msg;
        app_ble_smp_pairing_confirm(dbg_security_check_msg->connhdl, consensus_any_le_connected(&dbg_security_check_msg->addr));
    }
    break;
#endif
    default:
    break;
    }
}

uint8_t move_request_and_handle(enum ui_request_opcode_t opcode, struct ui_request_header_t *msg, uint16_t len, void *context)
{
    msg->tws_msg_header.id = CONSENSUS_ID_MAX; // will be corrected when handle_ui_request
    msg->tws_msg_header.opcode = UI_REQUEST;
    msg->transaction_id = 0xff;
    msg->opcode = opcode;

    move_transaction(msg, len, context);

    handle_local_ui_request(msg, len);

    return msg->transaction_id;
}

void consensus_dbg_sync_nvrec(const struct bdaddr_t *addr)
{
    struct dbg_sync_nvrec_msg_t msg = {};
    msg.header.id = g_context.local_id;
    msg.header.opcode = DBG_SYNC_NVREC;

    nvrec_btdevicerecord *find = NULL;
    bool found = 0 == nv_record_btdevicerecord_find(addr, &find);
    LOG_I("consensus: %s %d", __func__, found);

    if (found) // found
    {
        msg.nvrec = *find;
    }
    else
    {
        return;
    }

    send_tws_msg((struct tws_msg_header_t *)&msg, sizeof(msg));
}

void consensus_dbg_security_check(bool reply, uint16_t connhdl, const struct bdaddr_t *addr)
{
    struct dbg_security_check_msg_t msg = {};
    msg.header.id = g_context.local_id;
    msg.header.opcode = DBG_SECURITY_CHECK;
    msg.header.opcode = reply ? DBG_SECURITY_CHECK_REPLY : DBG_SECURITY_CHECK;

    msg.addr = *addr;
    msg.connhdl = connhdl;

    LOG_I("consensus: %s reply %d 0x%02x %s", __func__, reply, connhdl, bdaddr2sstr(addr));
    send_tws_msg((struct tws_msg_header_t *)&msg, sizeof(msg));
}

void consensus_unsync_ack()
{
    struct tws_msg_header_t msg = {};
    msg.id = g_context.local_id;
    msg.opcode = UNSYNC_ACK;

    send_tws_msg(&msg, sizeof(msg));
}
