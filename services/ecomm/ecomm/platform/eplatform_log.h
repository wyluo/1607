/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __EPLATFORM_LOG_H__
#define __EPLATFORM_LOG_H__

#include "ecomm_platform.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EPLATFORM_LOG_LEVEL_V      (0x1)
#define EPLATFORM_LOG_LEVEL_D      (0x2)
#define EPLATFORM_LOG_LEVEL_W      (0x4)
#define EPLATFORM_LOG_LEVEL_E      (0x8)
extern unsigned int eplatform_log_mask;
#define eplatform_log(level,fmt,...) do { \
    if (level&eplatform_log_mask) { \
            eplatform_printf(fmt,##__VA_ARGS__); \
        } \
    } while(0)

#define eplatform_logv(fmt,...) eplatform_log(EPLATFORM_LOG_LEVEL_V,fmt,##__VA_ARGS__)
#define eplatform_logd(fmt,...) eplatform_log(EPLATFORM_LOG_LEVEL_D,fmt,##__VA_ARGS__)
#define eplatform_logw(fmt,...) eplatform_log(EPLATFORM_LOG_LEVEL_W,fmt,##__VA_ARGS__)
#define eplatform_loge(fmt,...) eplatform_log(EPLATFORM_LOG_LEVEL_E,fmt,##__VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif /* __EPLATFORM_LOG_H__ */
