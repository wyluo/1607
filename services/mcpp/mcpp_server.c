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

#define MCPP_SRV_SIGNAL_DATA_COME    (0x1)
#define MCPP_SRV_SIGNAL_OPEN         (0x2)
#define MCPP_SRV_SIGNAL_CLOSE        (0x3)
#define MCPP_SRV_SIGNAL_SET_CFG      (0x4)
#define MCPP_SRV_SIGNAL_CTRL         (0x5)
#define MCPP_SRV_SIGNAL_CTRL_DATA    (0x6)
#define MCPP_SRV_SIGNAL_IDLE         (0x7)

#define MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER  (16)

extern const algo_descriptor_t __mcpp_algo_descriptor_table_start[];
extern const algo_descriptor_t __mcpp_algo_descriptor_table_end[];

static _MCPP_SRV_CFG_T g_mcpp_srv_cfg[MCPP_MAX_USER_NUMBER] = {0};
static uint32_t g_server_register_number = 0;
static uint32_t g_thread_register_number = 0;
#if defined(USE_HIGH_AND_LOW_SRV_THREAD) && defined(RTOS)
static uint32_t g_low_thread_register_number = 0;
#endif
static char *g_quick_cmd_head = "QUICK_CMD";

// static struct mcpp_fifo g_cmd_fifo;

#ifdef MCPP_SERVER_THREAD_DEBUG
static int32_t g_process_time_pre = 0;
#if defined(USE_HIGH_AND_LOW_SRV_THREAD) && defined(RTOS)
static int32_t g_low_process_time_pre = 0;
#endif
#endif

#ifdef RTOS
static const osMutexAttr_t MCPP_Server_MutexAttr = {
    .name = "MCPP_Server_MUTEX",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};
static osMutexId_t g_mcpp_server_mutex_id = NULL;

static SRAM_DATA_LOC osMessageQueueId_t mcpp_srv_msg_tid;
static SRAM_DATA_LOC osThreadId_t mcpp_srv_thread_tid;
#ifdef USE_HIGH_AND_LOW_SRV_THREAD
static SRAM_DATA_LOC osMessageQueueId_t mcpp_srv_low_msg_tid;
static SRAM_DATA_LOC osThreadId_t mcpp_srv_low_thread_tid;
#endif
#endif

void mcpp_srv_lock_init(void)
{
#ifdef RTOS
    if (g_mcpp_server_mutex_id == NULL) {
        g_mcpp_server_mutex_id = osMutexNew(&MCPP_Server_MutexAttr);
        ASSERT(g_mcpp_server_mutex_id, "[%s]:mutex init error", __func__);
    }
#endif
}

static void mcpp_srv_lock(void)
{
#ifdef RTOS
    osMutexAcquire(g_mcpp_server_mutex_id, osWaitForever);
#endif
}

static void mcpp_srv_unlock(void)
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

int32_t mcpp_srv_received_cmd_handler(uint8_t *ptr, uint16_t len)
{
    ASSERT(mcpp_check_rpc_cmd(ptr, len), "[%s] cmd len error:%d", __func__, len);

    MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)ptr;
    MCPP_RPC_DATA_T *data_ptr = (MCPP_RPC_DATA_T *)ptr;
    if (rpc_ptr->core_client == g_mcpp_core) {
        return -1;
    }

    MCPP_LOG_I("[%s]: The user is %s, cmd is %d", __func__, rpc_ptr->name, rpc_ptr->cmd);
    int32_t ret = 0;

    switch (rpc_ptr->cmd)
    {
    case MCPP_RPC_CMD_OPEN:
        ASSERT(rpc_ptr->params[1] == sizeof(_MCPP_STRUCT_CONFIG_T),
            "[%s] len(%d) != %d", __func__, rpc_ptr->params[1], sizeof(_MCPP_STRUCT_CONFIG_T));
        mcpp_srv_stream_open(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, (void *)rpc_ptr->params[0], rpc_ptr->params[1]);
        ret = 1;
        break;
    case MCPP_RPC_CMD_CLOSE:
        mcpp_srv_stream_close(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index);
        ret = 1;
        break;
    case MCPP_RPC_CMD_SET_CFG:
        mcpp_srv_stream_set_cfg(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, (void *)rpc_ptr->params[0], rpc_ptr->params[1]);
        ret = 1;
        break;
    case MCPP_RPC_CMD_CTRL:
        mcpp_srv_stream_ctl(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, rpc_ptr->params[2], (void *)rpc_ptr->params[0],
                             rpc_ptr->params[1], rpc_ptr->params[3]);
        break;
    case MCPP_RPC_CMD_DATA:
        mcpp_srv_stream_ctl(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, rpc_ptr->params[2], (void *)data_ptr->data,
                            data_ptr->data_len, rpc_ptr->params[3]);
        break;
    // case MCPP_RPC_CMD_PROCESS:
    //     ASSERT(rpc_ptr->ptr_len == sizeof(APP_MCPP_CAP_PCM_T),
    //         "[%s] len(%d) != %d", __func__, rpc_ptr->ptr_len, sizeof(APP_MCPP_CAP_PCM_T));
    //     mcpp_srv_stream_process(zxxx);
    //     ret = 1;
    //     break;
    default:
        ASSERT(false, "[%s]:cmd:%d is wrong!", __func__, rpc_ptr->cmd);
        break;
    }

    return ret;
}

static void pcm_process_pre_init(const char *name)
{
    MCPP_LOG_D("[%s]", __func__);
    mcpp_srv_heap_init(name);
}

static void pcm_process_post_deinit(void)
{
    MCPP_LOG_D("[%s]", __func__);
    mcpp_srv_heap_deinit();
}

static void pcm_process_init(const char *name,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_D("[%s]", __func__);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &stream_cfg->pcm_info[server_index];

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_MCPP, APP_SYSFREQ_104M);
#endif

    mcpp_srv_lock();
    if (g_server_register_number == 0){
        pcm_process_pre_init(srv_cfg->name);
    }
    g_server_register_number += 1;
    mcpp_srv_unlock();

#if defined(USE_HIGH_AND_LOW_SRV_THREAD) && defined(RTOS)
    if (stream_cfg->is_low_priority_task[server_index]) {
        g_low_thread_register_number += 1;
    } else
