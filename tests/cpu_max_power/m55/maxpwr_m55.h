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
#ifndef __MAXPWR_M55_H__
#define __MAXPWR_M55_H__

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

void enable_mpu(void) __attribute__ ((noinline));

void enable_sau(void) __attribute__ ((noinline));

void enable_etm(void) __attribute__ ((noinline));

void enable_dwt(void) __attribute__ ((noinline));

void m55_max_power(void);

int m55_int_test(void);

int m55_mve_test(void);

int m55_ram_test(void);

void m55_int_event_begin(void);

void m55_int_event_end(void);

void m55_mve_event_begin(void);

void m55_mve_event_end(void);

void m55_ram_event_begin(void);

void m55_ram_event_end(void);

#ifdef __cplusplus
}
#endif

#endif
