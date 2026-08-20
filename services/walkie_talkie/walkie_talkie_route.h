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

#ifndef __WALKIE_TALKIE_ROUTE_H__
#define __WALKIE_TALKIE_ROUTE_H__

//Maximum forwarding times allowed for walkie talkie
#define WALKIE_ROUTE_HOP_MAX_COUNT 4

#define WALKIE_ROUTE_DEBUG_ENABLE 0

#ifdef __cplusplus
extern "C" {
#endif

// LTV format
typedef struct
{
    uint8_t dest_short_addr;
    uint8_t hop_count;
} walkie_route_info_t;

typedef struct
{
    uint8_t dest_addr;
    uint8_t hop_count;
    uint8_t next_hop_addr;
    uint8_t quality;
} walkie_route_item_t;

typedef struct
{
    uint8_t hop;
    uint8_t origin_addr;
    uint8_t* group_addrs;
    uint8_t nums;
} walkie_route_path_info_t;

void walkie_print_route_table(void);

walkie_route_item_t* walkie_lookup_route_table(const uint8_t dst_addr);

walkie_route_info_t* walkie_route_find_dst_addr_path(const uint8_t* dst_addr);

int walkie_route_del_item_entry(uint8_t next_hop_addr);

bool walkie_route_add_item_entry(const uint8_t trans_addr,const uint8_t dest_addr,uint8_t hop_count, uint8_t device_id, uint8_t quality);

bool walkie_route_add_route_table_info(const uint8_t* route_info,uint16_t route_info_len, uint8_t device_id);

void walkie_route_path_info_init(walkie_route_path_info_t* route_path_ptr,uint8_t *data,uint8_t data_len);

void walkie_route_table_reset();

void walkie_route_clear_table();

uint8_t walkie_route_get_device_type(walkie_route_path_info_t *route_path, uint8_t index);

void walkie_route_get_table(uint8_t *route_table,uint8_t *route_table_len);

uint8_t walkie_route_get_path_by_address(uint8_t *route_path, uint8_t cur_hop,uint8_t origin_addr,uint8_t *dest_addr,uint8_t nums, bool type);

uint8_t *walkie_route_get_route_dest(uint8_t *len);

uint8_t walkie_route_update_route_dest(uint16_t member_id, bool sub_work_enable);

uint16_t walkie_route_get_next_all_dest(uint8_t next_addr);

void walkie_route_del_item_entry_by_dest(uint8_t dest);

uint32_t walkie_route_get_dest_by_route_path(walkie_route_path_info_t *route_path);

void walkie_route_set_quality(uint8_t dest, uint8_t quality);
#ifdef __cplusplus
}
#endif

#endif /* __WALKIE_TALKIE_ROUTE_H__ */

