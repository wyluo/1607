/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#define MODULE NDIP
#include "bthost_logger.h"

#if defined(NEARLINK_HOST_SUPPORT) && defined(NEAR_DIP_SUPPORT)
#include "near_app.h"

#define NEAR_DIP_VENDOR_ID  "02B0"
#define NEAR_DIP_PRODUCT_ID "0000"
#define NEAR_DIP_SW_VERSION "001F"

NEAR_DECL_PRI_SERVICE(g_near_device_info_service, // primary service, can be referenced by other service
    NEAR_SERVICE_UUID_DIPS);

NEAR_DECL_PROPERTY(g_near_device_vendor_id, // (O) string, support RD BC NTF IND
    NEAR_PROPERTY_UUID_DEVICE_VENDOR_ID,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_device_product_id, // (O) string, support RD BC NTF IND
    NEAR_PROPERTY_UUID_DEVICE_PRODUCT_ID,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_device_serial_number, // (O) string, support RD BC NTF IND
    NEAR_PROPERTY_UUID_DEVICE_SERIAL_NUMBER,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_device_hw_version, // (O) string, support RD BC NTF IND
    NEAR_PROPERTY_UUID_DEVICE_HARDWARE_VERSION,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_device_fw_version, // (O) string, support RD BC NTF IND
    NEAR_PROPERTY_UUID_DEVICE_FIRMWARE_VERSION,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_device_sw_version, // (O) string, support RD BC NTF IND
    NEAR_PROPERTY_UUID_DEVICE_SOFTWARE_VERSION,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_device_local_name, // (O) string, support RD WR WC BC NTF IND
    NEAR_PROPERTY_UUID_DEVICE_LOCAL_NAME,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_device_appearance, // (O) 3-byte, support RD BC NTF IND
    NEAR_PROPERTY_UUID_DEVICE_APPEARANCE,
    NEAR_OP_RD);

#define NEAR_DIP_SERVICE_DATA_MAX_LEN ( \
    sizeof(NEAR_DIP_VENDOR_ID) + \
    sizeof(NEAR_DIP_PRODUCT_ID) + \
    sizeof(NEAR_DIP_SW_VERSION) + \
    NEAR_DEVICE_NAME_MAX_LEN + 1 + \
    3)

#define NEAR_DIP_SERVICE_MAX_PROPERTIES (5)
#define NEAR_DIP_SERVICE_DATA_HEADER_LEN (sizeof(uint16_t) + sizeof(near_device_info_item_t) * NEAR_DIP_SERVICE_MAX_PROPERTIES)
#define NEAR_DIP_SERVICE_DATA_TOTAL_MAX_LEN (NEAR_DIP_SERVICE_DATA_HEADER_LEN + NEAR_DIP_SERVICE_DATA_MAX_LEN)

const near_attribute_t NEAR_DIP_SERVICE[] = {
    /* Service */
    near_attribute(g_near_device_info_service),
    /* Property */
    near_attribute(g_near_device_vendor_id),
    /* Property */
    near_attribute(g_near_device_product_id),
    /* Property */
    near_attribute(g_near_device_sw_version),
    /* Property */
    near_attribute(g_near_device_local_name),
    /* Property */
    near_attribute(g_near_device_appearance),
};

