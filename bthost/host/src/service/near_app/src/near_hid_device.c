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
#define MODULE HIOD
#include "bthost_logger.h"

#if defined(NEARLINK_HOST_SUPPORT) && defined(NEAR_HID_DEVICE_SUPPORT)
#include "near_hid.h"
#include "near_ssap.h"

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
 *
 * USB Boot Keyboard
 * USB Boot Mouse
 * USB HID Device
 * Nearlink Human Input/Output Device (HIOD)
 * Nearlink Human Input/Output Host   (HIOH)
 *
 * HIOD: send USB HID Input report
 * HIOH: send USB HID Output report
 * Both HIOD and HIOH can send USB HID Feature Report
 *
 * Human IO Application shall publish three atomic capability services:
 *      Human Interface Service
 *      Battery Informatio Service
 *      Device Information Service
 *
 * The HIOD is the server that run above three services.
 *
 * A device can have one or more human interface service instances.
 * For each service instance, the <<descriptor format>> defined the data and the format
 * exchanged between the device. The number of <<report info>>, <<intput report>>,
 * <<output report>>, <<feature report>> is also determined by the <<descriptor format>>.
 *
 * If <<descriptor format>> dont contain report id or only contain one report id, the service
 * shall contains a <<input report>> if exist, a <<output report>> if exist, a <<feature report>>
 * if exist.
 *
 * If <<descripotr format>> contain multiple report id, the service shall contain number of <<input report>>
 * same as the number of input report id, contian number of <<output report>> same as the number of
 * output report id, contain number of <<feature report>> same as the number of feature report id.
 *
 * The number of <<report info>> is same as the total number of <<input report>>, <<output report>>,
 * <<feature report>>. Each report has a report info.
 *
 * If multiple input (or output, feature) reports exist, the input reports can be sent using the same
 * source port, and multiple report data can be sent in one packet, in this case, the report id shall
 * contained in the report data to distinguish the report. The input reports also can use different
 * source port to send data, in this case the port can be used to distinguish the report.
 *
 * If the port set to 0xFFFF in the report info, then the report data is transmitted transparently
 * in basic service layer. For SLE, nearlink access layer shall config sync data link. For SLB,
 * nearlink access layer shall config physical layer identifier to schedule data transmit.
 *
 * The HIOD have two kind:
 * 1. the basic device - including USB Standard Keyboard, USB Standard Mouse, USB HID.
 *      These devices has no special QoS requirements.
 * 2. the specific device - high-pricise hand write pen, 4kHz high performance mouse
 *      These devices has special QoS requirements.
 *
 * Data transmit Qos and AID config:
 *      hid basic device    - AID 16 SLQI 1, shall support service data service exchange based data transport
 *      high pricise pen    - AID 11 SLQI 13, shall support service data service exchange based data transport
 *      1KHz mouse          - AID 14 SLQI 16, shall support service data service exchange based data transport
 *      2KHz mouse          - AID 13 SLQI 15, shall support service data service exchange based data transport
 *      4KHz mouse          - AID 12 SLQI 14, shall support service data transparent mode based data transport
 *
 * Service exchange based data transport:
 *      can be used for hid basic device and high pricise pen, using ssap to exchange data;
 *      dont config nearlink transport layer, dont use transport layer frame;
 *      dont config nearlink network layer, dont use network layer frame;
 *      use fixed tcid 0x04, dont need to config qos and create dynamic tcid channel;
 *      access layer data plane config: use acl data link, for high pricise pen related link parameter shall meet qos requirement
 *      sync requirement and config: hid basic device has no time sync requirement between G and T node, high pricise pen shall exchange time control frame to sync time
 *
 * Transparent mode based data transport:
 *      can be used for all devices, can be used to transport the notification of the property value;
 *      the property value transmitted directly as the payload of the SLE sync data link;
 *      dont config nearlink transport layer, dont use transport layer frame;
 *      dont config nearlink network layer, dont use network layer frame;
 *      use qos mgr and connection mgr to create transparent channel, one service property mapping to one sync data link, this sync link can only transport this property value;
 *      access layer data plane config: high pricise pen and 4KHz mouse, related link parameter shall meet qos requirement
 *      sync requirement and config: no time sync requirement between G and T node
 *
 * Non-transparent mode based data transport:
 *      can be used for hid basic device and high pricise pen, the transport layer is used;
 *      nearlink transport layer: use connectionless transport protocol to frame data, <<report info>> shall supp dest port write;
 *      dont config nearlink network layer, dont use network layer frame;
 *      hid basic device use fixed tcid 0x09, hid specific device shall use qos mgr and connection mgr to create dynamic channel;
 *      access layer data plane config: use acl data link, for high pricise pen related link parameter shall meet qos requirement
 *      sync requirement and config: hid basic device has no time sync requirement between G and T node, high pricise pen shall exchange time control frame to sync time
*/

NEAR_DECL_PRI_SERVICE(g_near_human_interface_service, // primary service, can be referenced by other service
    NEAR_SERVICE_UUID_HIDS);

NEAR_DECL_PROPERTY(g_near_hid_property_descriptor_format, // (M), support R(M) NTF IND BC
    NEAR_PROPERTY_UUID_HID_DESCRIPTOR_FORMAT,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_hid_property_working_state, // (M), support RD(M) WR(M) NTF IND BC
    NEAR_PROPERTY_UUID_HID_WORKING_STATE,
    NEAR_OP_RD|NEAR_OP_WR);

NEAR_DECL_PROPERTY(g_near_hid_property_report_info, // (M), support RD(M) WR NTF IND BC
    NEAR_PROPERTY_UUID_HID_REPORT_INFO,
    NEAR_OP_RD);

NEAR_DECL_PROPERTY(g_near_hid_property_input_report, // (C1) shall mandatory include one, support RD(M) NTF(M) IND BC
    NEAR_PROPERTY_UUID_HID_INPUT_REPORT,
    NEAR_OP_RD|NEAR_OP_NTF);

NEAR_DECL_PROPERTY(g_near_hid_property_output_report, // (C1), support WR(M) WC
    NEAR_PROPERTY_UUID_HID_OUTPUT_REPORT,
    NEAR_OP_WR);

