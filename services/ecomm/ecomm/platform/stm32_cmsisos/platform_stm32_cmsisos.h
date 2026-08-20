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
#ifndef __PLATFORM_STM32_CMSISOS_H__
#define __PLATFORM_STM32_CMSISOS_H__

#include <stdio.h>
#include <assert.h>
#include "elog.h"

#ifdef __cplusplus
extern "C" {
#endif // __cpluplus

#include "elog.h"
#define eplatform_assert(cond,fmt,...) do { if (!(cond)) { elog_output(fmt,##__VA_ARGS__); while (1);} } while (0)
#define eplatform_printf(fmt,...) elog_output(fmt,##__VA_ARGS__)
#define eplatform_enter_critical()
#define eplatform_leave_critical()
unsigned int eplatform_get_sys_time_ms(void);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // __PLATFORM_STM32_CMSISOS_H__
