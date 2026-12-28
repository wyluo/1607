#include <string.h>
#include "hal_trace.h"
#include "bta_ble_api.h"
#include "bta_bt_api.h"
#include "bta_tws_ux_api.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
#include "xzx_ble_adv.h"

#define ADV_ACTIVITY            BT_BLE_GAP_ADV_ACTIVITY_USER_0
#define ADV_INTERVAL_MS         100
#define ADV_LEGACY_MAX          31
#ifdef XZX_BLE_ADV_PUBLIC
#define ADV_ADDR_TYPE           BT_BLE_GAP_ADV_PUBLIC_STATIC
#else
#define ADV_ADDR_TYPE           BT_BLE_GAP_ADV_RPA
#endif
#define ADV_TX_PWR_IDX          4       // highest level, same as app_ble_swift.cpp

#define AD_TYPE_FLAGS           0x01
#define AD_TYPE_UUID128_ALL     0x07
#define AD_TYPE_NAME_SHORT      0x08
#define AD_TYPE_NAME_FULL       0x09
#define AD_FLAGS                0x0A    // LE general discoverable, LE + BR/EDR controller

#define UUID128_LEN             16
#define TOTA_UUID_BYTE          0x86    // ble_tota_service_uuid_le in app_ble_tota.cpp

static uint8_t build_adv_data(uint8_t *buf)
{
    uint8_t len = 0;

    buf[len++] = 2;
    buf[len++] = AD_TYPE_FLAGS;
    buf[len++] = AD_FLAGS;
    buf[len++] = 1 + UUID128_LEN;
    buf[len++] = AD_TYPE_UUID128_ALL;
    memset(&buf[len], TOTA_UUID_BYTE, UUID128_LEN);
    return len + UUID128_LEN;
}

// The UUID leaves no room for the name in the advertising data
static uint8_t build_scan_rsp(uint8_t *buf, const char *name)
{
    size_t full = strlen(name);
    size_t len = full;

    if (len == 0) {
        return 0;
    }
    if (len > ADV_LEGACY_MAX - 2) {
        len = ADV_LEGACY_MAX - 2;
        while (len > 0 && ((uint8_t)name[len] & 0xC0) == 0x80) {    // do not split a UTF-8 character
            len--;
        }
    }
    buf[0] = 1 + len;
    buf[1] = (len == full) ? AD_TYPE_NAME_FULL : AD_TYPE_NAME_SHORT;
    memcpy(&buf[2], name, len);
    return 2 + len;
}

// Only one ear advertises while TWS is connected: the UI master, which also controls the OTA.
// A single ear always does. The stack stops and restarts it around connections, and
// bes_ble_gap_force_switch_adv() (factory mode) still switches it off.
static void adv_refresh(void)
{
    uint8_t adv_data[ADV_LEGACY_MAX];
    uint8_t scan_rsp[ADV_LEGACY_MAX];
    bt_ble_gap_cus_adv_param_t param;
    const char *name = bt_get_local_name();
    bta_tws_sync_state_t tws = bta_tws_get_sync_state();
    bt_ui_role_t role = bta_tws_get_ui_role();

    if (tws != BTA_TWS_DISCONNECTED && role == BT_IBRT_SLAVE) {
        TRACE(0, "[XZX_ADV] off, tws=%d role=%d", tws, role);
        bta_ble_custom_adv_stop(ADV_ACTIVITY);
        return;
    }

    memset(&param, 0, sizeof(param));
    param.actv_user = ADV_ACTIVITY;
    param.adv_user = BT_BLE_GAP_ADV_USER_OTA;
    param.own_addr_type = ADV_ADDR_TYPE;
    param.adv_interval_ms = ADV_INTERVAL_MS;
    param.adv_type = BT_GAP_ADV_TYPE_UNDIRECT;
    param.adv_mode = BT_GAP_ADV_MODE_LEGACY;
    param.tx_power_dbm = btdrv_reg_op_txpwr_idx_to_rssidbm(ADV_TX_PWR_IDX);
    param.adv_data = adv_data;
    param.adv_data_size = build_adv_data(adv_data);
    param.scan_rsp_data = scan_rsp;
    param.scan_rsp_data_size = build_scan_rsp(scan_rsp, name);

    TRACE(0, "[XZX_ADV] on, tws=%d role=%d addr_type=%d pwr=%d name=%s", tws, role,
          param.own_addr_type, param.tx_power_dbm, name);
    // The data is copied before write_info returns
    bta_ble_custom_adv_write_info(&param);
    bta_ble_custom_adv_start(ADV_ACTIVITY);
}

static void tws_state_changed(bta_tws_sync_state_t state, uint8_t reason)
{
    adv_refresh();
}

static void ui_role_changed(bt_ui_role_t role, bool reached)
{
    adv_refresh();
}

void xzx_ble_adv_init(void)
{
    bta_tws_ui_state_changed_t hooks;

    memset(&hooks, 0, sizeof(hooks));
    hooks.tws_sync_state_changed = tws_state_changed;
    hooks.ui_role_switch_state_changed = ui_role_changed;
    bta_tws_register_ui_state_changed_hook(BTA_TWS_UX_USER_CUSTOMER, &hooks);
    adv_refresh();
}
