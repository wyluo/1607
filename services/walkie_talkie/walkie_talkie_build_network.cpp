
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

#include "walkie_talkie_config.h"
#include "walkie_talkie_neighbor_list.h"
#include "walkie_talkie_network_addr.h"
#include "walkie_talkie.h"
#include "walkie_talkie_build_network.h"
#include "walkie_talkie_audio.h"

#ifdef WT_ROUTE_ENABLE
#include "walkie_talkie_route.h"
#endif

#ifdef WT_SUB_NETWORK_ENABLE
#include "walkie_talkie_group.h"
#endif

#define WT_CTRL_ROUTE_DYNAMIC_SWITCH 0x10

WT_NET_MEMBER_INFO wt_member_list[WALKIE_DEVICE_MAX];
uint8_t wt_member_list_nums = 0;
uint8_t src_id = 0xff;
static WT_APP_DEV_DISC_CB_T walkie_talkie_notify_custom_find_dev_cb = NULL;
static WT_BUILD_NET_CB walkie_talkie_net_cb = NULL;
static uint8_t walkie_ctrl_header = 0;
static uint8_t invite_num[9];
static uint8_t confirm_supple_data[9];

static WT_NETWORK_INFO walkie_talkie_cur_network=
{
    .reason = WT_QUIT_NETWORK,
    .network_status = WALKIE_TALKIE_NET_NONE,
    .network_mode = WT_NW_TYPE_MULTIPLE,
    .group_id = 0,
    .group_status = false,
    .network_id = 0,
    .network_leader =  {0,0,0,0,0,0},
    .key = 0,
    .member_id = 0,
    .product_id = {0},
    .product_id_len = 0,
};

static void wt_white_list_ctrl_reset()
{
#ifdef WT_SUB_NETWORK_ENABLE
    walkie_ctrl_header |= WT_CTRL_GROUP_BIT;
    wt_group_init();
#endif

#ifdef WT_ROUTE_ENABLE
    if((walkie_ctrl_header & WT_CTRL_ROUTE_DYNAMIC_SWITCH)==0)
    {
        walkie_ctrl_header |= WT_CTRL_ROUTE_BIT;
    }
    walkie_ctrl_header &= ~WT_CTRL_ROUTE_DYNAMIC_SWITCH;
#endif

    LOG_I("W-T-Network: cur ctrl header %x", walkie_ctrl_header);
}

uint8_t wt_network_get_member_count()
{
    return wt_member_list_nums;
}

void wt_white_clear_list()
{
    for (uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        wt_member_list[i].actv_idx = 0xff;
        wt_member_list[i].device_id = 0xff;
        wt_member_list[i].dev_enable = false;
        wt_member_list[i].short_addr = 0xff;
        wt_member_list[i].belong_same_net = false;
        wt_member_list[i].is_update = false;
        memset(wt_member_list[i].addr, 0, 6);
    }
    wt_member_list_nums = 0;
}

void wt_register_net_cb(WT_BUILD_NET_CB func)
{
    walkie_talkie_net_cb = func;
}

bool wt_white_list_write_controller(void)
{
    walkie_bdaddr_t wt[WALKIE_DEVICE_MAX];
    uint8_t i = 0;
    const uint8_t *local_addr = walkie_get_local_ble_addr();

    if(wt_network_get_status()->network_status != WALKIE_TALKIE_BUILDING)
    {
        LOG_I("W-T-Network: White list can only be written in building status");
        return false;
    }

    if(walkie_get_adv_status() || walkie_get_scan_status())
    {
        walkie_adv_stop();
        walkie_scan_stop();
        return false;
    }
    for (i = 0; i < wt_member_list_nums; i++)
    {
        memcpy(wt[i].addr, wt_member_list[i].addr, 6);
        wt[i].addr_type = 0;
        if(memcmp(local_addr, wt_member_list[i].addr, 6) == 0)
        {
            src_id = i;
            LOG_I("W-T-Network: my src id: 0x%0x", src_id);
        }
    }

    walkie_set_scan_type(3);//GAPM_SCAN_TYPE_SEL_OBSERVER
    walkie_add_device_to_list(wt,i);
    return true;
}

