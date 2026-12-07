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
#ifndef __MCX_IPC_NODE_H__
#define __MCX_IPC_NODE_H__

#include "mcx_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

bool mcx_ipc_node_is_running(mcx_node_id_t node);
bool mcx_ipc_node_is_opened(mcx_node_id_t node);
mcx_status_t mcx_ipc_node_open(mcx_node_id_t node);
mcx_status_t mcx_ipc_node_close(mcx_node_id_t node);
int mcx_ipc_node_send(mcx_node_id_t node, uint8_t *data, uint32_t len);

#ifdef __cplusplus
}
#endif
#endif
