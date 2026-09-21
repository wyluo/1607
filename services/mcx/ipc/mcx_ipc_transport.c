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
#include "mcx_ipc_transport.h"
#include "mcx_ipc_node.h"
#include "mcx_ipc.h"
#include "mcx_utils.h"
#include "hal_timer.h"
#include "hal_cache.h"
#include "cmsis.h"
#if MCX_HAS_OS
#include "cmsis_os2.h"
#endif

static mcx_transport_recv_cb_t g_mcx_ipc_recv_cb = NULL;

#if MCX_HAS_OS
static osMutexId_t     g_mcx_ipc_send_mutex    = NULL;
static osSemaphoreId_t g_mcx_ipc_send_done_sem = NULL;
#else
static volatile uint8_t g_mcx_ipc_send_busy      = 0;
static volatile uint8_t g_mcx_ipc_send_done_flag = 0;
#endif

mcx_status_t mcx_ipc_transport_init(void *config)
{
    MCX_LOG_I("%s, mcx ipc transport v%d.%d.%d", MCX_IPC_BRANCH,
              MCX_IPC_VERSION_MAJOR, MCX_IPC_VERSION_MINOR, MCX_IPC_VERSION_PATCH);
#if MCX_HAS_OS
    if (g_mcx_ipc_send_mutex == NULL) {
        g_mcx_ipc_send_mutex = osMutexNew(NULL);
        ASSERT(g_mcx_ipc_send_mutex != NULL, "[%s] create mutex failed", __func__);
    }
    if (g_mcx_ipc_send_done_sem == NULL) {
        g_mcx_ipc_send_done_sem = osSemaphoreNew(1, 0, NULL);
        ASSERT(g_mcx_ipc_send_done_sem != NULL, "[%s] create sem failed", __func__);
    }
#else
    g_mcx_ipc_send_busy      = 0;
    g_mcx_ipc_send_done_flag = 0;
#endif
    return MCX_OK;
}

mcx_status_t mcx_ipc_transport_deinit(void)
{
#if MCX_HAS_OS
    if (g_mcx_ipc_send_done_sem != NULL) {
        osSemaphoreDelete(g_mcx_ipc_send_done_sem);
        g_mcx_ipc_send_done_sem = NULL;
    }
    if (g_mcx_ipc_send_mutex != NULL) {
        osMutexDelete(g_mcx_ipc_send_mutex);
        g_mcx_ipc_send_mutex = NULL;
    }
#else
    g_mcx_ipc_send_busy      = 0;
    g_mcx_ipc_send_done_flag = 0;
#endif
    return MCX_OK;
}

mcx_status_t mcx_ipc_transport_register_recv_cb(mcx_transport_recv_cb_t recv_cb)
{
    g_mcx_ipc_recv_cb = recv_cb;
    return MCX_OK;
}

uint32_t mcx_ipc_transport_get_max_msg_size(void)
{
    return 0xFFFF;
}

unsigned int mcx_ipc_received_handler(const void *data, unsigned int len)
{
    if (!mcx_is_valid_message_buffer(data, len)) {
        return len;
    }

    mcx_message_t *msg_ptr = (mcx_message_t *)data;

    if (g_mcx_ipc_recv_cb) {
        g_mcx_ipc_recv_cb(msg_ptr);
    } else {
        MCX_LOG_E("[%s] recv_cb is NULL", __func__);
    }

    return len;
}

void mcx_ipc_send_done_handler(const void* data, unsigned int len)
{
    (void)data;
    (void)len;
#if MCX_HAS_OS
    if (g_mcx_ipc_send_done_sem != NULL) {
        (void)osSemaphoreRelease(g_mcx_ipc_send_done_sem);
    }
#else
    g_mcx_ipc_send_done_flag = 1;
#endif
}