#endif
    {
        g_thread_register_number += 1;
    }

    MCPP_LOG_I("[%s] %d, %d, %d", __func__, stream_index, server_index, stream_cfg->is_low_priority_task[server_index]);
    MCPP_LOG_I("[%s] %d, %d, %d, %d, %d", __func__, pcm_info->in.sample_rate,
        pcm_info->in.sample_bytes, pcm_info->in.io_frame_len, pcm_info->in.algo_frame_len, pcm_info->in.channel_num);
    MCPP_LOG_I("[%s] %d, %d, %d, %d, %d", __func__, pcm_info->out.sample_rate,
        pcm_info->out.sample_bytes, pcm_info->out.io_frame_len, pcm_info->out.frame_len, pcm_info->out.channel_num);

    uint32_t pcm_in_len = pcm_info->in.algo_frame_len * pcm_info->in.channel_num * pcm_info->in.sample_bytes;
    uint32_t pcm_out_len = pcm_info->out.frame_len * pcm_info->out.channel_num * pcm_info->out.sample_bytes;

    uint32_t pcm_len = pcm_in_len > pcm_out_len ? pcm_in_len : pcm_out_len;

    srv_cfg->process_pcm_buf[stream_index][server_index] = (uint8_t *)mcpp_srv_heap_calloc(pcm_len, 1, 1);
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

    mcpp_fifo_ctx_t *fifo_ctx = &struct_cfg->fifo_ctx[stream_index][server_index];
    uint32_t out_fifo_len = pcm_info->out.frame_len * pcm_info->out.channel_num * pcm_info->out.sample_bytes * pcm_info->out.fifo_frame_num;
    if (pcm_info->out.frame_len != 0 && pcm_info->out.frame_len != pcm_info->in.algo_frame_len) {
        out_fifo_len = pcm_info->out.frame_len * pcm_info->out.channel_num * pcm_info->out.sample_bytes * pcm_info->out.fifo_frame_num;
    }

    if (stream_cfg->fifo_core[server_index] == APP_MCPP_FIFO_CORE_SERVER) {
        uint32_t stream_fifo_cfg = struct_cfg->stream_fifo_cfg[stream_index];
        uint32_t fifo_len = mcpp_fifo_need_buffer_size(pcm_info, stream_fifo_cfg & (1 << server_index));
        uint8_t **fifo_heap = &srv_cfg->fifo_heap[stream_index][server_index];
        srv_cfg->fifo_buffer[stream_index][server_index] = (uint8_t *)mcpp_srv_heap_calloc(fifo_len, 1, 0);
        mcpp_fifo_init(fifo_heap, srv_cfg->fifo_buffer[stream_index][server_index], fifo_len);
        if ((stream_fifo_cfg & (1 << server_index)) == 0) {
            uint32_t in_fifo_len = pcm_info->in.algo_frame_len * pcm_info->in.channel_num * pcm_info->in.sample_bytes * pcm_info->in.fifo_frame_num;
            fifo_ctx->in_fifo_mem = mcpp_fifo_malloc(*fifo_heap, &fifo_ctx->in_fifo, in_fifo_len);
        } else {
            ASSERT(struct_cfg->fifo_ctx[stream_index][server_index - 1].out_fifo != NULL, "%s fifo is NULL", __func__);
            fifo_ctx->in_fifo = struct_cfg->fifo_ctx[stream_index][server_index - 1].out_fifo;
        }

        fifo_ctx->out_fifo_mem = mcpp_fifo_malloc(*fifo_heap, &fifo_ctx->out_fifo, out_fifo_len);
    }

    if (stream_cfg->out_data_mode[server_index] <= DATA_PROCESS_MODE_END &&
        (pcm_info->out.frame_len == 0 || pcm_info->out.frame_len == pcm_info->in.algo_frame_len ||
        (pcm_info->out.delay != 0))) {
        int32_t init_out_fifo_len = 0;
        if (pcm_info->out.delay) {
            init_out_fifo_len = pcm_info->out.delay * pcm_info->out.sample_bytes;
        } else {
            init_out_fifo_len = mcpp_pcm_fifo_delay_calculate(pcm_info) * pcm_info->out.channel_num * pcm_info->out.sample_bytes;
        }
        ASSERT(init_out_fifo_len <= out_fifo_len, "[%s] delay(%d) is bigger than out_fifo_len", __func__, init_out_fifo_len);
        MCPP_LOG_I("[%s] Pust %d pcm into output fifo", __func__, init_out_fifo_len);
        while (init_out_fifo_len > 0) {
            if (init_out_fifo_len >= pcm_len) {
                g_fifo_handler->fifo_put(fifo_ctx->out_fifo, srv_cfg->process_pcm_buf[stream_index][server_index], pcm_len);
                init_out_fifo_len -= pcm_len;
            } else {
                g_fifo_handler->fifo_put(fifo_ctx->out_fifo, srv_cfg->process_pcm_buf[stream_index][server_index], init_out_fifo_len);
                break;
            }
        }
    } else {
        MCPP_LOG_I("[%s] No need pust pcm into output fifo", __func__);
    }

    const algo_process_stream_t *algo_ptr = use_algo_name_get_algo_process_cfg(pcm_info->algo_name);
    srv_cfg->algo_ptr[stream_index][server_index] = algo_ptr;
    algo_ptr->open(pcm_info);

    srv_cfg->server_stream_opened[stream_index] = true;
    srv_cfg->register_number += 1;

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_MCPP, APP_SYSFREQ_32K);
#endif
}

static void pcm_process_deinit(const char *name,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_D("[%s], name:%s", __func__, name);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_MCPP, APP_SYSFREQ_104M);
#endif

    srv_cfg->register_number -= 1;
    srv_cfg->server_stream_opened[stream_index] = false;

    srv_cfg->algo_ptr[stream_index][server_index]->close();

    mcpp_srv_heap_free(srv_cfg->interlaved_pcm_buf[stream_index][server_index], 1);
    mcpp_srv_heap_free(srv_cfg->process_pcm_buf[stream_index][server_index], 1);

    mcpp_delay_ctx_t *delay_buffer = &srv_cfg->delay_buffer[stream_index][server_index];
    for (int ch = 0; ch < delay_buffer->channel_num; ch++) {
        if (delay_buffer->delay_buf_size[ch] != 0 && delay_buffer->delay_buf[ch] != NULL) {
            delay_buffer->delay_buf_size[ch] = 0;
            mcpp_srv_heap_free(delay_buffer->delay_buf[ch], 1);
            delay_buffer->delay_buf[ch] = NULL;
        }
    }

    if (struct_cfg->stream[stream_index].fifo_core[server_index] == APP_MCPP_FIFO_CORE_SERVER) {
        uint8_t *fifo_heap = srv_cfg->fifo_heap[stream_index][server_index];
        mcpp_fifo_ctx_t *fifo_ctx = &struct_cfg->fifo_ctx[stream_index][server_index];
        if (fifo_ctx->in_fifo_mem != NULL) {
            mcpp_fifo_free(fifo_heap, fifo_ctx->in_fifo, fifo_ctx->in_fifo_mem);
            fifo_ctx->in_fifo_mem = NULL;
        }

        if (fifo_ctx->out_fifo_mem != NULL) {
            mcpp_fifo_free(fifo_heap, fifo_ctx->out_fifo, fifo_ctx->out_fifo_mem);
            fifo_ctx->out_fifo_mem = NULL;
        }

        mcpp_fifo_deinit(srv_cfg->fifo_heap[stream_index][server_index]);
        srv_cfg->fifo_heap[stream_index][server_index] = NULL;
        mcpp_srv_heap_free(srv_cfg->fifo_buffer[stream_index][server_index], 0);
        srv_cfg->fifo_buffer[stream_index][server_index] = NULL;
    }

#if defined(USE_HIGH_AND_LOW_SRV_THREAD) && defined(RTOS)
    if (struct_cfg->stream[stream_index].is_low_priority_task[server_index]) {
        g_low_thread_register_number -= 1;
    } else
