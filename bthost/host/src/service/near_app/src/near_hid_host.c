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
#define MODULE HIOH
#include "bthost_logger.h"
#if defined(NEARLINK_HOST_SUPPORT) && defined(NEAR_HID_HOST_SUPPORT)
#include "near_hid.h"

/**
 * Nearlink Wireless Communication System - Basic Application Layer -
 *              Human Input/Output Application (Application Instance Stadard)
 *              Human Interface Data Exchange (Atomic Capability Standard)
 *
 *      Basic Application Layer
 *          [Application Instance Standard] Desktop Cooperate, Mobile Projection, Home Cinima, TWS Earbuds
 *          [Atomic Capability Standard   ] VCTM, ACTM, Audio Encode, Play Control, Coordinate Set, HID
 *      Network and Transport Layer
 *          [Nearlink Non-IP Transport Layer] [TCP/UDP]
 *                                            [IP]
 *          [Nearlink Non-IP Network Layer]
 *      Basic Service Layer
 *          [Control Plane][User Plane]
 *          CP - Device Discovery and Service Management (DDSM),
 *               Common Management (Connection and Measure Management) (DTCM),
 *               QoS Management (QOSM),
 *               Security Management (SECM),
 *               Multi-Domain Coordination and Management (MDCM),
 *               5G Interworking Management (5GIM),
 *          UP - Channel Control Data,
 *               Broadcast Data,
 *               Service Management Data,
 *               Realtime Data,
 *               Reliable Data,
 *          [Data Transport and Adapter]
 *      Radio Access Layer
 *          [Data Link Layer]
 *          [Pysical Layer]
*/

#define NEAR_HID_MAX_PEER_REPORT_TYPE_NUM 5
#define NEAR_HID_MAX_PEER_SERVICE_COUNT 3

typedef struct {
    uint16_t service_handle;
    uint16_t service_end_handle;
    uint16_t descriptor_format_handle;
    uint16_t working_state_handle;
    uint16_t descriptor_data_len;
    uint8_t *descriptor_data;
    uint8_t descriptor_format_type;
    uint8_t input_report_count;
    uint8_t output_report_count;
    uint8_t feature_report_count;
    near_hid_working_state_t working_state;
    near_hid_report_info_t input_report[NEAR_HID_MAX_PEER_REPORT_TYPE_NUM];
    near_hid_report_info_t output_report[NEAR_HID_MAX_PEER_REPORT_TYPE_NUM];
    near_hid_report_info_t feature_report[NEAR_HID_MAX_PEER_REPORT_TYPE_NUM];
} near_hid_peer_service_t;

typedef struct {
    near_prf_t head;
    uint8_t peer_service_count;
    near_hid_peer_service_t service[NEAR_HID_MAX_PEER_SERVICE_COUNT];
} near_hid_prf_conn_t;

typedef struct {
    uint8_t near_hid_prf_id;
    near_hid_prf_conn_t *conn_device; // hid host only support connect one hid device
} near_hid_host_global_t;

static near_hid_host_global_t g_near_hid_host_global;

near_hid_host_global_t *near_hid_host_global(void)
{
    return &g_near_hid_host_global;
}

near_hid_peer_service_t *near_hid_find_peer_service(near_hid_prf_conn_t *conn, uint16_t service_handle)
{
    near_hid_peer_service_t *service = NULL;
    int i = 0;

    for (; i < conn->peer_service_count; i += 1)
    {
        service = conn->service + i;
        if (service->service_handle && service->service_handle == service_handle)
        {
            return service;
        }
    }

    CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, conn->peer_service_count, service_handle);
    return NULL;
}

near_hid_peer_service_t *near_hid_find_peer_service_by_property_handle(near_hid_prf_conn_t *conn, uint16_t property_handle)
{
    near_hid_peer_service_t *service = NULL;
    int i = 0;

    for (; i < conn->peer_service_count; i += 1)
    {
        service = conn->service + i;
        if (service->service_handle && property_handle >= service->service_handle && property_handle <= service->service_end_handle)
        {
            return service;
        }
    }

    CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, conn->peer_service_count, property_handle);
    return NULL;
}

