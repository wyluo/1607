/***************************************************************************
 *
 * Copyright 2020-2024 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

/**
 * @file wcpays_server.c
 * @brief Ali pays service Implementation
 * @version 0.1
 * @date 2024-04-29
 *
 * @copyright Copyright (C) Bestechnic 2020-2024
 *
 */
#include "bt_uuid.h"
#define LOG_TAG "[WCPAYS][SERVER]"

#include <string.h>

#include <bt_gatts.h>
#include <bt_gatt_defs.h>
#include <bt_utils.h>

#include "bt_utils/bt_logger.h"
#include "wcpays.h"
#include "wcpays_server.h"

enum
{
    WCPAYS_ID_SERVICE,
    WCPAYS_ID_CHAR_DATA,
    WCPAYS_ID_CCCD_DATA,
};

typedef struct
{
    bool                in_use;
    uint16_t            cccd;
    bt_address_t        address;
    uint16_t            gatt_mtu;
} wcpays_server_device_t;

typedef struct
{
    bt_instance_t*  inst;
    gatts_handle_t  handle;
    wcpays_server_device_t   devices[WCPAYS_MAX_CONNECTIONS];
} wcpays_server_t;

static uint16_t wcpays_server_on_attr_read_cb(gatts_handle_t srv_handle, bt_address_t* addr, uint16_t attr_handle, uint32_t req_handle);
static uint16_t wcpays_server_on_attr_write_cb(void* srv_handle, bt_address_t* addr, uint16_t attr_handle, const uint8_t* value, uint16_t length, uint16_t offset);

static wcpays_server_t g_wcpays_server;

static gatt_attr_db_t g_wcpays_server_atts[] =
{
    GATT_H_PRIMARY_SERVICE(BT_UUID_DECLARE_128(WCPAYS_SERVICE_UUID), WCPAYS_ID_SERVICE),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_128(WCPAYS_DATA_CHAR_UUID), GATT_PROP_NOTIFY, GATT_PERM_READ, wcpays_server_on_attr_read_cb, wcpays_server_on_attr_write_cb, WCPAYS_ID_CHAR_DATA),
    GATT_H_DESCRIPTOR(BT_UUID_DECLARE_16(WCPAYS_DATA_CCCD_UUID), GATT_PERM_READ | GATT_PERM_WRITE, ATTR_RSP_BY_APP, wcpays_server_on_attr_read_cb, wcpays_server_on_attr_write_cb, NULL, 0, WCPAYS_ID_CCCD_DATA),
};

static gatt_srv_db_t g_hrp_db =
{
    .attr_db = g_wcpays_server_atts,
    .attr_num = sizeof(g_wcpays_server_atts) / sizeof(gatt_attr_db_t),
};

static wcpays_server_device_t* find_device(const bt_address_t* addr)
{
    wcpays_server_t* wcpay_server = &g_wcpays_server;
    wcpays_server_device_t* device = NULL;
    for (uint16_t i = 0; i < WCPAYS_MAX_CONNECTIONS; i++)
    {
        device = &wcpay_server->devices[i];
        if (device->in_use && bt_addr_compare(&device->address, addr) == 0)
        {
            return device;
        }
    }
    return 0;
}

static wcpays_server_device_t* alloc_device(bt_address_t* addr)
{
    wcpays_server_t* wcpay_server = &g_wcpays_server;
    wcpays_server_device_t* device = find_device(addr);
    if (device != NULL)
    {
        LOG_W("Already alloc the device for " STRMAC, MAC2STR(addr->addr));
        return device;
    }
    for (uint16_t i = 0; i < WCPAYS_MAX_CONNECTIONS; i++)
    {
        device = &wcpay_server->devices[i];
        if (!device->in_use)
        {
            device->in_use = true;
            device->gatt_mtu = 0;
            device->cccd = 0;
            memcpy(&device->address, addr, sizeof(bt_address_t));
            return device;
        }
    }
    LOG_E("No avaliable device!");
    return NULL;
}

static void free_device(bt_address_t* addr)
{
    POSSIBLY_UNUSED wcpays_server_t* wcpay_server = &g_wcpays_server;
    wcpays_server_device_t* device = find_device(addr);
    if (device != NULL)
    {
        device->in_use = false;
    }
}

static uint16_t wcpays_server_on_attr_read_cb(gatts_handle_t srv_handle, bt_address_t* addr, uint16_t attr_handle, uint32_t req_handle)
{
    wcpays_server_device_t* device = find_device(addr);
    bt_status_t ret = BT_STATUS_FAIL;
    if (device == NULL)
    {
        return ret;
    }

    if (attr_handle == WCPAYS_ID_CHAR_DATA)
    {
        // TODO should use user data
        ret = bt_gatts_response(srv_handle, addr, req_handle, NULL, 0);
    }
    else if (attr_handle == WCPAYS_ID_CCCD_DATA)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, (uint8_t*)&device->cccd, sizeof(device->cccd));
    }

    return ret;
}

static uint16_t wcpays_server_on_attr_write_cb(void* srv_handle, bt_address_t* addr, uint16_t attr_handle, const uint8_t* value, uint16_t length, uint16_t offset)
{
    wcpays_server_device_t* device = find_device(addr);
    if (attr_handle == WCPAYS_ID_CHAR_DATA)
    {
        //TODO notify user rx some data
    }
    else if (attr_handle == WCPAYS_ID_CCCD_DATA)
    {
        device->cccd = *((uint16_t*)value);
        LOG_D("Wechatpays service data char %s, addr:" STRMAC,
                 (device->cccd & WCPAYS_NOTIFICATION_ENABLED ?  "enable notification ":
                 device->cccd & WCPAYS_INDICATION_ENABLED ? "enable indication " : "notification and indication both disabled"), MAC2STR(addr->addr));
    }
    return length;
}

