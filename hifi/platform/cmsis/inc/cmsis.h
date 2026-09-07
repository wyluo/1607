/* mbed Microcontroller Library - CMSIS
 * Copyright (C) 2009-2011 ARM Limited. All rights reserved.
 *
 * A generic CMSIS include header, pulling in LPC11U24 specifics
 */

#ifndef MBED_CMSIS_H
#define MBED_CMSIS_H
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_addr_map.h"
#include _TO_STRING(CONCAT_SUFFIX(CHIP_ID_LITERAL, h))
#include "cmsis_nvic.h"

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
#define NVIC_USER_IRQ_OFFSET                7
#define NVIC_NUM_VECTORS                    (XCHAL_EXCCAUSE_NUM)
#endif

#define __DMB()                             XT_MEMW()
#define __DSB()                             XT_MEMW()
#define __ISB()                             XT_ISYNC()

#ifndef __ASSEMBLER__

uint32_t int_lock_global(void);
void int_unlock_global(uint32_t pri);

static inline uint32_t int_lock(void)
{
    return int_lock_global();
}

static inline void int_unlock(uint32_t pri)
{
    int_unlock_global(pri);
}

static inline uint32_t int_lock_local(void)
{
    return int_lock();
}

static inline void int_unlock_local(uint32_t pri)
{
    int_unlock(pri);
}

static inline uint32_t int_lock_smp_com(void)
{
    return int_lock();
}

static inline void int_unlock_smp_com(uint32_t pri)
{
    int_unlock(pri);
}

static inline int in_isr(void)
{
    return 0;
}

#endif

#ifdef __cplusplus
}
#endif

#endif
