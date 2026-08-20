/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#include "cmsis.h"
#include "plat_types.h"
#include "cmsis_os.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "bthci_io.h"
#include "bthci_uart_io.h"
#include "bthci_debug.h"
#include "errno.h"

#define BTHCI_UART_ID (HAL_UART_ID_1)

#ifndef HCI_UART_BAUD_RATE
#define HCI_UART_BAUD_RATE (1500000)
#endif
osSemaphoreDef(hci_uart_rx_semaphore);
osSemaphoreId hci_uart_rx_semaphore_id;
osSemaphoreDef(hci_uart_tx_semaphore);
osSemaphoreId hci_uart_tx_semaphore_id;

#ifdef BTHCI_DEBUG
#define UART_RX_BUF_SIZE (2048*2)
#else
#define UART_RX_BUF_SIZE (2048*2)
#endif

#define UART_RX_CNT       (2)
uint8_t uart_dma_rx_buffer[UART_RX_BUF_SIZE];
static struct HAL_DMA_DESC_T uart_rx_desc[UART_RX_CNT];

static uint32_t uart_rx_rpos;
static uint32_t uart_rx_wpos;

static void hci_uart_rx_process(void)
{
    uint32_t rx_size;
    uint32_t rpos, wpos;
    uint32_t len;
    uint32_t available_len = bthci_btc_queue_available_len();
    if (hci_uart_rx_semaphore_id) {
        rpos = uart_rx_rpos;
        wpos = hal_uart_get_dma_recv_addr(BTHCI_UART_ID) - (uint32_t)uart_dma_rx_buffer;

        // BT_HCI_TRACE(0, "rpos:%d, wpos:%d, available_len:%d", rpos, wpos, available_len);

        if ((wpos >= sizeof(uart_dma_rx_buffer)) || (wpos == rpos)) {
            rx_size = 0;
        } else {
            if (wpos > rpos) {
                rx_size = wpos - rpos;
                // } else if (wpos == rpos) {
                //     rx_size = sizeof(uart_dma_rx_buffer);
            } else {
                rx_size = sizeof(uart_dma_rx_buffer) + wpos - rpos;
            }
            if (rx_size > available_len) {
                rx_size = available_len;
            }
        }

        if (rx_size) {
            uart_rx_rpos += rx_size;
            if (uart_rx_rpos >= sizeof(uart_dma_rx_buffer)) {
                uart_rx_rpos -= sizeof(uart_dma_rx_buffer);
            }
            uart_rx_wpos = wpos;

            if (wpos > rpos) {
                len = rx_size;
            } else {
                len = sizeof(uart_dma_rx_buffer) - rpos;
            }

            bthci_save_data_to_btc_queue(&uart_dma_rx_buffer[rpos], len);
            if (len < rx_size) {
                bthci_save_data_to_btc_queue(&uart_dma_rx_buffer[0], (rx_size - len));
            }
        }
    }
}

static void hci_uart_rx_handler(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    if (dma_error) {
        TRACE(0, "error: dma_error:%d", dma_error);
    } else if (status.BE || status.FE || status.OE || status.PE) {
        TRACE(0, "error: uart irq error. status:0x%x", status.reg);
        // uart irq erro should restore
        union HAL_UART_IRQ_T mask;
        mask.reg = 0;
        hal_uart_irq_set_mask(BTHCI_UART_ID, mask);
        hal_uart_stop_dma_recv(BTHCI_UART_ID);
        hal_uart_flush(BTHCI_UART_ID, 0);
        bthci_uart_rx_start();
    } else {
        hci_uart_rx_process();
    }
}

static void hci_uart_tx_done(uint32_t xfer_size, int dma_error)
{
    if (hci_uart_tx_semaphore_id) {
        // BT_HCI_TRACE(1, "uart: tx:%d done", xfer_size);
        osSemaphoreRelease(hci_uart_tx_semaphore_id);
    }
}

int hci_uart_rx_from_host(uint8_t *data, uint16_t length)
{
    return 0;
}

void bthci_uart_rx_stop(void)
{
    union HAL_UART_IRQ_T mask;
    uint32_t lock;

    lock = int_lock();
    mask.reg = 0;
    hal_uart_irq_set_mask(BTHCI_UART_ID, mask);
    hal_uart_stop_dma_recv(BTHCI_UART_ID);
    int_unlock(lock);
}

void bthci_uart_rx_start(void)
{
    int ret;
    uint32_t desc_cnt;
    union HAL_UART_IRQ_T uart_irq_mask;

    uint32_t lock = int_lock();

    uart_rx_rpos = 0;
    uart_rx_wpos = 0;

    if (uart_rx_rpos != uart_rx_wpos) {
        BT_HCI_TRACE(0, "lost frame. rpos:%d, wpos:%d", uart_rx_rpos, uart_rx_wpos);
    }

    int_unlock(lock);

    desc_cnt = UART_RX_CNT;

    uart_irq_mask.reg = 0;
    uart_irq_mask.BE = 1;
    uart_irq_mask.FE = 1;
    uart_irq_mask.OE = 1;
    uart_irq_mask.PE = 1;
    uart_irq_mask.RT = 1;

    ret = hal_uart_dma_recv_mask_stream(BTHCI_UART_ID, uart_dma_rx_buffer, UART_RX_BUF_SIZE, uart_rx_desc, &desc_cnt,
                                        &uart_irq_mask, UART_RX_BUF_SIZE / UART_RX_CNT);
    BT_HCI_TRACE(0, "uart start:%d", ret);
}
static bool uart_start = false;
static osMutexId_t uart_mutex;
static const osMutexAttr_t uart_mutex_attr = {
    "uart_mutex",
    osMutexRecursive | osMutexPrioInherit,
    NULL,
    0U
};

