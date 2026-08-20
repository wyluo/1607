#include "accessory_ident.h"
#include "iap2_link.h"
#include "iap2_link_adapter.h"
#include "apple_cert_adapter.h"
#include "feature_common_define.h"
#include "iap2_trans_adapter.h"
#include "iap2_tws_sync_manager.h"
#include "bthost_logger.h"

app_iap2_information_t* ident_info = NULL;
accessory_cb_t* ident_cb = NULL;
static osMutexId ident_info_mutex_id = NULL;
osMutexDef(ident_info_mutex);

accessory_ident_device_t ident_device[IAP2_IAP2_CONN_NUM];

static bool iap2_link_ident_device_is_valid(accessory_ident_device_t* device)
{
    bool ret = false;
    iap2_link_info_t* info = &device->link_info;
    for(int i=0; i<BTIF_BD_ADDR_SIZE; i++) // if address is all zero, it is invalid
    {
        if(info->addr.addr.address[i] != 0)
        {
            ret = true;
            break;
        }
    }
    LOG_I("[IAP2]%s: statu %d", __func__, ret);
    return ret;
}

static accessory_ident_device_t* search_accessory_ident_device_by_link_info( iap2_link_info_t* link_info)
{
    accessory_ident_device_t* device = NULL;

    for (int i = 0; i < IAP2_IAP2_CONN_NUM; i++)
    {
        device = &(ident_device[i]);

        if (device->link_info.type == link_info->type
            && memcmp(&(device->link_info.addr), &link_info->addr, sizeof(iap2_link_addr_t)) == 0)
        {
            return device;
        }
    }

    return NULL;
}

static accessory_ident_device_t* get_free_accessory_ident_device(void)
{
    accessory_ident_device_t* device = NULL;

    for (int i = 0; i < IAP2_IAP2_CONN_NUM; i++)
    {
        device = &(ident_device[i]);

        if (device->state == IDENT_STATE_NONE
            && !iap2_link_ident_device_is_valid(device))
        {
            memset(device, 0, sizeof(accessory_ident_device_t));
            device->state = IDENT_STATE_NONE;
            return device;
        }
    }

    return NULL;
}

static void clear_accessory_ident_device(accessory_ident_device_t* device)
{
    if (device)
    {
        memset(device, 0, sizeof(accessory_ident_device_t));
        device->state = IDENT_STATE_NONE;
    }
}

static void dump_iap2_link_ident_link_info(iap2_link_info_t* info)
{
    LOG_I("[IAP2]MFI_IAP2_IDENT_DUMP dump_iap2_link_ident_link_info");
    LOG_I("[IAP2]MFI_IAP2_IDENT_DUMP type %d", info->type);
    LOG_I("[IAP2]MFI_IAP2_IDENT_DUMP type %d 0x%x:0x%x:0x%x:0x%x:0x%x:0x%x",
                                    info->type,
                                    info->addr.addr.address[0],
                                    info->addr.addr.address[1],
                                    info->addr.addr.address[2],
                                    info->addr.addr.address[3],
                                    info->addr.addr.address[4],
                                    info->addr.addr.address[5]);
}

static void dump_all_iap2_link_ident_device()
{
    LOG_I("[IAP2]MFI_IAP2_IDENT_DUMP dump_all_iap2_link_ident_device");
    accessory_ident_device_t* device = NULL;

    for (int i = 0; i < IAP2_IAP2_CONN_NUM; i++)
    {
        device = &(ident_device[i]);
        
        LOG_I("[IAP2]MFI_IAP2_IDENT_DUMP i %d state %d type %d", i, device->state, device->link_info.type);
        LOG_I("[IAP2]MFI_IAP2_IDENT_DUMP type %d 0x%x:0x%x:0x%x:0x%x:0x%x:0x%x",
                                     device->link_info.type,
                                     device->link_info.addr.addr.address[0],
                                     device->link_info.addr.addr.address[1],
                                     device->link_info.addr.addr.address[2],
                                     device->link_info.addr.addr.address[3],
                                     device->link_info.addr.addr.address[4],
                                     device->link_info.addr.addr.address[5]);
    }
}

