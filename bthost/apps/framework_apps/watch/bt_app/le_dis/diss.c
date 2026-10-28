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
 * @file diss.c
 * @brief Heart Rate Profile Sensor Implementation
 * @version 0.1
 * @date 2024-04-29
 *
 * @copyright Copyright (C) Bestechnic 2020-2024
 *
 */
#include "bt_status.h"
#define LOG_TAG "[DIS][SERVER]"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <bt_gatts.h>
#include <bt_gatt_defs.h>

#include "dis.h"
#include "bt_utils/bt_logger.h"
#include "bt_utils.h"

enum
{
    DIS_SERVICE_IDX,
    DIS_CHAR_MANU_NAME_IDX,
    DIS_CHAR_MODEL_NUM_IDX,
    DIS_CHAR_SERIAL_NUM_IDX,
    DIS_CHAR_HW_REVISION_IDX,
    DIS_CHAR_FW_REVISION_IDX,
    DIS_CHAR_SW_REVISION_IDX,
    DIS_CHAR_SYSTEM_ID_IDX,
    DIS_CHAR_IEEE_REG_DATA_LIST_IDX,
    DIS_CHAR_PNP_ID_IDX,
    DIS_CHAR_UDI_FOR_MRDICAL_DEVICE_IDX,
};

typedef struct
{
    bool                in_use;
    uint16_t            cccd;
    bt_address_t        address;
    uint16_t            gatt_mtu;
} diss_device_t;

typedef struct
{
    bt_instance_t*   inst;
    gatts_handle_t   handle;
    diss_device_t   devices[DIS_MAX_CONNECTIONS];
} dis_server_t;

static uint16_t diss_on_attr_read_cb(gatts_handle_t srv_handle, bt_address_t* addr, uint16_t attr_handle, uint32_t req_handle);

static dis_server_t g_diss;

static uint8_t read_char_manu_name_value[] = "Hello nuttex demo";

static uint8_t read_char_model_num[] = "10";

static uint8_t read_char_serial_num[] = "8";

static uint8_t read_char_hw_revision[] = "HW_V1.20";

static uint8_t read_char_fw_revision[] = "FW_V1.30";

static uint8_t read_char_sw_revision[] = "SW_V1.50";

static uint8_t read_char_system_id[] = "BES_NUTTX_192.0";

static uint8_t read_char_ieee_data_list[] = "CE_19254548CP8802";

static uint8_t read_char_pnp_id[] = "0102B000010203";

static uint8_t read_char_uid_di[] = "(01)01234567890123(81)SN123456";

static gatt_attr_db_t g_dis_atts[] =
{
    GATT_H_PRIMARY_SERVICE(BT_UUID_DECLARE_16(DIS_SERVICE_UUID), DIS_SERVICE_IDX),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(DIS_CHAR_MANU_NAME_UUID), GATT_PROP_READ, GATT_PERM_READ, diss_on_attr_read_cb, NULL, DIS_CHAR_MANU_NAME_IDX),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(DIS_CHAR_MODEL_NUM_UUID), GATT_PROP_READ, GATT_PERM_READ, diss_on_attr_read_cb, NULL, DIS_CHAR_MODEL_NUM_IDX),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(DIS_CHAR_SERIAL_NUM_UUID), GATT_PROP_READ, GATT_PERM_READ, diss_on_attr_read_cb, NULL, DIS_CHAR_SERIAL_NUM_IDX),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(DIS_CHAR_HW_REVISION_UUID), GATT_PROP_READ, GATT_PERM_READ, diss_on_attr_read_cb, NULL, DIS_CHAR_HW_REVISION_IDX),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(DIS_CHAR_FW_REVISION_UUID), GATT_PROP_READ, GATT_PERM_READ, diss_on_attr_read_cb, NULL, DIS_CHAR_FW_REVISION_IDX),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(DIS_CHAR_SW_REVISION_UUID), GATT_PROP_READ, GATT_PERM_READ, diss_on_attr_read_cb, NULL, DIS_CHAR_SW_REVISION_IDX),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(DIS_CHAR_SYSTEM_ID_UUID), GATT_PROP_READ, GATT_PERM_READ, diss_on_attr_read_cb, NULL, DIS_CHAR_SYSTEM_ID_IDX),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(DIS_CHAR_IEEE_REG_DATA_LIST_UUID), GATT_PROP_READ, GATT_PERM_READ, diss_on_attr_read_cb, NULL, DIS_CHAR_IEEE_REG_DATA_LIST_IDX),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(DIS_CHAR_PNP_ID_UUID), GATT_PROP_READ, GATT_PERM_READ, diss_on_attr_read_cb, NULL, DIS_CHAR_PNP_ID_IDX),
    GATT_H_CHARACTERISTIC_USER_RSP(BT_UUID_DECLARE_16(DIS_CHAR_UDI_FOR_MRDICAL_DEVICE_UUID), GATT_PROP_READ, GATT_PERM_READ, diss_on_attr_read_cb, NULL, DIS_CHAR_UDI_FOR_MRDICAL_DEVICE_IDX),
};

