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

#ifdef TEST_CAPSENSE_SPI
#include "test_capsensor.h"
#endif

#ifdef BT_CONTROLLER_TEST
#include "bt_controller.h"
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

#if defined(UTILS_ESHELL_EN)
#include "eshell.h"
#include "app_eshell.h"
#endif

#ifdef BTH_IF_COMM_RPC_EN
#include "bth_if_thread_client.h"
#include "bth_bt_if_client.h"
#include "bth_a2dp_sink.h"
#endif

#ifdef COREMARK_TEST
#include "coremark_test.h"
#endif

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

#define DIGITAL_REG(a)                        (*(volatile uint32_t *)(a))

bool btc_wdt_detector = false;
void btc_wdt_irq_handler(void)
{
    TRACE(0,"btc_wdt_irq_handler");
    NVIC_ClearPendingIRQ(63);
    NVIC_DisableIRQ(63);
    btc_wdt_detector = true;
}

#define BTC_IMAGE_BASE                         (0xa0400000)

int btc_startup(void)
{
#if defined(ASIC_SIMU)
    DIGITAL_REG(0x40085030) = 0xcafe03bd;

    //  btc cpu reset mask
    DIGITAL_REG(0x400800cc) = 1<<3|1<<6;

    //  btc global reset
    DIGITAL_REG(0xd0330010) = 1<<29;
    osDelay(1);
    DIGITAL_REG(0xd033001c) = 1<<29;
    //  btc global end

    //  btc cpu reset set
    DIGITAL_REG(0xd0330010) = 1<<7;

    //  uart rx map out
    DIGITAL_REG(0x4008600c) = 0x45FF;
    DIGITAL_REG(0x40080168) = BTC_IMAGE_BASE;

    //  btc cpu reset clr
    DIGITAL_REG(0xd0330014) = 1<<7;

    NVIC_SetVector(63, (uint32_t)btc_wdt_irq_handler);
    NVIC_SetPriority(63, IRQ_PRIORITY_REALTIME);
    NVIC_ClearPendingIRQ(63);
    NVIC_EnableIRQ(63);
#else
    DIGITAL_REG(0x400000fc) = BTC_IMAGE_BASE/0x80;
    DIGITAL_REG(0xd0330010) = 1<<7;
    DIGITAL_REG(0xd0330014) = 1<<7;
#endif
    return 0;
}

#include "mcu_dsp_hifi4_app.h"
#include "test_hal_main.h"
#include "hal_ipc_notify_api.h"

uint32_t bth_alive_cnt = 0;
void bth_alive_test(void)
{
    while(1)
    {
        osDelay(1000);
        TRACE(0, "%s:%d", __func__, bth_alive_cnt++);
    }
}

void hal_ipc_notify_sys_bth(void);
void hal_ipc_notify_bth_btc(void);
void hal_iomux_set_btc_uart0(void);

int pmu_pwrkey_set_irq(enum HAL_PWRKEY_IRQ_T type);
static void hal_pwrkey_tester_irqhandler(uint16_t irq_status)
{
    enum HAL_PWRKEY_IRQ_T state;
    state = pmu_pwrkey_irq_value_to_state(irq_status);
    TRACE(2,"%s: irq_status:%04x key:%d", __func__, irq_status, state);
}

void hal_pwrkey_tester_open(void)
{
    pmu_set_irq_unified_handler(PMU_IRQ_TYPE_PWRKEY, hal_pwrkey_tester_irqhandler);
    // pmu_pwrkey_set_irq(HAL_PWRKEY_IRQ_BOTH_EDGE);
}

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

void sensor_hub_tx_done(const void* data, unsigned int len)
{

}

unsigned int sensor_hub_data_received(const void* data, unsigned int len)
{
    return len;
}

void bt_host_tx_done(const void* data, unsigned int len)
{

}

unsigned int bt_host_data_received(const void* data, unsigned int len)
{

    return len;
}

void m55_tx_done(const void* data, unsigned int len)
{

}

unsigned int m55_received(const void* data, unsigned int len)
{
    return len;
}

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

#if defined(FORCE_SIGNALINGMODE)
static void bt_error_check_timer_handler(void const *param);
osTimerDef(bt_error_check_timer, bt_error_check_timer_handler);
static osTimerId bt_error_check_timer_id = NULL;

static void bt_error_check_timer_handler(void const *param)
{
    //dump rssi
    bt_drv_rssi_dump_handler();
}
#endif

void bes_bt_signalingtest_mode(void)
{
    btdrv_hciopen();
    btdrv_sleep_config(0);
    osDelay(200);
    btdrv_enable_dut();
}

