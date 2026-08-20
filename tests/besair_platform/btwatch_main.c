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
#include "cmsis_os.h"
#include <stdio.h>
#include <stdarg.h>
#include "stdlib.h"
#include "string.h"
#include "cmsis.h"
#include "cmsis_nvic.h"
#include "hwtimer_list.h"
#include "analog.h"
#include "pmu.h"
#include "hal_trace.h"
#include "hal_dma.h"
#include "hal_timer.h"
#include "uart_cmd_test.h"
#include "hal_ipc_rmt_trace_reciver.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "hal_sleep.h"
#include "hal_norflash.h"
#include "hal_cache.h"
#include "hal_key.h"
#include "mpu_cfg.h"
#include "app_trace_rx.h"
#include "audioflinger.h"
#include "mcu_sensor_hub_app.h"
#include "hal_uart.h"

#ifdef OPENAMP_ENABLE
#include "rptun/chips/rptun_chips.h"
#endif

#ifdef DSP_TEST
#ifdef HIFI4_ADDA_LOOP_TEST
#include "codec_interface.h"
#endif
#endif

#ifdef SENSOR_HUB_TEST
#include "sensor_hub.h"
#endif

#ifdef BT_HOST_TEST
#include "bt_host.h"
#endif

#if defined(DSP_M55)
#include "dsp_m55.h"
#endif
#if defined(__M55_AS_SUBSYS__)
#include "dsp_m55_trc_to_mcu.h"
#endif
#include "bt_drv_interface.h"

#ifdef APP_RPC_BTH_M55_EN
#include "app_dsp_m55.h"
#endif

#ifdef APP_RPC_ENABLE
#include "app_rpc_api.h"
#endif

#include "eshell.h"
#include "app_eshell.h"

#ifdef BTH_IF_COMM_RPC_EN
#include "bth_if_thread_client.h"
#include "bth_bt_if_client.h"
#include "bth_a2dp_sink.h"
#endif

#include "mcu_dsp_hifi4_app.h"
#include "hal_ipc_notify_api.h"

static osThreadId main_thread_tid = NULL;

int system_reset(void)
{
    osThreadSetPriority(main_thread_tid, osPriorityRealtime);
    osSignalSet(main_thread_tid, 0x8);
    return 0;
}

int signal_send_to_main_thread(uint32_t signals)
{
    osSignalSet(main_thread_tid, signals);
    return 0;
}

int system_shutdown(void)
{
    TRACE(0,"system_shutdown!!");
    osThreadSetPriority(main_thread_tid, osPriorityRealtime);
    osSignalSet(main_thread_tid, 0x4);
    return 0;
}

WEAK void pmu_led_set_voltage_domains(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T volt)
{
}

WEAK void hal_cmu_cram_config(void)
{
}

void hal_ipc_notify_sys_bth(void);

#ifdef BTH_IF_COMM_RPC_EN
POSSIBLY_UNUSED static bth_server_state_monitor_cb bth_alive_state_report = NULL;
#endif

#if defined(APP_RPC_ENABLE) && defined(APP_RPC_BTH_DSP_EN)
#define BTH_PING_TIMEOUT_MAX_NUM        (3)
static uint16_t bth_ping_timeout_cnt = 0;
static uint8_t sys_ping_bth_timeout_handle(uint8_t status)
{
    bth_ping_timeout_cnt++;
    TRACE(1, "sys ping bth timeout:%d", bth_ping_timeout_cnt);
    if (bth_ping_timeout_cnt >= BTH_PING_TIMEOUT_MAX_NUM) {
        bth_ping_timeout_cnt = 0;
#ifdef BTH_IF_COMM_RPC_EN
        if (bth_alive_state_report) {
            bth_alive_state_report(false);
        }
#endif
    }
    return 0;
}

