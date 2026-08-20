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
#include "cmsis_os.h"
#include "hal_trace.h"
#include "list.h"
#include "walkie_talkie_dbg.h"
#include "walkie_talkie_route.h"
#include "walkie_talkie_neighbor_list.h"
#include "walkie_talkie_ble_gap.h"
#include "walkie_talkie_config.h"
#include "walkie_talkie.h"
#include "walkie_talkie_network_addr.h"
#include "walkie_talkie_build_network.h"

#define WALKIE_GENERATE_GROUP_ADDR(tran, dest)      (((tran) << 4) | dest)
#define WALKIE_GENERATE_TRANS_ADDR(group_addr)      (((group_addr)&0xf0)>>4)
#define WALKIE_GENERATE_DEST_ADDR(group_addr)      ((group_addr)&0x0f)

walkie_route_item_t wt_route_list[WALKIE_DEVICE_MAX];
//uint8_t wt_route_ver[(WALKIE_DEVICE_MAX * WALKIE_DEVICE_MAX  + 7) / 8];
uint8_t wt_local_route_dest[WALKIE_DEVICE_MAX - 1];
uint8_t wt_local_route_dest_len = 0;

void walkie_print_route_table(void)
{
    LOG_I("W-T-Route:route table:");
    LOG_I("next,hop,dest,qua:");

    for ( uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if(wt_route_list[i].hop_count != 0)
        {
            LOG_D("[%2x,%d,%2x,%d]",
                wt_route_list[i].next_hop_addr, wt_route_list[i].hop_count, wt_route_list[i].dest_addr, wt_route_list[i].quality);
        }
    }
}

walkie_route_item_t* walkie_lookup_route_table(const uint8_t dst_addr)
{
    if(dst_addr >= WALKIE_DEVICE_MAX)
    {
        return NULL;
    }

    if(wt_route_list[dst_addr].hop_count != 0)
    {
        return &wt_route_list[dst_addr];
    }
    return NULL;
}

/**
 ****************************************************************************************
 * @brief return current device route table
 *
 * @param[out] route_path         Length Address fromat
 * @param[out] route_path_len
 ****************************************************************************************
 */
void walkie_route_get_table(uint8_t *route_table,uint8_t *route_table_len)
{
    *route_table_len = 0;
    route_table[*route_table_len]=wt_white_list_get_my_short_addr();
    *route_table_len += 1;

    for ( uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if(wt_route_list[i].hop_count != 0)
        {
            route_table[(*route_table_len)++] = WALKIE_GENERATE_GROUP_ADDR(wt_route_list[i].hop_count, wt_route_list[i].dest_addr);
            route_table[(*route_table_len)++] = wt_route_list[i].next_hop_addr;
            route_table[(*route_table_len)++] = wt_route_list[i].quality;
        }
    }
    //LOG_D("W-T-Route: route table dataLen is %x ,my_device_id=%x",*route_table_len,route_table[0]);
}

uint8_t walkie_route_get_path_by_address(
    uint8_t *route_path, uint8_t cur_hop,uint8_t origin_addr,uint8_t *dest_addr,uint8_t nums, bool type)
{
    walkie_route_item_t *iter;
    uint8_t len = 0;
    if(type == true)
    {
        uint8_t new_hop = cur_hop + 1;
        route_path[len++] = WALKIE_GENERATE_GROUP_ADDR(new_hop, origin_addr);
    }

    for (uint8_t i = 0; i < nums; i++)
    {
        iter = walkie_lookup_route_table(dest_addr[i]);
        if(iter!=NULL && (iter->hop_count + cur_hop <= WALKIE_ROUTE_HOP_MAX_COUNT))
        {
            route_path[len++] = WALKIE_GENERATE_GROUP_ADDR(iter->next_hop_addr, iter->dest_addr);
        }
    }

    return len;
}