#endif
    {
        g_thread_register_number -= 1;
    }

    mcpp_srv_lock();
    g_server_register_number -= 1;
    if (g_server_register_number == 0) {
        pcm_process_post_deinit();
    }
    mcpp_srv_unlock();

    if (srv_cfg->register_number == 0) {
        _MCPP_STRUCT_CONFIG_T *saved_struct_cfg = srv_cfg->struct_cfg;
        memset(srv_cfg, 0, sizeof(_MCPP_SRV_CFG_T));
        srv_cfg->struct_cfg = saved_struct_cfg;
    }

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_MCPP, APP_SYSFREQ_32K);
#endif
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
    const char *name = msg->name;
    APP_MCPP_STREAM_INDEX_T stream_index = msg->stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index = msg->server_index;
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;

    APP_MCPP_ALGO_CTL_T *algo_ctl = (APP_MCPP_ALGO_CTL_T *)msg->ptr;

    MCPP_LOG_I("%s, name:%s, stream_index:%d, server_index:%d, sync:%d",
        __func__, name, stream_index, server_index, algo_ctl->sync_type);

    if (msg->client_core == g_mcpp_core) {
        app_mcpp_ctl_async_handler_t handler = struct_cfg->ctl_async_handler[stream_index][server_index];
        handler(algo_ctl->ctl, algo_ctl->ptr, algo_ctl->ptr_len);
        return;
    }

#ifndef MCPP_CMD_SIMPLE_COMPILATION
    MCPP_RPC_DATA_T *rpc_data = (MCPP_RPC_DATA_T *)mcpp_srv_heap_calloc(sizeof(MCPP_RPC_DATA_T), 1, 0);
    MCPP_RPC_T *rpc_cfg = (MCPP_RPC_T *)rpc_data;

    mcpp_package_rpc_cmd(rpc_cfg, name, stream_index, server_index, msg->client_core, g_mcpp_core);

    rpc_cfg->cmd = MCPP_RPC_CMD_DATA;
    rpc_cfg->params[0] = (uint32_t)algo_ctl->ptr;
    rpc_cfg->params[1] = algo_ctl->ptr_len;
    rpc_cfg->params[2] = algo_ctl->ctl;
    rpc_cfg->params[3] = algo_ctl->sync_type;
    mcpp_cmd_send_rpc_data(rpc_data, algo_ctl->ptr, algo_ctl->ptr_len, msg->client_core);
    mcpp_srv_heap_free(rpc_data, 0);
#endif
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

void pcm_process_send_ctl_to_client(const char *algo_name, int32_t ctl, void *ptr, uint16_t ptr_len)
{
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

    pcm_process_send_ctl_done(&msg);
    mcpp_srv_heap_free(ctl_ptr, 0);
    mcpp_srv_heap_free(algo_ctl, 0);
}

static void pcm_process_send_detection_result(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    const char *name = msg->name;
    APP_MCPP_STREAM_INDEX_T stream_index = msg->stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index = msg->server_index;

    MCPP_LOG_I("%s, name:%s, stream_index:%d, server_index:%d",
        __func__, name, stream_index, server_index);

    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;

    if (msg->client_core == g_mcpp_core) {
        app_mcpp_result_async_handler_t handler = struct_cfg->result_handler[stream_index][server_index];
        handler(msg->ptr, msg->ptr_len);
        return;
    }

#ifndef MCPP_CMD_SIMPLE_COMPILATION
    MCPP_RPC_T *rpc_cfg = (MCPP_RPC_T *)mcpp_srv_heap_calloc(sizeof(MCPP_RPC_T), 1, 0);
    mcpp_package_rpc_cmd(rpc_cfg, name, stream_index, server_index, msg->client_core, g_mcpp_core);

    uint8_t *result_ptr = (uint8_t *)mcpp_srv_heap_calloc(msg->ptr_len, 1, 0);
    memcpy(result_ptr, msg->ptr, msg->ptr_len);
    rpc_cfg->params[0] = (uint32_t)(result_ptr);

    rpc_cfg->cmd = MCPP_RPC_CMD_RETURN_RESULT;
    rpc_cfg->params[1] = msg->ptr_len;
    mcpp_send_rsp_cmd((uint8_t *)rpc_cfg, sizeof(MCPP_RPC_T), msg->client_core);
    mcpp_srv_heap_free(rpc_cfg, 0);
    mcpp_srv_heap_free(result_ptr, 0);
#endif
}

static bool pcm_fifo_is_ready(_MCPP_STRUCT_CONFIG_T *struct_cfg, uint32_t stream_index, uint32_t server_index)
{
    mcpp_fifo_ctx_t *fifo_ctx = &struct_cfg->fifo_ctx[stream_index][server_index];
    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &stream_cfg->pcm_info[server_index];
    uint32_t in_data_len = pcm_info->in.channel_num * pcm_info->in.algo_frame_len * pcm_info->in.sample_bytes;

    if (stream_cfg->out_data_mode[server_index] <= DATA_PROCESS_MODE_END) {
        uint32_t out_data_len = pcm_info->out.channel_num * pcm_info->out.frame_len * pcm_info->out.sample_bytes;
        if (g_fifo_handler->fifo_len(fifo_ctx->in_fifo) >= in_data_len &&
            g_fifo_handler->fifo_get_free_space(fifo_ctx->out_fifo) >= out_data_len) {
            return true;
        } else {
            return false;
        }
    } else {
        if (g_fifo_handler->fifo_len(fifo_ctx->in_fifo) >= in_data_len) {
            return true;
        } else {
            return false;
        }
    }

    return false;
}

static void _mcpp_srv_interlaved_pcm(APP_MCPP_STREAM_PCM_INFO_T *pcm_info, uint8_t *in, uint8_t *out, uint32_t ch_num, bool mode)
{
    uint32_t sample_bytes = 0;
    uint32_t frame_len = 0;
    if (mode == 0) {
        sample_bytes = pcm_info->in.sample_bytes;
        frame_len = pcm_info->in.algo_frame_len;
    } else if (mode == 1) {
        sample_bytes = pcm_info->out.sample_bytes;
        frame_len = pcm_info->out.frame_len;
    } else {
        // Error
    }

    if (sample_bytes == sizeof(int8_t)) {
        int8_t *pcm_in = (int8_t *)in;
        int8_t *pcm_out = (int8_t *)out;
        for (uint32_t ch = 0; ch < ch_num; ch++) {
            for (uint32_t i = 0; i < frame_len; i++) {
                pcm_out[ch_num * i + ch] = pcm_in[ch * frame_len + i];
            }
        }
    } else if (sample_bytes == sizeof(int16_t)) {
        int16_t *pcm_in = (int16_t *)in;
        int16_t *pcm_out = (int16_t *)out;
        for (uint32_t ch = 0; ch < ch_num; ch++) {
            for (uint32_t i = 0; i < frame_len; i++) {
                pcm_out[ch_num * i + ch] = pcm_in[ch * frame_len + i];
            }
        }
    } else if (sample_bytes == sizeof(int32_t)) {
        int32_t *pcm_in = (int32_t *)in;
        int32_t *pcm_out = (int32_t *)out;
        for (uint32_t ch = 0; ch < ch_num; ch++) {
            for (uint32_t i = 0; i < frame_len; i++) {
                pcm_out[ch_num * i + ch] = pcm_in[ch * frame_len + i];
            }
        }
    }
}

