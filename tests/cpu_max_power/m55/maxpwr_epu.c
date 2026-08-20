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

#define _FPU
#define _MVE1
#define _MVE2

#define EXPECTED_FPU                    1
#define EXPECTED_CFGFPU                 1
#define EXPECTED_MVE                    2
#define EXPECTED_CFGMVE                 2

uint32_t max_power_fpu(uint32_t count)                      __attribute__ ((noinline));
uint32_t max_power_mve_fp(uint32_t addr, uint32_t count)    __attribute__ ((noinline));
uint32_t max_power_mve_fpav(uint32_t addr, uint32_t count)  __attribute__ ((noinline));
uint32_t max_power_mve_int(uint32_t addr, uint32_t count)   __attribute__ ((noinline));
uint32_t max_power_mve_intav(uint32_t addr, uint32_t count) __attribute__ ((noinline));

static uint32_t FPDATA[0x2000] __attribute__ ((aligned (16)));

////////////////////////////////////////////////////////////////////////////////
// Main
////////////////////////////////////////////////////////////////////////////////
int m55_mve_test(void)
{
  uint32_t fpu_flag = 0;
  uint32_t value;
  uint32_t exp_mve;
  uint32_t exp_fpu;
  uint32_t count;

  uint32_t *P_FPDATA;

  // Banner
  MSG(("Cortex-M55 - Max EPU Power Test - "));

  // Set the number of test loops
  count = NUMBER_OF_RUNS;

  MSG(("\n"));

#ifdef _FPU
  fpu_flag = 1;
#endif

  // Setup test data
  P_FPDATA   = &FPDATA[0];
  FPDATA[0]  = 0x903FFFFF;
  FPDATA[1]  = 0x08400000;
  FPDATA[2]  = 0x903FFFFF;
  FPDATA[3]  = 0x08400000;
  FPDATA[4]  = 0x903FFFFF;
  FPDATA[5]  = 0x08400000;
  FPDATA[6]  = 0x903FFFFF;
  FPDATA[7]  = 0x08400000;
  FPDATA[8]  = 0x903FFFFF;
  FPDATA[9]  = 0x08400000;
  FPDATA[10] = 0x903FFFFF;
  FPDATA[11] = 0x08400000;
  FPDATA[12] = 0x903FFFFF;
  FPDATA[13] = 0x08400000;
  FPDATA[14] = 0x903FFFFF;
  FPDATA[15] = 0x08400000;

// MVE-INT data
  FPDATA[16] = 0xBFFFFFFF;
  FPDATA[17] = 0x40000000;
  FPDATA[18] = 0xBFFFFFFF;
  FPDATA[19] = 0x40000000;
  FPDATA[20] = 0xBFFFFFFF;
  FPDATA[21] = 0x40000000;
  FPDATA[22] = 0xBFFFFFFF;
  FPDATA[23] = 0x40000000;
  FPDATA[24] = 0xBFFFFFFF;
  FPDATA[25] = 0x40000000;
  FPDATA[26] = 0xBFFFFFFF;
  FPDATA[27] = 0x40000000;

  FPDATA[0x1FF0] = 0x903FFFFF;
  FPDATA[0x1FF1] = 0x08400000;
  FPDATA[0x1FF2] = 0x903FFFFF;
  FPDATA[0x1FF3] = 0x08400000;
  FPDATA[0x1FF4] = 0x903FFFFF;
  FPDATA[0x1FF5] = 0x08400000;
  FPDATA[0x1FF6] = 0x903FFFFF;
  FPDATA[0x1FF7] = 0x08400000;
  FPDATA[0x1FF8] = 0x903FFFFF;
  FPDATA[0x1FF9] = 0x08400000;
  FPDATA[0x1FFA] = 0x903FFFFF;
  FPDATA[0x1FFB] = 0x08400000;
  FPDATA[0x1FFC] = 0x903FFFFF;
  FPDATA[0x1FFD] = 0x08400000;
  FPDATA[0x1FFE] = 0x903FFFFF;
  FPDATA[0x1FFF] = 0x08400000;

  ////////////////////////////////////////////////////////////////////////////////
  // Decide which power test to run
  ////////////////////////////////////////////////////////////////////////////////
  exp_fpu = (EXPECTED_FPU == 1) && (EXPECTED_CFGFPU == 1);
  if (EXPECTED_MVE <= EXPECTED_CFGMVE)
    {
      exp_mve = EXPECTED_MVE;
    }
  else
    {
      exp_mve = EXPECTED_CFGMVE;
    }
  MSG(("FPU:%"PRIx32" MVE:%"PRIx32"\n", exp_fpu, exp_mve));

  if (((exp_fpu == 1) || (exp_mve == 1) || (exp_mve == 2)) && (fpu_flag == 0)) {
      MSG(("\nINFO - Compiler option without FPU, but FPU or MVE present in design\n"));
    }

  if ((exp_fpu == 0) && (exp_mve == 0) && (fpu_flag == 1)) {
      MSG(("\nFAIL - Compiler option with FPU, but no FPU or MVE present in design\n"));
      return TEST_FAIL;
    }

  if ((exp_mve == 2) && (fpu_flag == 1)) {
    if ((exp_fpu == 1) && (fpu_flag == 1)) {
      MSG(("MVE Floating Point\n"));
      MSG(("Start\n"));
      #ifdef _MVE2
      m55_mve_event_begin();
      value = max_power_mve_fp((uint32_t)P_FPDATA, count);
      m55_mve_event_end();
      #endif
      MSG(("Stop\n"));

      MSG(("value: %"PRIx32"\n", value));
      if ((value - 0x61fffffc) != 0) {
        MSG(("FAIL - Max MVE FPU Power result incorrect\n"));
        MSG(("Expected value: 0x61fffffc\n"));
        return TEST_FAIL;
      }
      else {
        return TEST_PASS;
      }
    }
    else { // ((exp_fpu == 1) && (fpu_flag == 1))
      MSG(("FAIL - Illegal combination MVE=2 and FPU=0\n"));
      return TEST_FAIL;
    }
  } // ((exp_mve == 2) && (fpu_flag == 1))
  if ((exp_mve == 1) && (fpu_flag == 1)) {
    if ((exp_fpu == 1) && (fpu_flag == 1)) {
      MSG(("MVE-Integer\n"));
      MSG(("Data Address: %"PRIx32"\n", (uint32_t)P_FPDATA));
      MSG(("Start\n"));
      #ifdef _MVE1
      m55_mve_event_begin();
      value = max_power_mve_int((uint32_t)P_FPDATA, count);
      m55_mve_event_end();
      #endif
      MSG(("Stop\n"));

      MSG(("value: %"PRIx32"\n", value));
      if ((value - 0x02800000) != 0) {
        MSG(("FAIL - Max MVE Int Power result incorrect\n"));
        MSG(("Expected value: 0x02800000\n"));
        return TEST_FAIL;
      }
      else {
        return TEST_PASS;
      }
    }
    else { // ((exp_fpu == 1) && (fpu_flag == 1))
      MSG(("MVE-Integer\n"));
      MSG(("Start\n"));
      #ifdef _MVE1
      m55_mve_event_begin();
      value = max_power_mve_int((uint32_t)P_FPDATA, count);
      m55_mve_event_end();
      #endif
      MSG(("Stop\n"));

      MSG(("value: %"PRIx32"\n", value));
      if ((value - 0x02800000) != 0) {
        MSG(("FAIL - Max Integer Power result incorrect\n"));
        MSG(("Expected value: 0x02800000\n"));
        return TEST_FAIL;
      }
      else {
        return TEST_PASS;
      }
    }
  }
  else { // ((exp_mve == 1) && (fpu_flag == 1))
    if ((exp_fpu == 1) && (fpu_flag == 1)) {
      MSG(("FPU\n"));
      MSG(("Start\n"));
      #ifdef _FPU
      m55_mve_event_begin();
      value = max_power_fpu(count);
      m55_mve_event_end();
      #endif
      MSG(("Stop\n"));

      MSG(("value: %"PRIx32"\n", value));
      if ((value - 0x4b000200) != 0) {
        MSG(("FAIL - Max FPU Power result incorrect\n"));
        MSG(("Expected value: 0x4b000200\n"));
        return TEST_FAIL;
      }
      else {
        return TEST_PASS;
      }
    }
    else {
      MSG(("SKIP\n"));
      MSG(("** TEST SKIPPED ** No EPU functionality (MVE or FPU)\n"));
    }
  } // ((exp_mve == 1) && (fpu_flag == 1))
  return TEST_PASS;
}

