/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "stdio.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "string.h"
#include "bluetooth_bt_api.h"
#include "app_audio_bt_device.h"
#include "app_audio_focus_stack.h"
#include "bthost_logger.h"
osPoolDef (app_audio_focus_mempool, MAX_AUDIO_FOCUS_STACK_SIZE, audio_focus_req_info_t);
static osPoolId app_audio_focus_mempool = NULL;
static osMutexId audio_focus_mutex = NULL;
static const osMutexAttr_t audio_focus_mutex_attr = {
    .name = "audio_focus_mutex",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};

static void app_audio_focus_mutex_lock()
{
    if (audio_focus_mutex)
    {
        osMutexAcquire(audio_focus_mutex, osWaitForever);
    }
}

static void app_audio_focus_mutex_unlock()
{
    if (audio_focus_mutex)
    {
        osMutexRelease(audio_focus_mutex);
    }
}

static void app_audio_focus_stack_free(void* data)
{
    osPoolFree(app_audio_focus_mempool, data);
}

audio_focus_stack_t* app_audio_focus_stack_new()
{
    if (NULL == app_audio_focus_mempool)
    {
        app_audio_focus_mempool = osPoolCreate(osPool(app_audio_focus_mempool));
    }

    if (NULL == audio_focus_mutex)
    {
        audio_focus_mutex = osMutexNew(&audio_focus_mutex_attr);
    }

    list_t *list = list_new(app_audio_focus_stack_free, NULL, NULL);

    return (audio_focus_stack_t*)list;
}

audio_focus_req_info_t* app_audio_focus_stack_top(audio_focus_stack_t* af_stack)
{
    audio_focus_req_info_t *info = NULL;

    if (af_stack == NULL)
    {
        return NULL;
    }

    app_audio_focus_mutex_lock();
    if (!list_is_empty(af_stack))
    {
        info = (audio_focus_req_info_t*)list_front(af_stack);
    }
    app_audio_focus_mutex_unlock();

    return info;
}

bool app_audio_focus_stack_push(audio_focus_stack_t* af_stack, audio_focus_req_info_t* focus_request)
{
    bool ret = false;

    if ((af_stack == NULL) || (focus_request == NULL))
    {
        return false;
    }

    audio_focus_req_info_t* req_focus_info = (audio_focus_req_info_t *)osPoolCAlloc (app_audio_focus_mempool);
    if (NULL == req_focus_info)
    {
        DEBUG_INFO(0, "focus request memory pool is full.");
        return false;
    }

    memcpy((uint8_t *)req_focus_info,  (uint8_t *)focus_request, sizeof(audio_focus_req_info_t));

    app_audio_focus_mutex_lock();
    ret = list_prepend(af_stack, req_focus_info);
    app_audio_focus_mutex_unlock();

    return ret;
}

bool app_audio_focus_stack_pop(audio_focus_stack_t* af_stack)
{
    bool ret = false;
    void *stack_node = NULL;

    if (af_stack == NULL)
    {
       return false;
    }

    app_audio_focus_mutex_lock();
    if (list_is_empty(af_stack))
    {
        app_audio_focus_mutex_unlock();
        return false;
    }

    stack_node = list_front(af_stack);
    if (stack_node == NULL)
    {
        app_audio_focus_mutex_unlock();
        return false;
    }
    ret = list_remove(af_stack, stack_node);
    app_audio_focus_mutex_unlock();
    return ret;
}

size_t app_audio_focus_stack_length(audio_focus_stack_t* af_stack)
{
    size_t len = 0;

    if (af_stack == NULL)
    {
        return 0;
    }

    app_audio_focus_mutex_lock();
    len = list_length(af_stack);
    app_audio_focus_mutex_unlock();

    return len;
}

bool app_audio_focus_stack_empty(audio_focus_stack_t* af_stack)
{
    if (af_stack == NULL)
    {
       return true;
    }

    return (app_audio_focus_stack_length(af_stack) == 0 ? true : false);
}

void app_audio_focus_stack_foreach(audio_focus_stack_t* af_stack, list_iter_cb visit, void* ctx)
{
    if ((af_stack != NULL) && (visit != NULL))
    {
        app_audio_focus_mutex_lock();
        list_foreach(af_stack, visit, ctx);
        app_audio_focus_mutex_unlock();
    }
}

void app_audio_focus_stack_destroy(audio_focus_stack_t* af_stack)
{
    if (af_stack != NULL)
    {
        app_audio_focus_mutex_lock();
        list_free(af_stack);
        app_audio_focus_mutex_unlock();
    }
}

bool app_audio_focus_stack_insert_after_top(audio_focus_stack_t* af_stack,audio_focus_req_info_t* data)
{
    bool ret = false;
    list_node_t *first_node = NULL;

    if ((af_stack == NULL) || (data == NULL))
    {
        return false;
    }

    audio_focus_req_info_t* req_focus_info = (audio_focus_req_info_t *)osPoolCAlloc (app_audio_focus_mempool);
    if (NULL == req_focus_info)
    {
        DEBUG_INFO(0, "focus request insert memory pool is full.");
        return false;
    }

    memcpy((uint8_t *)req_focus_info, (uint8_t *)data, sizeof(audio_focus_req_info_t));

    app_audio_focus_mutex_lock();
    first_node = list_begin((list_t *)af_stack);
    ret = list_insert_after((list_t *)af_stack, first_node, req_focus_info);
    app_audio_focus_mutex_unlock();

    return ret;
}

