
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

#ifndef __WALKIE_TALKIE_NEIGHBOR_H__
#define __WALKIE_TALKIE_NEIGHBOR_H__

#include "list.h"
#include "cmsis_os.h"

typedef enum
{
    DEVICE_IS_IDLE,
    DEVICE_PA_SYNCHRONIZING,
    DEVICE_PA_SYNCHRONIZED,
    DEVICE_BIS_SYNCHRONIZING,
    DEVICE_BIS_SYNCHRONIZED,
} DEVICE_SYNC_STATUS_E;

typedef struct
{
    uint8_t actv_idx;
    uint8_t device_id;
    uint8_t address[6];
    DEVICE_SYNC_STATUS_E sync_status;
} WT_NEIGHBOR_T;

#define SYNC_TO_PA     1
#define SYNC_TO_BIS    2

void walkie_talkie_create_nebor_list();

uint8_t walkie_talkie_nebor_list_size();

bool walkie_talkie_nebor_list_contains_device(const WT_NEIGHBOR_T* device);

bool walkie_talkie_add_dev_into_nebor_list(const WT_NEIGHBOR_T* device);

bool walkie_talkie_remove_neighbor_from_list(uint8_t device_id);

void walkie_talkie_update_nebor_sync_status(uint8_t device_id,DEVICE_SYNC_STATUS_E status);

void walkie_talkie_get_nebor_list(uint8_t* outbuf,uint8_t* nebor_count);

bool walkie_talkie_is_addr_nebor_synced(const uint8_t *addr,uint8_t sync_type);

bool walkie_talkie_is_device_nebor_synced(uint8_t device_id,uint8_t sync_type);

void walkie_talkie_gen_nebor_list_view(uint8_t *neb_lst_buf,uint16_t length);

uint8_t walkie_talkie_get_device_id_by_addr(const uint8_t* addr);

bool walkie_talkie_update_nebor_device_id(const uint8_t* addr,uint8_t device_id);

bool walkie_talkie_any_nebor_synchronizing(uint8_t sync_type);

uint8_t* walkie_talkie_get_device_addr_by_id(uint8_t device_id);

void walkie_talkie_get_nebor_info(uint8_t **addr_list, uint8_t *list_len);

void walkie_neigh_clear_list();

uint8_t walkie_talkie_get_nebor_count();

void walkie_talkie_dump_nebor_table();
#endif /* __WALKIE_TALKIE_NEIGHBOR_H__ */
