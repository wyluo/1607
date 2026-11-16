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
#include "cmsis.h"
#include "plat_types.h"
#include "hal_timer.h"
#include "app_utils.h"
#include "string.h"
#include "hal_location.h"
#include "mcpp_server.h"
#include "mcpp_cmd.h"
#include "mcpp_core.h"
#include "mcpp_fifo.h"
#include "mcpp_common.h"
#include "mcpp_srv_heap.h"
#include "mcpp_srv_pcm.h"

#define MCPP_SRV_SIGNAL_DATA_COME    (0x1)
#define MCPP_SRV_SIGNAL_OPEN         (0x2)
#define MCPP_SRV_SIGNAL_CLOSE        (0x3)
#define MCPP_SRV_SIGNAL_SET_CFG      (0x4)
#define MCPP_SRV_SIGNAL_CTRL         (0x5)
#define MCPP_SRV_SIGNAL_CTRL_DATA    (0x6)

/* Return value of mcpp_srv_stream_ctl_with_ctx() when the request was
 * dispatched to the mcpp server thread (APP_MCPP_SYNC): the thread sends the
 * response itself after the algo ctl has been executed, so the receive
 * handler must not respond. Any other value: the response follows from the
 * calling context. */
#define MCPP_SRV_CTL_RESPONSE_DEFERRED  (1)

#define MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER  (16)

extern const algo_descriptor_t __mcpp_algo_descriptor_table_start[];
extern const algo_descriptor_t __mcpp_algo_descriptor_table_end[];

static _MCPP_SRV_CFG_T *use_name_find_srv_cfg(const char *name);
static const algo_process_stream_t *use_algo_name_get_algo_process_cfg(const char *algo_name);

static _MCPP_SRV_CFG_T g_mcpp_srv_cfg[MCPP_MAX_USER_NUMBER] = {0};
static uint32_t g_server_register_number = 0;
static char *g_quick_cmd_head = "QUICK_CMD";

static uint32_t *mcpp_srv_get_register_number_ptr(void) { return &g_server_register_number; }
static _MCPP_SRV_CFG_T *mcpp_srv_use_name_find_srv_cfg(const char *name) { return use_name_find_srv_cfg(name); }
static const algo_process_stream_t *mcpp_srv_use_algo_name_get_algo_process_cfg(const char *algo_name) {
    return use_algo_name_get_algo_process_cfg(algo_name);
}
static const char *mcpp_srv_get_quick_cmd_head(void) { return g_quick_cmd_head; }

// static struct mcpp_fifo g_cmd_fifo;

#ifdef MCPP_SERVER_THREAD_DEBUG
static int32_t g_process_time_pre = 0;
static int32_t *mcpp_srv_get_process_time_pre_ptr(void) { return &g_process_time_pre; }
#endif

static const MCPP_SRV_PCM_CTX_T g_mcpp_srv_pcm_ctx = {
    .get_register_number_ptr = mcpp_srv_get_register_number_ptr,
    .use_name_find_srv_cfg = mcpp_srv_use_name_find_srv_cfg,
    .use_algo_name_get_algo_process_cfg = mcpp_srv_use_algo_name_get_algo_process_cfg,
    .get_quick_cmd_head = mcpp_srv_get_quick_cmd_head,
#ifdef MCPP_SERVER_THREAD_DEBUG
    .get_process_time_pre_ptr = mcpp_srv_get_process_time_pre_ptr,
#endif
};

#ifdef RTOS
static const osMutexAttr_t MCPP_Server_MutexAttr = {
    .name = "MCPP_Server_MUTEX",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};
static osMutexId_t g_mcpp_server_mutex_id = NULL;

static const osMutexAttr_t MCPP_Pool_MutexAttr = {
    .name = "MCPP_Pool_MUTEX",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};
static osMutexId_t g_mcpp_pool_mutex_id = NULL;

static MCPP_DATA_LOC mcpp_srv_thread_entry_t g_mcpp_srv_thread_pool[MCPP_MAX_SRV_THREAD_NUMBER] = {0};
static MCPP_DATA_LOC mcpp_srv_completion_t g_mcpp_srv_completion_pool[MCPP_SRV_COMPLETION_MAX_NUM] = {0};
#endif

void mcpp_srv_lock_init(void)
{
#ifdef RTOS
    if (g_mcpp_server_mutex_id == NULL) {
        g_mcpp_server_mutex_id = osMutexNew(&MCPP_Server_MutexAttr);
        ASSERT(g_mcpp_server_mutex_id, "[%s]:mutex init error", __func__);
    }
    if (g_mcpp_pool_mutex_id == NULL) {
        g_mcpp_pool_mutex_id = osMutexNew(&MCPP_Pool_MutexAttr);
        ASSERT(g_mcpp_pool_mutex_id, "[%s]:pool mutex init error", __func__);
    }
    for (int i = 0; i < MCPP_SRV_COMPLETION_MAX_NUM; i++) {
        if (g_mcpp_srv_completion_pool[i].sem == NULL) {
            g_mcpp_srv_completion_pool[i].sem = osSemaphoreNew(1, 0, NULL);
            ASSERT(g_mcpp_srv_completion_pool[i].sem,
                   "[%s]:completion sem init error", __func__);
        }
    }
#endif
}

void mcpp_srv_lock(void)
{
#ifdef RTOS
    osMutexAcquire(g_mcpp_server_mutex_id, osWaitForever);
#endif
}

void mcpp_srv_unlock(void)
{
#ifdef RTOS
    osMutexRelease(g_mcpp_server_mutex_id);
#endif
}

static POSSIBLY_UNUSED void print_mcpp_version(void)
{
    MCPP_LOG_I("Core:%d. Version:%s", g_mcpp_core, MCPP_VERSION_STRING);
}

static _MCPP_SRV_CFG_T *get_empty_srv_cfg(void)
{
    for (int i = 0; i < MCPP_MAX_USER_NUMBER; i++) {
        if (g_mcpp_srv_cfg[i].name == NULL) {
#if 1
            memset(&g_mcpp_srv_cfg[i], 0, sizeof(_MCPP_SRV_CFG_T));
#endif
            return &g_mcpp_srv_cfg[i];
        }
    }

    return NULL;
}

static _MCPP_SRV_CFG_T *use_name_find_srv_cfg(const char *name)
{
    for (int i = 0; i < MCPP_MAX_USER_NUMBER; i++) {
        if (g_mcpp_srv_cfg[i].name != NULL) {
            if (strcmp(g_mcpp_srv_cfg[i].name, name) == 0) {
                return &g_mcpp_srv_cfg[i];
            }
        }
    }
    MCPP_LOG_I("[%s]: Can't find srv cfg, %s", __func__, name);

    return NULL;
}

static _MCPP_SRV_CFG_T *use_name_get_srv_cfg(const char *name)
{
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        srv_cfg = get_empty_srv_cfg();
    }

    return srv_cfg;
}

static const algo_process_stream_t *use_algo_name_get_algo_process_cfg(const char *algo_name)
{
    const algo_descriptor_t *p = __mcpp_algo_descriptor_table_start;

    while (p < __mcpp_algo_descriptor_table_end) {
        if (p->algo_name && strcmp(p->algo_name, algo_name) == 0) {
            return p->algo_ptr;
        }
        p++;
    }

    ASSERT(false, "%s error! Can't find algo_process_cfg, name:%s", __func__, algo_name);

    return NULL;
}

static _MCPP_SRV_CFG_T *use_algo_name_get_srv_cfg(const char *algo_name, int32_t *stream_index, int32_t *server_index)
{
    for (int i = 0; i < MCPP_MAX_USER_NUMBER; i++) {
        if (g_mcpp_srv_cfg[i].name != NULL) {
            _MCPP_SRV_CFG_T *srv_cfg = &g_mcpp_srv_cfg[i];
            _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
            for (int j = 0; j < APP_MCPP_STREAM_INDEX_MAX; j++) {
                if (struct_cfg->stream[j].stream_enable && srv_cfg->server_stream_opened[j]) {
                    for (int k = 0; k < APP_MCPP_SERVER_CORE_INDEX_MAX; k++) {
                        if ((struct_cfg->stream[j].server_core[k] == g_mcpp_core) &&
                        (strcmp(struct_cfg->stream[j].pcm_info[k].algo_name, algo_name) == 0)) {
                            *stream_index = j;
                            *server_index = k;
                            return srv_cfg;
                        }
                    }
                }
            }
        }
    }

    MCPP_LOG_I("%s error! Can't find srv_cfg, algo_name:%s", __func__, algo_name);
    return NULL;
}

