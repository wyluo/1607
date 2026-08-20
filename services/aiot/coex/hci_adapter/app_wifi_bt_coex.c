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
#ifdef WIFI_BT_COEX_HCI
#include <stdio.h>
#include "stdlib.h"
#include "hal_trace.h"
#include "app_wifi_bt_coex_service_thread.h"
#include "app_wifi_bt_coex_service_process.h"
#include "app_wifi_bt_coex.h"
enum
{
    COEX_SRV_USER_WIFI = 0,
    COEX_SRV_USER_BT,
};
extern void coex_service_deinit(uint8_t user);
extern void coex_service_init(uint8_t user);

uint32_t g_bt_stat;
void wifi_bt_coex_hci_send_bt_stat(uint32_t bt_stat)
{
    g_bt_stat = bt_stat;

    app_wifi_bt_ts_request(APP_BT_COEX_CMD, (uint8_t *)&g_bt_stat, sizeof(uint32_t));
    return;
}

void wifi_bt_coex_hci_init(void)
{
    coex_service_init(COEX_SRV_USER_BT);
    return;
}

void wifi_bt_coex_hci_deinit(void)
{
    coex_service_deinit(COEX_SRV_USER_BT);
    return;
}

#endif
