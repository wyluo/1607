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
#if !(defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_SENS) || (defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)))
#include <string.h>
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "pmu.h"
#include "dsp_m55.h"
#include "dsp_m55_core.h"
#include "app_dsp_m55.h"
#include "mcu_dsp_m55_app.h"
#ifdef CORE_BRIDGE_MULTI_HDLR
#include "stream_dma_rpc.h"
#endif

static uint32_t app_dsp_m55_init_bitmap = 0;
static const uint32_t APP_DSP_M55_BITMAP_BITS = sizeof(app_dsp_m55_init_bitmap) * 8;
static bool g_m55_core_runing = false;
static bool dsp_m55_is_running = false;

static dsp_m55_core_rx_irq_handler_t core_rx_handler[CORE_IRQ_HDLR_ID_QTY];
static dsp_m55_core_tx_done_irq_handler_t core_tx_handler[CORE_IRQ_HDLR_ID_QTY];
static osMutexId mcu_dsp_m55_mutex_id = NULL;
osMutexDef(mcu_dsp_m55_mutex);

#ifndef CORE_BRIDGE_NO_PING_MSG
static void app_dsp_m55_ping_received_handler(uint8_t* ptr, uint16_t len)
{
    TRACE(0, "mcu gets ping from dsp m55 core, time %d ms.", GET_CURRENT_MS());

    if ((!g_m55_core_runing) && (dsp_m55_is_running == true)) {
        g_m55_core_runing = true;
        app_dsp_m55_notify_tx_thread_status(true);
    }
}

CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55_TASK_CMD_PING,
                                "ping mcu",
                                NULL,
                                app_dsp_m55_ping_received_handler,
                                0,
                                NULL,
                                NULL,
                                NULL);
#endif

static void app_dsp_m55_core_set_freq_received_handler(uint8_t* ptr, uint16_t len)
{
#if defined(BTH_AS_MAIN_MCU)
    enum HAL_CMU_AXI_FREQ_T freq = (enum HAL_CMU_AXI_FREQ_T)*ptr;
    hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_M55, freq);
#elif defined(CP_AS_SUBSYS)
#ifdef SUBSYS_INDEPENDENT_FREQ
    enum HAL_CMU_AXI_FREQ_T freq = (enum HAL_CMU_AXI_FREQ_T)*ptr;
    hal_subsysfreq_req(HAL_CMU_CP_SUBSYS_ID_0, freq);
#else
    enum HAL_CMU_FREQ_T freq = (enum HAL_CMU_FREQ_T)*ptr;
    hal_sysfreq_req(HAL_SYSFREQ_USER_M55C1, freq);
#endif
#endif
}

CORE_BRIDGE_INSTANT_COMMAND_TO_ADD(MCU_DSP_M55_INSTANT_CMD_AXI_SYSFREQ_REQ,
                                NULL,
                                app_dsp_m55_core_set_freq_received_handler);


void app_dsp_m55_register_rx_irq_handler(enum CORE_IRQ_HDLR_ID_T id,
    dsp_m55_core_rx_irq_handler_t handler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "%s: invalid id %d", __func__, id);
    core_rx_handler[id] = handler;
}

void app_dsp_m55_register_tx_irq_handler(enum CORE_IRQ_HDLR_ID_T id,
    dsp_m55_core_tx_done_irq_handler_t handler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "%s: invalid id %d", __func__, id);
    core_tx_handler[id] = handler;
}

static void app_dsp_m55_init_handler(void)
{
    app_dsp_m55_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, app_dsp_m55_bridge_data_received);
    app_dsp_m55_register_tx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, app_dsp_m55_bridge_data_tx_done);
}

static void app_dsp_m55_init_module(void)
{
#ifdef SINGLE_WIRE_UART_PMU
    pmu_uart_enable();
#endif
}