uint16_t iap2_ctrl_sess_add_param_SupportedExternalAccessoryProtocol(iap2_link_info_t* link_info, iap2_ctrl_sess_param_t *p)
{
    uint8_t total_param_len = 0;
    iap2_ctrl_sess_param_t* group_start = p;
    iap2_ctrl_sess_param_t* sub_param = NULL;
    uint8_t len_of_single_param = 0;
    uint8_t group_len = 0;
    app_iap2_ea_protocol_group_t* ea_group;

    for (uint8_t i = 0; i < ident_info->ea_group_count; i++)
    {
        ea_group = &ident_info->ea_group[i];

        group_len = 0;

        group_start = (iap2_ctrl_sess_param_t*)((uint8_t*)p + total_param_len);
        LOG_I("[IAP2]MFI_IDENT line %d i %d group_start %p", __LINE__, i, group_start);
        group_start->param_id_msb = IdentificationInformation_id_SupportedExternalAccessoryProtocol >> 8;
        group_start->param_id_lsb = IdentificationInformation_id_SupportedExternalAccessoryProtocol & 0xFF;
        group_len = IAP2_CONTROL_SESSION_PARAMETER_HEADER_SIZE;

        sub_param = (iap2_ctrl_sess_param_t*)((uint8_t*)group_start + group_len);
        LOG_I("[IAP2]MFI_IDENT line %d i %d ea_group->protocol_id %d", __LINE__, i, ea_group->protocol_id);
        len_of_single_param = iap2_ctrl_sess_add_param(sub_param, ExternalAccessoryProtocolGroup_id_ExternalAccessoryProtocolIdentifier, (uint8_t*)&ea_group->protocol_id, 1);
        group_len += len_of_single_param;

        sub_param = (iap2_ctrl_sess_param_t*)((uint8_t*)group_start + group_len);
        LOG_I("[IAP2]MFI_IDENT line %d i %d ea_group->ea_protocol_name %s", __LINE__, i, ea_group->ea_protocol_name);
        len_of_single_param = iap2_ctrl_sess_add_param(sub_param, ExternalAccessoryProtocolGroup_id_ExternalAccessoryProtocolName, (uint8_t*)(ea_group->ea_protocol_name), strlen((char*)ea_group->ea_protocol_name) + 1);
        group_len += len_of_single_param;

        sub_param = (iap2_ctrl_sess_param_t*)((uint8_t*)group_start + group_len);
        LOG_I("[IAP2]MFI_IDENT line %d i %d ea_group->match_action %d", __LINE__, i, ea_group->match_action);
        len_of_single_param = iap2_ctrl_sess_add_param(sub_param, ExternalAccessoryProtocolGroup_id_ExternalAccessoryMatchAction, (uint8_t*)&ea_group->match_action, 1);
        group_len += len_of_single_param;
        total_param_len += group_len;

        group_start->param_len_msb = group_len >> 8;
        group_start->param_len_lsb = group_len & 0xFF;
        LOG_I("[IAP2]MFI_IDENT line %d i %d total_param_len %d", __LINE__, i, total_param_len);
    }

    return total_param_len;
}

/*
 * Add Bluetotoh Transport component group
 */
uint8_t iap2_ctrl_sess_add_bluetooth_transport_component_group(iap2_ctrl_sess_param_t *p)
{
    iap2_ctrl_sess_param_t* group_start = p;
    uint8_t total_param_len = 0;
    uint8_t len_of_single_param = 0;
    uint8_t local_addr[6] = {0,};  // big-endian
    iap2_ctrl_sess_param_t* sub_param = NULL;

    group_start->param_id_msb = IdentificationInformation_id_BluetoothTransportComponent >> 8;
    group_start->param_id_lsb = IdentificationInformation_id_BluetoothTransportComponent & 0xFF;
    total_param_len += IAP2_CONTROL_SESSION_PARAMETER_HEADER_SIZE;

    sub_param = (iap2_ctrl_sess_param_t*)((uint8_t*)group_start + total_param_len);
    len_of_single_param = iap2_ctrl_sess_add_param(sub_param, BluetoothTransportComponent_id_TransportComponentIdentifier, ident_info->bt_trans_group->ComponentIdentifier, sizeof(ident_info->bt_trans_group->ComponentIdentifier));
    total_param_len += len_of_single_param;

    sub_param = (iap2_ctrl_sess_param_t*)((uint8_t*)group_start + total_param_len);
    len_of_single_param = iap2_ctrl_sess_add_param(sub_param, BluetoothTransportComponent_id_TransportComponentName, ident_info->bt_trans_group->ComponentName, strlen((char*)(ident_info->bt_trans_group->ComponentName)) + 1);
    total_param_len += len_of_single_param;

    sub_param = (iap2_ctrl_sess_param_t*)((uint8_t*)group_start + total_param_len);
    len_of_single_param = iap2_ctrl_sess_add_param(sub_param, BluetoothTransportComponent_id_TransportSupportsiAP2Connection, NULL, 0);
    total_param_len += len_of_single_param;

    sub_param = (iap2_ctrl_sess_param_t*)((uint8_t*)group_start + total_param_len);

    get_big_endian_bt_addr(local_addr);
    len_of_single_param = iap2_ctrl_sess_add_param(sub_param, BluetoothTransportComponent_id_BluetoothTransportMediaAccessControlAddress, local_addr, 6);
    total_param_len += len_of_single_param;

    group_start->param_len_msb = total_param_len >> 8;
    group_start->param_len_lsb = total_param_len & 0xFF;

    return total_param_len;
}

