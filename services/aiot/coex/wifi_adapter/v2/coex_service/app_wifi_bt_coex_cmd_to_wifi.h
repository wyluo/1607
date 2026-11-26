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

#ifndef __APP_WIFI_BT_COEX_CMD_TO_AIOT_WIFI_H__
#define __APP_WIFI_BT_COEX_CMD_TO_AIOT_WIFI_H__

#ifdef WIFI_BT_COEX_SUPPORT

#ifdef __cplusplus
extern "C" {
#endif

void app_bt_status_notify_handle(uint8_t *data, uint32_t len);

void app_wifi_status_notify_handle(uint8_t *data, uint32_t len);

void app_mdm_status_notify_handle(uint8_t *data, uint32_t len);

void app_bt_coex_param_reconfig(void);

#ifdef __cplusplus
}
#endif

#endif

#endif