static void _mcpp_srv_deinterlaved_pcm(APP_MCPP_STREAM_PCM_INFO_T *pcm_info, uint8_t *in, uint8_t *out, uint32_t ch_num, bool mode)
{
    uint32_t sample_bytes = 0;
    uint32_t frame_len = 0;
    if (mode == 0) {
        sample_bytes = pcm_info->in.sample_bytes;
        frame_len = pcm_info->in.algo_frame_len;
    } else if (mode == 1) {
        sample_bytes = pcm_info->out.sample_bytes;
        frame_len = pcm_info->out.frame_len;
    } else {
        // Error
    }

    if (sample_bytes == sizeof(int8_t)) {
        int8_t *pcm_in = (int8_t *)in;
        int8_t *pcm_out = (int8_t *)out;
        for (uint32_t ch = 0; ch < ch_num; ch++) {
            for (uint32_t i = 0; i < frame_len; i++) {
                pcm_out[ch * frame_len + i] = pcm_in[ch_num * i + ch];
            }
        }
    } else if (sample_bytes == sizeof(int16_t)) {
        int16_t *pcm_in = (int16_t *)in;
        int16_t *pcm_out = (int16_t *)out;
        for (uint32_t ch = 0; ch < ch_num; ch++) {
            for (uint32_t i = 0; i < frame_len; i++) {
                pcm_out[ch * frame_len + i] = pcm_in[ch_num * i + ch];
            }
        }
    } else if (sample_bytes == sizeof(int32_t)) {
        int32_t *pcm_in = (int32_t *)in;
        int32_t *pcm_out = (int32_t *)out;
        for (uint32_t ch = 0; ch < ch_num; ch++) {
            for (uint32_t i = 0; i < frame_len; i++) {
                pcm_out[ch * frame_len + i] = pcm_in[ch_num * i + ch];
            }
        }
    }
}

static void _mcpp_srv_add_pcm_delay(APP_MCPP_STREAM_PCM_INFO_T *pcm_info, mcpp_delay_ctx_t *delay_ctx, uint8_t *in)
{
    if (pcm_info->in.sample_bytes == sizeof(int8_t)) {
        int8_t *pcm_buf = (int8_t *)in;
        for (int ch = 0; ch < delay_ctx->channel_num; ch++) {
            if (delay_ctx->delay_buf_size[ch] != 0 && delay_ctx->delay_buf[ch] != NULL) {
                int8_t *pcm_in = pcm_buf + ch * pcm_info->in.algo_frame_len;
                uint8_t *cache_buf = (uint8_t *)mcpp_srv_heap_calloc(delay_ctx->delay_buf_size[ch], 1, 1);
                int32_t cut_frame_len = pcm_info->in.algo_frame_len - pcm_info->in.ch_delay[ch];
                memcpy(cache_buf, delay_ctx->delay_buf[ch], delay_ctx->delay_buf_size[ch]);
                memcpy(delay_ctx->delay_buf[ch], pcm_in + cut_frame_len, delay_ctx->delay_buf_size[ch]);
                for (int i = pcm_info->in.algo_frame_len - 1; i >= pcm_info->in.ch_delay[ch]; i--) {
                    pcm_in[i] = pcm_in[i - pcm_info->in.ch_delay[ch]];
                }
                memcpy(pcm_in, cache_buf, delay_ctx->delay_buf_size[ch]);
                mcpp_srv_heap_free(cache_buf, 1);
            }
        }
    } else if (pcm_info->in.sample_bytes == sizeof(int16_t)) {
        int16_t *pcm_buf = (int16_t *)in;
        for (int ch = 0; ch < delay_ctx->channel_num; ch++) {
            if (delay_ctx->delay_buf_size[ch] != 0 && delay_ctx->delay_buf[ch] != NULL) {
                int16_t *pcm_in = pcm_buf + ch * pcm_info->in.algo_frame_len;
                uint8_t *cache_buf = (uint8_t *)mcpp_srv_heap_calloc(delay_ctx->delay_buf_size[ch], 1, 1);
                int32_t cut_frame_len = pcm_info->in.algo_frame_len - pcm_info->in.ch_delay[ch];
                memcpy(cache_buf, delay_ctx->delay_buf[ch], delay_ctx->delay_buf_size[ch]);
                memcpy(delay_ctx->delay_buf[ch], pcm_in + cut_frame_len, delay_ctx->delay_buf_size[ch]);
                for (int i = pcm_info->in.algo_frame_len - 1; i >= pcm_info->in.ch_delay[ch]; i--) {
                    pcm_in[i] = pcm_in[i - pcm_info->in.ch_delay[ch]];
                }
                memcpy(pcm_in, cache_buf, delay_ctx->delay_buf_size[ch]);
                mcpp_srv_heap_free(cache_buf, 1);
            }
        }
    } else if (pcm_info->in.sample_bytes == sizeof(int32_t)) {
        int32_t *pcm_buf = (int32_t *)in;
        for (int ch = 0; ch < delay_ctx->channel_num; ch++) {
            if (delay_ctx->delay_buf_size[ch] != 0 && delay_ctx->delay_buf[ch] != NULL) {
                int32_t *pcm_in = pcm_buf + ch * pcm_info->in.algo_frame_len;
                uint8_t *cache_buf = (uint8_t *)mcpp_srv_heap_calloc(delay_ctx->delay_buf_size[ch], 1, 1);
                int32_t cut_frame_len = pcm_info->in.algo_frame_len - pcm_info->in.ch_delay[ch];
                memcpy(cache_buf, delay_ctx->delay_buf[ch], delay_ctx->delay_buf_size[ch]);
                memcpy(delay_ctx->delay_buf[ch], pcm_in + cut_frame_len, delay_ctx->delay_buf_size[ch]);
                for (int i = pcm_info->in.algo_frame_len - 1; i >= pcm_info->in.ch_delay[ch]; i--) {
                    pcm_in[i] = pcm_in[i - pcm_info->in.ch_delay[ch]];
                }
                memcpy(pcm_in, cache_buf, delay_ctx->delay_buf_size[ch]);
                mcpp_srv_heap_free(cache_buf, 1);
            }
        }
    }
}

static void _mcpp_srv_process(_MCPP_SRV_CFG_T *srv_cfg, uint32_t stream_index, uint32_t server_index)
{
    if (!pcm_fifo_is_ready(srv_cfg->struct_cfg, stream_index, server_index)) {
        return;
    }

    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    mcpp_fifo_ctx_t *fifo_ctx = &struct_cfg->fifo_ctx[stream_index][server_index];
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &stream_cfg->pcm_info[server_index];
    mcpp_delay_ctx_t *delay_ctx = &srv_cfg->delay_buffer[stream_index][server_index];

#ifdef MCPP_SERVER_THREAD_DEBUG
    int32_t interval_time = 0;
    int32_t process_time_pre = 0;
#if defined(USE_HIGH_AND_LOW_SRV_THREAD) && defined(RTOS)
    if (stream_cfg->is_low_priority_task[server_index]) {
        interval_time = hal_fast_sys_timer_get() - g_low_process_time_pre;
        g_low_process_time_pre = hal_fast_sys_timer_get();
        process_time_pre = g_low_process_time_pre;
    } else
#endif
    {
        interval_time = hal_fast_sys_timer_get() - g_process_time_pre;
        g_process_time_pre = hal_fast_sys_timer_get();
        process_time_pre = g_process_time_pre;
    }
#endif

#ifdef MCPP_PROCESS_DEBUG
    srv_cfg->server_process_cnt[stream_index][server_index] += 1;
#endif

    uint32_t in_data_len = pcm_info->in.channel_num * pcm_info->in.algo_frame_len * pcm_info->in.sample_bytes;
    uint32_t out_data_len = pcm_info->out.channel_num * pcm_info->out.frame_len * pcm_info->out.sample_bytes;

    uint8_t *process_pcm_buf = srv_cfg->process_pcm_buf[stream_index][server_index];
    uint8_t *interlaved_pcm_buf = srv_cfg->interlaved_pcm_buf[stream_index][server_index];

#ifdef MCPP_PROCESS_DEBUG
    int32_t fifo_get_pre_ticks = hal_fast_sys_timer_get();
#endif

    g_fifo_handler->fifo_get(fifo_ctx->in_fifo, process_pcm_buf, in_data_len);

#ifdef MCPP_PROCESS_DEBUG
    int32_t fifo_get_diff_us = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - fifo_get_pre_ticks);
    srv_cfg->fifo_time_total_us[stream_index][server_index][1] += fifo_get_diff_us;
    if (srv_cfg->server_process_cnt[stream_index][server_index] % 1000 == 0) {
        MCPP_LOG_I("%s, average fifo get times: %dus", __func__,
            srv_cfg->fifo_time_total_us[stream_index][server_index][1] / srv_cfg->server_process_cnt[stream_index][server_index]);
    }
