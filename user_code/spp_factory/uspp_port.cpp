/* SPP factory protocol on TW24 / best1607: binds uspp_cmd.c to the SDK */
#include <string.h>
#include "cmsis_os.h"
#include "plat_types.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_bootmode.h"
#include "hal_codec.h"
#include "pmu.h"
#include "crc_c.h"
#include "apps.h"
#include "app_battery.h"
#include "bluetooth_bt_api.h"
#include "bt_drv_interface.h"
#include "besbt.h"
#include "app_hfp.h"
#include "bts_bt_if.h"
#include "bta_tws_ux_api.h"
#include "bes_gap_api.h"
#include "app_ibrt_nvrecord.h"
#include "factory_section.h"
#include "nvrecord_bt.h"
#include "nvrecord_ble.h"
#include "nvrecord_extension.h"
#include "ota_control.h"
#include "codec_calib.h"
#include "uspp_cmd.h"
#include "uspp_spp.h"
#include "xzx_side.h"
#include "xzx_hook.h"
#include "xzx_flash_data.h"
#include "xzx_key_test.h"
#include "xzx_cap_test.h"

#define ACTION_DELAY_MS         300

extern "C" const char sys_build_info[];
extern "C" void system_get_info(uint8_t *fw_rev_0, uint8_t *fw_rev_1, uint8_t *fw_rev_2, uint8_t *fw_rev_3);

static uspp_parser_t s_parser;
static uint8_t s_tx[USPP_MAX_FRAME];
static volatile uspp_action_t s_action;
static uint8_t s_mic_path;
static volatile bool s_eq_bypass;

/*---------------------------------- actions ----------------------------------*/

static void dc_calib_invalidate(void)
{
    struct HAL_CODEC_DAC_DRE_CALIB_CFG_NV_T *nv = nv_record_get_extension_entry_ptr()->dac_dre_calib_cfg_nv;
    uint32_t num;
    uint32_t lock;

    hal_codec_dac_dre_get_calib_cfg(&num);
    lock = nv_record_pre_write_operation();
    for (uint32_t i = 0; i < num; i++) {
        nv[i].valid = 0;
    }
    nv_record_post_write_operation(lock);
    nv_record_update_runtime_userdata();
    nv_record_flash_flush();
}

// FACTORY_RESET scope 2. Volumes are kept per phone, so they go with the phone records.
// This firmware stores no wear, key or EQ setting of the user; reset them here when it does.
static void exit_factory(void)
{
    app_ibrt_nvrecord_delete_all_mobile_record();
    nv_record_ble_delete_all_entry();
    nv_record_update_runtime_userdata();
    nv_record_flash_flush();
    if (!xzx_user_data_reset()) {
        TRACE(0, "[USPP] user data reset failed");
    }
    app_shutdown();
}

static void run_action(void)
{
    uspp_action_t act = s_action;

    TRACE(0, "[USPP] action %d", act);
    xzx_key_test_stop();
    switch (act) {
    case USPP_ACT_REBOOT:
        app_reset();
        break;
    case USPP_ACT_POWER_OFF:
        app_shutdown();
        break;
    case USPP_ACT_SHIP_MODE:
        pmu_shipment_mode_enable(true);
        app_shutdown();
        break;
    case USPP_ACT_EXIT_FACTORY:
        exit_factory();
        break;
    case USPP_ACT_DC_CALIB:
        dc_calib_invalidate();          // calibrated again by codec_dac_dc_auto_load() at boot
        app_reset();
        break;
    case USPP_ACT_NON_SIGNALING:
        app_enter_non_signalingtest_mode();
        break;
    case USPP_ACT_DUT:
        app_enter_signalingtest_mode();
        break;
    case USPP_ACT_FREEMAN:
        hal_sw_bootmode_set(HAL_SW_BOOTMODE_CUSTOM_OP1_AFTER_REBOOT);   // app_bta_bootmode_handler()
        app_reset();
        break;
#ifdef SINGLE_WIRE_UART_PMU
    case USPP_ACT_SINGLE_LINE_DLD:
        app_single_line_download_mode_enter();
        break;
#endif
    default:
        break;
    }
}

static void action_timer_handler(void const *param)
{
    app_bt_call_func_in_app_thread(0, 0, 0, 0, (uint32_t)run_action);
}
osTimerDef(USPP_ACTION_TIMER, action_timer_handler);
static osTimerId s_action_timer;

static void ops_schedule(uspp_action_t act)
{
    s_action = act;
    osTimerStart(s_action_timer, ACTION_DELAY_MS);
}

/*---------------------------------- factory mode ----------------------------------*/

// While a tester is connected nobody else may find or connect the earbud. Open again when the
// tester is gone, otherwise it could not come back without a power cycle.
static void set_visible(bool on)
{
    bta_tws_enable_access_mode(on);
    bes_ble_gap_force_switch_adv(BLE_SWITCH_USER_CUSTOM, on);
}

