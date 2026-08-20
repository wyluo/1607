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
#define MODULE NBTT
#include "bthost_logger.h"

#if defined(NEARLINK_HOST_SUPPORT) && defined(NEAR_BATT_SUPPORT)
#include "near_app.h"
#include "nvrecord_env.h"

#define NEAR_BATT_MAX_LOCAL_SERVICES (2)

NEAR_DECL_PRI_SERVICE(g_near_battery_info_service, // primary service, can be referenced by other service
    NEAR_SERVICE_UUID_BATT);

NEAR_DECL_PROPERTY(g_near_battery_remaining_percentage, // (M) 1-byte 0~100, support RD BC NTF IND
    NEAR_PROPERTY_UUID_BATTERY_REMAINING_PERCENTAGE,
    NEAR_OP_RD|NEAR_OP_NTF);

NEAR_DECL_PROPERTY(g_near_battery_remaining_capacity, // (O) 2-byte mAh, support RD BC NTF IND
    NEAR_PROPERTY_UUID_BATTERY_REMAINING_CAPACITY,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_battery_total_capacity, // (O) 2-byte mAh, support RD BC NTF IND
    NEAR_PROPERTY_UUID_BATTERY_TOTAL_CAPACITY,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_battery_rated_total_capacity, // (O) 2-byte mAh, support RD BC NTF IND
    NEAR_PROPERTY_UUID_BATTERY_RATED_TOTAL_CAPACITY,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_battery_remaining_working_time, // (O) 4-byte sec, support RD BC NTF IND
    NEAR_PROPERTY_UUID_BATTERY_REMAINING_WORKING_TIME,
    NEAR_OP_RD);

#define NEAR_BATT_SERVICE_DATA_MAX_LEN (sizeof(near_batt_instance_t) + NEAR_BATT_MAX_LOCAL_DESCRIPTION_SIZE)
#define NEAR_BATT_SERVICE_DATA_HEADER_LEN (sizeof(uint16_t) + sizeof(near_batt_info_item_t) * NEAR_BATT_SERVICE_MAX_PROPERTIES)
#define NEAR_BATT_SERVICE_DATA_TOTAL_MAX_LEN (NEAR_BATT_SERVICE_DATA_HEADER_LEN + NEAR_BATT_SERVICE_DATA_MAX_LEN)

#define NEAR_BATT_SERVICE_MAX_PROPERTIES (1)
#define NEAR_BATTERY_REMAINING_PERCENTAGE_PROPERTY_INDEX (1)

const near_attribute_t NEAR_BATT_SERVICE[] = {
    /* Service */
    near_attribute(g_near_battery_info_service),
    /* Property */
    near_attribute(g_near_battery_remaining_percentage),
        near_ssap_property_description(),
};

static near_batt_instance_t g_near_batt_inst[NEAR_BATT_MAX_LOCAL_SERVICES];

static near_batt_instance_t *near_batt_get_local_instance(uint8_t service_instance)
{
    if (service_instance < NEAR_BATT_MAX_LOCAL_SERVICES)
    {
        return g_near_batt_inst + service_instance;
    }
    else
    {
        return NULL;
    }
}

