/*****************************************************************************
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
 *****************************************************************************/
#ifndef __TINYREC_LOG_H__
#define __TINYREC_LOG_H__

#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LOG_LEVEL_DBG           (0x00)
#define LOG_LEVEL_INFO          (0x01)
#define LOG_LEVEL_WARN          (0x02)
#define LOG_LEVEL_ERROR         (0x03)
#define LOG_LEVEL_MUTE          (0x04)

#ifndef TINYREC_LOG_LEVEL
#define TINYREC_LOG_LEVEL       LOG_LEVEL_INFO
#endif

#if LOG_LEVEL_DBG >= TINYREC_LOG_LEVEL
    #define TINYREC_LOG_DBG(fmt, ...)      TR_INFO(0, "[TINYREC] [D] "fmt, ##__VA_ARGS__)
#else
    #define TINYREC_LOG_DBG(fmt, ...)
#endif

#if LOG_LEVEL_INFO >= TINYREC_LOG_LEVEL
    #define TINYREC_LOG_INFO(fmt, ...)     TR_INFO(0, "[TINYREC] [I] "fmt, ##__VA_ARGS__)
#else
    #define TINYREC_LOG_INFO(fmt, ...)
#endif

#if LOG_LEVEL_WARN >= TINYREC_LOG_LEVEL
    #define TINYREC_LOG_WARN(fmt, ...)     TR_INFO(0, "[TINYREC] [W] "fmt, ##__VA_ARGS__)
#else
    #define TINYREC_LOG_WARN(fmt, ...)
#endif

#if LOG_LEVEL_ERROR >= TINYREC_LOG_LEVEL
    #define TINYREC_LOG_ERROR(fmt, ...)    TR_INFO(0, "[TINYREC] [E] "fmt, ##__VA_ARGS__)
#else
    #define TINYREC_LOG_ERROR(fmt, ...)
#endif

#ifdef __cplusplus
}
#endif

#endif /* __TINYREC_LOG_H__ */
