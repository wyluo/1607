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
#include "mcx_transport.h"
#include "mcx.h"
#include "mcx_utils.h"
#include "cmsis.h"
#if !MCX_HAS_OS
#include "hal_timer.h"
#endif
#include <string.h>

#ifdef MCX_COREBRIDGE_TRANSPORT
#include "mcx_corebridge.h"
#endif

#ifdef MCX_IPC_TRANSPORT
#include "mcx_ipc.h"
#endif

#ifndef MCX_REQUEST_POLL_INTERVAL_US
#define MCX_REQUEST_POLL_INTERVAL_US 1000
#endif

typedef enum {
    MCX_CTX_FREE = 0,
    MCX_CTX_WAITING,
    MCX_CTX_COMPLETED,
    MCX_CTX_TIMEOUT,
} mcx_ctx_state_t;

typedef struct {
    mcx_ctx_state_t state;
    uint32_t        sequence;
    mcx_node_id_t   peer_node;
    mcx_message_t  *resp_msg;
#if MCX_HAS_OS
    osSemaphoreId_t semaphore;
#endif
} mcx_request_context_t;

static mcx_transport_ops_t *g_transport_ops[MCX_NODE_QTY] = {0};
static uint32_t g_sequence = 1;
static mcx_transport_recv_cb_t g_mcx_transport_recv_cb = NULL;
static mcx_request_context_t g_request_contexts[MCX_REQUEST_CONTEXT_MAX_NUM] = {0};

static POSSIBLY_UNUSED mcx_status_t mcx_transport_received(const mcx_message_t *msg);

bool mcx_transport_is_mcx_message(const mcx_message_t *msg)
{
    uint32_t version;

    if (msg == NULL) {
        return false;
    }

    if (msg->magic != MCX_MSG_MAGIC) {
        return false;
    }

    version = (MCX_VERSION_MAJOR << 16) | (MCX_VERSION_MINOR << 8) | MCX_VERSION_PATCH;
    if (msg->version != 0 && msg->version != version) {
        return false;
    }

    if (msg->src_node >= MCX_NODE_QTY || msg->dst_node >= MCX_NODE_QTY) {
        return false;
    }

    /* type is an opaque port id; no upper bound to validate against. */
    return true;
}

static uint32_t mcx_transport_alloc_sequence(void)
{
    uint32_t lock = int_lock();
    uint32_t seq = g_sequence++;
    if (g_sequence == 0) {
        g_sequence = 1;
    }
    int_unlock(lock);

    return seq;
}

static int32_t mcx_transport_find_request_context(uint32_t sequence, mcx_node_id_t peer)
{
    for (uint32_t i = 0; i < MCX_REQUEST_CONTEXT_MAX_NUM; i++) {
        if (g_request_contexts[i].state != MCX_CTX_FREE &&
            g_request_contexts[i].sequence == sequence &&
            g_request_contexts[i].peer_node == peer) {
            return (int32_t)i;
        }
    }

    return -1;
}

static int32_t mcx_transport_acquire_slot(uint32_t sequence, mcx_node_id_t peer)
{
    uint32_t lock = int_lock();
    for (uint32_t i = 0; i < MCX_REQUEST_CONTEXT_MAX_NUM; i++) {
        if (g_request_contexts[i].state == MCX_CTX_FREE) {
            g_request_contexts[i].state     = MCX_CTX_WAITING;
            g_request_contexts[i].sequence  = sequence;
            g_request_contexts[i].peer_node = peer;
            g_request_contexts[i].resp_msg  = NULL;
            int_unlock(lock);
            return (int32_t)i;
        }
    }
    int_unlock(lock);
    return -1;
}

static void mcx_transport_reset_slot(uint32_t index)
{
    if (index >= MCX_REQUEST_CONTEXT_MAX_NUM) {
        return;
    }
    g_request_contexts[index].state     = MCX_CTX_FREE;
    g_request_contexts[index].sequence  = 0;
    g_request_contexts[index].peer_node = 0;
    g_request_contexts[index].resp_msg  = NULL;
}

