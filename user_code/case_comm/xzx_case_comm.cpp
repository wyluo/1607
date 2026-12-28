#include <string.h>
#include "cmsis_os.h"
#include "plat_types.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_bootmode.h"
#include "pmu.h"
#include "apps.h"
#include "app_battery.h"
#include "besbt.h"
#include "bluetooth_bt_api.h"
#include "bt_tws_types.h"
#include "bta_bt_api.h"
#include "bta_tws_ux_api.h"
#include "factory_section.h"
#include "nvrecord_env.h"
#include "nvrecord_extension.h"
#include "nvrecord_ble.h"
#include "nvrecord_bt.h"
#include "app_ibrt_nvrecord.h"     // needs nvrecord_bt.h
#include "ota_control.h"
#include "communication_svr.h"
#include "xzx_side.h"
#ifdef XZX_SPP_FACTORY
#include "xzx_flash_data.h"
#endif
#include "xzx_case_proto.h"
#include "xzx_case_comm.h"

#define ACTION_DELAY_MS         300     // the reply takes about 2 ms at 115200

static case_action_t s_action;          // delayed action that is waiting, the last one before a reset

static uint8_t ops_battery(void)
{
    uint8_t level = 0;

    app_battery_get_info(NULL, &level, NULL);
    return level;
}

static void ops_local_addr(uint8_t addr[6])
{
    factory_section_original_btaddr_get(addr);
}

static void ops_peer_addr(uint8_t addr[6])
{
    const uint8_t *peer = nv_record_get_ibrt_peer_addr();

    if (peer) {
        memcpy(addr, peer, 6);
    } else {
        memset(addr, 0, 6);
    }
}

// Pairing first: with two phones it can be on while one is connected, the phone count tells the rest
static uint8_t ops_state(void)
{
    bt_bdaddr_t addrs[BT_DEVICE_NUM] = {};
    uint8_t num = bta_tws_find_all_local_bt_device(addrs);
    uint8_t count = 0;
    bool reconnecting = false;
    uint8_t state;

    for (uint8_t i = 0; i < num && i < BT_DEVICE_NUM; i++) {
        bool paging = false;
        bool page_left = false;

        // The TWS slave has no ACL link to the phone, only the IBRT one
        if (bta_bt_acl_is_connected(&addrs[i]) || bta_tws_get_ibrt_role(&addrs[i]) != BT_IBRT_UNKNOWN) {
            count++;
            continue;
        }
        bta_tws_get_page_status(&addrs[i], &paging, &page_left);
        reconnecting = reconnecting || paging || page_left;
    }

    if (bta_tws_is_pairing_mode_enabled()) {
        state = CASE_STATE_PAIRING;
    } else if (count) {
        state = CASE_STATE_CONNECTED;
    } else if (reconnecting) {
        state = CASE_STATE_RECONNECTING;
    } else {
        state = CASE_STATE_IDLE;
    }
    return (uint8_t)(count << 4) | state;
}

static uint8_t ops_role(void)
{
    return bta_tws_get_ui_role();
}

static bool ops_busy(void)
{
    bool ota = ota_is_in_progress();

    if (ota || s_action != CASE_ACT_NONE) {
        TRACE(0, "[CASE] refused, ota=%d action=%d", ota, s_action);
        return true;
    }
    return false;
}

// Right = master, left = slave: same rule as app_ibrt_initialize_nv_role_callback() at boot
static void ops_save_peer(const uint8_t addr[6])
{
    bt_bdaddr_t peer;

    memcpy(peer.address, addr, 6);
    TRACE(0, "[CASE] new peer address");
    DUMP8("%02x ", addr, 6);
    nv_record_update_ibrt_info(xzx_side_get() == XZX_SIDE_RIGHT ? BT_IBRT_MASTER : BT_IBRT_SLAVE, &peer);
}

static void ops_send(const uint8_t *data, uint8_t len)
{
    communication_send_buf((uint8_t *)data, len);
}

/*---------------------------------- actions ----------------------------------*/

static void open_box(void)
{
    // Again while it is open would only restart the reconnection
    if (bta_tws_get_box_state(false) != BTA_TWS_IN_BOX_OPEN) {
        bta_tws_box_event_entry(BTA_TWS_OPEN);
    }
}

