/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#ifndef __WALKIE_TALKIE_BUILD_NETWORK_H__
#define __WALKIE_TALKIE_BUILD_NETWORK_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    WALKIE_TALKIE_NET_NONE = 0,
    WALKIE_TALKIE_NET_UNACTIVE,
    WALKIE_TALKIE_NET_ACTIVE,
    WALKIE_TALKIE_BUILDING,
    WALKIE_TALKIE_QUITING,
} WT_NETWORK_STATUS_E;

typedef enum
{
    WT_NW_TYPE_TWO,
    WT_NW_TYPE_MULTIPLE,
    WT_NW_TYPE_PUBLIC,
} WT_NETWORK_MODE;

typedef enum
{
    WT_NO_ERROR,
    WT_NEWORK_ID_ERROR,
    WT_GROUP_ID_ERROR,
    WT_STATUS_ERROR,
    WT_INIT_ERROR,
    WT_LIST_SPACE_ERROR,
    WT_LIST_ADD_ERROR,
    WT_LIST_ALREADY_EXIST,
    WT_FUNC_PARAM_ERROR,
} WT_NET_ERROR_CODE;

typedef enum
{
    WT_BUILD_NETWORK,
    WT_KEY_BUILD_NETWORK,
    WT_CONFIRM_NETWORK,
    WT_REBUILD_NETWORK,
    WT_QUIT_NETWORK,
    WT_RESUME_NETWORK,
    WT_PAUSE_NETWORK,
} WT_CHANGE_NETWORK_REASON;

typedef struct
{
    WT_CHANGE_NETWORK_REASON reason;
    WT_NETWORK_STATUS_E network_status;
    WT_NETWORK_MODE network_mode;
    uint16_t group_id;
    bool group_status;
    uint32_t network_id;
    uint8_t network_leader[6];
    uint8_t key;
    uint16_t member_id;
    uint8_t product_id[30];
    uint8_t product_id_len;
} WT_NETWORK_INFO;

typedef struct
{
    uint8_t addr[6];
    uint8_t short_addr;
    bool dev_enable;
    uint8_t actv_idx;
    uint8_t device_id;
    bool belong_same_net;
    bool is_update;
} WT_NET_MEMBER_INFO;

typedef enum
{
    WT_CB_QUIT_START,
    WT_CB_BUILD_START,
    WT_CB_CONFIRM_START,
    WT_CB_PUBLIC_START,
    WT_CB_PUBLIC_END,
}WT_BUILD_NET_EVENT;

typedef bool (*WT_APP_DEV_DISC_CB_T)(uint8_t *dev_addr, uint8_t *invite_code);

typedef void (*WT_BUILD_NET_CB)(WT_BUILD_NET_EVENT evt, void *data);

WT_NET_ERROR_CODE wt_network_build(WT_NETWORK_MODE mode, int8_t min_rssi, uint8_t *invite_code);

int8_t wt_network_build_by_key(int8_t min_rssi, uint8_t wt_link_key);

int8_t wt_network_build_confirm(const uint8_t *device_list, uint8_t device_list_len);

void wt_network_build_cancel(uint8_t mode);

WT_NET_ERROR_CODE wt_network_rebuild(WT_NETWORK_MODE mode,const uint8_t *device_list, uint8_t device_list_len, const uint8_t *leader_addr);

WT_NET_ERROR_CODE wt_network_quit(uint32_t network_id);

WT_NET_ERROR_CODE wt_network_pause(uint32_t network_id);

int8_t wt_network_resume(uint32_t network_id);

void wt_network_route_enable(bool flag);

int8_t wt_network_into_public();

int8_t wt_network_exit_public();

uint8_t wt_network_get_online_member_count();

WT_NET_ERROR_CODE wt_network_get_online_member_info(WT_NET_MEMBER_INFO *member, uint8_t *member_nums);

WT_NET_MEMBER_INFO *wt_network_get_member_info_by_short_addr(uint8_t short_addr);

WT_NETWORK_INFO *wt_network_get_status();

WT_NETWORK_MODE wt_network_mode_get();

bool wt_network_verify(uint8_t *data);

const uint8_t* wt_white_list_get_addr_by_short_addr(uint8_t src_idx);

uint8_t wt_white_list_get_short_addr_by_addr(const uint8_t *addr);

uint8_t wt_white_list_get_my_short_addr();

void wt_register_dev_discovery_cb(WT_APP_DEV_DISC_CB_T func);

uint8_t wt_white_list_get_event_data(uint8_t evt, uint8_t *data, void *param1, void *param2);

uint8_t wt_white_list_init(const char *product_id);

uint8_t wt_white_list_notify_complete(uint16_t res);

bool wt_white_list_write_controller(void);

uint8_t wt_white_list_get_ctrl_header();

void wt_white_list_print(void);

void wt_build_process(uint8_t evt, uint8_t *data, uint8_t data_len, uint8_t *addr);

void wt_register_net_cb(WT_BUILD_NET_CB func);

void wt_network_quit_complete(uint8_t res);

void wt_white_clear_list();

void wt_white_list_deinit();

uint8_t wt_network_get_member_count();

bool wt_network_set_member_actv_idx(uint8_t short_addr, uint8_t actv_idx);

void wt_network_mark_member_belong_same_network(uint8_t short_addr,bool res);

#ifdef __cplusplus
}
#endif

#endif