#endif

    if (stream_cfg->in_data_mode[server_index] == DATA_PROCESS_MODE_INTERLEAVE) {
        _mcpp_srv_add_pcm_delay(pcm_info, delay_ctx, process_pcm_buf);
        _mcpp_srv_interlaved_pcm(pcm_info, process_pcm_buf, interlaved_pcm_buf, pcm_info->in.channel_num, 0);
    } else if (stream_cfg->in_data_mode[server_index] == DATA_PROCESS_MODE_DEINTERLEAVE) {
        _mcpp_srv_deinterlaved_pcm(pcm_info, process_pcm_buf, interlaved_pcm_buf, pcm_info->in.channel_num, 0);
        _mcpp_srv_add_pcm_delay(pcm_info, delay_ctx, interlaved_pcm_buf);
    } else if (stream_cfg->in_data_mode[server_index] == DATA_PROCESS_MODE_NONE) {
        memcpy(interlaved_pcm_buf, process_pcm_buf, in_data_len);
    }

    if (stream_cfg->out_data_mode[server_index] <= DATA_PROCESS_MODE_END) {
        srv_cfg->algo_ptr[stream_index][server_index]->process(interlaved_pcm_buf, process_pcm_buf, pcm_info->in.algo_frame_len);

        if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_INTERLEAVE) {
            _mcpp_srv_interlaved_pcm(pcm_info, process_pcm_buf, interlaved_pcm_buf, pcm_info->out.channel_num, 1);
        } else if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_DEINTERLEAVE) {
            _mcpp_srv_deinterlaved_pcm(pcm_info, process_pcm_buf, interlaved_pcm_buf, pcm_info->out.channel_num, 1);
        } else if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_NONE) {
            memcpy(interlaved_pcm_buf, process_pcm_buf, out_data_len);
        }

#ifdef MCPP_PROCESS_DEBUG
        int32_t fifo_put_pre_ticks = hal_fast_sys_timer_get();
#endif

        g_fifo_handler->fifo_put(fifo_ctx->out_fifo, interlaved_pcm_buf, out_data_len);

#ifdef MCPP_PROCESS_DEBUG
        int32_t fifo_put_diff_us = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - fifo_put_pre_ticks);
        srv_cfg->fifo_time_total_us[stream_index][server_index][0] += fifo_put_diff_us;
        if (srv_cfg->server_process_cnt[stream_index][server_index] % 1000 == 0) {
            MCPP_LOG_I("%s, average fifo put times: %dus", __func__,
                srv_cfg->fifo_time_total_us[stream_index][server_index][0] / srv_cfg->server_process_cnt[stream_index][server_index]);
        }
#endif
    } else {
        uint8_t *result_ptr = NULL;
        uint32_t result_len = 0;
        srv_cfg->algo_ptr[stream_index][server_index]->detection(interlaved_pcm_buf, pcm_info->in.algo_frame_len, &result_ptr, &result_len);

        if (result_ptr != NULL) {
            if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_QUICK_CMD) {
                MCPP_QUICK_CMD_HEAD quick_cmd = {0};
                quick_cmd.head = (void *)MCPP_ADDR_CPU_TO_DEV((uint32_t)g_quick_cmd_head);
                quick_cmd.cmd_data_len = result_len;
                g_fifo_handler->fifo_put(fifo_ctx->out_fifo, (uint8_t *)(&quick_cmd), sizeof(MCPP_QUICK_CMD_HEAD));
                g_fifo_handler->fifo_put(fifo_ctx->out_fifo, result_ptr, result_len);
            }else {
                MCPP_SERVER_MAILBOX_MSG_T msg = {0};
                msg.name = struct_cfg->name;
                msg.stream_index = stream_index;
                msg.server_index = server_index;
                msg.client_core = struct_cfg->client_core;
                msg.ptr = result_ptr;
                msg.ptr_len = result_len;
                pcm_process_send_detection_result(&msg);
            }
        }
    }

#ifdef MCPP_SERVER_THREAD_DEBUG
    int32_t process_time_post = hal_fast_sys_timer_get();
    MCPP_LOG_I("%s, interval time:%d, process time:%d", __func__,
        FAST_TICKS_TO_US(interval_time), FAST_TICKS_TO_US(process_time_post - process_time_pre));
#endif
}

static POSSIBLY_UNUSED bool mcpp_srv_process_is_ready(bool is_low)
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
#if defined(USE_HIGH_AND_LOW_SRV_THREAD) && defined(RTOS)
                if (stream_cfg->is_low_priority_task[server_index] != is_low) {
                    continue;
                }
#endif
                if (stream_cfg->server_core[server_index] == g_mcpp_core) {
                    if (pcm_fifo_is_ready(struct_cfg, stream_index, server_index)) {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

static void mcpp_srv_process(bool is_low)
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
#if defined(USE_HIGH_AND_LOW_SRV_THREAD) && defined(RTOS)
                if (stream_cfg->is_low_priority_task[server_index] != is_low) {
                    continue;
                }
#endif
                if (stream_cfg->server_core[server_index] == g_mcpp_core) {
                    _mcpp_srv_process(&g_mcpp_srv_cfg[index], stream_index, server_index);
                }
            }
        }
    }
}

#ifdef RTOS
static void mcpp_srv_thread(void *argument);
const osThreadAttr_t mcpp_srv_thread_attr = {
    .name = "mcpp_srv",
    .priority = MCPP_SRV_THREAD_PRIORITY,
    .stack_size = 5 * 1024
};

