/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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

/*
=========================================================================
    Core Sleep Power Down and Wakeup Power Up Helper Functions
=========================================================================
*/

#include <xtensa/coreasm.h>
#include <xtensa/config/system.h>
#include <xtensa/config/specreg.h>

#include "xtos-internal.h"

#ifdef CORE_SLEEP_POWER_DOWN

.extern hal_psc_core_auto_power_down
/*
 *  Sleep stack frame:
 */
STRUCT_BEGIN
STRUCT_FIELD (long,4,HESF_,SAR)
STRUCT_FIELD (long,4,HESF_,WINDOWSTART)
STRUCT_FIELD (long,4,HESF_,WINDOWBASE)
STRUCT_FIELD (long,4,HESF_,EPC1)
STRUCT_FIELD (long,4,HESF_,EXCCAUSE)
STRUCT_FIELD (long,4,HESF_,EXCVADDR)
STRUCT_FIELD (long,4,HESF_,EXCSAVE1)
STRUCT_FIELD (long,4,HESF_,VPRI)	/* (XEA1 only) */
#if XCHAL_HAVE_MAC16
STRUCT_FIELD (long,4,HESF_,ACCLO)
STRUCT_FIELD (long,4,HESF_,ACCHI)
STRUCT_AFIELD(long,4,HESF_,MR, 4)
#endif
#if XCHAL_HAVE_LOOPS
STRUCT_FIELD (long,4,HESF_,LCOUNT)
STRUCT_FIELD (long,4,HESF_,LBEG)
STRUCT_FIELD (long,4,HESF_,LEND)
#endif
//extra specific regs
STRUCT_FIELD (long,4,HESF_,BR)
#if XCHAL_HAVE_ABSOLUTE_LITERALS && XSHAL_USE_ABSOLUTE_LITERALS
STRUCT_FIELD (long,4,HESF_,LITBASE)
#endif
#if XCHAL_HAVE_S32C1I
STRUCT_FIELD (long,4,HESF_,SCOMPARE1)
#endif
STRUCT_FIELD (long,4,HESF_,PREFCTL)
#if XCHAL_ITLB_ARF_WAYS > 0 || XCHAL_DTLB_ARF_WAYS > 0
STRUCT_FIELD (long,4,HESF_,PTEVADDR)
STRUCT_FIELD (long,4,HESF_,ITLBCFG)
STRUCT_FIELD (long,4,HESF_,DTLBCFG)
#endif
#if XCHAL_HAVE_PTP_MMU
STRUCT_FIELD (long,4,HESF_,RASID)
#endif
STRUCT_FIELD (long,4,HESF_,IBREAKENABLE)
STRUCT_FIELD (long,4,HESF_,MEMCTL)
#if XCHAL_HAVE_CACHEATT
STRUCT_FIELD (long,4,HESF_,CACHEATTR)
#endif
STRUCT_FIELD (long,4,HESF_,CACHEADRDIS)
#if XCHAL_HAVE_ATOMCTL
STRUCT_FIELD (long,4,HESF_,ATOMCTL)
#endif
STRUCT_FIELD (long,4,HESF_,DDR)
#if XCHAL_HAVE_MEM_ECC_PARITY
STRUCT_FIELD (long,4,HESF_,MECR)
#endif

STRUCT_FIELD (long,4,HESF_,IBREAKA_0)
STRUCT_FIELD (long,4,HESF_,IBREAKA_1)
STRUCT_FIELD (long,4,HESF_,DBREAKA_0)
STRUCT_FIELD (long,4,HESF_,DBREAKA_1)
STRUCT_FIELD (long,4,HESF_,DBREAKC_0)
STRUCT_FIELD (long,4,HESF_,DBREAKC_1)

STRUCT_FIELD (long,4,HESF_,CONFIGID0)

STRUCT_AFIELD(long,4,HESF_,EPC_2, 6)
STRUCT_FIELD (long,4,HESF_,DEPC)
STRUCT_AFIELD(long,4,HESF_,EPS_2, 6)
STRUCT_FIELD (long,4,HESF_,CONFIGID1)
STRUCT_AFIELD(long,4,HESF_,EXCSAVE_2, 5)

STRUCT_FIELD (long,4,HESF_,CPENABLE)
STRUCT_FIELD (long,4,HESF_,INTERRUPT)
STRUCT_FIELD (long,4,HESF_,INTCLEAR)
STRUCT_FIELD (long,4,HESF_,INTENABLE)
STRUCT_FIELD (long,4,HESF_,PS)
STRUCT_FIELD (long,4,HESF_,VECBASE)
STRUCT_FIELD (long,4,HESF_,DEBUGCAUSE)
STRUCT_FIELD (long,4,HESF_,CCOUNT)
STRUCT_FIELD (long,4,HESF_,ICOUNT)
STRUCT_FIELD (long,4,HESF_,ICOUNTLEVEL)
STRUCT_FIELD (long,4,HESF_,RESERVED)