int hci_uart_send_to_host(unsigned char *buf, uint16_t len)
{
    osStatus_t status;

    if (uart_mutex) {
        status = osMutexAcquire(uart_mutex, osWaitForever);
        ASSERT(status == osOK, "%s,%d os err=%d", __func__, __LINE__, status);
    }
    if (uart_start == false)
        goto out;

    BT_HCI_TRACE(0, "btc2h dma send");
    hal_uart_dma_send(BTHCI_UART_ID, buf, len, NULL, NULL);
    if (hci_uart_tx_semaphore_id) {
        osSemaphoreWait(hci_uart_tx_semaphore_id, osWaitForever);
    } else {
        osDelay(200);
    }
out:
    if (uart_mutex) {
        status = osMutexRelease(uart_mutex);
        ASSERT(status == osOK, "hci_uart_send_to_host release failed,%d", status);
    }
    return len;
}

int bthci_uart_io_init(void)
{
    struct HAL_UART_CFG_T uart_cfg;
    union HAL_UART_IRQ_T uart_irq_mask;

    if (uart_mutex == NULL) {
        uart_mutex = osMutexNew(&uart_mutex_attr);
        ASSERT(uart_mutex != NULL, "%s,%d", __func__, __LINE__);
    }

    if (BTHCI_UART_ID == HAL_UART_ID_0) {
        hal_iomux_set_uart0();
    }
#ifdef UART1_BASE
    else if (BTHCI_UART_ID == HAL_UART_ID_1) {
        hal_iomux_set_uart1();
    }
#endif
#ifdef UART2_BASE
    else if (BTHCI_UART_ID == HAL_UART_ID_2) {
        hal_iomux_set_uart2();
    }
#endif

    uart_cfg.parity = HAL_UART_PARITY_NONE,
    uart_cfg.stop = HAL_UART_STOP_BITS_1,
    uart_cfg.data = HAL_UART_DATA_BITS_8,
#ifdef HCI_UART_USE_CTSRTS
    uart_cfg.flow = HAL_UART_FLOW_CONTROL_RTSCTS,
#else
    uart_cfg.flow = HAL_UART_FLOW_CONTROL_NONE,
#endif
    uart_cfg.tx_level = HAL_UART_FIFO_LEVEL_1_2,
    uart_cfg.rx_level = HAL_UART_FIFO_LEVEL_1_4,
    uart_cfg.baud = HCI_UART_BAUD_RATE,
    uart_cfg.dma_rx = true,
    uart_cfg.dma_tx = true,
    uart_cfg.dma_rx_stop_on_err = false;

    hal_uart_irq_set_dma_handler(BTHCI_UART_ID, hci_uart_rx_handler, hci_uart_tx_done);
    hal_uart_open(BTHCI_UART_ID, &uart_cfg);

    uart_irq_mask.reg = 0;
    uart_irq_mask.BE = 1;
    uart_irq_mask.FE = 1;
    uart_irq_mask.OE = 1;
    uart_irq_mask.PE = 1;
    uart_irq_mask.RT = 1;
    hal_uart_irq_set_mask(BTHCI_UART_ID, uart_irq_mask);

    if (!hci_uart_rx_semaphore_id) {
        hci_uart_rx_semaphore_id = osSemaphoreCreate(osSemaphore(hci_uart_rx_semaphore), 0);
        if (hci_uart_rx_semaphore_id == NULL) {
            TRACE(0, "create hci_uart_rx_semaphore_id fail\n");
            return -EINVAL;
        }
    }
    if (!hci_uart_tx_semaphore_id) {
        hci_uart_tx_semaphore_id = osSemaphoreCreate(osSemaphore(hci_uart_tx_semaphore), 0);
        if (hci_uart_tx_semaphore_id == NULL) {
            TRACE(0, "create hci_uart_tx_semaphore_id fail\n");
            return -EINVAL;
        }
    }

    while (osSemaphoreGetCount(hci_uart_tx_semaphore_id)) {
        osStatus_t status = osSemaphoreAcquire(hci_uart_tx_semaphore_id, 100);
        if (status != osOK) {
            TRACE(0, "reset hci_uart_tx_sema fail,%d", status);
            break;
        }
    }

    bthci_uart_rx_start();

    uart_start = true;

    return 0;
}

int bthci_uart_io_close(void)
{
    int ret;
    osStatus_t status;

    /* force release sema to avoid hci_uart_tx block the bthci_uart_io_close()*/
    osSemaphoreRelease(hci_uart_tx_semaphore_id);
    TRACE(1, "release hci_uart_tx_sema");

    if (uart_mutex) {
        status = osMutexAcquire(uart_mutex, osWaitForever);
        ASSERT(status == osOK, "%s,%d os err=%d", __func__, __LINE__, status);
    }
    uart_start = false;
    ret = hal_uart_close(BTHCI_UART_ID);
    if (uart_mutex) {
        status = osMutexRelease(uart_mutex);
        ASSERT(status == osOK, "hci_uart_send_to_host release failed,%d", status);
    }
    return ret;
}

void bthci_uart_register_io(void)
{
    bthci_io_t t_io = {0};

    t_io.io_init = bthci_uart_io_init;
    t_io.io_close = bthci_uart_io_close;
    t_io.rx_from_host = hci_uart_rx_from_host;
    t_io.send_to_host = hci_uart_send_to_host;
    hci_register_io(&t_io);
#ifdef BTHCI_H5_ENABLE
    hci_set_h5_enable(true);
#endif
}