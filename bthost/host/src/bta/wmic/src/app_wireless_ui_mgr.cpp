#include <string.h>
#include "app_wireless_ui_mgr.h"
#include "app_wireless_ipscan_mgr.h"
#include "bthost_logger.h"
#include "bluetooth_bt_api.h"
#include "bts_bt_conn.h"
#include "bts_bt_callback_handler.h"
#include "bts_core_if.h"
#include "app_product_ui_api.h"
#include "app_ibrt_nvrecord.h"
#include "bluetooth_nv_mgr.h"
#if BLE_AUDIO_ENABLED
#include "nvrecord_ble.h"
#include "bt_svc_lea_gap.h"
#include "ble_audio_core_api.h"
#endif

#define MAX_MGR_STATUS_HOOK_LIST_SIZE       (5)
#define DEVICE_MGR_MAX_NUM                  (BT_DEVICE_NUM + 2)

typedef enum {
    APP_DEV_NONE = 0,
    APP_DEV_BT = 0x01,
    APP_DEV_LEA = 0x02, //CIS connection link
    APP_DEV_BT_AND_LEA = 0x03, //BT connection link + CIS connection link
    APP_DEV_LINK_MAX,
} app_dev_mgr_link_type_t;

typedef enum {
    WIRELESS_DEV_BT_DISCONNECTED = 0,
    WIRELESS_DEV_BT_DISCONNECTING,
    WIRELESS_DEV_BT_RELOAD_INSTANCE,
    WIRELESS_DEV_BT_CONNECTING,
    WIRELESS_DEV_BT_PHONE_CONN_REQ,
    WIRELESS_DEV_BT_CONNECTED,
    WIRELESS_DEV_BT_ACL_CONNECTED,
    WIRELESS_DEV_BT_MAX_STATE,
} app_dev_mgr_bt_state_t;

typedef enum {
    WIRELESS_DEV_LEA_DISCONNECTED = 0,
    WIRELESS_DEV_LEA_DISCONNECTING,
    WIRELESS_DEV_LEA_RELOAD_INSTANCE,
    WIRELESS_DEV_LEA_ADD_WHITE_LIST,
    WIRELESS_DEV_LEA_CONNECTED,
    WIRELESS_DEV_LEA_MAX_STATE,
} app_dev_mgr_lea_state_t;

typedef enum {
    APP_DEV_POLICY_NONE = 0,
    APP_DEV_POLICY_LEA_START,
    APP_DEV_POLICY_LEA_RELOAD_INSTANCE = APP_DEV_POLICY_LEA_START,
    APP_DEV_POLICY_LEA_ADD_WHITE_LIST,
    APP_DEV_POLICY_LEA_CONNECTED,
    APP_DEV_POLICY_LEA_DISCONNECTED,
    APP_DEV_POLICY_LEA_END,

    APP_DEV_POLICY_BT_START = 0x10,
    APP_DEV_POLICY_BT_RELOAD_INSTANCE = APP_DEV_POLICY_BT_START,
    APP_DEV_POLICY_BT_CONN_REQ,
    APP_DEV_POLICY_BT_RECONNECTING,
    APP_DEV_POLICY_BT_CONNECTING_FAIL,
    APP_DEV_POLICY_BT_CONNECTED,
    APP_DEV_POLICY_BT_DISCONNECTED,
    APP_DEV_POLICY_BT_END,

    APP_DEV_POLICY_OTHER_START   = 0x40,
    APP_DEV_POLICY_RELOAD_COMPLETE = APP_DEV_POLICY_OTHER_START,
    APP_DEV_POLICY_TWS_CONNECTED,
    APP_DEV_POLICY_OTHER_END
} app_dev_mgr_policy_type_t;

typedef enum {
    APP_DEV_SYNC_CONN_STATE = 0,
    APP_DEV_SYNC_DISCONNECT,
    APP_DEV_SYNC_ADV_LIST,
    APP_DEV_SYNC_TRIGGER_ADV_EVT,
    APP_DEV_SYNC_RSP,
} app_dev_mgr_cmd_type_t;

