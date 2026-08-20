//------------------------------------------------------------------------------
// The confidential and proprietary information contained in this file may
// only be used by a person authorised under and to the extent permitted
// by a subsisting licensing agreement from Arm Limited or its affiliates.
//
// (C) COPYRIGHT 2020 Arm Limited or its affiliates.
// ALL RIGHTS RESERVED
//
// This entire notice must be reproduced on all copies of this file
// and copies of this file may only be made by a person if such person is
// permitted to do so under the terms of a subsisting license agreement
// from Arm Limited or its affiliates.
//
//  Release Information : Cortex-M55-r0p1-00eac0
//------------------------------------------------------------------------------

////////////////////////////////////////////////////////////////////////////////
//
// Cortex-M55 Execution Testbench Integer Max Power Test
// Will enable the ETM and MPU and SAU if present
//
////////////////////////////////////////////////////////////////////////////////

#include "maxpwr_m55.h"

uint32_t max_power_int(uint32_t count) __attribute__ ((noinline));

////////////////////////////////////////////////////////////////////////////////
// Main
////////////////////////////////////////////////////////////////////////////////
int m55_int_test(void)
{
  uint32_t value;
  uint32_t count;

  // Banner
  MSG(("Cortex-M55 - Max Power CPU Test for Integers - "));

  // Set the number of test loops
  count = NUMBER_OF_RUNS;

  MSG(("\nStart\n"));
  m55_int_event_begin();
  value = max_power_int(count);
  m55_int_event_end();
  MSG(("Stop\n"));

  MSG(("value: %"PRIx32"\n", value));
  if ((value - 0x1538104c) != 0) {
    MSG(("FAIL - Max Integer Power result incorrect\n"));
    MSG(("Expected value: 0x1538104c\n"));
    return TEST_FAIL;
  }

  return TEST_PASS;
}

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
  "MOV  r9, #0x954e\n\t"
  "MOVT r9, #0xf94a\n\t"

  // power_loop
  "loop_int:"

  // Initialise result registers r0, r1
  "MOV  r0,#0x0000\n\t"
  "MOV  r1,#0x0000\n\t"

  "SEV;\n\t" // signal start of max power

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SMLAL r1,r0,r2,r3\n\t"
  "SMLAL r1,r0,r4,r5\n\t"
  "SMLAL r1,r0,r6,r10\n\t"
  "SMLAL r1,r0,r8,r9\n\t"

  "SEV;\n\t" // signal end of max power

  // Loop count times
  "SUBS r12,r12, #1\n\t"
  "BNE  loop_int\n\t"

  // Return a residual value
  "ADD %[result],r1,r0\n\t"

     : [result] "=r" (result)
     : [count] "r" (count)
     : "r0","r1","r2","r3","r4","r5","r6","r8","r9","r10","r12"
  );
  return result;
}
