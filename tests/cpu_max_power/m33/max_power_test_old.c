/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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

#if defined(OLD_CPU_MAX_POWER_TEST) && \
    (defined(__ARM_ARCH_8M_MAIN__) && !defined(__ARM_FEATURE_MVE))

#include <string.h>
#include <stdlib.h>
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "cmsis_nvic.h"

#define RESULT_ADDR_MCU         0x400000F4
#define RESULT_ADDR_SENS        0x400000F8
#define RESULT_FAIL_CODE        0xFA11
#define RESULT_PASS_CODE        0x9A55
#define SINGLE_TEST_MODE        0

#define EXPECTED_MTB            0
#define EXPECTED_ETM            0
#define EXPECTED_MPU_S          0/*8*/
#define EXPECTED_SAU            4
#define EXPECTED_DBGLVL         2

/******************************************************************************/
/*          CoreSight and other Peripheral memory map                         */
/******************************************************************************/
/* Components */
//#define TPIU_BASE                 0xE0040000UL
//#define ETM_BASE                  0xE0041000UL
//#define CTI_BASE                  0xE0042000UL
//#define MTB_BASE                  0xE0043000UL
#define FPB_BASE                  0xE0002000UL

/******************************************************************************/
/*                       Star FPB registers structures                        */
/******************************************************************************/
typedef struct {
    __IO volatile  uint32_t CTRL;     /*!< Offset 0x000 (RW) FPB Flash Patch Control Register      */
    __O  volatile  uint32_t REMAP;    /*!< Offset 0x004 (RW) FPB Flash Patch Remap Register        */
    __IO volatile  uint32_t COMP0;    /*!< Offset 0x008 (RW) FPB Flash Patch Comparator Register 0 */
    __IO volatile  uint32_t COMP1;    /*!< Offset 0x00C (RW) FPB Flash Patch Comparator Register 1 */
    __IO volatile  uint32_t COMP2;    /*!< Offset 0x010 (RW) FPB Flash Patch Comparator Register 2 */
    __IO volatile  uint32_t COMP3;    /*!< Offset 0x014 (RW) FPB Flash Patch Comparator Register 3 */
    __IO volatile  uint32_t COMP4;    /*!< Offset 0x008 (RW) FPB Flash Patch Comparator Register 4 */
    __IO volatile  uint32_t COMP5;    /*!< Offset 0x00C (RW) FPB Flash Patch Comparator Register 5 */
    __IO volatile  uint32_t COMP6;    /*!< Offset 0x010 (RW) FPB Flash Patch Comparator Register 6 */
    __IO volatile  uint32_t COMP7;    /*!< Offset 0x014 (RW) FPB Flash Patch Comparator Register 7 */
} FPB_Type;
#define FPB                     ((FPB_Type *)FPB_BASE) /*!< Flash Patch Unit */

#define MPU_RBAR_ADDR_Pos       5U                                            /*!< MPU RBAR: ADDR Position */
#define MPU_RBAR_ADDR_Msk      (0x7FFFFFFUL << MPU_RBAR_ADDR_Pos)             /*!< MPU RBAR: ADDR Mask */

static uint32_t value;
POSSIBLY_UNUSED static uint32_t *pointer;
POSSIBLY_UNUSED static uint32_t watch_data0 = 0;
POSSIBLY_UNUSED static uint32_t watch_data1 = 0;
POSSIBLY_UNUSED static uint32_t watch_data2 = 0;
POSSIBLY_UNUSED static uint32_t watch_data3 = 0;

static uint32_t __attribute__((noinline)) max_power(void)
{
    uint32_t result = 0;

    asm volatile(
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
        : "=r"(result)
        : "0"(result)
        : "r3"
    );

    return result;
}

////////////////////////////////////////////////////////////////////////////////
// BreakCode
////////////////////////////////////////////////////////////////////////////////
POSSIBLY_UNUSED static void __attribute__((noinline)) BreakCode0(void)
{
    value = value + 1;
}

