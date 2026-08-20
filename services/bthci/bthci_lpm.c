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

#include "cmsis_os.h"
#include "cmsis.h"
#include "hal_gpio.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hal_sdio_device.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
//#include "wifi_sdio_drv.h"
#include "bthci.h"
#include "bthci_uart_io.h"
#include "bthci_state_record.h"
#include "cqueue.h"
#include "bthci_lpm.h"

#ifdef BT_SLEEP_DISABLE_VPA
#include "pmu.h"
#endif

#ifndef BTHCI_LPM_USE_GPIO
#define BTHCI_LPM_USE_WIFI_SDIO
#endif

#ifdef BTHCI_LPM_USE_GPIO
#define HOST_WAKE_BT_PIN (HAL_GPIO_PIN_P0_0)
#define BT_WAKE_HOST_PIN (HAL_GPIO_PIN_P0_1)
#elif defined(BTHCI_LPM_USE_WIFI_SDIO)
#define WIFI_WAKEUP_AP_PIN (HAL_GPIO_PIN_P0_6)
#endif

#define BTHCI_SLEEP_DELAY_MS (5*1000)

enum BT_POWER_STATE_T {
    ACTIVE_STATE,
    SLEEP_STATE,
};

struct bt_lpm_t {
    enum BT_POWER_STATE_T power_state;
    bool recent_active_flag;
    bool allow_sleep_flag;
};

static struct bt_lpm_t bt_lpm_ctx;

#define BT_LPM_SIG_BUF_SIZE (128)
static uint8_t bt_lpm_buf[BT_LPM_SIG_BUF_SIZE];
static CQueue bt_lpm_queue;
static osSemaphoreId bt_lpm_sema = NULL;
osSemaphoreDef(bt_lpm_sema);

osThreadId bthci_lpm_thread_id;
static void bthci_lpm_thread(void const *argument);
osThreadDef(bthci_lpm_thread, osPriorityHigh, 1, (2048), "bthci_lpm_thread");

static void bthci_sleep_timer_handler(void const *param);
osTimerDef (BTHCI_SLEEP, bthci_sleep_timer_handler);
static osTimerId bthci_sleep_timer_id = NULL;

static bool need_wakeup_host = false;
static osSemaphoreId bt_wakeup_done_sema = NULL;
osSemaphoreDef(bt_wakeup_done_sema);

static bool bthci_sleep_allowed(void)
{
#ifdef BTHCI_LPM_USE_GPIO
    uint8_t val = hal_gpio_pin_get_val(HOST_WAKE_BT_PIN);
    bt_lpm_ctx.allow_sleep_flag = !val;
#endif
    if (!bt_lpm_ctx.allow_sleep_flag ) {
        TRACE(0, "sleep_judge flag:%d", bt_lpm_ctx.allow_sleep_flag );
        return false;
    }
    return true;
}

static void bthci_sleep_timer_handler(void const *param)
{
    if (bt_lpm_ctx.recent_active_flag == false) {
        bthci_lpm_event_notify(BT_ENTER_SLEEP_SIGNAL);
    }

    bt_lpm_ctx.recent_active_flag = false;
}

static void bthci_wakeup_host(void)
{

#ifdef BTHCI_LPM_USE_GPIO
    hal_gpio_pin_set(BT_WAKE_HOST_PIN);
    hal_sys_timer_delay(US_TO_TICKS(200));
    hal_gpio_pin_clr(BT_WAKE_HOST_PIN);
#elif defined(BTHCI_LPM_USE_WIFI_SDIO)
    uint8_t val = hal_gpio_pin_get_val(WIFI_WAKEUP_AP_PIN);
    TRACE(0, "bt_wake_ap start pin_val:%d", val);
#ifdef BES_UNIFIED_PM
    wlan_wakeup_ap(1);
#endif
    val = hal_gpio_pin_get_val(WIFI_WAKEUP_AP_PIN);
    TRACE(0, "bt_wake_ap finish pin_val:%d", val);
#endif
}