static mcx_status_t mcx_transport_dispatch_response(const mcx_message_t *msg)
{
    int32_t idx;
    mcx_message_t  *clone = NULL;
#if MCX_HAS_OS
    osSemaphoreId_t sem_to_signal = NULL;
#endif
    uint32_t lock;

    lock = int_lock();
    idx = mcx_transport_find_request_context(msg->sequence, msg->src_node);
    if (idx < 0) {
        int_unlock(lock);
        MCX_LOG_I("Drop response: no matching request, seq=%u src=%d",
                  msg->sequence, msg->src_node);
        return MCX_ERR_NOT_FOUND;
    }
    if (g_request_contexts[idx].state == MCX_CTX_TIMEOUT) {
        mcx_transport_reset_slot((uint32_t)idx);
        int_unlock(lock);
        MCX_LOG_I("Late response, slot reclaimed: seq=%u src=%d",
                  msg->sequence, msg->src_node);
        return MCX_ERR_TIMEOUT;
    }

    if (g_request_contexts[idx].state != MCX_CTX_WAITING) {
        int_unlock(lock);
        MCX_LOG_W("Duplicate response dropped: seq=%u src=%d state=%d",
                  msg->sequence, msg->src_node, g_request_contexts[idx].state);
        return MCX_ERR_INVALID_PARAM;
    }
    int_unlock(lock);

    clone = mcx_message_clone(msg);

    lock = int_lock();
    if (g_request_contexts[idx].state == MCX_CTX_TIMEOUT) {
        mcx_transport_reset_slot((uint32_t)idx);
        int_unlock(lock);
        if (clone) {
            mcx_heap_free(clone);
        }
        return MCX_ERR_TIMEOUT;
    }

    if (g_request_contexts[idx].state != MCX_CTX_WAITING ||
            g_request_contexts[idx].sequence != msg->sequence ||
            g_request_contexts[idx].peer_node != msg->src_node) {
        mcx_ctx_state_t state = g_request_contexts[idx].state;
        int_unlock(lock);
        if (clone) {
            mcx_heap_free(clone);
        }
        MCX_LOG_I("Late response dropped: seq=%u src=%d state=%d",
                  msg->sequence, msg->src_node, state);
        return MCX_ERR_TIMEOUT;
    }

    if (clone == NULL) {
        g_request_contexts[idx].resp_msg = NULL;
        g_request_contexts[idx].state    = MCX_CTX_COMPLETED;
#if MCX_HAS_OS
        sem_to_signal = g_request_contexts[idx].semaphore;
#endif
        int_unlock(lock);
#if MCX_HAS_OS
        if (sem_to_signal) {
            osSemaphoreRelease(sem_to_signal);
        }
#endif
        return MCX_ERR_NO_MEM;
    }

    g_request_contexts[idx].resp_msg = clone;
    g_request_contexts[idx].state    = MCX_CTX_COMPLETED;
#if MCX_HAS_OS
    sem_to_signal = g_request_contexts[idx].semaphore;
#endif
    int_unlock(lock);

#if MCX_HAS_OS
    if (sem_to_signal) {
        osSemaphoreRelease(sem_to_signal);
    }
#endif
    return MCX_OK;
}

mcx_status_t mcx_transport_init(void)
{
#define MCX_LINK(node_a, node_b, node_ops, transport_ops) \
    g_transport_ops[MCX_PEER_NODE(node_a, node_b)] = (mcx_transport_ops_t *)&transport_ops;
#include "mcx_link_table.h"
#undef MCX_LINK

    for (uint32_t i = 0; i < MCX_REQUEST_CONTEXT_MAX_NUM; i++) {
        g_request_contexts[i].state     = MCX_CTX_FREE;
        g_request_contexts[i].sequence  = 0;
        g_request_contexts[i].peer_node = 0;
        g_request_contexts[i].resp_msg  = NULL;
#if MCX_HAS_OS
        if (g_request_contexts[i].semaphore == NULL) {
            g_request_contexts[i].semaphore = osSemaphoreNew(1, 0, NULL);
            if (g_request_contexts[i].semaphore == NULL) {
                ASSERT(false, "Failed to pre-create request sem. No memory");
                return MCX_ERR_NO_MEM;
            }
        }
#endif
    }

#ifdef MCX_COREBRIDGE_TRANSPORT
    mcx_corebridge_transport_ops.init(NULL);
    mcx_corebridge_transport_ops.register_recv_cb(mcx_transport_received);
#endif

#ifdef MCX_IPC_TRANSPORT
    mcx_ipc_transport_ops.init(NULL);
    mcx_ipc_transport_ops.register_recv_cb(mcx_transport_received);
#endif

    return MCX_OK;
}

