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

/*****************************header include********************************/
#include <stdlib.h>

#include "bluetooth_bt_api.h"
#include "nvrecord_extension.h"

#if defined(IBRT)
#include "app_ibrt_voice_report.h"

#if defined(IBRT_UI)
#include "app_tws_ibrt_ui_test.h"
#include "app_ibrt_tws_ext_cmd.h"
#include "bts_core_if.h"
#endif
#endif

#if BLE_AUDIO_ENABLED
#include "ble_audio_core_api.h"
#include "bts_lea_callback_handler.h"
#endif

#include "bt_service.h"
#include "bt_service_dbg.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"
#include "bt_service_hci.h"
#include "bt_service_thread.h"
#if defined(BT_SVC_MODULE_BT_ENABLED)
#include "bts_bt_conn.h"
#include "bts_core_conn.h"
#include "bts_tws_conn.h"
#endif

/*********************external function declaration*************************/
extern void app_default_mode_init();
extern void app_ibrt_internal_stack_is_ready(void);

/************************private macro defination***************************/

/************************private type defination****************************/
typedef struct
{
    uint8_t inited;
} bt_svc_t;

/**********************private function declaration*************************/

/************************private variable defination************************/
bt_svc_t bt_svc = {0};

void bt_service_init(uint8_t app_type)
{
    if (bt_svc.inited)
    {
        return;
    }

    LOG_I("bts_version:%s", BTS_VERSION);

    bt_svc_base_buf_init();

    bt_svc_base_thread_init();

    bt_svc_base_hci_init();

    bt_svc_base_dbg_cmd_init();

#if BLE_AUDIO_ENABLED
    app_custom_ui_lea_ctx_init();
    ble_audio_core_init(app_type);
#endif

    app_default_mode_init();

//Because the UI notify if was not registered, TWS sm entry evt crashed.
// After decoupling the angle and IBRT macro, it can be removed
#if BT_SVC_MODULE_BT_ENABLED
    bts_bt_sink_init();
#endif

#if BT_SVC_MODULE_TWS_ENABLED
    bts_tws_init();
#endif
#if defined(BT_SVC_MODULE_BT_ENABLED)
    bts_core_common_init();
#endif

#ifndef BT_SVC_FW_PRODUCT_DONGLE
    app_ibrt_internal_stack_is_ready();
#endif
    bt_svc.inited = 1;
}

void bt_service_deinit(void)
{
    if (!bt_svc.inited)
    {
        return;
    }

    bt_svc_base_hci_deinit();

    bt_svc_base_thread_deinit();

    bt_svc_base_buf_deinit();

    bt_svc_base_dbg_cmd_deinit();

    bt_svc.inited = 0;
}
