/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "plat_types.h"
#include "hal_gpio.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "crc_c.h"
#include "hal_timer.h"
#include "isp_uart_def.h"
#include "isp_input_api.h"
#include "hal_gpio.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "hal_location.h"
#include <string.h>
#include "crc_c.h"
#include "cmsis_os.h"

#define UART_DMA_BUFFER_SIZE    512
#define UART_HEADER             0xAA
#define USE_UART_ID             HAL_UART_ID_2
// #define ISP_UART_USE_DMA

SRAM_BSS_LOC static char uart_dma_buf[UART_DMA_BUFFER_SIZE];
SRAM_BSS_LOC static uint8_t send_buff[64];
static osThreadId uart_task_id = NULL;

// uart mailbox
#define UART_MAILBOX_NUM   10
osMailQDef (uart_mailbox, UART_MAILBOX_NUM, UART_MESSAGE_BLOCK_T);
static osMailQId uart_mailbox = NULL;
static uint8_t uart_mailbox_cnt = 0;

struct HAL_UART_CFG_T g_uart_cfg = {
    // used for tgdb cli console
    .parity = HAL_UART_PARITY_NONE,
    .stop = HAL_UART_STOP_BITS_1,
    .data = HAL_UART_DATA_BITS_8,
    .flow = HAL_UART_FLOW_CONTROL_NONE,
    .tx_level = HAL_UART_FIFO_LEVEL_1_2,
    .rx_level = HAL_UART_FIFO_LEVEL_1_4, ///< other fifo_level may works
    .baud = 115200,
#ifdef ISP_UART_USE_DMA
    .dma_rx = true,
    .dma_tx = true,
#else
    .dma_rx = false,
    .dma_tx = false,
#endif
    .dma_rx_stop_on_err = false,
};

static ISP_UART_HANDLER handler = NULL;

/*******************************************************************
** Mailbox operation
*********************************************************************/
static int uart_mailbox_init(void)
{
    TRACE(0,"uart_slave_mailbox_init");
    uart_mailbox = osMailCreate(osMailQ(uart_mailbox), NULL);
    if (uart_mailbox == NULL)  {
        TRACE(0, "Failed to Create uart_slave_mailbox\n");
        return -1;
    }
    return 0;
}

int uart_mailbox_put(UART_MESSAGE_BLOCK_T *msg_src)
{
    osStatus status;
    UART_MESSAGE_BLOCK_T *msg_p = NULL;

    msg_p = (UART_MESSAGE_BLOCK_T *)osMailAlloc(uart_mailbox, 0);
    if (!msg_p) {
        TRACE(0,"uart_mailbox Alloc fail,return!!! uart_mailbox_cnt %d", uart_mailbox_cnt);
        return 0;
    }
    msg_p->cmd = msg_src->cmd;
    msg_p->param_len = msg_src->param_len;
    if (msg_src->param_len > 0) {
        memcpy(msg_p->param, msg_src->param, msg_src->param_len);
    }
    status = osMailPut(uart_mailbox, msg_p);
    if (osOK == status) {
        uart_mailbox_cnt++;
    }
    return (int)status;
}

int uart_mailbox_free(UART_MESSAGE_BLOCK_T* msg_p)
{
    osStatus status;
    status = osMailFree(uart_mailbox, msg_p);
    if (osOK == status)
        uart_mailbox_cnt--;
    return (int)status;
}

int uart_mailbox_get(UART_MESSAGE_BLOCK_T** msg_p)
{
    osEvent evt;
    evt = osMailGet(uart_mailbox, osWaitForever); // osWaitForever
    if (evt.status == osEventMail) {
        *msg_p = (UART_MESSAGE_BLOCK_T *)evt.value.p;
        return 0;
    }
    return -1;
}

int isp_uart_send_packet_data(uint8_t cmd, uint8_t* data, uint32_t len)
{
    return 0;
}

void uart_send_data(const void *buf, int len)
{
    if (!g_uart_cfg.dma_tx) {
        int i;
        for (i = 0; i < len; i++) {
            hal_uart_blocked_putc(USE_UART_ID, *((char *)buf + i));
        }
    } else {
        hal_uart_dma_send(USE_UART_ID, (const unsigned char *)buf, len, NULL, NULL);
    }
}

static void set_uart_iomux(enum HAL_UART_ID_T uartId)
{
    if (uartId > HAL_UART_ID_QTY) {
        TRACE(0, "%s %d not support!\r\n", __func__, uartId);
        return;
    }
    if (uartId == HAL_UART_ID_0) {
        hal_iomux_set_uart0();
    }
    if (uartId == HAL_UART_ID_1) {
        hal_iomux_set_uart1();
    }

    if (uartId == HAL_UART_ID_2) {
        hal_iomux_set_uart2();
    }
}