////////////////////////////////////////////////////////////////////////////////
// Max power FPU - No MVE
////////////////////////////////////////////////////////////////////////////////
#ifdef _FPU
uint32_t max_power_fpu(uint32_t count)
{
  uint32_t result = 0;

  asm volatile (
  // Initialise the registers to 0x55555555
  // Initialise s0 to 0x903FFFFF
  "MOV  r1, #0xFFFF\n\t"
  "MOVT r1, #0xC07F\n\t"
  "VMOV s0, r1\n\t"
  // Initialise s1 to 0x08400000
  "MOV  r1, #0x0000\n\t"
  "MOVT r1, #0xC400\n\t"
  "VMOV s1, r1\n\t"
  // Initialise r2 to 0x00000000
  "MOV  r1, #0x0000\n\t"
  "MOVT r1, #0x0000\n\t"

  "MOV  r10, %[count]\n\t"

  // power_loop
  "loop_fpu:\n\t"
  "VMOV s2,r1\n\t"
  "VMOV s3,r1\n\t"
  "VMOV s4,r1\n\t"
  "VMOV s5,r1\n\t"
  "SEV\n\t" // signal start of max power

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "VMLA.F32 s2,s0,s0\n\t"
  "VMLA.F32 s3,s1,s1\n\t"
  "VMLA.F32 s4,s0,s0\n\t"
  "VMLA.F32 s5,s1,s1\n\t"

  "SEV\n\t" // signal end of max power

  // Loop 5 times
  "SUBS r10,r10, #1\n\t" // power_loop
  "BNE  loop_fpu\n\t"

  // Return a residual value
  "VADD.F32 s2, s2, s3\n\t"
  "VADD.F32 s2, s2, s4\n\t"
  "VADD.F32 s2, s2, s5\n\t"

  "VMOV %[result],s2\n\t"

     : [result] "=r" (result)
     : [count] "r" (count)
     : "r1", "r10"
  );
  return result;
}
#endif
////////////////////////////////////////////////////////////////////////////////
// Max power MVE FPU
////////////////////////////////////////////////////////////////////////////////
#ifdef _MVE2
uint32_t max_power_mve_fp(uint32_t addr, uint32_t count)
{
  uint32_t result = 0;

  asm volatile (
  "MOV  r0, %[input_addr]\n\t"
  "MOV  r1, #0x7FC0\n\t" //0x1FF0 * 4
  "ADD  r1, r1, r0\n\t"
  // Initialise r2 to 0x00000000
  "MOV  r2, #0x0000\n\t"
  "MOVT r2, #0x0000\n\t"

  "MOV  r10, %[count]\n\t"

  // power_loop
  "loop_mvefpu:\n\t"
  // Initialise MVE registers
  "VDUP.32 q1,r2\n\t"
  // signal start of max power
  "SEV\n\t"

  "VLDRW.S32 q0, [r0,#0]\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VLDRW.S32 q7, [r1,#16]\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VLDRW.S32 q0, [r0,#32]\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VLDRW.S32 q7, [r1,#48]\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VLDRW.S32 q0, [r0,#0]\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VLDRW.S32 q7, [r1,#16]\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VLDRW.S32 q0, [r0,#32]\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VLDRW.S32 q7, [r1,#48]\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VLDRW.S32 q0, [r0,#0]\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VLDRW.S32 q7, [r1,#16]\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VLDRW.S32 q0, [r0,#32]\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VLDRW.S32 q7, [r1,#48]\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VLDRW.S32 q0, [r0,#0]\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VLDRW.S32 q7, [r1,#16]\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VLDRW.S32 q0, [r0,#32]\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VLDRW.S32 q7, [r1,#48]\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VLDRW.S32 q0, [r0,#0]\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VLDRW.S32 q7, [r1,#16]\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VLDRW.S32 q0, [r0,#32]\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VLDRW.S32 q7, [r1,#48]\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VLDRW.S32 q0, [r0,#0]\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VLDRW.S32 q7, [r1,#16]\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VLDRW.S32 q0, [r0,#32]\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VLDRW.S32 q7, [r1,#48]\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VLDRW.S32 q0, [r0,#0]\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VLDRW.S32 q7, [r1,#16]\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VLDRW.S32 q0, [r0,#32]\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VLDRW.S32 q7, [r1,#48]\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VLDRW.S32 q0, [r0,#0]\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VLDRW.S32 q7, [r1,#16]\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VLDRW.S32 q0, [r0,#32]\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VLDRW.S32 q7, [r1,#48]\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  // signal end of max power
  "SEV\n\t"

  // Loop 5 times
  "SUBS r10,r10, #1\n\t" // power_loop
  "BNE  loop_mvefpu\n\t"

  // Return a residual value
  "VADDV.U32  r0, q0\n\t"
  "VADDVA.U32 r0, q7\n\t"
  "mov %[result], r0\n\t"

     : [result] "=r" (result)
     : [input_addr] "r" (addr), [count] "r" (count)
     : "r0","r1","r2","r10"
  );
  return result;
}
#endif