NEAR_DECL_PROPERTY(g_near_hid_property_feature_report, // (C1), support RD(M) WR(M) WC NTF IND BC
    NEAR_PROPERTY_UUID_HID_FEATURE_REPORT,
    NEAR_OP_RD|NEAR_OP_WR);

#define NEAR_HID_DESCRIPTOR_FORMAT_PROPERTY_INDEX   1
#define NEAR_HID_WORKING_STATE_PROPERTY_INDEX       2

static const near_attribute_t g_near_hid_service_header[] = {
    /* Service */
    near_attribute(g_near_human_interface_service),
    /* Property */
    near_sec_attribute(g_near_hid_property_descriptor_format, NEAR_SEC_NONE),
    near_sec_attribute(g_near_hid_property_working_state, NEAR_SEC_NONE),
};

static const near_attribute_t g_near_hid_input_report_attr_list[] = {
    /* Property */
    near_sec_attribute(g_near_hid_property_report_info, NEAR_SEC_NONE),
    /* Property */
    near_sec_attribute(g_near_hid_property_input_report, NEAR_SEC_NONE),
        near_ssap_client_config(NEAR_SEC_NONE),
};

static const near_attribute_t g_near_hid_output_report_attr_list[] = {
    /* Property */
    near_sec_attribute(g_near_hid_property_report_info, NEAR_SEC_NONE),
    /* Property */
    near_sec_attribute(g_near_hid_property_input_report, NEAR_SEC_NONE),
};

static const near_attribute_t g_near_hid_feature_report_attr_list[] = {
    /* Property */
    near_sec_attribute(g_near_hid_property_report_info, NEAR_SEC_NONE),
    /* Property */
    near_sec_attribute(g_near_hid_property_input_report, NEAR_SEC_NONE),
};

#define NEAR_HID_EACH_REPORT_TYPE_MAX_NUM 5
#define NEAR_HID_MAX_SERVICE_COUNT 3
#define NEAR_HID_MAX_CONNECTED_DEVICES (2)

typedef struct {
    uint8_t report_id;
    uint16_t report_data_len;
} near_hid_report_config_item_t;

typedef struct {
    uint8_t report_count;
    near_hid_report_config_item_t report_config[NEAR_HID_EACH_REPORT_TYPE_MAX_NUM];
} near_hid_report_config_t;

typedef struct {
    near_hid_report_info_t report_info;
    uint8_t report_property_index;
    uint8_t cache_report_data: 1;
    uint8_t notify_enabled: 1;
    uint8_t indicate_enabled: 1;
    uint8_t broadcast_enabled: 1;
    uint16_t report_data_len;
    uint8_t *report_data;
} near_hid_report_state_t;

typedef struct {
    uint8_t service_inst_id;
    uint16_t descriptor_len;
    const uint8_t *descriptor_data;
    near_hid_report_config_t input_report;
    near_hid_report_config_t output_report;
    near_hid_report_config_t feature_report;
    uint16_t descriptor_format_index;
    uint16_t working_state_index;
    uint16_t input_report_start_index;
    uint16_t output_report_start_index;
    uint16_t feature_report_start_index;
    const near_attribute_t *service_attribute;
} near_hid_service_config_t;

typedef struct {
    const near_hid_service_config_t *service_config;
    near_hid_working_state_t working_state;
    near_hid_report_state_t *input_report[NEAR_HID_EACH_REPORT_TYPE_MAX_NUM];
    near_hid_report_state_t *output_report[NEAR_HID_EACH_REPORT_TYPE_MAX_NUM];
    near_hid_report_state_t *feature_report[NEAR_HID_EACH_REPORT_TYPE_MAX_NUM];
} near_hid_service_t;

typedef struct {
    near_svc_t head;
    uint8_t service_count;
    uint16_t conn_seqn;
    near_hid_service_t service[NEAR_HID_MAX_SERVICE_COUNT];
} near_hid_conn_item_t;

typedef struct {
    uint8_t service_count;
    bool initialized;
    near_hid_conn_item_t *curr_conn_item;
    near_hid_conn_item_t *conn_item[NEAR_HID_MAX_CONNECTED_DEVICES];
    near_hid_service_config_t service_config[NEAR_HID_MAX_SERVICE_COUNT];
} near_hid_global_t;

#define NEAR_HID_SERVICE_HEAD_TRACKER_SENSOR    0x01
#define NEAR_HID_SERVICE_REPORT_MODE_KEYBOARD   0x02
#define NEAR_HID_SERVICE_REPORT_MODE_MOUSE      0x03

#ifdef HOGP_HEAD_TRACKER_PROTOCOL
static const uint8_t g_hid_head_tracker_descriptor_data[] =
{
    NEAR_HID_DEVICE_TYPE_CUSTOMIZED,
    HID_REPORT_MODE_HEAD_TRACKER_DESCRIPTOR_DATA,
};

const near_hid_service_config_t g_hid_head_tracker_config = {
    .service_inst_id    = NEAR_HID_SERVICE_HEAD_TRACKER_SENSOR,
    .descriptor_len     = sizeof(g_hid_head_tracker_descriptor_data),
    .descriptor_data    = g_hid_head_tracker_descriptor_data,
    .input_report       = HID_HEAD_TRACKER_INPUT_REPORT_CONFIG,
    .output_report      = HID_HEAD_TRACKER_OUTPUT_REPORT_CONFIG,
    .feature_report     = HID_HEAD_TRACKER_FEATURE_REPORT_CONFIG,
};
#endif

static const uint8_t g_hid_report_mode_keyboard_descriptor_data[] =
{
    NEAR_HID_DEVICE_TYPE_CUSTOMIZED,
    HID_REPORT_MODE_KEYBOARD_DESCRIPTOR_DATA,
};

const near_hid_service_config_t g_hid_report_mode_keyboard_config = {
    .service_inst_id    = NEAR_HID_SERVICE_REPORT_MODE_KEYBOARD,
    .descriptor_len     = sizeof(g_hid_report_mode_keyboard_descriptor_data),
    .descriptor_data    = g_hid_report_mode_keyboard_descriptor_data,
    .input_report       = HID_REPORT_MODE_KEYBOARD_INPUT_REPORT_CONFIG,
    .output_report      = HID_REPORT_MODE_KEYBOARD_OUTPUT_REPORT_CONFIG,
    .feature_report     = HID_REPORT_MODE_KEYBOARD_FEATURE_REPORT_CONFIG,
};

