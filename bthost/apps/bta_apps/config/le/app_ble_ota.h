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

#pragma once

#include "cmsis_os2.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The OTAC relay reads this characteristic value from the existing OTA data
 * characteristic before selecting a target.  Keeping it on the existing
 * characteristic avoids changing the OTA service UUID/attribute layout.
 */
#define APP_BLE_OTA_TARGET_INFO_MAGIC_0        'O'
#define APP_BLE_OTA_TARGET_INFO_MAGIC_1        'R'
#define APP_BLE_OTA_TARGET_INFO_VERSION        1

typedef enum
{
    APP_BLE_OTA_TARGET_ROLE_UNKNOWN = 0,
    APP_BLE_OTA_TARGET_ROLE_STANDALONE,
    APP_BLE_OTA_TARGET_ROLE_TWS_MASTER,
    APP_BLE_OTA_TARGET_ROLE_TWS_SLAVE,
} APP_BLE_OTA_TARGET_ROLE_E;

typedef struct
{
    uint8_t magic[2];
    uint8_t version;
    uint8_t role;
} app_ble_ota_target_info_t;

#if (defined(BES_OTA) || defined(BES_OTA_BASIC)) && !defined(OTA_OVER_TOTA_ENABLED) && !defined(NUTTX_BLE_OTA)

typedef enum
{
    APP_OTA_CCC_CHANGED = 0,
    APP_OTA_DIS_CONN,
    APP_OTA_RECEVICE_DATA,
    APP_OTA_MTU_UPDATE,
    APP_OTA_SEND_DONE,
} APP_OTA_EVENT_TYPE_E;

typedef struct
{
    uint8_t event_type;
    uint8_t conidx;
    uint16_t connhdl;
    union
    {
        uint8_t ntf_en; // APP_OTA_CCC_CHANGED
        uint16_t mtu; // APP_OTA_MTU_UPDATE
        uint8_t status; // APP_OTA_SEND_DONE
        struct   // APP_OTA_RECEVICE_DATA
        {
            uint16_t data_len;
            uint8_t *data;
        } receive_data;
    } param;
} app_ota_event_param_t;

typedef void(*app_ota_event_callback)(app_ota_event_param_t *param);

/**
 * @brief Initialize the app ble ota manager
 *
 * @note This function should be called during system initialization
 *       before any Bluetooth connections are established.
 */
void app_ble_ota_init(void);

/**
 * @brief Deinitialize the app ble ota manager
 *
 * @note This function should be called during system shutdown or
 *       when the service needs to be temporarily disabled.
 */
void app_ble_ota_deinit(void);

void app_ota_event_reg(app_ota_event_callback cb);

void app_ota_event_unreg(void);

/**
 * @brief Send receive confirmation to the peer
 * @param[in] connhdl Connection handle
 *
 * @note This function is empty for now.
 */
void app_ota_send_rx_cfm(uint16_t connhdl);

/**
 * @brief Send notification to the peer device
 * @param[in] connhdl Connection handle
 * @param[in] data Address of the data to be sent
 * @param[in] len Length of the data
 *
 * @return true if the data is sent successfully, false otherwise
 */
bool app_ota_send_notification(uint16_t connhdl, uint8_t *data, uint32_t len);

/**
 * @brief Send indication to the peer device
 * @param[in] connhdl Connection handle
 * @param[in] data Data to be sent address
 * @param[in] len Length of the data
 *
 * @return true if the data is sent successfully, false otherwise
 */
bool app_ota_send_indication(uint16_t connhdl, uint8_t *data, uint32_t len);

#endif // (defined(BES_OTA) || defined(BES_OTA_BASIC)) && !defined(OTA_OVER_TOTA_ENABLED) && !defined(NUTTX_BLE_OTA)

#ifdef __cplusplus
}
#endif