static void app_bth_conn_ping_timer_handler(void const *param);
osTimerDef (APP_PING_BTH_CONN_TIMER, app_bth_conn_ping_timer_handler);
static osTimerId app_bth_conn_ping_timer_id = NULL;
#define BTH_PING_PERIOD_MS              (5000)
static void app_bth_conn_ping_timer_handler(void const *param)
{
#if defined(APP_RPC_ENABLE) && defined(APP_RPC_BTH_DSP_EN)
    app_rpc_ping_cmd_send_handle(APP_RPC_CORE_BTH_DSP);
    osTimerStart(app_bth_conn_ping_timer_id, BTH_PING_PERIOD_MS);
#endif
}

static uint8_t sys_ping_bth_rsp_handle(uint8_t status)
{
    if (status) {
        bth_ping_timeout_cnt = 0;
        TRACE(0, "sys ping bth success");
    } else {
        bth_ping_timeout_cnt++;
        TRACE(1, "sys ping bth failure:%d", bth_ping_timeout_cnt);
    }
#ifdef BTH_IF_COMM_RPC_EN
    if (bth_ping_timeout_cnt >= BTH_PING_TIMEOUT_MAX_NUM) {
        bth_ping_timeout_cnt = 0;
        if (bth_alive_state_report) {
            bth_alive_state_report(false);
        }
    } else if (bth_ping_timeout_cnt == 0) {
        if (bth_alive_state_report) {
            bth_alive_state_report(true);
        }
    }
#endif
    return 0;
}
#endif

#ifdef BT_HOST_TEST
static void bt_host_tx_done(const void* data, unsigned int len)
{
}

static unsigned int bt_host_data_received(const void* data, unsigned int len)
{
    return len;
}
#endif

#ifdef DSP_M55
static void m55_tx_done(const void* data, unsigned int len)
{
}

static unsigned int m55_received(const void* data, unsigned int len)
{
    return len;
}
#endif

static int key_event_process(uint32_t key_code, uint8_t key_event)
{
    static int iic_sw_flag = 0;
    TRACE(2,"%s: key_code:%04x key_event:%d", __func__, key_code, key_event);

    if (key_event == 8)
    {
        if (iic_sw_flag)
        {
            iic_sw_flag = 0;
        }
        else
        {
            iic_sw_flag = 1;
        }
    }
    if (iic_sw_flag)
    {
        hal_iomux_set_analog_i2c();
    }
    else
    {
        hal_iomux_set_uart0();
    }
    return 0;
}

POSSIBLY_UNUSED
static void sleep_test_exec_timer_callback(void *param)
{
    int ret = analog_rc_clock_calib();
    if (ret) {
        TRACE(0, "rc clock calibrate fail");
        SAFE_PROGRAM_STOP();
    } else {
        TRACE(0, "rc clock calibrate success");
    }
}

#ifdef RC_CLK_ENABLE
// #define RC_TEMP_CALIB
#define RC_CALIB_TIMER_MS 10 * 1000
static HWTIMER_ID rc_calib_timer;

POSSIBLY_UNUSED
static void rc_timer_handler(void *param)
{

    TRACE(0, "%s", __FUNCTION__);
    sleep_test_exec_timer_callback(param);

    hwtimer_start(rc_calib_timer, MS_TO_TICKS(RC_CALIB_TIMER_MS));
}
#endif

