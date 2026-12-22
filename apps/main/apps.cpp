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
#include "stdio.h"
#include "cmsis_os.h"
#include "list.h"
#include "string.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_bootmode.h"
#include "hal_sleep.h"
#include "hal_uart.h"
#include "pmu.h"
#include "audioflinger.h"
#include "apps.h"
#include "app_thread.h"
#include "app_key.h"
#include "bluetooth_bt_api.h"
#include "app_pwl.h"
#include "app_audio.h"
#if !defined(NO_OVERLAY)
#include "app_overlay.h"
#endif
#include "app_battery.h"
#include "app_trace_rx.h"
#include "app_utils.h"
#include "app_status_ind.h"
#include "bt_drv_interface.h"
#include "norflash_api.h"
#include "nvrecord_appmode.h"
#include "nvrecord_bt.h"
#include "nvrecord_dev.h"
#include "nvrecord_env.h"
#include "crash_dump_section.h"
#include "log_section.h"
#include "factory_section.h"
#include "app_bt_audio.h"
#include "app_bt.h"
#include "bt_app_api.h"
#include "hci_transport_if.h"
#ifdef BLE_USB_AUDIO_IS_DONGLE_ROLE
#include "bt_drv_reg_op.h"
#endif
#if defined(DSP_M55C1) || defined(CP1_AS_SUBSYS) || defined(DSP_M55) || defined(CP2_AS_SUBSYS) || defined(DSP_HIFI4)
#include "mcu_cross_core.h"
#endif

#ifdef BT_SVC_FW_PRODUCT_DONGLE
#include "app_dongle.h"
#endif

#ifdef CFG_APP_OTAC
#include "ota_app.h"
#elif defined(USB_HID_DIRECT_HEADSET_OTA_ENABLE)
#include "app_usb_earbud_ota.h"
#endif

#ifdef APP_UART_BRIDGE_MODULE
#include "app_uart_bridge.h"
#endif

#ifdef CAPSENSOR_ENABLE
#include "app_capsensor.h"
#ifdef CAPSENSOR_SPP_SERVER
#include "capsensor_debug_server.h"
#endif
#endif

#ifdef PRESSURE_ENABLE
#include "app_pressure.h"
#endif

#ifdef __IAG_BLE_INCLUDE__
#include "bluetooth_ble_api.h"
#endif

#if defined(BISTO_ENABLED) || defined(__AI_VOICE__)
#include "app_ai_if.h"
#include "app_ai_tws.h"
#include "app_ai_manager_api.h"
#endif
#include "audio_process.h"

#if defined(BT_WATCH_MASTER) || defined(BT_WATCH_SLAVE)
#include "app_bt_watch.h"
#endif

#ifdef PC_CMD_UART_ID
#include "app_cmd.h"
#endif

#ifdef __FACTORY_MODE_SUPPORT__
#include "app_factory.h"
#include "app_factory_bt.h"
#endif

#ifdef __INTERCONNECTION__
#include "app_interconnection.h"
#include "app_interconnection_logic_protocol.h"
#include "bluetooth_ble_api.h"
#include "app_interconnection_ble.h"
#endif

#ifdef __INTERACTION__
#include "app_interaction.h"
#endif

#if defined(BISTO_ENABLED) || defined(VOICE_DATAPATH)
#include "gsound_custom_reset.h"
#include "nvrecord_gsound.h"
#include "gsound_custom_actions.h"
#include "gsound_custom_ota.h"
#endif

#ifdef PROMPT_IN_FLASH
#include "nvrecord_prompt.h"
#endif

#ifdef OTA_ENABLE
#include "ota_basic.h"
#endif

#ifdef BES_OTA
#include "ota_bes.h"
#include "ota_control.h"
#include "ota_config.h"
#endif

#ifdef BT_USB_AUDIO_DUAL_MODE
#include "btusb_audio.h"
#endif

#ifdef TILE_DATAPATH
#include "tile_target_ble.h"
#endif

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#include "app_ibrt_voice_report.h"
#include "app_tws_ibrt_ui_test.h"
#include "app_ibrt_tws_ext_cmd.h"
#include "bts_core_if.h"
#include "bts_tws_api.h"
#include "app_earbuds.h"
#ifdef IBRT_SEARCH_UI
#include "app_ibrt_search_pair_ui.h"
#endif
#include "bta_tws_ux_api.h"
#endif

#ifdef BT_SERVICE_ENABLE
#include "bt_service.h"
#endif

#if BLE_AUDIO_ENABLED
#include "ble_audio_earphone_info.h"
#include "ble_audio_core_api.h"
#endif

#ifdef GFPS_ENABLED
#include "gfps.h"
#endif

#ifdef ANC_APP
#include "app_anc.h"
#endif

#ifdef __THIRDPARTY
#include "app_thirdparty.h"
#endif

#ifdef AI_OTA
#include "nvrecord_ota.h"
#include "ota_common.h"
#endif

#include "watchdog/watchdog.h"
#ifdef VOICE_DETECTOR_EN
#include "app_voice_detector.h"
#endif

#ifdef APP_SOUND_ENABLE
#include "SoundApi.h"
#endif

#ifdef SENSOR_HUB
#include "mcu_sensor_hub_app.h"
#endif

#ifdef DSP_M55
#include "mcu_dsp_m55_app.h"
#endif

#if defined(DSP_M55C1_TEST)
#include "dsp_m55c1.h"
#include "mcu_dsp_m55c1_app.h"
#endif

#ifdef DSP_HIFI4
#include "mcu_dsp_hifi4_app.h"
#endif

#if defined(BTH_BOOT_AP)
#include "fw_linux_loader.h"
#endif

#if defined(APP_RPC_ENABLE) || defined(APP_RPC_MCU_SENSOR_EN)
#include "app_rpc_api.h"
#endif

#if defined(UTILS_ESHELL_EN)
#include "eshell.h"
#include "app_eshell.h"
#endif

#if defined(ANC_ASSIST_ENABLED)
#include "app_voice_assist.h"
#include "app_anc_assist.h"
#endif

#if defined(AUDIO_OUTPUT_DC_AUTO_CALIB) || defined(AUDIO_ADC_DC_AUTO_CALIB)
#include "codec_calib.h"
#endif

#ifdef DMA_AUDIO_APP
#include "dma_audio_svr.h"
#endif

#if defined(__HCI_BRIDGE_LOCAL_MODE__) || defined(__HCI_BRIDGE_REMOTE_MODE__)
#include "app_hci_bridge.h"
#endif

#ifdef SPOT_ENABLED
#include "hwtimer_list.h"
#include "nvrecord_fp_account_key.h"
#include "pmu.h"
#endif

#ifdef FINDMY_ENABLED
#include "findmy_internal.h"
#endif

#ifdef I2S_PLAYBACK_USE_ADCX
#include "i2s_playback.h"
#endif

#ifdef DMA_POLLING
#include "dma_polling_algo.h"
#endif

#ifdef SPEECH_TUNING
extern "C" int speech_tuning_init(void);
#endif

#ifdef ANC_CFG_FROM_BIN
extern "C" void cfg_bin_init(void);
#endif

#ifdef AUDIO_DEBUG_CMD
extern "C" int32_t audio_test_cmd_init(void);
#endif

#ifdef SPP_TRACE
#include "spp_trace.h"
#endif

#ifdef AUDIO_HEARING_COMPSATN
extern "C" int32_t hearing_det_cmd_init(void);
#endif

#if (defined(BTUSB_AUDIO_MODE) || defined(BT_USB_AUDIO_DUAL_MODE))
extern "C" bool app_usbaudio_mode_on(void);
#endif

#ifdef MCX_ENABLE
#include "mcx.h"
#endif

#ifdef APP_MCPP_CLI
#include "app_mcpp.h"
#endif

#ifdef APP_MCPP_SRV
extern "C" void mcpp_srv_open(void);
#endif

#ifdef APP_UART_MODULE
#include "app_uart_dma_thread.h"
#endif

#ifdef MSD_MODE
#include "sdmmc_msd.h"
#endif

#ifdef MTEST_BUILTIN
#include "mem_scan.h"
#endif

#ifdef BLE_WALKIE_TALKIE
#include "walkie_talkie_test.h"
#include "app_walkie_talkie.h"
#endif

#ifdef BTH_IF_COMM_RPC_EN
#include "bth_if_thread_server.h"
#include "bth_bt_if_server.h"
#endif

#ifdef __CONNECTIVITY_LOG_REPORT__
#include "app_ibrt_link_monitor.h"
#endif

#include "audio_manager.h"
#include "audio_player_adapter.h"

#ifdef WIRELESS_MIC
#include "app_wireless_mic.h"
#endif

#if defined(AUDIO_ADAPTIVE_VOLUME)
#include "app_voice_assist_adaptive_volume.h"
#endif

#define APP_BATTERY_LEVEL_LOWPOWERTHRESHOLD (1)
#define POWERON_PRESSMAXTIME_THRESHOLD_MS  (5000)

#ifdef FPGA
uint32_t __ota_upgrade_log_start[100];
#endif

#ifdef APP_SAMPLES
#include "app_tests.h"
#endif

#ifdef BT_COEX_SUPPORT
#include "bt_coex_manager.h"
#endif /* BT_COEX_SUPPORT */

#ifdef BT_SVC_FW_PRODUCT_HEADSET
#include "app_headset.h"
#endif

#ifdef BT_SVC_FW_PRODUCT_SPEAKER
#include "app_speaker.h"
#endif

#ifdef APP_UVC_DEMO
#include "app_usbhost_uvc.h"
#endif

#ifdef RM_CTRL_ENABLE
#include "rm_ctrl.h"
#endif

#ifndef BES_BTH_HCI_MODE
#define BES_BTH_HCI_MODE  HCITL_INTERSYS0_TYPE
#endif

#ifdef BES_OTA
extern "C" void bes_ota_init(void);
#endif

#define APP_SIGNAL_POWERON        2
#define APP_SIGNAL_BT_HOST_READY  3

#ifdef FIRMWARE_REV
#define SYS_STORE_FW_VER(x) \
    if(fw_rev_##x) { \
        *fw_rev_##x = fw.softwareRevByte##x; \
    }

typedef struct
{
    uint8_t softwareRevByte0;
    uint8_t softwareRevByte1;
    uint8_t softwareRevByte2;
    uint8_t softwareRevByte3;
} FIRMWARE_REV_INFO_T;

static const FIRMWARE_REV_INFO_T fwRevInfoInFlash = {0, 0, 1, 0};

extern "C" void system_get_info(uint8_t *fw_rev_0, uint8_t *fw_rev_1,
    uint8_t *fw_rev_2, uint8_t *fw_rev_3)
{
    FIRMWARE_REV_INFO_T fw = fwRevInfoInFlash;

    SYS_STORE_FW_VER(0);
    SYS_STORE_FW_VER(1);
    SYS_STORE_FW_VER(2);
    SYS_STORE_FW_VER(3);
}
#endif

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

#ifdef RB_CODEC
extern int rb_ctl_init();
extern bool rb_ctl_is_init_done(void);
extern void app_rbplay_audio_reset_pause_status(void);
#endif

uint8_t  app_poweroff_flag = 0;
static enum APP_POWERON_CASE_T g_pwron_case = APP_POWERON_CASE_INVALID;

#ifndef APP_TEST_MODE
static uint8_t app_status_indication_init(void)
{
    struct APP_PWL_CFG_T cfg;
    memset(&cfg, 0, sizeof(struct APP_PWL_CFG_T));
    app_pwl_open();
    app_pwl_setup(APP_PWL_ID_0, &cfg);
    app_pwl_setup(APP_PWL_ID_1, &cfg);
    return 0;
}
#endif

