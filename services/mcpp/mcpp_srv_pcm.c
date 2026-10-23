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
#include "app_utils.h"
#include "mcpp_srv_pcm.h"
#include "mcpp_fifo.h"
#include "mcpp_common.h"
#include "mcpp_srv_heap.h"
#include "app_mcpp_comm.h"

#ifndef MCPP_CMD_SIMPLE_COMPILATION
#include "mcpp_cmd.h"
#endif

#ifdef APP_MCPP_BTH_CP
#include "cp_accel.h"
extern void mcpp_srv_cp_store_detection_result(MCPP_SERVER_MAILBOX_MSG_T *msg);
#endif

#ifdef RTOS
extern void mcpp_srv_lock(void);
extern void mcpp_srv_unlock(void);
#else
static inline void mcpp_srv_lock(void) { }
static inline void mcpp_srv_unlock(void) { }
#endif

static void pcm_process_pre_init(const char *name)
{
    MCPP_LOG_D("[%s]", __func__);
    hal_bus_wake_lock(MCPP_SERVER_BUS_WAKE_USER);
    mcpp_srv_heap_init(name);
}

static void pcm_process_post_deinit(void)
{
    MCPP_LOG_D("[%s]", __func__);
    mcpp_srv_heap_deinit();
    hal_bus_wake_unlock(MCPP_SERVER_BUS_WAKE_USER);
}

void mcpp_srv_pcm_heap_init(const MCPP_SRV_PCM_CTX_T *ctx, const char *name)
{
    uint32_t *register_number = ctx->get_register_number_ptr();
    mcpp_srv_lock();
    if (*register_number == 0) {
        pcm_process_pre_init(name);
    }
    *register_number += 1;
    mcpp_srv_unlock();
}

void mcpp_srv_pcm_heap_deinit(const MCPP_SRV_PCM_CTX_T *ctx)
{
    uint32_t *register_number = ctx->get_register_number_ptr();
    mcpp_srv_lock();
    *register_number -= 1;
    if (*register_number == 0) {
        pcm_process_post_deinit();
    }
    mcpp_srv_unlock();
}

void mcpp_srv_pcm_process_init(const MCPP_SRV_PCM_CTX_T *ctx,
                               const char *name,
                               APP_MCPP_STREAM_INDEX_T stream_index,
                               APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_D("[%s]", __func__);
    _MCPP_SRV_CFG_T *srv_cfg = ctx->use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &stream_cfg->pcm_info[server_index];

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_MCPP, APP_SYSFREQ_104M);
#endif

    mcpp_srv_pcm_heap_init(ctx, srv_cfg->name);

    MCPP_LOG_I("[%s] %d, %d, priority:%d", __func__, stream_index, server_index, stream_cfg->priority[server_index]);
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

    const algo_process_stream_t *algo_ptr = ctx->use_algo_name_get_algo_process_cfg(pcm_info->algo_name);
    srv_cfg->algo_ptr[stream_index][server_index] = algo_ptr;
    algo_ptr->open(pcm_info);

    srv_cfg->server_stream_opened[stream_index] = true;
    srv_cfg->register_number += 1;

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_MCPP, APP_SYSFREQ_32K);
#endif
}

void mcpp_srv_pcm_process_deinit(const MCPP_SRV_PCM_CTX_T *ctx,
                                 const char *name,
                                 APP_MCPP_STREAM_INDEX_T stream_index,
                                 APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_D("[%s], name:%s", __func__, name);
    _MCPP_SRV_CFG_T *srv_cfg = ctx->use_name_find_srv_cfg(name);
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

    mcpp_srv_pcm_heap_deinit(ctx);

    if (srv_cfg->register_number == 0) {
        _MCPP_STRUCT_CONFIG_T *saved_struct_cfg = srv_cfg->struct_cfg;
        memset(srv_cfg, 0, sizeof(_MCPP_SRV_CFG_T));
        srv_cfg->struct_cfg = saved_struct_cfg;
    }

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_MCPP, APP_SYSFREQ_32K);
#endif
}

