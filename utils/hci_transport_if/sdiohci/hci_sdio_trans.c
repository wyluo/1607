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
 * @file hci_bus_trans.c
 * @brief Hardware Bus Transaction Abstraction Layer for HCI Transport.
 *
 * @details
 * ## Bus Transaction Architecture Flow
 * This module provides a highly robust, thread-safe abstraction for hardware bus
 * transactions (such as SDIO, SPI, or parallel buses). It securely manages low-level
 * bus states, hardware credit negotiation, and DMA synchronization.
 *
 * ### RX Data Flow (Asynchronous Receive):
 * 1. Hardware asserts a bus interrupt (e.g., Data Ready Pin / Bus IRQ).
 * 2. The ISR signals the dedicated background RX thread via `ThreadFlags`.
 * 3. The RX thread wakes up, acquires the `bus_mutex` (preventing TX collisions),
 * and executes a block read over the physical bus.
 * 4. The raw stream is either pushed to the H4 parser (`h4tl_unpacket_data`) or
 * dispatched directly if the packet is already framed.
 * 5. The `bus_mutex` is released.
 *
 * ### TX Data Flow (Synchronous Transmit):
 * 1. The transport layer invokes the bus send API.
 * 2. The caller acquires the `bus_mutex` to ensure exclusive access to the physical bus.
 * 3. The driver polls/checks the hardware credits (if applicable) to ensure the
 * target device is ready to accept data.
 * 4. A DMA-backed block write is initiated.
 * 5. The caller thread is suspended (blocked) until the hardware TX completion ISR fires.
 * 6. The `bus_mutex` is safely released upon successful transmission or a configured timeout.
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "heap_api.h"

#include "hci_transport_if.h"
#include "hci_transport_internal.h"
#include "hci_sdio_bus.h"

/*
 * MACROS & DEFINES
 ****************************************************************************************
 */
#ifndef FPGA
#define FUNC_LOC                            FRAM_TEXT_LOC
#else
#define FUNC_LOC
#endif

#define HCI_SDIO_TRANS_DEBUG                1
#if     HCI_SDIO_TRANS_DEBUG
#define SDIO_DBG_DUMP8(s, buff, len)        DUMP8(s, buff, len)
#define SDIO_DBG_LOG(n, s, ...)             TRACE(n, "[HCITL-SDIO] [%s] [%d] "s, __func__, __LINE__, ##__VA_ARGS__)
#else
#define SDIO_DBG_DUMP8(s, buff, len)
#define SDIO_DBG_LOG(n, s, ...)
#endif

#define RX_HEAP_SIZE                        (1024 * 6)
#define RX_THREAD_STACK_SIZE                (4096 * 2)

#define RD_CNT_LOW_REG                      (0x0)
#define RD_CNT_HIGH_REG                     (0x1)

#define HCI_SDIO_TX_REG                     (0x10C)

#define TX_REG_CREDITS_MASK                 (0x0F)
#define TX_REG_GET_CREDITS(reg)             (reg & TX_REG_CREDITS_MASK)

#define SDIO_ROUND_UP(val, b) ({            \
    typeof(val) _v = (val);                 \
    typeof(b) _b = (b);                     \
    ((_v + _b - 1) / _b) * _b;              \
})

/* Replace heavy Semaphores with ultra-fast ThreadFlags */
#define SDIO_RX_START_FLAG                  (1U << 0)
#define SDIO_RX_DONE_FLAG                   (1U << 1)
#define SDIO_TX_DONE_FLAG                   (1U << 2)
#define SDIO_EXIT_FLAG                      (1U << 3)

/*
 * DATA STRUCTURES
 ****************************************************************************************
 */
typedef struct
{
    bool                 inited;
    osMutexId_t          bus_mutex;
    osThreadId_t         tx_thread_id;      /* Stores caller thread ID for TX Done signaling */
    heap_handle_t        rx_heap_handle;
    osThreadId_t         rx_thread_id;
} hci_sdio_ctx_t;

