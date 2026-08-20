/********************************************************************************
 *   @file   voltage_step_lauch.c
 *   @brief  Voltage step launch function implementation.
 *   @author Risto Anttila
 ********************************************************************************
 * Copyright 2019(c) Minima Processor Inc.
 *
 * All rights reserved.
 *
 *
 *******************************************************************************/
#include <stdint.h>
#include "voltage_step_launch.h"
#ifdef VSL_USED
#pragma GCC push_options
#pragma GCC optimize ("O1")

#ifndef __ASM
    #define __ASM __asm
#endif

uint32_t VoltageStepLaunchNmbr = 0;

float gVSLdata[] = { 0, 1, -1, 1.0000001, 0.9999999, 0.999999999, 0.000000001, };
uint32_t gVSLdataF[] = { 0x8120a55a, 0x4a7fffff, 0xbd4afb0c, 1, 0x431517e4,
                         0x55aaa5a5, 0x557fffff, 0xd5800000, 0x426a55aa, 0x4a7fffff, 0xd5800000
                       };
uint32_t gVSLdataUI[] = { 0xc71c71c6, 0xe38e38e3, 0xa5a5a5a5, 0xffffffff,  0x3, 0x54, 0x81, 0xc2, 0x1c, 0x190, 0xe, 0xb, 0xc8};

