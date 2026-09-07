/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include <nuttx/config.h>
#include "cmsis_os.h"
#include "cmsis.h"
#include "fcntl.h"
#include "strings.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include "nuttx/irq.h"
#include <time.h>
#include "hal_sleep.h"
#include "hal_iomux.h"
#include "hal_location.h"

#if (defined(AUDMA_BASE) || defined(DMA0_BASE)) && !defined(NO_UART_DMA)
#define UART_DMA_ENABLE
#endif

int nuttx_uart_open(uint8_t port_id, uint32_t bandrate, bool dma_enable, uint8_t flow)
{
    struct HAL_UART_CFG_T uart_cfg = {
      .parity = HAL_UART_PARITY_NONE,
      .stop = HAL_UART_STOP_BITS_1,
      .data = HAL_UART_DATA_BITS_8,
      .flow = (enum HAL_UART_FLOW_CONTROL_T)flow,
      .tx_level = HAL_UART_FIFO_LEVEL_1_2,
      .rx_level = HAL_UART_FIFO_LEVEL_1_2,
      .clk_div = HAL_UART_CLK_DIV_DEFAULT,
      .baud = bandrate,
      .dma_rx = dma_enable,
      .dma_tx = dma_enable,
      .dma_rx_stop_on_err = false,
    };
    if (port_id == 0)
        hal_iomux_set_uart0();
    else if (port_id == 1)
        hal_iomux_set_uart1();
    else if (port_id == 2)
        hal_iomux_set_uart2();
    return hal_uart_open((enum HAL_UART_ID_T)port_id, &uart_cfg);
}

int nuttx_uart_change_baudrate(uint8_t port_id,uint32_t rate)
{
    int ret = 0;
    ret = hal_uart_change_baud_rate((enum HAL_UART_ID_T)port_id,rate);
    return ret;
}

int nuttx_uart_enable_txirq(uint8_t port_id, bool isEnable)
{
    union HAL_UART_IRQ_T mask = hal_uart_irq_get_mask((enum HAL_UART_ID_T)port_id);
    if (isEnable)
        mask.TX = 1;
    else
        mask.TX = 0;
    hal_uart_irq_set_mask((enum HAL_UART_ID_T)port_id, mask);
    return 0;
}

int nuttx_uart_enable_rxirq(uint8_t port_id, bool isEnable)
{
    union HAL_UART_IRQ_T mask = hal_uart_irq_get_mask((enum HAL_UART_ID_T)port_id);
    if (isEnable)
    {
        mask.RX = 1;
        mask.RT = 1;
        mask.BE = 1;
    }
    else
    {
        mask.RX = 0;
        mask.RT = 0;
        mask.BE = 1;
    }
    hal_uart_irq_set_mask((enum HAL_UART_ID_T)port_id, mask);
    return 0;
}

int nuttx_uart_close(uint8_t port_id)
{
	return hal_uart_close((enum HAL_UART_ID_T)port_id);
}

typedef void (*nuttx_uart_irq_handler_t)(uint8_t port_id, uint32_t status);

void nuttx_uart_irq_set_handler(uint8_t port_id, nuttx_uart_irq_handler_t irqhandler)
{
	hal_uart_irq_set_handler((enum HAL_UART_ID_T)port_id,(HAL_UART_IRQ_HANDLER_T)irqhandler);
}

int nuttx_uart_output(const unsigned char *buf, unsigned int buf_len)
{
	return hal_trace_output(buf,buf_len);
}

int nuttx_uart_dma_send(uint8_t  port_id, const uint8_t *buf, uint32_t len)
{
#ifndef UART_DMA_ENABLE
    return -1;
#else
    return hal_uart_dma_send((enum HAL_UART_ID_T)port_id,buf,len,NULL,NULL);
#endif
}

uint32_t nuttx_uart_stop_dma_send(uint8_t  port_id)
{
#ifndef UART_DMA_ENABLE
    return -1;
#else
    return hal_uart_stop_dma_send((enum HAL_UART_ID_T)port_id);
#endif
}

