/*
 *-----------------------------------------------------------------------------
 * The confidential and proprietary information contained in this file may
 * only be used by a person authorised under and to the extent permitted
 * by a subsisting licensing agreement from Arm Limited.
 *
 *            (C) COPYRIGHT 2018-2019 Arm Technology (China) Co., Ltd.
 *                or its affiliates.
 *            (C) COPYRIGHT 2011-2019 Arm Limited or its affiliates.
 *                ALL RIGHTS RESERVED
 *
 * This entire notice must be reproduced on all copies of this file
 * and copies of this file may only be made by a person if such person is
 * permitted to do so under the terms of a subsisting license agreement
 * from Arm Limited.
 *
 *      SVN Information
 *
 *      Checked In          : $Date: 2019-08-26 13:58:54 +0800 (Mon, 26 Aug 2019) $
 *
 *      Revision            : $Revision: 223963 $
 *
 *      Release Information : STAR-r0p1-00eac0
 *-----------------------------------------------------------------------------
 */

////////////////////////////////////////////////////////////////////////////////
//
// Star Execution Testbench Integer Max Power Test
// Will enable the ETM and MPU and SAU if present
//
////////////////////////////////////////////////////////////////////////////////

#include "cmsis.h"
#include "maxpwr_m33.h"

#define EXPECTED_ETM                    0
#define EXPECTED_MPU_S                  0 //8
#define EXPECTED_SAU                    0 //4
#define EXPECTED_MTB                    0
#define EXPECTED_DBGLVL                 1

#define MPU_RBAR_ADDR_Msk               MPU_RBAR_BASE_Msk

uint32_t value;
uint32_t *pointer;
uint32_t watch_data0 = 0;
uint32_t watch_data1 = 0;
uint32_t watch_data2 = 0;
uint32_t watch_data3 = 0;

void BreakCode0(void) __attribute__ ((noinline));
void BreakCode1(void) __attribute__ ((noinline));
void BreakCode2(void) __attribute__ ((noinline));
void BreakCode3(void) __attribute__ ((noinline));
void BreakCode4(void) __attribute__ ((noinline));
void BreakCode5(void) __attribute__ ((noinline));
void BreakCode6(void) __attribute__ ((noinline));
void BreakCode7(void) __attribute__ ((noinline));

uint32_t max_power(uint32_t count) __attribute__ ((noinline));

uint32_t max_power(uint32_t count)
{
  uint32_t result = 0;

  asm volatile (
  "PUSH {r4-r7,lr}\n\t"

  // Loop 5 times
  // Measure power on the last loop
  "MOV  r10, %[count]\n\t"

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
  "ADD   %[result],r1,r4\n\t"

  "POP {r4-r7,pc}\n\t"
     : [result] "=r" (result)
     : [count] "r" (count)
     : "r3"
  );
  return result;
}