void VoltageStepLaunch(void)
{
    (void) gVSLdata;
    (void) gVSLdataF;
    (void) gVSLdataUI;
    __ASM volatile(
                    "PUSH {r4-r12}\n\t"
                    "VPUSH.32 {s0-s15}\n\t"
                    "LDR  R2, =VoltageStepLaunchNmbr\n\t"
                    "LDR  R3, [R2]\n\t"
                    "ADD  R3, R3, #1\n\t"
                    "STR  R3, [R2]\n\t"
                    "ldr r2, =gVSLdataF\n\t"
                    "ldr r3, =gVSLdata\n\t"
                    "VLDR.F32 s1,[r2,#4]\n\t"
                    "VLDR.F32 s2,[r2,#8]\n\t"
                    "VLDR.F32 s4,[r2,#16]\n\t"
                    "VLDR.F32 s6,[r2,#24]\n\t"
                    "VLDR.F32 s7,[r2,#28]\n\t"
                    "VLDR.F32 s8,[r2,#32]\n\t"
                    "VLDR.F32 s13,[r3,#0]\n\t" // 0
                    "VSUB.F32 s2, s4, s8\n\t"
                    "VFNMS.F32 s8, s2, s2\n\t"
                    "VSQRT.F32 s7, s6\n\t"
                    "VLDR.F32 s10,[r3,#0]\n\t"
                    "VLDR.F32 s3,[r3,#20]\n\t"  // 999999
                    "VLDR.F32 s4,[r3,#24]\n\t"  // 0.000001
                    "VFNMA.F32 s13, s3, s4\n\t"
                    "VCMP.F32 s9, s10\n\t"
                    "VFNMS.F32 s12, s4, s3\n\t"
                    "VFMS.F32 s12, s3, s4\n\t"
                    // Initialise the registers to 0x55555555
                    "ldr  r6, =gVSLdataUI\n\t"
                    "LDR  r11,[r6,#0]\n\t"
                    "LDR  r7,[r6,#4]\n\t"
                    "LDR  r10,[r6,#16]\n\t"
                    "LDR  r5,[r6,#20]\n\t"
                    "UDIV r9,r5,r10\n\t"
                    "LDR  r1,[r6,#24]\n\t"
                    "UDIV r8,r1,r10\n\t"
                    "LDR  r3,[r6,#28]\n\t"
                    "UDIV r0,r3,r10\n\t"
                    "MOV  r8,r0\n\t"
                    "LDR  r8,[r6,#40]\n\t"      //9
                    "LDR  r10,[r6,#48]\n\t"     //11
                    "UDIV r0,r10,r8\n\t"
                    "MOV  r1,r0\n\t"
                    "MOV  r10,#0x55\n\t"
                    "LSL  r9,r10, #8\n\t"
                    "ORR  r10,r9\n\t"
                    "LSL  r9,r10, #16\n\t"
                    "ORR  r10,r9\n\t"       // r10 equals 0x55555555
                    "LSL  r9,r10, #1\n\t"   // r9 equals 0xAAAAAAAA
                    "MOV  r5,r14\n\t"       // store r14 value to r5
                    "MOV  r3,r11\n\t"
                    "MOV  r4,r7\n\t"
                    "SMLAL r4,r3,r10,r10\n\t"
                    "SMLAL r4,r3,r9,r9\n\t"
                    "MOV  r8,r4\n\t"
                    "MOV  r2,r3\n\t"
                    "MOV  r1,r11\n\t"
                    "MOV  r0,r7\n\t"
                    "SMLAL r0,r1,r10,r10\n\t"
                    "SMLAL r0,r1,r9,r9\n\t"
                    "MOV  r8,r0\n\t"
                    "MOV  r2,r1\n\t"
                    "MOV  r0,r10\n\t"
                    "MOV  r1,r9\n\t"
                    "MOV  r3,r11\n\t"
                    "MOV  r4,r7\n\t"
                    "MOV  r2,r3\n\t"
                    "MOV  r10,r4\n\t"
                    "SMLAL r10,r2,r0,r0\n\t"
                    "SMLAL r10,r2,r1,r1\n\t"
                    "MOV  r6,r2\n\t"
                    "MOV  r8,r10\n\t"
                    "MOV  r11,r0\n\t"
                    "MOV  r9,r1\n\t"
                    "MOV  r8,r3\n\t"
                    "MOV  r7,r4\n\t"
                    "SMLAL r7,r8,r11,r11\n\t"
                    "SMLAL r7,r8,r9,r9\n\t"
                    "MOV  r6,r8\n\t"
                    "MOV  r10,r7\n\t"
                    "MOV  r7,r5\n\t"  // store r14 value to r7
                    "MOV  r14,r3\n\t"
                    "MOV  r5,r4\n\t"
                    "SMLAL r5,r14,r0,r0\n\t"
                    "SMLAL r5,r14,r1,r1\n\t"
                    "MOV  r6,r14\n\t"
                    "MOV  r2,r5\n\t"
                    "MOV  r9,r3\n\t"
                    "MOV  r11,r4\n\t"
                    "SMLAL r11,r9,r0,r0\n\t"
                    "SMLAL r11,r9,r1,r1\n\t"
                    "MOV  r6,r11\n\t"
                    "MOV  r8,r9\n\t"
                    "MOV  r9,r4\n\t"
                    "MOV  r12,r3\n\t"
                    "SMLAL r9,r12,r0,r0\n\t"
                    "SMLAL r9,r12,r1,r1\n\t"
                    "MOV  r5,r12\n\t"
                    "MOV  r6,r9\n\t"
                    "MOV  r12,r4\n\t"
                    "MOV  r6,r3\n\t"
                    "SMLAL r12,r6,r0,r0\n\t"
                    "SMLAL r12,r6,r1,r1\n\t"
                    "MOV  r5,r12\n\t"
                    "MOV  r14,r6\n\t"
                    "MOV  r2,r3\n\t"
                    "MOV  r5,r4\n\t"
                    "SXTAH r11,r2,r5,  ROR#24 \n\t"
                    "SMLALDX r2,r5,r0,r1\n\t"
                    "UXTAB r8,r0,r1, ROR#16\n\t"
                    "SXTAH r9,r2,r0,  ROR#8 \n\t"
                    "MOV  r2,#0x1\n\t"
                    "UDIV r0,r2\n\t"
                    "VMOV  r1,s7\n\t"
                    "SMUAD r0,r1,r4\n\t"
                    "MOV  r14,r7\n\t" // return r14 value from r5
                    "VPOP.32 {s0-s15}\n\t"
                    "POP {r4-r12}\n\t"
    );
}
#pragma GCC pop_options

#endif