typedef bool (*mcpp_srv_send_ctl_to_client_hook_t)(const char *algo_name, int32_t ctl, void *ptr, uint16_t ptr_len);
static mcpp_srv_send_ctl_to_client_hook_t g_mcpp_srv_send_ctl_to_client_hook = NULL;

void mcpp_srv_register_send_ctl_to_client_hook(mcpp_srv_send_ctl_to_client_hook_t hook)
{
    g_mcpp_srv_send_ctl_to_client_hook = hook;
}

/* Forward declarations for internal _with_ctx variants (defined later). */
static int32_t mcpp_srv_stream_open_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info, uint16_t info_len, void *response_ctx);
static int32_t mcpp_srv_stream_close_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *response_ctx);
static int32_t mcpp_srv_stream_set_cfg_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info, uint16_t info_len, void *response_ctx);
static int32_t mcpp_srv_stream_ctl_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type,
                            void *response_ctx);

int32_t mcpp_srv_received_cmd_handler(uint8_t *ptr, uint16_t len, void *response_ctx)
{
    ASSERT(mcpp_check_rpc_cmd(ptr, len), "[%s] cmd len error:%d", __func__, len);

    MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)ptr;
    if (rpc_ptr->core_client == g_mcpp_core) {
        return -1;
    }

    if (rpc_ptr->cmd <= MCPP_RPC_CMD_CTRL) {
        MCPP_LOG_I("[%s]: The user is %s, cmd is %d", __func__, rpc_ptr->name, rpc_ptr->cmd);
    }

    int32_t ret = 0;

    switch (rpc_ptr->cmd)
    {
    case MCPP_RPC_CMD_OPEN:
        ASSERT(rpc_ptr->params[1] == sizeof(_MCPP_STRUCT_CONFIG_T),
            "[%s] len(%d) != %d", __func__, rpc_ptr->params[1], sizeof(_MCPP_STRUCT_CONFIG_T));
        mcpp_srv_stream_open_with_ctx(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, (void *)rpc_ptr->params[0], rpc_ptr->params[1],
                            response_ctx);
        ret = 1;
        break;
    case MCPP_RPC_CMD_CLOSE:
        mcpp_srv_stream_close_with_ctx(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, response_ctx);
        ret = 1;
        break;
    case MCPP_RPC_CMD_SET_CFG:
        mcpp_srv_stream_set_cfg_with_ctx(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, (void *)rpc_ptr->params[0], rpc_ptr->params[1],
                            response_ctx);
        ret = 1;
        break;
    case MCPP_RPC_CMD_CTRL: {
        int32_t ctl_ret = mcpp_srv_stream_ctl_with_ctx(rpc_ptr->name, rpc_ptr->core_server,
                            rpc_ptr->stream_index, rpc_ptr->server_index, rpc_ptr->params[2],
                            (void *)rpc_ptr->params[0], rpc_ptr->params[1], rpc_ptr->params[3],
                            response_ctx);
        /* Non-deferred ctls (APP_MCPP_SYNC_IMMED inline execution, APP_MCPP_ASYNC
         * ack, APP_MCPP_NOTIFY payload copy, and APP_MCPP_SYNC on streams without
         * a server thread) respond now so the requesting peer is not blocked
         * until timeout. Deferred APP_MCPP_SYNC is responded by the server
         * thread after the algo ctl has run, so the blocked requester wakes up
         * with the execution done. Mark the message as claimed either way. */
        if (ctl_ret != MCPP_SRV_CTL_RESPONSE_DEFERRED) {
            mcpp_cmd_respond_async(response_ctx);
        }
        ret = 1;
        break;
    }
    case MCPP_RPC_CMD_DATA:
        mcpp_srv_stream_ctl(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, rpc_ptr->params[2], mcpp_rpc_data_buf(ptr),
                            (uint16_t)mcpp_rpc_data_len(len), rpc_ptr->params[3]);
        break;
    case MCPP_RPC_CMD_PROCESS:
        mcpp_srv_stream_process(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, (void *)rpc_ptr->params[0], rpc_ptr->params[1]);
        break;
    default:
        ASSERT(false, "[%s]:cmd:%d is wrong!", __func__, rpc_ptr->cmd);
        break;
    }

    return ret;
}

static void pcm_process_set_cfg(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    const char *name = msg->name;
    APP_MCPP_STREAM_INDEX_T stream_index = msg->stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index = msg->server_index;

    MCPP_LOG_I("%s, name:%s, stream_index:%d, server_index:%d",
        __func__, name, stream_index, server_index);

    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);

    srv_cfg->algo_ptr[stream_index][server_index]->set_cfg(msg->ptr, msg->ptr_len);
}

static void pcm_process_ctl(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    const char *name = msg->name;
    APP_MCPP_STREAM_INDEX_T stream_index = msg->stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index = msg->server_index;
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    APP_MCPP_ALGO_CTL_T *algo_ctl = (APP_MCPP_ALGO_CTL_T *)msg->ptr;

    MCPP_LOG_I("%s, name:%s, stream_index:%d, server_index:%d, sync:%d",
        __func__, name, stream_index, server_index, algo_ctl->sync_type);

    srv_cfg->algo_ptr[stream_index][server_index]->ctl(algo_ctl->ctl, algo_ctl->ptr, algo_ctl->ptr_len);
}

static void pcm_process_send_ctl_done(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    mcpp_srv_pcm_forward_ctl_to_client(&g_mcpp_srv_pcm_ctx, msg);
}

static void pcm_process_send_ctl_data_done(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    const char *name = msg->name;
    APP_MCPP_STREAM_INDEX_T stream_index = msg->stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index = msg->server_index;

    MCPP_LOG_I("%s, name:%s, stream_index:%d, server_index:%d",
        __func__, name, stream_index, server_index);

    APP_MCPP_ALGO_CTL_T *algo_ctl = (APP_MCPP_ALGO_CTL_T *)msg->ptr;

    mcpp_srv_heap_free(algo_ctl->ptr, 1);
}

MCPP_TEXT_LOC
void pcm_process_send_ctl_to_client(const char *algo_name, int32_t ctl, void *ptr, uint16_t ptr_len)
{
    if (g_mcpp_srv_send_ctl_to_client_hook &&
        g_mcpp_srv_send_ctl_to_client_hook(algo_name, ctl, ptr, ptr_len)) {
        return;
    }

    int32_t stream_index = 0;
    int32_t server_index = 0;

    _MCPP_SRV_CFG_T *srv_cfg = use_algo_name_get_srv_cfg(algo_name, &stream_index, &server_index);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s, The algorithm has not been opened or has been closed.", __func__);
        return;
    }

    APP_MCPP_ALGO_CTL_T *algo_ctl = (APP_MCPP_ALGO_CTL_T *)mcpp_srv_heap_calloc(sizeof(APP_MCPP_ALGO_CTL_T), 1, 0);
    algo_ctl->ctl = ctl;
    algo_ctl->ptr_len = ptr_len;
    algo_ctl->sync_type = APP_MCPP_NOTIFY;

    uint8_t *ctl_ptr = (uint8_t *)mcpp_srv_heap_calloc(ptr_len, 1, 0);
    memcpy(ctl_ptr, ptr, ptr_len);
    algo_ctl->ptr = ctl_ptr;

    MCPP_SERVER_MAILBOX_MSG_T msg;
    msg.name = srv_cfg->name;
    msg.client_core = srv_cfg->struct_cfg->client_core;
    msg.stream_index = stream_index;
    msg.server_index = server_index;
    msg.ptr = (uint8_t *)algo_ctl;
    msg.ptr_len = sizeof(APP_MCPP_ALGO_CTL_T);
    msg.response_ctx = NULL;

    pcm_process_send_ctl_done(&msg);
    mcpp_srv_heap_free(ctl_ptr, 0);
    mcpp_srv_heap_free(algo_ctl, 0);
}