typedef struct {
    bta_wmic_status_changed_cb_t *elements[MAX_MGR_STATUS_HOOK_LIST_SIZE];
    int size;
} wireless_mgr_status_hook_list_t;

typedef struct
{
    struct co_list_node node;
    bool                used;
    bool                is_lea_device;
    uint8_t             device_id;
    uint8_t             le_conidx;
    uint8_t             mobile_state;
    uint8_t             lea_state;
    uint8_t             local_conn_state;
    bt_bdaddr_t         address;
    uint8_t             addr_type;
} app_dev_mgr_dev_ctx_t;

typedef struct
{
    uint8_t                               multipoint_mode;
    bool                                  connected_max_num_allow_new_connect;
    struct co_list_node                   devices_list;
    app_wireless_config_t                 wireless_config;
    wireless_mgr_status_hook_list_t       wireless_mgr_state_hooks;
    app_dev_mgr_dev_ctx_t                 devices_ctx[DEVICE_MGR_MAX_NUM];
    bool (*bt_conn_req_cb)(const bt_bdaddr_t *addr); 
} wireless_mgr_ctxt_t;

static wireless_mgr_ctxt_t wireless_conn_mgr;

static bool app_wireless_mgr_free_device(const bt_bdaddr_t * addr);
static bool app_wireless_mgr_update_bt_state(uint8_t state, bt_bdaddr_t *addr, uint8_t device_id);
app_dev_mgr_dev_ctx_t *app_wireless_mgr_update_le_state(uint8_t state, ble_bdaddr_t *ble_addr, uint8_t conidx);

static inline wireless_mgr_ctxt_t *app_wireless_ui_info_ctx()
{
    return &wireless_conn_mgr;
}

app_wireless_config_t *app_wireless_get_config()
{
    return &wireless_conn_mgr.wireless_config;
}

void app_product_ui_register_link_status_callback(bta_wmic_status_changed_cb_t *cb)
{
    auto hook_list = &app_wireless_ui_info_ctx()->wireless_mgr_state_hooks;

    if (cb == nullptr) {
        LOG_I("Warning:input null pointer");
        return;
    }

    if (hook_list->size < MAX_MGR_STATUS_HOOK_LIST_SIZE) {
        hook_list->elements[hook_list->size] = cb;
        hook_list->size ++;
    }
}

void app_wireless_mgr_pairing_mode_entry_hook()
{
    auto hook_list = &app_wireless_ui_info_ctx()->wireless_mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->bta_wmic_pairing_mode_entry_cb;
        if (fn != nullptr) {
            fn();
        }
    }
}

void app_wireless_mgr_pairing_mode_exit_hook()
{
    auto hook_list = &app_wireless_ui_info_ctx()->wireless_mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->bta_wmic_pairing_mode_exit_cb;
        if (fn != nullptr) {
            fn();
        }
    }
}

void app_wireless_mgr_bt_link_state_changed_hook(const bt_bdaddr_t *addr,
             bta_wmic_bt_link_event_t event, uint8_t reason)
{
    auto hook_list = &app_wireless_ui_info_ctx()->wireless_mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->bta_link_state_changed_cb;
        if (fn != nullptr) {
            fn(addr, event, reason);
        }
    }
}

