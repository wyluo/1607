#include "ext_accessory.h"
#include "feature_common_define.h"
#include "bts_bt_if.h"
#include "bts_tws_api.h"
#include "bts_tws_ctrl_thread.h"
#include "bts_ibrt_tws_switch.h"
#include "bthost_logger.h"
#include "iap2_tws_sync_manager.h"

accessory_cb_t* ea_cb = NULL;

static void mfi_fea_ext_accessory_device_clear_session(ea_device_t *ea_device);

ea_device_t ea_device[IAP2_IAP2_CONN_NUM];

static ea_device_t* search_ea_device_by_link_info(iap2_link_info_t* link_info)
{
    ea_device_t* device = NULL;

    for (int i = 0; i < IAP2_IAP2_CONN_NUM; i++)
    {
        device = &(ea_device[i]);

        if (device->link_info.type == link_info->type
            && memcmp(&(device->link_info.addr), &link_info->addr, sizeof(iap2_link_addr_t)) == 0)
        {
            return device;
        }
    }

    return NULL;
}

static void clear_ea_device(ea_device_t* device)
{
    device->dev_state = EA_DEVICE_STATE_CLOSE;
    memset(&(device->link_info), 0, sizeof(iap2_link_info_t));
    mfi_fea_ext_accessory_device_clear_session(device);
}

static ea_device_t* get_free_ea_device(void)
{
    ea_device_t* device = NULL;

    for (int i = 0; i < IAP2_IAP2_CONN_NUM; i++)
    {
        device = &(ea_device[i]);

        if (device->dev_state == EA_DEVICE_STATE_CLOSE)
        {
            clear_ea_device(device);
            return device;
        }
    }

    return NULL;
}

static void dump_all_ea_device(void)
{
    ea_device_t* device = NULL;
    LOG_I("[IAP2]MFI_EA dump_all_ea_device");
    for (int i = 0; i < IAP2_IAP2_CONN_NUM; i++)
    {
        device = &(ea_device[i]);
        LOG_I("[IAP2]i %d state %d type %d", i, device->dev_state, device->link_info.type);
        LOG_I("[IAP2]MFI_EA_DUMP type %d 0x%x:0x%x:0x%x:0x%x:0x%x:0x%x",
                                    device->link_info.type,
                                     device->link_info.addr.addr.address[0],
                                     device->link_info.addr.addr.address[1],
                                     device->link_info.addr.addr.address[2],
                                     device->link_info.addr.addr.address[3],
                                     device->link_info.addr.addr.address[4],
                                     device->link_info.addr.addr.address[5]);

        for (int j = 0; j < SESSION_COUNT_MAX; j++)
        {
            LOG_I("[IAP2]MFI_EA_DUMP j %d state %d pro_id 0x%x sess_id 0x%x", j,
                    device->pro_group[j].state,
                    device->pro_group[j].protocol_id,
                    device->pro_group[j].protocol_sess_id);
        }
    }

    return;
}

static void dump_iap2_link_ea_link_info(iap2_link_info_t* info)
{
    LOG_I("[IAP2]MFI_IAP2_EA_DUMP dump_iap2_link_ea_link_info");
    LOG_I("[IAP2]MFI_IAP2_EA_DUMP type %d", info->type);
    LOG_I("[IAP2]MFI_IAP2_EA_DUMP type %d 0x%x:0x%x:0x%x:0x%x:0x%x:0x%x",
                                    info->type,
                                    info->addr.addr.address[0],
                                    info->addr.addr.address[1],
                                    info->addr.addr.address[2],
                                    info->addr.addr.address[3],
                                    info->addr.addr.address[4],
                                    info->addr.addr.address[5]);
}

