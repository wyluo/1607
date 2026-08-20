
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
#include <string.h>
#include "hal_trace.h"
#include "list.h"
#include "walkie_talkie_dbg.h"
#include "walkie_talkie_neighbor_list.h"
#include "walkie_talkie_ble_gap.h"
#include "walkie_talkie_config.h"
#include "walkie_talkie.h"
#include "walkie_talkie_build_network.h"
#include "ble_core_common.h"


#define DUMP_NEIGHBOR_LIST    0

osPoolDef (nebor_device_mempool, WALKIE_DEVICE_MAX, WT_NEIGHBOR_T);
static osPoolId nebor_device_mempool = NULL;

static list_t* wt_neigh_list = NULL;

uint8_t walkie_talkie_nebor_list_size()
{
    return list_length(wt_neigh_list);
}

#if 1//DUMP_NEIGHBOR_LIST
static void walkie_talkie_dump_nebor_list(list_t* list)
{
    list_node_t *node = NULL;
    WT_NEIGHBOR_T *wt_nebor = NULL;

    LOG_D("W-T-NBL:dump neighbor list size:%d start:",list_length(list));
    for (node = list_begin(list); node != list_end(list); node = list_next(node))
    {
        wt_nebor = (WT_NEIGHBOR_T*)list_node_data(node);
        DUMP8("%02x ",wt_nebor->address, 6);
        LOG_D("W-T-NBL:d(%d),sync status = %d",wt_nebor->device_id,wt_nebor->sync_status);
    }
}
#endif

void walkie_talkie_dump_nebor_table()
{
    walkie_talkie_dump_nebor_list(wt_neigh_list);
}

uint8_t walkie_talkie_get_device_id_by_addr(const uint8_t* addr)
{
    list_node_t *node = NULL;
    WT_NEIGHBOR_T* iter = NULL;

    for (node = list_begin(wt_neigh_list); node != list_end(wt_neigh_list); node = list_next(node))
    {
        iter = (WT_NEIGHBOR_T*)list_node_data(node);
        if (memcmp(iter->address,addr,6) == 0)
        {
            return iter->device_id;
        }
    }

    LOG_W("W-T-NBL:can't find addr:");
    DUMP8("%02x ",addr, 6);
#if DUMP_NEIGHBOR_LIST
    walkie_talkie_dump_nebor_list(wt_neigh_list);
#endif
    return 0xFF;
}

bool walkie_talkie_add_dev_into_nebor_list(const WT_NEIGHBOR_T* device)
{
    bool result;

    if (device == NULL)
    {
        return false;
    }

    if (list_length(wt_neigh_list) >= WALKIE_DEVICE_MAX)
    {
        LOG_W("W-T-NBL:only support %d devices",WALKIE_DEVICE_MAX);
        return false;
    }

    WT_NEIGHBOR_T* alloc_device = (WT_NEIGHBOR_T*)osPoolCAlloc(nebor_device_mempool);
    if (NULL == alloc_device)
    {
        LOG_E("W-T-NBL:Allocate neighbor fail!");
        return false;
    }

    memcpy((uint8_t *)alloc_device, (uint8_t *)device, sizeof(WT_NEIGHBOR_T));
    result = list_append(wt_neigh_list, (void*)alloc_device);

#if DUMP_NEIGHBOR_LIST
    walkie_talkie_dump_nebor_list(wt_neigh_list);
#endif

    return result;
}

