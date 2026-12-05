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
#include "stdio.h"
#include "stdlib.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_bootmode.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_norflash.h"
#include "hal_sleep.h"
#include "hal_wdt.h"
#include "hal_trng.h"
#include "hal_uart.h"
#include "hwtimer_list.h"
#include "mpu_cfg.h"
#include "mpu.h"
#if defined(CP1_AS_SUBSYS)
#include "dsp_m55c1.h"
#include "mcu_dsp_m55c1_app.h"
#endif
#include "pmu.h"
#include "analog.h"
#include "norflash_api.h"
#include "app_utils.h"
#include "app_thread.h"
#include "watchdog/watchdog.h"
#include "audioflinger.h"
#include "aiot_generic.h"
#include "heap_api.h"
#include "random.h"
#include "list.h"
#include "app_key.h"
#include "app_battery.h"
#include "app_factory.h"

#ifdef BT_NATIVE_SUPPORT
#include "bluetooth_bt_api.h"
#include "nvrecord_dev.h"
#include "nvrecord_env.h"
#include "nvrecord_bt.h"
#ifdef IBRT
#include "app_tws_ibrt_ui_test.h"
#include "app_bt_stream.h"
#include "app_media_player.h"
#include "app_audio.h"
#include "bta_tws_ux_api.h"
#endif
#endif

#ifdef CP_SUBSYS_TEST
#include "app_cp_subsys.h"
#endif

#ifdef APP_RPC_BTH_DSP_EN
#include "app_rpc_api.h"
#include "rpc_bth_dsp.h"
#define APP_RPC_CORE_REMOTE APP_RPC_CORE_BTH_DSP
#endif

#ifdef APP_RPC_MCU_SENSOR_EN
#include "app_rpc_api.h"
#include "app_sensor_hub.h"
#define APP_RPC_CORE_REMOTE APP_RPC_CORE_MCU_SENSOR
#endif

#ifdef ARM_CMNS
#include "tz_trace_ns.h"
#endif
#if defined(UTILS_ESHELL_EN)
#include "eshell.h"
#include "app_eshell.h"
#endif
#ifdef NET_EN
#include "net_main.h"
#endif

#include "apps.h"
#include "factory_section.h"

#ifdef __ALSA_EN__
#include "alsa.h"
#endif

#ifdef BTH_IF_COMM_RPC_EN
#include "bth_if_thread_client.h"
#include "bth_bt_if_client.h"
#include "bth_ota_rx_handler.h"
#endif

#include "sensor_hub.h"
#include "bt_host.h"
#ifdef DSP_ENABLE
#include "mcu_dsp_hifi4_app.h"
#endif

#if defined(MBEDTLS_INIT_SUPPORT)
#include "mbedtls/mbedtls_init.h"
#endif

#ifdef VOWLAN_SUPPORT
#include "vowlan_main.h"
#endif

#ifdef LOAD_LINUX
#include "fw_linux_loader.h"
#endif

#ifdef NET_MUSIC_APP_SUPPORT
#include "net_music_app_main.h"
#endif

#if defined(AUDIO_OUTPUT_DC_AUTO_CALIB) || defined(AUDIO_ADC_DC_AUTO_CALIB)
#include "codec_calib.h"
#endif

#ifdef ANC_APP
#include "app_anc.h"
#endif

#ifdef AUDIO_PROCESS_ENABLE
#include "audio_process.h"
#endif

#ifdef PC_CMD_UART_ID
#include "app_cmd.h"
#endif

#ifdef I2S_PLAYBACK_USE_ADCX
#include "i2s_playback.h"
#endif

#ifdef BLE_WIFI
#include "ble_wifi.h"
#endif

#ifdef BES_OTA
#include "ota_bes.h"
#include "ota_control.h"
#include "ota_config.h"
#endif

#if defined(APP_RPC_BTH_M55_EN) || defined(APP_RPC_MCU_SENSOR_EN)
#include "app_rpc_api.h"
#endif

#ifdef APP_MCPP_CLI
extern void app_mcpp_init(void);
#endif

#ifdef APP_MCPP_SRV
extern void mcpp_srv_open(void);
#endif

#if defined(ANC_ASSIST_ENABLED)
#include "app_voice_assist.h"
#include "app_anc_assist.h"
#endif

#ifdef AUDIO_DEBUG_CMD
#include "audio_test_cmd.h"
#endif

#ifdef AUDIO_DEBUG
#include "bt_sco_chain_tuning.h"
#endif

#ifdef BT_USB_AUDIO_DUAL_MODE
#include "btusb_audio.h"
#endif

#if (defined(BTUSB_AUDIO_MODE) || defined(BT_USB_AUDIO_DUAL_MODE))
extern bool app_usbaudio_mode_on(void);
#endif

