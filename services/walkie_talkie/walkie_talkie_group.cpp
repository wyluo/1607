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

#include "cmsis_os.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "list.h"
#include "string.h"
#include "walkie_talkie_dbg.h"

#include "walkie_talkie_ble_gap.h"
#include "walkie_talkie_config.h"
#include "walkie_talkie_neighbor_list.h"
#include "walkie_talkie_network_addr.h"
#include "walkie_talkie.h"
#include "walkie_talkie_build_network.h"
#ifdef WT_ROUTE_ENABLE
#include "walkie_talkie_route.h"
#endif
#include "walkie_talkie_group.h"

WT_GROUP_VER_INFO group_ver_info = {0, 0, 0, 0, WALKIE_LEADER_GROUP_ID};

static uint8_t wt_group_notify_complete(WT_GROUP_TYPE type)
{
    WT_NOTIFY_CUSTOM_DATA data;
    WT_MEMBER_T mem_arr[WALKIE_DEVICE_MAX];
    uint16_t member_id = 0;
    uint16_t group_id = 0;
    uint8_t count = 0;
    WT_NET_MEMBER_INFO *temp = NULL;

    if(type == WT_GROUP_LEAD)
    {
        member_id = group_ver_info.leader_member_id;
        group_id = WALKIE_LEADER_GROUP_ID;
    }
    else
    {
        member_id = group_ver_info.equality_member_id;
        group_id = group_ver_info.equality_group_id;
    }
    LOG_I("W-T-Group:g:%04x m:%04x ", group_id, member_id);
    for (uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        temp = NULL;
        if((member_id >> i) & 0x01)
        {
            temp = wt_network_get_member_info_by_short_addr(i);
            if(temp!=NULL)
            {
                memcpy(mem_arr[count++].addr, temp->addr, 6);
                DUMP8("%02x", mem_arr[count].addr, 6);
            }
        }
    }

    data.group_id = group_id;
    data.group_type = type;
    data.member_arr = mem_arr;
    data.member_count = count;
    data.group_ver = group_ver_info.customer_config_ver;
    data.data_len = 6 + count * sizeof(WT_MEMBER_T);
    wt_notify_custom_event_cb(WT_GROUP_ID, (uint8_t *)&data);

    return WT_NO_ERROR;
}

static inline uint8_t wt_group_update_route_dest(uint16_t member_id, bool sub_work_enable)
{
#ifdef WT_ROUTE_ENABLE
    return walkie_route_update_route_dest(member_id, sub_work_enable);
#else
    return 0;
#endif
}


WT_GROUP_VER_INFO *wt_group_get_ver_info()
{
    return &group_ver_info;
}

void wt_group_init()
{
    memset(&group_ver_info, 0, sizeof(WT_GROUP_VER_INFO));
}

void wt_group_deinit()
{
    memset(&group_ver_info, 0, sizeof(WT_GROUP_VER_INFO));
}

int8_t wt_group_quit(uint32_t network_id, uint16_t group_id)
{
    WT_NETWORK_INFO *info = wt_network_get_status();
    if(network_id != info->network_id)
    {
        return WT_NEWORK_ID_ERROR;
    }

    if(group_id != info->group_id)
    {
        return WT_GROUP_ID_ERROR;
    }

    LOG_I("W-T-Group:quit group:%x", group_id && group_id != 0);
    WT_GROUP_TYPE type = WT_GROUP_EQUALITY;
    if(WALKIE_LEADER_GROUP_ID == group_id)
    {
        uint8_t my_src = wt_white_list_get_my_short_addr();
        group_ver_info.wt_inline_ver = 0;
        group_ver_info.customer_config_ver += 1;
        group_ver_info.leader_member_id &= ~(1<<my_src);
        group_ver_info.leader_group_enable = false;
        type = WT_GROUP_LEAD;
        walkie_talkie_set_update_info(true, WT_GROUP_MEMBER_EVT);
        wt_group_notify_complete(type);
    }
    info->group_id = 0;
    info->group_status = false;
    info->member_id = 0;

    if(WALKIE_LEADER_GROUP_ID != group_id)
    {
        group_ver_info.equality_group_id = 0;
        group_ver_info.equality_member_id = 0;
    }
    wt_group_update_route_dest(info->member_id, false);

    return WT_NO_ERROR;
}

int8_t wt_group_leave(uint32_t network_id, uint16_t group_id)
{
    WT_NETWORK_INFO *info = wt_network_get_status();
    if(network_id != info->network_id)
    {
        return WT_NEWORK_ID_ERROR;
    }

    if(group_id != info->group_id)
    {
        return WT_GROUP_ID_ERROR;
    }

    LOG_I("W-T-Group:leave group:%x", group_id);
    info->group_status = false;
    wt_group_update_route_dest(info->member_id, false);
    return WT_NO_ERROR;
}