int m33_int_test(void)
{
  // Banner
  MSG(("Star - Integer Max Power Test - "));

  // Attempt to enable SysTick:
  // Do not generate interrupt, count from internal clock source
  // Use hard coded values since a Vendor_SysTickConfig may not define SysTick Constants
  SysTick->LOAD = 0xFFFF;
  SysTick->VAL  = 0x1;
  SysTick->CTRL = 0x5;

  ////////////////////////////////////////////////////////////////////////////////
  // If present enable the ETM and TPIU
  ////////////////////////////////////////////////////////////////////////////////
#if (EXPECTED_ETM == 1)
  if ((EXPECTED_ETM == 1) & (EXPECTED_DBGLVL != 0))
  {
    MSG(("ETM "));

      // Initialise Debug Driver
      if ((EXPECTED_DPSEL == 0) || (EXPECTED_DPSEL == 2))
        {
          if(CallDebugDriver(FnSetModeJTAG) != TEST_PASS)
            {
              Errors++;
              MSG(("FAIL: JTAG Mode not set correctly\n"));
            }
        }
      else
        {
          // Select SW operation
          CallDebugDriver(FnSwitchSW);
        }
    CallDebugDriver(FnDAPPowerUp);

    // Enable Trace and TPIU
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    // Configure TPIU for trace port mode, 4 bits
    TPIU->CSPSR = (1<<3);
    TPIU->SPPR  = TPIU_PIN_TRACEPORT << TPIU_SPPR_TXMODE_Pos;

    // Configure trace capture block after setting protocol
    // Set up control value for trace capture block
    DEBUGDRIVERDATA[0] = TRACE_CONFIG_PORT4;
    CallDebugDriver(FnTrace);

    // Basic programming of ETM
    ETM->TRCVIPCSSCTLR = 0;
    ETM->TRCCONFIGR    = (0x1UL << ETM_TRCCONFIGR_TS_Pos) | (0x1UL << ETM_TRCCONFIGR_RS_Pos);
    ETM->TRCEVENTCTL0R = 2;
    ETM->TRCEVENTCTL1R = 1;
    ETM->TRCRSCTLR2    = 0x00010001; // DWT input 0 selected
    ETM->TRCSTALLCTLR  = 0;
    ETM->TRCSYNCPR     = 0xCUL << ETM_TRCSYNCPR_PERIOD_Pos;
    ETM->TRCTRACEIDR   = EXECTB_ETM_ID << ETM_TRCTRACEIDR_TRACEID_Pos;
    ETM->TRCTSCTLR     = 0;
    ETM->TRCVICTLR     = (0x1UL << ETM_TRCVICTLR_SSSTATUS_Pos) | (0x1UL << ETM_TRCVICTLR_EVENT_Pos);
    ETM->TRCVIIECTLR   = 0;
    ETM->TRCVISSCTLR   = 0;

    // Enable ETM
    ETM->TRCPRGCTLR = 0x1UL << ETM_TRCPRGCTLR_EN_Pos;
    __ISB();
  } // if (EXPECTED_ETM == 1)
#endif

  ////////////////////////////////////////////////////////////////////////////////
  // Enable the MPU if present
  ////////////////////////////////////////////////////////////////////////////////
#if (EXPECTED_MPU_S > 0)
  if ((EXPECTED_MPU_S == 4) | (EXPECTED_MPU_S == 8) |  (EXPECTED_MPU_S == 12) | (EXPECTED_MPU_S == 16))
  {
    MSG(("MPU "));
    //------------------------------
    // Configure MPU memory regions
    //------------------------------

    // Memory Attribute Indirection Register 0
    MPU->MAIR0 = ((0x44 &  MPU_MAIR0_Attr0_Msk)   |  // Normal memory, Inner Non-cacheable, Outer Non-cacheable
                  (0x44 << MPU_MAIR0_Attr1_Pos)   |  // Normal memory, Inner Non-cacheable, Outer Non-cacheable
                  (0x44 << MPU_MAIR0_Attr2_Pos)   |  // Normal memory, Inner Non-cacheable, Outer Non-cacheable
                  (0x44 << MPU_MAIR0_Attr3_Pos));    // Normal memory, Inner Non-cacheable, Outer Non-cacheable

    // Region 0 (Flash)
    // Start address = 0x0
    // Permission = Full access
    // Size = 1MB
    MPU->RNR = 0;

    // Region 0 Base address
    MPU->RBAR = ((0x00000000 & MPU_RBAR_ADDR_Msk) |
                 (0b11 << MPU_RBAR_SH_Pos)        |  // Shareability  - Inner
                 (0b11 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Only
                 (0b0 << MPU_RBAR_XN_Pos));          // Execute never - Off

    // Region 0 Limit register
    MPU->RLAR = ((0x000FFFFF & MPU_RLAR_LIMIT_Msk) |  // Size      - 1MB
                 (0x0 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 0
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Region 1 (Peripherals)
    // Start address = 0x40000000
    // Permission = Full access
    // Size = 16 kbytes
    MPU->RNR = 1;

    // Region 1 Base address
    MPU->RBAR = ((0x40000000 & MPU_RBAR_ADDR_Msk) |
                 (0b11 << MPU_RBAR_SH_Pos)        |  // Shareability  - Inner
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 1 Limit register
    MPU->RLAR = ((0x60000FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x1 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 1
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Region 2 (heap RAM)
    // Start address = 0x20000000
    // Permission = Full access
    // Size = 4k bytes
    MPU->RNR = 2;

    // Region 2 Base address
    MPU->RBAR = ((0x20000000 & MPU_RBAR_ADDR_Msk) |
                 (0b11 << MPU_RBAR_SH_Pos)        |  // Shareability  - Inner
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 2 Limit register
    MPU->RLAR = ((0x200BFFFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Region 3 (Stack RAM)
    // Start address = 0x200C0000
    // Permission = Full access
    // Size = 256k bytes
    MPU->RNR = 3;

    // Region 3 Base address
    MPU->RBAR = ((0x200C0000 & MPU_RBAR_ADDR_Msk) |
                 (0b11 << MPU_RBAR_SH_Pos)        |  // Shareability  - Inner
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 3 Limit register
    MPU->RLAR = ((0x200FFFFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x3 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 3
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Enable the MPU
    MPU->CTRL = 0x1;

    ////////////////////////////////////////////////////////////////////////////////
    // Setup the SAU if present
    ////////////////////////////////////////////////////////////////////////////////
#if (EXPECTED_SAU > 0)
    if ((EXPECTED_SAU == 4) | (EXPECTED_SAU == 8))
    {
      MSG(("SAU "));
      //------------------------------
      // Configure SAU memory regions
      //------------------------------

      // Region 0 (Flash)
      // Start address = 0x0
      // Permission = Full access
      // Size = 1MB
      SAU->RNR = 0;

      // Region 0 Base address
      SAU->RBAR = (0x00000000 & SAU_RBAR_BADDR_Msk);

      // Region 0 Limit register
      SAU->RLAR = ((0x000FFFFF & SAU_RLAR_LADDR_Msk) |  // Size      - 1MB
                   (0x0 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
                   (0b1 << SAU_RLAR_ENABLE_Pos));       // Enable    - On

      // Region 1 (Peripherals)
      // Start address = 0x40000000
      // Permission = Full access
      // Size = 16 kbytes
      SAU->RNR = 1;

      // Region 1 Base address
      SAU->RBAR = (0x40000000 & SAU_RBAR_BADDR_Msk);

      // Region 1 Limit register
      SAU->RLAR = ((0x60000FFF & SAU_RLAR_LADDR_Msk) |  // Size      - 1MB
                   (0x0 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
                   (0b1 << SAU_RLAR_ENABLE_Pos));       // Enable    - On

      // Region 2 (heap RAM)
      // Start address = 0x20000000
      // Permission = Full access
      // Size = 4k bytes
      SAU->RNR = 2;

      // Region 2 Base address
      SAU->RBAR = (0x20000000 & SAU_RBAR_BADDR_Msk);

      // Region 2 Limit register
      SAU->RLAR = ((0x200BFFFF & SAU_RLAR_LADDR_Msk) |  // Size      - 1MB
                   (0x0 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
                   (0b1 << SAU_RLAR_ENABLE_Pos));       // Enable    - On

      // Region 3 (Stack RAM)
      // Start address = 0x200C0000
      // Permission = Full access
      // Size = 256k bytes
      SAU->RNR = 3;

      // Region 3 Base address
      SAU->RBAR = (0x200C0000 & SAU_RBAR_BADDR_Msk);

      // Region 3 Limit register
      SAU->RLAR = ((0x200FFFFF & SAU_RLAR_LADDR_Msk) |  // Size      - 1MB
                   (0x0 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
                   (0b1 << SAU_RLAR_ENABLE_Pos));       // Enable    - On

      // Enable the SAU
      SAU->CTRL = 0x1;
    }
#endif
    __DSB();
    __ISB();
  } // if ((EXPECTED_MPU_S == 4) | (EXPECTED_MPU_S == 8)  | (EXPECTED_MPU_S == 12) | (EXPECTED_MPU_S == 16))
#endif

  ////////////////////////////////////////////////////////////////////////////////
  // If present enable the MTB
  ////////////////////////////////////////////////////////////////////////////////
#if (EXPECTED_MTB == 1)
  if ((EXPECTED_MTB == 1) | (EXPECTED_DBGLVL != 0))
    {
      MSG(("MTB "));
      // Set GPIO signals MTBOPERATE to tell the PMU to maintain power to the MTB
      GPIO1->DATA[GPIO_MTBOPERATE].BYTE[POWER_BYTE] = GPIO_MTBOPERATE;

      // Setup the MTB_SECURE register
      // NS = 1
      // THRESEN = 0
      // Allows insecure access to the memory over AHB
      MTB->MTB_SECURE = 0x00000002;

      // Setup the MTB_POSITION register
      MTB->MTB_POSITION = 0x00000000;

      // Instruct the MTB to record trace by using the MTB_MASTER.EN control register.
      // EN = 1
      // MASK = 0x5  Wrap at 2^5 = 32
      MTB->MTB_MASTER = 0x80000005;
    }
#endif

  ////////////////////////////////////////////////////////////////////////////////
  // If present enable the DWT watchpoint and breakpoints
  ////////////////////////////////////////////////////////////////////////////////

  if (EXPECTED_DBGLVL != 0)
    {
      MSG(("DWT "));

      // Watchpoints - Note these are not triggered
      CoreDebug->DHCSR = 0xA05F0001; // C_DEBUGEN
      CoreDebug->DEMCR = 0x01010000; // TRCENA, MONEN
      DWT->CTRL = 0x00010000;        // EXCTRCENA
      pointer = &watch_data0;
      DWT->COMP0 = (uint32_t)pointer;
      DWT->FUNCTION0 = 0x40000814;   // ID=DataAddr and value, DATAVSIZE=Word, ACTION=DBG Event, MATCH=DataAddr
      pointer = &watch_data1;
      DWT->COMP1 = (uint32_t)pointer;
      DWT->FUNCTION1 = 0x40000814;   // ID=DataAddr and value, DATAVSIZE=Word, ACTION=DBG Event, MATCH=DataAddr
      if (EXPECTED_DBGLVL != 2)
        {
          pointer = &watch_data0;
          DWT->COMP2 = (uint32_t)pointer;
          DWT->FUNCTION2 = 0x40000814;  // ID=DataAddr and value, DATAVSIZE=Word, ACTION=DBG Event, MATCH=DataAddr
          pointer = &watch_data1;
          DWT->COMP3 = (uint32_t)pointer;
          DWT->FUNCTION3 = 0x40000814;  // ID=DataAddr and value, DATAVSIZE=Word, ACTION=DBG Event, MATCH=DataAddr
        }

#if 0
      // Breakpoints - Note these are not triggered
      FPB->CTRL  = 0x00000003; // KEY, ENABLE
      FPB->COMP0 = ((((uint32_t) &BreakCode0)) & 0x3FFFFFFC) | 0x00000001;
      FPB->COMP1 = ((((uint32_t) &BreakCode1)) & 0x3FFFFFFC) | 0x00000001;
      FPB->COMP2 = ((((uint32_t) &BreakCode2)) & 0x3FFFFFFC) | 0x00000001;
      FPB->COMP3 = ((((uint32_t) &BreakCode3)) & 0x3FFFFFFC) | 0x00000001;
      if (EXPECTED_DBGLVL != 2)
        {
          FPB->COMP4 = ((((uint32_t) &BreakCode4)) & 0x3FFFFFFC) | 0x00000001;
          FPB->COMP5 = ((((uint32_t) &BreakCode5)) & 0x3FFFFFFC) | 0x00000001;
          FPB->COMP6 = ((((uint32_t) &BreakCode6)) & 0x3FFFFFFC) | 0x00000001;
          FPB->COMP7 = ((((uint32_t) &BreakCode7)) & 0x3FFFFFFC) | 0x00000001;
        }
#endif
    }

  uint32_t count;

  // Set the number of test loops
  count = NUMBER_OF_RUNS;

  MSG(("\nStart\n"));
  m33_int_event_begin();
  value = max_power(count);
  m33_int_event_end();
  MSG(("Stop\n"));

  MSG(("value: %"PRIx32"\n", value));
  if ((value - 0x00000018) != 0) {
    MSG(("FAIL - Max Integer Power result incorrect\n"));
    return TEST_FAIL;
  }
  else {
    return TEST_PASS;
  }
}

////////////////////////////////////////////////////////////////////////////////
// BreakCode
////////////////////////////////////////////////////////////////////////////////
void BreakCode0()
{
  value = value + 1;
}

void BreakCode1()
{
  value = value + 1;
}

void BreakCode2()
{
  value = value + 1;
}

void BreakCode3()
{
  value = value + 1;
}

void BreakCode4()
{
  value = value + 1;
}

void BreakCode5()
{
  value = value + 1;
}

void BreakCode6()
{
  value = value + 1;
}

void BreakCode7()
{
  value = value + 1;
}