#ifdef USE_TRACE_ID
const char *unkonw_str __attribute__((section(".trc_str"))) = "unknow string";
#endif

#ifndef MULTIMEDIA_DISABLE
#if !defined(BT_RPC_EN) && !defined(BT_NATIVE_SUPPORT) && !defined(BT_CLOSE) && defined(__BTHOST_CONFIG__)
#define MULTIMEDIA_DISABLE
#endif
#endif

#if defined(DSP_M55) || defined(DSP_HIFI4)
#include "mcu_cross_core.h"
#endif

#if defined(DSP_M55C1_TEST)
#include "dsp_m55c1.h"
#endif

#ifdef DSP_HIFI4
#include "mcu_dsp_hifi4_app.h"
#endif

#ifdef SINGLE_WIRE_UART_TEST
#include "communication_svr.h"
#endif

#ifdef AOS_FS_ENABLE
#include "fs/fs.h"
#endif

#ifdef LOCAL_AUDIO_EARBUDS_SUPPORT
#include "local_music.h"
#endif

#ifdef MALINKER_SUPPORT
#include "malinker.h"
#endif

static osThreadId main_thread_tid = NULL;

#define PMU_RESERVED_REG (0x39)
#define UART_SWITCH_FLAG_BIT (15)
static bool uart0_is_i2c = false;
static void uart0_i2c_switch_timer_handler(void const *param);
osTimerDef(UART0_I2C_SWITCH_TIMER, uart0_i2c_switch_timer_handler);
static osTimerId uart0_i2c_switch_timer = NULL;

static void uart0_i2c_switch_timer_handler(void const *param)
{
    uint16_t reg16 = 0;
    pmu_read(PMU_RESERVED_REG, &reg16);
    if (uart0_is_i2c) {
        if (!(reg16 & (1 << UART_SWITCH_FLAG_BIT))) {
            hal_iomux_set_uart0();
            uart0_is_i2c = false;
            osTimerStop(uart0_i2c_switch_timer);
            osTimerDelete(uart0_i2c_switch_timer);
            uart0_i2c_switch_timer = NULL;
        }
    }
}

/*
call this funtion will swith uart0 to i2c
if use i2c tools write pmu 0x39 bit15, it'll switch i2c to uart0
*/
int hal_uart0_i2c_switch(void)
{
    uint16_t reg16 = 0;
#if (DEBUG_PORT != 1)
    return -1;
#endif
    if (!uart0_is_i2c) {
        //switch uart to i2c
        hal_iomux_set_analog_i2c();
        uart0_is_i2c = true;
        pmu_read(PMU_RESERVED_REG, &reg16);
        reg16 |= (1 << UART_SWITCH_FLAG_BIT);
        pmu_write(PMU_RESERVED_REG, reg16);
        if (!uart0_i2c_switch_timer) {
            uart0_i2c_switch_timer = osTimerCreate(osTimer(UART0_I2C_SWITCH_TIMER), osTimerPeriodic, NULL);
            if (uart0_i2c_switch_timer) {
                osTimerStart(uart0_i2c_switch_timer, 500);
            }
        }
    }
    return 0;
}

void hal_uart0_i2c_switch_init(void)
{
    uint16_t reg16 = 0;
    //should set after bt power on  or it'll down
    uart0_is_i2c = false;
    pmu_read(PMU_RESERVED_REG, &reg16);
    reg16 &= ~(1 << UART_SWITCH_FLAG_BIT);
    pmu_write(PMU_RESERVED_REG, reg16);
    uart0_i2c_switch_timer = NULL;
}

int system_shutdown(void)
{
    TR_INFO(TR_MOD(MAIN), "system_shutdown!!");
    osThreadSetPriority(main_thread_tid, osPriorityRealtime);
    osSignalSet(main_thread_tid, 0x4);

    return 0;
}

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

int platform_trace_disable(void)
{
    hal_trace_flush_buffer();
    hal_trace_close();
    return 0;
}

int platform_trace_enable(void)
{
#ifdef DEBUG
#if (DEBUG_PORT == 1)
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#endif

#if (DEBUG_PORT == 2)
    hal_iomux_set_analog_i2c();
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
#endif

#if (DEBUG_PORT == 3)
    hal_iomux_set_analog_i2c();
    hal_iomux_set_uart2();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART2);
#endif

    hal_sleep_start_stats(10000, 10000);

#ifdef ARM_CMNS
    cmns_trace_init();
#endif
#endif

    return 0;
}