static unsigned int dsp_m55_rx_handler(const void *data, unsigned int len)
{
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;
    uint32_t rlen = 0;

#ifdef CORE_BRIDGE_MULTI_HDLR
    if (dma_rpc_msg_check(data, len)) {
        i = CORE_IRQ_HDLR_PRIO_HIGH;
    }
#endif
    if (core_rx_handler[i]) {
        rlen = core_rx_handler[i](data, len);
    }
    return rlen;
}

static void dsp_m55_tx_handler(const void *data, unsigned int len)
{
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;

#ifdef CORE_BRIDGE_MULTI_HDLR
    if (dma_rpc_msg_check(data, len)) {
        i = CORE_IRQ_HDLR_PRIO_HIGH;
    }
#endif
    if (core_tx_handler[i]) {
        core_tx_handler[i](data, len);
    }
}

#define DSP_M55_DELAY_CLOSE_TIME_IN_MS  (5000)
static void dsp_m55_delay_close_timer_handler(void const *param);
osTimerDef(DSP_M55_DELAY_CLOSE_TIMER, dsp_m55_delay_close_timer_handler);
static osTimerId dsp_m55_delay_close_timer_id = NULL;
static void dsp_m55_delay_close_timer_handler(void const *param)
{
    app_dsp_m55_bridge_trigger_turn_off();
}

void app_dsp_m55_delay_close_timer_start(void)
{
    if (NULL == dsp_m55_delay_close_timer_id) {
        dsp_m55_delay_close_timer_id = osTimerCreate(osTimer(DSP_M55_DELAY_CLOSE_TIMER), osTimerOnce, NULL);
    }

    osTimerStop(dsp_m55_delay_close_timer_id);
    osTimerStart(dsp_m55_delay_close_timer_id, DSP_M55_DELAY_CLOSE_TIME_IN_MS);
}

void app_dsp_m55_delay_close_timer_stop(void)
{
    if (dsp_m55_delay_close_timer_id) {
        osTimerStop(dsp_m55_delay_close_timer_id);
    }
}
// mcu to initialize M55 module
void app_dsp_m55_init(APP_CROSS_CORE_USER_E user)
{
    TRACE(3, "[%s] user:%d bitmap:0x%x", __func__, user, app_dsp_m55_init_bitmap);
    ASSERT(user < APP_DSP_M55_BITMAP_BITS, "[%s] user too big: %d", __func__, user);

    osMutexWait(mcu_dsp_m55_mutex_id, osWaitForever);
    app_dsp_m55_delay_close_timer_stop();
    if ((!dsp_m55_is_running) && (0 == app_dsp_m55_init_bitmap)) {

        dsp_m55_is_running = true;

        app_dsp_m55_bridge_init();

        app_dsp_m55_init_handler();

        g_m55_core_runing = false;

        int ret = app_cross_core_open(APP_CROSS_CORE_M55, dsp_m55_rx_handler, dsp_m55_tx_handler);

        ASSERT(ret == 0, "dsp_m55_open failed: %d", ret);
        osDelay(5);

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
        // init dsp_m55 freq machine state, dsp m55 will automatically set freq to 24MHz.
        hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_M55, HAL_CMU_AXI_FREQ_24M);
#elif defined(CP_AS_SUBSYS)
        hal_sysfreq_req(HAL_SYSFREQ_USER_M55C1, HAL_CMU_FREQ_24M);
#endif
        app_dsp_m55_init_module();

#ifdef CORE_BRIDGE_NO_PING_MSG
        g_m55_core_runing = true;
        app_dsp_m55_notify_tx_thread_status(true);
#endif
    }

    app_dsp_m55_init_bitmap |= (1 << user);
    osMutexRelease(mcu_dsp_m55_mutex_id);
}

