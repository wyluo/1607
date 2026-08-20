/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

/**
 * @file uarthci.c
 * @brief UART Physical Layer Implementation for HCI Transport
 *
 * @details
 * ## UART Architecture Flow
 * This module uses a zero-copy DMA ring buffer to handle high-speed UART RX.
 *
 * ### RX Data Flow:
 * 1. Hardware UART receives data into `uart_rx_buf` via DMA.
 * 2. DMA Half-Transfer/Full-Transfer ISR triggers `uart_hci_rx_dma_handler`.
 * 3. ISR sets `UARTHCI_RX_FLAG` to wake up `uart_hci_thread_func`.
 * 4. Thread processes ring buffer using `h4tl_unpacket_data`.
 *
 * ### TX Data Flow (DCL Optimized):
 * - Handled synchronously via `hal_uart_dma_send` with a Mutex lock.
 * - Employs Double-Checked Locking (DCL) for maximum throughput and thread safety.
 *
 * ### Teardown Flow (Deterministic):
 * - Employs osThreadJoinable to ensure the RX thread is safely and fully
 * destroyed without relying on magic delays.
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include <string.h>
#include <stdio.h>
#include "cmsis.h"
#include "plat_types.h"
#include "cmsis_os.h"
#include "hal_dma.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "app_utils.h"

#include "hci_transport_if.h"
#include "hci_transport_internal.h"
#include "uarthci.h"

/*
 * MACROS & DEFINES
 ****************************************************************************************
 */
#ifndef FPGA
#define UARTHCI_LOC                       FRAM_TEXT_LOC
#else
#define UARTHCI_LOC
#endif

#define BTHCI_UART_ID                     (HAL_UART_ID_1)

#ifndef UTILS_UARTHCI_BAUD_RATE
#define UTILS_UARTHCI_BAUD_RATE           (921600)
#endif

#ifndef HCI_TX_TIMEOUT
#define HCI_TX_TIMEOUT                    (2000)
#endif

#define UARTHCI_RX_FLAG                   (1U << 0)
#define UARTHCI_TX_FLAG                   (1U << 1)
#define UARTHCI_EXIT_FLAG                 (1U << 2)

// #define ULTILS_UARTHCI_DEBUG
#ifdef ULTILS_UARTHCI_DEBUG
#define ULTILS_UARTHCI_TRACE(n, s, ...)   TRACE(n, s, ##__VA_ARGS__)
#else
#define ULTILS_UARTHCI_TRACE(n, s, ...)
#endif

/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */
static volatile bool g_uart_hci_opened = false;

#define UART_STACK_SIZE 4096
static uint64_t os_thread_def_stack_uartrxtx [ROUND_UP(UART_STACK_SIZE, 8) / sizeof(uint64_t)];
static const osThreadAttr_t ThreadAttr_uartrxtx = {
    .name = "uart_hci_rx",
    .attr_bits = osThreadJoinable,
    .stack_mem = os_thread_def_stack_uartrxtx,
    .stack_size = ROUND_UP(UART_STACK_SIZE, 8),
    .priority = osPriorityAboveNormal,
};

static osThreadId_t uart_thread_id = NULL;

/* Thread ID tracker for precise sender wakeup */
static osThreadId_t uart_tx_caller_id = NULL;

static osMutexId_t uart_tx_mutex_id = NULL;
static const osMutexAttr_t MutexAttrUartTx = {
    .name = "uart_tx_mutex",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
};

static osMutexId_t uart_mutex_id = NULL;
static const osMutexAttr_t uart_mutex_attr = {
    .name = "uart_mutex",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
};

#define UART_RX_STEP                    (1024)
static uint8_t uart_rx_buf[4096];
static struct HAL_DMA_DESC_T uart_rx_desc[(sizeof(uart_rx_buf) + (UART_RX_STEP - 1)) / UART_RX_STEP];

static uint32_t uart_rx_rpos = 0;
static union HAL_UART_IRQ_T uart_irq_mask;
static HCI_BRIDGE_DATA_CB_T p_hci_data_cb = {0};

/*
 * INTERNAL FUNCTIONS
 ****************************************************************************************
 */
static void uart_hci_open_lock(void)
{
    if (uart_mutex_id == NULL) {
        uart_mutex_id = osMutexNew(&uart_mutex_attr);
    }
    osMutexAcquire(uart_mutex_id, osWaitForever);
}

static void uart_hci_open_unlock(void)
{
    osMutexRelease(uart_mutex_id);
}

static void hci_uart_tx_lock(void)
{
    osMutexAcquire(uart_tx_mutex_id, osWaitForever);
}