int platform_driver_init(int flags)
{
    int ret = 0;

#if (defined(PSRAM_ENABLE) || defined(PSRAMUHS_ENABLE)) && defined(PSRAM_INIT_CHECK)
    hal_wdt_stop(HAL_WDT_ID_0);
#endif

#ifdef __WATCHER_DOG_RESET__
    if (flags & PLAT_INIT_FLAG_WDG_EN) {
        ret = app_wdt_open(15);
        ASSERT(ret == 0, "%s: app_wdt_open() fail! ret:%d", __func__, ret);
    }
#endif

#ifdef TRNG_BASE
    struct HAL_TRNG_CFG_T trng_cfg = {0x100, HAL_TRNG_RND_SRC_SHORTEST};
    hal_trng_open(&trng_cfg);
#endif

#if defined(ROM_UTILS_ON)
    rom_utils_init();
#endif

    main_thread_tid = osThreadGetId();

    hwtimer_init();

    hal_dma_set_delay_func((HAL_DMA_DELAY_FUNC)osDelay);
    hal_audma_open();
    hal_gpdma_open();
    norflash_api_init();
#if defined(DUMP_LOG_ENABLE)
    log_dump_init();
#endif
#if (defined(DUMP_CRASH_LOG) || defined(TOTA_CRASH_DUMP_TOOL_ENABLE))
    crash_dump_init();
#endif

#if defined(RAM_DUMP_TO_FLASH)
    ramdump_to_flash_init();
#endif

#ifdef CORE_DUMP_TO_FLASH
    coredump_to_flash_init();
#endif

    platform_trace_enable();

    ASSERT(ret == 0, "%s: app_wdt_open() fail! ret:%d", __func__, ret);

    hal_iomux_ispi_access_init();

    uint8_t flash_id[HAL_NORFLASH_DEVICE_ID_LEN];
    hal_norflash_get_id(HAL_FLASH_ID_0, flash_id, ARRAY_SIZE(flash_id));
    TR_INFO(TR_MOD(MAIN), "FLASH_ID: %02X-%02X-%02X", flash_id[0], flash_id[1], flash_id[2]);
    hal_norflash_show_calib_result(HAL_FLASH_ID_0);
    ASSERT(hal_norflash_opened(HAL_FLASH_ID_0), "Failed to init flash: %d", hal_norflash_get_open_state(HAL_FLASH_ID_0));

    // Software will load the factory data and user data from the bottom TWO sectors from the flash,
    // the FLASH_SIZE defined is the common.mk must be equal or greater than the actual chip flash size,
    // otherwise the ota will load the wrong information
    uint32_t actualFlashSize = hal_norflash_get_flash_total_size(HAL_FLASH_ID_0);
    if (FLASH_SIZE > actualFlashSize) {
        TRACE_IMM(0,"Wrong FLASH_SIZE defined in target.mk!");
        TRACE_IMM(2,"FLASH_SIZE is defined as 0x%x while the actual chip flash size is 0x%x!", FLASH_SIZE, actualFlashSize);
        TRACE_IMM(1,"Please change the FLASH_SIZE in common.mk to 0x%x to enable the OTA feature.", actualFlashSize);
        ASSERT(false, " ");
    }

    mpu_cfg();
#if !defined(__SUBSYS_ONLY__)
    pmu_open();
    analog_open();
#endif

    return ret;
}

#ifdef BTH_IF_COMM_RPC_EN
POSSIBLY_UNUSED static bth_server_state_monitor_cb bth_alive_state_report = NULL;
#endif

#if defined(APP_RPC_BTH_M55_EN) || defined(APP_RPC_MCU_SENSOR_EN)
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

static void app_bth_conn_ping_timer_handler(void const *param);
osTimerDef (APP_PING_BTH_CONN_TIMER, app_bth_conn_ping_timer_handler);
static osTimerId app_bth_conn_ping_timer_id = NULL;
#define BTH_PING_PERIOD_MS              (5000)
static void app_bth_conn_ping_timer_handler(void const *param)
{
#if defined(APP_RPC_BTH_M55_EN)
    app_rpc_ping_cmd_send_handle(APP_RPC_CORE_BTH_DSP);
#elif defined(APP_RPC_MCU_SENSOR_EN)
    app_rpc_ping_cmd_send_handle(APP_RPC_CORE_MCU_SENSOR);
#endif
    osTimerStart(app_bth_conn_ping_timer_id, BTH_PING_PERIOD_MS);
}
#endif

WEAK void aiot_platform_pre_initializing_callback(void)
{

}

WEAK void aiot_platform_initialized_callback(void)
{

}

void sensor_hub_tx_done(const void* data, unsigned int len)
{

}

unsigned int sensor_hub_data_received(const void* data, unsigned int len)
{
    return len;
}

