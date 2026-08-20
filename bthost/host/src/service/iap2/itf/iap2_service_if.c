#include "bt_iap2_types.h"
#include "iap2_service_if.h"
#include "mfi_def_i2c_module.h"
#include "apple_cert.h"
#include "apple_cert_adapter.h"
#include "accessory_ident.h"
#include "accessory_authen.h"
#include "ext_accessory.h"
#include "iap2_tws_sync_manager.h"
#include "iap2_link_adapter.h"
#include "iap2_trans_adapter.h"
#include "iap2_trans_spp.h"
#include "app_launch.h"
#include "app_discovery.h"
#include "btapp.h"
#include "bthost_logger.h"

#ifdef IOS_IAP2_TEST_SUPPORT
#include "app_bt_func.h"
#include "app_pts_bthost.h"
#endif // IOS_IAP2_TEST_SUPPORT

/*
* LOG LEVEL:
*   [IAP2 LOG] --> [IAP2]
*/

app_iap2_information_t iap2_info;
accessory_cb_t* iap2_cb = NULL;
static iap2_service_config_t g_iap2_service_config = {
    .enable_default_accessory_name = true,
    .enable_default_reconnect = true,
    .enable_default_i2c_module = false,
    .enable_recv_flow_control = false,
    .enable_send_flow_control = false,
    .enable_delay_detect = false,
    .delay_detect_time = 1000, // normal delay time
    .enable_print_info_when_initialed = false,
    .enable_check_mfi_when_initialed = false,
    .tws_sync_min_interval_ms = 1000, // default TWS sync minimum interval
};

void bts_iap2_service_enable_default_accessory_name(bool enable)
{
    g_iap2_service_config.enable_default_accessory_name = enable;
}

void bts_iap2_service_enable_default_reconnect(bool enable)
{
    g_iap2_service_config.enable_default_reconnect = enable;
}

void bts_iap2_service_enable_default_i2c_module(bool enable)
{
    g_iap2_service_config.enable_default_i2c_module = enable;
}

// Reserved interface; invocation has no effect and constitutes undefined behavior.
void bts_iap2_service_enable_recv_flow_control(bool enable)
{
    g_iap2_service_config.enable_recv_flow_control = enable;
}

// Reserved interface; invocation has no effect and constitutes undefined behavior.
void bts_iap2_service_enable_send_flow_control(bool enable)
{
    if(0)
    {
        g_iap2_service_config.enable_send_flow_control = enable;
    }
    LOG_I("[IAP2]enable_send_flow_control is undefined behavior");
}

void bts_iap2_service_enable_delay_detect(bool enable)
{
    g_iap2_service_config.enable_delay_detect = enable;
}

void bts_iap2_service_set_delay_detect_time(uint16_t delay_time)
{
    g_iap2_service_config.delay_detect_time = delay_time;
}

void bts_iap2_service_enable_print_info_when_initialed(bool enable)
{
    g_iap2_service_config.enable_print_info_when_initialed = enable;
}

void bts_iap2_service_enable_check_mfi_when_initialed(bool enable)
{
    g_iap2_service_config.enable_check_mfi_when_initialed = enable;
}

void bts_iap2_service_set_tws_sync_min_interval(uint16_t interval_ms)
{
    g_iap2_service_config.tws_sync_min_interval_ms = interval_ms;
    LOG_I("[IAP2]tws_sync_min_interval set to %d ms", interval_ms);
}

void bts_iap2_service_register(bt_iap2_information_t* info, bt_iap2_accessory_cb_t* cb)
{
    memcpy(&iap2_info, info, sizeof(app_iap2_information_t));
    iap2_cb = (accessory_cb_t*)cb;
}