/* ===== Per-thread work list processing (RTOS) ===== */
#ifdef RTOS
static bool mcpp_srv_process_is_ready(mcpp_srv_thread_entry_t *entry)
{
    for (int i = 0; i < (APP_MCPP_STREAM_INDEX_MAX * APP_MCPP_SERVER_CORE_INDEX_MAX); i++) {
        if (!entry->works[i].used) {
            continue;
        }
        mcpp_srv_work_t *work = &entry->works[i];
        _MCPP_STRUCT_CONFIG_T *struct_cfg = work->srv_cfg->struct_cfg;
        if (struct_cfg->opened_flag == false) {
            continue;
        }
        if (struct_cfg->stream_opened[work->stream_index] == false ||
            work->srv_cfg->server_stream_opened[work->stream_index] == false) {
            continue;
        }
        if (struct_cfg->stream[work->stream_index].server_core[work->server_index] == g_mcpp_core) {
            if (mcpp_srv_pcm_fifo_is_ready(struct_cfg, work->stream_index, work->server_index)) {
                return true;
            }
        }
    }
    return false;
}

static void mcpp_srv_process(mcpp_srv_thread_entry_t *entry)
{
    for (int i = 0; i < (APP_MCPP_STREAM_INDEX_MAX * APP_MCPP_SERVER_CORE_INDEX_MAX); i++) {
        if (!entry->works[i].used) {
            continue;
        }
        mcpp_srv_work_t *work = &entry->works[i];
        _MCPP_STRUCT_CONFIG_T *struct_cfg = work->srv_cfg->struct_cfg;
        if (struct_cfg->opened_flag == false) {
            continue;
        }
        if (struct_cfg->stream_opened[work->stream_index] == false ||
            work->srv_cfg->server_stream_opened[work->stream_index] == false) {
            continue;
        }
        if (struct_cfg->stream[work->stream_index].server_core[work->server_index] == g_mcpp_core) {
            mcpp_srv_process_pcm(&g_mcpp_srv_pcm_ctx, work->srv_cfg, work->stream_index, work->server_index);
        }
    }
}

/* ===== Priority mapping ===== */

static osPriority_t mcpp_srv_prio_value_to_os_prio(uint32_t prio_value)
{
    int32_t prio = (int32_t)MCPP_SRV_THREAD_BASE_PRIORITY -
                   (int32_t)(prio_value * MCPP_SRV_THREAD_PRIORITY_STEP);
    if (prio < (int32_t)MCPP_SRV_THREAD_MIN_PRIORITY) {
        prio = (int32_t)MCPP_SRV_THREAD_MIN_PRIORITY;
    }
    return (osPriority_t)prio;
}

/* ===== Pool lock ===== */

static void mcpp_srv_pool_lock(void)
{
    osMutexAcquire(g_mcpp_pool_mutex_id, osWaitForever);
}

static void mcpp_srv_pool_unlock(void)
{
    osMutexRelease(g_mcpp_pool_mutex_id);
}

/* ===== Same-core completion pool ===== */

static mcpp_srv_completion_t *mcpp_srv_completion_alloc(void)
{
    mcpp_srv_pool_lock();
    mcpp_srv_completion_t *c = NULL;
    for (int i = 0; i < MCPP_SRV_COMPLETION_MAX_NUM; i++) {
        if (!g_mcpp_srv_completion_pool[i].used) {
            g_mcpp_srv_completion_pool[i].used = true;
            g_mcpp_srv_completion_pool[i].magic = MCPP_SRV_COMPLETION_MAGIC;
            /* Drain a stale release left by a previous timed-out request. */
            (void)osSemaphoreAcquire(g_mcpp_srv_completion_pool[i].sem, 0);
            c = &g_mcpp_srv_completion_pool[i];
            break;
        }
    }
    mcpp_srv_pool_unlock();
    ASSERT(c, "%s: completion pool exhausted", __func__);
    return c;
}

static void mcpp_srv_completion_free(mcpp_srv_completion_t *c)
{
    mcpp_srv_pool_lock();
    c->used = false;
    mcpp_srv_pool_unlock();
}

/* Forward declaration: thread body is referenced by mcpp_srv_thread_acquire
 * but defined later in this file. */
static void mcpp_srv_thread_entry(void *argument);

/* ===== Thread pool management ===== */

static mcpp_srv_thread_entry_t *mcpp_srv_thread_find(uint32_t priority)
{
    mcpp_srv_thread_entry_t *found = NULL;
    mcpp_srv_pool_lock();
    for (int i = 0; i < MCPP_MAX_SRV_THREAD_NUMBER; i++) {
        if (g_mcpp_srv_thread_pool[i].used &&
            g_mcpp_srv_thread_pool[i].priority == priority) {
            found = &g_mcpp_srv_thread_pool[i];
            break;
        }
    }
    mcpp_srv_pool_unlock();
    return found;
}

static mcpp_srv_thread_entry_t *mcpp_srv_thread_acquire(uint32_t priority)
{
    mcpp_srv_thread_entry_t *entry = NULL;

    mcpp_srv_pool_lock();

    /* 1. Reuse existing entry with matching priority */
    for (int i = 0; i < MCPP_MAX_SRV_THREAD_NUMBER; i++) {
        if (g_mcpp_srv_thread_pool[i].used &&
            g_mcpp_srv_thread_pool[i].priority == priority) {
            entry = &g_mcpp_srv_thread_pool[i];
            entry->register_number += 1;
            mcpp_srv_pool_unlock();
            return entry;
        }
    }

    /* 2. Create new thread in a free slot */
    for (int i = 0; i < MCPP_MAX_SRV_THREAD_NUMBER; i++) {
        if (!g_mcpp_srv_thread_pool[i].used) {
            entry = &g_mcpp_srv_thread_pool[i];
            memset(entry, 0, sizeof(mcpp_srv_thread_entry_t));
            entry->used = true;
            entry->priority = priority;
            entry->os_priority = mcpp_srv_prio_value_to_os_prio(priority);
            entry->register_number = 1;

            entry->msg_tid = osMessageQueueNew(MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER,
                                               sizeof(MCPP_SERVER_MAILBOX_MSG_T), NULL);
            ASSERT(entry->msg_tid, "mcpp_srv msg_tid init failure");

            osThreadAttr_t thread_attr = {
                .name = "mcpp_srv",
                .priority = entry->os_priority,
                .stack_size = 5 * 1024
            };
            entry->thread_tid = osThreadNew(mcpp_srv_thread_entry, entry, &thread_attr);
            ASSERT(entry->thread_tid, "mcpp_srv_thread init failure");

            MCPP_LOG_I("%s: create thread, priority_value=%d, os_priority=%d",
                       __func__, entry->priority, (int)entry->os_priority);

            mcpp_srv_pool_unlock();
            return entry;
        }
    }

    /* 3. Pool full: reuse nearest priority entry */
    mcpp_srv_thread_entry_t *nearest = NULL;
    uint32_t min_diff = UINT32_MAX;
    for (int i = 0; i < MCPP_MAX_SRV_THREAD_NUMBER; i++) {
        if (g_mcpp_srv_thread_pool[i].used) {
            uint32_t diff = g_mcpp_srv_thread_pool[i].priority > priority ?
                g_mcpp_srv_thread_pool[i].priority - priority :
                priority - g_mcpp_srv_thread_pool[i].priority;
            if (diff < min_diff) {
                min_diff = diff;
                nearest = &g_mcpp_srv_thread_pool[i];
            }
        }
    }
    if (nearest != NULL) {
        MCPP_LOG_I("%s: reuse priority %d for requested %d",
                   __func__, nearest->priority, priority);
        nearest->register_number += 1;
        mcpp_srv_pool_unlock();
        return nearest;
    }

    ASSERT(false, "%s: no thread available", __func__);
    mcpp_srv_pool_unlock();
    return NULL;
}

static void mcpp_srv_thread_release(mcpp_srv_thread_entry_t *entry)
{
    mcpp_srv_pool_lock();
    if (entry->register_number > 0) {
        entry->register_number -= 1;
    }
    mcpp_srv_pool_unlock();
}

/* ===== Work config management ===== */