MCPP_TEXT_LOC
bool mcpp_srv_pcm_fifo_is_ready(_MCPP_STRUCT_CONFIG_T *struct_cfg, uint32_t stream_index, uint32_t server_index)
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

MCPP_TEXT_LOC
void mcpp_srv_interlaved_pcm(APP_MCPP_STREAM_PCM_INFO_T *pcm_info, uint8_t *in, uint8_t *out, uint32_t ch_num, bool mode)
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

MCPP_TEXT_LOC
void mcpp_srv_deinterlaved_pcm(APP_MCPP_STREAM_PCM_INFO_T *pcm_info, uint8_t *in, uint8_t *out, uint32_t ch_num, bool mode)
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

MCPP_TEXT_LOC
void mcpp_srv_add_pcm_delay(APP_MCPP_STREAM_PCM_INFO_T *pcm_info, mcpp_delay_ctx_t *delay_ctx, uint8_t *in)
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

MCPP_TEXT_LOC
static void mcpp_srv_forward_to_client(const MCPP_SRV_PCM_CTX_T *ctx, MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    const char *name = msg->name;
    _MCPP_SRV_CFG_T *srv_cfg = ctx->use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;

    APP_MCPP_STREAM_INDEX_T stream_index = msg->stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index = msg->server_index;

    if (msg->client_core == g_mcpp_core) {
        app_mcpp_result_async_handler_t handler = struct_cfg->result_handler[stream_index][server_index];
        if (handler) {
            handler(msg->ptr, msg->ptr_len);
        }
        return;
    }

#ifndef MCPP_CMD_SIMPLE_COMPILATION
    MCPP_RPC_T *rpc_cfg = (MCPP_RPC_T *)mcpp_srv_heap_calloc(sizeof(MCPP_RPC_T), 1, 0);
    mcpp_package_rpc_cmd(rpc_cfg, name, stream_index, server_index, msg->client_core, g_mcpp_core);

    uint8_t *result_ptr = (uint8_t *)mcpp_srv_heap_calloc(msg->ptr_len, 1, 0);
    memcpy(result_ptr, msg->ptr, msg->ptr_len);
    rpc_cfg->params[0] = (uint32_t)result_ptr;

    rpc_cfg->cmd = MCPP_RPC_CMD_RETURN_RESULT;
    rpc_cfg->params[1] = msg->ptr_len;
    mcpp_send_rsp_cmd((uint8_t *)rpc_cfg, sizeof(MCPP_RPC_T), msg->client_core);
    mcpp_srv_heap_free(rpc_cfg, 0);
    mcpp_srv_heap_free(result_ptr, 0);
#endif
}

