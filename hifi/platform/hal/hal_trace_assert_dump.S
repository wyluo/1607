/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#include <xtensa/coreasm.h>
#include <xtensa/config/system.h>
#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>


    .extern char crash_buf[];

    .section .text, "ax"
    .align      4
    .global     hal_trace_assert_dump
    .type       hal_trace_assert_dump, @function

hal_trace_assert_dump:
#if !defined(DEBUG)
    // No way to read out the debug information. Just stop here
1:
    j 1b
#endif
    //allocate new stack frame, etc.
    addmi  a1, a1, -208

    //push into sp
    s32i  a0, a1,  16
    s32i  a2, a1,  24
    addmi a2, a1, 208
    s32i  a2, a1,  20
    s32i  a3, a1,  28

    movi  a2, crash_buf
    s32i  a0,  a2,  0
    s32i  a1,  a2,  4
    s32i  a3,  a2, 12
    l32i  a3,  a1, -8
    s32i  a3,  a2,  8
    s32i  a4,  a2, 16
    s32i  a5,  a2, 20
    s32i  a6,  a2, 24
    s32i  a7,  a2, 28
    s32i  a8,  a2, 32
    s32i  a9,  a2, 36
    s32i  a10, a2, 40
    s32i  a11, a2, 44
    s32i  a12, a2, 48
    s32i  a13, a2, 52
    s32i  a14, a2, 56
    s32i  a15, a2, 60

    //save specil regs
    rsr.ps  a3
    s32i  a3, a2, 64

    rsr.sar  a3
    s32i  a3, a2, 68

    rsr.lcount   a3
    s32i  a3, a2, 72
    rsr.lbeg   a3
    s32i  a3, a2, 76
    rsr.lend  a3
    s32i  a3, a2, 80
    //save call sp
    addmi a3, a1, 208
    s32i  a3, a2, 84

    //restore a2, ... a7
    l32i a2, a1,  24
    l32i a3, a1,  28

    //restore sp
    addi a1, a1, 208
    rsync

    //as if after a call8
    entry a1, 208
#ifndef __XTENSA_CALL0_ABI__
    /* Spill register windows. Calling xthal_window_spill() causes extra */
    call8    xthal_window_spill
#endif
    //
    mov  a10, a2
    mov  a11, a3
    mov  a12, a4
    mov  a13, a5
    mov  a14, a6
    mov  a15, a7

    //
#ifdef __XTENSA_CALL0_ABI__
    call0  hal_trace_assert_dump_internal
#else
    call8  hal_trace_assert_dump_internal
#endif