static int near_dip_server_callback(near_svc_t *svc, near_server_event_t event, near_server_callback_param_t param)
{
    switch (event)
    {
        case NEAR_SERV_EVENT_RECV_READ_REQ:
        {
            near_server_recv_read_req_t *read_req = param.read_req;
            const near_local_property_t *property = read_req->property;
            if (property->property_uuid == NEAR_PROPERTY_UUID_DEVICE_LOCAL_NAME)
            {
                uint8_t name_len = 0;
                const char *device_name = NULL;
                device_name = near_get_local_device_name(&name_len);
                if (device_name && name_len)
                {
                    near_ssaps_write_response_data(read_req->ctx, (uint8_t *)device_name, name_len+1);
                    return true;
                }
            }
            else if (property->property_uuid == NEAR_PROPERTY_UUID_DEVICE_APPEARANCE)
            {
                uint32_t local_appearance = near_get_local_appearance();
                uint8_t appearance[] = {CO_SPLIT_UINT32_LE(local_appearance)};
                near_ssaps_write_response_data(read_req->ctx, appearance, 3);
                return true;
            }
            else if (property->property_uuid == NEAR_PROPERTY_UUID_DEVICE_VENDOR_ID)
            {
                char vendor_id[] = {NEAR_DIP_VENDOR_ID};
                near_ssaps_write_response_data(read_req->ctx, (uint8_t *)vendor_id, sizeof(vendor_id));
                return true;
            }
            else if (property->property_uuid == NEAR_PROPERTY_UUID_DEVICE_PRODUCT_ID)
            {
                char product_id[] = {NEAR_DIP_PRODUCT_ID};
                near_ssaps_write_response_data(read_req->ctx, (uint8_t *)product_id, sizeof(product_id));
                return true;
            }
            else if (property->property_uuid == NEAR_PROPERTY_UUID_DEVICE_SOFTWARE_VERSION)
            {
                char sw_version[] = {NEAR_DIP_SW_VERSION};
                near_ssaps_write_response_data(read_req->ctx, (uint8_t *)sw_version, sizeof(sw_version));
                return true;
            }
            break;
        }
        case NEAR_SERV_EVENT_RECV_WRITE_REQ:
        {
            near_server_recv_write_req_t *p = param.write_req;
            const near_local_property_t *property = p->property;
            if (property->property_uuid == NEAR_PROPERTY_UUID_DEVICE_LOCAL_NAME)
            {
                near_set_local_device_name((char *)p->value, (uint8_t)p->value_len);
                return true;
            }
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}

const near_dip_service_data_t *near_dip_get_service_data(uint16_t *service_data_len)
{
    static uint8_t service_data[NEAR_DIP_SERVICE_DATA_TOTAL_MAX_LEN] = {CO_SPLIT_UINT16_LE(NEAR_SERVICE_UUID_DIPS)};
    near_device_info_item_t *item = (near_device_info_item_t *)(service_data + sizeof(uint16_t));
    uint16_t curr_service_data_len = 0;
    const char *device_name = NULL;
    uint8_t name_len = 0;

    item->device_info_type = NEAR_DEVICE_VENDOR_ID;
    item->device_info_len = sizeof(NEAR_DIP_VENDOR_ID);
    memcpy(item+1, NEAR_DIP_VENDOR_ID, item->device_info_len);
    item = (near_device_info_item_t *)(((uint8_t *)(item + 1)) + item->device_info_len);

    item->device_info_type = NEAR_DEVICE_PRODUCT_ID;
    item->device_info_len = sizeof(NEAR_DIP_PRODUCT_ID);
    memcpy(item+1, NEAR_DIP_PRODUCT_ID, item->device_info_len);
    item = (near_device_info_item_t *)(((uint8_t *)(item + 1)) + item->device_info_len);

    item->device_info_type = NEAR_DEVICE_SW_VERSION;
    item->device_info_len = sizeof(NEAR_DIP_SW_VERSION);
    memcpy(item+1, NEAR_DIP_SW_VERSION, item->device_info_len);
    item = (near_device_info_item_t *)(((uint8_t *)(item + 1)) + item->device_info_len);

    device_name = near_get_local_device_name(&name_len);
    if (device_name && name_len)
    {
        item->device_info_type = NEAR_DEVICE_LOCAL_NAME;
        item->device_info_len = name_len;
        memcpy(item+1, device_name, item->device_info_len);
        item = (near_device_info_item_t *)(((uint8_t *)(item + 1)) + item->device_info_len);
    }

    uint32_t local_appearance = near_get_local_appearance();
    uint8_t appearance[] = {CO_SPLIT_UINT32_LE(local_appearance)};
    item->device_info_type = NEAR_DEVICE_APPEARANCE;
    item->device_info_len = 3;
    memcpy(item+1, appearance, item->device_info_len);
    item = (near_device_info_item_t *)(((uint8_t *)(item + 1)) + item->device_info_len);

    curr_service_data_len = ((uint8_t *)item) - service_data;
    CO_ASSERT_2(curr_service_data_len <= sizeof(service_data), curr_service_data_len, sizeof(service_data));

    if (service_data_len)
    {
        *service_data_len = curr_service_data_len;
    }

    return (near_dip_service_data_t *)service_data;
}

/**
 * near dip client
 *
*/

typedef struct {
    near_prf_t head;
    uint16_t peer_service_handle;
    uint16_t vendor_id_handle;
    uint16_t product_id_handle;
    uint16_t serial_number_handle;
    uint16_t hw_version_handle;
    uint16_t fw_version_handle;
    uint16_t sw_version_handle;
    uint16_t device_name_handle;
    uint16_t device_appearance_handle;
} near_dip_prf_conn_t;

static uint8_t g_dip_prf_id;
static near_dip_client_callback_t g_dip_prf_cb;

bt_status_t near_dip_register_client_callback(near_dip_client_callback_t callback)
{
    g_dip_prf_cb = callback;
    return NEAR_STS_SUCCESS;
}

static void near_dip_client_report_info(near_dip_prf_conn_t *conn, near_device_info_type_t type, const uint8_t *value, uint16_t len)
{
    near_dip_client_callback_param_t param = {0};

    param.type = type;
    param.con_idx = conn->head.con_idx;
    param.connhdl = conn->head.connhdl;
    param.appearance = (type == NEAR_DEVICE_APPEARANCE) ? CO_COMBINE_UINT24_LE(value) : 0;
    param.value = (char *)value;
    param.value_len = len;

    if (value == NULL || len == 0)
    {
        return;
    }

    if (g_dip_prf_cb)
    {
        g_dip_prf_cb(&param);
    }
}

static void near_dip_clear_prf_conn(near_dip_prf_conn_t *conn)
{
    conn->peer_service_handle = 0;
    conn->vendor_id_handle = 0;
    conn->product_id_handle = 0;
    conn->serial_number_handle = 0;
    conn->hw_version_handle = 0;
    conn->fw_version_handle = 0;
    conn->sw_version_handle = 0;
    conn->device_name_handle = 0;
    conn->device_appearance_handle = 0;
}

bt_status_t near_dip_start_discover(uint16_t connhdl)
{
    near_dip_prf_conn_t *conn = NULL;

    conn = (near_dip_prf_conn_t *)near_ssapc_get_profile(g_dip_prf_id, connhdl);
    if (conn == NULL)
    {
        CO_LOG_ERR_2(BT_STS_INVALID_CONNECTION, g_dip_prf_id, connhdl);
        return BT_STS_INVALID_CONNECTION;
    }

    CO_LOG_INFO_2(BT_STS_START_DISCOVER, g_dip_prf_id, connhdl);

    near_dip_clear_prf_conn(conn);

    near_ssapc_discover_service(&conn->head, NEAR_SERVICE_UUID_DIPS, NULL);
    return BT_STS_SUCCESS;
}

bt_status_t near_dip_read_peer_device_info(uint16_t connhdl, near_device_info_type_t type)
{
    near_dip_prf_conn_t *conn = NULL;
    uint16_t property_handle = 0;

    conn = (near_dip_prf_conn_t *)near_ssapc_get_profile(g_dip_prf_id, connhdl);
    if (conn == NULL)
    {
        CO_LOG_ERR_2(BT_STS_INVALID_CONNECTION, g_dip_prf_id, connhdl);
        return BT_STS_INVALID_CONNECTION;
    }

    switch (type)
    {
        case NEAR_DEVICE_VENDOR_ID:
            property_handle = conn->vendor_id_handle;
            break;
        case NEAR_DEVICE_PRODUCT_ID:
            property_handle = conn->product_id_handle;
            break;
        case NEAR_DEVICE_SERIAL_NUMBER:
            property_handle = conn->serial_number_handle;
            break;
        case NEAR_DEVICE_HW_VERSION:
            property_handle = conn->hw_version_handle;
            break;
        case NEAR_DEVICE_FW_VERSION:
            property_handle = conn->fw_version_handle;
            break;
        case NEAR_DEVICE_SW_VERSION:
            property_handle = conn->sw_version_handle;
            break;
        case NEAR_DEVICE_LOCAL_NAME:
            property_handle = conn->device_name_handle;
            break;
        case NEAR_DEVICE_APPEARANCE:
            property_handle = conn->device_appearance_handle;
            break;
        default:
            break;
    }

    if (property_handle == 0)
    {
        CO_LOG_ERR_3(BT_STS_INVALID_ATTR_HANDLE, g_dip_prf_id, connhdl, type);
        return BT_STS_INVALID_ATTR_HANDLE;
    }

    return near_ssapc_read_value(&conn->head, property_handle, NEAR_PROPERTY_DATA_VALUE);
}

static int near_dip_client_callback(near_prf_t *prf, near_profile_event_t event, near_profile_callback_param_t param)
{
    near_attr_uuid_t property_uuid_list[] = {
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_DEVICE_LOCAL_NAME)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_DEVICE_APPEARANCE)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_DEVICE_VENDOR_ID)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_DEVICE_PRODUCT_ID)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_DEVICE_SERIAL_NUMBER)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_DEVICE_HARDWARE_VERSION)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_DEVICE_FIRMWARE_VERSION)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_DEVICE_SOFTWARE_VERSION)}, false},
    };

    near_dip_prf_conn_t *conn = (near_dip_prf_conn_t *)prf;

    switch (event)
    {
        case NEAR_PROF_EVENT_CONN_OPENED:
        case NEAR_PROF_EVENT_SERVICE_CHANGED:
        {
            near_dip_clear_prf_conn(conn);
            break;
        }
        case NEAR_PROF_EVENT_CONN_CLOSED:
        {
            near_dip_clear_prf_conn(conn);
            break;
        }
        case NEAR_PROF_EVENT_RECV_SERVICE:
        {
            near_profile_recv_service_t *p = (near_profile_recv_service_t *)param.recv_service;
            near_profile_service_t *service = p->service;
            if (p->error_code || p->service_count == 0)
            {
                CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, p->error_code, p->service_count);
                break;
            }
            conn->peer_service_handle = service->start_handle;
            near_ssapc_discover_property(prf, service->start_handle, NEAR_SERVICE_PROPERTY, property_uuid_list, ARRAY_SIZE(property_uuid_list));
            break;
        }
        case NEAR_PROF_EVENT_RECV_PROPERTY:
        {
            near_profile_recv_property_t *p = (near_profile_recv_property_t *)param.recv_property;
            near_profile_property_t *property = NULL;
            if (p->error_code || p->property_count == 0)
            {
                CO_LOG_ERR_4(BT_STS_PROPERTY_NOT_FOUND, (p->discover_idx<<16)|p->discover_cmpl, p->error_code, p->property_count, p->property_uuid);
                break;
            }
            property = p->property;
            CO_LOG_INFO_3(BT_STS_NEAR_PROPERTY, (p->discover_idx<<16)|p->discover_cmpl, p->property_uuid, property->handle);
            near_ssapc_read_value(&conn->head, property->handle, NEAR_PROPERTY_DATA_VALUE);
            if (p->property_uuid == NEAR_PROPERTY_UUID_DEVICE_LOCAL_NAME)
            {
                conn->device_name_handle = property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_DEVICE_APPEARANCE)
            {
                conn->device_appearance_handle = property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_DEVICE_VENDOR_ID)
            {
                conn->vendor_id_handle = property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_DEVICE_PRODUCT_ID)
            {
                conn->product_id_handle = property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_DEVICE_SERIAL_NUMBER)
            {
                conn->serial_number_handle = property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_DEVICE_HARDWARE_VERSION)
            {
                conn->hw_version_handle = property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_DEVICE_FIRMWARE_VERSION)
            {
                conn->fw_version_handle = property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_DEVICE_SOFTWARE_VERSION)
            {
                conn->sw_version_handle = property->handle;
            }
            break;
        }
        case NEAR_PROF_EVENT_RECV_READ_RSP:
        {
            near_device_info_type_t type = NEAR_DEVICE_INVALID_INFO;
            near_profile_recv_read_rsp_t *p = (near_profile_recv_read_rsp_t *)param.recv_read_rsp;
            if (p->error_code || p->value_len == 0 || p->handle == 0)
            {
                CO_LOG_ERR_3(BT_STS_READ_REQ_FAILED, p->handle, p->error_code, p->value_len);
                break;
            }
            if (p->handle == conn->device_name_handle)
            {
                DEBUG_INFO(0, "peer device name %s", p->value);
                type = NEAR_DEVICE_LOCAL_NAME;
            }
            else if (p->handle == conn->device_appearance_handle)
            {
                uint32_t appearance = CO_COMBINE_UINT24_LE(p->value);
                DEBUG_INFO(0, "peer device appearance %08x", appearance);
                type = NEAR_DEVICE_APPEARANCE;
            }
            else if (p->handle == conn->vendor_id_handle)
            {
                DEBUG_INFO(0, "peer vendor id %s", p->value);
                type = NEAR_DEVICE_VENDOR_ID;
            }
            else if (p->handle == conn->product_id_handle)
            {
                DEBUG_INFO(0, "peer product id %s", p->value);
                type = NEAR_DEVICE_PRODUCT_ID;
            }
            else if (p->handle == conn->serial_number_handle)
            {
                DEBUG_INFO(0, "peer serial number %s", p->value);
                type = NEAR_DEVICE_SERIAL_NUMBER;
            }
            else if (p->handle == conn->hw_version_handle)
            {
                DEBUG_INFO(0, "peer hw version %s", p->value);
                type = NEAR_DEVICE_HW_VERSION;
            }
            else if (p->handle == conn->fw_version_handle)
            {
                DEBUG_INFO(0, "peer fw version %s", p->value);
                type = NEAR_DEVICE_FW_VERSION;
            }
            else if (p->handle == conn->sw_version_handle)
            {
                DEBUG_INFO(0, "peer sw version %s", p->value);
                type = NEAR_DEVICE_SW_VERSION;
            }
            if (type != NEAR_DEVICE_INVALID_INFO)
            {
                near_dip_client_report_info(conn, type, p->value, p->value_len);
            }
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}

void near_dip_init(void)
{
    near_ssaps_register_service(NEAR_DIP_SERVICE, ARRAY_SIZE(NEAR_DIP_SERVICE), near_dip_server_callback, NULL);

    near_prf_cfg_t prf_cfg = {0};
    prf_cfg.prf_size = sizeof(near_dip_prf_conn_t);
    g_dip_prf_id = near_ssapc_register_profile(near_dip_client_callback, &prf_cfg);
}

#endif /* NEAR_DIP_SUPPORT */
