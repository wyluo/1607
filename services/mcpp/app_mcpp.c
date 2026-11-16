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
#ifndef MCPP_SRV_CORE_SIMPLE_COMPILATION
#include "hal_timer.h"
#include "cmsis_os.h"
#include "string.h"
#include "app_mcpp.h"
#include "mcpp_server.h"
#include "mcpp_client.h"
#include "mcpp_core.h"
#include "mcpp_fifo.h"
#include "mcpp_common.h"

// #define SUPPORT_CACHE_BUFFER

#define GET_OUT_FIFO_DATA_WAIT_TIME_US       (10)
#define GET_OUT_FIFO_DATA_WAIT_CNT           (2)

#define GET_OUT_FIFO_PCM_WAIT_TIME_MS        (1)
#define GET_OUT_FIFO_PCM_WAIT_CNT            (2)

static const osMutexAttr_t APP_MCPP_MutexAttr = {
    .name = "APP_MCPP_MUTEX",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};
static osMutexId_t g_app_mcpp_mutex_id = NULL;

void mcpp_lock_init(void)
{
    if (g_app_mcpp_mutex_id == NULL) {
        g_app_mcpp_mutex_id = osMutexNew(&APP_MCPP_MutexAttr);
        ASSERT(g_app_mcpp_mutex_id, "[%s]:mutex init error", __func__);
    }
}

static inline void mcpp_lock(void)
{
    osMutexAcquire(g_app_mcpp_mutex_id, osWaitForever);
}

static inline void mcpp_unlock(void)
{
    osMutexRelease(g_app_mcpp_mutex_id);
}

