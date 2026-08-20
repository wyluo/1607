/***************************************************************************
 *
 * Copyright 2022-2023 BES.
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
#ifndef __MAXPWR_M33_H__
#define __MAXPWR_M33_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <inttypes.h>
#include "plat_types.h"
#include "hal_trace.h"

#define TEST_PASS                       0
#define TEST_FAIL                       1

#define _MSG(str, ...)                  TRACE_IMM(TR_ATTR_NO_TS | TR_ATTR_NO_LF, str, ##__VA_ARGS__)
#define MSG(a)                          _MSG a

void m33_max_power(void);

int m33_int_test(void);

void m33_int_event_begin(void);

void m33_int_event_end(void);

#ifdef __cplusplus
}
#endif

#endif