uint8_t wt_white_list_notify_complete(uint16_t res)
{
    WT_NOTIFY_CUSTOM_DATA data;
    uint8_t addr_list[WALKIE_DEVICE_MAX * 6];
    uint8_t wt_i = 0;

    for ( uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if(wt_member_list[i].short_addr != 0xff)
        {
            memcpy(&addr_list[wt_i], wt_member_list[i].addr, 6);
            wt_i += 6;
        }
    }

    data.reason = walkie_talkie_cur_network.reason;
    data.result = (uint8_t)res;
    data.network_id = walkie_talkie_cur_network.network_id;
    data.white_list_len = wt_i;
    memcpy(data.leader_address, walkie_talkie_cur_network.network_leader, 6);
    data.white_list = addr_list;
    if(confirm_supple_data[0] != 0)
    {
        data.supplement_data_len = 8;
        data.supplement_data = &confirm_supple_data[1];
    }
    else
    {
        data.supplement_data_len = 0;
        data.supplement_data = NULL;
    }
    data.data_len = 14 + wt_i + data.supplement_data_len;

    wt_notify_custom_event_cb(WT_NETWORK_ID, (uint8_t *)&data);

    return WT_NO_ERROR;
}

uint8_t wt_white_list_init(const char *product_id)
{
    wt_white_clear_list();
    walkie_talkie_cur_network.product_id_len = strlen(product_id);
    memcpy(walkie_talkie_cur_network.product_id, product_id, walkie_talkie_cur_network.product_id_len);
    LOG_I("W-T-Network: %s white list init success! %d", walkie_talkie_cur_network.product_id, walkie_talkie_cur_network.product_id_len);

    return WT_NO_ERROR;
}

void wt_white_list_deinit()
{
    wt_white_clear_list();
    walkie_talkie_cur_network.network_id = 0;
    walkie_talkie_cur_network.network_status = WALKIE_TALKIE_NET_NONE;
    walkie_talkie_cur_network.reason = WT_QUIT_NETWORK;
    walkie_talkie_cur_network.group_id = 0;
    walkie_talkie_cur_network.group_status = false;
}

static uint8_t wt_white_list_add_list_info(const uint8_t *wt_white_list_info, uint8_t wt_white_list_info_len)
{
    uint8_t wait_join_nums = wt_white_list_info_len / 6;
    uint8_t wait_dest_info[WALKIE_DEVICE_MAX * 6] = {0};
    int res = 0;
    const uint8_t *local_addr = walkie_get_local_ble_addr();
    uint8_t maxIndex = 0;
    uint8_t temp[6];

    if(wait_join_nums > WALKIE_DEVICE_MAX || (wt_white_list_info_len % 6))
    {
        LOG_I("W-T-Network: info_len too long");
        return 1;
    }

    memcpy(wait_dest_info, wt_white_list_info, wt_white_list_info_len);

    for (res = 0; res < wait_join_nums; res++)
    {
        if(memcmp(local_addr, &wait_dest_info[res*6], 6) == 0)
        {
            break;
        }
    }
    if(res == wait_join_nums)
    {
        ASSERT(res < WALKIE_DEVICE_MAX, "W-T-Network: exceed MAX member");
        memcpy(&wait_dest_info[wait_join_nums*6], local_addr, 6);
        wait_join_nums++;
        LOG_I("W-T-Network: join local addr success");
    }

    for (uint8_t i = 0; i < wait_join_nums - 1; i++)
    {
        maxIndex = i;
        for (uint8_t j = i + 1; j < wait_join_nums; j++)
        {
            res = memcmp(&wait_dest_info[j * 6], &wait_dest_info[maxIndex * 6], 6);
            if(res > 0)
            {
                maxIndex = j;
            }
            else if(res == 0)
            {
                LOG_W("W-T-Network: init white list error!!! Duplicate device address");
                DUMP8("%02x ", &wait_dest_info[i * 6], 6);
            }
        }
        if(maxIndex != i)
        {
            memcpy(temp, &wait_dest_info[i * 6], 6);
            memcpy(&wait_dest_info[i * 6], &wait_dest_info[maxIndex * 6], 6);
            memcpy(&wait_dest_info[maxIndex * 6], temp, 6);
        }
    }

    wt_member_list_nums = wait_join_nums;

    LOG_I("W-T-Network: true join nums %d", wt_member_list_nums);
    for(uint8_t i = 0; i < wt_member_list_nums ; i++)
    {
        memcpy(wt_member_list[i].addr, &wait_dest_info[i*6], 6);
        DUMP8("%2x ",wt_member_list[i].addr, 6);
    }
    return 0;
}