int main(void)
{
    hwtimer_init();
    hal_sys_timer_open();

    hal_audma_open();
    hal_gpdma_open();

    hal_key_open(0, key_event_process);

#if (DEBUG_PORT == 1)
#if defined(__M55_AS_SUBSYS__)
#ifdef DSP_M55_TRC_TO_MCU
    dsp_m55_trace_to_mcu();
#endif
#else
    hal_iomux_set_uart0();
#endif
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#endif
#if (DEBUG_PORT == 2)
    hal_iomux_set_analog_i2c();
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
#endif

#ifdef TRACE_LVL_DEBUG
    hal_trace_set_log_level(LOG_LEVEL_DEBUG);
#endif

    hal_norflash_show_id_state(HAL_FLASH_ID_0, true);

    hal_iomux_ispi_access_init();

    mpu_cfg();

    pmu_open();
    analog_open();

    main_thread_tid = osThreadGetId();
    TRACE(0, "btwatch_main start, tid = %p\n", main_thread_tid);

#if defined(RC_CLK_ENABLE) && defined(RC_TEMP_CALIB)
    rc_calib_timer = hwtimer_alloc(rc_timer_handler, NULL);
    ASSERT(rc_calib_timer, "Failed to alloc rc_calib_timer");
    int ret = hwtimer_start(rc_calib_timer, MS_TO_TICKS(RC_CALIB_TIMER_MS));
    ASSERT(ret == E_HWTIMER_OK, "Failed to start hwtimer: %d" ,ret);
#endif

#if defined(OPENAMP_ENABLE)
    extern int bes_global_shmem_setup_ipc_buffer(void);
    bes_global_shmem_setup_ipc_buffer();
#endif

#ifdef DSP_TEST
    app_dsp_hifi4_init(APP_DSP_HIFI4_USER_INIT);
#ifdef HIFI4_ADDA_LOOP_TEST
    adda_loop_start_demo();
#endif
    hal_ipc_notify_sys_bth();
#endif

#ifdef OPENAMP_ENABLE
    rptun_init_mcu2hifi4(0);
#endif

#if defined(OPENAMP_ENABLE) && defined(SYSLOG_RPMSG)
    extern int syslog_rpmsg_server_init(void);
    syslog_rpmsg_server_init();
#endif

#ifdef BT_HOST_TEST
#ifdef BTH_IF_COMM_RPC_EN
    app_bth_if_client_init(&bth_alive_state_report);
    app_bth_bt_if_client_init();
    app_bth_a2dp_if_client_init();
    app_bth_ble_if_client_init();
    app_bth_a2dp_sink_if_client_init();
    //app_bth_hfp_cli_if_client_init();
#endif

    bt_host_open(bt_host_data_received, bt_host_tx_done);

#if defined(APP_RPC_ENABLE) && defined(APP_RPC_BTH_DSP_EN)
    app_rpc_ping_handle_cb_regist(sys_ping_bth_timeout_handle, sys_ping_bth_rsp_handle);
    app_rpc_ctx_init(APP_RPC_CORE_BTH_DSP);
    app_rpc_core_open(APP_RPC_CORE_BTH_DSP);

    if (app_bth_conn_ping_timer_id == NULL) {
        app_bth_conn_ping_timer_id = osTimerCreate(osTimer(APP_PING_BTH_CONN_TIMER), osTimerOnce, NULL);
        osTimerStart(app_bth_conn_ping_timer_id, 1000);
    }
#endif
#endif

#ifdef SENSOR_HUB_TEST
    app_sensor_hub_init();
#endif

#if defined(DSP_M55)
    dsp_m55_open(m55_received, m55_tx_done);
#endif

#if defined(OPENAMP_ENABLE) && defined(OPENAMP_ECHO_EXAMPLE)
    extern int rpmsg_echo_bth2sens_master(int argc, char *argv[]);
    rpmsg_echo_bth2sens_master(0, NULL);
#endif

#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_open();
    uart_cmd_init();
#endif

#ifdef AUDIOFLINGER_SUPPORT
    af_open();
#endif

#ifdef OPENAMP_CONTROLLER
    extern int rpmsg_controller_init(char *str);
    rpmsg_controller_init(NULL);
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_24M);
    //hal_sleep_start_stats(10000, 10000);

#ifdef APP_RPC_ENABLE
    app_eshell_rpc_init();
    eshell_rpc_run_cmd_func_cb_register(app_eshell_rpc_send_op_cmd_func, app_eshell_rpc_send_op_result_func);
#endif
    TRACE_IMM(0, "eshell start, send <help> for command list.");
    eshell_open(HAL_UART_ID_1, true);

    while (1) {
#if defined(__SYS_AS_MAIN__) && (defined(CHIP_BEST1600) || defined(CHIP_BEST1700))
        TRACE(0, "m55 alive");
#elif defined(__M55_AS_SUBSYS__) && defined(CHIP_BEST1600)
        TRACE(0, "m55 subsys alive");
#else
        TRACE(0, "m33 alive");
#endif
#ifdef UTILS_ESHELL_BT_TEST
        osSignalWait(0x0, osWaitForever);
#else
        osSignalWait(0x0, 10000);
#endif
    }
    return 0;
}

