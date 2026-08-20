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
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "app_utils.h"

#include "walkie_talkie_unit_test.h"
#include "walkie_talkie_ble_gap.h"
#include "walkie_talkie.h"
#include "walkie_talkie_dbg.h"
#include "app_bt_media_manager.h"
#include "walkie_talkie_utils.h"

#define APP_WT_MAX_ADV_DATA_LEN            (251)
#define APP_WT_SEND_DATA_INTERVAL          (200)

#define WT_UT_LOG_T                        "W-T-UT"

#define SEND_DATA_LENGTH       128

static uint8_t save_per_sync_dev_id = 0;

void wt_test_start_adv(uint8_t cmd_len, uint8_t *cmd_param)
{
    walkie_adv_start(NULL, 0);
}

void wt_test_stop_adv(uint8_t cmd_len, uint8_t *cmd_param)
{
    walkie_adv_stop();
}

void wt_test_update_adv_prim_cfg(uint8_t cmd_len, uint8_t *cmd_param)
{
    walkie_update_adv_prim_cfg(0x50,0x50);
}

void wt_test_update_adv_period_cfg(uint8_t cmd_len, uint8_t *cmd_param)
{
    walkie_update_adv_period_cfg(0x36,0x36);
}

void wt_test_start_scan(uint8_t cmd_len, uint8_t *cmd_param)
{
    walkie_scan_start();
}

void wt_test_stop_scan(uint8_t cmd_len, uint8_t *cmd_param)
{
    walkie_scan_stop();
}

void wt_test_set_scan_param_1m(uint8_t cmd_len, uint8_t *cmd_param)
{
    walkie_update_scan_param_1m(64,64);
}

void wt_test_stop_per_sync(uint8_t cmd_len, uint8_t *cmd_param)
{
    walkie_per_sync_stop(save_per_sync_dev_id);
}

