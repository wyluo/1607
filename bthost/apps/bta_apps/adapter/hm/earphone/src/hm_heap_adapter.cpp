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
#ifdef CUSTOMER_ADAPTER_HM_SUPPORT

#include "bes_hm_lib_adapter.h"

#include "bes_hm_adapt_logger.h"

#include "heap_api.h"


#define HM_LOG_LEVEL HM_LOG_LEVEL_DEBUG
#define HM_LOG_TAG "HM_MEM"


#define HM_ADAPTER_MAX_BUFFER 1024

static uint8_t g_heap_buffer[HM_ADAPTER_MAX_BUFFER];

static multi_heap_handle_t g_heap_handle = NULL;

/* match block header type */
typedef intptr_t heap_header_t;

/* dump context */
typedef struct {
    int index;
    size_t total_free;
    size_t largest_free;
} hm_dump_ctx_t;

static hm_dump_ctx_t g_dump_ctx;

/* callback */
void hm_adapt_heap_dump_callback(void *block_data_ptr,
                                 size_t data_size,
                                 bool is_free_block)
{
    HM_LOG_TRACE("hm_heap_dump: #%04d %s %p %06u\n",
           g_dump_ctx.index++,
           is_free_block ? "FREE" : "USED",
           block_data_ptr,
           (unsigned int)data_size);

    if (is_free_block) {
        g_dump_ctx.total_free += data_size;

        if (data_size > g_dump_ctx.largest_free) {
            g_dump_ctx.largest_free = data_size;
        }
    }
}

void hm_heap_dump(multi_heap_handle_t heap)
{
    if (!heap) {
        HM_LOG_TRACE("hm_heap_dump: heap NULL\n");
        return;
    }

    /* reset context */
    g_dump_ctx.index = 0;
    g_dump_ctx.total_free = 0;
    g_dump_ctx.largest_free = 0;

    HM_LOG_TRACE("============HM HEAP DUMP============\n");

    multi_heap_dump_with_callback(heap, hm_adapt_heap_dump_callback);

    HM_LOG_TRACE("hm_heap_dump: summary free_calc %u largest_free %u\n",
           (unsigned int)g_dump_ctx.total_free,
           (unsigned int)g_dump_ctx.largest_free);

    HM_LOG_TRACE("============HM HEAP DUMP END========\n");
}

void hm_adapt_heap_init(void)
{
    if(g_heap_handle)
    {
        return;
    }

    g_heap_handle = heap_register(g_heap_buffer, HM_ADAPTER_MAX_BUFFER);
}

void* hm_adapt_malloc(uint16_t size)
{
    uint8_t* p_buf = NULL;
    if (size)
    {
        p_buf = (uint8_t*)heap_malloc_align(g_heap_handle, size, sizeof(void *));
#if defined(HM_ADAPT_HEAP_DEBUG)
        HM_LOG_TRACE("%s {ptr:%p,size:%d,ca:%p}", __func__, p_buf, size, __builtin_return_address(0));
#endif
        if (!p_buf)
        {
#if defined(HM_ADAPT_HEAP_DEBUG)
            hm_heap_dump(g_heap_handle);
#endif
            ASSERT(0, "[%s][%d] alloc buf fail, size=%d!", __FUNCTION__, __LINE__, size);
        }
    }
    return p_buf;
}

void* hm_adapt_calloc(uint16_t n, uint16_t size)
{
    void* p = hm_adapt_malloc(size);
    memset(p, n, size);
    return p;
}

void hm_adapt_free(void* p)
{
#if defined(HM_ADAPT_HEAP_DEBUG)
    HM_LOG_TRACE("%s {ptr:%p,ca:%p}", __func__, p, __builtin_return_address(0));
#endif
    if (p)
    {
        heap_free_align(g_heap_handle, p);
    }
}

void* hm_adapt_zalloc(uint16_t size)
{
    return hm_adapt_calloc(0, size);
}


#endif