STRUCT_AFIELD(long,4,HESF_,CCOMPARE, 3)
STRUCT_AFIELD(long,4,HESF_,MISC_REG, 4)
STRUCT_AFIELD(long,4,HESF_,AREG, 64)	/* address registers ar0..ar63 */
STRUCT_END(SleepFrame)

#define HESF_AR(n)			HESF_AREG+((n)*4)

#define HESF_TOTALSIZE		SleepFrameSize+32	/* 32 bytes for interrupted code's save areas under SP */

#define SLEEP_STACK_SIZE	512

	//  Allocate save area and stack:
	//  (must use .bss, not .comm, because the subsequent .set does not work otherwise)
#if defined(SRAM_BUILD)
	.section .sram.bss.core_sleep_stack, "aw"
#else
	.section .dtcm.bss.core_sleep_stack, "aw"
#endif
	.align	16
core_sleep_stack:	.space	SLEEP_STACK_SIZE + HESF_TOTALSIZE

#if defined(SRAM_BUILD)
	.section .sram.text.hal_sleep_core_power_down, "ax", %progbits
#else
	.section .text.hal_sleep_core_power_down, "ax", %progbits
#endif
	.text
	.align    4
	.globl    hal_sleep_core_power_down
	.type    hal_sleep_core_power_down, %function
hal_sleep_core_power_down:
	entry	a1, 48
	//Store a0-a3 window stack
	addi	a1, a1, -16
	s32i	a0, a1, 0
	addi	a1, a1, 8
	s32i	a2, a1, 0
	addi	a1, a1, 4
	s32i	a3, a1, 0
	addi	a1, a1, 4
	mov		a2, a1
	addi	a2, a2, -12
	s32i	a1, a2, 0

	// get ptr to save area
	movi	a2,  core_sleep_stack + SLEEP_STACK_SIZE

	// interlock

	//  Save a few registers so we can do some work:
	s32i	a0,  a2, HESF_AR(0)
	s32i	a1,  a2, HESF_AR(1)
	s32i	a3,  a2, HESF_AR(3)
	s32i	a4,  a2, HESF_AR(4)
	addi	a1,  a1, -8
	l32i	a0,  a1, 0
	s32i	a0,  a2, HESF_AR(2)

	//  Save/restore all exception state
	//  (IMPORTANT:  this code assumes no general exceptions occur
	//   during the execution of this dispatcher until this state
	//   is completely saved and from the point it is restored.)
	//

	rsr.epc1	a3
	rsr.exccause	a4
	s32i	a3, a2, HESF_EPC1
	s32i	a4, a2, HESF_EXCCAUSE
#if !XCHAL_HAVE_XEA1
	rsr.excvaddr	a3
	s32i	a3, a2, HESF_EXCVADDR
#endif
	rsr.excsave1	a4
	s32i	a4, a2, HESF_EXCSAVE1
	rsr.excsave2	a4
	s32i	a4, a2, HESF_EXCSAVE_2 + 0
	rsr.excsave3	a4
	s32i	a4, a2, HESF_EXCSAVE_2 + 4
	rsr.excsave4	a4
	s32i	a4, a2, HESF_EXCSAVE_2 + 8
	rsr.excsave5	a4
	s32i	a4, a2, HESF_EXCSAVE_2 + 12
#if XCHAL_NUM_INTLEVELS >= 6
	rsr.excsave6	a4
	s32i	a4, a2, HESF_EXCSAVE_2 + 16
#endif
#if XCHAL_HAVE_ABSOLUTE_LITERALS && XSHAL_USE_ABSOLUTE_LITERALS
	rsr.litbase	a4
	s32i	a4, a2, HESF_LITBASE
#endif
#if XCHAL_HAVE_S32C1I
	rsr.scompare1	a4
	s32i	a4, a2, HESF_SCOMPARE1
#endif
	rsr.prefctl	a4
	s32i	a4, a2, HESF_PREFCTL
#if XCHAL_ITLB_ARF_WAYS > 0 || XCHAL_DTLB_ARF_WAYS > 0
	rsr.ptevaddr	a4
	s32i	a4, a2, HESF_PTEVADDR
	rsr.itlbcfg	a4
	s32i	a4, a2, HESF_ITLBCFG
	rsr.dtlbcfg	a4
	s32i	a4, a2, HESF_DTLBCFG
