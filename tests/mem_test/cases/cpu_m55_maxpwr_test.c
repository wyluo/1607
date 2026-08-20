/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifdef CPU_MP_TEST
#include <stdio.h>
#include <string.h>
#include "hal_trace.h"
#include "cmsis.h"

//uint32_t fpu_flag = 0;
static uint32_t value = 0;
static uint32_t count = 100;

uint32_t max_power_int(uint32_t count) __attribute__ ((noinline));

////////////////////////////////////////////////////////////////////////////////
// Max power Integer - No MVE
////////////////////////////////////////////////////////////////////////////////
uint32_t max_power_int(uint32_t count)
{
  uint32_t result = 0;

  asm volatile (
  "MOV r12, %[count]\n\t"

  // Initialise data registers
  "MOV  r2, #0xd0c0\n\t"
  "MOVT r2, #0x6ec7\n\t"
  "MOV  r3, #0xef02\n\t"
  "MOVT r3, #0x1f16\n\t"
  "MOV  r4, #0xafea\n\t"
  "MOVT r4, #0x2dd1\n\t"
  "MOV  r5, #0x3dc0\n\t"
  "MOVT r5, #0xe325\n\t"
  "MOV  r6, #0x25cf\n\t"
  "MOVT r6, #0xa272\n\t"
  "MOV  r10,#0x8e7f\n\t"
  "MOVT r10,#0xc5b6\n\t"
  "MOV  r8, #0x984c\n\t"
  "MOVT r8, #0xe726\n\t"
//  "MOV  r9, #0x954e\n\t"
//  "MOVT r9, #0xf94a\n\t"

  // power_loop
  "loop_int:"

  // Initialise result registers r0, r1
  "MOV  r0,#0x0000\n\t"
  "MOV  r1,#0x0000\n\t"

  "SEV;\n\t" // signal start of max power

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
//  "SMLAL r1,r0,r8,r9\n\t"

  "SEV;\n\t" // signal end of max power

  // Loop count times
  "SUBS r12,r12, #1\n\t"
  "BNE  loop_int\n\t"

  // Return a residual value
  "ADD %[result],r1,r0\n\t"

     : [result] "=r" (result)
     : [count] "r" (count)
     : "r0","r1","r2","r3","r4","r5","r6","r8","r8","r10","r12"
  );
  return result;
}

int cpu_m55_max_pwr_test(void)
{
	int ret = 0;

//    TRACE(0,"[%s]: Start", __func__);
    value = max_power_int(count);
    if ((value - 0xa4e295ce) != 0) {
        TRACE(0, "Stop, value=%x", value);
        TRACE(0 ," #### CPU M55 MP TEST FAILED ####");
        ret = 1;
    } else {
        TRACE(0 ," >>>> CPU M55 MP TEST SUCCESS <<<<");
	}
	return ret;
}
#endif