SRAM_TEXT_LOC void mcpp_srv_thread(void *argument)
{
    MCPP_SERVER_MAILBOX_MSG_T msg;
    osStatus_t status;

    while(1) {
        while (osMessageQueueGetCount(mcpp_srv_msg_tid) > 0) {
            status = osMessageQueueGet(mcpp_srv_msg_tid, &msg, NULL, 0U);
            if (status == osOK) {
                switch (msg.thread_signal)
                {
                    case MCPP_SRV_SIGNAL_CLOSE:
                        pcm_process_deinit(msg.name, msg.stream_index, msg.server_index);
                        if (msg.client_core != g_mcpp_core) {
                            mcpp_cmd_send_empty_rsp(msg.client_core);
                        }
                        osThreadSetPriority(mcpp_srv_thread_tid, MCPP_SRV_THREAD_PRIORITY);
                        break;
                    case MCPP_SRV_SIGNAL_OPEN:
                        pcm_process_init(msg.name, msg.stream_index, msg.server_index);
                        if (msg.client_core != g_mcpp_core) {
                            mcpp_cmd_send_empty_rsp(msg.client_core);
                        }
                        osThreadSetPriority(mcpp_srv_thread_tid, MCPP_SRV_THREAD_PRIORITY);
                        break;
                    case MCPP_SRV_SIGNAL_SET_CFG:
                        pcm_process_set_cfg(&msg);
                        if (msg.client_core != g_mcpp_core) {
                            mcpp_cmd_send_empty_rsp(msg.client_core);
                        }
                        osThreadSetPriority(mcpp_srv_thread_tid, MCPP_SRV_THREAD_PRIORITY);
                        break;
                    case MCPP_SRV_SIGNAL_CTRL:
                        pcm_process_ctl(&msg);
                        pcm_process_send_ctl_done(&msg);
                        mcpp_srv_heap_free(msg.ptr, 0);
                        osThreadSetPriority(mcpp_srv_thread_tid, MCPP_SRV_THREAD_PRIORITY);
                        break;
                    case MCPP_SRV_SIGNAL_CTRL_DATA:
                        pcm_process_ctl(&msg);
                        pcm_process_send_ctl_data_done(&msg);
                        mcpp_srv_heap_free(msg.ptr, 0);
                        osThreadSetPriority(mcpp_srv_thread_tid, MCPP_SRV_THREAD_PRIORITY);
                        break;
                    case MCPP_SRV_SIGNAL_IDLE:
                        MCPP_LOG_I("%s, enter the idle mode", __func__);
                        if (osMessageQueueGetCount(mcpp_srv_msg_tid) == 0) {
                            osThreadFlagsWait(0xFFFF, osFlagsWaitAny, osWaitForever);
                        }
                        MCPP_LOG_I("%s, exit the idle mode", __func__);
                        break;
                    default:
                        break;
                }
            } else {
                MCPP_LOG_D("%s, osMessageQueue status:%d", __func__, status);
                break;
            }
        }

        osThreadFlagsWait(0xFFFF, osFlagsWaitAny, 1);

        while (osMessageQueueGetCount(mcpp_srv_msg_tid) == 0 && mcpp_srv_process_is_ready(false)) {
            mcpp_srv_process(false);
        }

        if (osMessageQueueGetCount(mcpp_srv_msg_tid) == 0 && g_thread_register_number == 0) {
            MCPP_SERVER_MAILBOX_MSG_T idle_msg;
            idle_msg.thread_signal = MCPP_SRV_SIGNAL_IDLE;
            osMessageQueuePut(mcpp_srv_msg_tid, &idle_msg, 0U, 0U);
        }
    }
}

#ifdef USE_HIGH_AND_LOW_SRV_THREAD
static void mcpp_srv_low_thread(void *argument);
const osThreadAttr_t mcpp_srv_low_thread_attr = {
    .name = "mcpp_srv_low",
    .priority = MCPP_SRV_LOW_THREAD_PRIORITY,
    .stack_size = 5 * 1024
};

SRAM_TEXT_LOC void mcpp_srv_low_thread(void *argument)
{
    MCPP_SERVER_MAILBOX_MSG_T msg;
    osStatus_t status;

    while(1) {
        while (osMessageQueueGetCount(mcpp_srv_low_msg_tid) > 0) {
            status = osMessageQueueGet(mcpp_srv_low_msg_tid, &msg, NULL, 0U);
            if (status == osOK) {
                switch (msg.thread_signal)
                {
                    case MCPP_SRV_SIGNAL_CLOSE:
                        pcm_process_deinit(msg.name, msg.stream_index, msg.server_index);
                        if (msg.client_core != g_mcpp_core) {
                            mcpp_cmd_send_empty_rsp(msg.client_core);
                        }
                        osThreadSetPriority(mcpp_srv_low_thread_tid, MCPP_SRV_LOW_THREAD_PRIORITY);
                        break;
                    case MCPP_SRV_SIGNAL_OPEN:
                        pcm_process_init(msg.name, msg.stream_index, msg.server_index);
                        if (msg.client_core != g_mcpp_core) {
                            mcpp_cmd_send_empty_rsp(msg.client_core);
                        }
                        osThreadSetPriority(mcpp_srv_low_thread_tid, MCPP_SRV_LOW_THREAD_PRIORITY);
                        break;
                    case MCPP_SRV_SIGNAL_SET_CFG:
                        pcm_process_set_cfg(&msg);
                        if (msg.client_core != g_mcpp_core) {
                            mcpp_cmd_send_empty_rsp(msg.client_core);
                        }
                        osThreadSetPriority(mcpp_srv_low_thread_tid, MCPP_SRV_LOW_THREAD_PRIORITY);
                        break;
                    case MCPP_SRV_SIGNAL_CTRL:
                        pcm_process_ctl(&msg);
                        pcm_process_send_ctl_done(&msg);
                        mcpp_srv_heap_free(msg.ptr, 0);
                        osThreadSetPriority(mcpp_srv_low_thread_tid, MCPP_SRV_LOW_THREAD_PRIORITY);
                        break;
                    case MCPP_SRV_SIGNAL_CTRL_DATA:
                        pcm_process_ctl(&msg);
                        pcm_process_send_ctl_data_done(&msg);
                        mcpp_srv_heap_free(msg.ptr, 0);
                        osThreadSetPriority(mcpp_srv_low_thread_tid, MCPP_SRV_LOW_THREAD_PRIORITY);
                        break;
                    case MCPP_SRV_SIGNAL_IDLE:
                        MCPP_LOG_I("%s, enter the idle mode", __func__);
                        if (osMessageQueueGetCount(mcpp_srv_low_msg_tid) == 0) {
                            osThreadFlagsWait(0xFFFF, osFlagsWaitAny, osWaitForever);
                        }
                        MCPP_LOG_I("%s, exit the idle mode", __func__);
                        break;
                    default:
                        break;
                }
            } else {
                MCPP_LOG_D("%s, osMessageQueue status:%d", __func__, status);
                break;
            }
        }

        osThreadFlagsWait(0xFFFF, osFlagsWaitAny, 1);

        while (osMessageQueueGetCount(mcpp_srv_low_msg_tid) == 0 && mcpp_srv_process_is_ready(true)) {
            mcpp_srv_process(true);
        }

        if (osMessageQueueGetCount(mcpp_srv_low_msg_tid) == 0 && g_low_thread_register_number == 0) {
            MCPP_SERVER_MAILBOX_MSG_T idle_msg;
            idle_msg.thread_signal = MCPP_SRV_SIGNAL_IDLE;
            osMessageQueuePut(mcpp_srv_low_msg_tid, &idle_msg, 0U, 0U);
        }
    }
}
#endif