#endif
#if XCHAL_HAVE_PTP_MMU
	rsr.rasid	a4
	s32i	a4, a2, HESF_RASID
#endif
	rsr.ibreakenable	a4
	s32i	a4, a2, HESF_IBREAKENABLE
	rsr.memctl	a4
	s32i	a4, a2, HESF_MEMCTL
#if XCHAL_HAVE_CACHEATT
	rsr.cacheattr	a4
	s32i	a4, a2, HESF_CACHEATTR
#endif
	rsr.cacheadrdis	a4
	s32i	a4, a2, HESF_CACHEADRDIS
#if XCHAL_HAVE_ATOMCTL
	rsr.atomctl	a4
	s32i	a4, a2, HESF_ATOMCTL
#endif
	rsr.ddr	a4
	s32i	a4, a2, HESF_DDR
#if XCHAL_HAVE_MEM_ECC_PARITY
	rsr.mecr	a4
	s32i	a4, a2, HESF_MECR
#endif
	rsr.ibreaka0	a4
	s32i	a4, a2, HESF_IBREAKA_0
	rsr.ibreaka1	a4
	s32i	a4, a2, HESF_IBREAKA_1
	rsr.dbreaka0	a4
	s32i	a4, a2, HESF_DBREAKA_0
	rsr.dbreaka1	a4
	s32i	a4, a2, HESF_DBREAKA_1
	rsr.dbreakc0	a4
	s32i	a4, a2, HESF_DBREAKC_0
	rsr.dbreakc1	a4
	s32i	a4, a2, HESF_DBREAKC_1
	rsr.configid0	a4
	s32i	a4, a2, HESF_CONFIGID0

	//EPC 2-6
	rsr.epc2	a4
	s32i	a4, a2, HESF_EPC_2 + 0
	rsr.epc3	a4
	s32i	a4, a2, HESF_EPC_2 + 4
	rsr.epc4	a4
	s32i	a4, a2, HESF_EPC_2 + 8
	rsr.epc5	a4
	s32i	a4, a2, HESF_EPC_2 + 12
#if XCHAL_NUM_INTLEVELS >= 6
	rsr.epc6	a4
	s32i	a4, a2, HESF_EPC_2 + 16
#endif
	rsr.depc	a4
	s32i	a4, a2, HESF_DEPC
	//EPS 2-6
	rsr.eps2	a4
	s32i	a4, a2, HESF_EPS_2 + 0
	rsr.eps3	a4
	s32i	a4, a2, HESF_EPS_2 + 4
	rsr.eps4	a4
	s32i	a4, a2, HESF_EPS_2 + 8
	rsr.eps5	a4
	s32i	a4, a2, HESF_EPS_2 + 12
#if XCHAL_NUM_INTLEVELS >= 6
	rsr.eps6	a4
	s32i	a4, a2, HESF_EPS_2 + 16
#endif
	rsr.configid1	a4
	s32i	a4, a2, HESF_CONFIGID1
	// EXCSAVE 2-6
	rsr.excsave2	a4
	s32i	a4, a2, HESF_EXCSAVE_2 + 0
	rsr.excsave3	a4
	s32i	a4, a2, HESF_EXCSAVE_2 + 4
	rsr.excsave4	a4
	s32i	a4, a2, HESF_EXCSAVE_2 + 8
	rsr.excsave5	a4
	s32i	a4, a2, HESF_EXCSAVE_2 + 12
#if XCHAL_NUM_INTLEVELS >= 6
	rsr.excsave6	a4
	s32i	a4, a2, HESF_EXCSAVE_2 + 16
#endif
	rsr.cpenable	a4
	s32i	a4, a2, HESF_CPENABLE
	rsr.interrupt	a4
	s32i	a4, a2, HESF_INTERRUPT

	rsr.intenable	a4
	s32i	a4, a2, HESF_INTENABLE
	rsr.ps	a4
	s32i	a4, a2, HESF_PS
	rsr.vecbase	a4
	s32i	a4, a2, HESF_VECBASE
	rsr.debugcause	a4
	s32i	a4, a2, HESF_DEBUGCAUSE

	rsr.ccount	a4
	s32i	a4, a2, HESF_CCOUNT
	rsr.icount	a4
	s32i	a4, a2, HESF_ICOUNT

	rsr.icountlevel	a4
	s32i	a4, a2, HESF_ICOUNTLEVEL

	rsr.ccompare0	a4
	s32i	a4, a2, HESF_CCOMPARE + 0
	rsr.ccompare1	a4
	s32i	a4, a2, HESF_CCOMPARE + 4
	rsr.ccompare2	a4
	s32i	a4, a2, HESF_CCOMPARE + 8

	rsr.misc0	a4
	s32i	a4, a2, HESF_MISC_REG + 0
	rsr.misc1	a4
	s32i	a4, a2, HESF_MISC_REG + 4
	rsr.misc2	a4
	s32i	a4, a2, HESF_MISC_REG + 8
	rsr.misc3	a4
	s32i	a4, a2, HESF_MISC_REG + 12

	// WOE=0, CALLINC=0, UM=1, INTLEVEL=N, EXCM=1, RING=0
	// update PS to disable window exceptions, etc as per above
	movi	a3, 0x00030 + PS_INTLEVEL(XCHAL_EXCM_LEVEL)
	wsr.ps	a3
	rsync