static void dump_all_iap2_link_ea_device()
{
    LOG_I("[IAP2]MFI_IAP2_EA_DUMP dump_all_iap2_link_ea_device");
    ea_device_t* device = NULL;

    for (int i = 0; i < IAP2_IAP2_CONN_NUM; i++)
    {
        device = &(ea_device[i]);
        
        LOG_I("[IAP2]MFI_IAP2_EA_DUMP i %d state %d type %d", i, device->dev_state, device->link_info.type);
        LOG_I("[IAP2]MFI_IAP2_EA_DUMP type %d 0x%x:0x%x:0x%x:0x%x:0x%x:0x%x",
                                     device->link_info.type,
                                     device->link_info.addr.addr.address[0],
                                     device->link_info.addr.addr.address[1],
                                     device->link_info.addr.addr.address[2],
                                     device->link_info.addr.addr.address[3],
                                     device->link_info.addr.addr.address[4],
                                     device->link_info.addr.addr.address[5]);
    }
}

void mfi_fea_ea_device_handle_ctrl_session_data(ea_device_t* device, uint16_t data_len, uint8_t* data)
{
    iap2_ctrl_sess_payload_header_t *ctrl_data = (iap2_ctrl_sess_payload_header_t*)data;
    uint16_t message_len = ((ctrl_data->message_len_msb << 8) | ctrl_data->message_len_lsb) - IAP2_CONTROL_SESSION_HEADER_SIZE;
    uint16_t message_id = (ctrl_data->message_id_msb << 8) | ctrl_data->message_id_lsb;
    uint8_t protocol_id = 0;
    uint16_t session_id = 0;
    iap2_ctrl_sess_param_t*  param = NULL;
    uint16_t param_len = 0;

    LOG_I("[IAP2]MFI_EA_RECV_CTRL message_id 0x%x message_len %d", message_id, message_len);

    switch (message_id)
    {
        case StartExternalAccessoryProtocolSession:
            param = (iap2_ctrl_sess_param_t*) ((uint8_t*)data + IAP2_CONTROL_SESSION_HEADER_SIZE);
            while (message_len > IAP2_CONTROL_SESSION_PARAMETER_HEADER_SIZE)
            {
                param_len = param->param_id_msb << 8 | param->param_len_lsb;
                protocol_id = param->data[0];
                message_len -= param_len;
                LOG_I("[IAP2]MFI_EA_START_EA, protocol_id 0x%x param_len %d left_mess_len %d", protocol_id, param_len, message_len);

                param = (iap2_ctrl_sess_param_t*)((uint8_t*)param + param_len);
                param_len = param->param_id_msb << 8 | param->param_len_lsb;
                session_id = param->data[0] << 8 | param->data[1];
                message_len -= param_len;
                LOG_I("[IAP2]MFI_EA_START_EA session_id 0x%x param_len %d left_mess_len %d", session_id, param_len, message_len);

                for (int j =0; j < SESSION_COUNT_MAX; j++)
                {
                    if (device->pro_group[j].protocol_id_valid && device->pro_group[j].protocol_id == protocol_id)
                    {
                        device->pro_group[j].state = EA_SESSION_STATE_OPEN;
                        device->pro_group[j].protocol_sess_id = session_id;
                        if (ea_cb && ea_cb->start_ea_cb)
                        {
                            ea_cb->start_ea_cb((uint8_t*)&(device->link_info.addr.addr), protocol_id, session_id);
                            LOG_I("[IAP2]MFI_EA_START_EA j %d cus 0x%x 0x%x 0x%x", j, device->pro_group[j].protocol_id, device->pro_group[j].protocol_sess_id, device->pro_group[j].state);
                        }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
                        iap2_tws_sync_trigger(IAP2_TWS_SYNC_EA_SESSION_START, &device->link_info.addr.addr);
#endif
                        // mfi_fea_ext_accessory_send_status_ea_session(&device->link_info, session_id, SessionStatusOK);
                    }
                }

                param = (iap2_ctrl_sess_param_t*)((uint8_t*)param + param_len);
            }
        break;
        case StopExternalAccessoryProtocolSession:
            param = (iap2_ctrl_sess_param_t*) ((uint8_t*)data + IAP2_CONTROL_SESSION_HEADER_SIZE);
            while (message_len > IAP2_CONTROL_SESSION_PARAMETER_HEADER_SIZE)
            {
                param = (iap2_ctrl_sess_param_t*)((uint8_t*)param + param_len);
                param_len = param->param_id_msb << 8 | param->param_len_lsb;
                session_id = param->data[0] << 8 | param->data[1];
                message_len -= param_len;
                LOG_I("[IAP2]MFI_EA_STOP_EA session_id 0x%x param_len %d left_mess_len %d", session_id, param_len, message_len);

                for (int j =0; j < SESSION_COUNT_MAX; j++)
                {
                    if (device->pro_group[j].protocol_id_valid && device->pro_group[j].protocol_sess_id == session_id)
                    {
                        device->pro_group[j].state = EA_SESSION_STATE_CLOSE;
                        device->pro_group[j].protocol_sess_id = 0;
                        if (ea_cb && ea_cb->stop_ea_cb)
                        {
                            ea_cb->stop_ea_cb((uint8_t*)&(device->link_info.addr.addr), device->pro_group[j].protocol_id);
                            LOG_I("[IAP2]MFI_EA_STOP_EA j %d cus 0x%x 0x%x 0x%x", j, device->pro_group[j].protocol_id, device->pro_group[j].protocol_sess_id, device->pro_group[j].state);
                        }
                        // mfi_fea_ext_accessory_send_status_ea_session(&device->link_info, session_id, SessionClose);
                    }
                }

                param = (iap2_ctrl_sess_param_t*)((uint8_t*)param + param_len);
            }
        break;

        default:
        break;
    }

    return;
}