typedef struct {
    _MCPP_STRUCT_CONFIG_T struct_cfg;

    app_mcpp_memory_alloc_t memory_alloc;
    app_mcpp_memory_free_t memory_free;
    // struct mcpp_fifo *cmd_fifo[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    uint8_t *cache_buf;
    uint32_t max_io_data_len[APP_MCPP_STREAM_INDEX_MAX];
    bool cache_flag[APP_MCPP_STREAM_INDEX_MAX];
    uint8_t *fifo_heap[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    uint8_t *fifo_buffer[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    uint32_t fifo_over_cnt[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    bool stream_core_opened[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
#ifdef MCPP_PROCESS_DEBUG
    uint32_t client_process_cnt[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    uint32_t fifo_time_total_us[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX][2];   // [0:put, 1:get]
#endif
    uint16_t lock_index;  // from 1 to MCPP_MAX_LOCK_NUMBER, 0 is NULL
} _MCPP_CFG_T;

typedef struct {
    const char *name;
    osMutexId_t mutex_id;
    osMutexId_t process_mutex_id;
} _MCPP_LOCK_T;

static MCPP_DATA_LOC _MCPP_CFG_T g_mcpp_cfg[MCPP_MAX_USER_NUMBER] = {0};
static MCPP_DATA_LOC _MCPP_LOCK_T g_mcpp_lock[MCPP_MAX_LOCK_NUMBER] = {0};
static char *g_quick_cmd_head = "QUICK_CMD";

static void print_mcpp_version(void)
{
    MCPP_LOG_I("Core:%d. Version:%s", g_mcpp_core, MCPP_VERSION_STRING);
}

static POSSIBLY_UNUSED int32_t get_mcpp_cfg_number(void)
{
    int32_t num = 0;
    for (int i = 0; i < MCPP_MAX_USER_NUMBER; i++) {
        if (g_mcpp_cfg[i].struct_cfg.name != NULL) {
            num += 1;
        }
    }

    return num;
}

static _MCPP_CFG_T *get_empty_mcpp_cfg(void)
{
    for (int i = 0; i < MCPP_MAX_USER_NUMBER; i++) {
        if (g_mcpp_cfg[i].struct_cfg.name == NULL) {
#if 1
            memset(&g_mcpp_cfg[i], 0, sizeof(_MCPP_CFG_T));
#endif
            return &g_mcpp_cfg[i];
        }
    }

    return NULL;
}

static uint16_t get_new_mcpp_lock(const char *name)
{
    mcpp_lock();
    for (int i = 0; i < MCPP_MAX_LOCK_NUMBER; i++) {
        if (g_mcpp_lock[i].name == NULL) {
            g_mcpp_lock[i].name = name;
            g_mcpp_lock[i].mutex_id = osMutexNew(&APP_MCPP_MutexAttr);
            ASSERT(g_mcpp_lock[i].mutex_id, "[%s]:mutex init error", __func__);
            g_mcpp_lock[i].process_mutex_id = osMutexNew(&APP_MCPP_MutexAttr);
            ASSERT(g_mcpp_lock[i].process_mutex_id, "[%s]:process_mutex init error", __func__);
            mcpp_unlock();
            return i + 1;
        }
    }

    mcpp_unlock();
    return 0;
}

static _MCPP_CFG_T *use_name_find_mcpp_cfg(const char *name)
{
    for (int i = 0; i < MCPP_MAX_USER_NUMBER; i++) {
        if (g_mcpp_cfg[i].struct_cfg.name != NULL) {
            if (strcmp(g_mcpp_cfg[i].struct_cfg.name, name) == 0) {
                return &g_mcpp_cfg[i];
            }
        }
    }

    return NULL;
}

static uint16_t use_name_find_mcpp_lock(const char *name)
{
    for (int i = 0; i < MCPP_MAX_LOCK_NUMBER; i++) {
        if (g_mcpp_lock[i].name != NULL) {
            if (strcmp(g_mcpp_lock[i].name, name) == 0) {
                return i + 1;
            }
        }
    }

    return 0;
}

static uint16_t use_name_get_mcpp_lock(const char *name)
{
    uint16_t lock_index = use_name_find_mcpp_lock(name);
    if (lock_index == 0) {
        lock_index = get_new_mcpp_lock(name);
    }

    ASSERT(lock_index != 0, "%s: please increase MCPP_MAX_LOCK_NUMBER", __func__);

    return lock_index;
}

static _MCPP_CFG_T *use_name_get_mcpp_cfg(const char *name)
{
    _MCPP_CFG_T *mcpp_cfg = use_name_find_mcpp_cfg(name);
    if (mcpp_cfg == NULL) {
        mcpp_cfg = get_empty_mcpp_cfg();
        if (mcpp_cfg != NULL) {
            mcpp_cfg->lock_index = use_name_get_mcpp_lock(name);
        }
    }

    return mcpp_cfg;
}

static int32_t check_mcpp_name_unused(const char *name)
{
    for (int i = 0; i < MCPP_MAX_USER_NUMBER; i++) {
        if (g_mcpp_cfg[i].struct_cfg.name != NULL) {
            if (strcmp(g_mcpp_cfg[i].struct_cfg.name, name) == 0) {
                return -1;
            }
        }
    }

    return 0;
}

static inline void app_mcpp_lock(uint16_t index)
{
    if (index > 0 && g_mcpp_lock[index - 1].mutex_id) {
        osMutexAcquire(g_mcpp_lock[index - 1].mutex_id, osWaitForever);
    }
}

static inline void app_mcpp_unlock(uint16_t index)
{
    if (index > 0 && g_mcpp_lock[index - 1].mutex_id) {
       osMutexRelease(g_mcpp_lock[index - 1].mutex_id);
    }
}

static inline void app_mcpp_process_lock(uint16_t index)
{
    if (index > 0 && g_mcpp_lock[index - 1].process_mutex_id) {
        osMutexAcquire(g_mcpp_lock[index - 1].process_mutex_id, osWaitForever);
    }
}

static inline void app_mcpp_process_unlock(uint16_t index)
{
    if (index > 0 && g_mcpp_lock[index - 1].process_mutex_id) {
       osMutexRelease(g_mcpp_lock[index - 1].process_mutex_id);
    }
}

static _MCPP_STRUCT_CONFIG_T *use_mcpp_cfg_get_struct_cfg(_MCPP_CFG_T *mcpp_cfg)
{
    return &mcpp_cfg->struct_cfg;
}

static int32_t get_st_opened_stream_number(_MCPP_STRUCT_CONFIG_T *st)
{
    int32_t num = 0;
    for (int i = 0; i < APP_MCPP_STREAM_INDEX_MAX; i++) {
        if (st->stream_opened[i]) {
            num += 1;
        }
    }

    return num;
}

static int32_t check_st_config(APP_MCPP_CONFIG_T *st)
{
    for (int i = 0; i < MCPP_MAX_USER_NUMBER; i++) {
        if (st == (APP_MCPP_CONFIG_T *)&g_mcpp_cfg[i]) {
            return 0;
        }
    }

    return -1;
}

static int32_t check_mcpp_stream_config(const APP_MCPP_CONFIG_T *cfg, APP_MCPP_STREAM_INDEX_T stream_index, bool flag)
{
    if (cfg->name == NULL) {
        return -1;
    }

    const APP_MCPP_STREAM_CONFIG_T *stream_cfg = &cfg->stream[stream_index];
    if (!stream_cfg->stream_enable) {
        return -2;
    }

    for (int i = 0; i < APP_MCPP_SERVER_CORE_INDEX_MAX; i++) {
        const APP_MCPP_STREAM_PCM_INFO_T *pcm_info = stream_cfg->pcm_info;
        if (stream_cfg->server_core[i] == APP_MCPP_CORE_NULL) {
            if (i == APP_MCPP_SERVER_CORE_INDEX_1) {
                return -3;
            }
        } else {
            if (flag) {
                if (pcm_info[i].algo_name == NULL) {
                    return -4;
                }

                if (pcm_info[i].in.sample_rate == 0) {
                    return -5;
                }

                if (pcm_info[i].in.sample_bytes == 0) {
                    return -6;
                }

                if (pcm_info[i].in.io_frame_len == 0) {
                    return -7;
                }

                if (pcm_info[i].in.algo_frame_len == 0) {
                    return -8;
                }

                if (pcm_info[i].in.channel_num == 0 || pcm_info[i].in.channel_num > MCPP_MAX_CHANNEL_NUMBER) {
                    return -9;
                }

                if (stream_cfg->out_data_mode[i] <= DATA_PROCESS_MODE_END) {
                    if (pcm_info[i].out.channel_num == 0 || pcm_info[i].out.channel_num > MCPP_MAX_CHANNEL_NUMBER) {
                        return -10;
                    }
                }

                for (int ch = 0; ch < pcm_info[i].in.channel_num; ch++) {
                    if (pcm_info[i].in.ch_delay[ch] > pcm_info[i].in.algo_frame_len) {
                        return -11;
                    }
                }
            }
        }
    }
    return 0;
}

static int32_t check_mcpp_config(const APP_MCPP_CONFIG_T *cfg, bool check_pcm_info)
{
    if (cfg->name == NULL) {
        return -1;
    }

    for (int i = 0; i < APP_MCPP_STREAM_INDEX_MAX; i++) {
        int32_t ret = check_mcpp_stream_config(cfg, i, check_pcm_info);
        if (ret == -2) {
            MCPP_LOG_I("%s name:%s, stream is disabled:%d", __func__, cfg->name, i);
            continue;
        } else {
            return ret;
        }
    }

    return 0;
}

#ifndef MCPP_CLI_SIMPLE_COMPILATION
static void _app_mcpp_ctl_async_process(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            uint32_t *params)
{
    _MCPP_CFG_T *mcpp_cfg = use_name_get_mcpp_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);
    app_mcpp_ctl_async_handler_t handler = struct_cfg->ctl_async_handler[stream_index][server_index];
    if (handler) {
        handler(params[2], (void *)params[0], params[1]);
    } else {
        MCPP_LOG_I("%s: %s, WARNING, ctrl async handler is empty! %d, %d",
            __func__, name, stream_index, server_index);
    }
}

static void _app_mcpp_result_async_process(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            uint32_t *params)
{
    _MCPP_CFG_T *mcpp_cfg = use_name_get_mcpp_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);
    app_mcpp_result_async_handler_t handler = struct_cfg->result_handler[stream_index][server_index];
    if (handler) {
        handler((void *)params[0], params[1]);
    } else {
        MCPP_LOG_I("%s: %s, WARNING, result process async handler is empty! %d, %d",
            __func__, name, stream_index, server_index);
    }
}
#endif

void app_mcpp_init(void)
{
    print_mcpp_version();
    mcpp_lock_init();
#ifndef MCPP_CLI_SIMPLE_COMPILATION
    mcpp_cli_init();
    mcpp_cli_ctl_process_cb_register(_app_mcpp_ctl_async_process);
    mcpp_cli_result_process_cb_register(_app_mcpp_result_async_process);
#endif
}

void app_mcpp_deinit(void)
{
    mcpp_lock();
    for (int i = 0; i < MCPP_MAX_USER_NUMBER; i++) {
        app_mcpp_lock(g_mcpp_cfg[i].lock_index);
        for (int j = 0; j < APP_MCPP_STREAM_INDEX_MAX; j++) {
            for (int k = 0; k < APP_MCPP_SERVER_CORE_INDEX_MAX; k++) {
                g_mcpp_cfg[i].stream_core_opened[j][k] = false;
            }
            g_mcpp_cfg[i].struct_cfg.stream_opened[j] = false;
            g_mcpp_cfg[i].struct_cfg.stream[j].stream_enable = false;
        }
        app_mcpp_unlock(g_mcpp_cfg[i].lock_index);

    }
    mcpp_unlock();
}

#ifndef MCPP_CLI_SIMPLE_COMPILATION
static void _mcpp_open_server_core(_MCPP_CFG_T *mcpp_cfg)
{
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);
    for (int stream_index = 0; stream_index < APP_MCPP_STREAM_INDEX_MAX; stream_index++) {
        APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
        if (!stream_cfg->stream_enable) {
            continue;
        }
        for (int server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
            if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
                break;
            }
            if (mcpp_cfg->stream_core_opened[stream_index][server_index]) {
                continue;
            }
            if (stream_cfg->server_core[server_index] == g_mcpp_core) {
                continue;
            }
            mcpp_cli_server_core_init(stream_cfg->server_core[server_index]);
            mcpp_cfg->stream_core_opened[stream_index][server_index] = true;
        }
    }
}

static void _mcpp_wait_open_server_core(_MCPP_CFG_T *mcpp_cfg)
{
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);
    for (int stream_index = 0; stream_index < APP_MCPP_STREAM_INDEX_MAX; stream_index++) {
        APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
        for (int server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
            if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
                break;
            }
            if (!mcpp_cfg->stream_core_opened[stream_index][server_index]) {
                continue;
            }
            if (stream_cfg->server_core[server_index] == g_mcpp_core) {
                continue;
            }
            mcpp_cli_wait_server_core_inited(stream_cfg->server_core[server_index]);
        }
    }
}

