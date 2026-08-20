/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

 #ifndef __WALKIE_TALKIE_TICK_H__
 #define __WALKIE_TALKIE_TICK_H__

#ifdef __cplusplus
extern "C" {
#endif

void wt_ticks_init();

void wt_ticks_deinit();

void wt_ticks_kick_off();

void wt_ticks_stop();

bool wt_ticks_register_handler(uint32_t timeout, void handler(void *param));

void wt_ticks_set_hwtimer_start_check(bool flag);

bool wt_ticks_is_hwtimer_start_check();

uint32_t wt_ticks_get_kick_off_ticks();

#ifdef __cplusplus
}
#endif

#endif /* __WALKIE_TALKIE_TICK_H__ */

