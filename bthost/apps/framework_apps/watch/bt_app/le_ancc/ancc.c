/***************************************************************************
 *
 * Copyright 2020-2024 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a dataance or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "plat_types.h"
#define LOG_TAG "[ANC][CLIENT]"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <bt_device.h>
#include <bt_gattc.h>
#include <bt_gatt_defs.h>

#include "ancc.h"
#include "bt_utils/bt_logger.h"
#include "bt_utils.h"

typedef struct
{
    uint16_t start_hdl;
    uint16_t end_hdl;
} ancc_rmt_service_t;

typedef struct
{
    bool                in_use;
    gattc_handle_t      handle;
    bt_address_t        remote_address;
    connection_state_t  conn_state;
    uint16_t            gatt_mtu;
    ancc_rmt_service_t  service;
} ancc_device_t;

typedef struct
{
    bt_instance_t*  inst;
    ancc_callback_t callback;
    ancc_device_t   devices[ANCC_MAX_CONNECTIONS];
} anc_client_t;

static anc_client_t g_ancc = {0};

static ancc_device_t* get_device_by_id(uint16_t conn_id)
{
    if (conn_id > ANCC_MAX_CONNECTIONS)
    {
        LOG_E("Invalid connection id %d", conn_id);
        return NULL;
    }
    return &g_ancc.devices[conn_id];
}

static ancc_device_t* get_device_by_hdl(void* handle)
{
    ancc_device_t* device = NULL;
    for (uint16_t i = 0; i < ANCC_MAX_CONNECTIONS; i++)
    {
        device = &g_ancc.devices[i];
        if (device->handle == handle)
        {
            return device;
        }
    }
    return NULL;
}

static ancc_device_t* alloc_device()
{
    anc_client_t* ancc = &g_ancc;
    ancc_device_t* device = NULL;

    for (uint16_t i = 0; i < ANCC_MAX_CONNECTIONS; i++)
    {
        device = &ancc->devices[i];
        if (!device->in_use)
        {
            return device;
        }
    }

    return NULL;
}

static uint16_t get_conn_id(ancc_device_t* device)
{
    uint16_t conn_id;
    if (device == NULL)
    {
        return 0;
    }
    conn_id = device - g_ancc.devices;
    if (conn_id > ANCC_MAX_CONNECTIONS)
    {
        LOG_E("Invalid conn id %d", conn_id);
        return 0;
    }
    return conn_id;
}

static void process_notification_source_evt(uint16_t conn_id, uint8_t* value, uint16_t length)
{
    anc_client_t* ancc = &g_ancc;
    anc_ntf_event_t* anc_evt = NULL;
    if (value == NULL || length == 0)
    {
        return;
    }
    if (length != sizeof(anc_ntf_event_t))
    {
        LOG_D("parse notificaton event failed! size %d", length);
        return;
    }
    anc_evt = (anc_ntf_event_t*)value;
    CBACK(ancc->callback.recv_ntf_cb, conn_id, anc_evt);
}

static void process_ntf_attr_data(uint16_t conn_id, uint8_t* value, uint16_t length)
{
    anc_client_t* ancc = &g_ancc;
    uint8_t* p = NULL;
    anc_ntf_attr_rsp_t* ntf_rsp = NULL;
    anc_attr_t* attr = NULL;
    uint8_t attr_count = 0;
    uint16_t attr_len = 0;
    if (value == NULL || length == 0)
    {
        return;
    }
    p = value;
    p += sizeof(uint32_t);
    while (p < value + length)
    {
        p++;
        STREAM_TO_UINT16(attr_len, p);
        p += attr_len;
        attr_count++;
    }
    ntf_rsp = malloc(sizeof(anc_ntf_attr_rsp_t) + sizeof(anc_attr_t) * attr_count);
    ntf_rsp->attr_count = attr_count;
    attr = ntf_rsp->attrs;
    p = value;
    STREAM_TO_UINT32(ntf_rsp->ntf_id, p);

    for (uint8_t i = 0; i < attr_count; i++, attr++)
    {
        STREAM_TO_UINT8(attr->id, p);
        STREAM_TO_UINT16(attr->length, p);
        attr->data = p;
        p += attr->length;
    }
    if (p != value + length)
    {
        LOG_E("parse app attribute failed!");
        return;
    }
    CBACK(ancc->callback.get_ntf_attr_cb, conn_id, ntf_rsp);
    free(ntf_rsp);
}

static void process_app_attr_data(uint16_t conn_id, uint8_t* value, uint16_t length)
{
    anc_client_t* ancc = &g_ancc;
    uint8_t* p = NULL;
    anc_app_attr_rsp_t* app_rsp = NULL;
    anc_attr_t* attr = NULL;
    uint8_t attr_count = 0;
    uint16_t attr_len = 0;
    if (value == NULL || length == 0)
    {
        return;
    }
    p = value;
    p += strlen((char*)p) + 1; //skip identifier
    while (p < value + length)
    {
        p++; //skip attr id
        STREAM_TO_UINT16(attr_len, p);
        p += attr_len;
        attr_count++;
    }

    app_rsp = malloc(sizeof(anc_app_attr_rsp_t) + sizeof(anc_attr_t) * attr_count);
    if (app_rsp == NULL)
    {
        LOG_E("Malloc failed!");
        return;
    }
    app_rsp->attr_count = attr_count;
    attr = app_rsp->attrs;
    p = value;
    app_rsp->identifier = (char*)p;
    p += strlen((char*)p) + 1;

    for (uint8_t i = 0; i < attr_count; i++, attr++)
    {
        STREAM_TO_UINT8(attr->id, p);
        STREAM_TO_UINT16(attr->length, p);
        attr->data = p;
        p += attr->length;
    }
    if (p != value + length)
    {
        LOG_E("parse app attribute failed!");
        return;
    }
    CBACK(ancc->callback.get_app_attr_cb, conn_id, app_rsp);
    free(app_rsp);
}

static void process_data_source_evt(uint16_t conn_id, uint8_t* value, uint16_t length)
{
    POSSIBLY_UNUSED anc_client_t* ancc = &g_ancc;
    uint8_t* p = NULL;
    POSSIBLY_UNUSED anc_ntf_attr_rsp_t* ntf_rsp = NULL;
    POSSIBLY_UNUSED anc_app_attr_rsp_t* app_rsp = NULL;
    POSSIBLY_UNUSED anc_attr_t* attr = NULL;
    POSSIBLY_UNUSED uint8_t attr_count = 0;
    POSSIBLY_UNUSED uint16_t attr_len = 0;
    ANC_CMD_ID_E cmd_id;
    if (value == NULL || length == 0)
    {
        return;
    }
    // lib_dumpbuffer("data source", value, length);
    p = value;
    STREAM_TO_UINT8(cmd_id, p);

    if (cmd_id == ANC_CMD_ID_GET_APP_ATTR)
    {
        process_app_attr_data(conn_id, p, length - 1);
    }
    else if (cmd_id == ANC_CMD_ID_GET_NTF_ATTR)
    {
        process_ntf_attr_data(conn_id, p, length - 1);
    }
    else
    {
        LOG_E("Unknown rsp cmd id %d", cmd_id);
    }
}

static uint16_t get_char_handle_by_uuid(ancc_device_t* device, bt_uuid_t* uuid)
{
    ancc_rmt_service_t* service = &device->service;
    gatt_attr_desc_t attr;
    bt_status_t status;

    status = bt_gattc_get_attribute_by_uuid(device->handle, service->start_hdl, service->end_hdl, uuid, &attr);
    if (status != BT_STATUS_SUCCESS)
    {
        return 0;
    }
    return attr.handle;
}

static void connect_callback(void* conn_handle, bt_address_t* addr)
{
    ancc_device_t* device = get_device_by_hdl(conn_handle);
    assert(device);
    memcpy(&device->remote_address, addr, sizeof(bt_address_t));
    device->conn_state = CONNECTION_STATE_CONNECTED;
    LOG_D("anc client connected, addr: " STRMAC " conn id %d", MAC2STR(addr->addr), (device - g_ancc.devices));
}

static void disconnect_callback(void* conn_handle, bt_address_t* addr)
{
    ancc_device_t* device = get_device_by_hdl(conn_handle);
    assert(device);
    device->conn_state = CONNECTION_STATE_DISCONNECTED;
    device->in_use = false;
    LOG_D("anc client disconnected, addr: " STRMAC, MAC2STR(addr->addr));
}

static void discover_callback(void* conn_handle, gatt_status_t status, bt_uuid_t* uuid, uint16_t start_handle, uint16_t end_handle)
{
    ancc_device_t* device = get_device_by_hdl(conn_handle);
    gatt_attr_desc_t attr_desc;
    ancc_rmt_service_t* service = NULL;
    bt_uuid_t anc_srv_uuid = BT_UUID_DECLARE_128(ANC_SERVICE_UUID);
    if (device == NULL)
    {
        LOG_E("Invalid device!");
        return;
    }

    if (status != GATT_STATUS_SUCCESS)
    {
        LOG_E("Discover anc service error %d", status);
        return;
    }

    if (uuid == NULL || !uuid->type)
    {
        LOG_E("Discover completed!");
        return;
    }

    for (uint16_t attr_handle = start_handle; attr_handle <= end_handle; attr_handle++)
    {
        if (bt_gattc_get_attribute_by_handle(conn_handle, attr_handle, &attr_desc) != BT_STATUS_SUCCESS)
        {
            continue;
        }

        switch (attr_desc.type)
        {
        case GATT_PRIMARY_SERVICE:
            printf(">[0x%04x][PRI]", attr_desc.handle);
            break;
        case GATT_SECONDARY_SERVICE:
            printf(">[0x%04x][SND]", attr_desc.handle);
            break;
        case GATT_INCLUDED_SERVICE:
            printf(">  [0x%04x][INC]", attr_desc.handle);
            break;
        case GATT_CHARACTERISTIC:
            printf(">  [0x%04x][CHR]", attr_desc.handle);
            break;
        case GATT_DESCRIPTOR:
            printf(">    [0x%04x][DES]", attr_desc.handle);
            break;
        }
        printf("[PROP:0x%04" PRIx32, attr_desc.properties);
        if (attr_desc.properties)
        {
            printf(",");
            if (attr_desc.properties & GATT_PROP_READ)
            {
                printf("R");
            }
            if (attr_desc.properties & GATT_PROP_WRITE_NR)
            {
                printf("Wn");
            }
            if (attr_desc.properties & GATT_PROP_WRITE)
            {
                printf("W");
            }
            if (attr_desc.properties & GATT_PROP_NOTIFY)
            {
                printf("N");
            }
            if (attr_desc.properties & GATT_PROP_INDICATE)
            {
                printf("I");
            }
        }
        printf("]");
        char buf[37];
        bt_uuid_to_string(&attr_desc.uuid, buf, 37);
        printf("[0x%s]\r\n", buf);
    }
    printf(">");

    if (bt_uuid_compare(uuid, &anc_srv_uuid) == 0)
    {
        service = &device->service;
        service->start_hdl = start_handle;
        service->end_hdl = end_handle;
    }
}

static void read_complete_callback(void* conn_handle, gatt_status_t status, uint16_t attr_handle, uint8_t* value, uint16_t length)
{
    anc_client_t* ancc = &g_ancc;
    ancc_device_t* device = get_device_by_hdl(conn_handle);
    POSSIBLY_UNUSED uint8_t location;
    POSSIBLY_UNUSED bt_uuid_t uuid;
    POSSIBLY_UNUSED gatt_attr_desc_t attr;
    POSSIBLY_UNUSED bt_status_t ret;

    LOG_D("gattc connection read complete, handle 0x%" PRIx16 ", status:%d", attr_handle, status);

    if (status == GATT_STATUS_INSUFFICIENT_AUTHENTICATION ||
        status == GATT_STATUS_INSUFFICIENT_ENCRYPTION)
    {
        bt_device_create_bond(ancc->inst, &device->remote_address, BT_TRANSPORT_BLE);
        bt_gattc_read(conn_handle, attr_handle);
    }

}

static void write_complete_callback(void* conn_handle, gatt_status_t status, uint16_t attr_handle)
{
    anc_client_t* ancc = &g_ancc;
    ancc_device_t* device = get_device_by_hdl(conn_handle);
    if (status != GATT_STATUS_SUCCESS)
    {
        LOG_D("gattc connection write failed, handle 0x%" PRIx16 ", status:%d", attr_handle, status);
        return;
    }
    if (status == GATT_STATUS_INSUFFICIENT_AUTHENTICATION ||
        status == GATT_STATUS_INSUFFICIENT_ENCRYPTION)
    {
        bt_device_create_bond(ancc->inst, &device->remote_address, BT_TRANSPORT_BLE);
    }
}

static void subscribe_complete_callback(void* conn_handle, gatt_status_t status, uint16_t attr_handle, bool enable)
{
    LOG_D("gattc connection subscribe complete, handle 0x%" PRIx16 ", status:%d, enable:%d", attr_handle, status, enable);
}

static void notify_received_callback(void* conn_handle, uint16_t attr_handle, uint8_t* value, uint16_t length)
{
    ancc_device_t* device = get_device_by_hdl(conn_handle);
    bt_uuid_t ns_uuid = BT_UUID_DECLARE_128(ANC_CHAR_NS_UUID);
    bt_uuid_t ds_uuid = BT_UUID_DECLARE_128(ANC_CHAR_DS_UUID);
    ancc_rmt_service_t* service = NULL;
    gatt_attr_desc_t attr;
    bt_status_t status;

    LOG_D("Gattc connection receive notify, handle 0x%" PRIx16, attr_handle);
    if (device == NULL)
    {
        return;
    }
    service = &device->service;
    if (attr_handle < service->start_hdl || attr_handle > service->end_hdl)
    {
        LOG_E("Invalid handle %d", attr_handle);
        return;
    }

    status = bt_gattc_get_attribute_by_handle(device->handle, attr_handle, &attr);
    if (status != BT_STATUS_SUCCESS)
    {
        return;
    }
    if (attr.type != GATT_CHARACTERISTIC)
    {
        LOG_E("Not the characteristic");
        return;
    }

    if (bt_uuid_compare(&ns_uuid, &attr.uuid) == 0)
    {
        process_notification_source_evt(get_conn_id(device), value, length);
    }
    else if (bt_uuid_compare(&ds_uuid, &attr.uuid) == 0)
    {
        process_data_source_evt(get_conn_id(device), value, length);
    }
}

static void mtu_updated_callback(void* conn_handle, gatt_status_t status, uint32_t mtu)
{
    ancc_device_t* device = get_device_by_hdl(conn_handle);
    assert(device);
    if (status == GATT_STATUS_SUCCESS)
    {
        device->gatt_mtu = mtu;
    }
    LOG_D("gattc_mtu_updated_callback, status:%d, mtu:%" PRIu32, status, mtu);
}

static void phy_read_callback(void* conn_handle, ble_phy_type_t tx_phy, ble_phy_type_t rx_phy)
{
    LOG_D("gattc read phy complete, tx:%d, rx:%d", tx_phy, rx_phy);
}

static void phy_updated_callback(void* conn_handle, gatt_status_t status, ble_phy_type_t tx_phy, ble_phy_type_t rx_phy)
{
    LOG_D("gattc_phy_updated_callback, status:%d, tx:%d, rx:%d", status, tx_phy, rx_phy);
}

static void rssi_read_callback(void* conn_handle, gatt_status_t status, int32_t rssi)
{
    LOG_D("gattc read rssi complete, status:%d, rssi:%" PRIi32, status, rssi);
}

static void conn_param_updated_callback(void* conn_handle, bt_status_t status, uint16_t connection_interval,
    uint16_t peripheral_latency, uint16_t supervision_timeout)
{
    LOG_D("gattc connection paramter updated, status:%d, interval:%" PRIu16 ", latency:%" PRIu16 ", timeout:%" PRIu16,
        status, connection_interval, peripheral_latency, supervision_timeout);
}

static gattc_callbacks_t g_ancc_cbs =
{
    sizeof(g_ancc_cbs),
    connect_callback,
    disconnect_callback,
    discover_callback,
    read_complete_callback,
    write_complete_callback,
    subscribe_complete_callback,
    notify_received_callback,
    mtu_updated_callback,
    phy_read_callback,
    phy_updated_callback,
    rssi_read_callback,
    conn_param_updated_callback,
};

/*
 * FUNCTION DEFINITIONS
 ****************************************************************************************
*/