#ifdef ISP_UART_USE_DMA
static void uart_rx_start(void)
{
    struct HAL_DMA_DESC_T dmaDescRx;
    unsigned int descCnt;
    union HAL_UART_IRQ_T mask;

    mask.reg = 0;
    mask.BE = 0;
    mask.FE = 0;
    mask.OE = 0;
    mask.PE = 0;
    mask.RT = 1;
    descCnt = 1;
    hal_uart_dma_recv_mask(USE_UART_ID, (uint8_t *)uart_dma_buf, UART_DMA_BUFFER_SIZE, &dmaDescRx, &descCnt, &mask);
}

static void uart_dma_rx_handler(unsigned int xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    MAIL_MESSAGE_BLOCK_T msg_p;
    if (dma_error != 0 || xfer_size == 0) {
        TRACE(0, "dma error: %d, xfer_size: %d\r\n", dma_error, xfer_size);
        return;
    }

    uint8_t len =  xfer_size >= 64 ? 64 : xfer_size;

    TRACE(0, "%s len %d  %d", __func__, xfer_size, len);
    DUMP8("%02x, ", uart_dma_buf, xfer_size);

    msg_p.cmd = (uint8_t)CMD_UART_REC_DATA;
    msg_p.param_len =  len;
    memcpy(&msg_p.param[0], uart_dma_buf, msg_p.param_len);

    isp_mailbox_put(&msg_p);

    uart_rx_start();
}
#endif

// send 0xaa + crc(2) + len + cmd + data(n)
int uart_send_packet_data(unsigned char cmd, unsigned char* data, unsigned int len)
{
    uint8_t i = 0;
    uint16_t crc16 = 0;

    if (len > 60) return -1;

    send_buff[i++] = UART_HEADER;
    send_buff[i++] = (uint8_t)(crc16 & 0xff);           // CRC
    send_buff[i++] = (uint8_t)((crc16 >> 8) & 0xff);    // CRC
    send_buff[i++] = (len + 1);
    send_buff[i++] = cmd;
    memcpy(&send_buff[i], data, len);

    crc16 = _crc16(0, &send_buff[4],  (len + 1));
    send_buff[1] = (uint8_t)(crc16 & 0xff);         // CRC
    send_buff[2] = (uint8_t)((crc16 >> 8) & 0xff);  // CRC

    TRACE(0, "%s cmd %02x, len %d crc %04x", __func__, cmd, len, crc16);

    uart_send_data(send_buff, i + len);
}

void isp_uart_send_start_video(uint16_t time)
{
    uint8_t data_buff[] = {0x01, 0x0a, 0x00, 0x05, 0xa0, 0x00, 0x0a, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00};
    if (time) {
        data_buff[5] = (uint8_t)(time >> 8);
        data_buff[6] = (uint8_t)(time);
    }

    uart_send_packet_data(0x10, data_buff, sizeof(data_buff));
}

void isp_uart_send_start_photo(void)
{
    uint8_t data_buff[] = {0x00, 0x0a, 0x00, 0x05, 0xa0, 0x00, 0x01, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00};

    uart_send_packet_data(0x11, data_buff, sizeof(data_buff));
}

void isp_uart_notify_retry(uint32_t counter)
{
    uint8_t data_buff[4];

    memcpy(data_buff, (uint8_t *)&counter, sizeof(uint32_t));
    uart_send_packet_data(0x02, data_buff, (sizeof(uint32_t)));
}

static void uart_task(void const *param)
{
    while (1) {
        UART_MESSAGE_BLOCK_T *msg_p = NULL;
        if (!uart_mailbox_get(msg_p)) {
            switch (msg_p->cmd) {
            case ISP_UART_CMD_DATA_RETRY:
                TRACE_IMM(0, "uart rec data: %d", msg_p->param_len);
                if (msg_p->param_len == 4) {
                    uint32_t retry_cnt = *(uint32_t *)msg_p->param;
                    TRACE_IMM(0, "retry_cnt: %d", retry_cnt);
                    isp_uart_notify_retry(retry_cnt);
                }
                break;
            default:
                break;
            }
            uart_mailbox_free(msg_p);
        }
    }
}

int isp_uart_init(ISP_UART_HANDLER _handler)
{
    handler = _handler;
    set_uart_iomux(USE_UART_ID);
    hal_uart_open(USE_UART_ID, &g_uart_cfg);
#ifdef ISP_UART_USE_DMA
    hal_uart_irq_set_dma_handler(USE_UART_ID, uart_dma_rx_handler, NULL);
    uart_rx_start();
#endif
    //uart create mailbox
    uart_mailbox_init();
    //create process task
    osThreadAttr_t attr = {0};
    attr.stack_size = 8 * 1024;
    attr.priority = osPriorityNormal;
    attr.name = "uart_task";
    uart_task_id = osThreadNew((osThreadFunc_t)uart_task, NULL, &attr);
    if (uart_task_id == NULL) {
        TRACE(0, "Failed to create uart_task\r\n");
    }

}