static bool  walkie_talkie_find_devide(const void* device_iter,const void* tgt_device)
{
    WT_NEIGHBOR_T* src_device = (WT_NEIGHBOR_T*)device_iter;
    WT_NEIGHBOR_T* target_device = (WT_NEIGHBOR_T*)tgt_device;

    if (memcmp(src_device->address,target_device->address,6) == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool walkie_talkie_nebor_list_contains_device(const WT_NEIGHBOR_T* device)
{
    if(list_find(wt_neigh_list,walkie_talkie_find_devide,(void*)device) != NULL)
    {
        return true;
    }
    else
    {
        return false;
    }
}

static WT_NEIGHBOR_T* walkie_talkie_find_device_by_addr(list_t* list,const uint8_t* addr)
{
    list_node_t *node = NULL;
    WT_NEIGHBOR_T *list_iter = NULL;

    if((list  == NULL) || (addr == NULL))
    {
        return NULL;
    }

    for (node = list_begin(list); node != list_end(list); node = list_next(node))
    {
        list_iter = (WT_NEIGHBOR_T*)list_node_data(node);
        if (memcmp(list_iter->address,addr, 6) == 0)
        {
            return list_iter;
        }
    }

    return NULL;
}

static WT_NEIGHBOR_T* walkie_talkie_find_device_by_id(list_t* list,uint8_t device_id)
{
    list_node_t *node = NULL;
    WT_NEIGHBOR_T *list_iter = NULL;

    if((list  == NULL) || (device_id == 0xFF))
    {
        return NULL;
    }

    for (node = list_begin(list); node != list_end(list); node = list_next(node))
    {
        list_iter = (WT_NEIGHBOR_T*)list_node_data(node);
        if (list_iter->device_id == device_id)
        {
            return list_iter;
        }
    }

    return NULL;
}

uint8_t* walkie_talkie_get_device_addr_by_id(uint8_t device_id)
{
    WT_NEIGHBOR_T *device = walkie_talkie_find_device_by_id(wt_neigh_list,device_id);

    return device ? device->address : NULL;
}

bool walkie_talkie_remove_neighbor_from_list(uint8_t device_id)
{
    bool result = false;

    WT_NEIGHBOR_T* find_device = walkie_talkie_find_device_by_id(wt_neigh_list,device_id);
    if( find_device != NULL)
    {
        result = list_remove(wt_neigh_list, find_device);
    }
    else
    {
        result = false;
    }
#if DUMP_NEIGHBOR_LIST
    walkie_talkie_dump_nebor_list(wt_neigh_list);
#endif

    return result;
}

void walkie_talkie_update_nebor_sync_status(uint8_t device_id,DEVICE_SYNC_STATUS_E status)
{
    if (device_id == 0xFF)
    {
        return;
    }

    WT_NEIGHBOR_T* find_device = walkie_talkie_find_device_by_id(wt_neigh_list,device_id);
    if ( find_device != NULL)
    {
        find_device->sync_status =status;
    }
    else
    {
        LOG_W("nebor device(%d) already loss,status = %d!",device_id,status);
    }
}

bool walkie_talkie_update_nebor_device_id(const uint8_t* addr,uint8_t device_id)
{
    WT_NEIGHBOR_T *p_remote_device = walkie_talkie_find_device_by_addr(wt_neigh_list,addr);

    if (p_remote_device == NULL)
    {
        return false;
    }

    p_remote_device->device_id = device_id;
#if DUMP_NEIGHBOR_LIST
    walkie_talkie_dump_nebor_list(wt_neigh_list);
#endif
    return true;
}

void walkie_talkie_get_nebor_list(uint8_t* outbuf,uint8_t* nebor_count)
{
    list_node_t *node = NULL;
    uint8_t num = 0;

    for (node = list_begin(wt_neigh_list); node != list_end(wt_neigh_list); node = list_next(node))
    {
        memcpy(outbuf,list_node_data(node),sizeof(WT_NEIGHBOR_T));
        outbuf += sizeof(WT_NEIGHBOR_T);
        num++;
    }

    *nebor_count = num;
}

uint8_t walkie_talkie_get_nebor_count()
{
    list_node_t *node = NULL;
    WT_NEIGHBOR_T *list_iter = NULL;
    uint8_t num = 0;

    DEVICE_SYNC_STATUS_E sync_status = DEVICE_PA_SYNCHRONIZED;
    for (node = list_begin(wt_neigh_list); node != list_end(wt_neigh_list); node = list_next(node))
    {
        list_iter = (WT_NEIGHBOR_T*)list_node_data(node);
        if (list_iter->sync_status == sync_status)
        {
            num++;
        }
    }

    return num++;
}

bool walkie_talkie_is_addr_nebor_synced(const uint8_t *addr,uint8_t sync_type)
{
    WT_NEIGHBOR_T *p_remote_device = walkie_talkie_find_device_by_addr(wt_neigh_list,addr);

    if (p_remote_device == NULL)
    {
        return false;
    }

    if (p_remote_device->sync_status == sync_type)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool walkie_talkie_is_device_nebor_synced(uint8_t device_id,uint8_t sync_type)
{
    WT_NEIGHBOR_T *p_remote_device = walkie_talkie_find_device_by_id(wt_neigh_list,device_id);

    if (p_remote_device == NULL)
    {
        return false;
    }

    if (p_remote_device->sync_status == sync_type)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool walkie_talkie_any_nebor_synchronizing(uint8_t sync_type)
{
    list_node_t *node = NULL;
    WT_NEIGHBOR_T *list_iter = NULL;

    for (node = list_begin(wt_neigh_list); node != list_end(wt_neigh_list); node = list_next(node))
    {
        list_iter = (WT_NEIGHBOR_T*)list_node_data(node);
        if (list_iter->sync_status == sync_type)
        {
            return true;
        }
    }

    return false;
}

static void wakie_talke_nebor_list_device_free(void* data)
{
    osPoolFree (nebor_device_mempool, data);
}

void walkie_talkie_create_nebor_list()
{
    if (NULL == nebor_device_mempool)
    {
        nebor_device_mempool = osPoolCreate(osPool(nebor_device_mempool));
    }

    wt_neigh_list =  list_new(wakie_talke_nebor_list_device_free, NULL, NULL);
    ASSERT(wt_neigh_list,"create nebor list fail!")
}

void walkie_neigh_clear_list()
{
    list_clear(wt_neigh_list);
}
