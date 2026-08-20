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
#include "bthci_ble_test.h"
#include "bthci_debug.h"

#define BLE_TSET_UART_ID        (HAL_UART_ID_0)
#define BLE_TSET_UART_BAUD_RATE (921600)

osSemaphoreDef(ble_test_rx_semaphore);
static osSemaphoreId ble_test_rx_semaphore_id;
osSemaphoreDef(ble_test_tx_semaphore);
static osSemaphoreId ble_test_tx_semaphore_id;

#ifdef BTHCI_DEBUG
#define UART_RX_BUF_SIZE (2048)
#else
#define UART_RX_BUF_SIZE (2048)
#endif

#define UART_RX_CNT       (2)
static uint8_t uart_dma_rx_buffer[UART_RX_BUF_SIZE];
static struct HAL_DMA_DESC_T uart_rx_desc[UART_RX_CNT];

static uint32_t uart_rx_rpos;
static uint32_t uart_rx_wpos;

static void ble_test_uart_rx_start(void);

static void ble_test_uart_rx_process(void)
{
    uint32_t rx_size;
    uint32_t rpos, wpos;
    uint32_t len;
    uint32_t available_len = bthci_btc_queue_available_len();
    if (ble_test_rx_semaphore_id) {
        rpos = uart_rx_rpos;
        wpos = hal_uart_get_dma_recv_addr(BLE_TSET_UART_ID) - (uint32_t)uart_dma_rx_buffer;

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

static void ble_test_uart_rx_handler(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    if (dma_error) {
        BT_HCI_TRACE(0, "error: dma_error:%d", dma_error);
    } else if (status.BE || status.FE || status.OE || status.PE) {
        BT_HCI_TRACE(0, "error: uart irq error. status:0x%x", status.reg);
        // uart irq erro should restore
        union HAL_UART_IRQ_T mask;
        mask.reg = 0;
        hal_uart_irq_set_mask(BLE_TSET_UART_ID, mask);
        hal_uart_stop_dma_recv(BLE_TSET_UART_ID);
        hal_uart_flush(BLE_TSET_UART_ID, 0);
        ble_test_uart_rx_start();
    } else {
        ble_test_uart_rx_process();
    }
}

static void ble_test_uart_tx_done(uint32_t xfer_size, int dma_error)
{
    if (ble_test_tx_semaphore_id) {
        // BT_HCI_TRACE(1, "uart: tx:%d done", xfer_size);
        osSemaphoreRelease(ble_test_tx_semaphore_id);
    }
}

static void ble_test_uart_rx_start(void)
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

    ret = hal_uart_dma_recv_mask_stream(BLE_TSET_UART_ID, uart_dma_rx_buffer, UART_RX_BUF_SIZE, uart_rx_desc, &desc_cnt,
                                        &uart_irq_mask, UART_RX_BUF_SIZE / UART_RX_CNT);
    BT_HCI_TRACE(0, "uart start:%d", ret);
}

int ble_test_uart_send_to_cmw(unsigned char *buf, uint16_t len)
{
    // BT_HCI_TRACE(0, "ble_test_uart_send_to_cmw");
    hal_uart_dma_send(BLE_TSET_UART_ID, buf, len, NULL, NULL);
    if (ble_test_tx_semaphore_id) {
        osSemaphoreWait(ble_test_tx_semaphore_id, osWaitForever);
    } else {
        osDelay(200);
    }
    return len;
}

int ble_test_uart_open(void)
{
    struct HAL_UART_CFG_T uart_cfg;
    union HAL_UART_IRQ_T uart_irq_mask;

#if (DEBUG_PORT == 1) && (BLE_TSET_UART_ID == HAL_UART_ID_0)
    hal_trace_flush_output();
    hal_trace_close();
#endif

    if (BLE_TSET_UART_ID == HAL_UART_ID_0) {
        hal_iomux_set_uart0();
    }
#if UART1_BASE
    else if (BLE_TSET_UART_ID == HAL_UART_ID_1) {
        hal_iomux_set_uart1();
    }
#endif
#if UART2_BASE
    else if (BLE_TSET_UART_ID == HAL_UART_ID_2) {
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
    uart_cfg.baud = BLE_TSET_UART_BAUD_RATE,
    uart_cfg.dma_rx = true,
    uart_cfg.dma_tx = true,
    uart_cfg.dma_rx_stop_on_err = false;

    hal_uart_irq_set_dma_handler(BLE_TSET_UART_ID, ble_test_uart_rx_handler, ble_test_uart_tx_done);
    hal_uart_open(BLE_TSET_UART_ID, &uart_cfg);

    uart_irq_mask.reg = 0;
    uart_irq_mask.BE = 1;
    uart_irq_mask.FE = 1;
    uart_irq_mask.OE = 1;
    uart_irq_mask.PE = 1;
    uart_irq_mask.RT = 1;
    hal_uart_irq_set_mask(BLE_TSET_UART_ID, uart_irq_mask);


    ble_test_uart_rx_start();

    return 0;
}

int ble_test_uart_close(void)
{
    hal_uart_close(BLE_TSET_UART_ID);

#if (DEBUG_PORT == 1) && (BLE_TSET_UART_ID == HAL_UART_ID_0)
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#endif

    return 0;
}

void ble_test_env_init(void)
{
    if (!ble_test_rx_semaphore_id) {
        ble_test_rx_semaphore_id = osSemaphoreCreate(osSemaphore(ble_test_rx_semaphore), 0);
        if (ble_test_rx_semaphore_id == NULL) {
            TRACE(0, "create ble_test_rx_semaphore_id fail\n");
            return;
        }
    }
    if (!ble_test_tx_semaphore_id) {
        ble_test_tx_semaphore_id = osSemaphoreCreate(osSemaphore(ble_test_tx_semaphore), 0);
        if (ble_test_tx_semaphore_id == NULL) {
            TRACE(0, "create ble_test_tx_semaphore_id fail\n");
            return;
        }
    }
}
