/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

/*****************************header include********************************/
#include <stdlib.h>
#include "heap_api.h"
#include "cmsis_os2.h"

#include "heap_api.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"

#include "multi_heap_internal.h"

/*********************external function declaration*************************/

/************************private macro defination***************************/
#define BLOCK_FREE_FLAG 0x1
#define BLOCK_HEADER    0x2CF4

#define BT_SVC_BUF_ALIGN_OS      (sizeof(void*))

/************************private type defination****************************/
typedef int    intptr_t;
typedef struct heap_block {
    intptr_t header;                  /* Encodes next block in heap (used or unused) and also free/used flag */
    union {
        uint8_t data[1];              /* First byte of data, valid if block is used. Actual size of data is 'block_data_size(block)' */
        struct heap_block *next_free; /* Pointer to next free block, valid if block is free */
    };
} heap_block_t;

typedef struct
{
    uint8_t inited;
    multi_heap_handle_t heap;
    uint8_t mempool_base[BT_SERVICE_HEAP_SIZE];
} bt_svc_base_buf_t;

/**********************private function declaration*************************/

/************************private variable defination************************/
static bt_svc_base_buf_t bt_svc_base_buf = {0};

void bt_svc_base_buf_init()
{
    if (!bt_svc_base_buf.inited)
    {
        bt_svc_base_buf.heap = heap_register(bt_svc_base_buf.mempool_base, BT_SERVICE_HEAP_SIZE);
        bt_svc_base_buf.inited = 1;
        LOG_I("[%s][%d]:, pool_size=%d", __FUNCTION__, __LINE__, BT_SERVICE_HEAP_SIZE);
    }
}

void bt_svc_base_buf_deinit()
{
    if (bt_svc_base_buf.inited)
    {
        bt_svc_base_buf.inited = 0;
        LOG_I("[%s][%d]:", __FUNCTION__, __LINE__);
    }
}


void bt_svc_base_buf_dump()
{
    uint32_t* func;
    uint32_t* line;

    multi_heap_block_handle_t block = NULL;

    block = multi_heap_get_first_block(bt_svc_base_buf.heap);
    func = (uint32_t*)(block->data + 12);
    line = (uint32_t*)(block->data + 16);
    LOG_I("[%s]: start !", __FUNCTION__);

    while(block)
    {
        func = (uint32_t*)(block->data + 4);
        line = (uint32_t*)(block->data + 8);
        LOG_I("%d, %p, 0x%x, %d", !(block->header & BLOCK_FREE_FLAG), block, *func, *line);

        block = multi_heap_get_next_block(bt_svc_base_buf.heap, block);
    }

    LOG_I("[%s]: end !", __FUNCTION__);
}

uint8_t* bt_svc_base_buf_malloc_impl(uint32_t size, void* func, uint32_t line)
{
    uint8_t *p_buf = NULL;

    if (size && bt_svc_base_buf.inited)
    {
        size += sizeof(void*) + sizeof(uint32_t);
        p_buf = (uint8_t *)heap_malloc_align(bt_svc_base_buf.heap, size, BT_SVC_BUF_ALIGN_OS);
        if (p_buf)
        {
            LOG_D("[%s][%d]: %p, size=%d", __FUNCTION__, __LINE__, p_buf, size);
            memset(p_buf, 0, size);
        }
        else
        {
            bt_svc_base_buf_dump();
            osDelay(500);
            RUNTIME_ASSERT(0, "[%s][%d] malloc buf fail, size=%d!", __FUNCTION__,  __LINE__, size);
        }

        *(uint32_t*)p_buf = (uint32_t)func;
        p_buf += sizeof(uint32_t);
        *((uint32_t*)p_buf) = line;
        p_buf += sizeof(uint32_t);
    }

    return p_buf;
}

void bt_svc_base_buf_free(void *p_buf)
{
    uint8_t* free_buf = (uint8_t*)p_buf;

    if (free_buf && bt_svc_base_buf.inited)
    {
        LOG_D("[%s][%d]: %p", __FUNCTION__, __LINE__, free_buf);
        free_buf -= (sizeof(uint32_t) + sizeof(uint32_t));
        heap_free_align(bt_svc_base_buf.heap, free_buf);
    }
}

void bt_svc_base_buf_syspool_init()
{
    syspool_init();
}

#define LOG_ASSERT(en, str, ...)  RUNTIME_ASSERT(en, "[%s][%d] !" str , __FUNCTION__,  __LINE__, ##__VA_ARGS__);
uint8_t* bt_svc_base_buf_syspool_malloc(uint32_t size)
{
    uint8_t* buf = NULL;

    syspool_get_buff(&buf, size);
    LOG_ASSERT(buf, "fail");

    return buf;
}

void bt_svc_base_buf_syspool_free(void* buf)
{
    // audio buffer not free
}