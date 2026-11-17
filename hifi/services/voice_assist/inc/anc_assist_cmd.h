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
#ifndef __ANC_ASSIST_CMD_H__
#define __ANC_ASSIST_CMD_H__

#include "app_anc_assist_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

void anc_assist_cmd_received_client_cb_register(anc_assist_rpc_cmd_handler_t handler);
void anc_assist_cmd_received_server_cb_register(anc_assist_rpc_cmd_handler_t handler);

int32_t anc_assist_cmd_init(void);
int32_t anc_assist_cmd_deinit(void);

// Synchronous send with response (blocks until remote ACK)
void anc_assist_send_rsp_cmd(uint8_t *data, uint16_t len, APP_ANC_ASSIST_CORE_T target_core);
// Asynchronous send without response
void anc_assist_send_no_rsp_cmd(uint8_t *data, uint16_t len, APP_ANC_ASSIST_CORE_T target_core);
// Server-side ACK to client request
void anc_assist_cmd_ack(APP_ANC_ASSIST_CORE_T core_client, void *response_ctx);
void *anc_assist_cmd_take_response_ctx(void);

// Open a communication channel to the specified peer core
int32_t anc_assist_core_channel_open(APP_ANC_ASSIST_CORE_T peer_core);
// Close a communication channel to the specified peer core
int32_t anc_assist_core_channel_close(APP_ANC_ASSIST_CORE_T peer_core);

#ifdef __cplusplus
}
#endif

#endif
