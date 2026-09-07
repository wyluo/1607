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
#ifndef __METAL_SYS__H__
#error "Include metal/sys.h instead of metal/cmsis/sys.h"
#endif

#include "cmsis.h"

#ifndef __METAL_CMSIS_SYS_H__
#define __METAL_CMSIS_SYS_H__

#ifdef __cplusplus
extern "C" {
#endif

struct metal_state {
	struct metal_common_state common;
};

#define METAL_INIT_DEFAULTS                         \
    {                                               \
        .log_handler = _metal_cmsis_log_handler,    \
        .log_level   = METAL_DEFAULT_LOG_LEVEL,     \
    }

void __metal_sys_cache_flush(void *addr, unsigned int len);
void __metal_sys_cache_invalidate(void *addr, unsigned int len);

#ifdef __cplusplus
}
#endif

#endif /* __METAL_CMSIS_SYS_H__ */