////////////////////////////////////////////////////////////////////////////////
// Max power MVE FPU + Add vector
////////////////////////////////////////////////////////////////////////////////
#ifdef _MVE2
uint32_t max_power_mve_fpav(uint32_t addr, uint32_t count)
{
  uint32_t result = 0;

  asm volatile (
  "MOV  r1, %[input_addr]\n\t"
  // Initialise r2 to 0x00000000
  "MOV  r2, #0x0000\n\t"
  "MOVT r2, #0x0000\n\t"
  // Initialise r3 to 0xFFFFFFFF
  "MOV  r3, #0xFFFF\n\t"
  "MOVT r3, #0xFFFF\n\t"
  "VLDRW.S32 q0, [r1,#0]\n\t"
  "VLDRW.S32 q7, [r1,#16]\n\t"

  "MOV  r10, %[count]\n\t"

  // power_loop
  "loop_mve_fpav:\n\t"
  // Initialise MVE registers
  "VDUP.32 q1,r2\n\t"
  "VDUP.32 q6,r3\n\t"
  "VDUP.32 q7,r2\n\t"
  // signal start of max power
  "SEV\n\t"

  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #0\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #90\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q0, q0, #180\n\t"
  "VADDLVA.S32 r4, r5, q6\n\t"
  "VCMLA.F32 q1, q7, q7, #270\n\t"

  // signal end of max power
  "SEV\n\t"

  // Loop 5 times
  "SUBS r10,r10, #1\n\t" // power_loop
  "BNE  loop_mve_fpav\n\t"

  // Return a residual value
  "VADDV.U32  %[result], q0\n\t"
  "VADDVA.U32 %[result], q7\n\t"

     : [result] "=r" (result)
     : [input_addr] "r" (addr), [count] "r" (count)
     : "r1", "r2", "r3", "r4", "r5", "r6", "r10"
  );
  return result;
}
#endif

