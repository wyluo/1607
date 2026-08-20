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
#ifndef __APP_ANC_ASSIST_CFG_H__
#define __APP_ANC_ASSIST_CFG_H__

#ifdef __cplusplus
extern "C" {
#endif

// #define _APP_ANC_ASSIST_DEBUG

#if defined(_APP_ANC_ASSIST_DEBUG)
#define ANC_ASSIST_LOG_D(str, ...)          TR_DEBUG(TR_MOD(VAsst), "[DEBUG] " str, ##__VA_ARGS__)
#else
#define ANC_ASSIST_LOG_D(str, ...)
#endif

#define ANC_ASSIST_LOG_I(str, ...)          TR_DEBUG(TR_MOD(VAsst), str, ##__VA_ARGS__)

#define ANC_ASSIST_LOG_EVERY_N(n, str, ...) \
    do { \
        static uint32_t count = 0; \
        if (count++ % (n) == 0) { \
            TR_DEBUG(TR_MOD(VAsst), "[%d] " str, count - 1, ##__VA_ARGS__); \
        } \
    } while (0)

#ifdef __cplusplus
}
#endif

#endif
