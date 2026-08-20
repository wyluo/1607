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
#include "mcx_node.h"
#include "cmsis.h"

#ifdef MCX_COREBRIDGE_TRANSPORT
#include "mcx_corebridge.h"
#endif

#ifdef MCX_IPC_TRANSPORT
#include "mcx_ipc.h"
#endif

const mcx_node_id_t g_mcx_node = MCX_LOCAL_NODE;
static mcx_node_ops_t *g_node_ops[MCX_NODE_QTY] = {0};
static uint32_t g_node_open_num[MCX_NODE_QTY] = {0};

mcx_status_t mcx_node_init(void)
{
#define MCX_LINK(node_a, node_b, node_ops, transport_ops) \
    g_node_ops[MCX_PEER_NODE(node_a, node_b)] = (mcx_node_ops_t *)&node_ops;
#include "mcx_link_table.h"
#undef MCX_LINK

    for (int i = 0; i < MCX_NODE_QTY; i++) {
        g_node_open_num[i] = 0;
    }

    return MCX_OK;
}

bool mcx_node_check_useful(mcx_node_id_t node)
{
    return node < MCX_NODE_QTY && g_node_ops[node] ? true : false;
}

mcx_node_id_t mcx_node_get_master(void)
{
#ifndef MCX_DSP_NODE
    /* This core is the master/arbiter itself. */
    return MCX_LOCAL_NODE;
#else
    /* DSP leaf: the single directly-linked peer is the master. */
    mcx_node_id_t master = MCX_NODE_NULL;
    uint32_t count = 0;

    for (mcx_node_id_t n = 0; n < MCX_NODE_QTY; n++) {
        if (g_node_ops[n] != NULL) {
            master = n;
            count++;
        }
    }

    /* A well-formed DSP leaf has exactly one peer (the master). */
    return (count == 1) ? master : MCX_NODE_NULL;
#endif
}

bool mcx_node_is_running(mcx_node_id_t node)
{
    if (!mcx_node_check_useful(node)) {
        return false;
    }

    return g_node_ops[node]->is_running(node);
}

bool mcx_node_is_opened(mcx_node_id_t node)
{
    if (!mcx_node_check_useful(node)) {
        return false;
    }

    return g_node_ops[node]->is_opened(node);
}

mcx_status_t mcx_node_open(mcx_node_id_t node)
{
    mcx_status_t ret = MCX_OK;
    uint32_t lock;

    if (!mcx_node_check_useful(node)) {
        return MCX_ERR_INVALID_PARAM;
    }

    lock = int_lock();
    if (g_node_open_num[node] == 0) {
        bool running = g_node_ops[node]->is_running(node);
        if (!running) {
            /* Not running: MCX owns its lifecycle, boot it (ref becomes 1). */
            int_unlock(lock);
            ret = g_node_ops[node]->open(node);
            if (ret != MCX_OK) {
                MCX_LOG_E("node_open  | BOOT FAIL | node=%02u status=%d", (unsigned)node, (int)ret);
                return ret;
            }
            lock = int_lock();
        } else {
            /* Already running (externally managed): seed ref to 1 so the
             * matching close() never reaches 0 and MCX never powers it off. */
            g_node_open_num[node] = 1;
            MCX_LOG_W("node_open  | EXTERNAL | node=%02u is_running=1 -> seed ref=1 (MCX will NEVER power off)",
                      (unsigned)node);
        }
    }

    g_node_open_num[node]++;
    int_unlock(lock);
    return MCX_OK;
}

mcx_status_t mcx_node_close(mcx_node_id_t node)
{
    uint32_t lock;

    if (!mcx_node_check_useful(node)) {
        return MCX_ERR_INVALID_PARAM;
    }

    lock = int_lock();
    if (g_node_open_num[node] > 0) {
        g_node_open_num[node]--;
        if (g_node_open_num[node] == 0) {
            int_unlock(lock);
            MCX_LOG_W("node_close | POWER OFF | node=%02u ref=0 -> ops->close()", (unsigned)node);
            return g_node_ops[node]->close(node);
        }
    } else {
        int_unlock(lock);
        MCX_LOG_E("node_close | NOT OPEN | node=%02u ref=0 (unbalanced close)", (unsigned)node);
        return MCX_ERR_NOT_OPEN;
    }
    int_unlock(lock);

    return MCX_OK;
}