void anc_client_read(uint16_t conn_id, uint16_t hdl)
{
    ancc_device_t* device = get_device_by_id(conn_id);
    if (device == NULL)
    {
        return;
    }
    if (hdl < device->service.start_hdl || hdl > device->service.end_hdl)
    {
        LOG_E("Invalid handle %d", hdl);
        return;
    }

    bt_gattc_read(device->handle, hdl);
}

void anc_client_write(uint16_t conn_id, uint16_t hdl, uint8_t* data, uint16_t len)
{
    ancc_device_t* device = get_device_by_id(conn_id);
    if (device == NULL)
    {
        return;
    }
    if (hdl < device->service.start_hdl || hdl > device->service.end_hdl)
    {
        LOG_E("Invalid handle %d", hdl);
        return;
    }
    if (data == NULL || len == 0)
    {
        LOG_E("Invalid data");
        return;
    }

    bt_gattc_write(device->handle, hdl, data, len);
}

void anc_client_enable_ntf(uint16_t conn_id)
{
    ancc_device_t* device = get_device_by_id(conn_id);
    bt_uuid_t ns_uuid = BT_UUID_DECLARE_128(ANC_CHAR_NS_UUID);
    bt_uuid_t ds_uuid = BT_UUID_DECLARE_128(ANC_CHAR_DS_UUID);
    uint16_t handle = 0;
    uint16_t cccd = ANC_NTF_EN;
    if (device == NULL)
    {
        return;
    }

    handle = get_char_handle_by_uuid(device, &ns_uuid);
    if (handle == 0)
    {
        LOG_E("Can't find noitication source cccd handle!");
        return;
    }

    LOG_D("Subscribe notification source handle %02X", handle);
    bt_gattc_subscribe(device->handle, handle, cccd);

    handle = get_char_handle_by_uuid(device, &ds_uuid);
    if (handle == 0)
    {
        LOG_E("Can't find data source cccd handle!");
        return;
    }
    LOG_D("Subscribe data source handle %02X", handle);
    bt_gattc_subscribe(device->handle, handle, cccd);
}

