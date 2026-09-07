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
#ifndef __METAL_METAL_LOG__H__
#error "Include metal/log.h instead of metal/cmsis/log.h"
#endif

#include "cmsis.h"

#ifndef __METAL_CMSIS_LOG_H__
#define __METAL_CMSIS_LOG_H__

#include <metal/sys.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef METAL_DEFAULT_LOG_LEVEL
#define METAL_DEFAULT_LOG_LEVEL         METAL_LOG_INFO
#endif

#ifndef metal_dbg
#define metal_dbg(fmt, ...)             metal_log(METAL_LOG_DEBUG, fmt, ##__VA_ARGS__)
#endif

#ifndef metal_info
#define metal_info(fmt, ...)            metal_log(METAL_LOG_INFO, fmt, ##__VA_ARGS__)
#endif

#ifndef metal_warn
#define metal_warn(fmt, ...)            metal_log(METAL_LOG_WARNING, fmt, ##__VA_ARGS__)
#endif

#ifndef metal_err
#define metal_err(fmt, ...)             metal_log(METAL_LOG_ERROR, fmt, ##__VA_ARGS__)
#endif

extern void _metal_cmsis_log_handler(enum metal_log_level level,
                            const char *format, ...);

#ifdef __cplusplus
}
#endif

#endif /* __METAL_CMSIS_LOG_H__ */
