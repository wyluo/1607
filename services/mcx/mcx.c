/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "mcx.h"
#include "mcx_node.h"
#include "mcx_transport.h"
#include "mcx_utils.h"
#include "cmsis.h"
#include <string.h>

#if !MCX_HAS_OS
#include "hal_timer.h"
#include "hwtimer_list.h"

#ifndef MCX_HWTIMER_PERIOD_US
#define MCX_HWTIMER_PERIOD_US  (1000)
#endif
#endif

#define MCX_MAILBOX_MSG_MAX_NUMBER  (16)

static bool g_mcx_inited = false;

/* Dynamic (type, node) registration table: lazily allocated, GC'd when idle. */
typedef struct {
    bool                          in_use;
    mcx_type_t                    type;
    mcx_node_id_t                 node;
    bool                          inited;
    mcx_message_recv_send_cb_t    recv_send_cb;
    mcx_message_recv_request_cb_t recv_request_cb;
    uint8_t                       advertised_mask;
    bool                          sync_busy;
} mcx_reg_entry_t;

static mcx_reg_entry_t g_mcx_reg_table[MCX_REG_TABLE_MAX_NUM] = {0};
static mcx_async_request_context_t g_async_request_contexts[MCX_REQUEST_CONTEXT_MAX_NUM] = {0};

static mcx_reg_entry_t *mcx_reg_find(mcx_type_t type, mcx_node_id_t node)
{
    uint32_t lock = int_lock();
    for (uint32_t i = 0; i < MCX_REG_TABLE_MAX_NUM; i++) {
        if (g_mcx_reg_table[i].in_use &&
                g_mcx_reg_table[i].type == type &&
                g_mcx_reg_table[i].node == node) {
            int_unlock(lock);
            return &g_mcx_reg_table[i];
        }
    }
    int_unlock(lock);
    return NULL;
}

static mcx_reg_entry_t *mcx_reg_get_or_create(mcx_type_t type, mcx_node_id_t node)
{
    uint32_t lock = int_lock();
    mcx_reg_entry_t *e = mcx_reg_find(type, node);
    if (e != NULL) {
        int_unlock(lock);
        return e;
    }
    for (uint32_t i = 0; i < MCX_REG_TABLE_MAX_NUM; i++) {
        if (!g_mcx_reg_table[i].in_use) {
            g_mcx_reg_table[i].in_use          = true;
            g_mcx_reg_table[i].type            = type;
            g_mcx_reg_table[i].node            = node;
            g_mcx_reg_table[i].inited          = false;
            g_mcx_reg_table[i].recv_send_cb    = NULL;
            g_mcx_reg_table[i].recv_request_cb = NULL;
            g_mcx_reg_table[i].advertised_mask = 0;
            g_mcx_reg_table[i].sync_busy       = false;
            int_unlock(lock);
            return &g_mcx_reg_table[i];
        }
    }
    int_unlock(lock);
    return NULL;
}

static void mcx_reg_gc(mcx_reg_entry_t *e)
{
    if (e != NULL) {
        uint32_t lock = int_lock();
        if (!e->inited &&
                e->recv_send_cb == NULL && e->recv_request_cb == NULL &&
                e->advertised_mask == 0 && !e->sync_busy) {
            e->in_use = false;
        }
        int_unlock(lock);
    }
}

/* Count the still-inited *business* (non-internal) type entries on a node.
 * MCX_TYPE_ALLOC_CHANNEL (the framework's implicit reply channel) is excluded
 * so callers can tell when the only remaining reference is the internal one. */
static uint32_t mcx_reg_count_inited_business(mcx_node_id_t node)
{
    uint32_t cnt = 0;
    uint32_t lock = int_lock();
    for (uint32_t i = 0; i < MCX_REG_TABLE_MAX_NUM; i++) {
        if (g_mcx_reg_table[i].in_use &&
                g_mcx_reg_table[i].inited &&
                g_mcx_reg_table[i].node == node &&
                g_mcx_reg_table[i].type != MCX_TYPE_ALLOC_CHANNEL) {
            cnt++;
        }
    }
    int_unlock(lock);
    return cnt;
}

#if MCX_HAS_OS
static osMessageQueueId_t g_mcx_mail_msg_tid;
static osThreadId_t mcx_thread_tid;
static void mcx_thread(void *argument);
#else
static mcx_mailbox_t mailbox_msg_buffer[MCX_MAILBOX_MSG_MAX_NUMBER] = {0};
static volatile uint32_t mailbox_head = 0;
static volatile uint32_t mailbox_tail = 0;
static void mcx_mailbox_dispatch_one(const mcx_mailbox_t *mail_msg);

static HWTIMER_ID        g_mcx_hwtimer_id;
static volatile bool     g_mcx_hwtimer_running;
static volatile uint32_t g_mcx_pending;
static void _mcx_hwtimer_cb(void *param);
#endif

static bool mcx_is_valid_node(mcx_node_id_t node)
{
    return node < MCX_NODE_QTY;
}

static bool mcx_is_valid_type(mcx_type_t type)
{
    (void)type;
    return true;
}

static bool mcx_is_valid_message(const mcx_message_t *msg)
{
    if (msg == NULL) {
        return false;
    }

    if (!mcx_is_valid_type((mcx_type_t)msg->type)) {
        return false;
    }

    if (!mcx_is_valid_node(msg->dst_node)) {
        return false;
    }

    return true;
}

static mcx_status_t mcx_check_api_ready(void)
{
    if (!g_mcx_inited) {
        return MCX_ERR_NOT_INIT;
    }

    return MCX_OK;
}

static mcx_status_t mcx_check_type_node_param(mcx_type_t type, mcx_node_id_t node)
{
    if (!mcx_is_valid_type(type) || !mcx_is_valid_node(node)) {
        return MCX_ERR_INVALID_PARAM;
    }

    return MCX_OK;
}

bool mcx_check_type_init(mcx_type_t type, mcx_node_id_t dst_node)
{
    mcx_reg_entry_t *e;
    bool inited;

    if (!mcx_is_valid_type(type) || !mcx_is_valid_node(dst_node)) {
        return false;
    }

    uint32_t lock = int_lock();
    e = mcx_reg_find(type, dst_node);
    inited = (e != NULL) && e->inited;
    int_unlock(lock);
    return inited;
}

static mcx_status_t mcx_check_send_param(mcx_type_t type,
                        mcx_node_id_t dst_node,
                        const uint8_t *ptr,
                        uint16_t len)
{
    mcx_status_t ret;

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        return ret;
    }

    ret = mcx_check_type_node_param(type, dst_node);
    if (ret != MCX_OK) {
        return ret;
    }

    if (len > 0 && ptr == NULL) {
        return MCX_ERR_INVALID_PARAM;
    }

    if (!mcx_node_check_useful(dst_node)) {
        return MCX_ERR_INVALID_PARAM;
    }

    if (!mcx_check_type_init(type, dst_node)) {
        return MCX_ERR_NOT_INIT;
    }

    return MCX_OK;
}

static int32_t mcx_find_async_request_context(uint32_t sequence)
{
    uint32_t lock;
    int32_t index = -1;

    /* Protect against concurrent mcx_cancel() / context allocation. */
    lock = int_lock();
    for (uint32_t i = 0; i < MCX_REQUEST_CONTEXT_MAX_NUM; i++) {
        if (g_async_request_contexts[i].in_use && g_async_request_contexts[i].sequence == sequence) {
            index = (int32_t)i;
            break;
        }
    }
    int_unlock(lock);

    return index;
}

static int32_t mcx_find_free_async_request_context(void)
{
    uint32_t lock;
    int32_t index = -1;

    /* Atomically reserve a free slot. */
    lock = int_lock();
    for (uint32_t i = 0; i < MCX_REQUEST_CONTEXT_MAX_NUM; i++) {
        if (!g_async_request_contexts[i].in_use) {
            g_async_request_contexts[i].in_use = true;
            g_async_request_contexts[i].cancelled = false;
            index = (int32_t)i;
            break;
        }
    }
    int_unlock(lock);

    return index;
}

static void mcx_release_async_request_context(uint32_t index)
{
    uint32_t lock;

    if (index >= MCX_REQUEST_CONTEXT_MAX_NUM) {
        return;
    }

    /* Protect against concurrent dispatch / cancel access. */
    lock = int_lock();
    g_async_request_contexts[index].in_use = false;
    g_async_request_contexts[index].cancelled = false;
    g_async_request_contexts[index].sequence = 0;
    g_async_request_contexts[index].cb = NULL;
    g_async_request_contexts[index].user_data = NULL;
    g_async_request_contexts[index].req = NULL;
    int_unlock(lock);
}

static inline void _mcx_mailbox_init(void)
{
#if MCX_HAS_OS
    g_mcx_mail_msg_tid = osMessageQueueNew(MCX_MAILBOX_MSG_MAX_NUMBER, sizeof(mcx_mailbox_t), NULL);
    ASSERT(g_mcx_mail_msg_tid != NULL, "mcx mailbox init failed");
#else
    memset(mailbox_msg_buffer, 0, sizeof(mailbox_msg_buffer));
    mailbox_head = 0;
    mailbox_tail = 0;
#endif
}

static mcx_status_t _mcx_mailbox_put(mcx_mailbox_t *mail_msg)
{
#if MCX_HAS_OS
    if (osMessageQueuePut(g_mcx_mail_msg_tid, mail_msg, 0U, 0U) != osOK) {
        return MCX_ERR_BUSY;
    }
#else
    uint32_t next;
    uint32_t lock = int_lock();
    next = (mailbox_tail + 1) % MCX_MAILBOX_MSG_MAX_NUMBER;
    if (next == mailbox_head) {
        int_unlock(lock);
        return MCX_ERR_BUSY;
    }
    mailbox_msg_buffer[mailbox_tail] = *mail_msg;
    mailbox_tail = next;
    g_mcx_pending = 1;
    int_unlock(lock);
#endif

    return MCX_OK;
}

#if !MCX_HAS_OS
static bool _mcx_mailbox_get(mcx_mailbox_t *out)
{
    uint32_t lock = int_lock();
    if (mailbox_head == mailbox_tail) {
        int_unlock(lock);
        return false;
    }
    *out = mailbox_msg_buffer[mailbox_head];
    mailbox_head = (mailbox_head + 1) % MCX_MAILBOX_MSG_MAX_NUMBER;
    int_unlock(lock);
    return true;
}
#endif

static inline void _mcx_thread_init(void)
{
#if MCX_HAS_OS
    osThreadAttr_t attr = {0};
    attr.name       = "mcx";
    attr.priority   = osPriorityHigh;
    attr.stack_size = MCX_THREAD_STACK_SIZE;
    mcx_thread_tid = osThreadNew((osThreadFunc_t)mcx_thread, NULL, &attr);
    ASSERT(mcx_thread_tid != NULL, "mcx thread init failed");
#else
    if (g_mcx_hwtimer_id == NULL) {
        g_mcx_hwtimer_id = hwtimer_alloc(_mcx_hwtimer_cb, NULL);
        ASSERT(g_mcx_hwtimer_id != NULL, "mcx hwtimer alloc failed");
    }
    g_mcx_pending = 0;
    g_mcx_hwtimer_running = true;
    /* hwtimer_start() takes ticks, not microseconds. */
    hwtimer_start(g_mcx_hwtimer_id, US_TO_TICKS(MCX_HWTIMER_PERIOD_US));
#endif
}

static inline mcx_message_t *_mcx_message_alloc(uint32_t type, mcx_node_id_t dst_node,
    uint32_t payload_len, uint32_t extension_len)
{
    /* Layout: [mcx_message_t header][extension][payload].
     * payload = (uint8_t *)msg->extension + msg->extension_len */
    mcx_message_t *msg = (mcx_message_t *)mcx_heap_malloc(
        sizeof(mcx_message_t) + extension_len + payload_len);
    if (msg == NULL) {
        MCX_LOG_W("alloc msg fail: %d, free: %d",
            sizeof(mcx_message_t) + extension_len + payload_len, mcx_heap_get_free_size());
        return NULL;
    }

    msg->type = type;
    msg->dst_node = dst_node;
    msg->payload_len = payload_len;
    msg->extension_len = extension_len;

    return msg;
}

