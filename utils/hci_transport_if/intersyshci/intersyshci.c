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
 ****************************************************************************************
 * @file intersyshci.c
 * @brief IPC (Inter-Processor Communication) Physical Layer for HCI Transport.
 *
 * @details
 * ## Intersys (IPC) Architecture Flow
 * This module utilizes the hardware Mailbox/IPC mechanism to transmit HCI packets
 * between the Host CPU and the Bluetooth Controller CPU. It is designed for
 * Asymmetric Multiprocessing (AMP) architectures.
 *
 * ### RX Data Flow (Zero-Copy Path):
 * 1. The peer CPU (Controller) writes a complete HCI packet to shared memory/mailbox.
 * 2. Hardware triggers the IPC RX Interrupt, invoking `hci_intersys_rx_done_isr`.
 * 3. A Wake Lock is optionally acquired to prevent the system from sleeping.
 * 4. **Bypass H4 Parser:** Since IPC delivers complete packets, the data is passed
 * directly to `hci_tl_rx_dispatch()`, bypassing the byte-by-byte state machine.
 * 5. Wake Lock is released.
 *
 * ### TX Data Flow (Synchronous Blocking):
 * 1. Caller invokes `hci_intersys0_send_data()`.
 * 2. The function acquires `intersys_tx_mutex_id` and a Wake Lock.
 * 3. `hal_intersys_send()` is called to trigger the hardware Mailbox transmission.
 * 4. The caller thread is suspended waiting for `INTERSYS_TX_DONE_FLAG`.
 * 5. Hardware TX completion ISR (`hci_intersys_tx_done_isr`) sets the flag to wake the thread.
 * 6. Locks are safely released.
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include <stdio.h>
#include <string.h>
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_intersys.h"
#include "hal_dma.h"
#include "hal_location.h"
#include "hal_trace.h"
#include "hci_transport_if.h"
#include "hci_transport_internal.h"
#include "intersyshci.h"

/*
 * MACROS & DEFINES
 ****************************************************************************************
 */
#ifndef FPGA
#define INTERSYSHCI_LOC             FRAM_TEXT_LOC
#else
#define INTERSYSHCI_LOC
#endif

/* Inter-system RX DMA Configuration */
// #define INTERSYS_RX_DMA
// #define INTERSYS_RX_DMA_TRACE

/* OS Thread Flags (Replaced Legacy Signals for higher efficiency) */
#define INTERSYS_TX_FLAG            (1U << 0)

#define INTERSYS_CHECK_TIMEOUT      (15000)

#ifdef INTERSYS_RX_DMA
#define INTERSYS_DMA_BUF_SIZE       (1100)
#define INTERSYS_DMA_RETRY_CNT      (50)
#endif

/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */
static bool g_intersys_hci_opened = false;
static enum HAL_INTERSYS_ID_T bt_intersys_id = HAL_INTERSYS_ID_0;

/* OS Synchronization Objects */
static osThreadId_t intersys_tx_thread_id = NULL;
static osMutexId_t  intersys_tx_mutex_id  = NULL;
static const osMutexAttr_t MutexAttrIntersysTx = {
    .name = "intersys_tx_mutex",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
};

static osMutexId_t  intersys_mutex_id = NULL;
static const osMutexAttr_t intersys_mutex_attr = {
    .name = "intersys_mutex",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
};

#ifdef INTERSYS_RX_DMA
static struct HAL_DMA_CH_CFG_T rx_dma_cfg = {
    .ch = HAL_DMA_CHAN_NONE,
};
static uint8_t rx_dma_buf[INTERSYS_DMA_BUF_SIZE];
STATIC_ASSERT(sizeof(rx_dma_buf) <= HAL_DMA_MAX_DESC_XFER_SIZE, "rx_dma_buf too large");

static const unsigned char *rx_dma_src = NULL;
static unsigned int rx_dma_len = 0;
static unsigned char rx_dma_retry = 0;

#ifdef INTERSYS_RX_DMA_TRACE
static uint32_t rx_dma_time;
#endif
#endif /* INTERSYS_RX_DMA */

/*
 * INTERNAL FUNCTIONS
 ****************************************************************************************
 */

static void intersys_hci_open_lock(void)
{
    if (intersys_mutex_id == NULL) {
        intersys_mutex_id = osMutexNew(&intersys_mutex_attr);
        ASSERT(intersys_mutex_id, "Create intersys_mutex failed");
    }
    osMutexAcquire(intersys_mutex_id, osWaitForever);
}