mcx_status_t mcx_ipc_transport_send(mcx_message_t *msg, uint32_t timeout_ms)
{
    ASSERT(msg != NULL, "[%s]:msg is NULL", __func__);

    const uint32_t retry_interval_ms = 5;
    const uint32_t default_window_ms = 500;
    uint32_t window_ms = (timeout_ms == 0) ? default_window_ms : timeout_ms;
    uint32_t elapsed_ms = 0;
    uint32_t attempt = 0;
    int ret = 0;
    mcx_status_t status;

#if MCX_HAS_OS
    if (g_mcx_ipc_send_mutex == NULL || g_mcx_ipc_send_done_sem == NULL) {
        MCX_LOG_E("[%s] not initialized", __func__);
        return MCX_ERR_NOT_INIT;
    }
    if (osMutexAcquire(g_mcx_ipc_send_mutex, window_ms) != osOK) {
        MCX_LOG_E("[%s] busy: dst=%u seq=%u", __func__, msg->dst_node, msg->sequence);
        return MCX_ERR_BUSY;
    }
    (void)osSemaphoreAcquire(g_mcx_ipc_send_done_sem, 0);
#else
    {
        uint32_t lock = int_lock();
        if (g_mcx_ipc_send_busy) {
            int_unlock(lock);
            MCX_LOG_E("[%s] busy: dst=%u seq=%u", __func__, msg->dst_node, msg->sequence);
            return MCX_ERR_BUSY;
        }
        g_mcx_ipc_send_busy      = 1;
        g_mcx_ipc_send_done_flag = 0;
        int_unlock(lock);
    }
#endif

    msg = ADDR_CPU_TO_DEV(msg);
#ifndef MCX_TARGET_NODE_HIFI
    hal_cache_sync(HAL_CACHE_ID_D_CACHE, (uint32_t)msg, mcx_message_get_size(msg));
#endif

    do {
        ret = mcx_ipc_node_send(msg->dst_node, (uint8_t *)msg, mcx_message_get_size(msg));
        if (ret == 0) {
            break;
        }

        attempt++;

        if (elapsed_ms + retry_interval_ms >= window_ms) {
            break;
        }
        hal_sys_timer_delay_us(retry_interval_ms * 1000);
        elapsed_ms += retry_interval_ms;
    } while (1);

    if (ret != 0) {
        MCX_LOG_E("[%s] send failed: dst=%u seq=%u ret=%d attempts=%u elapsed=%ums",
                  __func__, msg->dst_node, msg->sequence, ret, attempt, elapsed_ms);
        status = (elapsed_ms >= window_ms && timeout_ms != 0) ? MCX_ERR_TIMEOUT : MCX_ERR_SEND;
        goto out;
    }

    {
        uint32_t wait_ms = (window_ms > elapsed_ms) ? (window_ms - elapsed_ms) : 0;

#if MCX_HAS_OS
        if (wait_ms == 0) {
            wait_ms = retry_interval_ms;
        }
        if (osSemaphoreAcquire(g_mcx_ipc_send_done_sem, wait_ms) != osOK) {
            MCX_LOG_E("[%s] send_done timeout: dst=%u seq=%u wait=%ums",
                      __func__, msg->dst_node, msg->sequence, wait_ms);
            status = MCX_ERR_TIMEOUT;
            goto out;
        }
#else
        {
            uint32_t waited_ms = 0;
            while (1) {
                uint32_t lock = int_lock();
                uint8_t done = g_mcx_ipc_send_done_flag;
                int_unlock(lock);
                if (done) {
                    break;
                }
                if (waited_ms >= wait_ms) {
                    MCX_LOG_E("[%s] send_done timeout: dst=%u seq=%u wait=%ums",
                              __func__, msg->dst_node, msg->sequence, wait_ms);
                    status = MCX_ERR_TIMEOUT;
                    goto out;
                }
                hal_sys_timer_delay_us(retry_interval_ms * 1000);
                waited_ms += retry_interval_ms;
            }
        }
#endif
    }

    status = MCX_OK;

out:
#if MCX_HAS_OS
    (void)osMutexRelease(g_mcx_ipc_send_mutex);
#else
    {
        uint32_t lock = int_lock();
        g_mcx_ipc_send_busy = 0;
        int_unlock(lock);
    }
#endif
    return status;
}

const mcx_transport_ops_t mcx_ipc_transport_ops = {
    .init              = mcx_ipc_transport_init,
    .deinit            = mcx_ipc_transport_deinit,
    .send              = mcx_ipc_transport_send,
    .register_recv_cb  = mcx_ipc_transport_register_recv_cb,
    .get_max_msg_size  = mcx_ipc_transport_get_max_msg_size,
    .received_handler  = mcx_ipc_received_handler,
    .send_done_handler = mcx_ipc_send_done_handler,
};