static inline void _mcx_message_free(mcx_message_t *msg)
{
    mcx_heap_free(msg);
}

static mcx_status_t _mcx_received_callback(const mcx_message_t *msg)
{
    mcx_mailbox_t mail_msg;
    mcx_message_t *msg_copy;

    if (!mcx_is_valid_message(msg) || !mcx_is_valid_node(msg->src_node)) {
        return MCX_ERR_INVALID_PARAM;
    }

    if (msg->magic != MCX_MSG_MAGIC) {
        MCX_LOG_E("mcx recv DROP | bad magic         | magic=0x%x src=%02u", (unsigned)msg->magic, (unsigned)msg->src_node);
        return MCX_ERR_INVALID_PARAM;
    }

    mcx_log_message("recv callback", msg);

    /* Copy the transport buffer into the mcx heap so it stays valid after this
     * callback returns, then dispatch asynchronously in thread context. This
     * allows the user receive callback to call mcx_send/mcx_request without
     * deadlocking against the transport send lock held in RX context. */
    msg_copy = (mcx_message_t *)mcx_heap_malloc(mcx_message_get_size(msg));
    if (msg_copy == NULL) {
        MCX_LOG_E("mcx recv DROP | no mem copy      | type=%03u src=%02u seq=%04u",
                  (unsigned)msg->type, (unsigned)msg->src_node, (unsigned)msg->sequence);
        return MCX_ERR_NO_MEM;
    }
    memcpy(msg_copy, msg, mcx_message_get_size(msg));

    mail_msg.msg = msg_copy;
    mail_msg.cb = NULL;
    mail_msg.user_data = NULL;
    mail_msg.context_index = -1;

    if (msg->flags & MCX_FLAG_RESPONSE) {
        mail_msg.type = MCX_MAILBOX_RECV_RESPONSE;
    } else if (msg->flags & (MCX_FLAG_REQ_SYNC | MCX_FLAG_REQ_ASYNC)) {
        mail_msg.type = MCX_MAILBOX_RECV_REQ;
    } else {
        mail_msg.type = MCX_MAILBOX_RECV_SEND;
    }

    if (_mcx_mailbox_put(&mail_msg) != MCX_OK) {
        MCX_LOG_E("mcx recv DROP | mailbox full     | type=%03u src=%02u seq=%04u",
                  (unsigned)msg->type, (unsigned)msg->src_node, (unsigned)msg->sequence);
        _mcx_message_free(msg_copy);
        return MCX_ERR_BUSY;
    }

    return MCX_OK;
}

static void _mcx_type_alloc_service_start(void);
static mcx_status_t _mcx_type_init_impl(mcx_type_t type, mcx_node_id_t dst_node);

void mcx_init(void)
{
    if (g_mcx_inited) {
        return;
    }

    MCX_LOG_I("Node:%d, MCX Framework Version: %u.%u.%u",
        MCX_LOCAL_NODE, MCX_VERSION_MAJOR, MCX_VERSION_MINOR, MCX_VERSION_PATCH);
    mcx_heap_init();
    mcx_node_init();
    mcx_transport_init();

    _mcx_mailbox_init();
    _mcx_thread_init();
    mcx_transport_register_recv_cb(_mcx_received_callback);
    g_mcx_inited = true;

    _mcx_type_alloc_service_start();

#ifdef MCX_DSP_NODE
    /* DSP: init the alloc channel to master so internal send paths (reg
     * notify, type alloc) never trigger _mcx_type_init_impl. DSP-side
     * _mcx_type_init_impl does not call mcx_node_open, so this is safe. */
    _mcx_type_init_impl(MCX_TYPE_ALLOC_CHANNEL, mcx_node_get_master());
#endif
}

/* ---- Dynamic type allocation (master-arbitrated) ---- */

typedef struct {
    bool       in_use;
    mcx_type_t type;
    char       name[MCX_TYPE_NAME_MAX_LEN];
} mcx_type_alloc_entry_t;

#ifndef MCX_DSP_NODE
/* Master-only: the authoritative name->type table. */
static mcx_type_alloc_entry_t g_mcx_type_alloc_table[MCX_TYPE_ALLOC_MAX_NUM] = {0};

/* Master-only: per-DSP registration presence, consulted before sending. */
typedef struct {
    bool          in_use;
    mcx_type_t    type;
    mcx_node_id_t node;
    uint8_t       cb_mask;
} mcx_reg_presence_t;

static mcx_reg_presence_t g_mcx_reg_presence[MCX_REG_TABLE_MAX_NUM] = {0};

#define MCX_ALLOC_SEEN_BYTES  (((MCX_TYPE_ALLOC_MAX_NUM) + 7u) / 8u)
static uint8_t g_mcx_alloc_seen[MCX_NODE_QTY][MCX_ALLOC_SEEN_BYTES] = {0};

static bool _mcx_alloc_seen_index(mcx_type_t type, uint32_t *out_idx)
{
    uint32_t idx;

    if ((uint32_t)type < MCX_TYPE_ALLOC_BASE) {
        return false;
    }
    idx = (uint32_t)type - MCX_TYPE_ALLOC_BASE;
    if (idx >= (uint32_t)MCX_TYPE_ALLOC_MAX_NUM) {
        return false;
    }
    *out_idx = idx;
    return true;
}

static bool _mcx_alloc_seen_test(mcx_node_id_t node, mcx_type_t type)
{
    uint32_t idx;
    bool     seen;
    uint32_t lock;

    if (!mcx_is_valid_node(node) || !_mcx_alloc_seen_index(type, &idx)) {
        return false;
    }

    lock = int_lock();
    seen = (g_mcx_alloc_seen[node][idx >> 3] & (uint8_t)(1u << (idx & 7u))) != 0u;
    int_unlock(lock);
    return seen;
}

static void _mcx_alloc_seen_mark(mcx_node_id_t node, mcx_type_t type)
{
    uint32_t idx;
    uint32_t lock;

    if (!mcx_is_valid_node(node) || !_mcx_alloc_seen_index(type, &idx)) {
        return;
    }

    lock = int_lock();
    g_mcx_alloc_seen[node][idx >> 3] |= (uint8_t)(1u << (idx & 7u));
    int_unlock(lock);
}

static void _mcx_alloc_seen_reset(mcx_node_id_t node)
{
    uint32_t lock;

    if (!mcx_is_valid_node(node)) {
        return;
    }

    lock = int_lock();
    memset(g_mcx_alloc_seen[node], 0, MCX_ALLOC_SEEN_BYTES);
    int_unlock(lock);
}

static void _mcx_reg_presence_set(mcx_type_t type, mcx_node_id_t node,
                                  mcx_reg_kind_t kind, bool registered)
{
    uint8_t  bit;
    int      free_idx = -1;
    int      hit_idx  = -1;
    bool     dropped  = false;
    bool     added    = false;
    bool     full     = false;
    uint32_t lock;
    int      i;
    POSSIBLY_UNUSED int slot = -1;

    if ((unsigned)kind >= (unsigned)MCX_REG_KIND_QTY) {
        MCX_LOG_E("mcx presence | bad kind        | kind=%u qty=%u type=%03u node=%02u",
                  (unsigned)kind, (unsigned)MCX_REG_KIND_QTY,
                  (unsigned)type, (unsigned)node);
        return;
    }
    bit = (uint8_t)(1u << (unsigned)kind);

    lock = int_lock();
    for (i = 0; i < MCX_REG_TABLE_MAX_NUM; i++) {
        if (g_mcx_reg_presence[i].in_use) {
            if (g_mcx_reg_presence[i].type == type &&
                    g_mcx_reg_presence[i].node == node) {
                hit_idx = i;
                break;
            }
        } else if (free_idx < 0) {
            free_idx = i;
        }
    }

    if (hit_idx >= 0) {
        slot = hit_idx;
        if (registered) {
            g_mcx_reg_presence[hit_idx].cb_mask |= bit;
        } else {
            g_mcx_reg_presence[hit_idx].cb_mask &= (uint8_t)~bit;
            if (g_mcx_reg_presence[hit_idx].cb_mask == 0u) {
                g_mcx_reg_presence[hit_idx].in_use = false;
                dropped = true;
            }
        }
    } else if (registered) {
        if (free_idx >= 0) {
            slot = free_idx;
            g_mcx_reg_presence[free_idx].type    = type;
            g_mcx_reg_presence[free_idx].node    = node;
            g_mcx_reg_presence[free_idx].cb_mask = bit;
            g_mcx_reg_presence[free_idx].in_use  = true;
            added = true;
        } else {
            full = true;
        }
    }
    int_unlock(lock);

    if (full) {
        MCX_LOG_E("mcx reg presence table full (MCX_REG_TABLE_MAX_NUM=%d)", MCX_REG_TABLE_MAX_NUM);
    } else if (added) {
        MCX_LOG_D("mcx presence | add             | type=%03u node=%02u kind=%u slot=%d",
                  (unsigned)type, (unsigned)node, (unsigned)kind, slot);
    } else if (dropped) {
        MCX_LOG_D("mcx presence | clear           | type=%03u node=%02u kind=%u slot=%d",
                  (unsigned)type, (unsigned)node, (unsigned)kind, slot);
    }
}

static void _mcx_reg_presence_clear_node(mcx_node_id_t node)
{
    uint32_t cleared = 0;
    uint32_t lock;
    int      i;

    lock = int_lock();
    for (i = 0; i < MCX_REG_TABLE_MAX_NUM; i++) {
        if (g_mcx_reg_presence[i].in_use && g_mcx_reg_presence[i].node == node) {
            g_mcx_reg_presence[i].in_use  = false;
            g_mcx_reg_presence[i].cb_mask = 0u;
            cleared++;
        }
    }
    int_unlock(lock);

    _mcx_alloc_seen_reset(node);

    if (cleared != 0u) {
        MCX_LOG_I("mcx presence | clear node      | node=%02u entries=%u",
                  (unsigned)node, (unsigned)cleared);
    }
}

static bool _mcx_reg_presence_get(mcx_type_t type, mcx_node_id_t node,
                                  mcx_reg_kind_t kind)
{
    uint8_t  bit;
    bool     present = false;
    uint32_t lock;
    int      i;

    if ((unsigned)kind >= (unsigned)MCX_REG_KIND_QTY) {
        return false;
    }
    bit = (uint8_t)(1u << (unsigned)kind);

    lock = int_lock();
    for (i = 0; i < MCX_REG_TABLE_MAX_NUM; i++) {
        if (g_mcx_reg_presence[i].in_use &&
                g_mcx_reg_presence[i].type == type &&
                g_mcx_reg_presence[i].node == node) {
            present = (g_mcx_reg_presence[i].cb_mask & bit) != 0u;
            break;
        }
    }
    int_unlock(lock);
    return present;
}

static void _mcx_reg_presence_note_alloc(mcx_node_id_t node, mcx_type_t type,
                                         const char *name)
{
    if (!mcx_is_valid_node(node) || node == MCX_LOCAL_NODE) {
        return;
    }

    if (_mcx_alloc_seen_test(node, type)) {
        MCX_LOG_W("mcx type alloc | peer RESTARTED   | node=%02u type=%03u name='%s'",
                  (unsigned)node, (unsigned)type, name != NULL ? name : "?");
        _mcx_reg_presence_clear_node(node);
    }

    _mcx_alloc_seen_mark(node, type);
}
#else
/* DSP-only: cache of names already resolved, to avoid re-issuing IPC. */
static mcx_type_alloc_entry_t g_mcx_type_alloc_cache[MCX_TYPE_ALLOC_MAX_NUM] = {0};
#endif