#ifdef COREMARK_TEST
#include "hal_spi.h"
#define SPI_OP_TEST_PERIOD_MS   100
#define SPI_OP_TEST_LOG_PRINT_PERIOD_MS 1000
static osTimerId spi_op_test_timer_id = NULL;

static const osTimerAttr_t TimerAttr_main_mcu_spi_op_test = {
    .name = "MAIN_MCU_SPI_OP_TEST_TIMER",
    .attr_bits = 0U,
    .cb_mem = NULL,
    .cb_size = 0U,
};

static void spi_op_test_init(void)
{
    struct HAL_SPI_CFG_T spi_cfg;

    POSSIBLY_UNUSED uint32_t val;
    uint32_t error = 0;

    TRACE(0, "------SPI master test started------");

    memset(&spi_cfg, 0, sizeof(spi_cfg));

    spi_cfg.clk_delay_half = true;
    spi_cfg.clk_polarity = false;

    spi_cfg.slave = false;

    spi_cfg.dma_rx = true;
    spi_cfg.dma_tx = true;

    spi_cfg.rx_sep_line = false;
    spi_cfg.cs = 0;

    spi_cfg.rate = 12 * 1000 * 1000;

    spi_cfg.rx_bits = 8;
    spi_cfg.tx_bits = 8;
    spi_cfg.rx_frame_bits = 0;

    TRACE(0, "  ");
    TRACE(1, "spi_cfg.clk_delay_half:%d", spi_cfg.clk_delay_half);
    TRACE(1, "spi_cfg.clk_polarity  :%d", spi_cfg.clk_polarity);
    TRACE(1, "spi_cfg.slave         :%d", spi_cfg.slave);
    TRACE(1, "spi_cfg.dma_rx        :%d", spi_cfg.dma_rx);
    TRACE(1, "spi_cfg.dma_tx        :%d", spi_cfg.dma_tx);
    TRACE(1, "spi_cfg.rx_sep_line   :%d", spi_cfg.rx_sep_line);
    TRACE(1, "spi_cfg.cs            :%d", spi_cfg.cs);
    TRACE(1, "spi_cfg.rate          :%d", spi_cfg.rate);
    TRACE(1, "spi_cfg.rx_bits       :%d", spi_cfg.rx_bits);
    TRACE(1, "spi_cfg.tx_bits       :%d", spi_cfg.tx_bits);
    TRACE(1, "spi_cfg.rx_frame_bits :%d", spi_cfg.rx_frame_bits);
    TRACE(0, "  ");

    hal_iomux_set_spi();

    error = hal_spi_open(&spi_cfg);
    ASSERT(!error, "%s:%d,spi open error:%d", __func__, __LINE__, error);
}

static int32_t spi_op_test_read_master(uint8_t *cmd, uint8_t *pbuf, uint16_t len, uint8_t enable_dma)
{
    int32_t ret = 0;
    uint8_t outBuf[len + 1];

    if (enable_dma) {
        ret = hal_spi_dma_recv(cmd, outBuf, len + 1, NULL);
    } else {
        ret = hal_spi_recv(cmd, outBuf, len + 1);
    }

    memcpy(pbuf, outBuf + 1, len); //remove head
    return ret;
}

static void spi_op_test_timer_handler(void* param)
{
    uint32_t spi_rx_data = 0;
    int32_t ret_rx;
    uint8_t buffer[5] = {0xFF};

    ret_rx = spi_op_test_read_master(&buffer[0], (uint8_t *)&spi_rx_data, sizeof(spi_rx_data), true);
    spi_rx_data = __REV(spi_rx_data);

    static uint32_t test_timer_count = 0;
    if (0 == (test_timer_count++ % (SPI_OP_TEST_LOG_PRINT_PERIOD_MS/SPI_OP_TEST_PERIOD_MS)))
    {
        TRACE(2, "spi master rx data:0x%X, ret:%d", spi_rx_data, ret_rx);
    }
}

static void application_test_handler(void)
{
    spi_op_test_init();

    // start a periodic timer to do SPI write and read test
    if (!spi_op_test_timer_id)
    {
        spi_op_test_timer_id = osTimerNew(spi_op_test_timer_handler, osTimerPeriodic, NULL, &TimerAttr_main_mcu_spi_op_test);
    }
    osTimerStart(spi_op_test_timer_id, SPI_OP_TEST_PERIOD_MS);
}

#define POSTPONED_TEST_DELAY_MS   500
static void postponed_test_op_delay_timer_handler(void const *param);
osTimerDef(postponed_test_op_delay_timer, postponed_test_op_delay_timer_handler);
static osTimerId postponed_test_op_delay_timer_id = NULL;
enum HAL_CMU_FREQ_T configured_sensorhub_freq;

