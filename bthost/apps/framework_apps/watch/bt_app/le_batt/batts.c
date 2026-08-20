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
 * @file batts.c
 * @brief Heart Rate Profile Sensor Implementation
 * @version 0.1
 * @date 2024-04-29
 *
 * @copyright Copyright (C) Bestechnic 2020-2024
 *
 */
#include "bt_status.h"
#define LOG_TAG "[BATT][SERVER]"

#include <string.h>
#include <bt_gatts.h>
#include <bt_gatt_defs.h>

#include "bt_utils/bt_logger.h"

#include "bt_utils.h"
#include "batts.h"

enum
{
    BATTS_ID_SERVICE,
    BATTS_ID_CHAR_LEVEL,
    BATTS_ID_CCCD_LEVEL,
};

typedef struct
{
    bool                in_use;
    uint16_t            cccd;
    bt_address_t        address;
    uint16_t            gatt_mtu;
} batts_device_t;

typedef struct
{
    bt_instance_t*   inst;
    gatts_handle_t   handle;
    uint8_t          level;
    batts_device_t   devices[BATT_MAX_CONNECTIONS];
} batt_server_t;

static uint16_t batts_on_attr_read_cb(gatts_handle_t srv_handle, bt_address_t* addr, uint16_t attr_handle, uint32_t req_handle);
static uint16_t batts_on_attr_write_cb(void* srv_handle, bt_address_t* addr, uint16_t attr_handle, const uint8_t* value, uint16_t length, uint16_t offset);

static batt_server_t g_batts;

static gatt_attr_db_t g_batt_atts[] =
{
    GATT_H_PRIMARY_SERVICE(BT_UUID_DECLARE_16(BATT_SERVICE_UUID), BATTS_ID_SERVICE),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(BATT_CHAR_LEVEL_UUID), GATT_PROP_INDICATE | GATT_PROP_NOTIFY | GATT_PROP_READ, GATT_PERM_READ, batts_on_attr_read_cb, NULL, BATTS_ID_CHAR_LEVEL),
    GATT_H_DESCRIPTOR(BT_UUID_DECLARE_16(BATT_DESC_CCCD_UUID), GATT_PERM_READ | GATT_PERM_WRITE, ATTR_RSP_BY_APP, batts_on_attr_read_cb, batts_on_attr_write_cb, NULL, 0, BATTS_ID_CCCD_LEVEL),
};

static gatt_srv_db_t g_batt_db =
{
    .attr_db = g_batt_atts,
    .attr_num = sizeof(g_batt_atts) / sizeof(gatt_attr_db_t),
};

static batts_device_t* find_device(const bt_address_t* addr)
{
    batt_server_t* batts = &g_batts;
    batts_device_t* device = NULL;
    for (uint16_t i = 0; i < BATT_MAX_CONNECTIONS; i++)
    {
        device = &batts->devices[i];
        if (device->in_use && bt_addr_compare(&device->address, addr) == 0)
        {
            return device;
        }
    }
    return 0;
}

static batts_device_t* alloc_device(bt_address_t* addr)
{
    batt_server_t* batts = &g_batts;
    batts_device_t* device = find_device(addr);
    if (device != NULL)
    {
        LOG_W("Already alloc the device for " STRMAC, MAC2STR(addr->addr));
        return device;
    }
    for (uint16_t i = 0; i < BATT_MAX_CONNECTIONS; i++)
    {
        device = &batts->devices[i];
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
    batts_device_t* device = find_device(addr);
    if (device != NULL)
    {
        device->in_use = false;
    }
}

static uint16_t batts_on_attr_read_cb(gatts_handle_t srv_handle, bt_address_t* addr, uint16_t attr_handle, uint32_t req_handle)
{
    batt_server_t* batts = &g_batts;
    batts_device_t* device = find_device(addr);
    bt_status_t ret = BT_STATUS_FAIL;
    if (device == NULL)
    {
        return ret;
    }

    if (attr_handle == BATTS_ID_CHAR_LEVEL)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, &batts->level, sizeof(batts->level));
    }
    return ret;
}

static uint16_t batts_on_attr_write_cb(void* srv_handle, bt_address_t* addr, uint16_t attr_handle, const uint8_t* value, uint16_t length, uint16_t offset)
{
    batts_device_t* device = find_device(addr);
    if (attr_handle == BATTS_ID_CCCD_LEVEL)
    {
        device->cccd = *((uint16_t*)value);
        if (device->cccd & BATT_NTF_EN)
        {
            LOG_D("gatts service batt enable notification, addr:" STRMAC, MAC2STR(addr->addr));
        }
        else if (device->cccd & BATT_IND_EN)
        {
            LOG_D("gatts service batt enable indication, addr:" STRMAC, MAC2STR(addr->addr));
        }
        else
        {
            LOG_D("gatts service disable batt indication and notification");
        }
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
    LOG_D("gatts service notify complete, addr:" STRMAC ", handle 0x%" PRIx16 ", status:%d",MAC2STR(addr->addr), attr_handle, status);

}

static void mtu_changed_callback(void* srv_handle, bt_address_t* addr, uint32_t mtu)
{
    batts_device_t* device = find_device(addr);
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

bool batt_server_init(bt_instance_t* inst)
{
    batt_server_t* batts = &g_batts;
    bt_status_t status = BT_STATUS_FAIL;
    if (batts->inst != NULL)
    {
        LOG_W("Already init!");
        return true;
    }
    if (inst == NULL)
    {
        LOG_E("Invalid pararms!");
        return false;
    }

    batts->inst = inst;
    batts->level = 0;

    status = bt_gatts_register_service(inst, &batts->handle, &g_gatts_cbs);
    if (status != BT_STATUS_SUCCESS)
    {
        return false;
    }

    status = bt_gatts_add_attr_table(batts->handle, &g_batt_db);
    if (status != BT_STATUS_SUCCESS)
    {
        return false;
    }
    LOG_D("success!");
    return true;
}

void batt_server_send_batt_level(bt_address_t* addr, uint8_t level)
{
    batt_server_t* batts = &g_batts;
    batts_device_t* device = find_device(addr);
    bt_status_t ret;

    if (device == NULL)
    {
        LOG_E("Device not connected!");
        return;
    }
    if (!(device->cccd & BATT_NTF_EN))
    {
        LOG_E("Device not enable the notification!");
        return;
    }
    if (level > 100)
    {
        LOG_E("Invalid battery level %d", level);
        return;
    }
    if (device->cccd & BATT_NTF_EN)
    {
        ret = bt_gatts_notify(batts->handle, addr, BATTS_ID_CHAR_LEVEL, &level, sizeof(level));
    }
    else if (device->cccd & BATT_IND_EN)
    {
        ret = bt_gatts_indicate(batts->handle, addr, BATTS_ID_CHAR_LEVEL, &level, sizeof(level));
    }
    batts->level = level;
    if (ret != BT_STATUS_SUCCESS)
    {
        LOG_E("send notification failed!");
    }
}

void batt_server_connect(bt_address_t* bd_addr, ble_addr_type_t type)
{
    batt_server_t* batts = &g_batts;
    if (bd_addr == NULL)
    {
        LOG_E("Invalid params");
        return;
    }
    bt_gatts_connect(batts->handle, bd_addr, type);
}

void batt_server_disconnect(bt_address_t* bd_addr)
{
    batt_server_t* batts = &g_batts;
    if (bd_addr == NULL)
    {
        LOG_E("Invalid params");
        return;
    }
    bt_gatts_disconnect(batts->handle, bd_addr);
}