void anc_client_get_notification_attrs(uint16_t conn_id, uint32_t uid, uint8_t attr_count, anc_attr_id_t* attr_ids)
{
    ancc_device_t* device = get_device_by_id(conn_id);
    bt_uuid_t cp_uuid = BT_UUID_DECLARE_128(ANC_CHAR_CP_UUID);
    uint8_t buf[30] = {0};
    uint8_t* p = buf;
    anc_attr_id_t* attr_id;
    uint16_t handle = 0;
    if (device == NULL)
    {
        return;
    }
    if (attr_ids == NULL)
    {
        LOG_E("Invalid pararms!");
        return;
    }
    handle = get_char_handle_by_uuid(device, &cp_uuid);
    if (handle == 0)
    {
        LOG_E("Can't find control point char handle!");
        return;
    }
    attr_id = attr_ids;
    UINT8_TO_STREAM(p, ANC_CMD_ID_GET_NTF_ATTR);
    UINT32_TO_STREAM(p, uid);

    for (uint8_t i = 0; i < attr_count; i++, attr_id++)
    {
        switch (attr_id->id)
        {
        case ANC_ATTR_ID_TITLE:
        case ANC_ATTR_ID_SUB_TITLE:
        case ANC_ATTR_ID_MSG:
            UINT8_TO_STREAM(p, attr_id->id);
            UINT16_TO_STREAM(p, attr_id->size);
            break;
        case ANC_ATTR_ID_APPID:
        case ANC_ATTR_ID_MSG_SIZE:
        case ANC_ATTR_ID_DATE:
        case ANC_ATTR_ID_POSITIVE_ACTION_LABEL:
        case ANC_ATTR_ID_NEGATIVE_ACTION_LABEL:
            UINT8_TO_STREAM(p, attr_id->id);
            break;
        default:
            LOG_E("Unknown notification attr id %d", attr_id->id);
            continue;
        }
    }

    bt_gattc_write(device->handle, handle, buf, p - buf);
}