/* Block until @p node reports opened, up to @p timeout_ms.
 * DSP cores have stub node_ops (ASSERT), so skip the wait: the master is
 * always up by the time a DSP sends. */
static mcx_status_t _mcx_node_wait_opened(mcx_node_id_t node, uint32_t timeout_ms)
{
#ifdef MCX_DSP_NODE
    (void)node; (void)timeout_ms;
    return MCX_OK;
#else
    uint32_t waited = 0;

    while (!mcx_node_is_opened(node)) {
        if (waited >= timeout_ms) {
            MCX_LOG_E("mcx node wait | TIMEOUT | node=%02u waited=%ums timeout=%ums",
                      (unsigned)node, (unsigned)waited, (unsigned)timeout_ms);
            return MCX_ERR_TIMEOUT;
        }
#if MCX_HAS_OS
        osDelay(MCX_NODE_WAIT_POLL_MS);
#else
        /* Bare-metal: pump mailbox so peer-side open completion (and any
         * other inbound traffic) can be dispatched in-thread. */
        mcx_run();
        hal_sys_timer_delay_us(MCX_NODE_WAIT_POLL_MS * 1000);
#endif
        waited += MCX_NODE_WAIT_POLL_MS;
    }
    return MCX_OK;
#endif
}

/* On master: wait for peer readiness on this (type,kind). Readiness requires
 * an open channel and the matching receive callback. DSP: no-op. */
#ifdef MCX_DSP_NODE
static inline mcx_status_t _mcx_check_peer_registered(mcx_type_t type, mcx_node_id_t dst_node,
                                                      mcx_reg_kind_t kind)
{
    (void)type; (void)dst_node; (void)kind;
    return MCX_OK;
}
#else
static mcx_status_t _mcx_check_peer_registered(mcx_type_t type, mcx_node_id_t dst_node,
                                               mcx_reg_kind_t kind)
{
    uint32_t waited = 0;

    if (type == MCX_TYPE_ALLOC_CHANNEL || dst_node == g_mcx_node) {
        return MCX_OK;
    }

    while (!_mcx_reg_presence_get(type, dst_node, kind)) {
        if (waited >= MCX_REG_WAIT_TIMEOUT_MS) {
            MCX_LOG_E("mcx send DROP | peer not reg      | type=%03u dst=%02u kind=%u (timeout %ums)",
                      (unsigned)type, (unsigned)dst_node, (unsigned)kind, (unsigned)MCX_REG_WAIT_TIMEOUT_MS);
            return MCX_ERR_PEER_NOT_REG;
        }
#if MCX_HAS_OS
        osDelay(MCX_REG_WAIT_POLL_MS);
#else
        /* Bare-metal: peer's REG_NOTIFY arrives via the mailbox; pump it so
         * the wait can make progress instead of deadlocking. */
        mcx_run();
        hal_sys_timer_delay_us(MCX_REG_WAIT_POLL_MS * 1000);
#endif
        waited += MCX_REG_WAIT_POLL_MS;
    }
    return MCX_OK;
}
#endif

/* Send-path readiness gate: peer node-open wait where applicable, plus peer
 * readiness for this (type,callback kind). */
static mcx_status_t _mcx_check_send_ready(mcx_type_t type, mcx_node_id_t dst_node,
                                          mcx_reg_kind_t kind)
{
    mcx_status_t ret = _mcx_node_wait_opened(dst_node, MCX_NODE_WAIT_TIMEOUT_MS);
    if (ret != MCX_OK) {
        return ret;
    }
    return _mcx_check_peer_registered(type, dst_node, kind);
}

#ifdef MCX_DSP_NODE
/* Bounded wait for a type channel to become inited without initializing it
 * from the send path. Current DSP users wait for the allocation channel,
 * which is initialized by mcx_init(). */
static mcx_status_t _mcx_wait_type_init(mcx_type_t type, mcx_node_id_t dst_node,
                                        uint32_t timeout_ms)
{
    uint32_t waited = 0;
    while (!mcx_check_type_init(type, dst_node)) {
        if (waited >= timeout_ms) {
            return MCX_ERR_NOT_INIT;
        }
#if MCX_HAS_OS
        osDelay(MCX_NODE_WAIT_POLL_MS);
#else
        /* Bare-metal: mcx_open() may be running in a nested mailbox dispatch
         * (e.g. master handling a peer's TYPE_ALLOC request that triggers
         * open on this side). Pump so that path can advance. */
        mcx_run();
        hal_sys_timer_delay_us(MCX_NODE_WAIT_POLL_MS * 1000);
#endif
        waited += MCX_NODE_WAIT_POLL_MS;
    }
    return MCX_OK;
}
#endif

static mcx_status_t _mcx_type_name_check(const char *name)
{
    size_t i;

    if (name == NULL || name[0] == '\0') {
        return MCX_ERR_TYPE_NAME;
    }
    for (i = 0; i < MCX_TYPE_NAME_MAX_LEN; i++) {
        if (name[i] == '\0') {
            return MCX_OK;
        }
    }
    return MCX_ERR_TYPE_NAME; /* not NUL-terminated within the bound */
}

#ifndef MCX_DSP_NODE
/* Master-side: resolve name to its existing type or reserve a fresh one. */
static mcx_status_t _mcx_type_alloc_local(const char *name, mcx_type_t *out_type)
{
    int free_idx = -1;
    int i;
    uint32_t lock = int_lock();

    for (i = 0; i < MCX_TYPE_ALLOC_MAX_NUM; i++) {
        if (g_mcx_type_alloc_table[i].in_use) {
            if (strncmp(g_mcx_type_alloc_table[i].name, name, MCX_TYPE_NAME_MAX_LEN) == 0) {
                *out_type = g_mcx_type_alloc_table[i].type;
                int_unlock(lock);
                return MCX_OK;
            }
        } else if (free_idx < 0) {
            free_idx = i;
        }
    }

    if (free_idx < 0) {
        int_unlock(lock);
        MCX_LOG_E("mcx type alloc table full (MCX_TYPE_ALLOC_MAX_NUM=%d)", MCX_TYPE_ALLOC_MAX_NUM);
        return MCX_ERR_TYPE_FULL;
    }

    g_mcx_type_alloc_table[free_idx].type = (mcx_type_t)(MCX_TYPE_ALLOC_BASE + free_idx);
    strncpy(g_mcx_type_alloc_table[free_idx].name, name, MCX_TYPE_NAME_MAX_LEN - 1);
    g_mcx_type_alloc_table[free_idx].name[MCX_TYPE_NAME_MAX_LEN - 1] = '\0';
    g_mcx_type_alloc_table[free_idx].in_use = true;

    *out_type = g_mcx_type_alloc_table[free_idx].type;
    int_unlock(lock);
    MCX_LOG_I("mcx type alloc | assigned         | name='%s' type=%03u", name, (unsigned)*out_type);
    return MCX_OK;
}

/* Master-side request handler for MCX_MASTER_OP_TYPE_ALLOC. */
static void _mcx_type_alloc_request_cb(void *response_ctx, void *ptr, uint32_t len)
{
    mcx_type_alloc_req_t req = {0};
    mcx_type_alloc_rsp_t rsp = {0};
    mcx_type_t type = 0;
    mcx_response_context_t *ctx = (mcx_response_context_t *)response_ctx;

    /* The sub-core may be opened by applications other than mcpp/mcx, so the
     * master-side alloc channel might not have been init'd by a business
     * mcx_open() yet. Do NOT wait for it (would time out) and do NOT init it
     * here (would either bump the node refcount via mcx_node_open, or set
     * e->inited without a matching mcx_node_open and break the refcount
     * pairing on later business mcx_open/mcx_close). Instead, mcx_respond
     * skips the channel-init check for MCX_TYPE_ALLOC_CHANNEL so the response
     * is sent directly over the already-established transport. */

    if (ptr != NULL && len >= sizeof(req)) {
        /* Tolerate a longer payload (newer requester protocol) but warn: this
         * master only parses the fields it knows, extra bytes are ignored. */
        if (len != sizeof(req)) {
            MCX_LOG_W("mcx type alloc | len mismatch     | got=%04u expect=%04u (proto ver? extra bytes ignored)",
                      (unsigned)len, (unsigned)sizeof(req));
        }
        memcpy(&req, ptr, sizeof(req));
        req.name[MCX_TYPE_NAME_MAX_LEN - 1] = '\0';
        rsp.status = _mcx_type_name_check(req.name);
        if (rsp.status == MCX_OK) {
            rsp.status = _mcx_type_alloc_local(req.name, &type);
            rsp.type = (uint8_t)type;
            if (rsp.status == MCX_OK && ctx != NULL) {
                _mcx_reg_presence_note_alloc((mcx_node_id_t)ctx->dst_node, type, req.name);
            }
        }
    } else {
        /* Too short (or NULL): cannot safely parse the request header. */
        MCX_LOG_W("mcx type alloc | bad payload      | got=%04u need=%04u buf=%p",
                  (unsigned)len, (unsigned)sizeof(req), ptr);
        rsp.status = MCX_ERR_TYPE_NAME;
    }

    {
        mcx_status_t rst = MCX_OK;
        mcx_respond(response_ctx, (const uint8_t *)&rsp, (uint16_t)sizeof(rsp), &rst);
        if (rst != MCX_OK) {
            MCX_LOG_E("mcx type alloc | respond fail     | type=%03u dst=%02u rsp.status=%d (%d)",
                      (unsigned)rsp.type,
                      (ctx != NULL) ? (unsigned)ctx->dst_node : 0u, rsp.status, rst);
        } else {
            MCX_LOG_D("mcx type alloc | respond ok       | type=%03u dst=%02u rsp.status=%d",
                      (unsigned)rsp.type,
                      (ctx != NULL) ? (unsigned)ctx->dst_node : 0u, rsp.status);
        }
    }
}

/* Master-side one-way handler for MCX_MASTER_OP_REG_NOTIFY. */
static void _mcx_reg_notify_recv_cb(void *buf, uint32_t len)
{
    mcx_reg_notify_t note = {0};
    uint32_t copy_len;

    if (buf == NULL || len < MCX_REG_NOTIFY_LEN_V0) {
        MCX_LOG_E("mcx reg notify | bad payload      | len=%04u need>=%04u buf=%p",
                  (unsigned)len, (unsigned)MCX_REG_NOTIFY_LEN_V0, buf);
        return;
    }
    copy_len = (len < (uint32_t)sizeof(note)) ? len : (uint32_t)sizeof(note);
    memcpy(&note, buf, copy_len);
    if (note.op != MCX_MASTER_OP_REG_NOTIFY) {
        MCX_LOG_E("mcx reg notify | unexpected op    | op=%u want=%u",
                  (unsigned)note.op, (unsigned)MCX_MASTER_OP_REG_NOTIFY);
        return;
    }

    if (len < MCX_REG_NOTIFY_LEN_V1) {
        mcx_reg_kind_t k;

        MCX_LOG_W("mcx reg notify | legacy V0 payload | type=%03u node=%02u len=%04u",
                  (unsigned)note.type, (unsigned)note.node, (unsigned)len);
        for (k = (mcx_reg_kind_t)0; k < MCX_REG_KIND_QTY; k++) {
            _mcx_reg_presence_set((mcx_type_t)note.type,
                                  (mcx_node_id_t)note.node,
                                  k,
                                  note.registered != 0);
        }
        return;
    }

    if (note.kind >= (uint8_t)MCX_REG_KIND_QTY) {
        MCX_LOG_E("mcx reg notify | bad kind         | kind=%u qty=%u type=%03u node=%02u ver=%u",
                  (unsigned)note.kind, (unsigned)MCX_REG_KIND_QTY,
                  (unsigned)note.type, (unsigned)note.node, (unsigned)note.ver);
        return;
    }

    _mcx_reg_presence_set((mcx_type_t)note.type,
                          (mcx_node_id_t)note.node,
                          (mcx_reg_kind_t)note.kind,
                          note.registered != 0);
    MCX_LOG_D("mcx reg notify | recv            | type=%03u node=%02u kind=%u registered=%u ver=%u",
              (unsigned)note.type, (unsigned)note.node,
              (unsigned)note.kind, (unsigned)note.registered, (unsigned)note.ver);
}
#endif /* !MCX_DSP_NODE */