static void hci_uart_tx_unlock(void)
{
    osMutexRelease(uart_tx_mutex_id);
}

static void UARTHCI_LOC uarthci_parse_rx_data(const uint8_t *p, uint16_t rx_size)
{
    uint16_t remain_len = rx_size;
    uint16_t bytes_consumed = 0;
    static uint16_t complete_len = 0;

    while (remain_len > 0) {
        bytes_consumed = h4tl_unpacket_data(&p_hci_data_cb, p, remain_len);
        if (bytes_consumed == 0) break;

        if (bytes_consumed <= remain_len) {
            remain_len -= bytes_consumed;
            p += bytes_consumed;

            complete_len += bytes_consumed;
            if (p_hci_data_cb.rcv_len == 0) {
                hci_tl_rx_dispatch(HCITL_UART_TYPE, p_hci_data_cb.buff, complete_len);
                complete_len = 0;
            }
        } else {
            TRACE(0, "[HCITL-UART] H4 parse length error");
            break;
        }
    }
}

static void UARTHCI_LOC process_uarthci_rx(void)
{
    uint32_t wpos = hal_uart_get_dma_recv_addr(BTHCI_UART_ID) - (uint32_t)uart_rx_buf;
    uint32_t rpos = uart_rx_rpos;

    if (wpos == rpos) return;

    if (wpos > rpos) {
        uarthci_parse_rx_data(&uart_rx_buf[rpos], wpos - rpos);
    } else {
        uarthci_parse_rx_data(&uart_rx_buf[rpos], sizeof(uart_rx_buf) - rpos);
        if (wpos > 0) {
            uarthci_parse_rx_data(&uart_rx_buf[0], wpos);
        }
    }
    uart_rx_rpos = wpos;
}

void UARTHCI_LOC uart_hci_thread_func(void *argument)
{
    uint32_t flags;
    ULTILS_UARTHCI_TRACE(0,"[HCITL-UART] Thread started");

    while(1) {
        flags = osThreadFlagsWait(UARTHCI_RX_FLAG | UARTHCI_EXIT_FLAG, osFlagsWaitAny, osWaitForever);

        if (flags & UARTHCI_EXIT_FLAG) {
            ULTILS_UARTHCI_TRACE(0, "[HCITL-UART] Thread exited");
            break;
        }

        if (flags & UARTHCI_RX_FLAG) {
            process_uarthci_rx();
        }
    }

    /* Thread automatically terminates upon returning from this function */
}

static void UARTHCI_LOC uart_hci_rx_dma_handler(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    if (dma_error) {
        ULTILS_UARTHCI_TRACE(0, "[HCITL-UART] DMA error: %d", dma_error);
    } else if (status.RT || status.reg == 0) {
        if (uart_thread_id) {
            osThreadFlagsSet(uart_thread_id, UARTHCI_RX_FLAG);
        }
    }
}

static void uart_hci_tx_dma_done(uint32_t xfer_size, int dma_error)
{
    /* Precisely notify the specific thread that requested the TX */
    if (uart_tx_caller_id != NULL) {
        osThreadFlagsSet(uart_tx_caller_id, UARTHCI_TX_FLAG);
    }
}

static void uart_start_rx_dma(void)
{
    int ret;
    uint32_t desc_cnt = ARRAY_SIZE(uart_rx_desc);

    uart_rx_rpos = 0;
    uart_irq_mask.reg = 0;
    uart_irq_mask.BE = 1; uart_irq_mask.FE = 1;
    uart_irq_mask.OE = 1; uart_irq_mask.PE = 1;
    uart_irq_mask.RT = 1;

    ret = hal_uart_dma_recv_mask_stream(BTHCI_UART_ID, uart_rx_buf, sizeof(uart_rx_buf),
                                        uart_rx_desc, &desc_cnt, &uart_irq_mask, UART_RX_STEP);
    ASSERT(ret == 0, "[HCITL-UART] Failed to start DMA RX: %d", ret);
}

/*
 * EXPORTED API
 ****************************************************************************************
 */
