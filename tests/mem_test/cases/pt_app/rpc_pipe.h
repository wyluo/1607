/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __RPC_PIPE_H__
#define __RPC_PIPE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdbool.h"
#include "stdint.h"

enum RPC_PIPE_ID_T {
    RPC_PIPE_ID_0,
    RPC_PIPE_ID_1,
    RPC_PIPE_ID_2,
    RPC_PIPE_ID_3,
    RPC_PIPE_ID_4,

    RPC_PIPE_QTY
};

enum RPC_PIPE_MSG_HDR_ID_T {
    RPC_PIPE_MSG_HDR_0 = 0x7869,
    RPC_PIPE_MSG_HDR_1 = 0x786A,
    RPC_PIPE_MSG_HDR_2 = 0x786B,
    RPC_PIPE_MSG_HDR_3 = 0x786C,
    RPC_PIPE_MSG_HDR_4 = 0x786D,
};

struct RPC_PIPE_MSG_HDR_T {
    uint16_t id : 15;
    uint16_t reply: 1;
};

struct RPC_PIPE_MSG_T {
    struct RPC_PIPE_MSG_HDR_T header;
    uint16_t cmd;
    uint32_t param;
    uint32_t result;
    uint32_t ext_size;
    uint8_t ext_data[32];
};

typedef int (*RPC_PIPE_RPC_SEND_CB_T)(const void *data, unsigned int len);

typedef void (*RPC_PIPE_MSG_RECV_CB_T)(struct RPC_PIPE_MSG_T *msg, int reply);
typedef void (*RPC_PIPE_MSG_SEND_CB_T)(struct RPC_PIPE_MSG_T *msg, int reply);

typedef void (*RPC_PIPE_TX_DATA_HDLR_T)(const void *data, unsigned int len);
typedef unsigned int (*RPC_PIPE_RX_DATA_HDLR_T)(const void *data, unsigned int len);

int rpc_pipe_init(enum RPC_PIPE_ID_T id, bool init);

int rpc_pipe_open(enum RPC_PIPE_ID_T id, RPC_PIPE_RPC_SEND_CB_T callback);

int rpc_pipe_close(enum RPC_PIPE_ID_T id);

int rpc_pipe_send_cmd(enum RPC_PIPE_ID_T id, uint32_t cmd, uint32_t param, uint32_t result);

int rpc_pipe_send_cmd_ext(enum RPC_PIPE_ID_T id, uint32_t cmd, uint32_t param, uint32_t result,
    uint8_t *ext_data, uint32_t ext_size);

int rpc_pipe_send_rsp(enum RPC_PIPE_ID_T id, uint32_t cmd, uint32_t result);

void rpc_pipe_setup_rpc_send_callback(enum RPC_PIPE_ID_T id, RPC_PIPE_RPC_SEND_CB_T callback);

void rpc_pipe_setup_msg_send_callback(enum RPC_PIPE_ID_T id, RPC_PIPE_MSG_SEND_CB_T callback);

void rpc_pipe_setup_msg_recv_callback(enum RPC_PIPE_ID_T id, RPC_PIPE_MSG_RECV_CB_T callback);

RPC_PIPE_RX_DATA_HDLR_T rpc_pipe_get_rx_handler(enum RPC_PIPE_ID_T id);

RPC_PIPE_TX_DATA_HDLR_T rpc_pipe_get_tx_handler(enum RPC_PIPE_ID_T id);

enum RPC_PIPE_ID_T rpc_pipe_get_pipe_id(struct RPC_PIPE_MSG_T *msg);

bool rpc_pipe_is_ext_msg(struct RPC_PIPE_MSG_T *msg);

int rpc_pipe_pack_msg(enum RPC_PIPE_ID_T id, struct RPC_PIPE_MSG_T *msg,
    uint32_t cmd, uint32_t param, uint32_t result, bool reply,
    bool extend, uint8_t *ext_data, uint32_t ext_size);

#ifdef __cplusplus
}
#endif

#endif
