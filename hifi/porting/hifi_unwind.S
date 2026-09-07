/*
 * xt_unwind.s
 *
 *  Created on: 2021.07.29
 *      Author: DELL
 */

#include <xtensa/coreasm.h>
#include <xtensa/config/system.h>
#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>
/*
#define STACK_DUMP_CNT_PER_LEN          4
#define STACK_DUMP_CNT_PREV             ((TRACE_STACK_DUMP_PREV_WORD + STACK_DUMP_CNT_PER_LEN - 1) / STACK_DUMP_CNT_PER_LEN * STACK_DUMP_CNT_PER_LEN)
#define STACK_DUMP_CNT                  ((TRACE_STACK_DUMP_WORD + STACK_DUMP_CNT_PER_LEN - 1) / STACK_DUMP_CNT_PER_LEN * STACK_DUMP_CNT_PER_LEN)

#define ASSERT_STACK_ARG_WORD           8
#define ASSERT_STACK_RESERVED           (STACK_DUMP_CNT_PREV + ASSERT_STACK_ARG_WORD)
#define TO_STRING_A(s)                  # s
#define TO_STRING(s)                    TO_STRING_A(s)
*/
#define ASSERT_STACK                    (8 + 32 + 4)

.extern unsigned int xtstack;
.extern char crash_buf[];

    .data
    .global	xtregs
    .align	4

xtregs:
    .rept	128
    .word	0
    .endr

    .size	xtregs, . - xtregs

    .section .text, "ax"
    .align      4
    .global     xt_trace_exception_handler
    .type       xt_trace_exception_handler, @function

xt_trace_exception_handler:
    movi    a2, xtregs
    s32i    a0, a2, 0
    s32i    a1, a2, 4
    l32i    a3, a1, UEXC_a2
    S32i    a3, a2, 8
    l32i    a3, a1, UEXC_a3
    s32i    a3, a2, 12
    l32i    a3, a1, UEXC_a4
    s32i    a3, a2, 16
    l32i    a3, a1, UEXC_a5
    s32i    a3, a2, 20
    s32i    a6, a2, 24
    s32i    a7, a2, 28
    s32i    a8, a2, 32
    s32i    a9, a2, 36
    s32i   a10, a2, 40
    s32i   a11, a2, 44

    //ps
    l32i    a3, a1, UEXC_ps
    s32i    a3, a2, 48
    //pc
    l32i    a3, a1, UEXC_pc
    s32i    a3, a2, 52
    //cause
    l32i    a3, a1, UEXC_exccause
    s32i    a3, a2, 56
    //sar
    l32i    a3, a1, UEXC_sar
    s32i    a3, a2, 60
    //extra
    rsr.excvaddr a3
    s32i    a3, a2, 64

    rsr.excsave1 a3
    s32i    a3, a2, 68

    //entry
    j xt_trace_exception_dump


//  xt assert
//
//
//
    .section .text, "ax"
    .align      4
    .global     xt_trace_assert_dump
    .type       xt_trace_assert_dump, @function

xt_trace_assert_dump:
#if !defined(DEBUG)
    // No way to read out the debug information. Just stop here
1:
    j 1b
#endif
#if 0
    addmi  a1, a1, -(4 * (8 + ASSERT_STACK))
    #.cfi_def_cfa_offset 4*(2 + ASSERT_STACK)
    //local value
    s32i  a0, a1, (4 * (16 + 12))
    s32i a13, a1, (4 * (15 + 12))
    s32i  a2, a1, (4 * (14 + 12))
    s32i  a3, a1, (4 * (13 + 12))
    s32i  a4, a1, (4 * (12 + 12))
    s32i  a5, a1, (4 * (11 + 12))
    s32i  a6, a1, (4 * (10 + 12))
    s32i  a7, a1, (4 * (9 +  12))
    s32i  a8, a1, (4 * (8 +  12))
    s32i  a9, a1, (4 * (7 +  12))
    s32i a10, a1, (4 * (6 +  12))
    s32i a11, a1, (4 * (5 +  12))
    s32i a12, a1, (4 * (4 +  12))
    s32i a13, a1, (4 * (3 +  12))
    s32i a14, a1, (4 * (2 +  12))
    s32i a15, a1, (4 * (1 +  12))

    rsr.sar   a12
    mov a13, a1
    rsr.epc1   a14
    rsr.ps    a15

    movi  a2, crash_buf
    s32i  a0, a2, 0
    s32i  a1, a2, 4
    s32i  a3, a2, 12
    l32i  a3, a1, (4 * (14 + 12))
    s32i  a3, a2, 8
    s32i  a4, a2, 16
    s32i  a5, a2, 20
    s32i  a6, a2, 24
    s32i  a7, a2, 28
    s32i  a8, a2, 32
    s32i  a9, a2, 36
    s32i a10, a2, 40
    s32i a11, a2, 44
    s32i a12, a2, 48
    s32i a13, a2, 52
    s32i a14, a2, 56
    s32i a15, a2, 60

    //restore
    l32i a3, a1, (4 * (13 + 12))
    l32i a12,a1, (4 * ( 4 + 12))
    l32i a13,a1, (4 * ( 3 + 12))
    l32i a14,a1, (4 * ( 2 + 12))
    l32i a15,a1, (4 * ( 1 + 12))

    addmi a1, a1, (4 * (8 + ASSERT_STACK))
    rsync

    //as if after a call8
    //_entry a1, (4 * (8 + ASSERT_STACK))

    /* Spill register windows. Calling xthal_window_spill() causes extra */
    call0   xthal_window_spill_nw

    bnei a2, 0, xthal_window_spill_nw

    //restore a2, ... a7
    movi a2,crash_buf
    l32i a3, a2, 12
    l32i a4, a2, 16
    l32i a5, a2, 20
    l32i a6, a2, 24
    l32i a7, a2, 28
    l32i a2, a1, ((4 * (14 + 12)) - (4 * (8 + ASSERT_STACK)))
    //
    j  xt_trace_assert_dump_internal