void mfi_fea_ea_device_handle_ea_session_data(ea_device_t* device, uint16_t data_len, uint8_t* data)
{
    iap2_ea_sess_payload_t* payload = (iap2_ea_sess_payload_t*)data;
    uint16_t session_id = payload->sess_id_B0 << 8 |  payload->sess_id_B1;
    LOG_I("[IAP2]MFI_EA, recv ea session 0x%x 0x%x 0x%x",  payload->sess_id_B0,  payload->sess_id_B1, session_id);

    for (int j =0; j < SESSION_COUNT_MAX; j++)
    {
        LOG_I("[IAP2]MFI_EA, recv ea session j %d vaild %d sess_id %d", j, device->pro_group[j].protocol_id_valid, device->pro_group[j].protocol_sess_id);
        if (device->pro_group[j].protocol_id_valid && device->pro_group[j].protocol_sess_id == session_id)
        {
            if (ea_cb && ea_cb->ea_data_recv_cb)
            {
                ea_cb->ea_data_recv_cb((uint8_t*)&(device->link_info.addr.addr), device->pro_group[j].protocol_id, data_len - IAP2_EA_SESSION_ID_LEN, data + IAP2_EA_SESSION_ID_LEN);
            }
        }
    }
    return;
}

void mfi_fea_ea_device_handle_event(const iap2_link_info_t* link_info, IAP2_CONN_EVENT_T event, iap2_subscriber_callback_param_t* param)
{
    LOG_I("[IAP2]%s: event 0x%d", __func__, event);
    ea_device_t* device = search_ea_device_by_link_info((iap2_link_info_t*)link_info);

    switch (event)
    {
    case IAP2_CONN_EVENT_OPEN:
        {
#ifdef BT_SVC_MODULE_IBRT_ENABLED
            iap2_tws_sync_on_link_open(link_info);
#endif

            if (device)
            {
                LOG_I("[IAP2]MFI_EA_ERROR, already has device, plz check");
                return;
            }

            device = get_free_ea_device();
            if (device)
            {
                device->dev_state = EA_DEVICE_STATE_OPEN;
                device->link_info.type = link_info->type;
                memcpy(&device->link_info.addr, &link_info->addr, sizeof(iap2_link_addr_t));
                dump_iap2_link_ea_link_info((iap2_link_info_t*)link_info);
                return;
            }
            else
            {
                LOG_I("[IAP2]MFI_EA_ERROR line %d device NULL[OPEN]", __LINE__);
                dump_iap2_link_ea_link_info((iap2_link_info_t*)link_info);
                dump_all_iap2_link_ea_device();
                return;
            }
        }
        break;
    case IAP2_CONN_EVENT_CLOSE:
        {
            if (device == NULL)
            {
                LOG_I("[IAP2]MFI_EA_ERROR line %d device NULL[CLOSE]", __LINE__);
                dump_iap2_link_ea_link_info((iap2_link_info_t*)link_info);
                dump_all_iap2_link_ea_device();
                return;
            }

#ifdef BT_SVC_MODULE_IBRT_ENABLED
            iap2_tws_sync_on_link_close(link_info);
#endif

            for (int j =0; j < SESSION_COUNT_MAX; j++)
            {
                LOG_I("[IAP2]MFI_EA, recv conn close j %d vaild %d state %d", j, device->pro_group[j].protocol_id_valid, device->pro_group[j].state);
                if (device->pro_group[j].protocol_id_valid && device->pro_group[j].state == EA_SESSION_STATE_OPEN)
                {
                    if (ea_cb && ea_cb->stop_ea_cb)
                    {
                        ea_cb->stop_ea_cb((uint8_t*)&(device->link_info.addr.addr), device->pro_group[j].protocol_id);
                        LOG_I("[IAP2]MFI_EA_STOP_EA j %d cus 0x%x 0x%x 0x%x", j, device->pro_group[j].protocol_id, device->pro_group[j].protocol_sess_id, device->pro_group[j].state);
                    }
                }
            }

            clear_ea_device(device);
        }
        break;
    case IAP2_CONN_EVENT_RECV_CTRL_DATA:
        {
            if (device == NULL)
            {
                LOG_I("[IAP2]MFI_EA_ERROR line %d device NULL[RECV_CTRL_DATA]", __LINE__);
                dump_iap2_link_ea_link_info((iap2_link_info_t*)link_info);
                dump_all_iap2_link_ea_device();
                return;
            }

            mfi_fea_ea_device_handle_ctrl_session_data(device, param->recv_ctrl_data.data_len, param->recv_ctrl_data.data);
        }
        break;
    case IAP2_CONN_EVENT_RECV_EA_DATA:
        {
            if (device == NULL)
            {
                LOG_I("[IAP2]MFI_EA_ERROR line %d device NULL[RECV_EA_DATA]", __LINE__);
                dump_iap2_link_ea_link_info((iap2_link_info_t*)link_info);
                dump_all_iap2_link_ea_device();
                return;
            }

            mfi_fea_ea_device_handle_ea_session_data(device, param->recv_ea_data.data_len, param->recv_ea_data.data);
        }
        break;
    case IAP2_CONN_EVENT_TXDONE:
        {
            if (device == NULL)
            {
                LOG_I("[IAP2]MFI_EA_ERROR line %d device NULL[TX_DONE]", __LINE__);
                dump_iap2_link_ea_link_info((iap2_link_info_t*)link_info);
                dump_all_iap2_link_ea_device();
                return;
            }

            if (ea_cb && ea_cb->ea_data_tx_done_cb)
            {
                ea_cb->ea_data_tx_done_cb((uint8_t*)&(device->link_info.addr.addr));
            }
        }
        break;
    default:
        break;
    }
}