static int near_batt_server_callback(near_svc_t *svc, near_server_event_t event, near_server_callback_param_t param)
{
    near_batt_instance_t *inst = NULL;

    inst = near_batt_get_local_instance(svc->service_inst_id);
    if (inst == NULL)
    {
        return 0;
    }

    switch (event)
    {
        case NEAR_SERV_EVENT_RECV_READ_REQ:
        {
            near_server_recv_read_req_t *read_req = param.read_req;
            const near_local_property_t *property = read_req->property;
            if (read_req->data_type != NEAR_PROPERTY_DATA_VALUE)
            {
                break;
            }
            if (property->property_uuid == NEAR_PROPERTY_UUID_BATTERY_REMAINING_PERCENTAGE)
            {
                near_ssaps_write_response_data(read_req->ctx, (uint8_t *)&inst->battery_level, sizeof(uint8_t));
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

bt_status_t near_report_battery_level(uint8_t service_instance, uint8_t battery_level)
{
    near_notify_by_attribute_t notify = {0};
    near_batt_instance_t *inst = NULL;

    inst = near_batt_get_local_instance(service_instance);
    if (inst == NULL)
    {
        return NEAR_STS_INVALID_INSTANCE;
    }

    if (battery_level > 100)
    {
        battery_level = 100; // 0 ~ 100
    }

    inst->battery_level = battery_level;

    notify.service = NEAR_BATT_SERVICE;
    notify.service_inst_id = service_instance;
    notify.property_index = NEAR_BATTERY_REMAINING_PERCENTAGE_PROPERTY_INDEX;
    notify.value = &battery_level;
    notify.value_len = sizeof(uint8_t);

    return near_ssaps_send_notification(NEAR_ALL_CONNS, false, &notify);
}

const near_batt_service_data_t *near_batt_get_service_data(uint8_t service_instance, uint16_t *service_data_len)
{
    static uint8_t service_data[NEAR_BATT_SERVICE_DATA_TOTAL_MAX_LEN] = {CO_SPLIT_UINT16_LE(NEAR_SERVICE_UUID_BATT)};
    near_batt_info_item_t *item = (near_batt_info_item_t *)(service_data + sizeof(uint16_t));
    near_batt_instance_t *inst = near_batt_get_local_instance(service_instance);
    uint16_t curr_service_data_len = 0;

    if (inst == NULL)
    {
        CO_LOG_ERR_1(NEAR_STS_INVALID_INSTANCE, service_instance);
        return NULL;
    }

    item->battery_info_type = NEAR_BATTERY_REMAINING_PERCENTAGE;
    item->battery_info_len = sizeof(uint8_t);
    memcpy(item+1, &inst->battery_level, item->battery_info_len);
    item = (near_batt_info_item_t *)(((uint8_t *)(item + 1)) + item->battery_info_len);

    if (inst->description_len)
    {
        item->battery_info_type = NEAR_BATTERY_SERVICE_DESCRIPTION;
        item->battery_info_len = inst->description_len;
        memcpy(item+1, inst->service_description, item->battery_info_len);
        item = (near_batt_info_item_t *)(((uint8_t *)(item + 1)) + item->battery_info_len);
    }

    curr_service_data_len = ((uint8_t *)item) - service_data;
    CO_ASSERT_2(curr_service_data_len <= sizeof(service_data), curr_service_data_len, sizeof(service_data));

    if (service_data_len)
    {
        *service_data_len = curr_service_data_len;
    }

    return (near_batt_service_data_t *)service_data;
}

/**
 * near batt client
 *
*/

#define NEAR_BATT_MAX_PEER_SERVICES (2)
#define NEAR_BATT_MAX_DESCRIPTION_LEN (32)

typedef struct {
    uint16_t service_handle;
    uint16_t property_handle[NEAR_BATTERY_PROPERTY_MAX_COUNT];
    uint8_t battery_level;
    uint8_t description_len;
    uint8_t service_description[NEAR_BATT_MAX_DESCRIPTION_LEN];
} near_batt_peer_service_t;

typedef struct {
    near_prf_t head;
    uint16_t service_count;
    near_batt_peer_service_t peer_service[NEAR_BATT_MAX_PEER_SERVICES];
} near_batt_prf_conn_t;

static uint8_t g_batt_prf_id;
static near_batt_client_callback_t g_batt_prf_cb;

bt_status_t near_batt_register_client_callback(near_batt_client_callback_t callback)
{
    g_batt_prf_cb = callback;
    return NEAR_STS_SUCCESS;
}

static near_batt_peer_service_t *near_batt_get_peer_service_by_id(near_batt_prf_conn_t *conn, uint8_t instance)
{
    if (instance < conn->service_count)
    {
        return conn->peer_service + instance;
    }
    else
    {
        return NULL;
    }
}

static near_batt_peer_service_t *near_batt_get_peer_service_by_handle(near_batt_prf_conn_t *conn, uint16_t service_handle)
{
    near_batt_peer_service_t *peer_service = NULL;
    int i = 0;

    for (; i < conn->service_count; i += 1)
    {
        peer_service = conn->peer_service + i;
        if (peer_service->service_handle && peer_service->service_handle == service_handle)
        {
            return peer_service;
        }
    }

    return NULL;
}

static near_batt_peer_service_t *near_batt_get_peer_service_by_property(near_batt_prf_conn_t *conn, uint16_t property_handle, near_battery_info_type_t *out_type)
{
    near_batt_peer_service_t *peer_service = NULL;
    uint16_t peer_property_handle = 0;
    int i = 0, j = 0;

    for (; i < conn->service_count; i += 1)
    {
        peer_service = conn->peer_service + i;
        for (j = 0; j < NEAR_BATTERY_PROPERTY_MAX_COUNT; j += 1)
        {
            peer_property_handle = peer_service->property_handle[j];
            if (peer_property_handle && peer_property_handle == property_handle)
            {
                if (out_type)
                {
                    *out_type = (near_battery_info_type_t)j;
                }
                return peer_service;
            }
        }
    }

    return NULL;
}

static void near_batt_client_report_info(near_batt_prf_conn_t *conn, uint8_t instance, near_battery_info_type_t type, uintptr_t common_value, uint16_t len)
{
    near_batt_client_callback_param_t param = {0};
    near_batt_peer_service_t *peer_service = NULL;

    param.type = type;
    param.con_idx = conn->head.con_idx;
    param.connhdl = conn->head.connhdl;
    param.service_instance = instance;

    peer_service = near_batt_get_peer_service_by_id(conn, instance);
    if (peer_service == NULL)
    {
        return;
    }

    if (type == NEAR_BATTERY_SERVICE_DESCRIPTION)
    {
        param.value = 0;
    }
    else
    {
        param.value = common_value;
    }

    if (peer_service->description_len)
    {
        param.service_description = (char *)peer_service->service_description;
        param.description_len = peer_service->description_len;
    }

    if (g_batt_prf_cb)
    {
        g_batt_prf_cb(&param);
    }
}

static void near_batt_clear_prf_conn(near_batt_prf_conn_t *conn)
{
    conn->service_count = 0;
    memset(conn->peer_service, 0, sizeof(conn->peer_service));
}

bt_status_t near_batt_start_discover(uint16_t connhdl)
{
    near_batt_prf_conn_t *conn = NULL;

    conn = (near_batt_prf_conn_t *)near_ssapc_get_profile(g_batt_prf_id, connhdl);
    if (conn == NULL)
    {
        CO_LOG_ERR_2(BT_STS_INVALID_CONNECTION, g_batt_prf_id, connhdl);
        return BT_STS_INVALID_CONNECTION;
    }

    CO_LOG_INFO_2(BT_STS_START_DISCOVER, g_batt_prf_id, connhdl);

    near_batt_clear_prf_conn(conn);

    near_ssapc_discover_service(&conn->head, NEAR_SERVICE_UUID_BATT, NULL);
    return BT_STS_SUCCESS;
}

bt_status_t near_batt_read_peer_battery_info(uint16_t connhdl, uint8_t instance, near_battery_info_type_t type)
{
    near_batt_prf_conn_t *conn = NULL;
    near_batt_peer_service_t *peer_service = NULL;
    near_property_data_type_t property_data_type;
    uint16_t property_handle = 0;

    conn = (near_batt_prf_conn_t *)near_ssapc_get_profile(g_batt_prf_id, connhdl);
    if (conn == NULL)
    {
        CO_LOG_ERR_2(BT_STS_INVALID_CONNECTION, g_batt_prf_id, connhdl);
        return BT_STS_INVALID_CONNECTION;
    }

    peer_service = near_batt_get_peer_service_by_id(conn, instance);
    if (peer_service == NULL)
    {
        CO_LOG_ERR_3(NEAR_STS_INVALID_INSTANCE_ID, g_batt_prf_id, connhdl, instance);
        return NEAR_STS_INVALID_INSTANCE_ID;
    }

    if (type == NEAR_BATTERY_SERVICE_DESCRIPTION)
    {
        property_handle = peer_service->property_handle[NEAR_BATTERY_REMAINING_PERCENTAGE];
    }
    else if (type < NEAR_BATTERY_PROPERTY_MAX_COUNT)
    {
        property_handle = peer_service->property_handle[type];
    }

    if (property_handle == 0)
    {
        CO_LOG_ERR_3(BT_STS_INVALID_ATTR_HANDLE, g_batt_prf_id, connhdl, type);
        return BT_STS_INVALID_ATTR_HANDLE;
    }

    property_data_type = (type == NEAR_BATTERY_SERVICE_DESCRIPTION) ? NEAR_PROPERTY_DESCRIPTION : NEAR_PROPERTY_DATA_VALUE;

    return near_ssapc_read_value(&conn->head, property_handle, property_data_type);
}

static void near_batt_client_recv_value(near_batt_prf_conn_t *conn, uint16_t property_uuid, uint16_t property_handle, uint8_t data_type, const uint8_t *value, uint16_t value_len)
{
    near_batt_peer_service_t *peer_service = NULL;
    near_battery_info_type_t type = NEAR_BATTERY_INVALID_INFO_TYPE;
    uintptr_t common_value = 0;

    peer_service = near_batt_get_peer_service_by_property(conn, property_handle, &type);
    if (peer_service == NULL)
    {
        CO_LOG_ERR_2(NEAR_STS_INVALID_PROPERTY_HANDLE, property_handle, property_uuid);
        return;
    }

    if (type == NEAR_BATTERY_REMAINING_PERCENTAGE)
    {
        if (data_type == NEAR_PROPERTY_DATA_VALUE)
        {
            type = NEAR_BATTERY_REMAINING_PERCENTAGE;
            common_value = value[0];
            peer_service->battery_level = (uint8_t)common_value;
            DEBUG_INFO(0, "peer battery level %d: %d", value_len, peer_service->battery_level);
        }
        else if (data_type == NEAR_PROPERTY_DESCRIPTION)
        {
            DEBUG_INFO(0, "peer battery service description %d: %s", value_len, value);
            type = NEAR_BATTERY_SERVICE_DESCRIPTION;
            peer_service->description_len = (value_len <= NEAR_BATT_MAX_DESCRIPTION_LEN) ? value_len : NEAR_BATT_MAX_DESCRIPTION_LEN;
            memcpy(peer_service->service_description, value, peer_service->description_len);
            common_value = (uintptr_t)value;
        }
    }
    else if (type == NEAR_BATTERY_REMAINING_CAPACITY)
    {
        common_value = CO_COMBINE_UINT16_LE(value);
        DEBUG_INFO(0, "peer battery remaining capacity %d: %d", value_len, common_value);
    }
    else if (type == NEAR_BATTERY_TOTAL_CAPACITY)
    {
        common_value = CO_COMBINE_UINT16_LE(value);
        DEBUG_INFO(0, "peer battery total capacity %d: %d", value_len, common_value);
    }
    else if (type == NEAR_BATTERY_RATED_TOTAL_CAPACITY)
    {
        common_value = CO_COMBINE_UINT16_LE(value);
        DEBUG_INFO(0, "peer battery rated total capacity %d: %d", value_len, common_value);
    }
    else if (type == NEAR_BATTERY_REMAINING_WORKING_TIME)
    {
        common_value = CO_COMBINE_UINT32_LE(value);
        DEBUG_INFO(0, "peer remaining working time %d: %d sec", value_len, common_value);
    }

    if (type != NEAR_BATTERY_INVALID_INFO_TYPE)
    {
        near_batt_client_report_info(conn, peer_service - conn->peer_service, type, common_value, value_len);
    }
}

static int near_batt_client_callback(near_prf_t *prf, near_profile_event_t event, near_profile_callback_param_t param)
{
    near_attr_uuid_t property_uuid_list[] = {
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_BATTERY_REMAINING_PERCENTAGE)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_BATTERY_REMAINING_CAPACITY)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_BATTERY_TOTAL_CAPACITY)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_BATTERY_RATED_TOTAL_CAPACITY)}, false},
        {{CO_SPLIT_UINT16_LE(NEAR_PROPERTY_UUID_BATTERY_REMAINING_WORKING_TIME)}, false},
    };

    near_batt_prf_conn_t *conn = (near_batt_prf_conn_t *)prf;
    near_batt_peer_service_t *peer_service = NULL;
    int i = 0;

    switch (event)
    {
        case NEAR_PROF_EVENT_CONN_OPENED:
        case NEAR_PROF_EVENT_SERVICE_CHANGED:
        {
            near_batt_clear_prf_conn(conn);
            break;
        }
        case NEAR_PROF_EVENT_CONN_CLOSED:
        {
            near_batt_clear_prf_conn(conn);
            break;
        }
        case NEAR_PROF_EVENT_RECV_SERVICE:
        {
            near_profile_recv_service_t *p = (near_profile_recv_service_t *)param.recv_service;
            near_profile_service_t *service = p->service;
            uint16_t service_count = p->service_count;
            if (p->error_code || service_count == 0)
            {
                CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, p->error_code, service_count);
                break;
            }
            if (service_count > NEAR_BATT_MAX_PEER_SERVICES)
            {
                service_count = NEAR_BATT_MAX_PEER_SERVICES;
            }
            conn->service_count = service_count;
            for (; i < conn->service_count; i += 1)
            {
                peer_service = conn->peer_service + i;
                memset(peer_service, 0, sizeof(near_batt_peer_service_t));
                peer_service->service_handle = service[i].start_handle;
                CO_LOG_INFO_3(BT_STS_NEAR_SERVICE, ((i+1)<<16)|p->service_count, service[i].start_handle, service[i].end_handle);
                near_ssapc_discover_property(prf, peer_service->service_handle, NEAR_SERVICE_PROPERTY, property_uuid_list, ARRAY_SIZE(property_uuid_list));
            }
            break;
        }
        case NEAR_PROF_EVENT_RECV_PROPERTY:
        {
            near_profile_recv_property_t *p = (near_profile_recv_property_t *)param.recv_property;
            near_profile_property_t *property = p->property;
            if (p->error_code || p->property_count == 0)
            {
                CO_LOG_ERR_4(BT_STS_PROPERTY_NOT_FOUND, (p->discover_idx<<16)|p->discover_cmpl, p->error_code, p->property_count, p->property_uuid);
                break;
            }
            CO_LOG_INFO_3(BT_STS_NEAR_PROPERTY, (p->discover_idx<<16)|p->discover_cmpl, p->property_uuid, property->handle);
            peer_service = near_batt_get_peer_service_by_handle(conn, p->service_handle);
            if (peer_service == NULL)
            {
                CO_LOG_ERR_2(NEAR_STS_INVALID_SERVICE_HANDLE, p->service_handle, p->property_uuid);
                break;
            }
            if (p->property_uuid == NEAR_PROPERTY_UUID_BATTERY_REMAINING_PERCENTAGE)
            {
                peer_service->property_handle[NEAR_BATTERY_REMAINING_PERCENTAGE] = property->handle;
                if (property->op_flag_ntf)
                {
                    near_ssapc_write_client_config(prf, property->handle, true, false);
                }
                near_ssapc_read_value(&conn->head, property->handle, NEAR_PROPERTY_DESCRIPTION);
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_BATTERY_REMAINING_CAPACITY)
            {
                peer_service->property_handle[NEAR_BATTERY_REMAINING_CAPACITY] = property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_BATTERY_TOTAL_CAPACITY)
            {
                peer_service->property_handle[NEAR_BATTERY_TOTAL_CAPACITY] = property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_BATTERY_RATED_TOTAL_CAPACITY)
            {
                peer_service->property_handle[NEAR_BATTERY_RATED_TOTAL_CAPACITY] = property->handle;
            }
            else if (p->property_uuid == NEAR_PROPERTY_UUID_BATTERY_REMAINING_WORKING_TIME)
            {
                peer_service->property_handle[NEAR_BATTERY_REMAINING_WORKING_TIME] = property->handle;
            }
            near_ssapc_read_value(&conn->head, property->handle, NEAR_PROPERTY_DATA_VALUE);
            break;
        }
        case NEAR_PROF_EVENT_RECV_READ_RSP:
        {
            near_profile_recv_read_rsp_t *p = (near_profile_recv_read_rsp_t *)param.recv_read_rsp;
            if (p->error_code || p->value_len == 0 || p->handle == 0)
            {
                CO_LOG_ERR_3(BT_STS_READ_REQ_FAILED, p->handle, p->error_code, p->value_len);
                break;
            }
            near_batt_client_recv_value(conn, p->item_uuid, p->handle, p->data_type, p->value, p->value_len);
            break;
        }
        case NEAR_PROF_EVENT_RECV_NOTIFY:
        {
            near_profile_recv_notify_t *p = (near_profile_recv_notify_t *)param.recv_notify;
            if (p->service_uuid != NEAR_SERVICE_UUID_BATT || p->value_len == 0)
            {
                break;
            }
            near_batt_client_recv_value(conn, p->property_uuid, p->property_handle, NEAR_PROPERTY_DATA_VALUE, p->value, p->value_len);
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}