#define IAP2_IDENT_NAME_BUFFER_MAX_LEN (128)
static void mfi_fea_accessory_ident_device_parse_name(uint8_t *name, uint8_t *nv_bt_name)
{
    if(iap2_service_get_config()->enable_default_accessory_name)
    {
        if(nv_bt_name != NULL) // use bt name as iap2 service name
        {
            memcpy(name, nv_bt_name,
                         strlen((char *)nv_bt_name) > IAP2_IDENT_NAME_BUFFER_MAX_LEN ? \
                         IAP2_IDENT_NAME_BUFFER_MAX_LEN : strlen((char *)nv_bt_name)); // only copy btyes before last '\0'
            LOG_I("[IAP2] Get IAP2(BT) Name: %s", nv_bt_name);
        }
    }
    else
    {
        if(ident_info->Name != NULL) // use user custom name as iap2 service name
        {
            memcpy(name, ident_info->Name,
                         strlen((char *)ident_info->Name) > IAP2_IDENT_NAME_BUFFER_MAX_LEN ? \
                         IAP2_IDENT_NAME_BUFFER_MAX_LEN : strlen((char *)ident_info->Name)); // only copy btyes before last '\0'
            LOG_I("[IAP2] Get IAP2(USER) Name: %s", ident_info->Name);
        }
        else if(nv_bt_name != NULL)
        {
            memcpy(name, nv_bt_name,
                         strlen((char *)nv_bt_name) > IAP2_IDENT_NAME_BUFFER_MAX_LEN ? \
                         IAP2_IDENT_NAME_BUFFER_MAX_LEN : strlen((char *)nv_bt_name)); // only copy btyes before last '\0'
            LOG_I("[IAP2] Get IAP2(BT-Force) Name: %s", nv_bt_name);
        }
    }
}