#if defined(APP_10_SECOND_TIMER_EN)
typedef void (*APP_10_SECOND_TIMER_CB_T)(void);

void app_pair_timerout(void);
void app_poweroff_timerout(void);
void CloseEarphone(void);

typedef struct
{
    uint8_t timer_id;
    uint8_t timer_en;
    uint8_t timer_count;
    uint8_t timer_period;
    APP_10_SECOND_TIMER_CB_T cb;
}APP_10_SECOND_TIMER_STRUCT;

#define INIT_APP_TIMER(_id, _en, _count, _period, _cb) \
    { \
        .timer_id = _id, \
        .timer_en = _en, \
        .timer_count = _count, \
        .timer_period = _period, \
        .cb = _cb, \
    }

APP_10_SECOND_TIMER_STRUCT app_10_second_array[] =
{
    INIT_APP_TIMER(APP_PAIR_TIMER_ID, 0, 0, 6, bes_bt_me_transfer_pairing_to_connectable),
    INIT_APP_TIMER(APP_POWEROFF_TIMER_ID, 0, 0, 90, CloseEarphone),
#ifdef GFPS_ENABLED
    INIT_APP_TIMER(APP_FASTPAIR_LASTING_TIMER_ID, 0, 0, APP_FAST_PAIRING_TIMEOUT_IN_SECOND/10,
        app_exit_fastpairing_mode),
#endif
};

void app_stop_10_second_timer(uint8_t timer_id)
{
    APP_10_SECOND_TIMER_STRUCT *timer = &app_10_second_array[timer_id];

    timer->timer_en = 0;
    timer->timer_count = 0;
}

void app_start_10_second_timer(uint8_t timer_id)
{
    APP_10_SECOND_TIMER_STRUCT *timer = &app_10_second_array[timer_id];

    timer->timer_en = 1;
    timer->timer_count = 0;
}

void app_set_10_second_timer(uint8_t timer_id, uint8_t enable, uint8_t period)
{
    APP_10_SECOND_TIMER_STRUCT *timer = &app_10_second_array[timer_id];

    timer->timer_en = enable;
    timer->timer_count = period;
}

void app_10_second_timer_check(void)
{
    APP_10_SECOND_TIMER_STRUCT *timer = app_10_second_array;
    unsigned int i;

    for(i = 0; i < ARRAY_SIZE(app_10_second_array); i++) {
        if (timer->timer_en) {
            timer->timer_count++;
            if (timer->timer_count >= timer->timer_period) {
                timer->timer_en = 0;
                if (timer->cb)
                    timer->cb();
            }
        }
        timer++;
    }
}

void app_enter_fastpairing_mode(void)
{
#ifdef GFPS_ENABLED
    gfps_enter_fastpairing_mode();
    app_start_10_second_timer(APP_FASTPAIR_LASTING_TIMER_ID);
#endif
}

void app_exit_fastpairing_mode(void)
{
#ifdef GFPS_ENABLED
    if (gfps_is_in_fastpairing_mode())
    {
        TRACE(0,"[FP]exit fast pair mode");
        app_stop_10_second_timer(APP_FASTPAIR_LASTING_TIMER_ID);
        gfps_exit_fastpairing_mode();
    }
#endif
}

void app_fast_pairing_timeout_timehandler(void)
{
    app_exit_fastpairing_mode();
}

void CloseEarphone(void)
{
#ifdef SLIM_BTC_ONLY

#else

#ifdef ANC_APP
    if(app_anc_work_status()) {
        app_set_10_second_timer(APP_POWEROFF_TIMER_ID, 1, 30);
        return;
    }
#endif /* ANC_APP */

#ifndef BLE_ONLY_ENABLED
    int activeCons = 0;
    int activeSourceCons = 0;

    activeCons = bes_bt_me_count_link(BT_COUNT_MOBILE_TWS_LINK);
    activeSourceCons = bes_bt_me_count_link(BT_COUNT_SOURCE_LINK);

    if(activeCons == 0 && activeSourceCons == 0) {
        TRACE(0,"!!!CloseEarphone\n");
        app_shutdown();
    }
#endif /* BLE_ONLY_ENABLED */

#endif
}

#endif /* #if defined(APP_10_SECOND_TIMER_EN) && defined(__BTIF_AUTOPOWEROFF__) */

static int app_bth_event_callback(const bt_bdaddr_t *bd_addr, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    switch (event)
    {
        case BT_EVENT_ACL_OPENED:
        case BT_EVENT_ACL_CLOSED:
        {
#if defined(__BTIF_AUTOPOWEROFF__)  && !defined(FPGA)
            uint8_t active_cons = 0;
            active_cons = bes_bt_get_active_cons();
            if (active_cons == 0)
            {
                app_start_10_second_timer(APP_POWEROFF_TIMER_ID);
            }
            else
            {
                app_stop_10_second_timer(APP_POWEROFF_TIMER_ID);
            }
#endif
        } break;
        case BT_EVENT_ACCESS_CHANGE:
        {
            if(param.bt.access_change->access_mode == BT_ACCESS_GENERAL_ACCESSIBLE)
            {
                app_status_indication_set(APP_STATUS_INDICATION_BOTHSCAN);
            }
            else
            {
                app_status_indication_set(APP_STATUS_INDICATION_PAGESCAN);
            }
        } break;
        default:
            break;
    }

    return 0;
}

extern "C" int signal_send_to_main_thread(uint32_t signals);
static volatile uint8_t stack_ready_flag = 0;
static void app_notify_stack_ready(void)
{
    TRACE(2,"app_notify_stack_ready!");

    signal_send_to_main_thread(APP_SIGNAL_BT_HOST_READY);
    stack_ready_flag = 1;
#ifdef BT_USB_AUDIO_DUAL_MODE
    btusb_stack_ready_notify();
#endif
}

bool app_is_stack_ready(void)
{
    bool ret = false;

    if (stack_ready_flag)
    {
        ret = true;
    }

    return ret;
}

#ifdef SPP_DEBUG_TOOL
#ifdef SPP_EQ_TUNING
#include "hal_cmd.h"
#endif
uint8_t *app_spp_debug_cmd_process(uint8_t *cmd, uint16_t len, uint16_t *out_len, uint16_t *ret)
{
    *ret = 0;
    if (0) {
#ifdef SPP_EQ_TUNING
    } else if (hal_cmd_debug_check(cmd, len)) {
        return hal_cmd_debug_process(cmd, len, out_len);
#endif
#ifdef APP_TRACE_RX_ENABLE
    } else if (app_trace_rx_check_head(cmd, len)) {
        TRACE(2, "[%s] Find trace rx cmd: %s", __func__, cmd);
        app_trace_rx_process(cmd, len);
        return NULL;
#endif
    } else {
        *ret = 1;
        TRACE(1, "[%s] Invalid cmd:", __func__);
        DUMP8("%02x ", cmd, len);
    }

    return NULL;
}
#endif

#ifdef MEDIA_PLAYER_SUPPORT

void app_status_set_num(const char* p)
{
    media_Set_IncomingNumber(p);
}

int app_voice_stop(APP_STATUS_INDICATION_T status, uint8_t device_id)
{
    AUD_ID_ENUM id = MAX_RECORD_NUM;

    TRACE(2,"%s %d", __func__, status);

    if (status == APP_STATUS_INDICATION_FIND_MY_BUDS)
        id = AUDIO_ID_FIND_MY_BUDS;

    if (id != MAX_RECORD_NUM)
        trigger_media_stop(id, device_id);

    return 0;
}
#endif

static void app_poweron_normal(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
    g_pwron_case = APP_POWERON_CASE_NORMAL;

    signal_send_to_main_thread(APP_SIGNAL_POWERON);
}

#if !defined(BLE_ONLY_ENABLED)
static void app_poweron_scan(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
    g_pwron_case = APP_POWERON_CASE_BOTHSCAN;

    signal_send_to_main_thread(APP_SIGNAL_POWERON);
}
#endif

#ifdef __ENGINEER_MODE_SUPPORT__
#if !defined(BLE_ONLY_ENABLED)
static void app_poweron_factorymode(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
    app_factorymode_enter();
}
#endif
#endif

void app_enter_signalingtest_mode(void)
{
    TRACE(0, "APP: enter signaling test");
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE|HAL_SW_BOOTMODE_TEST_SIGNALINGMODE);
    app_reset();
}

void app_enter_non_signalingtest_mode(void)
{
    TRACE(0, "APP: enter non-signaling test");
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE|HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE);
    app_reset();
}

static bool g_pwron_finished = false;
static void app_poweron_finished(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
    g_pwron_finished = true;
    signal_send_to_main_thread(APP_SIGNAL_POWERON);
}

void app_poweron_wait_finished(void)
{
    if (!g_pwron_finished){
        osSignalWait(APP_SIGNAL_POWERON, osWaitForever);
    }
}

#if  defined(__POWERKEY_CTRL_ONOFF_ONLY__)
void app_bt_key_shutdown(APP_KEY_STATUS *status, void *param);
const  APP_KEY_HANDLE  pwron_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_UP},           "power on: shutdown"     , app_bt_key_shutdown, NULL},
};
#elif defined(__ENGINEER_MODE_SUPPORT__)
const  APP_KEY_HANDLE  pwron_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITUP},           "power on: normal"     , app_poweron_normal, NULL},
#if !defined(BLE_ONLY_ENABLED)
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITLONGPRESS},    "power on: both scan"  , app_poweron_scan  , NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITLONGLONGPRESS},"power on: factory mode", app_poweron_factorymode  , NULL},
#endif
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITFINISHED},     "power on: finished"   , app_poweron_finished  , NULL},
};
#else
const  APP_KEY_HANDLE  pwron_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITUP},           "power on: normal"     , app_poweron_normal, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITLONGPRESS},    "power on: both scan"  , app_poweron_scan  , NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_INITFINISHED},     "power on: finished"   , app_poweron_finished  , NULL},
};
#endif

#ifndef APP_TEST_MODE
static void app_poweron_key_init(void)
{
    uint8_t i = 0;
    TRACE(1,"%s",__func__);

    for (i = 0; i< ARRAY_SIZE(pwron_key_handle_cfg); i++){
        app_key_handle_registration(&pwron_key_handle_cfg[i]);
    }
}

static uint8_t app_poweron_wait_case(void)
{
    uint32_t stime = 0, etime = 0;

#ifdef __POWERKEY_CTRL_ONOFF_ONLY__
    g_pwron_case = APP_POWERON_CASE_NORMAL;
#else
    TRACE(1,"poweron_wait_case enter:%d", g_pwron_case);
    if (g_pwron_case == APP_POWERON_CASE_INVALID){
        stime = hal_sys_timer_get();
        osSignalWait(APP_SIGNAL_POWERON, POWERON_PRESSMAXTIME_THRESHOLD_MS);
        etime = hal_sys_timer_get();
    }
    TRACE(2,"powon raw case:%d time:%d", g_pwron_case, TICKS_TO_MS(etime - stime));
#endif
    return g_pwron_case;

}
#endif

#ifdef SPOT_ENABLED
static HWTIMER_ID spot_auto_poweroff_timer_id = NULL;
#define SPOT_AUTO_POWER_ON_TIME              30

static void spot_auto_poweroff_handler(const void * param)
{
    TRACE(1,"%s", __func__);
    app_shutdown();
}

