/***************************************************************************
 *
 * Copyright 2015-2030 BES.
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
 * @addtogroup AI_VOICE
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#ifdef DUAL_MIC_RECORDING

#ifndef APP_RECORDING_BLE_H_
#define APP_RECORDING_BLE_H_

#include <stdint.h>          // Standard Integer Definition

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */
#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief start ble adv of recording
 * 
 * @param advParam      ble advertising parameter
 * @param reserved      reserved
 * @return              allow to start or not
 */
uint32_t app_recording_start_adv(void *advParam, uint32_t reserved);

/**
 * @brief send recording command via notification
 * 
 * @param ptrData       pointer of the command
 * @param length        length of the command
 * @param conidx        connection index of the ble connection
 * @return              success or not
 */
bool app_recording_gatt_send_cmd_via_notification(uint8_t* ptrData, uint32_t length, uint8_t conidx);

/**
 * @brief send recording command via indication
 * 
 * @param ptrData       pointer of the command
 * @param length        length of the command
 * @param conidx        connection index of the ble connection
 * @return              void
 */
void app_recording_gatt_send_cmd_via_indication(uint8_t* ptrData, uint32_t length, uint8_t conidx);

/**
 * @brief send recording data via notification
 * 
 * @param ptrData       pointer of the data
 * @param length        length of the data
 * @param conidx        connection index of the ble connection
 * @return              success or not
 */
bool app_recording_gatt_send_data_via_notification(uint8_t* ptrData, uint32_t length, uint8_t conidx);

/**
 * @brief send recording data via indication
 * 
 * @param ptrData       pointer of the data
 * @param length        length of the data
 * @param conidx        connection index of the ble connection
 * @return              void
 */
void app_recording_gatt_send_data_via_indication(uint8_t* ptrData, uint32_t length, uint8_t conidx);

#ifdef __cplusplus
    }
#endif

#endif // APP_RECORDING_BLE_H_

#endif //DUAL_MIC_RECORDING

/// @} AI_VOICE