/* Start the allocation service: master registers its handler; DSP is a no-op. */
static void _mcx_type_alloc_service_start(void)
{
#ifndef MCX_DSP_NODE
    /* Handlers are matched by (type, src_node), so bind them per DSP peer. */
#define MCX_LINK(node_a, node_b, node_ops, transport_ops)                      \
    do {                                                                       \
        mcx_status_t   st = MCX_OK;                                            \
        mcx_endpoint_t ep =                                                    \
            mcx_endpoint_get(MCX_PEER_NODE(node_a, node_b),                    \
                             MCX_TYPE_ALLOC_CHANNEL, &st);                     \
        if (st != MCX_OK) {                                                    \
            MCX_LOG_E("mcx type alloc: endpoint_get(peer) failed (%d)", st);   \
            break;                                                             \
        }                                                                      \
        mcx_recv_request_register(ep, _mcx_type_alloc_request_cb, &st);        \
        if (st != MCX_OK) {                                                    \
            MCX_LOG_E("mcx type alloc: register handler failed (%d)", st);     \
        }                                                                      \
        mcx_recv_send_register(ep, _mcx_reg_notify_recv_cb, &st);              \
        if (st != MCX_OK) {                                                    \
            MCX_LOG_E("mcx reg notify: register handler failed (%d)", st);     \
        }                                                                      \
    } while (0);
#include "mcx_link_table.h"
#undef MCX_LINK
#endif
}

static mcx_status_t _mcx_type_init_impl(mcx_type_t type, mcx_node_id_t dst_node)
{
    mcx_status_t ret;
    mcx_reg_entry_t *e;

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        return ret;
    }

    ret = mcx_check_type_node_param(type, dst_node);
    if (ret != MCX_OK) {
        return ret;
    }

    if (!mcx_node_check_useful(dst_node)) {
        MCX_LOG_W("dst_node %d is not useful, please check macro definition", dst_node);
        return MCX_ERR_INVALID_PARAM;
    }

    e = mcx_reg_get_or_create(type, dst_node);
    if (e == NULL) {
        MCX_LOG_E("type_init | reg table FULL  | node=%02u type=%03u max=%d",
                  (unsigned)dst_node, (unsigned)type, MCX_REG_TABLE_MAX_NUM);
        return MCX_ERR_ENDP_LIMIT;
    }

    if (e->inited) {
        return MCX_OK;
    }

#ifdef MCX_DSP_NODE
    e->inited = true;
    return MCX_OK;
#endif

#ifndef MCX_DSP_NODE
    bool was_opened = mcx_node_is_opened(dst_node);
    /* Core not running: clear presence before opening the channel,
     * so a fast peer registration won't be wiped by a late clear. */
    if (!was_opened) {
        _mcx_reg_presence_clear_node(dst_node);
    }
#endif

    ret = mcx_node_open(dst_node);
    if (ret != MCX_OK) {
        MCX_LOG_E("type_init | node_open FAIL | node=%02u type=%03u status=%d",
                  (unsigned)dst_node, (unsigned)type, (int)ret);
        mcx_reg_gc(e);
        return ret;
    }

#ifndef MCX_DSP_NODE
    /* TOCTOU: core was running before open but debounce fired and shut it
     * down, then open rebooted it. Clear presence for the fresh boot. */
    if (was_opened && !mcx_node_is_opened(dst_node)) {
        _mcx_reg_presence_clear_node(dst_node);
    }
#endif

    /* mcx_open() does not block for peer boot; use mcx_wait_opened() or the
     * master data-send/request fallback waits. */
    e->inited = true;
    return MCX_OK;
}

static mcx_status_t _mcx_type_deinit_impl(mcx_type_t type, mcx_node_id_t dst_node)
{
    mcx_status_t ret;

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        return ret;
    }

    ret = mcx_check_type_node_param(type, dst_node);
    if (ret != MCX_OK) {
        return ret;
    }

    if (!mcx_node_check_useful(dst_node)) {
        return MCX_ERR_INVALID_PARAM;
    }

    {
        mcx_reg_entry_t *e;
        uint32_t lock = int_lock();
        e = mcx_reg_find(type, dst_node);
        if (e == NULL || !e->inited) {
            int_unlock(lock);
            return MCX_OK;
        }

        e->inited = false;
        mcx_reg_gc(e);
        int_unlock(lock);
    }

#ifdef MCX_DSP_NODE
    return MCX_OK;
#endif

    /* Auto-release the framework's internal alloc channel (MCX_TYPE_ALLOC_CHANNEL).
     * It is opened implicitly during type-alloc and holds one extra node reference
     * that no business code ever closes. When the last *business* type on this node
     * is being deinited and the only remaining inited reference is the internal
     * alloc channel, release it here so the node refcount can reach 0 and the core
     * can actually power off. Guard with type != MCX_TYPE_ALLOC_CHANNEL to avoid
     * recursing into ourselves. */
    if (type != MCX_TYPE_ALLOC_CHANNEL) {
        uint32_t biz = mcx_reg_count_inited_business(dst_node);
        mcx_reg_entry_t *alloc_e = mcx_reg_find(MCX_TYPE_ALLOC_CHANNEL, dst_node);
        if (biz == 0 && alloc_e != NULL && alloc_e->inited) {
            MCX_LOG_I("type_deinit | ALLOC RELEASE  | node=%02u (last business type closed, freeing internal type=%03u)",
                      (unsigned)dst_node, (unsigned)MCX_TYPE_ALLOC_CHANNEL);
            (void)_mcx_type_deinit_impl(MCX_TYPE_ALLOC_CHANNEL, dst_node);
        }
    }

    ret = mcx_node_close(dst_node);
    return ret;
}

static mcx_status_t _mcx_send_message_impl(mcx_message_t *msg)
{
    mcx_status_t ret;

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        return ret;
    }

    if (!mcx_is_valid_message(msg)) {
        return MCX_ERR_INVALID_PARAM;
    }

    if (!mcx_check_type_init((mcx_type_t)msg->type, msg->dst_node)) {
        return MCX_ERR_NOT_INIT;
    }

    msg->flags |= MCX_FLAG_SEND;
    msg->src_node = g_mcx_node;
    msg->magic = MCX_MSG_MAGIC;
    mcx_log_message("send message", msg);
    return mcx_transport_send(msg, 0);
}

static mcx_status_t _mcx_send_impl(mcx_type_t type,
                        mcx_node_id_t dst_node,
                        const uint8_t *ptr,
                        uint16_t len)
{
    mcx_message_t *msg;
    uint8_t *payload;
    mcx_status_t ret;

    ret = mcx_check_send_param(type, dst_node, ptr, len);
    if (ret != MCX_OK) {
        return ret;
    }

    if (!mcx_check_type_init(type, dst_node)) {
        return MCX_ERR_NOT_INIT;
    }

    ret = _mcx_check_send_ready(type, dst_node, MCX_REG_KIND_RECV_SEND);
    if (ret != MCX_OK) {
        return ret;
    }

    msg = _mcx_message_alloc(type, dst_node, len, 0);
    if (msg == NULL) {
        return MCX_ERR_NO_MEM;
    }

    payload = (uint8_t *)((uint8_t *)msg->extension + msg->extension_len);
    if (len > 0) {
        memcpy(payload, ptr, len);
    }
    ret = _mcx_send_message_impl(msg);
    _mcx_message_free(msg);
    return ret;
}

static mcx_status_t _mcx_send_message_async_impl(mcx_message_t *msg, mcx_message_async_cb_t async_cb, void *user_data)
{
    mcx_status_t ret;
    mcx_mailbox_t mail_msg;

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        return ret;
    }

    if (!mcx_is_valid_message(msg)) {
        return MCX_ERR_INVALID_PARAM;
    }

    if (!mcx_check_type_init((mcx_type_t)msg->type, msg->dst_node)) {
        return MCX_ERR_NOT_INIT;
    }

    ret = _mcx_check_send_ready((mcx_type_t)msg->type, msg->dst_node, MCX_REG_KIND_RECV_SEND);
    if (ret != MCX_OK) {
        return ret;
    }

    mail_msg.type = MCX_MAILBOX_SEND;
    mail_msg.msg = msg;
    mail_msg.cb = async_cb;
    mail_msg.user_data = user_data;
    mail_msg.context_index = -1;
    msg->src_node = g_mcx_node;
    msg->magic = MCX_MSG_MAGIC;
    mcx_log_message("send async enqueue", msg);
    return _mcx_mailbox_put(&mail_msg);
}

static mcx_status_t _mcx_send_async_impl(mcx_type_t type,
                        mcx_node_id_t dst_node,
                        const uint8_t *ptr,
                        uint16_t len,
                        mcx_message_async_cb_t async_cb,
                        void *user_data)
{
    mcx_message_t *msg;
    uint8_t *payload;
    mcx_status_t ret;

    ret = mcx_check_send_param(type, dst_node, ptr, len);
    if (ret != MCX_OK) {
        return ret;
    }

    msg = _mcx_message_alloc(type, dst_node, len, 0);
    if (msg == NULL) {
        return MCX_ERR_NO_MEM;
    }

    payload = (uint8_t *)((uint8_t *)msg->extension + msg->extension_len);
    if (len > 0) {
        memcpy(payload, ptr, len);
    }
    ret = _mcx_send_message_async_impl(msg, async_cb, user_data);
    if (ret != MCX_OK) {
        _mcx_message_free(msg);
    }
    return ret;
}

#ifdef MCX_DSP_NODE
/* DSP-only: best-effort one-way receive-readiness notification to the master. */
static mcx_status_t _mcx_reg_notify_master(mcx_type_t type, mcx_reg_kind_t kind, bool registered)
{
    mcx_node_id_t master;
    mcx_reg_notify_t note = {0};
    mcx_status_t ret;

    master = mcx_node_get_master();
    if (!mcx_is_valid_node(master)) {
        MCX_LOG_W("mcx reg notify | no master        | type=%03u", (unsigned)type);
        return MCX_ERR_NO_MASTER;
    }

    /* Send path: do NOT trigger _mcx_type_init_impl. The alloc channel is
     * init'd by mcx_init() on the DSP side; wait for it. */
    ret = _mcx_wait_type_init(MCX_TYPE_ALLOC_CHANNEL, master, MCX_NODE_WAIT_TIMEOUT_MS);
    if (ret != MCX_OK) {
        MCX_LOG_W("mcx reg notify | chan NOT_INIT     | type=%03u master=%02u", (unsigned)type, (unsigned)master);
        return ret;
    }

    note.op         = MCX_MASTER_OP_REG_NOTIFY;
    note.type       = (uint8_t)type;
    note.node       = (uint8_t)g_mcx_node;
    note.registered = registered ? 1u : 0u;
    note.kind       = (uint8_t)kind;
    note.ver        = MCX_REG_NOTIFY_VER;

    MCX_LOG_D("mcx reg notify | send             | type=%03u node=%02u kind=%u registered=%u -> master=%02u",
              (unsigned)type, (unsigned)g_mcx_node, (unsigned)kind, (unsigned)note.registered, (unsigned)master);

    ret = _mcx_send_impl(MCX_TYPE_ALLOC_CHANNEL, master,
                         (const uint8_t *)&note, (uint16_t)sizeof(note));
    if (ret != MCX_OK) {
        MCX_LOG_W("mcx reg notify | send fail        | type=%03u master=%02u (%d)", (unsigned)type, (unsigned)master, ret);
    }
    return ret;
}