void ble_gfps_spot_auto_power_off_init(void)
{
    TRACE(1,"%s,", __func__);
    if (spot_auto_poweroff_timer_id == NULL)
    {
        spot_auto_poweroff_timer_id = hwtimer_alloc((HWTIMER_CALLBACK_T)spot_auto_poweroff_handler, NULL);
    }
    hwtimer_start(spot_auto_poweroff_timer_id, MS_TO_TICKS(SPOT_AUTO_POWER_ON_TIME*1000));
}
#endif

static void POSSIBLY_UNUSED app_wait_stack_ready(void)
{
    uint32_t stime, etime;
    stime = hal_sys_timer_get();
    osSignalWait(APP_SIGNAL_BT_HOST_READY, osWaitForever);
    etime = hal_sys_timer_get();
    TRACE(1,"app_wait_stack_ready: wait:%d ms", TICKS_TO_MS(etime - stime));
    TRACE(0,"stack init done");

    bt_add_event_callback(app_bth_event_callback, BT_EVENT_MASK_LINK_GROUP);

#ifdef SPOT_ENABLED
    if(pmu_boot_cause_get() == PMU_BOOT_CAUSE_RTC)
    {
        ble_gfps_spot_auto_power_off_init();
    }
#endif
}

extern "C" int system_shutdown(void);
extern "C" int system_reset(void);

int app_shutdown(void)
{
    system_shutdown();
#ifdef SPOT_ENABLED
    gfps_mailbox_put(0xFF, GFPS_ENENT_SET_POWEROFF_ALARM, NULL, 0);
#endif
    return 0;
}

int app_reset(void)
{
    TRACE(0, "Retention bit when reset happens is 0x%x", hal_sw_bootmode_get());
    system_reset();
    return 0;
}

static void app_postponed_reset_timer_handler(void const *param);
osTimerDef(APP_POSTPONED_RESET_TIMER, app_postponed_reset_timer_handler);
static osTimerId app_postponed_reset_timer = NULL;
#define APP_RESET_PONTPONED_TIME_IN_MS  2000
static void app_postponed_reset_timer_handler(void const *param)
{
    app_reset();
}

void app_start_postponed_reset(void)
{
    if (NULL == app_postponed_reset_timer)
    {
        app_postponed_reset_timer = osTimerCreate(osTimer(APP_POSTPONED_RESET_TIMER), osTimerOnce, NULL);
    }

#ifndef FLASH_REMAP
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_ENTER_HIDE_BOOT);
#endif
    osTimerStart(app_postponed_reset_timer, APP_RESET_PONTPONED_TIME_IN_MS);
}
#ifdef PROMPT_IN_FLASH
void app_start_ota_language_reset(void)
{
    if (NULL == app_postponed_reset_timer)
    {
        app_postponed_reset_timer = osTimerCreate(osTimer(APP_POSTPONED_RESET_TIMER), osTimerOnce, NULL);
    }

    hal_sw_bootmode_set(HAL_SW_BOOTMODE_ENTER_HIDE_BOOT);

    osTimerStart(app_postponed_reset_timer, APP_RESET_PONTPONED_TIME_IN_MS);
}
#endif
void app_bt_key_shutdown(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
#ifdef __POWERKEY_CTRL_ONOFF_ONLY__
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
    app_reset();
#else
    app_shutdown();
#endif
}

void app_bt_key_enter_testmode(APP_KEY_STATUS *status, void *param)
{
    TRACE(1,"%s\n",__FUNCTION__);

    if(app_status_indication_get() == APP_STATUS_INDICATION_BOTHSCAN){
#ifdef __FACTORY_MODE_SUPPORT__
        app_factorymode_bt_signalingtest(status, param);
#endif
    }
}

void app_bt_key_enter_nosignal_mode(APP_KEY_STATUS *status, void *param)
{
    TRACE(1,"%s\n",__FUNCTION__);
    if(app_status_indication_get() == APP_STATUS_INDICATION_BOTHSCAN){
#ifdef __FACTORY_MODE_SUPPORT__
        app_factorymode_bt_nosignalingtest(status, param);
#endif
    }
}

#define PRESS_KEY_TO_ENTER_OTA_INTERVEL    (15000)          // press key 15s enter to ota
#define PRESS_KEY_TO_ENTER_OTA_REPEAT_CNT    ((PRESS_KEY_TO_ENTER_OTA_INTERVEL - 2000) / 500)
void app_otaMode_enter(APP_KEY_STATUS *status, void *param)
{
    TRACE(1,"%s",__func__);

    hal_norflash_disable_protection(HAL_FLASH_ID_0);

    hal_sw_bootmode_set(HAL_SW_BOOTMODE_ENTER_HIDE_BOOT);
#ifdef __KMATE106__
    app_status_indication_set(APP_STATUS_INDICATION_OTA);
    audio_player_play_prompt(AUD_ID_BT_WARNING, 0);
    osDelay(1200);
#endif
    pmu_reboot();
}

extern "C" void sys_otaMode_enter()
{
    app_otaMode_enter(NULL,NULL);
}

void app_single_line_download_mode_enter(void)
{
    TRACE(1,"%s",__func__);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_SINGLE_LINE_DOWNLOAD);
    pmu_reboot();
}

#ifdef __USB_COMM__
void app_usb_cdc_comm_key_handler(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d", __func__, status->code, status->event);
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_CDC_COMM);
    pmu_usb_config(PMU_USB_CONFIG_TYPE_DEVICE);
    hal_cmu_reset_set(HAL_CMU_MOD_GLOBAL);
}
#endif

void app_dfu_key_handler(APP_KEY_STATUS *status, void *param)
{
    TRACE(1,"%s ",__func__);
    hal_sw_bootmode_clear(0xffffffff);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_FORCE_USB_DLD | HAL_SW_BOOTMODE_SKIP_FLASH_BOOT);
    pmu_usb_config(PMU_USB_CONFIG_TYPE_DEVICE);
    hal_cmu_reset_set(HAL_CMU_MOD_GLOBAL);
}

void app_ota_key_handler(APP_KEY_STATUS *status, void *param)
{
    static uint32_t time = hal_sys_timer_get();
    static uint16_t cnt = 0;

    TRACE(3,"%s %d,%d",__func__, status->code, status->event);

    if (TICKS_TO_MS(hal_sys_timer_get() - time) > 600) // 600 = (repeat key intervel)500 + (margin)100
        cnt = 0;
    else
        cnt++;

    if (cnt == PRESS_KEY_TO_ENTER_OTA_REPEAT_CNT) {
        app_otaMode_enter(NULL, NULL);
    }

    time = hal_sys_timer_get();
}
extern "C" void app_bt_key(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);
#define DEBUG_CODE_USE 0
    switch(status->event)
    {
        case APP_KEY_EVENT_CLICK:
            TRACE(0,"first blood!");
#if DEBUG_CODE_USE
            if (status->code == APP_KEY_CODE_PWR)
            {
#ifdef __INTERCONNECTION__
                // add favorite music
                // app_interconnection_handle_favorite_music_through_ccmp(1);

                // ask for ota update
                ota_update_request();
                return;
#else
                static int m = 0;
                if (m == 0) {
                    m = 1;
                    hal_iomux_set_analog_i2c();
                }
                else {
                    m = 0;
                    hal_iomux_set_uart0();
                }
#endif
            }
#endif
            break;
        case APP_KEY_EVENT_DOUBLECLICK:
            TRACE(0,"double kill");
#if DEBUG_CODE_USE
            if (status->code == APP_KEY_CODE_PWR)
            {
#ifdef __INTERCONNECTION__
                // play favorite music
                app_interconnection_handle_favorite_music_through_ccmp(2);
#else
                app_otaMode_enter(NULL, NULL);
#endif
                return;
            }
#endif
            break;
        case APP_KEY_EVENT_TRIPLECLICK:
            TRACE(0,"triple kill");
            if (status->code == APP_KEY_CODE_PWR)
            {
                if(bes_bt_me_count_link(BT_COUNT_MOBILE_LINK) < BT_DEVICE_NUM){
                    bes_bt_me_write_access_mode(BTIF_BT_DEFAULT_ACCESS_MODE_PAIR,1);
#ifdef __INTERCONNECTION__
                    app_interceonnection_start_discoverable_adv(INTERCONNECTION_BLE_FAST_ADVERTISING_INTERVAL,
                                                                APP_INTERCONNECTION_FAST_ADV_TIMEOUT_IN_MS);
                    return;
#endif
#ifdef GFPS_ENABLED
                    app_enter_fastpairing_mode();
#endif
#ifdef MEDIA_PLAYER_SUPPORT
                    audio_player_play_prompt(AUD_ID_BT_PAIR_ENABLE, 0);
#endif
                }
                return;
            }
            break;
        case APP_KEY_EVENT_ULTRACLICK:
            TRACE(0,"ultra kill");
            break;
        case APP_KEY_EVENT_RAMPAGECLICK:
            TRACE(0,"rampage kill!you are crazy!");
            break;

        case APP_KEY_EVENT_UP:
            break;
    }
#ifdef __FACTORY_MODE_SUPPORT__
    if (app_status_indication_get() == APP_STATUS_INDICATION_BOTHSCAN && (status->event == APP_KEY_EVENT_DOUBLECLICK)){
        app_factorymode_languageswitch_proc();
    }else
#endif
    {
        bes_bt_me_send_bt_key(status);
    }
}

#ifdef RB_CODEC
extern bool app_rbcodec_check_hfp_active(void );
void app_switch_player_key(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);

    if(!rb_ctl_is_init_done()) {
        TRACE(0,"rb ctl not init done");
        return ;
    }

    if( app_rbcodec_check_hfp_active() ) {
        app_bt_key(status,param);
        return;
    }

    app_rbplay_audio_reset_pause_status();

    if(app_rbplay_mode_switch()) {
        audio_player_play_prompt(AUD_ID_POWER_ON, 0);
        app_rbcodec_ctr_play_onoff(true);
    } else {
        app_rbcodec_ctr_play_onoff(false);
        audio_player_play_prompt(AUD_ID_POWER_OFF, 0);
    }
    return ;

}
#endif

#if defined(BT_USB_AUDIO_DUAL_MODE_TEST) && defined(BT_USB_AUDIO_DUAL_MODE)
extern "C" void test_btusb_switch(void);
void app_btusb_audio_dual_mode_test(APP_KEY_STATUS *status, void *param)
{
    TRACE(0,"test_btusb_switch");
    test_btusb_switch();
}
#endif

extern void switch_dualmic_status(void);

void app_switch_dualmic_key(APP_KEY_STATUS *status, void *param)
{
    switch_dualmic_status();
}

#if defined(ANC_APP)
void app_anc_key(APP_KEY_STATUS *status, void *param)
{
    app_anc_loop_switch();
}
#endif

#ifdef POWERKEY_I2C_SWITCH
extern void app_factorymode_i2c_switch(APP_KEY_STATUS *status, void *param);
#endif

#ifdef __POWERKEY_CTRL_ONOFF_ONLY__
#if defined(__APP_KEY_FN_STYLE_A__)
const APP_KEY_HANDLE  app_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_UP},"bt function key",app_bt_key_shutdown, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGPRESS},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_UP},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_DOUBLECLICK},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_UP},"bt volume up key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_LONGPRESS},"bt play backward key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN3,APP_KEY_EVENT_UP},"bt volume down key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN3,APP_KEY_EVENT_LONGPRESS},"bt play forward key",app_bt_key, NULL},
#ifdef SUPPORT_SIRI
    {{APP_KEY_CODE_NONE ,APP_KEY_EVENT_NONE},"none function key",app_bt_key, NULL},
