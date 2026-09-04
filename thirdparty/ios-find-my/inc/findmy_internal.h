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
#ifndef __FINDMY_INTERNAL_H__
#define __FINDMY_INTERNAL_H__

#include "hal_trace.h"

#include "bt_if.h"
#include "app_bt.h"
#include "bes_gap_api.h"
#include "nvrecord_ble.h"
#include "app_ble_adv.h"
#include "bta_ble_api.h"

#ifdef IBRT
#include "app_tws_ibrt.h"
#include "app_ibrt_conn_evt.h"
#endif

#ifdef BT_DIP_SUPPORT
#include "dip_api.h"
#include "nvrecord_bt.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define FINDMY_VERSION                        (0x20000)
#define FINDMY_NETWORK_ID                     (0x01)
#define FINDMY_BLE_MAX_CONN_NUM               (3)

#define FINDMY_PRODUCT_DATA_LEN               (8)
#define FINDMY_ACCESSORY_CATEGORY_LEN         (8)
#define FINDMY_MANU_NAME_LEN                  (64)
#define FINDMY_MODEL_NAME_LEN                 (64)
#define FINDMY_SW_SN_LEN                      (16)

#define FINDMY_FW_VER_MAJOR_NO_OFFSET         (16)
#define FINDMY_FW_VER_MINOR_NO_OFFSET         (8)
#define FINDMY_PRO_VER_MAJOR_NO_OFFSET        (16)
#define FINDMY_PRO_VER_MINOR_NO_OFFSET        (8)
#define BIT_FF_MASK(ffCnt, bitOffset)    ( ((1U << (ffCnt)) - 1U) << (bitOffset) )
#define BIT_SET(val, ffCnt, bitOffset)   ( (((uint32_t)(val)) << (bitOffset)) & BIT_FF_MASK(ffCnt, bitOffset) )

#define FINDMY_SUPPORT_SOUND_MAKER            (1 << 0)
#define FINDMY_SUPPORT_MOTION_DETECTOR        (1 << 1)
#define FINDMY_SUPPORT_SN_LOOKUP_BY_NFC       (1 << 2)
#define FINDMY_SUPPORT_SN_LOOKUP_BY_BLE       (1 << 3)
#define FINDMY_SUPPORT_FW_UPDATE              (1 << 4)

#define FINDMY_P224_KEY_LEN                   (28)
#define FINDMY_P224_POINT_LEN                 (1 + 2 * FINDMY_P224_KEY_LEN)
#define FINDMY_P256_KEY_LEN                   (32)
#define FINDMY_P256_POINT_LEN                 (1 + 2 * FINDMY_P256_KEY_LEN)

#define FINDMY_BATTERY_TYPE_POWERED           (0)
#define FINDMY_BATTERY_TYPE_NON_RECHARGE      (1)
#define FINDMY_BATTERY_TYPE_RECHARGE          (2)

#define FINDMY_BATTERY_LEVEL_FULL             (0)
#define FINDMY_BATTERY_LEVEL_MEDIUM           (1)
#define FINDMY_BATTERY_LEVEL_LOW              (2)
#define FINDMY_BATTERY_LEVEL_CRITICAL_LOW     (3)

#define FINDMY_SW_AUTH_UUID_LEN               (16)
#define FINDMY_SW_AUTH_TOKEN_LEN              (1024)

#define FINDMY_ADV_DATA_MAX_LEN         31

enum findmy_battery_state
{
    FINDMY_BATTERY_FULL = 0,
    FINDMY_BATTERY_MEDIDUM,
    FINDMY_BATTERY_LOW,
    FINDMY_BATTERY_CRITICAL_LOW,
};

enum findmy_pairing_state
{
    FINDMY_PAIRING_STATE_IDLE = 0,
    FINDMY_PAIRING_STATE_INIT,
    FINDMY_PAIRING_STATE_WAITING,
    FINDMY_PAIRING_STATE_PROCESSING,
    FINDMY_PAIRING_STATE_SUCCESS,
};

typedef struct
{
    uint8_t  swAuthUUID[FINDMY_SW_AUTH_UUID_LEN];
    uint8_t  swAuthToken[FINDMY_SW_AUTH_TOKEN_LEN];
    uint8_t  sn[FINDMY_SW_SN_LEN];
} findmy_token_info_t;

typedef struct {
    bool    motionDectEnable;
    bool    playSoundEnable;
    bool    snLkByBleEnable;
    uint8_t maxConn;
} findmy_user_config_t;

typedef struct {
    void (*play_sound_handler)(void);
    void (*stop_sound_handler)(void);
    void (*enable_motion_detector_handler)(void);
    void (*disable_motion_detector_handler)(void);
    void (*set_pairing_state_handler)(enum findmy_pairing_state pairingState);
    void (*set_pair_status_handler)(bool isPaired);
    void (*look_up_serial_num_handler)(void);
} findmy_user_callback_t;

typedef enum
{
//on first startup or before setup is completed
    FINDMY_STATE_UNPAIRED = 0,
//enter this state immediately after disonnect from an owner dev
    FINDMY_STATE_NEARBY,
//enter this state after paired
    FINDMY_STATE_CONNECTED,
//1.paired and startsup from reset, power cycle or other reinitialization
//2.in nearby and Tnearby timeout
    FINDMY_STATE_SEPARATED,
} findmy_conn_state;

void findmy_set_state(findmy_conn_state state);

bool ble_findmy_get_adv_data(bt_ble_gap_cus_adv_param_t *adv_param);

void findmy_init(void);

void findmy_power_off(void);

void findmy_factory_reset(void);

void findmy_disconnect(void);

void findmy_bt_connected_handler(const bt_bdaddr_t *addr);

void findmy_non_owner_ctrl(uint8_t conidx, uint8_t *data, uint32_t len);

uint8_t *findmy_get_curr_ltk(void);

void findmy_init_user_config(findmy_user_config_t *param);

void findmy_register_user_callback(findmy_user_callback_t *cbs);

void findmy_ring_stopped_handler(void);

bool findmy_is_owner_device(uint8_t conidx);

uint8_t findmy_get_owner_device_num(void);

void findmy_motion_detector_exceed_handler(void);

void findmy_enable(void);

void findmy_disable(void);

bool findmy_adv_is_enable(void);

#ifdef __cplusplus
}
#endif

#endif //__FINDMY_INTERNAL_H__
