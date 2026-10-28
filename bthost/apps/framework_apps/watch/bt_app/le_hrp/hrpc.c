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
#include "plat_types.h"
#define LOG_TAG "[HRP][CLIENT]"

#include <stdio.h>
#include <string.h>

#include <bt_device.h>
#include <bt_gattc.h>
#include <bt_gatt_defs.h>

#include "hrpc.h"
#include "bt_utils/bt_logger.h"
#include "bt_utils.h"

typedef struct
{
    uint16_t start_hdl;
    uint16_t end_hdl;
} hrpc_rmt_service_t;

typedef struct
{
    bool                in_use;
    gattc_handle_t      handle;
    bt_address_t        remote_address;
    connection_state_t  conn_state;
    uint16_t            gatt_mtu;
    HRPC_STATE_E        state;
    hrpc_rmt_service_t  service;
} hrpc_device_t;

typedef struct
{
    bt_instance_t* inst;
    hrpc_device_t devices[HRP_MAX_CONNECTIONS];
} hrp_client_t;

static hrp_client_t g_hrpc = {0};

static hrpc_device_t* get_device_by_id(uint16_t conn_id)
{
    if (conn_id > HRP_MAX_CONNECTIONS)
    {
        LOG_E("Invalid connection id %d", conn_id);
        return NULL;
    }
    return &g_hrpc.devices[conn_id];
}

static hrpc_device_t* get_device_by_hdl(void* handle)
{
    hrpc_device_t* device = NULL;
    for (uint16_t i = 0; i < HRP_MAX_CONNECTIONS; i++)
    {
        device = &g_hrpc.devices[i];
        if (device->handle == handle)
        {
            return device;
        }
    }
    return NULL;
}

static hrpc_device_t* alloc_device()
{
    hrp_client_t* hrpc = &g_hrpc;
    hrpc_device_t* device = NULL;

    for (uint16_t i = 0; i < HRP_MAX_CONNECTIONS; i++)
    {
        device = &hrpc->devices[i];
        if (!device->in_use)
        {
            return device;
        }
    }

    return NULL;
}