////////////////////////////////////////////////////////////////////////////////
// Max power MVE Integer
////////////////////////////////////////////////////////////////////////////////
// VLDRW.S32 q0, [r0,#64]
// Load 128bit q0 register from memory
// VRMLALDAVH.S32 r2, r1, q0, q0
// Multiply 4 32bit vectors from q0
// Accumulate the results into r2, r1
// Both instructions use q0 so the data is loaded into the register and
// using a forwarding path direct to multipliers

#ifdef _MVE1
uint32_t max_power_mve_int(uint32_t addr, uint32_t count)
{
  uint32_t result = 0;
//  MSG(("addr %"PRIx32"\n",addr));

  asm volatile (
  "MOV  r0, %[input_addr]\n\t"
  // Initialise r3 to 0x00000000
  "MOV  r3, #0x0000\n\t"
  "MOVT r3, #0x0000\n\t"

  "MOV  r10, %[count]\n\t"

  // power_loop
  "loop_mveint:\n\t"
  // Initialise MVE registers
  "MOV  r1, r3\n\t"
  "MOV  r2, r3\n\t"
  // signal start of max power
  "SEV\n\t"
  "VLDRW.S32 q0, [r0,#64]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#80]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"
  "VLDRW.S32 q0, [r0,#68]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#88]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"

  "VLDRW.S32 q0, [r0,#64]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#80]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"
  "VLDRW.S32 q0, [r0,#68]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#88]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"

  "VLDRW.S32 q0, [r0,#64]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#80]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"
  "VLDRW.S32 q0, [r0,#68]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#88]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"

  "VLDRW.S32 q0, [r0,#64]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#80]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"
  "VLDRW.S32 q0, [r0,#68]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#88]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"

  "VLDRW.S32 q0, [r0,#64]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#80]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"
  "VLDRW.S32 q0, [r0,#68]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#88]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"

  "VLDRW.S32 q0, [r0,#64]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#80]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"
  "VLDRW.S32 q0, [r0,#68]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#88]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"

  "VLDRW.S32 q0, [r0,#64]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#80]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"
  "VLDRW.S32 q0, [r0,#68]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#88]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"

  "VLDRW.S32 q0, [r0,#64]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#80]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"
  "VLDRW.S32 q0, [r0,#68]\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VLDRW.S32 q7, [r0,#88]\n\t"
  "VRMLALDAVHA.S32 r2, r1, q7, q7\n\t"

  // signal end of max power
  "SEV\n\t"

  // Loop 5 times
  "SUBS r10,r10, #1\n\t" // power_loop
  "BNE  loop_mveint\n\t"

  // Return a residual value
  "ADD %[result], r2, r1\n\t"

     : [result] "=r" (result)
     : [input_addr] "r" (addr), [count] "r" (count)
     : "r0","r1","r2","r10"
  );
  return result;
}
#endif

