#include "adapter_service.h"
#include "bt_if.h"
#include "sco_api.h"
#include "btapp.h"
#include "app_bt.h"
#include "app_bt_func.h"
#include "bts_bt_api.h"
#include "bthost_logger.h"
#include "bt_drv_interface.h"
#include "factory_section.h"
#include "bluetooth_bt_api.h"
#include "bluetooth_nv_mgr.h"

#include "hal_codec.h"

#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "bts_tws_conn.h"
#include "bts_bt_if.h"
//#include "bts_bt_conn.h"
#endif

typedef struct {
    uint8_t  flag;
    uint8_t  report_format;
    uint32_t data_format;
    uint8_t  report_unit;
} bts_link_monitor_t;

static bool bt_init = false;
static bt_callbacks_t *bt_cbs[BT_CB_USER_MAX];

static uint8_t g_min_bth_dac_volume_level = TGT_VOLUME_LEVEL_MUTE;
static uint8_t g_max_bth_dac_volume_level = TGT_VOLUME_LEVEL_MAX;

#define BT_CBACK(P_CBACK, ...)                              \
    do                                                      \
    {                                                       \
        for (uint8_t i = 0; i < BT_CB_USER_MAX; i++)    \
        {                                                   \
            if (bt_cbs[i] && bt_cbs[i]->P_CBACK)            \
            {                                               \
                bt_cbs[i]->P_CBACK(__VA_ARGS__);            \
            }                                               \
        }                                                   \
    } while(0)

static int bt_event_callback(const bt_bdaddr_t *address, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    switch (event)
    {
        case BT_EVENT_ACL_OPENED:
        {
            bt_adapter_acl_opened_param_t *acl_opened = param.bt.acl_opened;
            BT_CBACK(acl_connection_state_cb, address, BT_CONN_STATE_CONNECTED, acl_opened->error_code);
        } break;
        case BT_EVENT_ACL_CLOSED:
        {
            bt_adapter_acl_closed_param_t *acl_closed = param.bt.acl_closed;
            BT_CBACK(acl_connection_state_cb, address, BT_CONN_STATE_DISCONNECTED, acl_closed->disc_reason);
        } break;
        case BT_EVENT_ACL_CONNECT_REQ:
        {
            // No need user handle connect req
            // bt_adapter_acl_connect_req_param_t *acl_connect_req = param.bt.acl_connect_req;
        } break;
        case BT_EVENT_SCO_OPENED:
        {
            bt_adapter_sco_opened_param_t *sco_opened = param.bt.sco_opened;
            BT_CBACK(sco_connection_state_cb, address, BT_CONN_STATE_CONNECTED, (bt_sco_param_t*)sco_opened);
        } break;
        case BT_EVENT_SCO_CLOSED:
        {
            bt_adapter_sco_closed_param_t *sco_closed = param.bt.sco_closed;
            BT_CBACK(sco_connection_state_cb, address, BT_CONN_STATE_DISCONNECTED, (bt_sco_param_t*)sco_closed);
        } break;
        case BT_EVENT_SCO_CONNECT_REQ:
        {

        } break;
        case BT_EVENT_SCO_CONNECT_FAIL:
        {

        } break;
        case BT_EVENT_ACCESS_CHANGE:
        {
            bt_adapter_access_change_param_t *access_change = param.bt.access_change;
            BT_CBACK(access_mode_changed_cb, (bt_access_mode_t)access_change->access_mode);
        } break;
        case BT_EVENT_ROLE_DISCOVER:
        {
            bt_adapter_role_discover_param_t *role_discover = param.bt.role_discover;
            BT_CBACK(role_discovered_cb, address, (bt_role_t)role_discover->acl_bt_role, role_discover->error_code);
        } break;
        case BT_EVENT_ROLE_CHANGE:
        {
            bt_adapter_role_change_param_t *role_change = param.bt.role_change;
            BT_CBACK(role_changed_cb, address, (bt_role_t)role_change->acl_bt_role, role_change->error_code);
        } break;
        case BT_EVENT_MODE_CHANGE:
        {
            bt_adapter_mode_change_param_t *mode_change = param.bt.mode_change;
            BT_CBACK(link_mode_changed_cb, address, (bt_link_mode_t)mode_change->acl_link_mode, mode_change->sniff_interval, mode_change->error_code);
        } break;
        case BT_EVENT_AUTHENTICATED:
        {
            bt_adapter_authenticated_param_t *authenticated = param.bt.authenticated;
            BT_CBACK(authenticated_cb, address, authenticated->error_code);
        } break;
        case BT_EVENT_ENC_CHANGE:
        {
            bt_adapter_enc_change_param_t *enc_change = param.bt.enc_change;
            BT_CBACK(encrypt_changed_cb, address, enc_change->encrypted, enc_change->error_code);
        } break;
        case BT_EVENT_INQUIRY_RESULT:
        {
            bt_adapter_inquiry_result_param_t *inq_result = param.bt.inq_result;
            bt_inquiry_result_params_t inq_params = {0};
            inq_params.page_scan_repeat_mode = inq_result->page_scan_repeat_mode;
            inq_params.rssi = inq_result->rssi;
            inq_params.clock_offset = inq_result->clock_offset;
            inq_params.class_of_device = inq_result->class_of_device;
            inq_params.eir = inq_result->eir;
            BT_CBACK(inquiry_result_cb, address, &inq_params);
        } break;
        case BT_EVENT_INQUIRY_COMPLETE:
        {
            bt_adapter_inquiry_complete_param_t *inq_complete = param.bt.inq_complete;
            BT_CBACK(inquiry_complete_cb, address, inq_complete->error_code);
        } break;
        case BT_EVENT_BOND_STATE_CHANGE:
        {
            bt_adapter_bond_state_change_param_t *bond_change = param.bt.bond_change;
            BT_CBACK(bond_changed_cb, address, true, bond_change->error_code);
        } break;
        case BT_EVENT_PROPERTY_STATE:
        {
            bt_adapter_property_param_t *perperty_state = param.bt.perperty_state;
            if (perperty_state->type == BT_PROPERTY_TYPE_REMOTE_NAME)
            {
                BT_CBACK(remote_name_cb, address, (uint8_t *)perperty_state->data, perperty_state->len);
            }
        } break;
        default:
        {
            DEBUG_WARNING(0, "%s unknow event=%d", __func__, event);
        } break;
    }
    return 0;
}