void near_batt_init(void)
{
    near_batt_instance_t *inst = NULL;
    struct nvrecord_env_t *nvrecord_env = NULL;
    near_svc_cfg_t svc_cfg = {0};
    int i = 0;

    nv_record_env_get(&nvrecord_env);

    memset(&g_near_batt_inst, 0, sizeof(g_near_batt_inst));

    for (; i < NEAR_BATT_MAX_LOCAL_SERVICES; i += 1)
    {
        svc_cfg.service_inst_id = i;
        inst = g_near_batt_inst + i;
        inst->battery_level = 100;
        inst->description_len = 5;
        if (i == 0)
        {
            memcpy(inst->service_description, "0110", 4);
        }
        else if (i == 1)
        {
            // mode 0: master, right;   mode 1: slave, left
            if (nvrecord_env->ibrt_mode.mode == 0)
            {
                // Audio Location Definitions, side right
                memcpy(inst->service_description, "0800", 4);
            }
            else if (nvrecord_env->ibrt_mode.mode == 1)
            {
                // Audio Location Definitions, side left
                memcpy(inst->service_description, "0400", 4);
            }
        }
        near_ssaps_register_service(NEAR_BATT_SERVICE, ARRAY_SIZE(NEAR_BATT_SERVICE), near_batt_server_callback, &svc_cfg);
    }

    near_prf_cfg_t prf_cfg = {0};
    prf_cfg.prf_size = sizeof(near_batt_prf_conn_t);
    g_batt_prf_id = near_ssapc_register_profile(near_batt_client_callback, &prf_cfg);
}

#endif /* NEAR_BATT_SUPPORT */
