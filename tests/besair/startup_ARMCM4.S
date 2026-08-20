/* File: startup_ARMCM4.S
 * Purpose: startup file for Cortex-M4 devices. Should use with
 *   GCC for ARM Embedded Processors
 * Version: V2.01
 * Date: 12 June 2014
 *
 */
/* Copyright (c) 2011 - 2014 ARM LIMITED

   All rights reserved.
   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions are met:
   - Redistributions of source code must retain the above copyright
     notice, this list of conditions and the following disclaimer.
   - Redistributions in binary form must reproduce the above copyright
     notice, this list of conditions and the following disclaimer in the
     documentation and/or other materials provided with the distribution.
   - Neither the name of ARM nor the names of its contributors may be used
     to endorse or promote products derived from this software without
     specific prior written permission.
   *
   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
   AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
   IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
   ARE DISCLAIMED. IN NO EVENT SHALL COPYRIGHT HOLDERS AND CONTRIBUTORS BE
   LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
   CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
   SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
   INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
   CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
   ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
   POSSIBILITY OF SUCH DAMAGE.
   ---------------------------------------------------------------------------*/

#define __STARTUP_CLEAR_BSS

	.syntax	unified
	.arch	armv7-m

	.extern __rom_Stacktop

	.section .vectors

	.align	2
	.globl	__Vectors
__Vectors:
	.long	__rom_StackTop            /* Top of Stack */
	.long	Reset_Handler         /* Reset Handler */
	.long	NMI_Handler           /* NMI Handler */
	.long	HardFault_Handler     /* Hard Fault Handler */
	.long	MemManage_Handler     /* MPU Fault Handler */
	.long	BusFault_Handler      /* Bus Fault Handler */
	.long	UsageFault_Handler    /* Usage Fault Handler */
	.long	0                     /* Reserved */
	.long	0                     /* Reserved */
	.long	0                     /* Reserved */
	.long	0                     /* Reserved */
	.long	SVC_Handler           /* SVCall Handler */
	.long	DebugMon_Handler      /* Debug Monitor Handler */
	.long	0                     /* Reserved */
	.long	PendSV_Handler        /* PendSV Handler */
	.long	SysTick_Handler       /* SysTick Handler */

	/* External interrupts */
	.long	FPU_IRQHandler        /*  0: FPU */
	.long	SDIO_IRQHandler       /*  1: SDIO */
	.long	SDMMC_IRQHandler      /*  2: SDMMC */
	.long	AUDMA_IRQHandler      /*  3: Audio DMA */
	.long	GPDMA_IRQHandler      /*  4: General Purpose DMA */
	.long	DPDRX_IRQHandler      /*  5: DPD RX */
	.long	DPDTX_IRQHandler      /*  6: DPD TX */
	.long	USB_IRQHandler        /*  7: USB */
	.long	0                     /*  8: Reserved */
	.long	GPIO_IRQHandler       /*  9: GPIO */
	.long	WDT_IRQHandler        /* 10: Watchdog Timer */
	.long	RTC_IRQHandler        /* 11: RTC */
	.long	TIMER1_IRQHandler     /* 12: Timer Counter 1 */
	.long	TIMER2_IRQHandler     /* 13: Timer Counter 2 */
	.long	I2C_IRQHandler        /* 14: I2C */
	.long	SPI_IRQHandler        /* 15: SPI0 */
	.long	SPILCD_IRQHandler     /* 16: SPILCD */
	.long	UART_IRQHandler       /* 17: UART0 */
	.long	UART_IRQHandler       /* 18: UART1 */
	.long	CODEC_IRQHandler      /* 19: CODEC */
	.long	BTPCM_IRQHandler      /* 20: BTPCM */
	.long	I2S_IRQHandler        /* 21: I2S */
	.long	SPDIF_IRQHandler      /* 22: SPDIF */
	.long	0                     /* 23: Reserved */
	.long	0                     /* 24: Reserved */
	.long	0                     /* 25: Reserved */
	.long	0                     /* 26: Reserved */
	.long	0                     /* 27: Reserved */
	.long	ISDONE_IRQHandler     /* 28: Intersys MCU2BT Data Done */
	.long	0                     /* 29: Reserved */
	.long	ISDATA_IRQHandler     /* 30: Intersys BT2MCU Data Indication */
	.long	0                     /* 31: Reserved */

	.size	__Vectors, . - __Vectors

	.text
	.thumb
	.thumb_func
	.align	2
	.globl	Reset_Handler
	.type	Reset_Handler, %function
Reset_Handler:
/*  Firstly it copies data from read only memory to RAM. There are two schemes
 *  to copy. One can copy more than one sections. Another can only copy
 *  one section.  The former scheme needs more instructions and read-only
 *  data to implement than the latter.
 *  Macro __STARTUP_COPY_MULTIPLE is used to choose between two schemes.  */

#ifdef SIMU
/* Avoid undetermined states in CPU registers when simulation */
    movs r4, #0
    mov r5, r4
    mov r6, r4
    mov r7, r4
    mov r8, r4
    mov r9, r4
    mov r10, r4
    mov r11, r4
    mov r12, r4
#endif
/*    bl mem_reset
    bl mem_check
*/
#ifdef __STARTUP_COPY_MULTIPLE
/*  Multiple sections scheme.
 *
 *  Between symbol address __copy_table_start__ and __copy_table_end__,
 *  there are array of triplets, each of which specify:
 *    offset 0: LMA of start of a section to copy from
 *    offset 4: VMA of start of a section to copy to
 *    offset 8: size of the section to copy. Must be multiply of 4
 *
 *  All addresses must be aligned to 4 bytes boundary.
 */
	ldr	r4, =__copy_table_start__
	ldr	r5, =__copy_table_end__