#endif

};
#else //#elif defined(__APP_KEY_FN_STYLE_B__)
const APP_KEY_HANDLE  app_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_UP},"bt function key",app_bt_key_shutdown, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGPRESS},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_UP},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_DOUBLECLICK},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_REPEAT},"bt volume up key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_UP},"bt play backward key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN3,APP_KEY_EVENT_REPEAT},"bt volume down key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN3,APP_KEY_EVENT_UP},"bt play forward key",app_bt_key, NULL},
#ifdef SUPPORT_SIRI
    {{APP_KEY_CODE_NONE ,APP_KEY_EVENT_NONE},"none function key",app_bt_key, NULL},
#endif

};
#endif
#else
#if defined(__APP_KEY_FN_STYLE_A__)
//--
const APP_KEY_HANDLE  app_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGLONGPRESS},"bt function key",app_bt_key_shutdown, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGPRESS},"bt function key",app_bt_key, NULL},
#if defined(BT_USB_AUDIO_DUAL_MODE_TEST) && defined(BT_USB_AUDIO_DUAL_MODE)
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"bt function key",app_bt_key, NULL},
#ifdef RB_CODEC
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"bt function key",app_switch_player_key, NULL},
#else
    //{{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"btusb mode switch key.",app_btusb_audio_dual_mode_test, NULL},
#endif
#endif
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_DOUBLECLICK},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_TRIPLECLICK},"bt function key",app_bt_key, NULL},
#if RAMPAGECLICK_TEST_MODE
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_ULTRACLICK},"bt function key",app_bt_key_enter_nosignal_mode, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_RAMPAGECLICK},"bt function key",app_bt_key_enter_testmode, NULL},
#endif
#ifdef POWERKEY_I2C_SWITCH
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_RAMPAGECLICK},"bt i2c key",app_factorymode_i2c_switch, NULL},
#endif
    //{{APP_KEY_CODE_FN1,APP_KEY_EVENT_UP},"bt volume up key",app_bt_key, NULL},
    //{{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGPRESS},"bt play backward key",app_bt_key, NULL},
#if defined(BT_SOURCE)
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_DOUBLECLICK},"bt mode src snk key",app_bt_key, NULL},
#endif
    //{{APP_KEY_CODE_FN2,APP_KEY_EVENT_UP},"bt volume down key",app_bt_key, NULL},
    //{{APP_KEY_CODE_FN2,APP_KEY_EVENT_LONGPRESS},"bt play forward key",app_bt_key, NULL},
    //{{APP_KEY_CODE_FN15,APP_KEY_EVENT_UP},"bt volume down key",app_bt_key, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"bt function key",app_bt_key, NULL},

#ifdef SUPPORT_SIRI
    {{APP_KEY_CODE_NONE ,APP_KEY_EVENT_NONE},"none function key",app_bt_key, NULL},
#endif
#if defined( __BT_ANC_KEY__)&&defined(ANC_APP)
	{{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"bt anc key",app_anc_key, NULL},
#endif
#ifdef __AI_VOICE__
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_FIRST_DOWN}, "google assistant key", app_ai_manager_key_event_handle, NULL},
#if defined(IS_GSOUND_BUTTION_HANDLER_WORKAROUND_ENABLED) || defined(PUSH_AND_HOLD_ENABLED) || defined(__TENCENT_VOICE__)
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_UP}, "google assistant key", app_ai_manager_key_event_handle, NULL},
#endif
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_UP_AFTER_LONGPRESS}, "google assistant key", app_ai_manager_key_event_handle, NULL},
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_LONGPRESS}, "google assistant key", app_ai_manager_key_event_handle, NULL},
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_CLICK}, "google assistant key", app_ai_manager_key_event_handle, NULL},
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_DOUBLECLICK}, "google assistant key", app_ai_manager_key_event_handle, NULL},
#endif
#ifdef IS_MULTI_AI_ENABLED
    {{APP_KEY_CODE_FN13, APP_KEY_EVENT_CLICK}, "gva on-off key", app_voice_gva_onoff_key, NULL},
    {{APP_KEY_CODE_FN14, APP_KEY_EVENT_CLICK}, "ama on-off key", app_voice_ama_onoff_key, NULL},
#endif
#if defined(BT_USB_AUDIO_DUAL_MODE_TEST) && defined(BT_USB_AUDIO_DUAL_MODE)
    {{APP_KEY_CODE_FN15, APP_KEY_EVENT_CLICK}, "btusb mode switch key.", app_btusb_audio_dual_mode_test, NULL},
#endif
};
#else //#elif defined(__APP_KEY_FN_STYLE_B__)
const APP_KEY_HANDLE  app_key_handle_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGLONGPRESS},"bt function key",app_bt_key_shutdown, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGPRESS},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_DOUBLECLICK},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_TRIPLECLICK},"bt function key",app_bt_key, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_ULTRACLICK},"bt function key",app_bt_key_enter_nosignal_mode, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_RAMPAGECLICK},"bt function key",app_bt_key_enter_testmode, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_REPEAT},"bt volume up key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_UP},"bt play backward key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_REPEAT},"bt volume down key",app_bt_key, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_UP},"bt play forward key",app_bt_key, NULL},
#ifdef SUPPORT_SIRI
    {{APP_KEY_CODE_NONE ,APP_KEY_EVENT_NONE},"none function key",app_bt_key, NULL},
#endif

#ifdef __AI_VOICE__
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_FIRST_DOWN}, "google assistant key", app_ai_manager_key_event_handle, NULL},
#if defined(IS_GSOUND_BUTTION_HANDLER_WORKAROUND_ENABLED) || defined(PUSH_AND_HOLD_ENABLED)
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_UP}, "google assistant key", app_ai_manager_key_event_handle, NULL},
#endif
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_UP_AFTER_LONGPRESS}, "google assistant key", app_ai_manager_key_event_handle, NULL},
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_LONGPRESS}, "google assistant key", app_ai_manager_key_event_handle, NULL},
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_CLICK}, "google assistant key", app_ai_manager_key_event_handle, NULL},
    {{APP_KEY_CODE_GOOGLE, APP_KEY_EVENT_DOUBLECLICK}, "google assistant key", app_ai_manager_key_event_handle, NULL},
#endif
};
#endif
#endif

void app_key_init(void)
{
#if defined(IBRT) && defined(IBRT_UI) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
    app_tws_ibrt_raw_ui_test_key_init();
#else
    uint8_t i = 0;
    TRACE(1,"%s",__func__);

    app_key_handle_clear();
    for (i = 0; i < ARRAY_SIZE(app_key_handle_cfg); i++) {
        app_key_handle_registration(&app_key_handle_cfg[i]);
    }
#endif
}
void app_key_init_on_charging(void)
{
#ifdef APP_KEY_ENABLE
    uint8_t i = 0;
    static const APP_KEY_HANDLE  key_cfg[] = {
        {{APP_KEY_CODE_PWR,APP_KEY_EVENT_REPEAT},"ota function key",app_ota_key_handler, NULL},
        {{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"bt function key",app_dfu_key_handler, NULL},
#ifdef __USB_COMM__
        {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGPRESS},"usb cdc key",app_usb_cdc_comm_key_handler, NULL},
#endif
    };

    TRACE(1,"%s",__func__);
    for (i = 0; i < ARRAY_SIZE(key_cfg); i++) {
        app_key_handle_registration(&key_cfg[i]);
    }
#endif
}

bool app_is_power_off_in_progress(void)
{
    return app_poweroff_flag?TRUE:FALSE;
}

int app_deinit(int deinit_case)
{
    int nRet = 0;
    TRACE(2,"%s case:%d",__func__, deinit_case);
#ifdef FINDMY_ENABLED
    findmy_power_off();
#endif

#if defined(ANC_ASSIST_ENABLED)
    app_anc_assist_deinit();
#endif
#if defined(ANC_APP)
    app_anc_deinit();
#endif

#if defined(APP_MCPP_CLI)
    app_mcpp_deinit();
#endif

#if defined(SENSOR_HUB) && !defined(__NuttX__) && !defined(SPEECH_ALGO_DSP_SENS)
    app_sensor_hub_deinit();
#endif

#ifdef DSP_M55
    app_cross_core_force_deinit(APP_CROSS_CORE_M55);
#endif

#ifdef PC_CMD_UART_ID
    app_cmd_close();
#endif
#if (defined(BTUSB_AUDIO_MODE) || defined(BT_USB_AUDIO_DUAL_MODE))
    if(app_usbaudio_mode_on())
    {
        return 0;
    }
#endif
    if (!deinit_case){
        if (!app_factorymode_get())
        {
#if defined(BT_SVC_FW_PRODUCT_EARBUDS) && defined(FREEMAN_ENABLED_STERO)
            bta_tws_box_event_entry(BTA_TWS_CLOSE);
#elif defined(BT_SVC_FW_PRODUCT_HEADSET)
            app_bta_box_event_entry(APP_HEADSET_CLOSE);
#elif defined(BT_SVC_FW_PRODUCT_SPEAKER)
            app_bta_box_event_entry(APP_SPEAKER_CLOSE);
#endif
        }


#ifdef MEDIA_PLAYER_SUPPORT
        app_prompt_flush_pending_prompts();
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
        bes_bt_me_acl_disc_all_bt_links(true);
        osDelay(200);
#else
        osDelay(500);
        bes_bt_me_acl_disc_all_bt_links(true);
        osDelay(500);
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

#ifdef APP_TEST_MODE
extern void app_test_init(void);
#ifdef CURRENT_TEST
int app_init(void)
{
    int nRet = 0;
    //uint8_t pwron_case = APP_POWERON_CASE_INVALID;
    TRACE(1,"%s",__func__);
    app_poweroff_flag = 0;

#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_open();
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_52M);
    list_init();
#ifndef BTH_SUBSYS_ONLY
    af_open();
#endif
    app_os_init();
    app_pwl_open();
    btdrv_start_bt();
    bt_host_init(app_notify_stack_ready);
    app_wait_stack_ready();
    bt_drv_config_after_hci_reset();
    bes_bt_sleep_init();
    osDelay(500);
    bes_bt_me_write_access_mode(BTIF_BT_DEFAULT_ACCESS_MODE_PAIR,1);

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);
    return nRet;
}
#else
int app_init(void)
{
    int nRet = 0;
    //uint8_t pwron_case = APP_POWERON_CASE_INVALID;
    TRACE(1,"%s",__func__);
    app_poweroff_flag = 0;

#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_open();
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_52M);
    list_init();
#ifndef BTH_SUBSYS_ONLY
    af_open();
#endif
    app_os_init();
    app_pwl_open();
    app_audio_open();
    app_audio_manager_open();
    app_overlay_open();
    if (app_key_open(true))
    {
        nRet = -1;
        goto exit;
    }

    app_test_init();
exit:
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);
    return nRet;
}
#endif
#else /* !defined(APP_TEST_MODE) */

