/****************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#ifndef __BTS_RL2C_API_H__
#define __BTS_RL2C_API_H__

/*
 * RL2C (Restricted L2CAP) encapsulates the L2CAP interface.
 */

#include "bt_base_types.h"

typedef enum
{
    BT_RL2C_EVENT_OPEN,
    BT_RL2C_EVENT_CLOSED,

    BT_RL2C_EVENT_SEND_DONE,
    BT_RL2C_EVENT_RECV_DATA,
} bt_rl2c_event_t;

typedef uint32_t bt_rl2c_connhdl_t;

typedef struct
{
    bt_rl2c_connhdl_t connhdl;
    uint8_t error_code;

    union {
        // params for OPEN event
        struct {
            bool is_initiator;
        } open;
        // params for SEND_DONE event
        struct {
            void *context;
            uint16_t tx_credits;
        } send_done;
        // params for RECV_DATA event
        struct {
            uint16_t size;
            const uint8_t *data;
        } recv_data;
    } params;
} bt_rl2c_event_params_t;

typedef void (*bt_rl2c_event_cb_t)(bt_addr_type_t addr_type, const bt_bdaddr_t *addr, bt_rl2c_event_t event, const bt_rl2c_event_params_t *param);
typedef bool (*bt_rl2c_connect_req_cb_t)(bt_addr_type_t addr_type, const bt_bdaddr_t *addr);

typedef struct
{
    bt_rl2c_event_cb_t event_cb;
    bt_rl2c_connect_req_cb_t conn_req_cb;
} bt_rl2c_callbacks_t;

#ifdef __cplusplus
extern "C" {
#endif

bool bts_rl2c_create_port(uint16_t psm, const bt_rl2c_callbacks_t *callbacks);

bool bts_rl2c_remove_port(uint16_t psm);

bool bts_rl2c_listen(uint16_t psm);

bool bts_rl2c_send_data(bt_rl2c_connhdl_t rl2c_handle, const uint8_t *data, uint16_t size, void *context);

#ifdef __cplusplus
}
#endif

#endif /* __BTS_RL2C_API_H__ */
