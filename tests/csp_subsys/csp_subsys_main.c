/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "csp_subsys.h"
#include "csp_subsys_core.h"
#include "csp_subsys_msg.h"
#include "csp_subsys_trc_to_mcu.h"
#include "csp_subsys_msg_test.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_rmt_ipc.h"
#include "hal_sleep.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hwtimer_list.h"
#include "main_entry.h"
#if defined(NOAPP) && defined(MCU2CSP_MSG_TEST)
#include "rmt_msg_test.h"
#endif
#ifdef MCU2CSP_COMM_DEMO_TEST
#include "mcu2cp_comm_test.h"
#endif
#include "hwtest.h"
#include "hwtimer_list.h"
#include "system_subsys.h"

static csp_subsys_core_rx_irq_handler_t core_rx_handler[CORE_IRQ_HDLR_ID_QTY]={0,};
static csp_subsys_core_tx_done_irq_handler_t core_tx_handler[CORE_IRQ_HDLR_ID_QTY]={0,};

static HAL_RMT_IPC_EP_T rmt_ipc_ep;

SUBSYS_SEGMENT_LOC
const struct CSP_IMAGE_DESC_T csp_desc;

#ifdef HWTIMER_LIST_TEST
static HWTIMER_ID hwtimer_oneshot;
static HWTIMER_ID hwtimer_periodic;

#ifdef SIMU
#define ONSHOT_TIMER_MS                 3
#define PERIODIC_TIMER_MS               5
#else
#define ONSHOT_TIMER_MS                 3000
#define PERIODIC_TIMER_MS               5000
#endif

static void hwtimer_oneshot_timeout(void *param)
{
    TRACE(0, "%s %u ms", __FUNCTION__, TICKS_TO_MS(hal_sys_timer_get()));
    hwtimer_free(hwtimer_oneshot);
}
static void hwtimer_periodic_timeout(void *param)
{
    TRACE(0, "%s %u ms", __FUNCTION__, TICKS_TO_MS(hal_sys_timer_get()));
    hwtimer_start(hwtimer_periodic, MS_TO_TICKS(PERIODIC_TIMER_MS));
}

void hwtimer_list_test(void)
{
    TRACE(0, "%s", __FUNCTION__);

    hwtimer_oneshot = hwtimer_alloc(hwtimer_oneshot_timeout, NULL);
    ASSERT(hwtimer_oneshot, "alloc hwtimer failed");
    hwtimer_periodic = hwtimer_alloc(hwtimer_periodic_timeout, NULL);
    ASSERT(hwtimer_periodic, "alloc hwtimer failed");

    hwtimer_start(hwtimer_oneshot, MS_TO_TICKS(ONSHOT_TIMER_MS));
    hwtimer_start(hwtimer_periodic, MS_TO_TICKS(PERIODIC_TIMER_MS));
}
#endif

int csp_subsys_send_seq(const void *data, unsigned int len, unsigned int *seq)
{
    return hal_rmt_ipc_send_seq(rmt_ipc_ep, data, len, seq);
}

int csp_subsys_send(const void *data, unsigned int len)
{
    return hal_rmt_ipc_send(rmt_ipc_ep, data, len);
}

int csp_subsys_tx_active(unsigned int seq)
{
    return hal_rmt_ipc_tx_active(rmt_ipc_ep, seq);
}
void csp_subsys_core_register_rx_irq_handler(enum CORE_IRQ_HDLR_ID_T id, csp_subsys_core_rx_irq_handler_t irqHandler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "[%s]: Bad id %d", __func__, id);
    core_rx_handler[id] = irqHandler;
}

void csp_subsys_core_register_tx_done_irq_handler(enum CORE_IRQ_HDLR_ID_T id, csp_subsys_core_tx_done_irq_handler_t irqHandler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "[%s]: Bad id %d", __func__, id);
    core_tx_handler[id] = irqHandler;
}

static HWTIMER_CALLBACK_T timer_cb[3];
static void (*loop_cb[3])(void);

void sleep_test_register_timer_callback(HWTIMER_CALLBACK_T cb)
{
    for (uint32_t i = 0; i < ARRAY_SIZE(timer_cb); i++) {
        if (!timer_cb[i]) {
            timer_cb[i] = cb;
            return;
        }
    }

    ASSERT(false, "%s: failed", __func__);
}

POSSIBLY_UNUSED
static void sleep_test_exec_timer_callback(void *param)
{
    for (uint32_t i = 0; i < ARRAY_SIZE(timer_cb); i++) {
        if (timer_cb[i]) {
            timer_cb[i](param);
        }
    }
}

void sleep_test_register_loop_callback(void (*cb)(void))
{
    for (uint32_t i = 0; i < ARRAY_SIZE(loop_cb); i++) {
        if (!loop_cb[i]) {
            loop_cb[i] = cb;
            return;
        }
    }

    ASSERT(false, "%s: failed", __func__);
}

POSSIBLY_UNUSED
static void sleep_test_exec_loop_callback(void)
{
    for (uint32_t i = 0; i < ARRAY_SIZE(loop_cb); i++) {
        if (loop_cb[i]) {
            loop_cb[i]();
        }
    }
}