/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */
static uint8_t rx_thread_stack[RX_THREAD_STACK_SIZE] ALIGNED(8);
static const osThreadAttr_t os_thread_attr_rx_thread = {
    .name       = "hci_sdio_rx",
    .attr_bits  = osThreadDetached,
    .cb_mem     = NULL,
    .cb_size    = 0,
    .stack_mem  = rx_thread_stack,
    .stack_size = RX_THREAD_STACK_SIZE,
    .priority   = osPriorityHigh1,
    .tz_module  = 1U,
    .reserved   = 0U,
};

static const osMutexAttr_t bus_mutex_attr = {
    .name = "sdio_bus_mutex",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
};

static __attribute__((aligned(32))) uint32_t rx_heap_mem[RX_HEAP_SIZE / sizeof(uint32_t)];

static hci_sdio_ctx_t hci_sdio_ctx = {0};
static HCI_BRIDGE_DATA_CB_T hci_data_parser = {0};

/*
 * INTERNAL FUNCTIONS
 ****************************************************************************************
 */
static hci_sdio_ctx_t *hci_sdio_get_ctx(void)
{
    return &hci_sdio_ctx;
}

static int hci_sdio_get_trans_len(int len)
{
    if (len < HCI_SDIO_BLOCK_SIZE) {
        len = SDIO_ROUND_UP(len, 4);
    } else {
        len = SDIO_ROUND_UP(len, HCI_SDIO_BLOCK_SIZE);
    }
    return len;
}

static void hci_sdio_bus_cb(enum HCI_SDIO_BUS_EVT_T evt)
{
    hci_sdio_ctx_t *ctx = hci_sdio_get_ctx();

    switch (evt) {
        case HCI_SDIO_BUS_EVT_RX_START:
            if (ctx->rx_thread_id) {
                osThreadFlagsSet(ctx->rx_thread_id, SDIO_RX_START_FLAG);
            }
            break;
        case HCI_SDIO_BUS_EVT_RX_DONE:
            if (ctx->rx_thread_id) {
                osThreadFlagsSet(ctx->rx_thread_id, SDIO_RX_DONE_FLAG);
            }
            break;
        case HCI_SDIO_BUS_EVT_TX_DONE:
            if (ctx->tx_thread_id) {
                osThreadFlagsSet(ctx->tx_thread_id, SDIO_TX_DONE_FLAG);
            }
            break;
        default:
            ASSERT(0, "[HCITL-SDIO] Unknown bus event: %d", evt);
            break;
    }
}

static void hci_sdio_rx_deliver_data(uint8_t *data, int len)
{
    uint16_t remain_len = len;
    uint16_t bytes_consumed = 0;
    uint8_t *current_data = data;
    static uint16_t complete_len = 0;

    while (remain_len > 0) {
        bytes_consumed = h4tl_unpacket_data(&hci_data_parser, current_data, remain_len);

        if (bytes_consumed == 0) {
            break;
        }

        if (bytes_consumed <= remain_len) {
            remain_len -= bytes_consumed;
            current_data += bytes_consumed;

            if (hci_data_parser.rcv_len == 0) {
                complete_len += bytes_consumed;
                hci_tl_rx_dispatch(HCITL_SDIO_TYPE, hci_data_parser.buff, complete_len);
                complete_len = 0;
            } else {
                complete_len += bytes_consumed;
            }
        } else {
            SDIO_DBG_LOG(0, "Parse length error: total=%d, remain=%d, consumed=%d", len, remain_len, bytes_consumed);
            break;
        }
    }
}