void app_single_line_download_mode_enter(void)
{
    TRACE(1,"%s",__func__);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_SINGLE_LINE_DOWNLOAD);
    pmu_reboot();
}

#if defined(BT_RPC_EN) || defined(BT_HOST)
POSSIBLY_UNUSED static void bt_host_tx_done(const void* data, unsigned int len)
{
#ifdef APP_RPC_BTH_DSP_EN
    app_rpc_tx_handler_process(APP_RPC_CORE_BTH_DSP, data, len);
#endif

}

POSSIBLY_UNUSED static unsigned int bt_host_data_received(const void* data, unsigned int len)
{
#ifdef APP_RPC_BTH_DSP_EN
    app_rpc_rx_handler_process(APP_RPC_CORE_BTH_DSP, data, len);
#endif
    return len;
}
#endif

#ifdef NORMAL_TEST_MODE_SWITCH
extern void app_factorymode_bt_signalingtest_handler(void);
extern void app_factorymode_bt_nosignalingtest_handler(void);
#endif

#define POWERON_PRESSMAXTIME_THRESHOLD_MS  (5000)
enum APP_POWERON_CASE_T {
    APP_POWERON_CASE_NORMAL = 0,
    APP_POWERON_CASE_DITHERING,
    APP_POWERON_CASE_REBOOT,
    APP_POWERON_CASE_ALARM,
    APP_POWERON_CASE_CALIB,
    APP_POWERON_CASE_BOTHSCAN,
    APP_POWERON_CASE_CHARGING,
    APP_POWERON_CASE_FACTORY,
    APP_POWERON_CASE_TEST,
    APP_POWERON_CASE_INVALID,

    APP_POWERON_CASE_NUM
};

extern uint8_t app_poweroff_flag;
static enum APP_POWERON_CASE_T g_pwron_case = APP_POWERON_CASE_INVALID;

static bool g_pwron_finished = false;
static void app_poweron_finished(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
    g_pwron_finished = true;
    signal_send_to_main_thread(0x2);
}

void app_poweron_wait_finished(void)
{
    if (!g_pwron_finished) {
        osSignalWait(0x2, osWaitForever);
    }
}

static void app_poweron_normal(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
    g_pwron_case = APP_POWERON_CASE_NORMAL;

    signal_send_to_main_thread(0x2);
}

#if !defined(BLE_ONLY_ENABLED)
static void app_poweron_scan(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
    g_pwron_case = APP_POWERON_CASE_BOTHSCAN;

    signal_send_to_main_thread(0x2);
}
#endif

#if defined(__POWERKEY_CTRL_ONOFF_ONLY__)
void app_bt_key_shutdown(APP_KEY_STATUS *status, void *param);
const APP_KEY_HANDLE pwron_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_UP},           "power on: shutdown"     , app_bt_key_shutdown, NULL},
};
#elif defined(__ENGINEER_MODE_SUPPORT__)
const APP_KEY_HANDLE pwron_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITUP},           "power on: normal"     , app_poweron_normal, NULL},
#if !defined(BLE_ONLY_ENABLED)
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITLONGPRESS},    "power on: both scan"  , app_poweron_scan  , NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITLONGLONGPRESS},"power on: factory mode", app_poweron_factorymode  , NULL},
#endif
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITFINISHED},     "power on: finished"   , app_poweron_finished  , NULL},
};
#else
const APP_KEY_HANDLE pwron_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITUP},           "power on: normal"     , app_poweron_normal, NULL},
#if !defined(BLE_ONLY_ENABLED)
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITLONGPRESS},    "power on: both scan"  , app_poweron_scan  , NULL},
#endif
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITFINISHED},     "power on: finished"   , app_poweron_finished  , NULL},
};
#endif

#ifndef APP_TEST_MODE
POSSIBLY_UNUSED static void app_poweron_key_init(void)
{
    uint8_t i = 0;
    TRACE(1,"%s",__func__);

    for (i = 0; i < ARRAY_SIZE(pwron_key_handle_cfg); i++) {
        app_key_handle_registration(&pwron_key_handle_cfg[i]);
    }
}
#endif

extern uint32_t __coredump_section_start[];
extern uint32_t __ota_upgrade_log_start[];
extern uint32_t __log_dump_start[];
extern uint32_t __crash_dump_start[];
extern uint32_t __custom_parameter_start[];
extern uint32_t __lhdc_license_start[];
extern uint32_t __aud_start[];
extern uint32_t __userdata_start[];
extern uint32_t __factory_start[];

