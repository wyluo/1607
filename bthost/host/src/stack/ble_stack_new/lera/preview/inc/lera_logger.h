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
#ifndef __BLE_RANGING_LOGGER_H__
#define __BLE_RANGING_LOGGER_H__

#include "co_log.h"

#ifdef __cplusplus
extern "C" {
#endif


#define LERA_LOG_WITH_STR(logger, str, fmt, ...)    logger("%s [%s][%d] " fmt, "LERA", str, __LINE__, ##__VA_ARGS__)
#define LERA_LOG_WITH_TAG(logger, fmt, ...)         LERA_LOG_WITH_STR(logger, LERA_LOGGER_TAG, fmt, ##__VA_ARGS__)
#define LERA_LOG_WITH_FUN(logger, fmt, ...)         LERA_LOG_WITH_STR(logger, __func__, fmt, ##__VA_ARGS__)


#define LERA_LOGGER_LEVEL_ERROR    (0)
#define LERA_LOGGER_LEVEL_WARNNING (1)
#define LERA_LOGGER_LEVEL_INFO     (2)
#define LERA_LOGGER_LEVEL_DEBUG    (3)
#define LERA_LOGGER_LEVEL_VERBOSE  (4)


#define LERA_LOG_ENABLE (1)

#if LERA_LOG_ENABLE

/** [NOTE]: Based on "co_log.h" */

#define LERA_LOG_IMM(fmt, ...)  LERA_LOG_WITH_TAG(LOG_IMM, fmt, ##__VA_ARGS__)

#if defined(LERA_LOGGER_LEVEL)

#if (LERA_LOGGER_LEVEL >= LERA_LOGGER_LEVEL_VERBOSE)
#define LERA_LOG_V(fmt, ...)    LERA_LOG_WITH_TAG(LOG_V, fmt, ##__VA_ARGS__)
#else
#define LERA_LOG_V(...)
#endif // LERA_LOGGER_LEVEL >= LERA_LOGGER_LEVEL_VERBOSE

#if (LERA_LOGGER_LEVEL >= LERA_LOGGER_LEVEL_DEBUG)
#define LERA_LOG_D(fmt, ...)    LERA_LOG_WITH_TAG(LOG_D, fmt, ##__VA_ARGS__)
#else
#define LERA_LOG_D(...)
#endif // LERA_LOGGER_LEVEL >= LERA_LOGGER_LEVEL_DEBUG

#if (LERA_LOGGER_LEVEL >= LERA_LOGGER_LEVEL_INFO)
#define LERA_LOG_I(fmt, ...)    LERA_LOG_WITH_TAG(LOG_I, fmt, ##__VA_ARGS__)
#else
#define LERA_LOG_I(...)
#endif // LERA_LOGGER_LEVEL >= LERA_LOGGER_LEVEL_INFO

#if (LERA_LOGGER_LEVEL >= LERA_LOGGER_LEVEL_WARNNING)
#define LERA_LOG_W(fmt, ...)    LERA_LOG_WITH_TAG(LOG_W, fmt, ##__VA_ARGS__)
#else
#define LERA_LOG_W(...)
#endif // LERA_LOGGER_LEVEL >= LERA_LOGGER_LEVEL_WARNNING

#if (LERA_LOGGER_LEVEL >= LERA_LOGGER_LEVEL_ERROR)
#define LERA_LOG_E(fmt, ...)    LERA_LOG_WITH_TAG(LOG_E, fmt, ##__VA_ARGS__)
#else
#define LERA_LOG_E(...)
#endif // LERA_LOGGER_LEVEL >= LERA_LOGGER_LEVEL_ERROR

#else

#define LERA_LOG_V(fmt, ...)    LERA_LOG_WITH_TAG(LOG_V, fmt, ##__VA_ARGS__)
#define LERA_LOG_D(fmt, ...)    LERA_LOG_WITH_TAG(LOG_D, fmt, ##__VA_ARGS__)
#define LERA_LOG_I(fmt, ...)    LERA_LOG_WITH_TAG(LOG_I, fmt, ##__VA_ARGS__)
#define LERA_LOG_W(fmt, ...)    LERA_LOG_WITH_TAG(LOG_W, fmt, ##__VA_ARGS__)
#define LERA_LOG_E(fmt, ...)    LERA_LOG_WITH_TAG(LOG_E, fmt, ##__VA_ARGS__)

#endif // LERA_LOGGER_LEVEL

#else

#define LERA_LOG_IMM(fmt, ...)    LERA_LOG_WITH_FUN(LOG_IMM, fmt, ##__VA_ARGS__)
#define LERA_LOG_V(fmt, ...)      LERA_LOG_WITH_FUN(LOG_V, fmt, ##__VA_ARGS__)
#define LERA_LOG_D(fmt, ...)      LERA_LOG_WITH_FUN(LOG_D, fmt, ##__VA_ARGS__)
#define LERA_LOG_I(fmt, ...)      LERA_LOG_WITH_FUN(LOG_I, fmt, ##__VA_ARGS__)
#define LERA_LOG_W(fmt, ...)      LERA_LOG_WITH_FUN(LOG_W, fmt, ##__VA_ARGS__)
#define LERA_LOG_E(fmt, ...)      LERA_LOG_WITH_FUN(LOG_E, fmt, ##__VA_ARGS__)

#endif // LERA_LOG_ENABLE

#ifdef __cplusplus
}
#endif


#endif