int app_bt_connect2tester_init(void)
{
    btif_device_record_t rec;
    bt_bdaddr_t tester_addr;
    uint8_t i;
    bool find_tester = false;
    struct nvrecord_env_t *nvrecord_env;
    btdevice_profile *btdevice_plf_p;
    nv_record_env_get(&nvrecord_env);

    if (nvrecord_env->factory_tester_status.status != NVRAM_ENV_FACTORY_TESTER_STATUS_DEFAULT)
        return 0;

    if (!nvrec_dev_get_dongleaddr(&tester_addr)){
        nv_record_open(section_usrdata_ddbrecord);
        for (i = 0; nv_record_enum_dev_records(i, &rec) == BT_STS_SUCCESS; i++) {
            if (!memcmp(rec.bdAddr.address, tester_addr.address, BTIF_BD_ADDR_SIZE)){
                find_tester = true;
            }
        }
        if(i==0 && !find_tester){
            memset(&rec, 0, sizeof(btif_device_record_t));
            memcpy(rec.bdAddr.address, tester_addr.address, BTIF_BD_ADDR_SIZE);
            nv_record_add(section_usrdata_ddbrecord, &rec);
            btdevice_plf_p = (btdevice_profile *)bes_bt_me_profile_active_store_ptr_get(rec.bdAddr.address);
            nv_record_btdevicerecord_set_hfp_profile_active_state(btdevice_plf_p, true);
            nv_record_btdevicerecord_set_a2dp_profile_active_state(btdevice_plf_p, true);
        }
        if (find_tester && i>2){
            nv_record_ddbrec_delete(&tester_addr);
            nvrecord_env->factory_tester_status.status = NVRAM_ENV_FACTORY_TESTER_STATUS_TEST_PASS;
            nv_record_env_set(nvrecord_env);
        }
    }

    return 0;
}

int app_nvrecord_rebuild(void)
{
    struct nvrecord_env_t *nvrecord_env;
    nv_record_env_get(&nvrecord_env);

    nv_record_sector_clear();
    nv_record_env_init();
    nv_record_update_factory_tester_status(NVRAM_ENV_FACTORY_TESTER_STATUS_TEST_PASS);
    nv_record_env_set(nvrecord_env);
    nv_record_flash_flush();

    return 0;
}

#if (defined(BTUSB_AUDIO_MODE) || defined(BT_USB_AUDIO_DUAL_MODE))
#include "app_audio.h"
#include "usb_audio_frm_defs.h"
#include "usb_audio_app.h"

static bool app_usbaudio_mode = false;

extern "C" void btusbaudio_entry(void);
void app_usbaudio_entry(void)
{
    btusbaudio_entry();
    app_usbaudio_mode = true ;
}

bool app_usbaudio_mode_on(void)
{
    return app_usbaudio_mode;
}

void app_usb_key(APP_KEY_STATUS *status, void *param)
{
    TRACE(3,"%s %d,%d",__func__, status->code, status->event);

}

const APP_KEY_HANDLE  app_usb_handle_cfg[] = {
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_UP},"USB HID FN1 UP key",app_usb_key, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_UP},"USB HID FN2 UP key",app_usb_key, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_UP},"USB HID PWR UP key",app_usb_key, NULL},
};

void app_usb_key_init(void)
{
    uint8_t i = 0;
    TRACE(1,"%s",__func__);
    for (i = 0; i < ARRAY_SIZE(app_usb_handle_cfg); i++) {
        app_key_handle_registration(&app_usb_handle_cfg[i]);
    }
}
#endif /* (defined(BTUSB_AUDIO_MODE) || defined(BT_USB_AUDIO_DUAL_MODE)) */

#ifdef OS_THREAD_TIMING_STATISTICS_ENABLE
#ifdef DEBUG
static uint8_t isSwitchToUart = false;
#endif
extern "C" void rtx_show_all_threads_usage(void);
static void cpu_usage_timer_handler(void const *param);
osTimerDef(cpu_usage_timer, cpu_usage_timer_handler);
static osTimerId cpu_usage_timer_id = NULL;
static void cpu_usage_timer_handler(void const *param)
{
#ifdef DEBUG
    if (isSwitchToUart)
    {
        hal_cmu_jtag_clock_disable();
#if (DEBUG_PORT == 1)
        hal_iomux_set_uart0();
#elif (DEBUG_PORT == 2)
        hal_iomux_set_uart1();
#endif
        isSwitchToUart = false;
    }
#endif
    rtx_show_all_threads_usage();
}
#endif

int btdrv_tportopen(void);

WEAK void app_ibrt_handler_before_starting_ibrt_functionality(void)
{

}

#ifdef USE_TRACE_ID
#include "hal_trace_id.h"

static uint32_t set_tws_tag_id(char *buf)
{
    uint32_t id = hal_trace_get_tag(buf);
    unsigned char lr_id = TAG_VAL_TWS_TWS_N;
    bt_ui_role_t tws_role = bts_core_get_ui_role();
    if (tws_role == BT_IBRT_SLAVE)
        lr_id = TAG_VAL_TWS_TWS_L;
    else if (tws_role == BT_IBRT_MASTER)
        lr_id = TAG_VAL_TWS_TWS_R;
    id = SET_BITFIELD(id, TAG_VAL_TWS_LR, lr_id);

    unsigned char role_id = TAG_VAL_ROLE_UNKNOWN;

    if (bts_core_is_freeman_mode())
        role_id = TAG_VAL_ROLE_FREEMAN;
    else if (tws_role == BT_IBRT_MASTER)
        role_id = TAG_VAL_ROLE_MASTER;
    else if (tws_role == BT_IBRT_SLAVE)
        role_id = TAG_VAL_ROLE_SLAVE;
    id = SET_BITFIELD(id, TAG_VAL_TWS_ROLE, role_id);
    hal_trace_set_tag(buf, id);
    return id;
}
#endif
/**
 * Initializes the BTH HCI mode.
 * This function sets the HCI type in the Bluetooth host configuration.
 * BES_BTH_HCI_MODE can be defined in the project configuration file.
 * BES BT host use HCITL_INTERSYS0_TYPE by default.
 */
void app_bth_hci_if_mode_init(void)
{
    uint8_t mode = BES_BTH_HCI_MODE;

    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    if (bt_host_cfg != NULL)
    {
        bt_host_cfg->hci_type = mode;
    }
}

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
int app_ibrt_middleware_fill_debug_info(char* buf, unsigned int buf_len)
{
#ifdef USE_TRACE_ID
    return (int)set_tws_tag_id(buf);
#endif
    if (bts_tws_if_is_local_left_side())
    {
        buf[0] = 'L';
    }
    else if (bts_tws_if_is_local_right_side())
    {
        buf[0] = 'R';
    }
    else
    {
        buf[0] = 'U';
    }

    buf[1] = '-';

    if (bts_core_is_freeman_mode())
    {
        buf[2] = 'F';
    }
    else if (bts_tws_if_is_tws_link_connected())
    {
        bt_ui_role_t currentUIRole = bts_core_get_ui_role();
        if (BT_IBRT_MASTER == currentUIRole)
        {
            buf[2] = 'M';
        }
        else if (BT_IBRT_SLAVE == currentUIRole)
        {
            buf[2] = 'S';
        }
        else
        {
            buf[2] = 'U';
        }
    }
    else
    {
        buf[2] = 'U';
    }

    buf[3] = '/';

    return 4;
}
#endif

void app_ibrt_init(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    if (bt_host_cfg->bt_sink_enable)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        ibrt_config_t config = {0};
        app_tws_ibrt_init();
//todo: adapte in ibrt_ui_v2
#ifdef IBRT_SEARCH_UI
        app_ibrt_search_ui_config_load(&config);
        app_tws_ibrt_start(&config,true);
        app_ibrt_search_ui_init(false, BTA_TWS_OPEN);
#else
        app_ibrt_ui_v2_test_config_load(&config);
        app_tws_ibrt_start(&config,false);
#endif

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
        hal_trace_global_tag_register(app_ibrt_middleware_fill_debug_info);
        app_ibrt_tws_ext_cmd_init();
        app_ibrt_conn_init();
#endif

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
        app_bta_init();
#endif
        app_ibrt_handler_before_starting_ibrt_functionality();

        __attribute__((unused)) bool isAllowFollowingHandler = true;

        isAllowFollowingHandler = app_bta_bootmode_handler();

        if (isAllowFollowingHandler)
        {
#ifndef FREEMAN_ENABLED_STERO
#ifdef POWER_ON_OPEN_BOX_ENABLED
            bta_tws_box_event_entry(BTA_TWS_OPEN);
#endif

#ifdef POWER_ON_ENTER_TWS_PAIRING_ENABLED
    #if BLE_AUDIO_ENABLED
            if (ble_audio_is_ux_mobile())
            {

            }
            else
    #endif
            {
    #if defined(IBRT_UI)
                bta_tws_box_event_entry(BTA_TWS_OPEN);
                bta_tws_enable_pairing_mode(true);
    #endif
            }
#elif defined(POWER_ON_ENTER_FREEMAN_PAIRING_ENABLED)
            bta_tws_enable_freeman_mode(true);
#elif defined(POWER_ON_ENTER_BOTH_SCAN_MODE)
#ifdef XZX_CODE
            // The enhanced TWS UI (preview_ui) owns scan enable and recomputes it from the box state,
            // so a direct access mode write is overwritten (box defaults to IN_BOX_CLOSED -> scan off).
            // Report box open, then enter pairing mode (discoverable + connectable for the phone).
            bta_tws_box_event_entry(BTA_TWS_OPEN);
            bta_tws_enable_pairing_mode(true);
#else
            // enter both scan mode
            bes_bt_me_write_access_mode(BTIF_BAM_GENERAL_ACCESSIBLE,0);
#endif
#endif
#endif

        }

        app_ibrt_if_register_retrigger_prompt_id(AUDIO_ID_BT_MUTE);
#endif
    }

#if defined(IBRT_UI) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
    app_tws_ibrt_ui_cmd_init();
#endif
}

void app_walkie_talkie_mode_init()
{
#ifdef BLE_WALKIE_TALKIE
    app_walkie_talkie_init();
#endif
}

static void app_earbud_mode_init()
{
#ifdef __IAG_BLE_INCLUDE__
#if defined(IBRT)
    bes_ble_gap_force_switch_adv(BLE_SWITCH_USER_IBRT, true);
#endif //IBRT
#if !(BLE_AUDIO_ENABLED)
    bes_ble_gap_stub_user_init();
#endif
#endif // __IAG_BLE_INCLUDE__

#ifdef APP_SOUND_ENABLE
    soundInit(true);
#elif defined(BT_SVC_FW_PRODUCT_HEADSET) || defined(BT_SVC_FW_PRODUCT_SPEAKER)
    app_bta_init();
#else
    app_ibrt_init();
#endif
}

void app_default_mode_init()
{
#if BLE_AUDIO_ENABLED
    if (ble_audio_is_ux_mobile())
    {
#if defined(IBRT_UI) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        app_tws_ibrt_ui_cmd_init();
#endif

#ifdef WIRELESS_MIC
        app_wireless_mic_init();
#endif
    }
    else
#endif
    {
        app_earbud_mode_init();
    }
}

int app_bluetooth_application_init(void)
{
    nvrec_appmode_e mode = nv_record_appmode_get();

    TRACE(0, "%s: mode %d", __func__, mode);

#if defined(BLE_WALKIE_TALKIE)
    mode = NV_APP_WALKIE_TALKIE;
#endif

#ifdef WIRELESS_MIC
    app_wireless_mic_init();
#endif

    // Only when mode is default value then go to check macro
    if (mode == NV_APP_MONE_MIN)
    {
#if defined(BT_SVC_FW_PRODUCT_DONGLE)
        mode = NV_APP_DONGLE_LEA_UC;
#endif

#ifdef WIRELESS_MIC
        mode = NV_APP_DONGLE_LEA_UC;
#endif

#ifdef BT_SVC_FW_PRODUCT_SPEAKER
        mode = NV_APP_SPEAKER;
#endif

#ifdef BT_SVC_FW_PRODUCT_HEADSET
        mode = NV_APP_HEADSET_STEREO_ONE_CIS;
#endif
    }

#ifdef BT_SERVICE_ENABLE
    bt_service_init(mode);
#endif

#ifdef BT_COEX_SUPPORT
    bt_coex_mgr_init();
#endif /* BT_COEX_SUPPORT */

#if defined(BT_SVC_FW_PRODUCT_DONGLE)
    app_dongle_init(nv_record_appmode_get());
#endif

    switch (mode)
    {
        case NV_APP_WALKIE_TALKIE:
        {
            app_walkie_talkie_mode_init();
        } break;
        default:
            break;
    }

    return 0;
}