// These would spoil the next audio test if the tester forgets to switch them back
static void restore_audio_path(void)
{
    s_mic_path = 0;
    s_eq_bypass = false;
}

static void ops_factory_mode(bool enter)
{
    bt_bdaddr_t tester;
    bt_bdaddr_t list[BT_DEVICE_NUM + 1];
    uint8_t num;

    TRACE(0, "[USPP] factory mode %d", enter);
    if (!enter) {
        xzx_key_test_stop();
        restore_audio_path();
        set_visible(true);
        return;
    }
    set_visible(false);
    if (!uspp_spp_get_remote(&tester)) {
        return;
    }
    num = bts_bt_if_get_dev_connected_list(list);
    for (uint8_t i = 0; i < num && i < ARRAY_SIZE(list); i++) {
        if (memcmp(list[i].address, tester.address, sizeof(tester.address)) != 0) {
            bts_bt_if_dev_disconnect_acl_link(&list[i]);
        }
    }
}

/*---------------------------------- info ----------------------------------*/

static bool ops_busy(void)
{
    return s_action != USPP_ACT_NONE || btapp_hfp_is_call_active() || btapp_hfp_is_sco_active() ||
           ota_is_in_progress();
}

static void ops_fw_version(uint8_t ver[4])
{
    system_get_info(&ver[0], &ver[1], &ver[2], &ver[3]);
}

// "BUILD_DATE=Dec 23 2026 10:00:00" in utils/build_info/build_info.c, which is rebuilt every time
static void ops_build_date(char date[USPP_BUILD_DATE_LEN])
{
    static const char key[] = "BUILD_DATE=";
    const char *p = strstr(sys_build_info, key);

    memset(date, 0, USPP_BUILD_DATE_LEN);
    if (p) {
        strncpy(date, p + sizeof(key) - 1, USPP_BUILD_DATE_LEN);
    }
}

static void ops_bt_addr(uint8_t addr[6])
{
    memcpy(addr, bt_get_local_address(), 6);
}

/*---------------------------------- properties ----------------------------------*/

static uint8_t get_battery(uint8_t *out)
{
    APP_BATTERY_MV_T mv = 0;
    uint8_t level = 0;
    enum APP_BATTERY_STATUS_T status = APP_BATTERY_STATUS_INVALID;

    app_battery_get_info(&mv, &level, &status);
    out[0] = level;
    out[1] = (uint8_t)mv;
    out[2] = (uint8_t)(mv >> 8);
    out[3] = (uint8_t)status;
    return 4;
}

static uint8_t get_dc_calib(uint8_t *out)
{
    const struct HAL_CODEC_DAC_DRE_CALIB_CFG_NV_T *nv = nv_record_get_extension_entry_ptr()->dac_dre_calib_cfg_nv;

    if (codec_dac_dc_calib_is_failed()) {
        out[0] = 3;
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        // bit0: left analog DC calibrated, bit2: left gain set
        if ((nv[i].valid & ~0xFu) != DAC_DC_VALID_MARK || (nv[i].valid & 0x5) != 0x5) {
            out[0] = 0;
            return 1;
        }
        out[1 + 2 * i] = (uint8_t)nv[i].ana_dc_l;
        out[2 + 2 * i] = (uint8_t)(nv[i].ana_dc_l >> 8);
    }
    out[0] = 1;
    return 5;
}

static uint8_t ops_prop_get(uint8_t id, uint8_t *out)
{
    switch (id) {
    case USPP_PROP_BATTERY:
        return get_battery(out);
    case USPP_PROP_BT_ADDR:
        memcpy(out, factory_section_get_bt_address(), 6);
        return 6;
    case USPP_PROP_KEY_LIMIT:
        out[0] = xzx_user_data_get_key_dut_enable();
        return 1;
    case USPP_PROP_MIC_PATH:
        out[0] = s_mic_path;
        return 1;
    case USPP_PROP_SN:
        xzx_factory_data_get_sn(out);
        return XZX_SN_LEN;
    case USPP_PROP_DC_CALIB:
        return get_dc_calib(out);
    case USPP_PROP_CAP_CLEAR:
        return xzx_cap_clear_get(out);
    case USPP_PROP_CAP_DIFF:
        return xzx_cap_diff_get(out);
    case USPP_PROP_EQ_BYPASS:
        out[0] = s_eq_bypass;
        return 1;
    case USPP_PROP_PWR_KEY_TEST:
        xzx_key_test_get(out);
        return 3;
    default:
        // TBD: NTC, color, license key. Not integrated yet: third speech tx algo (87, 8E).
        return 0;
    }
}