static uint8_t _mcx_reg_kind_bit(mcx_reg_kind_t kind)
{
    return (uint8_t)(1u << (uint32_t)kind);
}

static uint8_t _mcx_reg_desired_mask(const mcx_reg_entry_t *e)
{
    uint8_t desired = 0;

    if (!e->inited) {
        return 0;
    }
    if (e->recv_request_cb != NULL) {
        desired |= _mcx_reg_kind_bit(MCX_REG_KIND_RECV_REQUEST);
    }
    if (e->recv_send_cb != NULL) {
        desired |= _mcx_reg_kind_bit(MCX_REG_KIND_RECV_SEND);
    }
    return desired;
}

/* DSP publishes readiness only after the channel is open and its callback is registered. */
static void _mcx_reg_readiness_sync(mcx_type_t type, mcx_node_id_t node)
{
    mcx_reg_entry_t *e;
    uint32_t lock;

    if (type == MCX_TYPE_ALLOC_CHANNEL) {
        return;
    }

    lock = int_lock();
    e = mcx_reg_find(type, node);
    if (e == NULL || e->sync_busy) {
        int_unlock(lock);
        return;
    }
    e->sync_busy = true;

    for (;;) {
        uint8_t desired = _mcx_reg_desired_mask(e);
        uint8_t pending = desired ^ e->advertised_mask;
        mcx_reg_kind_t kind = MCX_REG_KIND_RECV_REQUEST;
        uint8_t bit;
        bool registered;
        mcx_status_t ret;

        if (pending == 0) {
            break;
        }
        bit = _mcx_reg_kind_bit(kind);
        if ((pending & bit) == 0) {
            kind = MCX_REG_KIND_RECV_SEND;
            bit = _mcx_reg_kind_bit(kind);
        }
        registered = (desired & bit) != 0;

        int_unlock(lock);
        ret = _mcx_reg_notify_master(type, kind, registered);
        lock = int_lock();

        if (ret == MCX_OK) {
            if (registered) {
                e->advertised_mask |= bit;
            } else {
                e->advertised_mask &= (uint8_t)~bit;
            }
        } else {
            break;
        }
    }

    e->sync_busy = false;
    mcx_reg_gc(e);
    int_unlock(lock);
}
#else
static void _mcx_reg_readiness_sync(mcx_type_t type, mcx_node_id_t node)
{
    (void)type;
    (void)node;
}
#endif /* MCX_DSP_NODE */

static mcx_status_t _mcx_register_rece_send_callback_impl(mcx_type_t type, mcx_node_id_t src_node, mcx_message_recv_send_cb_t callback)
{
    mcx_status_t ret;

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        return ret;
    }

    ret = mcx_check_type_node_param(type, src_node);
    if (ret != MCX_OK) {
        return ret;
    }

    if (!mcx_node_check_useful(src_node)) {
        return MCX_ERR_INVALID_PARAM;
    }

    if (callback != NULL) {
        mcx_reg_entry_t *e;
        uint32_t lock = int_lock();
        e = mcx_reg_get_or_create(type, src_node);
        if (e == NULL) {
            int_unlock(lock);
            MCX_LOG_E("mcx reg table full (MCX_REG_TABLE_MAX_NUM=%d)", MCX_REG_TABLE_MAX_NUM);
            return MCX_ERR_ENDP_LIMIT;
        }
        /* Reject overriding a slot owned by a different callback. */
        if (e->recv_send_cb != NULL && e->recv_send_cb != callback) {
            int_unlock(lock);
            MCX_LOG_E("mcx register | recv_send busy  | type=%03u node=%02u",
                      (unsigned)type, (unsigned)src_node);
            return MCX_ERR_ENDP_INUSE;
        }
        e->recv_send_cb = callback;
        int_unlock(lock);
    } else {
        mcx_reg_entry_t *e;
        uint32_t lock = int_lock();
        e = mcx_reg_find(type, src_node);
        if (e != NULL) {
            e->recv_send_cb = NULL;
            mcx_reg_gc(e);
        }
        int_unlock(lock);
    }

    _mcx_reg_readiness_sync(type, src_node);
    return MCX_OK;
}

static mcx_status_t _mcx_request_message_impl(mcx_message_t *msg, mcx_message_t **resp_msg, uint32_t timeout_ms)
{
    mcx_status_t ret;

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        return ret;
    }

    if (!mcx_is_valid_message(msg) || resp_msg == NULL) {
        return MCX_ERR_INVALID_PARAM;
    }

    if (!mcx_check_type_init((mcx_type_t)msg->type, msg->dst_node)) {
        return MCX_ERR_NOT_INIT;
    }

    ret = _mcx_check_send_ready((mcx_type_t)msg->type, msg->dst_node, MCX_REG_KIND_RECV_REQUEST);
    if (ret != MCX_OK) {
        return ret;
    }

    msg->flags |= MCX_FLAG_REQ_SYNC;
    msg->src_node = g_mcx_node;
    msg->magic = MCX_MSG_MAGIC;
    mcx_log_message("request sync", msg);
    return mcx_transport_request(msg, resp_msg, timeout_ms);
}

static mcx_status_t _mcx_request_message_async_impl(mcx_message_t *msg,
                        mcx_message_async_cb_t async_cb,
                        void *user_data,
                        mcx_request_t *req)
{
    int32_t context_index;
    mcx_mailbox_t mail_msg;
    mcx_status_t ret;

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        return ret;
    }

    if (!mcx_is_valid_message(msg)) {
        return MCX_ERR_INVALID_PARAM;
    }

    if (!mcx_check_type_init((mcx_type_t)msg->type, msg->dst_node)) {
        return MCX_ERR_NOT_INIT;
    }

    ret = _mcx_check_send_ready((mcx_type_t)msg->type, msg->dst_node, MCX_REG_KIND_RECV_REQUEST);
    if (ret != MCX_OK) {
        return ret;
    }

    msg->flags |= MCX_FLAG_REQ_ASYNC;
    msg->src_node = g_mcx_node;
    msg->magic = MCX_MSG_MAGIC;
    mcx_log_message("request async enqueue", msg);
    context_index = mcx_find_free_async_request_context();
    if (context_index < 0) {
        return MCX_ERR_REQUEST_LIMIT;
    }

    /* Slot is already reserved (in_use=true) by mcx_find_free_async_request_context(). */
    g_async_request_contexts[context_index].cb = async_cb;
    g_async_request_contexts[context_index].user_data = user_data;
    g_async_request_contexts[context_index].req = req;

    /* Bind the caller-owned request handle (MCAPI _i convention). */
    if (req != NULL) {
        req->magic = MCX_MSG_MAGIC;
        req->state = MCX_REQUEST_STATE_PENDING;
        req->sequence = msg->sequence;
        req->context_index = context_index;
        req->result = MCX_PENDING;
        req->recv_len = 0;
    }

    mail_msg.type = MCX_MAILBOX_REQ;
    mail_msg.msg = msg;
    mail_msg.cb = async_cb;
    mail_msg.user_data = user_data;
    mail_msg.context_index = context_index;
    ret = _mcx_mailbox_put(&mail_msg);
    if (ret != MCX_OK) {
        mcx_release_async_request_context(context_index);
        if (req != NULL) {
            req->state = MCX_REQUEST_STATE_IDLE;
            req->result = ret;
        }
        return ret;
    }

    return MCX_OK;
}

static mcx_status_t _mcx_request_impl(mcx_type_t type,
                        mcx_node_id_t dst_node,
                        const uint8_t *ptr,
                        uint16_t ptr_len,
                        uint8_t *resp,
                        uint32_t *resp_len,
                        uint32_t timeout_ms)
{
    mcx_message_t *msg;
    mcx_message_t *resp_msg = NULL;
    uint8_t *payload;
    mcx_status_t ret;

    ret = mcx_check_send_param(type, dst_node, ptr, ptr_len);
    if (ret != MCX_OK) {
        return ret;
    }

    if (resp == NULL || resp_len == NULL) {
        return MCX_ERR_INVALID_PARAM;
    }

    msg = _mcx_message_alloc(type, dst_node, ptr_len, 0);
    if (msg == NULL) {
        return MCX_ERR_NO_MEM;
    }

    payload = (uint8_t *)((uint8_t *)msg->extension + msg->extension_len);
    if (ptr_len > 0) {
        memcpy(payload, ptr, ptr_len);
    }

    ret = _mcx_request_message_impl(msg, &resp_msg, timeout_ms);
    if (ret == MCX_OK) {
        if (*resp_len < resp_msg->payload_len) {
            ret = MCX_ERR_MSG_TRUNCATED;
            *resp_len = 0;
        } else {
            payload = (uint8_t *)((uint8_t *)resp_msg->extension + resp_msg->extension_len);
            memcpy(resp, payload, resp_msg->payload_len);
            *resp_len = resp_msg->payload_len;
        }
    } else {
        *resp_len = 0;
    }

    _mcx_message_free(msg);
    if (resp_msg) {
        _mcx_message_free(resp_msg);
    }

    return ret;
}

static mcx_status_t _mcx_request_async_impl(mcx_type_t type,
                        mcx_node_id_t dst_node,
                        const uint8_t *ptr,
                        uint16_t len,
                        mcx_message_async_cb_t async_cb,
                        void *user_data,
                        mcx_request_t *req)
{
    mcx_message_t *msg;
    uint8_t *payload;
    mcx_status_t ret;

    ret = mcx_check_send_param(type, dst_node, ptr, len);
    if (ret != MCX_OK) {
        return ret;
    }

    msg = _mcx_message_alloc(type, dst_node, len, 0);
    if (msg == NULL) {
        return MCX_ERR_NO_MEM;
    }

    payload = (uint8_t *)((uint8_t *)msg->extension + msg->extension_len);
    if (len > 0) {
        memcpy(payload, ptr, len);
    }
    ret = _mcx_request_message_async_impl(msg, async_cb, user_data, req);
    if (ret != MCX_OK) {
        _mcx_message_free(msg);
    }
    return ret;
}

static mcx_status_t _mcx_register_rece_request_callback_impl(mcx_type_t type,
                        mcx_node_id_t src_node,
                        mcx_message_recv_request_cb_t callback)
{
    mcx_status_t ret;

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        return ret;
    }

    ret = mcx_check_type_node_param(type, src_node);
    if (ret != MCX_OK) {
        return ret;
    }

    if (!mcx_node_check_useful(src_node)) {
        return MCX_ERR_INVALID_PARAM;
    }

    if (callback != NULL) {
        mcx_reg_entry_t *e;
        uint32_t lock = int_lock();
        e = mcx_reg_get_or_create(type, src_node);
        if (e == NULL) {
            int_unlock(lock);
            MCX_LOG_E("mcx reg table full (MCX_REG_TABLE_MAX_NUM=%d)", MCX_REG_TABLE_MAX_NUM);
            return MCX_ERR_ENDP_LIMIT;
        }
        /* Reject overriding a slot owned by a different callback. */
        if (e->recv_request_cb != NULL && e->recv_request_cb != callback) {
            int_unlock(lock);
            MCX_LOG_E("mcx register | recv_req busy   | type=%03u node=%02u",
                      (unsigned)type, (unsigned)src_node);
            return MCX_ERR_ENDP_INUSE;
        }
        e->recv_request_cb = callback;
        int_unlock(lock);
    } else {
        mcx_reg_entry_t *e;
        uint32_t lock = int_lock();
        e = mcx_reg_find(type, src_node);
        if (e != NULL) {
            e->recv_request_cb = NULL;
            mcx_reg_gc(e);
        }
        int_unlock(lock);
    }

    _mcx_reg_readiness_sync(type, src_node);
    return MCX_OK;
}