void dsp_m55_core_deinit(void)
{
    osMutexWait(mcu_dsp_m55_mutex_id, osWaitForever);

    if (!dsp_m55_is_running)
    {
        osMutexRelease(mcu_dsp_m55_mutex_id);
        return;
    }

    if (app_dsp_m55_init_bitmap) {
        osMutexRelease(mcu_dsp_m55_mutex_id);
        return;
    }

    dsp_m55_is_running = false;
    app_dsp_m55_bridge_send_cmd(MCU_DSP_M55_INSTANT_CMD_DISABLE_M55, NULL, 0);

    osSemaphoreId deinit_sem_id = app_dsp_m55_get_deinit_sem_id();
    int32_t status = osSemaphoreWait(deinit_sem_id, osWaitForever);
    ASSERT(status > 0, "osSemaphoreWait failed %d", status);

    // wait core bridge thread send finished
    volatile uint32_t timeout_cnt = 20;
    uint32_t dly_list[] = {5,10,15,20,25};
    uint32_t txcnt = 0;
    do {
        txcnt = app_dsp_m55_bridge_get_tx_mailbox_cnt();
        if (txcnt > 0 || !app_dsp_m55_bridge_is_tx_idle()) {
            if (timeout_cnt == 0) {
                TRACE(2, "[%s]:WARNING: tx mailbox is not empty yet.mailbox=%d idle=%d", __func__, txcnt,app_dsp_m55_bridge_is_tx_idle());
                break;
            }
            timeout_cnt--;
            osDelay(dly_list[timeout_cnt%5]);
        }
    } while (txcnt > 0 || !app_dsp_m55_bridge_is_tx_idle());

    // clear & reset status for core bridge
    g_m55_core_runing = false;
    app_dsp_m55_notify_tx_thread_status(false);

    // close low level data route
    app_cross_core_close(APP_CROSS_CORE_M55);

    osDelay(2);

    app_dsp_m55_bridge_deinit();

#ifdef CHIP_SUBSYS_BTH
    // dsp_m55 close should reset dsp_m55 freq machine status as 32KHz.
    hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_M55, HAL_CMU_AXI_FREQ_32K);
#elif defined(CP_AS_SUBSYS)
    hal_sysfreq_req(HAL_SYSFREQ_USER_M55C1, HAL_CMU_FREQ_32K);
#endif

    osMutexRelease(mcu_dsp_m55_mutex_id);
}

void app_dsp_m55_deinit(APP_CROSS_CORE_USER_E user)
{
    TRACE(3, "[%s] user:%d bitmap:0x%x", __func__, user, app_dsp_m55_init_bitmap);
    ASSERT(user < APP_DSP_M55_BITMAP_BITS, "[%s] user too big: %d", __func__, user);

    osMutexWait(mcu_dsp_m55_mutex_id, osWaitForever);
    uint32_t formerBitmap = app_dsp_m55_init_bitmap;
    app_dsp_m55_init_bitmap &= ~(1 << user);
    if ((formerBitmap > 0) && (0 == app_dsp_m55_init_bitmap)) {
        app_dsp_m55_delay_close_timer_start();
    }
    osMutexRelease(mcu_dsp_m55_mutex_id);
}

void app_dsp_m55_force_deinit(void)
{
    osMutexWait(mcu_dsp_m55_mutex_id, osWaitForever);
    app_dsp_m55_init_bitmap = APP_CROSS_CORE_M55_USER_INIT;
    dsp_m55_core_deinit();
    osMutexRelease(mcu_dsp_m55_mutex_id);
}

bool app_dsp_m55_is_running(void)
{
    return g_m55_core_runing;
}

void app_dsp_m55_first_init(void)
{
    if (mcu_dsp_m55_mutex_id == NULL) {
        mcu_dsp_m55_mutex_id = osMutexCreate(osMutex(mcu_dsp_m55_mutex));
    }
}

static void app_dsp_m55_core_transmit_disable_m55_handler(uint8_t* ptr, uint16_t len)
{
    app_dsp_m55_bridge_send_instant_cmd_data(MCU_DSP_M55_INSTANT_CMD_DISABLE_M55, ptr, len);
}

CORE_BRIDGE_INSTANT_COMMAND_TO_ADD(MCU_DSP_M55_INSTANT_CMD_DISABLE_M55,
                                app_dsp_m55_core_transmit_disable_m55_handler,
                                NULL);

#endif