static void app_wireless_mgr_release_device(app_dev_mgr_dev_ctx_t *disconnect_device)
{
    uint8_t null_addr[BTIF_BD_ADDR_SIZE] = {0};

    if (!disconnect_device)
    {
        return;
    }
    if (memcmp((uint8_t *)&disconnect_device->address, (uint8_t *)&null_addr[0], BTIF_BD_ADDR_SIZE) == 0)
    {
        return;
    }

    // Ask the master to make the decision
    LOG_I("app_ui_dev:select release addr=%02x:%02x:*:*:*:%02x", disconnect_device->address.address[0],
                                        disconnect_device->address.address[1],
                                        disconnect_device->address.address[5]);
    LOG_I("app_ui_dev:select release state=%d %d!", disconnect_device->mobile_state,
                                        disconnect_device->lea_state);

    if ((disconnect_device->mobile_state == WIRELESS_DEV_BT_PHONE_CONN_REQ && bts_bt_conn_dev_acl_link_connected(&disconnect_device->address)) ||
        (disconnect_device->mobile_state == WIRELESS_DEV_BT_CONNECTED))
    {
        app_wireless_mgr_update_bt_state(WIRELESS_DEV_BT_DISCONNECTING, &disconnect_device->address, DEVICE_INVALID_ID);
        app_tws_ibrt_disconnect_mobile(&disconnect_device->address);
    }
    else if (disconnect_device->mobile_state == WIRELESS_DEV_BT_CONNECTING)
    {
        //cancle connecting and destory
        LOG_I("app_ui_dev:master release addr");
        bts_bt_conn_dev_cancel_create_connection(&disconnect_device->address);
        app_tws_ibrt_disconnect_mobile(&disconnect_device->address);
        app_wireless_mgr_free_device(&disconnect_device->address);
    }
    else if (disconnect_device->mobile_state == WIRELESS_DEV_BT_RELOAD_INSTANCE)
    {
        app_wireless_mgr_update_bt_state(WIRELESS_DEV_BT_DISCONNECTED, &disconnect_device->address, DEVICE_INVALID_ID);
        app_tws_ibrt_disconnect_mobile(&disconnect_device->address);
    }

#if BLE_AUDIO_ENABLED
    if (disconnect_device->lea_state == WIRELESS_DEV_LEA_RELOAD_INSTANCE)
    {
        app_wireless_mgr_update_le_state(WIRELESS_DEV_LEA_DISCONNECTED, (ble_bdaddr_t *)&disconnect_device->address, DEVICE_INVALID_ID);
    }
    else if (disconnect_device->lea_state == WIRELESS_DEV_LEA_CONNECTED)
    {
        bes_ble_gap_disconnect_by_addr((ble_bdaddr_t *)&disconnect_device->address);
        app_wireless_mgr_free_device(&disconnect_device->address);
    }
#endif

    if ((disconnect_device->mobile_state == WIRELESS_DEV_BT_DISCONNECTED) &&
        (disconnect_device->lea_state == WIRELESS_DEV_LEA_DISCONNECTED))
    {
        app_wireless_mgr_free_device(&disconnect_device->address);
    }
}

static app_dev_mgr_dev_ctx_t *app_dev_mgr_add_new_device(bt_bdaddr_t *bt_addr)
{
    wireless_mgr_ctxt_t *devices_info = app_wireless_ui_info_ctx();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    app_dev_mgr_dev_ctx_t *device = NULL;
    app_dev_mgr_dev_ctx_t *p_devices_ctx = NULL;
    uint8 index = 0;
    if (!bt_addr)
    {
        return NULL;
    }
    for (index = 0; index < DEVICE_MGR_MAX_NUM; index++)
    {
        p_devices_ctx = &devices_info->devices_ctx[index];
        if (p_devices_ctx->used == 0)
        {
            break;
        }
    }

    if (index == DEVICE_MGR_MAX_NUM)
    {
        p_devices_ctx = NULL;
        colist_iterate_safe(p, n, &devices_info->devices_list)
        {
            p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
            if (p_dev->mobile_state == WIRELESS_DEV_BT_DISCONNECTED && \
                p_dev->lea_state == WIRELESS_DEV_LEA_DISCONNECTED)
            {
                p_devices_ctx = p_dev;
            }
        }
        RUNTIME_ASSERT(p_devices_ctx, "app_ui_dev:add new device failed");
        app_wireless_mgr_release_device(p_devices_ctx);
    }

    LOG_I("app_ui_dev:add new device:%p index=%d addr=%02x:%02x:*:*:*:%02x node=%p",
                            device, index, bt_addr->address[0],
                            bt_addr->address[1], bt_addr->address[5], p_devices_ctx);
    device = p_devices_ctx;
    memset(device, 0, sizeof(app_dev_mgr_dev_ctx_t));
    device->used = 1;
    memcpy(&device->address, bt_addr, sizeof(bt_bdaddr_t));
    device->device_id = DEVICE_INVALID_ID;
    device->le_conidx = DEVICE_INVALID_ID;
    device->mobile_state = WIRELESS_DEV_BT_DISCONNECTED;
    device->lea_state = WIRELESS_DEV_LEA_DISCONNECTED;
    return device;
}