static void mcpp_srv_work_add(mcpp_srv_thread_entry_t *entry,
                              _MCPP_SRV_CFG_T *srv_cfg,
                              APP_MCPP_STREAM_INDEX_T stream_index,
                              APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    mcpp_srv_pool_lock();
    for (int i = 0; i < (APP_MCPP_STREAM_INDEX_MAX * APP_MCPP_SERVER_CORE_INDEX_MAX); i++) {
        if (!entry->works[i].used) {
            entry->works[i].srv_cfg = srv_cfg;
            entry->works[i].stream_index = stream_index;
            entry->works[i].server_index = server_index;
            entry->works[i].used = true;
            mcpp_srv_pool_unlock();
            return;
        }
    }
    MCPP_LOG_I("%s: work list full", __func__);
    mcpp_srv_pool_unlock();
}

static void mcpp_srv_work_del(mcpp_srv_thread_entry_t *entry,
                              _MCPP_SRV_CFG_T *srv_cfg,
                              APP_MCPP_STREAM_INDEX_T stream_index,
                              APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    mcpp_srv_pool_lock();
    for (int i = 0; i < (APP_MCPP_STREAM_INDEX_MAX * APP_MCPP_SERVER_CORE_INDEX_MAX); i++) {
        if (entry->works[i].used &&
            entry->works[i].srv_cfg == srv_cfg &&
            entry->works[i].stream_index == stream_index &&
            entry->works[i].server_index == server_index) {
            entry->works[i].used = false;
            entry->works[i].srv_cfg = NULL;
            mcpp_srv_pool_unlock();
            return;
        }
    }
    MCPP_LOG_I("%s: work not found", __func__);
    mcpp_srv_pool_unlock();
}

/* ===== Unified thread body ===== */

MCPP_TEXT_LOC static void mcpp_srv_thread_entry(void *argument)
{
    mcpp_srv_thread_entry_t *entry = (mcpp_srv_thread_entry_t *)argument;
    MCPP_SERVER_MAILBOX_MSG_T msg;
    osStatus_t status;

    while (1) {
        while (osMessageQueueGetCount(entry->msg_tid) > 0) {
            status = osMessageQueueGet(entry->msg_tid, &msg, NULL, 0U);
            if (status == osOK) {
                switch (msg.thread_signal) {
                    case MCPP_SRV_SIGNAL_CLOSE: {
                        _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(msg.name);
                        mcpp_srv_work_del(entry, srv_cfg, msg.stream_index, msg.server_index);
                        mcpp_srv_pcm_process_deinit(&g_mcpp_srv_pcm_ctx, msg.name, msg.stream_index, msg.server_index);
                        mcpp_srv_thread_release(entry);
                        mcpp_cmd_respond_async(msg.response_ctx);
                        osThreadSetPriority(entry->thread_tid, entry->os_priority);
                        break;
                    }
                    case MCPP_SRV_SIGNAL_OPEN:
                        mcpp_srv_pcm_process_init(&g_mcpp_srv_pcm_ctx, msg.name, msg.stream_index, msg.server_index);
                        mcpp_cmd_respond_async(msg.response_ctx);
                        osThreadSetPriority(entry->thread_tid, entry->os_priority);
                        break;
                    case MCPP_SRV_SIGNAL_SET_CFG:
                        pcm_process_set_cfg(&msg);
                        mcpp_cmd_respond_async(msg.response_ctx);
                        osThreadSetPriority(entry->thread_tid, entry->os_priority);
                        break;
                    case MCPP_SRV_SIGNAL_CTRL: {
                        APP_MCPP_ALGO_CTL_T *algo_ctl = (APP_MCPP_ALGO_CTL_T *)msg.ptr;
                        pcm_process_ctl(&msg);
                        if (algo_ctl->sync_type != APP_MCPP_SYNC) {
                            /* ASYNC completion echo via the reverse DATA path.
                             * APP_MCPP_SYNC delivers no echo: the blocked
                             * requester is released by the response below,
                             * sent only after the algo ctl has run. */
                            pcm_process_send_ctl_done(&msg);
                        }
                        mcpp_srv_heap_free(msg.ptr, 0);
                        mcpp_cmd_respond_async(msg.response_ctx);
                        osThreadSetPriority(entry->thread_tid, entry->os_priority);
                        break;
                    }
                    case MCPP_SRV_SIGNAL_CTRL_DATA:
                        pcm_process_ctl(&msg);
                        pcm_process_send_ctl_data_done(&msg);
                        mcpp_srv_heap_free(msg.ptr, 0);
                        osThreadSetPriority(entry->thread_tid, entry->os_priority);
                        break;
                    default:
                        break;
                }
            } else {
                MCPP_LOG_D("%s, osMessageQueue status:%d", __func__, status);
                break;
            }
        }

        while (osMessageQueueGetCount(entry->msg_tid) == 0 && mcpp_srv_process_is_ready(entry)) {
            mcpp_srv_process(entry);
        }

        /* Self-destruct when no more work and no pending messages */
        mcpp_srv_pool_lock();
        if (entry->register_number == 0 &&
            osMessageQueueGetCount(entry->msg_tid) == 0) {
            osMessageQueueId_t msg_tid = entry->msg_tid;
            entry->used = false;
            entry->thread_tid = NULL;
            entry->msg_tid = NULL;
            mcpp_srv_pool_unlock();
            MCPP_LOG_I("%s: destroy thread, priority_value=%d, os_priority=%d",
                       __func__, entry->priority, (int)entry->os_priority);
            osMessageQueueDelete(msg_tid);
            osThreadExit();
        }
        mcpp_srv_pool_unlock();

        if (osMessageQueueGetCount(entry->msg_tid) == 0 && !mcpp_srv_process_is_ready(entry)) {
#ifdef MCPP_TRIGGER_DSP_PROCESS
            osThreadFlagsWait(0xFFFF, osFlagsWaitAny, osWaitForever);
#else
            osThreadFlagsWait(0xFFFF, osFlagsWaitAny, 1);
#endif
        }
    }
}

/* ===== Server open (no pre-creation) ===== */

MCPP_TEXT_LOC void mcpp_srv_open(void)
{
#ifdef MCPP_SRV_CORE_SIMPLE_COMPILATION
    print_mcpp_version();
    mcpp_cmd_init();
#endif

    mcpp_srv_lock_init();
    mcpp_cmd_received_server_cb_register(mcpp_srv_received_cmd_handler);

#if defined(MCPP_DSP_CORE) && !defined(MCPP_CMD_SIMPLE_COMPILATION)
    mcpp_cmd_dsp_recv_setup();
#endif

    /* Thread pool is zero-initialized; threads are created on demand. */
}

/* ===== Message dispatch to thread by priority ===== */