#ifdef __XTENSA_WINDOWED_ABI__
	//  Save remainder of entire address register file (!):
	movi	a0, XCHAL_NUM_AREGS - 8		// how many saved so far(64)
#endif

	s32i	a5,  a2, HESF_AR(5)
	s32i	a6,  a2, HESF_AR(6)
	s32i	a7,  a2, HESF_AR(7)

1:
	s32i	a8,  a2, HESF_AR(8)
	s32i	a9,  a2, HESF_AR(9)
	s32i	a10, a2, HESF_AR(10)
	s32i	a11, a2, HESF_AR(11)
	s32i	a12, a2, HESF_AR(12)
	s32i	a13, a2, HESF_AR(13)
	s32i	a14, a2, HESF_AR(14)
	s32i	a15, a2, HESF_AR(15)

#ifdef __XTENSA_WINDOWED_ABI__
	addi	a8, a0, -8
	addi	a10, a2, 8*4
	rotw	2
	bnez	a0, 1b			// loop until done

	rotw	2
	// back to original a2 ...

	//  Save a few other registers required for C:
	rsr.windowstart	a3
	rsr.windowbase	a4
	s32i	a3, a2, HESF_WINDOWSTART
	s32i	a4, a2, HESF_WINDOWBASE

	//  Setup window registers for first caller:
	movi	a3, 1
	movi	a4, 0
	wsr.windowstart	a3
	wsr.windowbase	a4
	rsync

	//  Note:  register window has rotated, ie. a0..a15 clobbered.

#endif /* __XTENSA_WINDOWED_ABI__ */
	// get ptr to save area (is also initial stack ptr)
	movi	a1, core_sleep_stack + SLEEP_STACK_SIZE
	movi	a0, 0		// mark start of call frames in stack

	//  Critical state saved, a bit more to do to allow window exceptions...

	//  We now have a C-coherent stack and window state.
	//  Still have to fix PS while making sure interrupts stay disabled
	//  at the appropriate level (ie. level 2 and below are disabled in this case).

#if XCHAL_HAVE_XEA1

#else
	//  Load PS for C code, clear EXCM (NOTE: this step is different for XEA1):
	movi	a2, PS_WOECALL4_ABI + PS_UM + XCHAL_NMILEVEL	// UM=1, INTLEVEL=N, EXCM=0, RING=0
#endif
	wsr.ps	a2				// update PS to enable window exceptions, etc as per above
	rsync

	//  Save other state that might get clobbered by C code:

	rsr.sar	a14
	s32i	a14, a1, HESF_SAR
#if XCHAL_HAVE_LOOPS
	rsr.lcount	a14
	s32i		a14, a1, HESF_LCOUNT
	rsr.lbeg	a14
	s32i		a14, a1, HESF_LBEG
	rsr.lend	a14
	s32i		a14, a1, HESF_LEND
#endif
#if XCHAL_HAVE_MAC16
	rsr.acclo	a14
	s32i		a14, a1, HESF_ACCLO
	rsr.acchi	a14
	s32i		a14, a1, HESF_ACCHI
#if XTOS_SAVE_ALL_MAC16
	rsr.m0		a14
	s32i		a14, a1, HESF_MR + 0
	rsr.m1		a14
	s32i		a14, a1, HESF_MR + 4
	rsr.m2		a14
	s32i		a14, a1, HESF_MR + 8
	rsr.m3		a14
	s32i		a14, a1, HESF_MR + 12
#endif
#endif

	rsr.ps	a5

	call4	hal_psc_core_auto_power_down

2:
	j 2b

	.size    hal_sleep_core_power_down, . - hal_sleep_core_power_down