near_hid_report_info_t *near_impl_hid_find_report_info(near_hid_peer_service_t *service, uint8_t report_type, uint16_t report_handle, bool read_by_report_id)
{
    near_hid_report_info_t *report_info_list = NULL;
    near_hid_report_info_t *curr_report = NULL;
    int report_count = 0;
    int i = 0;

    if (report_type == NEAR_HID_INPUT_REPORT_TYPE)
    {
        report_count = service->input_report_count;
        report_info_list = service->input_report;
    }
    else if (report_type == NEAR_HID_OUTPUT_REPORT_TYPE)
    {
        report_count = service->output_report_count;
        report_info_list = service->output_report;
    }
    else if (report_type == NEAR_HID_FEATURE_REPORT_TYPE)
    {
        report_count = service->feature_report_count;
        report_info_list = service->feature_report;
    }
    else
    {
        CO_LOG_ERR_2(BT_STS_INVALID_TYPE, report_type, report_handle);
        return NULL;
    }

    for (; i < report_count; i += 1)
    {
        curr_report = report_info_list + i;
        if (curr_report->report_type == report_type)
        {
            if (read_by_report_id)
            {
                if (curr_report->report_id == report_handle)
                {
                    return curr_report;
                }
            }
            else
            {
                if (curr_report->handle && curr_report->handle == report_handle)
                {
                    return curr_report;
                }
            }
        }
    }

    return NULL;
}

near_hid_report_info_t *near_hid_find_report_info(near_hid_peer_service_t *service, uint8_t report_type, uint16_t report_handle)
{
    return near_impl_hid_find_report_info(service, report_type, report_handle, false);
}

near_hid_report_info_t *near_hid_find_report_info_by_id(near_hid_peer_service_t *service, uint8_t report_type, uint8_t report_id)
{
    return near_impl_hid_find_report_info(service, report_type, report_id, true);
}

void near_hid_host_recv_peer_service(near_hid_prf_conn_t *conn, const near_hid_peer_service_t *service)
{
    near_hid_host_global_t *g = near_hid_host_global();
    const near_hid_report_info_t *input_report = NULL;
    int i = 0;

    if (service->descriptor_data_len == 0 || service->descriptor_data == NULL)
    {
        if (service->descriptor_format_type == NEAR_HID_DEVICE_TYPE_CUSTOMIZED)
        {
            CO_LOG_ERR_3(BT_STS_INVALID_DESCRIPTOR, conn->head.connhdl, service->service_handle, service->descriptor_data_len);
            return;
        }
    }

    if (conn != g->conn_device)
    {
        return; // only receive curr device report
    }

    CO_LOG_INFO_4(BT_STS_RECV_SERVICE, conn->head.connhdl, (service->service_handle<<16)|service->service_end_handle,
        (service->descriptor_format_type<<16)|service->input_report_count, (service->output_report_count<<16)|service->feature_report_count);

    for (; i < service->input_report_count; i += 1) // register input report notify
    {
        input_report = service->input_report + i;
        near_ssapc_write_client_config(&conn->head, input_report->handle, true, false);
    }
}

void near_hid_host_recv_input_report(near_hid_prf_conn_t *conn, const near_hid_peer_service_t *service, const near_hid_report_info_t *report_info, const uint8_t *value, uint16_t len)
{
    near_hid_host_global_t *g = near_hid_host_global();

    if (service->descriptor_data_len == 0 || service->descriptor_data == NULL)
    {
        if (service->descriptor_format_type == NEAR_HID_DEVICE_TYPE_CUSTOMIZED)
        {
            CO_LOG_ERR_4(BT_STS_INVALID_DESCRIPTOR, conn->head.connhdl, service->service_handle, report_info->handle, service->descriptor_data_len);
            return;
        }
    }

    if (conn != g->conn_device)
    {
        return; // only receive curr device report
    }

    CO_LOG_INFO_4(BT_STS_RECV_REPORT, conn->head.connhdl, service->service_handle, report_info->handle, len);
}

void near_hid_host_recv_read_rsp(near_hid_prf_conn_t *conn, const near_hid_peer_service_t *service, const near_hid_report_info_t *report_info, uint16_t property_handle, const uint8_t *value, uint16_t len)
{
    near_hid_host_read_opcode_t read_op = NEAR_HID_HOST_READ_WORKING_STATE;
    uint8_t report_id = report_info ? report_info->report_id : 0xFF;

    if (report_info)
    {
        if (report_info->report_type == NEAR_HID_INPUT_REPORT_TYPE)
        {
            read_op = NEAR_HID_HOST_READ_INPUT_REPORT;
        }
        else
        {
            read_op = NEAR_HID_HOST_READ_FEATURE_REPORT;
        }
    }

    CO_LOG_INFO_4(BT_STS_RECV_RSP, conn->head.connhdl, service->service_handle, report_id, len);

    switch (read_op)
    {
        case NEAR_HID_HOST_READ_WORKING_STATE:
        {
            break;
        }
        case NEAR_HID_HOST_READ_INPUT_REPORT:
        {
            break;
        }
        case NEAR_HID_HOST_READ_FEATURE_REPORT:
        {
            break;
        }
        default:
        {
            break;
        }
    }
}