static void postponed_test_op_delay_timer_handler(void const *param)
{
#ifdef SENSOR_HUB_TEST
    app_mcu_sensor_hub_coremark_wfi_power_test_req(2, configured_sensorhub_freq);
#endif
}

static void start_postponed_test_op(uint32_t freq)
{
#ifdef SENSOR_HUB_TEST
    app_sensor_hub_init();
    configured_sensorhub_freq = freq;
#endif

    if (!postponed_test_op_delay_timer_id)
    {
        postponed_test_op_delay_timer_id = osTimerCreate(osTimer(postponed_test_op_delay_timer), osTimerOnce, NULL);
    }
    osTimerStart(postponed_test_op_delay_timer_id, POSTPONED_TEST_DELAY_MS);
}
#endif

POSSIBLY_UNUSED
static int gpio_set(int gpionum, int value)
{
    int gpiopin = 0;
    struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_hw_gpio;

    if (gpionum % 10 > 7)
        return -1;

    gpiopin = gpionum / 10 * 8 + gpionum % 10;
    if (gpiopin > HAL_GPIO_PIN_NUM)
        return -1;

    cfg_hw_gpio.pin = (enum HAL_IOMUX_PIN_T)gpiopin;
    cfg_hw_gpio.function = HAL_IOMUX_FUNC_AS_GPIO;
    cfg_hw_gpio.volt = HAL_IOMUX_PIN_VOLTAGE_VIO;
    cfg_hw_gpio.pull_sel = HAL_IOMUX_PIN_NOPULL;
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&cfg_hw_gpio, 1);

    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)cfg_hw_gpio.pin, HAL_GPIO_DIR_OUT, value);
    return 0;
}

#if defined(CHIP_BEST1600) || defined(CHIP_BEST1700)
POSSIBLY_UNUSED
static int pmu_gpio_set(int gpionum, int value)
{
    int gpiopin = 0;
    struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_hw_gpio;

    if (gpionum % 10 > 7)
        return -1;

    gpiopin = HAL_GPIO_PIN_PMU_P0_0 + gpionum / 10 * 8 + gpionum % 10;
    if (gpiopin > HAL_GPIO_PIN_PMU_NUM)
        return -1;

    cfg_hw_gpio.pin = (enum HAL_IOMUX_PIN_T)gpiopin;
    cfg_hw_gpio.function = HAL_IOMUX_FUNC_AS_GPIO;
    cfg_hw_gpio.volt = HAL_IOMUX_PIN_VOLTAGE_VIO;
    cfg_hw_gpio.pull_sel = HAL_IOMUX_PIN_NOPULL;
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&cfg_hw_gpio, 1);

    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)cfg_hw_gpio.pin, HAL_GPIO_DIR_OUT, value);
    return 0;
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
    //hal_iomux_set_analog_i2c();
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
#endif

#ifdef TRACE_LVL_DEBUG
    hal_trace_set_log_level(LOG_LEVEL_DEBUG);
#endif

#if 1//defined(__BTH_AS_MAIN__) || defined(__SYS_AS_MAIN__)
    hal_norflash_show_id_state(HAL_FLASH_ID_0, true);

    hal_iomux_ispi_access_init();

    mpu_cfg();

    pmu_open();
    analog_open();
#endif
    TRACE(0,"platform_tester \n");
    //hal_pwrkey_tester_open();
//    hal_iomux_bt_3wire_tports_init();


    /* LCD or eMMC power up */
#if defined(CHIP_BEST1600) || defined(CHIP_BEST1700)
    /* BES2700BP EVB Core Board v1.2/v1.3 */
    pmu_gpio_set(21, 1);
    pmu_gpio_set(22, 1);
    pmu_gpio_set(23, 1);
#endif
#ifdef CHIP_BEST1502X
    /* BES2700IB EVB Core Board v1.2/v1.3 */
    gpio_set(92, 1);
#endif

#ifdef COREMARK_TEST
    enum HAL_CMU_FREQ_T freq = (enum HAL_CMU_FREQ_T)get_sys_freq();
    uint32_t coermark_req = get_coremark_start_info();
    if (2 !=  coermark_req)
    {
        hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, freq);
    }
    if (2 == coermark_req)
    {
        application_test_handler();
        start_postponed_test_op(coermark_req);
        hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, freq);
        while (1) {
            coremark_main();
        }
    }
    else if (1 == coermark_req) {
        while (1) {
            coremark_main();
        }
    } else if (1 == get_wfi_start_info()) {
        while (1) {
            __WFI();
        }
    }