static const uint8_t g_hid_report_mode_mouse_descriptor_data[] =
{
    NEAR_HID_DEVICE_TYPE_CUSTOMIZED,
    HID_REPORT_MODE_MOUSE_DESCRIPTOR_DATA,
};

const near_hid_service_config_t g_hid_report_mode_mouse_config = {
    .service_inst_id    = NEAR_HID_SERVICE_REPORT_MODE_MOUSE,
    .descriptor_len     = sizeof(g_hid_report_mode_mouse_descriptor_data),
    .descriptor_data    = g_hid_report_mode_mouse_descriptor_data,
    .input_report       = HID_REPORT_MODE_MOUSE_INPUT_REPORT_CONFIG,
    .output_report      = HID_REPORT_MODE_MOUSE_OUTPUT_REPORT_CONFIG,
    .feature_report     = HID_REPORT_MODE_MOUSE_FEATURE_REPORT_CONFIG,
};

static near_hid_global_t g_near_hid_global;

near_hid_global_t *near_hid_global(void)
{
    return &g_near_hid_global;
}

const near_hid_service_config_t *near_hid_find_service_config(const near_attribute_t *service_attribute, uint8_t service_inst_id)
{
    near_hid_global_t *g = near_hid_global();
    const near_hid_service_config_t *curr_config = NULL;
    int i = 0;

    for (; i < g->service_count; i += 1)
    {
        curr_config = g->service_config + i;
        if (service_attribute)
        {
            if (curr_config->service_attribute == service_attribute)
            {
                return curr_config;
            }
        }
        else
        {
            if (curr_config->service_inst_id == service_inst_id)
            {
                return curr_config;
            }
        }
    }

    CO_LOG_ERR_2(BT_STS_NOT_FOUND, service_attribute, service_inst_id);
    return NULL;
}

near_hid_service_t *near_hid_find_service(near_hid_conn_item_t *hid, const near_attribute_t *service_attribute, uint8_t service_inst_id)
{
    near_hid_global_t *g = near_hid_global();
    const near_hid_service_config_t *service_config = NULL;
    near_hid_service_t *service = NULL;
    uint8_t service_config_index = 0;

    service_config = near_hid_find_service_config(service_attribute, service_inst_id);
    if (service_config == NULL)
    {
        return NULL;
    }

    service_config_index = service_config - g->service_config;
    service = hid->service + service_config_index;

    if (service->service_config != service_config || service_config->service_inst_id != service_inst_id)
    {
        CO_LOG_ERR_3(BT_STS_SERVICE_NOT_FOUND, service->service_config, service_config, (service_inst_id<<16)|service_config->service_inst_id);
        return NULL;
    }

    return service;
}

near_hid_report_state_t *near_hid_find_report_by_id(near_hid_conn_item_t *hid, near_hid_service_t *service, uint8_t report_type, uint8_t report_id)
{
    const near_hid_service_config_t *service_config = service->service_config;
    near_hid_report_state_t *report_state = NULL;
    near_hid_report_state_t **report_ptr_list = NULL;
    uint8_t report_count = 0;
    int i = 0;
    if (report_type == NEAR_HID_INPUT_REPORT_TYPE)
    {
        report_count = service_config->input_report.report_count;
        report_ptr_list = service->input_report;
    }
    else if (report_type == NEAR_HID_OUTPUT_REPORT_TYPE)
    {
        report_count = service_config->output_report.report_count;
        report_ptr_list = service->output_report;
    }
    else if (report_type == NEAR_HID_FEATURE_REPORT_TYPE)
    {
        report_count = service_config->feature_report.report_count;
        report_ptr_list = service->feature_report;
    }
    else
    {
        CO_LOG_ERR_1(BT_STS_INVALID_TYPE, report_type);
        return NULL;
    }
    for (; i < report_count; i += 1)
    {
        report_state = report_ptr_list[i];
        if (report_state && report_state->report_info.report_type == report_type && report_state->report_info.report_id == report_id)
        {
            return report_state;
        }
    }
    CO_LOG_ERR_3(BT_STS_NOT_FOUND, service_config->service_inst_id, report_type, report_id);
    return NULL;
}

near_hid_report_state_t *near_hid_find_service_report(near_hid_conn_item_t *hid, near_hid_service_t *service, const near_local_property_t *property, uint8_t report_type)
{
    const near_hid_service_config_t *service_config = service->service_config;
    near_hid_report_state_t *report_state = NULL;
    near_hid_report_state_t **report_ptr_list = NULL;
    uint8_t each_report_attr_count = 0;
    uint8_t report_start_index = 0;
    uint8_t report_index = 0;
    uint8_t report_count = 0;
    if (report_type == NEAR_HID_INPUT_REPORT_TYPE)
    {
        each_report_attr_count = ARRAY_SIZE(g_near_hid_input_report_attr_list);
        report_start_index = service_config->input_report_start_index;
        report_count = service_config->input_report.report_count;
        report_ptr_list = service->input_report;
    }
    else if (report_type == NEAR_HID_OUTPUT_REPORT_TYPE)
    {
        each_report_attr_count = ARRAY_SIZE(g_near_hid_output_report_attr_list);
        report_start_index = service_config->output_report_start_index;
        report_count = service_config->output_report.report_count;
        report_ptr_list = service->output_report;
    }
    else if (report_type == NEAR_HID_FEATURE_REPORT_TYPE)
    {
        each_report_attr_count = ARRAY_SIZE(g_near_hid_feature_report_attr_list);
        report_start_index = service_config->feature_report_start_index;
        report_count = service_config->feature_report.report_count;
        report_ptr_list = service->feature_report;
    }
    else
    {
        CO_LOG_ERR_1(BT_STS_INVALID_TYPE, report_type);
        return NULL;
    }
    report_index = (property->attr_index - report_start_index) / each_report_attr_count;
    if (report_index > report_count)
    {
        CO_LOG_ERR_4(BT_STS_INVALID_COUNT, report_type, (property->attr_index<<16)|report_start_index,
            report_index, report_count);
        return NULL;
    }
    report_state = report_ptr_list[report_index];
    if (report_state == NULL || report_state->report_info.report_type != report_type)
    {
        CO_LOG_ERR_3(BT_STS_INVALID_PARAMS, report_type, (property->attr_index<<16)|report_index,
            report_state ? report_state->report_info.report_type : 0xFF);
        return NULL;
    }
    return report_state;
}

