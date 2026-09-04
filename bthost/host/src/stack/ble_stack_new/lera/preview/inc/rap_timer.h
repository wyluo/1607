/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#ifndef __RANGING_PROFILE_TIMER_H__
#define __RANGING_PROFILE_TIMER_H__

#include <stdint.h>

#define RAP_W4_REAL_TIME_RANGING_DATA_TIMEOUT_MS        (5000)
#define RAP_W4_RANGING_DATA_READY_TIMEOUT_MS            (5000)
#define RAP_W4_FIRST_ON_DEMAND_RANGING_DATA_TIMEOUT_MS  (5000)
#define RAP_W4_SUBSEQ_RANGING_DATA_TIMEOUT_MS           (1000)

typedef enum {
    RAP_TIMER_TYPE_W4_REAL_TIME_RANGING_DATA,
    RAP_TIMER_TYPE_W4_RANGING_DATA_READY,
    RAP_TIMER_TYPE_W4_FIRST_ON_DEMAND_RANGING_DATA,
    RAP_TIMER_TYPE_W4_SUBSEQ_ON_DEMAND_RANGING_DATA,
    RAP_TIMER_TYPE_NUM,
    RAP_TIMER_TYPE_INVALID = RAP_TIMER_TYPE_NUM,
} rap_timer_type_t;

typedef struct {
    uint8_t tids[RAP_TIMER_TYPE_NUM]; /** these timers can be multiplexed ( but only serveral bytes will be reduced, the current implementation is acceptable for simple logic) */
} rap_timer_identity_t;

void rap_timer_start(rap_timer_identity_t *p_tid, rap_timer_type_t type, void *args);
void rap_timer_stop(rap_timer_identity_t *p_tid, rap_timer_type_t type);
void rap_timer_restart(rap_timer_identity_t *p_tid, rap_timer_type_t type);
void rap_timer_stop_all(rap_timer_identity_t *p_tid);
bool rap_timer_is_running(rap_timer_identity_t *p_tid, rap_timer_type_t type);

#endif
