/***************************************************************************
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
#ifndef __MCX_COREBRIDGE_TRANSPORT_H__
#define __MCX_COREBRIDGE_TRANSPORT_H__

#include "mcx_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MCX_COREBRIDGE_MAX_MSG_SIZE
#define MCX_COREBRIDGE_MAX_MSG_SIZE 512
#endif

typedef struct {
    uint16_t    core;
    uint16_t    rsp_cmd;
    uint16_t    no_rsp_cmd;
} mcx_corebridge_transport_cmd_cfg_t;

/**
 * @brief Load the RPC command configuration for all corebridge links.
 */
void mcx_corebridge_load_cmd_cfg(void);

/**
 * @brief Initialize the corebridge transport.
 * @param config Reserved (pass NULL).
 * @return MCX_OK on success.
 */
mcx_status_t mcx_corebridge_transport_init(void *config);

/**
 * @brief De-initialize the corebridge transport.
 * @return MCX_OK on success.
 */
mcx_status_t mcx_corebridge_transport_deinit(void);

/**
 * @brief Send a message via corebridge RPC.
 * @param msg        Pointer to the message to send.
 * @param timeout_ms Timeout hint (currently unused by corebridge).
 * @return MCX_OK on success.
 */
mcx_status_t mcx_corebridge_transport_send(mcx_message_t *msg, uint32_t timeout_ms);

/**
 * @brief Register the receive callback for corebridge transport.
 * @param recv_cb Callback to invoke on incoming messages.
 * @return MCX_OK on success.
 */
mcx_status_t mcx_corebridge_transport_register_recv_cb(mcx_transport_recv_cb_t recv_cb);

/**
 * @brief Get the maximum single-message size for corebridge transport.
 * @return MCX_COREBRIDGE_MAX_MSG_SIZE.
 */
uint32_t mcx_corebridge_transport_get_max_msg_size(void);

#ifdef __cplusplus
}
#endif
#endif
