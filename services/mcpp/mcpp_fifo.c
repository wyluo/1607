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
#include <stdint.h>
#include "hal_timer.h"
#include "heap_api.h"
#include "mcpp_fifo.h"

#define FIFO_HEAP_HEADER_SIZE     (100)

#ifdef MCPP_FIFO_USE_KFIFO
static int32_t _nextpow2(int32_t N)
{
    int32_t i = 1;
    while (1) {
        i <<= 1;
        if (i >= N)
            return i;
    }
}
#endif

#ifdef MCPP_FIFO_USE_KFIFO
const MCPP_DATA_LOC MCPP_FIFO_HANDLER kfifo_handler = {
    .fifo_init = kfifo_init,
    .fifo_put = kfifo_put,
    .fifo_get = kfifo_get,
    .fifo_len = kfifo_len,
    .fifo_peek_to_buf = kfifo_peek_to_buf,
    .fifo_get_free_space = kfifo_get_free_space,
};
const MCPP_FIFO_HANDLER *g_fifo_handler = &kfifo_handler;
#else
const MCPP_DATA_LOC MCPP_FIFO_HANDLER mfifo_handler = {
    .fifo_init = mfifo_init,
    .fifo_put = mfifo_put,
    .fifo_get = mfifo_get,
    .fifo_len = mfifo_len,
    .fifo_peek_to_buf = mfifo_peek_to_buf,
    .fifo_get_free_space = mfifo_get_free_space,
};
const MCPP_FIFO_HANDLER *g_fifo_handler = &mfifo_handler;
#endif

static uint32_t mcpp_fifo_gcd(uint32_t a, uint32_t b)
{
    while (b != 0) {
        uint32_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

uint32_t mcpp_pcm_fifo_delay_calculate(APP_MCPP_STREAM_PCM_INFO_T *pcm_info)
{
    uint32_t delay = 0;
    uint32_t frame_len = pcm_info->out.frame_len;
    uint32_t io_frame_len = pcm_info->out.io_frame_len;
    float proc_ratio = pcm_info->out.proc_ratio;

    if (frame_len == 0) {
        frame_len = io_frame_len;
    }

    if (proc_ratio <= 0.0f) {
        proc_ratio = MCPP_DEFAULT_PROC_RATIO;
    }

    if (frame_len == 0 || io_frame_len == 0) {
        delay = frame_len + io_frame_len;
    } else {
        uint32_t gcd = mcpp_fifo_gcd(frame_len, io_frame_len);
        uint32_t proc_len = (uint32_t)(proc_ratio * (float)frame_len + 0.999999f);
        uint32_t q = (proc_len + io_frame_len - 1) / io_frame_len;
        delay = frame_len + io_frame_len - gcd + (q - 1) * io_frame_len;
    }

    MCPP_LOG_I("[%s] frame_len=%d, io_frame_len=%d, proc_ratio(x100)=%d, delay=%d",
        __func__, frame_len, io_frame_len,
        (int)(proc_ratio * 100.0f + 0.5f), delay);

    return delay;
}

size_t mcpp_fifo_need_buffer_size(APP_MCPP_STREAM_PCM_INFO_T *pcm_info, uint32_t in_flag)
{
    size_t size = 0;
    size_t in_fifo_len = 0, out_fifo_len = 0;

    if (in_flag == 0) {
        in_fifo_len = pcm_info->in.channel_num * pcm_info->in.algo_frame_len * pcm_info->in.sample_bytes * pcm_info->in.fifo_frame_num;
#ifdef MCPP_FIFO_USE_KFIFO
        in_fifo_len = _nextpow2(in_fifo_len);
#endif
    }

    out_fifo_len = pcm_info->out.channel_num * pcm_info->out.frame_len * pcm_info->out.sample_bytes * pcm_info->out.fifo_frame_num;
#ifdef MCPP_FIFO_USE_KFIFO
    out_fifo_len = _nextpow2(out_fifo_len);
#endif
    size = in_fifo_len + out_fifo_len;
    size += (2 * sizeof(struct mcpp_fifo)) + FIFO_HEAP_HEADER_SIZE;
    MCPP_LOG_I("[%s] size=%d.", __func__, size);

    return size;
}

void mcpp_fifo_init(uint8_t **fifo_heap, uint8_t *buffer, uint32_t buf_size)
{
    memset(buffer, 0, buf_size);
    *fifo_heap = (uint8_t *)heap_register(buffer, buf_size);
    ASSERT(*fifo_heap != NULL, "[%s] heap register error!", __func__);
}

void mcpp_fifo_deinit(uint8_t *fifo_heap)
{
    heap_handle_t med_heap = (heap_handle_t)fifo_heap;
    multi_heap_info_t info;
    heap_get_info(med_heap, &info);
    size_t total = info.total_bytes;
    size_t used = info.total_allocated_bytes;
    size_t max_used = info.total_bytes - info.minimum_free_bytes;
    MCPP_LOG_I("[%s] total=%d, used=%d, max_used=%d.", __func__, total, used, max_used);
    med_heap = NULL;
}

uint8_t *mcpp_fifo_malloc(uint8_t *fifo_heap, struct mcpp_fifo **fifo, uint32_t fifo_len)
{
#ifdef MCPP_FIFO_USE_KFIFO
    fifo_len = _nextpow2(fifo_len);
#endif
    heap_handle_t med_heap = (heap_handle_t)fifo_heap;
    *fifo = heap_malloc(med_heap, sizeof(struct mcpp_fifo));
    uint8_t *fifo_mem = heap_malloc(med_heap, fifo_len);
    MCPP_LOG_D("%s: %p, %p, %d", __func__, *fifo, fifo_mem, fifo_len);
    g_fifo_handler->fifo_init(*fifo, fifo_mem, fifo_len);

    return fifo_mem;
}

void mcpp_fifo_free(uint8_t *fifo_heap, struct mcpp_fifo *fifo, uint8_t *fifo_mem)
{
    heap_handle_t med_heap = (heap_handle_t)fifo_heap;
    MCPP_LOG_D("%s: %p, %p", __func__, fifo, fifo_mem);
    heap_free(med_heap, fifo_mem);
    heap_free(med_heap, fifo);
}
