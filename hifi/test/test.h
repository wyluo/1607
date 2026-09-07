/*
 * test.h
 *
 *  Created on: 2021��4��7��
 *      Author: DELL
 */

#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "hal_trace.h"

void test_delay(int ms);
void test_delay_1s();
uint32_t get_dsp_timer_ms();
uint32_t dsp_ms_to_ticks(uint32_t v);
uint32_t dsp_ticks_to_ms(uint32_t v);

#define DIGITAL_REG(a)                        (*(volatile uint32_t *)(a))

//
int uart_test_putchar(void);
int uart_test_send(void);
void hal_cmu_module_init_state(void);
void test_stack(int*data);
void codec_test(void);
int codec_audio_i2s_dmaout_test(bool on);
int codec_audio_i2s_out_test(bool on);
//
int test_uart0_dma_init(void);
void test_uart0_send(const char*ptr);
void test_delay_1s();
void test_delay(int ms);
void last_cout(unsigned v);
//
int uart_putchar(int c);
void i2s_test(void);
void ipc_msg_tester(void);
void ipc_btc2sys_tester(void);
//
void test_read_tcm();
void print_registers();
void test_aco_timer();
void test_uart_loop(int loop,int interval);
void test_audio_flinger();

void test_dsp_timer();
void test_dsp_swintr();
void test_dsp_intr();
//
void test_watchdog(void);
void test_sram_cache();
void tdm_test(void);
void i2s_test(void);
void i2s_gate_test(void);
void btdrv_sw_trig_set_test(uint32_t tgt_clk, uint8_t trig_route);

//
void hw_slow_timer_periodic_test(void);
void hw_slow_timer_oneshot_test(void);
void hw_fast_timer1_periodic_test(void);
void hw_fast_timer1_oneshot_test(void);
void hw_fast_timer2_periodic_test(void);
void hw_fast_timer2_oneshot_test(void);
void hw_timer_test(void);
void test_delay(int ms);
uint32_t get_dsp_timer_ms();
void hal_ipc_notify_sys_bth(void);
void hal_ipc_notify_sys_btc(void);

/* adda loop test */
void internal_codec_test_adda_loop(void);

void test_speech_algo_loop(void);

int main_freertos(void);
int xt_exception_handle_init(void);
int dsp_hifi_msg_test(void);
bool sbc_test(void);

#ifdef MBW_TEST
void mbw_test(void);
#endif

#ifdef COREMARK_TEST
void coremark_test(void);
#endif

#ifdef TEST_BENCH_MARK
void dhry_main (int argc, char *argv[]);
#endif

#ifdef TEST_HIFI_NNLIB
void test_hifi_nnlib(void);
#endif

#ifdef TEST_HIFI_DSPLIB
void test_hifi_dsplib(void);
#endif