static void hci_sdio_rx_thread(void *arg)
{
    hci_sdio_ctx_t *ctx = hci_sdio_get_ctx();
    uint8_t low_reg, high_reg;
    int real_len, trans_len;
    int bus_ret;
    uint8_t *recv_buf;
    uint32_t flags;

    SDIO_DBG_LOG(0, "RX Thread Started");

    while (1) {
        flags = osThreadFlagsWait(SDIO_RX_START_FLAG | SDIO_EXIT_FLAG, osFlagsWaitAny, osWaitForever);

        /* Graceful exit triggered by if_close */
        if (flags & SDIO_EXIT_FLAG) {
            SDIO_DBG_LOG(0, "RX Thread Exited Gracefully");
            break;
        }

        osMutexAcquire(ctx->bus_mutex, osWaitForever);

        bus_ret = HCI_SDIO_BUS(read_reg, RD_CNT_LOW_REG, &low_reg);
        bus_ret |= HCI_SDIO_BUS(read_reg, RD_CNT_HIGH_REG, &high_reg);

        if (bus_ret != 0) {
            osMutexRelease(ctx->bus_mutex);
            continue;
        }

        real_len = (int)((high_reg << 8) | low_reg);
        trans_len = hci_sdio_get_trans_len(real_len);

        recv_buf = multi_heap_malloc(ctx->rx_heap_handle, trans_len);
        if (recv_buf == NULL) {
            SDIO_DBG_LOG(0, "RX Heap Malloc Failed! Required: %d", trans_len);
            osMutexRelease(ctx->bus_mutex);
            continue;
        }

        osThreadFlagsClear(SDIO_RX_DONE_FLAG);
        bus_ret = HCI_SDIO_BUS(read, recv_buf, trans_len);

        if (bus_ret != 0) {
            multi_heap_free(ctx->rx_heap_handle, recv_buf);
            osMutexRelease(ctx->bus_mutex);
            continue;
        }

        /* Wait for SDIO DMA read to complete */
        flags = osThreadFlagsWait(SDIO_RX_DONE_FLAG | SDIO_EXIT_FLAG, osFlagsWaitAny, osWaitForever);

        if (flags & SDIO_EXIT_FLAG) {
            multi_heap_free(ctx->rx_heap_handle, recv_buf);
            osMutexRelease(ctx->bus_mutex);
            break;
        }

        hci_sdio_rx_deliver_data(recv_buf, real_len);

        multi_heap_free(ctx->rx_heap_handle, recv_buf);
        osMutexRelease(ctx->bus_mutex);
    }
}

/*
 * EXPORTED API
 ****************************************************************************************
 */
void hci_sdio_if_open(void)
{
    hci_sdio_ctx_t *ctx = hci_sdio_get_ctx();
    int ret;

    if (ctx->inited) {
        SDIO_DBG_LOG(0, "SDIO Interface already initialized");
        return;
    }

    ctx->bus_mutex = osMutexNew(&bus_mutex_attr);
    ASSERT(ctx->bus_mutex != NULL, "[HCITL-SDIO] TX mutex create fail");

    ctx->rx_heap_handle = heap_register(rx_heap_mem, RX_HEAP_SIZE);
    ASSERT(ctx->rx_heap_handle != NULL, "[HCITL-SDIO] RX heap create fail");

    memset(&hci_data_parser, 0, sizeof(hci_data_parser));

    ctx->rx_thread_id = osThreadNew(hci_sdio_rx_thread, NULL, &os_thread_attr_rx_thread);
    ASSERT(ctx->rx_thread_id != NULL, "[HCITL-SDIO] RX thread create fail");

    ret = HCI_SDIO_BUS(open, hci_sdio_bus_cb);
    ASSERT(ret == 0, "[HCITL-SDIO] SDIO bus HAL open fail");

    ctx->inited = true;
    SDIO_DBG_LOG(0, "HCI SDIO interface successfully opened");
}