SRAM_TEXT_LOC void mcpp_srv_open(void)
{
#ifdef MCPP_SRV_CORE_SIMPLE_COMPILATION
    print_mcpp_version();
    mcpp_cmd_init();
#endif

    mcpp_srv_lock_init();
    mcpp_cmd_received_server_cb_register(mcpp_srv_received_cmd_handler);

    mcpp_srv_msg_tid = osMessageQueueNew(MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER, sizeof(MCPP_SERVER_MAILBOX_MSG_T), NULL);
    if (mcpp_srv_msg_tid == NULL) {
        ASSERT(false, "mcpp_srv_msg_tid init failure");
    }

    mcpp_srv_thread_tid = osThreadNew(mcpp_srv_thread, NULL, &mcpp_srv_thread_attr);
    if (mcpp_srv_thread_tid == NULL) {
        ASSERT(false, "mcpp_srv_thread_tid init failure");
    }

#ifdef USE_HIGH_AND_LOW_SRV_THREAD
    mcpp_srv_low_msg_tid = osMessageQueueNew(MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER, sizeof(MCPP_SERVER_MAILBOX_MSG_T), NULL);
    if (mcpp_srv_low_msg_tid == NULL) {
        ASSERT(false, "mcpp_srv_low_msg_tid init failure");
    }

    mcpp_srv_low_thread_tid = osThreadNew(mcpp_srv_low_thread, NULL, &mcpp_srv_low_thread_attr);
    if (mcpp_srv_low_thread_tid == NULL) {
        ASSERT(false, "mcpp_srv_low_thread_tid init failure");
    }
#endif
}

static void _put_os_message_to_srv_thread(MCPP_SERVER_MAILBOX_MSG_T *msg, int32_t priority, bool is_low)
{
#ifdef USE_HIGH_AND_LOW_SRV_THREAD
    if (is_low) {
        osMessageQueuePut(mcpp_srv_low_msg_tid, msg, 0U, 0U);
        osThreadSetPriority(mcpp_srv_low_thread_tid, priority);
        osThreadFlagsSet(mcpp_srv_low_thread_tid, 1 << msg->thread_signal);
    } else
#endif
    {
        osMessageQueuePut(mcpp_srv_msg_tid, msg, 0U, 0U);
        osThreadSetPriority(mcpp_srv_thread_tid, priority);
        osThreadFlagsSet(mcpp_srv_thread_tid, 1 << msg->thread_signal);
    }

    if (msg->client_core == g_mcpp_core) {
        osDelay(1);
    }
}

static uint32_t g_single_server_register_number = 0;

static void mcpp_srv_single_thread_stream_open(const char *name,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &struct_cfg->stream[stream_index].pcm_info[server_index];

    mcpp_srv_lock();
    if (g_server_register_number == 0){
        pcm_process_pre_init(srv_cfg->name);
    }
    g_server_register_number += 1;
    mcpp_srv_unlock();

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
    g_single_server_register_number += 1;
}

static void mcpp_srv_single_thread_stream_close(const char *name,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);

    g_single_server_register_number -= 1;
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

    mcpp_srv_lock();
    g_server_register_number -= 1;
    if (g_server_register_number == 0) {
        pcm_process_post_deinit();
    }
    mcpp_srv_unlock();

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
        _mcpp_srv_add_pcm_delay(pcm_info, delay_ctx, pcm_cfg->in);
        _mcpp_srv_interlaved_pcm(pcm_info, pcm_cfg->in, interlaved_pcm_buf, pcm_info->in.channel_num, 0);
    } else if (stream_cfg->in_data_mode[server_index] == DATA_PROCESS_MODE_DEINTERLEAVE) {
        _mcpp_srv_deinterlaved_pcm(pcm_info, pcm_cfg->in, interlaved_pcm_buf, pcm_info->in.channel_num, 0);
        _mcpp_srv_add_pcm_delay(pcm_info, delay_ctx, interlaved_pcm_buf);
    } else if (stream_cfg->in_data_mode[server_index] == DATA_PROCESS_MODE_NONE) {
        memcpy(interlaved_pcm_buf, pcm_cfg->in, in_data_len);
    }

    if (stream_cfg->out_data_mode[server_index] <= DATA_PROCESS_MODE_END) {
        srv_cfg->algo_ptr[stream_index][server_index]->process(interlaved_pcm_buf, interlaved_pcm_buf, pcm_info->in.algo_frame_len);

        if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_INTERLEAVE) {
            _mcpp_srv_interlaved_pcm(pcm_info, interlaved_pcm_buf, pcm_cfg->out, pcm_info->out.channel_num, 1);
        } else if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_DEINTERLEAVE) {
            _mcpp_srv_deinterlaved_pcm(pcm_info, interlaved_pcm_buf, pcm_cfg->out, pcm_info->out.channel_num, 1);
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
        MCPP_SERVER_MAILBOX_MSG_T msg;
        msg.name = name;
        msg.thread_signal = MCPP_SRV_SIGNAL_OPEN;
        msg.client_core = srv_cfg->struct_cfg->client_core;
        msg.stream_index = stream_index;
        msg.server_index = server_index;
        bool is_low = srv_cfg->struct_cfg->stream[stream_index].is_low_priority_task[server_index];
        _put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY2, is_low);
    }

    return 0;
}

int32_t mcpp_srv_stream_close(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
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
        MCPP_SERVER_MAILBOX_MSG_T msg;
        msg.name = name;
        msg.thread_signal = MCPP_SRV_SIGNAL_CLOSE;
        msg.client_core = srv_cfg->struct_cfg->client_core;
        msg.stream_index = stream_index;
        msg.server_index = server_index;
        bool is_low = srv_cfg->struct_cfg->stream[stream_index].is_low_priority_task[server_index];
        _put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY2, is_low);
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
#ifdef USE_HIGH_AND_LOW_SRV_THREAD
        if (srv_cfg->struct_cfg->stream[stream_index].is_low_priority_task[server_index]) {
            osThreadFlagsSet(mcpp_srv_low_thread_tid, 1 << MCPP_SRV_SIGNAL_DATA_COME);
        } else
#endif
        {
            osThreadFlagsSet(mcpp_srv_thread_tid, 1 << MCPP_SRV_SIGNAL_DATA_COME);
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
        MCPP_SERVER_MAILBOX_MSG_T msg;
        msg.name = name;
        msg.thread_signal = MCPP_SRV_SIGNAL_SET_CFG;
        msg.client_core = srv_cfg->struct_cfg->client_core;
        msg.stream_index = stream_index;
        msg.server_index = server_index;
        msg.ptr = info;
        msg.ptr_len = info_len;
        bool is_low = srv_cfg->struct_cfg->stream[stream_index].is_low_priority_task[server_index];
        _put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY1, is_low);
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
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s name:%s, srv_cfg is NULL", __func__, name);
        return 0;
    }

    const algo_process_stream_t *algo_ptr = srv_cfg->algo_ptr[stream_index][server_index];
    uint32_t stream_fifo_cfg = srv_cfg->struct_cfg->stream_fifo_cfg[stream_index];
    if ((stream_fifo_cfg & (1 << (server_index + 1))) == 0) {
        algo_ptr->ctl(ctl, ptr, ptr_len);
    } else {
        APP_MCPP_ALGO_CTL_T *algo_ctl = (APP_MCPP_ALGO_CTL_T *)mcpp_srv_heap_calloc(sizeof(APP_MCPP_ALGO_CTL_T), 1, 0);

        MCPP_SERVER_MAILBOX_MSG_T msg;
        msg.name = name;
        msg.thread_signal = MCPP_SRV_SIGNAL_CTRL;
        msg.client_core = srv_cfg->struct_cfg->client_core;
        msg.stream_index = stream_index;
        msg.server_index = server_index;
        msg.ptr = (void *)algo_ctl;
        msg.ptr_len = sizeof(APP_MCPP_ALGO_CTL_T);

        algo_ctl->ctl = ctl;
        algo_ctl->ptr = ptr;
        algo_ctl->ptr_len = ptr_len;
        algo_ctl->sync_type = sync_type;

        if (sync_type == APP_MCPP_SYNC) {
            pcm_process_ctl(&msg);
            mcpp_srv_heap_free(algo_ctl, 0);
        } else if (sync_type == APP_MCPP_ASYNC) {
            bool is_low = srv_cfg->struct_cfg->stream[stream_index].is_low_priority_task[server_index];
            _put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY1, is_low);
        } else if (sync_type == APP_MCPP_NOTIFY) {
            msg.thread_signal = MCPP_SRV_SIGNAL_CTRL_DATA;
            algo_ctl->ptr = mcpp_srv_heap_calloc(ptr_len, 1, 1);
            memcpy(algo_ctl->ptr, ptr, ptr_len);
            bool is_low = srv_cfg->struct_cfg->stream[stream_index].is_low_priority_task[server_index];
            _put_os_message_to_srv_thread(&msg, MCPP_SRV_THREAD_BOOST_PRIORITY1, is_low);
        }
    }

    return 0;
}