static mcx_status_t _mcx_send_response_impl(void *response_ctx,
                        const uint8_t *ptr,
                        uint16_t len)
{
    mcx_message_t *msg = NULL;
    uint8_t *payload;
    mcx_status_t ret;
    mcx_response_context_t *ctx = (mcx_response_context_t *)response_ctx;

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        return ret;
    }

    if (ctx == NULL) {
        return MCX_ERR_INVALID_PARAM;
    }

    if (ctx->magic != MCX_MSG_MAGIC) {
        MCX_LOG_E("mcx respond DROP | bad magic        | magic=0x%x dst=%02u seq=%04u", (unsigned)ctx->magic, (unsigned)ctx->dst_node, (unsigned)ctx->sequence);
        return MCX_ERR_INVALID_PARAM;
    }

    ret = mcx_check_type_node_param(ctx->type, ctx->dst_node);
    if (ret != MCX_OK) {
        MCX_LOG_E("mcx respond DROP | bad param        | type=%03u dst=%02u seq=%04u (%d)",
                  (unsigned)ctx->type, (unsigned)ctx->dst_node, (unsigned)ctx->sequence, ret);
        goto out;
    }

    if (len > 0 && ptr == NULL) {
        ret = MCX_ERR_INVALID_PARAM;
        MCX_LOG_E("mcx respond DROP | null payload   | type=%03u dst=%02u seq=%04u len=%04u",
                  (unsigned)ctx->type, (unsigned)ctx->dst_node, (unsigned)ctx->sequence, (unsigned)len);
        goto out;
    }

    if (ctx->type != MCX_TYPE_ALLOC_CHANNEL &&
        !mcx_check_type_init(ctx->type, ctx->dst_node)) {
        ret = MCX_ERR_NOT_INIT;
        MCX_LOG_E("mcx respond DROP | channel NOT_INIT | type=%03u dst=%02u seq=%04u",
                  (unsigned)ctx->type, (unsigned)ctx->dst_node, (unsigned)ctx->sequence);
        goto out;
    }

    msg = _mcx_message_alloc(ctx->type, ctx->dst_node, len, 0);
    if (msg == NULL) {
        ret = MCX_ERR_NO_MEM;
        MCX_LOG_E("mcx respond DROP | no mem           | type=%03u dst=%02u seq=%04u len=%04u",
                  (unsigned)ctx->type, (unsigned)ctx->dst_node, (unsigned)ctx->sequence, (unsigned)len);
        goto out;
    }

    msg->flags |= MCX_FLAG_RESPONSE;
    msg->flags |= ctx->flags;
    msg->sequence = ctx->sequence;
    msg->src_node = g_mcx_node;
    msg->magic = MCX_MSG_MAGIC;
    payload = (uint8_t *)((uint8_t *)msg->extension + msg->extension_len);
    if (len > 0) {
        memcpy(payload, ptr, len);
    }
    mcx_log_message("send response", msg);
    ret = mcx_transport_send(msg, 0);
    if (ret != MCX_OK) {
        MCX_LOG_E("mcx respond DROP | transport send   | type=%03u dst=%02u seq=%04u (%d)",
                  (unsigned)ctx->type, (unsigned)ctx->dst_node, (unsigned)ctx->sequence, ret);
    }

out:
    if (msg) {
        _mcx_message_free(msg);
    }
    ctx->magic = 0;
    mcx_heap_free(ctx);

    return ret;
}

/* ---- MCAPI-style public API (wrappers over _mcx_*_impl) ---- */

#define MCX_SET_STATUS(p, v)   do { if ((p) != NULL) { *(p) = (v); } } while (0)

#ifdef MCX_DSP_NODE
/* DSP-side cache lookup: return cached type for an already-resolved name. */
static bool _mcx_type_cache_lookup(const char *name, mcx_type_t *out_type)
{
    int i;
    bool found = false;
    uint32_t lock = int_lock();
    for (i = 0; i < MCX_TYPE_ALLOC_MAX_NUM; i++) {
        if (g_mcx_type_alloc_cache[i].in_use &&
            strncmp(g_mcx_type_alloc_cache[i].name, name, MCX_TYPE_NAME_MAX_LEN) == 0) {
            *out_type = g_mcx_type_alloc_cache[i].type;
            found = true;
            break;
        }
    }
    int_unlock(lock);
    return found;
}

/* DSP-side cache store after a successful master allocation. */
static void _mcx_type_cache_store(const char *name, mcx_type_t type)
{
    int i;
    uint32_t lock = int_lock();
    for (i = 0; i < MCX_TYPE_ALLOC_MAX_NUM; i++) {
        if (!g_mcx_type_alloc_cache[i].in_use) {
            g_mcx_type_alloc_cache[i].type = type;
            strncpy(g_mcx_type_alloc_cache[i].name, name, MCX_TYPE_NAME_MAX_LEN - 1);
            g_mcx_type_alloc_cache[i].name[MCX_TYPE_NAME_MAX_LEN - 1] = '\0';
            g_mcx_type_alloc_cache[i].in_use = true;
            int_unlock(lock);
            return;
        }
    }
    int_unlock(lock);
    /* Cache full is non-fatal: the caller already has the resolved value. */
    MCX_LOG_W("mcx type alloc cache full, '%s' not cached", name);
}

static mcx_status_t _mcx_type_alloc_remote(const char *name, mcx_type_t *out_type)
{
    mcx_node_id_t master;
    mcx_type_alloc_req_t req = {0};
    mcx_type_alloc_rsp_t rsp = {0};
    uint32_t rsp_len = sizeof(rsp);
    mcx_status_t ret;

    /* Already resolved before? Skip the IPC. */
    if (_mcx_type_cache_lookup(name, out_type)) {
        return MCX_OK;
    }

    master = mcx_node_get_master();
    if (!mcx_is_valid_node(master)) {
        MCX_LOG_E("mcx type alloc | no master        | name='%s'", name);
        return MCX_ERR_NO_MASTER;
    }

    /* Send path: do NOT trigger _mcx_type_init_impl. The alloc channel is
     * init'd by mcx_init() on the DSP side; wait for it. */
    ret = _mcx_wait_type_init(MCX_TYPE_ALLOC_CHANNEL, master, MCX_NODE_WAIT_TIMEOUT_MS);
    if (ret != MCX_OK) {
        return ret;
    }

    req.op = MCX_MASTER_OP_TYPE_ALLOC;
    strncpy(req.name, name, MCX_TYPE_NAME_MAX_LEN - 1);
    req.name[MCX_TYPE_NAME_MAX_LEN - 1] = '\0';

    ret = _mcx_request_impl(MCX_TYPE_ALLOC_CHANNEL, master,
                            (const uint8_t *)&req, (uint16_t)sizeof(req),
                            (uint8_t *)&rsp, &rsp_len, MCX_TYPE_ALLOC_TIMEOUT_MS);
    if (ret != MCX_OK) {
        return ret;
    }
    if (rsp_len < sizeof(rsp) || rsp.status != MCX_OK) {
        return (rsp_len < sizeof(rsp)) ? MCX_ERR_MSG_TRUNCATED : (mcx_status_t)rsp.status;
    }

    *out_type = (mcx_type_t)rsp.type;
    _mcx_type_cache_store(name, *out_type);
    return MCX_OK;
}
#endif /* MCX_DSP_NODE */

void mcx_type_alloc(const char *name, mcx_type_t *out_type, mcx_status_t *status)
{
    mcx_status_t ret;

    if (out_type == NULL) {
        MCX_SET_STATUS(status, MCX_ERR_INVALID_PARAM);
        return;
    }

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        MCX_SET_STATUS(status, ret);
        return;
    }

    ret = _mcx_type_name_check(name);
    if (ret != MCX_OK) {
        MCX_SET_STATUS(status, ret);
        return;
    }

#ifndef MCX_DSP_NODE
    /* Master core: resolve locally, no IPC. */
    ret = _mcx_type_alloc_local(name, out_type);
#else
    /* DSP core: ask the master (cached after first success). */
    ret = _mcx_type_alloc_remote(name, out_type);
#endif

    MCX_SET_STATUS(status, ret);
}

mcx_node_id_t mcx_get_master_node(void)
{
    return mcx_node_get_master();
}

mcx_endpoint_t mcx_endpoint_get(mcx_node_id_t node,
                        mcx_type_t type,
                        mcx_status_t *status)
{
    return mcx_endpoint_get_with_domain(MCX_DOMAIN_LOCAL, node, type, status);
}

mcx_endpoint_t mcx_endpoint_get_with_domain(uint32_t domain,
                        mcx_node_id_t node,
                        mcx_type_t type,
                        mcx_status_t *status)
{
    if (domain > 0xFFu || !mcx_is_valid_node(node) || !mcx_is_valid_type(type)) {
        MCX_SET_STATUS(status, MCX_ERR_ENDP_INVALID);
        return MCX_ENDPOINT_NULL;
    }
    MCX_SET_STATUS(status, MCX_OK);
    return MCX_ENDPOINT_ENCODE(domain, node, type);
}

mcx_endpoint_t mcx_endpoint_open(mcx_node_id_t node,
                        mcx_type_t type,
                        mcx_status_t *status)
{
    mcx_endpoint_t ep;
    mcx_status_t ret;

    ep = mcx_endpoint_get(node, type, status);
    if (!MCX_ENDPOINT_IS_VALID(ep)) {
        /* status already set by mcx_endpoint_get */
        return MCX_ENDPOINT_NULL;
    }

    ret = _mcx_type_init_impl(type, node);
    if (ret != MCX_OK) {
        MCX_SET_STATUS(status, ret);
        return MCX_ENDPOINT_NULL;
    }

    /* Also init the alloc channel for this node so internal send paths
     * (reg notify, type alloc) never trigger _mcx_type_init_impl. */
    if (type != MCX_TYPE_ALLOC_CHANNEL) {
        (void)_mcx_type_init_impl(MCX_TYPE_ALLOC_CHANNEL, node);
    }

    _mcx_reg_readiness_sync(type, node);

    /* status already MCX_OK from mcx_endpoint_get */
    return ep;
}

void mcx_open(mcx_endpoint_t ep, mcx_status_t *status)
{
    mcx_status_t ret;
    mcx_type_t type;
    mcx_node_id_t node;

    if (!MCX_ENDPOINT_IS_VALID(ep)) {
        MCX_SET_STATUS(status, MCX_ERR_ENDP_INVALID);
        return;
    }
    type = MCX_ENDPOINT_TYPE(ep);
    node = MCX_ENDPOINT_NODE(ep);
    ret = _mcx_type_init_impl(type, node);
    if (ret != MCX_OK) {
        MCX_SET_STATUS(status, ret);
        return;
    }
    /* Also init the alloc channel for this node so internal send paths
     * (reg notify, type alloc) never trigger _mcx_type_init_impl. */
    if (type != MCX_TYPE_ALLOC_CHANNEL) {
        (void)_mcx_type_init_impl(MCX_TYPE_ALLOC_CHANNEL, node);
    }
    _mcx_reg_readiness_sync(type, node);
    MCX_SET_STATUS(status, ret);
}

void mcx_close(mcx_endpoint_t ep, mcx_status_t *status)
{
    mcx_status_t ret;

    if (!MCX_ENDPOINT_IS_VALID(ep)) {
        MCX_SET_STATUS(status, MCX_ERR_ENDP_INVALID);
        return;
    }
    ret = _mcx_type_deinit_impl(MCX_ENDPOINT_TYPE(ep), MCX_ENDPOINT_NODE(ep));
    if (ret == MCX_OK) {
        _mcx_reg_readiness_sync(MCX_ENDPOINT_TYPE(ep), MCX_ENDPOINT_NODE(ep));
    }
    MCX_SET_STATUS(status, ret);
}

void mcx_wait_opened(mcx_endpoint_t ep, uint32_t timeout_ms, mcx_status_t *status)
{
    mcx_status_t ret;
    mcx_node_id_t node;

    if (!MCX_ENDPOINT_IS_VALID(ep)) {
        MCX_SET_STATUS(status, MCX_ERR_ENDP_INVALID);
        return;
    }

    ret = mcx_check_api_ready();
    if (ret != MCX_OK) {
        MCX_SET_STATUS(status, ret);
        return;
    }

    node = MCX_ENDPOINT_NODE(ep);
    if (!mcx_node_check_useful(node)) {
        MCX_SET_STATUS(status, MCX_ERR_INVALID_PARAM);
        return;
    }

    ret = _mcx_node_wait_opened(node, timeout_ms);
    MCX_SET_STATUS(status, ret);
}

