#include "app_discovery.h"
#include "accessory_authen.h"
#include "accessory_ident.h"
#include "iap2_link_adapter.h"
#include "feature_common_define.h"
#include "bthost_logger.h"

#define IAP2_UINT16_DATA_LEN 2

bool mfi_fea_app_start_discovery_updates(iap2_link_info_t* link_info, uint8_t* categories_data, uint8_t categories_data_len, uint16_t list_max)
{
    bool ret = false;
    uint16_t total_payload_len = 0;
    uint8_t len_of_single_param = 0;
    uint8_t updates_list_max[IAP2_UINT16_DATA_LEN];
    updates_list_max[0] = list_max >> 8;
    updates_list_max[1] = list_max & 0xff;

    iap2_ctrl_sess_param_t* param_start = NULL;
    LOG_I( "%s", __func__);

    if(link_info == NULL || categories_data == NULL)
    {
        LOG_W( "[IAP2]MFI_APPDISCOVER link_info or categories_data is NULL");
        return false;
    }

    if((categories_data_len + 2*IAP2_CONTROL_SESSION_HEADER_SIZE) > IAP2_CONTROL_SESSION_DATA_MAX_LEN)
    {
        LOG_W( "[IAP2]MFI_APPDISCOVER categories data len is too long!");
        return false;
    }

    accessory_ident_state_t ident_state = mfi_fea_accessory_ident_device_state(link_info);
    if(IDENT_STATE_IDENT_ACCEPTED != ident_state)
    {
        LOG_I("[IAP2]MFI_APPDISCOVER iap2 ident state %d", ident_state);
        LOG_I("[IAP2]MFI_APPDISCOVER error ident invalid");
        return ret;
    }

    iap2_ctrl_sess_payload_t payload = {.header.som_msb = 0x40, .header.som_lsb = 0x40};

    payload.header.message_id_msb = StartAppDiscoveryUpdates >> 8;
    payload.header.message_id_lsb = StartAppDiscoveryUpdates & 0xFF;
    total_payload_len = IAP2_CONTROL_SESSION_HEADER_SIZE;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)&payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, ExternalAccessoryAppCategories, categories_data, categories_data_len);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)&payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, ExternalAccessoryAppListMax, updates_list_max, IAP2_UINT16_DATA_LEN);
    total_payload_len += len_of_single_param;

    payload.header.message_len_msb = total_payload_len >> 8;
    payload.header.message_len_lsb = total_payload_len & 0xFF;

    if (total_payload_len > 0)
    {
        ret = iap2_Link_adapter_send_control_session_data(link_info, total_payload_len, (uint8_t*)&payload);
        if (ret == false)
        {
            LOG_I("[IAP2]MFI_APPDISCOVER error send fail \r\n ");
        }
    }
    else
    {
        LOG_I("[IAP2]MFI_APPDISCOVER error\r\n ");
    }

    return ret;
}

bool mfi_fea_app_stop_discovery_updates(iap2_link_info_t* link_info)
{
    bool ret = false;
    uint16_t total_payload_len = IAP2_CONTROL_SESSION_HEADER_SIZE;
    LOG_I( "%s", __func__);

    if(link_info == NULL)
    {
        LOG_W( "[IAP2]MFI_APPDISCOVER link_info is NULL");
        return false;
    }

    accessory_ident_state_t ident_state = mfi_fea_accessory_ident_device_state(link_info);
    if(IDENT_STATE_IDENT_ACCEPTED != ident_state)
    {
        LOG_I("[IAP2]MFI_APPDISCOVER iap2 ident state %d", ident_state);
        LOG_I("[IAP2]MFI_APPDISCOVER error ident invalid");
        return ret;
    }

    iap2_ctrl_sess_payload_t payload = {.header.som_msb = 0x40, .header.som_lsb = 0x40};

    payload.header.message_id_msb = StopAppDiscoveryUpdates >> 8;
    payload.header.message_id_lsb = StopAppDiscoveryUpdates & 0xFF;

    payload.header.message_len_msb = total_payload_len >> 8;
    payload.header.message_len_lsb = total_payload_len & 0xFF;

    ret = iap2_Link_adapter_send_control_session_data(link_info, total_payload_len, (uint8_t*)&payload);
    if (ret == false)
    {
        LOG_I("[IAP2]MFI_APPDISCOVER error send fail \r\n ");
    }

    return ret;
}