static app_dev_mgr_dev_ctx_t *app_wireless_dev_mgr_find_device(const bt_bdaddr_t *addr)
{
    wireless_mgr_ctxt_t *devices_info = app_wireless_ui_info_ctx();
    app_dev_mgr_dev_ctx_t *p_device = NULL;
    app_dev_mgr_dev_ctx_t *p_device_temp = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    if (!addr)
    {
        return NULL;
    }
    colist_iterate_safe(p, n, &devices_info->devices_list)
    {
        p_device_temp = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if (p_device_temp != NULL && (memcmp((uint8_t *)addr, (uint8_t *)&p_device_temp->address, sizeof(bt_bdaddr_t)) == 0))
        {
            p_device = p_device_temp;
            break;
        }
    }
    if (!p_device)
    {
        LOG_I("dev_mgr:cant find dev addr=%02x:%02x:*:*:*:%02x", addr->address[0], addr->address[1], addr->address[5]);
    }
    return p_device;
}

static bool app_wireless_mgr_free_device(const bt_bdaddr_t * addr)
{
    bool ret = false;
    app_dev_mgr_dev_ctx_t *device = app_wireless_dev_mgr_find_device(addr);
    LOG_I("app_ui_dev:free device:%p addr=%02x:%02x:*:*:*:%02x",
                            device, addr->address[0],
                            addr->address[1], addr->address[5]);
    if (device)
    {
        colist_delete(&device->node);
        memset(device, 0, sizeof(app_dev_mgr_dev_ctx_t));
        device->used = 0;
        device->device_id = DEVICE_INVALID_ID;
        device->le_conidx = DEVICE_INVALID_ID;
        device->mobile_state = WIRELESS_DEV_BT_DISCONNECTED;
        device->lea_state = WIRELESS_DEV_LEA_DISCONNECTED;
        ret = true;
    }
    return ret;
}

static bool app_wireless_mgr_update_bt_state(uint8_t state, bt_bdaddr_t *addr, uint8_t device_id)
{
    wireless_mgr_ctxt_t *devices_info = app_wireless_ui_info_ctx();
    app_dev_mgr_dev_ctx_t *p_device = NULL;

    p_device = app_wireless_dev_mgr_find_device(addr);

    if (!p_device && ((state == WIRELESS_DEV_BT_DISCONNECTED) || (state == WIRELESS_DEV_BT_DISCONNECTING)))
    {
        return false;
    }

    if (!p_device)
    {
        p_device = app_dev_mgr_add_new_device(addr);
        if (!p_device)
        {
            LOG_D("warning device info malloc fail!");
            return false;
        }
        colist_addto_tail(&p_device->node, &devices_info->devices_list);
    }

    if (p_device->mobile_state == state)
    {
        return p_device;
    }
    if ((state == WIRELESS_DEV_BT_RELOAD_INSTANCE) && (p_device->mobile_state > WIRELESS_DEV_BT_RELOAD_INSTANCE))
    {
        return false;
    }
    if ((state == WIRELESS_DEV_BT_CONNECTED) && (p_device->lea_state < WIRELESS_DEV_LEA_CONNECTED))
    {
        colist_delete(&p_device->node);
        colist_addto_head(&p_device->node, &devices_info->devices_list);
    }
    p_device->device_id = device_id;
    p_device->mobile_state = state;

    return true;
}