#ifdef BTHCI_LPM_USE_GPIO
static void wakeup_bt_irq_handler(enum HAL_GPIO_PIN_T pin)
{
    bt_lpm_ctx.recent_active_flag = true;
    bthci_lpm_event_notify(HOST_WAKEUP_BT_SIGNAL);
}
#endif

void bthci_lpm_event_notify(BT_LPM_STAT_E event)
{
    uint32_t lock;
    int ret;

    lock = int_lock();
    ret = EnCQueue(&bt_lpm_queue, (uint8_t *)&event, sizeof(BT_LPM_STAT_E));
    int_unlock(lock);

    if (!ret) {
        osSemaphoreRelease(bt_lpm_sema);
    } else {
        TRACE(0, "enqueue lpm event:%d fail", event);
    }
}

static void bthci_lpm_sdio_status_set(void)
{
    //wifi_set_bt_wakeup();
    //hal_device_status_set(BT_WAKEUP_READY);
}

static void bthci_lpm_sdio_status_clr(void)
{
    //wifi_set_bt_sleep();
    //hal_device_status_clr(BT_WAKEUP_READY);
}

static void bthci_lpm_event_handle(uint8_t status)
{
    switch (status)
    {
    case BT_ENTER_SLEEP_SIGNAL:
        if (bthci_sleep_allowed()) {
            TRACE(0, "BT_ENTER_SLEEP");
#ifdef BT_SLEEP_DISABLE_VPA
            pmu_vpa_enable(VPA_USER_BT, false);
#endif
#ifdef BTHCI_IO_UART
            bthci_uart_rx_stop();
#endif
            osTimerStop(bthci_sleep_timer_id);
            bt_lpm_ctx.power_state = SLEEP_STATE;
            bthci_lpm_sdio_status_clr();
        }
        break;
    case BT_ALLOW_SLEEP_SIGNAL:
        TRACE(0, "BT_ALLOW_SLEEP");
        bt_lpm_ctx.allow_sleep_flag = true;
        need_wakeup_host = true;
        break;
    case HOST_WAKEUP_BT_SIGNAL:
        bt_lpm_ctx.allow_sleep_flag = false;
        need_wakeup_host = false;
        if (bt_lpm_ctx.power_state == SLEEP_STATE) {
            TRACE(0, "HOST_WAKEUP_BT");
#ifdef BT_SLEEP_DISABLE_VPA
            pmu_vpa_enable(VPA_USER_BT, true);
#endif
#ifdef BTHCI_IO_UART
            bthci_uart_rx_start();
#endif
            osTimerStop(bthci_sleep_timer_id);
            osTimerStart(bthci_sleep_timer_id, BTHCI_SLEEP_DELAY_MS);
            bt_lpm_ctx.power_state = ACTIVE_STATE;
        }
        break;
    case BT_WAKEUP_HOST_SIGNAL:
        TRACE(0, "BT_WAKEUP_HOST");
        bthci_wakeup_host();
        osSemaphoreRelease(bt_wakeup_done_sema);
        if (bt_lpm_ctx.power_state  == SLEEP_STATE) {
#ifdef BT_SLEEP_DISABLE_VPA
            pmu_vpa_enable(VPA_USER_BT, true);
#endif
#ifdef BTHCI_IO_UART
            bthci_uart_rx_start();
#endif
            osTimerStop(bthci_sleep_timer_id);
            osTimerStart(bthci_sleep_timer_id, BTHCI_SLEEP_DELAY_MS);
            bt_lpm_ctx.power_state = ACTIVE_STATE;
        }
        break;
    default:
        TRACE(0, "warning! unknown status:%d", status);
        break;
    }
}

static void bthci_lpm_thread(void const *argument)
{
    uint8_t bt_lpm_status;
    uint32_t lock;
    int ret;

    while (1) {
        osSemaphoreWait(bt_lpm_sema, osWaitForever);
        lock = int_lock();
        ret = PeekCQueueToBuf(&bt_lpm_queue, (CQItemType *)&bt_lpm_status, sizeof(bt_lpm_status));
        if (!ret) {
            DeCQueue(&bt_lpm_queue, 0, sizeof(bt_lpm_status));
            int_unlock(lock);

            bthci_lpm_event_handle(bt_lpm_status);
        } else {
            int_unlock(lock);
        }
    }
}

