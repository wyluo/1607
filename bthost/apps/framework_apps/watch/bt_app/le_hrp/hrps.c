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
 * @file hrps.c
 * @brief Heart Rate Profile Sensor Implementation
 * @version 0.1
 * @date 2024-04-29
 *
 * @copyright Copyright (C) Bestechnic 2020-2024
 *
 */
#include "bt_status.h"
#include "plat_types.h"
#define LOG_TAG "[HRP][SERVER]"

#include <string.h>

#include <bt_gatts.h>
#include <bt_gatt_defs.h>
#include <bt_utils.h>

#include "bt_utils/bt_logger.h"
#include "hrps.h"

enum
{
    HRPS_ID_SERVICE,
    HRPS_ID_CHAR_MEAS,
    HRPS_ID_CCCD_MEAS,
    HRPS_ID_CHAR_BODY,
    HRPS_ID_CHAR_CTRL,
};

typedef struct
{
    bool                in_use;
    uint16_t            cccd;
    bt_address_t        address;
    uint16_t            gatt_mtu;
} hrps_device_t;

typedef struct
{
    bt_instance_t*  inst;
    gatts_handle_t  handle;
    uint32_t        eng_exp_count;
    hrps_device_t   devices[HRP_MAX_CONNECTIONS];
} hrp_server_t;

static uint16_t hrps_on_attr_read_cb(gatts_handle_t srv_handle, bt_address_t* addr, uint16_t attr_handle, uint32_t req_handle);
static uint16_t hrps_on_attr_write_cb(void* srv_handle, bt_address_t* addr, uint16_t attr_handle, const uint8_t* value, uint16_t length, uint16_t offset);

static hrp_server_t g_hrps;

static gatt_attr_db_t g_hrp_atts[] =
{
    GATT_H_PRIMARY_SERVICE(BT_UUID_DECLARE_16(HRP_SERVICE_UUID), HRPS_ID_SERVICE),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(HRP_CHAR_MEAS_UUID), GATT_PROP_NOTIFY, GATT_PERM_READ, NULL, NULL, HRPS_ID_CHAR_MEAS),
    GATT_H_DESCRIPTOR(BT_UUID_DECLARE_16(HRP_DESC_CCCD_UUID), GATT_PERM_READ | GATT_PERM_WRITE, ATTR_RSP_BY_APP, hrps_on_attr_read_cb, hrps_on_attr_write_cb, NULL, 0, HRPS_ID_CCCD_MEAS),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(HRP_CHAR_BODY_LOC_UUID), GATT_PROP_READ, GATT_PERM_READ, hrps_on_attr_read_cb, NULL, HRPS_ID_CHAR_BODY),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(HRP_CHAR_CTRL_POINT_UUID), GATT_PROP_WRITE, GATT_PERM_WRITE, NULL, hrps_on_attr_write_cb, HRPS_ID_CHAR_CTRL),
};

static gatt_srv_db_t g_hrp_db =
{
    .attr_db = g_hrp_atts,
    .attr_num = sizeof(g_hrp_atts) / sizeof(gatt_attr_db_t),
};

static hrps_device_t* find_device(const bt_address_t* addr)
{
    hrp_server_t* hrps = &g_hrps;
    hrps_device_t* device = NULL;
    for (uint16_t i = 0; i < HRP_MAX_CONNECTIONS; i++)
    {
        device = &hrps->devices[i];
        if (device->in_use && bt_addr_compare(&device->address, addr) == 0)
        {
            return device;
        }
    }
    return 0;
}

static hrps_device_t* alloc_device(bt_address_t* addr)
{
    hrp_server_t* hrps = &g_hrps;
    hrps_device_t* device = find_device(addr);
    if (device != NULL)
    {
        LOG_W("Already alloc the device for " STRMAC, MAC2STR(addr->addr));
        return device;
    }
    for (uint16_t i = 0; i < HRP_MAX_CONNECTIONS; i++)
    {
        device = &hrps->devices[i];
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
    POSSIBLY_UNUSED hrp_server_t* hrps = &g_hrps;
    hrps_device_t* device = find_device(addr);
    if (device != NULL)
    {
        device->in_use = false;
    }
}

static uint16_t hrps_on_attr_read_cb(gatts_handle_t srv_handle, bt_address_t* addr, uint16_t attr_handle, uint32_t req_handle)
{
    hrps_device_t* device = find_device(addr);
    uint8_t location = HRP_SENS_LOC_WRIST;
    bt_status_t ret = BT_STATUS_FAIL;
    if (device == NULL)
    {
        return ret;
    }

    if (attr_handle == HRPS_ID_CHAR_BODY)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, &location, sizeof(location));
    }
    else if (attr_handle == HRPS_ID_CCCD_MEAS)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, (uint8_t*)&device->cccd, sizeof(device->cccd));
    }

    return ret;
}