MCPP_TEXT_LOC
void mcpp_srv_pcm_send_detection_result(const MCPP_SRV_PCM_CTX_T *ctx,
                                        MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    _MCPP_SRV_CFG_T *srv_cfg = ctx->use_name_find_srv_cfg(msg->name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
    APP_MCPP_CORE_T server_core = struct_cfg->stream[msg->stream_index].server_core[msg->server_index];

    if (server_core == APP_MCPP_CORE_CP) {
#ifdef APP_MCPP_BTH_CP
        mcpp_srv_cp_store_detection_result(msg);
        cp_accel_send_event_cp2mcu(CP_BUILD_ID(CP_TASK_MCPP, MCU_EVENT_HW_DETECTED));
#endif
        return;
    }

    mcpp_srv_forward_to_client(ctx, msg);
}

MCPP_TEXT_LOC
void mcpp_srv_pcm_forward_detection_result(const MCPP_SRV_PCM_CTX_T *ctx,
                                           MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    mcpp_srv_forward_to_client(ctx, msg);
}

MCPP_TEXT_LOC
void mcpp_srv_pcm_forward_ctl_to_client(const MCPP_SRV_PCM_CTX_T *ctx,
                                        MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    const char *name = msg->name;
    APP_MCPP_STREAM_INDEX_T stream_index = msg->stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index = msg->server_index;
    _MCPP_SRV_CFG_T *srv_cfg = ctx->use_name_find_srv_cfg(name);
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

MCPP_TEXT_LOC
void mcpp_srv_process_pcm(const MCPP_SRV_PCM_CTX_T *ctx, _MCPP_SRV_CFG_T *srv_cfg, uint32_t stream_index, uint32_t server_index)
{
    if (!mcpp_srv_pcm_fifo_is_ready(srv_cfg->struct_cfg, stream_index, server_index)) {
        return;
    }

    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    mcpp_fifo_ctx_t *fifo_ctx = &struct_cfg->fifo_ctx[stream_index][server_index];
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &stream_cfg->pcm_info[server_index];
    mcpp_delay_ctx_t *delay_ctx = &srv_cfg->delay_buffer[stream_index][server_index];

#ifdef MCPP_SERVER_THREAD_DEBUG
    int32_t *process_time_pre_ptr = ctx->get_process_time_pre_ptr();
    int32_t interval_time = hal_fast_sys_timer_get() - *process_time_pre_ptr;
    int32_t process_time_pre = *process_time_pre_ptr;
    *process_time_pre_ptr = hal_fast_sys_timer_get();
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
        mcpp_srv_add_pcm_delay(pcm_info, delay_ctx, process_pcm_buf);
        mcpp_srv_interlaved_pcm(pcm_info, process_pcm_buf, interlaved_pcm_buf, pcm_info->in.channel_num, 0);
    } else if (stream_cfg->in_data_mode[server_index] == DATA_PROCESS_MODE_DEINTERLEAVE) {
        mcpp_srv_deinterlaved_pcm(pcm_info, process_pcm_buf, interlaved_pcm_buf, pcm_info->in.channel_num, 0);
        mcpp_srv_add_pcm_delay(pcm_info, delay_ctx, interlaved_pcm_buf);
    } else if (stream_cfg->in_data_mode[server_index] == DATA_PROCESS_MODE_NONE) {
        memcpy(interlaved_pcm_buf, process_pcm_buf, in_data_len);
    }

    if (stream_cfg->out_data_mode[server_index] <= DATA_PROCESS_MODE_END) {
        srv_cfg->algo_ptr[stream_index][server_index]->process(interlaved_pcm_buf, process_pcm_buf, pcm_info->in.algo_frame_len);

        if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_INTERLEAVE) {
            mcpp_srv_interlaved_pcm(pcm_info, process_pcm_buf, interlaved_pcm_buf, pcm_info->out.channel_num, 1);
        } else if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_DEINTERLEAVE) {
            mcpp_srv_deinterlaved_pcm(pcm_info, process_pcm_buf, interlaved_pcm_buf, pcm_info->out.channel_num, 1);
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
                quick_cmd.head = (void *)MCPP_ADDR_CPU_TO_DEV((uint32_t)ctx->get_quick_cmd_head());
                quick_cmd.cmd_data_len = result_len;
                g_fifo_handler->fifo_put(fifo_ctx->out_fifo, (uint8_t *)(&quick_cmd), sizeof(MCPP_QUICK_CMD_HEAD));
                g_fifo_handler->fifo_put(fifo_ctx->out_fifo, result_ptr, result_len);
            } else {
                MCPP_SERVER_MAILBOX_MSG_T msg = {0};
                msg.name = struct_cfg->name;
                msg.stream_index = stream_index;
                msg.server_index = server_index;
                msg.client_core = struct_cfg->client_core;
                msg.ptr = result_ptr;
                msg.ptr_len = result_len;
                mcpp_srv_pcm_send_detection_result(ctx, &msg);
            }
        }
    }

#ifdef MCPP_SERVER_THREAD_DEBUG
    int32_t process_time_post = hal_fast_sys_timer_get();
    MCPP_LOG_I("%s, interval time:%d, process time:%d", __func__,
        FAST_TICKS_TO_US(interval_time), FAST_TICKS_TO_US(process_time_post - process_time_pre));
#endif
}