static bool _put_os_message_to_srv_thread(MCPP_SERVER_MAILBOX_MSG_T *msg,
                                          osPriority_t boost_priority)
{
    mcpp_srv_thread_entry_t *entry = mcpp_srv_thread_find(msg->priority);
    if (entry == NULL) {
        MCPP_LOG_I("%s: can't find thread for priority:%d", __func__, msg->priority);
        return false;
    }

    /* A local APP_MCPP_SYNC ctrl (dispatched without an mcx response
     * handle) must not return to the caller before the server thread has
     * executed the algo ctl, so it waits for the completion like the
     * same-core OPEN/CLOSE/SET_CFG requests do. The SYNC wait must not
     * depend on the stream's client core: a locally dispatched SYNC ctrl on
     * a remote-client stream has no response handle either, and without the
     * wait it would degrade to fire-and-forget. */
    bool sync_ctl_wait = msg->thread_signal == MCPP_SRV_SIGNAL_CTRL &&
        ((APP_MCPP_ALGO_CTL_T *)msg->ptr)->sync_type == APP_MCPP_SYNC;

    mcpp_srv_completion_t *comp = NULL;
    bool wait_completion = false;
    if (msg->response_ctx == NULL &&
        (sync_ctl_wait ||
         (msg->client_core == g_mcpp_core &&
          (msg->thread_signal == MCPP_SRV_SIGNAL_OPEN ||
           msg->thread_signal == MCPP_SRV_SIGNAL_CLOSE ||
           msg->thread_signal == MCPP_SRV_SIGNAL_SET_CFG)))) {
        comp = mcpp_srv_completion_alloc();
        msg->response_ctx = comp;
        wait_completion = true;
    }

    if (osMessageQueuePut(entry->msg_tid, msg, 0U, 0U) != osOK) {
        MCPP_LOG_I("%s: msg queue put fail, signal:%d, name:%s",
                   __func__, msg->thread_signal, msg->name);
        if (wait_completion) {
            mcpp_srv_completion_free(comp);
            msg->response_ctx = NULL;
        }
        return false;
    }
    osThreadSetPriority(entry->thread_tid, boost_priority);
    osThreadFlagsSet(entry->thread_tid, 1 << msg->thread_signal);

    if (wait_completion) {
#ifdef MCPP_FRAMEWORK_DEBUG
        uint32_t wait_pre = hal_fast_sys_timer_get();
#endif
        osStatus_t st = osSemaphoreAcquire(comp->sem, MCPP_SRV_COMPLETION_TIMEOUT_MS);
#ifdef MCPP_FRAMEWORK_DEBUG
        uint32_t wait_us = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - wait_pre);
        MCPP_LOG_I("%s: same-core completion signal:%d(%s) name:%s acquire:%dus %s",
                   __func__, msg->thread_signal,
                   msg->thread_signal == MCPP_SRV_SIGNAL_OPEN  ? "OPEN"  :
                   msg->thread_signal == MCPP_SRV_SIGNAL_CLOSE ? "CLOSE" :
                   msg->thread_signal == MCPP_SRV_SIGNAL_CTRL  ? "CTRL"  : "SET_CFG",
                   msg->name, (int)wait_us,
                   st == osOK ? "ok" : "timeout");
#endif
        if (st != osOK) {
            MCPP_LOG_I("%s: same-core completion timeout, signal:%d, name:%s",
                       __func__, msg->thread_signal, msg->name);
        }

        mcpp_srv_completion_free(comp);
        msg->response_ctx = NULL;
    } else if (msg->client_core == g_mcpp_core) {
        osDelay(1);
    }

    return true;
}

static void mcpp_srv_single_thread_stream_open(const char *name,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &struct_cfg->stream[stream_index].pcm_info[server_index];

    mcpp_srv_pcm_heap_init(&g_mcpp_srv_pcm_ctx, srv_cfg->name);

    uint32_t pcm_in_len = pcm_info->in.algo_frame_len * pcm_info->in.channel_num * pcm_info->in.sample_bytes;
    uint32_t pcm_out_len = pcm_info->out.frame_len * pcm_info->out.channel_num * pcm_info->out.sample_bytes;

    uint32_t pcm_len = pcm_in_len > pcm_out_len ? pcm_in_len : pcm_out_len;

    srv_cfg->interlaved_pcm_buf[stream_index][server_index] = (uint8_t *)mcpp_srv_heap_calloc(pcm_len, 1, 1);

    mcpp_delay_ctx_t *delay_buffer = &srv_cfg->delay_buffer[stream_index][server_index];
    delay_buffer->channel_num = pcm_info->in.channel_num;
    for (int ch = 0; ch < delay_buffer->channel_num; ch++) {
        if (pcm_info->in.ch_delay[ch] > 0) {
            delay_buffer->delay_buf_size[ch] = pcm_info->in.ch_delay[ch] * pcm_info->in.sample_bytes;
            delay_buffer->delay_buf[ch] = (uint8_t *)mcpp_srv_heap_calloc(delay_buffer->delay_buf_size[ch], 1, 1);
        } else {
            delay_buffer->delay_buf_size[ch] = 0;
            delay_buffer->delay_buf[ch] = NULL;
        }
    }

    const algo_process_stream_t *algo_ptr = use_algo_name_get_algo_process_cfg(pcm_info->algo_name);
    srv_cfg->algo_ptr[stream_index][server_index] = algo_ptr;
    algo_ptr->open(pcm_info);

    srv_cfg->register_number += 1;
}

static void mcpp_srv_single_thread_stream_close(const char *name,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);

    srv_cfg->register_number -= 1;

    srv_cfg->algo_ptr[stream_index][server_index]->close();

    mcpp_srv_heap_free(srv_cfg->interlaved_pcm_buf[stream_index][server_index], 1);

    mcpp_delay_ctx_t *delay_buffer = &srv_cfg->delay_buffer[stream_index][server_index];
    for (int ch = 0; ch < delay_buffer->channel_num; ch++) {
        if (delay_buffer->delay_buf_size[ch] != 0 && delay_buffer->delay_buf[ch] != NULL) {
            delay_buffer->delay_buf_size[ch] = 0;
            mcpp_srv_heap_free(delay_buffer->delay_buf[ch], 1);
            delay_buffer->delay_buf[ch] = NULL;
        }
    }

    mcpp_srv_pcm_heap_deinit(&g_mcpp_srv_pcm_ctx);

    if (srv_cfg->register_number == 0) {
        _MCPP_STRUCT_CONFIG_T *saved_struct_cfg = srv_cfg->struct_cfg;
        memset(srv_cfg, 0, sizeof(_MCPP_SRV_CFG_T));
        srv_cfg->struct_cfg = saved_struct_cfg;
    }
}

static void mcpp_srv_single_thread_stream_process(_MCPP_SRV_CFG_T *srv_cfg,
                            uint32_t stream_index, uint32_t server_index, APP_MCPP_PCM_T *pcm_cfg)
{
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &stream_cfg->pcm_info[server_index];
    mcpp_delay_ctx_t *delay_ctx = &srv_cfg->delay_buffer[stream_index][server_index];

    uint32_t in_data_len = pcm_info->in.channel_num * pcm_info->in.algo_frame_len * pcm_info->in.sample_bytes;
    uint32_t out_data_len = pcm_info->out.channel_num * pcm_info->out.frame_len * pcm_info->out.sample_bytes;

    uint8_t *interlaved_pcm_buf = srv_cfg->interlaved_pcm_buf[stream_index][server_index];

    if (stream_cfg->in_data_mode[server_index] == DATA_PROCESS_MODE_INTERLEAVE) {
        mcpp_srv_add_pcm_delay(pcm_info, delay_ctx, pcm_cfg->in);
        mcpp_srv_interlaved_pcm(pcm_info, pcm_cfg->in, interlaved_pcm_buf, pcm_info->in.channel_num, 0);
    } else if (stream_cfg->in_data_mode[server_index] == DATA_PROCESS_MODE_DEINTERLEAVE) {
        mcpp_srv_deinterlaved_pcm(pcm_info, pcm_cfg->in, interlaved_pcm_buf, pcm_info->in.channel_num, 0);
        mcpp_srv_add_pcm_delay(pcm_info, delay_ctx, interlaved_pcm_buf);
    } else if (stream_cfg->in_data_mode[server_index] == DATA_PROCESS_MODE_NONE) {
        memcpy(interlaved_pcm_buf, pcm_cfg->in, in_data_len);
    }

    if (stream_cfg->out_data_mode[server_index] <= DATA_PROCESS_MODE_END) {
        srv_cfg->algo_ptr[stream_index][server_index]->process(interlaved_pcm_buf, interlaved_pcm_buf, pcm_info->in.algo_frame_len);

        if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_INTERLEAVE) {
            mcpp_srv_interlaved_pcm(pcm_info, interlaved_pcm_buf, pcm_cfg->out, pcm_info->out.channel_num, 1);
        } else if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_DEINTERLEAVE) {
            mcpp_srv_deinterlaved_pcm(pcm_info, interlaved_pcm_buf, pcm_cfg->out, pcm_info->out.channel_num, 1);
        } else if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_NONE) {
            memcpy(pcm_cfg->out, interlaved_pcm_buf, out_data_len);
        }
    } else {
        uint8_t *result_ptr = NULL;
        uint32_t result_len = 0;
        srv_cfg->algo_ptr[stream_index][server_index]->detection(interlaved_pcm_buf, pcm_info->in.algo_frame_len, &result_ptr, &result_len);

        if (result_ptr != NULL) {
            memcpy(pcm_cfg->out, result_ptr, result_len);
        } else {
            // Note the array overreach issue.
            // memset(pcm_cfg->out, 0, out_data_len);
        }
    }
}