int hci_sdio_send_data(const uint8_t *buf, uint16_t size)
{
    hci_sdio_ctx_t *ctx = hci_sdio_get_ctx();
    uint8_t tx_reg;
    int ret = 0;
    int hdr_len, real_len, trans_len;
    uint8_t try_count;
    bool is_data_packet = false;
    const uint8_t *psend = NULL;
    uint32_t wait_flags;

    if (!ctx || !ctx->inited) {
        SDIO_DBG_LOG(0, "SDIO bus not initialized, rejecting TX");
        return -1;
    }

    if (!h4tl_check_hdr_valid(*buf)) {
        SDIO_DBG_LOG(0, "Invalid data type: %d", *buf);
        return -2;
    }

    hdr_len = h4tl_get_msg_hdr_len(*buf) + 1;
    if ((hdr_len == 1) || (hdr_len > size)) {
        SDIO_DBG_LOG(0, "Invalid data structure (type:%d hdr_len:%d size:%d)", *buf, hdr_len, size);
        return -3;
    }

    is_data_packet = h4tl_hci_is_data_packet(*buf);

    osMutexAcquire(ctx->bus_mutex, osWaitForever);
    HCI_SDIO_BUS(wakeup_dev, true);

    ctx->tx_thread_id = osThreadGetId();

    if (HCI_SDIO_BUS(read_reg, HCI_SDIO_TX_REG, &tx_reg) != 0) {
        SDIO_DBG_LOG(0, "Bus read TX_REG failed");
        ret = -4;
        goto cleanup;
    }

    if (TX_REG_GET_CREDITS(tx_reg) == 0) {
        SDIO_DBG_LOG(0, "TX blocked, no credits available");
        ret = -5;
        goto cleanup;
    }

    if (is_data_packet) {
        trans_len = hci_sdio_get_trans_len(hdr_len);

        osThreadFlagsClear(SDIO_TX_DONE_FLAG);
        if (HCI_SDIO_BUS(write, hdr_len, (uint8_t *)buf, trans_len) != 0) {
            SDIO_DBG_LOG(0, "Failed to send data packet header");
            ret = -6;
            goto cleanup;
        }

        wait_flags = osThreadFlagsWait(SDIO_TX_DONE_FLAG, osFlagsWaitAny, HCI_TX_TIMEOUT);
        if (wait_flags == osFlagsErrorTimeout) {
            ASSERT(0, "[HCITL-SDIO] TX Header Timeout!");
        }

        if (size - hdr_len == 0) {
            ret = 0;
            goto cleanup;
        }

        for (try_count = 0; try_count < 10; ++try_count) {
            if (HCI_SDIO_BUS(read_reg, HCI_SDIO_TX_REG, &tx_reg) == 0) {
                if (TX_REG_GET_CREDITS(tx_reg) > 0) {
                    break;
                }
            }
            osDelay(1);
        }

        if (try_count >= 10) {
            SDIO_DBG_LOG(0, "Wait for device ready timeout");
            ret = -7;
            goto cleanup;
        }

        real_len = size - hdr_len;
        psend = buf + hdr_len;
    } else {
        real_len = size;
        psend = buf;
    }

    trans_len = hci_sdio_get_trans_len(real_len);

    osThreadFlagsClear(SDIO_TX_DONE_FLAG);
    if (HCI_SDIO_BUS(write, real_len, (uint8_t *)psend, trans_len) != 0) {
        SDIO_DBG_LOG(0, "Send packet payload failed");
        ret = -8;
        goto cleanup;
    }

    wait_flags = osThreadFlagsWait(SDIO_TX_DONE_FLAG, osFlagsWaitAny, HCI_TX_TIMEOUT);
    if (wait_flags == osFlagsErrorTimeout) {
        ASSERT(0, "[HCITL-SDIO] TX Payload Timeout!");
    }

    for (try_count = 0; try_count < 10; ++try_count) {
        if (HCI_SDIO_BUS(get_busy_status) == 0) {
            break;
        }
        osDelay(1);
    }

    if (try_count >= 10) {
        SDIO_DBG_LOG(0, "Wait bus idle timeout");
        ret = -9;
    }

cleanup:
    ctx->tx_thread_id = NULL; /* Detach thread safely */
    HCI_SDIO_BUS(wakeup_dev, false);

    if (osMutexGetOwner(ctx->bus_mutex) == osThreadGetId()) {
        osMutexRelease(ctx->bus_mutex);
    }

    return ret;
}

void hci_sdio_if_close(void)
{
    hci_sdio_ctx_t *ctx = hci_sdio_get_ctx();

    if (!ctx->inited) {
        SDIO_DBG_LOG(0, "SDIO interface not initialized, cannot close");
        return;
    }

    SDIO_DBG_LOG(0, "Closing SDIO interface");

    if (ctx->rx_thread_id) {
        osThreadFlagsSet(ctx->rx_thread_id, SDIO_EXIT_FLAG);
        osDelay(20);
        ctx->rx_thread_id = NULL;
    }

    if (ctx->bus_mutex) {
        /* Prevent Race Condition */
        osMutexAcquire(ctx->bus_mutex, osWaitForever);
        osMutexRelease(ctx->bus_mutex);

        osMutexDelete(ctx->bus_mutex);
        ctx->bus_mutex = NULL;
    }

    HCI_SDIO_BUS(close);

    ctx->inited = false;
    SDIO_DBG_LOG(0, "SDIO interface closed completely");
}