.L_loop0:
	cmp	r4, r5
	bge	.L_loop0_done
	ldr	r1, [r4]
	ldr	r2, [r4, #4]
	ldr	r3, [r4, #8]

.L_loop0_0:
	subs	r3, #4
	ittt	ge
	ldrge	r0, [r1, r3]
	strge	r0, [r2, r3]
	bge	.L_loop0_0

	adds	r4, #12
	b	.L_loop0

.L_loop0_done:
#else
/*  Single section scheme.
 *
 *  The ranges of copy from/to are specified by following symbols
 *    __etext: LMA of start of the section to copy from. Usually end of text
 *    __data_start__: VMA of start of the section to copy to
 *    __data_end__: VMA of end of the section to copy to
 *
 *  All addresses must be aligned to 4 bytes boundary.
 */
	ldr	r1, =__rom_etext
	ldr	r2, =__rom_data_start__
	ldr	r3, =__rom_data_end__

.L_loop1:
	cmp	r2, r3
	ittt	lt
	ldrlt	r0, [r1], #4
	strlt	r0, [r2], #4
	blt	.L_loop1
#endif /*__STARTUP_COPY_MULTIPLE */

/*  This part of work usually is done in C library startup code. Otherwise,
 *  define this macro to enable it in this startup.
 *
 *  There are two schemes too. One can clear multiple BSS sections. Another
 *  can only clear one section. The former is more size expensive than the
 *  latter.
 *
 *  Define macro __STARTUP_CLEAR_BSS_MULTIPLE to choose the former.
 *  Otherwise efine macro __STARTUP_CLEAR_BSS to choose the later.
 */
#ifdef __STARTUP_CLEAR_BSS_MULTIPLE
/*  Multiple sections scheme.
 *
 *  Between symbol address __copy_table_start__ and __copy_table_end__,
 *  there are array of tuples specifying:
 *    offset 0: Start of a BSS section
 *    offset 4: Size of this BSS section. Must be multiply of 4
 */
	ldr	r3, =__zero_table_start__
	ldr	r4, =__zero_table_end__

.L_loop2:
	cmp	r3, r4
	bge	.L_loop2_done
	ldr	r1, [r3]
	ldr	r2, [r3, #4]
	movs	r0, 0

.L_loop2_0:
	subs	r2, #4
	itt	ge
	strge	r0, [r1, r2]
	bge	.L_loop2_0

	adds	r3, #8
	b	.L_loop2
.L_loop2_done:
#elif defined (__STARTUP_CLEAR_BSS)
/*  Single BSS section scheme.
 *
 *  The BSS section is specified by following symbols
 *    __bss_start__: start of the BSS section.
 *    __bss_end__: end of the BSS section.
 *
 *  Both addresses must be aligned to 4 bytes boundary.
 */
	ldr	r1, =__rom_bss_start__
	ldr	r2, =__rom_bss_end__

	movs	r0, 0
.L_loop3:
	cmp	r1, r2
	itt	lt
	strlt	r0, [r1], #4
	blt	.L_loop3
#endif /* __STARTUP_CLEAR_BSS_MULTIPLE || __STARTUP_CLEAR_BSS */

#ifndef __NO_SYSTEM_INIT
	bl	SystemInit
#endif

#if defined(CHIP_BEST1501SIMU) || defined(CHIP_BEST1600SIMU)
    bl    NVIC_InitVectors
    bl    BootInit
#endif

#ifndef __START
#define __START _start
#endif
	bl	__START

	.pool
	.size	Reset_Handler, . - Reset_Handler

	.align	1
	.thumb_func
	.weak	Default_Handler
	.type	Default_Handler, %function
Default_Handler:
	b	.
	.size	Default_Handler, . - Default_Handler

/*    Macro to define default handlers. Default handler
 *    will be weak symbol and just dead loops. They can be
 *    overwritten by other handlers */
	.macro	def_IRQHandler	handler_name
	.weak	\handler_name
	.set	\handler_name, Default_Handler
	.endm

	def_IRQHandler	NMI_Handler
	def_IRQHandler	HardFault_Handler
	def_IRQHandler	MemManage_Handler
	def_IRQHandler	BusFault_Handler
	def_IRQHandler	UsageFault_Handler
	def_IRQHandler	SVC_Handler
	def_IRQHandler	DebugMon_Handler
	def_IRQHandler	PendSV_Handler
	def_IRQHandler	SysTick_Handler

	def_IRQHandler	FPU_IRQHandler
	def_IRQHandler	SDIO_IRQHandler
	def_IRQHandler	SDMMC_IRQHandler
	def_IRQHandler	AUDMA_IRQHandler
	def_IRQHandler	GPDMA_IRQHandler
	def_IRQHandler	DPDRX_IRQHandler
	def_IRQHandler	DPDTX_IRQHandler
	def_IRQHandler	USB_IRQHandler
	def_IRQHandler	GPIO_IRQHandler
	def_IRQHandler	WDT_IRQHandler
	def_IRQHandler	RTC_IRQHandler
	def_IRQHandler	TIMER1_IRQHandler
	def_IRQHandler	TIMER2_IRQHandler
	def_IRQHandler	I2C_IRQHandler
	def_IRQHandler	SPI_IRQHandler
	def_IRQHandler	SPILCD_IRQHandler
	def_IRQHandler	UART_IRQHandler
	def_IRQHandler	CODEC_IRQHandler
	def_IRQHandler	BTPCM_IRQHandler
	def_IRQHandler	I2S_IRQHandler
	def_IRQHandler	SPDIF_IRQHandler
	def_IRQHandler	ISDONE_IRQHandler
	def_IRQHandler	ISDATA_IRQHandler

	.end
