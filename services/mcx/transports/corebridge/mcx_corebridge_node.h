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
#ifndef __MCX_COREBRIDGE_NODE_H__
#define __MCX_COREBRIDGE_NODE_H__

#include "mcx_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Check if a corebridge-managed node is currently running.
 * @param node Node ID to query.
 * @return true if the node is running, false otherwise.
 */
bool mcx_corebridge_node_is_running(mcx_node_id_t node);

/**
 * @brief Check if a corebridge-managed node has been opened.
 * @param node Node ID to query.
 * @return true if the node is opened and ready, false otherwise.
 */
bool mcx_corebridge_node_is_opened(mcx_node_id_t node);

/**
 * @brief Open (boot) a corebridge-managed node.
 * @param node Node ID to open.
 * @return MCX_OK on success.
 */
mcx_status_t mcx_corebridge_node_open(mcx_node_id_t node);

/**
 * @brief Close (shut down) a corebridge-managed node.
 * @param node Node ID to close.
 * @return MCX_OK on success.
 */
mcx_status_t mcx_corebridge_node_close(mcx_node_id_t node);

#ifdef __cplusplus
}
#endif
#endif
