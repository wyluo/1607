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

#ifndef __EPLATFORM_H__
#define __EPLATFORM_H__

#include "cmsis_os.h"

#if defined(__WIN32__)
#include "eplayer_win.h"
#elif defined(__BESRTX__)
#include "eplayer_besrtx.h"
#else
#error "error : you should define a platform!"
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define EP_LOG_LEVEL_V      (0x1)
#define EP_LOG_LEVEL_D      (0x2)
#define EP_LOG_LEVEL_W      (0x4)
#define EP_LOG_LEVEL_E      (0x8)

extern unsigned int EP_log_level;

#define EP_log(level,fmt,...) do { \
    if (level&EP_log_level) \
        ep_platform_printf(fmt,##__VA_ARGS__); \
        ep_platform_printf("\n\r"); \
    } while(0)

#define ep_logv(fmt,...) EP_log(EP_LOG_LEVEL_V,fmt,##__VA_ARGS__)
#define ep_logd(fmt,...) EP_log(EP_LOG_LEVEL_D,fmt,##__VA_ARGS__)
#define ep_logw(fmt,...) EP_log(EP_LOG_LEVEL_W,fmt,##__VA_ARGS__)
#define ep_loge(fmt,...) EP_log(EP_LOG_LEVEL_E,fmt,##__VA_ARGS__)

#ifdef __cplusplus
}
#endif


#endif // __EPLATFORM_H__
