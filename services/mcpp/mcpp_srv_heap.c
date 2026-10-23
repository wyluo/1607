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
#ifdef APP_MCPP_SRV
#include "string.h"
#include "mcpp_common.h"
#include "mcpp_srv_heap.h"
#include "heap_api.h"

extern uint32_t get_mcpp_algo_heap_buffer_size(const char *name);

static uint8_t *pcm_process_heap_buf = NULL;
static heap_handle_t g_mcpp_heap = NULL;
static uint32_t g_mcpp_heap_init_cnt = 0;
static bool g_mcpp_heap_reuse = false;

#ifdef PCM_PROCESS_HEAP_USE_STATIC_BUFF
#define PCM_PROCESS_STATIC_HEAP_BUF_SIZE     (50 * 1024)
__attribute__((aligned(8))) MCPP_SRV_HEAP_LOC
static uint8_t pcm_process_heap_buf_impl[PCM_PROCESS_STATIC_HEAP_BUF_SIZE] = {0};
#elif defined(PCM_PROCESS_HEAP_USE_EXTERNAL_BUFF)
extern uint8_t *get_mcpp_algo_external_heap_buffer(const char *name, uint32_t *buf_size);
#else
#ifdef MCPP_DSP_CORE
static void off_bth_syspool_mcpp_callback(void)
{
    pcm_process_heap_buf = NULL;
}
#endif
#endif

static void *mcpp_heap_malloc(size_t size)
{
    if (size == 0) {
        return NULL;
    }

    void *ptr = NULL;
    ptr = heap_malloc(g_mcpp_heap, size);
    ASSERT(ptr != NULL, "[%s] no memory: size=%u, free:%u", __func__, size, heap_free_size(g_mcpp_heap));

    return ptr;
}

static void *mcpp_heap_calloc(size_t nmemb, size_t size)
{
    if (size == 0) {
        return NULL;
    }

    void *ptr = mcpp_heap_malloc(nmemb * size);

    if (ptr) {
        memset(ptr, 0 , nmemb * size);
    }

    return ptr;
}

static POSSIBLY_UNUSED void *mcpp_heap_calloc_align(size_t nmemb, size_t size, size_t align)
{
    if (size == 0) {
        return NULL;
    }

    ASSERT((align & (align - 1)) == 0, "align malloc args wrong");

    void *ptr = NULL;
    size_t malloc_size = ((nmemb * size) + (align - 1)) & ~(align - 1);
    ptr = heap_malloc_align(g_mcpp_heap, malloc_size, align);
    ASSERT(ptr != NULL, "[%s] no memory: size=%u, free:%u", __func__, malloc_size, heap_free_size(g_mcpp_heap));

    /* Do not memset ptr to zero in this place.
    if (ptr) {
        memset(ptr, 0 , malloc_size);
    }
    */

    MCPP_SRV_CROSS_HEAP_POST_FUNC(ptr, malloc_size);

    return ptr;
}

static void mcpp_heap_free(void *p)
{
    if (p) {
        heap_free(g_mcpp_heap, p);
        p = NULL;
    }
}

static POSSIBLY_UNUSED void mcpp_heap_free_align(void *p)
{
    if (p) {
        heap_free_align(g_mcpp_heap, p);
        p = NULL;
    }
}

static void *mcpp_corsscore_calloc(size_t nmemb, size_t size)
{
    if (size == 0) {
        return NULL;
    }

#ifdef FIFO_USE_AON_RAM
    void *ptr = aon_mbx_heap_calloc(nmemb, size);
#elif defined(FIFO_USE_UNCACHE_SRAM)
    void *ptr = MCPP_ADDR_CPU_TO_DEV(mcpp_heap_calloc_align(nmemb, size, 32));
#else
    void *ptr = MCPP_ADDR_CPU_TO_DEV(mcpp_heap_calloc(nmemb, size));
#endif

    if (ptr) {
        memset(ptr, 0 , nmemb * size);
    }

    return ptr;
}

