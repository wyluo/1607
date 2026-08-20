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
#ifndef __EPLAYER_BESRTX_H__
#define __EPLAYER_BESRTX_H__

#include <stdio.h>
#include <assert.h>
#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif // __cpluplus

#define ep_platform_printf(fmt,...) TRACE(0,fmt,##__VA_ARGS__)
#define ep_platform_assert(cond,...) ASSERT(cond,##__VA_ARGS__)

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // __EPLAYER_BESRTX_H__