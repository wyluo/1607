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
#include "string.h"
#include "mcpp_server_cp.h"
#include "mcpp_fifo.h"
#include "mcpp_common.h"
#include "mcpp_srv_heap.h"
#include "mcpp_srv_pcm.h"

#ifdef APP_MCPP_BTH_CP
#include "cp_accel.h"

/* Fixed-size staging buffers in the CP BSS section for cp_accel events. This
 * CP-only hop does not go through mcx, so it keeps a compile-time bound of its
 * own, independent of the variable-length mcx RPC data path. */
#define MCPP_CP_STAGING_BUF_MAX_LEN       (400)
#define MCPP_CP_DETECTION_RESULT_MAX_LEN  MCPP_CP_STAGING_BUF_MAX_LEN
#define MCPP_CP_CTL_TO_CLIENT_MAX_LEN     MCPP_CP_STAGING_BUF_MAX_LEN
#define MCPP_CP_WAIT_IDLE_TIMEOUT_MS      (3000)

static MCPP_CP_BSS_LOC struct {
    bool valid;
    const char *name;
    APP_MCPP_CORE_T client_core;
    APP_MCPP_STREAM_INDEX_T stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index;
    uint16_t result_len;
    uint8_t result_buf[MCPP_CP_DETECTION_RESULT_MAX_LEN];
} g_cp_detection_result;

static MCPP_CP_BSS_LOC struct {
    bool valid;
    const char *name;
    APP_MCPP_CORE_T client_core;
    APP_MCPP_STREAM_INDEX_T stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index;
    int32_t ctl;
    uint16_t ptr_len;
    uint8_t ptr_buf[MCPP_CP_CTL_TO_CLIENT_MAX_LEN];
} g_cp_ctl_to_client;

static MCPP_CP_BSS_LOC volatile bool g_cp_algo_running = false;
static MCPP_CP_BSS_LOC volatile bool g_cp_algo_pause = false;
#endif

extern const algo_descriptor_t __mcpp_algo_descriptor_table_start[];
extern const algo_descriptor_t __mcpp_algo_descriptor_table_end[];

static _MCPP_SRV_CFG_T *use_name_find_srv_cfg(const char *name);
static const algo_process_stream_t *use_algo_name_get_algo_process_cfg(const char *algo_name);
static void _send_event_mcu2cp(APP_MCPP_CORE_T core);
extern void mcpp_srv_register_send_ctl_to_client_hook(bool (*hook)(const char *algo_name, int32_t ctl, void *ptr, uint16_t ptr_len));
bool mcpp_srv_cp_send_ctl_to_client(const char *algo_name, int32_t ctl, void *ptr, uint16_t ptr_len);

static MCPP_CP_BSS_LOC _MCPP_SRV_CFG_T g_mcpp_srv_cfg[MCPP_COPROCESSOR_MAX_USER_NUMBER] = {0};
static MCPP_CP_BSS_LOC uint32_t g_server_register_number = 0;

static MCPP_CP_DATA_LOC char *g_quick_cmd_head = "QUICK_CMD";

static uint32_t *mcpp_srv_cp_get_register_number_ptr(void) { return &g_server_register_number; }
static _MCPP_SRV_CFG_T *mcpp_srv_cp_use_name_find_srv_cfg(const char *name) { return use_name_find_srv_cfg(name); }
static const algo_process_stream_t *mcpp_srv_cp_use_algo_name_get_algo_process_cfg(const char *algo_name) {
    return use_algo_name_get_algo_process_cfg(algo_name);
}
static const char *mcpp_srv_cp_get_quick_cmd_head(void) { return g_quick_cmd_head; }

#ifdef MCPP_SERVER_THREAD_DEBUG
static int32_t *mcpp_srv_cp_get_process_time_pre_ptr(void)
{
    static int32_t s_process_time_pre = 0;
    return &s_process_time_pre;
}
#endif

static const MCPP_SRV_PCM_CTX_T g_mcpp_srv_cp_pcm_ctx = {
    .get_register_number_ptr = mcpp_srv_cp_get_register_number_ptr,
    .use_name_find_srv_cfg = mcpp_srv_cp_use_name_find_srv_cfg,
    .use_algo_name_get_algo_process_cfg = mcpp_srv_cp_use_algo_name_get_algo_process_cfg,
    .get_quick_cmd_head = mcpp_srv_cp_get_quick_cmd_head,
#ifdef MCPP_SERVER_THREAD_DEBUG
    .get_process_time_pre_ptr = mcpp_srv_cp_get_process_time_pre_ptr,
#endif
};