int near_hid_recv_read_report_req(near_hid_conn_item_t *hid, near_hid_service_t *service, const near_local_property_t *property, near_hid_report_state_t *report_state, near_server_recv_read_req_t *read_req)
{
    const near_hid_service_config_t *service_config = service->service_config;
    near_hid_report_info_t *report_info = &report_state->report_info;
    uint8_t report_id = report_info->report_id;
    uint8_t report_type = report_info->report_type;
    if (report_type == NEAR_HID_INPUT_REPORT_TYPE)
    {
        if (report_state->report_data && report_state->report_data_len)
        {
            near_ssaps_write_response_data(read_req->ctx, (uint8_t *)report_state->report_data, report_state->report_data_len);
            return true;
        }
        else
        {
            CO_LOG_ERR_4(BT_STS_READ_VALUE_FAILED, service_config->service_inst_id, (report_id<<16)|report_type, report_state->report_data_len, report_state->report_data);
            return false;
        }
    }
    else if (report_type == NEAR_HID_OUTPUT_REPORT_TYPE)
    {
        read_req->rsp_error_code = NEAR_SSAP_ERROR_READ_NOT_ALLOW;
        return false;
    }
    else
    {
        CO_LOG_ERR_4(BT_STS_RECV_REQ, service_config->service_inst_id, (report_id<<16)|report_type, report_state->report_data_len, report_state->report_data);
#ifdef HOGP_HEAD_TRACKER_PROTOCOL
        if (report_id == HID_SENSOR_DESCR_FEATURE_REPORT_ID)
        {
            uint8_t desc_feature[23 + 10 + 6];
            uint8_t report_data_len = 23 + 10 + 6;
            struct bdaddr_t remote = {{0}};
            uint8_t *dest_remote = desc_feature+23+10;
            app_bt_get_local_device_address(&remote);
            memcpy(desc_feature, "#AndroidHeadTracker#1.0", 23);
            memcpy(desc_feature+23, "\0\0\0\0\0\0\0\0BT", 10);
            dest_remote[0] = remote.address[5]; // copy bd_addr to report from MSB to LSB
            dest_remote[1] = remote.address[4];
            dest_remote[2] = remote.address[3];
            dest_remote[3] = remote.address[2];
            dest_remote[4] = remote.address[1];
            dest_remote[5] = remote.address[0];
            near_ssaps_write_response_data(read_req->ctx, desc_feature, sizeof(desc_feature));
            return true;
        }
        else
#endif
        if (report_state->report_data && report_state->report_data_len)
        {
            near_ssaps_write_response_data(read_req->ctx, (uint8_t *)report_state->report_data, report_state->report_data_len);
            return true;
        }
        else
        {
            return false;
        }
    }
}

int near_hid_recv_write_report_req(near_hid_conn_item_t *hid, near_hid_service_t *service, const near_local_property_t *property, near_hid_report_state_t *report_state, near_server_recv_write_req_t *write_req)
{
    const near_hid_service_config_t *service_config = service->service_config;
    near_hid_report_info_t *report_info = &report_state->report_info;
    uint8_t report_id = report_info->report_id;
    uint8_t report_type = report_info->report_type;
    if (report_type == NEAR_HID_INPUT_REPORT_TYPE)
    {
        write_req->rsp_error_code = NEAR_SSAP_ERROR_WRITE_NOT_ALLOW;
        return false;
    }
    else if (report_type == NEAR_HID_OUTPUT_REPORT_TYPE)
    {
        write_req->rsp_error_code = NEAR_SSAP_ERROR_INVALID_HANDLE; // currently no output report type
        CO_LOG_ERR_3(BT_STS_WRITE_REQ_FAILED, service_config->service_inst_id, report_type, report_id);
        return false;
    }
    else
    {
        if (report_state->report_data == NULL || report_state->report_data_len == 0 || report_state->report_data_len != write_req->value_len)
        {
            CO_LOG_ERR_4(BT_STS_WRITE_REQ_FAILED, service_config->service_inst_id, write_req->value_len, report_state->report_data_len, report_state->report_data);
            return false;
        }
#ifdef HOGP_HEAD_TRACKER_PROTOCOL
        if (report_id == HID_SENSOR_STATE_FEATURE_REPORT_ID)
        {
            uint8_t sensor_state = write_req->value[0];
            uint8_t sensor_power_state = (sensor_state & 0x02) ? true : false;
            uint8_t sensor_reporting_state = (sensor_state & 0x01) ? true : false;
            uint8_t sensor_interval = 10 + ((sensor_state & 0xfc) >> 2);
            report_state->report_data[0] = sensor_state;
            DEBUG_INFO(0, "hogp head tracker state: sesnor power %d reporting %d interval %d ms",
                sensor_power_state, sensor_reporting_state, sensor_interval);
            return true;
        }
        else
#endif
        {
            CO_LOG_ERR_3(BT_STS_WRITE_REQ_FAILED, service_config->service_inst_id, report_type, report_id);
            return false;
        }
    }
}

