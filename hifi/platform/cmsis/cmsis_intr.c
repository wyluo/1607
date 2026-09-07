/*
 * cmsis_intr.c
 *
 *  Created on: 2024
 *      Author: DELL
 */
#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>

uint32_t int_lock_global(void)
{
    return xthal_disable_interrupts();
}

void int_unlock_global(uint32_t pri)
{
    xthal_restore_interrupts(pri);
}