static void close_box(void)
{
    if (bta_tws_get_box_state(false) == BTA_TWS_IN_BOX_CLOSED) {
        return;
    }
    if (bta_tws_is_pairing_mode_enabled()) {
        bta_tws_enable_pairing_mode(false);
    }
    bta_tws_box_event_entry(BTA_TWS_CLOSE);
}

static void enter_pairing(void)
{
    open_box();
    if (!bta_tws_is_pairing_mode_enabled()) {
        bta_tws_enable_pairing_mode(true);
    }
}

// The peer earbud stays paired, as with FACTORY_RESET scope 2 over SPP. Volumes are kept per phone.
static void factory_reset(void)
{
    app_ibrt_nvrecord_delete_all_mobile_record();
    nv_record_ble_delete_all_entry();
    nv_record_update_runtime_userdata();
#ifdef XZX_SPP_FACTORY
    xzx_user_data_reset();
#endif
}

static void run_delayed_action(void)
{
    TRACE(0, "[CASE] action %d", s_action);
    switch (s_action) {
    case CASE_ACT_FACTORY_RESET:
        factory_reset();
        // FALLTHROUGH
    case CASE_ACT_RESTART:
        // The normal power on flow reports box open, which connects the stored peer
        nv_record_flash_flush();
        app_reset();
        break;
    case CASE_ACT_SHIP_MODE:
        pmu_shipment_mode_enable(true);
        // FALLTHROUGH
    case CASE_ACT_POWER_OFF:
        app_shutdown();
        break;
    case CASE_ACT_DUT:
        app_enter_signalingtest_mode();
        break;
    case CASE_ACT_SINGLE:
        hal_sw_bootmode_set(HAL_SW_BOOTMODE_CUSTOM_OP1_AFTER_REBOOT);   // app_bta_bootmode_handler()
        app_reset();
        break;
    default:
        break;
    }
}

static void action_timer_handler(void const *param)
{
    app_bt_call_func_in_app_thread(0, 0, 0, 0, (uint32_t)run_delayed_action);
}
osTimerDef(XZX_CASE_ACTION_TIMER, action_timer_handler);
static osTimerId s_action_timer;

static void ops_action(case_action_t act)
{
    switch (act) {
    case CASE_ACT_OPEN_BOX:
        open_box();
        break;
    case CASE_ACT_CLOSE_BOX:
        close_box();
        break;
    case CASE_ACT_PAIRING:
        enter_pairing();
        break;
    default:
        s_action = act;
        osTimerStart(s_action_timer, ACTION_DELAY_MS);
        break;
    }
}

/*---------------------------------- glue ----------------------------------*/

static case_ops_t s_ops = {
    .right = false,
    .battery = ops_battery,
    .local_addr = ops_local_addr,
    .peer_addr = ops_peer_addr,
    .state = ops_state,
    .role = ops_role,
    .busy = ops_busy,
    .save_peer = ops_save_peer,
    .send = ops_send,
    .action = ops_action,
};

static_assert(CASE_FRAME_MAX <= 4 * sizeof(uint32_t), "a frame must fit in the message parameters");

// App thread
static void handle_frame(uint32_t p0, uint32_t p1, uint32_t p2, uint32_t p3)
{
    uint32_t words[4] = {p0, p1, p2, p3};
    const uint8_t *f = (const uint8_t *)words;

    TRACE(0, "[CASE] type=%02x cmd=%02x case_bat=%d charging=%d data=%02x %02x %02x", f[1], f[3], f[4] & 0x7F,
          f[4] >> 7, f[5], f[6], f[7]);
    case_proto_handle(f);
}

// communication_server thread: the flash, the BT state and the restart belong to the app thread
static void on_frame(const uint8_t *frame, uint8_t len)
{
    uint32_t words[4] = {0};

    memcpy(words, frame, len);
    app_bt_call_func_in_app_thread(words[0], words[1], words[2], words[3], (uint32_t)handle_frame);
}

static void on_received(uint8_t *buf, uint8_t len)
{
    case_proto_feed(TICKS_TO_MS(hal_sys_timer_get()), buf, len, on_frame);
}

void xzx_case_comm_init(void)
{
    s_ops.right = (xzx_side_get() == XZX_SIDE_RIGHT);
    s_action_timer = osTimerCreate(osTimer(XZX_CASE_ACTION_TIMER), osTimerOnce, NULL);
    case_proto_init(&s_ops);
    communication_receive_register_callback(on_received);
    communication_init();
    TRACE(0, "[CASE] ready, side=%s", s_ops.right ? "R" : "L");
}
