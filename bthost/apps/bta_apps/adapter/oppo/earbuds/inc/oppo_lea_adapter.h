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

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void oppo_lea_adapt_init(void);

void oppo_lea_adapt_deinit(void);

bool oppo_lea_adapt_nv_record_get_lea_switch_state(uint8_t *pBdAddr, uint8_t *switch_state);

bool oppo_lea_adapt_nv_record_set_lea_switch_state(uint8_t *pBdAddr, uint8_t switch_state);

uint8_t oppo_lea_adapt_get_lea_call_state(const uint8_t *pBdAddr);

bool oppo_lea_adapt_3way_call_hold_active_and_accept_other(const uint8_t *pBdAddr);

bool oppo_lea_adapt_3way_call_keep_active_and_release_other(const uint8_t *pBdAddr);

bool oppo_lea_adapt_check_is_lea_connected(const uint8_t *pBdAddr);

bool oppo_lea_adapt_is_remote_support_lea(const uint8_t *pBdAddr);

void oppo_lea_adapt_lea_feature_control(bool enable);

#ifdef __cplusplus
}
#endif
