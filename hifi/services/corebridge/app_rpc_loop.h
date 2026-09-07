/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifndef __APP_RPC_DEMO_H__
#define __APP_RPC_DEMO_H__

#ifdef BTH_AS_MAIN_MCU
#include "rpc_bth_dsp.h"
#else
#include "rpc_m55_dsp.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RTOS
void app_rpc_event_loop(void);
#else
void app_rpc_event_thread_init(void);
#endif

#ifdef __cplusplus
}
#endif
#endif
