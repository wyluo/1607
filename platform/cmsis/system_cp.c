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
#ifndef __ARM_ARCH_ISA_ARM
#ifdef CP_IN_SAME_EE

#include "cmsis_nvic.h"
#include "plat_types.h"
#include "plat_addr_map.h"
#include "hal_cache.h"
#include "hal_location.h"
#include <string.h>
#ifdef __ARMCC_VERSION
#include "link_sym_armclang.h"
#endif

// The vector table must be aligned to NVIC_NUM_VECTORS-word boundary, rounding up to the next power of two
// -- 0x100 for 33~64 vectors, and 0x200 for 65~128 vectors
#if defined(ROM_BUILD) || defined(PROGRAMMER) || (RAMCP_SIZE <= 0)
#define VECTOR_LOC_CP                           ALIGNED(0x200)
#else
#define VECTOR_LOC_CP                           __attribute__((section(".vector_table_cp")))
#endif

#define FAULT_HANDLER_CP                        __attribute__((weak,alias("NVIC_default_handler_cp")))

static uint32_t VECTOR_LOC_CP vector_table_cp[NVIC_NUM_VECTORS];

static void NAKED NVIC_default_handler_cp(void)
{
    asm volatile("1:; nop; nop; nop; nop; b 1b;");
}

void FAULT_HANDLER_CP Reset_Handler_cp(void);
void FAULT_HANDLER_CP NMI_Handler_cp(void);
void FAULT_HANDLER_CP HardFault_Handler_cp(void);
void FAULT_HANDLER_CP MemManage_Handler_cp(void);
void FAULT_HANDLER_CP BusFault_Handler_cp(void);
void FAULT_HANDLER_CP UsageFault_Handler_cp(void);
void FAULT_HANDLER_CP SVC_Handler_cp(void);
void FAULT_HANDLER_CP DebugMon_Handler_cp(void);
void FAULT_HANDLER_CP PendSV_Handler_cp(void);
void FAULT_HANDLER_CP SysTick_Handler_cp(void);

static const uint32_t fault_handlers_cp[NVIC_USER_IRQ_OFFSET] = {
    (uint32_t)0,
    (uint32_t)Reset_Handler_cp,
    (uint32_t)NMI_Handler_cp,
    (uint32_t)HardFault_Handler_cp,
    (uint32_t)MemManage_Handler_cp,
    (uint32_t)BusFault_Handler_cp,
    (uint32_t)UsageFault_Handler_cp,
    (uint32_t)NVIC_default_handler_cp,
    (uint32_t)NVIC_default_handler_cp,
    (uint32_t)NVIC_default_handler_cp,
    (uint32_t)NVIC_default_handler_cp,
    (uint32_t)SVC_Handler_cp,
    (uint32_t)DebugMon_Handler_cp,
    (uint32_t)NVIC_default_handler_cp,
    (uint32_t)PendSV_Handler_cp,
    (uint32_t)SysTick_Handler_cp,
};

#ifdef COMMON_IRQ_ENTRY
uint32_t CP_BSS_LOC os_vector_table_cp[NVIC_NUM_VECTORS];
NVIC_IRQ_ENTRY_CB_T CP_BSS_LOC os_irq_entry_cb_cp;
#ifndef NO_IRQ_EXIT_CB
NVIC_IRQ_EXIT_CB_T CP_BSS_LOC os_irq_exit_cb_cp;
#endif

void NVIC_RegisterIrqEntryCallback_cp(NVIC_IRQ_ENTRY_CB_T cb)
{
    os_irq_entry_cb_cp = cb;
}

void NVIC_RegisterIrqExitCallback_cp(NVIC_IRQ_EXIT_CB_T cb)
{
#ifndef NO_IRQ_EXIT_CB
    os_irq_exit_cb_cp = cb;
#endif
}