int8_t wt_group_enter(uint32_t network_id, uint16_t group_id)
{
    WT_NETWORK_INFO *info = wt_network_get_status();
    if(network_id != info->network_id)
    {
        return WT_NEWORK_ID_ERROR;
    }

    if((!(group_id == WALKIE_LEADER_GROUP_ID || group_id == group_ver_info.equality_group_id)) || group_id == 0)
    {
        return WT_GROUP_ID_ERROR;
    }

    LOG_I("W-T-Group:enter group:%x", group_id);
    info->group_id = group_id;
    info->group_status = true;
    info->member_id = group_ver_info.equality_member_id;
    if(group_id == WALKIE_LEADER_GROUP_ID)
    {
        info->member_id = group_ver_info.leader_member_id;
    }
    wt_group_update_route_dest(info->member_id, true);
    return WT_NO_ERROR;
}

int8_t wt_group_config(uint16_t group_id, WT_MEMBER_T *member_arr, uint8_t member_count, uint16_t ver)
{
    uint8_t short_addr;
    uint16_t member_id = 0;
    bool res = false;
    uint8_t my_src = wt_white_list_get_my_short_addr();

    if(member_arr == NULL || group_id == 0)
    {
        return WT_FUNC_PARAM_ERROR;
    }

    for (uint8_t i = 0; i < member_count; i++)
    {
        short_addr = wt_white_list_get_short_addr_by_addr(member_arr[i].addr);
        member_id |= 0x0001 << short_addr;
        if(short_addr == my_src)
        {
            res = true;
        }
    }

    if(group_id == WALKIE_LEADER_GROUP_ID)
    {
        group_ver_info.customer_config_ver = ver;
        group_ver_info.wt_inline_ver = 0;
        group_ver_info.leader_member_id = member_id;
        group_ver_info.leader_group_enable = res;
    }
    else
    {
        if(res)
        {
            group_ver_info.equality_member_id = member_id;
            group_ver_info.equality_group_id = group_id;
        }
        else
        {
            group_ver_info.equality_member_id = 0;
            group_ver_info.equality_group_id = 0;
        }
    }

    LOG_I("W-T-Group:group_id:%04x, mem_id:%04x", group_id, member_id);
    if(group_id == wt_network_get_status()->group_id)
    {
        if(res)
        {
            wt_network_get_status()->member_id = member_id;
            wt_network_get_status()->group_id = group_id;
        }
        else
        {
            wt_network_get_status()->member_id = 0;
            wt_network_get_status()->group_id = 0;
            wt_network_get_status()->group_status = false;
        }
        wt_group_update_route_dest(member_id, wt_network_get_status()->group_status);
    }
    walkie_talkie_set_update_info(true, WT_GROUP_MEMBER_EVT);
    return 0;
}

bool wt_group_process(uint8_t evt, uint8_t *data, uint8_t data_len, uint8_t *addr)
{
    if(evt == WT_GROUP_MEMBER_EVT)
    {
        uint16_t first_ver = (data[0] << 8) | data[1];
        uint16_t second_ver = (data[2] << 8) | data[3];
        uint16_t remote_member_id = (data[4] << 8) | data[5];
        if(first_ver > group_ver_info.customer_config_ver || \
            (first_ver == group_ver_info.customer_config_ver && second_ver > group_ver_info.wt_inline_ver))
        {
            uint8_t my_src = wt_white_list_get_my_short_addr();
            WT_NETWORK_INFO *info = wt_network_get_status();
            group_ver_info.wt_inline_ver = second_ver;
            group_ver_info.customer_config_ver = first_ver;
            group_ver_info.leader_member_id = remote_member_id;
            if(group_ver_info.leader_group_enable)
            {
                wt_group_notify_complete(WT_GROUP_LEAD);
            }
            if(remote_member_id & (1 << my_src))
            {
                group_ver_info.leader_group_enable = true;
            }
            else
            {
                group_ver_info.leader_group_enable = false;
            }
            if(info->group_id == WALKIE_LEADER_GROUP_ID)
            {
                if(!group_ver_info.leader_group_enable)
                {
                    info->group_status = false;
                    info->member_id = 0;
                    info->group_id = 0;
                }
                else
                {
                    info->member_id = remote_member_id;
                }
                wt_group_update_route_dest(remote_member_id, wt_network_get_status()->group_status);
            }
            return true;
        }
    }
    return false;
}

bool wt_group_check(uint16_t group_id)
{
    if((group_id == WALKIE_LEADER_GROUP_ID && group_ver_info.leader_group_enable)||
        group_id == group_ver_info.equality_group_id)
    {
        return true;
    }
    return false;
}