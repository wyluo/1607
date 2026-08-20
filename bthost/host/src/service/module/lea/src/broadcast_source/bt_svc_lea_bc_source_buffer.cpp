/**
 * @file bt_svc_lea_bc_sourcespond_buffer.c
 * @author BES CD team
 * @version 0.1
 * @date 2023-01-07
 *
 * @copyright Copyright (c) 2015-2023 BES Technic.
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

/*****************************header include********************************/
#include <stdlib.h>
#include <string.h>
#include "cmsis_os.h"
#include "list.h"
#include "heap_api.h"

#include "bt_common_define.h"
#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"

#include "bt_service_dbg.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"

/*********************external function declaration*************************/

/************************private macro defination***************************/
#define USED_TRAN_SYSPOOL_BUF 0

/************************private type defination****************************/
typedef enum
{
    BIS_BUF_PACKET_STATE_FREE = 0,
    BIS_BUF_PACKET_STATE_DATA,
    BIS_BUF_PACKET_STATE_USED,
} BIS_BUF_PACKET_STATE_E;

typedef struct bt_svc_lea_bc_src_buf_list_node
{
    struct bt_svc_lea_bc_src_buf_list_node *next;
    uint16_t data_len;
    uint8_t  state;
    uint8_t  data[0];
} bt_svc_lea_bc_src_buf_list_node_t;

typedef struct
{
    bt_svc_lea_bc_src_buf_list_node_t *head;
    bt_svc_lea_bc_src_buf_list_node_t *tail;
    uint8_t length;
} bt_svc_lea_bc_src_buf_list_t;

typedef struct
{
    osMutexId     mutex_id;
    osMutexAttr_t mutex_attr;
    bt_svc_lea_bc_src_buf_list_t data_list;
    bt_svc_lea_bc_src_buf_list_t free_list;
    void *node_ptr[0];
} bt_svc_lea_bc_src_buf_list_info_t;

/**********************private function declaration*************************/

/************************private variable defination************************/
/*********************
 *buffer list function
 *********************/
uint8_t *bt_svc_lea_bc_src_buf_list_get_data_packet(bt_svc_lea_bc_src_buff_list_t *list, uint16_t *data_len)
{
    bt_svc_lea_bc_src_buf_list_info_t *list_info_p = (bt_svc_lea_bc_src_buf_list_info_t *)list->list_info;
    bt_svc_lea_bc_src_buf_list_node_t *list_node_p = NULL;

    if (!list_info_p)
    {
        return NULL;
    }

    osMutexAcquire(list_info_p->mutex_id, osWaitForever);
    if (list_info_p->data_list.length && list_info_p->data_list.head)
    {
        list_node_p = list_info_p->data_list.head;
        list_info_p->data_list.head = list_info_p->data_list.head->next;
        list_info_p->data_list.length -= 1;

        if (!list_info_p->data_list.length)
        {
            list_info_p->data_list.tail = NULL;
        }
        list_node_p->next = NULL;
    }
    osMutexRelease(list_info_p->mutex_id);

    if (!list_node_p)
    {
        *data_len = 0;
        return NULL;
    }

    *data_len = list_node_p->data_len;
    list_node_p->state = BIS_BUF_PACKET_STATE_USED;

    return list_node_p->data;;
}
uint8_t *bt_svc_lea_bc_src_buf_list_get_free_packet(bt_svc_lea_bc_src_buff_list_t *list)
{
    bt_svc_lea_bc_src_buf_list_info_t *list_info_p = (bt_svc_lea_bc_src_buf_list_info_t *)list->list_info;
    bt_svc_lea_bc_src_buf_list_node_t *list_node_p = NULL;

    if (!list_info_p)
    {
        return NULL;
    }

    osMutexAcquire(list_info_p->mutex_id, osWaitForever);
    if (list_info_p->free_list.length && list_info_p->free_list.head)
    {
        list_node_p = list_info_p->free_list.head;
        list_info_p->free_list.head = list_info_p->free_list.head->next;
        list_info_p->free_list.length -= 1;

        if (!list_info_p->free_list.length)
        {
            list_info_p->free_list.tail = NULL;
        }
        list_node_p->next = NULL;
    }
    osMutexRelease(list_info_p->mutex_id);

    if (!list_node_p)
    {
        return NULL;
    }
    list_node_p->state = BIS_BUF_PACKET_STATE_USED;

    return list_node_p->data;;
}