void mfi_fea_accessory_ident_device_prepare_identinfo(accessory_ident_device_t* device, iap2_ctrl_sess_payload_t* payload, uint16_t* payload_len)
{
    mfi_fea_accessory_ident_lock();

    uint16_t len_of_single_param = 0;
    iap2_ctrl_sess_param_t* param_start = NULL;
    payload->header.message_id_msb = IdentificationInformation >> 8;
    payload->header.message_id_lsb = IdentificationInformation & 0xFF;
    uint16_t total_payload_len = IAP2_CONTROL_SESSION_HEADER_SIZE;
    uint8_t* p_param = NULL;
    uint8_t name[IAP2_IDENT_NAME_BUFFER_MAX_LEN + 1] = {0};
    uint8_t* nv_bt_name = (uint8_t *)nvrec_dev_get_bt_name();

    // start add param
    mfi_fea_accessory_ident_device_parse_name(name, nv_bt_name);  // get iap2 accessory name: choice from [nv_bt_name, ident_info->name]
    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_Name, name, strlen((char*)(name)) + 1);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_ModelIdentifier, ident_info->ModelIdentifier, strlen((char*)ident_info->ModelIdentifier) + 1);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_Manufacturer, ident_info->Manufacturer, strlen((char*)ident_info->Manufacturer) + 1);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_SerialNumber, ident_info->SerialNumber, strlen((char*)ident_info->SerialNumber) + 1);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_FirmwareVersion, ident_info->firmware_version, strlen((char*)ident_info->firmware_version) + 1);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_HardwareVersion, ident_info->HardwareVersion, strlen((char*)ident_info->HardwareVersion) + 1);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_MessagesSentByAccessory, ident_info->MessagesSentByAccessory, ident_info->len_MessagesSentByAccessory);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_MessagesReceivedFromDevice, ident_info->MessagesReceivedFromDevice, ident_info->len_MessagesReceivedFromDevice);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_PowerProvidingCapability, ident_info->PowerProvidingCapability, ident_info->len_PowerProvidingCapability);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_MaximumCurrentDrawnFromDevice, ident_info->MaximumCurrentDrawnFromDevice, ident_info->len_MaximumCurrentDrawnFromDevice);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param_SupportedExternalAccessoryProtocol(&device->link_info, param_start);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_AppMatchTeamID, ident_info->AppMatchTeamId, strlen((char *)ident_info->AppMatchTeamId) + 1);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_CurrentLanguage, ident_info->CurrentLanguage, ident_info->len_CurrentLanguage);
    total_payload_len += len_of_single_param;

    p_param = ident_info->SupportedLanguage;
    for (; *p_param != 0; p_param += 3)
    {
        param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
        len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_SupportedLanguage, p_param, 3);
        total_payload_len += len_of_single_param;
    }

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_bluetooth_transport_component_group(param_start);
    total_payload_len += len_of_single_param;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)payload + total_payload_len);
    len_of_single_param = iap2_ctrl_sess_add_param(param_start, IdentificationInformation_id_ProductPlanUID, ident_info->ProductPlanUID, strlen((char*)ident_info->ProductPlanUID) + 1);
    total_payload_len += len_of_single_param;

    payload->header.message_len_msb = total_payload_len >> 8;
    payload->header.message_len_lsb = total_payload_len & 0xFF;
    *payload_len = total_payload_len;

    mfi_fea_accessory_ident_unlock();
}