void near_hid_host_recv_write_rsp(near_hid_prf_conn_t *conn, const near_hid_peer_service_t *service, const near_hid_report_info_t *report_info, uint16_t property_handle)
{
    near_hid_host_write_opcode_t write_op = NEAR_HID_HOST_WRITE_WORKING_STATE;
    uint8_t report_id = report_info ? report_info->report_id : 0xFF;

    if (report_info)
    {
        if (report_info->report_type == NEAR_HID_OUTPUT_REPORT_TYPE)
        {
            write_op = NEAR_HID_HOST_WRITE_OUTPUT_REPORT;
        }
        else
        {
            write_op = NEAR_HID_HOST_WRITE_FEATURE_REPORT;
        }
    }

    CO_LOG_INFO_3(BT_STS_WRITE_RSP, conn->head.connhdl, service->service_handle, report_id);

    switch (write_op)
    {
        case NEAR_HID_HOST_WRITE_WORKING_STATE:
        {
            break;
        }
        case NEAR_HID_HOST_WRITE_OUTPUT_REPORT:
        {
            break;
        }
        case NEAR_HID_HOST_WRITE_FEATURE_REPORT:
        {
            break;
        }
        default:
        {
            break;
        }
    }
}

bt_status_t near_hid_host_read_request(near_hid_host_read_opcode_t read_op, uint16_t service_handle, uint8_t report_id)
{
    near_hid_host_global_t *g = near_hid_host_global();
    near_hid_prf_conn_t *conn = g->conn_device;
    near_hid_peer_service_t *service = NULL;
    near_hid_report_info_t *report_info = NULL;

    if (conn == NULL)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_CONNECTION, read_op);
        return BT_STS_INVALID_CONNECTION;
    }

    service = near_hid_find_peer_service(conn, service_handle);
    if (service == NULL)
    {
        CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, read_op, service_handle);
        return BT_STS_SERVICE_NOT_FOUND;
    }

    CO_LOG_INFO_4(BT_STS_READ_REQ, conn->head.connhdl, read_op, service_handle, report_id);

    if (read_op == NEAR_HID_HOST_READ_WORKING_STATE)
    {
        near_ssapc_read_value(&conn->head, service->working_state_handle, NEAR_PROPERTY_DATA_VALUE);
    }
    else if (read_op == NEAR_HID_HOST_READ_INPUT_REPORT || read_op == NEAR_HID_HOST_READ_FEATURE_REPORT)
    {
        uint8_t report_type = (read_op == NEAR_HID_HOST_READ_INPUT_REPORT) ? NEAR_HID_INPUT_REPORT_TYPE : NEAR_HID_FEATURE_REPORT_TYPE;
        report_info = near_hid_find_report_info_by_id(service, report_type, report_id);
        if (report_info == NULL)
        {
            CO_LOG_ERR_3(BT_STS_REPORT_NOT_FOUND, read_op, service_handle, report_id);
            return BT_STS_REPORT_NOT_FOUND;
        }
        near_ssapc_read_value(&conn->head, report_info->handle, NEAR_PROPERTY_DATA_VALUE);
    }
    else
    {
        CO_LOG_ERR_1(BT_STS_INVALID_PARAMS, read_op);
        return BT_STS_INVALID_PARAMS;
    }

    return BT_STS_SUCCESS;
}

