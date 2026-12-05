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
#ifndef __MCX_H__
#define __MCX_H__

#include "mcx_comm.h"
#include "mcx_utils.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the MCX framework.
 *
 * Sets up the internal heap, node management, transport layer, mailbox
 * queue, and worker thread (when an RTOS backend is enabled). This
 * function is idempotent — subsequent calls are silently ignored.
 */
void mcx_init(void);

/**
 * @brief Main-loop pump for MCX.
 *
 * Must be called in a tight loop from application code:
 *     while (1) { mcx_run(); }
 *
 * Behavior selected at compile time by MCX_HAS_OS (in mcx_comm.h):
 *   - MCX_HAS_OS == 1 (RTOS build; NuttX via CMSIS-RTOS2 shim is fine):
 *     a dedicated worker thread drains the mailbox. mcx_run() is a no-op.
 *   - MCX_HAS_OS == 0 (bare-metal): a hardware timer sets a pending flag and
 *     mcx_run() drains the mailbox in thread context (never in ISR).
 */
void mcx_run(void);

/* MCAPI-style API: void return + trailing mcx_status_t* out-param, opaque
 * endpoint handles, and _i asynchronous variants (test/wait/cancel). */

/**
 * @brief Allocate (or look up) a service @p type by name from the master core.
 *
 * Lets applications avoid hard-coding numeric type values. A single master
 * core (the one that does NOT define MCX_DSP_NODE) owns a name->type mapping
 * table and arbitrates allocation:
 *   - First request for a given @p name reserves a fresh type value.
 *   - Subsequent requests for the SAME @p name (from any core) return the
 *     same value, so both ends of a channel agree on the numeric type without
 *     a shared compile-time table.
 *
 * On a DSP core this forwards a blocking request to the master over the
 * existing request/response transport and blocks up to
 * MCX_TYPE_ALLOC_TIMEOUT_MS (covers the master-not-ready case). On the master
 * core it resolves locally with no IPC.
 *
 * @param name        NUL-terminated service name (1..MCX_TYPE_NAME_MAX_LEN-1).
 * @param[out] out_type Receives the assigned type when status==MCX_OK.
 * @param[out] status MCX_OK on success; otherwise MCX_ERR_INVALID_PARAM,
 *                    MCX_ERR_NOT_INIT, MCX_ERR_NO_MEM, MCX_ERR_TYPE_NAME,
 *                    MCX_ERR_TYPE_FULL, MCX_ERR_NO_MASTER, MCX_ERR_TIMEOUT,
 *                    MCX_ERR_MSG_TRUNCATED, or a transport/backend error.
 */
void mcx_type_alloc(const char *name, mcx_type_t *out_type, mcx_status_t *status);

/**
 * @brief Resolve the system master node as seen from this core.
 *
 * The system has a single master (type-arbitration) node. A DSP leaf core
 * returns its one directly-linked peer (the master); a master core returns
 * its own local node. Callers that only ever talk to the master (e.g. a DSP
 * server registering its receive callbacks) should use this instead of
 * scanning the node space.
 *
 * @return The master node ID, or MCX_NODE_NULL if it cannot be determined.
 */
mcx_node_id_t mcx_get_master_node(void);

/**
 * @brief Resolve a remote endpoint handle (local domain/node/type tuple).
 *
 * Mirrors mcapi_endpoint_get(): packs a peer @p node and service @p type into
 * an opaque handle that every send/request API accepts. Uses the local
 * communication domain (MCX_DOMAIN_LOCAL) implicitly. For a caller-chosen
 * domain, use mcx_endpoint_get_with_domain().
 *
 * @param node        Target node ID.
 * @param type        Service channel / port.
 * @param[out] status MCX_OK, or MCX_ERR_ENDP_INVALID on a bad tuple.
 * @return The endpoint handle (MCX_ENDPOINT_NULL on failure).
 */
mcx_endpoint_t mcx_endpoint_get(mcx_node_id_t node,
                        mcx_type_t type,
                        mcx_status_t *status);

/**
 * @brief Resolve a remote endpoint handle with an explicit domain.
 *
 * Same as mcx_endpoint_get() but lets the caller pick the communication
 * domain. Useful when routing across non-local domains.
 *
 * @param domain      Communication domain (use MCX_DOMAIN_LOCAL for default).
 * @param node        Target node ID.
 * @param type        Service channel / port.
 * @param[out] status MCX_OK, or MCX_ERR_ENDP_INVALID on a bad tuple.
 * @return The endpoint handle (MCX_ENDPOINT_NULL on failure).
 */