void mfi_fea_ext_accessory_device_clear_session(ea_device_t *device)
{
    if (device == NULL)
    {
        LOG_I("[IAP2]MFI_EXT_ACCESSORY_INIT line %d device NULL", __LINE__);
        return;
    }

    for (int j = 0; j < SESSION_COUNT_MAX; j++)
    {
        // only clear state and protocol_sess_id
        device->pro_group[j].state = EA_SESSION_STATE_CLOSE;
        device->pro_group[j].protocol_sess_id = 0;
    }

    return;
}

bool mfi_fea_ext_accessory_check_send_data_state(iap2_link_info_t* link_info)
{
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    bool is_role_switch = bts_ibrt_conn_is_tws_role_switching(&(link_info->addr.addr));
    if (is_role_switch)
    {
        LOG_I("[IAP2]MFI_EXT_SEND_DATA role_switch can't send");
        return false;
    }
    bool is_master = bts_bt_if_is_dev_link_connected(&(link_info->addr.addr));
    if (!is_master)
    {
        LOG_I("[IAP2]MFI_EXT_SEND_DATA ibrt_slave can't send");
        return false;
    }
    return true;
#else
    return true;
#endif
}

bool mfi_fea_ext_accessory_send_data(uint8_t* addr, uint16_t protocol_id, uint16_t len, uint8_t* buf)
{
    uint16_t protocol_sess_id = 0;
    iap2_ea_sess_payload_t ea_paylod;
    iap2_link_info_t link_info;
    ea_device_t* device = NULL;

    memcpy(&(link_info.addr.addr), addr, sizeof(bt_bdaddr_t));
    link_info.type = IAP2_LINK_TYPE_BT;

    LOG_I("[IAP2]MFI_EA_SEND_DATA protocol_id 0x%x len %d", protocol_id, len);
    LOG_I("[IAP2]MFI_EA_SEND_DATA type %d 0x%x:0x%x:0x%x:0x%x:0x%x:0x%x",
                                        link_info.type,
                                        link_info.addr.addr.address[0],
                                        link_info.addr.addr.address[1],
                                        link_info.addr.addr.address[2],
                                        link_info.addr.addr.address[3],
                                        link_info.addr.addr.address[4],
                                        link_info.addr.addr.address[5]);

    device = search_ea_device_by_link_info(&link_info);

    // search device
    if (device == NULL || device->dev_state != EA_DEVICE_STATE_OPEN)
    {
        LOG_I("[IAP2]MFI_EA_SEND_DATA ERROR line %d device NULL", __LINE__);
        dump_all_ea_device();
        return false;
    }

    // search protocol session id
    for (int j =0; j < SESSION_COUNT_MAX; j++)
    {
        if (device->pro_group[j].protocol_id_valid == true \
            && device->pro_group[j].protocol_id == protocol_id \
            && device->pro_group[j].state == EA_SESSION_STATE_OPEN)
        {
            protocol_sess_id = device->pro_group[j].protocol_sess_id;
            goto send_ea_data;
        }
    }
    LOG_I("[IAP2]MFI_EA_SEND_DATA line %d find no session", __LINE__);
    dump_all_ea_device();
    return false;

send_ea_data:
    memset(&ea_paylod, 0, sizeof(iap2_ea_sess_payload_t));
    ea_paylod.sess_id_B0 = protocol_sess_id >> 8;
    ea_paylod.sess_id_B1 = protocol_sess_id & 0xFF;
    memcpy(ea_paylod.data, buf, len);

    return iap2_Link_adapter_send_ea_session_data(&link_info, len+2, (uint8_t*)&ea_paylod);
}

