/* mbed Microcontroller Library - CMSIS
 * Copyright (C) 2009-2011 ARM Limited. All rights reserved.
 *
 * A generic CMSIS include header, pulling in LPC11U24 specifics
 */

#ifndef MBED_CMSIS_H
#define MBED_CMSIS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_addr_map.h"
#include _TO_STRING(CONCAT_SUFFIX(CHIP_ID_LITERAL, h))

#define IRQ_PRIORITY_REALTIME               0
#define IRQ_PRIORITY_HIGHPLUSPLUS           1
#define IRQ_PRIORITY_HIGHPLUS               2
#define IRQ_PRIORITY_HIGH                   3
#define IRQ_PRIORITY_ABOVENORMAL            4
#define IRQ_PRIORITY_NORMAL                 5
#define IRQ_PRIORITY_BELOWNORMAL            6
#define IRQ_PRIORITY_LOW                    7

#ifdef __ARM_ARCH_ISA_ARM
#define IRQ_LOCK_MASK                       (CPSR_I_Msk | CPSR_F_Msk)
#else
#define NVIC_USER_IRQ_OFFSET                16
#define NVIC_NUM_VECTORS                    (NVIC_USER_IRQ_OFFSET + USER_IRQn_QTY)
#endif

#ifndef __ASSEMBLER__

#ifdef __ARMCC_VERSION
// Stupid armclang
#undef __SSAT
#define __SSAT(ARG1,ARG2) \
__extension__ \
({                          \
  int32_t __RES, __ARG1 = (ARG1); \
  __ASM ("ssat %0, %1, %2" : "=r" (__RES) :  "I" (ARG2), "r" (__ARG1) ); \
  __RES; \
 })
#endif

struct irq_masked_address {
    uint32_t pc;
    uint32_t lr;
};
extern struct irq_masked_address irq_masked_addr;
extern struct irq_masked_address irq_g_masked_addr;

extern uint32_t __got_info_start[];

__STATIC_FORCEINLINE uint32_t int_lock_global(void)
{
#ifdef __ARM_ARCH_ISA_ARM
    uint32_t cpsr = __get_CPSR();
    uint32_t st = cpsr & IRQ_LOCK_MASK;
    if (st != IRQ_LOCK_MASK) {
        cpsr |= IRQ_LOCK_MASK;
        __set_CPSR(cpsr);
#if defined(__NuttX__)
        extern bool global_int_locked[];
        global_int_locked[get_cpu_id()] = true;
#endif
    }
    return st;
#else
    uint32_t pri = __get_PRIMASK();
    uint32_t pc;
    if ((pri & 0x1) == 0) {
        __disable_irq();
        __ASM volatile ("mov %0, PC" : "=r"(pc));
        irq_g_masked_addr.pc = pc;
        irq_g_masked_addr.lr = (uint32_t)__builtin_return_address(0);
    }
    return pri;
#endif
}

__STATIC_FORCEINLINE void int_unlock_global(uint32_t pri)
{
#ifdef __ARM_ARCH_ISA_ARM
    if (pri != IRQ_LOCK_MASK) {
#if defined(__NuttX__)
        extern bool global_int_locked[];
        global_int_locked[get_cpu_id()] = false;
#endif
        uint32_t cpsr = __get_CPSR();
        cpsr = (cpsr & ~IRQ_LOCK_MASK) | pri;
        __set_CPSR(cpsr);
    }
#else
    if ((pri & 0x1) == 0) {
        irq_g_masked_addr.pc = -1U;
        __enable_irq();
    }
#endif
}

__STATIC_FORCEINLINE int in_int_locked(void)
{
    uint32_t mask;

#ifdef __ARM_ARCH_ISA_ARM
#if defined(__NuttX__)
    extern bool global_int_locked[];
    return (global_int_locked[get_cpu_id()] == true);
#else
    mask = __get_CPSR();
    if ((mask & IRQ_LOCK_MASK) == IRQ_LOCK_MASK) {
        return true;
    }
#endif
#else
    mask = __get_PRIMASK();
    if (mask & 0x1) {
        return true;
    }
#endif

#ifdef INT_LOCK_EXCEPTION
#ifdef __ARM_ARCH_ISA_ARM
    mask = GIC_GetInterfacePriorityMask();
#else
    mask = __get_BASEPRI();
#endif
    if (mask == ((IRQ_PRIORITY_HIGHPLUS << (8 - __NVIC_PRIO_BITS)) & (uint32_t)0xFFUL)) {
        return true;
    }
#endif

    return false;
}

#if defined(__NuttX__) || defined(KERNEL_LITEOS_A) ||\
     (defined(__ARM_ARCH_ISA_ARM) && (defined(KERNEL_RHINO) || defined(KERNEL_RTT)))

extern uint32_t int_lock(void);
extern void int_unlock(uint32_t pri);
extern uint32_t int_lock_local(void);
extern void int_unlock_local(uint32_t pri);

#else

__STATIC_FORCEINLINE uint32_t int_lock(void)
{
#ifdef INT_LOCK_EXCEPTION
#ifdef __ARM_ARCH_ISA_ARM
    uint32_t mask = GIC_GetInterfacePriorityMask();
    // Only allow IRQs with priority IRQ_PRIORITY_HIGHPLUSPLUS and IRQ_PRIORITY_REALTIME
    GIC_SetInterfacePriorityMask(((IRQ_PRIORITY_HIGHPLUS << (8 - __NVIC_PRIO_BITS)) & (uint32_t)0xFFUL));
    return mask;
#else
    uint32_t pri = __get_BASEPRI();

    if (pri != ((IRQ_PRIORITY_HIGHPLUS << (8 - __NVIC_PRIO_BITS)) & (uint32_t)0xFFUL)) {
        uint32_t pc;
        // Only allow IRQs with priority IRQ_PRIORITY_HIGHPLUSPLUS and IRQ_PRIORITY_REALTIME
        __set_BASEPRI(((IRQ_PRIORITY_HIGHPLUS << (8 - __NVIC_PRIO_BITS)) & (uint32_t)0xFFUL));
        __ASM volatile ("mov %0, PC" : "=r"(pc));
        irq_masked_addr.pc = pc;
        irq_masked_addr.lr = (uint32_t)__builtin_return_address(0);
    }

    return pri;
#endif
#else
    return int_lock_global();
#endif
}

__STATIC_FORCEINLINE void int_unlock(uint32_t pri)
{
#ifdef INT_LOCK_EXCEPTION
#ifdef __ARM_ARCH_ISA_ARM
    GIC_SetInterfacePriorityMask(pri);
#else
    if (pri == 0) {
        irq_masked_addr.pc = -1U;
    }
    __set_BASEPRI(pri);
#endif
#else
    int_unlock_global(pri);
#endif
}

__STATIC_FORCEINLINE uint32_t int_lock_local(void)
{
    return int_lock();
}

__STATIC_FORCEINLINE void int_unlock_local(uint32_t pri)
{
    int_unlock(pri);
}

#endif

#ifdef __NuttX__
#include "arch/irq.h"
#endif

__STATIC_FORCEINLINE int in_isr(void)
{
#ifdef __NuttX__
    return (int)up_interrupt_context();
#else
#ifdef __ARM_ARCH_ISA_ARM
    uint32_t mode = __get_mode();
    return mode != CPSR_M_USR && mode != CPSR_M_SYS;
#else
    return __get_IPSR() != 0;
#endif
#endif
}

#include "system_utils.h"
#endif

#ifdef __cplusplus
}
#endif

#endif