#if defined(H264_LATENCY_DEBUG_ENABLE)
static AON_MBX_BSS_LOC H264_TRANS_ANALYSIS_INFO_T g_h264_trans_env_info = {0};
void aiot_rpc_fill_bt_tick_by_type(uint32_t offset_bytes, uint32_t curr_index)
{
    app_ble_share_buff_data_cmd_t buff_info = {0};
    buff_info.buffHeadAddr = (uint32_t)&g_h264_trans_env_info;
    buff_info.buffTotalLen = (uint32_t)sizeof(g_h264_trans_env_info);
    buff_info.opElementFlag = true;
    buff_info.opOffsetByte = offset_bytes;
    buff_info.opTableIndex = curr_index;
    app_bth_ble_if_client_ctrl_cmd(BTH_IF_CORE_COMM_SUBCMD_SHARE_BUF_OP_CMD,
                                    (uint8_t *)&buff_info, sizeof(app_ble_share_buff_data_cmd_t));
}

void* aiot_h264_trans_env_info_addr_get(void)
{
    return &g_h264_trans_env_info;
}
#endif

static void app_aiot_usb_audio_init(void)
{
#ifdef BT_USB_AUDIO_DUAL_MODE
    btusb_init();
#endif // BT_USB_AUDIO_DUAL_MODE

}

int platform_framework_init(int flags)
{
    int ret = 0;
#if defined(IGNORE_POWER_ON_KEY_DURING_BOOT_UP)
    POSSIBLY_UNUSED bool need_check_key = false;
#else
    POSSIBLY_UNUSED bool need_check_key = true;
#endif

    aiot_platform_pre_initializing_callback();

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
    TRACE(1,"sys freq calc : %ld\n", (long)hal_sys_timer_calc_cpu_freq(5, 0));

    main_thread_tid = osThreadGetId();

    random_open();

    syspool_init();

#ifdef EVR_TRACING
    hal_evr_init(0);
#endif

#if defined(_AUTO_TEST_)
    at_Init();
#endif

#ifndef RAM_NV_RECORD
    TRACE(0,"please check all sections sizes and heads is correct ........");
    TRACE(2,"__coredump_section_start: %p length: 0x%x", __coredump_section_start, CORE_DUMP_SECTION_SIZE);
    TRACE(2,"__ota_upgrade_log_start: %p length: 0x%x", __ota_upgrade_log_start, OTA_UPGRADE_SECTION_SIZE);
    TRACE(2,"__log_dump_start: %p length: 0x%x", __log_dump_start, LOG_DUMP_SECTION_SIZE);
    TRACE(2,"__crash_dump_start: %p length: 0x%x", __crash_dump_start, CRASH_DUMP_SECTION_SIZE);
    TRACE(2,"__custom_parameter_start: %p length: 0x%x", __custom_parameter_start, CUSTOM_PARAMETER_SECTION_SIZE);
    TRACE(2,"__lhdc_license_start: %p length: 0x%x", __lhdc_license_start, LHDC_LICENSE_SECTION_SIZE);
    TRACE(2,"__userdata_start: %p length: 0x%x", __userdata_start, USERDATA_SECTION_SIZE*2);
    TRACE(2,"__aud_start: %p length: 0x%x", __aud_start, AUD_SECTION_SIZE);
    TRACE(2,"__factory_start: %p length: 0x%x", __factory_start, FACTORY_SECTION_SIZE);
#endif
    TRACE(0,"platform_framework_init\n");

#ifdef FLASH_UNIQUE_ID
    uint8_t flash_unique_id[HAL_NORFLASH_UNIQUE_ID_LEN] = {0};

    hal_norflash_get_unique_id(HAL_FLASH_ID_0, flash_unique_id, ARRAY_SIZE(flash_unique_id));
    TRACE(0,"GET_FLASH_UNIQUE_ID:");
    DUMP8("%02X ", flash_unique_id, ARRAY_SIZE(flash_unique_id));
#endif

    factory_section_init();
    factory_section_open();

#ifdef BT_NATIVE_SUPPORT
    nv_record_init();
#endif

#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
    /* DAC DC and Dig gain calibration
     * This subroutine will try to load DC and gain calibration
     * parameters from user data section located at NV record;
     * If failed to loading parameters, It will open AF and start
     * to calibration DC and gain;
     * After accomplished new calibrtion parameters, it will try
     * to save these data into user data section at NV record if
     * CODEC_DAC_DC_NV_DATA defined;
     */
    codec_dac_dc_auto_load(true, false, false);
#endif

#ifdef AUDIO_ADC_DC_AUTO_CALIB
    codec_adc_dc_auto_load(true, false, false);
#endif

#ifdef BT_NATIVE_SUPPORT
    list_init();
    ret = app_os_init();
    if (ret) {
        TRACE(0, "%s ret=%d", __func__, ret);
        return ret;
    }

    if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_REBOOT_FROM_CRASH) {
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT_FROM_CRASH);
        TRACE(0,"Crash happened!!!");
    #ifdef VOICE_DATAPATH
        gsound_dump_set_flag(true);
    #endif
    }

    if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_REBOOT){
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
        // pwron_case = APP_POWERON_CASE_REBOOT;
        need_check_key = false;
        TRACE(0,"Initiative REBOOT happens!!!");
    }