static void mfi_fea_accessory_ident_info_print()
{
    LOG_I("[IAP2]%s:", __func__);

    app_iap2_ea_protocol_group_t* ea_group = NULL;
    char print_temp_buff[51] = {0};
    char *iap2_name = iap2_service_get_config()->enable_default_accessory_name ? (char *)nvrec_dev_get_bt_name() : (char *)ident_info->Name;

    LOG_I("[IAP2]Name[id-%d]: %s", IdentificationInformation_id_Name, iap2_name);
    LOG_I("[IAP2]ModelIdentifier[id-%d, ML:%d]: %s", IdentificationInformation_id_ModelIdentifier, ModelIdentifierMaxLen, ident_info->ModelIdentifier);
    LOG_I("[IAP2]Manufacturer[id-%d, ML:%d]: %s", IdentificationInformation_id_Manufacturer, ManufacturerMaxLen, ident_info->Manufacturer);
    LOG_I("[IAP2]SerialNumber[id-%d, ML:%d]: %s", IdentificationInformation_id_SerialNumber, SerialNumberMaxLen, ident_info->SerialNumber);
    LOG_I("[IAP2]Firmware_version[id-%d, ML:%d]: %s", IdentificationInformation_id_FirmwareVersion, FirmwareVersionMaxLen, ident_info->firmware_version);
    LOG_I("[IAP2]HardwareVersion[id-%d, ML:%d]: %s", IdentificationInformation_id_HardwareVersion, HardwareVersionMaxLen, ident_info->HardwareVersion);

    memset(print_temp_buff, 0, sizeof(print_temp_buff));
    for(int i = 0; i < ident_info->len_MessagesSentByAccessory; i++)
    {
        sprintf(print_temp_buff + (i*5), "0x%02x ", ident_info->MessagesSentByAccessory[i]);
    }
    LOG_I("[IAP2]MessagesSentByAccessory[id-%d, ML:%d]: %s", IdentificationInformation_id_MessagesSentByAccessory, MessagesSentByAccessoryMaxLen, print_temp_buff); // MessagesSentByAccessory

    memset(print_temp_buff, 0, sizeof(print_temp_buff));
    for(int i = 0; i < ident_info->len_MessagesReceivedFromDevice; i++)
    {
        sprintf(print_temp_buff + (i*5), "0x%02x ", ident_info->MessagesReceivedFromDevice[i]);
    }
    LOG_I("[IAP2]MessagesReceivedFromDevice[id-%d, ML:%d]: %s", IdentificationInformation_id_MessagesReceivedFromDevice, MessagesReceivedFromDeviceMaxLen, print_temp_buff); // MessagesReceivedFromDevice

    memset(print_temp_buff, 0, sizeof(print_temp_buff));
    for(int i = 0; i < ident_info->len_PowerProvidingCapability; i++)
    {
        sprintf(print_temp_buff + (i*5), "0x%02x ", ident_info->PowerProvidingCapability[i]);
    }
    LOG_I("[IAP2]PowerProvidingCapability[id-%d, ML:%d]: %s", IdentificationInformation_id_PowerProvidingCapability, PowerProvidingCapabilityMaxLen, print_temp_buff); // PowerProvidingCapability

    memset(print_temp_buff, 0, sizeof(print_temp_buff));
    for(int i = 0; i < ident_info->len_MaximumCurrentDrawnFromDevice; i++)
    {
        sprintf(print_temp_buff + (i*5), "0x%02x ", ident_info->MaximumCurrentDrawnFromDevice[i]);
    }
    LOG_I("[IAP2]MaximumCurrentDrawnFromDevice[id-%d, ML:%d]: %s", IdentificationInformation_id_MaximumCurrentDrawnFromDevice, MaximumCurrentDrawnFromDeviceMaxLen, print_temp_buff); // MaximumCurrentDrawnFromDevice

    // SupportedExternalAccessoryProtocol
    for (uint8_t i = 0; i < ident_info->ea_group_count; i++)
    {
        LOG_I("[IAP2]SupportedExternalAccessoryProtocol[id-%d]: Protocol = %d", IdentificationInformation_id_SupportedExternalAccessoryProtocol, i);
        ea_group = &ident_info->ea_group[i];

        LOG_I("[IAP2]   ExternalAccessoryProtocolIdentifier[id-%d]: %d", ExternalAccessoryProtocolGroup_id_ExternalAccessoryProtocolIdentifier, ea_group->protocol_id);
        LOG_I("[IAP2]   ExternalAccessoryProtocolName[id-%d, ML:40]: %s", ExternalAccessoryProtocolGroup_id_ExternalAccessoryProtocolName, ea_group->ea_protocol_name);
        LOG_I("[IAP2]   ExternalAccessoryMatchAction[id-%d]: %d", ExternalAccessoryProtocolGroup_id_ExternalAccessoryMatchAction, ea_group->match_action);
    }

    LOG_I("[IAP2]AppMatchTeamID[id-%d, ML:%d]: %s", IdentificationInformation_id_AppMatchTeamID, AppMatchTeamIdMaxLen, ident_info->AppMatchTeamId);
    LOG_I("[IAP2]CurrentLanguage[id-%d, ML:%d]: %s", IdentificationInformation_id_CurrentLanguage, CurrentLanguageMaxLen, ident_info->CurrentLanguage);
    LOG_I("[IAP2]SupportedLanguage[id-%d, ML:%d]: %s", IdentificationInformation_id_SupportedLanguage, SupportedLanguageMaxLen, ident_info->SupportedLanguage);

    // transport_component_group
    LOG_I("[IAP2]BluetoothTransportComponent[id-%d]:", IdentificationInformation_id_BluetoothTransportComponent);
    memset(print_temp_buff, 0, sizeof(print_temp_buff));
    for(int i = 0; i < sizeof(ident_info->bt_trans_group->ComponentIdentifier); i++)
    {
        sprintf(print_temp_buff + (i*5), "0x%02x ", ident_info->bt_trans_group->ComponentIdentifier[i]);
    }
    LOG_I("[IAP2]   TransportComponentIdentifier[id-%d]: %s", BluetoothTransportComponent_id_TransportComponentIdentifier, print_temp_buff); // ComponentIdentifier
    LOG_I("[IAP2]   TransportComponentName[id-%d, ML:%d]: %s", BluetoothTransportComponent_id_TransportComponentName, BluetoothTransportComponentNameMaxLen, ident_info->bt_trans_group->ComponentName);
    LOG_I("[IAP2]   TransportSupportsiAP2Connection[id-%d]: NONE", BluetoothTransportComponent_id_TransportSupportsiAP2Connection);
    LOG_I("[IAP2]   BluetoothTransportMediaAccessControlAddress[id-%d]: local address[big-endian]", BluetoothTransportComponent_id_BluetoothTransportMediaAccessControlAddress);

    LOG_I("[IAP2]ProductPlanUID[id-%d, ML:%d]: %s", IdentificationInformation_id_ProductPlanUID, ProductPlanUIDMaxLen, ident_info->ProductPlanUID);
}