bool app_audio_focus_stack_remove(audio_focus_stack_t* af_stack, void* data)
{
    bool ret = false;

    if ((af_stack == NULL) || (data == NULL))
    {
        return false;
    }

    app_audio_focus_mutex_lock();
    if (!list_is_empty(af_stack))
    {
        ret = list_remove((list_t*)af_stack, data);
    }
    app_audio_focus_mutex_unlock();

    return ret;
}

bool app_audio_focus_get_focus_by_idx(audio_focus_stack_t* af_stack, size_t index, audio_focus_req_info_t** data)
{
    bool ret = false;

    app_audio_focus_mutex_lock();
    ret = list_get_by_index(af_stack, index, (void**)data);
    app_audio_focus_mutex_unlock();

    return ret;
}

static bool app_audio_focus_cmp_func(const void* focus_iter,const void* tgt_focus)
{
    audio_focus_req_info_t* focus_info_iter = (audio_focus_req_info_t*)focus_iter;
    audio_focus_req_info_t* focus_info_tgt = (audio_focus_req_info_t*)tgt_focus;

    if((focus_info_iter->device_info.device_idx == focus_info_tgt->device_info.device_idx)
        && (focus_info_iter->device_info.audio_type == focus_info_tgt->device_info.audio_type)
        && (focus_info_iter->device_info.stream_type == focus_info_tgt->device_info.stream_type)
        && (focus_info_iter->device_info.focus_request_type == focus_info_tgt->device_info.focus_request_type))
    {
        DEBUG_INFO(0,"audio_focus_stack:find target");
        return true;
    }

    return false;
}

bool app_audio_focus_find_foucus(audio_focus_stack_t* af_stack, audio_focus_req_info_t* data)
{
    bool ret = false;

    app_audio_focus_mutex_lock();
    ret = (list_find(af_stack,app_audio_focus_cmp_func,data) ? true : false);
    app_audio_focus_mutex_unlock();

    return ret;
}

static bool app_audio_focus_cmp_func_device_idx(const void* focus_iter,const void* tgt_focus)
{
    audio_focus_req_info_t* focus_info_iter = (audio_focus_req_info_t*)focus_iter;
    audio_focus_req_info_t* focus_info_tgt = (audio_focus_req_info_t*)tgt_focus;

    if((focus_info_iter->device_info.device_idx == focus_info_tgt->device_info.device_idx)
        && (focus_info_iter->device_info.audio_type == focus_info_tgt->device_info.audio_type)
        && (focus_info_iter->device_info.stream_type == focus_info_tgt->device_info.stream_type))
    {
        DEBUG_INFO(0,"audio_focus_stack:find target");
        return true;
    }

    return false;
}

bool app_find_media_foucus_device_idx(audio_focus_stack_t* af_stack,  uint8_t device_id)
{
    audio_focus_req_info_t request_info;
    memset(&request_info, 0 ,sizeof(audio_focus_req_info_t));

    request_info.device_info.device_idx = device_id;
    request_info.device_info.audio_type = AUDIO_TYPE_BT;
    request_info.device_info.stream_type = USAGE_MEDIA;

    if(list_find(af_stack,app_audio_focus_cmp_func_device_idx,&request_info))
    {
        return true;
    }
    else
    {
        return false;
    }
}

static bool app_audio_focus_device_cmp_func(const void* focus_iter,const void* device)
{
    audio_focus_req_info_t* focus_info_iter = (audio_focus_req_info_t*)focus_iter;
    BT_AUDIO_DEVICE_T* device_tgt = (BT_AUDIO_DEVICE_T*)device;

    if((focus_info_iter->device_info.device_idx == device_tgt->device_id)
        && (focus_info_iter->device_info.audio_type == device_tgt->device_type))
    {
        DEBUG_INFO(0,"audio_focus_stack:find device");
        return true;
    }

    return false;
}

audio_focus_req_info_t* app_audio_focus_get_curr_device_focus(audio_focus_stack_t* af_stack, BT_AUDIO_DEVICE_T* device)
{
    audio_focus_req_info_t *info = NULL;

    app_audio_focus_mutex_lock();
    info = (audio_focus_req_info_t*)list_find(af_stack,app_audio_focus_device_cmp_func,(void*)device);
    app_audio_focus_mutex_unlock();

    return info;
}

bool app_audio_focus_stack_push_to_bottom(audio_focus_stack_t* af_stack, audio_focus_req_info_t* focus_request)
{
    bool ret = false;

    if ((af_stack == NULL) || (focus_request == NULL))
    {
        return false;
    }

    audio_focus_req_info_t* req_focus_info = (audio_focus_req_info_t *)osPoolCAlloc (app_audio_focus_mempool);
    if (NULL == req_focus_info)
    {
        DEBUG_INFO(0, "focus request memory pool is full.");
        return false;
    }

    memcpy((uint8_t *)req_focus_info, (uint8_t *)focus_request, sizeof(audio_focus_req_info_t));

    app_audio_focus_mutex_lock();
    ret = list_append(af_stack, req_focus_info);
    app_audio_focus_mutex_unlock();

    return ret;
}
