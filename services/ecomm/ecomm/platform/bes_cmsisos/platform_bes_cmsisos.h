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
#ifndef __PLATFORM_BES_CMSISOS_H__
#define __PLATFORM_BES_CMSISOS_H__

#include <stdio.h>
#include <assert.h>
#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif // __cpluplus

#include "hal_timer.h"
#include "hal_trace.h"
#define eplatform_assert(cond,fmt,...) ASSERT(cond,fmt,##__VA_ARGS__)
#define eplatform_printf(fmt,...) TRACE(1,fmt,##__VA_ARGS__)
#define eplatform_enter_critical() int _lock = int_lock()
#define eplatform_leave_critical() int_unlock(_lock)

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // __PLATFORM_BES_CMSISOS_H__