void bts_iap2_service_update_ident_info(bt_iap2_information_t* info, bt_iap2_ident_update_type_t type)
{
    if (info == NULL)
    {
        LOG_I("[IAP2]update_ident_info: info is NULL");
        return;
    }

    if (type >= BT_IAP2_IDENT_UPDATE_TYPE_MAX)
    {
        LOG_I("[IAP2]update_ident_info: invalid type %d", type);
        return;
    }

    if (mfi_fea_accessory_ident_any_device_connected())
    {
        LOG_I("[IAP2]update_ident_info: rejected, iap2 is connected, only allowed when disconnected");
        return;
    }

    LOG_I("[IAP2]update_ident_info: type %d", type);

    mfi_fea_accessory_ident_lock();

    switch (type)
    {
    case BT_IAP2_IDENT_UPDATE_NAME:
        memcpy(iap2_info.Name, info->Name, sizeof(iap2_info.Name));
        break;
    case BT_IAP2_IDENT_UPDATE_MODEL_IDENTIFIER:
        memcpy(iap2_info.ModelIdentifier, info->ModelIdentifier, sizeof(iap2_info.ModelIdentifier));
        break;
    case BT_IAP2_IDENT_UPDATE_MANUFACTURER:
        memcpy(iap2_info.Manufacturer, info->Manufacturer, sizeof(iap2_info.Manufacturer));
        break;
    case BT_IAP2_IDENT_UPDATE_SERIAL_NUMBER:
        memcpy(iap2_info.SerialNumber, info->SerialNumber, sizeof(iap2_info.SerialNumber));
        break;
    case BT_IAP2_IDENT_UPDATE_FIRMWARE_VERSION:
        memcpy(iap2_info.firmware_version, info->firmware_version, sizeof(iap2_info.firmware_version));
        break;
    case BT_IAP2_IDENT_UPDATE_HARDWARE_VERSION:
        memcpy(iap2_info.HardwareVersion, info->HardwareVersion, sizeof(iap2_info.HardwareVersion));
        break;
    case BT_IAP2_IDENT_UPDATE_MESSAGES_SENT_BY_ACCESSORY:
        memcpy(iap2_info.MessagesSentByAccessory, info->MessagesSentByAccessory, sizeof(iap2_info.MessagesSentByAccessory));
        iap2_info.len_MessagesSentByAccessory = info->len_MessagesSentByAccessory;
        break;
    case BT_IAP2_IDENT_UPDATE_MESSAGES_RECEIVED_FROM_DEVICE:
        memcpy(iap2_info.MessagesReceivedFromDevice, info->MessagesReceivedFromDevice, sizeof(iap2_info.MessagesReceivedFromDevice));
        iap2_info.len_MessagesReceivedFromDevice = info->len_MessagesReceivedFromDevice;
        break;
    case BT_IAP2_IDENT_UPDATE_POWER_PROVIDING_CAPABILITY:
        memcpy(iap2_info.PowerProvidingCapability, info->PowerProvidingCapability, sizeof(iap2_info.PowerProvidingCapability));
        iap2_info.len_PowerProvidingCapability = info->len_PowerProvidingCapability;
        break;
    case BT_IAP2_IDENT_UPDATE_MAXIMUM_CURRENT_DRAWN_FROM_DEVICE:
        memcpy(iap2_info.MaximumCurrentDrawnFromDevice, info->MaximumCurrentDrawnFromDevice, sizeof(iap2_info.MaximumCurrentDrawnFromDevice));
        iap2_info.len_MaximumCurrentDrawnFromDevice = info->len_MaximumCurrentDrawnFromDevice;
        break;
    case BT_IAP2_IDENT_UPDATE_APP_MATCH_TEAM_ID:
        memcpy(iap2_info.AppMatchTeamId, info->AppMatchTeamId, sizeof(iap2_info.AppMatchTeamId));
        break;
    case BT_IAP2_IDENT_UPDATE_CURRENT_LANGUAGE:
        memcpy(iap2_info.CurrentLanguage, info->CurrentLanguage, sizeof(iap2_info.CurrentLanguage));
        iap2_info.len_CurrentLanguage = info->len_CurrentLanguage;
        break;
    case BT_IAP2_IDENT_UPDATE_SUPPORTED_LANGUAGE:
        memcpy(iap2_info.SupportedLanguage, info->SupportedLanguage, sizeof(iap2_info.SupportedLanguage));
        break;
    case BT_IAP2_IDENT_UPDATE_PRODUCT_PLAN_UID:
        memcpy(iap2_info.ProductPlanUID, info->ProductPlanUID, sizeof(iap2_info.ProductPlanUID));
        break;
    default: // Don't allowed to update EA Session Infomation
        break;
    }

    mfi_fea_accessory_ident_unlock();
}

