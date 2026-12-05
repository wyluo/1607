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
#ifndef __MCX_UTILS_H__
#define __MCX_UTILS_H__

#include "mcx_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the MCX internal heap.
 *
 * Registers a static buffer of @ref MCX_MSG_BUFFER_SIZE bytes as the
 * memory pool for all MCX message allocations.
 */
void mcx_heap_init(void);

/**
 * @brief Allocate memory from the MCX internal heap.
 *
 * The returned buffer is zero-initialized.
 *
 * @param size Number of bytes to allocate.
 * @return Pointer to the allocated buffer, or NULL on failure.
 */
uint8_t *mcx_heap_malloc(uint32_t size);

/**
 * @brief Free memory previously allocated by @ref mcx_heap_malloc.
 *
 * @param buff Pointer to the buffer to free (NULL is safely ignored).
 */
void mcx_heap_free(void *buff);

/**
 * @brief Get the current free size of the MCX internal heap.
 *
 * @return Number of free bytes remaining.
 */
uint32_t mcx_heap_get_free_size(void);

/**
 * @brief Compute the total serialized size of an MCX message.
 *
 * Total size = sizeof(mcx_message_t) + extension_len + payload_len.
 *
 * @param msg Pointer to the message.
 * @return Total size in bytes (header + extension + payload).
 */
uint32_t mcx_message_get_size(const mcx_message_t *msg);

/**
 * @brief Deep-clone an MCX message.
 *
 * Allocates a new buffer from the MCX heap and copies the entire message
 * (header, extension, and payload).
 *
 * @param msg Pointer to the source message.
 * @return Pointer to the cloned message, or NULL if allocation fails.
 */
mcx_message_t *mcx_message_clone(const mcx_message_t *msg);

/**
 * @brief Validate whether a raw buffer carries a well-formed MCX message.
 *
 * Checks performed:
 *  1. data is not NULL;
 *  2. len is large enough for an mcx_message_t header;
 *  3. magic field equals MCX_MSG_MAGIC;
 *  4. sizeof(mcx_message_t) + extension_len + payload_len <= len, so a
 *     forged ext/payload length cannot trigger out-of-bound reads.
 *
 * @param data Pointer to the received buffer (const, never modified).
 * @param len  Total size of the buffer in bytes.
 * @return true if the buffer is a valid MCX message; false otherwise.
 */
bool mcx_is_valid_message_buffer(const void *data, uint32_t len);

/**
 * @brief Log MCX message details for debugging.
 *
 * Gated by MCX_VERBOSE_TRACE (see mcx_cfg.h). When the switch is 0, the
 * logging call and formatting are compiled out. The fallback macro void-casts
 * its arguments, so expressions with side effects are still evaluated.
 *
 * @param tag Log tag prefix.
 * @param msg Pointer to the message to log.
 */
#if MCX_VERBOSE_TRACE
void mcx_log_message(const char *tag, const mcx_message_t *msg);
#else
#define mcx_log_message(tag, msg) do { (void)(tag); (void)(msg); } while (0)
#endif

/**
 * @brief Get a short, human-readable name for a node ID.
 *
 * Returns a static string such as "BTH", "M55", "HIFI", etc., useful for
 * logging and diagnostics. Unknown nodes return "??".
 *
 * @param node Node ID.
 * @return Static string name (never NULL).
 */
const char *mcx_node_name(mcx_node_id_t node);

#ifdef __cplusplus
}
#endif
#endif