static void _mcpp_close_server_core(_MCPP_CFG_T *mcpp_cfg)
{
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);
    for (int stream_index = 0; stream_index < APP_MCPP_STREAM_INDEX_MAX; stream_index++) {
        APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
        if (!stream_cfg->stream_enable) {
            continue;
        }
        for (int server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
            if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
                break;
            }
            if (!mcpp_cfg->stream_core_opened[stream_index][server_index]) {
                continue;
            }
            if (stream_cfg->server_core[server_index] == g_mcpp_core) {
                continue;
            }
            mcpp_cfg->stream_core_opened[stream_index][server_index] = false;
            mcpp_cli_server_core_deinit(stream_cfg->server_core[server_index]);
        }
    }
}
#else
static inline void _mcpp_open_server_core(_MCPP_CFG_T *mcpp_cfg) { };
static inline void _mcpp_wait_open_server_core(_MCPP_CFG_T *mcpp_cfg) { };
static inline void _mcpp_close_server_core(_MCPP_CFG_T *mcpp_cfg) { };
#endif

void app_mcpp_set_memory_alloc_func(APP_MCPP_CONFIG_T *st, app_mcpp_memory_alloc_t alloc_func)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);
    MCPP_LOG_I("%s, name:%s", __func__, st->name);

    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    mcpp_cfg->memory_alloc = alloc_func;
}

void app_mcpp_set_memory_free_func(APP_MCPP_CONFIG_T *st, app_mcpp_memory_free_t free_func)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);
    MCPP_LOG_I("%s, name:%s", __func__, st->name);

    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    mcpp_cfg->memory_free = free_func;
}

void app_mcpp_pre_open(const APP_MCPP_CONFIG_T *cfg)
{
    MCPP_LOG_I("%s open, name:%s", __func__, cfg->name);
    int32_t check = check_mcpp_config(cfg, false);
    if (check != 0) {
        ASSERT(false, "%s: please check config, ret:%d", __func__, check);
    }

    mcpp_lock();
    ASSERT(check_mcpp_name_unused(cfg->name) == 0, "%s error: %s already exists!", __func__, cfg->name);
    _MCPP_CFG_T *mcpp_cfg = use_name_get_mcpp_cfg(cfg->name);
    ASSERT(mcpp_cfg != NULL, "%s: please increase MCPP_MAX_USER_NUMBER", __func__);
    memcpy(mcpp_cfg, cfg, sizeof(APP_MCPP_CONFIG_T));
    _mcpp_open_server_core(mcpp_cfg);
    mcpp_unlock();
}

void app_mcpp_wait_pre_opened(const APP_MCPP_CONFIG_T *cfg)
{
    MCPP_LOG_D("%s open, name:%s", __func__, cfg->name);

    mcpp_lock();
    _MCPP_CFG_T *mcpp_cfg = use_name_find_mcpp_cfg(cfg->name);
    ASSERT(mcpp_cfg != NULL, "%s error: not find %s", __func__, cfg->name);
    if (memcmp(mcpp_cfg, cfg, sizeof(APP_MCPP_CONFIG_T)) != 0) {
        ASSERT(false, "[%s] new config is not equal to old config", __func__);
    }
    mcpp_unlock();

    _mcpp_wait_open_server_core(mcpp_cfg);
}

APP_MCPP_CONFIG_T *app_mcpp_create_new_config(const APP_MCPP_CONFIG_T *cfg)
{
    MCPP_LOG_D("%s, name:%s", __func__, cfg->name);
    mcpp_lock();
    _MCPP_CFG_T *mcpp_cfg = use_name_get_mcpp_cfg(cfg->name);
    ASSERT(mcpp_cfg != NULL, "%s: please increase MCPP_MAX_USER_NUMBER", __func__);

    if (mcpp_cfg->struct_cfg.name != NULL) {
        MCPP_LOG_I("%s: %s already exists", __func__, cfg->name);
#if 1
        if (memcmp(mcpp_cfg, cfg, sizeof(APP_MCPP_CONFIG_T)) != 0) {
            ASSERT(false, "[%s] new config is not equal to old config", __func__);
        }
#endif
    } else {
        MCPP_LOG_I("%s: create new config: %s", __func__, cfg->name);
        memcpy(mcpp_cfg, cfg, sizeof(APP_MCPP_CONFIG_T));
    }

    mcpp_unlock();
    return (APP_MCPP_CONFIG_T *)mcpp_cfg;
}