static void intersys_hci_open_unlock(void)
{
    osMutexRelease(intersys_mutex_id);
}

static void hci_intersys_tx_lock(void)
{
    osMutexAcquire(intersys_tx_mutex_id, osWaitForever);
}

static void hci_intersys_tx_unlock(void)
{
    osMutexRelease(intersys_tx_mutex_id);
}

/**
 * @brief TX Done callback triggered by hardware when transmission is complete.
 */
static void hci_intersys_tx_done(const unsigned char *data, unsigned int len)
{
    if (intersys_tx_thread_id != NULL) {
        osThreadFlagsSet(intersys_tx_thread_id, INTERSYS_TX_FLAG);
    } else {
        TRACE(1, "[HCITL-IPC] TX thread ID is NULL in tx_done");
    }
}

/**
 * @brief RX callback. Pushes data up to the common HCI Transport Interface.
 */
static unsigned int hci_tl_intersys0_rx_done(const unsigned char *p_data, unsigned int len)
{
    return hci_tl_rx_dispatch(HCITL_INTERSYS0_TYPE, p_data, len);
}

/* ================== DMA SPECIFIC RX LOGIC ================== */
#ifdef INTERSYS_RX_DMA

static unsigned int INTERSYSHCI_LOC hci_intersys_start_dma_rx(
    const unsigned char *data, unsigned int len, unsigned char *dst)
{
    enum HAL_DMA_RET_T dma_ret;

    rx_dma_cfg.dst = (uint32_t)dst;
    rx_dma_cfg.src = (uint32_t)data;
    rx_dma_cfg.src_tsize = len;

    dma_ret = hal_dma_start(&rx_dma_cfg);
    ASSERT(dma_ret == HAL_DMA_OK, "[HCITL-IPC] Failed to start dma: %d", dma_ret);

    return len;
}

static unsigned int INTERSYSHCI_LOC hci_intersys_dma_rx(const unsigned char *data, unsigned int len)
{
#ifdef INTERSYS_RX_DMA_TRACE
    rx_dma_time = hal_fast_sys_timer_get();
#endif

    if (rx_dma_src != NULL) {
        TRACE(1, "[HCITL-IPC] DMA busy, reject request");
        return 0;
    }

    ASSERT(len > 0 && len <= sizeof(rx_dma_buf), "[HCITL-IPC] Bad length=%u", len);

    rx_dma_src = data;
    rx_dma_len = len;
    rx_dma_retry = 0;

    hci_intersys_start_dma_rx(data, len, rx_dma_buf);
    return len;
}

static void hci_intersys_rxdma_irq_handler(uint8_t ch, uint32_t remain_dst_tsize, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    if (remain_dst_tsize == 0) {
#ifdef INTERSYS_RX_DMA_TRACE
        TRACE(2, "[HCITL-IPC] rx_dma consumes %u us length=%u",
              FAST_TICKS_TO_US(hal_fast_sys_timer_get() - rx_dma_time), rx_dma_len);
#endif
        hci_tl_intersys0_rx_done(rx_dma_buf, rx_dma_len);
        rx_dma_src = NULL;
        hal_intersys_rx_done(bt_intersys_id);
    } else {
        unsigned int pos;
        rx_dma_retry++;

        if (rx_dma_retry >= INTERSYS_DMA_RETRY_CNT) {
            TRACE(0, "[HCITL-IPC] FATAL: DMA max retries reached. Hardware soft-reset!");
            hal_intersys_close(bt_intersys_id, HAL_INTERSYS_MSG_HCI);
            hal_intersys_open(bt_intersys_id, HAL_INTERSYS_MSG_HCI, hci_intersys_dma_rx, hci_intersys_tx_done, true);
            hal_intersys_start_recv(bt_intersys_id);
            rx_dma_src = NULL;
            return;
        }

        pos = rx_dma_len - remain_dst_tsize;
        hci_intersys_dma_rx(rx_dma_src + pos, remain_dst_tsize);

        TRACE(5, "\n\nWARNING: [HCITL-IPC] Restart dma: remain=%u error=%u src=%p total=%u\n\n",
              remain_dst_tsize, error, rx_dma_src, rx_dma_len);
    }
}
#endif /* INTERSYS_RX_DMA */

/*
 * EXPORTED API
 ****************************************************************************************
 */

