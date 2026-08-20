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
#ifdef __IAG_BLE_INCLUDE__
#include "stdlib.h"
#include "hal_trace.h"
#include "bluetooth_ble_api.h"
#include "app_wifi_bt_coex.h"
#include "app_bt_coex_adapter.h"

static uint8_t ble_coex_status = 0;
static uint8_t connected_num = 0;
/*
* bit 0:BLE_COEX_EVENT_LINK_CONNECTED           0：Has links connected
*                                               1：No links connected
* bit 1:BLE_COEX_EVENT_ADV_CHANGE               0:adv stop   1:adv start
* bit 2:BLE_COEX_EVENT_SCAN_CHANGE              0:scan stop  1:scan start
* bit 3-7:reserve
*/

void app_ble_coex_adapter_global_handle(ble_event_t *event, void *param)
{
    uint8_t evt_type = event->evt_type;
    uint8_t pre_ble_coex_status = ble_coex_status;
    uint coex_type = BT_BLE_COEX_EVENT_END;
    switch (evt_type)
    {
        case BLE_LINK_CONNECTED_EVENT:
            ble_coex_status |= 0x01;
            connected_num++;
            coex_type = BLE_COEX_EVENT_LINK_CONNECTED;
            break;

        case BLE_DISCONNECT_EVENT:
            if (--connected_num == 0)
            {
                ble_coex_status &= 0xfe;
                coex_type = BLE_COEX_EVENT_LINK_CONNECTED;
            }
            break;

        case BLE_ADV_STARTED_EVENT:
            ble_coex_status |= 0x02;
            coex_type = BLE_COEX_EVENT_ADV_CHANGE;
            break;

        case BLE_ADV_STOPPED_EVENT:
            ble_coex_status &= 0xfd;
            coex_type = BLE_COEX_EVENT_ADV_CHANGE;
            break;

        case BLE_SCAN_STARTED_EVENT:
            ble_coex_status |= 0x04;
            coex_type = BLE_COEX_EVENT_SCAN_CHANGE;
            break;

        case BLE_SCAN_STOPPED_EVENT:
            ble_coex_status &= 0xfb;
            coex_type = BLE_COEX_EVENT_SCAN_CHANGE;
            break;
        default:
            break;
    }
    if (pre_ble_coex_status !=  ble_coex_status)
    {
        wifi_bt_coex_ts_request(coex_type, 0, false);
    }
}

void app_ble_coex_get_status(uint8_t *data)
{
    *data = ble_coex_status;
}

void app_ble_coex_adapter_init(void)
{
    bes_ble_gap_core_register_global_handler(app_ble_coex_adapter_global_handle);
}

#endif