bool bts_iap2_service_send_ea_data_is_allowed(bt_bdaddr_t* addr)
{
    iap2_link_info_t link_info;
    memcpy(&(link_info.addr.addr), addr, sizeof(bt_bdaddr_t));
    link_info.type = IAP2_LINK_TYPE_BT;
    return mfi_fea_ext_accessory_check_send_data_state(&link_info);
}

bool bts_iap2_service_send_ea_data(bt_bdaddr_t* addr, uint8_t protocol_id, uint16_t session_id, uint16_t len, uint8_t* buf)
{
    return mfi_fea_ext_accessory_send_data((uint8_t*)addr, protocol_id, len, buf);
}

bool bts_iap2_service_app_launch(bt_bdaddr_t* addr, uint8_t* app_bundle_id, uint8_t app_bundle_id_len, uint8_t AppLaunchMethod)
{
    LOG_I("[IAP2]%s", __func__);
    bool status = false;
    iap2_link_info_t link_info;
    memcpy(&(link_info.addr.addr), addr, sizeof(bt_bdaddr_t));
    link_info.type = IAP2_LINK_TYPE_BT;

    status = mfi_fea_app_launch(&link_info,
                                app_bundle_id,
                                app_bundle_id_len,
                                AppLaunchMethod);
    if(status == false)
    {
        LOG_I("[IAP2]%s: app launch failed", __func__);
    }
    return status;
}

bool bts_iap2_service_start_app_discovery(bt_bdaddr_t* addr, uint8_t* categories_data, uint8_t categories_data_len, uint16_t list_max)
{
    LOG_I("[IAP2]%s", __func__);
    bool status = false;
    iap2_link_info_t link_info;
    memcpy(&(link_info.addr.addr), addr, sizeof(bt_bdaddr_t));
    link_info.type = IAP2_LINK_TYPE_BT;

    status = mfi_fea_app_start_discovery_updates(&link_info,
                                categories_data,
                                categories_data_len,
                                list_max);
    if(status == false)
    {
        LOG_I("[IAP2]%s: start app discovery failed", __func__);
    }
    return status;
}

bool bts_iap2_service_stop_app_discovery(bt_bdaddr_t* addr)
{
    LOG_I("[IAP2]%s", __func__);
    bool status = false;
    iap2_link_info_t link_info;
    memcpy(&(link_info.addr.addr), addr, sizeof(bt_bdaddr_t));
    link_info.type = IAP2_LINK_TYPE_BT;

    status = mfi_fea_app_stop_discovery_updates(&link_info);
    if(status == false)
    {
        LOG_I("[IAP2]%s: stop app discovery failed", __func__);
    }
    return status;
}

bool bts_iap2_service_is_connected(bt_bdaddr_t* addr)
{
    iap2_link_info_t link_info;
    memcpy(&(link_info.addr.addr), addr, sizeof(bt_bdaddr_t));
    link_info.type = IAP2_LINK_TYPE_BT;

    bool link_is_open = iap2_link_adapter_is_open(&link_info);
    bool auth_is_success = mfi_fea_accessory_authen_device_state(&link_info) == AUTHEN_STATE_AUTHENED_SUCCESS;
    bool ident_is_accept = mfi_fea_accessory_ident_device_state(&link_info) == IDENT_STATE_IDENT_ACCEPTED;

    LOG_I("[IAP2]%s: link %d auth %d ident %d", __func__, link_is_open, auth_is_success, ident_is_accept);

    return link_is_open && auth_is_success && ident_is_accept;
}

bool bts_iap2_service_reconnect(bt_bdaddr_t *addr)
{
    iap2_link_info_t link_info;
    memcpy(&(link_info.addr.addr), addr, sizeof(bt_bdaddr_t));
    link_info.type = IAP2_LINK_TYPE_BT;

    return iap2_spp_reconnect(&(link_info.addr.addr)) != BT_STS_FAILED;
}