void anc_client_get_app_attrs(uint16_t conn_id, const char* identifier, uint8_t attr_count, ANC_APP_ATTR_ID_E* attr_ids)
{
    ancc_device_t* device = get_device_by_id(conn_id);
    bt_uuid_t cp_uuid = BT_UUID_DECLARE_128(ANC_CHAR_CP_UUID);
    uint8_t* buf = NULL;
    uint8_t* p = NULL;
    uint16_t handle = 0;

    if (device == NULL)
    {
        return;
    }
    if (attr_ids == NULL || identifier == NULL)
    {
        LOG_E("Invalid pararms!");
        return;
    }
    handle = get_char_handle_by_uuid(device, &cp_uuid);
    if (handle == 0)
    {
        LOG_E("Can't find control point char handle!");
        return;
    }
    buf = malloc(1 + strlen(identifier) + 1 + attr_count);
    if (buf == NULL)
    {
        LOG_E("Malloc failed!");
        return;
    }
    p = buf;
    UINT8_TO_STREAM(p, ANC_CMD_ID_GET_APP_ATTR);
    ARRAY_TO_STREAM(p, identifier, strlen(identifier) + 1);
    for (uint8_t i = 0; i < attr_count; i++)
    {
        UINT8_TO_STREAM(p, attr_ids[i]);
    }
    bt_gattc_write(device->handle, handle, buf, p - buf);
}