static gatt_srv_db_t g_dis_db =
{
    .attr_db = g_dis_atts,
    .attr_num = sizeof(g_dis_atts) / sizeof(gatt_attr_db_t),
};

static diss_device_t* find_device(const bt_address_t* addr)
{
    dis_server_t* diss = &g_diss;
    diss_device_t* device = NULL;
    for (uint16_t i = 0; i < DIS_MAX_CONNECTIONS; i++)
    {
        device = &diss->devices[i];
        if (device->in_use && bt_addr_compare(&device->address, addr) == 0)
        {
            return device;
        }
    }
    return 0;
}

static diss_device_t* alloc_device(bt_address_t* addr)
{
    dis_server_t* diss = &g_diss;
    diss_device_t* device = find_device(addr);
    if (device != NULL)
    {
        LOG_W("Already alloc the device for " STRMAC, MAC2STR(addr->addr));
        return device;
    }
    for (uint16_t i = 0; i < DIS_MAX_CONNECTIONS; i++)
    {
        device = &diss->devices[i];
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
    diss_device_t* device = find_device(addr);
    if (device != NULL)
    {
        device->in_use = false;
    }
}

static uint16_t diss_on_attr_read_cb(gatts_handle_t srv_handle, bt_address_t* addr, uint16_t attr_handle, uint32_t req_handle)
{
    diss_device_t* device = find_device(addr);
    bt_status_t ret = BT_STATUS_FAIL;

    if (device == NULL)
    {
        return ret;
    }

    if (attr_handle == DIS_CHAR_MANU_NAME_IDX)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, read_char_manu_name_value, sizeof(read_char_manu_name_value));
    }
    else if(attr_handle == DIS_CHAR_MODEL_NUM_IDX)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, read_char_model_num, sizeof(read_char_model_num));
    }
    else if(attr_handle == DIS_CHAR_SERIAL_NUM_IDX)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, read_char_serial_num, sizeof(read_char_serial_num));
    }
    else if(attr_handle == DIS_CHAR_HW_REVISION_IDX)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, read_char_hw_revision, sizeof(read_char_hw_revision));
    }
    else if(attr_handle == DIS_CHAR_FW_REVISION_IDX)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, read_char_fw_revision, sizeof(read_char_fw_revision));
    }
    else if(attr_handle == DIS_CHAR_SW_REVISION_IDX)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, read_char_sw_revision, sizeof(read_char_sw_revision));
    }
    else if(attr_handle == DIS_CHAR_SYSTEM_ID_IDX)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, read_char_system_id, sizeof(read_char_system_id));
    }
    else if(attr_handle == DIS_CHAR_IEEE_REG_DATA_LIST_IDX)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, read_char_ieee_data_list, sizeof(read_char_ieee_data_list));
    }
    else if(attr_handle == DIS_CHAR_PNP_ID_IDX)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, read_char_pnp_id, sizeof(read_char_pnp_id));
    }
    else if(attr_handle == DIS_CHAR_UDI_FOR_MRDICAL_DEVICE_IDX)
    {
        ret = bt_gatts_response(srv_handle, addr, req_handle, read_char_uid_di, sizeof(read_char_uid_di));
    }

    return ret;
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
    diss_device_t* device = find_device(addr);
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

bool dis_server_init(bt_instance_t* inst)
{
    dis_server_t* diss = &g_diss;
    bt_status_t status = BT_STATUS_FAIL;
    if (diss->inst != NULL)
    {
        LOG_W("%s Already init!", __func__);
        return true;
    }
    if (inst == NULL)
    {
        LOG_E("%s Invalid pararms!", __func__);
        return false;
    }

    diss->inst = inst;

    status = bt_gatts_register_service(inst, &diss->handle, &g_gatts_cbs);
    if (status != BT_STATUS_SUCCESS)
    {
        LOG_W("%s %d status:%d", __func__, __LINE__, status);
        return false;
    }

    status = bt_gatts_add_attr_table(diss->handle, &g_dis_db);
    if (status != BT_STATUS_SUCCESS)
    {
        LOG_W("%s %d status:%d", __func__, __LINE__, status);
        return false;
    }

    LOG_D("%s success!", __func__);
    return true;
}

void dis_server_connect(bt_address_t* bd_addr, ble_addr_type_t type)
{
    dis_server_t* diss = &g_diss;
    if (bd_addr == NULL)
    {
        LOG_E("Invalid params");
        return;
    }
    bt_gatts_connect(diss->handle, bd_addr, type);
}

void dis_server_disconnect(bt_address_t* bd_addr)
{
    dis_server_t* diss = &g_diss;
    if (bd_addr == NULL)
    {
        LOG_E("Invalid params");
        return;
    }
    bt_gatts_disconnect(diss->handle, bd_addr);
}