static void _mcpp_open_stream_open(_MCPP_CFG_T *mcpp_cfg,
                    APP_MCPP_STREAM_INDEX_T stream_index,
                    APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);
    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = stream_cfg->pcm_info;
    APP_MCPP_STREAM_PCM_INFO_T *server_pcm_info = &pcm_info[server_index];

    uint32_t real_io_frame_len = pcm_info[0].in.io_frame_len;

    if (server_pcm_info->in.fifo_frame_num == 0) {
        server_pcm_info->in.fifo_frame_num = PCM_FIFO_FRAME_NUM;
    }

    /* Uninitialized value handling */
    if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_QUICK_CMD) {
        server_pcm_info->out.channel_num = 1;
    } else if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_ASYNC_CMD) {
        // Todo
    } else if (stream_cfg->out_data_mode[server_index] <= DATA_PROCESS_MODE_END) {
        if (server_pcm_info->out.sample_rate == 0) {
            server_pcm_info->out.sample_rate = server_pcm_info->in.sample_rate;
        }
        if (server_pcm_info->out.sample_bytes == 0) {
            server_pcm_info->out.sample_bytes = server_pcm_info->in.sample_bytes;
        }
        if (server_pcm_info->out.io_frame_len == 0) {
            server_pcm_info->out.io_frame_len = server_pcm_info->in.io_frame_len;
        }
        if (server_pcm_info->out.frame_len == 0) {
            server_pcm_info->out.frame_len = server_pcm_info->in.algo_frame_len;
        }
        if (server_pcm_info->out.fifo_frame_num == 0) {
            server_pcm_info->out.fifo_frame_num = server_pcm_info->in.fifo_frame_num;
        }
    }

    if (stream_cfg->wait_server_process && stream_cfg->wait_server_count == 0) {
        stream_cfg->wait_server_count = GET_OUT_FIFO_PCM_WAIT_CNT;
    }

    // +1
    if (!((stream_cfg->server_core[server_index] == g_mcpp_core) &&
    (server_pcm_info->in.io_frame_len == real_io_frame_len) &&
    (server_pcm_info->in.io_frame_len == server_pcm_info->in.algo_frame_len))) {
        struct_cfg->stream_fifo_cfg[stream_index] |= (1 << (server_index + 1));
        if (stream_cfg->fifo_core[server_index] == APP_MCPP_FIFO_CORE_CLIENT) {
            uint32_t stream_fifo_cfg = struct_cfg->stream_fifo_cfg[stream_index];
            mcpp_fifo_ctx_t *fifo_ctx = struct_cfg->fifo_ctx[stream_index];
            uint32_t fifo_len = mcpp_fifo_need_buffer_size(server_pcm_info, stream_fifo_cfg & (1 << server_index));
            uint8_t **fifo_heap = &mcpp_cfg->fifo_heap[stream_index][server_index];

            if (!mcpp_cfg->memory_alloc) {
                ASSERT(false, "%s, memory_alloc is NULL", __func__);
            }

            mcpp_cfg->fifo_buffer[stream_index][server_index] = mcpp_cfg->memory_alloc(fifo_len, 1);
            mcpp_fifo_init(fifo_heap, mcpp_cfg->fifo_buffer[stream_index][server_index], fifo_len);
            if ((stream_fifo_cfg & (1 << server_index)) == 0) {
                uint32_t in_fifo_len = server_pcm_info->in.algo_frame_len * server_pcm_info->in.channel_num *
                    server_pcm_info->in.sample_bytes * server_pcm_info->in.fifo_frame_num;
                fifo_ctx[server_index].in_fifo_mem = mcpp_fifo_malloc(*fifo_heap,
                    &fifo_ctx[server_index].in_fifo, in_fifo_len);
            } else if (server_index > 0) {
                ASSERT(fifo_ctx[server_index - 1].out_fifo != NULL, "%s fifo is NULL", __func__);
                fifo_ctx[server_index].in_fifo = fifo_ctx[server_index - 1].out_fifo;
            } else {
                ASSERT(false, "%s server_index is zero, please check config", __func__);
            }

            uint32_t out_fifo_len = server_pcm_info->out.frame_len * server_pcm_info->out.channel_num *
                server_pcm_info->out.sample_bytes * server_pcm_info->out.fifo_frame_num;
            fifo_ctx[server_index].out_fifo_mem = mcpp_fifo_malloc(*fifo_heap,
                &fifo_ctx[server_index].out_fifo, out_fifo_len);
        }
    }

    // TODO: need change this
    if (stream_cfg->server_core[server_index] == g_mcpp_core) {
        mcpp_srv_stream_open(struct_cfg->name, stream_cfg->server_core[server_index],
                stream_index, server_index, struct_cfg, sizeof(_MCPP_STRUCT_CONFIG_T));
    } else {
        mcpp_cli_stream_open(struct_cfg->name, stream_cfg->server_core[server_index],
                stream_index, server_index, struct_cfg, sizeof(_MCPP_STRUCT_CONFIG_T));
    }

#ifdef MCPP_FRAMEWORK_DEBUG
    if (struct_cfg->stream_fifo_cfg[stream_index] & (1 << (server_index + 1))) {
        MCPP_LOG_I("%s, name:%s, fifo_in:%p, fifo_out:%p", __func__, struct_cfg->name,
            struct_cfg->fifo_ctx[stream_index][server_index].in_fifo_mem,
            struct_cfg->fifo_ctx[stream_index][server_index].out_fifo_mem);
    }
#endif
}

void app_mcpp_open(APP_MCPP_CONFIG_T *st, APP_MCPP_STREAM_INDEX_T stream_index)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);

    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    int32_t check = check_mcpp_stream_config(st, stream_index, true);
    if (check != 0) {
        ASSERT(false, "%s: please check config, ret:%d", __func__, check);
    }

    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);

    if (struct_cfg->stream_opened[stream_index] == true) {
        MCPP_LOG_I("%s, stream is already opened:%d", __func__, stream_index);
        app_mcpp_unlock(lock);
        return;
    }

    MCPP_LOG_I("%s, name:%s, stream_index:%d", __func__, st->name, stream_index);
    _mcpp_open_server_core(mcpp_cfg);
    _mcpp_wait_open_server_core(mcpp_cfg);

    struct_cfg->client_core = g_mcpp_core;

    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    struct_cfg->stream_fifo_cfg[stream_index] = 0;

    app_mcpp_process_lock(lock);
    for (int server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
        if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
            break;
        }

        ASSERT(stream_cfg->in_data_mode[server_index] <= DATA_PROCESS_MODE_END,
            "%s, in_data_mode %d is error, %d, %d", __func__, stream_cfg->in_data_mode[server_index],
            stream_index, server_index);
        _mcpp_open_stream_open(mcpp_cfg, stream_index, server_index);
    }
    app_mcpp_process_unlock(lock);

    MCPP_LOG_I("%s, %s, stream fifo config :%x", __func__, st->name, struct_cfg->stream_fifo_cfg[stream_index]);
    struct_cfg->stream_opened[stream_index] = true;
    struct_cfg->opened_flag = true;
    app_mcpp_unlock(lock);
}

void app_mcpp_open_all(APP_MCPP_CONFIG_T *st)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);

    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    int32_t check = check_mcpp_config(st, true);
    if (check != 0) {
        ASSERT(false, "%s: please check config, ret:%d", __func__, check);
    }
    MCPP_LOG_I("%s, name:%s", __func__, st->name);

    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    _mcpp_open_server_core(mcpp_cfg);
    _mcpp_wait_open_server_core(mcpp_cfg);

    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);
    struct_cfg->client_core = g_mcpp_core;

#ifdef SUPPORT_CACHE_BUFFER
    uint32_t max_cache_data_len = 0;
