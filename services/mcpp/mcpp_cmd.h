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
#ifndef MCPP_CMD_SIMPLE_COMPILATION
#include "mcx.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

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

/* Variable-length DATA wire format: [MCPP_RPC_T header][data bytes]. The data
 * length is the total message length minus sizeof(MCPP_RPC_T), so the payload
 * size is bounded at runtime by the mcx heap and transport limits instead of a
 * compile-time fixed array. mcpp_cmd_send_rpc_data() builds this layout; use
 * these helpers to locate the data in a received DATA message. */
static inline uint8_t *mcpp_rpc_data_buf(uint8_t *ptr)
{
    return ptr + sizeof(MCPP_RPC_T);
}

static inline uint32_t mcpp_rpc_data_len(uint32_t len)
{
    return len - sizeof(MCPP_RPC_T);
}

typedef int32_t(*mcpp_rpc_cmd_handler_t)(uint8_t *ptr, uint16_t len, void *response_ctx);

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

int32_t mcpp_cmd_send_rpc_data(MCPP_RPC_T *rpc_cfg, uint8_t *ptr, uint16_t info_len, APP_MCPP_CORE_T core);

void mcpp_send_rsp_cmd(uint8_t *param, uint16_t length, APP_MCPP_CORE_T target_core);
void mcpp_send_no_rsp_cmd(uint8_t *param, uint16_t length, APP_MCPP_CORE_T target_core);

/* Register recv callbacks for a single endpoint. Called by mcpp_core_open_peer
 * for main cores (before mcx_open), and by mcpp_cmd_dsp_recv_setup for DSP cores. */
void mcpp_cmd_register_recv(mcx_endpoint_t ep);

/* DSP-only, idempotent: hook the mcpp channel to the system master (open the
 * reply channel, then register recv callbacks). Must run as the LAST step of
 * DSP-side init (mcpp_srv_open tail): recv registration sends REG_NOTIFY,
 * which releases the master-side presence gate, so requests dispatched
 * afterwards find the server fully ready instead of being echoed back as a
 * fake success while init is still running. */
#ifdef MCPP_DSP_CORE
void mcpp_cmd_dsp_recv_setup(void);
#endif

/* Send asynchronous response to the requesting peer after the server has
 * finished processing a claimed request (ret >= 0 in mcpp_mcx_request_cb).
 * For cross-core requests, response_ctx is an opaque mcx handle and this calls
 * mcx_respond(). For same-core OPEN/CLOSE/SET_CFG requests, response_ctx is a
 * pool-backed mcpp_srv_completion_t whose semaphore is released here to unblock
 * the caller waiting in _put_os_message_to_srv_thread(). NULL is a no-op (e.g.
 * same-core CTRL which stays async). */
void mcpp_cmd_respond_async(void *response_ctx);
#else
static inline void mcpp_cmd_received_client_cb_register(mcpp_rpc_cmd_handler_t handler) { };
static inline void mcpp_cmd_received_server_cb_register(mcpp_rpc_cmd_handler_t handler) { };

static inline int32_t mcpp_cmd_init(void) { return 0; };
static inline int32_t mcpp_cmd_deinit(void) { return 0; };
static inline bool mcpp_check_rpc_cmd(const void *data, uint16_t len) { return 0; };

static inline void mcpp_send_rsp_cmd(uint8_t *param, uint16_t length, APP_MCPP_CORE_T target_core) { };
static inline void mcpp_send_no_rsp_cmd(uint8_t *param, uint16_t length, APP_MCPP_CORE_T target_core) { };

static inline void mcpp_cmd_respond_async(void *response_ctx) { };
#endif

#ifdef __cplusplus
}
#endif
#endif
