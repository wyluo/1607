/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#ifndef __APP_WIFI_STATUS_H__
#define __APP_WIFI_STATUS_H__

#ifdef WIFI_BT_COEX_SUPPORT

#ifdef __cplusplus
extern "C" {
#endif

void app_wifi_status_notify(uint8_t type, uint8_t dump_win);

void app_wifi_status_init(void);

void app_wifi_status_deinit(void);

#ifdef __cplusplus
}
#endif

#endif

#endif

