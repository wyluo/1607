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
#ifndef __APP_CUSTOM_CMD_H__
#define __APP_CUSTOM_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

#define CUSTOM_CMD_MAXIMUM_PAYLOAD_SIZE 20 // assure that one BLE packet can include all the data 
#define INVALID_CMD_ENTRY_INDEX              0xFFFF

typedef enum {
    CUSTOM_CMD_GROUP_INDEX_USB      = 0x00000000,
    CUSTOM_CMD_GROUP_INDEX_CUSTOM   = 0x10000000,
    CUSTOM_CMD_GROUP_INDEX_SV       = 0x20000000,
    CUSTOM_CMD_GROUP_INDEX_GMA      = 0x30000000,
    CUSTOM_CMD_GROUP_INDEX_TENCENT  = 0x40000000,
    CUSTOM_CMD_GROUP_INDEX_TOTA     = 0x50000000,
} CUSTOM_CMD_GROUP_INDEX_E;

typedef enum
{
    NO_ERROR = 0,
    INVALID_CMD,
    INVALID_DATA_PACKET,
    PARAMETER_LENGTH_OUT_OF_RANGE,
    PARAMETER_LENGTH_TOO_SHORT,
    CMD_HANDLING_FAILED,
    WAITING_RSP_TIMEOUT,
    DATA_XFER_ALREADY_STARTED,
    DATA_XFER_NOT_STARTED_YET,
    DATA_SEGMENT_CRC_CHECK_FAILED,
    WHOLE_DATA_CRC_CHECK_FAILED,
    DATA_XFER_LEN_NOT_MATCHED,  
    MUSIC_ALREADY_PLAYING,
    MUSIC_NOT_PLAYING_YET,  
    // TO ADD: new return status

} CUSTOM_CMD_RET_STATUS_E;

typedef void (*CmdHandler_t)(uint32_t cmdCode, uint8_t* ptrParam, uint32_t paramLen, uint8_t devId);

typedef void (*RspHandler_t)(CUSTOM_CMD_RET_STATUS_E retStatus, uint8_t* ptrParam, uint32_t paramLen, uint8_t devId);

typedef struct
{
    uint32_t cmdCode;
    CmdHandler_t cmdHandler; /**< command handler function */
    uint8_t isNeedResponse; /**< true if needs the response from the peer device */
    uint16_t timeoutWaitingRspInMs; /**< time-out of waiting for response in milli-seconds */
    RspHandler_t cmdRspHandler; /**< command response handler function */
} CUSTOM_CMD_INSTANCE_T;

extern uint32_t __custom_handler_table_start[];
extern uint32_t __custom_handler_table_end[];

#define CUSTOM_COMMAND_TO_ADD(cmdBase, cmdCode, cmdHandler, isNeedResponse, timeoutWaitingRspInMs, cmdRspHandler) \
    static const CUSTOM_CMD_INSTANCE_T cmdCode##_entry __attribute__((used, section(".custom_handler_table"))) = \
        {(cmdCode+cmdBase), (cmdHandler), (isNeedResponse), (timeoutWaitingRspInMs), (cmdRspHandler)};

#define CUSTOM_COMMAND_PTR_FROM_ENTRY_INDEX(index) \
    ((CUSTOM_CMD_INSTANCE_T *)((uint32_t)__custom_handler_table_start + (index)*sizeof(CUSTOM_CMD_INSTANCE_T)))

#define BLE_CUSTOM_COMMAND_TO_ADD(cmdBase, cmdCode, cmdHandler, isNeedResponse, timeoutWaitingRspInMs, cmdRspHandler) \
            CUSTOM_COMMAND_TO_ADD(cmdBase, cmdCode, cmdHandler, isNeedResponse, timeoutWaitingRspInMs, cmdRspHandler)

#define BLE_CUSTOM_COMMAND_PTR_FROM_ENTRY_INDEX(index) \
            CUSTOM_COMMAND_PTR_FROM_ENTRY_INDEX(index)

#ifdef __cplusplus
}
#endif
#endif /* __APP_CUSTOM_CMD_H__ */