//
//
//

	.section .WakeupVector.text, "ax", %progbits
	.align  4
	.globl  _WakeupVector
	.type   _WakeupVector, %function
	_WakeupVector:

	movi    a2, hal_sleep_core_power_up
	jx      a2

	.align	4
	.literal_position	// tells the assembler/linker to place literals here

	.size   _WakeupVector, . - _WakeupVector

#if defined(SRAM_BUILD)
	.section .sram.text.hal_sleep_core_power_up, "ax", %progbits
#else
	.section .text.hal_sleep_core_power_up, "ax", %progbits
#endif

	.align    4
	.globl    hal_sleep_core_power_up
	.type     hal_sleep_core_power_up, %function
hal_sleep_core_power_up:

	//  Restore everything, and return.
#if XCHAL_HAVE_EXCLUSIVE
	// Clear exclusive monitors.
	clrex
#endif

	movi a1, core_sleep_stack + SLEEP_STACK_SIZE

	//  Three temp registers are required for this code to be optimal (no interlocks) in
	//  T2xxx microarchitectures with 7-stage pipe; otherwise only two
	//  registers would be needed.
	//
#if XCHAL_HAVE_LOOPS
	l32i	a13, a1, HESF_LCOUNT
	l32i	a14, a1, HESF_LBEG
	l32i	a15, a1, HESF_LEND
	wsr.lcount	a13
	wsr.lbeg	a14
	wsr.lend	a15
#endif

#if XCHAL_HAVE_MAC16
	l32i	a13, a1, HESF_ACCLO
	l32i	a14, a1, HESF_ACCHI
	wsr.acclo	a13
	wsr.acchi	a14
#if XTOS_SAVE_ALL_MAC16
	l32i	a13, a1, HESF_MR + 0
	l32i	a14, a1, HESF_MR + 4
	wsr.m0	a13
	wsr.m1	a14
	l32i	a13, a1, HESF_MR + 8
	l32i	a14, a1, HESF_MR + 12
	wsr.m2	a13
	wsr.m3	a14
#endif
#endif
	l32i	a15, a1, HESF_SAR
	wsr.sar	a15

	// Load PS for power up, set EXCM:
	l32i	a2, a1, HESF_PS
	movi	a3, 0x00030 + PS_INTLEVEL(XCHAL_EXCM_LEVEL)	// WOE=0, CALLINC=0, UM=1, INTLEVEL=N, EXCM=1, RING=0
	and	a2, a2, a3
	wsr.ps	a2				// update PS to disable window exceptions, etc as per above
	rsync

	//  NOTE:  here for XEA1, restore INTENABLE etc...

#ifdef __XTENSA_WINDOWED_ABI__
	//  Restore window registers:
	l32i	a2, a1, HESF_WINDOWSTART
	l32i	a3, a1, HESF_WINDOWBASE
	wsr.windowstart	a2
	wsr.windowbase	a3
	rsync
	//  Note:  register window has rotated, ie. a0..a15 clobbered.

	//  Reload initial stack pointer:
	movi	a1, core_sleep_stack + SLEEP_STACK_SIZE	// - 16
	movi	a6, XCHAL_NUM_AREGS - 8		// how many saved so far
	addi	a7, a1, -8*4

	//  Restore entire register file (!):

1:
	addi	a14, a6, -8
	addi	a15, a7, 8*4
	l32i	a4, a15, HESF_AR(4)
	l32i	a5, a15, HESF_AR(5)
	l32i	a6, a15, HESF_AR(6)
	l32i	a7, a15, HESF_AR(7)
	l32i	a8, a15, HESF_AR(8)
	l32i	a9, a15, HESF_AR(9)
	l32i	a10,a15, HESF_AR(10)
	l32i	a11,a15, HESF_AR(11)
	rotw	2
	bnez	a6, 1b			// loop until done

	l32i	a4, a7, HESF_AR(12)
	l32i	a5, a7, HESF_AR(13)
	l32i	a6, a7, HESF_AR(14)
	l32i	a7, a7, HESF_AR(15)
	rotw	2

	// back to original a1 ...

#else  /* Call0 ABI: */

	l32i	a4, a1, HESF_AR(4)	// restore general registers
	l32i	a5, a1, HESF_AR(5)
	l32i	a6, a1, HESF_AR(6)
	l32i	a7, a1, HESF_AR(7)
	l32i	a8, a1, HESF_AR(8)
	l32i	a9, a1, HESF_AR(9)
	l32i	a10, a1, HESF_AR(10)
	l32i	a11, a1, HESF_AR(11)
	l32i	a12, a1, HESF_AR(12)
	l32i	a13, a1, HESF_AR(13)
	l32i	a14, a1, HESF_AR(14)
	l32i	a15, a1, HESF_AR(15)