int app_switch_mode(int mode, bool reboot)
{
    if (nv_record_appmode_get() == mode)
    {
        TRACE(0, "Already in mode=%d", mode);
        return -1;
    }
    nv_record_appmode_set((nvrec_appmode_e)mode);
    if (reboot)
    {
        app_reset();
    }
    return 0;
}

#if defined(GFPS_ENABLED) && defined(GFPS_BATTERY_REPORT_ENABLE)
static void app_tell_battery_info_handler(uint8_t *batteryValueCount,
                                          uint8_t *batteryValue)
{
    GFPS_BATTERY_STATUS_E status;
    if (app_battery_is_charging())
    {
        status = BATTERY_CHARGING;
    }
    else
    {
        status = BATTERY_NOT_CHARGING;
    }

    // TODO: add the charger case's battery level
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (bts_tws_if_is_tws_link_connected())
    {
        *batteryValueCount = GFPS_BATTERY_COUNTS_OF_TWS;
    }
    else
    {
        *batteryValueCount = GFPS_BATTERY_COUNTS_OF_STEREO;
    }
#else
    *batteryValueCount = GFPS_BATTERY_COUNTS_OF_STEREO;
#endif

    TRACE(2,"%s,*batteryValueCount is %d",__func__,*batteryValueCount);
    if (1 == *batteryValueCount)
    {
        batteryValue[0] = ((app_battery_current_level()+1) * 10) | (status << 7);
    }
    else
    {
        batteryValue[0] = ((app_battery_current_level()+1) * 10) | (status << 7);
        batteryValue[1] = ((app_battery_current_level()+1) * 10) | (status << 7);
        batteryValue[2] = GFPS_BATTERY_NOT_SHOW;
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

#ifdef IS_ACCELARATED_BOOTUP_FEATURE_ENABLED

#define APP_STAYING_AT_HIGHEST_FREQ_AFTER_BOOT_UP_DURATION_MS         (10000)
static void app_staying_at_highest_freq_timeout_timer_cb(void const *n);
osTimerDef (APP_STAYING_AT_HIGHEST_FREQ_AFTER_BOOT_UP_TIMEOUT_TIMER, app_staying_at_highest_freq_timeout_timer_cb);
static osTimerId app_staying_at_highest_freq_timeout_timer_id = NULL;
static void app_staying_at_highest_freq_timeout_timer_cb(void const *n)
{
    TRACE(1,"%s", __func__);
    app_sysfreq_req(APP_SYSFREQ_USER_RIGHT_AFTER_BOOTUP, APP_SYSFREQ_32K);
}

static void app_staying_at_highest_freq_timeout_timer_start(void)
{
    if (NULL == app_staying_at_highest_freq_timeout_timer_id)
    {
        app_staying_at_highest_freq_timeout_timer_id =
            osTimerCreate(osTimer(APP_STAYING_AT_HIGHEST_FREQ_AFTER_BOOT_UP_TIMEOUT_TIMER),
            osTimerOnce, NULL);
    }
    osTimerStart(app_staying_at_highest_freq_timeout_timer_id,
        APP_STAYING_AT_HIGHEST_FREQ_AFTER_BOOT_UP_DURATION_MS);
    app_sysfreq_req(APP_SYSFREQ_USER_RIGHT_AFTER_BOOTUP, APP_SYSFREQ_208M);
}

static void app_start_bt_module_thread(void)
{
    btdrv_start_bt();
    app_bth_hci_if_mode_init();
    bt_host_init(app_notify_stack_ready);
    app_wait_stack_ready();

    osThreadId app_thread_id = osThreadGetId();

    osThreadSetPriority(app_thread_id, osPriorityAboveNormal);
}
#endif

int app_init(void)
{
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);

#ifdef IRQ_INFO_TRC
    open_irq_history();
#endif

#ifdef IS_ACCELARATED_BOOTUP_FEATURE_ENABLED
    osThreadId app_thread_id = osThreadGetId();
    osPriority formerPriority = osThreadGetPriority(app_thread_id);
#endif

    int nRet = 0;
    struct nvrecord_env_t *nvrecord_env;
#if defined(IGNORE_POWER_ON_KEY_DURING_BOOT_UP)
    bool need_check_key = false;
#else
    bool need_check_key = true;
#endif
    uint8_t pwron_case = APP_POWERON_CASE_INVALID;
#ifdef BT_USB_AUDIO_DUAL_MODE
    uint8_t usb_plugin = 0;
#endif
#ifdef IBRT_SEARCH_UI
    bool is_charging_poweron=false;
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
    TRACE(0,"app_init\n");

#ifdef FLASH_UNIQUE_ID
    uint8_t flash_unique_id[HAL_NORFLASH_UNIQUE_ID_LEN] = {0};

    hal_norflash_get_unique_id(HAL_FLASH_ID_0, flash_unique_id, ARRAY_SIZE(flash_unique_id));
    TRACE(0,"GET_FLASH_UNIQUE_ID:");
    DUMP8("%02X ", flash_unique_id, ARRAY_SIZE(flash_unique_id));
#endif

#ifdef FIRMWARE_REV
        uint8_t fw_rev[4];
        system_get_info(&fw_rev[0], &fw_rev[1], &fw_rev[2], &fw_rev[3]);
        TRACE(4, "The Firmware rev is %d.%d.%d.%d",
        fw_rev[0], fw_rev[1], fw_rev[2], fw_rev[3]);
#endif

#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_open();
#endif

#ifdef ANC_CFG_FROM_BIN
    cfg_bin_init();
#endif

#ifdef VOICE_DETECTOR_EN
    app_voice_detector_init();
#endif // #ifdef VOICE_DETECTOR_EN

    nv_record_init();
#if !defined(__NuttX__)
    factory_section_init();
#endif

#ifdef PROMPT_IN_FLASH
    nv_record_prompt_rec_init();
#if defined(MEDIA_PLAYER_SUPPORT)
    app_play_audio_set_lang(nv_record_prompt_get_prompt_language(1));
#endif
#endif

#ifdef DMA_AUDIO_APP
    dma_audio_svr_open(0, NULL);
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

#ifndef BTH_SUBSYS_ONLY
#ifndef ohos_build
    af_open();
#endif
#endif

#if defined(MCU_HIGH_PERFORMANCE_MODE)
    TRACE(1,"sys freq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));
#endif

#ifdef I2S_PLAYBACK_USE_ADCX
    i2s_playback_init();
#endif

    list_init();
    nRet = app_os_init();
    if (nRet) {
        goto exit;
    }
#ifdef OS_THREAD_TIMING_STATISTICS_ENABLE
    cpu_usage_timer_id = osTimerCreate(osTimer(cpu_usage_timer), osTimerPeriodic, NULL);
    if (cpu_usage_timer_id != NULL) {
        osTimerStart(cpu_usage_timer_id, OS_THREAD_TIMING_STATISTICS_PEROID_MS);
    }
#endif

#if defined(DSP_M55)
    app_cross_core_first_init(APP_CROSS_CORE_M55);
#endif

#if defined(DSP_M55C1) || defined(CP1_AS_SUBSYS)
    app_cross_core_first_init(APP_CROSS_CORE_M55C1);
#endif

#if defined(CP2_AS_SUBSYS)
    app_cross_core_first_init(APP_CROSS_CORE_M55C2);
#endif

#if defined(DSP_HIFI4)
    app_cross_core_first_init(APP_CROSS_CORE_HIFI4);
#endif

#if defined(BTH_BOOT_AP)
     ap_open();
#endif

    app_status_indication_init();

#ifdef BTADDR_FOR_DEBUG
#if !defined(PLD_SIMU_MASTER) && !defined(PLD_SIMU_SLAVE) && !defined(BT_SOURCE_SIMU)
    bes_bt_me_gen_addr_for_debug();
#endif
#endif

#ifdef FORCE_SIGNALINGMODE
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE | HAL_SW_BOOTMODE_TEST_SIGNALINGMODE);
#elif defined FORCE_NOSIGNALINGMODE
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_SIGNALINGMODE);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE | HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE);
#endif

    if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_REBOOT_FROM_CRASH){
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT_FROM_CRASH);
        TRACE(0,"Crash happened!!!");
    #ifdef VOICE_DATAPATH
        gsound_dump_set_flag(true);
    #endif
    }

#if defined (__HCI_BRIDGE_LOCAL_MODE__)
    app_hci_bridge_init(false);
#elif defined (__HCI_BRIDGE_REMOTE_MODE__)
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE);
    app_hci_bridge_init(true);
#endif

    if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_REBOOT){
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
        pwron_case = APP_POWERON_CASE_REBOOT;
        need_check_key = false;
        TRACE(0,"Initiative REBOOT happens!!!");
    }

    if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_TEST_MODE){
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_MODE);
        pwron_case = APP_POWERON_CASE_TEST;
        need_check_key = false;
        TRACE(0,"To enter test mode!!!");
    }

#if defined(BT_SOURCE_SIMU) || defined(PLD_SIMU_MASTER) || defined(PLD_SIMU_SLAVE)
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
    pwron_case = APP_POWERON_CASE_REBOOT;
    need_check_key = false;
    TRACE(0,"BT_SIMU");
#endif

#if !defined(IS_CUSTOM_UART_APPLICATION_ENABLED)
#ifdef APP_UART_MODULE
    app_uart_init();
#endif
#endif

#ifdef APP_UART_BRIDGE_MODULE
    app_uart_bridge_init();
#endif

    nRet = app_battery_open();
    TRACE(1,"BATTERY %d",nRet);
    if (pwron_case != APP_POWERON_CASE_TEST){
        switch (nRet) {
            case APP_BATTERY_OPEN_MODE_NORMAL:
                nRet = 0;
                break;
            case APP_BATTERY_OPEN_MODE_CHARGING:
                app_status_indication_set(APP_STATUS_INDICATION_CHARGING);
                TRACE(0,"CHARGING!");
                app_battery_start();

                app_key_open(false);
                app_key_init_on_charging();
                nRet = 0;
#if defined(BT_USB_AUDIO_DUAL_MODE)
                usb_plugin = 1;
#elif defined(BTUSB_AUDIO_MODE)
                pwron_case = APP_POWERON_CASE_CHARGING;
                goto exit;
#endif
                break;
            case APP_BATTERY_OPEN_MODE_CHARGING_PWRON:
                TRACE(0,"CHARGING PWRON!");
#ifdef IBRT_SEARCH_UI
                is_charging_poweron=true;
#endif
                need_check_key = false;
                nRet = 0;
#ifdef MSD_MODE
                pwron_case = APP_BATTERY_OPEN_MODE_CHARGING_PWRON;
                goto exit;
#endif
                break;
            case APP_BATTERY_OPEN_MODE_INVALID:
            default:
                nRet = -1;
                goto exit;
                break;
        }
    }

    if (app_key_open(need_check_key)){
#if  !defined(BT_SOURCE_SIMU) && !defined(PLD_SIMU_MASTER) && !defined(PLD_SIMU_SLAVE)
        TRACE(0,"PWR KEY DITHER!");
        nRet = -1;
        goto exit;
#endif
    }

    hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT);
    app_poweron_key_init();
