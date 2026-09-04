/***************************************************************************
 *
 * Copyright 2024-2029 BES.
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
/**
 ****************************************************************************************
 * @addtogroup Findmy
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#ifndef __FINDMY_CONFIG_H__
#define __FINDMY_CONFIG_H__

#include "kfifo.h"
#include "bt_common_define.h"
#include "nvrecord_extension.h"
#include "app_ble_findmy.h"
#include "ble_core_common.h"
#ifdef __cplusplus
extern "C" {
#endif

#define FINDMY_FW_VER_MAJOR_NO                (1)
#define FINDMY_FW_VER_MINOR_NO                (0)
#define FINDMY_FW_VER_REVISION_NO             (01)

#define FINDMY_PRO_VER_MAJOR_NO                (1)
#define FINDMY_PRO_VER_MINOR_NO                (0)
#define FINDMY_PRO_VER_REVISION_NO             (00)

#define FINDMY_CAPABILITY                     (FINDMY_SUPPORT_SOUND_MAKER | FINDMY_SUPPORT_MOTION_DETECTOR| \
                                               FINDMY_SUPPORT_SN_LOOKUP_BY_BLE)

typedef struct
{
    bool     motionDectEnable;
    bool     playSoundEnable;
    bool     snLkByBleEnable;
    uint8_t  maxConn;
} findmy_config_t;

uint8_t *findmy_get_product_data(void);

uint8_t *findmy_get_category(void);

void findmy_get_user_info(ble_findmy_dev_info_t *info);

enum findmy_battery_state findmy_get_battery_state(void);

BLE_ADV_TX_POWER_LEVEL_E findmy_get_adv_tx_pwr_level(void);

bool findmy_get_pairing_status(void);

void findmy_enter_pairing_mode(void);

void findmy_exit_pairing_mode(void);

void findmy_add_test_cmd_table(void);

void findmy_enable_sn_read_handler(void);

void findmy_disable_sn_read_handler(void);

void findmy_enable_motion_detector(void);

void findmy_disable_motion_detector(void);

uint32_t findmy_get_fw_version(void);

uint32_t findmy_get_pro_version(void);

void findmy_play_sound(void);

void findmy_stop_sound(void);

#ifdef __cplusplus
}
#endif

#endif //__FINDMY_H__
