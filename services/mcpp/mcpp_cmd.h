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
#ifndef __MCPP_CMD_H__
#define __MCPP_CMD_H__

#include "app_mcpp_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t    core;

    uint16_t    rsp_cmd;
    uint16_t    no_rsp_cmd;
} MCPP_CMD_CFG_T;

typedef enum {
    MCPP_RPC_CMD_NULL,
    // rsp cmd
    MCPP_RPC_CMD_OPEN,
    MCPP_RPC_CMD_CLOSE,
    MCPP_RPC_CMD_SET_CFG,
    MCPP_RPC_CMD_CTRL,

    //no rsp cmd
    MCPP_RPC_CMD_PROCESS,
    MCPP_RPC_CMD_DATA,

    MCPP_RPC_CMD_RETURN_RESULT,
} MCPP_RPC_CMD_T;

typedef struct {
    const char                  *name;
    uint32_t                     cmd_flag;
    MCPP_RPC_CMD_T               cmd;
    APP_MCPP_CORE_T              core_client;
    APP_MCPP_CORE_T              core_server;
    APP_MCPP_STREAM_INDEX_T      stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index;
    uint32_t                     params[MCPP_RPC_CMD_PARAMS_NUMBER];
} MCPP_RPC_T;

typedef struct {
    MCPP_RPC_T rpc_info;
    uint32_t   data_pack_num;
    uint32_t   data_pack_index;
    uint32_t   data_pack_len;
    uint32_t   data_len;
    uint8_t    data[MCPP_RPC_DATA_CMD_PACKAGE_MAX_SIZE];
} MCPP_RPC_DATA_T;

typedef int32_t(*mcpp_rpc_cmd_handler_t)(uint8_t *ptr, uint16_t len);

#ifndef MCPP_CMD_SIMPLE_COMPILATION
void mcpp_cmd_received_client_cb_register(mcpp_rpc_cmd_handler_t handler);
void mcpp_cmd_received_server_cb_register(mcpp_rpc_cmd_handler_t handler);

int32_t mcpp_cmd_init(void);
int32_t mcpp_cmd_deinit(void);
bool mcpp_check_rpc_cmd(const void *data, uint16_t len);

void mcpp_package_rpc_cmd(MCPP_RPC_T *rpc_ptr, const char *name,
                        APP_MCPP_STREAM_INDEX_T stream_index,
                        APP_MCPP_SERVER_CORE_INDEX_T server_index,
                        APP_MCPP_CORE_T core_client,
                        APP_MCPP_CORE_T core_server);

int32_t mcpp_cmd_send_rpc_data(MCPP_RPC_DATA_T *rpc_data, uint8_t *ptr, uint16_t info_len, APP_MCPP_CORE_T core);

void mcpp_send_rsp_cmd(uint8_t *param, uint16_t length, APP_MCPP_CORE_T target_core);
void mcpp_send_no_rsp_cmd(uint8_t *param, uint16_t length, APP_MCPP_CORE_T target_core);
void mcpp_cmd_send_empty_rsp(APP_MCPP_CORE_T core_client);
void mcpp_cmd_send_rsp(APP_MCPP_CORE_T core_client, uint8_t *data, uint16_t len);

void mcpp_baremetal_send_data_done_handler(const void *data, uint32_t len);
uint32_t mcpp_baremetal_received_data_handler(const void *data, uint32_t len);
#else
static inline void mcpp_cmd_received_client_cb_register(mcpp_rpc_cmd_handler_t handler) { };
static inline void mcpp_cmd_received_server_cb_register(mcpp_rpc_cmd_handler_t handler) { };

static inline int32_t mcpp_cmd_init(void) { return 0; };
static inline int32_t mcpp_cmd_deinit(void) { return 0; };
static inline bool mcpp_check_rpc_cmd(const void *data, uint16_t len) { return 0; };

static inline void mcpp_send_rsp_cmd(uint8_t *param, uint16_t length, APP_MCPP_CORE_T target_core) { };
static inline void mcpp_send_no_rsp_cmd(uint8_t *param, uint16_t length, APP_MCPP_CORE_T target_core) { };
static inline void mcpp_cmd_send_empty_rsp(APP_MCPP_CORE_T core_client) { };
static inline void mcpp_cmd_send_rsp(APP_MCPP_CORE_T core_client, uint8_t *data, uint16_t len) { };

static inline void mcpp_baremetal_send_data_done_handler(const void *data, uint32_t len) { };
static inline uint32_t mcpp_baremetal_received_data_handler(const void *data, uint32_t len) { return 0; };
#endif

#ifdef __cplusplus
}
#endif
#endif