#if defined(_AUTO_TEST_)
    AUTO_TEST_SEND("Power on.");
#endif

    amgr_init();

    // BT apps init
    bt_app_init();

#ifndef BTH_SUBSYS_ONLY
    app_audio_open();

    app_audio_manager_open();
#endif

#if !defined(NO_OVERLAY)
    app_overlay_open();
    app_overlay_subsys_open();
#endif
    nv_record_env_init();
    nvrec_dev_data_open();
//    app_bt_connect2tester_init();
    nv_record_env_get(&nvrecord_env);

#ifdef CAPSENSOR_ENABLE
    app_mcu_core_capsensor_init();
#endif

#ifdef PRESSURE_ENABLE
    app_mcu_core_pressure_init();
#endif

#ifdef MTEST_BUILTIN
    mem_scan_check_and_start();
#endif

#ifdef BISTO_ENABLED
    nv_record_gsound_rec_init();
#endif

#ifdef IS_ACCELARATED_BOOTUP_FEATURE_ENABLED
    if (pwron_case != APP_POWERON_CASE_TEST)
    {
        app_start_bt_module_thread();
    }
    else
    {
        btdrv_start_bt();
    }
#else
    btdrv_start_bt();
#endif

#ifdef BLE_USB_AUDIO_IS_DONGLE_ROLE
    bt_drv_reg_op_afh_assess_en(true);
    bt_drv_reg_op_set_default_phy_en(0x02);
#endif

#ifndef BTH_SUBSYS_ONLY
    audio_process_init();
#endif

#ifdef PC_CMD_UART_ID
    app_cmd_open();
#endif

#ifdef SPEECH_TUNING
    speech_tuning_init();
#endif

#ifdef MCX_ENABLE
    mcx_init();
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

#if defined(MEDIA_PLAYER_SUPPORT) && !defined(PROMPT_IN_FLASH)
    app_play_audio_set_lang(nvrecord_env->media_language.language);
#endif
    audio_player_restore_volume(NULL);

#ifdef __THIRDPARTY
    app_thirdparty_init();
#if defined(__AI_VOICE__)
    app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO2,THIRDPARTY_INIT, AI_SPEC_INIT);
#endif
#endif

// #ifdef __AI_VOICE__
//     app_ai_init();
// #endif

    // TODO: freddie->unify all of the OTA modules
#if defined(BES_OTA)
    bes_ota_init_handler();
#endif

#ifdef AI_OTA
    /// init OTA common module
    ota_common_init_handler();
#endif // AI_OTA
#if defined(DSP_M55C1_TEST)
    app_cross_core_init(APP_CROSS_CORE_M55C1_USER_INIT);
    //dsp_m55c1_open(NULL, NULL);
#endif

#ifdef SMF_RPC_M55
    app_cross_core_init(APP_CROSS_CORE_M55_USER_SMF_RPC);
#endif

#if defined(UTILS_ESHELL_EN)
#ifdef APP_RPC_ENABLE
    app_eshell_rpc_init();
    eshell_rpc_run_cmd_func_cb_register(app_eshell_rpc_send_op_cmd_func, app_eshell_rpc_send_op_result_func);
    eshell_open(HAL_UART_ID_1, false);
#else
    eshell_open(HAL_UART_ID_1, true);
#endif
#endif

#ifdef APP_MCPP_CLI
    app_mcpp_init();
#endif

#ifdef APP_MCPP_SRV
    mcpp_srv_open();
#endif

#ifdef DMA_POLLING
    dma_polling_algo_user_init();
#endif

#ifdef AUDIO_DEBUG_CMD
    audio_test_cmd_init();
#endif

#if defined (__GMA_VOICE__) && defined(IBRT_SEARCH_UI)
    app_ibrt_reconfig_btAddr_from_nv();
#endif

#if defined(BT_WATCH_MASTER) || defined(BT_WATCH_SLAVE)
    app_bt_watch_open();
#endif

#ifdef SPECIFIC_FREQ_POWER_CONSUMPTION_MEASUREMENT_ENABLE
    app_start_power_consumption_thread();
#endif

#ifdef BTH_IF_COMM_RPC_EN
    bth_if_thread_server_init();
    app_bth_bt_if_init();
    app_bth_a2dp_src_if_init();
    app_bth_hfp_cli_if_init();
    app_bth_a2dp_sink_if_init();
#ifdef BLE_HOST_SUPPORT
    app_bth_ble_if_init();
    app_bth_gatt_if_init();
#endif
#endif

    if (pwron_case != APP_POWERON_CASE_TEST) {
#ifndef IS_ACCELARATED_BOOTUP_FEATURE_ENABLED
        bt_host_init(app_notify_stack_ready);
        app_wait_stack_ready();
#endif

#ifdef IS_ACCELARATED_BOOTUP_FEATURE_ENABLED
        osThreadSetPriority(app_thread_id, formerPriority);
        app_staying_at_highest_freq_timeout_timer_start();
#endif
#ifdef APP_UVC_DEMO
        app_uvc_cmd_test();
#endif
        bt_drv_config_after_hci_reset();

#if defined(SENSOR_HUB) && !defined(__NuttX__) && !defined(SPEECH_ALGO_DSP_SENS)
        app_sensor_hub_init();
#endif

        bes_bt_call_custom_function_in_bt_thread((uint32_t)0, 0, (uint32_t)app_bluetooth_application_init);

#ifdef CAPSENSOR_ENABLE
#ifdef CAPSENSOR_SPP_SERVER
    app_spp_capsensor_server();
#endif
#endif
    }

    TRACE(1,"\n\n\n bt_stack_init_done:%d \n\n\n", pwron_case);

#ifdef SPP_TRACE
    spp_trace_init();
#endif

    app_application_ready_to_start_callback();
    if (pwron_case == APP_POWERON_CASE_REBOOT){

        app_status_indication_set(APP_STATUS_INDICATION_POWERON);
#ifdef MEDIA_PLAYER_SUPPORT
        audio_player_play_prompt(AUD_ID_POWER_ON, 0);
#endif
        bes_bt_sleep_init();

#if defined(OTA_ENABLE)
        ota_basic_env_init();
#endif


#if defined(BES_OTA)
#if !defined(OTA_OVER_TOTA_ENABLED)
        bes_ota_init();
#endif
#endif

#ifdef CFG_APP_OTAC
        ota_app_init();
#elif defined(USB_HID_DIRECT_HEADSET_OTA_ENABLE)
        app_usb_earbud_ota_init();
#endif

#if defined(IBRT)
#ifdef IBRT_SEARCH_UI
        if(is_charging_poweron==false)
        {
            if(BT_IBRT_UNKNOWN == nvrecord_env->ibrt_mode.mode)
            {
                TRACE(0,"power on unknow mode");
                app_ibrt_enter_limited_mode();
            }
            else
            {
                TRACE(1,"power on %d fetch out", nvrecord_env->ibrt_mode.mode);
                bta_tws_box_event_entry(BTA_TWS_UNDOCK);
            }
        }
#endif

#if defined(BT_SOURCE_SIMU) && defined(BT_SOURCE)
#if defined(A2DP_SOURCE_TEST)
         unsigned int app_a2dp_source_connect_device_test(unsigned char *buf, unsigned int len);
        app_a2dp_source_connect_device_test(NULL,0);
#elif defined(HFP_AG_TEST)
    extern void app_hfp_ag_connect_test(void);
    app_hfp_ag_connect_test();
#endif
#endif

#else
        bes_bt_me_write_access_mode(BTIF_BAM_NOT_ACCESSIBLE,1);
#endif

        app_key_init();
        app_battery_start();
#if defined(__BTIF_AUTOPOWEROFF__)
        app_start_10_second_timer(APP_POWEROFF_TIMER_ID);
#endif

#ifdef __THIRDPARTY
#if defined(__AI_VOICE__)
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_INIT, AI_SPEC_INIT);
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_START, AI_SPEC_INIT);
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO2,THIRDPARTY_BT_CONNECTABLE, AI_SPEC_INIT);
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO3,THIRDPARTY_START, AI_SPEC_INIT);
#endif
#endif
    }
#ifdef __ENGINEER_MODE_SUPPORT__
    else if(pwron_case == APP_POWERON_CASE_TEST) {
        bool bt_rf_testmode = false;

        app_factorymode_set(true);
        app_status_indication_set(APP_STATUS_INDICATION_POWERON);
#ifdef MEDIA_PLAYER_SUPPORT
        audio_player_play_prompt(AUD_ID_POWER_ON, 0);
#endif
#ifdef __WATCHER_DOG_RESET__
        app_wdt_close();
#endif
        TRACE(0,"!!!!!ENGINEER_MODE!!!!!\n");
        nRet = 0;
        app_nvrecord_rebuild();
        app_factorymode_key_init();

        if (hal_sw_bootmode_get() & (HAL_SW_BOOTMODE_TEST_SIGNALINGMODE | HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE)) {
            bt_rf_testmode = true;
            TRACE(0, "[bt_rf_testmode_info] CPU freq=%u", hal_sys_timer_calc_cpu_freq(5, 0));
        }

        if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_TEST_SIGNALINGMODE) {
            hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_MASK);
            app_factorymode_bt_signalingtest(NULL, NULL);
        }

        if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE) {
            hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_MASK);
            app_factorymode_bt_nosignalingtest(NULL, NULL);
        }

        enum HAL_CMU_FREQ_T freq_ary[] = {HAL_CMU_FREQ_32K, HAL_CMU_FREQ_52M, HAL_CMU_FREQ_104M, HAL_CMU_FREQ_208M};

        while (bt_rf_testmode) {
            for (uint8_t i = 0; i < ARRAY_SIZE(freq_ary); i++) {
                hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, freq_ary[i]);
                TRACE(0, "[bt_rf_testmode_info] i=%d, CPU freq=%u", i, hal_sys_timer_calc_cpu_freq(5, 0));
                osSignalWait(0x0, 5000);
            }
        }
    }