mcx_status_t mcx_transport_register_recv_cb(mcx_transport_recv_cb_t recv_cb)
{
    g_mcx_transport_recv_cb = recv_cb;
    return MCX_OK;
}

const mcx_transport_ops_t *mcx_transport_get_ops_by_peer(mcx_node_id_t peer)
{
    if (peer >= MCX_NODE_QTY) {
        return NULL;
    }
    return g_transport_ops[peer];
}

static POSSIBLY_UNUSED mcx_status_t mcx_transport_received(const mcx_message_t *msg)
{
    mcx_log_message("transport recv", msg);

    if (!mcx_transport_is_mcx_message(msg)) {
        MCX_LOG_E("Drop: invalid mcx message");
        return MCX_ERR_INVALID_PARAM;
    }

    if (msg->group_id != 0) {
        MCX_LOG_E("Fragmented message not supported, group_id=%u", msg->group_id);
        return MCX_ERR_SIZE;
    }

    if ((msg->flags & MCX_FLAG_RESPONSE) && (msg->flags & MCX_FLAG_REQ_SYNC)) {
        return mcx_transport_dispatch_response(msg);
    }

    if (g_mcx_transport_recv_cb == NULL) {
        MCX_LOG_W("recv_cb not registered, drop msg type=%d flags=0x%x",
                  msg->type, msg->flags);
        return MCX_ERR_NOT_INIT;
    }
    return g_mcx_transport_recv_cb(msg);
}

mcx_status_t mcx_transport_send(mcx_message_t *msg, uint32_t timeout_ms)
{
    uint32_t max_msg_size;
    uint32_t total_msg_size;
    mcx_transport_ops_t *ops;

    if (msg == NULL || msg->dst_node >= MCX_NODE_QTY) {
        return MCX_ERR_INVALID_PARAM;
    }

    ops = g_transport_ops[msg->dst_node];
    if (ops == NULL || ops->send == NULL) {
        MCX_LOG_E("transport ops not registered for node %d", msg->dst_node);
        return MCX_ERR_NOT_FOUND;
    }

    msg->magic = MCX_MSG_MAGIC;
    msg->version = (MCX_VERSION_MAJOR << 16) | (MCX_VERSION_MINOR << 8) | MCX_VERSION_PATCH;
    msg->src_node = g_mcx_node;
    msg->group_id = 0;
    if (!(msg->flags & MCX_FLAG_RESPONSE) && msg->sequence == 0) {
        msg->sequence = mcx_transport_alloc_sequence();
    }

    mcx_log_message("transport send", msg);

    if (ops->get_max_msg_size == NULL) {
        return ops->send(msg, timeout_ms);
    }

    max_msg_size = ops->get_max_msg_size();
    total_msg_size = mcx_message_get_size(msg);
    if (total_msg_size > max_msg_size) {
        return MCX_ERR_SIZE;
    }

    return ops->send(msg, timeout_ms);
}