static uspp_status_t set_bt_addr(const uint8_t *addr)
{
    static const uint8_t zero[6] = {0};
    static const uint8_t ones[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t buf[6];
    uint32_t lock;

    if (!memcmp(addr, zero, 6) || !memcmp(addr, ones, 6)) {
        return USPP_ERR_PARAM;
    }
    memcpy(buf, addr, 6);
    if (factory_section_set_bt_address(buf) != 0 || factory_section_set_ble_address(buf) != 0) {
        return USPP_ERR_FAIL;           // no valid factory section in this unit
    }
    // The BLE address is also kept in the user data; all zero makes nv_record_blerec_init() take the new one
    lock = nv_record_pre_write_operation();
    memset(nv_record_get_extension_entry_ptr()->ble_pair_info.self_info.ble_addr, 0, 6);
    nv_record_post_write_operation(lock);
    nv_record_update_runtime_userdata();
    nv_record_flash_flush();
    return USPP_OK;
}

static uspp_status_t ops_prop_set(uint8_t id, const uint8_t *value, uint8_t len)
{
    switch (id) {
    case USPP_PROP_BT_ADDR:
        return set_bt_addr(value);
    case USPP_PROP_KEY_LIMIT:
        return xzx_user_data_set_key_dut_enable(value[0]) ? USPP_OK : USPP_ERR_FAIL;
    case USPP_PROP_MIC_PATH:
        // Single mic build: the normal path already is the talk mic (CH0). FF1 and VPU are not configured.
        if (value[0] > 1) {
            return USPP_ERR_UNSUPPORTED;
        }
        s_mic_path = value[0];
        return USPP_OK;
    case USPP_PROP_SN:
        return xzx_factory_data_set_sn(value) ? USPP_OK : USPP_ERR_FAIL;
    case USPP_PROP_CAP_CLEAR:
        xzx_cap_clear_start();
        return USPP_OK;
    case USPP_PROP_CAP_DIFF:
        return xzx_cap_diff_start() ? USPP_OK : USPP_ERR_BUSY;
    case USPP_PROP_EQ_BYPASS:
        s_eq_bypass = value[0];
        return USPP_OK;
    case USPP_PROP_PWR_KEY_TEST:
        if (value[0]) {
            xzx_key_test_start();
        } else {
            xzx_key_test_stop();
        }
        return USPP_OK;
    default:
        return USPP_ERR_UNSUPPORTED;    // USPP_PROP_TX_ALGO_BYPASS until the algo is integrated
    }
}

static bool ops_test_mode_supported(uint8_t mode)
{
#ifndef SINGLE_WIRE_UART_PMU
    if (mode == USPP_TEST_MODE_SINGLE_LINE_DLD) {
        return false;                   // needs single_wire_upgrade=1
    }
#endif
    return true;
}

static const uspp_ops_t s_ops = {
    .side = xzx_side_get,
    .busy = ops_busy,
    .fw_version = ops_fw_version,
    .build_date = ops_build_date,
    .bt_addr = ops_bt_addr,
    .bt_name = bt_get_local_name,
    .factory_mode = ops_factory_mode,
    .prop_get = ops_prop_get,
    .prop_set = ops_prop_set,
    .test_mode_supported = ops_test_mode_supported,
    .schedule = ops_schedule,
};

/*---------------------------------- glue ----------------------------------*/

extern "C" uint32_t uspp_crc32(const uint8_t *data, uint32_t len)
{
    return crc32_c(0, data, len);
}

static void on_frame(const uspp_frame_t *frame, void *ctx)
{
    uint32_t len = uspp_cmd_handle(frame, s_tx);

    TRACE(0, "[USPP] type=%02x seq=%d cmd=%04x len=%d -> %d bytes, status=%d", frame->type, frame->seq,
          frame->cmd, frame->len, len, len ? s_tx[USPP_HDR_LEN] : 0);
    if (len) {
        uspp_spp_send(s_tx, (uint16_t)len);
    }
}

static void on_spp_opened(void)
{
    uspp_parser_reset(&s_parser);
    if (uspp_factory_mode_is_on()) {
        set_visible(false);
    }
}

static void on_spp_closed(void)
{
    uspp_parser_reset(&s_parser);
    xzx_key_test_stop();
    restore_audio_path();
    if (uspp_factory_mode_is_on() && s_action == USPP_ACT_NONE) {
        set_visible(true);
    }
}

static void on_spp_received(const uint8_t *data, uint32_t len)
{
    uspp_parser_feed(&s_parser, TICKS_TO_MS(hal_sys_timer_get()), data, len, on_frame, NULL);
}

static const uspp_spp_cb_t s_spp_cb = {
    .opened = on_spp_opened,
    .closed = on_spp_closed,
    .received = on_spp_received,
};

bool xzx_eq_bypass_is_on(void)
{
    return s_eq_bypass;
}

void xzx_factory_init(void)
{
    xzx_flash_data_init();
    s_action_timer = osTimerCreate(osTimer(USPP_ACTION_TIMER), osTimerOnce, NULL);
    uspp_cmd_init(&s_ops);
    uspp_spp_init(&s_spp_cb);
    TRACE(0, "[USPP] ready, side=%d", xzx_side_get());
}
