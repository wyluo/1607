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
#ifndef __NEAR_SPP_H__
#define __NEAR_SPP_H__
#if defined(NEARLINK_HOST_SUPPORT) && defined(NEAR_SPP_SUPPORT)
#include "near_app.h"
#ifdef __cplusplus
extern "C" {
#endif

void near_spp_init(void);

#ifdef CFG_APP_DATAPATH_SERVER
#include "app_ble.h"
#else /* CFG_APP_DATAPATH_SERVER */

#define BLE_INVALID_CONNECTION_INDEX    0xFF

#define HIGH_SPEED_BLE_CONNECTION_INTERVAL_MIN_IN_MS        20
#define HIGH_SPEED_BLE_CONNECTION_INTERVAL_MAX_IN_MS        30
#define HIGH_SPEED_BLE_CONNECTION_SUPERVISOR_TIMEOUT_IN_MS  2000
#define HIGH_SPEED_BLE_CONNECTION_SLAVELATENCY              0

#define LOW_SPEED_BLE_CONNECTION_INTERVAL_MIN_IN_MS         400
#define LOW_SPEED_BLE_CONNECTION_INTERVAL_MAX_IN_MS         500
#define LOW_SPEED_BLE_CONNECTION_SUPERVISOR_TIMEOUT_IN_MS   2000
#define LOW_SPEED_BLE_CONNECTION_SLAVELATENCY               0

typedef enum {
    /// datapath connect, para_p: uint8_t *conidx
    DP_CONN_DONE,
    /// datapath disconnect, para_p: uint8_t *conidx
    DP_DISCONN_DONE,
    /// change mtu done, para_p: app_dp_mtu_exchange_msg_t *
    DP_MTU_CHANGE_DONE,
    /// receive data , para_p:app_dp_rec_data_msg_t *
    DP_DATA_RECEIVED,
    /// tx done , para_p: NULL
    DP_TX_DONE,
} DP_EVENT_TYPE_E;

typedef struct {
    uint8_t conidx;
    uint16_t mtu;
} app_dp_mtu_exchange_msg_t;

typedef struct {
    uint8_t  *data;
    uint16_t data_len;
} app_dp_rec_data_msg_t;

typedef union {
    uint8_t* connect_index;
    uint8_t* disconnect_index;
    app_dp_mtu_exchange_msg_t* dp_mtu_exchange;
    app_dp_rec_data_msg_t* dp_recv_data;
} ble_if_app_dp_param_u;

struct app_datapath_server_env_tag {
    uint8_t connectionIndex;
    uint8_t isNotificationEnabled;
};

typedef void(*app_datapath_event_cb)(DP_EVENT_TYPE_E event_type, ble_if_app_dp_param_u *para_p);
typedef void(*app_datapath_server_tx_done_t)(void);
typedef void(*app_datapath_server_data_received_callback_func_t)(uint8_t *p_buff, uint16_t bufLength);
typedef void(*app_datapath_server_disconnected_done_t)(uint8_t conidx);
typedef void(*app_datapath_server_connected_done_t)(uint8_t conidx);
typedef void(*app_datapath_server_mtuexchanged_done_t)(uint8_t conidx, uint16_t mtu);

void app_datapath_server_control_notification(uint8_t conidx,bool eanble);
void app_datapath_server_send_data_via_notification(uint8_t* data, uint32_t len);
void app_datapath_server_send_data_via_indication(uint8_t* data, uint32_t len);
void app_datapath_server_send_data_via_write_command(uint8_t* ptrData, uint32_t length);
void app_datapath_server_send_data_via_write_request(uint8_t* ptrData, uint32_t length);
void app_datapath_server_register_event_cb(app_datapath_event_cb callback);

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
    /* 8 */ OP_COMMAND_COUNT,
} BLE_CUSTOM_CMD_CODE_E;

#define GET_CURRENT_TICKS() hal_sys_timer_get()

#define GET_CURRENT_MS() TICKS_TO_MS(GET_CURRENT_TICKS())

extern uint32_t __custom_handler_table_start[];
extern uint32_t __custom_handler_table_end[];

#define CUSTOM_COMMAND_TO_ADD(cmdCode, cmdHandler, isNeedResponse, timeoutWaitingRspInMs, cmdRspHandler) \
    static const BLE_CUSTOM_CMD_INSTANCE_T cmdCode##_entry __attribute__((used, section(".custom_handler_table"))) = \
        {(cmdCode), (cmdHandler), (isNeedResponse), (timeoutWaitingRspInMs), (cmdRspHandler)};

#define CUSTOM_COMMAND_PTR_FROM_ENTRY_INDEX(index) \
    ((BLE_CUSTOM_CMD_INSTANCE_T *)((uint32_t)__custom_handler_table_start + (index)*sizeof(BLE_CUSTOM_CMD_INSTANCE_T)))

#define INVALID_CUSTOM_ENTRY_INDEX 0xFFFF