void mfi_fea_accessory_ident_device_handle_ctrl_session_data(accessory_ident_device_t* device, uint16_t data_len, uint8_t* data)
{
    uint16_t total_payload_len = 0;
    iap2_ctrl_sess_payload_header_t *ctrl_data = (iap2_ctrl_sess_payload_header_t*)data;
    iap2_ctrl_sess_payload_t payload = {.header.som_msb = 0x40, .header.som_lsb = 0x40};

    uint16_t message_id = (ctrl_data->message_id_msb << 8) | ctrl_data->message_id_lsb;

    LOG_I("[IAP2]MFI_IDENT_recv_ctrl, message_id 0x%x", message_id);
    switch (message_id)
    {
    case StartIdentification:
    {
        mfi_fea_accessory_ident_device_prepare_identinfo(device, &payload, &total_payload_len);
        if (total_payload_len > 0)
        {
            iap2_Link_adapter_send_control_session_data(&device->link_info, total_payload_len, (uint8_t*)&payload);
        }
    }
        break;
    case IdentificationAccepted:
    {
        LOG_I("[IAP2]MFI_IDENT, IdentificationAccepted");
        device->state = IDENT_STATE_IDENT_ACCEPTED;
         // for test app_launch. test ok
         // uint8_t weixin[] = "com.tencent.xin";
         // mfi_fea_app_launch(&device->link_info, weixin, strlen((char *)weixin)+1, AppLaunchMethod_id_without_user_alert);
#ifdef BT_SVC_MODULE_IBRT_ENABLED
        iap2_tws_sync_trigger(IAP2_TWS_SYNC_IDENT_ACCEPTED, &device->link_info.addr.addr);
#endif
        if (ident_cb && ident_cb->ident_state_cb)
        {
            ident_cb->ident_state_cb((uint8_t*)&(device->link_info.addr.addr), true);
        }
    }
        break;
    case IdentificationRejected:
    {
        LOG_I("[IAP2]MFI_IDENT_ERROR, rejected, plz check");
        // device->state = IDENT_STATE_IDENT_FAILED;
        if (ident_cb && ident_cb->ident_state_cb)
        {
            ident_cb->ident_state_cb((uint8_t*)&(device->link_info.addr.addr), false);
        }
        clear_accessory_ident_device(device);
    }
        break;
    default:

        break;
    }
}

void mfi_fea_accessory_ident_device_handle_event(const iap2_link_info_t* link_info, IAP2_CONN_EVENT_T event, iap2_subscriber_callback_param_t* param)
{
    LOG_I("[IAP2]%s: event %d", __func__, event);
    accessory_ident_device_t* device = search_accessory_ident_device_by_link_info((iap2_link_info_t*)link_info);

    switch (event)
    {
    case IAP2_CONN_EVENT_OPEN:
    {
        if (device)
        {
            LOG_I("[IAP2]MFI_IDENT_ERROR, already has device, plz check");
            return;
        }

        device = get_free_accessory_ident_device();
        if (device)
        {
            device->state = IDENT_STATE_NONE;
            device->link_info.type = link_info->type;
            memcpy(&device->link_info.addr, &link_info->addr, sizeof(iap2_link_addr_t));
            dump_iap2_link_ident_link_info((iap2_link_info_t*)link_info);
            return;
        }
        else
        {
            LOG_I("[IAP2]MFI_IDENT_ERROR line %d device NULL[OPEN]", __LINE__);
            dump_iap2_link_ident_link_info((iap2_link_info_t*)link_info);
            dump_all_iap2_link_ident_device();
            return;
        }
    }
        break;
    case IAP2_CONN_EVENT_CLOSE:
    {
        if (device == NULL)
        {
            LOG_I("[IAP2]MFI_IDENT_ERROR line %d device NULL[CLOSE]", __LINE__);
            dump_iap2_link_ident_link_info((iap2_link_info_t*)link_info);
            dump_all_iap2_link_ident_device();
            return;
        }
        
        clear_accessory_ident_device(device);
    }
        break;
    case IAP2_CONN_EVENT_TXDONE:
        break;
    case IAP2_CONN_EVENT_RECV_CTRL_DATA:
    {
        if (device == NULL)
        {
            LOG_I("[IAP2]MFI_IDENT_ERROR line %d device NULL[RECV_CTRL_DATA]", __LINE__);
            dump_iap2_link_ident_link_info((iap2_link_info_t*)link_info);
            dump_all_iap2_link_ident_device();
            return;
        }

        mfi_fea_accessory_ident_device_handle_ctrl_session_data(device, param->recv_ctrl_data.data_len, param->recv_ctrl_data.data);
    }
        break;
    default:
        LOG_I("[IAP2]MFI_IDENT_ERROR line %d uninterested event", __LINE__);
        break;
    }
}