void bt_svc_lea_bc_src_buf_list_push_data_packet(bt_svc_lea_bc_src_buff_list_t *list, uint8_t *data_p, uint16_t data_len)
{
    bt_svc_lea_bc_src_buf_list_info_t *list_info_p = (bt_svc_lea_bc_src_buf_list_info_t *)list->list_info;
    bt_svc_lea_bc_src_buf_list_node_t *list_node_p = NULL;

    if (!list_info_p)
    {
        return;
    }

    list_node_p = CONTAINER_OF((const uint8_t (*)[0])data_p, bt_svc_lea_bc_src_buf_list_node_t, data);
    if (list_node_p->state != BIS_BUF_PACKET_STATE_USED)
    {
        return;
    }

    osMutexAcquire(list_info_p->mutex_id, osWaitForever);
    if (list && data_p)
    {
        list_node_p->data_len = data_len;
        list_node_p->state    = BIS_BUF_PACKET_STATE_DATA;
        if (!list_info_p->data_list.head)
        {
            list_info_p->data_list.head = list_node_p;
        }

        if (list_info_p->data_list.tail)
        {
            list_info_p->data_list.tail->next = list_node_p;
        }

        list_info_p->data_list.tail = list_node_p;

        list_info_p->data_list.length++;
    }
    osMutexRelease(list_info_p->mutex_id);
}

void bt_svc_lea_bc_src_buf_list_push_free_packet(bt_svc_lea_bc_src_buff_list_t *list, uint8_t* data_p)
{
    bt_svc_lea_bc_src_buf_list_info_t *list_info_p = (bt_svc_lea_bc_src_buf_list_info_t *)list->list_info;
    bt_svc_lea_bc_src_buf_list_node_t *list_node_p = NULL;

    if (!list_info_p)
    {
        return;
    }

    list_node_p = CONTAINER_OF((const uint8_t (*)[0])data_p, bt_svc_lea_bc_src_buf_list_node_t, data);
    if (list_node_p->state != BIS_BUF_PACKET_STATE_USED)
    {
        return;
    }

    osMutexAcquire(list_info_p->mutex_id, osWaitForever);
    if (list && data_p)
    {
        list_node_p->data_len = 0;
        list_node_p->state    = BIS_BUF_PACKET_STATE_FREE;
        if (!list_info_p->free_list.head)
        {
            list_info_p->free_list.head = list_node_p;
        }

        if (list_info_p->free_list.tail)
        {
            list_info_p->free_list.tail->next = list_node_p;
        }

        list_info_p->free_list.tail = list_node_p;

        list_info_p->free_list.length++;
    }
    osMutexRelease(list_info_p->mutex_id);
}

uint8_t bt_svc_lea_bc_src_buf_list_get_data_pkt_num(bt_svc_lea_bc_src_buff_list_t *list)
{
    uint8_t data_num = 0;
    bt_svc_lea_bc_src_buf_list_info_t *list_info_p = (bt_svc_lea_bc_src_buf_list_info_t *)list->list_info;
    bt_svc_lea_bc_src_buf_list_node_t *list_node_p = NULL;

    if (!list_info_p)
    {
        return 0;
    }

    osMutexAcquire(list_info_p->mutex_id, osWaitForever);
    list_node_p = list_info_p->data_list.head;
    while (list_node_p)
    {
        list_node_p = list_node_p->next;
        data_num++;
    }

    osMutexRelease(list_info_p->mutex_id);

    return data_num;
}