#if defined(__FACTORY_MODE_SUPPORT__) && !defined(SLIM_BTC_ONLY)
    if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_FACTORY){
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_FACTORY);
        app_factorymode_init(hal_sw_bootmode_get());

    }else if(hal_sw_bootmode_get() & HAL_SW_BOOTMODE_CALIB){
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_CALIB);
        app_factorymode_calib_only();
    }
#endif

    ret = app_battery_open();
    TRACE(1,"BATTERY %d", ret);
    ret = 0;
    if (app_key_open(need_check_key)) {
#if  !defined(BT_SOURCE_SIMU) && !defined(PLD_SIMU_MASTER) && !defined(PLD_SIMU_SLAVE)
        TRACE(0,"PWR KEY DITHER!");
        ret = -1;
        return ret;
#endif
    }

    hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT);
    app_poweron_key_init();
#endif

#if defined(DSP_M55)
    app_cross_core_first_init(APP_CROSS_CORE_M55);
#endif

#if defined (CP1_AS_SUBSYS)
    app_cross_core_first_init(APP_CROSS_CORE_M55C1);
#endif

#if defined(DSP_HIFI4)
    app_cross_core_first_init(APP_CROSS_CORE_HIFI4);
#endif

#if defined(OPENAMP_ENABLE) && defined(USE_BES_RPCHAN)
    bes_rpchan_init();
#if defined(SYSLOG_RPMSG)
    bes_rpchan_register_callback_all(BES_RPCHAN_CB_LV0,
                                     BES_RPCHAN_START_MASK,
                                     syslog_rpmsg_server_init);
#endif
#if defined(UTILS_ESHELL_EN) && defined(ESHELL_REMOTE_SERVER)
    bes_rpchan_register_callback_all(BES_RPCHAN_CB_LV1,
                                     BES_RPCHAN_START_MASK,
                                     eshell_remote_init);
#endif
#ifdef BT_HOST
    bes_rpchan_start(HAL_RMT_IPC_CORE_BTH_C0);
#endif
#if defined(CP_AS_SUBSYS)
    bes_rpchan_start(HAL_RMT_IPC_CORE_CORE1);
#endif
#endif

    /* load eshell module */
#if defined(UTILS_ESHELL_EN)
    if (flags & PLAT_INIT_FLAG_ESHELL_EN) {
#if defined(APP_RPC_BTH_M55_EN)
        app_eshell_rpc_init();
        eshell_rpc_run_cmd_func_cb_register(app_eshell_rpc_send_op_cmd_func, app_eshell_rpc_send_op_result_func);
        eshell_open(HAL_UART_ID_1, false);
#else
        eshell_open(HAL_UART_ID_1, true);
#endif
    }
#endif

#if defined(LOAD_LINUX)
    fw_linux_main();
#endif

    /* load NET module */
#ifdef NET_EN
    if (flags & PLAT_INIT_FLAG_NET_EN) {
        net_system_init();
    }
#endif
#if defined(MBEDTLS_INIT_SUPPORT)
    mbedtls_init();
#endif

    /* load multimedia module */
#ifndef MULTIMEDIA_DISABLE
    af_open();
#ifdef __ALSA_EN__
    alsa_init();
#endif
#endif

#ifdef I2S_PLAYBACK_USE_ADCX
    i2s_playback_init();
#endif

#ifdef CP_SUBSYS_TEST
    cp_subsys_init();
#endif

#ifdef BTH_IF_COMM_RPC_EN
    app_bth_if_client_init(&bth_alive_state_report);
    app_bth_bt_if_client_init();
    app_bth_a2dp_if_client_init();
    app_bth_hfp_cli_if_client_init();
    app_bth_a2dp_sink_if_client_init();
    app_bth_ble_if_client_init();
    app_bth_gatt_if_client_init();
    app_bth_ota_thread_init();
#endif

#if defined(BT_HOST) && !(defined(OPENAMP_ENABLE) && defined(USE_BES_RPCHAN))
    bt_host_open(bt_host_data_received, bt_host_tx_done);
#ifdef SINGLE_WIRE_UART_PMU
    pmu_uart_enable();
#endif
#endif

#if defined(APP_RPC_BTH_M55_EN) || defined(APP_RPC_MCU_SENSOR_EN)
    app_rpc_ping_handle_cb_regist(sys_ping_bth_timeout_handle, sys_ping_bth_rsp_handle);