app_dev_mgr_dev_ctx_t *app_wireless_mgr_update_le_state(uint8_t state, ble_bdaddr_t *ble_addr, uint8_t conidx)
{
    wireless_mgr_ctxt_t *devices_info = app_wireless_ui_info_ctx();
    app_dev_mgr_dev_ctx_t *p_device = NULL;

    p_device = app_wireless_dev_mgr_find_device((bt_bdaddr_t *)ble_addr);

    if (!p_device && (state == WIRELESS_DEV_LEA_DISCONNECTED))
    {
        return NULL;
    }

    if (!p_device)
    {
        p_device = app_dev_mgr_add_new_device((bt_bdaddr_t *)ble_addr);
        if (!p_device)
        {
            LOG_D("warning device info malloc fail!");
            return NULL;
        }
        colist_addto_tail(&p_device->node, &devices_info->devices_list);
    }
    if (p_device->lea_state == state)
    {
        return p_device;
    }
    if ((state == WIRELESS_DEV_LEA_RELOAD_INSTANCE) && (p_device->lea_state > WIRELESS_DEV_LEA_RELOAD_INSTANCE))
    {
        return p_device;
    }
    if ((state == WIRELESS_DEV_LEA_CONNECTED) && (p_device->mobile_state < WIRELESS_DEV_BT_CONNECTED))
    {
        colist_delete(&p_device->node);
        colist_addto_head(&p_device->node, &devices_info->devices_list);
    }
    p_device->le_conidx = conidx;
    p_device->lea_state = state;
    p_device->addr_type = ble_addr->addr_type;
    LOG_I("app_dev_mgr:updata device lea state node=%p conidx=%d", p_device, conidx);
    return p_device;
}

uint8_t app_wireless_mgr_get_connected_state_by_addr(const bt_bdaddr_t *addr)
{
    wireless_mgr_ctxt_t *devices_info = app_wireless_ui_info_ctx();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    uint8_t state = 0;
    if (!addr)
    {
        return 0;
    }
    colist_iterate_safe(p, n, &devices_info->devices_list)
    {
        if (!p)
        {
            break;
        }
        p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if ((p_dev->mobile_state == WIRELESS_DEV_BT_PHONE_CONN_REQ) ||
                (p_dev->mobile_state >= WIRELESS_DEV_BT_CONNECTED))
        {
            state |= APP_DEV_BT;
        }

        if (p_dev->lea_state == WIRELESS_DEV_LEA_CONNECTED)
        {
            state  |= APP_DEV_LEA;
        }

        if (state && (memcmp((uint8_t *)&p_dev->address, (uint8_t *)addr, sizeof(bt_bdaddr_t)) == 0))
        {
            break;
        }
        state = 0;
    }
    return state;
}

uint8_t app_wireless_mgr_get_device_count(void)
{
    wireless_mgr_ctxt_t *devices_info = app_wireless_ui_info_ctx();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    uint8_t dev_count = 0;
    uint8_t state = 0;
    colist_iterate_safe(p, n, &devices_info->devices_list)
    {
        p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if ((p_dev->mobile_state == WIRELESS_DEV_BT_PHONE_CONN_REQ) ||
                (p_dev->mobile_state >= WIRELESS_DEV_BT_CONNECTED))
        {
            state |= APP_DEV_BT;
        }

        if (p_dev->lea_state == WIRELESS_DEV_LEA_CONNECTED)
        {
            state  |= APP_DEV_LEA;
        }

        if (state)
        {
            dev_count++;
            state = 0;
        }
    }
    return dev_count;
}

static bool app_wireless_bt_conn_req_policy_handle(const bt_bdaddr_t *addr)
{
    wireless_mgr_ctxt_t *devices_info = app_wireless_ui_info_ctx();
    uint8_t dev_count = app_wireless_mgr_get_device_count();
    uint8_t allow_count = devices_info->multipoint_mode;
    uint8_t dev_state = app_wireless_mgr_get_connected_state_by_addr(addr);

    if (dev_state == APP_DEV_BT) // connected new lea device
    {
        if (dev_count > allow_count)
        {
            if (!devices_info->connected_max_num_allow_new_connect)
            {
                app_wireless_mgr_free_device(addr);
                return false;
            }
            // disconnect_dev = app_dev_mgr_get_disconnect_dev_by_limite_num(dev_count,
            //          allow_count, new_dev_type, addr, APP_DEV_POLICY_BT_CONN_REQ);
            // app_wireless_mgr_release_device(disconnect_dev);
            return true;
        }
        else
        {
            return true;
        }
    }
    else
    {
        return true;
    }
}