uint32_t mfi_fea_ext_accessory_devcie_save_ctx(iap2_link_info_t* link_info, uint8_t *buf, uint32_t buf_len)
{
    uint32_t offset = 0;
    ea_device_t* target_ea_device = search_ea_device_by_link_info(link_info);

    if (target_ea_device == NULL)
    {
        buf[offset++] = false;
        LOG_I("[IAP2]MFI_EA_SAVE line %d device NULL", __LINE__);
        return offset;
    }

    buf[offset++] = true;
    buf[offset++] = target_ea_device->dev_state;

    for (int i = 0; i < SESSION_COUNT_MAX; i++)
    {
        buf[offset++] = target_ea_device->pro_group[i].state;
        buf[offset++] = target_ea_device->pro_group[i].protocol_id_valid;
        buf[offset++] = target_ea_device->pro_group[i].protocol_id;
        buf[offset++] = target_ea_device->pro_group[i].protocol_sess_id >> 8;
        buf[offset++] = target_ea_device->pro_group[i].protocol_sess_id & 0xFF;
        LOG_I("[IAP2]MFI_EA_SAVE line %d state %d pro_id 0x%x sess_id 0x%x", __LINE__,
                target_ea_device->pro_group[i].state,
                target_ea_device->pro_group[i].protocol_id,
                target_ea_device->pro_group[i].protocol_sess_id);
    }

    return offset;
}