bool bts_iap2_service_connect(bt_bdaddr_t *addr)
{
    if(NULL == addr)
    {
        LOG_I("[IAP2]%s: addr is invalid", __func__);
        return false;
    }

    uint8_t device_id = btif_me_get_device_id_from_addr(addr);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if(NULL == curr_device)
    {
        LOG_I("[IAP2]%s: device is invalid", __func__);
        return false;
    }

    LOG_I("[IAP2]%s", __func__);
    app_bt_start_custom_function_in_bt_thread((uint32_t)(&curr_device->remote), (uint32_t)NULL, (uint32_t)iap2_spp_reconnect);
    return true;
}

bool bts_iap2_service_disconnect(bt_bdaddr_t *addr)
{
    if(NULL == addr)
    {
        LOG_I("[IAP2]%s: addr is invalid", __func__);
        return false;
    }

    uint8_t device_id = btif_me_get_device_id_from_addr(addr);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if(NULL == curr_device)
    {
        LOG_I("[IAP2]%s: device is invalid", __func__);
        return false;
    }

    LOG_I("[IAP2]%s", __func__);
    app_bt_start_custom_function_in_bt_thread((uint32_t)(&curr_device->remote), (uint32_t)NULL, (uint32_t)iap2_spp_disconnect);
    return true;
}

uint8_t bts_iap2_service_spp_local_channel()
{
    return IAP2_RFCOMM_CHANNEL;
}

void bts_iap2_service_set_mfi_i2c_gpio_config(bt_iap2_i2c_gpio_config_t* iap2_mfi_i2c_io_config)
{
    iap2_i2c_gpio_config_t i2c_io_config;
    i2c_io_config.i2c_sda_mux_io = iap2_mfi_i2c_io_config->i2c_sda_mux_io;
    i2c_io_config.i2c_scl_mux_io = iap2_mfi_i2c_io_config->i2c_scl_mux_io;
    i2c_io_config.i2c_sda_io = iap2_mfi_i2c_io_config->i2c_sda_io;
    i2c_io_config.i2c_sck_io = iap2_mfi_i2c_io_config->i2c_sck_io;
    iap2_def_i2c_set_gpio_config(&i2c_io_config);
}

void bts_iap2_service_register_mfi_i2c_callback(bt_mfi_i2c_read_reg_data_cb read_cb, bt_mfi_i2c_write_reg_data_cb write_cb)
{
    if(read_cb == NULL || write_cb == NULL)
    {
        LOG_I("[IAP2]register mfi i2c callback is NULL, so use default i2c module");
        bts_iap2_service_enable_default_i2c_module(true);
    }
    else
    {
        bts_iap2_service_enable_default_i2c_module(false);
        LOG_I("[IAP2]register mfi i2c callback success(use default: %d)", g_iap2_service_config.enable_default_i2c_module);
        iap2_register_mfi_i2c_read_and_write_callback((i2c_read_reg_data_cb)read_cb, (i2c_write_reg_data_cb)write_cb);
    }
}

bool bts_iap2_service_check_mfi_i2c_is_idle()
{
    return apple_cert_adpt_get_mfi_i2c_is_idle();
}

void bts_iap2_service_read_mfi_version()
{
    apple_cert_adpt_set_mfi_i2c_use_state(true);
    apple_cert_adpt_read_apple_version();
    apple_cert_adpt_set_mfi_i2c_use_state(false);
}

int bts_iap2_service_read_mfi_certificate(uint8_t* buf, uint16_t buf_len)
{
    int ret = 0;
    apple_cert_adpt_set_mfi_i2c_use_state(true);
    ret = apple_cert_adpt_read_accessory_certificate_data(buf, buf_len);
    apple_cert_adpt_set_mfi_i2c_use_state(false);
    return ret;
}