static bool app_wireless_policy_evt_handle(app_dev_mgr_policy_type_t type,
                    const bt_bdaddr_t *addr, bool param0)
{
    bool ret = false;
    // app_dev_mgr_policy_handle_log(type, addr, param0);
    switch (type)
    {
        case APP_DEV_POLICY_NONE:
            break;
        case APP_DEV_POLICY_LEA_ADD_WHITE_LIST:
            break;
        case APP_DEV_POLICY_RELOAD_COMPLETE:
// #if BLE_AUDIO_ENABLED
//             bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_RELOAD_COMPLETE, NULL, 0);
// #endif
            break;
        case APP_DEV_POLICY_LEA_CONNECTED:
            // app_dev_mgr_lea_connected_policy_evt_handle(addr, param0);
            break;
        case APP_DEV_POLICY_LEA_DISCONNECTED:
        case APP_DEV_POLICY_LEA_RELOAD_INSTANCE:
            // app_dev_mgr_need_release_device_policy_evt_handle(addr, type);
            break;
        case APP_DEV_POLICY_BT_CONN_REQ:
            ret = app_wireless_bt_conn_req_policy_handle(addr);
            break;
        case APP_DEV_POLICY_BT_CONNECTED:
            break;
        case APP_DEV_POLICY_BT_RECONNECTING:
            break;
        case APP_DEV_POLICY_BT_RELOAD_INSTANCE:
        case APP_DEV_POLICY_BT_CONNECTING_FAIL:
        case APP_DEV_POLICY_BT_DISCONNECTED:
            break;

        default:
            break;
    }
    return ret;
}

void app_product_ui_register_bt_conn_req_callback(bool (*cb)(const bt_bdaddr_t *addr))
{
    app_wireless_ui_info_ctx()->bt_conn_req_cb = cb;
}

uint8_t app_product_ui_report_bt_conn_req(const bt_bdaddr_t *addr)
{
    uint8_t ret = 0xff;
    if (app_wireless_ui_info_ctx()->bt_conn_req_cb)
    {
        ret = app_wireless_ui_info_ctx()->bt_conn_req_cb(addr);
    }
    return ret;
}

static void app_wireless_acl_conn_req_rsp(bt_bdaddr_t *remote, bool accept, uint8_t reason)
{
    if(!accept) {
        app_wireless_mgr_update_bt_state(WIRELESS_DEV_BT_DISCONNECTED, remote, DEVICE_INVALID_ID);
    }
    btif_me_response_acl_conn_req(remote, accept, reason);
}

static bool app_wireless_incoming_conn_req_callback(bt_bdaddr_t *addr, uint8_t *cod)
{
    bool ret = false;
    uint8_t cust_ret = 0;

    LOG_I("Incoming device COD=[%02x:%02x:%02x]", cod[0], cod[1], cod[2]);

    app_wireless_mgr_update_bt_state(WIRELESS_DEV_BT_PHONE_CONN_REQ, addr, DEVICE_INVALID_ID);

    cust_ret = app_product_ui_report_bt_conn_req(addr);
    LOG_I("app_ui_dev:bt_conn_req ret= %d", ret);

    if (cust_ret == 0xff)
    {
        ret = app_wireless_policy_evt_handle(APP_DEV_POLICY_BT_CONN_REQ, addr, NULL);
    }
    else
    {
        ret = cust_ret;
    }
    LOG_I("app_ui_dev: %02x:%02x:*:*:*:%02x is_accepte=%d", addr->address[0], addr->address[1], addr->address[5], ret);

    if (!ret)
    {
        LOG_I("not devices mgr disallow");
        app_wireless_acl_conn_req_rsp(addr, false, BTIF_BEC_PERSONAL_DEVICE);
        return true;
    }

    if (app_wireless_in_pairing_mode()) {
        LOG_I("Phone incoming, in pairing mode");
        app_wireless_update_scan(SCAN_EV_EXIT_PAIRING);
    }

    return false;
}