#endif

#ifdef BT_CONTROLLER_TEST
#ifdef BTC_DEBUG_PORT_MAPOUT
    hal_iomux_set_btc_uart0();
#endif
    bt_controller_open(NULL, NULL);
    osDelay(1000);
    bt_radio_init();
    hal_ipc_notify_bth_btc();
#endif

#ifdef TEST_CAPSENSE_SPI
    test_capsense_spi();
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

#if defined(OPENAMP_ENABLE)
    rptun_init_mcu2hifi4(0);
#endif

#ifdef OPENAMP_ENABLE
#ifdef SYSLOG_RPMSG
    extern int syslog_rpmsg_server_init(void);
    syslog_rpmsg_server_init();
#endif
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

#ifndef POWER_TEST
    if (app_bth_conn_ping_timer_id == NULL) {
        app_bth_conn_ping_timer_id = osTimerCreate(osTimer(APP_PING_BTH_CONN_TIMER), osTimerOnce, NULL);
        osTimerStart(app_bth_conn_ping_timer_id, 1000);
    }
#else
    bth_alive_state_report(true);
#endif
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

#ifdef TEST_HAL_PATTERN
    test_hal_pattern();
#endif

#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_open();
    uart_cmd_init();
#endif

#ifdef AUDIOFLINGER_SUPPORT
    af_open();
#endif

#if defined(UTILS_ESHELL_EN)
#ifdef APP_RPC_ENABLE
    app_eshell_rpc_init();
    eshell_rpc_run_cmd_func_cb_register(app_eshell_rpc_send_op_cmd_func, app_eshell_rpc_send_op_result_func);
#endif
    eshell_open(HAL_UART_ID_1, true);
    TRACE_IMM(0,"IC initial success \r\n");
    eshell_putstring("IC initial success \r\n");
    TRACE_IMM(
        0, "\r\n eshell-cli start \r\n send ascii str <help\\r\\n> by log port for more info \r\n");
#ifdef OPENAMP_CONTROLLER
    extern int rpmsg_controller_init(char *str);
    rpmsg_controller_init(NULL);
#endif
#endif

#if defined(FORCE_SIGNALINGMODE)
    bes_bt_signalingtest_mode();
    //add timer
    bt_error_check_timer_id = osTimerCreate(osTimer(bt_error_check_timer),osTimerPeriodic,NULL);
    osTimerStart(bt_error_check_timer_id, 5000);
    hal_sysfreq_req(HAL_SYSFREQ_USER_BT, HAL_CMU_FREQ_26M);
#endif

#ifdef BTH_IF_COMM_RPC_EN
    //a2dp_sink_player_init();
#endif

    main_thread_tid = osThreadGetId();
    TRACE(1,"main_thread_tid=%x", (uint32_t)main_thread_tid);

#if defined(DSP_M55) || defined(DSP_TEST)
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);
#endif
    hal_sleep_start_stats(10000, 10000);

    while (1)
    {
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
        osSignalWait(0x0, 5000);
#endif
        TRACE(0, "%s:%d", __func__, bth_alive_cnt++);
#ifdef DSP_TEST
        hal_ipc_notify_interrupt_core(HAL_IPC_NOTIFY_CORE_SYS_BTH, HAL_IPC_NOTIFY_SUB_ID_0);
#endif
#ifdef BT_CONTROLLER_TEST
        hal_ipc_notify_interrupt_core(HAL_IPC_NOTIFY_CORE_BTH_BTC, HAL_IPC_NOTIFY_SUB_ID_0);
        hal_ipc_notify_interrupt_core(HAL_IPC_NOTIFY_CORE_BTH_BTC, HAL_IPC_NOTIFY_SUB_ID_1);
#endif
    }

    return 0;
}


void mem_reset(void)
{
    uint32_t ram_check;
    uint32_t ram_start = RAM_BASE;
    uint32_t ram_size = RAM_SIZE;
//    uint32_t ram_check=ram_start;
    for(uint32_t i=0;i<ram_size/4;i++)
    {
        ram_check = ram_start+i*4;
        *(uint32_t *)ram_check = i;

    }
}


//check all the ram data
void mem_check(void)
{
    uint32_t ram_check;
    uint32_t ram_start = RAM_BASE;
    uint32_t ram_size = RAM_SIZE;

    for(uint32_t i=0;i<ram_size/4;i++)
    {
        ram_check = ram_start+i*4;
        if(*(uint32_t *)ram_check != i)
        {
            while(1);
        }
    }

}