static uint16_t get_char_handle_by_uuid(hrpc_device_t* device, uint16_t uuid)
{
    hrpc_rmt_service_t* service = &device->service;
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

static void show_heart_rate(uint8_t* data, uint16_t len)
{
    hrp_meas_t m = {0};
    uint8_t* p = data;
    STREAM_TO_INT8(m.flags, p);

    if (m.flags & HRP_FLAG_HR_VALUE_FORMAT)
    {
        STREAM_TO_UINT16(m.heart_rate, p);
    }
    else
    {
        STREAM_TO_UINT8(m.heart_rate, p);
    }
    printf("Heart Rate: %d", m.heart_rate);
    if (m.flags & HRP_FLAG_CONTACT_SUPPORT)
    {
        printf("|Contact: %s", (m.flags & HRP_FLAG_CONTACT_DETECTED ? "detected" : "not detected"));
    }
    if (m.flags & HRP_FLAG_NRG_EXP_PRSNT)
    {
        STREAM_TO_UINT16(m.energy_expended, p);
        printf("|Energy Expended: %d", m.energy_expended);
    }
    if (m.flags & HRP_FLAG_RR_INTVL_PRSNT)
    {
        m.nb_rr_interval = (len - (p - data)) / sizeof(uint16_t);
        m.nb_rr_interval = m.nb_rr_interval > HRP_MAX_RR_INTERVAL ? HRP_MAX_RR_INTERVAL : m.nb_rr_interval;
        STREAM_TO_ARRAY16(m.rr_intervals, p);
        printf("|RR-Intervals:%d %d %d %d", m.rr_intervals[0], m.rr_intervals[1],
                                                 m.rr_intervals[2], m.rr_intervals[3]);
    }
    printf("\n\n");
    if (p - data > len)
    {
        LOG_E("error!");
        return;
    }
}

static const char* body_location_to_str(HRPC_SENS_LOC_E e)
{
#define CASE_RETURN(e) case HRP_SENS_LOC_##e: return #e;
    switch (e)
    {
        CASE_RETURN(OTHER)
        CASE_RETURN(CHEST)
        CASE_RETURN(WRIST)
        CASE_RETURN(FINGER)
        CASE_RETURN(HAND)
        CASE_RETURN(EAR_LOBE)
        CASE_RETURN(FOOT)
        CASE_RETURN(RFU)
        default: return "Unknown";
    }
}

static void connect_callback(void* conn_handle, bt_address_t* addr)
{
    hrpc_device_t* device = get_device_by_hdl(conn_handle);
    assert(device);
    memcpy(&device->remote_address, addr, sizeof(bt_address_t));
    device->conn_state = CONNECTION_STATE_CONNECTED;
    LOG_D("hrp client connected, addr: " STRMAC " conn id %d", MAC2STR(addr->addr), (device - g_hrpc.devices));
}

static void disconnect_callback(void* conn_handle, bt_address_t* addr)
{
    hrpc_device_t* device = get_device_by_hdl(conn_handle);
    assert(device);
    device->conn_state = CONNECTION_STATE_DISCONNECTED;
    device->in_use = false;
    LOG_D("hrp client disconnected, addr: " STRMAC, MAC2STR(addr->addr));
}

static void discover_callback(void* conn_handle, gatt_status_t status, bt_uuid_t* uuid, uint16_t start_handle, uint16_t end_handle)
{
    hrpc_device_t* device = get_device_by_hdl(conn_handle);
    gatt_attr_desc_t attr_desc;
    hrpc_rmt_service_t* service = NULL;
    bt_uuid_t hrp_srv_uuid = BT_UUID_DECLARE_16(HRP_SERVICE_UUID);

    if (device == NULL)
    {
        LOG_E("Invalid device!");
        return;
    }

    if (status != GATT_STATUS_SUCCESS)
    {
        LOG_E("discover hrp service error %d", status);
        return;
    }

    if (!uuid || !uuid->type)
    {
        LOG_E("discover completed");
        return;
    }

    if (bt_uuid_compare(uuid, &hrp_srv_uuid) == 0)
    {
        LOG_I("discover success");
        service = &device->service;
        service->start_hdl = start_handle;
        service->end_hdl = end_handle;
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
    LOG_D("discover remote service completed!");
}

static void read_complete_callback(void* conn_handle, gatt_status_t status, uint16_t attr_handle, uint8_t* value, uint16_t length)
{
    hrpc_device_t* device = get_device_by_hdl(conn_handle);
    uint8_t location;
    bt_uuid_t uuid;
    bt_status_t ret;
    gatt_attr_desc_t attr;
    LOG_D("gattc connection read complete, handle 0x%" PRIx16 ", status:%d", attr_handle, status);
    // lib_dumpbuffer("read value:", value, length);

    if (status != GATT_STATUS_SUCCESS)
    {
        return;
    }
    uuid.type = BT_UUID16_TYPE;
    uuid.val.u16 = HRP_CHAR_BODY_LOC_UUID;
    ret = bt_gattc_get_attribute_by_uuid(conn_handle, device->service.start_hdl, device->service.end_hdl,
                                         &uuid, &attr);
    if (ret != BT_STATUS_SUCCESS)
    {
        return;
    }
    if (attr_handle == attr.handle)
    {
        location = *value;
        LOG_D("[SENSOR LOC][%s(%d)]", body_location_to_str(location), location);
    }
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
    hrpc_device_t* device = get_device_by_hdl(conn_handle);
    hrpc_rmt_service_t* service = NULL;
    gatt_attr_desc_t attr;
    bt_status_t status;
    bt_uuid_t uuid;

    LOG_D("gattc connection receive notify, handle 0x%" PRIx16, attr_handle);
    // lib_dumpbuffer("notify value:", value, length);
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
    uuid.type = BT_UUID16_TYPE;
    uuid.val.u16 = HRP_CHAR_MEAS_UUID;

    if (attr.type != GATT_CHARACTERISTIC || bt_uuid_compare(&uuid, &attr.uuid))
    {
        LOG_E("Not the meas uuid");
        return;
    }
    show_heart_rate(value, length);
}

static void mtu_updated_callback(void* conn_handle, gatt_status_t status, uint32_t mtu)
{
    hrpc_device_t* device = get_device_by_hdl(conn_handle);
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

static gattc_callbacks_t g_hrpc_cbs =
{
    sizeof(g_hrpc_cbs),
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

void hrp_client_read(uint16_t conn_id, uint16_t hdl)
{
    hrpc_device_t* device = get_device_by_id(conn_id);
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

void hrp_client_write(uint16_t conn_id, uint16_t hdl, uint8_t* data, uint16_t len)
{
    hrpc_device_t* device = get_device_by_id(conn_id);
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

bool hrp_client_read_sensor_location(uint16_t conn_id)
{
    hrpc_device_t* device = get_device_by_id(conn_id);
    POSSIBLY_UNUSED hrpc_rmt_service_t* service = &device->service;
    uint16_t handle = 0;
    bt_status_t status;
    if (device == NULL)
    {
        return false;
    }

    handle = get_char_handle_by_uuid(device, HRP_CHAR_BODY_LOC_UUID);
    if (handle == 0)
    {
        return false;
    }

    status = bt_gattc_read(device->handle, handle);
    return status == BT_STATUS_SUCCESS;
}

bool hrp_client_write_ctrl_point(uint16_t conn_id, uint8_t value)
{
    hrpc_device_t* device = get_device_by_id(conn_id);
    POSSIBLY_UNUSED hrpc_rmt_service_t* service = &device->service;
    uint16_t handle = 0;
    bt_status_t status;

    if (device == NULL)
    {
        return false;
    }

    handle = get_char_handle_by_uuid(device, HRP_CHAR_CTRL_POINT_UUID);
    if (handle == 0)
    {
        return false;
    }

    status = bt_gattc_write(device->handle, handle, &value, sizeof(value));
    return status == BT_STATUS_SUCCESS;
}

void hrp_client_enable_ntf(uint16_t conn_id)
{
    hrpc_device_t* device = get_device_by_id(conn_id);
    uint16_t cccd = HRP_NTF_EN;
    uint16_t handle = 0;
    if (device == NULL)
    {
        return;
    }
    if (device->state == HRPC_STATE_WAITING_AUTH || device->state == HRPC_STATE_STARTED)
    {
        LOG_D("Waiting auth done or aleady enabled!!!");
        return;
    }

    handle = get_char_handle_by_uuid(device, HRP_CHAR_MEAS_UUID);
    if (handle == 0)
    {
        LOG_E("Can't find cccd handle!");
        return;
    }

    LOG_D("Subscribe notification for handle %02X", handle);
    device->state = HRPC_STATE_STARTED;

    bt_gattc_subscribe(device->handle, handle, cccd);
}

/**
 ****************************************************************************************
 * @brief enable hrpc services
 *
 ****************************************************************************************
 */

void hrp_client_enable(uint16_t conn_id)
{
    hrpc_device_t* device = get_device_by_id(conn_id);
    bt_uuid_t uuid;
    uuid.type = BT_UUID16_TYPE;
    uuid.val.u16 = HRP_SERVICE_UUID;

    if (device->state != HRPC_STATE_IDLE)
    {
        LOG_E("Already enabled!!!");
        return;
    }
    bt_gattc_discover_service(device->handle, &uuid);
}

void hrp_client_connect(bt_address_t* bd_addr, ble_addr_type_t type)
{
    hrp_client_t* hrpc = &g_hrpc;
    hrpc_device_t* device = NULL;
    bt_status_t status;

    device = alloc_device();
    if (device == NULL)
    {
        LOG_E("No avaliable device!");
        return;
    }
    status = bt_gattc_create_connect(hrpc->inst, &device->handle, &g_hrpc_cbs);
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

void hrp_client_disconnect(uint16_t conn_id)
{
    hrp_client_t* hrpc = &g_hrpc;
    hrpc_device_t* device = get_device_by_id(conn_id);
    if (device == NULL)
    {
        return;
    }
    bt_device_disconnect_le(hrpc->inst, &device->remote_address);
}


/**
 ****************************************************************************************
 * @brief Initialize application
 *
 ****************************************************************************************
 */

bool hrp_client_init(bt_instance_t* inst)
{
    hrp_client_t* hrpc = &g_hrpc;
    if (hrpc->inst != NULL)
    {
        LOG_W("Already init!");
        return true;
    }
    if (inst == NULL)
    {
        LOG_E("Invalid pararms!");
        return false;
    }
    hrpc->inst = inst;
    LOG_D("success!");
    return true;
}

void hrp_client_deinit(void)
{
    LOG_D("done!");
}