int near_hid_receive_report_req(near_hid_conn_item_t *hid, near_hid_service_t *service, const near_local_property_t *property, near_property_data_type_t data_type, uint8_t report_type, near_server_recv_read_req_t *read_req, near_server_recv_write_req_t *write_req)
{
    near_hid_report_state_t *report_state = NULL;
    near_hid_report_info_t *report_info = NULL;
    near_hid_report_info_t *recv_report_info = NULL;
    uint16_t report_uuid = NEAR_PROPERTY_UUID_HID_INPUT_REPORT;
    if (data_type != NEAR_PROPERTY_DATA_VALUE)
    {
        CO_LOG_ERR_3(BT_STS_INVALID_TYPE, property->property_uuid, property->attr_index, data_type);
        return false;
    }
    report_state = near_hid_find_service_report(hid, service, property, report_type);
    if (report_state == NULL)
    {
        return 0;
    }
    report_info = &report_state->report_info;
    if (report_type == NEAR_HID_OUTPUT_REPORT_TYPE)
    {
        report_uuid = NEAR_PROPERTY_UUID_HID_OUTPUT_REPORT;
    }
    else if (report_type == NEAR_HID_FEATURE_REPORT_TYPE)
    {
        report_uuid = NEAR_PROPERTY_UUID_HID_FEATURE_REPORT;
    }
    if (property->property_uuid == NEAR_PROPERTY_UUID_HID_REPORT_INFO)
    {
        if (read_req)
        {
            near_ssaps_write_response_data(read_req->ctx, (uint8_t *)report_info, sizeof(near_hid_report_info_t));
            return true;
        }
        else
        {
            recv_report_info = (near_hid_report_info_t *)write_req->value;
            if (write_req->value_len != sizeof(near_hid_report_info_t))
            {
                write_req->rsp_error_code = NEAR_SSAP_ERROR_DATA_LENGTH;
                CO_LOG_ERR_3(BT_STS_INVALID_LENGTH, report_type, sizeof(near_hid_report_info_t), write_req->value_len);
                return false;
            }
            CO_LOG_INFO_3(BT_STS_WRITE_REPORT_INFO, report_type, property->attr_index, recv_report_info->dst_port);
            report_info->dst_port = recv_report_info->dst_port;
            return true;
        }
    }
    else if (property->property_uuid == report_uuid)
    {
        if (read_req)
        {
            return near_hid_recv_read_report_req(hid, service, property, report_state, read_req);
        }
        else
        {
            return near_hid_recv_write_report_req(hid, service, property, report_state, write_req);
        }
    }
    else
    {
        CO_LOG_ERR_3(BT_STS_INVALID_UUID, report_uuid, property->property_uuid, property->attr_index);
    }

    return 0;
}

void near_hid_service_conn_opened(near_hid_conn_item_t *hid)
{
    near_hid_global_t *g = near_hid_global();
    near_hid_conn_item_t **free_conn_item = NULL;
    near_hid_conn_item_t *curr_item = NULL;
    uint16_t max_conn_seqn = 0;
    int i = 0;

    for (; i < NEAR_HID_MAX_CONNECTED_DEVICES; i += 1)
    {
        curr_item = g->conn_item[i];
        if (curr_item)
        {
            if (curr_item == hid)
            {
                return;
            }
            if (curr_item->conn_seqn > max_conn_seqn)
            {
                max_conn_seqn = curr_item->conn_seqn;
            }
        }
        else
        {
            free_conn_item = g->conn_item;
        }
    }

    hid->conn_seqn = max_conn_seqn + 1;

    if (free_conn_item == NULL)
    {
        CO_LOG_ERR_1(BT_STS_REACH_UPPER_LIMIT, NEAR_HID_MAX_CONNECTED_DEVICES);
        return;
    }

    *free_conn_item = hid;
    g->curr_conn_item = hid;
}

void near_hid_service_conn_closed(near_hid_conn_item_t *hid)
{
    near_hid_global_t *g = near_hid_global();
    near_hid_conn_item_t *max_conn_seqn_item = NULL;
    near_hid_conn_item_t *curr_item = NULL;
    uint16_t max_conn_seqn = 0;
    int i = 0;

    for (; i < NEAR_HID_MAX_CONNECTED_DEVICES; i += 1)
    {
        curr_item = g->conn_item[i];
        if (curr_item == NULL)
        {
            continue;
        }
        if (curr_item == hid)
        {
            g->conn_item[i] = NULL;
        }
        else
        {
            if (curr_item->conn_seqn > max_conn_seqn)
            {
                max_conn_seqn = curr_item->conn_seqn;
                max_conn_seqn_item = curr_item;
            }
        }
    }

    g->curr_conn_item = max_conn_seqn_item;
}