mcx_endpoint_t mcx_endpoint_get_with_domain(uint32_t domain,
                        mcx_node_id_t node,
                        mcx_type_t type,
                        mcx_status_t *status);

/**
 * @brief Convenience wrapper: resolve a remote endpoint and open the channel.
 *
 * Combines mcx_endpoint_get() and mcx_open() into a single call: builds the
 * endpoint handle for (MCX_DOMAIN_LOCAL, @p node, @p type) and opens the
 * underlying transport to @p node.
 *
 * On failure the returned handle is MCX_ENDPOINT_NULL and @p status carries
 * the error code (MCX_ERR_ENDP_INVALID for a bad node/type, or the open
 * error). On success the endpoint is ready for send/request calls.
 *
 * @param node        Target node ID.
 * @param type        Service channel / port.
 * @param[out] status MCX_OK on success, otherwise an error code.
 * @return The endpoint handle (MCX_ENDPOINT_NULL on failure).
 */
mcx_endpoint_t mcx_endpoint_open(mcx_node_id_t node,
                        mcx_type_t type,
                        mcx_status_t *status);

/**
 * @brief Open the channel to the peer described by @p ep.
 *
 * Replaces mcx_type_init(): initializes the local channel and opens the peer
 * node transport when required, but does not wait for the peer core to boot.
 *
 * On DSP cores, receive readiness is reported only after the endpoint is open
 * and the corresponding receive callback is registered, so either call order is
 * supported. Unregistering the callback or closing the endpoint withdraws that
 * readiness. The call that first completes this combination must run after all
 * application receive and response dependencies are initialized.
 *
 * @param ep          Remote endpoint handle.
 * @param[out] status MCX_OK on success, otherwise an error code.
 */
void mcx_open(mcx_endpoint_t ep, mcx_status_t *status);

/**
 * @brief Close the channel to the peer described by @p ep.
 *
 * Replaces mcx_type_deinit().
 *
 * @param ep          Remote endpoint handle.
 * @param[out] status MCX_OK on success, otherwise an error code.
 */
void mcx_close(mcx_endpoint_t ep, mcx_status_t *status);

/**
 * @brief Wait for the peer of @p ep to finish booting.
 *
 * mcx_open() returns immediately after kicking off the peer core's boot.
 * Master data-send/request paths perform bounded peer-boot and registration
 * waits when needed. DSP peer-open waits are no-ops, and response sending has
 * no fallback wait.
 *
 * @param ep          Endpoint handle whose peer node should be ready.
 * @param timeout_ms  Maximum wait time in milliseconds.
 * @param[out] status MCX_OK on success, MCX_ERR_TIMEOUT on timeout, otherwise
 *                    an error code.
 */
void mcx_wait_opened(mcx_endpoint_t ep, uint32_t timeout_ms, mcx_status_t *status);

/**
 * @brief Blocking fire-and-forget send.
 *
 * @param ep          Destination endpoint handle.
 * @param ptr         Pointer to payload (may be NULL when @p len is 0).
 * @param len         Payload length in bytes.
 * @param[out] status MCX_OK on success, otherwise an error code.
 */
void mcx_send(mcx_endpoint_t ep,
                        const uint8_t *ptr,
                        uint16_t len,
                        mcx_status_t *status);

/**
 * @brief Asynchronous fire-and-forget send (MCAPI _i variant).
 *
 * Submission may perform bounded readiness waiting before enqueueing.
 * Transmission and the optional @p async_cb are handled asynchronously from
 * mcx_run()/the worker thread. For a valid endpoint, a non-NULL @p request is
 * completed with the submission result before return; it does not track
 * transmission or callback execution.
 *
 * @param ep          Destination endpoint handle.
 * @param ptr         Pointer to payload (may be NULL when @p len is 0).
 * @param len         Payload length in bytes.
 * @param async_cb    Optional callback invoked after the transport send attempt.
 * @param user_data   Opaque pointer forwarded to @p async_cb.
 * @param[out] request Caller-owned request handle (may be NULL).
 * @param[out] status MCX_OK if accepted, otherwise an error code.
 */
void mcx_send_i(mcx_endpoint_t ep,
                        const uint8_t *ptr,
                        uint16_t len,
                        mcx_message_async_cb_t async_cb,
                        void *user_data,
                        mcx_request_t *request,
                        mcx_status_t *status);