#endif

    for (int stream_index = 0; stream_index < APP_MCPP_STREAM_INDEX_MAX; stream_index++) {
        if (struct_cfg->stream_opened[stream_index] == true) {
            MCPP_LOG_I("%s, stream is already opened:%d", __func__, stream_index);
            continue;
        }

        APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
        struct_cfg->stream_fifo_cfg[stream_index] = 0;
        if (!stream_cfg->stream_enable) {
            continue;
        }

        uint32_t io_data_len = 0;
        uint32_t in_data_len = stream_cfg->pcm_info[0].in.channel_num * \
            stream_cfg->pcm_info[0].in.io_frame_len * stream_cfg->pcm_info[0].in.sample_bytes;
        if (io_data_len < in_data_len) {
            io_data_len = in_data_len;
        }
#ifdef SUPPORT_CACHE_BUFFER
        uint32_t cache_data_len = 0;
#endif

        int server_index = 0;

        app_mcpp_process_lock(lock);
        for (server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
            if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
                break;
            }

            ASSERT(stream_cfg->in_data_mode[server_index] <= DATA_PROCESS_MODE_END,
                "%s, in_data_mode %d is error, %d, %d", __func__, stream_cfg->in_data_mode[server_index],
                stream_index, server_index);
            _mcpp_open_stream_open(mcpp_cfg, stream_index, server_index);

#ifdef SUPPORT_CACHE_BUFFER
            if (struct_cfg->stream_fifo_cfg[stream_index] & (1 << (server_index + 1))) {
                mcpp_cfg->cache_flag[stream_index] = true;
                uint32_t in_data_len = stream_cfg->pcm_info[server_index].in.channel_num * \
                    stream_cfg->pcm_info[server_index].in.io_frame_len * \
                    stream_cfg->pcm_info[server_index].in.sample_bytes;
                if (cache_data_len < in_data_len) {
                    cache_data_len = in_data_len;
                }
                uint32_t out_data_len = stream_cfg->pcm_info[server_index].out.channel_num * \
                    stream_cfg->pcm_info[server_index].out.io_frame_len * \
                    stream_cfg->pcm_info[server_index].out.sample_bytes;
                if (cache_data_len < out_data_len) {
                    cache_data_len = out_data_len;
                }
            }
#endif
        }
        app_mcpp_process_unlock(lock);

        if (server_index > 0) {
            uint32_t out_data_len = stream_cfg->pcm_info[server_index - 1].out.channel_num * \
                stream_cfg->pcm_info[server_index - 1].out.io_frame_len * \
                stream_cfg->pcm_info[server_index - 1].out.sample_bytes;
            if (io_data_len < out_data_len) {
                io_data_len = out_data_len;
            }
        } else {
            ASSERT(false, "%s server_index is zero, please check config", __func__);
        }

        mcpp_cfg->max_io_data_len[stream_index] = io_data_len;
#ifdef SUPPORT_CACHE_BUFFER
        if (mcpp_cfg->cache_flag[stream_index] == true) {
            if (cache_data_len <= io_data_len) {
                mcpp_cfg->cache_flag[stream_index] = false;
            } else {
                if (max_cache_data_len < cache_data_len) {
                    max_cache_data_len = cache_data_len;
                }
            }
        }
#endif
        MCPP_LOG_I("%s, %s, stream fifo config :%x", __func__, st->name, struct_cfg->stream_fifo_cfg[stream_index]);
        struct_cfg->stream_opened[stream_index] = true;
    }

#ifdef SUPPORT_CACHE_BUFFER
    if (max_cache_data_len > 0) {
        if (mcpp_cfg->memory_alloc) {
            mcpp_cfg->cache_buf = mcpp_cfg->memory_alloc(max_cache_data_len, sizeof(uint8_t));
        } else {
            ASSERT(false, "%s Please define memory_alloc function", __func__);
        }
    }
#endif

    struct_cfg->opened_flag = true;
    app_mcpp_unlock(lock);
}

static void _mcpp_close_stream_close(_MCPP_CFG_T *mcpp_cfg,
                    APP_MCPP_STREAM_INDEX_T stream_index,
                    APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);
    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];

    if (stream_cfg->server_core[server_index] == g_mcpp_core) {
        mcpp_srv_stream_close(struct_cfg->name, stream_cfg->server_core[server_index],
                                stream_index, server_index);
    } else {
        mcpp_cli_stream_close(struct_cfg->name, stream_cfg->server_core[server_index],
                                stream_index, server_index);
    }
    if (stream_cfg->fifo_core[server_index] == APP_MCPP_FIFO_CORE_CLIENT) {
        if (!mcpp_cfg->memory_free) {
            ASSERT(false, "%s, memory_free is NULL", __func__);
        }

        uint8_t *fifo_heap = mcpp_cfg->fifo_heap[stream_index][server_index];
        mcpp_fifo_ctx_t *fifo_ctx = &struct_cfg->fifo_ctx[stream_index][server_index];
        if (fifo_ctx->in_fifo_mem != NULL) {
            mcpp_fifo_free(fifo_heap, fifo_ctx->in_fifo, fifo_ctx->in_fifo_mem);
            fifo_ctx->in_fifo_mem = NULL;
        }

        if (fifo_ctx->out_fifo_mem != NULL) {
            mcpp_fifo_free(fifo_heap, fifo_ctx->out_fifo, fifo_ctx->out_fifo_mem);
            fifo_ctx->out_fifo_mem = NULL;
        }

        mcpp_fifo_deinit(mcpp_cfg->fifo_heap[stream_index][server_index]);
        mcpp_cfg->fifo_heap[stream_index][server_index] = NULL;
        mcpp_cfg->memory_free(mcpp_cfg->fifo_buffer[stream_index][server_index]);
        mcpp_cfg->fifo_buffer[stream_index][server_index] = NULL;
    }
}

int32_t app_mcpp_close(APP_MCPP_CONFIG_T *st, APP_MCPP_STREAM_INDEX_T stream_index)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);

    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    MCPP_LOG_I("%s, name:%s, stream_index:%d", __func__, st->name, stream_index);

    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);
    int32_t open_stream_num = get_st_opened_stream_number(struct_cfg);

    if (!struct_cfg->stream_opened[stream_index]) {
        MCPP_LOG_I("%s, name:%s, stream %d is not open", __func__, st->name, stream_index);
        app_mcpp_unlock(lock);
        return open_stream_num;
    } else {
        struct_cfg->stream_opened[stream_index] = false;
        open_stream_num -= 1;
        if (open_stream_num == 0) {
            struct_cfg->opened_flag = false;
        }
    }

    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    if (!stream_cfg->stream_enable) {
        MCPP_LOG_I("%s, name:%s, stream %d is disable", __func__, st->name, stream_index);
        app_mcpp_unlock(lock);
        return open_stream_num;
    }
    app_mcpp_process_lock(lock);
    for (int server_index = APP_MCPP_SERVER_CORE_INDEX_MAX - 1; server_index >= 0; server_index--) {
        if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
            continue;
        }

        _mcpp_close_stream_close(mcpp_cfg, stream_index, server_index);
    }
    app_mcpp_process_unlock(lock);

    if (open_stream_num == 0) {
        _mcpp_close_server_core(mcpp_cfg);
    }

    app_mcpp_unlock(lock);

    if (open_stream_num == 0) {
        memset(mcpp_cfg, 0, sizeof(_MCPP_CFG_T));
    }

    return open_stream_num;
}