POSSIBLY_UNUSED static void __attribute__((noinline)) BreakCode1(void)
{
    value = value + 1;
}

POSSIBLY_UNUSED static void __attribute__((noinline)) BreakCode2(void)
{
    value = value + 1;
}

POSSIBLY_UNUSED static void __attribute__((noinline)) BreakCode3(void)
{
    value = value + 1;
}

POSSIBLY_UNUSED static void __attribute__((noinline)) BreakCode4(void)
{
    value = value + 1;
}

POSSIBLY_UNUSED static void __attribute__((noinline)) BreakCode5(void)
{
    value = value + 1;
}

POSSIBLY_UNUSED static void __attribute__((noinline)) BreakCode6(void)
{
    value = value + 1;
}

POSSIBLY_UNUSED static void __attribute__((noinline)) BreakCode7(void)
{
    value = value + 1;
}

static uint8_t star_max_power(void)
{
    // Attempt to enable SysTick:
    // Do not generate interrupt, count from internal clock source
    // Use hard coded values since a Vendor_SysTickConfig may not define SysTick Constants
#if (EXPECTED_DBGLVL)
    SysTick->LOAD = 0xFFFF;
    SysTick->VAL  = 0x1;
    SysTick->CTRL = 0x5;
#endif

    ////////////////////////////////////////////////////////////////////////////
    // If present enable the ETM and TPIU
    ////////////////////////////////////////////////////////////////////////////
#if (EXPECTED_ETM && EXPECTED_DBGLVL)
    TRACE(0, "ETM");

    // Initialise Debug Driver
    if ((EXPECTED_DPSEL == 0) || (EXPECTED_DPSEL == 2)) {
        if (CallDebugDriver(FnSetModeJTAG) != TEST_PASS) {
            Errors++;
            TRACE(0, "FAIL: JTAG Mode not set correctly");
        }
    } else {
        // Select SW operation
        CallDebugDriver(FnSwitchSW);
    }
    CallDebugDriver(FnDAPPowerUp);

    // Enable Trace and TPIU
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    // Configure TPIU for trace port mode, 4 bits
    TPIU->CSPSR = (1 << 3);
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
#endif

    ////////////////////////////////////////////////////////////////////////////////
    // Enable the MPU if present
    ////////////////////////////////////////////////////////////////////////////////
#if ((EXPECTED_MPU_S == 4) || (EXPECTED_MPU_S == 8) || (EXPECTED_MPU_S == 12) || (EXPECTED_MPU_S == 16))
    TRACE(0, "MPU");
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
    MPU->RBAR = ((0x006c0000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Shareability  - non/Inner
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read write
                 (0b0 << MPU_RBAR_XN_Pos));          // Execute never - Off

    // Region 0 Limit register
    MPU->RLAR = ((0x006DFFFF & MPU_RLAR_LIMIT_Msk) |  // Size      - 1MB
                 (0x0 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 0
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Region 1 (Peripherals)
    // Start address = 0x40000000
    // Permission = Full access
    // Size = 16 kbytes
    MPU->RNR = 1;

    // Region 1 Base address
    MPU->RBAR = ((0x00500000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Shareability  - Inner
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b0 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 1 Limit register
    MPU->RLAR = ((0x0051FFFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x1 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 1
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Region 2 (heap RAM)
    // Start address = 0x20000000
    // Permission = Full access
    // Size = 4k bytes
    MPU->RNR = 2;

    // Region 2 Base address
    MPU->RBAR = ((0x206E0000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Shareability  - Inner
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 2 Limit register
    MPU->RLAR = ((0x206FFFFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x2 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 2
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Region 3 (Stack RAM)
    // Start address = 0x200C0000
    // Permission = Full access
    // Size = 256k bytes
    MPU->RNR = 3;

    // Region 3 Base address
    MPU->RBAR = ((0x20540000 & MPU_RBAR_ADDR_Msk) |
                 (0b00 << MPU_RBAR_SH_Pos)        |  // Shareability  - Inner
                 (0b01 << MPU_RBAR_AP_Pos)        |  // Access Perm   - Read Write
                 (0b1 << MPU_RBAR_XN_Pos));          // Execute never - On

    // Region 3 Limit register
    MPU->RLAR = ((0x2055FFFF & MPU_RLAR_LIMIT_Msk) |  // Size
                 (0x3 << MPU_RLAR_AttrIndx_Pos)    |  // AttrIndex - 3
                 (0b1 << MPU_RLAR_EN_Pos));           // Enable    - On

    // Enable the MPU
    MPU->CTRL = 0x1;

    ////////////////////////////////////////////////////////////////////////
    // Setup the SAU if present
    ////////////////////////////////////////////////////////////////////////
#if ((EXPECTED_SAU == 4) || (EXPECTED_SAU == 8))
    TRACE(0, "SAU");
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
    SAU->RLAR = ((0x004DFFFF & SAU_RLAR_LADDR_Msk) |  // Size      - 1MB
                 (0x1 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
                 (0b1 << SAU_RLAR_ENABLE_Pos));       // Enable    - On

    // Region 1 (Peripherals)
    // Start address = 0x40000000
    // Permission = Full access
    // Size = 16 kbytes
    SAU->RNR = 1;

    // Region 1 Base address
    SAU->RBAR = (0x40000000 & SAU_RBAR_BADDR_Msk);

    // Region 1 Limit register
    SAU->RLAR = ((0x40020FFF & SAU_RLAR_LADDR_Msk) |  // Size      - 1MB
                 (0x1 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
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
                 (0x1 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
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
                 (0x1 << SAU_RLAR_NSC_Pos)         |  // Non-Secure Callable - Off
                 (0b1 << SAU_RLAR_ENABLE_Pos));       // Enable    - On

    // Enable the SAU
    SAU->CTRL = 0x1;
#endif
    __DSB();
    __ISB();
#endif

    ////////////////////////////////////////////////////////////////////////////
    // If present enable the MTB
    ////////////////////////////////////////////////////////////////////////////
#if (EXPECTED_MTB && EXPECTED_DBGLVL)
    TRACE(0, "MTB");
    // Set GPIO signals MTBOPERATE to tell the PMU to maintain power to the MTB
    //GPIO1->DATA[GPIO_MTBOPERATE].BYTE[POWER_BYTE] = GPIO_MTBOPERATE;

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
#endif

    ////////////////////////////////////////////////////////////////////////////
    // If present enable the DWT watchpoint and breakpoints
    ////////////////////////////////////////////////////////////////////////////
#if (EXPECTED_DBGLVL)
    //TRACE(0,"DWT");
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
#if (EXPECTED_DBGLVL != 2)
    pointer = &watch_data0;
    DWT->COMP2 = (uint32_t)pointer;
    DWT->FUNCTION2 = 0x40000814;  // ID=DataAddr and value, DATAVSIZE=Word, ACTION=DBG Event, MATCH=DataAddr
    pointer = &watch_data1;
    DWT->COMP3 = (uint32_t)pointer;
    DWT->FUNCTION3 = 0x40000814;  // ID=DataAddr and value, DATAVSIZE=Word, ACTION=DBG Event, MATCH=DataAddr
#endif

    // Breakpoints - Note these are not triggered
    FPB->CTRL  = 0x00000003; // KEY, ENABLE
    FPB->COMP0 = ((((uint32_t) &BreakCode0)) & 0x3FFFFFFC) | 0x00000001;
    FPB->COMP1 = ((((uint32_t) &BreakCode1)) & 0x3FFFFFFC) | 0x00000001;
    FPB->COMP2 = ((((uint32_t) &BreakCode2)) & 0x3FFFFFFC) | 0x00000001;
    FPB->COMP3 = ((((uint32_t) &BreakCode3)) & 0x3FFFFFFC) | 0x00000001;
#if (EXPECTED_DBGLVL != 2)
    FPB->COMP4 = ((((uint32_t) &BreakCode4)) & 0x3FFFFFFC) | 0x00000001;
    FPB->COMP5 = ((((uint32_t) &BreakCode5)) & 0x3FFFFFFC) | 0x00000001;
    FPB->COMP6 = ((((uint32_t) &BreakCode6)) & 0x3FFFFFFC) | 0x00000001;
    FPB->COMP7 = ((((uint32_t) &BreakCode7)) & 0x3FFFFFFC) | 0x00000001;
#endif
#endif

    uint32_t lock;
    lock = int_lock();
    value = max_power();
    int_unlock(lock);
    if (value - 0x00000018) {
        return 1;//TEST_FAIL;
    } else {
        return 0;//TEST_PASS;
    }
}

#define BUF_SIZE    (16384)
static uint8_t buf1[BUF_SIZE];
static uint8_t buf2[BUF_SIZE];
static uint8_t buf3[BUF_SIZE];
static uint8_t buf4[BUF_SIZE];
static void rand_generator(uint8_t *dest, uint32_t size)
{
    while (size--) {
        *dest++ = (uint8_t)rand();
    }
}

//Ascending order
static int compare_asc(const void *a, const void *b)
{
    return *(uint8_t *)a - *(uint8_t *)b;
}

//Descending order
static int compare_des(const void *a, const void *b)
{
    return *(uint8_t *)b - *(uint8_t *)a;
}

void max_power_test(void)
{
    uint8_t ret;
    uint32_t i;
    uint8_t mem_error;
    uint32_t freq;
    uint32_t total_cnt = 0;
    uint32_t pass_cnt = 0;
    uint32_t fail_cnt = 0;

    TRACE_IMM(0, "  ");
    TRACE_IMM(0, "------Star - Integer Max Power Test started------");
#ifdef CHIP_SUBSYS_SENS
    TRACE_IMM(0, "***Note: some chip vcore_v < 0.85v(some chips only need 0.8v), so senshub can not work normally***");
    TRACE_IMM(0, "  ");
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
    (*(volatile uint32_t *)(RESULT_ADDR_SENS)) = 0;
#else
    hal_iomux_set_clock_out();
    hal_cmu_clock_out_enable(HAL_CMU_CLOCK_OUT_SENS_SYS);
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
    TRACE_IMM(0, "  ");
    (*(volatile uint32_t *)(RESULT_ADDR_MCU)) = 0;
#endif

    srand(hal_sys_timer_get());
    while (1) {
        total_cnt++;

        //max power test
        ret = star_max_power();
        freq = hal_sys_timer_calc_cpu_freq(5, 0) / 1000000;

        rand_generator(buf1, BUF_SIZE);
        memcpy(buf2, buf1, BUF_SIZE);
        memcpy(buf3, buf2, BUF_SIZE);
        memcpy(buf4, buf3, BUF_SIZE);

        mem_error = 0;
        for (i = 0; i < BUF_SIZE; i++) {
            if (buf1[i] != buf2[i] || buf1[i] != buf3[i] || buf3[i] != buf4[i]) {
                mem_error = 1;
                break;
            }
        }
        if (!mem_error) {
            if (memcmp(buf1, buf2, BUF_SIZE) == 0) {
                if (memcmp(buf3, buf4, BUF_SIZE) == 0) {
                    if (memcmp(buf1, buf3, BUF_SIZE) != 0) {
                        mem_error = 1;
                        TRACE_IMM(5, "***line:%d, 0x%X 0x%X 0x%X 0x%X", __LINE__, buf1[0], buf2[0], buf3[0], buf4[0]);
                    }
                } else {
                    mem_error = 1;
                    TRACE_IMM(5, "***line:%d, 0x%X 0x%X 0x%X 0x%X", __LINE__, buf1[0], buf2[0], buf3[0], buf4[0]);
                }
            } else {
                mem_error = 1;
                TRACE_IMM(5, "***line:%d, 0x%X 0x%X 0x%X 0x%X", __LINE__, buf1[0], buf2[0], buf3[0], buf4[0]);
            }
        }
        if (!mem_error) {
            qsort(buf1, BUF_SIZE, sizeof(uint8_t), compare_asc);
            qsort(buf2, BUF_SIZE, sizeof(uint8_t), compare_asc);
            qsort(buf3, BUF_SIZE, sizeof(uint8_t), compare_asc);
            qsort(buf4, BUF_SIZE, sizeof(uint8_t), compare_asc);
            qsort(buf1, BUF_SIZE, sizeof(uint8_t), compare_des);
            qsort(buf2, BUF_SIZE, sizeof(uint8_t), compare_des);
            qsort(buf3, BUF_SIZE, sizeof(uint8_t), compare_des);
            qsort(buf4, BUF_SIZE, sizeof(uint8_t), compare_des);

            for (i = 0; i < BUF_SIZE; i++) {
                if (buf1[i] - buf2[i] != buf3[i] - buf4[i]) {
                    mem_error = 1;
                    TRACE_IMM(6, "***line:%d, i=%d, 0x%X 0x%X 0x%X 0x%X", __LINE__, i, buf1[i], buf2[i], buf3[i], buf4[i]);
                    break;
                }
            }
        }

        if (!mem_error) {
            for (i = 0; i < BUF_SIZE; i++) {
                if (buf1[i] * buf2[i] != buf3[i] * buf4[i]) {
                    mem_error = 1;
                    TRACE_IMM(6, "***line:%d, i=%d, 0x%X 0x%X 0x%X 0x%X", __LINE__, i, buf1[i], buf2[i], buf3[i], buf4[i]);
                    break;
                }
            }
        }

        if (!mem_error) {
            for (i = 0; i < BUF_SIZE; i++) {
                if ((!buf2[i]) || (!buf4[i])) {
                    continue;
                } else if ((uint8_t)(buf1[i] / buf2[i]) != (uint8_t)(buf3[i] / buf4[i])) {
                    mem_error = 1;
                    TRACE_IMM(6, "***line:%d, i=%d, 0x%X 0x%X 0x%X 0x%X", __LINE__, i, buf1[i], buf2[i], buf3[i], buf4[i]);
                    break;
                }
            }
        }

        if (ret || mem_error) {
            fail_cnt++;
#ifdef CHIP_SUBSYS_SENS
            (*(volatile uint32_t *)(RESULT_ADDR_SENS)) = RESULT_FAIL_CODE;
#else
            (*(volatile uint32_t *)(RESULT_ADDR_MCU)) = RESULT_FAIL_CODE;
#endif
        } else {
            pass_cnt++;
            if (pass_cnt % 200 == 0) {
#ifdef CHIP_SUBSYS_SENS
                (*(volatile uint32_t *)(RESULT_ADDR_SENS)) = RESULT_PASS_CODE;
#else
                (*(volatile uint32_t *)(RESULT_ADDR_MCU)) = RESULT_PASS_CODE;
#endif
            }
        }
        TRACE_IMM(5, "%s, cpu freq: %uM, pass_cnt: %d, fail_cnt: %d, total_cnt: %d",
                  ret ? "***Test FAIL" : "---Test PASS", freq, pass_cnt, fail_cnt, total_cnt);

        memset(buf1, 0x55, BUF_SIZE);
        memset(buf2, 0xAA, BUF_SIZE);
        memset(buf3, 0xFF, BUF_SIZE);
        memset(buf4, 0x00, BUF_SIZE);
        hal_sys_timer_delay(MS_TO_TICKS(10));

#if SINGLE_TEST_MODE
        break;
#endif
    }
}

#endif

