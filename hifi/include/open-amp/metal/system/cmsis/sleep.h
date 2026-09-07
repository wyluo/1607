/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

#ifndef __METAL_SLEEP__H__
#error "Include metal/sleep.h instead of metal/cmsis/sleep.h"
#endif

#include "hal_timer.h"
#include "cmsis_os.h"

#ifndef __METAL_CMSIS_SLEEP_H__
#define __METAL_CMSIS_SLEEP_H__

#ifdef __cplusplus
extern "C" {
#endif

#define METAL_TIMER_USEC_ALIGNED(u_sec)     (u_sec / 1000)

static inline int __metal_sleep_usec(unsigned int usec)
{
    /**
     * TODO: we donnot have any delay api which support usec delay
     *       but also schedule thread
     */
    if (usec < 1000) {
        hal_sys_timer_delay_us(usec);
        return 0;
    }

    if (osDelay(METAL_TIMER_USEC_ALIGNED(usec)) == osOK) {
        return 0;
    } else {
        return 1;
    }
}

#ifdef __cplusplus
}
#endif

#endif /* __METAL_CMSIS_SLEEP_H__ */