void mcx_send(mcx_endpoint_t ep,
                        const uint8_t *ptr,
                        uint16_t len,
                        mcx_status_t *status)
{
    mcx_status_t ret;

    if (!MCX_ENDPOINT_IS_VALID(ep)) {
        MCX_SET_STATUS(status, MCX_ERR_ENDP_INVALID);
        return;
    }
    ret = _mcx_send_impl(MCX_ENDPOINT_TYPE(ep), MCX_ENDPOINT_NODE(ep), ptr, len);
    MCX_SET_STATUS(status, ret);
}

void mcx_send_i(mcx_endpoint_t ep,
                        const uint8_t *ptr,
                        uint16_t len,
                        mcx_message_async_cb_t async_cb,
                        void *user_data,
                        mcx_request_t *request,
                        mcx_status_t *status)
{
    mcx_status_t ret;

    if (request != NULL) {
        request->magic = MCX_MSG_MAGIC;
        request->state = MCX_REQUEST_STATE_IDLE;
        request->context_index = -1;
        request->recv_buf = NULL;
        request->recv_capacity = 0;
        request->recv_len = 0;
    }

    if (!MCX_ENDPOINT_IS_VALID(ep)) {
        MCX_SET_STATUS(status, MCX_ERR_ENDP_INVALID);
        return;
    }

    ret = _mcx_send_async_impl(MCX_ENDPOINT_TYPE(ep), MCX_ENDPOINT_NODE(ep),
                               ptr, len, async_cb, user_data);
    /* Complete the submission handle with the result, whether enqueueing
     * succeeds or fails; transport completion is not tracked. */
    if (request != NULL) {
        request->state = MCX_REQUEST_STATE_COMPLETE;
        request->result = ret;
    }
    MCX_SET_STATUS(status, ret);
}

void mcx_recv_send_register(mcx_endpoint_t ep,
                        mcx_message_recv_send_cb_t callback,
                        mcx_status_t *status)
{
    mcx_status_t ret;

    if (!MCX_ENDPOINT_IS_VALID(ep)) {
        MCX_SET_STATUS(status, MCX_ERR_ENDP_INVALID);
        return;
    }
    ret = _mcx_register_rece_send_callback_impl(MCX_ENDPOINT_TYPE(ep), MCX_ENDPOINT_NODE(ep), callback);
    MCX_SET_STATUS(status, ret);
}

void mcx_request(mcx_endpoint_t ep,
                        const uint8_t *ptr,
                        uint16_t ptr_len,
                        uint8_t *resp,
                        uint32_t *resp_len,
                        uint32_t timeout_ms,
                        mcx_status_t *status)
{
    mcx_status_t ret;

    if (!MCX_ENDPOINT_IS_VALID(ep)) {
        MCX_SET_STATUS(status, MCX_ERR_ENDP_INVALID);
        return;
    }
    ret = _mcx_request_impl(MCX_ENDPOINT_TYPE(ep), MCX_ENDPOINT_NODE(ep),
                            ptr, ptr_len, resp, resp_len, timeout_ms);
    MCX_SET_STATUS(status, ret);
}

void mcx_request_i(mcx_endpoint_t ep,
                        const uint8_t *ptr,
                        uint16_t len,
                        mcx_message_async_cb_t async_cb,
                        void *user_data,
                        mcx_request_t *request,
                        mcx_status_t *status)
{
    mcx_status_t ret;

    /* Preserve caller-set recv_buf / recv_capacity; reset only bookkeeping. */
    if (request != NULL) {
        request->magic = MCX_MSG_MAGIC;
        request->state = MCX_REQUEST_STATE_IDLE;
        request->context_index = -1;
        request->recv_len = 0;
    }

    if (!MCX_ENDPOINT_IS_VALID(ep)) {
        MCX_SET_STATUS(status, MCX_ERR_ENDP_INVALID);
        return;
    }

    ret = _mcx_request_async_impl(MCX_ENDPOINT_TYPE(ep), MCX_ENDPOINT_NODE(ep),
                                  ptr, len, async_cb, user_data, request);
    MCX_SET_STATUS(status, ret);
}

void mcx_recv_request_register(mcx_endpoint_t ep,
                        mcx_message_recv_request_cb_t callback,
                        mcx_status_t *status)
{
    mcx_status_t ret;

    if (!MCX_ENDPOINT_IS_VALID(ep)) {
        MCX_SET_STATUS(status, MCX_ERR_ENDP_INVALID);
        return;
    }
    ret = _mcx_register_rece_request_callback_impl(MCX_ENDPOINT_TYPE(ep), MCX_ENDPOINT_NODE(ep), callback);
    MCX_SET_STATUS(status, ret);
}

void mcx_respond(void *response_ctx,
                        const uint8_t *ptr,
                        uint16_t len,
                        mcx_status_t *status)
{
    mcx_status_t ret = _mcx_send_response_impl(response_ctx, ptr, len);
    MCX_SET_STATUS(status, ret);
}

bool mcx_test(mcx_request_t *request, mcx_status_t *status)
{
    if (request == NULL || request->magic != MCX_MSG_MAGIC) {
        MCX_LOG_W("mcx test | INVALID REQ | request=%p magic=0x%x (caller passed bad handle; returning done)",
                  (void *)request,
                  (request != NULL) ? (unsigned)request->magic : 0u);
        MCX_SET_STATUS(status, MCX_ERR_REQUEST_INVALID);
        return true; /* nothing valid to wait on */
    }

    if (request->state == MCX_REQUEST_STATE_COMPLETE) {
        MCX_SET_STATUS(status, request->result);
        return true;
    }
    if (request->state == MCX_REQUEST_STATE_CANCELLED) {
        MCX_SET_STATUS(status, MCX_ERR_REQUEST_CANCELLED);
        return true;
    }
    MCX_SET_STATUS(status, MCX_PENDING);
    return false;
}

bool mcx_wait(mcx_request_t *request, uint32_t timeout_ms, mcx_status_t *status)
{
    uint32_t waited = 0;
    mcx_status_t st = MCX_PENDING;

    if (request == NULL || request->magic != MCX_MSG_MAGIC) {
        MCX_LOG_W("mcx wait | INVALID REQ | request=%p magic=0x%x (caller passed bad handle; returning done)",
                  (void *)request,
                  (request != NULL) ? (unsigned)request->magic : 0u);
        MCX_SET_STATUS(status, MCX_ERR_REQUEST_INVALID);
        return true;
    }

    for (;;) {
#if !MCX_HAS_OS
        mcx_run();
#endif

        if (mcx_test(request, &st)) {
            MCX_SET_STATUS(status, st);
            return true;
        }

        if (timeout_ms != MCX_WAIT_FOREVER && waited >= timeout_ms) {
            MCX_SET_STATUS(status, MCX_ERR_WAIT_TIMEOUT);
            return false;
        }
#if !MCX_HAS_OS
        /* Throttle 1ms so waited maps to real milliseconds (matches osDelay(1))
         * instead of counting raw loop iterations, keeping timeout_ms consistent
         * across RTOS and bare-metal builds. */
        hal_sys_timer_delay_us(1000);
#else
        osDelay(1);
#endif
        waited += 1;
    }
}

void mcx_cancel(mcx_request_t *request, mcx_status_t *status)
{
    uint32_t lock;

    if (request == NULL || request->magic != MCX_MSG_MAGIC) {
        MCX_SET_STATUS(status, MCX_ERR_REQUEST_INVALID);
        return;
    }

    lock = int_lock();
    if (request->state == MCX_REQUEST_STATE_PENDING) {
        if (request->context_index >= 0 &&
                request->context_index < MCX_REQUEST_CONTEXT_MAX_NUM &&
                g_async_request_contexts[request->context_index].in_use &&
                g_async_request_contexts[request->context_index].req == request) {
            /* Detach so a late response is dropped. */
            g_async_request_contexts[request->context_index].req = NULL;
            /* Keep in_use=true; dispatcher releases the slot on the cancelled flag. */
            g_async_request_contexts[request->context_index].cancelled = true;
        }
        request->state = MCX_REQUEST_STATE_CANCELLED;
        request->context_index = -1;
        int_unlock(lock);
        MCX_SET_STATUS(status, MCX_OK);
        return;
    }
    int_unlock(lock);

    /* Not in flight (IDLE / COMPLETE / CANCELLED): cancelling has nothing to
     * abort, which is a no-op success per MCAPI convention. Only a NULL handle
     * or a bad magic (handled at function entry) yields MCX_ERR_REQUEST_INVALID,
     * so the caller's error-recovery path is not tripped by a benign cancel. */
    MCX_SET_STATUS(status, MCX_OK);
}

/* ---- Zero-copy message allocation (advanced) ---- */
mcx_message_t *mcx_msg_alloc(mcx_type_t type, mcx_node_id_t dst_node,
    uint32_t payload_len, uint32_t extension_len)
{
    return _mcx_message_alloc(type, dst_node, payload_len, extension_len);
}

uint8_t *mcx_msg_payload_ptr(mcx_message_t *msg)
{
    if (msg == NULL) {
        return NULL;
    }
    return (uint8_t *)msg->extension + msg->extension_len;
}

void mcx_msg_free(mcx_message_t *msg)
{
    _mcx_message_free(msg);
}

/* ---- Raw pre-built message senders (advanced) ---- */

void mcx_msg_send(mcx_message_t *msg, mcx_status_t *status)
{
    mcx_status_t ret;
    if (msg == NULL) {
        MCX_SET_STATUS(status, MCX_ERR_INVALID_PARAM);
        return;
    }
    if (!mcx_check_type_init((mcx_type_t)msg->type, msg->dst_node)) {
        MCX_SET_STATUS(status, MCX_ERR_NOT_INIT);
        return;
    }
    ret = _mcx_check_send_ready((mcx_type_t)msg->type, msg->dst_node, MCX_REG_KIND_RECV_SEND);
    if (ret != MCX_OK) {
        MCX_SET_STATUS(status, ret);
        return;
    }
    ret = _mcx_send_message_impl(msg);
    MCX_SET_STATUS(status, ret);
}

void mcx_msg_send_i(mcx_message_t *msg,
                        mcx_message_async_cb_t async_cb,
                        void *user_data,
                        mcx_status_t *status)
{
    mcx_status_t ret = _mcx_send_message_async_impl(msg, async_cb, user_data);
    if (ret != MCX_OK) {
        _mcx_message_free(msg);
    }
    MCX_SET_STATUS(status, ret);
}

void mcx_msg_request(mcx_message_t *msg,
                        mcx_message_t **resp_msg,
                        uint32_t timeout_ms,
                        mcx_status_t *status)
{
    mcx_status_t ret = _mcx_request_message_impl(msg, resp_msg, timeout_ms);
    MCX_SET_STATUS(status, ret);
}

void mcx_msg_request_i(mcx_message_t *msg,
                        mcx_message_async_cb_t async_cb,
                        void *user_data,
                        mcx_status_t *status)
{
    /* Mirrors mcx_msg_send_i(): the framework owns the message once
     * handed over, so free it here when the async request is rejected. */
    mcx_status_t ret = _mcx_request_message_async_impl(msg, async_cb, user_data, NULL);
    if (ret != MCX_OK) {
        _mcx_message_free(msg);
    }
    MCX_SET_STATUS(status, ret);
}

