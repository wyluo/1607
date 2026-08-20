/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

//#define PLL_LOCK_BYPASS_TEST
#define INC_26M_WAIT_TIME

#if defined(PLL_LOCK_BYPASS_TEST) && defined(INC_26M_WAIT_TIME)
#error "Cannot defined multiple patches -- not enough patch locations (6 instruction + 2 data)"
#endif

    .syntax unified

    .extern reboot_param

	.section .burn_buffer, "aw"
	.balign 16
_buffer:
	.space 64*1024
	
	.section .exec_struct, "a", %progbits
/*	.balign 4 */
	.long programmer_start
	.long 0
	.long 0
	.long 0
	
    .text
    .align    2
    .thumb_func
    .globl    programmer_start
    .type    usb_patch, %function
/* void usb_patch(void) */
programmer_start:
usb_patch:

	/* i2c pin mux */
	movs r1, 0
	ldr r0, =0x4001f004
	str r1, [r0]
	ldr r0, =0x4001f010
	str r1, [r0]
	movs r1, 0x30
	/* sw boot mode */
	ldr r0, =0x40000050
	str r1, [r0]

#ifndef PLL_LOCK_BYPASS_TEST
	/* sys clk */
	ldr r0, =0x40000060
	ldr r1, [r0]
	movs r2, 1
	orr r1, r1, r2, lsl #23
	orr r1, r1, r2, lsl #14
	orr r1, r1, r2, lsl #5
	str r1, [r0]
#endif

	/* clear bss */
    ldr    r1, =__pgm_bss_start__
    ldr    r2, =__pgm_bss_end__

    movs    r0, 0
.L_loop3:
    cmp    r1, r2
    itt    lt
    strlt    r0, [r1], #4
    blt    .L_loop3

#ifndef PLL_LOCK_BYPASS_TEST
	/* init pmu */
	ldr r1, =pmu_open
	blx r1
#endif
	
	/* apply patch */
	ldr r1, =reboot_param
	add r1, r1, #0x1f
	bic r1, r1, #0x1f
	movs r5, r1
	movs r7, r1
	/* usb_connected() 0x1ee4: 0xd0382800 => 0xd038bf00 */
	ldr r0, =0xd038bf00
	str r0, [r5]
	
#ifdef PLL_LOCK_BYPASS_TEST
	adds r5, r5, #4
	/* hal_cmu_flash_set_freq() 0x277c: 0xe7e82004 => 0xe7e82024 */
	ldr r0, =0xe7e82024
	str r0, [r5]
	adds r5, r5, #4
	/* hal_cmu_sys_select_pll() 0x2860: 0x660a0280 => 0x660a0240 */
	ldr r0, =0x660a0240
	str r0, [r5]
#endif
	
#ifdef INC_26M_WAIT_TIME
	adds r5, r5, #4
	/* INSTRUCTION: movs	r0, #1; lsls	r1, r0, #30 */
	ldr r0, =0x07812001
	str r0, [r5]
	adds r5, r5, #4
	/* INSTRUCTION: lsls	r2, r0, #12; adds	r2, #255 */
	ldr r0, =0x32ff0302
	str r0, [r5]
	adds r5, r5, #4
	/* INSTRUCTION: str.w	r2, [r1, #140] */
	ldr r0, =0x208cf8c1
	str r0, [r5]
	adds r5, r5, #4
	/* INSTRUCTION: mov.w	r0, #9472 */
	ldr r0, =0x5014f44f
	str r0, [r5]
	adds r5, r5, #4
	/* INSTRUCTION: adds	r0, #17; bx	r0 */
	ldr r0, =0x47003011
	str r0, [r5]
	adds r5, r5, #4
	/* DATA: 0x00002511 => 0x0000ff01 */
	ldr r0, =0x0000ff01
	str r0, [r5]
	adds r5, r5, #4
	/* DATA: 0x00000000 => 0x07812001 */
	ldr r0, =0x07812001
	str r0, [r5]
#endif
	
	movs r2, #1
	orr r1, r7, r2, lsl #29
	ldr r0, =0xe0002004
	str r1, [r0]

	/* instruction patches (max 6) */
    ldr r1, =0xe0002008
    ldr r0, =(0x00001ee4 | 1)
    str r0, [r1]

#ifdef PLL_LOCK_BYPASS_TEST
	adds r1, r1, 4
	ldr r0, =(0x0000277c | 1)
	str r0, [r1]
	adds r1, r1, 4
	ldr r0, =(0x00002860 | 1)
	str r0, [r1]
#endif
	
#ifdef INC_26M_WAIT_TIME
	adds r1, r1, 4
	ldr r0, =(0x0000ff00 | 1)
	str r0, [r1]
	adds r1, r1, 4
	ldr r0, =(0x0000ff04 | 1)
	str r0, [r1]
	adds r1, r1, 4
	ldr r0, =(0x0000ff08 | 1)
	str r0, [r1]
	adds r1, r1, 4
	ldr r0, =(0x0000ff0c | 1)
	str r0, [r1]
	adds r1, r1, 4
	ldr r0, =(0x0000ff10 | 1)
	str r0, [r1]

	/* data patches (max 2) */
	adds r1, r1, 4
	ldr r0, =(0x00000004 | 1)
	str r0, [r1]
	adds r1, r1, 4
	ldr r0, =(0x0000ff00 | 1)
	str r0, [r1]
#endif
	
	ldr r4, =_buffer
	ldr r1, =0xe0002000
	movs r0, #3
	str r0, [r1]
	
	/* rerun rom */
	movs r0, #0
	ldr r0, [r0]
	mov sp, r0
	movs r0, #4
	ldr r0, [r0]
	bx r0

loop:
	b loop

    .pool
    .size    usb_patch, . - usb_patch

    .end