/**
 * @brief Register a callback for incoming send-type messages on @p ep.
 *
 * @p ep encodes the source node (peer) and the service type to listen on.
 *
 * @param ep          Local listening endpoint (peer node + service type).
 * @param callback    Callback (set NULL to unregister).
 * @param[out] status MCX_OK on success, otherwise an error code.
 */
void mcx_recv_send_register(mcx_endpoint_t ep,
                        mcx_message_recv_send_cb_t callback,
                        mcx_status_t *status);

/**
 * @brief Blocking request/response.
 *
 * @param ep          Destination endpoint handle.
 * @param ptr         Request payload (may be NULL when @p ptr_len is 0).
 * @param ptr_len     Request payload length in bytes.
 * @param[out] resp   Response buffer.
 * @param[in,out] resp_len On entry, size of @p resp; on exit, bytes received.
 * @param timeout_ms  Maximum wait time in milliseconds; 0 = do not wait
 *                    (MCAPI_TIMEOUT_NO_WAIT). MCX_WAIT_FOREVER waits forever
 *                    on RTOS; the bare-metal transport treats 0xFFFFFFFF as
 *                    an ordinary finite millisecond budget.
 * @param[out] status MCX_OK on success, MCX_ERR_MSG_TRUNCATED if @p resp was
 *                    too small, otherwise an error code.
 */
void mcx_request(mcx_endpoint_t ep,
                        const uint8_t *ptr,
                        uint16_t ptr_len,
                        uint8_t *resp,
                        uint32_t *resp_len,
                        uint32_t timeout_ms,
                        mcx_status_t *status);

/**
 * @brief Asynchronous request (MCAPI _i variant).
 *
 * Submission may perform bounded readiness waiting before enqueueing. The
 * response is delivered asynchronously to @p async_cb and/or written into
 * @p request's bound buffer; completion is observed with mcx_test()/mcx_wait().
 *
 * @param ep          Destination endpoint handle.
 * @param ptr         Request payload (may be NULL when @p len is 0).
 * @param len         Request payload length in bytes.
 * @param async_cb    Optional callback invoked with the response payload.
 * @param user_data   Opaque pointer forwarded to @p async_cb.
 * @param[out] request Caller-owned request handle (may be NULL).
 * @param[out] status MCX_OK if accepted, otherwise an error code.
 */
void mcx_request_i(mcx_endpoint_t ep,
                        const uint8_t *ptr,
                        uint16_t len,
                        mcx_message_async_cb_t async_cb,
                        void *user_data,
                        mcx_request_t *request,
                        mcx_status_t *status);

/**
 * @brief Register a callback for incoming request-type messages on @p ep.
 *
 * @param ep          Local listening endpoint (peer node + service type).
 * @param callback    Callback (set NULL to unregister).
 * @param[out] status MCX_OK on success, otherwise an error code.
 */
void mcx_recv_request_register(mcx_endpoint_t ep,
                        mcx_message_recv_request_cb_t callback,
                        mcx_status_t *status);

/**
 * @brief Send a response to a previously received request.
 *
 * The destination is taken from @p response_ctx, so no endpoint is needed.
 *
 * @param response_ctx Opaque context obtained from the request callback.
 * @param ptr          Response payload (may be NULL when @p len is 0).
 * @param len          Response payload length in bytes.
 * @param[out] status  MCX_OK on success, otherwise an error code.
 */
void mcx_respond(void *response_ctx,
                        const uint8_t *ptr,
                        uint16_t len,
                        mcx_status_t *status);

/* ---- Asynchronous request completion (test / wait / cancel) ---- */

/**
 * @brief Poll an asynchronous request for completion (mcapi_test).
 *
 * @param request     Request handle previously filled by an _i() call.
 * @param[out] status On completion, the request's final status; if still
 *                    pending, MCX_PENDING.
 * @return true if the request has completed (or was cancelled), false if it
 *         is still in flight.
 */
bool mcx_test(mcx_request_t *request, mcx_status_t *status);

/**
 * @brief Block until an asynchronous request completes (mcapi_wait).
 *
 * @param request     Request handle previously filled by an _i() call.
 * @param timeout_ms  Maximum wait time in milliseconds; 0 = do not wait
 *                    (MCAPI_TIMEOUT_NO_WAIT), MCX_WAIT_FOREVER = wait
 *                    indefinitely.
 * @param[out] status The request's final status, or MCX_ERR_WAIT_TIMEOUT.
 * @return true if the request completed within @p timeout_ms.
 */