static uint16_t hrps_on_attr_write_cb(void* srv_handle, bt_address_t* addr, uint16_t attr_handle, const uint8_t* value, uint16_t length, uint16_t offset)
{
    hrps_device_t* device = find_device(addr);
    uint8_t reset = 0;
    if (attr_handle == HRPS_ID_CHAR_CTRL)
    {
        reset = value[0];
        if (reset == 0x01)
        {
            g_hrps.eng_exp_count = 0;
            LOG_D("reset engery count");
        }
    }
    else if (attr_handle == HRPS_ID_CCCD_MEAS)
    {
        device->cccd = *((uint16_t*)value);
        LOG_D("gatts service meas notification %s, addr:" STRMAC, (device->cccd & HRP_NTF_EN ? "enable" : "disable"), MAC2STR(addr->addr));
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
    hrps_device_t* device = find_device(addr);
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

bool hrp_server_init(bt_instance_t* inst)
{
    hrp_server_t* hrps = &g_hrps;
    bt_status_t status = BT_STATUS_FAIL;
    if (hrps->inst != NULL)
    {
        LOG_W("Already init!");
        return true;
    }
    if (inst == NULL)
    {
        LOG_E("Invalid pararms!");
        return false;
    }

    hrps->inst = inst;
    hrps->eng_exp_count = 0;

    status = bt_gatts_register_service(inst, &hrps->handle, &g_gatts_cbs);
    if (status != BT_STATUS_SUCCESS)
    {
        return false;
    }

    status = bt_gatts_add_attr_table(hrps->handle, &g_hrp_db);
    if (status != BT_STATUS_SUCCESS)
    {
        return false;
    }
    LOG_D("success!");
    return true;
}

void hrp_server_meas_send(bt_address_t* addr, const hrp_meas_t* meas_data)
{
    hrp_server_t* hrps = &g_hrps;
    hrps_device_t* device = find_device(addr);
    uint8_t buf[sizeof(hrp_meas_t)] = {0};
    uint8_t* p = buf;
    bt_status_t ret;

    if (device == NULL)
    {
        LOG_E("Device not connected!");
        return;
    }
    if (!(device->cccd & HRP_NTF_EN))
    {
        LOG_E("Device not enable the notification!");
        return;
    }
    UINT8_TO_STREAM(p, meas_data->flags);
    if (meas_data->flags & HRP_FLAG_HR_VALUE_FORMAT)
    {
        UINT16_TO_STREAM(p, meas_data->heart_rate);
    }
    else
    {
        UINT8_TO_STREAM(p, meas_data->heart_rate);
    }
    if (meas_data->flags & HRP_FLAG_NRG_EXP_PRSNT)
    {
        hrps->eng_exp_count += meas_data->energy_expended;
        if (hrps->eng_exp_count > 0XFFFF)
        {
            hrps->eng_exp_count = 0XFFFF;
        }
        UINT16_TO_STREAM(p, hrps->eng_exp_count);
    }
    if (meas_data->flags & HRP_FLAG_RR_INTVL_PRSNT)
    {
        ARRAY_TO_STREAM(p, meas_data->rr_intervals, sizeof(meas_data->rr_intervals[0]) * meas_data->nb_rr_interval);
    }
    ret = bt_gatts_notify(hrps->handle, addr, HRPS_ID_CHAR_MEAS, buf, (p - buf));
    if (ret != BT_STATUS_SUCCESS)
    {
        LOG_E("send notification failed!");
    }
}

void hrp_server_connect(bt_address_t* bd_addr, ble_addr_type_t type)
{
    hrp_server_t* hrps = &g_hrps;
    if (bd_addr == NULL)
    {
        LOG_E("Invalid params");
        return;
    }
    bt_gatts_connect(hrps->handle, bd_addr, type);
}

void hrp_server_disconnect(bt_address_t* bd_addr)
{
    hrp_server_t* hrps = &g_hrps;
    if (bd_addr == NULL)
    {
        LOG_E("Invalid params");
        return;
    }
    bt_gatts_disconnect(hrps->handle, bd_addr);
}