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
#ifdef FINDMY_ENABLED
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "findmy_internal.h"
#include "findmy_config.h"
#include "app_battery.h"
#include "app_trace_rx.h"
#include "findmy_api_system.h"

#define FINDMY_PID                            (0xFFFF)
#define FINDMY_HARDWARE_VERSION               "1"
#define FINDMY_BATTERY_MEDIUM_LEVEL           (70) // 30% < x <= 70%
#define FINDMY_BATTERY_LOW_LEVEL              (30) // 10% < x <= 30%
#define FINDMY_BATTERY_CRITICAL_LOW_LEVEL     (10) // <= 10%
#define FINDMY_ADV_TX_PWR_LEVEL               (BLE_ADV_TX_POWER_LEVEL_1)

/* 1-Finder */
const static uint8_t productData[FINDMY_PRODUCT_DATA_LEN] = {0x9f,0x9e,0xb5,0x40,0xb1,0x1d,0x00,0x50};
const static char manuName[FINDMY_MANU_NAME_LEN] = "Bestechnic (Beijing) Co., Ltd";
const static char modelName[FINDMY_MODEL_NAME_LEN] = "BES FindMy";
/* Apple Signature Verification Key */
static const uint8_t g_sigPubKey[FINDMY_P256_POINT_LEN] = {
    0x04,0x33,0x4C,0x5A,0x73,0xFD,0x61,0xDF,0x36,0x43,0x3F,0xBC,0x69,0x92,0x36,0xE3,
    0x98,0xE4,0x94,0x12,0xF3,0xC0,0xFD,0xC4,0xE5,0xDA,0x0B,0x41,0x18,0x77,0x95,0x17,
    0x08,0x71,0x20,0x88,0x8E,0x97,0x92,0x37,0x76,0xBA,0x48,0xDC,0x51,0x7C,0x0F,0xA8,
    0x7B,0x9C,0x62,0xA9,0xFE,0xE9,0x6B,0x0F,0x38,0x40,0x3F,0x66,0x9E,0x1E,0x67,0x55,
    0x60};

/* Apple Encryption Key */
static const uint8_t g_encPubKey[FINDMY_P256_POINT_LEN] = {
    0x04,0x9C,0xC5,0xAD,0xDD,0xD0,0x29,0xB7,0x53,0x5D,0x30,0xE6,0xE5,0xD1,0x6D,0xB7,
    0xA8,0xD2,0x1B,0x1B,0x48,0xB5,0x5B,0x19,0xD5,0xB1,0x10,0xE9,0x5B,0xF3,0x15,0x45,
    0xE7,0x74,0xCF,0x51,0x8D,0xEB,0xBE,0x3C,0x71,0x68,0x33,0xE4,0x43,0xF1,0x14,0x47,
    0x6E,0x5A,0x4B,0x05,0x4E,0x36,0x75,0x07,0x05,0x6E,0x39,0x95,0xCC,0x6B,0x96,0x90,
    0x96
};

static const uint8_t sn[FINDMY_SW_SN_LEN] = {
    0x32, 0x33, 0x39, 0x38, 0x34, 0x35, 0x30, 0x31,
    0x30, 0x35, 0x39, 0x32, 0x30, 0x62, 0x30, 0x36
};