////////////////////////////////////////////////////////////////////////////////
// Max power MVE Integer + Add vector
////////////////////////////////////////////////////////////////////////////////
// VADDLVA.S32 r4, r5, q6
// q6 is a 128bit register
// The instruction adds the 4 32bit sections of q6 together and accumulates them into r4, r5
//
// VRMLALDAVH.S32 r2, r1, q0, q0
// multiplies q0 * q0 and accumulates into r2, r1

#ifdef _MVE1
uint32_t max_power_mve_intav(uint32_t addr, uint32_t count)
{
  uint32_t result = 0;

  asm volatile (
  // Move the data address to r2
  "MOV  r0, %[input_addr]\n\t"
  // Initialise MVE registers
  "VLDRW.S32 q0, [r0,#64]\n\t"
  "VLDRW.S32 q7, [r0,#68]\n\t"
  "VLDRW.S32 q6, [r0,#64]\n\t"
  // Initialise r5 to 0x00000000
  "MOV  r5, #0x0000\n\t"
  "MOVT r5, #0x0000\n\t"

  "MOV  r10, %[count]\n\t"

  // power_loop
  "loop_mveintav:\n\t"

  // initialise the result registers
  "MOV  r1, r5\n\t"
  "MOV  r2, r5\n\t"
  "MOV  r3, r5\n\t"
  "MOV  r4, r5\n\t"

  // signal start of max power
  "SEV\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"

  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"

  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"

  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"

  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"

  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"

  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"

  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q0, q0\n\t"
  "VADDLVA.S32 r4, r3, q6\n\t"
  "VRMLALDAVH.S32 r2, r1, q7, q7\n\t"

  // signal end of max power
  "SEV\n\t"

  // Loop 5 times
  "SUBS r10,r10, #1\n\t" // power_loop
  "BNE  loop_mveintav\n\t"

  // Return a residual value
  "ADD %[result], r2, r1\n\t"
  "ADD %[result], r4, %[result]\n\t"
  "ADD %[result], r5, %[result]\n\t"

     : [result] "=r" (result)
     : [input_addr] "r" (addr), [count] "r" (count)
     : "r1","r2","r3","r4","r5","r6","r10"
  );
  return result;
}
#endif
