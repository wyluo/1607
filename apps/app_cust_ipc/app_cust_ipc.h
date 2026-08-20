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
#ifndef __APP_CUST_IPC_H__
#define __APP_CUST_IPC_H__

#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif

// #define DEBUG_TRACE

#ifdef DEBUG_TRACE
#define DBG_TRACE(attr, str, ...)       TRACE(attr, str, ##__VA_ARGS__)
#else
#define DBG_TRACE(attr, str, ...)
#endif


typedef enum {
    APP_CUST_MODE_CMD = 0,  // 空间音频模式命令
    APP_CUST_LR_CMD,        // 左右耳命令
    APP_CUST_GS_CMD,        // Gsensor/IMU命令
    APP_CUST_ALL_CMD,       // 所有命令（模式/左右耳/Gsensor）
    APP_CUST_CMD_MAX,
} APP_CUST_CMD_E;

typedef struct {
    float pitch;
    float roll;
    float yaw;
} APP_GSEN_T;

typedef struct {
    uint8_t cmd;
    uint8_t mode;
    uint8_t lr;
    APP_GSEN_T gs;
} APP_CUST_REQ_T;

typedef int(*cust_ipc_handler_t)(uint8_t *ptr, uint16_t len);
void app_cust_ipc_received_cb_register(cust_ipc_handler_t handler);
void app_cust_ipc_rsp_cb_register(cust_ipc_handler_t handler);
void app_cust_ipc_send_cb_register(cust_ipc_handler_t handler);
void app_cust_ipc_send_cmd_with_rsp(const void *data, uint16_t len);
void app_cust_ipc_send_cmd_no_rsp(const void *data, uint16_t len);
void app_cust_ipc_onoff_notify(int on);

// just for eshell test
void app_cust_ipc_init(void);
void app_cust_ipc_deinit(void);

#ifdef __cplusplus
}
#endif
#endif //__APP_CUST_IPC_H__
