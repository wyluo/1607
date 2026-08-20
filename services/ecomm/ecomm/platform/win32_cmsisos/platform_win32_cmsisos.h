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
#ifndef __PLATFORM_WIN32_CMSISOS_H__
#define __PLATFORM_WIN32_CMSISOS_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eplatform_crc32.h"

#ifdef __cplusplus
extern "C" {
#endif // __cpluplus

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define eplatform_assert(cond,fmt,...) do { if (!(cond)) { fprintf(stderr,fmt,##__VA_ARGS__); abort();} } while (0)
#define eplatform_printf(fmt,...) fprintf(stderr,fmt,##__VA_ARGS__)
#define eplatform_enter_critical()
#define eplatform_leave_critical()

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // __PLATFORM_WIN32_CMSISOS_H__