#endif

#ifdef BLE_WIFI
    ble_wifi_init();
#endif

#ifdef SENSOR_HUB
    extern void app_sensor_hub_init(void);
    app_sensor_hub_init();
#endif

#ifdef AOS_FS_ENABLE
#if defined(MTP_ENABLE) && defined(USB_MTP_TEST)
    extern void usb_mtp_test(void);
    usb_mtp_test();
#endif
#endif

    /* bt rpc module */
#ifdef BT_RPC_EN

#if defined(APP_RPC_ENABLE) && defined(APP_RPC_BTH_DSP_EN)
    app_rpc_ctx_init(APP_RPC_CORE_BTH_DSP);
    //app_rpc_core_open(APP_RPC_CORE_BTH_DSP);
#endif
#elif defined(BT_NATIVE_SUPPORT)
    if (flags & PLAT_INIT_FLAG_BT_EN) {
        extern void app_aiot_bt_init(void);
        app_aiot_bt_init();
#if defined(BTUSB_AUDIO_MODE)
        app_usbaudio_entry();
#endif // BTUSB_AUDIO_MODE
    }
#else

#if !defined(BT_CLOSE) && defined(__BTHOST_CONFIG__)
    app_init();
#elif defined(CHIP_BEST1502X)
    extern void btdrv_start_bt(void);
    extern void app_sensor_hub_init(void);
    btdrv_start_bt();
#ifdef SENSOR_HUB
    app_sensor_hub_init();
#endif
#endif
#endif // BT_RPC_EN

#if defined(DSP_M55C1_TEST)
    dsp_m55c1_open(NULL, NULL);
#endif

#ifdef APP_MCPP_CLI
    app_mcpp_init();
#endif

#ifdef APP_MCPP_SRV
    mcpp_srv_open();
#endif

#ifdef SPEECH_TUNING
    speech_tuning_init();
#endif

#ifdef AUDIO_DEBUG_CMD
    audio_test_cmd_init();
#endif

#ifdef AUDIO_HEARING_COMPSATN
    hearing_det_cmd_init();
#endif

#if defined(ANC_ASSIST_ENABLED)
    app_anc_assist_init();
    voice_assist_user_init();
#endif

#ifdef ANC_APP
    app_anc_init();
#endif

    /* app bootstrap */
#ifdef APP_BOOTSTRAP_EN
    INIT_APP_CALL(feature);
#endif

#if defined(APP_RPC_BTH_M55_EN) || defined(APP_RPC_MCU_SENSOR_EN)
    if (app_bth_conn_ping_timer_id == NULL) {
        app_bth_conn_ping_timer_id = osTimerCreate(osTimer(APP_PING_BTH_CONN_TIMER), osTimerOnce, NULL);
        //osTimerStart(app_bth_conn_ping_timer_id, 1000);
    }
#endif

#if defined(OPENAMP_ENABLE) && !defined(RPMSG_MBOX)
    void amp_dsp2mcu_init(void);
    amp_dsp2mcu_init();
#endif

#ifdef __A7_DSP_ENABLE__
    if (flags & PLAT_INIT_FLAG_A7_EN) {
        app_os_init();
        extern void a7_dsp_boot(void);
        a7_dsp_boot();
    }
#endif

#ifdef USB_DISK_TEST
    extern void app_usb_host_disk_test(void);
    app_usb_host_disk_test();
#endif

#ifdef VOWLAN_SUPPORT
    vowlan_app_init();
#endif

#ifdef NORMAL_TEST_MODE_SWITCH
    if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE)
    {
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_MASK);
        app_factorymode_bt_nosignalingtest_handler();
    }
    else if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_TEST_SIGNALINGMODE)
    {
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_MASK);
        app_factorymode_bt_signalingtest_handler();
    }
#endif

    /* release freq request after init */
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);

    aiot_platform_initialized_callback();

#ifdef DSP_ENABLE
    app_dsp_hifi4_init(APP_DSP_HIFI4_USER_AIOT);
#endif

#ifdef AUDIO_PROCESS_ENABLE
    audio_process_init();
#endif

#ifdef PC_CMD_UART_ID
    app_cmd_open();
#endif

#ifdef NET_MUSIC_APP_SUPPORT
    net_music_app_main_entry();
#endif

// TODO: freddie->unify all of the OTA modules
#if defined(BES_OTA)
    bes_ota_init_handler();
#endif

#ifdef SINGLE_WIRE_UART_TEST
    communication_init();
#endif

#ifdef LOCAL_AUDIO_EARBUDS_SUPPORT
    local_music_init();
#endif

    app_aiot_usb_audio_init();