int32_t mcpp_srv_stream_open(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    return mcpp_srv_stream_open_with_ctx(name, core, stream_index, server_index,
                                        info, info_len, NULL);
}

static int32_t mcpp_srv_stream_open_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len,
                            void *response_ctx)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_get_srv_cfg(name);
    ASSERT(srv_cfg != NULL, "%s: please increase MCPP_MAX_USER_NUMBER", __func__);
    if (srv_cfg->name == NULL) {
        srv_cfg->name = name;
        srv_cfg->struct_cfg = (_MCPP_STRUCT_CONFIG_T *)info;
    } else {
        ASSERT(srv_cfg->struct_cfg == (_MCPP_STRUCT_CONFIG_T *)info,
                "%s error: struct address is different!", __func__);
    }

    uint32_t stream_fifo_cfg = srv_cfg->struct_cfg->stream_fifo_cfg[stream_index];
    if ((stream_fifo_cfg & (1 << (server_index + 1))) == 0) {
        mcpp_srv_single_thread_stream_open(name, stream_index, server_index);
    } else {
        uint32_t priority = srv_cfg->struct_cfg->stream[stream_index].priority[server_index];
        mcpp_srv_thread_entry_t *entry = mcpp_srv_thread_acquire(priority);
        mcpp_srv_work_add(entry, srv_cfg, stream_index, server_index);

        MCPP_SERVER_MAILBOX_MSG_T msg;
        msg.name = name;
        msg.thread_signal = MCPP_SRV_SIGNAL_OPEN;
        msg.client_core = srv_cfg->struct_cfg->client_core;
        msg.stream_index = stream_index;
        msg.server_index = server_index;
        msg.priority = priority;
        msg.response_ctx = response_ctx;
        _put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY2);
    }

    return 0;
}

int32_t mcpp_srv_stream_close(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    return mcpp_srv_stream_close_with_ctx(name, core, stream_index, server_index, NULL);
}

static int32_t mcpp_srv_stream_close_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *response_ctx)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s name:%s, srv_cfg is NULL", __func__, name);
        return 0;
    }

    uint32_t stream_fifo_cfg = srv_cfg->struct_cfg->stream_fifo_cfg[stream_index];
    if ((stream_fifo_cfg & (1 << (server_index + 1))) == 0) {
        mcpp_srv_single_thread_stream_close(name, stream_index, server_index);
    } else {
        uint32_t priority = srv_cfg->struct_cfg->stream[stream_index].priority[server_index];
        MCPP_SERVER_MAILBOX_MSG_T msg;
        msg.name = name;
        msg.thread_signal = MCPP_SRV_SIGNAL_CLOSE;
        msg.client_core = srv_cfg->struct_cfg->client_core;
        msg.stream_index = stream_index;
        msg.server_index = server_index;
        msg.priority = priority;
        msg.response_ctx = response_ctx;
        _put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY2);
    }

    return 0;
}

int32_t mcpp_srv_stream_process(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s name:%s, srv_cfg is NULL", __func__, name);
        return 0;
    }

    uint32_t stream_fifo_cfg = srv_cfg->struct_cfg->stream_fifo_cfg[stream_index];
    if ((stream_fifo_cfg & (1 << (server_index + 1))) == 0) {
        ASSERT(info_len == sizeof(APP_MCPP_PCM_T), "%s, info_len:%d error", __func__, info_len);
        APP_MCPP_PCM_T *pcm_info = (APP_MCPP_PCM_T *)info;
        mcpp_srv_single_thread_stream_process(srv_cfg, stream_index, server_index, pcm_info);
    } else {
        uint32_t priority = srv_cfg->struct_cfg->stream[stream_index].priority[server_index];
        mcpp_srv_thread_entry_t *entry = mcpp_srv_thread_find(priority);
        if (entry != NULL) {
            osThreadFlagsSet(entry->thread_tid, 1 << MCPP_SRV_SIGNAL_DATA_COME);
        }
    }

    return 0;
}

int32_t mcpp_srv_stream_set_cfg(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    return mcpp_srv_stream_set_cfg_with_ctx(name, core, stream_index, server_index,
                                           info, info_len, NULL);
}

static int32_t mcpp_srv_stream_set_cfg_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len,
                            void *response_ctx)
{
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s name:%s, srv_cfg is NULL", __func__, name);
        return 0;
    }

    uint32_t stream_fifo_cfg = srv_cfg->struct_cfg->stream_fifo_cfg[stream_index];
    if ((stream_fifo_cfg & (1 << (server_index + 1))) == 0) {
        const algo_process_stream_t *algo_ptr =
            srv_cfg->algo_ptr[stream_index][server_index];
        algo_ptr->set_cfg(info, info_len);
    } else {
        uint32_t priority = srv_cfg->struct_cfg->stream[stream_index].priority[server_index];
        MCPP_SERVER_MAILBOX_MSG_T msg;
        msg.name = name;
        msg.thread_signal = MCPP_SRV_SIGNAL_SET_CFG;
        msg.client_core = srv_cfg->struct_cfg->client_core;
        msg.stream_index = stream_index;
        msg.server_index = server_index;
        msg.ptr = info;
        msg.ptr_len = info_len;
        msg.priority = priority;
        msg.response_ctx = response_ctx;
        _put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY1);
    }

    return 0;
}

int32_t mcpp_srv_stream_ctl(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type)
{
    int32_t ret = mcpp_srv_stream_ctl_with_ctx(name, core, stream_index, server_index,
                                        ctl, ptr, ptr_len, sync_type, NULL);
    /* MCPP_SRV_CTL_RESPONSE_DEFERRED is an internal hand-off to the receive
     * dispatcher, not a public status; the public API reports plain success. */
    return (ret == MCPP_SRV_CTL_RESPONSE_DEFERRED) ? 0 : ret;
}

static int32_t mcpp_srv_stream_ctl_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type,
                            void *response_ctx)
{
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s name:%s, srv_cfg is NULL", __func__, name);
        return 0;
    }

    const algo_process_stream_t *algo_ptr = srv_cfg->algo_ptr[stream_index][server_index];
    uint32_t stream_fifo_cfg = srv_cfg->struct_cfg->stream_fifo_cfg[stream_index];
    if ((stream_fifo_cfg & (1 << (server_index + 1))) == 0) {
        /* No dedicated server thread runs the algo of this stream:
         * execute inline, so the caller returns (and the mcx requester is
         * unblocked) after the execution, which keeps the SYNC contract. */
        algo_ptr->ctl(ctl, ptr, ptr_len);
        return 0;
    }

    APP_MCPP_ALGO_CTL_T *algo_ctl = (APP_MCPP_ALGO_CTL_T *)mcpp_srv_heap_calloc(sizeof(APP_MCPP_ALGO_CTL_T), 1, 0);

    uint32_t priority = srv_cfg->struct_cfg->stream[stream_index].priority[server_index];
    MCPP_SERVER_MAILBOX_MSG_T msg;
    msg.name = name;
    msg.thread_signal = MCPP_SRV_SIGNAL_CTRL;
    msg.client_core = srv_cfg->struct_cfg->client_core;
    msg.stream_index = stream_index;
    msg.server_index = server_index;
    msg.ptr = (void *)algo_ctl;
    msg.ptr_len = sizeof(APP_MCPP_ALGO_CTL_T);
    msg.priority = priority;
    msg.response_ctx = NULL;

    algo_ctl->ctl = ctl;
    algo_ctl->ptr = ptr;
    algo_ctl->ptr_len = ptr_len;
    algo_ctl->sync_type = sync_type;

    if (sync_type == APP_MCPP_SYNC) {
        /* Execute in the server thread: the response (same-core completion
         * released inside _put_os_message_to_srv_thread, cross-core mcx
         * respond sent by the thread) follows the algo ctl. The requester
         * stays blocked until then. */
        msg.response_ctx = response_ctx;
        if (!_put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY1)) {
            /* No server thread available: fall back to inline execution so the
             * response still follows the execution. */
            pcm_process_ctl(&msg);
            mcpp_srv_heap_free(algo_ctl, 0);
            return 0;
        }
        return MCPP_SRV_CTL_RESPONSE_DEFERRED;
    } else if (mcpp_sync_type_is_immed(sync_type)) {
        /* SYNC_IMMEDIATE: legacy SYNC behaviour — the algo ctl is executed
         * in the dispatching context (caller / receive handler) and the
         * response follows after the call returns. */
        pcm_process_ctl(&msg);
        mcpp_srv_heap_free(algo_ctl, 0);
    } else if (sync_type == APP_MCPP_ASYNC) {
        if (!_put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY1)) {
            /* Dispatch failure: the worker never takes ownership of the
             * algo ctl, so free it here; the ctl is dropped without echo. */
            MCPP_LOG_I("%s: dispatch fail, drop async ctl:%d name:%s",
                       __func__, ctl, name);
            mcpp_srv_heap_free(algo_ctl, 0);
        }
    } else if (sync_type == APP_MCPP_NOTIFY) {
        msg.thread_signal = MCPP_SRV_SIGNAL_CTRL_DATA;
        algo_ctl->ptr = mcpp_srv_heap_calloc(ptr_len, 1, 1);
        memcpy(algo_ctl->ptr, ptr, ptr_len);
        if (!_put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY1)) {
            /* Dispatch failure: free the copied payload and the algo ctl
             * instead of leaking both; the ctl is dropped. */
            MCPP_LOG_I("%s: dispatch fail, drop notify ctl:%d name:%s",
                       __func__, ctl, name);
            mcpp_srv_heap_free(algo_ctl->ptr, 1);
            mcpp_srv_heap_free(algo_ctl, 0);
        }
    } else {
        /* Unknown sync type: drop the request instead of leaking the algo ctl. */
        MCPP_LOG_I("%s: unknown sync type:%d, drop ctl:%d name:%s",
                   __func__, sync_type, ctl, name);
        mcpp_srv_heap_free(algo_ctl, 0);
    }

    return 0;
}