void bthci_lpm_tx_handler(void)
{
    bt_lpm_ctx.recent_active_flag = true;

    if (bt_lpm_ctx.power_state == SLEEP_STATE) {
        TRACE(0, "warning! TX hander should be always active");
        bthci_lpm_event_notify(HOST_WAKEUP_BT_SIGNAL);
    }
}

void bthci_lpm_rx_handler(void)
{
    int32_t status;

    bt_lpm_ctx.recent_active_flag = true;
    if ((bt_lpm_ctx.power_state == SLEEP_STATE) || (need_wakeup_host == true)) {
        need_wakeup_host = false;
        bthci_lpm_event_notify(BT_WAKEUP_HOST_SIGNAL);
        status = osSemaphoreWait(bt_wakeup_done_sema, 500);
        if(status <= 0) {
            TRACE(0, "bt wakeup host timeout");
        }
    }
}

void bthci_lpm_init(void)
{
    bt_lpm_ctx.power_state = ACTIVE_STATE;
    bt_lpm_ctx.recent_active_flag = true;
#ifdef BTHCI_PWRON_ALLOW_SLEEP
    bt_lpm_ctx.allow_sleep_flag = true;
#else
    bthci_lpm_sdio_status_set();
    bt_lpm_ctx.allow_sleep_flag = false;
#endif

#ifdef BTHCI_LPM_USE_GPIO
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {(enum HAL_IOMUX_PIN_T)BT_WAKE_HOST_PIN, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {(enum HAL_IOMUX_PIN_T)HOST_WAKE_BT_PIN, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(BT_WAKE_HOST_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set_dir(HOST_WAKE_BT_PIN, HAL_GPIO_DIR_IN, 0);

    struct HAL_GPIO_IRQ_CFG_T cfg;
    cfg.irq_debounce = 1;
    cfg.irq_enable = 1;
    cfg.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;
    cfg.irq_handler = wakeup_bt_irq_handler;
    cfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    hal_gpio_setup_irq(HOST_WAKE_BT_PIN, &cfg);
#endif

    InitCQueue(&bt_lpm_queue, BT_LPM_SIG_BUF_SIZE, (uint8_t *)&bt_lpm_buf);
    if (!bt_lpm_sema) {
        bt_lpm_sema = osSemaphoreCreate(osSemaphore(bt_lpm_sema), 0);
        if (bt_lpm_sema == NULL) {
            TRACE(0, "create bt_lpm_sema fail\n");
            return;
        }
    }
    if (!bt_wakeup_done_sema) {
        bt_wakeup_done_sema = osSemaphoreCreate(osSemaphore(bt_wakeup_done_sema), 0);
        if (bt_wakeup_done_sema == NULL) {
            TRACE(0, "create bt_wakeup_done_sema fail\n");
            return;
        }
    }
    if (bthci_lpm_thread_id == NULL) {
        bthci_lpm_thread_id = osThreadCreate(osThread(bthci_lpm_thread), NULL);
        ASSERT(bthci_lpm_thread_id != NULL, "create bthci_lpm_thread fail");
    }

    if (bthci_sleep_timer_id == NULL) {
        bthci_sleep_timer_id = osTimerCreate (osTimer(BTHCI_SLEEP), osTimerPeriodic, NULL);
    }
    osTimerStart(bthci_sleep_timer_id, BTHCI_SLEEP_DELAY_MS);
}

void bthci_lpm_deinit(void)
{
    bt_lpm_ctx.power_state = SLEEP_STATE;
    bt_lpm_ctx.recent_active_flag = false;
    bt_lpm_ctx.allow_sleep_flag = true;
    if (bthci_sleep_timer_id) {
        osTimerStop(bthci_sleep_timer_id);
    }
    bthci_lpm_sdio_status_clr();
}