uint32_t mfi_fea_ext_accessory_devcie_restore_ctx(iap2_link_info_t* link_info, uint8_t *buf, uint32_t buf_len)
{
    uint32_t offset = 0;
    ea_device_t* target_ea_device = NULL;

    if (buf[offset++] == false)
    {
        LOG_I("[IAP2]MFI_EA_RESTORE line %d device NULL", __LINE__);
        return offset;
    }

    target_ea_device = search_ea_device_by_link_info(link_info);
    if (target_ea_device == NULL)
    {
        target_ea_device = get_free_ea_device();
        if (target_ea_device == NULL)
        {
            LOG_I("[IAP2]MFI_EA_RESTORE line %d no free device", __LINE__);
            // todo:dump all ea_device
            return offset;
        }
        target_ea_device->link_info.type = link_info->type;
        memcpy(&(target_ea_device->link_info.addr), &(link_info->addr), sizeof(iap2_link_addr_t));
    }

    target_ea_device->dev_state = buf[offset++];
    for (int i = 0; i < SESSION_COUNT_MAX; i++)
    {
        target_ea_device->pro_group[i].state = buf[offset++];
        target_ea_device->pro_group[i].protocol_id_valid = buf[offset++];
        target_ea_device->pro_group[i].protocol_id = buf[offset++];
        uint8_t sess_id_b0 = buf[offset++];
        uint8_t sess_id_b1 = buf[offset++];
        target_ea_device->pro_group[i].protocol_sess_id = sess_id_b0 << 8 | sess_id_b1;
        LOG_I("[IAP2]MFI_EA_RESTORE line %d state %d pro_id 0x%x sess_id 0x%x", __LINE__,
        target_ea_device->pro_group[i].state,
        target_ea_device->pro_group[i].protocol_id,
        target_ea_device->pro_group[i].protocol_sess_id);
        if (target_ea_device->pro_group[i].state == EA_SESSION_STATE_OPEN && (ea_cb && ea_cb->start_ea_cb))
        {
            ea_cb->start_ea_cb((uint8_t*)&(link_info->addr.addr), target_ea_device->pro_group[i].protocol_id, target_ea_device->pro_group[i].protocol_sess_id);
        }
    }

    return offset;
}

ea_session_state_t mfi_fea_ext_accessory_device_get_protocol_state(iap2_link_info_t* link_info, uint8_t protocol_id, uint16_t* protocol_sess_id)
{
    ea_device_t* device = search_ea_device_by_link_info(link_info);

    if (device == NULL)
    {
        return EA_SESSION_STATE_CLOSE;
    }

    for (int i = 0; i < SESSION_COUNT_MAX; i++)
    {
        if (device->pro_group[i].protocol_id_valid == true
            && device->pro_group[i].protocol_id == protocol_id)
            {
                *protocol_sess_id = device->pro_group[i].protocol_sess_id;
                return device->pro_group[i].state;
            }
    }

    return EA_SESSION_STATE_CLOSE;
}