static _MCPP_SRV_CFG_T *get_empty_srv_cfg(void)
{
    for (int i = 0; i < MCPP_COPROCESSOR_MAX_USER_NUMBER; i++) {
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
    for (int i = 0; i < MCPP_COPROCESSOR_MAX_USER_NUMBER; i++) {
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

MCPP_CP_TEXT_LOC
static _MCPP_SRV_CFG_T *use_algo_name_get_srv_cfg(const char *algo_name, int32_t *stream_index, int32_t *server_index)
{
    for (int i = 0; i < MCPP_COPROCESSOR_MAX_USER_NUMBER; i++) {
        if (g_mcpp_srv_cfg[i].name != NULL) {
            _MCPP_SRV_CFG_T *srv_cfg = &g_mcpp_srv_cfg[i];
            _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
            for (int j = 0; j < APP_MCPP_STREAM_INDEX_MAX; j++) {
                if (struct_cfg->stream[j].stream_enable && srv_cfg->server_stream_opened[j]) {
                    for (int k = 0; k < APP_MCPP_SERVER_CORE_INDEX_MAX; k++) {
                        if ((struct_cfg->stream[j].server_core[k] == APP_MCPP_CORE_CP) &&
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

    return NULL;
}

static int32_t mcpp_srv_cp_handle_stream_open(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_get_srv_cfg(name);
    ASSERT(srv_cfg != NULL, "%s: please increase MCPP_COPROCESSOR_MAX_USER_NUMBER", __func__);
    if (srv_cfg->name == NULL) {
        srv_cfg->name = name;
        srv_cfg->struct_cfg = (_MCPP_STRUCT_CONFIG_T *)info;
    } else {
        ASSERT(srv_cfg->struct_cfg == (_MCPP_STRUCT_CONFIG_T *)info,
                "%s error: struct address is different!", __func__);
    }

    mcpp_srv_pcm_process_init(&g_mcpp_srv_cp_pcm_ctx, name, stream_index, server_index);

    return 0;
}

static int32_t mcpp_srv_cp_handle_stream_close(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    mcpp_srv_pcm_process_deinit(&g_mcpp_srv_cp_pcm_ctx, name, stream_index, server_index);
    return 0;
}

static int32_t mcpp_srv_cp_handle_stream_set_cfg(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    _MCPP_SRV_CFG_T *srv_cfg = g_mcpp_srv_cp_pcm_ctx.use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s name:%s, srv_cfg is NULL", __func__, name);
        return 0;
    }

    const algo_process_stream_t *algo_ptr = srv_cfg->algo_ptr[stream_index][server_index];
    algo_ptr->set_cfg(info, info_len);

    return 0;
}

static int32_t mcpp_srv_cp_handle_stream_ctl(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type)
{
    _MCPP_SRV_CFG_T *srv_cfg = g_mcpp_srv_cp_pcm_ctx.use_name_find_srv_cfg(name);
    if (srv_cfg == NULL) {
        MCPP_LOG_I("%s name:%s, srv_cfg is NULL", __func__, name);
        return 0;
    }

    const algo_process_stream_t *algo_ptr = srv_cfg->algo_ptr[stream_index][server_index];
    algo_ptr->ctl(ctl, ptr, ptr_len);

    return 0;
}

#ifdef APP_MCPP_BTH_CP
static void mcpp_srv_cp_wait_process_idle(APP_MCPP_CORE_T core)
{
    uint32_t wait_cnt = 0;
    g_cp_algo_pause = true;
    _send_event_mcu2cp(core);
    while (g_cp_algo_running) {
        hal_sys_timer_delay(MS_TO_TICKS(1));
        if (wait_cnt++ > MCPP_CP_WAIT_IDLE_TIMEOUT_MS) {
            ASSERT(0, "%s timeout", __func__);
        }
    }
}

static void mcpp_srv_cp_resume_process(APP_MCPP_CORE_T core)
{
    g_cp_algo_pause = false;
    _send_event_mcu2cp(core);
}

#endif

MCPP_CP_TEXT_LOC
static bool mcpp_srv_process_is_ready(void)
{
#ifdef APP_MCPP_BTH_CP
    if (g_cp_algo_pause) {
        return false;
    }
#endif

    for (int index = 0; index < MCPP_COPROCESSOR_MAX_USER_NUMBER; index++) {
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
                if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_CP) {
                    if (mcpp_srv_pcm_fifo_is_ready(struct_cfg, stream_index, server_index)) {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

MCPP_CP_TEXT_LOC
static void mcpp_srv_process(void)
{
    for (int index = 0; index < MCPP_COPROCESSOR_MAX_USER_NUMBER; index++) {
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
                if (stream_cfg->server_core[server_index] == APP_MCPP_CORE_CP) {
#ifdef APP_MCPP_BTH_CP
                    if (g_cp_algo_pause) {
                        return;
                    }
                    g_cp_algo_running = true;
#endif
                    mcpp_srv_process_pcm(&g_mcpp_srv_cp_pcm_ctx, &g_mcpp_srv_cfg[index], stream_index, server_index);
#ifdef APP_MCPP_BTH_CP
                    g_cp_algo_running = false;
#endif
                }
            }
        }
    }
}

MCPP_CP_TEXT_LOC
static POSSIBLY_UNUSED unsigned int mcpp_server_coprocessor_main(uint8_t event)
{
    while (mcpp_srv_process_is_ready()) {
        mcpp_srv_process();
    }

    return 0;
}

static void _send_event_mcu2cp(APP_MCPP_CORE_T core)
{
#ifdef APP_MCPP_BTH_CP
    if (core == APP_MCPP_CORE_CP) {
        cp_accel_send_event_mcu2cp(CP_BUILD_ID(CP_TASK_MCPP, CP_EVENT_MCPP_PROCESSING));
    } else
#endif
    {
        MCPP_LOG_I("%s warning, core %d is error", __func__, core);
    }
}

int32_t mcpp_srv_cp_stream_open(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
#ifdef APP_MCPP_BTH_CP
    int32_t ret;
    mcpp_srv_register_send_ctl_to_client_hook(mcpp_srv_cp_send_ctl_to_client);
    mcpp_srv_cp_wait_process_idle(core);
    ret = mcpp_srv_cp_handle_stream_open(name, core, stream_index, server_index, info, info_len);
    mcpp_srv_cp_resume_process(core);
    return ret;
#else
    return -1;
#endif
}

int32_t mcpp_srv_cp_stream_close(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
#ifdef APP_MCPP_BTH_CP
    int32_t ret;
    mcpp_srv_cp_wait_process_idle(core);
    ret = mcpp_srv_cp_handle_stream_close(name, core, stream_index, server_index);
    mcpp_srv_cp_resume_process(core);
    return ret;
#else
    return -1;
#endif
}

int32_t mcpp_srv_cp_stream_process(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    _send_event_mcu2cp(core);
    return 0;
}

int32_t mcpp_srv_cp_stream_set_cfg(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
#ifdef APP_MCPP_BTH_CP
    int32_t ret;
    mcpp_srv_cp_wait_process_idle(core);
    ret = mcpp_srv_cp_handle_stream_set_cfg(name, core, stream_index, server_index, info, info_len);
    mcpp_srv_cp_resume_process(core);
    return ret;
#else
    return -1;
#endif
}

int32_t mcpp_srv_cp_stream_ctl(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type)
{
#ifdef APP_MCPP_BTH_CP
    int32_t ret;
    mcpp_srv_cp_wait_process_idle(core);
    ret = mcpp_srv_cp_handle_stream_ctl(name, core, stream_index, server_index, ctl, ptr, ptr_len, sync_type);
    mcpp_srv_cp_resume_process(core);
    return ret;
#else
    return -1;
#endif
}

#ifdef APP_MCPP_BTH_CP
MCPP_CP_TEXT_LOC
bool mcpp_srv_cp_send_ctl_to_client(const char *algo_name, int32_t ctl, void *ptr, uint16_t ptr_len)
{
    int32_t stream_index = 0;
    int32_t server_index = 0;
    _MCPP_SRV_CFG_T *srv_cfg = use_algo_name_get_srv_cfg(algo_name, &stream_index, &server_index);
    if (srv_cfg == NULL) {
        return false;
    }

    if (!g_cp_algo_running && !g_cp_algo_pause) {
        return false;
    }

    if (g_cp_algo_running) {
        g_cp_ctl_to_client.valid = false;
        g_cp_ctl_to_client.name = srv_cfg->name;
        g_cp_ctl_to_client.client_core = srv_cfg->struct_cfg->client_core;
        g_cp_ctl_to_client.stream_index = stream_index;
        g_cp_ctl_to_client.server_index = server_index;
        g_cp_ctl_to_client.ctl = ctl;
        g_cp_ctl_to_client.ptr_len = ptr_len;
        if (ptr_len <= MCPP_CP_CTL_TO_CLIENT_MAX_LEN) {
            memcpy(g_cp_ctl_to_client.ptr_buf, ptr, ptr_len);
        } else {
            MCPP_LOG_I("%s: ctl too large (%d > %d), dropped",
                __func__, ptr_len, MCPP_CP_CTL_TO_CLIENT_MAX_LEN);
            g_cp_ctl_to_client.ptr_len = 0;
        }
        g_cp_ctl_to_client.valid = true;
        cp_accel_send_event_cp2mcu(CP_BUILD_ID(CP_TASK_MCPP, MCU_EVENT_HW_DETECTED));
        return true;
    }

    APP_MCPP_ALGO_CTL_T algo_ctl = {
        .ctl = ctl,
        .ptr_len = ptr_len,
        .sync_type = APP_MCPP_NOTIFY,
        .ptr = ptr,
    };
    MCPP_SERVER_MAILBOX_MSG_T msg = {
        .name = srv_cfg->name,
        .client_core = srv_cfg->struct_cfg->client_core,
        .stream_index = stream_index,
        .server_index = server_index,
        .ptr = (uint8_t *)&algo_ctl,
        .ptr_len = sizeof(APP_MCPP_ALGO_CTL_T),
        .response_ctx = NULL,
    };
    mcpp_srv_pcm_forward_ctl_to_client(&g_mcpp_srv_cp_pcm_ctx, &msg);

    return true;
}

void mcpp_srv_cp_store_detection_result(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    g_cp_detection_result.valid = false;
    g_cp_detection_result.name = msg->name;
    g_cp_detection_result.client_core = msg->client_core;
    g_cp_detection_result.stream_index = msg->stream_index;
    g_cp_detection_result.server_index = msg->server_index;
    g_cp_detection_result.result_len = msg->ptr_len;
    if (msg->ptr_len <= MCPP_CP_DETECTION_RESULT_MAX_LEN) {
        memcpy(g_cp_detection_result.result_buf, msg->ptr, msg->ptr_len);
    } else {
        MCPP_LOG_I("%s: result too large (%d > %d), dropped",
            __func__, msg->ptr_len, MCPP_CP_DETECTION_RESULT_MAX_LEN);
        g_cp_detection_result.result_len = 0;
    }
    g_cp_detection_result.valid = true;
}

static unsigned int mcpp_mcu_evt_hdlr(uint8_t event)
{
    if (CP_EVENT_GET((uint8_t)event) != MCU_EVENT_HW_DETECTED) {
        return 0;
    }

    if (g_cp_detection_result.valid) {
        MCPP_SERVER_MAILBOX_MSG_T msg = {0};
        msg.name = g_cp_detection_result.name;
        msg.client_core = g_cp_detection_result.client_core;
        msg.stream_index = g_cp_detection_result.stream_index;
        msg.server_index = g_cp_detection_result.server_index;
        msg.ptr = g_cp_detection_result.result_buf;
        msg.ptr_len = g_cp_detection_result.result_len;
        g_cp_detection_result.valid = false;

        mcpp_srv_pcm_forward_detection_result(&g_mcpp_srv_cp_pcm_ctx, &msg);
    }

    if (g_cp_ctl_to_client.valid) {
        APP_MCPP_ALGO_CTL_T algo_ctl = {
            .ctl = g_cp_ctl_to_client.ctl,
            .ptr_len = g_cp_ctl_to_client.ptr_len,
            .sync_type = APP_MCPP_NOTIFY,
            .ptr = g_cp_ctl_to_client.ptr_buf,
        };
        MCPP_SERVER_MAILBOX_MSG_T msg = {0};
        msg.name = g_cp_ctl_to_client.name;
        msg.client_core = g_cp_ctl_to_client.client_core;
        msg.stream_index = g_cp_ctl_to_client.stream_index;
        msg.server_index = g_cp_ctl_to_client.server_index;
        msg.ptr = (uint8_t *)&algo_ctl;
        msg.ptr_len = sizeof(APP_MCPP_ALGO_CTL_T);
        g_cp_ctl_to_client.valid = false;

        mcpp_srv_pcm_forward_ctl_to_client(&g_mcpp_srv_cp_pcm_ctx, &msg);
    }

    return 0;
}

const struct cp_task_desc task_desc_mcpp = {
    CP_ACCEL_STATE_CLOSED,
    mcpp_server_coprocessor_main,
    NULL,
    mcpp_mcu_evt_hdlr,
    NULL
};
#endif