void bt_svc_lea_bc_src_buf_list_creat(bt_svc_lea_bc_src_buff_list_t *list)
{
    uint32_t list_info_size;
    bt_svc_lea_bc_src_buf_list_info_t *list_info_p = NULL;
    bt_svc_lea_bc_src_buf_list_node_t *list_node_p = NULL;

    list_info_size = sizeof(bt_svc_lea_bc_src_buf_list_info_t) + sizeof(void *)*list->pack_num;
    list_info_p = (bt_svc_lea_bc_src_buf_list_info_t *)bt_svc_lea_bc_src_buffer_malloc(list_info_size);

    if (list_info_p != NULL)
    {
        list->list_info = list_info_p;
        memset(list_info_p, 0, sizeof(bt_svc_lea_bc_src_buf_list_info_t));
    }
    else
    {
        LOG_E("buf_list_creat, info malloc fail, size=%d", sizeof(bt_svc_lea_bc_src_buf_list_info_t));
        list->list_info = NULL;
        return;
    }

    list_info_p->mutex_id = osMutexNew(&list_info_p->mutex_attr);
    if (!list_info_p->mutex_id)
    {
        RUNTIME_ASSERT(0, "[%s][%d] New mutex fail!", __FUNCTION__,  __LINE__);
    }

    for (int i=0; i<list->pack_num; ++i)
    {
        list_node_p = (bt_svc_lea_bc_src_buf_list_node_t *)bt_svc_lea_bc_src_buffer_malloc(
                        sizeof(bt_svc_lea_bc_src_buf_list_node_t)+list->pack_size);
        if (list_info_p != NULL)
        {
            list_node_p->next = NULL;
            list_node_p->state = BIS_BUF_PACKET_STATE_USED;
            bt_svc_lea_bc_src_buf_list_push_free_packet(list, list_node_p->data);
            list_info_p->node_ptr[i] = list_node_p;
        }
        else
        {
            for (int j = 0; j<list_info_p->free_list.length; ++j)
            {
                list_node_p = list_info_p->free_list.head;
                list_info_p->free_list.head = list_node_p->next;
                bt_svc_lea_bc_src_buffer_free(list_node_p);
            }
            LOG_E("buf_list_creat, pack malloc fail, size=%d", sizeof(bt_svc_lea_bc_src_buf_list_info_t));
            break;
        }
    }
}

void bt_svc_lea_bc_src_buf_list_destroy(    bt_svc_lea_bc_src_buff_list_t      *list)
{
    bt_svc_lea_bc_src_buf_list_info_t *list_info_p = (bt_svc_lea_bc_src_buf_list_info_t *)list->list_info;

    if ((!list) || (!list->list_info))
    {
        LOG_W("buffer list destroy fail, %p, %p",list, list->list_info);
        return;
    }

    osMutexAcquire(list_info_p->mutex_id, osWaitForever);
    for (int i = 0; i < list->pack_num; ++i)
    {
        bt_svc_lea_bc_src_buffer_free(list_info_p->node_ptr[i]);
    }
    osMutexRelease(list_info_p->mutex_id);
    osMutexDelete(list_info_p->mutex_id);

    bt_svc_lea_bc_src_buffer_free(list->list_info);
    list->list_info = NULL;
}


/*********************
 *buffer function
 *********************/
uint8_t *bt_svc_lea_bc_src_buffer_malloc(uint32_t size)
{
    uint8_t *p_buf = NULL;

    if (size)
    {
        p_buf = bt_svc_base_buf_syspool_malloc(size);
        if (p_buf)
        {
            LOG_D("[%s][%d]: %p, size=%d", __FUNCTION__, __LINE__, p_buf, size);
            memset(p_buf, 0, size);
        }
        else
        {
            RUNTIME_ASSERT(0, "[%s][%d] malloc buf fail, size=%d!", __FUNCTION__,  __LINE__, size);
        }
    }

    return p_buf;
}

void bt_svc_lea_bc_src_buffer_free(void *ptr)
{
    if (ptr)
    {
        LOG_D("[%s][%d]: %p", __FUNCTION__, __LINE__,ptr);
        bt_svc_base_buf_syspool_free(ptr);
    }
}
