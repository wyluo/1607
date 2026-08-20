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

#ifndef __BT_COEX_EVENT_H__
#define __BT_COEX_EVENT_H__

#include "btapp.h"
#include "app_bt.h"

#define COEX_BT_LINK_ACTIVE_MODE     0x00
#define COEX_BT_LINK_SNIFF_MODE      0x02

typedef struct {
    bool is_used;
    bt_bdaddr_t remote_addr;
    bool acl_connected_state;
    bool link_active_mode;
    uint8_t a2dp_streaming_state;
    uint8_t hfp_call_state;
    uint8_t sco_state;
    bool ibrt_link_state;
} bt_mobile_link_state_t;

#ifdef __cplusplus
extern "C" {
#endif

void app_bt_coex_adapter_init(void);

void app_bt_coex_adapter_get_sink_status(uint8_t *data);

void app_bt_coex_adapter_get_ibrt_status(uint8_t *data);

#if defined(BT_SOURCE)
void app_bt_coex_adapter_get_src_status(uint8_t *data);

void app_bt_src_coex_adapter_init(void);
#endif

void app_bt_coex_adapter_get_ibrt_status(uint8_t *data);

void app_bt_coex_adapter_get_page_state(uint8_t *data);

#ifdef __IAG_BLE_INCLUDE__
void app_ble_coex_get_status(uint8_t *data);

void app_ble_coex_adapter_init(void);
#endif

#ifdef __cplusplus
}
#endif

#endif