#endif  /* __XTENSA_WINDOWED_ABI__ */

	//  Restore exception state:
	l32i	a2, a1, HESF_EPC1
	l32i	a3, a1, HESF_EXCCAUSE
	wsr.epc1	a2
	wsr.exccause	a3
#if !XCHAL_HAVE_XEA1
	l32i	a2, a1, HESF_EXCVADDR
	wsr.excvaddr	a2
#endif
	l32i	a3, a1, HESF_EXCSAVE1
	wsr.excsave1	a3
	rsync

	//movi a2, core_sleep_stack + SLEEP_STACK_SIZE
	l32i	a3, a1, HESF_EXCSAVE_2 + 0
	wsr.excsave2	a3
	l32i	a3, a1, HESF_EXCSAVE_2 + 4
	wsr.excsave3	a3
	l32i	a3, a1, HESF_EXCSAVE_2 + 8
	wsr.excsave4	a3
	l32i	a3, a1, HESF_EXCSAVE_2 + 12
	wsr.excsave5	a3
#if XCHAL_NUM_INTLEVELS >= 6
	l32i	a3, a1, HESF_EXCSAVE_2 + 16
	wsr.excsave6	a3
#endif
#if XCHAL_HAVE_ABSOLUTE_LITERALS && XSHAL_USE_ABSOLUTE_LITERALS
	s32i	a3, a1, HESF_LITBASE
	wsr.litbase	a3
#endif

#if XCHAL_HAVE_S32C1I
	l32i	a3, a1, HESF_SCOMPARE1
	wsr.scompare1	a3
#endif

	l32i	a3, a1, HESF_PREFCTL
	wsr.prefctl	a3
	rsync

#if XCHAL_ITLB_ARF_WAYS > 0 || XCHAL_DTLB_ARF_WAYS > 0
	l32i	a3, a1, HESF_PTEVADDR
	wsr.ptevaddr	a3
	l32i	a3, a1, HESF_ITLBCFG
	wsr.itlbcfg	a3
	l32i	a3, a1, HESF_DTLBCFG
	wsr.dtlbcfg	a3
#endif
#if XCHAL_HAVE_PTP_MMU
	l32i	a3, a1, HESF_RASID
	wsr.rasid	a3
#endif
	l32i	a3, a1, HESF_IBREAKENABLE
	wsr.ibreakenable	a3
	l32i	a3, a1, HESF_MEMCTL
	wsr.memctl	a3
#if XCHAL_HAVE_CACHEATT
	l32i	a3, a1, HESF_CACHEATTR
	wsr.cacheattr	a3
#endif
	l32i	a3, a1, HESF_CACHEADRDIS
	wsr.cacheadrdis	a3
#if XCHAL_HAVE_ATOMCTL
	l32i	a3, a1, HESF_ATOMCTL
	wsr.atomctl	a3
#endif
	l32i	a3, a1, HESF_DDR
	wsr.ddr	a3
#if XCHAL_HAVE_MEM_ECC_PARITY
	l32i	a3, a1, HESF_MECR
	wsr.mecr	a3
#endif
	rsync

	l32i	a3, a1, HESF_IBREAKA_0
	wsr.ibreaka0	a3
	l32i	a3, a1, HESF_IBREAKA_1
	wsr.ibreaka1	a3
	l32i	a3, a1, HESF_DBREAKA_0
	wsr.dbreaka0	a3
	l32i	a3, a1, HESF_DBREAKA_1
	wsr.dbreaka1	a3
	l32i	a3, a1, HESF_DBREAKC_0
	wsr.dbreakc0	a3
	l32i	a3, a1, HESF_DBREAKC_1
	wsr.dbreakc1	a3

	//l32i	a3, a1, HESF_CONFIGID0
	//wsr.configid0	a3

	//EPC 2-6
	l32i	a3, a1, HESF_EPC_2 + 0
	wsr.epc2	a3
	l32i	a3, a1, HESF_EPC_2 + 4
	wsr.epc3	a3
	l32i	a3, a1, HESF_EPC_2 + 8
	wsr.epc4	a3
	l32i	a3, a1, HESF_EPC_2 + 12
	wsr.epc5	a3
#if XCHAL_NUM_INTLEVELS >= 6
	l32i	a3, a1, HESF_EPC_2 + 16
	wsr.epc6	a3
#endif

	l32i	a3, a1, HESF_DEPC
	wsr.depc	a3
	rsync

	//EPS 2-6
	l32i	a3, a1, HESF_EPS_2 + 0
	wsr.eps2	a3
	l32i	a3, a1, HESF_EPS_2 + 4
	wsr.eps3	a3
	l32i	a3, a1, HESF_EPS_2 + 8
	wsr.eps4	a3
	l32i	a3, a1, HESF_EPS_2 + 12
	wsr.eps5	a3