uint32_t mfi_fea_accessory_ident_devcie_save_ctx(iap2_link_info_t* link_info, uint8_t *buf, uint32_t buf_len)
{
    uint32_t offset = 0;
    accessory_ident_device_t* device = search_accessory_ident_device_by_link_info(link_info);
    if (device == NULL)
    {
        buf[offset++] = false;
        return offset;
    }

    buf[offset++] = true;
    buf[offset++] = device->state;
    LOG_I("[IAP2]MFI_IDENT_SAVE line %d state %d", __LINE__, device->state);

    return offset;
}

uint32_t mfi_fea_accessory_ident_devcie_restore_ctx(iap2_link_info_t* link_info, uint8_t *buf, uint32_t buf_len)
{
    uint32_t offset = 0;
    accessory_ident_device_t* device = NULL;

    if (buf[offset++] == false)
    {
        LOG_I("[IAP2]MFI_IDENT_RESTORE line %d no ctx", __LINE__);
        return offset;
    }

    device = search_accessory_ident_device_by_link_info(link_info);

    if (device == NULL)
    {
        device = get_free_accessory_ident_device();
        if (device == NULL)
        {
            LOG_I("[IAP2]MFI_IDENT_RESTORE line %d no free device", __LINE__);
            // todo: dump all device
            return offset;
        }

        device->link_info.type = link_info->type;
        memcpy(&(device->link_info.addr), &(link_info->addr), sizeof(iap2_link_addr_t));
    }

    device->state = buf[offset++];
    LOG_I("[IAP2]MFI_IDENT_RESTORE line %d state %d", __LINE__, device->state);

    return offset;
}

accessory_ident_state_t mfi_fea_accessory_ident_device_state(iap2_link_info_t* link_info)
{
    accessory_ident_device_t* device = search_accessory_ident_device_by_link_info(link_info);

    if (device == NULL)
    {
        return IDENT_STATE_NONE;
    }
    else
    {
        return device->state;
    }
}

bool mfi_fea_accessory_ident_any_device_connected(void)
{
    for (int i = 0; i < IAP2_IAP2_CONN_NUM; i++)
    {
        if (iap2_link_ident_device_is_valid(&ident_device[i]))
        {
            return true;
        }
    }
    return false;
}

void mfi_fea_accessory_ident_lock(void)
{
    if (ident_info_mutex_id)
    {
        osMutexWait(ident_info_mutex_id, osWaitForever);
    }
}

void mfi_fea_accessory_ident_unlock(void)
{
    if (ident_info_mutex_id)
    {
        osMutexRelease(ident_info_mutex_id);
    }
}

void mfi_fea_accessory_ident_init(app_iap2_information_t* iap2_info, accessory_cb_t* cb)
{
    LOG_I("[IAP2]MFI_IDENT_INIT line %d ", __LINE__);

    ident_info = iap2_info;
    ident_cb = cb;

    if (ident_info_mutex_id == NULL)
    {
        ident_info_mutex_id = osMutexCreate((osMutex(ident_info_mutex)));
        if (!ident_info_mutex_id)
        {
            ASSERT(0, "[%s][%d]: create mutex failed", __func__, __LINE__);
        }
    }

    for (uint8_t i = 0; i < IAP2_IAP2_CONN_NUM; i++)
    {
        memset(&ident_device[i], 0, sizeof(accessory_ident_device_t));
        ident_device[i].state = IDENT_STATE_NONE;
    }

    // if enable, this action will print info
    if(iap2_service_get_config()->enable_print_info_when_initialed)
    {
        mfi_fea_accessory_ident_info_print();
    }

    iap2_link_adapter_add_subscriber_callback(mfi_fea_accessory_ident_device_handle_event,
                                              (IAP2_CONN_EVENT_OPEN
                                              | IAP2_CONN_EVENT_CLOSE
                                              | IAP2_CONN_EVENT_TXDONE
                                              | IAP2_CONN_EVENT_RECV_CTRL_DATA));
}