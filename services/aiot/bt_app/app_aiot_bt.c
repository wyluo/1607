#ifdef BT_NATIVE_SUPPORT
#include "bluetooth_bt_api.h"
#include "app_bt.h"
#include "apps.h"
#include "app_audio.h"
#include "app_thread.h"
#include "bluetooth_bt_api.h"
#include "nvrecord_dev.h"
#include "nvrecord_env.h"
#include "nvrecord_bt.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "audio_manager.h"
#include "app_bt_media_manager.h"
#include "bes_me_api.h"
#include "list.h"
#include "besbt.h"
#include "bt_if.h"
#include "app_utils.h"
#include "app_pwl.h"
#include "app_overlay.h"
#include "hal_bootmode.h"
#include "app_battery.h"
#include "app_key.h"
#include "audio_process.h"
#include "bt_app_api.h"
#ifdef BT_SERVICE_ENABLE
#include "bt_service.h"
#endif

#ifdef PRESSURE_ENABLE
#include "app_pressure.h"
#endif

#ifdef CAPSENSOR_ENABLE
#include "app_capsensor.h"
#ifdef CAPSENSOR_SPP_SERVER
#include "capsensor_debug_server.h"
#endif
#endif

#if defined(BES_OTA)
#if !defined(OTA_OVER_TOTA_ENABLED)
#include "ota_bes.h"
#endif
#endif

#ifdef IBRT
#include "app_tws_ibrt_ui_test.h"
#endif

#if defined(WIFI_BT_COEX_SERVICE)
#include "coex_service_main.h"
#endif
#if (WIFI_BT_COEX_VER == 2)
#ifdef WIFI_BT_COEX_SUPPORT
#include "bt_coex_manager.h"
#endif
#endif

#ifdef DSP_HIFI4
#include "mcu_dsp_hifi4_app.h"
#endif

#define APP_SIGNAL_POWERON        2
#define APP_SIGNAL_BT_HOST_READY  3

static uint8_t stack_ready_flag = 0;
extern int signal_send_to_main_thread(uint32_t signals);
static void app_notify_stack_ready(void)
{
    TRACE(2,"app_notify_stack_ready!");

    stack_ready_flag = 1;
    signal_send_to_main_thread(APP_SIGNAL_BT_HOST_READY);
}

#ifdef BLE_WIFI_DUAL_MODE_DONGLE
#include "nvrecord_extension.h"

int wifiusbaudio_entry(void);
void usb_codec_task_init(void);
void wusb_set_wifi_audio_source(void);
void aob_mobile_scan_start_handler(void);

bool app_is_stack_ready(void)
{
    bool ret = false;

    if (stack_ready_flag)
    {
        ret = true;
    }

    return ret;
}

void app_default_mode_init()
{
// // lea reconnect logic
// #if BLE_AUDIO_ENABLED
//     bool bes_ble_audio_is_ux_mobile(void);
//     if (bes_ble_audio_is_ux_mobile())
//     {
//         app_mobile_mode_init();
// #ifdef WIRELESS_MIC
//         app_wireless_mic_init();
// #endif
//     }
//     else
// #endif
//     {
//         app_earbud_mode_init();
//     }
}

int app_bluetooth_application_init(void)
{
#ifdef BT_SERVICE_ENABLE
    bt_service_init(NV_APP_HEADSET_STEREO_ONE_CIS);
#endif

#if (WIFI_BT_COEX_VER == 2)
#ifdef WIFI_BT_COEX_SUPPORT
    bt_coex_mgr_init();
#endif
#endif

    return 0;
}

bool app_is_power_off_in_progress(void)
{
    return false;
}
#endif

#if defined(__WIFI_APP_SUPPORT__) && defined(CHIP_BEST2003)
#include "bwifi_interface.h"
extern void btdrv_reg_op_config_coex_mode(uint8_t mode);
/* config wifi/bt coex mode
@mode: coex mode, 0 - tdd, 1 - fdd
*/
static void POSSIBLY_UNUSED config_coex_mode(uint8_t mode)
{
    TRACE(0, "config_coex_mode %d", mode);
    /* set bt traffic ignore pta, should be set after bt drv started */
    btdrv_reg_op_config_coex_mode(mode);
}

static void POSSIBLY_UNUSED coex_mode_evt_handler(WIFI_USER_EVT_ID evt_id, void *arg)
{
    if (evt_id == WIFI_USER_EVT_COEX_MODE_CHANGE) {
        if (arg) {
            uint8_t mode = *(uint8_t *)arg;
            config_coex_mode(mode);
        }
    }
}
#endif

