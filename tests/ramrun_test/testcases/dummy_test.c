/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include "hal_sysfreq.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_key.h"
#include "hal_sleep.h"
#include "hwtimer_list.h"
#include "pmu.h"
#ifdef HWTEST
#include "hwtest.h"
#endif
#ifdef RTOS
#include "cmsis_os.h"
#endif
#ifdef BTHCI_ENABLE
#include "bthci.h"
#endif
#ifdef FLASH_NV_FACTORY
#include "factory_section.h"
#include "norflash_api.h"
#endif
#ifdef KERNEL_RTX
#define OS_TIME_STR                     "[%2u/%u]"
#define OS_CUR_TIME                     , SysTick->VAL, os_time
#else
#define OS_TIME_STR
#define OS_CUR_TIME
#endif

#if defined(MS_TIME)
#define TIME_STR                        "[%u]" OS_TIME_STR
#define CUR_TIME                        TICKS_TO_MS(hal_sys_timer_get())  OS_CUR_TIME
#elif defined(RAW_TIME)
#define TIME_STR                        "[0x%X]" OS_TIME_STR
#define CUR_TIME                        hal_sys_timer_get()  OS_CUR_TIME
#else
#define TIME_STR                        "[%u/0x%X]" OS_TIME_STR
#define CUR_TIME                        TICKS_TO_MS(hal_sys_timer_get()), hal_sys_timer_get() OS_CUR_TIME
#endif

#ifdef SIMU
#define TIMER_IRQ_PERIOD_MS             3
#define DELAY_PERIOD_MS                 4
#elif defined(SLEEP_TEST) && (SLEEP_TEST)
#define TIMER_IRQ_PERIOD_MS             3000
#define DELAY_PERIOD_MS                 4000
#else
#define TIMER_IRQ_PERIOD_MS             1000
#define DELAY_PERIOD_MS                 2000
#endif

#if defined(DEBUG) && (DEBUG_PORT == 1)
static bool i2c_flag = false;

static void switch_between_i2c_and_uart(bool to_i2c, bool flush_trace)
{
    uint32_t lock;

    lock = int_lock();

    if (to_i2c) {
        TR_INFO(TR_MOD(MAIN), "Switch to I2C");
        if (flush_trace) {
            TRACE_FLUSH();
        }
        while (hal_trace_busy());
        hal_trace_pause();

        hal_iomux_set_analog_i2c();
    } else {
        hal_iomux_set_uart0();

        hal_trace_continue();
        if (flush_trace) {
            TRACE_FLUSH();
        }
        TR_INFO(TR_MOD(MAIN), "Switch to UART0");
    }

    int_unlock(lock);
}
#endif

static HWTIMER_CALLBACK_T timer_cb[3];

#ifdef __cplusplus
extern "C"
#endif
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

static void (*loop_cb[3])(void);

#ifdef __cplusplus
extern "C"
#endif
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

#ifdef NO_TIMER
#if defined(SLEEP_TEST) && (SLEEP_TEST)
static bool wakeup_flag = false;
#endif
#else
static HWTIMER_ID hw_timer = NULL;
static void timer_handler(void *param)
{
    TR_INFO(TR_MOD(MAIN), TIME_STR " Timer handler: %u", CUR_TIME, (uint32_t)param);

    sleep_test_exec_timer_callback(param);

    hwtimer_start(hw_timer, MS_TO_TICKS(TIMER_IRQ_PERIOD_MS));
    TR_INFO(TR_MOD(MAIN), TIME_STR " Start timer %u ms", CUR_TIME, TIMER_IRQ_PERIOD_MS);
}
#endif

static int key_event_process(uint32_t key_code, uint8_t key_event)
{
    TR_INFO(TR_MOD(MAIN), "%s: code=0x%X event=%u", __FUNCTION__, key_code, key_event);

    if (key_code == HAL_KEY_CODE_PWR) {
        if (0) {
#if (defined(SLEEP_TEST) && (SLEEP_TEST)) && defined(NO_TIMER)
        } else if (key_event == HAL_KEY_EVENT_CLICK) {
            enum HAL_CMU_FREQ_T sys_freq;

            wakeup_flag = !wakeup_flag;
            if (wakeup_flag) {
                sys_freq = HAL_CMU_FREQ_26M;
            } else {
                sys_freq = HAL_CMU_FREQ_32K;
            }
            hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, sys_freq);

            TR_INFO(TR_MOD(MAIN), "%s: sleep=%d", __FUNCTION__, !wakeup_flag);
#endif
#if defined(DEBUG) && (DEBUG_PORT == 1)
        } else if (key_event == HAL_KEY_EVENT_LONGPRESS) {
            i2c_flag = !i2c_flag;
            switch_between_i2c_and_uart(i2c_flag, true);
#endif
        }
    }

    return 0;
}

#if (defined(WIFI_TEST) || defined(BTHCI_ENABLE)) && defined(FLASH_NV_FACTORY)
static void flash_init_factory(void)
{
    hal_norflash_init(HAL_FLASH_ID_0);
    norflash_api_init();
    factory_section_init();
    factory_section_open();
}
#endif

