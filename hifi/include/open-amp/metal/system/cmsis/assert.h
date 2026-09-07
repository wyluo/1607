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

#ifndef __METAL_ASSERT__H__
#error "Include metal/assert.h instead of metal/cmsis/assert.h"
#endif

#include "hal_trace.h"
#include <metal/log.h>

#ifndef __METAL_CMSIS_ASSERT_H__
#define __METAL_CMSIS_ASSERT_H__

#ifdef __cplusplus
extern "C" {
#endif

extern void metal_log_flush(void);
#define metal_sys_assert(cond)                  \
    do {                                        \
        if (!(cond)) {                          \
            metal_log_flush();                  \
            ASSERT(0, "metal layer corrupt");   \
        }                                       \
    } while (0)

#ifdef __cplusplus
}
#endif

#endif /* __METAL_CMSIS_ASSERT_H__ */