static const uint8_t acceCategory[FINDMY_ACCESSORY_CATEGORY_LEN] = {
    0x96, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static findmy_user_config_t findConfig = {false, true, true, FINDMY_BLE_MAX_CONN_NUM};

static findmy_user_callback_t findmyCallback;

uint32_t findmy_get_fw_version(void)
{
    uint32_t ver = 0;
    ver |= FINDMY_FW_VER_REVISION_NO;
    ver |= BIT_SET(FINDMY_FW_VER_MAJOR_NO, 16, FINDMY_FW_VER_MAJOR_NO_OFFSET);
    ver |= BIT_SET(FINDMY_FW_VER_MINOR_NO, 8,  FINDMY_FW_VER_MINOR_NO_OFFSET);
    return ver;
}

uint32_t findmy_get_pro_version(void)
{
    uint32_t ver = 0;
    ver |= FINDMY_PRO_VER_REVISION_NO;
    ver |= BIT_SET(FINDMY_PRO_VER_MAJOR_NO, 16, FINDMY_PRO_VER_MAJOR_NO_OFFSET);
    ver |= BIT_SET(FINDMY_PRO_VER_MINOR_NO, 8,  FINDMY_PRO_VER_MINOR_NO_OFFSET);
    return ver;
}

enum findmy_battery_state findmy_get_battery_state(void)
{
    enum findmy_battery_state state;
    uint8_t currLevel;
    APP_BATTERY_STATUS_T status;
    APP_BATTERY_MV_T currVolt;

    app_battery_get_info(&currVolt, &currLevel, &status);
    if (currLevel <= FINDMY_BATTERY_CRITICAL_LOW_LEVEL) {
        state = FINDMY_BATTERY_CRITICAL_LOW;
    } else if (currLevel > FINDMY_BATTERY_CRITICAL_LOW_LEVEL &&
               currLevel <= FINDMY_BATTERY_LOW_LEVEL) {
        state = FINDMY_BATTERY_LOW;
    } else if (currLevel > FINDMY_BATTERY_LOW_LEVEL &&
               currLevel <= FINDMY_BATTERY_MEDIUM_LEVEL) {
        state = FINDMY_BATTERY_MEDIDUM;
    } else {
        state = FINDMY_BATTERY_FULL;
    }
    state = FINDMY_BATTERY_MEDIDUM;        // test code during debug
    return state;
}

BLE_ADV_TX_POWER_LEVEL_E findmy_get_adv_tx_pwr_level(void)
{
    return FINDMY_ADV_TX_PWR_LEVEL;
}

#ifdef APP_TRACE_RX_ENABLE
void findmy_factory_reset_test_handler(const char* cmd, uint32_t cmd_len)
{
    findmy_factory_reset();
}

void findmy_enter_pairing_mode_test_handler(const char* cmd, uint32_t cmd_len)
{
    findmy_enter_pairing_mode();
}

void findmy_exit_pairing_mode_test_handler(const char* cmd, uint32_t cmd_len)
{
    findmy_exit_pairing_mode();
}

void findmy_enable_sn_read_test_handler(const char* cmd, uint32_t cmd_len)
{
    findmy_enable_sn_read_handler();
}

void findmy_disable_sn_read_test_handler(const char* cmd, uint32_t cmd_len)
{
    findmy_disable_sn_read_handler();
}

void findmy_disconnect_test_handler(const char* cmd, uint32_t cmd_len)
{
    findmy_disconnect();
}

static const app_bt_cmd_handle_t findmy_test_cmd_table[]=
{
    {"findmy_factory_reset",            findmy_factory_reset_test_handler},
    {"findmy_enter_pairing",            findmy_enter_pairing_mode_test_handler},
    {"findmy_exit_pairing",             findmy_exit_pairing_mode_test_handler},
    {"findmy_enable_sn_read",           findmy_enable_sn_read_test_handler},
    {"findmy_disable_sn_read",          findmy_disable_sn_read_test_handler},
    {"findmy_disconnect",               findmy_disconnect_test_handler},
};

static unsigned int findmy_cmd_callback(unsigned char *buf, unsigned int length)
{
    // Check len
    uint8_t cmdCnt, cmdMax;
    char *param_addr=NULL;
    unsigned int param_len=0;

    cmdMax = ARRAY_SIZE(findmy_test_cmd_table);
    for (cmdCnt = 0; cmdCnt < cmdMax; cmdCnt++)
    {
        if ((strncmp((char*)buf, findmy_test_cmd_table[cmdCnt].string,
            strlen(findmy_test_cmd_table[cmdCnt].string)) == 0) ||
            strstr(findmy_test_cmd_table[cmdCnt].string, (char*)buf))
        {
            param_addr = strstr((char*)buf, "|");
            if(param_addr != NULL)
            {
                param_addr++;
                param_len = length - (param_addr - (char *)buf);
            }

            findmy_test_cmd_table[cmdCnt].cmd_function(param_addr, param_len);
            break;
        }
    }

    if (cmdCnt >= cmdMax)
    {
        FINDMY_TRACE(0,"findmy cmd not found,cmd=%s", buf);
    }

    return 0;
}
#endif

void findmy_add_test_cmd_table(void)
{
#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_register("findmy_test", findmy_cmd_callback);
#endif
}

uint8_t *findmy_get_sigature_key(void)
{
    return (uint8_t *)g_sigPubKey;
}

uint8_t *findmy_get_encryption_key(void)
{
    return (uint8_t *)g_encPubKey;
}

uint8_t *findmy_get_product_data(void)
{
    return (uint8_t *)productData;
}

uint8_t *findmy_get_category(void)
{
    return (uint8_t *)acceCategory;
}

void findmy_play_sound(void)
{
    //waiting for implement
}

void findmy_stop_sound(void)
{
    //waiting for implement
}

void findmy_ring_stopped(void)
{
    findmy_ring_stopped_handler();
}

void findmy_enable_motion_detector(void)
{
    //waiting for implement
}

void findmy_disable_motion_detector(void)
{
    //waiting for implement
}

void findmy_set_pairing_state(enum findmy_pairing_state pairingState)
{
    FINDMY_TRACE(0, "%s pairingState: %d", __func__, pairingState);
}

void findmy_sn_enable(void)
{
    FINDMY_TRACE(0, "%s", __func__);
}

void findmy_get_user_info(ble_findmy_dev_info_t *info)
{
    if (!info)
    {
        return;
    }

    memcpy(info->productData, productData, FINDMY_PRODUCT_DATA_LEN);
    memcpy(info->manuName, manuName, FINDMY_MANU_NAME_LEN);
    memcpy(info->modelName, modelName, FINDMY_MODEL_NAME_LEN);
    memcpy(info->category, acceCategory, FINDMY_ACCESSORY_CATEGORY_LEN);
    info->capability = FINDMY_CAPABILITY;
    info->protocolImplVer = findmy_get_pro_version();
    info->fwVer = findmy_get_fw_version();
    info->findmyVer = FINDMY_VERSION;
    info->batteryType = FINDMY_BATTERY_TYPE_RECHARGE;
    info->batteryLevel = findmy_get_battery_state();
    info->networkId = FINDMY_NETWORK_ID;
    findmy_init_user_config(&findConfig);

    findmyCallback.play_sound_handler = findmy_play_sound;
    findmyCallback.stop_sound_handler = findmy_stop_sound;
    findmyCallback.enable_motion_detector_handler = findmy_enable_motion_detector;
    findmyCallback.disable_motion_detector_handler = findmy_disable_motion_detector;
    findmyCallback.set_pairing_state_handler = findmy_set_pairing_state;
    // findmyCallback.set_pair_status_handler = findmy_set_pair_status;
    findmyCallback.look_up_serial_num_handler = findmy_sn_enable;
    findmy_register_user_callback(&findmyCallback);
}
#endif