static void mcpp_corsscore_free(void *p)
{
    if (p) {
#ifdef FIFO_USE_AON_RAM
        aon_mbx_heap_free(p);
#elif defined(FIFO_USE_UNCACHE_SRAM)
        mcpp_heap_free_align(MCPP_ADDR_DEV_TO_CPU(p));
#else
        mcpp_heap_free(MCPP_ADDR_DEV_TO_CPU(p));
#endif
    }
}

void mcpp_srv_heap_init(const char *name)
{
    if (g_mcpp_heap_init_cnt > 0) {
        g_mcpp_heap_init_cnt += 1;
        return;
    }

#ifdef PCM_PROCESS_HEAP_USE_STATIC_BUFF
    uint32_t heap_buf_size = 0;
    heap_buf_size = get_mcpp_algo_heap_buffer_size(name);
    ASSERT(heap_buf_size <= PCM_PROCESS_STATIC_HEAP_BUF_SIZE,
        "%s, please increase Macro PCM_PROCESS_STATIC_HEAP_BUF_SIZE", __func__);
    pcm_process_heap_buf = pcm_process_heap_buf_impl;
    g_mcpp_heap = heap_register(pcm_process_heap_buf, PCM_PROCESS_STATIC_HEAP_BUF_SIZE);
#elif defined(PCM_PROCESS_HEAP_USE_EXTERNAL_BUFF)
    uint32_t heap_buf_size = 0;
    pcm_process_heap_buf = get_mcpp_algo_external_heap_buffer(name, &heap_buf_size);
    ASSERT(pcm_process_heap_buf != NULL, "[%s] get_mcpp_algo_external_heap_buffer returned NULL", __func__);
    g_mcpp_heap = heap_register(pcm_process_heap_buf, heap_buf_size);
#else
    uint32_t heap_buf_size = 0;
    heap_buf_size = get_mcpp_algo_heap_buffer_size(name);
#ifdef MCPP_DSP_CORE
    off_bth_syspool_init(SYSPOOL_USER_MCPP, off_bth_syspool_mcpp_callback);
    if (pcm_process_heap_buf == NULL) {
        off_bth_syspool_get_buff(&pcm_process_heap_buf, heap_buf_size);
    }
#else
    if (!g_mcpp_heap_reuse || pcm_process_heap_buf == NULL) {
        syspool_get_buff(&pcm_process_heap_buf, heap_buf_size);
    }
#endif
    g_mcpp_heap = heap_register(pcm_process_heap_buf, heap_buf_size);
#endif
    g_mcpp_heap_init_cnt = 1;
}

void mcpp_srv_heap_deinit(void)
{
    if (g_mcpp_heap_init_cnt == 0) {
        return;
    }

    g_mcpp_heap_init_cnt -= 1;
    if (g_mcpp_heap_init_cnt > 0) {
        return;
    }

    multi_heap_info_t info;
    heap_get_info(g_mcpp_heap, &info);
    size_t total = info.total_bytes;
    size_t used = info.total_allocated_bytes;
    size_t max_used = info.total_bytes - info.minimum_free_bytes;
    MCPP_LOG_I("[%s] total=%d, used=%d, max_used=%d.", __func__, total, used, max_used);
    // ASSERT(used == 0, "[%s] used != 0", __func__);
#if !defined(PCM_PROCESS_HEAP_USE_STATIC_BUFF) && !defined(PCM_PROCESS_HEAP_USE_EXTERNAL_BUFF)
#ifdef MCPP_DSP_CORE
    off_bth_syspool_deinit(SYSPOOL_USER_MCPP);
#endif
#endif
}

void *mcpp_srv_heap_calloc(size_t nmemb, size_t size, int32_t mode)
{
    if (mode == 0) {
        return mcpp_corsscore_calloc(nmemb, size);
    } else {
        return mcpp_heap_calloc(nmemb, size);
    }
}

void mcpp_srv_heap_free(void *p, int32_t mode)
{
    if (mode == 0) {
        mcpp_corsscore_free(p);
    } else {
        mcpp_heap_free(p);
    }
}

void mcpp_srv_heap_set_reuse_status(bool reuse)
{
    if (g_mcpp_heap_reuse != reuse) {
        MCPP_LOG_I("[%s] old:%d, new:%d.", __func__, g_mcpp_heap_reuse, reuse);
        g_mcpp_heap_reuse = reuse;
    }
}
#endif