void hci_intersys0_if_open(void)
{
    int ret = 0;
    bool flowctrl = false;
    HAL_INTERSYS_RX_IRQ_HANDLER rx_hdlr;

    intersys_hci_open_lock();
    if (g_intersys_hci_opened) {
        intersys_hci_open_unlock();
        return;
    }

    if (NULL == intersys_tx_mutex_id) {
        intersys_tx_mutex_id = osMutexNew(&MutexAttrIntersysTx);
    }
    ASSERT(intersys_tx_mutex_id, "Create intersys_tx_mutex failed");

    TRACE(0, "[HCITL-IPC] Initialize intersys:tid:%p", intersys_tx_thread_id);

#ifdef INTERSYS_RX_DMA
    rx_hdlr = hci_intersys_dma_rx;
    flowctrl = true;
#else
    rx_hdlr = hci_tl_intersys0_rx_done;
#endif

    ret = hal_intersys_open(bt_intersys_id, HAL_INTERSYS_MSG_HCI, rx_hdlr, hci_intersys_tx_done, flowctrl);
    if (ret) {
        intersys_hci_open_unlock();
        TRACE(0, "[HCITL-IPC] Failed to open intersys");
        return;
    }

#ifdef INTERSYS_RX_DMA
    memset(&rx_dma_cfg, 0, sizeof(rx_dma_cfg));
    rx_dma_cfg.ch = hal_dma_get_chan(HAL_GPDMA_MEM, HAL_DMA_LOW_PRIO);
    ASSERT(rx_dma_cfg.ch != HAL_DMA_CHAN_NONE, "[HCITL-IPC] Failed to get dma chan");

    rx_dma_cfg.dst_bsize   = HAL_DMA_BSIZE_16;
    rx_dma_cfg.dst_periph  = HAL_GPDMA_MEM;
    rx_dma_cfg.dst_width   = HAL_DMA_WIDTH_BYTE;
    rx_dma_cfg.handler     = hci_intersys_rxdma_irq_handler;
    rx_dma_cfg.src_bsize   = HAL_DMA_BSIZE_16;
    rx_dma_cfg.src_periph  = HAL_GPDMA_MEM;
    rx_dma_cfg.src_width   = HAL_DMA_WIDTH_BYTE;
    rx_dma_cfg.type        = HAL_DMA_FLOW_M2M_DMA;
    rx_dma_cfg.try_burst   = false;
#endif /* INTERSYS_RX_DMA */

    hal_intersys_start_recv(bt_intersys_id);
    g_intersys_hci_opened = true;
    intersys_hci_open_unlock();
}

void hci_intersys0_if_close(void)
{
    intersys_hci_open_lock();

    if (!g_intersys_hci_opened) {
        intersys_hci_open_unlock();
        return;
    }

    if (intersys_tx_mutex_id != NULL) {
        osMutexAcquire(intersys_tx_mutex_id, osWaitForever);
        osMutexRelease(intersys_tx_mutex_id);

        osMutexDelete(intersys_tx_mutex_id);
        intersys_tx_mutex_id = NULL;
    }

    hal_intersys_close(bt_intersys_id, HAL_INTERSYS_MSG_HCI);

#ifdef INTERSYS_RX_DMA
    if (rx_dma_cfg.ch != HAL_DMA_CHAN_NONE) {
        hal_dma_cancel(rx_dma_cfg.ch);
        hal_dma_free_chan(rx_dma_cfg.ch);
        rx_dma_cfg.ch = HAL_DMA_CHAN_NONE;
    }
#endif

    g_intersys_hci_opened = false;
    intersys_hci_open_unlock();
}

int hci_intersys0_send_data(const uint8_t *buf, uint16_t size)
{
    uint32_t flags;
    int ret = 0;

    intersys_hci_open_lock();
    if (!g_intersys_hci_opened) {
        TRACE(0, "[HCITL-IPC] Intersys interface is closed, reject TX");
        intersys_hci_open_unlock();
        return -1;
    }
    intersys_hci_open_unlock();

    hci_intersys_tx_lock();
    intersys_tx_thread_id = osThreadGetId();

    osThreadFlagsClear(INTERSYS_TX_FLAG);

    ret = hal_intersys_send(bt_intersys_id, HAL_INTERSYS_MSG_HCI, buf, size);

    flags = osThreadFlagsWait(INTERSYS_TX_FLAG, osFlagsWaitAny, HCI_TX_TIMEOUT);

    if (flags == osFlagsErrorTimeout) {
        ASSERT_BT(0, "[HCITL-IPC] TX Timeout!");
    }

    hci_intersys_tx_unlock();
    return ret;
}
