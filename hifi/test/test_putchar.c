/*
 * test_putchar.c
 *
 *  Created on: 2021Äê2ÔÂ4ÈÕ
 *      Author: DELL
 */
#include <stdint.h>
#include "hal_uart.h"
//#include <stdio.h>
int uart_putchar(int c){
    hal_uart_blocked_putc(HAL_UART_ID_0, c);
    return c;
}

#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>

#define SYS_TICKS_FREQ (48000000)
//#define SYS_TICKS_FREQ (52000000)
//#define SYS_TICKS_FREQ (1000000)
#define __MS_TO_SYS_TICKS(ms)           ((ms) * ((uint32_t)SYS_TICKS_FREQ / 1000))
#define __DSP_TICKS_TO_MS(ticks)         (uint32_t)((uint64_t)(ticks) * 1000/((uint32_t)SYS_TICKS_FREQ))

void test_delay_tick(uint32_t ticks)
{
    uint32_t start = xthal_get_ccount();
    while (xthal_get_ccount() - start < ticks);
}

uint32_t get_dsp_timer_ms(){
    uint32_t ticks = xthal_get_ccount();
    return __DSP_TICKS_TO_MS(ticks);
}
uint32_t dsp_ms_to_ticks(uint32_t v){
    return __MS_TO_SYS_TICKS(v);
}
uint32_t dsp_ticks_to_ms(uint32_t v){
    return __DSP_TICKS_TO_MS(v);
}

void test_delay(int ms){
    test_delay_tick(__MS_TO_SYS_TICKS(ms));
}

void test_delay_1s()
{
    test_delay(1000);
}

