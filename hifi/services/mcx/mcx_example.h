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
#ifndef __MCX_EXAMPLE_H__
#define __MCX_EXAMPLE_H__

#include "mcx_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Service name resolved to a type at runtime via mcx_type_alloc(). */
#define MCX_TYPE_NAME_DEMO "demo"

/**
 * @brief Initialize the MCX demo example.
 *
 * Allocates the "demo" service type via mcx_type_alloc(), then registers
 * send and request receive callbacks for that type on all peer nodes
 * defined in the link table and opens the channel towards each peer.
 */
void mcx_example_init(void);

/**
 * @brief De-initialize the MCX demo example.
 *
 * Re-resolves the "demo" service type via mcx_type_alloc() (cached on
 * DSP cores), unregisters all callbacks and closes the channel towards
 * each peer node.
 */
void mcx_example_deinit(void);

/**
 * @brief Run the MCX demo example.
 *
 * Exercises the four main MCX communication patterns in sequence for
 * every peer node defined in the link table:
 *   1. Synchronous send
 *   2. Asynchronous send
 *   3. Synchronous request (with response)
 *   4. Asynchronous request (with response callback)
 *
 * Calls mcx_example_deinit() only when the initial type allocation fails;
 * normal completion does not deinitialize the example.
 */
void mcx_example_main(void);

/** @brief Zero-copy send demo using mcx_msg_alloc/send/free. */
void mcx_example_send_zero_copy(void);

#ifdef __cplusplus
}
#endif
#endif
