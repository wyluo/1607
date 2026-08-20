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
// Cortex-M55 Execution Testbench EXECTB_tests C file
//
// Provides common functions used in execution_tb tests
//   EXECTB_Init
//   EXECTB_Init_dhry
//   StartDebugDriver
//   CheckDebugDriver
//   CallDebugDriver
//   SwapEndian
//   Check
//   CheckHex
//   CheckHexNoMsg
//   ReadMemCore
//   WriteMemCore
//   SetSleepMode
//   ReadMem
//   enable_mpu
//   enable_sau
//   enable_etm
//   enable_dwt
//
////////////////////////////////////////////////////////////////////////////////

#include "cmsis.h"
#include "maxpwr_m55.h"

#define EXPECTED_SECEXT                 0
#define EXPECTED_MPU_S                  16
#define EXPECTED_MPU_NS                 16
#define EXPECTED_SAU                    8
#define EXPECTED_ETM                    0
#define EXPECTED_DBGLVL                 1

#define MPU_RBAR_ADDR_Msk               MPU_RBAR_BASE_Msk

////////////////////////////////////////////////////////////////////////////////
// Enable the MPU if present
////////////////////////////////////////////////////////////////////////////////
void enable_mpu(void) __attribute__ ((noinline));

void enable_mpu()
{
  if (((EXPECTED_SECEXT == 1) && (EXPECTED_MPU_S >= 4)) || ((EXPECTED_SECEXT == 0) && (EXPECTED_MPU_NS >= 4)))
  {
    MSG(("MPU "));
    //------------------------------
    // Configure MPU memory regions
    //------------------------------

    __DSB();
    __ISB();
    // Disable the MPU
    MPU->CTRL = 0x0;
    __DSB();
    __ISB();

    // Memory Attribute Indirection Register 0
    MPU->MAIR0 = ((0xFF &  MPU_MAIR0_Attr0_Msk)   |  // Normal memory, Inner cacheable, Outer cacheable
                  (0xFF << MPU_MAIR0_Attr1_Pos)   |  // Normal memory, Inner cacheable, Outer cacheable
                  (0xFF << MPU_MAIR0_Attr2_Pos)   |  // Normal memory, Inner cacheable, Outer cacheable
                  (0xFF << MPU_MAIR0_Attr3_Pos));    // Normal memory, Inner cacheable, Outer cacheable

    // Region 0
    MPU->RNR = 0;

    // Region 0 Base address
    MPU->RBAR = ((0x3010C000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Only
                 (0b0 << MPU_RBAR_XN_Pos));          // Execute never - Off

    // Region 0 Limit register
    MPU->RLAR = ((0x3010CFFF & MPU_RLAR_LIMIT_Msk) |  // Size      - 1MB
                 (0x0 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 0
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Region 1
    MPU->RNR = 1;

    // Region 1 Base address
    MPU->RBAR = ((0x3010D000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 1 Limit register
    MPU->RLAR = ((0x3010DFFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x1 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 1
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Region 2
    MPU->RNR = 2;

    // Region 2 Base address
    MPU->RBAR = ((0x3010E000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 2 Limit register
    MPU->RLAR = ((0x3010EFFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Region 3
    MPU->RNR = 3;

    // Region 3 Base address
    MPU->RBAR = ((0x3010F000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 3 Limit register
    MPU->RLAR = ((0x3010FFFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x3 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 3
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On
  }

  if (((EXPECTED_SECEXT == 1) && (EXPECTED_MPU_S >= 8)) || ((EXPECTED_SECEXT == 0) && (EXPECTED_MPU_NS >= 8)))
  {
    MPU->RNR = 4;
    // Region 4 Base address
    MPU->RBAR = ((0x30100000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 4 Limit register
    MPU->RLAR = ((0x30100FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    MPU->RNR = 5;
    // Region 5 Base address
    MPU->RBAR = ((0x30101000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 5 Limit register
    MPU->RLAR = ((0x30101FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    MPU->RNR = 6;
    // Region 6 Base address
    MPU->RBAR = ((0x30102000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 6 Limit register
    MPU->RLAR = ((0x30102FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    MPU->RNR = 7;
    // Region 7 Base address
    MPU->RBAR = ((0x30103000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 7 Limit register
    MPU->RLAR = ((0x30103FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On
  }

  if (((EXPECTED_SECEXT == 1) && (EXPECTED_MPU_S >= 12)) || ((EXPECTED_SECEXT == 0) && (EXPECTED_MPU_NS >= 12)))
  {
    MPU->RNR = 8;
    // Region 8 Base address
    MPU->RBAR = ((0x30104000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 8 Limit register
    MPU->RLAR = ((0x30104FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    MPU->RNR = 9;
    // Region 9 Base address
    MPU->RBAR = ((0x30105000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 9 Limit register
    MPU->RLAR = ((0x30105FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    MPU->RNR = 0xA;
    // Region 10 Base address
    MPU->RBAR = ((0x30106000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 10 Limit register
    MPU->RLAR = ((0x30106FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    MPU->RNR = 0xB;
    // Region 11 Base address
    MPU->RBAR = ((0x30107000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 11 Limit register
    MPU->RLAR = ((0x30107FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On
  }
  if (((EXPECTED_SECEXT == 1) && (EXPECTED_MPU_S == 16)) || ((EXPECTED_SECEXT == 0) && (EXPECTED_MPU_NS == 16)))
  {
    MPU->RNR = 0xC;
    // Region 12 Base address
    MPU->RBAR = ((0x30108000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 12 Limit register
    MPU->RLAR = ((0x30108FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    MPU->RNR = 0xD;
    // Region 13 Base address
    MPU->RBAR = ((0x30109000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 13 Limit register
    MPU->RLAR = ((0x30109FFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    MPU->RNR = 0xE;
    // Region 14 Base address
    MPU->RBAR = ((0x3010A000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 14 Limit register
    MPU->RLAR = ((0x3010AFFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    MPU->RNR = 0xF;
    // Region 15 Base address
    MPU->RBAR = ((0x3010B000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Non Shareable
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 15 Limit register
    MPU->RLAR = ((0x3010BFFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On
  }
  if (((EXPECTED_SECEXT == 1) && (EXPECTED_MPU_S >= 4)) || ((EXPECTED_SECEXT == 0) && (EXPECTED_MPU_NS >= 4)))
  {
    // Enable the MPU
    __DSB();
    __ISB();
    MPU->CTRL = 0x5;
    __DSB();
    __ISB();
  }
}

////////////////////////////////////////////////////////////////////////////////
// Setup the SAU if present
////////////////////////////////////////////////////////////////////////////////
void enable_sau(void) __attribute__ ((noinline));

void enable_sau()
{
#if (EXPECTED_SECEXT == 1)
  if ((EXPECTED_SECEXT == 1) && ((EXPECTED_SAU == 4) | (EXPECTED_SAU == 8)))
  {
    MSG(("SAU "));
    //------------------------------
    // Configure SAU memory regions
    //------------------------------

    __DSB();
    __ISB();
    SAU->CTRL = 0x0;
    __DSB();
    __ISB();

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

    if ((EXPECTED_SECEXT == 1) && (EXPECTED_SAU == 8))
    {
      // Region 4 (non-secure RAM)
      // Start address = 0x30100000
      // Permission = Full access
      // Size = 4k bytes
      SAU->RNR = 4;

      // Region 4 Base address
      SAU->RBAR = (0x30100000 & SAU_RBAR_BADDR_Msk);

      // Region 4 Limit register
      SAU->RLAR = ((0x30100FFF & SAU_RLAR_LADDR_Msk) |  // Size
                   (0x0 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
                   (0b1 << SAU_RLAR_ENABLE_Pos));       // Enable    - On

      // Region 5 (non-secure RAM)
      // Start address = 0x30101000
      // Permission = Full access
      // Size = 4k bytes
      SAU->RNR = 5;

      // Region 5 Base address
      SAU->RBAR = (0x30101000 & SAU_RBAR_BADDR_Msk);

      // Region 5 Limit register
      SAU->RLAR = ((0x30101FFF & SAU_RLAR_LADDR_Msk) |  // Size
                   (0x0 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
                   (0b1 << SAU_RLAR_ENABLE_Pos));       // Enable    - On

      // Region 6 (non-secure RAM)
      // Start address = 0x30102000
      // Permission = Full access
      // Size = 4k bytes
      SAU->RNR = 6;

      // Region 6 Base address
      SAU->RBAR = (0x30102000 & SAU_RBAR_BADDR_Msk);

      // Region 6 Limit register
      SAU->RLAR = ((0x30102FFF & SAU_RLAR_LADDR_Msk) |  // Size
                   (0x0 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
                   (0b1 << SAU_RLAR_ENABLE_Pos));       // Enable    - On

      // Region 7 (non-secure RAM)
      // Start address = 0x30103000
      // Permission = Full access
      // Size = 4k bytes
      SAU->RNR = 7;

      // Region 7 Base address
      SAU->RBAR = (0x30103000 & SAU_RBAR_BADDR_Msk);

      // Region 7 Limit register
      SAU->RLAR = ((0x30103FFF & SAU_RLAR_LADDR_Msk) |  // Size
                   (0x0 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
                   (0b1 << SAU_RLAR_ENABLE_Pos));       // Enable    - On

    } // if (EXPECTED_SAU == 8)
    // Enable the SAU
    __DSB();
    __ISB();
    SAU->CTRL = 0x1;
    __DSB();
    __ISB();
  } // if ((EXPECTED_SECEXT == 1) && ((EXPECTED_SAU == 4) | (EXPECTED_SAU == 8)))
#endif
}

////////////////////////////////////////////////////////////////////////////////
// If present enable the ETM and TPIU
////////////////////////////////////////////////////////////////////////////////
void enable_etm(void) __attribute__ ((noinline));

void enable_etm()
{
#if (EXPECTED_ETM == 1)
  if ((EXPECTED_ETM == 1) & (EXPECTED_DBGLVL != 0))
  {
    MSG(("ETM "));

    // Enable Trace and TPIU
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    // Configure TPIU for trace port mode, 4 bits
    TPIU->CSPSR = (1<<3);
    TPIU->SPPR  = TPIU_PIN_TRACEPORT << TPIU_SPPR_TXMODE_Pos;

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
}

////////////////////////////////////////////////////////////////////////////////
// If present enable the DWT watchpoint and breakpoints
////////////////////////////////////////////////////////////////////////////////
uint32_t watch_data0 = 0;
uint32_t watch_data1 = 0;
uint32_t watch_data2 = 0;
uint32_t watch_data3 = 0;
uint32_t *wd_pointer;

////////////////////////////////////////////////////////////////////////////////
// BreakCode
////////////////////////////////////////////////////////////////////////////////
void BreakCode0(void) __attribute__ ((noinline));
void BreakCode1(void) __attribute__ ((noinline));
void BreakCode2(void) __attribute__ ((noinline));
void BreakCode3(void) __attribute__ ((noinline));
void BreakCode4(void) __attribute__ ((noinline));
void BreakCode5(void) __attribute__ ((noinline));
void BreakCode6(void) __attribute__ ((noinline));
void BreakCode7(void) __attribute__ ((noinline));

uint32_t bc_value = 0;


void BreakCode0()
{
  bc_value = bc_value + 1;
}

void BreakCode1()
{
  bc_value = bc_value + 1;
}

void BreakCode2()
{
  bc_value = bc_value + 1;
}

void BreakCode3()
{
  bc_value = bc_value + 1;
}

void BreakCode4()
{
  bc_value = bc_value + 1;
}

void BreakCode5()
{
  bc_value = bc_value + 1;
}

void BreakCode6()
{
  bc_value = bc_value + 1;
}

void BreakCode7()
{
  bc_value = bc_value + 1;
}

void enable_dwt(void) __attribute__ ((noinline));

void enable_dwt()
{
  if (EXPECTED_DBGLVL != 0)
    {
      MSG(("DWT "));

      // Watchpoints - Note these are not triggered
      CoreDebug->DHCSR = 0xA05F0001; // C_DEBUGEN
      CoreDebug->DEMCR = 0x01010000; // TRCENA, MONEN
      DWT->CTRL = 0x00010000;        // EXCTRCENA
      wd_pointer = &watch_data0;
      DWT->COMP0 = (uint32_t)wd_pointer;
      DWT->FUNCTION0 = 0x40000814;   // ID=DataAddr and value, DATAVSIZE=Word, ACTION=DBG Event, MATCH=DataAddr
      wd_pointer = &watch_data1;
      DWT->COMP1 = (uint32_t)wd_pointer;
      DWT->FUNCTION1 = 0x40000814;   // ID=DataAddr and value, DATAVSIZE=Word, ACTION=DBG Event, MATCH=DataAddr
      if (EXPECTED_DBGLVL != 2)
        {
          wd_pointer = &watch_data0;
          DWT->COMP2 = (uint32_t)wd_pointer;
          DWT->FUNCTION2 = 0x40000814;  // ID=DataAddr and value, DATAVSIZE=Word, ACTION=DBG Event, MATCH=DataAddr
          wd_pointer = &watch_data1;
          DWT->COMP3 = (uint32_t)wd_pointer;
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
}