bool mcx_wait(mcx_request_t *request, uint32_t timeout_ms, mcx_status_t *status);

/**
 * @brief Cancel an outstanding asynchronous request (mcapi_cancel).
 *
 * @param request     Request handle previously filled by an _i() call.
 * @param[out] status MCX_OK if cancelled or already not in flight;
 *                    MCX_ERR_REQUEST_INVALID for a malformed/stale handle.
 */
void mcx_cancel(mcx_request_t *request, mcx_status_t *status);

/* ---- Zero-copy message allocation (advanced) ----
 * Ownership: mcx_msg_send() caller frees; mcx_msg_send_i() framework frees. */

/**
 * @brief Allocate a message on the MCX heap for zero-copy send.
 * @return Message pointer, or NULL if heap exhausted.
 */
mcx_message_t *mcx_msg_alloc(mcx_type_t type, mcx_node_id_t dst_node,
    uint32_t payload_len, uint32_t extension_len);

/**
 * @brief Get the writable payload pointer of an allocated message.
 */
uint8_t *mcx_msg_payload_ptr(mcx_message_t *msg);

/**
 * @brief Free a message allocated with mcx_msg_alloc().
 *        Do NOT call after mcx_msg_send_i() (framework owns it).
 */
void mcx_msg_free(mcx_message_t *msg);

/* ---- Raw pre-built message senders (advanced) ---- */

/**
 * @brief Send a pre-built message (blocking).
 *
 * @param msg         Pointer to the message.
 * @param[out] status MCX_OK on success, otherwise an error code.
 */
void mcx_msg_send(mcx_message_t *msg, mcx_status_t *status);

/**
 * @brief Send a pre-built message asynchronously.
 *
 * Submission may perform bounded readiness waiting before enqueueing;
 * transmission and callback dispatch are asynchronous.
 *
 * @param msg         Pointer to the message.
 * @param async_cb    Optional completion callback (may be NULL).
 * @param user_data   Opaque pointer forwarded to @p async_cb.
 * @param[out] status MCX_OK if accepted, otherwise an error code.
 */
void mcx_msg_send_i(mcx_message_t *msg,
                        mcx_message_async_cb_t async_cb,
                        void *user_data,
                        mcx_status_t *status);

/**
 * @brief Send a pre-built request message (blocking).
 *
 * @param msg           Pointer to the request message.
 * @param[out] resp_msg On success, a heap-allocated response message (the
 *                      caller must free it via the MCX heap).
 * @param timeout_ms    Maximum wait time in milliseconds.
 * @param[out] status   MCX_OK on success, otherwise an error code.
 */
void mcx_msg_request(mcx_message_t *msg,
                        mcx_message_t **resp_msg,
                        uint32_t timeout_ms,
                        mcx_status_t *status);

/**
 * @brief Send a pre-built request message asynchronously.
 *
 * Submission may perform bounded readiness waiting before enqueueing;
 * response and callback processing are asynchronous.
 *
 * @param msg         Pointer to the request message.
 * @param async_cb    Callback invoked with the response payload.
 * @param user_data   Opaque pointer forwarded to @p async_cb.
 * @param[out] status MCX_OK if accepted, otherwise an error code.
 */
void mcx_msg_request_i(mcx_message_t *msg,
                        mcx_message_async_cb_t async_cb,
                        void *user_data,
                        mcx_status_t *status);

/**
 * @brief Transport-agnostic RX entry point for the outside-world dispatcher.
 *
 * Routes the raw buffer to the MCX transport selected by its src_node.
 *
 * @param data Pointer to the raw received buffer.
 * @param len  Length of the buffer in bytes.
 * @return Number of bytes consumed (currently always @p len).
 */
unsigned int mcx_received_handler(const void *data, unsigned int len);

/**
 * @brief Transport-agnostic TX-done entry point for the outside-world dispatcher.
 *
 * Companion of @ref mcx_received_handler. Validates the message buffer and
 * forwards it to the transport selected by the message header's dst_node when
 * that transport provides a send_done_handler hook.
 *
 * @param data Pointer to a valid MCX message buffer whose transmission completed.
 * @param len  Length of the buffer in bytes.
 */
void mcx_send_done_handler(const void *data, unsigned int len);

#ifdef __cplusplus
}
#endif
#endif