int walkie_route_del_item_entry(uint8_t next_hop_addr)
{
    //walkie_route_item_t* dst_network = walkie_lookup_route_table(next_hop_addr);
    uint8_t del_item_num=0;

    if(next_hop_addr >= WALKIE_DEVICE_MAX)
    {
        return -1;
    }

    for( uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if(wt_route_list[i].hop_count != 0 && wt_route_list[i].next_hop_addr==next_hop_addr)
        {
            LOG_E("W-T-Route:del route item:hop:%d trans:%d dest:%d",
                wt_route_list[i].hop_count, wt_route_list[i].next_hop_addr, wt_route_list[i].dest_addr);
            ++del_item_num;
            wt_route_list[i].hop_count = 0;
            wt_route_list[i].dest_addr = 0xff;
            wt_route_list[i].next_hop_addr = 0xff;
        }
    }
#if WALKIE_ROUTE_DEBUG_ENABLE
    walkie_print_route_table();
#endif

    return del_item_num;
}

void walkie_route_del_item_entry_by_dest(uint8_t dest)
{
    if(dest >= WALKIE_DEVICE_MAX || wt_route_list[dest].hop_count==0)
    {
        return ;
    }

    LOG_E("W-T-Route:del route item dest:hop:%d trans:%d dest:%d", \
            wt_route_list[dest].hop_count, wt_route_list[dest].next_hop_addr, wt_route_list[dest].dest_addr);
    wt_route_list[dest].hop_count = 0;

    wt_route_list[dest].dest_addr = 0xff;
    wt_route_list[dest].next_hop_addr = 0xff;
    walkie_talkie_set_update_info(true, WT_ROUTE_EVT);
#if WALKIE_ROUTE_DEBUG_ENABLE
    walkie_print_route_table();
#endif
}

/**
 ****************************************************************************************
 * @brief Add nodes to the table.
 *
 * @param[in] trans_addr
 * @param[in] dest_addr
 * @param[in] hop_count hop_count already plus 1
 ****************************************************************************************
 */
bool walkie_route_add_item_entry(const uint8_t trans_addr,const uint8_t dest_addr,uint8_t hop_count, uint8_t device_id, uint8_t quality)
{

    if(trans_addr >= WALKIE_DEVICE_MAX || dest_addr >= WALKIE_DEVICE_MAX)
    {
        LOG_E("W-T-Route:err,short addr is invaild trans:%x,dest:%x", trans_addr, dest_addr);
        return false;
    }

    if ( hop_count > WALKIE_ROUTE_HOP_MAX_COUNT)
    {
        if(trans_addr == wt_route_list[dest_addr].next_hop_addr)
        {
            LOG_E("W-T-Route:err,hop cannot exceed %d,cur hop is %d",WALKIE_ROUTE_HOP_MAX_COUNT,hop_count);
            walkie_route_del_item_entry_by_dest(dest_addr);
        }
        return false;
    }
    wt_route_list[dest_addr].quality = quality;
    if(wt_route_list[dest_addr].hop_count == hop_count &&
        wt_route_list[dest_addr].next_hop_addr == trans_addr)
    {
        return false;
    }
    else
    {
        wt_route_list[dest_addr].hop_count = hop_count;
        wt_route_list[dest_addr].next_hop_addr = trans_addr;
        wt_route_list[dest_addr].dest_addr = dest_addr;
    }

    LOG_D("W-T-Route:null, add route item: hop:%d next:%d dest:%d",hop_count, trans_addr, dest_addr);
#if WALKIE_ROUTE_DEBUG_ENABLE
    walkie_print_route_table();
#endif
    return true;
}

/**
 ****************************************************************************************
 * @brief Add neighbor nodes to the table.
 *
 * @param[in] next hop address
 * @param[in] destination network address
 ****************************************************************************************
 */