#ifdef NOAPP
static const uint8_t handshake_msg[] = "Hi";

#if defined(SLEEP_TEST) && !defined(NO_TIMER)
static HWTIMER_ID wakeup_timer;
static uint32_t wakeup_cnt;
static const uint32_t timer_ms = 9;

static void timer_handler(void *param)
{
    wakeup_cnt++;

    sleep_test_exec_timer_callback(param);

    hwtimer_start(wakeup_timer, MS_TO_TICKS(timer_ms));
}
#endif
#endif

static unsigned int rx_handler(const void *data, unsigned int len)
{
    uint32_t ret_len = len;
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;

    if (core_rx_handler[i]) {
        ret_len = core_rx_handler[i](data, len);
    }

    return ret_len;
}

static void tx_handler(const void *data, unsigned int len)
{
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;

    {
        if (core_tx_handler[i]) {
            core_tx_handler[i](data, len);
        }
    }

#ifdef NOAPP
    csp_subsys_msg_release(data, len);
#endif
}

#if defined(NOAPP) && defined(MCU2CSP_MSG_TEST)
static void mcu2cp_msg_test_client(void)
{
    csp_subsys_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rmt_msg_test_rx_handler);
    csp_subsys_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rmt_msg_test_tx_handler);
    rmt_msg_test(true, csp_subsys_msg_test_send, csp_subsys_get_msg_test_data);
}
#endif

static void csp_subsys_test_modules_init(void)
{
    POSSIBLY_UNUSED int ret = 0;

#if defined(SLEEP_TEST) || !defined(NOAPP)
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);
#endif
    hal_sysfreq_print_user_freq();

#ifdef NOAPP
#ifdef MCU2CSP_MSG_TEST
    mcu2cp_msg_test_client();
#endif

#ifdef MCU2CSP_COMM_DEMO_TEST
    sleep_test_register_loop_callback(csp_subsys_data_process_handle);
    csp_subsys_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, mcu2cp_msg_test_rx_handler);
    csp_subsys_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, mcu2cp_msg_test_tx_done_handler);
#endif

#ifdef CPU_MAX_POWER_TEST
    cpu_max_power_test();
#endif

#ifdef HWTIMER_LIST_TEST
    hwtimer_list_test();
#endif

#ifdef WDT_TEST
    wdt_test();
#endif

#if defined(SLEEP_TEST) && !defined(NO_TIMER)
    wakeup_timer = hwtimer_alloc(timer_handler, NULL);
    ASSERT(wakeup_timer, "Failed to alloc wakeup_timer");

    ret = hwtimer_start(wakeup_timer, MS_TO_TICKS(timer_ms));
#endif
#endif
}

static void mcu_ipc_chan0_open(void)
{
    int ret;

    ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_CORE0, HAL_RMT_IPC_CHAN_0, rx_handler, tx_handler, false, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

    ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);
}

static void mcu_ipc_chan0_close(void)
{
    int ret;

    ret = hal_rmt_ipc_stop_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);

    ret = hal_rmt_ipc_close(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);
}

void mcu_reset_handler(uint32_t count)
{
#ifdef CSP_SUBSYS_TRC_TO_MCU
    csp_subsys_trace_to_mcu_close();

    csp_subsys_trace_to_mcu_open();
#endif
    mcu_ipc_chan0_close();

    mcu_ipc_chan0_open();

    TRACE(0, "mcu reset count = %d", count);
}

int MAIN_ENTRY(void)
{
#ifdef NOAPP
    int ret;
#endif

    hwtimer_init();
    hal_dma_open();
    hal_iomux_set_csp_iomux();

#ifdef CSP_SUBSYS_TRC_TO_MCU
    csp_subsys_trace_to_mcu_open();
#endif

#ifdef DEBUG
    enum HAL_TRACE_TRANSPORT_T transport;

#ifdef CSP_SUBSYS_TRC_TO_MCU
    transport = HAL_TRACE_TRANSPORT_NULL;
#elif (DEBUG_PORT == 1)
    hal_iomux_set_uart0();

    transport = HAL_TRACE_TRANSPORT_UART0;
#else
    transport = HAL_TRACE_TRANSPORT_QTY;
#endif
    hal_trace_open(transport);
#endif

    mcu_ipc_chan0_open();

    hal_sleep_start_stats(10000, 10000);

#ifdef NOAPP
    ret = hal_rmt_ipc_send(rmt_ipc_ep, handshake_msg, (sizeof(handshake_msg) - 1));
    ASSERT(ret == 0, "hal_rmt_ipc_send failed: %d", ret);
#endif

    csp_subsys_test_modules_init();
    hal_cmu_mcu_reset_irq_enable(mcu_reset_handler);

    while (1) {
        sleep_test_exec_loop_callback();
#ifdef NOAPP
#ifdef RTOS
        osDelay(2);
#else
        hal_sleep_enter_sleep();
#endif
#else
        osSignalWait(0x0, osWaitForever);
#endif
    }

    return 0;
}
