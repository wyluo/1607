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
#ifndef __MCX_NODE_H__
#define __MCX_NODE_H__

#include "mcx_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the node management subsystem.
 *
 * Populates the internal node-ops table from the link table.
 *
 * @return MCX_OK on success.
 */
mcx_status_t mcx_node_init(void);

/**
 * @brief Check whether a node has a registered backend and is usable.
 *
 * @param node Node ID to check.
 * @return true if the node has a valid ops backend, false otherwise.
 */
bool mcx_node_check_useful(mcx_node_id_t node);

/**
 * @brief Resolve the master (type-arbitration) node as seen from this core.
 *
 * Reuses the master/DSP convention: a DSP core (one that defines
 * MCX_DSP_NODE) is a leaf in the star topology and has exactly one directly
 * linked peer, which is the master; that peer node is returned. The master
 * core itself returns its own MCX_LOCAL_NODE.
 *
 * @return The master node ID, or MCX_NODE_NULL if it cannot be determined
 *         (e.g. a DSP core with zero or multiple links).
 */
mcx_node_id_t mcx_node_get_master(void);

/**
 * @brief Query the backend lifecycle indication used for ownership decisions.
 *
 * This is not guaranteed to be a physical power-state query.
 *
 * @param node Node ID to query.
 * @return true if the backend treats the node as externally managed.
 */
bool mcx_node_is_running(mcx_node_id_t node);

/**
 * @brief Query whether a node has been successfully opened.
 *
 * @param node Node ID to query.
 * @return true if the node is opened and ready, false otherwise.
 */
bool mcx_node_is_opened(mcx_node_id_t node);

/**
 * @brief Open (power on / boot) a node with reference counting.
 *
 * The first call boots the remote core only if it is not already running.
 * An externally started core retains an extra reference so balanced closes do
 * not power it off. Subsequent calls increment the count without rebooting.
 *
 * @param node Node ID to open.
 * @return MCX_OK on success.
 */
mcx_status_t mcx_node_open(mcx_node_id_t node);

/**
 * @brief Close a node with reference counting.
 *
 * Decrements the reference count. For a node booted by MCX, reaching zero
 * shuts down the remote core. An externally started node retains one reference
 * and is not powered off by balanced MCX closes.
 *
 * @param node Node ID to close.
 * @return MCX_OK on success, otherwise error code.
 */
mcx_status_t mcx_node_close(mcx_node_id_t node);

#ifdef __cplusplus
}
#endif
#endif
