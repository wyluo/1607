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
#ifndef __TZ_TRACE_H__
#define __TZ_TRACE_H__

#include "plat_types.h"
#include "hal_trace.h"

#define CMNS_TRC_STACK_SZ   0x400
#define CMNS_TRC_BUF_SZ     200

#ifdef ARM_CMSE
#define NS_CALL                             __attribute__((cmse_nonsecure_call))
typedef NS_CALL HAL_TRACE_APP_NOTIFY_T      NS_TRACE_APP_NOTIFY_T;
typedef NS_CALL HAL_TRACE_APP_OUTPUT_T      NS_TRACE_APP_OUTPUT_T;
#endif

struct CMNS_TRC_BUF {
    uint8_t stack[CMNS_TRC_STACK_SZ] ALIGNED(8);
    uint8_t buf[CMNS_TRC_BUF_SZ];
};

void cmns_trace_init(void);
void cmse_trace_init(void);
int TZ_cmse_register_ns_trace_callback_S(struct CMNS_TRC_BUF *buf,
                HAL_TRACE_APP_NOTIFY_T notif_cb, HAL_TRACE_APP_OUTPUT_T out_cb);
void cmse_set_ns_start_flag(int started);

#endif /* __TZ_TRACE_H__ */