#else
#include "hwtimer_list.h"
#define BAREMETAL_SLEEP_TIME         (US_TO_TICKS(500))
#define MAILBOX_MSG_BUFFER_SIZE      (MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER * (sizeof(MCPP_SERVER_MAILBOX_MSG_T)))

static uint8_t mailbox_msg_buffer[MAILBOX_MSG_BUFFER_SIZE] = {0};
static uint32_t mailbox_msg_number = 0;
static HWTIMER_ID g_mcpp_server_baremetal_timer_id = NULL;

static bool mcpp_srv_process_is_ready(void)
{
    for (int index = 0; index < MCPP_MAX_USER_NUMBER; index++) {
        if (g_mcpp_srv_cfg[index].name == NULL) {
            continue;
        }
        _MCPP_STRUCT_CONFIG_T *struct_cfg = g_mcpp_srv_cfg[index].struct_cfg;
        if (struct_cfg->opened_flag == false) {
            continue;
        }
        for (int stream_index = 0; stream_index < APP_MCPP_STREAM_INDEX_MAX; stream_index++) {
            APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
            if (stream_cfg->stream_enable == false) {
                continue;
            }
            if ((struct_cfg->stream_opened[stream_index] == false) ||
                (g_mcpp_srv_cfg[index].server_stream_opened[stream_index] == false)) {
                continue;
            }
            for (int server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
                if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
                    break;
                }
                if (stream_cfg->server_core[server_index] == g_mcpp_core) {
                    if (mcpp_srv_pcm_fifo_is_ready(struct_cfg, stream_index, server_index)) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

static void mcpp_srv_process(void)
{
    for (int index = 0; index < MCPP_MAX_USER_NUMBER; index++) {
        if (g_mcpp_srv_cfg[index].name == NULL) {
            continue;
        }
        _MCPP_STRUCT_CONFIG_T *struct_cfg = g_mcpp_srv_cfg[index].struct_cfg;
        if (struct_cfg->opened_flag == false) {
            continue;
        }
        for (int stream_index = 0; stream_index < APP_MCPP_STREAM_INDEX_MAX; stream_index++) {
            APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
            if (stream_cfg->stream_enable == false) {
                continue;
            }
            if ((struct_cfg->stream_opened[stream_index] == false) ||
                (g_mcpp_srv_cfg[index].server_stream_opened[stream_index] == false)) {
                continue;
            }
            for (int server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
                if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
                    break;
                }
                if (stream_cfg->server_core[server_index] == g_mcpp_core) {
                    mcpp_srv_process_pcm(&g_mcpp_srv_pcm_ctx, &g_mcpp_srv_cfg[index], stream_index, server_index);
                }
            }
        }
    }
}

static void _mcpp_server_baremetal_timer_cb(void *param)
{
    hwtimer_start(g_mcpp_server_baremetal_timer_id, BAREMETAL_SLEEP_TIME);
}

MCPP_TEXT_LOC void mcpp_srv_open(void)
{
    print_mcpp_version();
    mcpp_srv_lock_init();
    mcpp_cmd_received_server_cb_register(mcpp_srv_received_cmd_handler);
    memset(mailbox_msg_buffer, 0, MAILBOX_MSG_BUFFER_SIZE);
    mailbox_msg_number = 0;
    g_mcpp_server_baremetal_timer_id = hwtimer_alloc(_mcpp_server_baremetal_timer_cb, NULL);
    ASSERT(g_mcpp_server_baremetal_timer_id, "%s: Failed to alloc timer id", __func__);
    hwtimer_start(g_mcpp_server_baremetal_timer_id, BAREMETAL_SLEEP_TIME);

#if defined(MCPP_DSP_CORE) && !defined(MCPP_CMD_SIMPLE_COMPILATION)
    mcpp_cmd_dsp_recv_setup();
#endif
}

static bool mcpp_server_baremetal_mailbox_put(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    if (mailbox_msg_number == MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER) {
        MCPP_LOG_I("%s, warning: msg mailbox is full, mailbox's size is %d", __func__,
            MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER);
        return false;
    }

    mailbox_msg_number += 1;
    memcpy((mailbox_msg_buffer + (mailbox_msg_number - 1) * sizeof(MCPP_SERVER_MAILBOX_MSG_T)), msg,
        sizeof(MCPP_SERVER_MAILBOX_MSG_T));
    return true;
}

static void mcpp_server_baremetal_mailbox_process(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    switch (msg->thread_signal)
    {
        case MCPP_SRV_SIGNAL_CLOSE:
            mcpp_srv_pcm_process_deinit(&g_mcpp_srv_pcm_ctx, msg->name, msg->stream_index, msg->server_index);
            mcpp_cmd_respond_async(msg->response_ctx);
            break;
        case MCPP_SRV_SIGNAL_OPEN:
            mcpp_srv_pcm_process_init(&g_mcpp_srv_pcm_ctx, msg->name, msg->stream_index, msg->server_index);
            mcpp_cmd_respond_async(msg->response_ctx);
            break;
        case MCPP_SRV_SIGNAL_SET_CFG:
            pcm_process_set_cfg(msg);
            mcpp_cmd_respond_async(msg->response_ctx);
            break;
        case MCPP_SRV_SIGNAL_CTRL: {
            APP_MCPP_ALGO_CTL_T *algo_ctl = (APP_MCPP_ALGO_CTL_T *)msg->ptr;
            pcm_process_ctl(msg);
            if (algo_ctl->sync_type != APP_MCPP_SYNC) {
                /* ASYNC completion echo via the reverse DATA path.
                 * APP_MCPP_SYNC delivers no echo: the blocked requester is
                 * released by the response below, sent only after the algo
                 * ctl has run. */
                pcm_process_send_ctl_done(msg);
            }
            mcpp_srv_heap_free(msg->ptr, 0);
            mcpp_cmd_respond_async(msg->response_ctx);
            break;
        }
        case MCPP_SRV_SIGNAL_CTRL_DATA:
            pcm_process_ctl(msg);
            pcm_process_send_ctl_data_done(msg);
            mcpp_srv_heap_free(msg->ptr, 0);
            break;
        default:
            break;
    }
}

void mcpp_server_baremetal_main(void)
{
    hal_cpu_wake_lock(MCPP_SERVER_CPU_WAKE_USER);

    if (mailbox_msg_number != 0) {
        MCPP_SERVER_MAILBOX_MSG_T *msg = (MCPP_SERVER_MAILBOX_MSG_T *)mailbox_msg_buffer;
        mcpp_server_baremetal_mailbox_process(msg);
        memcpy(mailbox_msg_buffer, (mailbox_msg_buffer + sizeof(MCPP_SERVER_MAILBOX_MSG_T)),
            (mailbox_msg_number - 1) * sizeof(MCPP_SERVER_MAILBOX_MSG_T));
        mailbox_msg_number -= 1;
    }

    if (g_server_register_number != 0) {
        hal_bus_wake_lock(MCPP_SERVER_BUS_WAKE_USER);
    } else {
        hal_bus_wake_unlock(MCPP_SERVER_BUS_WAKE_USER);
    }

    while (mailbox_msg_number == 0 && mcpp_srv_process_is_ready()) {
        mcpp_srv_process();
    }

    if (mailbox_msg_number == 0) {
        hal_cpu_wake_unlock(MCPP_SERVER_CPU_WAKE_USER);
    }
}

int32_t mcpp_srv_stream_open(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    return mcpp_srv_stream_open_with_ctx(name, core, stream_index, server_index,
                                        info, info_len, NULL);
}

static int32_t mcpp_srv_stream_open_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len,
                            void *response_ctx)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_get_srv_cfg(name);
    ASSERT(srv_cfg != NULL, "%s: please increase MCPP_MAX_USER_NUMBER", __func__);
    if (srv_cfg->name == NULL) {
        srv_cfg->name = name;
        srv_cfg->struct_cfg = (_MCPP_STRUCT_CONFIG_T *)info;
    } else {
        ASSERT(srv_cfg->struct_cfg == (_MCPP_STRUCT_CONFIG_T *)info,
                "%s error: struct address is different!", __func__);
    }

    MCPP_SERVER_MAILBOX_MSG_T msg;
    msg.name = name;
    msg.thread_signal = MCPP_SRV_SIGNAL_OPEN;
    msg.client_core = srv_cfg->struct_cfg->client_core;
    msg.stream_index = stream_index;
    msg.server_index = server_index;
    msg.response_ctx = response_ctx;
    mcpp_server_baremetal_mailbox_put(&msg);

    return 0;
}

int32_t mcpp_srv_stream_close(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    return mcpp_srv_stream_close_with_ctx(name, core, stream_index, server_index, NULL);
}

static int32_t mcpp_srv_stream_close_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *response_ctx)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s name:%s, srv_cfg is NULL", __func__, name);
        return 0;
    }

    MCPP_SERVER_MAILBOX_MSG_T msg;
    msg.name = name;
    msg.thread_signal = MCPP_SRV_SIGNAL_CLOSE;
    msg.client_core = srv_cfg->struct_cfg->client_core;
    msg.stream_index = stream_index;
    msg.server_index = server_index;
    msg.response_ctx = response_ctx;
    mcpp_server_baremetal_mailbox_put(&msg);

    return 0;
}