#ifdef MALINKER_SUPPORT
    malinker_platform_init();
#endif

    return ret;
}

#ifdef IBRT
int aiot_platform_deinit(int deinit_case)
{
    int nRet = 0;
    TRACE(2,"%s case:%d",__func__, deinit_case);

#if defined(SENSOR_HUB) && !defined(__NuttX__) && !defined(SPEECH_ALGO_DSP_SENS)
    app_sensor_hub_deinit();
#endif

#ifdef DSP_M55
    app_cross_core_deinit(APP_CROSS_CORE_M55);
#endif

#ifdef PC_CMD_UART_ID
    app_cmd_close();
#endif

#if (defined(BTUSB_AUDIO_MODE) || defined(BT_USB_AUDIO_DUAL_MODE))
    if(app_usbaudio_mode_on()) {
        return 0;
    }
#endif
    if (!deinit_case) {
#ifdef MEDIA_PLAYER_SUPPORT
        app_prompt_flush_pending_prompts();
#endif

#if defined(ANC_APP)
        app_anc_deinit();
#endif

#if defined(ANC_ASSIST_ENABLED)
        app_anc_assist_deinit();
#endif
        app_poweroff_flag = 1;
#if defined(APP_LINEIN_A2DP_SOURCE)
        app_audio_sendrequest(APP_A2DP_SOURCE_LINEIN_AUDIO, (uint8_t)APP_BT_SETTING_CLOSE,0);
#endif
#if defined(APP_I2S_A2DP_SOURCE)
        app_audio_sendrequest(APP_A2DP_SOURCE_I2S_AUDIO, (uint8_t)APP_BT_SETTING_CLOSE,0);
#endif
#if defined(APP_USB_A2DP_SOURCE)
        app_audio_sendrequest(APP_A2DP_SOURCE_USB_AUDIO, (uint8_t)APP_BT_SETTING_CLOSE,0);
#endif

        app_status_indication_filter_set(APP_STATUS_INDICATION_BOTHSCAN);

#ifndef BTH_SUBSYS_ONLY
        app_audio_sendrequest(APP_BT_STREAM_INVALID, (uint8_t)APP_BT_SETTING_CLOSEALL, 0);
#endif

#if defined(QUICK_POWER_OFF_ENABLED)
        bta_tws_remove_all_bt_devices();
        osDelay(200);
#else
        osDelay(500);
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
        bta_tws_remove_all_bt_devices();
        osDelay(500);
#endif
        app_status_indication_set(APP_STATUS_INDICATION_POWEROFF);
#ifdef MEDIA_PLAYER_SUPPORT
        media_PlayAudio_standalone_locally(AUD_ID_POWER_OFF, 0);
#endif
        osDelay(1000);
#endif
#ifndef BTH_SUBSYS_ONLY
        af_close();
#endif
#if defined(__THIRDPARTY) && defined(__AI_VOICE__)
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1, THIRDPARTY_DEINIT, AI_SPEC_INIT);
#endif
#ifndef RAM_NV_RECORD
#if FPGA==0
        nv_record_flash_flush();
        norflash_api_flush_all(true);
#if defined(DUMP_LOG_ENABLE)
        log_dump_flush_all();
#endif
#endif
#endif
    }

    return nRet;
}
#endif

#ifndef USE_OS_MAIN
int WEAK main(void)
{
    int ret = 0;
    uint8_t sys_case = 0;

    platform_driver_init(PLAT_INIT_FLAG_ALL_EN);
    ret = platform_framework_init(PLAT_INIT_FLAG_ALL_EN);

    if (!ret) {
        while (1) {
            osEvent evt;
#ifndef __POWERKEY_CTRL_ONOFF_ONLY__
            osSignalClear (main_thread_tid, 0x0f);
#endif
            //wait any signal
            evt = osSignalWait(0x0, osWaitForever);

            //get role from signal value
            if (evt.status == osEventSignal) {
                if (evt.value.signals & 0x04) {
                    sys_case = 1;
                    break;
                } else if (evt.value.signals & 0x08) {
                    sys_case = 2;
                    break;
                }
            } else {
                sys_case = 1;
                break;
            }
        }
    }

    system_shutdown_wdt_config(10);

#ifdef IBRT
    aiot_platform_deinit(ret);
#endif

    TR_INFO(TR_MOD(MAIN), "byebye~~~ %d\n", sys_case);
    if ((sys_case == 1) || (sys_case == 0)) {
        TR_INFO(TR_MOD(MAIN), "shutdown\n");
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
        pmu_shutdown();
    } else if (sys_case == 2) {
        TR_INFO(TR_MOD(MAIN), "reset\n");
        pmu_reboot();
    }

    return 0;
}
#endif
