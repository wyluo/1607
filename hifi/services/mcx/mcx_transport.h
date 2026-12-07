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
#ifndef __MCX_TRANSPORT_H__
#define __MCX_TRANSPORT_H__

#include "mcx_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Validate whether a raw buffer looks like a valid MCX message.
 *
 * Checks the magic number, accepts version 0 or the current MCX version, and
 * validates source and destination node ranges. The opaque type is not checked.
 *
 * @param msg Pointer to the message to inspect.
 * @return true if all checks pass, false otherwise.
 */
bool mcx_transport_is_mcx_message(const mcx_message_t *msg);

/**
 * @brief Initialize the transport layer.
 *
 * Populates the transport-ops table from the link table and initializes
 * every registered transport backend.
 *
 * @return MCX_OK on success.
 */
mcx_status_t mcx_transport_init(void);

/**
 * @brief Register the upper-layer receive callback.
 *
 * The callback is invoked by the transport layer for every incoming message
 * that is NOT a synchronous-request response (those are handled internally).
 *
 * @param recv_cb Receive callback to register.
 * @return MCX_OK on success.
 */
mcx_status_t mcx_transport_register_recv_cb(mcx_transport_recv_cb_t recv_cb);

/**
 * @brief Send a message through the transport layer.
 *
 * Automatically fills in version, magic, src_node, sequence, and checks
 * the message size against the backend limit.
 *
 * @param msg        Pointer to the message to send.
 * @param timeout_ms Timeout hint forwarded to the backend (0 = no wait).
 * @return MCX_OK on success, otherwise error code.
 */
mcx_status_t mcx_transport_send(mcx_message_t *msg, uint32_t timeout_ms);

/**
 * @brief Send a synchronous request and block until a response arrives.
 *
 * Acquires a slot from the fixed request-context pool, sends the message, and
 * waits up to @p timeout_ms for the matching response. RTOS builds wait on a
 * per-slot semaphore pre-created by mcx_transport_init(); bare-metal builds
 * poll the slot and call mcx_run() to pump inbound messages.
 *
 * @param msg           Pointer to the request message. The caller must set
 *                      MCX_FLAG_REQ_SYNC so the response uses this context.
 * @param[out] resp_msg On success, points to a heap-allocated response
 *                      message. Caller is responsible for freeing it.
 * @param timeout_ms    Maximum wait time in milliseconds.
 * @return MCX_OK on success, otherwise error code.
 */
mcx_status_t mcx_transport_request(mcx_message_t *msg, mcx_message_t **resp_msg, uint32_t timeout_ms);

/**
 * @brief Look up the transport ops bound to a given peer node.
 *
 * The transport layer maintains a peer-indexed table populated from the
 * MCX link table at init time. This accessor lets higher-level entry
 * points (e.g. mcx_received_handler / mcx_send_done_handler) decide
 * which transport should handle a raw buffer by looking at the
 * src_node field of the MCX header — avoiding a linear scan across
 * all compiled-in transports.
 *
 * @param peer Peer node ID (src_node for RX, dst_node for TX).
 * @return Pointer to the ops bound to @p peer, or NULL when no transport
 *         has been registered for that node.
 */
const mcx_transport_ops_t *mcx_transport_get_ops_by_peer(mcx_node_id_t peer);

#ifdef __cplusplus
}
#endif
#endif