uint32_t nuttx_uart_rx_dma_stop(uint8_t  port_id)
{
#ifndef UART_DMA_ENABLE
    return -1;
#else
    union HAL_UART_IRQ_T mask;
    mask.reg = 0;
    uint32_t lock = int_lock();
    hal_uart_irq_set_mask((enum HAL_UART_ID_T)port_id, mask);
    hal_uart_stop_dma_recv((enum HAL_UART_ID_T)port_id);
    int_unlock(lock);
#endif
	return 0;
}

SRAM_BSS_LOC static struct HAL_DMA_DESC_T dma_desc_rx[3][20];
#define CACHE_2_UNCACHE(addr) \
    ((unsigned char *)((unsigned int)addr & ~(0x04000000)))

uint32_t nuttx_uart_rx_dma_start(uint8_t  port_id, uint8_t *rx_buffer, uint32_t buff_len, uint32_t *desc_cnt)
{
#ifndef UART_DMA_ENABLE
    return -1;
#else
    uint32_t desc_count = 20;
    union HAL_UART_IRQ_T mask;
    mask.reg = 0;
    mask.RT = 1;
    mask.BE = 0;
    mask.FE = 0;
    mask.OE = 0;
    mask.PE = 0;
    return hal_uart_dma_recv_mask_stream((enum HAL_UART_ID_T)port_id, CACHE_2_UNCACHE(rx_buffer), buff_len, dma_desc_rx[port_id], &desc_count, &mask, buff_len/2);
    //return hal_uart_dma_recv_mask((enum HAL_UART_ID_T)port_id, CACHE_2_UNCACHE(rx_buffer), buff_len, &dma_desc_rx, desc_cnt, &mask);
#endif
}

typedef void (*nuttx_uart_rxdma_handler_t)(uint32_t xfer_size, int dma_error, uint8_t status);
typedef void (*nuttx_uart_txdma_handler_t)(uint32_t xfer_size, int dma_error);
void hal_trace_set_rx_hander(HAL_UART_IRQ_RXDMA_HANDLER_T rxdma,uint8_t *rx_buffer, uint32_t buff_len);

void nuttx_uart_irq_set_dma_handler(uint8_t  port_id, nuttx_uart_rxdma_handler_t rxdma,nuttx_uart_txdma_handler_t txdma)
{
#ifndef UART_DMA_ENABLE
    return;
#else
    hal_uart_irq_set_dma_handler((enum HAL_UART_ID_T)port_id,(HAL_UART_IRQ_RXDMA_HANDLER_T)rxdma,(HAL_UART_IRQ_TXDMA_HANDLER_T)txdma);
#endif
}

void nuttx_uart_set_rx_handler(nuttx_uart_rxdma_handler_t rxdma,uint8_t *rx_buffer, uint32_t buff_len)
{
#if defined(CONFIG_BES_AUDIO_DUMP)
    hal_trace_set_rx_hander((HAL_UART_IRQ_RXDMA_HANDLER_T)rxdma,rx_buffer,buff_len);
#endif
}

bool nuttx_uart_txready(uint8_t  port_id)
{
	union HAL_UART_FLAG_T flag = hal_uart_get_flag((enum HAL_UART_ID_T)port_id);
	return (flag.TXFF == 0);
}

bool nuttx_uart_txempty(uint8_t  port_id)
{
	union HAL_UART_FLAG_T flag = hal_uart_get_flag((enum HAL_UART_ID_T)port_id);
	return (flag.TXFE == 1);
}

bool nuttx_uart_rxavailable(uint8_t  port_id)
{
	union HAL_UART_FLAG_T flag = hal_uart_get_flag((enum HAL_UART_ID_T)port_id);
	return (flag.RXFE == 0);
}

void nuttx_serialout(uint8_t  port_id, uint32_t data)
{
	hal_uart_blocked_putc((enum HAL_UART_ID_T)port_id, (uint8_t)data);
}

int nuttx_serial_receive(uint8_t  port_id, uint32_t *status)
{
	uint8_t c = hal_uart_getc((enum HAL_UART_ID_T)port_id);
	union HAL_UART_STATUS_T s = hal_uart_get_status((enum HAL_UART_ID_T)port_id);
	*status = s.reg;
	return (int)c;
}