static void nv_mgr_del_bt_record_callback(const uint8_t *p_addr)
{
    BT_CBACK(bond_changed_cb, (const bt_bdaddr_t *)p_addr, false, 0);
}

void bts_bt_register_callbacks(bt_callback_user_t user, bt_callbacks_t *callbacks)
{
    if (callbacks == NULL)
    {
        DEBUG_WARNING(0, "%s invalid callbacks!", __func__);
        return;
    }

    if (user >= BT_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    bt_cbs[user] = callbacks;

    if (bt_init == false)
    {
        bt_add_event_callback(bt_event_callback, BT_EVENT_MASK_LINK_GROUP);

        static bluetooth_nv_mgr_del_cb_t nv_callback =
        {
            .nv_mgr_del_bt_record = nv_mgr_del_bt_record_callback,
        };
        bluetooth_nv_mgr_register_callback(&nv_callback);
        bt_init = true;
    }
}

void bts_bt_deregister_callbacks(bt_callback_user_t user)
{
    if (user >= BT_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    bt_cbs[user] = NULL;
}

bts_status_t bts_bt_get_device_address(uint8_t device_id, bt_bdaddr_t *address)
{
#ifndef BLE_ONLY_ENABLED
    struct BT_DEVICE_T *curr_device = NULL;

    if (address == NULL)
    {
        return BTS_ST_FAILED;
    }

    curr_device = app_bt_get_device(device_id);
    if (curr_device == NULL || !curr_device->acl_is_connected)
    {
        return BTS_ST_FAILED;
    }

    *address = curr_device->remote;
#endif
    return BTS_ST_SUCCESS;
}


bts_status_t bts_bt_get_device_addr_by_conhdl(uint16_t conhdl, bt_bdaddr_t *address)
{
    uint8_t *p_addr = app_bt_get_addr_byhandle(conhdl);
    if (p_addr == NULL || address == NULL) return BTS_ST_FAILED;
    memcpy(address, p_addr, sizeof(bt_bdaddr_t));
    return BTS_ST_SUCCESS;
}

uint8_t bts_bt_get_device_id(const bt_bdaddr_t *address)
{
#ifndef BLE_ONLY_ENABLED
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BT_DEVICE_INVALID_ID;
    }
    return curr_device->device_id;
#endif
return BT_DEVICE_INVALID_ID;
}

uint16_t bts_bt_get_device_conhdl(const bt_bdaddr_t *address)
{
    return app_bt_get_handle_byaddr(address);
}

bts_status_t bts_bt_start_inquiry(void)
{
    app_bt_start_search_with_callback(NULL, NULL);
    return BTS_ST_SUCCESS;
}

bts_status_t bts_bt_cancel_inquiry(void)
{
    app_bt_stop_inquiry();
    return BTS_ST_SUCCESS;
}

void _bts_bt_set_acl_link_monitor(uint16_t conn_handle, bts_link_monitor_t *link_monitor)
{
    btif_me_set_link_lowlayer_monitor_by_handle(conn_handle,
                    link_monitor->flag,
                    link_monitor->report_format,
                    link_monitor->data_format,
                    link_monitor->report_unit);
}

bts_status_t bts_bt_set_acl_link_monitor(const bt_bdaddr_t *remote, uint8_t control_flag, uint8_t report_format,
    uint32_t data_format, uint8_t report_unit)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(remote);
    if (curr_device == NULL)
    {
        return BT_DEVICE_INVALID_ID;
    }
    bts_link_monitor_t link_monitor = {control_flag, report_format, data_format, report_unit};

    bt_exec_async_2(true, _bts_bt_set_acl_link_monitor,
                            bt_fixed_param(curr_device->acl_conn_hdl),
                            bt_alloc_param_size(&link_monitor, sizeof(bts_link_monitor_t)));
    return BTS_ST_SUCCESS;
}