#else

    addmi  a1, a1, -(4 * (8 + ASSERT_STACK))
    #.cfi_def_cfa_offset 4*(2 + ASSERT_STACK)
    //local value
    s32i  a0, a1, (4 * (16 + 12))
    s32i a13, a1, (4 * (15 + 12))
    s32i  a2, a1, (4 * (14 + 12))
    s32i  a3, a1, (4 * (13 + 12))
    s32i  a4, a1, (4 * (12 + 12))
    s32i  a5, a1, (4 * (11 + 12))
    s32i  a6, a1, (4 * (10 + 12))
    s32i  a7, a1, (4 * (9 +  12))
    s32i  a8, a1, (4 * (8 +  12))
    s32i  a9, a1, (4 * (7 +  12))
    s32i a10, a1, (4 * (6 +  12))
    s32i a11, a1, (4 * (5 +  12))
    s32i a12, a1, (4 * (4 +  12))
    s32i a13, a1, (4 * (3 +  12))
    s32i a14, a1, (4 * (2 +  12))
    s32i a15, a1, (4 * (1 +  12))

    rsr.sar   a12
    mov a13, a1
    rsr.epc1   a14
    rsr.ps    a15

    movi  a2, crash_buf
    s32i  a0, a2, 0
    s32i  a1, a2, 4
    s32i  a3, a2, 12
    l32i  a3, a1, (4 * (14 + 12))
    s32i  a3, a2, 8
    s32i  a4, a2, 16
    s32i  a5, a2, 20
    s32i  a6, a2, 24
    s32i  a7, a2, 28
    s32i  a8, a2, 32
    s32i  a9, a2, 36
    s32i a10, a2, 40
    s32i a11, a2, 44
    s32i a12, a2, 48
    s32i a13, a2, 52
    s32i a14, a2, 56
    s32i a15, a2, 60

    //restore
    l32i a2, a1, (4 * (14 + 12))
    l32i a3, a1, (4 * (13 + 12))
    l32i a12,a1, (4 * ( 4 + 12))
    l32i a13,a1, (4 * ( 3 + 12))
    l32i a14,a1, (4 * ( 2 + 12))
    l32i a15,a1, (4 * ( 1 + 12))

    addmi a1, a1, (4 * (8 + ASSERT_STACK))
    rsync

    //as if after a call8
    //_entry a1, (4 * (8 + ASSERT_STACK))

2:
    /* Spill register windows. Calling xthal_window_spill() causes extra */
    call0   xthal_window_spill_nw

    //bnei a2, 0, 2b

    //restore a2, ... a7
    movi a2,crash_buf
    l32i a0, a2, 0
    l32i a3, a2, 12
    l32i a4, a2, 16
    l32i a5, a2, 20
    l32i a6, a2, 24
    l32i a7, a2, 28
    l32i a2, a1, ((4 * (14 + 12)) - (4 * (8 + ASSERT_STACK)))
    //
    j  xt_trace_assert_dump_internal

#endif

 //.section    .iram1, "ax"
    .align      4
    .global     hal_backtrace_get_start
    .type       hal_backtrace_get_start, @function
hal_backtrace_get_start:
    entry   a1, 32
    /* Spill registers onto stack (excluding this function) */
    call8   xthal_window_spill
    /* a2, a3, a4 should be out arguments for i PC, i SP, i-1 PC respectively.
    * Use a6 and a7 as scratch */

    /* Load address for interrupted stack */
    mov     a6, a5
    /* Load i PC in a7 */
    l32i    a7, a6, UEXC_pc
    /* Store value of i PC in a2 */
    s32i    a7, a2, 0
    /* Load value for (i-1) PC, which return address of i into a7 */
    addi    a6, a6, ESF_TOTALSIZE
    l32i    a7, a6, -16
    /* Store value of (i-1) PC in a4 */
    s32i    a7, a4, 0
    /* Add BASE_SAVE_AREA_SIZE in interrupted stack to get i SP */
    //addi    a6, a6, -ESF_TOTALSIZE
    //l32i    a7, a6, UEXC_ps
    /* Store i SP in a3 */
    s32i    a6, a3, 0
    retw
