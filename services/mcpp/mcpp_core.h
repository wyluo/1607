/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __MCPP_CORE_H__
#define __MCPP_CORE_H__

#include "app_mcpp_comm.h"
#ifndef MCPP_CMD_SIMPLE_COMPILATION
#include "mcx.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

bool mcpp_target_core_is_coprocessor(APP_MCPP_CORE_T server);
int32_t mcpp_core_open_peer(APP_MCPP_CORE_T peer);
int32_t mcpp_core_close_peer(APP_MCPP_CORE_T peer);
void mcpp_core_wait_peer_opened(APP_MCPP_CORE_T peer, uint32_t timeout_ms);

#ifndef MCPP_CMD_SIMPLE_COMPILATION
mcx_node_id_t mcpp_core_to_mcx_node(APP_MCPP_CORE_T core);
mcx_type_t mcpp_get_mcx_type(void);
void mcpp_mcx_setup(void);

mcx_endpoint_t mcpp_core_get_peer_endpoint(APP_MCPP_CORE_T peer);
#endif

#ifdef __cplusplus
}
#endif
#endif