static void mcx_mailbox_dispatch_one(const mcx_mailbox_t *mail_msg)
{
    mcx_message_t *msg = mail_msg->msg;
    uint8_t *payload = NULL;
    int32_t context_index;
    mcx_async_request_context_t async_ctx;
    mcx_status_t ret;

    switch (mail_msg->type) {
    case MCX_MAILBOX_SEND:
        mcx_log_message("mailbox send", msg);
        _mcx_send_message_impl(msg);
        if (mail_msg->cb) {
            payload = (uint8_t *)((uint8_t *)msg->extension + msg->extension_len);
            mail_msg->cb(payload, msg->payload_len, mail_msg->user_data);
        }
        _mcx_message_free(msg);
        break;
    case MCX_MAILBOX_RECV_SEND:
        mcx_log_message("mailbox recv send", msg);
        if (mcx_is_valid_node(msg->src_node)) {
            mcx_message_recv_send_cb_t send_cb = NULL;
            uint32_t lock = int_lock();
            mcx_reg_entry_t *e = mcx_reg_find((mcx_type_t)msg->type, msg->src_node);
            if (e != NULL) {
                send_cb = e->recv_send_cb;
            }
            int_unlock(lock);
            if (send_cb != NULL) {
                payload = (uint8_t *)((uint8_t *)msg->extension + msg->extension_len);
                send_cb(payload, msg->payload_len);
            } else {
                /* No matching (type,node) send handler -> message dropped. */
                MCX_LOG_E("mcx recv DROP | send no handler  | type=%03u src=%02u seq=%04u",
                          (unsigned)msg->type, (unsigned)msg->src_node, (unsigned)msg->sequence);
            }
        } else {
            MCX_LOG_E("mcx recv DROP | send bad src      | type=%03u src=%02u seq=%04u",
                      (unsigned)msg->type, (unsigned)msg->src_node, (unsigned)msg->sequence);
        }
        _mcx_message_free(msg);
        break;
    case MCX_MAILBOX_REQ: {
        /* A valid REQ is always enqueued with an index from
         * mcx_find_free_async_request_context() (0 <= idx < MAX). Any value
         * outside that range means the mailbox entry was corrupted; reject it
         * up front so the success/fail paths below can index the array safely. */
        int32_t idx = mail_msg->context_index;
        mcx_log_message("mailbox request send", msg);
        if (idx < 0 || idx >= MCX_REQUEST_CONTEXT_MAX_NUM) {
            MCX_LOG_E("mcx request | bad ctx index    | idx=%d max=%d type=%03u dst=%02u (corrupt mailbox, drop)",
                      (int)idx, (int)MCX_REQUEST_CONTEXT_MAX_NUM,
                      (unsigned)msg->type, (unsigned)msg->dst_node);
            _mcx_message_free(msg);
            break;
        }
        /* Check if the request was cancelled while the message was pending
         * in the mailbox. If so, skip sending and release the slot. */
        {
            uint32_t lock = int_lock();
            bool cancelled = g_async_request_contexts[idx].cancelled;
            int_unlock(lock);
            if (cancelled) {
                MCX_LOG_D("mcx request | cancelled in mailbox | type=%03u dst=%02u",
                    (unsigned)msg->type, (unsigned)msg->dst_node);
                mcx_release_async_request_context(idx);
                _mcx_message_free(msg);
                break;
            }
        }
        /* mcx_cancel() may clear .req at any time under int_lock. Never hold
         * a raw .req pointer across mcx_transport_send() (it may block);
         * instead re-read and touch the handle inside short critical
         * sections right before each access. */
        ret = mcx_transport_send(msg, 0);
        {
            uint32_t lock = int_lock();
            mcx_request_t *bound = g_async_request_contexts[idx].req;

            if (ret == MCX_OK) {
                g_async_request_contexts[idx].sequence = msg->sequence;
                /* Refresh the request handle's sequence with the assigned one. */
                if (bound != NULL) {
                    bound->sequence = msg->sequence;
                }
            } else {
                /* Fail the bound request handle, if any, before releasing slot. */
                if (bound != NULL) {
                    bound->state = MCX_REQUEST_STATE_COMPLETE;
                    bound->result = ret;
                }
                mcx_release_async_request_context(idx);
            }
            int_unlock(lock);
        }
        _mcx_message_free(msg);
        break;
    }
    case MCX_MAILBOX_RECV_REQ:
        mcx_log_message("mailbox recv request", msg);
        if (mcx_is_valid_node(msg->src_node)) {
            mcx_message_recv_request_cb_t req_cb = NULL;
            uint32_t lock = int_lock();
            mcx_reg_entry_t *e = mcx_reg_find((mcx_type_t)msg->type, msg->src_node);
            if (e != NULL) {
                req_cb = e->recv_request_cb;
            }
            int_unlock(lock);
            if (req_cb != NULL) {
                mcx_response_context_t *response_ctx = (mcx_response_context_t *)mcx_heap_malloc(sizeof(mcx_response_context_t));
                if (response_ctx != NULL) {
                    response_ctx->magic = MCX_MSG_MAGIC;
                    response_ctx->type = msg->type;
                    response_ctx->dst_node = msg->src_node;
                    response_ctx->sequence = msg->sequence;
                    response_ctx->flags = msg->flags & (MCX_FLAG_REQ_SYNC | MCX_FLAG_REQ_ASYNC);
                    payload = (uint8_t *)((uint8_t *)msg->extension + msg->extension_len);
                    req_cb(response_ctx, payload, msg->payload_len);
                } else {
                    /* No response: synchronous requests may time out, while
                     * asynchronous requests receive no response completion. */
                    MCX_LOG_E("mcx recv DROP | req no mem ctx    | type=%03u src=%02u seq=%04u",
                              (unsigned)msg->type, (unsigned)msg->src_node, (unsigned)msg->sequence);
                }
            } else {
                /* No response: synchronous requests may time out, while
                 * asynchronous requests receive no response completion. */
                MCX_LOG_E("mcx recv DROP | req no handler   | type=%03u src=%02u seq=%04u",
                          (unsigned)msg->type, (unsigned)msg->src_node, (unsigned)msg->sequence);
            }
        } else {
            MCX_LOG_E("mcx recv DROP | req bad src       | type=%03u src=%02u seq=%04u",
                      (unsigned)msg->type, (unsigned)msg->src_node, (unsigned)msg->sequence);
        }
        _mcx_message_free(msg);
        break;
    case MCX_MAILBOX_RECV_RESPONSE:
        mcx_log_message("mailbox recv response", msg);
        if (msg->flags & MCX_FLAG_REQ_ASYNC) {
            context_index = mcx_find_async_request_context(msg->sequence);
            if (context_index >= 0) {
                /* Snapshot the context and complete the bound handle inside
                 * one critical section: mcx_cancel() may flip .cancelled and
                 * detach .req under int_lock at any moment, and copying the
                 * struct outside the lock could resurrect a CANCELLED handle
                 * as COMPLETE. The user callback runs after the unlock. */
                uint32_t lock = int_lock();
                if (g_async_request_contexts[context_index].cancelled) {
                    /* Cancelled: release the slot and drop the late response. */
                    mcx_release_async_request_context(context_index);
                    int_unlock(lock);
                    _mcx_message_free(msg);
                    break;
                }
                async_ctx = g_async_request_contexts[context_index];
                payload = (uint8_t *)((uint8_t *)msg->extension + msg->extension_len);
                /* Complete the bound non-blocking request handle (MCAPI _i). */
                if (async_ctx.req != NULL) {
                    mcx_request_t *r = async_ctx.req;
                    if (r->state == MCX_REQUEST_STATE_PENDING) {
                        if (r->recv_buf != NULL && r->recv_capacity > 0) {
                            if (msg->payload_len > r->recv_capacity) {
                                r->recv_len = 0;
                                r->result = MCX_ERR_MSG_TRUNCATED;
                            } else {
                                memcpy(r->recv_buf, payload, msg->payload_len);
                                r->recv_len = msg->payload_len;
                                r->result = MCX_OK;
                            }
                        } else {
                            r->recv_len = msg->payload_len;
                            r->result = MCX_OK;
                        }
                        r->state = MCX_REQUEST_STATE_COMPLETE;
                    }
                }
                mcx_release_async_request_context(context_index);
                int_unlock(lock);
                if (async_ctx.cb) {
                    async_ctx.cb(payload, msg->payload_len, async_ctx.user_data);
                }
            } else {
                MCX_LOG_W("mcx response | no async ctx     | type=%03u src=%02u seq=%04u",
                    (unsigned)msg->type, (unsigned)msg->src_node, (unsigned)msg->sequence);
            }
        } else if (msg->flags & MCX_FLAG_REQ_SYNC) {
            MCX_LOG_D("mcx response | sync handled     | type=%03u src=%02u seq=%04u",
                (unsigned)msg->type, (unsigned)msg->src_node, (unsigned)msg->sequence);
        } else {
            MCX_LOG_W("mcx response | bad flags        | type=%03u src=%02u seq=%04u flags=0x%02x",
                (unsigned)msg->type, (unsigned)msg->src_node, (unsigned)msg->sequence, (unsigned)msg->flags);
        }
        _mcx_message_free(msg);
        break;
    default:
        if (msg) {
            _mcx_message_free(msg);
        }
        break;
    }
}

#if MCX_HAS_OS
static void mcx_thread(void *argument)
{
    mcx_mailbox_t mail_msg;

    (void)argument;
    while (1) {
        if (osMessageQueueGet(g_mcx_mail_msg_tid, &mail_msg, NULL, osWaitForever) == osOK) {
            mcx_mailbox_dispatch_one(&mail_msg);
        }
    }
}

void mcx_run(void)
{
    return;
}
#else
static void _mcx_mailbox_drain(void)
{
    mcx_mailbox_t mail_msg;

    if (!g_mcx_inited) {
        return;
    }

    while (_mcx_mailbox_get(&mail_msg)) {
        mcx_mailbox_dispatch_one(&mail_msg);
    }
}

static void _mcx_hwtimer_cb(void *param)
{
    (void)param;
    g_mcx_pending = 1;
    if (g_mcx_hwtimer_running && g_mcx_hwtimer_id != NULL) {
        /* hwtimer_start() takes ticks, not microseconds. */
        hwtimer_start(g_mcx_hwtimer_id, US_TO_TICKS(MCX_HWTIMER_PERIOD_US));
    }
}

void mcx_run(void)
{
    if (g_mcx_pending) {
        g_mcx_pending = 0;
        _mcx_mailbox_drain();
    }
}
#endif

/* ---- Transport-agnostic outside-world entry points ----
 * Route the buffer to the right transport via an O(1) peer-indexed ops
 * lookup keyed by the MCX header's src_node (rx) / dst_node (tx). */
unsigned int mcx_received_handler(const void *data, unsigned int len)
{
    const mcx_transport_ops_t *ops;
    const mcx_message_t *msg;

    if (!mcx_is_valid_message_buffer(data, len)) {
        return len;
    }

    msg = (const mcx_message_t *)data;
    ops = mcx_transport_get_ops_by_peer((mcx_node_id_t)msg->src_node);
    if (ops != NULL && ops->received_handler != NULL) {
        return ops->received_handler(data, len);
    }

    MCX_LOG_E("mcx recv DROP | no transport rx   | src=%02u", (unsigned)msg->src_node);
    return len;
}

void mcx_send_done_handler(const void *data, unsigned int len)
{
    const mcx_transport_ops_t *ops;
    const mcx_message_t *msg;

    /* msg->dst_node identifies the peer whose transport signals TX-done. */
    if (!mcx_is_valid_message_buffer(data, len)) {
        MCX_LOG_E("mcx send DROP | invalid buffer    | len=%04u", (unsigned)len);
        return;
    }

    msg = (const mcx_message_t *)data;
    ops = mcx_transport_get_ops_by_peer((mcx_node_id_t)msg->dst_node);
    if (ops != NULL && ops->send_done_handler != NULL) {
        ops->send_done_handler(data, len);
        return;
    }

    MCX_LOG_E("mcx send DROP | no transport tx   | dst=%02u", (unsigned)msg->dst_node);
}
