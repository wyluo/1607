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

#ifndef __WALKIE_TALKIE_GROUP_H__
#define __WALKIE_TALKIE_GROUP_H__

#ifdef __cplusplus
extern "C" {
#endif

#define WALKIE_LEADER_GROUP_ID 0x0001

typedef struct
{
    uint16_t customer_config_ver;
    uint16_t wt_inline_ver;
    uint16_t leader_member_id;
    uint16_t equality_member_id;
    uint16_t equality_group_id;
    bool leader_group_enable;
}WT_GROUP_VER_INFO;

int8_t wt_group_quit(uint32_t network_id, uint16_t group_id);

int8_t wt_group_leave(uint32_t network_id, uint16_t group_id);

int8_t wt_group_enter(uint32_t network_id, uint16_t group_id);

bool wt_group_process(uint8_t evt, uint8_t *data, uint8_t data_len, uint8_t *addr);

void wt_group_init();

void wt_group_deinit();

int8_t wt_group_config(uint16_t group_id, WT_MEMBER_T *member_arr, uint8_t member_count, uint16_t ver);

WT_GROUP_VER_INFO *wt_group_get_ver_info();

bool wt_group_check(uint16_t group_id);

#ifdef __cplusplus
}
#endif

#endif
