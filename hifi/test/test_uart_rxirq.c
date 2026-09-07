/*
 * test_uart_rxirq.c
 *
 *  Created on: 2021.07.29
 *      Author: DELL
 */
#include "hal_timer.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "hal_dma.h"
#include <stdbool.h>
#include <stdio.h>
#include "test.h"
#include "hal_iomux.h"
//
#include "hal_ipc_rmt_trace_sender.h"
#include "string.h"
#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>
#include "cmsis_nvic.h"
//
#define IMX  0x50060050 //1C0
//
struct UART_T *UART0 = (struct UART_T *)UART0_BASE;

//
char data[512] = "uart_test_rxirq\n";
char buf[512] = {0};
uint16_t num = 0, k=0;
#if 0
void uart0_senddata(uint8_t byte)
{
    UART0->UARTDR = byte;

    while(!(UART0->UARTFR & UARTFR_TXFE));
}

uint16_t uart0_receivedata(void)
{
    uint16_t dbyte;

    while(UART0->UARTFR & UARTFR_RXFE);

    dbyte = UART0->UARTDR & 0xFF;
    dbyte = dbyte | (UART0->UARTDR & 0xFF00);

    return dbyte;
}
#endif
void uart0_intertest(enum HAL_UART_ID_T id, union HAL_UART_IRQ_T status)
{
    if(status.RX && (id == HAL_UART_ID_0)){
        buf[num] = hal_uart_getc(id);
        buf[num + 1] = hal_uart_getc(id);
        num = (num + 2) % 512;
    }
}

uint32_t m = 0;

int uartO_int_test(void)
{
    //fpga uart0 RX pin enable
    *(uint32_t *)IMX = 0x1c0;
    //UART0_IRQn -- irq number = 7+7
    const struct HAL_UART_CFG_T uart_cfg = {
        .parity = HAL_UART_PARITY_NONE,
        .stop = HAL_UART_STOP_BITS_1,
        .data = HAL_UART_DATA_BITS_8,
        .flow = HAL_UART_FLOW_CONTROL_NONE,//HAL_UART_FLOW_CONTROL_RTSCTS,
        .tx_level = HAL_UART_FIFO_LEVEL_1_8,//HAL_UART_FIFO_LEVEL_1_2,
        .rx_level = HAL_UART_FIFO_LEVEL_1_8,//HAL_UART_FIFO_LEVEL_1_2,
        .clk_div = HAL_UART_CLK_DIV_DEFAULT,
        .baud = 921600,
        .dma_rx = false,
        .dma_tx = false,
        .dma_rx_stop_on_err = false,
    };
    int ret;

    enum HAL_UART_ID_T uart_id = HAL_UART_ID_0;

    hal_uart_close(uart_id);

    ret = hal_uart_open(uart_id, &uart_cfg);
    if (ret) {
        return ret;
    }
    //register irq handle
    hal_uart_irq_set_handler(uart_id, uart0_intertest);
    //only enable rx interrupt
    union HAL_UART_IRQ_T mask = { .RX = 1, };
    hal_uart_irq_set_mask(uart_id, mask);

    for(m = 0; m < strlen(data); m++ )
        hal_uart_putc(uart_id, data[m]);

    while(1){
        if(k < num){
            hal_uart_putc(uart_id, buf[k]);
            //hal_uart_putc(uart_id, k);
            k = (k + 1) % 512;
        }else{
            //wait for rx data
            hal_sys_timer_delay(1000);
        }
    }
    return 0;
}

