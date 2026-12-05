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
#ifndef __MCX_IPC_H__
#define __MCX_IPC_H__

#include "mcx_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* MCX IPC transport version (independent from mcx framework version) */
#define MCX_IPC_BRANCH "RC07"
#define MCX_IPC_VERSION_MAJOR 1
#define MCX_IPC_VERSION_MINOR 0
#define MCX_IPC_VERSION_PATCH 0

#define MCX_IPC_VERSION(a, b, c) (((a) << 16) | ((b) << 8) | (c))
#define MCX_IPC_VERSION_CODE     MCX_IPC_VERSION(MCX_IPC_VERSION_MAJOR, MCX_IPC_VERSION_MINOR, MCX_IPC_VERSION_PATCH)

extern const mcx_node_ops_t mcx_ipc_node_ops;
extern const mcx_transport_ops_t mcx_ipc_transport_ops;

#ifdef __cplusplus
}
#endif
#endif