void app_wireless_conn_req_handle_on_connection_complete(const bt_bdaddr_t *addr, uint8_t reason_code)
{

}

void app_wireless_connection_complete_callback(const bt_bdaddr_t* addr, uint8_t error_code)
{
    app_wireless_conn_req_handle_on_connection_complete(addr, error_code);
}

static void app_wireless_handle_mobile_connection_evt(void *pkt)
{
    ibrt_mobile_conn_state_event *mobile_acl_state = (ibrt_mobile_conn_state_event *)pkt;
    ibrt_conn_acl_state state = mobile_acl_state->state.acl_state;
    uint8_t reason_code = mobile_acl_state->state.bluetooth_reason_code;

    switch (state)
    {
        case BTA_WMIC_ACL_CONNECTING://APP_DEV__BT_OUTGONG
            break;
        case BTA_WMIC_ACL_CONNECTED:
        case BTA_WMIC_ACL_RAW_CONNECTED:
            app_wireless_mgr_update_bt_state(WIRELESS_DEV_BT_CONNECTED, &mobile_acl_state->addr, mobile_acl_state->device_id);
            break;
        case BTA_WMIC_ACL_DISCONNECTED:
            if (reason_code == BTIF_BEC_AUTHENTICATE_FAILURE || reason_code == BTIF_BEC_MISSING_KEY)
            {
                LOG_D("Bt disconnect with (auth failed/key missing), destroy and delete nv");
                bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_DISC_ERR_KEY,
                                                    mobile_acl_state->addr.address);
            }
            app_wireless_mgr_update_bt_state(WIRELESS_DEV_BT_DISCONNECTED, &mobile_acl_state->addr, DEVICE_INVALID_ID);
            break;
        case BTA_WMIC_ACL_CONNECTING_FAILURE:
            break;

        case BTA_WMIC_ACL_AUTH_COMPLETE:
            if (reason_code == BTIF_BEC_AUTHENTICATE_FAILURE)
            {
                LOG_I("Bt auth failed, destroy and delete nv");
                bts_bt_conn_dev_disconnect_acl_link(&mobile_acl_state->addr, NULL);
                bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_AUTHEN_FAILED,
                                                    mobile_acl_state->addr.address);
            }
#ifdef BT_DISC_ACL_AFTER_AUTH_KEY_MISSING
            else if (reason_code == BTIF_BEC_MISSING_KEY)
            {
                LOG_I("Bt auth key missing, destroy and delete nv");
                bts_bt_if_dev_disconnect_acl_link(&mobile_acl_state->addr);
                bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_AUTHEN_FAILED,
                                                    mobile_acl_state->addr.address);
            }
#endif
            break;
        case BTA_WMIC_ACL_SIMPLE_PIARING_COMPLETE:
            if (reason_code == BTIF_BEC_AUTHENTICATE_FAILURE || reason_code == BTIF_BEC_LMP_RESPONSE_TIMEOUT)
            {
                uint8_t disc_reason = (reason_code == BTIF_BEC_AUTHENTICATE_FAILURE) ? reason_code :
                BTIF_BEC_USER_TERMINATED;
                LOG_I("Bt pairing with (auth failed/timeout), destroy and delete nv");
                uint16_t connhdl = btif_me_get_acl_conn_handle(&mobile_acl_state->addr);
                btif_me_force_disconnect_link_with_reason(connhdl, disc_reason, TRUE);
                bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_PAIRING_FAILED,
                                                    mobile_acl_state->addr.address);
            }
            break;
        default:
            break;
    }

    app_wireless_mgr_bt_link_state_changed_hook(&mobile_acl_state->addr, (bta_wmic_bt_link_event_t)state, reason_code);
}