static int near_hid_server_callback(near_svc_t *svc, near_server_event_t event, near_server_callback_param_t param)
{
    near_hid_global_t *g = near_hid_global();
    near_hid_conn_item_t *hid = (near_hid_conn_item_t *)svc;
    near_hid_service_t *curr_service = NULL;
    const near_hid_service_config_t *service_config = NULL;
    const near_hid_report_config_item_t *report_config_item = NULL;
    near_hid_report_state_t *report_state = NULL;
    uint16_t alloc_size = 0;
    bool cache_report_data = false;
    uint8_t feature_report_count = 0;
    uint8_t service_config_index = 0;
    int i = 0;

    switch (event)
    {
        case NEAR_SERV_EVENT_CONN_OPENED:
        {
            near_server_conn_param_t *p = (near_server_conn_param_t *)param.conn_opened;
            service_config = near_hid_find_service_config(p->service->attribute, svc->service_inst_id);
            if (service_config == NULL)
            {
                CO_LOG_ERR_2(BT_STS_NOT_FOUND, event, svc->service_inst_id);
                break;
            }
            service_config_index = service_config - g->service_config;
            hid->service_count = g->service_count;
            curr_service = hid->service + service_config_index;
            curr_service->service_config = service_config;
            curr_service->working_state.state = NEAR_HID_WORKING_STATE_NORMAL;
            for (i = 0; i < service_config->input_report.report_count; i += 1)
            {
                report_config_item = service_config->input_report.report_config + i;
                cache_report_data = true; // always cache input report
                alloc_size = sizeof(near_hid_report_state_t) + (cache_report_data ? report_config_item->report_data_len : 0);
                if (curr_service->input_report[i])
                {
                    report_state = curr_service->input_report[i];
                }
                else
                {
                    report_state = (near_hid_report_state_t *)bes_bt_buf_malloc(alloc_size);
                }
                if (report_state == NULL)
                {
                    return 0;
                }
                memset(report_state, 0, alloc_size);
                report_state->report_property_index = service_config->input_report_start_index + i * ARRAY_SIZE(g_near_hid_input_report_attr_list) + 1;
                report_state->report_info.report_id = report_config_item->report_id;
                report_state->report_info.report_type = NEAR_HID_INPUT_REPORT_TYPE;
                report_state->report_info.handle = near_ssaps_get_local_handle(service_config->service_attribute, service_config->service_inst_id, report_state->report_property_index);
                report_state->report_info.src_port = NEAR_HID_SRC_PORT;
                report_state->cache_report_data = cache_report_data;
                report_state->report_data_len = report_config_item->report_data_len;
                report_state->report_data = cache_report_data ? (uint8_t *)(report_state + 1) : NULL;
                curr_service->input_report[i] = report_state;
            }
            for (i = 0; i < service_config->output_report.report_count; i += 1)
            {
                report_config_item = service_config->output_report.report_config + i;
                cache_report_data = false; // output report read not allowed
                alloc_size = sizeof(near_hid_report_state_t) + (cache_report_data ? report_config_item->report_data_len : 0);
                if (curr_service->output_report[i])
                {
                    report_state = curr_service->output_report[i];
                }
                else
                {
                    report_state = (near_hid_report_state_t *)bes_bt_buf_malloc(alloc_size);
                }
                if (report_state == NULL)
                {
                    return 0;
                }
                memset(report_state, 0, alloc_size);
                report_state->report_property_index = service_config->output_report_start_index + i * ARRAY_SIZE(g_near_hid_output_report_attr_list) + 1;
                report_state->report_info.report_id = report_config_item->report_id;
                report_state->report_info.report_type = NEAR_HID_OUTPUT_REPORT_TYPE;
                report_state->report_info.handle = near_ssaps_get_local_handle(service_config->service_attribute, service_config->service_inst_id, report_state->report_property_index);
                report_state->report_info.src_port = NEAR_HID_SRC_PORT;
                report_state->cache_report_data = cache_report_data;
                report_state->report_data_len = report_config_item->report_data_len;
                report_state->report_data = cache_report_data ? (uint8_t *)(report_state + 1) : NULL;
                curr_service->output_report[i] = report_state;
            }
            for (i = 0; i < service_config->feature_report.report_count; i += 1)
            {
                report_config_item = service_config->feature_report.report_config + i;
                if (report_config_item->report_id == HID_SENSOR_DESCR_FEATURE_REPORT_ID)
                {
                    cache_report_data = false;
                }
                else
                {
                    cache_report_data = true;
                }
                alloc_size = sizeof(near_hid_report_state_t) + (cache_report_data ? report_config_item->report_data_len : 0);
                if (curr_service->feature_report[i])
                {
                    report_state = curr_service->feature_report[i];
                }
                else
                {
                    report_state = (near_hid_report_state_t *)bes_bt_buf_malloc(alloc_size);
                }
                if (report_state == NULL)
                {
                    return 0;
                }
                memset(report_state, 0, alloc_size);
                report_state->report_property_index = service_config->feature_report_start_index + i * ARRAY_SIZE(g_near_hid_feature_report_attr_list) + 1;
                report_state->report_info.report_id = report_config_item->report_id;
                report_state->report_info.report_type = NEAR_HID_FEATURE_REPORT_TYPE;
                report_state->report_info.handle = near_ssaps_get_local_handle(service_config->service_attribute, service_config->service_inst_id, report_state->report_property_index);
                report_state->report_info.src_port = NEAR_HID_SRC_PORT;
                report_state->cache_report_data = cache_report_data;
                report_state->report_data_len = report_config_item->report_data_len;
                report_state->report_data = cache_report_data ? (uint8_t *)(report_state + 1) : NULL;
                curr_service->feature_report[i] = report_state;
            }
            near_hid_service_conn_opened(hid);
            CO_LOG_INFO_4(BT_STS_CONN_STATUS, event, svc->service_inst_id, hid->conn_seqn, g->curr_conn_item ? g->curr_conn_item->conn_seqn : 0xFFFF);
            break;
        }
        case NEAR_SERV_EVENT_CONN_CLOSED:
        {
            near_server_conn_param_t *p = (near_server_conn_param_t *)param.conn_closed;
            curr_service = near_hid_find_service(hid, p->service->attribute, svc->service_inst_id);
            if (curr_service == NULL)
            {
                CO_LOG_ERR_2(BT_STS_NOT_FOUND, event, svc->service_inst_id);
                break;
            }
            for (i = 0; i < NEAR_HID_EACH_REPORT_TYPE_MAX_NUM; i += 1)
            {
                report_state = curr_service->input_report[i];
                if (report_state)
                {
                    bes_bt_buf_free((unsigned char *)report_state);
                    curr_service->input_report[i] = NULL;
                }
                report_state = curr_service->output_report[i];
                if (report_state)
                {
                    bes_bt_buf_free((unsigned char *)report_state);
                    curr_service->output_report[i] = NULL;
                }
                report_state = curr_service->feature_report[i];
                if (report_state)
                {
                    bes_bt_buf_free((unsigned char *)report_state);
                    curr_service->feature_report[i] = NULL;
                }
            }
            near_hid_service_conn_closed(hid);
            CO_LOG_INFO_4(BT_STS_CONN_STATUS, event, svc->service_inst_id, hid->conn_seqn, g->curr_conn_item ? g->curr_conn_item->conn_seqn : 0xFFFF);
            break;
        }
        case NEAR_SERV_EVENT_RECV_READ_REQ:
        case NEAR_SERV_EVENT_RECV_WRITE_REQ:
        {
            bool is_read_req = (event == NEAR_SERV_EVENT_RECV_READ_REQ);
            near_server_recv_read_req_t *read_req = (near_server_recv_read_req_t *)param.read_req;
            near_server_recv_write_req_t *write_req = (near_server_recv_write_req_t *)param.write_req;
            const near_local_property_t *property = read_req->property;
            near_property_data_type_t data_type = read_req->data_type;
            curr_service = near_hid_find_service(hid, read_req->service->attribute, svc->service_inst_id);
            if (curr_service == NULL)
            {
                CO_LOG_ERR_2(BT_STS_NOT_FOUND, event, svc->service_inst_id);
                break;
            }
            service_config = curr_service->service_config;
            feature_report_count = service_config->feature_report.report_count;
            CO_LOG_INFO_4(BT_STS_RECV_REQ, event, (svc->service_inst_id<<16)|property->attr_index, property->property_uuid, data_type);
            if (property->property_uuid == NEAR_PROPERTY_UUID_HID_DESCRIPTOR_FORMAT)
            {
                if (data_type == NEAR_PROPERTY_DATA_VALUE)
                {
                    near_hid_descriptor_format_t *descriptor = NULL;
                    descriptor = (near_hid_descriptor_format_t *)service_config->descriptor_data;
                    if (is_read_req)
                    {
                        near_ssaps_write_response_data(read_req->ctx, (uint8_t *)descriptor, service_config->descriptor_len);
                        return true;
                    }
                }
                else
                {
                    CO_LOG_ERR_3(BT_STS_INVALID_TYPE, property->property_uuid, property->attr_index, data_type);
                }
            }
            else if (property->property_uuid == NEAR_PROPERTY_UUID_HID_WORKING_STATE)
            {
                if (data_type == NEAR_PROPERTY_DATA_VALUE)
                {
                    near_hid_working_state_t *working_state = &curr_service->working_state;
                    if (is_read_req)
                    {
                        near_ssaps_write_response_data(read_req->ctx, (uint8_t *)working_state, sizeof(near_hid_working_state_t));
                        return true;
                    }
                    else
                    {
                        CO_LOG_INFO_3(BT_STS_WRITE_WORKING_STATE, svc->service_inst_id, write_req->value[0], write_req->value_len);
                        working_state->state = write_req->value[0];
                        return true;
                    }
                }
                else
                {
                    CO_LOG_ERR_3(BT_STS_INVALID_TYPE, property->property_uuid, property->attr_index, data_type);
                }
            }
            else
            {
                if (property->attr_index >= service_config->input_report_start_index &&
                    property->attr_index < service_config->output_report_start_index)
                {
                    if (data_type == NEAR_PROPERTY_CLIENT_CONFIG)
                    {
                        break;
                    }
                    return near_hid_receive_report_req(hid, curr_service, property, data_type, NEAR_HID_INPUT_REPORT_TYPE,
                        is_read_req ? read_req : NULL, is_read_req ? NULL : write_req);
                }

                if (property->attr_index >= service_config->output_report_start_index &&
                    property->attr_index < service_config->feature_report_start_index)
                {
                    return near_hid_receive_report_req(hid, curr_service, property, data_type, NEAR_HID_OUTPUT_REPORT_TYPE,
                        is_read_req ? read_req : NULL, is_read_req ? NULL : write_req);
                }

                if (property->attr_index >= service_config->feature_report_start_index &&
                    property->attr_index < service_config->feature_report_start_index + feature_report_count * ARRAY_SIZE(g_near_hid_feature_report_attr_list))
                {
                    return near_hid_receive_report_req(hid, curr_service, property, data_type, NEAR_HID_FEATURE_REPORT_TYPE,
                        is_read_req ? read_req : NULL, is_read_req ? NULL : write_req);
                }

                CO_LOG_ERR_2(BT_STS_INVALID_COUNT, property->property_uuid, property->attr_index);
            }
            break;
        }
        case NEAR_SERV_EVENT_RECV_NOTIFY_DONE:
        default:
        {
            break;
        }
    }

    return 0;
}