void app_mcpp_close_all(APP_MCPP_CONFIG_T *st)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);

    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    MCPP_LOG_I("%s, name:%s", __func__, st->name);

    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);
    struct_cfg->opened_flag = false;

    for (int stream_index = APP_MCPP_STREAM_INDEX_MAX - 1; stream_index >= 0; stream_index--) {
        APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
        if (!stream_cfg->stream_enable || !struct_cfg->stream_opened[stream_index]) {
            continue;
        }
        struct_cfg->stream_opened[stream_index] = false;
        app_mcpp_process_lock(lock);
        for (int server_index = APP_MCPP_SERVER_CORE_INDEX_MAX - 1; server_index >= 0; server_index--) {
            if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
                continue;
            }

            _mcpp_close_stream_close(mcpp_cfg, stream_index, server_index);
        }
        app_mcpp_process_unlock(lock);
    }

#ifdef SUPPORT_CACHE_BUFFER
    if (mcpp_cfg->memory_free && mcpp_cfg->cache_buf) {
        mcpp_cfg->memory_free(mcpp_cfg->cache_buf);
    }
#endif

    _mcpp_close_server_core(mcpp_cfg);
    app_mcpp_unlock(lock);

    memset(mcpp_cfg, 0, sizeof(_MCPP_CFG_T));
}

void app_mcpp_process(APP_MCPP_CONFIG_T *st, APP_MCPP_STREAM_INDEX_T stream_index, APP_MCPP_PCM_T *pcm_cfg)
{
    if (check_st_config(st) != 0 || pcm_cfg == NULL) {
        MCPP_LOG_I("%s error: %p, %p", __func__, st, pcm_cfg);
        return;
    }

    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);

    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_process_lock(lock);
    if (struct_cfg->stream[stream_index].stream_enable == false) {
        MCPP_LOG_D("%s: %s, stream is disable %d", __func__, st->name, stream_index);
        app_mcpp_process_unlock(lock);
        return;
    }

    if (struct_cfg->stream_opened[stream_index] == false) {
        MCPP_LOG_D("%s: %s, stream is not open %d", __func__, st->name, stream_index);
        app_mcpp_process_unlock(lock);
        return;
    }

    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    uint32_t stream_fifo_cfg = struct_cfg->stream_fifo_cfg[stream_index];
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = NULL;

    uint8_t *pcm_in = NULL;

#ifdef SUPPORT_CACHE_BUFFER
    if (mcpp_cfg->cache_flag[stream_index] == true) {
        pcm_in = mcpp_cfg->cache_buf;
        pcm_info = &stream_cfg->pcm_info[0];
        uint32_t data_len = pcm_info->in.channel_num * pcm_info->in.sample_bytes * pcm_info->in.io_frame_len;
        memcpy(pcm_in, (uint8_t *)pcm_cfg->in, data_len);
    } else
#endif
    {
        pcm_info = &stream_cfg->pcm_info[0];
        uint32_t in_data_len = pcm_info->in.channel_num * pcm_info->in.sample_bytes * pcm_info->in.io_frame_len;
        if (mcpp_cfg->max_io_data_len[stream_index] <= in_data_len) {
            pcm_in = (uint8_t *)pcm_cfg->in;
        } else {
            pcm_in = (uint8_t *)pcm_cfg->out;
            memcpy(pcm_in, (uint8_t *)pcm_cfg->in, in_data_len);
        }
    }

    for (int server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
        if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
            break;
        }
        mcpp_fifo_ctx_t *fifo_ctx = &struct_cfg->fifo_ctx[stream_index][server_index];
        pcm_info = &stream_cfg->pcm_info[server_index];
#ifdef MCPP_PROCESS_DEBUG
        mcpp_cfg->client_process_cnt[stream_index][server_index] += 1;
