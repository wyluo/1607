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
#ifndef __ECOMM_PLATFORM_H__
#define __ECOMM_PLATFORM_H__

#if defined(__cplusplus)
extern "C" {
#endif

#if defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A) || defined(CHIP_BEST1501) || defined(CHIP_BEST1600) || defined(CHIP_BEST1502X)
#include "platform_bes_cmsisos.h"
#elif defined(CHIP_STM32)
#include "platform_stm32_cmsisos.h"
#elif defined(CHIP_WIN32)
#include "platform_win32_cmsisos.h"
#else
#error "ECOMM_PLATFORM:platform must be defined!!!"
#endif

#if defined(__cplusplus)
}
#endif

#endif /* __ECOMM_PLATFORM_H__ */