static uint8_t walkie_update_route_table(const uint8_t trans_addr,uint8_t dest_addr,uint8_t hop_count, uint8_t device_id, uint8_t quality)
{
    // First check whether the destination network exists in the routing tabl
    uint8_t new_hop = hop_count + 1;

    // Add new network
    if (wt_route_list[dest_addr].hop_count == 0)
    {
        //LOG_I("W-T-Route:dst addr does not exist,add it trans_addr =%x,dest_addr=%x",trans_addr,dest_addr);
        return !walkie_route_add_item_entry(trans_addr, dest_addr, new_hop, device_id, quality);
    }

    if(trans_addr >= WALKIE_DEVICE_MAX || dest_addr >= WALKIE_DEVICE_MAX)
    {
        LOG_E("W-T-Route:err,update short addr is invaild trans:%x,dest:%x", trans_addr, dest_addr);
        return 3;
    }

    if(new_hop > WALKIE_ROUTE_HOP_MAX_COUNT)
    {
        if(trans_addr == wt_route_list[dest_addr].next_hop_addr)
        {
            LOG_E("W-T-Route:update hop exceed %x",WALKIE_ROUTE_HOP_MAX_COUNT);
            walkie_route_del_item_entry_by_dest(dest_addr);
        }
        return 2;
    }
    wt_route_list[dest_addr].quality = quality;
    if (wt_route_list[dest_addr].next_hop_addr == trans_addr)
    {
        wt_route_list[dest_addr].hop_count = hop_count + 1;
        return 0;
    }
    else
    {
        if ((hop_count + 1) < wt_route_list[dest_addr].hop_count)
        {
            wt_route_list[dest_addr].hop_count = hop_count + 1;
            wt_route_list[dest_addr].next_hop_addr = trans_addr;
            return 0;
        }
        return 3;
    }
}

uint16_t walkie_route_get_next_all_dest(uint8_t next_addr)
{
    uint16_t res = 0;
    for ( uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if(wt_route_list[i].hop_count != 0 && wt_route_list[i].next_hop_addr == next_addr)
        {
            res |= 0x0001 << wt_route_list[i].dest_addr;
        }
    }
    return res;
}

/**
 ****************************************************************************************
 * @brief Add Neighbor node' table to the local table.
 *
 * @param[in] neigh_node_addr
 ****************************************************************************************
 */
// Length - addr(xx:xx:xx:xx:xx:xx) hop_count
bool walkie_route_add_route_table_info(const uint8_t* route_info,uint16_t route_info_len, uint8_t device_id)
{
    uint16_t offset = 0;
    uint8_t trans_addr;
    bool res = false;
    uint8_t my_src_id = wt_white_list_get_my_short_addr();
    uint16_t dest_list = 0;
    uint16_t data_dest_list = 0;

    if (route_info == NULL)
    {
        return false;
    }

    trans_addr = route_info[offset++];

    if(wt_route_list[trans_addr].hop_count != 1)
    {
        return res;
    }

    dest_list = walkie_route_get_next_all_dest(trans_addr);

    while(offset < route_info_len)
    {
        uint8_t hop = (route_info[offset] & 0xf0) >> 4;
        uint8_t dest_addr = route_info[offset++] & 0x0f;
        uint8_t remote_next_addr = route_info[offset++];
        uint8_t quality = route_info[offset++];
        quality = quality * wt_route_list[trans_addr].quality / 100;
        if(my_src_id != remote_next_addr && my_src_id != dest_addr)
        {
            if(walkie_update_route_table(trans_addr, dest_addr, hop, device_id, quality) == 0)
            {
                res = true;
            }
        }
        else if(my_src_id == remote_next_addr && wt_route_list[dest_addr].hop_count)
        {
            if(wt_route_list[dest_addr].next_hop_addr == trans_addr)
            {
                walkie_route_del_item_entry_by_dest(dest_addr);
            }
        }
        data_dest_list |= 0x0001 << dest_addr;
    }

    for (uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if((dest_list & (0x0001 << i)) >
                (data_dest_list & (0x0001 << i)) )
        {
            if(i != trans_addr)
            {
                LOG_I("W-T-Route: rel dest %d", i);
                walkie_route_del_item_entry_by_dest(i);
            }
        }
    }

#if WALKIE_ROUTE_DEBUG_ENABLE
    if(res)
    {
        TRACE(0,"W-T-Route: route table info:");
        DUMP8("%02x ",route_info, route_info_len);
    }
#endif

    return res;
}