bt_status_t near_hid_host_write_request(near_hid_host_write_opcode_t write_op, uint16_t service_handle, uint8_t report_id, const uint8_t *data, uint16_t data_len)
{
    near_hid_host_global_t *g = near_hid_host_global();
    near_hid_prf_conn_t *conn = g->conn_device;
    near_hid_peer_service_t *service = NULL;
    near_hid_report_info_t *report_info = NULL;

    if (conn == NULL)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_CONNECTION, write_op);
        return BT_STS_INVALID_CONNECTION;
    }

    if (data == NULL || data_len == 0)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_PARAMS, data_len);
        return BT_STS_INVALID_PARAMS;
    }

    service = near_hid_find_peer_service(conn, service_handle);
    if (service == NULL)
    {
        CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, write_op, service_handle);
        return BT_STS_SERVICE_NOT_FOUND;
    }

    CO_LOG_INFO_4(BT_STS_WRITE_REQ, conn->head.connhdl, write_op, service_handle, (report_id<<16)|data_len);

    if (write_op == NEAR_HID_HOST_WRITE_WORKING_STATE)
    {
        if (data_len != sizeof(near_hid_working_state_t))
        {
            CO_LOG_ERR_2(BT_STS_INVALID_LENGTH, write_op, data_len);
            return BT_STS_INVALID_LENGTH;
        }
        near_ssapc_write_value(&conn->head, service->working_state_handle, NEAR_PROPERTY_DATA_VALUE, data, data_len, false);
    }
    else if (write_op == NEAR_HID_HOST_WRITE_OUTPUT_REPORT || write_op == NEAR_HID_HOST_WRITE_FEATURE_REPORT)
    {
        uint8_t report_type = (write_op == NEAR_HID_HOST_WRITE_OUTPUT_REPORT) ? NEAR_HID_OUTPUT_REPORT_TYPE : NEAR_HID_FEATURE_REPORT_TYPE;
        report_info = near_hid_find_report_info_by_id(service, report_type, report_id);
        if (report_info == NULL)
        {
            CO_LOG_ERR_3(BT_STS_REPORT_NOT_FOUND, write_op, service_handle, report_id);
            return BT_STS_REPORT_NOT_FOUND;
        }
        near_ssapc_write_value(&conn->head, report_info->handle, NEAR_PROPERTY_DATA_VALUE, data, data_len, false);
    }
    else
    {
        CO_LOG_ERR_1(BT_STS_INVALID_PARAMS, write_op);
        return BT_STS_INVALID_PARAMS;
    }

    return BT_STS_SUCCESS;
}

void near_hid_init_prf_conn(near_hid_prf_conn_t *conn)
{
    conn->peer_service_count = 0;
    memset(conn->service, 0, sizeof(conn->service));
}

void near_hid_clean_prf_conn(near_hid_prf_conn_t *conn)
{
    near_hid_host_global_t *g = near_hid_host_global();
    near_hid_peer_service_t *service = NULL;
    int i = 0;

    for (; i < NEAR_HID_MAX_PEER_SERVICE_COUNT; i += 1)
    {
        service = conn->service + i;
        if (service->descriptor_data)
        {
            bes_bt_buf_free((unsigned char *)service->descriptor_data);
            service->descriptor_data = NULL;
        }
    }

    conn->peer_service_count = 0;
    memset(conn->service, 0, sizeof(conn->service));

    if (conn == g->conn_device)
    {
        g->conn_device = NULL;
    }
}

bt_status_t near_hid_host_start_discover(uint16_t connhdl)
{
    near_hid_host_global_t *g = near_hid_host_global();
    near_hid_prf_conn_t *conn = NULL;

    conn = (near_hid_prf_conn_t *)near_ssapc_get_profile(g->near_hid_prf_id, connhdl);
    if (conn == NULL)
    {
        CO_LOG_ERR_2(BT_STS_INVALID_CONNECTION, g->near_hid_prf_id, connhdl);
        return BT_STS_INVALID_CONNECTION;
    }

    CO_LOG_INFO_2(BT_STS_START_DISCOVER, g->near_hid_prf_id, connhdl);

    near_hid_clean_prf_conn(conn);

    near_ssapc_discover_service(&conn->head, NEAR_SERVICE_UUID_HIDS, NULL);
    return BT_STS_SUCCESS;
}