#endif

        if ((stream_fifo_cfg & (1 << (server_index + 1))) == 0) {
            APP_MCPP_PCM_T srv_pcm_cfg = {0};
            srv_pcm_cfg.in = pcm_in;
            srv_pcm_cfg.out = pcm_in;
            mcpp_srv_stream_process(struct_cfg->name, stream_cfg->server_core[server_index],
                    stream_index, server_index, &srv_pcm_cfg, sizeof(APP_MCPP_PCM_T));
        } else {
            if ((stream_fifo_cfg & (1 << server_index)) == 0) {
                ASSERT(fifo_ctx->in_fifo != NULL, "%s, in_fifo is NULL", __func__);
                uint32_t in_data_len = pcm_info->in.channel_num * \
                    pcm_info->in.sample_bytes * pcm_info->in.io_frame_len;
                if (mcpp_cfg->fifo_over_cnt[stream_index][server_index] > 0) {
                    mcpp_cfg->fifo_over_cnt[stream_index][server_index] -= 1;
                    MCPP_LOG_I("%s, %s, stream:%d, server:%d, discovery fifo delay!",
                        __func__, struct_cfg->name, stream_index, server_index);
                }else if (g_fifo_handler->fifo_get_free_space(fifo_ctx->in_fifo) >= in_data_len) {
#ifdef MCPP_PROCESS_DEBUG
                    int32_t fifo_put_pre_ticks = hal_fast_sys_timer_get();
#endif
                    g_fifo_handler->fifo_put(fifo_ctx->in_fifo, pcm_in, in_data_len);
#ifdef MCPP_PROCESS_DEBUG
                    int32_t fifo_put_diff_us = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - fifo_put_pre_ticks);
                    mcpp_cfg->fifo_time_total_us[stream_index][server_index][0] += fifo_put_diff_us;
                    if (mcpp_cfg->client_process_cnt[stream_index][server_index] % 1000 == 0) {
                        MCPP_LOG_I("%s, average fifo put times: %dus", __func__,
                            mcpp_cfg->fifo_time_total_us[stream_index][server_index][0] / mcpp_cfg->client_process_cnt[stream_index][server_index]);
                    }
#endif
                } else {
                    MCPP_LOG_I("%s, %s, stream:%d, server:%d, input fifo is overflow!",
                        __func__, struct_cfg->name, stream_index, server_index);
                }
            }

            mcpp_cli_stream_process(struct_cfg->name, stream_cfg->server_core[server_index],
                    stream_index, server_index, NULL, 0);

            if (stream_cfg->out_data_mode[server_index] <= DATA_PROCESS_MODE_END) {
                if ((stream_fifo_cfg & (1 << (server_index + 2))) == 0) {
                    ASSERT(fifo_ctx->out_fifo != NULL, "%s, out_fifo is NULL", __func__);
                    uint32_t out_data_len = pcm_info->out.channel_num * \
                        pcm_info->out.sample_bytes * pcm_info->out.io_frame_len;
                    if (g_fifo_handler->fifo_len(fifo_ctx->out_fifo) >= out_data_len) {
#ifdef MCPP_PROCESS_DEBUG
                        int32_t fifo_get_pre_ticks = hal_fast_sys_timer_get();
#endif
                        g_fifo_handler->fifo_get(fifo_ctx->out_fifo, pcm_in, out_data_len);
#ifdef MCPP_PROCESS_DEBUG
                        int32_t fifo_get_diff_us = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - fifo_get_pre_ticks);
                        mcpp_cfg->fifo_time_total_us[stream_index][server_index][1] += fifo_get_diff_us;
                        if (mcpp_cfg->client_process_cnt[stream_index][server_index] % 1000 == 0) {
                            MCPP_LOG_I("%s, average fifo get times: %dus", __func__,
                                mcpp_cfg->fifo_time_total_us[stream_index][server_index][1] / mcpp_cfg->client_process_cnt[stream_index][server_index]);
                        }
#endif
                    } else {
                        if (stream_cfg->wait_server_process) {
                            uint16_t cnt = 0;
                            while (cnt < stream_cfg->wait_server_count){
                                osDelay(GET_OUT_FIFO_PCM_WAIT_TIME_MS);
                                if (g_fifo_handler->fifo_len(fifo_ctx->out_fifo) >= out_data_len) {
                                    g_fifo_handler->fifo_get(fifo_ctx->out_fifo, pcm_in, out_data_len);
                                    break;
                                }
                                cnt++;
                            }
                            if (cnt >= stream_cfg->wait_server_count) {
                                MCPP_LOG_I("%s, %s, stream:%d, server:%d, cnt:%d, output fifo is underflow!",
                                    __func__, struct_cfg->name, stream_index, server_index, cnt);
                                memset(pcm_in, 0, out_data_len);
                                mcpp_cfg->fifo_over_cnt[stream_index][server_index] += 1;
                            } else {
                                MCPP_LOG_I("%s, %s, stream:%d, server:%d, cnt:%d!",
                                    __func__, struct_cfg->name, stream_index, server_index, cnt + 1);
                            }
                        } else {
                            MCPP_LOG_I("%s, %s, stream:%d, server:%d, output fifo is underflow!",
                                __func__, struct_cfg->name, stream_index, server_index);
                            memset(pcm_in, 0, out_data_len);
                            mcpp_cfg->fifo_over_cnt[stream_index][server_index] += 1;
                        }
                    }
                }
            } else if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_QUICK_CMD) {
                MCPP_QUICK_CMD_HEAD quick_cmd = {0};
                uint32_t result_len = 0;
                if (g_fifo_handler->fifo_len(fifo_ctx->out_fifo) >= sizeof(MCPP_QUICK_CMD_HEAD)) {
                    g_fifo_handler->fifo_peek_to_buf(fifo_ctx->out_fifo, (uint8_t *)&quick_cmd, sizeof(MCPP_QUICK_CMD_HEAD));
                    ASSERT(strcmp(quick_cmd.head, g_quick_cmd_head) == 0,
                        "%s, result cmd is error. %d, %d", __func__, stream_index, server_index);
                    result_len = quick_cmd.cmd_data_len;

                    uint16_t cnt = 0;
                    while(g_fifo_handler->fifo_len(fifo_ctx->out_fifo) < (sizeof(MCPP_QUICK_CMD_HEAD) + result_len)) {
                        MCPP_LOG_I("[%s] Result buffer is underflow, wait cnt:%d.", __func__, cnt);
                        hal_sys_timer_delay_us(GET_OUT_FIFO_DATA_WAIT_TIME_US);
                        cnt++;
                        if (cnt > GET_OUT_FIFO_DATA_WAIT_CNT) {
                            MCPP_LOG_I("[%s] Result buffer is underflow, break.", __func__);
                            break;
                        }
                    }

                    if (g_fifo_handler->fifo_len(fifo_ctx->out_fifo) >= (sizeof(MCPP_QUICK_CMD_HEAD) + result_len)) {
                        g_fifo_handler->fifo_get(fifo_ctx->out_fifo, (uint8_t *)&quick_cmd, sizeof(MCPP_QUICK_CMD_HEAD));
                        g_fifo_handler->fifo_get(fifo_ctx->out_fifo, pcm_in, result_len);
                    } else {
                        uint32_t out_data_len = pcm_info->out.channel_num * \
                            pcm_info->out.sample_bytes * pcm_info->out.io_frame_len;
                        memset(pcm_in, 0, out_data_len);
                    }
                }
            }
        }
    }

    uint32_t data_len = pcm_info->out.channel_num * pcm_info->out.sample_bytes * pcm_info->out.io_frame_len;
    memcpy((uint8_t *)pcm_cfg->out, pcm_in, data_len);
    app_mcpp_process_unlock(lock);
}

int32_t app_mcpp_set_cfg(APP_MCPP_CONFIG_T *st,
                        APP_MCPP_STREAM_INDEX_T stream_index,
                        APP_MCPP_SERVER_CORE_INDEX_T server_index,
                        void *cfg,
                        uint16_t cfg_len)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);
    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = (_MCPP_STRUCT_CONFIG_T *)st;

    if (struct_cfg->stream[stream_index].stream_enable == false) {
        MCPP_LOG_D("%s: %s, stream is disable %d", __func__, st->name, stream_index);
        app_mcpp_unlock(lock);
        return -1;
    }

    if (struct_cfg->stream_opened[stream_index] == false) {
        MCPP_LOG_D("%s, stream is not opened:%d", __func__, stream_index);
        app_mcpp_unlock(lock);
        return -1;
    }

    APP_MCPP_CORE_T server_core = struct_cfg->stream[stream_index].server_core[server_index];

    if (server_core == APP_MCPP_CORE_NULL) {
        MCPP_LOG_I("%s: server_core is NULL, %d, %d", __func__, stream_index, server_index);
    } else if (server_core == g_mcpp_core) {
        mcpp_srv_stream_set_cfg(struct_cfg->name, server_core,
                stream_index, server_index, cfg, cfg_len);
    } else {
        mcpp_cli_stream_set_cfg(struct_cfg->name, server_core,
                stream_index, server_index, cfg, cfg_len);
    }
    app_mcpp_unlock(lock);

    return 0;
}

int32_t app_mcpp_broadcast_set_cfg(APP_MCPP_CONFIG_T *st, void *cfg, uint16_t cfg_len)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = (_MCPP_STRUCT_CONFIG_T *)st;

    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    for (int stream_index = 0; stream_index < APP_MCPP_STREAM_INDEX_MAX; stream_index++) {
        APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
        if (stream_cfg->stream_enable == false || struct_cfg->stream_opened[stream_index] == false) {
            continue;
        }
        for (int server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
            if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
                break;
            }
            if (stream_cfg->server_core[server_index] == g_mcpp_core) {
                mcpp_srv_stream_set_cfg(struct_cfg->name, stream_cfg->server_core[server_index],
                        stream_index, server_index, cfg, cfg_len);
            } else {
                mcpp_cli_stream_set_cfg(struct_cfg->name, stream_cfg->server_core[server_index],
                        stream_index, server_index, cfg, cfg_len);
            }
        }
    }
    app_mcpp_unlock(lock);

    return 0;
}