void anc_client_send_notifcation_ctrl_cmd(uint16_t conn_id, uint32_t ntf_uid, ANC_ACTION_ID_E act_id)
{
    ancc_device_t* device = get_device_by_id(conn_id);
    bt_uuid_t cp_uuid = BT_UUID_DECLARE_128(ANC_CHAR_CP_UUID);
    uint16_t handle = 0;
    uint8_t buf[6];
    uint8_t* p = buf;
    if (device == NULL)
    {
        return;
    }
    if (act_id >= ANC_ACTION_ID_RESERVED)
    {
        LOG_E("Invalid Action id %d!", act_id);
        return;
    }

    handle = get_char_handle_by_uuid(device, &cp_uuid);
    if (handle == 0)
    {
        LOG_E("Can't find control point char handle!");
        return;
    }

    UINT8_TO_STREAM(p, ANC_CMD_ID_GET_PERF_NTF_ACTION);
    UINT32_TO_STREAM(p, ntf_uid);
    UINT8_TO_STREAM(p, act_id);

    bt_gattc_write(device->handle, handle, buf, sizeof(buf));
}

/**
 ****************************************************************************************
 * @brief enable ancc services
 *
 ****************************************************************************************
 */

void anc_client_discover(uint16_t conn_id)
{
    ancc_device_t* device = get_device_by_id(conn_id);
    bt_uuid_t uuid = BT_UUID_DECLARE_128(ANC_SERVICE_UUID);
    bt_gattc_discover_service(device->handle, &uuid);
}