#if XCHAL_NUM_INTLEVELS >= 6
	l32i	a3, a1, HESF_EPS_2 + 16
	wsr.eps6	a3
#endif

	//l32i	a3, a1, HESF_CONFIGID1
	//wsr.configid1	a3

	// EXCSAVE 2-6
	l32i	a3, a1, HESF_EXCSAVE_2 + 0
	wsr.excsave2	a3
	l32i	a3, a1, HESF_EXCSAVE_2 + 4
	wsr.excsave3	a3
	l32i	a3, a1, HESF_EXCSAVE_2 + 8
	wsr.excsave4	a3
	l32i	a3, a1, HESF_EXCSAVE_2 + 12
	wsr.excsave5	a3
#if XCHAL_NUM_INTLEVELS >= 6
	l32i	a3, a1, HESF_EXCSAVE_2 + 16
	wsr.excsave6	a3
#endif
	l32i	a3, a1, HESF_CPENABLE
	wsr.cpenable	a3
	l32i	a3, a1, HESF_INTERRUPT
	wsr.intset	a3
	rsync

	l32i	a3, a1, HESF_INTENABLE
	wsr.intenable	a3
	l32i	a3, a1, HESF_PS
	wsr.ps	a3
	l32i	a3, a1, HESF_VECBASE
	wsr.vecbase	a3
	//l32i	a3, a1, HESF_DEBUGCAUSE
	//wsr.debugcause	a3

	l32i	a3, a1, HESF_CCOUNT
	wsr.ccount	a3
	l32i	a3, a1, HESF_ICOUNT
	wsr.icount	a3
	l32i	a3, a1, HESF_ICOUNTLEVEL
	wsr.icountlevel	a3

	l32i	a3, a1, HESF_CCOMPARE + 0
	wsr.ccompare0	a3
	l32i	a3, a1, HESF_CCOMPARE + 4
	wsr.ccompare1	a3
	l32i	a3, a1, HESF_CCOMPARE + 8
	wsr.ccompare2	a3
	rsync

	/*
	 *  Now setup the memory attributes.  On some cores this "enables" caches.
	 *  We do this ahead of unpacking, so it can proceed more efficiently.
	 *
	 *  The _memmap_cacheattr_reset symbol's value (address) is defined
	 *  by the LSP's linker script, as generated by xt-genldscripts.
	 *  If defines 4-bit attributes for eight 512MB regions.
	 *
	 *  (NOTE:  for cores with the older MMU v1 or v2, or without any memory
	 *   protection mechanism, the following code has no effect.)
	 */
#if XCHAL_HAVE_MPU
	// If there is a user-provided MPU table, then we will program the MPU
	// with it now. Can't call xthal_write_map_raw() because code sections
	// haven't been unpacked yet. For romable images, the MPU table values
	// and the table size must reside in a section that does not need to be
	// unpacked (.ResetHandler.text or .srom.text).
	// NOTE: This will set CACHEADRDIS to all zeros, because computing a
	// useful nonzero value from the user settings is too complex and slow
	// to implement here.

	.weak	__xt_mpu_init_table		// Table of MPU entries
	.weak	__xt_mpu_init_table_size	// Number of entries in table
IFCAD	.weak	__xt_mpu_init_cacheadrdis	// value for cacheadrdis

	movi	a2, __xt_mpu_init_table		// non-zero if user defined
	movi	a3, __xt_mpu_init_table_size	// non-zero if user defined
IFCAD	movi	a4, __xt_mpu_init_cacheadrdis	// non-zero if user defined

	beqz	a2, .Lno_user_mpu
	beqz	a3, .Lno_user_mpu
	l32i	a3, a3, 0
	beqz	a3, .Lno_user_mpu		// skip if size = 0
	mpu_write_map	a2, a3, a9, a10, a11, a12, a13, a14, a15
IFCAD	beqz	a4, .Lno_default_mpu
IFCAD	l32i	a4, a4, 0
IFCAD	wsr.cacheadrdis	a4
	j	.Lno_default_mpu

.Lno_user_mpu:
	// If there's an empty background map, setup foreground maps to mimic
	// region protection.

