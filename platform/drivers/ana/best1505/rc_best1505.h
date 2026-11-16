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
#ifndef __RC_BEST1505_H__
#define __RC_BEST1505_H__

#ifdef __cplusplus
extern "C" {
#endif

enum RC_2M_CLOCK_USER_T {
    RC_2M_CLOCK_USER_CAPSENSOR          = (1 << 0),
    RC_2M_CLOCK_USER_DIG_FAST_WAKEUP    = (1 << 1),
    RC_2M_CLOCK_USER_PMU_FAST_WAKEUP    = (1 << 2),
};

int rc_clock_calib(void);

void rc_clock_enable(void);

void rc_clock_disable(void);

void rc_2m_clock_enable(enum RC_2M_CLOCK_USER_T user);

void rc_2m_clock_disable(enum RC_2M_CLOCK_USER_T user);

#ifdef __cplusplus
}
#endif

#endif

