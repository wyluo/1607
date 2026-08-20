/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef __DDR_BEBUG_H
#define __DDR_BEBUG_H

#include "hal_trace.h"

#define DDR_BIT_CONFIG(bitmask, con) ((con) ? (bitmask) : 0)

#define TO_STR(m)           #m
#define MACRO_HELPER(m)     #m" = "TO_STR(m)

#ifdef DDR_DEBUG
#define DDR_TRACE_LINEFEED()              TRACE_OUTPUT_LINEFEED()
#define DDR_TRACE(a, s, ...)              TRACE_IMM(a, "DDR_DEBUG: " s , ##__VA_ARGS__)
#define DDR_TRACE_NOTS(a, s, ...)         TRACE_NOTS(TR_ATTR_IMM | a, "DDR_DEBUG: " s , ##__VA_ARGS__)
#define DDR_TRACENOCRLF_NOTS(a, s, ...)   TRACE_NOCRLF_NOTS(TR_ATTR_IMM | a, s , ##__VA_ARGS__)
#define DDR_TRACE_WARNING(a, s, ...)      TRACE_IMM(a, "DDR_WARNING: " s , ##__VA_ARGS__)
#else
#define DDR_TRACE_LINEFEED()
#define DDR_TRACE(a, s, ...)              TRACE_DUMMY(TR_ATTR_IMM | a, s , ##__VA_ARGS__)
#define DDR_TRACE_NOTS(a, s, ...)         TRACE_DUMMY(TR_ATTR_IMM | a, s , ##__VA_ARGS__)
#define DDR_TRACENOCRLF_NOTS(a, s, ...)   TRACE_DUMMY(TR_ATTR_IMM | a, s , ##__VA_ARGS__)
#define DDR_TRACE_WARNING(a, s, ...)      TRACE_DUMMY(TR_ATTR_IMM | a, s , ##__VA_ARGS__)
#endif

#define DDR_ASSERT(c, s, ...)             ASSERT(c, "DDR_ASSERT: %s" s, __func__, ##__VA_ARGS__)

// #define DDR_ASSERT(c, s, ...)    do { if (!(c)) { TRACE_IMM(0, "[ ## DDR ASSERT ##] \n %s " s, __FUNCTION__, ##__VA_ARGS__); while (0); } } while (0)

// #define DDR_STEP_WAIT(step_p)   do{ volatile uint32_t step_p = 0; TRACE_IMM(0, "[%p] = 0x%x , write 0xdd90 can move out of", &step_p, step_p); while (step_p != 0xdd90) {} } while (0);
#define DDR_STEP_WAIT(step_p)

#define DDR_LOOP_START(s)   volatile uint32_t s##_loop; s:
#define DDR_LOOP_END(s)     s##_loop = 0; TRACE_IMM(0, "Write 0xdd91 to address %p can go to loop %s", &s##_loop, TO_STR(s)); while(s##_loop == 0) {}; if(s##_loop == 0xdd91) goto s;

#endif // __DDR_BEBUG_H