void anc_client_connect(bt_address_t* bd_addr, ble_addr_type_t type)
{
    anc_client_t* ancc = &g_ancc;
    ancc_device_t* device = NULL;
    bt_status_t status;

    device = alloc_device();
    if (device == NULL)
    {
        LOG_E("No avaliable device!");
        return;
    }
    status = bt_gattc_create_connect(ancc->inst, &device->handle, &g_ancc_cbs);
    if (status != BT_STATUS_SUCCESS)
    {
        LOG_E("Create gatt client failed for " STRMAC, MAC2STR(bd_addr->addr));
        return;
    }
    status = bt_gattc_connect(device->handle, bd_addr, type);
    if (status != BT_STATUS_SUCCESS)
    {
        LOG_E("Connect failed for " STRMAC, MAC2STR(bd_addr->addr));
        return;
    }
    memcpy(&device->remote_address, bd_addr, sizeof(bt_address_t));
}

void anc_client_disconnect(uint16_t conn_id)
{
    anc_client_t* ancc = &g_ancc;
    ancc_device_t* device = get_device_by_id(conn_id);
    if (device == NULL)
    {
        return;
    }
    bt_device_disconnect_le(ancc->inst, &device->remote_address);
}


/**
 ****************************************************************************************
 * @brief Initialize application
 *
 ****************************************************************************************
 */

bool anc_client_init(bt_instance_t* inst)
{
    anc_client_t* ancc = &g_ancc;
    if (ancc->inst != NULL)
    {
        LOG_W("Already init!");
        return true;
    }
    if (inst == NULL)
    {
        LOG_E("Invalid pararms!");
        return false;
    }
    ancc->inst = inst;
    LOG_D("success!");
    return true;
}

void anc_client_register_callback(ancc_callback_t* callbacks)
{
    anc_client_t* ancc = &g_ancc;
    if (callbacks == NULL)
    {
        LOG_E("Callbacks is NULL!");
        return;
    }
    ancc->callback = *callbacks;
}
void anc_client_deinit(void)
{
    LOG_D("done!");
}
