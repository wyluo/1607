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
// Cortex-M55 Execution Testbench EPU Max Power Test
// Will enable the ETM and MPU and SAU if present

//
////////////////////////////////////////////////////////////////////////////////

#include "maxpwr_m55.h"

#define EXPECTED_DCACHESZ               32

uint32_t max_power_ram_ldr(uint32_t addr1, uint32_t addr2, uint32_t count) __attribute__ ((noinline));

static uint32_t DATA[0x2000] __attribute__ ((aligned (16)));

////////////////////////////////////////////////////////////////////////////////
// Main
////////////////////////////////////////////////////////////////////////////////
int m55_ram_test(void)
{
  uint32_t value;
  uint32_t count;
  uint32_t *P_DATA1;
  uint32_t *P_DATA2;

  // Banner
  MSG(("Cortex-M55 - Max Power Test - "));

  // Set the number of test loops
  count = NUMBER_OF_RUNS;

  MSG(("\n"));

  // Setup test data
  P_DATA1   = &DATA[0];
  P_DATA2   = &DATA[0x1FFC];
  DATA[0]      = 0xAAAAAAAA;
  DATA[1]      = 0x55555555;
  DATA[0x1FFC] = 0x55555555;
  DATA[0x1FFD] = 0xAAAAAAAA;

  ////////////////////////////////////////////////////////////////////////////////
  // Run max cache RAM power test
  ////////////////////////////////////////////////////////////////////////////////
  if (EXPECTED_DCACHESZ == 0) {
    MSG(("** TEST SKIPPED **\n"));
    MSG(("No Data Cache Present\n"));
    return TEST_PASS;
  }
  else {
    MSG(("Max Cache RAM power continuous LDR\n"));
    MSG(("First time through the loop loads the icache\n"));
    MSG(("Measure power on subsequent loops"));
    MSG(("Start\n"));
    m55_ram_event_begin();
    value = max_power_ram_ldr((uint32_t)P_DATA1, (uint32_t)P_DATA2, count);
    m55_ram_event_end();
    MSG(("Stop\n"));
    MSG(("value: %"PRIx32"\n", value));
    if ((value - 0xFFFFFFFF) != 0) {
      MSG(("FAIL - RAM LDR result incorrect\n"));
      MSG(("Expected value: 0xAAAAAAAA\n"));
      return TEST_FAIL;
    }
    else {
      return TEST_PASS;
    }

  }
}

////////////////////////////////////////////////////////////////////////////////
// Max power continuous LDR
////////////////////////////////////////////////////////////////////////////////
uint32_t max_power_ram_ldr(uint32_t addr1, uint32_t addr2, uint32_t count)
{
  uint32_t result = 0;

  asm volatile (
  "MOV r10, %[count]\n\t"
  "MOV r4, %[input_addr1]\n\t"
  "MOV r5, %[input_addr2]\n\t"

  // power_loop
  "SEV\n\t" // signal start of max power
  "loop_ldr:\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"

  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"

  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"

  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "LDRD r1, r2, [r4]\n\t"
  "LDRD r1, r2, [r5]\n\t"
  "SEV\n\t" // signal end of max power

  // Loop
  "SUBS r10,r10, #1\n\t" // power_loop
  "BNE  loop_ldr\n\t"


  // Return a residual value
  "ADD r1, r2, r1\n\t"
  "MOV %[result], r1\n\t"

     : [result] "=r" (result)
     : [input_addr1] "r" (addr1), [input_addr2] "r" (addr2), [count] "r" (count)
     : "r1","r2","r4","r5","r10"
  );
  return result;
}