void dummy_test(void)
{
    enum HAL_CMU_FREQ_T sys_freq;
    hwtimer_init();

#if defined(SLEEP_TEST) && (SLEEP_TEST)
    sys_freq = HAL_CMU_FREQ_32K;
#elif defined(ULTRA_LOW_POWER)
    sys_freq = HAL_CMU_FREQ_52M;
#else
    sys_freq = HAL_CMU_FREQ_208M;
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, sys_freq);
    TRACE(0, "CPU freq: %uMhz", hal_sys_timer_calc_cpu_freq(5, 0)/1000000);

    hal_sleep_start_stats(10000, 10000);

#ifdef HWTEST

#ifdef USB_SERIAL_TEST
    usb_serial_test();
#endif
#ifdef USB_SERIAL_DIRECT_XFER_TEST
    usb_serial_direct_xfer_test();
#endif
#ifdef USB_AUDIO_TEST
    usb_audio_test();
#endif
#ifdef I2C_TEST
    i2c_test();
#endif
#ifdef AF_TEST
    af_test();
#endif
#ifdef VD_TEST
    voice_detector_test();
#endif
#ifdef CP_TEST
    cp_test();
#endif
#ifdef SEC_ENG_TEST
    sec_eng_test();
#endif
#ifdef TDM_TEST
    tdm_test();
#endif
#ifdef A7_DSP_TEST
    a7_dsp_test();
#endif
#ifdef TRANSQ_TEST
    transq_test();
#endif
#ifdef FLASH_TEST
    flash_test();
#endif
#ifdef PSRAM_TEST
    psram_test();
#endif
#ifdef PSRAMUHS_TEST
    psramuhs_test();
#endif
#ifdef MBW_TEST
    mbw_test();
#endif
#ifdef SPI_NORFLASH_TEST
    spi_norflash_test();
#endif
#ifdef QSPI_TEST
    qspi_test();
#endif
#ifdef SENSOR_HUB_TEST
    sensor_hub_test();
#endif
#ifdef CODEC_SIMU
    codec_test();
#endif
#ifdef I2S_TEST
    i2s_test();
#endif
#ifdef SENSOR_TEST
    sensor_test();
#endif
#ifdef BECO_TEST
    beco_test();
#endif
#ifdef TZ_TEST
    tz_test();
#endif

#ifdef BT_CONN_SIMU
    bt_conn_simu();
#endif

#ifdef FT_TEST
    ft_test_main();
#endif

#if (defined(WIFI_TEST) || defined(BTHCI_ENABLE)) && defined(FLASH_NV_FACTORY)
    flash_init_factory();
#endif

#if defined(BTHCI_ENABLE) && !defined(CONN_HOST_POWER_CTRL)
    hci_open();
#endif

#ifdef WIFI_TEST
    wifi_test();
#endif

#ifdef SDIO_DEVICE_TEST
    sdio_device_test();
#endif

#if !(defined(SLEEP_TEST) && (SLEEP_TEST))
    SAFE_PROGRAM_STOP();
#endif

#endif // HWTEST
    hal_key_open(false, key_event_process);

#if defined(DEBUG) && (DEBUG_PORT == 1)
    TR_INFO(TR_MOD(MAIN), "TIP: Long press PwrKey to switch between I2C and UART0");
#endif

#ifdef CHIP_FUNCTION_TEST
    chip_function_test();
#endif

#ifdef NO_TIMER
#if defined(SLEEP_TEST) && (SLEEP_TEST)
#if (SLEEP_TEST == 2)
    wakeup_flag = true;
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);
    TR_INFO(TR_MOD(MAIN), "Single click PwrKey to sleep ...");
#else
    TR_INFO(TR_MOD(MAIN), "Enter sleep (and single click PwrKey to wakeup) ...");
#endif
#endif
#else
    hw_timer = hwtimer_alloc(timer_handler, 0);
    hwtimer_start(hw_timer, MS_TO_TICKS(TIMER_IRQ_PERIOD_MS));
    TR_INFO(TR_MOD(MAIN), TIME_STR " Start timer %u ms", CUR_TIME, TIMER_IRQ_PERIOD_MS);
#endif

    while (1) {
        sleep_test_exec_loop_callback();
#if (defined(SLEEP_TEST) && (SLEEP_TEST)) && !defined(RTOS)
        hal_sleep_enter_sleep();
#else
#if defined(NO_TIMER) && defined(RTOS)
        osSignalWait(0x0, osWaitForever);
#elif !defined(NO_TIMER)
        osDelay(DELAY_PERIOD_MS);
        TR_INFO(TR_MOD(MAIN), TIME_STR " Delay %u ms done", CUR_TIME, DELAY_PERIOD_MS);
#endif
#endif
    }

    SAFE_PROGRAM_STOP();
    return;
}

void test_main(void) __attribute__((weak,alias("dummy_test")));