static void connect_callback(void* srv_handle, bt_address_t* addr)
{
    LOG_D("gatts_connect_callback, addr:" STRMAC, MAC2STR(addr->addr));
    alloc_device(addr);
}

static void disconnect_callback(void* srv_handle, bt_address_t* addr)
{
    LOG_D("gatts_disconnect_callback, addr:" STRMAC, MAC2STR(addr->addr));
    free_device(addr);
}

static void attr_table_added_callback(void* srv_handle, gatt_status_t status, uint16_t attr_handle)
{
    LOG_D("gatts add attribute table complete, handle 0x%" PRIx16 ", status:%d", attr_handle, status);
}

static void attr_table_removed_callback(void* srv_handle, gatt_status_t status, uint16_t attr_handle)
{
    LOG_D("gatts remove attribute table complete, handle 0x%" PRIx16 ", status:%d", attr_handle, status);
}

static void notify_complete_callback(void* srv_handle, bt_address_t* addr, gatt_status_t status, uint16_t attr_handle)
{
    if (status != GATT_STATUS_SUCCESS)
    {
        LOG_D("gatts service notify failed, addr:" STRMAC ", handle 0x%" PRIx16 ", status:%d",
              MAC2STR(addr->addr), attr_handle, status);
        return;
    }
    LOG_D("gatts service notify complete, addr:" STRMAC ", handle 0x%" PRIx16 ", status:%d", MAC2STR(addr->addr), attr_handle, status);

}

static void mtu_changed_callback(void* srv_handle, bt_address_t* addr, uint32_t mtu)
{
    wcpays_server_device_t* device = find_device(addr);
    if (device) {
        device->gatt_mtu = mtu;
    }
    LOG_D("gatts_mtu_changed_callback, addr:" STRMAC " , mtu:%" PRIu32, MAC2STR(addr->addr), mtu);
}

static void phy_read_callback(void* srv_handle, bt_address_t* addr, ble_phy_type_t tx_phy, ble_phy_type_t rx_phy)
{
    LOG_D("gatts read phy complete, addr:" STRMAC ", tx:%d, rx:%d", MAC2STR(addr->addr), tx_phy, rx_phy);
}

static void phy_updated_callback(void* srv_handle, bt_address_t* addr, gatt_status_t status, ble_phy_type_t tx_phy, ble_phy_type_t rx_phy)
{
    LOG_D("gatts phy updated, addr:" STRMAC ", status:%d, tx:%d, rx:%d", MAC2STR(addr->addr), status, tx_phy, rx_phy);
}

static void conn_param_changed_callback(void* srv_handle, bt_address_t* addr, uint16_t connection_interval,
    uint16_t peripheral_latency, uint16_t supervision_timeout)
{
    LOG_D("gatts_conn_param_changed_callback, addr:" STRMAC ", interval:%" PRIu16 ", latency:%" PRIu16 ", timeout:%" PRIu16,
          MAC2STR(addr->addr), connection_interval, peripheral_latency, supervision_timeout);
}

static gatts_callbacks_t g_gatts_cbs =
{
    sizeof(g_gatts_cbs),
    connect_callback,
    disconnect_callback,
    attr_table_added_callback,
    attr_table_removed_callback,
    notify_complete_callback,
    mtu_changed_callback,
    phy_read_callback,
    phy_updated_callback,
    conn_param_changed_callback,
};

bool wcpays_server_init(bt_instance_t* inst)
{
    wcpays_server_t* wcpay_server = &g_wcpays_server;
    bt_status_t status = BT_STATUS_FAIL;
    if (wcpay_server->inst != NULL)
    {
        LOG_W("Already init!");
        return true;
    }
    if (inst == NULL)
    {
        LOG_E("Invalid pararms!");
        return false;
    }

    wcpay_server->inst = inst;

    status = bt_gatts_register_service(inst, &wcpay_server->handle, &g_gatts_cbs);
    if (status != BT_STATUS_SUCCESS)
    {
        return false;
    }

    status = bt_gatts_add_attr_table(wcpay_server->handle, &g_hrp_db);
    if (status != BT_STATUS_SUCCESS)
    {
        return false;
    }
    LOG_D("success!");
    return true;
}

void wcpays_server_send_data(bt_address_t* addr, uint8_t* data, uint16_t len)
{
    wcpays_server_t* wcpay_server = &g_wcpays_server;
    wcpays_server_device_t* device = find_device(addr);
    bt_status_t ret;

    if (device == NULL)
    {
        LOG_E("Device not connected!");
        return;
    }
    if (!(device->cccd & (WCPAYS_INDICATION_ENABLED | WCPAYS_NOTIFICATION_ENABLED)))
    {
        LOG_E("Device not enable the notification or indication!");
        return;
    }

    ret = bt_gatts_notify(wcpay_server->handle, addr, WCPAYS_ID_CHAR_DATA, data, len);
    if (ret != BT_STATUS_SUCCESS)
    {
        LOG_E("send notification failed!");
    }
}

void wcpays_server_connect(bt_address_t* bd_addr, ble_addr_type_t type)
{
    wcpays_server_t* wcpay_server = &g_wcpays_server;
    if (bd_addr == NULL)
    {
        LOG_E("Invalid params");
        return;
    }
    bt_gatts_connect(wcpay_server->handle, bd_addr, type);
}

void wcpays_server_disconnect(bt_address_t* bd_addr)
{
    wcpays_server_t* wcpay_server = &g_wcpays_server;
    if (bd_addr == NULL)
    {
        LOG_E("Invalid params");
        return;
    }
    bt_gatts_disconnect(wcpay_server->handle, bd_addr);
}