/**
 * @copyright Copyright (c) 2015-2022 BES Technic.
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
 */

#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_aud.h"
#include "app_trace_rx.h"
#include "plat_types.h"
#include "heap_api.h"
#include "bt_drv_interface.h"

#include "walkie_talkie_utils.h"
#include "walkie_talkie_dbg.h"

#define WT_STREAM_HEAP_DEBUG            0

static heap_handle_t wt_codec_data_heap;

void wt_stream_heap_init(void *begin_addr, uint32_t size)
{
    wt_codec_data_heap = heap_register(begin_addr,size);
}

void *wt_stream_heap_malloc(uint32_t size)
{
    size = ((size >> 2) + 1) << 2;
    void *ptr = heap_malloc(wt_codec_data_heap, size);
    ASSERT(ptr, "%s size:%d", __func__, size);
#if WT_STREAM_HEAP_DEBUG
    size_t heap_free_sz = heap_free_size(wt_codec_data_heap);
    size_t heap_min_free_sz = heap_minimum_free_size(wt_codec_data_heap);
    LOG_I("[%s] ptr=%p size=%u user=%p left/mini left=%u/%u",
          __func__, ptr, size, __builtin_return_address(0),
          heap_free_sz,
          heap_min_free_sz);
#endif

    return ptr;
}

void *wt_stream_heap_cmalloc(uint32_t size)
{
    void *ptr = heap_malloc(wt_codec_data_heap, size);
    ASSERT(ptr, "%s size:%d", __func__, size);
    memset(ptr, 0, size);
#if WT_STREAM_HEAP_DEBUG
    size_t heap_free_sz = heap_free_size(wt_codec_data_heap);
    size_t heap_min_free_sz = heap_minimum_free_size(wt_codec_data_heap);
    LOG_I("[%s] ptr=%p size=%u user=%p left/mini left=%u/%u",
          __func__, ptr, size, __builtin_return_address(0),
          heap_free_sz,
          heap_min_free_sz);
#endif
    return ptr;
}

void *wt_stream_heap_realloc(void *rmem, uint32_t newsize)
{
    void *ptr = heap_realloc(wt_codec_data_heap, rmem, newsize);
    ASSERT(ptr, "%s rmem:%p size:%d", __func__, rmem,newsize);
#if WT_STREAM_HEAP_DEBUG
    size_t heap_free_sz = heap_free_size(wt_codec_data_heap);
    size_t heap_min_free_sz = heap_minimum_free_size(wt_codec_data_heap);
    LOG_I("[%s] ptr=%p/%p size=%u user=%p left/mini left=%u/%u",
          __func__, rmem, ptr, newsize, __builtin_return_address(0),
          heap_free_sz,
          heap_min_free_sz);
#endif
    return ptr;
}

void wt_stream_heap_free(void *rmem)
{
#if WT_STREAM_HEAP_DEBUG
    LOG_I("[%s] ptr=%p user=%p", __func__, rmem, __builtin_return_address(0));
#endif
    ASSERT(rmem, "%s rmem:%p", __func__, rmem);

    heap_free(wt_codec_data_heap,rmem);
#if WT_STREAM_HEAP_DEBUG
    size_t heap_free_sz = heap_free_size(wt_codec_data_heap);
    LOG_I("[%s] free size = %u", __func__, heap_free_sz);
#endif
}

void wt_stream_data_free(void *packet)
{
    ASSERT(packet, "%s packet = %p", __func__, packet);

    wt_media_data_t *decoder_frame_p = (wt_media_data_t *)packet;
    if (decoder_frame_p)
    {
        if (decoder_frame_p->data)
        {
            wt_stream_heap_free(decoder_frame_p->data);
        }
        wt_stream_heap_free(decoder_frame_p);
    }
}

