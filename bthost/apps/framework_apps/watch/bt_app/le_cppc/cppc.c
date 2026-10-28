/***************************************************************************
 *
 * Copyright 2020-2024 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a datahrpe or retrieval system, without prior written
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
#define LOG_TAG "[CPP][CLIENT]"

#include <stdio.h>
#include <string.h>

#include <bt_device.h>
#include <bt_gattc.h>
#include <bt_gatt_defs.h>

#include "cppc.h"
#include "bt_utils/bt_logger.h"

typedef struct
{
    uint16_t start_hdl;
    uint16_t end_hdl;
    uint16_t cpp_feat_char_hdl;
    uint16_t cpp_meas_char_hdl;
    uint16_t cpp_sen_loc_char_hdl;
    uint16_t cpp_ctrl_point_char_hdl;
    uint16_t cpp_vct_char_hdl;
} cppc_rmt_service_t;

typedef struct
{
    bool                in_use;
    gattc_handle_t      handle;
    bt_address_t        remote_address;
    connection_state_t  conn_state;
    uint16_t            gatt_mtu;
    cppc_rmt_service_t  service;
} cppc_device_t;

typedef struct
{
    bt_instance_t* inst;
    cppc_device_t devices[CPP_MAX_CONNECTIONS];
} cpp_client_t;

static cpp_client_t g_cppc = {0};

static cppc_device_t* get_device_by_id(uint16_t conn_id)
{
    if (conn_id > CPP_MAX_CONNECTIONS)
    {
        LOG_E("Invalid connection id %d", conn_id);
        return NULL;
    }
    return &g_cppc.devices[conn_id];
}

static cppc_device_t* get_device_by_hdl(void* handle)
{
    cppc_device_t* device = NULL;
    for (uint16_t i = 0; i < CPP_MAX_CONNECTIONS; i++)
    {
        device = &g_cppc.devices[i];
        if (device->handle == handle)
        {
            return device;
        }
    }
    return NULL;
}

static cppc_device_t* alloc_device()
{
    cpp_client_t* cppc = &g_cppc;
    cppc_device_t* device = NULL;

    for (uint16_t i = 0; i < CPP_MAX_CONNECTIONS; i++)
    {
        device = &cppc->devices[i];
        if (!device->in_use)
        {
            return device;
        }
    }

    return NULL;
}

static uint16_t get_char_handle_by_uuid(cppc_device_t* device, uint16_t uuid)
{
    cppc_rmt_service_t* service = &device->service;
    gatt_attr_desc_t attr;
    bt_uuid_t tmp_uuid;
    bt_status_t status;

    tmp_uuid.type = BT_UUID16_TYPE;
    tmp_uuid.val.u16 = uuid;
    status = bt_gattc_get_attribute_by_uuid(device->handle, service->start_hdl, service->end_hdl, &tmp_uuid, &attr);
    if (status != BT_STATUS_SUCCESS)
    {
        return 0;
    }
    return attr.handle;
}

static void connect_callback(void* conn_handle, bt_address_t* addr)
{
    cppc_device_t* device = get_device_by_hdl(conn_handle);
    assert(device);
    memcpy(&device->remote_address, addr, sizeof(bt_address_t));
    device->conn_state = CONNECTION_STATE_CONNECTED;
    LOG_D("cpp client connected, addr: " STRMAC " conn id %d", MAC2STR(addr->addr), (device - g_cppc.devices));
}

static void disconnect_callback(void* conn_handle, bt_address_t* addr)
{
    cppc_device_t* device = get_device_by_hdl(conn_handle);
    assert(device);
    device->conn_state = CONNECTION_STATE_DISCONNECTED;
    device->in_use = false;
    LOG_D("cpp client disconnected, addr: " STRMAC, MAC2STR(addr->addr));
}

static void discover_callback(void* conn_handle, gatt_status_t status, bt_uuid_t* uuid, uint16_t start_handle, uint16_t end_handle)
{
    cppc_device_t* device = get_device_by_hdl(conn_handle);
    gatt_attr_desc_t attr_desc;
    cppc_rmt_service_t* service = NULL;
    if (device == NULL)
    {
        LOG_E("Invalid device!");
        return;
    }

    if (status != GATT_STATUS_SUCCESS)
    {
        LOG_E("discover cpp service error %d", status);
        return;
    }

    if (!uuid || !uuid->type)
    {
        LOG_E("discover completed");
        return;
    }
    service = &device->service;
    service->start_hdl = start_handle;
    service->end_hdl = end_handle;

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
        if(attr_desc.uuid.type == BT_UUID128_TYPE)
        {
            char buf[37];
            bt_uuid_to_string(&attr_desc.uuid, buf, 37);
            printf("[0x%s]\r\n", buf);
        }else if(attr_desc.uuid.type == BT_UUID16_TYPE)
        {
            printf("[0x%04x]\r\n", attr_desc.uuid.val.u16);
            if(attr_desc.uuid.val.u16 == CPP_CHAR_FEAT_UUID)
            {
                service->cpp_feat_char_hdl = attr_desc.handle;
            }
            else if(attr_desc.uuid.val.u16 == CPP_CHAR_MEAS_UUID)
            {
                service->cpp_meas_char_hdl = attr_desc.handle;
            }
            else if(attr_desc.uuid.val.u16 == CPP_CHAR_SEN_LOC_UUID)
            {
                service->cpp_sen_loc_char_hdl = attr_desc.handle;
            }
            else if(attr_desc.uuid.val.u16 == CPP_CHAR_CTRL_POINT_UUID)
            {
                service->cpp_ctrl_point_char_hdl = attr_desc.handle;
            }
            else if(attr_desc.uuid.val.u16 == CPP_CHAR_VCT_UUID)
            {
                service->cpp_vct_char_hdl = attr_desc.handle;
            }
            else
            {
                printf("CCP char discover err [0x%04x]\r\n", attr_desc.uuid.val.u16);
            }
        }
    }
    printf(">");
    LOG_D("discover remote service completed!");
}

static void read_complete_callback(void* conn_handle, gatt_status_t status, uint16_t attr_handle, uint8_t* value, uint16_t length)
{
    LOG_D("gattc connection read complete, handle 0x%" PRIx16 ", status:%d", attr_handle, status);
    // lib_dumpbuffer("read value:", value, length);
}


static void write_complete_callback(void* conn_handle, gatt_status_t status, uint16_t attr_handle)
{
    if (status != GATT_STATUS_SUCCESS)
    {
        LOG_D("gattc connection write failed, handle 0x%" PRIx16 ", status:%d", attr_handle, status);
        return;
    }

}

static void subscribe_complete_callback(void* conn_handle, gatt_status_t status, uint16_t attr_handle, bool enable)
{
    LOG_D("gattc connection subscribe complete, handle 0x%" PRIx16 ", status:%d, enable:%d", attr_handle, status, enable);
}
static void notify_received_callback(void* conn_handle, uint16_t attr_handle, uint8_t* value, uint16_t length)
{
    /*must ebable char cccd frist*/
    LOG_I("gattc connection receive notify, handle 0x%" PRIx16, attr_handle);
    // lib_dumpbuffer("notify value:", value, length);
}
static void mtu_updated_callback(void* conn_handle, gatt_status_t status, uint32_t mtu)
{
    cppc_device_t* device = get_device_by_hdl(conn_handle);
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

static gattc_callbacks_t g_cppc_cbs =
{
    sizeof(g_cppc_cbs),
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

void cpp_client_read(uint16_t conn_id, uint16_t hdl)
{
    cppc_device_t* device = get_device_by_id(conn_id);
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

void cpp_client_write(uint16_t conn_id, uint16_t hdl, uint8_t* data, uint16_t len)
{
    cppc_device_t* device = get_device_by_id(conn_id);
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

void cpp_client_enable_meas_ntf(uint16_t conn_id)
{
    cppc_device_t* device = get_device_by_id(conn_id);
    uint16_t cccd = CPP_NTF_EN;
    uint16_t handle = 0;
    if (device == NULL)
    {
        return;
    }
    handle = get_char_handle_by_uuid(device, CPP_CHAR_MEAS_UUID);
    if (handle == 0)
    {
        LOG_E("Can't find cccd handle!");
        return;
    }

    LOG_D("Subscribe notification for handle %02X", handle);

    bt_gattc_subscribe(device->handle, handle, cccd);
}

void cpp_client_enable_cp_ind(uint16_t conn_id)
{
    cppc_device_t* device = get_device_by_id(conn_id);
    uint16_t cccd = CPP_IND_EN;
    uint16_t handle = 0;
    if (device == NULL)
    {
        return;
    }
    handle = get_char_handle_by_uuid(device, CPP_CHAR_CTRL_POINT_UUID);
    if (handle == 0)
    {
        LOG_E("Can't find cccd handle!");
        return;
    }

    LOG_D("Subscribe notification for handle %02X", handle);

    bt_gattc_subscribe(device->handle, handle, cccd);
}

void cpp_client_enable_vct_ntf(uint16_t conn_id)
{
    cppc_device_t* device = get_device_by_id(conn_id);
    uint16_t cccd = CPP_NTF_EN;
    uint16_t handle = 0;
    if (device == NULL)
    {
        return;
    }
    handle = get_char_handle_by_uuid(device, CPP_CHAR_VCT_UUID);
    if (handle == 0)
    {
        LOG_E("Can't find cccd handle!");
        return;
    }

    LOG_D("Subscribe notification for handle %02X", handle);

    bt_gattc_subscribe(device->handle, handle, cccd);
}

/**
 ****************************************************************************************
 * @brief enable cppc services
 *
 ****************************************************************************************
 */
void cpp_client_discover(uint16_t conn_id)
{
    cppc_device_t* device = get_device_by_id(conn_id);
    bt_uuid_t uuid;
    uuid.type = BT_UUID16_TYPE;
    uuid.val.u16 = CPP_SERVICE_UUID;

    bt_gattc_discover_service(device->handle, &uuid);
}

void cpp_client_connect(bt_address_t* bd_addr, ble_addr_type_t type)
{
    cpp_client_t* cppc = &g_cppc;
    cppc_device_t* device = NULL;
    bt_status_t status;

    device = alloc_device();
    if (device == NULL)
    {
        LOG_E("No avaliable device!");
        return;
    }
    status = bt_gattc_create_connect(cppc->inst, &device->handle, &g_cppc_cbs);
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

void cpp_client_disconnect(uint16_t conn_id)
{
    cpp_client_t* cppc = &g_cppc;
    cppc_device_t* device = get_device_by_id(conn_id);
    if (device == NULL)
    {
        return;
    }
    bt_device_disconnect_le(cppc->inst, &device->remote_address);
}


/**
 ****************************************************************************************
 * @brief Initialize application
 *
 ****************************************************************************************
 */

bool cpp_client_init(bt_instance_t* inst)
{
    cpp_client_t* cppc = &g_cppc;
    if (cppc->inst != NULL)
    {
        LOG_W("Already init!");
        return true;
    }
    if (inst == NULL)
    {
        LOG_E("Invalid pararms!");
        return false;
    }
    cppc->inst = inst;
    memset(cppc->devices, 0, sizeof(cppc->devices));
    LOG_D("success!");
    return true;
}

void cpp_client_deinit(void)
{
    LOG_D("done!");
}