int32_t mcpp_srv_stream_process(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    /**
     * Just use trigger subsys core to exit WFI mode.
     */

    return 0;
}

int32_t mcpp_srv_stream_set_cfg(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    return mcpp_srv_stream_set_cfg_with_ctx(name, core, stream_index, server_index,
                                           info, info_len, NULL);
}

static int32_t mcpp_srv_stream_set_cfg_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len,
                            void *response_ctx)
{
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s name:%s, srv_cfg is NULL", __func__, name);
        return 0;
    }

    MCPP_SERVER_MAILBOX_MSG_T msg;
    msg.name = name;
    msg.thread_signal = MCPP_SRV_SIGNAL_SET_CFG;
    msg.client_core = srv_cfg->struct_cfg->client_core;
    msg.stream_index = stream_index;
    msg.server_index = server_index;
    msg.ptr = info;
    msg.ptr_len = info_len;
    msg.response_ctx = response_ctx;
    mcpp_server_baremetal_mailbox_put(&msg);

    return 0;
}

int32_t mcpp_srv_stream_ctl(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type)
{
    int32_t ret = mcpp_srv_stream_ctl_with_ctx(name, core, stream_index, server_index,
                                        ctl, ptr, ptr_len, sync_type, NULL);
    /* MCPP_SRV_CTL_RESPONSE_DEFERRED is an internal hand-off to the receive
     * dispatcher, not a public status; the public API reports plain success. */
    return (ret == MCPP_SRV_CTL_RESPONSE_DEFERRED) ? 0 : ret;
}

static int32_t mcpp_srv_stream_ctl_with_ctx(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type,
                            void *response_ctx)
{
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s name:%s, srv_cfg is NULL", __func__, name);
        return 0;
    }

    APP_MCPP_ALGO_CTL_T *algo_ctl = (APP_MCPP_ALGO_CTL_T *)mcpp_srv_heap_calloc(sizeof(APP_MCPP_ALGO_CTL_T), 1, 0);
    MCPP_SERVER_MAILBOX_MSG_T msg;
    msg.name = name;
    msg.thread_signal = MCPP_SRV_SIGNAL_CTRL;
    msg.client_core = srv_cfg->struct_cfg->client_core;
    msg.stream_index = stream_index;
    msg.server_index = server_index;
    msg.ptr = (void *)algo_ctl;
    msg.ptr_len = sizeof(APP_MCPP_ALGO_CTL_T);
    msg.response_ctx = NULL;

    algo_ctl->ctl = ctl;
    algo_ctl->ptr = ptr;
    algo_ctl->ptr_len = ptr_len;
    algo_ctl->sync_type = sync_type;

    if (sync_type == APP_MCPP_SYNC) {
        if (response_ctx != NULL) {
            /* Cross-core: defer to the baremetal main loop instead of
             * executing in the receive context. The response is sent by
             * mcpp_server_baremetal_mailbox_process() after the algo ctl
             * has run, so the blocked requester wakes up with the
             * execution done. */
            msg.response_ctx = response_ctx;
            if (mcpp_server_baremetal_mailbox_put(&msg)) {
                return MCPP_SRV_CTL_RESPONSE_DEFERRED;
            }
            /* Mailbox full: fall back to inline execution so the response
             * still follows the execution. */
        }
        /* Same-core caller, which cannot block on this bare-metal server:
         * execute inline so the call returns after the execution. */
        pcm_process_ctl(&msg);
        mcpp_srv_heap_free(algo_ctl, 0);
    } else if (mcpp_sync_type_is_immed(sync_type)) {
        /* SYNC_IMMEDIATE: legacy SYNC behaviour — the algo ctl is executed
         * in the dispatching context (caller / receive handler) and the
         * response follows after the call returns. */
        pcm_process_ctl(&msg);
        mcpp_srv_heap_free(algo_ctl, 0);
    } else if (sync_type == APP_MCPP_ASYNC) {
        if (!mcpp_server_baremetal_mailbox_put(&msg)) {
            /* Dispatch failure: the main loop never takes ownership of the
             * algo ctl, so free it here; the ctl is dropped. */
            MCPP_LOG_I("%s: dispatch fail, drop async ctl:%d name:%s",
                       __func__, ctl, name);
            mcpp_srv_heap_free(algo_ctl, 0);
        }
    } else if (sync_type == APP_MCPP_NOTIFY) {
        msg.thread_signal = MCPP_SRV_SIGNAL_CTRL_DATA;
        algo_ctl->ptr = mcpp_srv_heap_calloc(ptr_len, 1, 1);
        memcpy(algo_ctl->ptr, ptr, ptr_len);
        if (!mcpp_server_baremetal_mailbox_put(&msg)) {
            /* Dispatch failure: free the copied payload and the algo ctl
             * instead of leaking both; the ctl is dropped. */
            MCPP_LOG_I("%s: dispatch fail, drop notify ctl:%d name:%s",
                       __func__, ctl, name);
            mcpp_srv_heap_free(algo_ctl->ptr, 1);
            mcpp_srv_heap_free(algo_ctl, 0);
        }
    } else {
        /* Unknown sync type: drop the request instead of leaking the algo ctl. */
        MCPP_LOG_I("%s: unknown sync type:%d, drop ctl:%d name:%s",
                   __func__, sync_type, ctl, name);
        mcpp_srv_heap_free(algo_ctl, 0);
    }

    return 0;
}
#endif