void *wt_stream_data_frame_malloc(uint32_t packet_len)
{
    wt_media_data_t *decoder_frame_p = NULL;
    uint8_t *buffer = NULL;

    if (packet_len  == 0)
    {
        return NULL;
    }

    buffer = (uint8_t *)wt_stream_heap_malloc(packet_len);
    if (buffer == NULL)
    {
        return NULL;
    }

    decoder_frame_p = (wt_media_data_t *)wt_stream_heap_malloc(sizeof(wt_media_data_t));
    if (decoder_frame_p == NULL)
    {
        return NULL;
    }
    decoder_frame_p->data = buffer;
    decoder_frame_p->data_len = packet_len;

    return (void *)decoder_frame_p;
}

static int inline wt_buffer_mutex_lock(void *mutex)
{
    osMutexWait((osMutexId)mutex, osWaitForever);
    return 0;
}

static int inline wt_buffer_mutex_unlock(void *mutex)
{
    osMutexRelease((osMutexId)mutex);
    return 0;
}

list_node_t *wt_list_begin(wt_stream_buff_list_t *list_info)
{
    wt_buffer_mutex_lock(list_info->mutex);
    list_node_t *node = list_begin(list_info->list);
    wt_buffer_mutex_unlock(list_info->mutex);
    return node;
}

list_node_t *wt_list_end(wt_stream_buff_list_t *list_info)
{
    wt_buffer_mutex_lock(list_info->mutex);
    list_node_t *node = list_end(list_info->list);
    wt_buffer_mutex_unlock(list_info->mutex);
    return node;
}

uint32_t wt_list_length(wt_stream_buff_list_t *list_info)
{
    wt_buffer_mutex_lock(list_info->mutex);
    uint32_t length = list_length(list_info->list);
    wt_buffer_mutex_unlock(list_info->mutex);
    return length;
}

void *wt_list_node(wt_stream_buff_list_t *list_info)
{
    wt_buffer_mutex_lock(list_info->mutex);
    void *data = list_node_data(list_info->node);
    wt_buffer_mutex_unlock(list_info->mutex);
    return data;
}

list_node_t *wt_list_next(wt_stream_buff_list_t *list_info ,const list_node_t *node)
{
    wt_buffer_mutex_lock(list_info->mutex);
    list_node_t *next =list_next(node);
    wt_buffer_mutex_unlock(list_info->mutex);
    return next;
}

bool wt_list_remove(wt_stream_buff_list_t *list_info, void *data)
{
    wt_buffer_mutex_lock(list_info->mutex);
    bool nRet = list_remove(list_info->list, data);
    wt_buffer_mutex_unlock(list_info->mutex);

    return nRet;
}

bool wt_list_append(wt_stream_buff_list_t *list_info, void *data)
{
    wt_buffer_mutex_lock(list_info->mutex);
    bool nRet = list_append(list_info->list, data);
    wt_buffer_mutex_unlock(list_info->mutex);
    return nRet;
}

void wt_list_clear(wt_stream_buff_list_t *list_info)
{
    wt_buffer_mutex_lock(list_info->mutex);
    list_clear(list_info->list);
    wt_buffer_mutex_unlock(list_info->mutex);
}

void wt_list_free(wt_stream_buff_list_t *list_info)
{
    wt_buffer_mutex_lock(list_info->mutex);
    list_free(list_info->list);
    wt_buffer_mutex_unlock(list_info->mutex);
}

void wt_list_new(wt_stream_buff_list_t *list_info, const osMutexDef_t *mutex_def,
                 list_free_cb callback, list_mempool_zmalloc zmalloc, list_mempool_free free)
{
    if (NULL == list_info->mutex)
    {
        osMutexInit(*mutex_def);
        list_info->mutex = osMutexCreate(mutex_def);
    }
    ASSERT(list_info->mutex, "%s mutex create failed", __func__);

    wt_buffer_mutex_lock(list_info->mutex);
    list_info->list = list_new(callback, zmalloc, free);
    ASSERT(list_info->list, "%s list alloc failed", __func__);
    wt_buffer_mutex_unlock(list_info->mutex);
}