bts_status_t bts_bt_write_extended_inquiry_response(const bt_extended_inquiry_response_t *eir)
{
    btif_set_extended_inquiry_response(eir->data, sizeof(eir->data));
    return BTS_ST_SUCCESS;
}

bts_status_t bts_bt_set_scan_activity(bt_scan_type_t scan_type, uint16_t scan_interval, uint16_t scan_window)
{
    uint16_t op = (scan_type == BT_SCAN_TYPE_PAGE_SCAN) ? BTIF_HCC_WRITE_PAGE_SCAN_ACTIVITY : BTIF_HCC_WRITE_INQ_SCAN_ACTIVITY;
    btif_me_write_scan_activity_specific(op, scan_interval, scan_window);
    return BTS_ST_SUCCESS;
}

bts_status_t bts_bt_write_access_mode(bt_access_mode_t mode)
{
    app_bt_set_access_mode((btif_accessible_mode_t)mode);
    return BTS_ST_SUCCESS;
}

bt_access_mode_t bts_bt_read_access_mode()
{
    return (bt_access_mode_t)app_bt_get_curr_access_mode();
}

bts_status_t bts_bt_acl_connect_with_page_timeout(const bt_bdaddr_t *address, uint32_t page_timeout, uint32_t time_to_next_page)
{
    bt_status_t status = btif_create_acl_to_slave_with_page_timeout(address, page_timeout, time_to_next_page);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_bt_acl_connect(const bt_bdaddr_t *address)
{
    bt_status_t status = btif_create_acl_to_slave(address);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_bt_acl_disconnect(const bt_bdaddr_t *address)
{
    bt_status_t status =  btif_cmgr_remove_data_link(address);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_bt_acl_cancel_connect(const bt_bdaddr_t *address)
{
    BTIF_BT_ACTIVITY_STOP_E status = btif_me_stop_pending_page_activity(address);
    if (BTIF_STOP_IN_PENDING_SUCESS == status || BTIF_STOP_IN_ONGOING_SUCESS == status)
    {
    }
    else
    {
        btif_hci_cancel_create_connection(address);
    }

    return BTS_ST_SUCCESS;
}

bool bts_bt_is_connected(const bt_bdaddr_t *address)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return false;
    }
    return true;
}

bool bts_bt_is_encrypted(const bt_bdaddr_t *address)
{
    btif_remote_device_t *rdev = bes_bt_get_remote_dev_by_address(address);
    return btif_me_get_remote_sevice_encrypt_state(rdev);
}

bts_status_t bts_bt_sco_connect_rsp(const bt_bdaddr_t *address, bool accept)
{
#ifndef BLE_ONLY_ENABLED
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    btif_sco_connect_resp(curr_device->device_id, accept);
#endif
    return BTS_ST_SUCCESS;
}

bts_status_t bts_bt_sco_connect_req(const bt_bdaddr_t *address)
{
    int ret = btif_sco_connect_req((struct bdaddr_t *)address);
    if (ret == FAILURE)
    {
        return BTS_ST_FAILED;
    }
    return BTS_ST_SUCCESS;
}

bts_status_t bts_bt_write_page_timeout(uint16_t timeout_slot)
{
    bt_status_t status = btif_me_write_page_timeout(timeout_slot);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_bt_write_link_supervision_timeout(const bt_bdaddr_t *address, uint16_t timeout_slot)
{
#ifndef BLE_ONLY_ENABLED
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    status = btif_me_write_link_superv_timeout(curr_device->acl_conn_hdl, timeout_slot);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif
    return BTS_ST_FAILED;
}

bts_status_t bts_bt_set_local_address(const bt_bdaddr_t *address)
{
    bt_status_t status = btif_me_set_bt_address((uint8_t *)address);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_bt_get_local_address(bt_bdaddr_t *address)
{
    if (address == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_TWS_ENABLED
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    memcpy(address, &p_tws_ctrl->local_addr, sizeof(bt_bdaddr_t));
#else
    unsigned char *addr = bt_get_local_address();
    memcpy(address, addr, sizeof(bt_bdaddr_t));
#endif
    return BTS_ST_SUCCESS;
}

bts_status_t bts_bt_set_local_name(const char *name, uint8_t len)
{
    static char bt_name[BTM_SHORT_NAME_MAX_LEN];
    uint8_t bt_name_len = 0;

    if (name == NULL || len == 0)
    {
        return BTS_ST_FAILED;
    }

    bt_name_len = (len > (BTM_SHORT_NAME_MAX_LEN - 1) ? (BTM_SHORT_NAME_MAX_LEN - 1) : len);
    memcpy(bt_name, name, bt_name_len);
    bt_name[bt_name_len] = '\0';

    // factory_section_set_bt_name(bt_name, bt_name_len);
    bt_set_local_name(bt_name);
    btif_set_local_name((unsigned char *)bt_name, bt_name_len);
    return BTS_ST_SUCCESS;
}

bts_status_t bts_bt_get_local_name(char *name_buf, uint8_t buf_len)
{
    const char *bt_name = bt_get_local_name();
    uint8_t bt_name_len = bt_name ? strlen(bt_name) : 0;

    if (name_buf == NULL || buf_len == 0 || bt_name_len == 0)
    {
        DEBUG_ERROR(0, "%s invalid params!", __func__);
        return BTS_ST_FAILED;
    }

    bt_name_len = ((bt_name_len > (buf_len - 1)) ? (buf_len - 1) : bt_name_len);
    memcpy(name_buf, bt_name, bt_name_len);
    name_buf[bt_name_len] = '\0';
    return BTS_ST_SUCCESS;
}

bts_status_t bts_bt_get_remote_name(const bt_bdaddr_t *address)
{
    app_bt_get_remote_device_name(address);
    return BTS_ST_SUCCESS;
}

bts_status_t bts_bt_get_class_of_device(const bt_bdaddr_t *address, uint8_t *cod)
{
    bool ret = app_bt_get_remote_cod_by_addr(address, cod);
    if (ret)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_bt_get_remote_version(const bt_bdaddr_t *address, bt_remote_version_t *remote_version)
{
    bt_remver_t remver = {0};
    uint16_t conhdl = bts_bt_get_device_conhdl(address);
    if (conhdl == BT_INVALID_HANDLE)
    {
        return BTS_ST_FAILED;
    }

    remver = btif_me_get_remote_version_by_handle(conhdl);
    remote_version->version = remver.vers;
    remote_version->company_id = remver.compid;
    remote_version->subversion = remver.subvers;
    return BTS_ST_SUCCESS;
}

bt_role_t bts_bt_get_report_bt_role(void)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    bt_role_t report_role = BT_ROLE_UNKNOWN;
    if (bts_tws_conn_is_tws_link_connected())
    {
        btif_connection_role_t bt_role = bts_tws_conn_get_tws_acl_bt_role();
        if (BTIF_BCR_MASTER == bt_role)
        {
            report_role = BT_ROLE_CENTRAL;
        }
        else if (BTIF_BCR_SLAVE == bt_role)
        {
            report_role = BT_ROLE_PERIPHERAL;
        }
    }
    LOG_I("[%s] report_role: %d", __func__, report_role);
    return report_role;
#endif
    return BT_ROLE_UNKNOWN;
}

void bts_bt_request_exit_mhdt_mode(const bt_bdaddr_t *bdaddr)
{
    bt_request_exit_mhdt_mode(bdaddr);
}

void bts_bt_request_enter_mhdt_mode(const bt_bdaddr_t *bdaddr, uint8_t tx_rates, uint8_t rx_rates)
{
    bt_request_enter_mhdt_mode(bdaddr, tx_rates, rx_rates);
}

void bts_register_bt_sniff_config_callback(bool (*cb)(bt_sniff_info_t *))
{
    btif_register_bt_sniff_config_callback((btif_bt_sniff_params_callback_t)cb);
}

void bts_register_mhdt_mode_change_callback(void (*cb)(struct bdaddr_t remote, bool isIn_mhdt_mode))
{
    btif_register_mhdt_mode_change_callback(cb);
}

void bts_bt_set_min_dac_volume_level(uint8_t min_level)
{
    g_min_bth_dac_volume_level = min_level;
}

void bts_bt_set_max_dac_volume_level(uint8_t max_level)
{
    g_max_bth_dac_volume_level = max_level;
}

uint8_t bts_bt_get_max_dac_volume_level(void)
{
    return g_max_bth_dac_volume_level;
}

uint8_t bts_bt_get_min_dac_volume_level(void)
{
    return g_min_bth_dac_volume_level;
}

uint32_t bts_bt_get_remote_class_of_device(const bt_bdaddr_t *addr)
{
    return btif_me_get_remote_class_of_device(addr);
}
