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

#ifdef APP_MCPP_BTH_CP
#include "cp_accel.h"
#endif

extern const algo_descriptor_t __mcpp_algo_descriptor_table_start[];
extern const algo_descriptor_t __mcpp_algo_descriptor_table_end[];

static MCPP_CP_BSS_LOC _MCPP_SRV_CFG_T g_mcpp_srv_cfg[MCPP_COPROCESSOR_MAX_USER_NUMBER] = {0};
static uint32_t g_server_register_number = 0;

static MCPP_CP_DATA_LOC char *g_quick_cmd_head = "QUICK_CMD";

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

static void pcm_process_init(const char *name,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_D("[%s]", __func__);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;
    APP_MCPP_STREAM_CONFIG_T *stream_cfg = &struct_cfg->stream[stream_index];
    APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &stream_cfg->pcm_info[server_index];

    if (g_server_register_number == 0){
        mcpp_srv_heap_init(srv_cfg->name);
    }
    g_server_register_number += 1;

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
}

static void pcm_process_deinit(const char *name,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_D("[%s]", __func__);
    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;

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

    if (srv_cfg->register_number == 0) {
        _MCPP_STRUCT_CONFIG_T *saved_struct_cfg = srv_cfg->struct_cfg;
        memset(srv_cfg, 0, sizeof(_MCPP_SRV_CFG_T));
        srv_cfg->struct_cfg = saved_struct_cfg;
    }

    g_server_register_number -= 1;
    if (g_server_register_number == 0) {
        mcpp_srv_heap_deinit();
    }
}

MCPP_CP_TEXT_LOC
static void pcm_process_send_detection_result(MCPP_SERVER_MAILBOX_MSG_T *msg)
{
    const char *name = msg->name;
    APP_MCPP_STREAM_INDEX_T stream_index = msg->stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index = msg->server_index;

    MCPP_LOG_I("%s, name:%s, stream_index:%d, server_index:%d",
        __func__, name, stream_index, server_index);

    _MCPP_SRV_CFG_T *srv_cfg = use_name_find_srv_cfg(name);
    _MCPP_STRUCT_CONFIG_T *struct_cfg = srv_cfg->struct_cfg;

    app_mcpp_result_async_handler_t handler = struct_cfg->result_handler[stream_index][server_index];
    handler(msg->ptr, msg->ptr_len);
    return;
}

MCPP_CP_TEXT_LOC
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

MCPP_CP_TEXT_LOC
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

MCPP_CP_TEXT_LOC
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

MCPP_CP_TEXT_LOC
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

MCPP_CP_TEXT_LOC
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

    uint32_t in_data_len = pcm_info->in.channel_num * pcm_info->in.algo_frame_len * pcm_info->in.sample_bytes;
    uint32_t out_data_len = pcm_info->out.channel_num * pcm_info->out.frame_len * pcm_info->out.sample_bytes;

    uint8_t *process_pcm_buf = srv_cfg->process_pcm_buf[stream_index][server_index];
    uint8_t *interlaved_pcm_buf = srv_cfg->interlaved_pcm_buf[stream_index][server_index];

    g_fifo_handler->fifo_get(fifo_ctx->in_fifo, process_pcm_buf, in_data_len);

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

        g_fifo_handler->fifo_put(fifo_ctx->out_fifo, interlaved_pcm_buf, out_data_len);
    } else {
        uint8_t *result_ptr = NULL;
        uint32_t result_len = 0;
        srv_cfg->algo_ptr[stream_index][server_index]->detection(interlaved_pcm_buf, pcm_info->in.algo_frame_len, &result_ptr, &result_len);

        if (result_ptr != NULL) {
            if (stream_cfg->out_data_mode[server_index] == DATA_PROCESS_MODE_QUICK_CMD) {
                MCPP_QUICK_CMD_HEAD quick_cmd = {0};
                quick_cmd.head = ADDR_CPU_TO_DEV(g_quick_cmd_head);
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
}

MCPP_CP_TEXT_LOC
static bool mcpp_srv_process_is_ready(void)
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
                    if (pcm_fifo_is_ready(struct_cfg, stream_index, server_index)) {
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
                    _mcpp_srv_process(&g_mcpp_srv_cfg[index], stream_index, server_index);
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

    pcm_process_init(name, stream_index, server_index);

    return 0;
}

int32_t mcpp_srv_cp_stream_close(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_I("%s name:%s, stream_index:%d, server_index:%d", __func__, name, stream_index, server_index);
    pcm_process_deinit(name, stream_index, server_index);
    return 0;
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
    return 0;
}

int32_t mcpp_srv_cp_stream_ctl(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type)
{
    return 0;
}

#ifdef APP_MCPP_BTH_CP
const struct cp_task_desc task_desc_mcpp = {CP_ACCEL_STATE_CLOSED, mcpp_server_coprocessor_main, NULL, NULL, NULL};
#endif