# if XCHAL_MPU_ENTRIES >= 8 && XCHAL_MPU_BACKGROUND_ENTRIES <= 2
	// We assume reset state:  all MPU entries zeroed and disabled.
	// Otherwise we'd need a loop to zero everything.

	movi	a2, _memmap_cacheattr_reset	// note: absolute symbol, not a ptr
	movi	a3, _xtos_mpu_attribs		// see literal area at start of reset vector
	movi	a4, 0x20000000			// 512 MB delta
	movi	a6, 8
	movi	a7, 1				// MPU entry vaddr 0, with valid bit set
IFCAD	movi	a9, 0				// cacheadrdis value
IFCAD	wsr.cacheadrdis a9			// enable everything temporarily while MPU updates

        // Write eight MPU entries, from the last one going backwards (entries n-1 thru n-8)
	//
2:	extui	a8, a2, 28, 4			// get next attribute nibble (msb first)
IFCAD	extui	a5, a8, 0, 2			// lower two bit indicate whether cached
IFCAD	slli	a9, a9, 1			// add a bit to cacheadrdis...
IFCAD	addi	a10, a9, 1			// set that new bit if...
IFCAD	moveqz	a9, a10, a5			// ... that region is non-cacheable
	addx4	a5, a8, a3			// index into _xtos_mpu_attribs table
	addi	a8, a8, -5			// make valid attrib indices negative
	movgez	a5, a3, a8			// if not valid attrib, use Illegal
	l32i	a5, a5, 0			// load access rights, memtype from table entry
	slli	a2, a2, 4
	sub	a7, a7, a4			// next 512MB region (last to first)
	addi	a6, a6, -1
	add	a5, a5, a6			// add the index
	wptlb	a5, a7				// write the MPU entry
	bnez	a6, 2b				// loop until done
# else
IFCAD	movi	a9, XCHAL_MPU_BG_CACHEADRDIS	// default value of CACHEADRDIS for bgnd map
# endif
IFCAD	wsr.cacheadrdis a9			// update cacheadrdis
.Lno_default_mpu:
#elif XCHAL_HAVE_CACHEATTR || XCHAL_HAVE_MIMIC_CACHEATTR || XCHAL_HAVE_XLT_CACHEATTR \
		|| (XCHAL_HAVE_PTP_MMU && XCHAL_HAVE_SPANNING_WAY)
	movi	a2, _memmap_cacheattr_reset	/* note: absolute symbol, not a ptr */
	cacheattr_set				/* set CACHEATTR from a2 (clobbers a3-a8) */
#endif

	/*  Now that caches are initialized, cache coherency can be enabled.  */
#if XCHAL_DCACHE_IS_COHERENT
# if XCHAL_HAVE_EXTERN_REGS && XCHAL_HAVE_MX && (XCHAL_HW_MIN_VERSION < XTENSA_HWVERSION_RE_2012_0)
	/* Opt into coherence for MX (for backward compatibility / testing).  */
	movi	a3, 1
	movi	a2, XER_CCON
	wer	a3, a2
# endif
#endif

	/*  Post init MEMCTL setup. This by default includes snoop enable and */
	/*  loop buffer enable. Can be overridden by user. */
#if XCHAL_USE_MEMCTL
	rsr.memctl	a2
	movi	a3, __memctl_default_post
	or	a2, a2, a3
#if XCHAL_ERRATUM_453
	srli	a2, a2, 1			/* clear bit 0 (ZOL buffer enable) */
	slli	a2, a2, 1
#endif
#ifdef NO_CACHE
	movi	a3, MEMCTL_NO_CACHE_MASK
	and	a2, a2, a3
#endif
	wsr.memctl	a2
#endif

	/* Caches are all up and running, clear PWRCTL.ShutProcOffOnPWait. */
#if XCHAL_HAVE_PSO_CDM
	movi	a2, XDM_MISC_PWRCTL
	movi	a4, ~PWRCTL_CORE_SHUTOFF
	rer	a3, a2
	and	a3, a3, a4
	wer	a3, a2
#endif

	l32i	a3, a1, HESF_MISC_REG + 0
	wsr.misc0	a3
	l32i	a3, a1, HESF_MISC_REG + 4
	wsr.misc1	a3
	l32i	a3, a1, HESF_MISC_REG + 8
	wsr.misc2	a3
	l32i	a3, a1, HESF_MISC_REG + 12
	wsr.misc3	a3

	l32i	a0,  a1, HESF_AR(0)
	l32i	a2,  a1, HESF_AR(2)
	l32i	a3,  a1, HESF_AR(3)
	l32i	a1,  a1, HESF_AR(1)
	rsync

	retw
//just return
.Lret:
	ret
	.size    hal_sleep_core_power_up, . - hal_sleep_core_power_up

#endif /*CORE_SLEEP_POWER_DOWN*/

