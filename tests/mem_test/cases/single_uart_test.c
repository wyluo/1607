/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#if defined(SINGLE_UART_TEST)
#include <string.h>
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_sleep.h"
#include "hal_chipid.h"
#include "mem_test.h"
#include "pmu.h"

#if defined(BTH_SINGLE_UART_TEST)
#include "bt_host.h"
#endif

#if defined(UART3_BASE) && (TEST_UART_PORT == 4)
#define UART_PORT  HAL_UART_ID_3
#elif defined(UART2_BASE) && (TEST_UART_PORT == 3)
#define UART_PORT  HAL_UART_ID_2
#elif defined(UART1_BASE) && (TEST_UART_PORT == 2)
#define UART_PORT  HAL_UART_ID_1
#elif (TEST_UART_PORT == 1)
#define UART_PORT HAL_UART_ID_0
#else
#error "The single uart port is wrong, please check the port number"
#endif

#define COMMAND_LEN_MAX 10
static uint8_t cmd_buf[COMMAND_LEN_MAX];

static bool single_uart_opened = false;
static bool single_uart_rx_dma_is_running = false;
static bool test_started = true;

static const struct HAL_UART_CFG_T uart_cfg = {
    HAL_UART_PARITY_NONE,
    HAL_UART_STOP_BITS_1,
    HAL_UART_DATA_BITS_8,
    HAL_UART_FLOW_CONTROL_NONE,
    HAL_UART_FIFO_LEVEL_1_2,
    HAL_UART_FIFO_LEVEL_1_2,
    921600,
    true,
    true,
    false,
};

static uint16_t single_uart_rx_data = 0x5a5a;
static uint8_t single_uart_rx_len = 0x2;

static int32_t single_uart_test_err = 0;

static enum HAL_UART_ID_T g_single_wire_uart_port = HAL_UART_ID_QTY;

#if defined(BTH_SINGLE_UART_TEST) && !defined(CHIP_SUBSYS_BTH)
static unsigned int rx_handler(const void* data, unsigned int len)
{
    uint8_t *pd = (uint8_t*)data;
    TRACE(0, "[%s]: data=0x%x, len=%d", __func__, (int)data, len);
#if 1
    uint32_t i;
    for (i=0; i<len; i++) {
        TRACE(0, "[%s]: pd[%d]=%d", __func__, i, pd[i]);
    }
#endif
    if (len == 2 && *pd == 'r') {
        if (*(pd+1) == '0') {
            single_uart_test_err = 0;
        } else {
            single_uart_test_err = *(pd+1);
        }
        test_started = false;
    } else if (len == 2 && pd[0] == 'H' && pd[1] == 'i') {

    } else {
        single_uart_test_err = -1;
    }

    return len;
}

static void tx_handler(const void*data, unsigned int len)
{
    TRACE(0, "[%s]: data=0x%x, len=%d", __func__, (int)data, len);
}
#endif // defined(BTH_SINGLE_UART_TEST) && !defined(CHIP_SUBSYS_BTH)

static void single_uart_rx_dma_stop(enum HAL_UART_ID_T id)
{
    union HAL_UART_IRQ_T mask;

    uint32_t lock = int_lock();

    TRACE(1,"single_uart_rx_dma_stop:%d", single_uart_rx_dma_is_running);

    if (single_uart_rx_dma_is_running){
        mask.reg = 0;
        hal_uart_irq_set_mask(id, mask);
        hal_uart_stop_dma_recv(id);
        single_uart_rx_dma_is_running = false;
    }

    int_unlock(lock);
}

static void single_uart_rx_dma_start(enum HAL_UART_ID_T id)
{
    union HAL_UART_IRQ_T mask;

    uint32_t lock = int_lock();

    TRACE(1,"single_uart_rx_dma_start:%d", single_uart_rx_dma_is_running);

    mask.reg = 0;
    mask.RT = 1;
    hal_uart_dma_recv_mask(id, cmd_buf, COMMAND_LEN_MAX, NULL, NULL, &mask);
    single_uart_rx_dma_is_running = true;
    int_unlock(lock);
}

static void single_uart_break_handler(enum HAL_UART_ID_T id)
{
    union HAL_UART_IRQ_T mask;

    TRACE(0,"UART-BREAK");
    mask.reg = 0;
    hal_uart_irq_set_mask(id, mask);
}

