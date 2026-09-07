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
#ifndef __MCX_IPC_TRANSPORT_H__
#define __MCX_IPC_TRANSPORT_H__

#include "mcx_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

unsigned int mcx_ipc_received_handler(const void *data, unsigned int len);
void mcx_ipc_send_done_handler(const void* data, unsigned int len);

mcx_status_t mcx_ipc_transport_init(void *config);
mcx_status_t mcx_ipc_transport_deinit(void);
mcx_status_t mcx_ipc_transport_send(mcx_message_t *msg, uint32_t timeout_ms);
mcx_status_t mcx_ipc_transport_register_recv_cb(mcx_transport_recv_cb_t recv_cb);
uint32_t mcx_ipc_transport_get_max_msg_size(void);

#ifdef __cplusplus
}
#endif
#endif
