#ifndef __APP_PRODUCT_UI_API_H__
#define __APP_PRODUCT_UI_API_H__

typedef enum
{
    BTA_WMIC_ACL_DISCONNECTED              = 0,
    BTA_WMIC_ACL_CONNECTING                = 1,
    BTA_WMIC_ACL_CONNECTING_CANCELED       = 2,
    BTA_WMIC_ACL_CONNECTING_FAILURE        = 3,
    BTA_WMIC_ACL_RAW_CONNECTED             = 4,
    BTA_WMIC_ACL_CONNECTED                 = 5,
    BTA_WMIC_ACL_PROFILES_CONNECTED        = 6,
    BTA_WMIC_ACL_AUTH_COMPLETE             = 7,
    BTA_WMIC_ACL_DISCONNECTING             = 8,
    BTA_WMIC_ACL_SIMPLE_PIARING_COMPLETE   = 9,
    BTA_WMIC_ACL_UNKNOWN                   = 10,
} bta_wmic_bt_link_event_t;

typedef struct {
    void (*bta_wmic_pairing_mode_entry_cb)();
    void (*bta_wmic_pairing_mode_exit_cb)();
    void (*bta_link_state_changed_cb)(const bt_bdaddr_t *addr, bta_wmic_bt_link_event_t event, uint8_t reason);
} bta_wmic_status_changed_cb_t;

void app_product_ui_init(void);

void app_product_ui_enter_pairing(void);

void app_product_ui_exit_pairing(void);

void app_product_ui_enable_pscan(void);

void app_product_ui_disable_pscan(void);

void app_product_ui_reconnect_device(const bt_bdaddr_t *addr);

void app_product_ui_disconnect_device(const bt_bdaddr_t *addr);

void app_product_ui_lea_enter_pairing(void);

void app_product_ui_lea_exit_pairing(void);

void app_product_ui_lea_reconnect(ble_bdaddr_t *addr);

void app_product_ui_lea_disconnect(ble_bdaddr_t *addr);

void app_product_ui_register_link_status_callback(bta_wmic_status_changed_cb_t *cb);

bool app_product_ui_register_bt_conn_req_callback(const bt_bdaddr_t *addr);

#endif /* #ifndef __APP_PRODUCT_UI_API_H__ */