void near_hid_device_send_report(uint8_t service_inst_id, uint8_t report_id, const uint8_t *report, uint16_t data_len)
{
    near_hid_global_t *g = near_hid_global();
    near_hid_conn_item_t *conn = g->curr_conn_item;
    near_hid_service_t *service = NULL;
    const near_hid_service_config_t *service_config = NULL;
    near_hid_report_state_t *report_state = NULL;
    near_notify_by_attribute_t notify = {0};

    if (conn == NULL || report == NULL || data_len == 0)
    {
        CO_LOG_ERR_2(BT_STS_INVALID_PARAMS, conn, data_len);
        return;
    }

    if (bt_defer_curr_func_4(near_hid_device_send_report,
            bt_fixed_param(service_inst_id),
            bt_fixed_param(report_id),
            bt_alloc_param_size(report, data_len),
            bt_fixed_param(data_len)))
    {
        return;
    }

    service = near_hid_find_service(conn, NULL, service_inst_id);
    if (service == NULL)
    {
        CO_LOG_ERR_1(BT_STS_SERVICE_NOT_FOUND, service_inst_id);
        return;
    }

    report_state = near_hid_find_report_by_id(conn, service, NEAR_HID_INPUT_REPORT_TYPE, report_id);
    if (report_state == NULL)
    {
        CO_LOG_ERR_2(BT_STS_NOT_FOUND, service_inst_id, report_id);
        return;
    }

    if (report_state->report_data == NULL || report_state->report_data_len != data_len)
    {
        CO_LOG_ERR_4(BT_STS_INVALID_LENGTH, service_inst_id, report_id, data_len, report_state->report_data_len);
        return;
    }

    memcpy(report_state->report_data, report, data_len);

    service_config = service->service_config;
    notify.service = service_config->service_attribute;
    notify.service_inst_id = service_config->service_inst_id;
    notify.property_index = report_state->report_property_index;
    notify.value = report;
    notify.value_len = data_len;
    notify.force_send_value = false;

    near_ssaps_send_notification(near_conn_bf(conn->head.con_idx), false, &notify);
}

bt_status_t near_hid_device_send_sensor_report(const struct hid_sensor_report_t *report)
{
    near_hid_device_send_report(NEAR_HID_SERVICE_HEAD_TRACKER_SENSOR, HID_SENSOR_VALUE_INPUT_REPORT_ID,
        (uint8_t *)report, sizeof(struct hid_sensor_report_t));
    return BT_STS_SUCCESS;
}

bt_status_t near_hid_device_send_mouse_input_report(const hid_mouse_boot_input_report_t *report)
{
    near_hid_device_send_report(NEAR_HID_SERVICE_REPORT_MODE_MOUSE, HID_MOUSECLK_INPUT_REPORT_ID,
        (uint8_t *)report, sizeof(hid_mouse_boot_input_report_t));
    return BT_STS_SUCCESS;
}

bt_status_t near_hid_device_send_mouse_control_report(const hid_mousectl_report_t *report)
{
    near_hid_device_send_report(NEAR_HID_SERVICE_REPORT_MODE_MOUSE, HID_MOUSECTL_INPUT_REPORT_ID,
        (uint8_t *)report, sizeof(hid_mousectl_report_t));
    return BT_STS_SUCCESS;
}

bt_status_t near_hid_device_send_mediakey_report(const struct keyboard_control_key_t *report)
{
    near_hid_device_send_report(NEAR_HID_SERVICE_REPORT_MODE_KEYBOARD, HID_MEDIAKEY_INPUT_REPORT_ID,
        (uint8_t *)report, sizeof(struct keyboard_control_key_t));
    return BT_STS_SUCCESS;
}