void hci_uart_if_open(void)
{
    struct HAL_UART_CFG_T uart_cfg;

    uart_hci_open_lock();
    if (g_uart_hci_opened) {
        uart_hci_open_unlock();
        return;
    }

    if (NULL == uart_tx_mutex_id) {
        uart_tx_mutex_id = osMutexNew(&MutexAttrUartTx);
    }

    uart_thread_id = osThreadNew(uart_hci_thread_func, NULL, &ThreadAttr_uartrxtx);
    if (!uart_thread_id) {
        TRACE(0, "[HCITL-UART] Thread creation failed");
        uart_hci_open_unlock();
        return;
    }

    memset(&p_hci_data_cb, 0, sizeof(p_hci_data_cb));

#if (DEBUG_PORT == 1) && (BTHCI_UART_ID == HAL_UART_ID_0)
    hal_trace_flush_output();
    hal_trace_close();
#endif

    if (BTHCI_UART_ID == HAL_UART_ID_0) {
        hal_iomux_set_uart0();
#ifdef HCI_UART_USE_CTSRTS
        hal_iomux_set_uart0_ctsrts();
#endif
    }
#ifdef UART1_BASE
    else if (BTHCI_UART_ID == HAL_UART_ID_1) {
        hal_iomux_set_uart1();
#ifdef HCI_UART_USE_CTSRTS
        hal_iomux_set_uart1_ctsrts();
#endif
    }
#endif

    uart_cfg.parity = HAL_UART_PARITY_NONE;
    uart_cfg.stop = HAL_UART_STOP_BITS_1;
    uart_cfg.data = HAL_UART_DATA_BITS_8;
#ifdef HCI_UART_USE_CTSRTS
    uart_cfg.flow = HAL_UART_FLOW_CONTROL_RTSCTS;
#else
    uart_cfg.flow = HAL_UART_FLOW_CONTROL_NONE;
#endif
    uart_cfg.tx_level = HAL_UART_FIFO_LEVEL_1_2;
    uart_cfg.rx_level = HAL_UART_FIFO_LEVEL_1_4;
    uart_cfg.clk_div = HAL_UART_CLK_DIV_DEFAULT;
    uart_cfg.baud = UTILS_UARTHCI_BAUD_RATE;
    uart_cfg.dma_rx = true;
    uart_cfg.dma_tx = true;
    uart_cfg.dma_rx_stop_on_err = false;

    hal_uart_open(BTHCI_UART_ID, &uart_cfg);
    hal_uart_irq_set_dma_handler(BTHCI_UART_ID, uart_hci_rx_dma_handler, uart_hci_tx_dma_done);
    uart_start_rx_dma();

    g_uart_hci_opened = true;
    uart_hci_open_unlock();
}

void hci_uart_if_close(void)
{
    uart_hci_open_lock();

    if (!g_uart_hci_opened) {
        uart_hci_open_unlock();
        return;
    }

#if (DEBUG_PORT == 1) && (BTHCI_UART_ID == HAL_UART_ID_0)
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#endif

    if (uart_thread_id) {
        osThreadFlagsSet(uart_thread_id, UARTHCI_EXIT_FLAG);

        /* Deterministic teardown: Wait infinitely until the RX thread fully exits */
        osThreadJoin(uart_thread_id);

        uart_thread_id = NULL;
    }

    /* Block until any ongoing TX completes safely */
    if (uart_tx_mutex_id != NULL) {
        osMutexAcquire(uart_tx_mutex_id, osWaitForever);
        osMutexRelease(uart_tx_mutex_id);

        osMutexDelete(uart_tx_mutex_id);
        uart_tx_mutex_id = NULL;
    }

    hal_uart_close(BTHCI_UART_ID);

    g_uart_hci_opened = false;
    uart_hci_open_unlock();
}

int hci_uart_send_data(const uint8_t *buf, uint16_t size)
{
    uint32_t flags;
    int ret = 0;

    /* Fast-Fail Defense: Lock-free read for maximum throughput */
    if (!g_uart_hci_opened || buf == NULL || size == 0) {
        return -1;
    }

    hci_uart_tx_lock();

    /* Double-Check Validation: Ensure hardware is still open after acquiring the lock */
    if (!g_uart_hci_opened) {
        hci_uart_tx_unlock();
        return -1;
    }

    /* Record the calling thread ID for precise ISR wakeup */
    uart_tx_caller_id = osThreadGetId();
    osThreadFlagsClear(UARTHCI_TX_FLAG);

    ret = hal_uart_dma_send(BTHCI_UART_ID, buf, size, NULL, NULL);

    if (ret == 0) {
        flags = osThreadFlagsWait(UARTHCI_TX_FLAG, osFlagsWaitAny, HCI_TX_TIMEOUT);
        if (flags == osFlagsErrorTimeout) {
            ASSERT(0, "[HCITL-UART] TX osEventTimeout");
        }
    } else {
        TRACE(1, "[HCITL-UART] TX DMA start failed: %d", ret);
    }

    /* Clear the caller ID */
    uart_tx_caller_id = NULL;

    hci_uart_tx_unlock();
    return ret;
}