int32_t app_mcpp_send_ctl(APP_MCPP_CONFIG_T *st,
                        APP_MCPP_STREAM_INDEX_T stream_index,
                        APP_MCPP_SERVER_CORE_INDEX_T server_index,
                        int32_t ctl,
                        void   *ptr,
                        uint16_t ptr_len,
                        APP_MCPP_SYNC_TYPE_T sync_type)
{
    if (check_st_config(st) != 0) {
        MCPP_LOG_I("%s st config is error", __func__);
        return -1;
    }

    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);

    if (struct_cfg->stream[stream_index].stream_enable == false) {
        MCPP_LOG_D("%s: stream is disable %d", __func__, stream_index);
        app_mcpp_unlock(lock);
        return -1;
    }

    if (struct_cfg->stream_opened[stream_index] == false) {
        MCPP_LOG_D("%s, stream is not opened:%d", __func__, stream_index);
        app_mcpp_unlock(lock);
        return -1;
    }

    if ((sync_type == APP_MCPP_ASYNC) &&
        (struct_cfg->ctl_async_handler[stream_index][server_index] == NULL)) {
        MCPP_LOG_D("%s: WARNING, ctrl async handler is NULL %d, %d",
            __func__, stream_index, server_index);
        app_mcpp_unlock(lock);
        return 0;
    }

    APP_MCPP_CORE_T server_core = struct_cfg->stream[stream_index].server_core[server_index];

    if (server_core == APP_MCPP_CORE_NULL) {
        MCPP_LOG_I("%s: server_core is NULL, %d, %d", __func__, stream_index, server_index);
    } else if (server_core == g_mcpp_core) {
        mcpp_srv_stream_ctl(struct_cfg->name, server_core,
                stream_index, server_index, ctl, ptr, ptr_len, sync_type);
    } else {
        mcpp_cli_stream_ctl(struct_cfg->name, server_core,
                stream_index, server_index, ctl, ptr, ptr_len, sync_type);
    }
    app_mcpp_unlock(lock);

    return 0;
}

int32_t app_mcpp_broadcast_send_ctl(APP_MCPP_CONFIG_T *st,
                        int32_t ctl,
                        void *ptr,
                        uint16_t ptr_len,
                        APP_MCPP_SYNC_TYPE_T sync_type)
{
    if (check_st_config(st) != 0) {
        MCPP_LOG_I("%s st config is error", __func__);
        return -1;
    }

    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);

    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    for (int stream_index = 0; stream_index < APP_MCPP_STREAM_INDEX_MAX; stream_index++) {
        APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
        if (stream_cfg->stream_enable == false || struct_cfg->stream_opened[stream_index] == false) {
            continue;
        }
        for (int server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
            if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
                break;
            }
            if ((sync_type == APP_MCPP_ASYNC) && (struct_cfg->ctl_async_handler[stream_index][server_index] == NULL)) {
                MCPP_LOG_I("%s: WARNING, ctrl async handler is NULL, %d, %d", __func__,
                    stream_index, server_index);
                continue;
            }
            if (stream_cfg->server_core[server_index] == g_mcpp_core) {
                mcpp_srv_stream_ctl(struct_cfg->name, stream_cfg->server_core[server_index],
                        stream_index, server_index, ctl, ptr, ptr_len, sync_type);
            } else {
                mcpp_cli_stream_ctl(struct_cfg->name, stream_cfg->server_core[server_index],
                        stream_index, server_index, ctl, ptr, ptr_len, sync_type);
            }
        }
    }
    app_mcpp_unlock(lock);

    return 0;
}

int32_t app_mcpp_ctl_async_cb_register(APP_MCPP_CONFIG_T *st,
                        APP_MCPP_STREAM_INDEX_T stream_index,
                        APP_MCPP_SERVER_CORE_INDEX_T server_index,
                        app_mcpp_ctl_async_handler_t handler)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);
    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);

    if (struct_cfg->stream[stream_index].stream_enable == false) {
        MCPP_LOG_I("%s: stream is disable %d, %d", __func__, stream_index, server_index);
        app_mcpp_unlock(lock);
        return -1;
    }

    if (struct_cfg->ctl_async_handler[stream_index][server_index] != NULL) {
        MCPP_LOG_I("%s: WARNING, ctrl async handler always register %d, %d",
            __func__, stream_index, server_index);
    }

    struct_cfg->ctl_async_handler[stream_index][server_index] = handler;
    app_mcpp_unlock(lock);

    return 0;
}

int32_t app_mcpp_ctl_async_cb_register_all(APP_MCPP_CONFIG_T *st, app_mcpp_ctl_async_handler_t handler)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);
    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);

    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    for (int stream_index = 0; stream_index < APP_MCPP_STREAM_INDEX_MAX; stream_index++) {
        APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
        if (stream_cfg->stream_enable == false) {
            continue;
        }
        for (int server_index = 0; server_index < APP_MCPP_SERVER_CORE_INDEX_MAX; server_index++) {
            if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_NULL) {
                break;
            }
            if (struct_cfg->ctl_async_handler[stream_index][server_index] != NULL) {
                MCPP_LOG_I("%s: WARNING, ctrl async handler always register %d, %d",
                    __func__, stream_index, server_index);
            }

            struct_cfg->ctl_async_handler[stream_index][server_index] = handler;
        }
    }
    app_mcpp_unlock(lock);

    return 0;
}

int32_t app_mcpp_return_result_cb_register(APP_MCPP_CONFIG_T *st,
                        APP_MCPP_STREAM_INDEX_T stream_index,
                        APP_MCPP_SERVER_CORE_INDEX_T server_index,
                        app_mcpp_result_async_handler_t handler)
{
    ASSERT(check_st_config(st) == 0, "%s st config is error", __func__);
    uint16_t lock = ((_MCPP_CFG_T *)st)->lock_index;
    app_mcpp_lock(lock);
    _MCPP_CFG_T *mcpp_cfg = (_MCPP_CFG_T *)st;
    _MCPP_STRUCT_CONFIG_T *struct_cfg = use_mcpp_cfg_get_struct_cfg(mcpp_cfg);

    if (struct_cfg->stream[stream_index].stream_enable == false) {
        MCPP_LOG_I("%s: stream is disable %d, %d", __func__, stream_index, server_index);
        app_mcpp_unlock(lock);
        return -1;
    }

    if (struct_cfg->result_handler[stream_index][server_index] != NULL) {
        MCPP_LOG_I("%s: WARNING, result handler always register %d, %d",
            __func__, stream_index, server_index);
    }

    struct_cfg->result_handler[stream_index][server_index] = handler;
    app_mcpp_unlock(lock);

    return 0;
}
#endif
