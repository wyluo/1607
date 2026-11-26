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

#ifndef COEX_SERVICE_MAIN_H
#define COEX_SERVICE_MAIN_H

#include "net_defs.h"
#if defined(WIFI_BT_COEX_SERVICE)
#include "app_wifi_bt_coex_service_process.h"
#include "app_wifi_bt_coex_service_thread.h"
#include "app_wifi_bt_coex_cmd_to_wifi.h"
#include "app_wifi_status.h"
#ifdef WIFI_MODEM_COEX_ENABLE
#include "app_mdm_status.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum
{
    COEX_SRV_USER_WIFI = 0,
    COEX_SRV_USER_BT,
};

/*
 * brief: Implement a voting mechanism to initialize the coex service
 *
 * Wi-Fi and BT should call this interface sperately with its identifier
 * as a vote after initialization done.
 * BT vote will create the service thread and register the ts callback,
 * but the epta cmd will be postponed to send until Wi-Fi vote.
 *
 * @user: COEX_SRV_USER_WIFI, COEX_SRV_USER_BT
 */
void coex_service_init(uint8_t user);

/*
 * @brief: De-initialize the coex service
 *
 * Wi-Fi and BT should call this interface sperately with its identifier
 * before it closed.
 * BT vote will remove the ts callback in coex service and no more
 * epta cmd will be triggered.
 *
 * @user: COEX_SRV_USER_WIFI, COEX_SRV_USER_BT
 */
void coex_service_deinit(uint8_t user);

/*
 * @brief: Get coex_service_user_bitmap
 */
uint8_t coex_service_user_bitmap_get(void);

/*
 * @brief: Check if the coex service has been initialized
 *
 * @return true  - Service is initialized
 *         false - Service is not initialized
 */
bool coex_service_is_init(void);

#ifdef __cplusplus
}
#endif

#endif /* WIFI_BT_COEX_SERVICE */
#endif /* COEX_SERVICE_MAIN_H */