bool mfi_fea_ext_accessory_send_status_ea_session(iap2_link_info_t* link_info, uint16_t session_id, uint8_t status)
{
    LOG_I("[IAP2]MFI_EA_SEND_EA_STATUS protocol_id 0x%x", session_id);
    LOG_I("[IAP2]MFI_EA_SEND_EA_STATUS type %d 0x%x:0x%x:0x%x:0x%x:0x%x:0x%x",
                                        link_info->type,
                                        link_info->addr.addr.address[0],
                                        link_info->addr.addr.address[1],
                                        link_info->addr.addr.address[2],
                                        link_info->addr.addr.address[3],
                                        link_info->addr.addr.address[4],
                                        link_info->addr.addr.address[5]);
    iap2_ctrl_sess_payload_t payload = {.header.som_msb = 0x40, .header.som_lsb = 0x40};
    uint16_t total_ctrl_len = 0;
    uint16_t param_len = 0;
    uint8_t temp_session_id[] = {session_id >> 8,  session_id & 0xFF};
    uint8_t temp_status = status;
    bool ret = false;
    iap2_ctrl_sess_param_t* param_start = NULL;

    ea_device_t* ea_device = search_ea_device_by_link_info(link_info);

    if (ea_device == NULL)
    {
        LOG_I("[IAP2]MFI_EA_SEND_EA_STATUS ea_device NULL");
        dump_all_ea_device();
        return false;
    }

    payload.header.message_id_msb = StatusExternalAccessoryProtocolSession >> 8;
    payload.header.message_id_lsb = StatusExternalAccessoryProtocolSession & 0xFF;
    total_ctrl_len = IAP2_CONTROL_SESSION_HEADER_SIZE;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)&payload + total_ctrl_len);
    param_len = iap2_ctrl_sess_add_param(param_start, StatusExternalAccessoryProtocolSession_id_ExternalAccessoryProtocolSessionIdentifier, temp_session_id, 2);
    total_ctrl_len += param_len;

    param_start = (iap2_ctrl_sess_param_t*)((uint8_t*)&payload + total_ctrl_len);
    param_len = iap2_ctrl_sess_add_param(param_start, StatusExternalAccessoryProtocolSession_id_ExternalAccessoryProtocolSessionStatus, &temp_status, 1);
    total_ctrl_len += param_len;

    payload.header.message_len_msb = total_ctrl_len >> 8;
    payload.header.message_len_lsb =  total_ctrl_len & 0xFF;

    if (total_ctrl_len > 0)
    {
        ret = iap2_Link_adapter_send_control_session_data(&ea_device->link_info, total_ctrl_len, (uint8_t*)&payload);
    }

    return ret;
}

void mfi_fea_ext_accessory_init(app_iap2_information_t* ea_info, accessory_cb_t* cb)
{
    LOG_I("[IAP2]MFI_EXT_ACCESSORY_INIT line %d ", __LINE__);
    app_iap2_ea_protocol_group_t* ea_group = NULL;
    ea_cb = cb;
    for (uint8_t i = 0; i < IAP2_IAP2_CONN_NUM; i++)
    {
        memset(&ea_device[i], 0, sizeof(ea_device_t));
        ea_device[i].dev_state = EA_DEVICE_STATE_CLOSE;
        mfi_fea_ext_accessory_device_clear_session(&ea_device[i]);

        LOG_I("[IAP2]MFI_EXT_ACCESSORY_INIT line %d group_count %d", __LINE__,  ea_info->ea_group_count);
        for (int j =0; j < ea_info->ea_group_count; j++)
        {
            ea_group = &(ea_info->ea_group[j]);
            ea_device[i].pro_group[j].state = EA_SESSION_STATE_CLOSE;
            ea_device[i].pro_group[j].protocol_id_valid = true;
            ea_device[i].pro_group[j].protocol_id = ea_group->protocol_id;
            ea_device[i].pro_group[j].protocol_sess_id = 0;
            ea_device[i].pro_group[j].ea_protocol_name = ea_group->ea_protocol_name;
            ea_device[i].pro_group[j].name_len = strlen((char*)ea_group->ea_protocol_name) + 1;
            ea_device[i].pro_group[j].match_action = ea_group->match_action;
        }
    }

    iap2_link_adapter_add_subscriber_callback(mfi_fea_ea_device_handle_event,
                                              (IAP2_CONN_EVENT_OPEN
                                              | IAP2_CONN_EVENT_CLOSE
                                              | IAP2_CONN_EVENT_TXDONE
                                              | IAP2_CONN_EVENT_RECV_CTRL_DATA
                                              | IAP2_CONN_EVENT_RECV_EA_DATA));
}