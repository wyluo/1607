/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __APP_BLE_CMD_HANDLER_H__
#define __APP_BLE_CMD_HANDLER_H__

#include "app_custom_cmd.h"
#include "hal_timer.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GET_CURRENT_TICKS()            hal_sys_timer_get()

#define GET_CURRENT_MS()            TICKS_TO_MS(GET_CURRENT_TICKS())

/**
 * @brief The custom command code
 *
 */
typedef enum
{
    /* 0 */ OP_RESPONSE_TO_CMD = 0,    /**< the payload is: OP_RESPONSE_TO_CMD + paramLen + BLE_CUSTOM_CMD_RSP_T */
    /* 1 */ OP_START_RAW_DATA_XFER,    /**< raw data means no BLE_CUSTOM_CMD_PAYLOAD_T.cmdCode but just the data
                                starting raw data xfer is done via:
                                    1. send OP_START_RAW_DATA_XFER to target peer device 
                                    2. get OP_RESPONSE_TO_CMD from the target device
                                    3. send raw data
                            */
    /* 2 */ OP_STOP_RAW_DATA_XFER,    /**< raw data means no BLE_CUSTOM_CMD_PAYLOAD_T.cmdCode but just the data
                                stopping raw data xfer is done via:
                                    1. send OP_STOP_RAW_DATA_XFER to target peer device 
                                    2. get OP_RESPONSE_TO_CMD from the target device
                                    3. stop sending raw data
                            */
    /* 3 */ OP_TEST_NO_RESPONSE_PRINT,

    /* 4 */ OP_TEST_WITH_RESPONSE_PRINT,

    /* 5 */ OP_ENTER_OTA_MODE,
    // TO ADD: new custom command code

    /* 6 */ OP_SW_IIR_EQ,        

    /* 7 */ OP_GET_BT_ADDRESS,

    /* 8 */ OP_DONGLE_TOTA_RECEIVE_DATA,

    /* 9 */ OP_HEADSET_TOTA_RECEIVE_DATA,

    /* 11 */ OP_SEND_HID_COMMAND_TO_HEADSET,

    /* 12 */ OP_SEND_HID_COMMAND_TO_DONGLE,

    /* 13 */ OP_CUSTOM_DATA,

    /* 14 */ OP_COMMAND_COUNT,
} BLE_CUSTOM_CMD_CODE_E;

/**
 * @brief Type of the BLE data transmission path
 *
 */
typedef enum
{
    TRANSMISSION_VIA_NOTIFICATION = 0,
    TRANSMISSION_VIA_INDICATION,
    TRANSMISSION_VIA_WRITE_CMD,
    TRANSMISSION_VIA_WRITE_REQ,
} BLE_CUSTOM_CMD_TRANSMISSION_PATH_E;

/**< maximum payload size of one BLE custom command */
#define BLE_CUSTOM_CMD_MAXIMUM_PAYLOAD_SIZE        510    // assure that one BLE packet can include all the data

/**
 * @brief BLE custom command playload
 *
 */
typedef struct
{
    uint16_t     cmdCode;        /**< command code, from BLE_CUSTOM_CMD_CODE_E */
    uint16_t     paramLen;        /**< length of the following parameter */
    uint8_t     param[BLE_CUSTOM_CMD_MAXIMUM_PAYLOAD_SIZE - 2*sizeof(uint16_t)];
} BLE_CUSTOM_CMD_PAYLOAD_T;

/**
 * @brief Command response parameter structure
 *
 */
typedef struct
{
    uint16_t     cmdCodeToRsp;      /**< tell which command code to response */
    uint16_t     cmdRetStatus;   /**< handling result of the command, from CUSTOM_CMD_RET_STATUS_E */
    uint16_t     rspDataLen;        /**< length of the response data */
    uint8_t      rspData[BLE_CUSTOM_CMD_MAXIMUM_PAYLOAD_SIZE - 5*sizeof(uint16_t)];
} BLE_CUSTOM_CMD_RSP_T;

/**
 * @brief Format of the raw data xfer received handler function
 *
 * @param ptrData    Pointer of the received raw data
 * @param dataLen     Length of the received raw data
 *
 */
typedef void (*BLE_RawDataReceived_Handler_t)(uint8_t* ptrData, uint32_t dataLen);

void BLE_control_raw_data_xfer(bool isStartXfer);
void BLE_set_raw_data_xfer_received_callback(BLE_RawDataReceived_Handler_t callback);
uint8_t* BLE_custom_command_raw_data_buffer_pointer(void);
uint16_t BLE_custom_command_received_raw_data_size(void);
CUSTOM_CMD_RET_STATUS_E BLE_send_response_to_command(uint32_t responsedCmdCode, CUSTOM_CMD_RET_STATUS_E returnStatus,
    uint8_t* rspData, uint32_t rspDataLen, BLE_CUSTOM_CMD_TRANSMISSION_PATH_E path);
CUSTOM_CMD_RET_STATUS_E BLE_send_custom_command(uint32_t cmdCode, uint8_t* ptrParam, uint32_t paramLen, BLE_CUSTOM_CMD_TRANSMISSION_PATH_E path);
void bes_custom_command_init(void);
CUSTOM_CMD_INSTANCE_T* BLE_custom_command_get_entry_pointer_from_cmd_code(uint16_t cmdCode);
uint16_t BLE_custom_command_get_entry_index_from_cmd_code(uint16_t cmdCode);
CUSTOM_CMD_RET_STATUS_E BLE_custom_command_receive_data(uint8_t* ptrData, uint32_t dataLength, uint8_t conidx);

#ifdef __cplusplus
    }
#endif


#endif // #ifndef __APP_BLE_CMD_HANDLER_H__