static void uart_rx_dma_handler(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    TRACE(8,"UART-RX size:%d dma_error=%d, status rt:%d fe:%d pe:%d be:%d oe:%d", xfer_size, dma_error, status.RT, status.FE, status.PE, status.BE, status.OE);

    if (status.BE) {
        single_uart_break_handler(g_single_wire_uart_port);
        return;
    }
    TRACE(3, "cmd_buf=0x%x", *(uint16_t*)cmd_buf);

    if((single_uart_rx_data == *(uint16_t*)cmd_buf) && (xfer_size == single_uart_rx_len)) {
        TRACE(1,"UART RX:%p, %d", cmd_buf, xfer_size);
        single_uart_rx_dma_stop(g_single_wire_uart_port);
        hal_uart_dma_send(g_single_wire_uart_port, cmd_buf, xfer_size, NULL, NULL);
        memset(cmd_buf, 0, xfer_size);
        single_uart_test_err = 0;
    } else {
        TRACE(1,"UART RX error cmd: %d", xfer_size);
        single_uart_rx_dma_stop(g_single_wire_uart_port);
        single_uart_rx_dma_start(g_single_wire_uart_port);
        memset(cmd_buf, 0, xfer_size);
        test_started = false;
        single_uart_test_err = 1;
    }
}

static void uart_tx_dma_handler(uint32_t xfer_size, int dma_error)
{
    TRACE(2,"UART-TX size:%d dma_error=%d", xfer_size, dma_error);
    single_uart_rx_dma_start(g_single_wire_uart_port);
    test_started = false;
}

static void single_uart_init(void)
{
    struct HAL_UART_CFG_T comm_uart_cfg;

#if defined(BTH_SINGLE_UART_TEST) && !defined(CHIP_SUBSYS_BTH)
#if defined(CHIP_BEST1600)
    if (hal_get_chip_metal_id() >= HAL_CHIP_METAL_ID_2)
#endif
    {
        int r = bt_host_open(rx_handler, tx_handler);
        ASSERT(r == 0, "[%s]: failed to open bth, r=%d", __func__, r);
        return;
    }
#endif

    g_single_wire_uart_port = UART_PORT;
    if (g_single_wire_uart_port == HAL_UART_ID_0) {
        hal_iomux_set_uart0();
#ifdef UART1_BASE
    } else if (g_single_wire_uart_port == HAL_UART_ID_1) {
        hal_iomux_set_uart1();
#endif
#ifdef UART2_BASE
    } else if (g_single_wire_uart_port == HAL_UART_ID_2) {
        hal_iomux_set_uart2();
#endif
#ifdef UART3_BASE
    } else if (g_single_wire_uart_port == HAL_UART_ID_3) {
        hal_iomux_set_uart3();
#endif
    } else {
        return;
    }

    if (!single_uart_opened) {
        memcpy(&comm_uart_cfg, &uart_cfg, sizeof(comm_uart_cfg));
        hal_uart_open(g_single_wire_uart_port, &comm_uart_cfg);
        hal_uart_irq_set_dma_handler(g_single_wire_uart_port, uart_rx_dma_handler, uart_tx_dma_handler);
        single_uart_rx_dma_start(g_single_wire_uart_port);
        single_uart_opened = true;
    }
}

static void single_uart_deinit(void)
{
#if defined(BTH_SINGLE_UART_TEST) && !defined(CHIP_SUBSYS_BTH)
#ifdef CHIP_BEST1600
    if (hal_get_chip_metal_id() >= HAL_CHIP_METAL_ID_2)
#endif
    {
        return;
    }
#endif

    if (single_uart_opened) {
        hal_uart_close(g_single_wire_uart_port);
        single_uart_opened = false;
    }
}

int single_uart_test(void *arguments)
{
    int err = 0;
#if defined(BTH_SINGLE_UART_TEST) && defined(CHIP_SUBSYS_BTH)
    single_uart_init();

    while (test_started) {
#ifdef RTOS
        osDelay(2);
#else
        hal_sleep_enter_sleep();
#endif
    }
    if (single_uart_test_err) {
        bt_host_send("r1", 2);
    } else {
        bt_host_send("r0", 2);
    }
#else
    pmu_uart_enable();
    single_uart_init();

    while (test_started) {
#ifdef RTOS
        osDelay(2);
#else
        hal_sleep_enter_sleep();
#endif
    }
#endif

    err = single_uart_test_err;
    single_uart_deinit();
    TRACE(0, "single_uart_test exit, time %d ms.", GET_CURRENT_MS());
    return err;
}

MTEST_CASE_DEF(single_uart_test_inst,
    "SINGLE_UART_TEST",
    MTEST_MODULE_SINGLE_UART,
    MTEST_CASE_UART_TRANS,
    MTEST_ERRCODE_UART,
    single_uart_test,
    NULL,
    NULL);

#endif