#endif
    else{
        app_status_indication_set(APP_STATUS_INDICATION_POWERON);
#ifdef MEDIA_PLAYER_SUPPORT
        audio_player_play_prompt(AUD_ID_POWER_ON, 0);
#endif
        if (need_check_key){
            pwron_case = app_poweron_wait_case();
        }
        else
        {
            pwron_case = APP_POWERON_CASE_NORMAL;
        }
        if (pwron_case != APP_POWERON_CASE_INVALID && pwron_case != APP_POWERON_CASE_DITHERING){
            TRACE(1,"power on case:%d\n", pwron_case);
            nRet = 0;
#ifndef __POWERKEY_CTRL_ONOFF_ONLY__
            app_status_indication_set(APP_STATUS_INDICATION_INITIAL);
#endif
            bes_bt_sleep_init();

#if defined(OTA_ENABLE)
            ota_basic_env_init();
#endif

#ifdef BES_OTA
#if !defined(OTA_OVER_TOTA_ENABLED)
            bes_ota_init();
#endif
#endif

#ifdef CFG_APP_OTAC
            ota_app_init();
#elif defined(USB_HID_DIRECT_HEADSET_OTA_ENABLE)
            app_usb_earbud_ota_init();
#endif

#ifdef __INTERCONNECTION__
            app_interconnection_init();
#endif

#ifdef __INTERACTION__
            app_interaction_init();
#endif

#if defined(GFPS_ENABLED) && defined(GFPS_BATTERY_REPORT_ENABLE)
            gfps_reg_battery_handler(app_tell_battery_info_handler);
            gfps_set_battery_datatype(SHOW_UI_INDICATION);
#endif
            switch (pwron_case) {
                case APP_POWERON_CASE_CALIB:
                    break;
                case APP_POWERON_CASE_BOTHSCAN:
                    app_status_indication_set(APP_STATUS_INDICATION_BOTHSCAN);
#ifdef MEDIA_PLAYER_SUPPORT
                    audio_player_play_prompt(AUD_ID_BT_PAIR_ENABLE, 0);
#endif
#if defined(FREEMAN_ENABLED_STERO) && defined(BT_SVC_MODULE_IBRT_ENABLED)
                    bta_tws_enable_freeman_mode(true);
#endif
#if defined(APP_10_SECOND_TIMER_EN)
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#ifdef IBRT_SEARCH_UI
                    if(false==is_charging_poweron)
                        app_ibrt_enter_limited_mode();
#endif
#else
                    bes_bt_me_write_access_mode(BTIF_BT_DEFAULT_ACCESS_MODE_PAIR,1);
#endif
#ifdef GFPS_ENABLED
                    app_enter_fastpairing_mode();
#endif
#if defined(__BTIF_AUTOPOWEROFF__)
                    app_start_10_second_timer(APP_PAIR_TIMER_ID);
#endif
#endif
#ifdef __THIRDPARTY
#if defined(__AI_VOICE__)
                    app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO2,THIRDPARTY_BT_DISCOVERABLE, AI_SPEC_INIT);
#endif
#endif
                    break;
                case APP_POWERON_CASE_NORMAL:
#if !defined(__EARPHONE_STAY_BOTH_SCAN__)
#if defined(IBRT)
#ifdef IBRT_SEARCH_UI
                    if(is_charging_poweron==false)
                    {
                        if(BT_IBRT_UNKNOWN == nvrecord_env->ibrt_mode.mode)
                        {
                            TRACE(0,"power on unknow mode");
                            app_ibrt_enter_limited_mode();
                        }
                        else
                        {
                            TRACE(1,"power on %d fetch out", nvrecord_env->ibrt_mode.mode);
                            bta_tws_box_event_entry(BTA_TWS_UNDOCK);
                        }
                    }
#elif defined(IS_MULTI_AI_ENABLED)
                    //when ama and bisto switch, earphone need reconnect with peer, master need reconnect with phone
                    //app_ibrt_ui_event_entry(IBRT_OPEN_BOX_EVENT);
                    //TRACE(1,"power on %d fetch out", nvrecord_env->ibrt_mode.mode);
                    //app_ibrt_ui_event_entry(IBRT_FETCH_OUT_EVENT);
#endif
#else
                    bes_bt_me_write_access_mode(BTIF_BAM_NOT_ACCESSIBLE,1);
#endif
#endif
                    /* FALL THROUGH*/
                case APP_POWERON_CASE_REBOOT:
                case APP_POWERON_CASE_ALARM:
                default:
                    app_status_indication_set(APP_STATUS_INDICATION_PAGESCAN);
#ifdef __THIRDPARTY
#if defined(__AI_VOICE__)
                    app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO2,THIRDPARTY_BT_CONNECTABLE, AI_SPEC_INIT);
#endif
#endif

                    break;
            }
            if (need_check_key)
            {
#ifndef __POWERKEY_CTRL_ONOFF_ONLY__
                app_poweron_wait_finished();
#endif
            }
            app_key_init();
            app_battery_start();
#if defined(__BTIF_AUTOPOWEROFF__)
            app_start_10_second_timer(APP_POWEROFF_TIMER_ID);
#endif
#ifdef __THIRDPARTY
#if defined(__AI_VOICE__)
            app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_INIT, AI_SPEC_INIT);
            app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_START, AI_SPEC_INIT);
            app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO3,THIRDPARTY_START, AI_SPEC_INIT);
#endif
#endif

#ifdef RB_CODEC
            rb_ctl_init();
#endif
        }else{
#ifndef BTH_SUBSYS_ONLY
            af_close();
#endif
            app_key_close();
            nRet = -1;
        }
    }
exit:

#ifdef MSD_MODE
    if (pwron_case == APP_BATTERY_OPEN_MODE_CHARGING_PWRON)
    {
        TRACE(1, "usbstorage_init !\n");
        usbstorage_init();
    }
#endif

#ifdef IS_MULTI_AI_ENABLED
    app_ai_tws_clear_reboot_box_state();
#endif

#ifdef BT_USB_AUDIO_DUAL_MODE
    btusb_init();
    TRACE(1,"usb_plugin=%d",usb_plugin);
#if defined(APP_USB_A2DP_SOURCE)
    btusb_switch(BTUSB_MODE_USB);
#else
#if !defined(BLE_USB_AUDIO_SUPPORT) && !defined(BT_SVC_MODULE_LEA_BC_SRC_ENABLED)
    if(usb_plugin)
    {
        btusb_start_switch_to(BTUSB_MODE_USB);
    }
    else
    {
        btusb_switch(BTUSB_MODE_BT);
    }
#endif
#endif
#else //BT_USB_AUDIO_DUAL_MODE
#if defined(BTUSB_AUDIO_MODE)
    if(pwron_case == APP_POWERON_CASE_CHARGING) {
        app_key_handle_clear();
        app_usb_key_init();
        app_usbaudio_entry();
    }

#endif // BTUSB_AUDIO_MODE
#endif // BT_USB_AUDIO_DUAL_MODE
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);

#ifdef APP_SAMPLES
    app_tests_init();
#endif

#ifdef RM_CTRL_ENABLE
    app_rm_ctrl_test_init();
    rm_ctrl_register_data_callback();
    rm_ctrl_gpio_init();
#endif

    return nRet;
}

#ifdef SPECIFIC_FREQ_POWER_CONSUMPTION_MEASUREMENT_ENABLE

// for power consumption test on different cpu frequency
// test configuation
#define POWER_CONSUMPTION_MEASUREMENT_FREQ  APP_SYSFREQ_26M
#define IS_TEST_MCU_AND_CP

#if defined(CP_IN_SAME_EE)&&defined(IS_TEST_MCU_AND_CP)
#include "cp_accel.h"

CP_TEXT_SRAM_LOC
static unsigned int cp_power_consumption_measurement_main(uint8_t event)
{
    return 0;
}

static const struct cp_task_desc task_desc_power_consumption_measurement = {
    CP_ACCEL_STATE_CLOSED,
    cp_power_consumption_measurement_main,
    NULL, NULL, NULL
};

static void power_consumption_measurement_start_cp(void)
{
    norflash_api_flush_disable(NORFLASH_API_USER_CP,(uint32_t)cp_accel_init_done,false);
    cp_accel_open(CP_TASK_POWER_CONSUMPTION_MEASUREMENT, &task_desc_power_consumption_measurement);
    while(cp_accel_init_done() == false) {
        hal_sys_timer_delay_us(100);
    }
    norflash_api_flush_enable(NORFLASH_API_USER_CP);
}
#endif

static void power_consumption_thread(const void *arg);
osThreadDef(power_consumption_thread, osPriorityHigh, 1, (1024), "power_consumption_thread");
static osThreadId power_consumption_thread_id;

static void power_consumption_thread(const void *arg)
{
    // release all the allocaetd frequencies
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);
    for (uint32_t user = APP_SYSFREQ_USER_APP_0;
        user < APP_SYSFREQ_USER_MAX; user++)
    {
        app_sysfreq_req((enum APP_SYSFREQ_USER_T)user, APP_SYSFREQ_32K);
    }

#if defined(CP_IN_SAME_EE)&&defined(IS_TEST_MCU_AND_CP)
    power_consumption_measurement_start_cp();
#endif

    enum APP_SYSFREQ_FREQ_T testFreq = POWER_CONSUMPTION_MEASUREMENT_FREQ;

    if (APP_SYSFREQ_26M == testFreq)
    {
        TRACE(0, "Test power consumption at sys Freq 24Mhz.");
    }
    else if (APP_SYSFREQ_52M == testFreq)
    {
        TRACE(0, "Test power consumption at sys Freq 48Mhz.");
    }
    else if (APP_SYSFREQ_78M == testFreq)
    {
        TRACE(0, "Test power consumption at sys Freq 72Mhz.");
    }
    else if (APP_SYSFREQ_104M == testFreq)
    {
        TRACE(0, "Test power consumption at sys Freq 96Mhz.");
    }
    else if (APP_SYSFREQ_208M == testFreq)
    {
        TRACE(0, "Test power consumption at sys Freq 192Mhz.");
    }

    app_sysfreq_req(APP_SYSFREQ_USER_RIGHT_AFTER_BOOTUP,
        (enum APP_SYSFREQ_FREQ_T)POWER_CONSUMPTION_MEASUREMENT_FREQ);
    while(1);
}

void app_start_power_consumption_thread(void)
{
    power_consumption_thread_id =
        osThreadCreate(osThread(power_consumption_thread), NULL);
}
#endif

int app_init_btc(void)
{
    struct nvrecord_env_t *nvrecord_env;

    int nRet = 0;
    POSSIBLY_UNUSED uint8_t pwron_case = APP_POWERON_CASE_INVALID;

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

    TRACE(0,"app_init\n");
    nv_record_init();
    factory_section_init();

    nv_record_env_init();
    nvrec_dev_data_open();
    factory_section_open();
//    app_bt_connect2tester_init();
    nv_record_env_get(&nvrecord_env);

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_104M);
    list_init();
    nRet = app_os_init();
    if (nRet) {
        goto exit;
    }



#ifdef FORCE_SIGNALINGMODE
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE | HAL_SW_BOOTMODE_TEST_SIGNALINGMODE);
#elif defined FORCE_NOSIGNALINGMODE
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_SIGNALINGMODE);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE | HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE);
#endif



    if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_REBOOT){
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
        pwron_case = APP_POWERON_CASE_REBOOT;
        TRACE(0,"Initiative REBOOT happens!!!");
    }

    if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_TEST_MODE){
        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_MODE);
        pwron_case = APP_POWERON_CASE_TEST;
        TRACE(0,"To enter test mode!!!");
    }

    hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT);
 //   app_poweron_key_init();

    btdrv_start_bt();

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_52M);

#ifdef __ENGINEER_MODE_SUPPORT__
    if(pwron_case == APP_POWERON_CASE_TEST){
        app_factorymode_set(true);
#ifdef __WATCHER_DOG_RESET__
    //    app_wdt_close();
#endif
        TRACE(0,"!!!!!ENGINEER_MODE!!!!!\n");
        nRet = 0;

    //    app_factorymode_key_init();
        if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_TEST_SIGNALINGMODE){
            hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_MASK);
            app_factorymode_bt_signalingtest(NULL, NULL);
        }
        if (hal_sw_bootmode_get() & HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE){
            hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_MASK);
            app_factorymode_btc_only_mode(NULL, NULL);
        }
    }
#endif
exit:

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);

    return nRet;
}

int app_deinit_btc(int deinit_case)
{
    int nRet = 0;
    TRACE(2,"%s case:%d",__func__, deinit_case);

    if (!deinit_case){

        app_poweroff_flag = 1;
    }

    return nRet;
}

#endif /* APP_TEST_MODE */

WEAK void app_application_ready_to_start_callback(void)
{

}