#else
#include "hal_sleep.h"
#include "hwtimer_list.h"
#define BAREMETAL_SLEEP_TIME         (US_TO_TICKS(500))
#define MCPP_SERVER_CPU_WAKE_USER    (HAL_CPU_WAKE_LOCK_USER_17)
#define MCPP_SERVER_BUS_WAKE_USER    (HAL_BUS_WAKE_LOCK_USER_17)
#define MAILBOX_MSG_BUFFER_SIZE      (MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER * (sizeof(MCPP_SERVER_MAILBOX_MSG_T)))

static uint8_t mailbox_msg_buffer[MAILBOX_MSG_BUFFER_SIZE] = {0};
static uint32_t mailbox_msg_number = 0;
static HWTIMER_ID g_mcpp_server_baremetal_timer_id = NULL;

static void _mcpp_server_baremetal_timer_cb(void *param)
{
    hwtimer_start(g_mcpp_server_baremetal_timer_id, BAREMETAL_SLEEP_TIME);
}

SRAM_TEXT_LOC void mcpp_srv_open(void)
{
    print_mcpp_version();
    mcpp_srv_lock_init();
    mcpp_cmd_received_server_cb_register(mcpp_srv_received_cmd_handler);
    memset(mailbox_msg_buffer, 0, MAILBOX_MSG_BUFFER_SIZE);
    mailbox_msg_number = 0;
    g_mcpp_server_baremetal_timer_id = hwtimer_alloc(_mcpp_server_baremetal_timer_cb, NULL);
    ASSERT(g_mcpp_server_baremetal_timer_id, "%s: Failed to alloc timer id", __func__);
    hwtimer_start(g_mcpp_server_baremetal_timer_id, BAREMETAL_SLEEP_TIME);
}

static void mcpp_server_baremetal_mailbox_put(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    if (mailbox_msg_number == MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER) {
        MCPP_LOG_I("%s, warning: msg mailbox is full, mailbox's size is %d", __func__,
            MCPP_SERVER_MAILBOX_MSG_MAX_NUMBER);
        return;
    }

    mailbox_msg_number += 1;
    memcpy((mailbox_msg_buffer + (mailbox_msg_number - 1) * sizeof(MCPP_SERVER_MAILBOX_MSG_T)), msg,
        sizeof(MCPP_SERVER_MAILBOX_MSG_T));
}

static void mcpp_server_baremetal_mailbox_process(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    switch (msg->thread_signal)
    {
        case MCPP_SRV_SIGNAL_CLOSE:
            pcm_process_deinit(msg->name, msg->stream_index, msg->server_index);
            if (msg->client_core != g_mcpp_core) {
                mcpp_cmd_send_empty_rsp(msg->client_core);
            }
            break;
        case MCPP_SRV_SIGNAL_OPEN:
            pcm_process_init(msg->name, msg->stream_index, msg->server_index);
            if (msg->client_core != g_mcpp_core) {
                mcpp_cmd_send_empty_rsp(msg->client_core);
            }
            break;
        case MCPP_SRV_SIGNAL_SET_CFG:
            pcm_process_set_cfg(msg);
            if (msg->client_core != g_mcpp_core) {
                mcpp_cmd_send_empty_rsp(msg->client_core);
            }
            break;
        case MCPP_SRV_SIGNAL_CTRL:
            pcm_process_ctl(msg);
            pcm_process_send_ctl_done(msg);
            mcpp_srv_heap_free(msg->ptr, 0);
            break;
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

    while (mailbox_msg_number == 0 && mcpp_srv_process_is_ready(false)) {
        mcpp_srv_process(false);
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
    mcpp_server_baremetal_mailbox_put(&msg);

    return 0;
}

int32_t mcpp_srv_stream_close(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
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
    mcpp_server_baremetal_mailbox_put(&msg);

    return 0;
}

// int32_t mcpp_srv_stream_process(const char *name, APP_MCPP_CORE_T core,
//                             APP_MCPP_STREAM_INDEX_T stream_index,
//                             APP_MCPP_SERVER_CORE_INDEX_T server_index,
//                             void *info,
//                             uint16_t info_len)
// {
//     _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);

//     uint32_t stream_fifo_cfg = srv_cfg->struct_cfg->stream_fifo_cfg[stream_index];
//     if ((stream_fifo_cfg & (1 << (server_index + 1))) == 0) {
//         ASSERT(info_len == sizeof(APP_MCPP_PCM_T), "%s, info_len:%d error", __func__, info_len);
//         APP_MCPP_PCM_T *pcm_info = (APP_MCPP_PCM_T *)info;
//         const algo_process_stream_t *algo_ptr = 
//             srv_cfg->algo_ptr[stream_index][server_index];
//         algo_ptr->process(pcm_info->in, pcm_info->out, pcm_info->frame_len);
//     } else {
//         osThreadFlagsSet(mcpp_srv_thread_tid, 1 << MCPP_SRV_SIGNAL_DATA_COME);
//     }

//     return 0;
// }

int32_t mcpp_srv_stream_set_cfg(const char *name, APP_MCPP_CORE_T core,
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

    MCPP_SERVER_MAILBOX_MSG_T msg;
    msg.name = name;
    msg.thread_signal = MCPP_SRV_SIGNAL_SET_CFG;
    msg.client_core = srv_cfg->struct_cfg->client_core;
    msg.stream_index = stream_index;
    msg.server_index = server_index;
    msg.ptr = info;
    msg.ptr_len = info_len;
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

    algo_ctl->ctl = ctl;
    algo_ctl->ptr = ptr;
    algo_ctl->ptr_len = ptr_len;
    algo_ctl->sync_type = sync_type;

    if (sync_type == APP_MCPP_SYNC) {
        pcm_process_ctl(&msg);
        mcpp_srv_heap_free(algo_ctl, 0);
    } else if (sync_type == APP_MCPP_ASYNC) {
        mcpp_server_baremetal_mailbox_put(&msg);
    } else if (sync_type == APP_MCPP_NOTIFY) {
        msg.thread_signal = MCPP_SRV_SIGNAL_CTRL_DATA;
        algo_ctl->ptr = mcpp_srv_heap_calloc(ptr_len, 1, 1);
        memcpy(algo_ctl->ptr, ptr, ptr_len);
        mcpp_server_baremetal_mailbox_put(&msg);
    }

    return 0;
}
#endif
