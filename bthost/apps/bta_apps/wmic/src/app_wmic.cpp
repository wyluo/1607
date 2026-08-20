/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "app_wmic.h"

#include "cmsis_os2.h"
#include "hal_trace.h"

#include "sep_codec_config.h"

#if defined (BLE_HOST_SUPPORT) || defined (__GATT_OVER_BR_EDR__)
#ifdef CFG_APP_DATAPATH_SERVER
#include "app_datapaths.h"
#endif
#endif

#ifdef CFG_APP_DATAPATH_CLIENT
#include "app_datapathc.h"
#endif

#ifdef BLE_HOST_SUPPORT
#include "app_ble_mgr.h"
#include "app_ble_ota.h"
#include "app_ble_tota.h"
#include "app_ble_dis.h"
#endif

#ifndef TRACE
#define TRACE(attr, str, ...)   TR_INFO(attr, str, ##__VA_ARGS__)
#endif

#define APP_APPEARANCE_VALUE_WMIC   (0x0881)

void app_bta_init(void)
{
#ifdef BLE_HOST_SUPPORT
    app_ble_mgr_init(APP_APPEARANCE_VALUE_WMIC);
#endif /* BLE_HOST_SUPPORT */

#if defined (BLE_HOST_SUPPORT) || defined (__GATT_OVER_BR_EDR__)

#ifdef CFG_APP_DATAPATH_CLIENT
    app_datapathc_init();
#endif

#ifdef CFG_APP_DATAPATH_SERVER
    app_datapaths_init();
#endif /* CFG_APP_DATAPATH_SERVER */

#if (defined(BES_OTA) || defined(BES_OTA_BASIC)) && !defined(OTA_OVER_TOTA_ENABLED) && !defined(NUTTX_BLE_OTA)
    app_ble_ota_init();
#endif

#if defined (BLE_TOTA_ENABLED)
    app_ble_tota_init();
#endif

#if defined (BLE_DIP_ENABLE)
    app_ble_dis_init();
#endif

#endif /* BLE_HOST_SUPPORT || __GATT_OVER_BR_EDR__*/

    bta_sep_codec_config_init();
}