void walkie_route_path_info_init(walkie_route_path_info_t* route_path_ptr,uint8_t *data,uint8_t data_len)
{
    route_path_ptr->hop = WALKIE_GENERATE_TRANS_ADDR(data[0]);
    route_path_ptr->nums = data_len - 1;
    route_path_ptr->origin_addr = WALKIE_GENERATE_DEST_ADDR(data[0]);
    if(data_len == 1)
    {
        route_path_ptr->group_addrs = NULL;
    }
    route_path_ptr->group_addrs = &data[1];
}

// index: min 0
// return value: 0x0 tran_node, 0x01 dest_node, 0xff unknown_node
uint8_t walkie_route_get_device_type(walkie_route_path_info_t *route_path, uint8_t index)
{
    uint8_t my_src_id = wt_white_list_get_my_short_addr();
    uint8_t res = 0;

    if(route_path==NULL)
    {
        return res;
    }


    if(my_src_id == WALKIE_GENERATE_DEST_ADDR( route_path->group_addrs[index]))
    {
        res |= 0x10;
    }

    if(my_src_id == WALKIE_GENERATE_TRANS_ADDR( route_path->group_addrs[index]))
    {
        res |= 0x01;
    }

    return res;
}

void walkie_route_clear_table()
{
    for (uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        wt_route_list[i].hop_count = 0;
    }
}

void walkie_route_table_reset()
{
    for (uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        wt_route_list[i].hop_count = 0;
        wt_route_list[i].dest_addr = 0xff;
        wt_route_list[i].next_hop_addr = 0xff;
    }
}

uint32_t walkie_route_get_dest_by_route_path(walkie_route_path_info_t *route_path)
{
    uint8_t type = 0xff;
    uint32_t res = 0x00;
    uint16_t dest = 0;

    for (size_t i = 0; i < route_path->nums; i++)
    {
        type = walkie_route_get_device_type(route_path, i);
        if(type == 0x11)
        {
            res |= 0x10;
        }
        else if(type == 0x01)// trans
        {
            res |= 0x01;
            dest |= (0x01 << (WALKIE_GENERATE_DEST_ADDR(route_path->group_addrs[i])));
        }
    }
#if WALKIE_ROUTE_DEBUG_ENABLE
    LOG_I("W-T-Route: get dest: %04x", dest);
#endif
    res |= (dest<<16);
    return res;
}

uint8_t *walkie_route_get_route_dest(uint8_t *len)
{
    if(len != NULL)
    {
        *len = wt_local_route_dest_len;
    }

    return wt_local_route_dest;
}

uint8_t walkie_route_update_route_dest(uint16_t member_id, bool sub_work_enable)
{
    uint8_t count = 0;

    for (size_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if(wt_route_list[i].hop_count)
        {
            if (sub_work_enable == false || \
                ((member_id >> wt_route_list[i].dest_addr) & 1))
            {
                wt_local_route_dest[count++] = wt_route_list[i].dest_addr;
            }
        }
    }

    wt_local_route_dest_len = count;
    return count;
}

void walkie_route_set_quality(uint8_t dest, uint8_t quality)
{
    if(dest >= WALKIE_DEVICE_MAX)
    {
        return ;
    }
    wt_route_list[dest].quality = quality;
    for (uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if(wt_route_list[i].hop_count != 0 &&
            wt_route_list[i].next_hop_addr == dest &&
            wt_route_list[i].dest_addr != dest)
        {
            if(quality != 0)
            {
                wt_route_list[i].quality = wt_route_list[i].quality * quality / wt_route_list[dest].quality;
            }
            else
            {
                wt_route_list[i].quality = 0;
            }
        }
    }
}