typedef enum
{
    NO_ERROR = 0,
    INVALID_CMD_CODE,
    PARAMETER_LENGTH_OUT_OF_RANGE,
    PARAMETER_LENGTH_TOO_SHORT,
    HANDLING_FAILED,
    TIMEOUT_WAITING_RESPONSE,
    // TO ADD: new return status
} BLE_CUSTOM_CMD_RET_STATUS_E;

typedef enum
{
    TRANSMISSION_VIA_NOTIFICATION = 0,
    TRANSMISSION_VIA_INDICATION,
    TRANSMISSION_VIA_WRITE_CMD,
    TRANSMISSION_VIA_WRITE_REQ,
} BLE_CUSTOM_CMD_TRANSMISSION_PATH_E;

typedef void (*BLE_CustomCmdHandler_t)(uint32_t cmdCode, uint8_t* ptrParam, uint32_t paramLen);

typedef void (*BLE_CustomCmd_Response_Handler_t)(BLE_CUSTOM_CMD_RET_STATUS_E retStatus, uint8_t* ptrParam, uint32_t paramLen);

typedef void (*BLE_RawDataReceived_Handler_t)(uint8_t* ptrData, uint32_t dataLen);

typedef struct
{
    uint16_t cmdCode;
    BLE_CustomCmdHandler_t cmdHandler; /**< command handler function */
    uint8_t isNeedResponse; /**< true if needs the response from the peer device */
    uint16_t timeoutWaitingRspInMs; /**< time-out of waiting for response in milli-seconds */
    BLE_CustomCmd_Response_Handler_t cmdRspHandler; /**< command response handler function */
} BLE_CUSTOM_CMD_INSTANCE_T;

#define BLE_CUSTOM_CMD_MAXIMUM_PAYLOAD_SIZE 20 // assure that one BLE packet can include all the data 

typedef struct
{
    uint16_t cmdCode; /**< command code, from BLE_CUSTOM_CMD_CODE_E */
    uint16_t paramLen; /**< length of the following parameter */
    uint8_t param[BLE_CUSTOM_CMD_MAXIMUM_PAYLOAD_SIZE - 2*sizeof(uint16_t)];
} BLE_CUSTOM_CMD_PAYLOAD_T;

typedef struct
{
    uint16_t cmdCodeToRsp; /**< tell which command code to response */
    uint16_t cmdRetStatus; /**< handling result of the command, from BLE_CUSTOM_CMD_RET_STATUS_E */
    uint16_t rspDataLen; /**< length of the response data */
    uint8_t rspData[BLE_CUSTOM_CMD_MAXIMUM_PAYLOAD_SIZE - 5*sizeof(uint16_t)];
} BLE_CUSTOM_CMD_RSP_T;

void BLE_get_response_handler(uint32_t funcCode, uint8_t* ptrParam, uint32_t paramLen);
void BLE_raw_data_xfer_control_handler(uint32_t funcCode, uint8_t* ptrParam, uint32_t paramLen);
void BLE_control_raw_data_xfer(bool isStartXfer);
void BLE_set_raw_data_xfer_received_callback(BLE_RawDataReceived_Handler_t callback);
void BLE_start_raw_data_xfer_control_rsp_handler(BLE_CUSTOM_CMD_RET_STATUS_E retStatus, uint8_t* ptrParam, uint32_t paramLen);
void BLE_stop_raw_data_xfer_control_rsp_handler(BLE_CUSTOM_CMD_RET_STATUS_E retStatus, uint8_t* ptrParam, uint32_t paramLen);
uint8_t *BLE_custom_command_raw_data_buffer_pointer(void);
uint16_t BLE_custom_command_received_raw_data_size(void);
BLE_CUSTOM_CMD_RET_STATUS_E BLE_send_response_to_command(uint32_t responsedCmdCode, BLE_CUSTOM_CMD_RET_STATUS_E returnStatus, 
    uint8_t* rspData, uint32_t rspDataLen, BLE_CUSTOM_CMD_TRANSMISSION_PATH_E path);
BLE_CUSTOM_CMD_RET_STATUS_E BLE_send_custom_command(uint32_t cmdCode, uint8_t* ptrParam, uint32_t paramLen, BLE_CUSTOM_CMD_TRANSMISSION_PATH_E path);
BLE_CUSTOM_CMD_RET_STATUS_E BLE_custom_command_receive_data(uint8_t* ptrData, uint32_t dataLength);
void bes_custom_command_init(void);
BLE_CUSTOM_CMD_INSTANCE_T *BLE_custom_command_get_entry_pointer_from_cmd_code(uint16_t cmdCode);
uint16_t BLE_custom_command_get_entry_index_from_cmd_code(uint16_t cmdCode);
#endif /* CFG_APP_DATAPATH_SERVER */

#ifdef __cplusplus
}
#endif
#endif /* NEAR_SPP_SUPPORT */
#endif /* __NEAR_SPP_H__ */