#ifdef __IAG_BLE_INCLUDE__
#include "bes_gap_api.h"
#endif
static void app_stack_ready_cb(void)
{
    TRACE(0, "stack init done");
#ifdef __IAG_BLE_INCLUDE__
#if !(BLE_AUDIO_ENABLED)
    bes_ble_gap_stub_user_init();
#endif

#ifndef BLE_STACK_NEW_DESIGN
#ifndef BLE_ADV_NOT_START_DEFAULT
    bes_ble_gap_start_connectable_adv();
#endif
#endif
#endif //__IAG_BLE_INCLUDE__
}

static void POSSIBLY_UNUSED app_wait_stack_ready(void)
{
    uint32_t stime, etime;
    stime = hal_sys_timer_get();
    osSignalWait(APP_SIGNAL_BT_HOST_READY, osWaitForever);
    etime = hal_sys_timer_get();
    TRACE(1,"app_wait_stack_ready: wait:%d ms", TICKS_TO_MS(etime - stime));
    app_stack_ready_cb();
}

void app_key_init(void)
{
#if defined(IBRT) && defined(IBRT_UI) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
    app_tws_ibrt_raw_ui_test_key_init();
#else
    // uint8_t i = 0;
    // TRACE(1,"%s",__func__);

    // app_key_handle_clear();
    // for (i = 0; i < ARRAY_SIZE(app_key_handle_cfg); i++) {
    //     app_key_handle_registration(&app_key_handle_cfg[i]);
    // }
#endif
}

void app_trace_rx_open(void);
void app_aiot_bt_init(void)
{
    POSSIBLY_UNUSED struct nvrecord_env_t *nvrecord_env;

#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_open();
#endif

#ifdef BLE_WIFI_DUAL_MODE_DONGLE
    uint8_t bleAddr[6] = {0x82,0x33,0x33,0x23,0x22,0x11};
    bt_set_ble_local_address(bleAddr);
#endif

    // nv_record_init();

#ifdef DMA_AUDIO_APP
    dma_audio_cli_open();
#endif

    // list_init();

    // app_os_init();

#if defined(DSP_HIFI4)
    app_dsp_hifi4_first_init();
#endif

#if (CFG_HW_PWL_NUM > 0)
    app_pwl_open();
#endif

#ifdef BTADDR_FOR_DEBUG
    bes_bt_me_gen_addr_for_debug();
#endif

#if defined(BT_A2DP_SUPPORT) || defined(BT_HFP_SUPPORT)
    app_audio_open();
    amgr_init();
    app_audio_manager_open();
    app_overlay_open();
    app_overlay_subsys_open();
    nv_record_env_init();
    nvrec_dev_data_open();
    nv_record_env_get(&nvrecord_env);
#endif
    bt_app_init();
#ifdef CAPSENSOR_ENABLE
    app_mcu_core_capsensor_init();
#endif

#ifdef PRESSURE_ENABLE
    app_mcu_core_pressure_init();
#endif

    btdrv_start_bt();

#ifndef BTH_SUBSYS_ONLY
    audio_process_init();
#endif

#if defined(__WIFI_APP_SUPPORT__) && defined(CHIP_BEST2003)
#if __COEX_MODE_FDD__
    config_coex_mode(1);
#endif
#if !__COEX_MODE_FDD__ || __COEX_MODE_HYBRID__
    /* COEX code: register it in tdd mode, 5G force FDD mode */
    bwifi_reg_user_evt_handler(WIFI_USER_EVT_COEX_MODE_CHANGE, coex_mode_evt_handler);
#endif
#endif

    bt_host_init(app_notify_stack_ready);

#if defined(WIFI_BT_COEX_SERVICE)
    coex_service_init(COEX_SRV_USER_BT);
#endif

    app_wait_stack_ready();
    bt_drv_config_after_hci_reset();
    bes_bt_sleep_init();
#if defined(APP_SOUND_ENABLE) || defined(BLE_WIFI_DUAL_MODE_DONGLE)|| defined(WIFI_DONGLE) || defined(IBRT_UI)
    bes_bt_call_custom_function_in_bt_thread((uint32_t)0,
        0, (uint32_t)app_bluetooth_application_init);
#endif

#if defined(BES_OTA)
#if !defined(OTA_OVER_TOTA_ENABLED)
    bes_ota_init();
#endif
#endif

    app_key_init();

    app_battery_start();

#if defined(BLE_WIFI_DUAL_MODE_DONGLE)
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_0, HAL_CMU_FREQ_390M);

    wifiusbaudio_entry();
    usb_codec_task_init();
    wusb_set_wifi_audio_source();

    aob_mobile_scan_start_handler();
#endif //BLE_WIFI_DUAL_MODE_DONGLE

}
#endif