int near_hid_client_callback(near_prf_t *prf, near_profile_event_t event, near_profile_callback_param_t param)
{
    near_attr_uuid_t property_uuid_list[] = {
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_HID_DESCRIPTOR_FORMAT)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_HID_WORKING_STATE)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_HID_INPUT_REPORT)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_HID_OUTPUT_REPORT)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_HID_FEATURE_REPORT)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_HID_REPORT_INFO)}, false},
    };
    near_hid_host_global_t *g = near_hid_host_global();
    near_hid_prf_conn_t *conn = (near_hid_prf_conn_t *)prf;
    near_hid_peer_service_t *hid_peer_service = NULL;
    near_hid_report_info_t *report_info = NULL;
    int i = 0;

    switch (event)
    {
        case NEAR_PROF_EVENT_CONN_OPENED:
        case NEAR_PROF_EVENT_SERVICE_CHANGED:
        {
            near_profile_conn_param_t *p = (near_profile_conn_param_t *)param.conn_opened;
            if (!p->conn->conn_flag.grant_node)
            {
                break;
            }
            CO_LOG_INFO_4(BT_STS_CONN_STATUS, event, (prf->connhdl<<16)|(g->conn_device ? g->conn_device->head.connhdl : 0xFFFF), conn, g->conn_device);
            if (g->conn_device)
            {
                break; // a hid device already connected
            }
            near_hid_init_prf_conn(conn);
            near_hid_host_start_discover(prf->connhdl);
            break;
        }
        case NEAR_PROF_EVENT_CONN_CLOSED:
        {
            CO_LOG_INFO_4(BT_STS_CONN_STATUS, event, (prf->connhdl<<16)|(g->conn_device ? g->conn_device->head.connhdl : 0xFFFF), conn, g->conn_device);
            near_hid_clean_prf_conn(conn);
            break;
        }
        case NEAR_PROF_EVENT_RECV_SERVICE:
        {
            near_profile_recv_service_t *p = (near_profile_recv_service_t *)param.recv_service;
            near_profile_service_t *service = NULL;
            if (p->error_code || p->service_count == 0)
            {
                CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, p->error_code, p->service_count);
                break;
            }
            if (g->conn_device == NULL)
            {
                g->conn_device = conn; // consider hid device connected when hid service is found
            }
            conn->peer_service_count = p->service_count;
            if (conn->peer_service_count > NEAR_HID_MAX_PEER_SERVICE_COUNT)
            {
                CO_LOG_ERR_2(BT_STS_REACH_MAX_NUMBER, NEAR_HID_MAX_PEER_SERVICE_COUNT, conn->peer_service_count);
                conn->peer_service_count = NEAR_HID_MAX_PEER_SERVICE_COUNT;
            }
            for (i = 0; i < conn->peer_service_count; i += 1)
            {
                service = p->service + i;
                conn->service[i].service_handle = service->start_handle;
                conn->service[i].service_end_handle = service->end_handle;
                CO_LOG_INFO_4(BT_STS_NEAR_SERVICE, i, conn->peer_service_count, service->start_handle, service->end_handle);
                near_ssapc_discover_property(prf, service->start_handle, NEAR_SERVICE_PROPERTY, property_uuid_list, ARRAY_SIZE(property_uuid_list));
            }
            break;
        }
        case NEAR_PROF_EVENT_RECV_PROPERTY:
        {
            near_profile_recv_property_t *p = (near_profile_recv_property_t *)param.recv_property;
            near_profile_property_t *curr_property = NULL;
            uint16_t property_count = p->property_count;
            hid_peer_service = near_hid_find_peer_service(conn, p->service_handle);
            if (hid_peer_service == NULL)
            {
                CO_LOG_ERR_3(BT_STS_SERVICE_NOT_FOUND, (p->discover_idx<<16)|p->discover_cmpl, event, p->service_handle);
                break;
            }
            if (p->error_code || property_count == 0)
            {
                CO_LOG_ERR_4(BT_STS_PROPERTY_NOT_FOUND, (p->discover_idx<<16)|p->discover_cmpl, p->error_code, property_count, p->property_uuid);
                if (p->discover_cmpl)
                {
                    goto label_discover_property_cmpl;
                }
                break;
            }
            CO_LOG_INFO_4(BT_STS_NEAR_PROPERTY, (p->discover_idx<<16)|p->discover_cmpl, p->property_uuid, property_count, p->property->handle);
            if (p->property_uuid == NEAR_PROPERTY_UUID_HID_DESCRIPTOR_FORMAT)
            {
                curr_property = p->property;
                hid_peer_service->descriptor_format_handle = curr_property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_HID_WORKING_STATE)
            {
                curr_property = p->property;
                hid_peer_service->working_state_handle = curr_property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_HID_INPUT_REPORT)
            {
                if (property_count > NEAR_HID_MAX_PEER_REPORT_TYPE_NUM)
                {
                    CO_LOG_ERR_3(BT_STS_REACH_MAX_NUMBER, p->property_uuid, NEAR_HID_MAX_PEER_REPORT_TYPE_NUM, property_count);
                    property_count = NEAR_HID_MAX_PEER_REPORT_TYPE_NUM;
                }
                memset(hid_peer_service->input_report, 0, sizeof(hid_peer_service->input_report));
                for (i = 0; i < property_count; i += 1)
                {
                    curr_property = p->property + i;
                    hid_peer_service->input_report[i].report_type = NEAR_HID_INPUT_REPORT_TYPE;
                    hid_peer_service->input_report[i].handle = curr_property->handle;
                    CO_LOG_INFO_3(BT_STS_NEAR_HID_REPORT, hid_peer_service->service_handle, NEAR_HID_INPUT_REPORT_TYPE, curr_property->handle);
                }
                hid_peer_service->input_report_count = property_count;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_HID_OUTPUT_REPORT)
            {
                if (property_count > NEAR_HID_MAX_PEER_REPORT_TYPE_NUM)
                {
                    CO_LOG_ERR_3(BT_STS_REACH_MAX_NUMBER, p->property_uuid, NEAR_HID_MAX_PEER_REPORT_TYPE_NUM, property_count);
                    property_count = NEAR_HID_MAX_PEER_REPORT_TYPE_NUM;
                }
                memset(hid_peer_service->output_report, 0, sizeof(hid_peer_service->output_report));
                for (i = 0; i < property_count; i += 1)
                {
                    curr_property = p->property + i;
                    hid_peer_service->output_report[i].report_type = NEAR_HID_OUTPUT_REPORT_TYPE;
                    hid_peer_service->output_report[i].handle = curr_property->handle;
                    CO_LOG_INFO_3(BT_STS_NEAR_HID_REPORT, hid_peer_service->service_handle, NEAR_HID_OUTPUT_REPORT_TYPE, curr_property->handle);
                }
                hid_peer_service->output_report_count = property_count;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_HID_FEATURE_REPORT)
            {
                if (property_count > NEAR_HID_MAX_PEER_REPORT_TYPE_NUM)
                {
                    CO_LOG_ERR_3(BT_STS_REACH_MAX_NUMBER, p->property_uuid, NEAR_HID_MAX_PEER_REPORT_TYPE_NUM, property_count);
                    property_count = NEAR_HID_MAX_PEER_REPORT_TYPE_NUM;
                }
                memset(hid_peer_service->feature_report, 0, sizeof(hid_peer_service->feature_report));
                for (i = 0; i < property_count; i += 1)
                {
                    curr_property = p->property + i;
                    hid_peer_service->feature_report[i].report_type = NEAR_HID_FEATURE_REPORT_TYPE;
                    hid_peer_service->feature_report[i].handle = curr_property->handle;
                    CO_LOG_INFO_3(BT_STS_NEAR_HID_REPORT, hid_peer_service->service_handle, NEAR_HID_FEATURE_REPORT_TYPE, curr_property->handle);
                }
                hid_peer_service->feature_report_count = property_count;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_HID_REPORT_INFO)
            {
                for (i = 0; i < property_count; i += 1)
                {
                    curr_property = p->property + i;
                    near_ssapc_read_value(prf, curr_property->handle, NEAR_PROPERTY_DATA_VALUE);
                }
            }
label_discover_property_cmpl:
            if (p->discover_cmpl && hid_peer_service->descriptor_format_handle)
            {
                near_ssapc_read_value(prf, hid_peer_service->descriptor_format_handle, NEAR_PROPERTY_DATA_VALUE); // read descriptor as discover service complete
            }
            break;
        }
        case NEAR_PROF_EVENT_RECV_NOTIFY: // profile shall check notify belong self or not
        {
            near_profile_recv_notify_t *p = (near_profile_recv_notify_t *)param.recv_notify;
            if (p->service_uuid != NEAR_SERVICE_UUID_HIDS)
            {
                break;
            }
            hid_peer_service = near_hid_find_peer_service(conn, p->service_handle);
            if (hid_peer_service == NULL)
            {
                CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, event, p->service_handle);
                break;
            }
            if (p->property_uuid == NEAR_PROPERTY_UUID_HID_INPUT_REPORT)
            {
                report_info = near_hid_find_report_info(hid_peer_service, NEAR_HID_INPUT_REPORT_TYPE, p->property_handle);
                if (report_info == NULL)
                {
                    CO_LOG_ERR_2(BT_STS_REPORT_NOT_FOUND, hid_peer_service->service_handle, p->property_handle);
                    break;
                }
                near_hid_host_recv_input_report(conn, hid_peer_service, report_info, p->value, p->value_len);
            }
            break;
        }
        case NEAR_PROF_EVENT_RECV_READ_RSP:
        {
            near_profile_recv_read_rsp_t *p = (near_profile_recv_read_rsp_t *)param.recv_read_rsp;
            if (p->error_code || p->value_len == 0)
            {
                CO_LOG_ERR_3(BT_STS_READ_REQ_FAILED, p->handle, p->error_code, p->value_len);
                break;
            }
            hid_peer_service = near_hid_find_peer_service_by_property_handle(conn, p->handle);
            if (hid_peer_service == NULL)
            {
                CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, event, p->handle);
                break;
            }
            if (p->handle == hid_peer_service->descriptor_format_handle)
            {
                hid_peer_service->descriptor_format_type = p->value[0];
                hid_peer_service->descriptor_data_len = 0;
                if (hid_peer_service->descriptor_data)
                {
                    bes_bt_buf_free((unsigned char *)hid_peer_service->descriptor_data);
                    hid_peer_service->descriptor_data = NULL;
                }
                CO_LOG_INFO_4(BT_STS_HID_DESCRIPTOR, hid_peer_service->service_handle, p->handle, hid_peer_service->descriptor_format_type, p->value_len);
                if (hid_peer_service->descriptor_format_type == NEAR_HID_DEVICE_TYPE_CUSTOMIZED)
                {
                    hid_peer_service->descriptor_data_len = p->value_len - 1;
                    if (hid_peer_service->descriptor_data_len)
                    {
                        hid_peer_service->descriptor_data = (uint8_t *)bes_bt_buf_malloc(hid_peer_service->descriptor_data_len);
                        if (hid_peer_service->descriptor_data)
                        {
                            memcpy(hid_peer_service->descriptor_data, p->value + 1, hid_peer_service->descriptor_data_len);
                        }
                        else
                        {
                            hid_peer_service->descriptor_data_len = 0;
                        }
                    }
                }
                near_hid_host_recv_peer_service(conn, hid_peer_service); // read descriptor as discover service complete
            }
            else if (p->handle == hid_peer_service->working_state_handle)
            {
                hid_peer_service->working_state.state = p->value[0];
                CO_LOG_INFO_3(BT_STS_WORKING_STATE, hid_peer_service->service_handle, p->handle, hid_peer_service->working_state.state);
                near_hid_host_recv_read_rsp(conn, hid_peer_service, NULL, hid_peer_service->working_state_handle, p->value, p->value_len);
            }
            else if (p->item_uuid == NEAR_PROPERTY_UUID_HID_REPORT_INFO)
            {
                near_hid_report_info_t *recv_report_info = NULL;
                uint8_t report_id = 0;
                uint8_t report_type = 0;
                uint16_t report_handle = 0;
                uint16_t src_port = 0;
                uint16_t dst_port = 0;
                if (p->value_len != sizeof(near_hid_report_info_t))
                {
                    CO_LOG_ERR_2(BT_STS_INVALID_LENGTH, sizeof(near_hid_report_info_t), p->value_len);
                    break;
                }
                recv_report_info = (near_hid_report_info_t *)p->value;
                report_id = recv_report_info->report_id;
                report_type = recv_report_info->report_type;
                report_handle = co_uint16_le_to_host(recv_report_info->handle);
                src_port = co_uint16_le_to_host(recv_report_info->src_port);
                dst_port = co_uint16_le_to_host(recv_report_info->dst_port);
                report_info = near_hid_find_report_info(hid_peer_service, report_type, report_handle);
                if (report_info == NULL)
                {
                    CO_LOG_ERR_4(BT_STS_REPORT_NOT_FOUND, hid_peer_service->service_handle, p->item_uuid, report_type, report_handle);
                    break;
                }
                CO_LOG_INFO_3(BT_STS_REPORT_INFO, (hid_peer_service->service_handle<<16)|report_handle, (report_type<<16)|report_id, (src_port<<16)|dst_port);
                report_info->report_id = report_id;
                report_info->src_port = src_port;
                report_info->dst_port = dst_port;
            }
            else if (p->item_uuid == NEAR_PROPERTY_UUID_HID_INPUT_REPORT)
            {
                report_info = near_hid_find_report_info(hid_peer_service, NEAR_HID_INPUT_REPORT_TYPE, p->handle);
                if (report_info == NULL)
                {
                    CO_LOG_ERR_4(BT_STS_REPORT_NOT_FOUND, hid_peer_service->service_handle, p->item_uuid, NEAR_HID_INPUT_REPORT_TYPE, p->handle);
                    break;
                }
                near_hid_host_recv_read_rsp(conn, hid_peer_service, report_info, p->handle, p->value, p->value_len);
            }
            else if (p->item_uuid == NEAR_PROPERTY_UUID_HID_OUTPUT_REPORT)
            {
                // cannot read
            }
            else if (p->item_uuid == NEAR_PROPERTY_UUID_HID_FEATURE_REPORT)
            {
                report_info = near_hid_find_report_info(hid_peer_service, NEAR_HID_FEATURE_REPORT_TYPE, p->handle);
                if (report_info == NULL)
                {
                    CO_LOG_ERR_4(BT_STS_REPORT_NOT_FOUND, hid_peer_service->service_handle, p->item_uuid, NEAR_HID_FEATURE_REPORT_TYPE, p->handle);
                    break;
                }
                near_hid_host_recv_read_rsp(conn, hid_peer_service, report_info, p->handle, p->value, p->value_len);
            }
            else
            {
                CO_LOG_ERR_3(BT_STS_INVALID_UUID, hid_peer_service->service_handle, p->handle, p->item_uuid);
            }
            break;
        }
        case NEAR_PROF_EVENT_RECV_WRITE_RSP:
        {
            near_profile_recv_write_rsp_t *p = (near_profile_recv_write_rsp_t *)param.recv_write_rsp;
            near_profile_write_rsp_t *write_rsp = p->write_rsp;
            uint16_t property_handle = 0;
            uint16_t property_uuid = 0;
            if (p->write_count == 0 || write_rsp->error_code)
            {
                CO_LOG_ERR_3(BT_STS_WRITE_REQ_FAILED, p->write_count, (write_rsp ? write_rsp->error_code : 0xFF), (write_rsp ? write_rsp->property_handle : 0xFFFF));
                break;
            }
            hid_peer_service = near_hid_find_peer_service_by_property_handle(conn, write_rsp->property_handle);
            if (hid_peer_service == NULL)
            {
                CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, event, write_rsp->property_handle);
                break;
            }
            property_handle = write_rsp->property_handle;
            property_uuid = write_rsp->property_uuid;
            if (property_handle == hid_peer_service->descriptor_format_handle)
            {
                // cannot write
            }
            else if (property_handle == hid_peer_service->working_state_handle)
            {
                near_hid_host_recv_write_rsp(conn, hid_peer_service, NULL, hid_peer_service->working_state_handle);
            }
            else if (property_uuid == NEAR_PROPERTY_UUID_HID_REPORT_INFO)
            {
                // can write report info dst port
            }
            else if (property_uuid == NEAR_PROPERTY_UUID_HID_INPUT_REPORT)
            {
                // cannot write
            }
            else if (property_uuid == NEAR_PROPERTY_UUID_HID_OUTPUT_REPORT)
            {
                report_info = near_hid_find_report_info(hid_peer_service, NEAR_HID_OUTPUT_REPORT_TYPE, property_handle);
                if (report_info == NULL)
                {
                    CO_LOG_ERR_4(BT_STS_REPORT_NOT_FOUND, hid_peer_service->service_handle, property_uuid, NEAR_HID_OUTPUT_REPORT_TYPE, property_handle);
                    break;
                }
                near_hid_host_recv_write_rsp(conn, hid_peer_service, report_info, property_handle);
            }
            else if (property_uuid == NEAR_PROPERTY_UUID_HID_FEATURE_REPORT)
            {
                report_info = near_hid_find_report_info(hid_peer_service, NEAR_HID_FEATURE_REPORT_TYPE, property_handle);
                if (report_info == NULL)
                {
                    CO_LOG_ERR_4(BT_STS_REPORT_NOT_FOUND, hid_peer_service->service_handle, property_uuid, NEAR_HID_FEATURE_REPORT_TYPE, property_handle);
                    break;
                }
                near_hid_host_recv_write_rsp(conn, hid_peer_service, report_info, property_handle);
            }
            else
            {
                CO_LOG_ERR_4(BT_STS_INVALID_UUID, event, hid_peer_service->service_handle, property_handle, property_uuid);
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

void near_hid_host_init(void)
{
    near_hid_host_global_t *g = near_hid_host_global();
    near_prf_cfg_t prf_cfg = {0};
    prf_cfg.prf_size = sizeof(near_hid_prf_conn_t);
    g->near_hid_prf_id = near_ssapc_register_profile(near_hid_client_callback, &prf_cfg);
}

#endif /* NEAR_HID_HOST_SUPPORT */