CP_TEXT_SRAM_LOC NAKED
void vector_common_entry_cp(void)
{
    asm volatile (
        "mrs r0, ipsr;"
#if 0
        "ldr r1, =" TO_STRING(IPSR_ISR_Msk) ";"
        "ands r0, r1;"
#endif
        "ldr r2, =os_irq_entry_cb_cp;"
        "ldr r3, [r2];"
#ifdef NO_IRQ_EXIT_CB
        "cbz r3, _irq_handler_wo_exit_cb;"
        "push {r0, lr};"
#else
        "push {r0, lr};"
        "cbz r3, _irq_handler_w_exit_cb;"
#endif
        "subs r0, #" TO_STRING(NVIC_USER_IRQ_OFFSET) ";"
        "blx r3;"

#ifndef NO_IRQ_EXIT_CB
        "mrs r0, ipsr;"
        "_irq_handler_w_exit_cb:;"
        "subs r1, r0, #" TO_STRING(NVIC_USER_IRQ_OFFSET) ";"
        // Skip irq exit callback for internal interrupts (OS handling needs the original stack)
        "blt _skip_irq_exit_cb;"
        "ldr r1, =os_vector_table_cp;"
        "ldr r2, [r1, r0, LSL #2];"
        "blx r2;"
        "mrs r0, ipsr;"
        "subs r0, #" TO_STRING(NVIC_USER_IRQ_OFFSET) ";"
        "ldr r2, =os_irq_exit_cb_cp;"
        "ldr r3, [r2];"
        "cbz r3, _exit_common_entry;"
        "blx r3;"
        "_exit_common_entry:;"
        // NOTE: Ensure to restore the original stack when
        // page_spy_irq_handler() falls back to MemManage_Handler()
        "pop {r0, lr};"
        "bx lr;"
#endif

        "_skip_irq_exit_cb:;"
        "pop {r0, lr};"
        "_irq_handler_wo_exit_cb:;"
        "ldr r1, =os_vector_table_cp;"
        "ldr r2, [r1, r0, LSL #2];"
        "bx r2;"

#ifdef LTO_OPTIMIZE
        ".pool;"
        : : "X"(os_irq_entry_cb_cp),
#ifndef NO_IRQ_EXIT_CB
            "X"(os_irq_exit_cb_cp),
#endif
            "X"(os_vector_table_cp)
#endif
    );
}

void NVIC_InitCommonIrqEntry_cp(void)
{
    int i;

    for (i = 2; i < NVIC_NUM_VECTORS; i++) {
        os_vector_table_cp[i] = vector_table_cp[i];
        vector_table_cp[i] = (uint32_t)vector_common_entry_cp;
    }
}
#endif

void NVIC_InitVectors_cp(void)
{
    int i;

    for (i = 0; i < NVIC_NUM_VECTORS; i++) {
        vector_table_cp[i] = (i < ARRAY_SIZE(fault_handlers_cp)) ?
            fault_handlers_cp[i] : (uint32_t)NVIC_default_handler_cp;
    }

    SCB->VTOR = (uint32_t)vector_table_cp;
    __DSB();
}

void NVIC_SetDefaultFaultHandler_cp(NVIC_DEFAULT_FAULT_HANDLER_T handler)
{
    int i;

    for (i = 1; i < ARRAY_SIZE(fault_handlers_cp); i++) {
        if (vector_table_cp[i] == (uint32_t)NVIC_default_handler_cp) {
            vector_table_cp[i] = (uint32_t)handler;
        }
#ifdef COMMON_IRQ_ENTRY
        if (i >= 2 && os_vector_table_cp[i] == (uint32_t)NVIC_default_handler_cp) {
            os_vector_table_cp[i] = (uint32_t)handler;
        }
#endif
    }
}

void SystemInit_cp(void)
{
#if (__FPU_USED == 1)
    SCB->CPACR |= ((3UL << 10*2) |                 /* set CP10 Full Access */
                   (3UL << 11*2)  );               /* set CP11 Full Access */
#endif

    SCB->CCR |= SCB_CCR_DIV_0_TRP_Msk;
#ifdef __ARM_ARCH_8M_MAIN__
    // Disable stack limit check on hard fault, NMI and reset
    // (The check will generate STKOF usage fault)
    SCB->CCR |= SCB_CCR_STKOFHFNMIGN_Msk;
#endif
#ifdef UNALIGNED_ACCESS
    SCB->CCR &= ~SCB_CCR_UNALIGN_TRP_Msk;
#else
    SCB->CCR |= SCB_CCR_UNALIGN_TRP_Msk;
#endif
#ifdef USAGE_FAULT
    SCB->SHCSR |= SCB_SHCSR_USGFAULTENA_Msk;
    NVIC_SetPriority(UsageFault_IRQn, IRQ_PRIORITY_REALTIME);
#else
    SCB->SHCSR &= ~SCB_SHCSR_USGFAULTENA_Msk;
#endif
#ifdef BUS_FAULT
    SCB->SHCSR |= SCB_SHCSR_BUSFAULTENA_Msk;
    NVIC_SetPriority(BusFault_IRQn, IRQ_PRIORITY_REALTIME);
#else
    SCB->SHCSR &= ~SCB_SHCSR_BUSFAULTENA_Msk;
#endif
#ifdef MEM_FAULT
    SCB->SHCSR |= SCB_SHCSR_MEMFAULTENA_Msk;
    NVIC_SetPriority(MemoryManagement_IRQn, IRQ_PRIORITY_REALTIME);
#else
    SCB->SHCSR &= ~SCB_SHCSR_MEMFAULTENA_Msk;
#endif
}