static int app_wireless_notify_bt_event(void *pkt)
{
    if (!pkt)
    {
        return -1;
    }

    ibrt_conn_evt_header *pkt_temp = (ibrt_conn_evt_header *)pkt;
    ibrt_conn_event_type evt_type = pkt_temp->type;

    switch(evt_type)
    {
        case IBRT_CONN_EVENT_MOBILE_CONNECTION_STATE:
            app_wireless_handle_mobile_connection_evt(pkt);
            break;
        case IBRT_CONN_EVENT_AVRCP_STATE:
            break;
        case IBRT_CONN_EVENT_A2DP_STATE:
            break;
        case IBRT_CONN_EVENT_HFP_STATE:
            break;
        case IBRT_CONN_EVENT_GLOBAL_STATE:
            break;
        case IBRT_CONN_EVENT_SCO_CONNECTION_STATE:
            break;
        case IBRT_CONN_EVENT_ACCESS_MODE:
            break;
        default:
            break;
    }
    return 0;
}

void app_wireless_device_connect_ind(const bt_bdaddr_t *addr)
{
    if (app_wireless_in_pairing_mode())
    {
        app_wireless_exit_pairing_mode();
    }
}

static bool app_wireless_capability_request_handler(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req)
{
    if (app_wireless_in_pairing_mode())
    {
        return true;
    }
    return false;
}

const static bts_bt_to_ui_cbs_t bt_cbs = {
    .bt_event_notify                     = app_wireless_notify_bt_event,
    .dev_connect_ind                     = app_wireless_device_connect_ind,
    .io_capbility_request                = app_wireless_capability_request_handler,
};

void app_wireless_ui_init()
{
    LOG_I("%s start", __func__);
    memset(&wireless_conn_mgr, 0, sizeof(wireless_mgr_ctxt_t));
    wireless_conn_mgr.multipoint_mode = BT_DEVICE_NUM;
    wireless_conn_mgr.connected_max_num_allow_new_connect = false;
    INIT_LIST_HEAD(&(wireless_conn_mgr.devices_list));
    app_tws_ibrt_init();
    bts_bt_conn_register_ui_cbs(&bt_cbs);
    app_wireless_pairing_ctl_init();
    app_wireless_scan_init();
    app_ibrt_conn_reg_super_handle_connect_req_cb(app_wireless_incoming_conn_req_callback);
    bts_bt_sink_register_connection_complate_callback(app_wireless_connection_complete_callback);
}

/**************************************************************************
 *
 * upper app used api 
 *
 **************************************************************************/
void app_product_ui_enter_pairing(void)
{
    app_wireless_enter_pairing_mode(100000);
}

void app_product_ui_exit_pairing(void)
{
    app_wireless_exit_pairing_mode();
}

void app_product_ui_enable_pscan(void)
{
    app_wireless_update_scan(SCAN_EV_ENABLE);
}

void app_product_ui_disable_pscan(void)
{
    app_wireless_update_scan(SCAN_EV_DISABLE);
}

void app_product_ui_reconnect_device(const bt_bdaddr_t *addr)
{
    if (app_ibrt_conn_remote_dev_connect_request(addr, OUTGOING_CONNECTION_REQ, true, 0, 0) != IBRT_STATUS_SUCCESS)
    {
        LOG_I("Page failed");
    }
}

void app_product_ui_disconnect_device(const bt_bdaddr_t *addr)
{
    app_dev_mgr_dev_ctx_t *p_device = NULL;

    p_device = app_wireless_dev_mgr_find_device(addr);
    if (p_device)
    {
        app_wireless_mgr_release_device(p_device);
    }
}

void app_product_ui_lea_enter_pairing(void)
{
    bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_ENTER_PAIRING_MODE, NULL, 0);
}

void app_product_ui_lea_exit_pairing(void)
{
    bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_EXIT_PAIRING_MODE, NULL, 0);
}

void app_product_ui_lea_reconnect(ble_bdaddr_t *addr)
{
    bt_svc_lea_gap_adv_add_new_addr(addr, true);
    bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_REQUEST_START, NULL, 0);
}

void app_product_ui_lea_disconnect(ble_bdaddr_t *addr)
{
    bes_ble_gap_disconnect_by_addr(addr);
}

void app_product_ui_init(void)
{
    app_wireless_ui_init();
}

