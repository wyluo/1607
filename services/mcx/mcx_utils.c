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

#include "mcx_utils.h"
#include "hal_cache.h"
#include "heap_api.h"
#include <string.h>
#include <cmsis.h>

static uint8_t g_mcx_msg_buff[MCX_MSG_BUFFER_SIZE] = {0};
static heap_handle_t g_mcx_heap_handle = NULL;

void mcx_heap_init(void)
{
    g_mcx_heap_handle = heap_register(g_mcx_msg_buff, sizeof(g_mcx_msg_buff));
}

uint8_t *mcx_heap_malloc(uint32_t size)
{
    if (size == 0)
        return NULL;

    uint32_t lock = int_lock();
    uint8_t *buff = heap_malloc(g_mcx_heap_handle, size);
    int_unlock(lock);

    if (buff)
        memset(buff, 0, size);

    return buff;
}

void mcx_heap_free(void *buff)
{
    if (buff == NULL) {
        return;
    }

    uint32_t lock = int_lock();
    heap_free(g_mcx_heap_handle, buff);
    int_unlock(lock);
}

uint32_t mcx_heap_get_free_size(void)
{
    return heap_free_size(g_mcx_heap_handle);
}

uint32_t mcx_message_get_size(const mcx_message_t *msg)
{
    if (msg == NULL) {
        return 0;
    }

    return sizeof(mcx_message_t) + msg->extension_len + msg->payload_len;
}

bool mcx_is_valid_message_buffer(const void *data, uint32_t len)
{
    const mcx_message_t *msg;

    if (data == NULL) {
        return false;
    }

    if (len < sizeof(mcx_message_t)) {
        return false;
    }

    msg = (const mcx_message_t *)data;

#ifndef MCX_TARGET_NODE_HIFI
    hal_cache_sync_invalidate(HAL_CACHE_ID_D_CACHE, (uint32_t)msg, mcx_message_get_size(msg));
#endif

    if (msg->magic != MCX_MSG_MAGIC) {
        return false;
    }

    if ((uint32_t)sizeof(mcx_message_t) + msg->extension_len + msg->payload_len > len) {
        return false;
    }

    return true;
}

mcx_message_t *mcx_message_clone(const mcx_message_t *msg)
{
    uint32_t msg_size;
    mcx_message_t *clone_msg;

    if (msg == NULL) {
        return NULL;
    }

    msg_size = mcx_message_get_size(msg);
    clone_msg = (mcx_message_t *)mcx_heap_malloc(msg_size);
    if (clone_msg == NULL) {
        return NULL;
    }

    memcpy(clone_msg, msg, msg_size);
    return clone_msg;
}

#if MCX_VERBOSE_TRACE
void mcx_log_message(const char *tag, const mcx_message_t *msg)
{
    if (msg == NULL) {
        MCX_LOG_D("mcx msg | %-20s | msg=NULL", (tag != NULL) ? tag : "?");
        return;
    }

    /* Column-aligned one-line trace format (stable tokens for regex search). */
    MCX_LOG_D("mcx msg | %-20s | type=%03u flags=0x%02x src=%02u dst=%02u "
              "seq=%04u len=%04u ext=%02u",
              (tag != NULL) ? tag : "?",
              (unsigned)msg->type, (unsigned)msg->flags,
              (unsigned)msg->src_node, (unsigned)msg->dst_node,
              (unsigned)msg->sequence, (unsigned)msg->payload_len,
              (unsigned)msg->extension_len);
}
#endif

const char *mcx_node_name(mcx_node_id_t node)
{
    switch (node) {
    case MCX_NODE_BTH:        return "BTH";
    case MCX_NODE_M55:        return "M55";
    case MCX_NODE_HIFI:       return "HIFI";
    case MCX_NODE_SENS:       return "SENS";
    case MCX_NODE_CP_SUBSYS:  return "CP0";
    case MCX_NODE_CP_SUBSYS1: return "CP1";
    case MCX_NODE_CP_SUBSYS2: return "CP2";
    case MCX_NODE_CP:         return "CP";
    default:                  return "??";
    }
}
