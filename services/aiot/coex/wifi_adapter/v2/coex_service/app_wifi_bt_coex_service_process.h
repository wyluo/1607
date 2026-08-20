/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef __APP_WIFI_BT_COEX_SERVICE_PROCESS_H__
#define __APP_WIFI_BT_COEX_SERVICE_PROCESS_H__

#ifdef WIFI_BT_COEX_SUPPORT

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

void app_wifi_bt_ts_init(void);
void app_wifi_bt_ts_deinit(void);
#ifdef __cplusplus
}
#endif

#endif

#endif