extern uint32_t __cp_text_sram_start_flash__[];
extern uint32_t __cp_text_sram_start[];
extern uint32_t __cp_text_sram_end[];
extern uint32_t __cp_data_sram_start_flash__[];
extern uint32_t __cp_data_sram_start[];
extern uint32_t __cp_data_sram_end[];
extern uint32_t __cp_bss_sram_start[];
extern uint32_t __cp_bss_sram_end[];

void NAKED system_cp_reset_handler(void)
{
    asm volatile (
        "ldr r3, =" TO_STRING(__cp_stack_top) ";"
        "msr msp, r3;"
#ifdef __ARM_ARCH_8M_MAIN__
        "ldr r0, =" TO_STRING(__cp_stack_limit) ";"
        "msr msplim, r0;"
#endif
        "movs r4, 0;"
        "mov r5, r4;"
        "mov r6, r4;"
        "mov r7, r4;"
        "mov r8, r4;"
        "mov r9, r4;"
        "mov r10, r4;"
        "mov r11, r4;"
        "mov r12, r4;"
#if !defined(__SOFTFP__) && defined(__ARM_FP) && (__ARM_FP >= 4)
        "ldr.w r0, =0xE000ED88;"
        "ldr r1, [r0];"
        "orr r1, r1, #(0xF << 20);"
        "str r1, [r0];"
        "dsb;"
        "isb;"
        "vmov s0, s1, r4, r5;"
        "vmov s2, s3, r4, r5;"
        "vmov s4, s5, r4, r5;"
        "vmov s6, s7, r4, r5;"
        "vmov s8, s9, r4, r5;"
        "vmov s10, s11, r4, r5;"
        "vmov s12, s13, r4, r5;"
        "vmov s14, s15, r4, r5;"
        "vmov s16, s17, r4, r5;"
        "vmov s18, s19, r4, r5;"
        "vmov s20, s21, r4, r5;"
        "vmov s22, s23, r4, r5;"
        "vmov s24, s25, r4, r5;"
        "vmov s26, s27, r4, r5;"
        "vmov s28, s29, r4, r5;"
        "vmov s30, s31, r4, r5;"
#endif
        "bl hal_cmu_cp_get_entry_addr;"
        "blx r0;"
    );
}

#ifndef COMPRESS_PSRAM_CODE
void boot_init_sram_sections_cp(int load_code)
{
    if (load_code) {
        memcpy((void *)__cp_text_sram_start, (const void *)__cp_text_sram_start_flash__,
               (uint32_t)__cp_text_sram_end - (uint32_t)__cp_text_sram_start);
    }

    memcpy((void *)__cp_data_sram_start, (const void *)__cp_data_sram_start_flash__,
           (uint32_t)__cp_data_sram_end - (uint32_t)__cp_data_sram_start);

    memset((void *)__cp_bss_sram_start, 0,
           (uint32_t)__cp_bss_sram_end - (uint32_t)__cp_bss_sram_start);
}
#endif

// Called by CP
void system_cp_init(int load_code)
{
    NVIC_InitVectors_cp();

#ifdef ICACHECP_CTRL_BASE
    // Enable icache
    hal_cachecp_enable(HAL_CACHE_ID_I_CACHE);
    // Enable write back
    hal_cachecp_writeback_enable(HAL_CACHE_ID_D_CACHE);
    // Enable dcache
    hal_cachecp_enable(HAL_CACHE_ID_D_CACHE);
#endif

    SystemInit_cp();

#if !(defined(ROM_BUILD) || defined(PROGRAMMER)) && !defined(CONFIG_SMP)
    boot_init_sram_sections_cp(load_code);
#endif

#ifdef COMMON_IRQ_ENTRY
    // Init CP common irq entry after initializing all the CP sections
    NVIC_InitCommonIrqEntry_cp();
#endif
}

// Called by MCU
void system_cp_term(void)
{
#ifdef ICACHECP_CTRL_BASE
#if (ICACHECP_CTRL_BASE != ICACHE_CTRL_BASE) && !defined(CACHE_CTRL_NO_CROSS_ACCESS)
    // Disable dcache
    hal_cachecp_disable(HAL_CACHE_ID_D_CACHE);
    // Disable icache
    hal_cachecp_disable(HAL_CACHE_ID_I_CACHE);
#endif
#endif
}

#endif
#endif

