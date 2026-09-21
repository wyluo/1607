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
#ifndef __MCX_COREBRIDGE_H__
#define __MCX_COREBRIDGE_H__

#include "mcx_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* MCX corebridge transport version (independent from mcx framework version) */
#define MCX_COREBRIDGE_BRANCH "RC07"
#define MCX_COREBRIDGE_VERSION_MAJOR 1
#define MCX_COREBRIDGE_VERSION_MINOR 0
#define MCX_COREBRIDGE_VERSION_PATCH 0

#define MCX_COREBRIDGE_VERSION(a, b, c) (((a) << 16) | ((b) << 8) | (c))
#define MCX_COREBRIDGE_VERSION_CODE     MCX_COREBRIDGE_VERSION(MCX_COREBRIDGE_VERSION_MAJOR, MCX_COREBRIDGE_VERSION_MINOR, MCX_COREBRIDGE_VERSION_PATCH)

extern const mcx_node_ops_t mcx_corebridge_node_ops;
extern const mcx_transport_ops_t mcx_corebridge_transport_ops;

#ifdef __cplusplus
}
#endif
#endif