#ifdef IOS_IAP2_TEST_SUPPORT
static void app_iap2_test_connect(const char * params, unsigned int len)
{
    bt_bdaddr_t *addr = app_bt_get_pts_address();
    LOG_I("[IAP2]%s", __func__);
    app_bt_start_custom_function_in_bt_thread((uint32_t)addr, (uint32_t)NULL, (uint32_t)iap2_spp_connect);
}
static void app_iap2_test_disconnect(const char * params, unsigned int len)
{
    bt_bdaddr_t *addr = app_bt_get_pts_address();
    LOG_I("[IAP2]%s", __func__);
    app_bt_start_custom_function_in_bt_thread((uint32_t)addr, (uint32_t)NULL, (uint32_t)iap2_spp_disconnect);
}
static void app_iap2_test_applaunch(const char * params, unsigned int len)
{   
    bt_bdaddr_t *addr = app_bt_get_pts_address();
    uint8_t app_bundle_id[] = "com.tencent.xin";
    LOG_I("[IAP2]%s", __func__);
    if(bts_iap2_service_is_connected(addr))
    {
        bts_iap2_service_app_launch(addr, app_bundle_id, strlen((char *)app_bundle_id)+1, BT_IAP2_APP_LAUNCH_METHOD_ID_WITH_USER_ALERT);
    }
    else
    {
        LOG_I("[IAP2]%s: test app_launch failed(disconnected)", __func__);
    }
}
static app_bt_host_cmd_table_t app_iap2_test_cmd_table[] =
{
    {"iap2_connect",              app_iap2_test_connect},       // BT_HOST:iap2_connect
    {"iap2_disconnect",           app_iap2_test_disconnect},    // BT_HOST:iap2_disconnect
    {"iap2_applaunch",            app_iap2_test_applaunch}      // BT_HOST:iap2_applaunch
};
#endif // IOS_IAP2_TEST_SUPPORT

static void iap2_service_dump_config()
{
    LOG_I("[IAP2]%s:", __func__);
    LOG_I("[IAP2]enable_default_accessory_name: %s", g_iap2_service_config.enable_default_accessory_name? "enable" : "disable");
    LOG_I("[IAP2]enable_default_reconnect: %s", g_iap2_service_config.enable_default_reconnect? "enable" : "disable");
    LOG_I("[IAP2]enable_default_i2c_module: %s", g_iap2_service_config.enable_default_i2c_module? "enable" : "disable");
    LOG_I("[IAP2]enable_recv_flow_control: %s", g_iap2_service_config.enable_recv_flow_control? "enable" : "disable");
    LOG_I("[IAP2]enable_send_flow_control: %s", g_iap2_service_config.enable_send_flow_control? "enable" : "disable");
    LOG_I("[IAP2]enable_delay_detect: %s, delay_time: %d ms", g_iap2_service_config.enable_delay_detect? "enable" : "disable", g_iap2_service_config.delay_detect_time);
    LOG_I("[IAP2]enable_print_info_when_initialed: %s", g_iap2_service_config.enable_print_info_when_initialed? "enable" : "disable");
    LOG_I("[IAP2]enable_check_mfi_when_initialed: %s", g_iap2_service_config.enable_check_mfi_when_initialed? "enable" : "disable");
    LOG_I("[IAP2]tws_sync_min_interval_ms: %d ms", g_iap2_service_config.tws_sync_min_interval_ms);
}

void iap2_service_init(void)
{
    iap2_service_dump_config();

    mfi_fea_accessory_authen_init(iap2_cb);
    mfi_fea_accessory_ident_init(&iap2_info, iap2_cb);
    mfi_fea_ext_accessory_init(&iap2_info, iap2_cb);

#ifdef BT_SVC_MODULE_IBRT_ENABLED
    iap2_tws_sync_manager_init();
#endif

    // init link layer
    iap2_link_adapter_init();

    // init transport
    iap2_trans_adapter_init();

#ifdef IOS_IAP2_TEST_SUPPORT
    app_bt_host_add_cmd_table(sizeof(app_iap2_test_cmd_table)/sizeof(app_iap2_test_cmd_table[0]),
        app_iap2_test_cmd_table);
#endif // IOS_IAP2_TEST_SUPPORT
}

iap2_service_config_t* iap2_service_get_config()
{
    return &g_iap2_service_config;
}

bool iap2_service_is_recv_flow_control_enable()
{
    return g_iap2_service_config.enable_recv_flow_control;
}