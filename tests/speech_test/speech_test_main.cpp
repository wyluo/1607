/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "speech_test.h"
#include "plat_addr_map.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_wdt.h"
#include "hal_sleep.h"
#include "hal_bootmode.h"
#include "hal_norflash.h"
#include "hal_trace.h"
#include "cmsis.h"
#include "hwtimer_list.h"
#include "pmu.h"
#include "analog.h"
#include "apps.h"
#include "hal_gpio.h"
#include "tgt_hardware.h"
#include "list.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif

#include "audioflinger.h"
#include "app_thread.h"
#include "app_key.h"
#include "app_pwl.h"
// #include "app_audio.h"
#include "app_overlay.h"
#include "app_utils.h"
#include "app_status_ind.h"

static osThreadId main_thread_tid = NULL;

void system_send_signal(int id)
{
    osSignalSet(main_thread_tid, 0x01 << id);
}

extern "C" int system_shutdown(void)
{
    osThreadSetPriority(main_thread_tid, osPriorityRealtime);
    // system_send_signal(30);
    osSignalSet(main_thread_tid, 0x01);
    return 0;
}

extern "C" int system_reset(void)
{
    osThreadSetPriority(main_thread_tid, osPriorityRealtime);
    // system_send_signal(31);
    osSignalSet(main_thread_tid, 0x02);
    return 0;
}

void key_shutdown(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
    system_shutdown();
}

int power_key_click(void);
int power_key_doubleclick(void);
void key_process(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
    switch(status->event)
    {
        case APP_KEY_EVENT_CLICK:
            TRACE(0,"first blood");
            power_key_click();
            break;
        case APP_KEY_EVENT_DOUBLECLICK:
            TRACE(0,"double kill");
            power_key_doubleclick();
            break;
        case APP_KEY_EVENT_TRIPLECLICK:
            TRACE(0,"triple kill");
            break;
        case APP_KEY_EVENT_ULTRACLICK:
            TRACE(0,"ultra kill");
            break;
        case APP_KEY_EVENT_RAMPAGECLICK:
            TRACE(0,"rampage kill!you are crazy!");
            break;
    }
}

int tgt_hardware_setup(void)
{
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)cfg_hw_pinmux_pwl, sizeof(cfg_hw_pinmux_pwl)/sizeof(struct HAL_IOMUX_PIN_FUNCTION_MAP));
    if (app_battery_ext_charger_indicator_cfg.pin != HAL_IOMUX_PIN_NUM){
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&app_battery_ext_charger_indicator_cfg, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)app_battery_ext_charger_indicator_cfg.pin, HAL_GPIO_DIR_OUT, 0);
    }
    return 0;
}

const APP_KEY_HANDLE  app_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGLONGPRESS},"KEY PROCESS",key_shutdown, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGPRESS},"KEY PROCESS",key_process, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_DOUBLECLICK},"KEY PROCESS",key_process, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_TRIPLECLICK},"KEY PROCESS",key_process, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"KEY PROCESS",key_process, NULL},

    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_UP},"KEY PROCESS",key_process, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGPRESS},"KEY PROCESS",key_process, NULL},

    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_UP},"KEY PROCESS",key_process, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_LONGPRESS},"KEY PROCESS",key_process, NULL},
};

void key_init(void)
{
    uint8_t i = 0;
    TRACE(1,"%s",__func__);

    app_key_handle_clear();
    for (i=0; i<(sizeof(app_key_handle_cfg)/sizeof(APP_KEY_HANDLE)); i++){
        app_key_handle_registration(&app_key_handle_cfg[i]);
    }
}

// Add test function
int power_key_click(void)
{
    // mics_calibration_test();
    // speech_com_test();
    // loop_test();
    vqe_test();
    // resample_test();
    // resample_fix_test();

    // codec_i2s_test();

    // audio_section_test();

    return 0;
}

// Add test function
int power_key_doubleclick(void)
{

    return 0;
}

int platform_init(void)
{
    TRACE(1,"[%s]...", __func__);
    app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_52M);
    list_init();
    app_os_init();

    app_key_open(true);

    hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT);

    af_open();
    // app_audio_open();
    // app_audio_manager_open();
    app_overlay_open();

    key_init();

    // Add test module initialization function

    TRACE(1,"[%s] OK", __func__);

    return 0;
}

int main(void)
{
    uint8_t sys_case = 0;

    tgt_hardware_setup();

    main_thread_tid = osThreadGetId();

    hwtimer_init();

    hal_dma_set_delay_func((HAL_DMA_DELAY_FUNC)osDelay);
    hal_audma_open();
    hal_gpdma_open();

#ifdef DEBUG
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);

    // Enable this if you want use I2C and TRACE together;
    // I2C use UART0 port; TRACE use UART1 port
    // hal_iomux_set_analog_i2c();
    // hal_iomux_set_uart1();
    // hal_trace_open(HAL_TRACE_TRANSPORT_UART1);

    hal_sleep_start_stats(10000, 10000);
#endif

    hal_iomux_ispi_access_init();

    pmu_open();
    analog_open();

    platform_init();

    // test moudle
    // loop_test();

    while (1)
    {
        osEvent evt;
        osSignalClear (main_thread_tid, 0x0f);

        // wait any signal
        evt = osSignalWait(0x0, osWaitForever);

        // get role from signal value
        if(evt.status == osEventSignal)
        {
            TRACE(2,"[%s] Signals = %d", __func__, evt.value.signals);
            if(evt.value.signals & 0x01)
            {
                sys_case = 1;
                break;
            }
            else if(evt.value.signals & 0x02)
            {
                sys_case = 2;
                break;
            }
            else if(evt.value.signals & 0x04)
            {
                // Close stream
                // mics_calibration_test();
                // speech_com_test();
            }
        }
        else
        {
            TRACE(1,"[%s] No signal", __func__);
            sys_case = 1;
            break;
        }
     }

    TRACE(1,"byebye~~~ %d\n", sys_case);
    if ((sys_case == 1)||(sys_case == 0)){
        TRACE(0,"shutdown\n");
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
        pmu_shutdown();
    }else if (sys_case == 2){
        TRACE(0,"reset\n");
        pmu_reboot();
    }

    return 0;
}