uint8_t wt_white_list_get_short_addr_by_addr(const uint8_t *addr)
{
    uint8_t res = 0;

    if(addr == NULL)
    {
        return 0xfe;
    }

    for ( res = 0; res < WALKIE_DEVICE_MAX; res++)
    {
        if(memcmp(wt_member_list[res].addr, addr, 6)==0)
        {
            return res;
        }
    }
    return 0xfd;
}

const uint8_t* wt_white_list_get_addr_by_short_addr(uint8_t src_idx)
{
    if(src_idx >= WALKIE_DEVICE_MAX)
        return NULL;

    return wt_member_list[src_idx].addr;
}

uint8_t wt_white_list_get_my_short_addr()
{
    if(walkie_talkie_cur_network.network_mode == WT_NW_TYPE_PUBLIC)
    {
        return 0;
    }
    return src_id;
}

uint8_t wt_white_list_get_event_data(uint8_t evt, uint8_t *data, void *param1, void *param2)
{
    uint8_t len = 0;

    if(evt == WT_BUILD_EVT)
    {
        data[len++] = walkie_talkie_cur_network.network_mode;
        data[len++] = walkie_talkie_cur_network.product_id_len;
        for (uint8_t i = 0; i < walkie_talkie_cur_network.product_id_len; i++)
        {
            data[len++] = walkie_talkie_cur_network.product_id[i];
        }
        for (uint8_t i = 0; i < 9; i++)
        {
            data[len++] = invite_num[i];
        }
    }
    else if(evt == WT_KEY_BUILD_EVT)
    {
        data[len++] = walkie_talkie_cur_network.key;
    }
    else if(evt == WT_CONFIRM_EVT)
    {
        const uint8_t *local_addr=walkie_talkie_cur_network.network_leader;
        uint8_t *p1 = (uint8_t *)param1;
        uint8_t *p2 = (uint8_t *)param2;
        if(wt_member_list_nums == 0)
        {
            return len;
        }

        if(p1 != NULL && *p1 != 0)
        {
            data[len++] = *p1;
            memcpy(&data[len], p2, *p1);
            confirm_supple_data[0] = *p1;
            memcpy(&confirm_supple_data[1], p2, *p1);
            len += *p1;
        }
        else
        {
            data[len++] = confirm_supple_data[0];
            memcpy(&data[len], &confirm_supple_data[1], confirm_supple_data[0]);
            len += confirm_supple_data[0];
        }

        memcpy(&data[len], local_addr, 6);
        len += 6;

        for(uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
        {
            if(wt_member_list[i].short_addr != 0xff)
            {
                memcpy(&data[len], wt_member_list[i].addr, 6);
                len += 6;
            }
        }
    }
    else
    {
        LOG_I("W-T-Network: evt not exist");
    }

    return len;
}

uint8_t wt_white_list_get_ctrl_header()
{
    return walkie_ctrl_header;
}

static void wt_network_id_calculate(void *data)
{
    uint8_t temp_network[]= {0,0,0,0};
    for (uint8_t i = 0; i < wt_member_list_nums; i++)
    {
        temp_network[0] += wt_member_list[i].addr[0];
        temp_network[1] += wt_member_list[i].addr[1];
        temp_network[2] += wt_member_list[i].addr[2];
        temp_network[3] += wt_member_list[i].addr[3];
        wt_member_list[i].short_addr = i;
    }
    temp_network[0] *= walkie_talkie_cur_network.network_mode == WT_NW_TYPE_MULTIPLE ? 1 : 2;
    temp_network[1] *= walkie_talkie_cur_network.network_mode == WT_NW_TYPE_MULTIPLE ? 1 : 2;
    temp_network[2] *= walkie_talkie_cur_network.network_mode == WT_NW_TYPE_MULTIPLE ? 1 : 2;
    temp_network[3] *= walkie_talkie_cur_network.network_mode == WT_NW_TYPE_MULTIPLE ? 1 : 2;

    walkie_talkie_cur_network.network_id = (temp_network[0]<<24) | (temp_network[1]<<16) | (temp_network[2]<<8) | temp_network[3];
}

WT_NETWORK_INFO *wt_network_get_status()
{
    return &walkie_talkie_cur_network;
}

int8_t wt_network_resume(uint32_t network_id)
{
    WT_NOTIFY_CUSTOM_DATA data;

    if(walkie_talkie_cur_network.network_status != WALKIE_TALKIE_NET_ACTIVE ||
        walkie_talkie_cur_network.reason == WT_RESUME_NETWORK)
    {
        LOG_I("W-T-Network:enter func error state: %d reason:%d",
            walkie_talkie_cur_network.network_status, walkie_talkie_cur_network.reason);
        return WT_STATUS_ERROR;
    }

    walkie_talkie_set_recv_audio(true);
    walkie_talkie_cur_network.reason = WT_RESUME_NETWORK;

    data.data_len = 14;
    data.result = 0;
    data.reason = WT_RESUME_NETWORK;
    data.network_id = walkie_talkie_cur_network.network_id;
    data.white_list_len = 0;
    memcpy(data.leader_address, walkie_talkie_cur_network.network_leader, 6);
    data.white_list = NULL;
    data.supplement_data_len = 0;
    data.supplement_data = NULL;

#ifdef CHIP_BEST1502X
#else
    walkie_talkie_start_capture();
#endif
    wt_notify_custom_event_cb(WT_NETWORK_ID, (uint8_t *)&data);

    return WT_NO_ERROR;
}

WT_NET_ERROR_CODE wt_network_pause(uint32_t network_id)
{
    WT_NOTIFY_CUSTOM_DATA data;

    if(walkie_talkie_cur_network.network_status != WALKIE_TALKIE_NET_ACTIVE ||
        walkie_talkie_cur_network.reason == WT_PAUSE_NETWORK)
    {
        LOG_I("W-T-Network:leave func error state: %d reason:%d",
            walkie_talkie_cur_network.network_status, walkie_talkie_cur_network.reason);
        return WT_STATUS_ERROR;
    }

    walkie_talkie_set_recv_audio(false);
    walkie_talkie_cur_network.reason = WT_PAUSE_NETWORK;

    data.data_len = 14;
    data.result = 0;
    data.reason = WT_PAUSE_NETWORK;
    data.network_id = walkie_talkie_cur_network.network_id;
    data.white_list_len = 0;
    memcpy(data.leader_address, walkie_talkie_cur_network.network_leader, 6);
    data.white_list = NULL;
    data.supplement_data_len = 0;
    data.supplement_data = NULL;

#ifdef CHIP_BEST1502X
#else
    walkie_talkie_stop_capture();
#endif

    wt_notify_custom_event_cb(WT_NETWORK_ID, (uint8_t *)&data);

    return WT_NO_ERROR;
}

WT_NET_ERROR_CODE wt_network_quit(uint32_t network_id)
{
    LOG_I("W-T-Network: quit state start");
    walkie_talkie_cur_network.reason = WT_QUIT_NETWORK;
    walkie_talkie_cur_network.network_status = WALKIE_TALKIE_QUITING;
    walkie_talkie_set_recv_audio(false);
    walkie_talkie_cur_network.group_id = 0;
    walkie_talkie_cur_network.group_status = false;

    walkie_talkie_stop_capture();

    walkie_talkie_net_cb(WT_CB_QUIT_START, NULL);
    LOG_I("W-T-Network: quit state end");
    return WT_NO_ERROR;
}

void wt_network_quit_complete(uint8_t res)
{
    WT_NOTIFY_CUSTOM_DATA data;

    LOG_I("W-T-Network: quit complete %d", res);

    data.reason = WT_QUIT_NETWORK;
    data.network_id = walkie_talkie_cur_network.network_id;
    data.white_list_len = 0;
    data.result = res;
    memcpy(data.leader_address, walkie_talkie_cur_network.network_leader, 6);
    data.white_list = NULL;
    data.supplement_data_len = 0;
    data.supplement_data = NULL;
    confirm_supple_data[0] = 0;
    invite_num[0] = 0;
    data.data_len = sizeof(WT_NOTIFY_CUSTOM_DATA)+data.supplement_data_len+data.white_list_len-2;

    if(!res)
    {
        memset(walkie_talkie_cur_network.network_leader, 0, 6);
        walkie_talkie_cur_network.network_id = 0;
        walkie_ctrl_header = 0;
        walkie_talkie_cur_network.network_status = WALKIE_TALKIE_NET_NONE;
        wt_white_clear_list();
    }
    wt_notify_custom_event_cb(WT_NETWORK_ID, (uint8_t *)&data);
}

void wt_network_route_enable(bool flag)
{
#ifdef WT_ROUTE_ENABLE
    if(walkie_talkie_cur_network.network_status != WALKIE_TALKIE_NET_NONE)
    {
        return ;
    }

    if(flag)
    {
        walkie_ctrl_header |= WT_CTRL_ROUTE_BIT;
    }
    else
    {
        walkie_ctrl_header &= ~WT_CTRL_ROUTE_BIT;
    }
    walkie_ctrl_header |= WT_CTRL_ROUTE_DYNAMIC_SWITCH;
    LOG_I("W-T-Network: route dynamic swicth %d", flag);
#endif
}

WT_NET_ERROR_CODE wt_network_build(WT_NETWORK_MODE mode, int8_t min_rssi, uint8_t *invite_code)
{
    LOG_I("W-T-Network: build start");
    if(walkie_talkie_cur_network.network_status != WALKIE_TALKIE_NET_NONE)
    {
        LOG_I("W-T-Network: error state: %d",walkie_talkie_cur_network.network_status);
        return WT_STATUS_ERROR;
    }

    walkie_talkie_cur_network.network_mode = mode;
    walkie_talkie_cur_network.network_status = WALKIE_TALKIE_BUILDING;
    walkie_talkie_set_recv_audio(false);
    walkie_talkie_cur_network.reason = WT_BUILD_NETWORK;
    walkie_talkie_cur_network.group_id = 0;
    walkie_talkie_cur_network.network_id = 0;
    wt_member_list_nums = 0;

    walkie_set_scan_type(2);
    walkie_set_scan_rssi(min_rssi);
    if(invite_code == NULL)
    {
        invite_num[0] = 0;
        memset(invite_num + 1, 0, 8);
    }
    else
    {
        invite_num[0] = 1;
        memcpy(invite_num + 1, invite_code, 8);
    }
    wt_white_list_ctrl_reset();
    walkie_talkie_net_cb(WT_CB_BUILD_START, NULL);

    return WT_NO_ERROR;
}

int8_t wt_network_build_by_key(int8_t min_rssi, uint8_t wt_link_key)
{
    if(walkie_talkie_cur_network.network_status != WALKIE_TALKIE_NET_NONE)
    {
        LOG_I("W-T-Network: error state: %d",walkie_talkie_cur_network.network_status);
        return WT_STATUS_ERROR;
    }

    walkie_talkie_cur_network.network_mode = WT_NW_TYPE_MULTIPLE;
    walkie_talkie_cur_network.network_status = WALKIE_TALKIE_BUILDING;
    walkie_talkie_set_recv_audio(false);
    walkie_talkie_cur_network.reason = WT_KEY_BUILD_NETWORK;
    walkie_talkie_cur_network.group_id = 0;
    walkie_talkie_cur_network.group_status = false;
    walkie_talkie_cur_network.network_id = 0;
    walkie_talkie_cur_network.key = wt_link_key;
    wt_member_list_nums = 0;

    walkie_set_scan_type(2);
    walkie_set_scan_rssi(min_rssi);
    wt_white_list_ctrl_reset();
    walkie_talkie_net_cb(WT_CB_BUILD_START, NULL);

    return WT_NO_ERROR;
}

static int8_t wt_network_build_confirm_passive(const uint8_t *device_list, uint8_t device_list_len)
{
    uint8_t dev_nums = device_list_len / 6;

    if(device_list == NULL || dev_nums < 1)
    {
        TRACE(0,"W-T-Network: confirm- device list is confirm");
        return WT_FUNC_PARAM_ERROR;
    }

    if(walkie_talkie_cur_network.network_status != WALKIE_TALKIE_BUILDING)
    {
        TRACE(0,"W-T-Network: confirm- cur network state is not building");
        return WT_STATUS_ERROR;
    }
    wt_white_clear_list();
    wt_white_list_add_list_info(device_list, device_list_len);
    wt_network_id_calculate(NULL);
    walkie_talkie_set_recv_audio(true);
    walkie_talkie_cur_network.group_id = 0;

    if(walkie_talkie_cur_network.reason != WT_REBUILD_NETWORK)
    {
        walkie_talkie_cur_network.reason = WT_CONFIRM_NETWORK;
    }

    LOG_I("W-T-Network: cur network_id %x",walkie_talkie_cur_network.network_id);
    DUMP8("%02x ", walkie_talkie_cur_network.network_leader, 6);
    walkie_talkie_net_cb(WT_CB_CONFIRM_START, NULL);
    return WT_NO_ERROR;
}

int8_t wt_network_build_confirm(const uint8_t *device_list, uint8_t device_list_len)
{
    const uint8_t *loacl_addr = walkie_get_local_ble_addr();
    memcpy(walkie_talkie_cur_network.network_leader, loacl_addr, 6);
    wt_network_build_confirm_passive(device_list, device_list_len);

    LOG_I("[%s][%d] %d ", __func__, __LINE__, walkie_talkie_cur_network.reason);
    DUMP8("%02x ", walkie_talkie_cur_network.network_leader, 6);
    if(walkie_talkie_cur_network.network_leader != NULL)
    {
        DUMP8("%2x ", walkie_talkie_cur_network.network_leader, 6);
    }
    return WT_NO_ERROR;
}

WT_NET_ERROR_CODE wt_network_rebuild(WT_NETWORK_MODE mode,const uint8_t *device_list, uint8_t device_list_len,const uint8_t *leader_addr)
{
    if(device_list == NULL || device_list_len < 6)
    {
        LOG_I("W-T-Network: recovery- device list is confirm");
        return WT_FUNC_PARAM_ERROR;
    }

    if(walkie_talkie_cur_network.network_status != WALKIE_TALKIE_NET_NONE)
    {
        LOG_I("W-T-Network: recovery- cur network state is not WALKIE_TALKIE_NET_NONE");
        return  WT_STATUS_ERROR;
    }

    if(leader_addr != NULL)
    {
        memcpy(walkie_talkie_cur_network.network_leader, leader_addr, 6);
    }
    wt_white_clear_list();
    wt_white_list_add_list_info(device_list, device_list_len);
    walkie_set_scan_type(2);

    walkie_talkie_cur_network.network_status = WALKIE_TALKIE_BUILDING;
    walkie_talkie_set_recv_audio(true);
    walkie_talkie_cur_network.network_mode = mode;
    walkie_talkie_cur_network.reason = WT_REBUILD_NETWORK;
    walkie_talkie_cur_network.group_id = 0;

    wt_white_list_ctrl_reset();
    wt_network_id_calculate(NULL);
    walkie_talkie_net_cb(WT_CB_CONFIRM_START, NULL);

    LOG_I("W-T-Network: recovery network param complete ,network_id: %x",walkie_talkie_cur_network.network_id);
    return WT_NO_ERROR;
}

void wt_network_build_cancel(uint8_t mode)
{
    walkie_talkie_cur_network.network_status = WALKIE_TALKIE_NET_NONE;
    walkie_ctrl_header = 0;
    walkie_adv_stop();
    walkie_scan_stop();

    wt_white_clear_list();
    walkie_neigh_clear_list();
}

uint8_t wt_network_get_online_member_count()
{
    uint8_t res = 0;
    for (uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if(wt_member_list[i].dev_enable == true)
        {
            res += 1;
        }
    }

    return res;
}

WT_NET_ERROR_CODE wt_network_get_online_member_info(WT_NET_MEMBER_INFO *member, uint8_t *member_nums)
{
    *member_nums = 0;
    if(member == NULL)
    {
        return WT_FUNC_PARAM_ERROR;
    }
    for (uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if(wt_member_list[i].dev_enable == true)
        {
            member[*member_nums].dev_enable = wt_member_list[i].dev_enable;
            member[*member_nums].device_id = wt_member_list[i].device_id;
            memcpy(member[*member_nums].addr, wt_member_list[i].addr, 6);
            member[*member_nums].short_addr = wt_member_list[i].short_addr;
            member[*member_nums].actv_idx =  wt_member_list[i].actv_idx;
            member[*member_nums].belong_same_net = wt_member_list[i].belong_same_net;
            *member_nums += 1;
        }
    }
    return WT_NO_ERROR;
}

bool wt_network_set_member_actv_idx(uint8_t short_addr, uint8_t actv_idx)
{
    if(short_addr < WALKIE_DEVICE_MAX)
    {
        wt_member_list[short_addr].actv_idx = actv_idx;
        wt_member_list[short_addr].device_id = actv_idx - WALKIE_DEVICE_ID_BASE;
        return true;
    }
    return false;
}

WT_NET_MEMBER_INFO *wt_network_get_member_info_by_short_addr(uint8_t short_addr)
{
    if(short_addr < WALKIE_DEVICE_MAX)
    {
        return &wt_member_list[short_addr];
    }
    return NULL;
}

WT_NETWORK_MODE wt_network_mode_get()
{
    return walkie_talkie_cur_network.network_mode;
}

int8_t wt_network_into_public()
{
    LOG_I("W-T-Network: enter public. network status=%d", walkie_talkie_cur_network.network_status);
    if(walkie_talkie_cur_network.network_status == WALKIE_TALKIE_NET_NONE)
    {
        walkie_talkie_cur_network.network_status = WALKIE_TALKIE_NET_ACTIVE;
        walkie_talkie_set_recv_audio(true);
        walkie_talkie_cur_network.network_mode = WT_NW_TYPE_PUBLIC;
        walkie_ctrl_header = WT_CTRL_PUBLIC_BIT;
        walkie_set_audio_streaming_adv_type(WALKIE_GAP_PER_ADV);
        walkie_set_scan_type(2);
        walkie_talkie_net_cb(WT_CB_PUBLIC_START, NULL);
    }
    else
    {
        return WT_STATUS_ERROR;
    }
    return WT_NO_ERROR;
}

int8_t wt_network_exit_public()
{
    LOG_I("W-T-Network: quit public. network status=%d", walkie_talkie_cur_network.network_status);
    if(walkie_talkie_cur_network.network_status != WALKIE_TALKIE_NET_ACTIVE)
    {
        LOG_I("W-T-Network: quit public status error");
        return WT_STATUS_ERROR;
    }
    if(!(walkie_ctrl_header & WT_CTRL_PUBLIC_BIT))
    {
        LOG_I("W-T-Network: cur network is not public NET");
        return WT_INIT_ERROR;
    }
    wt_network_quit(walkie_talkie_cur_network.network_id);
    return WT_NO_ERROR;
}

void wt_build_process(uint8_t evt, uint8_t *data, uint8_t data_len, uint8_t *addr)
{
    const uint8_t *local_addr = walkie_get_local_ble_addr();
    if(walkie_talkie_cur_network.network_status != WALKIE_TALKIE_BUILDING)
    {
        return ;
    }
    LOG_I("W-T-SVC: building evt %x ",evt);
    if(evt == WT_BUILD_EVT && walkie_talkie_cur_network.reason == WT_BUILD_NETWORK)
    {
        uint8_t len = 0;
        uint8_t mode = data[len++];
        uint8_t product_id_len = data[len++];   
        if(product_id_len == walkie_talkie_cur_network.product_id_len 
            && (memcmp(&data[len], walkie_talkie_cur_network.product_id, product_id_len) == 0))
        {
            len += product_id_len;
            if(walkie_talkie_notify_custom_find_dev_cb != NULL && mode == walkie_talkie_cur_network.network_mode)
            {
                uint8_t *invite_code = NULL;
                if(data[len++] == 1)
                {
                    invite_code = &data[len];
                }
                walkie_talkie_notify_custom_find_dev_cb(addr, invite_code);
            }
        }
    }
    else if(evt == WT_KEY_BUILD_EVT && walkie_talkie_cur_network.reason == WT_KEY_BUILD_NETWORK)
    {
        uint8_t key = data[0];
        if(walkie_talkie_notify_custom_find_dev_cb != NULL && key == walkie_talkie_cur_network.key)
        {
            walkie_talkie_notify_custom_find_dev_cb(addr, NULL);
        }
    }
    else if(evt == WT_CONFIRM_EVT && \
            (walkie_talkie_cur_network.reason == WT_BUILD_NETWORK || walkie_talkie_cur_network.reason == WT_KEY_BUILD_NETWORK))
    {
        uint8_t offset = 0;
        uint8_t supple_len = data[offset++];
        offset += supple_len;
        if(memcmp(&data[offset], local_addr, 6)!= 0)
        {
            for (uint8_t i = offset + 6; i < data_len; i+=6)
            {
                if(memcmp(local_addr, &data[i], 6) == 0)
                {
                    memcpy(walkie_talkie_cur_network.network_leader, &data[offset], 6);
                    confirm_supple_data[0] = supple_len;
                    memcpy(&confirm_supple_data[1], &data[1], supple_len);
                    memset(invite_num, 0, 9);
                    wt_network_build_confirm_passive(&data[offset+6], data_len-6-offset);
                    break;
                }
            }
        }
    }
}

void wt_register_dev_discovery_cb(WT_APP_DEV_DISC_CB_T func)
{
    walkie_talkie_notify_custom_find_dev_cb = func;
}

bool wt_network_verify(uint8_t *data)
{
    uint32_t network_id = data[3]<<24 | data[2]<<16 | data[1]<<8 | data[0];
    if(network_id == walkie_talkie_cur_network.network_id
        && data[4] == walkie_ctrl_header
        && walkie_talkie_cur_network.network_status == WALKIE_TALKIE_NET_ACTIVE)
    {
        if(data[4] & WT_CTRL_PUBLIC_BIT)
        {
            if(data[5] == walkie_talkie_cur_network.product_id_len 
                && memcmp(&data[6], walkie_talkie_cur_network.product_id, data[5]))
            {
                return true;
            }
            return false;
        }
        else
        {
            return true;
        }
    }
    return false;
}

void wt_network_mark_member_belong_same_network(uint8_t short_addr, bool res)
{
    if(res!=wt_member_list[short_addr].belong_same_net)
    {
        LOG_I("W-T-Network: sa %d,%d", short_addr, res);
    }
    wt_member_list[short_addr].belong_same_net = res;
}