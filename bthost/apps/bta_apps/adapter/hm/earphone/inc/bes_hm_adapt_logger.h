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
#ifndef __BES_HM_ADAPT_LOGGER_H__
#define __BES_HM_ADAPT_LOGGER_H__

#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HM_LOG_LEVEL_ERROR      (0)
#define HM_LOG_LEVEL_WARNNING   (1)
#define HM_LOG_LEVEL_INFO       (2)
#define HM_LOG_LEVEL_DEBUG      (3)

#define HM_LOG_TRACE(fmt, ...)      TRACE(0, fmt, ##__VA_ARGS__)
#define HM_LOG_WITH_TAG(fmt, ...)   HM_LOG_TRACE("[%s][%d] " fmt, HM_LOG_TAG, __LINE__, ##__VA_ARGS__)
#define HM_LOG_WITH_LEVEL_TAG(level, fmt, ...) \
    do { \
        if (HM_LOG_LEVEL >= level) { HM_LOG_WITH_TAG(fmt, ##__VA_ARGS__); } \
    } while(0)

#define HM_LOG_E(fmt, ...)  HM_LOG_WITH_LEVEL_TAG(HM_LOG_LEVEL_ERROR, fmt, ##__VA_ARGS__)
#define HM_LOG_W(fmt, ...)  HM_LOG_WITH_LEVEL_TAG(HM_LOG_LEVEL_WARNNING, fmt, ##__VA_ARGS__)
#define HM_LOG_I(fmt, ...)  HM_LOG_WITH_LEVEL_TAG(HM_LOG_LEVEL_INFO, fmt, ##__VA_ARGS__)
#define HM_LOG_D(fmt, ...)  HM_LOG_WITH_LEVEL_TAG(HM_LOG_LEVEL_DEBUG, fmt, ##__VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif
