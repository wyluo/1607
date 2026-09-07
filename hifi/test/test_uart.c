/*
 * test_uart.c
 *
 *  Created on: 2021-01-29
 *      Author: DELL
 */

#include "hal_timer.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include <string.h>
#include <stdio.h>
#include "test.h"
#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>
//
#define TRACE_BAUD_RATE                 (921600)
//
int uart_test_putchar(void)
{
    const struct HAL_UART_CFG_T uart_cfg = {
        .parity = HAL_UART_PARITY_NONE,
        .stop = HAL_UART_STOP_BITS_1,
        .data = HAL_UART_DATA_BITS_8,
        .flow = HAL_UART_FLOW_CONTROL_NONE,//HAL_UART_FLOW_CONTROL_RTSCTS,
        .tx_level = HAL_UART_FIFO_LEVEL_1_2,
        .rx_level = HAL_UART_FIFO_LEVEL_1_2,
        .clk_div = HAL_UART_CLK_DIV_DEFAULT,
        .baud = TRACE_BAUD_RATE,
        .dma_rx = false,
        .dma_tx = false,
        .dma_rx_stop_on_err = false,
    };
    int ret;
    enum HAL_UART_ID_T uart_id = HAL_UART_ID_0;
    const char * data = "uart_test_putchar\n  ";
    int size = strlen(data);
    ret = hal_uart_open(uart_id, &uart_cfg);
    if (ret) {
        return ret;
    }
    //sw intr trigger
    //xthal_interrupt_trigger(3);
    //while(1)    ;
    unsigned char cc=0;
    while(1){
        hal_uart_blocked_putc(uart_id,'0'+cc++%10);
        uint8_t i;
        for (i=0; i<size; i++){
            hal_uart_blocked_putc(uart_id, data[i]);
        }
        //hal_sys_timer_delay(MS_TO_TICKS(200));
        test_delay_1s();
    }
    return 0;
}

int uart_test_send(void)
{
    const struct HAL_UART_CFG_T uart_cfg = {
        .parity = HAL_UART_PARITY_NONE,
        .stop = HAL_UART_STOP_BITS_1,
        .data = HAL_UART_DATA_BITS_8,
        .flow = HAL_UART_FLOW_CONTROL_NONE,//HAL_UART_FLOW_CONTROL_RTSCTS,
        .tx_level = HAL_UART_FIFO_LEVEL_1_2,
        .rx_level = HAL_UART_FIFO_LEVEL_1_2,
        .clk_div = HAL_UART_CLK_DIV_DEFAULT,
        .baud = TRACE_BAUD_RATE,
        .dma_rx = true,
        .dma_tx = true,
        .dma_rx_stop_on_err = false,
    };
    int ret;
    enum HAL_UART_ID_T uart_id = HAL_UART_ID_0;
    static char test_str[] = "00000000_uart_test_send\n  ";
    ret = hal_uart_open(uart_id, &uart_cfg);
    if (ret) {
        return ret;
    }
    unsigned int cc=0;
    int len = strlen(test_str);
    while(1){
        //TRACE(0, "uart test %d", cnt++);
        int n= sprintf(0, test_str,"%08x",cc++);
        test_str[n]='_';
        xthal_dcache_region_writeback(test_str,len);
        //hal_uart_dma_send(uart_id, (const uint8_t *)&cc, 4, NULL, NULL);
        hal_uart_dma_send(uart_id, (const uint8_t *)test_str, len, NULL, NULL);
        //hal_sys_timer_delay(MS_TO_TICKS(1000));
        test_delay_1s();
    }
    return 0;
}
int uart_test_putchar_init(void)
{
    static const struct HAL_UART_CFG_T uart_cfg = {
        .parity = HAL_UART_PARITY_NONE,
        .stop = HAL_UART_STOP_BITS_1,
        .data = HAL_UART_DATA_BITS_8,
        .flow = HAL_UART_FLOW_CONTROL_NONE,//HAL_UART_FLOW_CONTROL_RTSCTS,
        .tx_level = HAL_UART_FIFO_LEVEL_1_2,
        .rx_level = HAL_UART_FIFO_LEVEL_1_2,
        .clk_div = HAL_UART_CLK_DIV_DEFAULT,
        .baud = TRACE_BAUD_RATE,
        .dma_rx = false,
        .dma_tx = false,
        .dma_rx_stop_on_err = false,
    };
    int ret;
    enum HAL_UART_ID_T uart_id = HAL_UART_ID_0;
    //char * test_buf = "UART putchar  ";

    ret = hal_uart_open(uart_id, &uart_cfg);
    if (ret) {
        return ret;
    }

    return 0;
}

struct HAL_DMA_DESC_T desc_test[2];
uint32_t desc_cnt_test = 2;
#include "hal_cmu.h"
volatile uint32_t uart0_dma_step = 0;
int test_uart0_dma_init(void)
{
    static const struct HAL_UART_CFG_T uart_cfg = {
        .parity = HAL_UART_PARITY_NONE,
        .stop = HAL_UART_STOP_BITS_1,
        .data = HAL_UART_DATA_BITS_8,
        .flow = HAL_UART_FLOW_CONTROL_NONE,//HAL_UART_FLOW_CONTROL_RTSCTS,
        .tx_level = HAL_UART_FIFO_LEVEL_1_2,
        .rx_level = HAL_UART_FIFO_LEVEL_1_2,
        .clk_div = HAL_UART_CLK_DIV_DEFAULT,
        .baud = TRACE_BAUD_RATE,
        .dma_rx = false,
        .dma_tx = true,
        .dma_rx_stop_on_err = false,
    };
    hal_cmu_simu_set_val(0xaaaaaa01);
    int ret;
    enum HAL_UART_ID_T uart_id = HAL_UART_ID_0;
    const char *test_str = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
   // uint32_t cnt = 0;
    ret = hal_uart_open(uart_id, &uart_cfg);
    if (ret) {
        return ret;
    }
    hal_cmu_simu_set_val(0xaaaaaa02);
    while(1){
        int ret2 = 0;
        //TRACE(0, "uart test %d", cnt++);
        ret2 = hal_uart_dma_send(uart_id, (const uint8_t *)test_str, 24, desc_test, &desc_cnt_test);
  //      hal_cmu_simu_set_val(ret2);
        TRACE(0, "ret2 %d", ret2);
        test_delay_1s();
        test_delay_1s();
 //       test_delay_1s();
 //       test_delay_1s();
 //       test_delay_1s();

        //TRACE(0, "ret2 %d", ret2);
    //test_uart0_send("test_uart0_dma_init\n");
    }
    return 0;
}

void test_uart0_send(const char*ptr){
    int size = strlen(ptr)+1;
    hal_uart_dma_send(HAL_UART_ID_0, (const uint8_t *)ptr, size, NULL, NULL);
    //test_delay(100);
}

void test_uart_loop(int loop,int interval){
    TRACE(0, "%s(loop=%d,interval=%d)\n",__FUNCTION__,loop,interval);
    int i=0;
    for(i=0;i<loop;i++){
        TRACE(0, "[%d],TRACE(0, %d)\n",__LINE__,i);
        test_delay(interval);
    }
}