void near_hid_device_init(void)
{
    near_hid_global_t *g = near_hid_global();
    near_attribute_t *service_attribute = NULL;
    near_hid_service_config_t *curr_service_config = NULL;
    near_svc_cfg_t svc_cfg;
    uint16_t service_count = 0;
    uint16_t service_header_attr_count = 0;
    uint16_t each_input_report_attr_count = 0;
    uint16_t each_output_report_attr_count = 0;
    uint16_t each_feature_report_attr_count = 0;
    uint16_t curr_attr_count = 0;
    uint16_t input_attr_count = 0;
    uint16_t output_attr_count = 0;
    uint16_t feature_attr_count = 0;
    uint16_t total_attr_count = 0;
    uint16_t report_count = 0;
    int i = 0;

    near_hid_service_config_t service_config[] = {
#ifdef HOGP_HEAD_TRACKER_PROTOCOL
        g_hid_head_tracker_config,
#endif
#if defined(HID_MOUSE)
        g_hid_report_mode_mouse_config,
#else
        g_hid_report_mode_keyboard_config,
#endif
    };

    service_count = ARRAY_SIZE(service_config);
    if (service_count > NEAR_HID_MAX_SERVICE_COUNT)
    {
        CO_LOG_ERR_2(BT_STS_REACH_UPPER_LIMIT, NEAR_HID_MAX_SERVICE_COUNT, service_count);
        return;
    }

    if (g->initialized)
    {
        return;
    }

    g->initialized = true;

    service_header_attr_count = ARRAY_SIZE(g_near_hid_service_header);
    each_input_report_attr_count = ARRAY_SIZE(g_near_hid_input_report_attr_list);
    each_output_report_attr_count = ARRAY_SIZE(g_near_hid_output_report_attr_list);
    each_feature_report_attr_count = ARRAY_SIZE(g_near_hid_feature_report_attr_list);

    g->service_count = service_count;

    for (; i < service_count; i += 1)
    {
        curr_service_config = g->service_config + i;
        *curr_service_config = service_config[i];

        curr_attr_count = 0;
        input_attr_count = curr_service_config->input_report.report_count * each_input_report_attr_count;
        output_attr_count = curr_service_config->output_report.report_count * each_output_report_attr_count;
        feature_attr_count = curr_service_config->feature_report.report_count * each_feature_report_attr_count;
        total_attr_count = service_header_attr_count + input_attr_count + output_attr_count + feature_attr_count;

        CO_LOG_INFO_4(NEAR_STS_INITIALIZE, ((service_count<<16)|i), curr_service_config->service_inst_id,
            (curr_service_config->input_report.report_count<<16)|curr_service_config->output_report.report_count,
            (curr_service_config->feature_report.report_count<<16)|total_attr_count);

        service_attribute = (near_attribute_t *)bes_bt_buf_malloc(sizeof(near_attribute_t) * total_attr_count); // dont free the service attribute
        if (service_attribute == NULL)
        {
            break;
        }

        curr_service_config->descriptor_format_index = NEAR_HID_DESCRIPTOR_FORMAT_PROPERTY_INDEX;
        curr_service_config->working_state_index = NEAR_HID_WORKING_STATE_PROPERTY_INDEX;
        memcpy(service_attribute+curr_attr_count, g_near_hid_service_header, sizeof(near_attribute_t) * service_header_attr_count);
        curr_attr_count += service_header_attr_count;

        curr_service_config->input_report_start_index = curr_attr_count;
        if (curr_service_config->input_report.report_count > NEAR_HID_EACH_REPORT_TYPE_MAX_NUM)
        {
            CO_LOG_ERR_2(BT_STS_INVALID_COUNT, NEAR_HID_EACH_REPORT_TYPE_MAX_NUM, curr_service_config->input_report.report_count);
            break;
        }
        for (report_count = 0; report_count < curr_service_config->input_report.report_count; report_count += 1)
        {
            memcpy(service_attribute+curr_attr_count, g_near_hid_input_report_attr_list, sizeof(near_attribute_t) * each_input_report_attr_count);
            curr_attr_count += each_input_report_attr_count;
        }

        curr_service_config->output_report_start_index = curr_attr_count;
        if (curr_service_config->output_report.report_count > NEAR_HID_EACH_REPORT_TYPE_MAX_NUM)
        {
            CO_LOG_ERR_2(BT_STS_INVALID_COUNT, NEAR_HID_EACH_REPORT_TYPE_MAX_NUM, curr_service_config->output_report.report_count);
            break;
        }
        for (report_count = 0; report_count < curr_service_config->output_report.report_count; report_count += 1)
        {
            memcpy(service_attribute+curr_attr_count, g_near_hid_output_report_attr_list, sizeof(near_attribute_t) * each_output_report_attr_count);
            curr_attr_count += each_output_report_attr_count;
        }

        curr_service_config->feature_report_start_index = curr_attr_count;
        if (curr_service_config->feature_report.report_count > NEAR_HID_EACH_REPORT_TYPE_MAX_NUM)
        {
            CO_LOG_ERR_2(BT_STS_INVALID_COUNT, NEAR_HID_EACH_REPORT_TYPE_MAX_NUM, curr_service_config->feature_report.report_count);
            break;
        }
        for (report_count = 0; report_count < curr_service_config->feature_report.report_count; report_count += 1)
        {
            memcpy(service_attribute+curr_attr_count, g_near_hid_feature_report_attr_list, sizeof(near_attribute_t) * each_feature_report_attr_count);
            curr_attr_count += each_feature_report_attr_count;
        }

        curr_service_config->service_attribute = service_attribute;

        memset(&svc_cfg, 0, sizeof(near_svc_cfg_t));
        svc_cfg.svc_size = sizeof(near_hid_conn_item_t);
        svc_cfg.dont_delay_report_conn_open = true;
        svc_cfg.service_inst_id = curr_service_config->service_inst_id;
        near_ssaps_register_service(service_attribute, total_attr_count, near_hid_server_callback, &svc_cfg);
    }
}

#endif /* NEAR_HID_DEVICE_SUPPORT */