mcx_status_t mcx_transport_request(mcx_message_t *msg, mcx_message_t **resp_msg, uint32_t timeout_ms)
{
    int32_t idx;
    uint32_t seq;
    mcx_node_id_t peer;
    mcx_status_t ret;
    uint32_t lock;

    if (msg == NULL || resp_msg == NULL || msg->dst_node >= MCX_NODE_QTY) {
        return MCX_ERR_INVALID_PARAM;
    }
    *resp_msg = NULL;

    seq  = mcx_transport_alloc_sequence();
    peer = msg->dst_node;
    msg->sequence = seq;

    idx = mcx_transport_acquire_slot(seq, peer);
    if (idx < 0) {
        MCX_LOG_E("No free request slot, seq=%u peer=%d", seq, peer);
        return MCX_ERR_NO_MEM;
    }

#if MCX_HAS_OS
    (void)osSemaphoreAcquire(g_request_contexts[idx].semaphore, 0);
#endif

    mcx_log_message("transport request", msg);
    ret = mcx_transport_send(msg, timeout_ms);
    if (ret != MCX_OK) {
        mcx_message_t *leftover = NULL;
        lock = int_lock();
        if (g_request_contexts[idx].state == MCX_CTX_COMPLETED) {
            leftover = g_request_contexts[idx].resp_msg;
        }
        mcx_transport_reset_slot((uint32_t)idx);
        int_unlock(lock);
        if (leftover) {
            mcx_heap_free(leftover);
        }
        return ret;
    }

#if MCX_HAS_OS
    {
        osStatus_t sem_ret = osSemaphoreAcquire(g_request_contexts[idx].semaphore, timeout_ms);

        if (sem_ret == osOK) {
            mcx_message_t *taken = NULL;
            lock = int_lock();
            taken = g_request_contexts[idx].resp_msg;
            mcx_transport_reset_slot((uint32_t)idx);
            int_unlock(lock);

            if (taken == NULL) {
                return MCX_ERR_NO_MEM;
            }
            *resp_msg = taken;
            return MCX_OK;
        } else {
            mcx_message_t *taken = NULL;
            bool picked = false;

            lock = int_lock();
            if (g_request_contexts[idx].state == MCX_CTX_COMPLETED) {
                taken  = g_request_contexts[idx].resp_msg;
                picked = true;
                mcx_transport_reset_slot((uint32_t)idx);
            } else {
                mcx_transport_reset_slot((uint32_t)idx);
            }
            int_unlock(lock);

            if (picked) {
                (void)osSemaphoreAcquire(g_request_contexts[idx].semaphore, 0);
                if (taken == NULL) {
                    return MCX_ERR_NO_MEM;
                }
                *resp_msg = taken;
                return MCX_OK;
            }

            MCX_LOG_W("request timeout, seq=%u peer=%d timeout_ms=%u", seq, peer, timeout_ms);
            return MCX_ERR_TIMEOUT;
        }
    }
#else
    {
        uint32_t elapsed_ms = 0;
        const uint32_t poll_interval_ms =
            (MCX_REQUEST_POLL_INTERVAL_US >= 1000) ?
            (MCX_REQUEST_POLL_INTERVAL_US / 1000) : 1;
        mcx_message_t *taken = NULL;
        bool picked = false;

        while (1) {
            lock = int_lock();
            if (g_request_contexts[idx].state == MCX_CTX_COMPLETED) {
                taken  = g_request_contexts[idx].resp_msg;
                picked = true;
                mcx_transport_reset_slot((uint32_t)idx);
                int_unlock(lock);
                break;
            }
            int_unlock(lock);

            /* timeout_ms == 0 performs a no-wait check, matching the RTOS
             * branch. MCX_WAIT_FOREVER has no special case in this loop:
             * 0xFFFFFFFF is compared as an ordinary finite millisecond budget. */
            if (elapsed_ms >= timeout_ms) {
                break;
            }
            /* Bare-metal has no worker thread: pump the mailbox here so the
             * peer's response (and any other pending inbound message) can be
             * dispatched in-thread, otherwise this loop would deadlock. */
            mcx_run();
            hal_sys_timer_delay_us(MCX_REQUEST_POLL_INTERVAL_US);
            elapsed_ms += poll_interval_ms;
        }

        if (picked) {
            if (taken == NULL) {
                return MCX_ERR_NO_MEM;
            }
            *resp_msg = taken;
            return MCX_OK;
        }

        lock = int_lock();
        if (g_request_contexts[idx].state == MCX_CTX_COMPLETED) {
            taken  = g_request_contexts[idx].resp_msg;
            mcx_transport_reset_slot((uint32_t)idx);
            int_unlock(lock);
            if (taken == NULL) {
                return MCX_ERR_NO_MEM;
            }
            *resp_msg = taken;
            return MCX_OK;
        }
        mcx_transport_reset_slot((uint32_t)idx);
        int_unlock(lock);

        MCX_LOG_W("request timeout, seq=%u peer=%d timeout_ms=%u", seq, peer, timeout_ms);
        return MCX_ERR_TIMEOUT;
    }
#endif
}
