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
#include "mem_test.h"
#include "hal_trace.h"

static uint32_t value = 0;

uint32_t max_power(void) __attribute__ ((noinline));

uint32_t max_power(void)
{
  uint32_t result = 0;

  asm volatile (
  "PUSH {r4-r7,lr}\n\t"
  // Initialise the registers to 0x55555555
  "MOV  r0,#0x55\n\t"
  "LSL  r1,r0, #8\n\t"
  "ORR  r0,r1\n\t"
  "LSL  r1,r0, #16\n\t"
  "ORR  r0,r1\n\t"      // r0 equals 0x55555555
  "LSL  r1,r0, #1\n\t"  // r1 equals 0xAAAAAAAA
  "MOV  r2,r0\n\t"
  "MOV  r3,r0\n\t"
  "MOV  r4,r0\n\t"
  "MOV  r5,r0\n\t"

  // Loop 5 times
  // Measure power on the last loop
  "MOV  r10, #5\n\t"

  // power_loop
  "loop:"
  "MOV  r2,r0\n\t"
  "MOV  r3,r0\n\t"
  "MOV  r4,r0\n\t"
  "MOV  r5,r0\n\t"
  "SEV;\n\t" // signal start of max power

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SMLAL r3,r2,r0,r0\n\t"
  "SMLAL r3,r2,r1,r1\n\t"
  "SMLAL r4,r5,r0,r0\n\t"
  "SMLAL r4,r5,r1,r1\n\t"

  "SEV;\n\t" // signal end of max power

  // Loop 5 times
  "SUBS r10,r10, #1\n\t"
  "BNE  loop\n\t"

  // Return a residual value
  "ADD   r1,r2,r3\n\t"
  "ADD   r4,r4,r5\n\t"
  "ADD   r0,r1,r4\n\t"

  "POP {r4-r7,pc}\n\t"
     : "=r" (result)
     : "0"(result)
     : "r3"
  );
  return result;
}

int cpu_m33_max_pwr_test(void)
{
    int ret = 0;

    TRACE(0, "[%s]: Start", __func__);
    value = max_power();
    if ((value - 0x00000018) != 0) {
        TRACE(0, "Stop, value: %x", value);
        ret = 1;
        TRACE(0, " #### CPU M33 MP TEST FAILED ####");
    } else {
        TRACE(0, " >>>> CPU M33 MP TEST SUCCESS <<<<");
    }
    return ret;
}
#endif

