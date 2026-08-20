/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifdef BLE_THROUGHPUT_TEST
#include <stdlib.h>
#include "plat_types.h"
#include "hal_trace.h"
#include "app_utils.h"
#include "bluetooth_bt_api.h"
#include "app_bt_func.h"
#include "nvrecord_ble.h"
#include "app_ble.h"
#include "gatt_i.h"
#include "gap_i.h"
#include "gap_service.h"
#include "l2cap_i.h"
#include "ble_throughput.h"
#include "bt_common_define.h"
#include "bes_gap_api.h"
#include "bthost_logger.h"

#define throughput_service_uuid 0x00, 0x00, 0x82, 0x6f, 0x63, 0x2e, 0x74, 0x6e, 0x69, 0x6f, 0x70, 0x6c, 0x65, 0x63, 0x78, 0x65
#define throughput_char_tx_uuid 0x02, 0x00, 0x82, 0x6f, 0x63, 0x2e, 0x74, 0x6e, 0x69, 0x6f, 0x70, 0x6c, 0x65, 0x63, 0x78, 0x65
#define throughput_char_rx_uuid 0x01, 0x00, 0x82, 0x6f, 0x63, 0x2e, 0x74, 0x6e, 0x69, 0x6f, 0x70, 0x6c, 0x65, 0x63, 0x78, 0x65

#define GATT_PREFERRED_MTU                      (65535)
#define GATT_PREFERRED_SDU_SIZE                 (g_throughput_acl_buffer_size * 4 + 2)
#define GATT_WRITE_DATA_LEN                     (GATT_PREFERRED_SDU_SIZE - 6 - 3)
#define THROUGHPUT_TEST_TARGET_DATA_ELN         (1024 * 1024 * 2)
#define THROUGHPUT_INTERVAL_MS                  (1000)
#define THROUGHPUT_SERVICE_UUID                 (0x187F)
#define THROUGHPUT_ATTR_HANDLE                  (0x7f04)
#define OP_THROUGHPUT_TEST_CONFIG               (0x8009)
#define OP_THROUGHPUT_TEST_DATA                 (0x800A)
#define OP_THROUGHPUT_TEST_DATA_ACK             (0x800B)
#define OP_THROUGHPUT_TEST_DONE                 (0x800C)
#define TX_ACL_SIZE_MAX                         (3500)
#define LE_HDT_PHY                              (0x01)
#define DEFAULT_ACL_SIZE                        (251)

typedef struct
{
    uint8_t     dataPattern;
    uint16_t    lastTimeInSecond;
    uint16_t    dataPacketSize;
    uint8_t     direction;
    uint8_t     responseModel;
    uint8_t     isToUseSpecificConnParameter;
    uint16_t    minConnIntervalInMs;
    uint16_t    maxConnIntervalInMs;
    uint8_t     reserve[4];
} __attribute__((__packed__)) THROUGHPUT_TEST_CONFIG_T;

static uint16_t max_tx_time_us = 8000;
static uint8_t g_prf_id = 2;
static bool g_throughput_test = 0;
static uint32_t g_throughput_test_data_len = 0;
static uint32_t g_throughput_test_laste_data_len = 0;
static uint32_t g_throughput_start_ticks = 0;
static uint16_t g_throughput_acl_buffer_size = HCI_LE_ACL_TX_DATA_SIZE;
static uint16_t g_throughput_acl_buffer_real_size = TX_ACL_SIZE_MAX;
static const uint8_t gatt_test_data[500] =
{
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
};

static const gap_update_params_t conn_param_update_default =
{
    .conn_interval_min_1_25ms = 8 * 5,
    .conn_interval_max_1_25ms = 8 * 7,
    .max_peripheral_latency = 0,
    .superv_timeout_10ms = 500,
    .min_ce_length_slots = 0,
    .max_ce_length_slots = 8,
};

static const gap_update_params_t conn_param_update_throughput =
{
    .conn_interval_min_1_25ms = 8,
    .conn_interval_max_1_25ms = 8,
    .max_peripheral_latency = 0,
    .superv_timeout_10ms = 500,
    .min_ce_length_slots = 0,
    .max_ce_length_slots = 8,
};

static osTimerId throughput_timer_id = NULL;

static void throughput_check_timeout_cb(void const *n);
osTimerDef(THROUPHPUT_TIMER, throughput_check_timeout_cb);

static uint8_t g_current_phy = 0; // 0-LE 1-HDT 2-HDT+
static uint8_t g_hdt_format = 0;
static uint8_t g_phy_bits = 0;
static uint8_t g_rate = 0;
static uint8_t g_rate_ind = 0;
static uint8_t g_hdt_plus_features_enable[5] = {0x01, 0x00, 0x00, 0x00, 0x00};
static uint8_t g_hdt_plus_features_disable[5] = {0x00, 0x00, 0x00, 0x00, 0x00};
static bool g_hdtplus_enable = false;

static void ble_throughput_custom_event_handle(custom_event_t *event, void *output);

GATT_DECL_PRI_SERVICE(g_ble_service, THROUGHPUT_SERVICE_UUID);

GATT_DECL_CHAR(g_ble_character_7f02,
               0xFFDF,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD,
               ATT_SEC_NONE);

GATT_DECL_CHAR(g_ble_char_long_value_7f04,
               0xFFE0,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD | GATT_NTF_PROP | GATT_IND_PROP,
               ATT_SEC_NONE);

GATT_DECL_DESCRIPTOR(g_ble_descriptor_7f05,
                     0x2970,
                     ATT_RD_PERM | ATT_WR_PERM);

GATT_DECL_CCCD_DESCRIPTOR(g_ble_char_cccd_7f06,
                          ATT_SEC_NONE);

GATT_DECL_CHAR(g_ble_mitm_auth_7f08,
               0xFFE1,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD | GATT_SIGNED_WR,
               ATT_RD_MITM_AUTH | ATT_WR_MITM_AUTH);

GATT_DECL_CHAR(g_ble_cannot_read_write_7f0a,
               0xFFE2,
               GATT_NO_PROP,
               ATT_SEC_NONE);

GATT_DECL_CHAR(g_ble_char_require_author_7f0c,
               0xFFE3,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD,
               ATT_RD_AUTHOR | ATT_WR_AUTHOR);

GATT_DECL_CHAR(g_ble_char_insuff_enc_key_7f0e,
               0xFFE4,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD,
               ATT_RD_ENC | ATT_WR_ENC);

GATT_DECL_CHAR(g_ble_char_invalid_offset_7f10,
               0xFFE5,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD,
               ATT_SEC_NONE);

GATT_DECL_CHAR(g_ble_char_fixed_size_7f12,
               0xFFE6,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD | GATT_NTF_PROP | GATT_IND_PROP,
               ATT_SEC_NONE);

GATT_DECL_CCCD_DESCRIPTOR(g_ble_fixed_char_cccd_7f13,
                          ATT_SEC_NONE);

GATT_DECL_128_LE_PRI_SERVICE(g_throughput_service,
                             throughput_service_uuid);

GATT_DECL_128_LE_CHAR(g_throughput_char_tx_a102,
                      throughput_char_tx_uuid,
                      GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD | GATT_NTF_PROP | GATT_IND_PROP,
                      ATT_RD_ENC);

GATT_DECL_128_LE_CHAR(g_throughput_char_rx_a104,
                      throughput_char_rx_uuid,
                      GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD | GATT_NTF_PROP | GATT_IND_PROP,
                      ATT_RD_ENC);

GATT_DECL_CCCD_DESCRIPTOR(g_throughput_desc_a105,
                          ATT_WR_ENC);

static const gatt_attribute_t g_ble_service_attr_list[] =
{
    /* Service */
    gatt_attribute(g_ble_service),
    /* Characteristics */
    gatt_attribute(g_ble_character_7f02),
    gatt_attribute(g_ble_char_long_value_7f04),
    gatt_attribute(g_ble_descriptor_7f05),
    gatt_attribute(g_ble_char_cccd_7f06),
    gatt_attribute(g_ble_mitm_auth_7f08),
    gatt_attribute(g_ble_cannot_read_write_7f0a),
    gatt_attribute(g_ble_char_require_author_7f0c),
    gatt_attribute(g_ble_char_insuff_enc_key_7f0e),
    gatt_attribute(g_ble_char_invalid_offset_7f10),
    gatt_attribute(g_ble_char_fixed_size_7f12),
    gatt_attribute(g_ble_fixed_char_cccd_7f13),
};

static const gatt_attribute_t g_throughput_attr_list[] =
{
    /* Service */
    gatt_attribute(g_throughput_service),
    /* Characteristics */
    gatt_attribute(g_throughput_char_tx_a102),
    /* Characteristics */
    gatt_attribute(g_throughput_char_rx_a104),
    gatt_attribute(g_throughput_desc_a105),
};

static gatt_write_opertation_t ble_throughput_write_req_opcode_2_write_op(uint8_t req_opcode)
{
    if (req_opcode == ATT_EXECUTE_WRITE_REQ)
    {
        return GATT_EXECUTE_WRITE_REQUEST;
    }
    else if (req_opcode == ATT_PREPARE_WRITE_REQ)
    {
        return GATT_PREPARE_WRITE_REQUEST;
    }
    else if (req_opcode == ATT_SIGNED_WRITE_CMD)
    {
        return GATT_SIGNED_WRITE_COMMAND;
    }
    else if (req_opcode == ATT_WRITE_CMD)
    {
        return GATT_WRITE_COMMAND;
    }
    else
    {
        return GATT_WRITE_REQUEST;
    }
}

static bool ble_gatt_client_cb(gatt_prf_t *prf, gatt_profile_event_t event_code, gatt_profile_callback_param_t param)
{
    custom_event_t cb_event = {0};

    switch (event_code)
    {
        case GATT_PROF_EVENT_SERVICE:
        {
            gatt_profile_service_t *p = param.service;
            gattc_discover_all_characters(prf, p->service);
        }
        break;
        case GATT_PROF_EVENT_CHARACTER:
        {
            gatt_profile_character_t *p = param.character;
            bool notify = (p->char_prop & GATT_NTF_PROP) ? true : false;
            bool indicate = (p->char_prop & GATT_IND_PROP) ? true : false;
            DEBUG_INFO(0, "GATTC char_prop %02x value_handle %04x", p->char_prop, p->char_value_handle);
            if (notify || indicate)
            {
                gattc_discover_descriptor_by_character(prf, p->character);
            }
        }
        break;
        case GATT_PROF_EVENT_DESCRIPTOR:
        {
            gatt_profile_descriptor_t *p = param.descriptor;
            uint16_t cccd_config = (p->char_prop & GATT_NTF_PROP) ? GATT_CCCD_SET_NOTIFICATION : 0;
            cccd_config |= (p->char_prop & GATT_IND_PROP) ? GATT_CCCD_SET_INDICATION : 0;
            DEBUG_INFO(0, "GATTC desc_uuid %04x desc_handle %04x", p->desc_uuid, p->desc_handle);
            if (cccd_config && p->desc_uuid == GATT_DESC_UUID_CHAR_CLIENT_CONFIG)
            {
                uint8_t data_le[2] = {CO_SPLIT_UINT16_LE(cccd_config)};
                gattc_write_descriptor_by_handle(prf, p->desc_handle, data_le, sizeof(uint16_t));
            }
        }
        break;
        case GATT_PROF_EVENT_MTU_CHANGED:
        {
            gatt_profile_param_t *p = param.mtu_changed;
            DEBUG_INFO(0, "GATTC changed mtu %04x", p->mtu);
        }
        break;
        case GATT_PROF_EVENT_CHAR_WRITE_RSP:
        {
            gatt_profile_char_write_rsp_t *p = param.char_write_rsp;

            if (p->req_opcode == ATT_WRITE_REQ)
            {
                cb_event.evt_type = CUSTOM_EVENT_GATTC_WRITE_RESPOND_EVENT;
                cb_event.conn_handle = p->conn->connhdl;
                cb_event.u.write_rsp.attr_handle = p->attr_handle;
                cb_event.u.write_rsp.status = p->error_code;
                cb_event.u.write_rsp.value_len = 0;
                cb_event.u.write_rsp.offset = 0;
                cb_event.u.write_rsp.value = NULL;
                cb_event.u.write_rsp.write_op = ble_throughput_write_req_opcode_2_write_op(p->req_opcode);
                ble_throughput_custom_event_handle(&cb_event, NULL);
            }
            else if (p->req_opcode == ATT_WRITE_CMD)
            {
                cb_event.evt_type = CUSTOM_EVENT_GATTC_WRITE_CMD_TX_DONE;
                cb_event.conn_handle = p->conn->connhdl;
                ble_throughput_custom_event_handle(&cb_event, NULL);
            }
            else if (p->req_opcode == ATT_PREPARE_WRITE_REQ)
            {
                cb_event.evt_type = CUSTOM_EVENT_GATTC_WRITE_RESPOND_EVENT;
                cb_event.conn_handle = p->conn->connhdl;
                cb_event.u.write_rsp.attr_handle = p->attr_handle;
                cb_event.u.write_rsp.status = p->error_code;
                cb_event.u.write_rsp.value_len = p->value_write_len;
                cb_event.u.write_rsp.offset = p->value_offset;
                cb_event.u.write_rsp.value = p->value_write;
                cb_event.u.write_rsp.write_op = GATT_PREPARE_WRITE_REQUEST;
                ble_throughput_custom_event_handle(&cb_event, NULL);
            }
        }
        break;
        case GATT_PROF_EVENT_DESC_WRITE_RSP:
        {
            gatt_profile_desc_write_rsp_t *p = param.desc_write_rsp;

            if (p->req_opcode == ATT_WRITE_REQ)
            {
                cb_event.evt_type = CUSTOM_EVENT_GATTC_WRITE_RESPOND_EVENT;
                cb_event.conn_handle = p->conn->connhdl;
                cb_event.u.write_rsp.attr_handle = p->attr_handle;
                cb_event.u.write_rsp.status = p->error_code;
                cb_event.u.write_rsp.value_len = 0;
                cb_event.u.write_rsp.offset = 0;
                cb_event.u.write_rsp.value = NULL;
                cb_event.u.write_rsp.write_op = ble_throughput_write_req_opcode_2_write_op(p->req_opcode);
                ble_throughput_custom_event_handle(&cb_event, NULL);
            }
            else if (p->req_opcode == ATT_WRITE_CMD)
            {
                cb_event.evt_type = CUSTOM_EVENT_GATTC_WRITE_CMD_TX_DONE;
                cb_event.conn_handle = p->conn->connhdl;
                ble_throughput_custom_event_handle(&cb_event, NULL);
            }
        }
        break;
        case GATT_PROF_EVENT_WRITE_EXEC_RSP:
        {
            gatt_profile_write_exec_rsp_t *p = param.write_exec_rsp;

            cb_event.evt_type = CUSTOM_EVENT_GATTC_WRITE_RESPOND_EVENT;
            cb_event.conn_handle = p->conn->connhdl;
            cb_event.u.write_rsp.attr_handle = p->character->char_value_handle;
            cb_event.u.write_rsp.status = p->error_code;

            cb_event.u.write_rsp.value_len = 0;
            cb_event.u.write_rsp.offset = 0;
            cb_event.u.write_rsp.value = NULL;
            cb_event.u.write_rsp.write_op = GATT_EXECUTE_WRITE_REQUEST;
            ble_throughput_custom_event_handle(&cb_event, NULL);
        }
        break;
        case GATT_PROF_EVENT_NOTIFY:
        {
        } break;
        default:
            break;
    }

    return true;
}

static bool ble_gatt_server_cb(gatt_svc_t *svc, gatt_server_event_t event_code, gatt_server_callback_param_t param)
{
    static uint8_t long_value[32] = {0};
    custom_event_t cb_event;

    switch (event_code)
    {
        case GATT_SERV_EVENT_DESC_READ:
        {
            gatt_server_desc_read_t *desc_read = param.desc_read;
            if ((uint8_t *)desc_read->desc_attr->attr_data == g_ble_descriptor_7f05)
            {
                uint8_t long_data_len = 32;
                if (desc_read->value_offset <= 32)
                {
                    gatts_send_read_rsp(desc_read->conn->connhdl, desc_read->token, 0, long_value + desc_read->value_offset, long_data_len - desc_read->value_offset);
                    return true;
                }
                else
                {
                    desc_read->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                    return false;
                }
            }
            return false;
        }
        break;
        case GATT_SERV_EVENT_DESC_WRITE:
        {
            gatt_server_desc_write_t *desc_write = param.desc_write;

            cb_event.evt_type = CUSTOM_EVENT_GATTS_WRITE_EVENT;
            cb_event.conn_handle = desc_write->conn->connhdl;
            cb_event.u.write.attr_handle = gatts_get_char_value_handle(desc_write->service, 0, desc_write->character, 0) + 1;
            cb_event.u.write.value_len = desc_write->value_len;
            cb_event.u.write.offset = desc_write->value_offset;
            cb_event.u.write.value = desc_write->value;
            cb_event.u.write.write_op = ble_throughput_write_req_opcode_2_write_op(desc_write->req_opcode);
            ble_throughput_custom_event_handle(&cb_event, NULL);

            if ((uint8_t *)desc_write->desc_attr->attr_data == g_ble_descriptor_7f05)
            {
                if (desc_write->value_offset <= 32)
                {
                    if (desc_write->value_offset + desc_write->value_len > 32)
                    {
                        desc_write->rsp_error_code = ATT_ERROR_INVALID_ATTR_VALUE_LEN;
                        return false;
                    }
                    memcpy(long_value + desc_write->value_offset, desc_write->value, desc_write->value_len);
                }
                else
                {
                    desc_write->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                    return false;
                }
                return true;
            }
            return false;
        }
        break;
        case GATT_SERV_EVENT_CHAR_READ:
        {
            gatt_server_char_read_t *char_read = param.char_read;
            if (char_read->character == g_ble_character_7f02)
            {
                uint8_t long_data_len = 22; // MTU-1
                if (char_read->value_offset <= 22)
                {
                    gatts_send_read_rsp(char_read->conn->connhdl, char_read->token, 0, long_value + char_read->value_offset, long_data_len - char_read->value_offset);
                    return true;
                }
                else
                {
                    char_read->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                    return false;
                }
            }
            else if (char_read->character == g_ble_char_long_value_7f04)
            {
                uint8_t long_data_len = 255;
                if (char_read->value_offset <= 255)
                {
                    gatts_send_read_rsp(char_read->conn->connhdl, char_read->token, 0, long_value + char_read->value_offset, long_data_len - char_read->value_offset);
                    return true;
                }
                else
                {
                    char_read->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                    return false;
                }
            }
            else if (char_read->character == g_ble_mitm_auth_7f08)
            {
                uint8_t data[2] = {0xAA, 0xBB};
                gatts_send_read_rsp(char_read->conn->connhdl, char_read->token, 0, data, sizeof(data));
                return true;
            }
            else if (char_read->character == g_ble_char_require_author_7f0c)
            {
                char_read->rsp_error_code = ATT_ERROR_INSUFF_AUTHOR;
                return false;
            }
            else if (char_read->character == g_ble_char_insuff_enc_key_7f0e)
            {
                char_read->rsp_error_code = ATT_ERROR_ENC_KEY_TOO_SHORT;
                return false;
            }
            else if (char_read->character == g_ble_char_invalid_offset_7f10)
            {
                char_read->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                return false;
            }
            else if (char_read->character == g_ble_char_fixed_size_7f12)
            {
                uint8_t long_data_len = 10; // < MTU-3
                if (char_read->value_offset <= 10)
                {
                    gatts_send_read_rsp(char_read->conn->connhdl, char_read->token, 0, long_value + char_read->value_offset, long_data_len - char_read->value_offset);
                    return true;
                }
                else
                {
                    char_read->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                    return false;
                }
            }
        }
        break;
        case GATT_SERV_EVENT_CHAR_WRITE:
        {
            gatt_server_char_write_t *char_write = param.char_write;

            cb_event.evt_type = CUSTOM_EVENT_GATTS_WRITE_EVENT;
            cb_event.conn_handle = char_write->conn->connhdl;
            cb_event.u.write.attr_handle = gatts_get_char_value_handle(char_write->service, 0, char_write->character, 0);
            if (char_write->req_opcode == ATT_EXECUTE_WRITE_REQ)
            {
                cb_event.u.write.value_len = 0;
                cb_event.u.write.offset = 0;
                cb_event.u.write.value = NULL;
            }
            else
            {
                cb_event.u.write.value_len = char_write->value_len;
                cb_event.u.write.offset = char_write->value_offset;
                cb_event.u.write.value = char_write->value;
            }
            cb_event.u.write.write_op = ble_throughput_write_req_opcode_2_write_op(char_write->req_opcode);
            ble_throughput_custom_event_handle(&cb_event, NULL);

            if (char_write->character == g_ble_character_7f02)
            {
                if (char_write->value_offset <= 22) // MTU-1
                {
                    if (char_write->value_offset + char_write->value_len > 22)
                    {
                        char_write->rsp_error_code = ATT_ERROR_INVALID_ATTR_VALUE_LEN;
                        return false;
                    }
                    memcpy(long_value + char_write->value_offset, char_write->value, char_write->value_len);
                }
                else
                {
                    char_write->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                    return false;
                }
                return true;
            }
            else if (char_write->character == g_ble_char_long_value_7f04)
            {
                if (char_write->value_offset <= 255)
                {
                    if (char_write->value_offset + char_write->value_len > 255)
                    {
                        char_write->rsp_error_code = ATT_ERROR_INVALID_ATTR_VALUE_LEN;
                        return false;
                    }
                    if (char_write->value_offset + char_write->value_len <= sizeof(long_value))
                    {
                        memcpy(long_value + char_write->value_offset, char_write->value, char_write->value_len);
                    }
                }
                else
                {
                    char_write->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                    return false;
                }
                return true;
            }
            else if (char_write->character == g_ble_mitm_auth_7f08)
            {
                return true;
            }
            else if (char_write->character == g_ble_char_require_author_7f0c)
            {
                char_write->rsp_error_code = ATT_ERROR_INSUFF_AUTHOR;
                return false;
            }
            else if (char_write->character == g_ble_char_insuff_enc_key_7f0e)
            {
                char_write->rsp_error_code = ATT_ERROR_ENC_KEY_TOO_SHORT;
                return false;
            }
            else if (char_write->character == g_ble_char_invalid_offset_7f10)
            {
                char_write->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                return false;
            }
            else if (char_write->character == g_ble_char_fixed_size_7f12)
            {
                if (char_write->value_offset <= 10) // < MTU-3
                {
                    if (char_write->value_offset + char_write->value_len > 10)
                    {
                        char_write->rsp_error_code = ATT_ERROR_INVALID_ATTR_VALUE_LEN;
                        return false;
                    }
                    memcpy(long_value + char_write->value_offset, char_write->value, char_write->value_len);
                }
                else
                {
                    char_write->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                    return false;
                }
                return true;
            }
            else if (char_write->character == g_throughput_char_tx_a102)
            {
                return true;
            }
            else if (char_write->character == g_throughput_char_rx_a104)
            {
                return true;
            }
        }
        break;
        case GATT_SERV_EVENT_MTU_CHANGED:
        {
            gatt_server_mtu_changed_t *mtu = param.mtu_changed;
            DEBUG_INFO(0, "GATTS mtu exchanged mtu %04x", mtu->mtu);
        }
        break;
        case GATT_SERV_EVENT_NTF_TX_DONE:
        {
            gatt_server_indicate_cfm_t *p = param.confirm;
            cb_event.evt_type = CUSTOM_EVENT_GATTS_NOTIFICATION_TX_DONE_EVENT;
            cb_event.conn_handle = p->conn->connhdl;
            ble_throughput_custom_event_handle(&cb_event, NULL);
        }
        break;
        default:
            break;
    }
    return 0;
}

static void throughput_check_timeout_cb(void const *n)
{
    uint32_t data_len = g_throughput_test_data_len - g_throughput_test_laste_data_len;
    uint32_t throughtput_kbps = data_len * 8 / THROUGHPUT_INTERVAL_MS;
    DEBUG_INFO(0, "Throughput %d kbps", throughtput_kbps);
    g_throughput_test_laste_data_len = g_throughput_test_data_len;
}

static void throughput_check_start(void)
{
    if (throughput_timer_id == NULL)
    {
        throughput_timer_id = osTimerCreate(osTimer(THROUPHPUT_TIMER), osTimerPeriodic, NULL);
    }

    g_throughput_test = true;
    g_throughput_test_data_len = 0;
    g_throughput_test_laste_data_len = 0;
    g_throughput_start_ticks = osKernelGetTickCount();

    osTimerStop(throughput_timer_id);
    osTimerStart(throughput_timer_id, THROUGHPUT_INTERVAL_MS);
}

static const char* throughput_phy_to_str(uint8_t phy)
{
    switch (phy)
    {
        case BLE_THROUGHPUT_PHY_GFSK: return "[GFSK]";
        case BLE_THROUGHPUT_PHY_HDT: return "[HDT]";
        case BLE_THROUGHPUT_PHY_HDTPLUS: return "[HDTPLUS]";
        default: break;
    }

    return "[N/A]";
}

static const char* throughput_rate_to_str(uint8_t rate)
{
    switch (rate)
    {
        case BLE_THROUGHPUT_RATE_1M: return "[LE1M]";
        case BLE_THROUGHPUT_RATE_2M: return "[LE2M]";
        case BLE_THROUGHPUT_RATE_HDT2: return "[HDT2M]";
        case BLE_THROUGHPUT_RATE_HDT3: return "[HDT3M]";
        case BLE_THROUGHPUT_RATE_HDT4: return "[HDT4M]";
        case BLE_THROUGHPUT_RATE_HDT7_5: return "[HDT7.5M]";
        case BLE_THROUGHPUT_RATE_HDTP_4: return "[HDTP4M]";
        case BLE_THROUGHPUT_RATE_HDTP_6: return "[HDTP6M]";
        case BLE_THROUGHPUT_RATE_HDTP_8: return "[HDTP8M]";
        case BLE_THROUGHPUT_RATE_HDTP_12: return "[HDTP12M]";
        case BLE_THROUGHPUT_RATE_HDTP_15: return "[HDTP15M]";
        default: break;
    }

    return "[N/A]";
}

static const char* throughput_format_to_str(uint8_t format)
{
    switch (format)
    {
        case 0: return "[format-1]";
        case 1: return "[format-0]";
        case 2: return "[format-1]";
        default: break;
    }

    return "[N/A]";
}

static void throughput_check_stop(void)
{
    if (throughput_timer_id != NULL)
    {
        g_throughput_test = false;
        g_throughput_test_data_len = 0;
        g_throughput_test_laste_data_len = 0;
        osTimerStop(throughput_timer_id);
    }
}

static void host_throughput_test_stop(void)
{
    uint32_t interval = osKernelGetTickCount() - g_throughput_start_ticks;
    uint32_t avg_throuphput = g_throughput_test_data_len * 8 / interval;
    DEBUG_INFO(0, "[interval] %d [tx_size] %d %s %s %s",
                    conn_param_update_throughput.conn_interval_min_1_25ms,
                    g_throughput_acl_buffer_size,
                    throughput_phy_to_str(g_current_phy),
                    throughput_rate_to_str(g_rate),
                    throughput_format_to_str(g_hdt_format));
    DEBUG_INFO(0, "avg:%d kbps, GATT throughput test exit", avg_throuphput);
    throughput_check_stop();
    app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_32K);
}

static void gattc_receive_write_rsp_event_handler(uint16_t conn_hdl, gatt_write_rsp_t *write_rsp)
{
    const char *str = "";
    switch (write_rsp->write_op)
    {
        case GATT_WRITE_REQUEST:
            str = "GATT_WRITE_RSP";
            break;
        case GATT_PREPARE_WRITE_REQUEST:
            str = "GATT_PREPARE_WRITE_RSP";
            break;
        case GATT_EXECUTE_WRITE_REQUEST:
            str = "GATT_EXECUTE_WRITE_RSP";
            break;
        default:
            break;
    }
    DEBUG_INFO(0, "%s conn_hdl:%d attr_handle:%x status:%x offset:%x",
               str, conn_hdl, write_rsp->attr_handle, write_rsp->status, write_rsp->offset);
    if (g_throughput_test && write_rsp->attr_handle == THROUGHPUT_ATTR_HANDLE)
    {
        g_throughput_test_data_len += GATT_WRITE_DATA_LEN;
        if (g_throughput_test_data_len >= THROUGHPUT_TEST_TARGET_DATA_ELN)
        {
            host_throughput_test_stop();
        }
        else
        {
            gatt_write_data_t write_data;
            write_data.write_op = GATT_WRITE_REQUEST;
            write_data.write_flag = GATT_EXECUTE_WRITE;
            write_data.attr_handle = write_rsp->attr_handle;
            write_data.offset = 0;
            write_data.len = GATT_WRITE_DATA_LEN;
            write_data.data = gatt_test_data;
            ble_throughput_gattc_write(g_prf_id, conn_hdl, &write_data);
        }
    }
}

static void gattc_receive_write_cmd_cmpl_handler(uint16_t conn_hdl)
{
    if (g_throughput_test)
    {
        g_throughput_test_data_len += GATT_WRITE_DATA_LEN;
        if (g_throughput_test_data_len >= THROUGHPUT_TEST_TARGET_DATA_ELN)
        {
            DEBUG_INFO(0, "host_throughput_test_stop");
            host_throughput_test_stop();
        }
        else
        {
            gatt_write_data_t write_data;
            write_data.write_op = GATT_WRITE_COMMAND;
            write_data.write_flag = GATT_EXECUTE_WRITE;
            write_data.attr_handle = THROUGHPUT_ATTR_HANDLE;
            write_data.offset = 0;
            write_data.len = GATT_WRITE_DATA_LEN;
            write_data.data = gatt_test_data;
            uint16_t status = ble_throughput_gattc_write(g_prf_id, conn_hdl, &write_data);
            if (status != BT_STS_SUCCESS)
            {
                DEBUG_INFO(0, "ble_throughput_gattc_write failed status %d", status);
            }
        }
    }
}

static void gatts_receive_notification_cmpl_handler(uint16_t conn_hdl)
{
    if (g_throughput_test)
    {
        g_throughput_test_data_len += GATT_WRITE_DATA_LEN;
        if (g_throughput_test_data_len >= THROUGHPUT_TEST_TARGET_DATA_ELN)
        {
            host_throughput_test_stop();
        }
        else
        {
            gatt_char_notify_by_handle_t notify;
            notify.char_value_handle = THROUGHPUT_ATTR_HANDLE;
            notify.value_len = GATT_WRITE_DATA_LEN;
            notify.value = gatt_test_data;
            ble_throughput_gatts_send_notification_by_handle(conn_hdl, &notify);
        }
    }
}

static void gattc_receive_write_event_handler(uint16_t conn_hdl, gatt_write_t *write)
{
    if (!write->value_len)
    {
        return;
    }

    uint16_t op_code = *(uint16_t *)write->value;
    uint16_t payload_len = *(uint16_t *)(write->value + sizeof(op_code));
    if (0xa102 == write->attr_handle)
    {
        if (OP_THROUGHPUT_TEST_CONFIG == op_code)
        {
            gatt_char_notify_by_handle_t param;
            THROUGHPUT_TEST_CONFIG_T *cfg = NULL;

            param.char_value_handle = 0xa104;
            param.value_len = write->value_len;
            param.value = write->value;

            cfg = (THROUGHPUT_TEST_CONFIG_T *)(param.value + sizeof(op_code) + sizeof(payload_len));
            cfg->dataPacketSize = MIN(cfg->dataPacketSize, GATT_WRITE_DATA_LEN);

            ble_throughput_gatts_send_notification_by_handle(conn_hdl, &param);
            app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_104M);
        }
        else if (OP_THROUGHPUT_TEST_DONE == op_code)
        {
            app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_32K);
        }
    }
}

static void ble_throughput_global_handler_ind(ble_event_t *event, void *output)
{
    uint32_t event_code = event->evt_type;
    uint16_t connhdl = 0;

    switch (event_code)
    {
        case BLE_CONN_PARAM_UPDATE_SUCCESSFUL_EVENT:
        {
            connhdl = app_ble_get_conhdl_from_conidx(event->p.conn_param_update_successful_handled.conidx);
            DEBUG_INFO(0, "conn param update connhdl:%x connInterval:%x latency:%x superv_timeout:%x",
                       connhdl, event->p.conn_param_update_successful_handled.con_interval,
                       event->p.conn_param_update_successful_handled.con_latency,
                       event->p.conn_param_update_successful_handled.sup_to);
        }
        break;
        case BLE_CONN_PARAM_UPDATE_FAILED_EVENT:
        {
            DEBUG_INFO(0, "connect update error %x", event->p.conn_param_update_failed_handled.err_code);
        }
        break;
        case BLE_DATA_LEN_UPDATE_COMPLETE_EVENT:
        {
            connhdl = app_ble_get_conhdl_from_conidx(event->p.data_length_updated.conidx);
            DEBUG_INFO(0, "data len update connhdl:%x tx_rx_octets:%x-%x tx_rx_time:%x-%x",
                       connhdl, event->p.data_length_updated.tx_octets, event->p.data_length_updated.rx_octets,
                       event->p.data_length_updated.tx_time, event->p.data_length_updated.rx_time);
        }
        break;
        case BLE_DISCONNECT_EVENT:
        {
            connhdl = app_ble_get_conhdl_from_conidx(event->p.disconnect_handled.conidx);
            DEBUG_INFO(0, "disconnect connhdl:%x reason:%x", connhdl, event->p.disconnect_handled.errCode);
            throughput_check_stop();
        }
        break;
        case BLE_PHY_UPDATE_COMPLETE_EVENT:
        {
            connhdl = app_ble_get_conhdl_from_conidx(event->p.conn_phy_updated.conidx);
            DEBUG_INFO(0, "phy update cmpl connhdl:%x status:%x phy:%x-%x",
                       connhdl, event->p.conn_phy_updated.status, event->p.conn_phy_updated.tx_phy, event->p.conn_phy_updated.rx_phy);
        }
        break;
        case BLE_MTU_EXCHANGE_REQ_EVENT:
        {
            DEBUG_INFO(0, "conn_hdl:%d mtu:%d", connhdl, event->p.mtu_exchange_req.peer_mtu);
            connhdl = app_ble_get_conhdl_from_conidx(event->p.mtu_exchange_req.conidx);
            ble_throughput_gatts_mtu_exchange_reply(connhdl, GATT_PREFERRED_MTU);
        }
        break;
        default:
            return;
    }
}

static void ble_throughput_custom_event_handle(custom_event_t *event, void *output)
{
    uint32_t event_code = event->evt_type;

    switch (event_code)
    {
        case CUSTOM_EVENT_GATTC_NOTIFICATION_EVENT:
        {
        } break;
        case CUSTOM_EVENT_GATTS_WRITE_EVENT:
        {
            gattc_receive_write_event_handler(event->conn_handle, &event->u.write);
        }
        break;
        case CUSTOM_EVENT_GATTC_WRITE_RESPOND_EVENT:
        {
            gattc_receive_write_rsp_event_handler(event->conn_handle, &event->u.write_rsp);
        }
        break;
        case CUSTOM_EVENT_GATTS_NOTIFICATION_TX_DONE_EVENT:
        {
            gatts_receive_notification_cmpl_handler(event->conn_handle);
        }
        break;
        case CUSTOM_EVENT_GATTC_WRITE_CMD_TX_DONE:
        {
            gattc_receive_write_cmd_cmpl_handler(event->conn_handle);
        }
        break;
        default:
            return;
    }
}

static void ble_throughput_vendor_event_handler(const ble_gap_evt_packet_t *pkt);
void ble_throughput_init(void)
{
    app_ble_core_register_global_handler_ind(ble_throughput_global_handler_ind);
    ble_throughput_gattc_add_profile(ble_gatt_client_cb, NULL);
    gatts_cfg_t cfg = {0};
    uint16_t attr_cnt = 0;

    cfg.eatt_preferred = true;
    attr_cnt = ARRAY_SIZE(g_ble_service_attr_list);
    ble_throughput_gatts_add_service(g_ble_service_attr_list, attr_cnt, ble_gatt_server_cb, &cfg);
    attr_cnt = ARRAY_SIZE(g_throughput_attr_list);
    ble_throughput_gatts_add_service(g_throughput_attr_list, attr_cnt, ble_gatt_server_cb, &cfg);

    app_ble_register_user_gap_event_report(ble_throughput_vendor_event_handler);
}

POSSIBLY_UNUSED static bool ble_scan_bdaddr_from_string(const char *param, uint32_t len, ble_bdaddr_t *out_addr)
{
    int bytes[7] = {0};

    int ret = sscanf(param, "%x:%x:%x:%x:%x:%x:%x",
                     &bytes[0], &bytes[1], &bytes[2], &bytes[3], &bytes[4], &bytes[5], &bytes[6]);

    if (7 != ret)
    {
        DEBUG_INFO(0, "%s sscanf=%d", __func__, ret);
        return false;
    }

    out_addr->addr_type = (uint8_t)(bytes[0] & 0x0f);

    for (uint32_t index = 1; index < 7; index++)
    {
        out_addr->addr[index - 1] = (uint8_t)(bytes[index] & 0xff);
    }

    return true;
}

POSSIBLY_UNUSED static void gap_update_conn_param_test(int argc, char *argv[])
{
    uint32_t connhdl = 0;
    gap_update_params_t param = conn_param_update_default;
    uint32_t slave_latency = 0;
    uint32_t connIntervalMs = 0;
    uint16_t len = 0;

    if (argc != 2)
    {
        DEBUG_INFO(0, "param num:%d should be 2", argc);
        return;
    }
    len = sscanf(argv[1], "%d:%d:%d", &connhdl, &connIntervalMs, &slave_latency);
    if (len != 3)
    {
        DEBUG_INFO(0, "wrong len %d", len);
        return;
    }

    param.conn_interval_min_1_25ms = (uint16_t)(connIntervalMs / 1.25);
    param.conn_interval_max_1_25ms = param.conn_interval_min_1_25ms;
    param.max_peripheral_latency = slave_latency;

    DEBUG_INFO(0, "update conn param connhdl:%x connInterval:%x latency:%x",
               connhdl, param.conn_interval_min_1_25ms, param.max_peripheral_latency);

    gap_update_le_conn_parameters((uint16_t)connhdl, &param);
}

POSSIBLY_UNUSED static void gattc_exchange_mtu_req_test(int argc, char *argv[])
{
    uint32_t connhdl = 0;
    uint32_t mtu = 0;
    uint16_t len = 0;

    if (argc != 2)
    {
        DEBUG_INFO(0, "param num:%d should be 2", argc);
        return;
    }
    len = sscanf(argv[1], "%d:%d", &connhdl, &mtu);
    if (len != 2)
    {
        DEBUG_INFO(0, "wrong len %d", len);
        return;
    }

    DEBUG_INFO(0, "exchange mtu req connhdl:%x mtu:%x", connhdl, mtu);

    ble_throughput_client_gatt_mtu_exchange_and_basic_svc_discovery((uint16_t)connhdl, (uint16_t)mtu);
}

POSSIBLY_UNUSED static void gatts_exchange_mtu_rsp_test(int argc, char *argv[])
{
    uint32_t connhdl = 0;
    uint32_t mtu = 0;
    uint16_t len = 0;

    if (argc != 2)
    {
        DEBUG_INFO(0, "param num:%d should be 2", argc);
        return;
    }
    len = sscanf(argv[1], "%d:%d", &connhdl, &mtu);
    if (len != 2)
    {
        DEBUG_INFO(0, "wrong len %d", len);
        return;
    }

    DEBUG_INFO(0, "exchange mtu rsp connhdl:%x mtu:%x", connhdl, mtu);

    ble_throughput_gatts_mtu_exchange_reply((uint16_t)connhdl, (uint16_t)mtu);
}

POSSIBLY_UNUSED static void gattc_write_test(int argc, char *argv[])
{
    uint32_t connhdl = 0;
    gatt_write_data_t write_data;
    uint32_t att_hdl = 0;
    uint32_t write_op = 0;
    uint32_t write_flag = 0;
    uint32_t data_len = 0;
    uint16_t len = 0;

    if (argc != 2)
    {
        DEBUG_INFO(0, "param num:%d should be 2", argc);
        return;
    }
    len = sscanf(argv[1], "%x:%x:%x:%x:%x", &connhdl, &att_hdl, &write_op, &write_flag, &data_len);
    if (len != 5)
    {
        DEBUG_INFO(0, "wrong len %d", len);
        return;
    }
    if (write_op > GATT_EXECUTE_WRITE_REQUEST || write_flag > GATT_EXECUTE_WRITE)
    {
        DEBUG_INFO(0, "input error write_op:%x write_flag:%x", write_op, write_flag);
        return;
    }
    if (data_len >= GATT_PREFERRED_SDU_SIZE)
    {
        DEBUG_INFO(0, "input len:%x error", data_len);
        return;
    }

    write_data.write_op = (gatt_write_opertation_t)write_op;
    write_data.write_flag = (gatt_write_flag_t)write_flag;
    write_data.attr_handle = (uint16_t)att_hdl;
    write_data.offset = 0;
    write_data.len = data_len;
    write_data.data = gatt_test_data;

    DEBUG_INFO(0, "gattc write connhdl:%x att_hdl:%x write_op:%x write_flag:%x len:0x%x",
               connhdl, att_hdl, write_op, write_flag, data_len);
    DUMP8("%02x ", gatt_test_data, data_len);

    ble_throughput_gattc_write(g_prf_id, (uint16_t)connhdl, &write_data);
}

POSSIBLY_UNUSED static void gatts_notify_test(int argc, char *argv[])
{
    uint32_t connhdl = 0;
    gatt_char_notify_by_handle_t notify;
    uint32_t att_hdl = 0;
    uint32_t value_len = 0;
    uint16_t len = 0;

    if (argc != 2)
    {
        DEBUG_INFO(0, "param num:%d should be 2", argc);
        return;
    }
    len = sscanf(argv[1], "%x:%x:%x", &connhdl, &att_hdl, &value_len);
    if (len != 3)
    {
        DEBUG_INFO(0, "wrong len %d", len);
        return;
    }
    if (value_len >= GATT_PREFERRED_SDU_SIZE)
    {
        DEBUG_INFO(0, "input len:%x error", value_len);
        return;
    }

    notify.char_value_handle = (uint16_t)att_hdl;
    notify.value_len = value_len;
    notify.value = gatt_test_data;

    DEBUG_INFO(0, "gatts notify connhdl:%x att_hdl:%x len:0x%x", connhdl, att_hdl, value_len);
    DUMP8("%02x ", gatt_test_data, value_len);

    ble_throughput_gatts_send_notification_by_handle((uint16_t)connhdl, &notify);
}

POSSIBLY_UNUSED static void gattc_discover_service_test(int argc, char *argv[])
{
    uint32_t connhdl = 0;
    uint32_t svc_uuid = 0;
    uint16_t len = 0;

    if (argc != 2)
    {
        DEBUG_INFO(0, "param num:%d should be 2", argc);
        return;
    }
    len = sscanf(argv[1], "%x:%x", &connhdl, &svc_uuid);
    if (len != 2)
    {
        DEBUG_INFO(0, "wrong len %d", len);
        return;
    }

    DEBUG_INFO(0, "svc disc connhdl:%x uuid:%x", connhdl, svc_uuid);

    ble_throughput_gattc_discover_service(g_prf_id, connhdl, svc_uuid);
}

POSSIBLY_UNUSED static void gatt_throughput_test(int argc, char *argv[])
{
    uint32_t connhdl = 0;
    gatt_write_data_t write_data;
    uint32_t att_hdl = 0;
    uint32_t write_op = 0;
    uint32_t start = 0;
    uint16_t len = 0;

    if (argc != 2)
    {
        DEBUG_INFO(0, "param num:%d should be 2", argc);
        return;
    }

    len = sscanf(argv[1], "%x:%x:%x:%x", &connhdl, &att_hdl, &write_op, &start);
    if (len != 4)
    {
        DEBUG_INFO(0, "wrong len %d", len);
        return;
    }
    if (!start)
    {
        throughput_check_stop();
        app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_32K);
    }
    else
    {
        if (write_op == 0xFF)
        {
            gatt_char_notify_by_handle_t notify;
            notify.char_value_handle = (uint16_t)att_hdl;
            notify.value_len = GATT_WRITE_DATA_LEN;
            notify.value = gatt_test_data;

            DEBUG_INFO(0, "gatts notify throughput test connhdl:%x att_hdl:%x", connhdl, att_hdl);
            ble_throughput_gatts_send_notification_by_handle((uint16_t)connhdl, &notify);
        }
        else
        {
            write_data.write_op = write_op;
            write_data.write_flag = GATT_EXECUTE_WRITE;
            write_data.attr_handle = (uint16_t)att_hdl;
            write_data.offset = 0;
            write_data.len = GATT_WRITE_DATA_LEN;
            write_data.data = gatt_test_data;

            DEBUG_INFO(0, "gattc write throughput test connhdl:%x att_hdl:%x", connhdl, att_hdl);
            ble_throughput_gattc_write(g_prf_id, (uint16_t)connhdl, &write_data);
        }

        throughput_check_start();
        app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_208M);
    }
}

void ble_throughput_gattc_discover_service_test(uint32_t connhdl, uint32_t svc_uuid)
{
    DEBUG_INFO(0, "svc disc connhdl:%x uuid:%x", connhdl, svc_uuid);
    ble_throughput_gattc_discover_service(g_prf_id, connhdl, svc_uuid);
}

void ble_throughput_gatt_throughput_test(uint32_t connhdl, uint32_t att_hdl, uint32_t write_op, uint32_t start)
{
    gatt_write_data_t write_data;

    DEBUG_INFO(0, "connhdl:%x att_hdl:%x write_op:%x start:%d", connhdl, att_hdl, write_op, start);

    if (!start)
    {
        throughput_check_stop();
        app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_32K);
    }
    else
    {
        if (write_op == 0xFF)
        {
            gatt_char_notify_by_handle_t notify;
            notify.char_value_handle = (uint16_t)att_hdl;
            notify.value_len = GATT_WRITE_DATA_LEN;
            notify.value = gatt_test_data;

            DEBUG_INFO(0, "gatts notify throughput test connhdl:%x att_hdl:%x", connhdl, att_hdl);
            ble_throughput_gatts_send_notification_by_handle((uint16_t)connhdl, &notify);
        }
        else
        {
            write_data.write_op = write_op;
            write_data.write_flag = GATT_EXECUTE_WRITE;
            write_data.attr_handle = (uint16_t)att_hdl;
            write_data.offset = 0;
            write_data.len = GATT_WRITE_DATA_LEN;
            write_data.data = gatt_test_data;

            DEBUG_INFO(0, "gattc write throughput test connhdl:%x att_hdl:%x", connhdl, att_hdl);
            ble_throughput_gattc_write(g_prf_id, (uint16_t)connhdl, &write_data);
        }

        throughput_check_start();
        app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_104M);
    }
}

extern void app_ble_gattc_check_discover_basic_service(uint16_t connhdl);

uint32_t ble_throughput_client_gatt_mtu_exchange_and_basic_svc_discovery(uint16_t conn_handle, uint16_t mtu)
{
    uint16_t status = gatt_start_att_mtu_exchange(conn_handle, mtu);

    if (status == BT_STS_SUCCESS)
    {
        app_ble_gattc_check_discover_basic_service(conn_handle);
    }

    return status;
}

uint32_t ble_throughput_gatts_mtu_exchange_reply(uint16_t conn_handle, uint16_t mtu)
{
    return gap_send_mtu_exchange_rsp(conn_handle, mtu);
}

uint32_t ble_throughput_gattc_write(uint8_t prf_id, uint16_t conn_handle, const gatt_write_data_t *p_write_data)
{
    att_conn_item_t *conn;
    gatt_prf_t prf;

    conn = (att_conn_item_t *)gap_get_conn_item(conn_handle);
    if (conn == NULL)
    {
        return BT_STS_INVALID_CONN_HANDLE;
    }

    prf.prf_id = prf_id;
    prf.con_idx = conn->head.con_idx;
    prf.connhdl = conn_handle;

    switch (p_write_data->write_op)
    {
        case GATT_WRITE_REQUEST:
        {
            return gattc_write_character_by_handle(&prf,
                                                   p_write_data->attr_handle, p_write_data->data, p_write_data->len, false);
        }
        break;
        case GATT_WRITE_COMMAND:
        {
            return gattc_write_character_by_handle(&prf,
                                                   p_write_data->attr_handle, p_write_data->data, p_write_data->len, true);
        }
        break;
        case GATT_SIGNED_WRITE_COMMAND:
        {
            return gattc_send_signed_write_cmd(&prf,
                                               p_write_data->attr_handle, p_write_data->data, p_write_data->len);
        }
        break;
        case GATT_PREPARE_WRITE_REQUEST:
        {
            return gattc_prepare_write_by_handle(&prf,
                                                 p_write_data->attr_handle, p_write_data->offset, p_write_data->data, p_write_data->len);
        }
        break;
        case GATT_EXECUTE_WRITE_REQUEST:
        {
            return gattc_prepare_write_execute(&prf, (p_write_data->write_flag == GATT_EXECUTE_WRITE));
        }
        break;
        default:
        {
            CO_LOG_ERR_2(BT_STS_INVALID_PARM, p_write_data->attr_handle, p_write_data->write_op);
            return BT_STS_FAILED;
        }
        break;
    }
}

uint32_t ble_throughput_gatts_send_notification_by_handle(uint16_t conn_handle, const gatt_char_notify_by_handle_t *notify)
{
    att_conn_item_t *conn = NULL;
    uint32_t conn_bf = 0;
    conn = (att_conn_item_t *)gap_get_conn_item(conn_handle);
    if (conn == NULL)
    {
        return BT_STS_INVALID_CONN_HANDLE;
    }

    conn_bf = gap_conn_bf(conn->head.con_idx);

    return gatts_send_notification_by_handle(conn_bf, notify);
}

uint32_t ble_throughput_gattc_discover_service(uint8_t prf_id, uint16_t conn_handle, uint16_t svc_uuid)
{
    gatt_prf_t prf;
    att_conn_item_t *conn;

    conn = (att_conn_item_t *)gap_get_conn_item(conn_handle);
    if (conn == NULL)
    {
        return BT_STS_INVALID_CONN_HANDLE;
    }

    prf.prf_id = prf_id;
    prf.con_idx = conn->head.con_idx;
    prf.connhdl = conn_handle;
    return gattc_discover_service(&prf, svc_uuid, NULL);
}

uint8_t ble_throughput_gattc_add_profile(gatt_profile_callback_t cb, const gattc_cfg_t *cfg)
{
    return gattc_register_profile(cb, cfg);
}

uint32_t ble_throughput_gatts_add_service(const gatt_attribute_t *service, uint16_t attr_count, gatt_server_callback_t cb, const gatts_cfg_t *cfg)
{
    uint32_t status = 0;
    status = gatts_register_service(service, attr_count, cb, cfg);
    return status;
}

uint32_t ble_throughput_start_gatt_mtu_exchange(uint16_t conn_handle, uint16_t mtu)
{
    att_conn_item_t *conn;

    conn = (att_conn_item_t *)gap_get_conn_item(conn_handle);
    if (conn == NULL)
    {
        return BT_STS_INVALID_CONN_HANDLE;
    }

    return gatt_start_att_mtu_exchange(conn_handle, mtu);
}

void ble_throughput_set_rx_buffer_len(uint16_t connhdl, uint16_t max_rx_octets, uint16_t max_rx_time_us)
{
    uint16_t cmd_code = 0xfc15;

    struct
    {
        uint16_t connhdl;
        uint16_t max_rx_octets;
        uint16_t max_rx_time_us;
    } __attribute__((packed)) cmd_data;

    if (app_ble_get_conidx_from_conhdl(connhdl) < BLE_CONNECTION_MAX)
    {
        cmd_data.connhdl = co_host_to_uint16_le(connhdl);
        cmd_data.max_rx_octets = co_host_to_uint16_le(max_rx_octets);
        cmd_data.max_rx_time_us = co_host_to_uint16_le(max_rx_time_us);

        gap_send_raw_hci_cmd(cmd_code, sizeof(cmd_data), (uint8_t *) & (cmd_data), NULL, NULL);
    }
}

void ble_throughput_hdt_set_acl_transmit_control(uint16_t connhdl, uint8_t pref_pfi, uint8_t rate_indicator)
{
    uint16_t cmd_code = 0xFD0D;

    struct
    {
        uint16_t subcode;
        uint16_t tport_level;
        uint8_t  hdt_mode;
        uint8_t  hdt_mic_debug_mode;
        uint8_t  pfi;
        uint8_t  pref_pfi;
        uint8_t phy_interv;
        uint8_t rate_indicator;
        uint8_t  block_number;
        uint16_t block_size;
    } __attribute__((packed)) cmd_data;

    if (app_ble_get_conidx_from_conhdl(connhdl) < BLE_CONNECTION_MAX)
    {
        cmd_data.subcode            = 0x0b01;
        cmd_data.tport_level        = 0x0000;
        cmd_data.hdt_mode           = 0x01;
        cmd_data.hdt_mic_debug_mode = 0x03;
        cmd_data.pfi                = 0x00;
        cmd_data.pref_pfi           = pref_pfi;
        cmd_data.phy_interv         = 0x02;
        cmd_data.rate_indicator     = rate_indicator;
        cmd_data.block_number       = 0x04;
        cmd_data.block_size         = 0x0020;

        gap_send_raw_hci_cmd(cmd_code, sizeof(cmd_data), (uint8_t *) & (cmd_data), NULL, NULL);
    }
}

void ble_throughput_read_remote_hdtplus_features(uint16_t connhdl)
{
    uint16_t cmd_code = 0xfdf1;

    struct
    {
        uint8_t  subcode;  /* 1 byte,  固定值 0x22，无需字节序转换 */
        uint16_t connhdl;  /* 2 bytes, Little-Endian */
    } __attribute__((packed)) cmd_data;  /* packed: 总大小 3 字节，无填充 */

    if (app_ble_get_conidx_from_conhdl(connhdl) < BLE_CONNECTION_MAX)
    {
        cmd_data.subcode = 0x22;
        cmd_data.connhdl = co_host_to_uint16_le(connhdl);

        gap_send_raw_hci_cmd(cmd_code, sizeof(cmd_data), (uint8_t *)&cmd_data, NULL, NULL);
    }
}

void ble_throughput_hdt_set_ctrl_param(uint16_t connhdl)
{
    uint16_t cmd_code = 0xfc5e;

    struct
    {
        uint16_t connhdl;
        uint8_t high_through_enable;
        uint8_t rfu[12];
    } __attribute__((packed)) cmd_data;

    if (app_ble_get_conidx_from_conhdl(connhdl) < BLE_CONNECTION_MAX)
    {
        cmd_data.connhdl = co_host_to_uint16_le(connhdl);
        cmd_data.high_through_enable = 0x01;
        memset(cmd_data.rfu, 0, sizeof(cmd_data.rfu));

        gap_send_raw_hci_cmd(cmd_code, sizeof(cmd_data), (uint8_t *)&cmd_data, NULL, NULL);
    }
}

void ble_throughput_set_hdtplus_features_enable(uint16_t connhdl, const uint8_t *hdt_plus_features)
{
    uint16_t cmd_code = 0xfdf1;

    struct
    {
        uint8_t  subcode;              /* 1 byte,  固定值 0x20 */
        uint16_t connhdl;              /* 2 bytes, Little-Endian */
        uint8_t  hdt_plus_features[5]; /* 8 bytes, 调用者按小端序组织，直接拷贝 */
        uint8_t  br_c_to_p;            /* 1 byte,  无需字节序转换 */
        uint8_t  br_p_to_c;            /* 1 byte,  无需字节序转换 */
        uint16_t rates_c_to_p;         /* 2 bytes, 位域，Little-Endian */
        uint16_t rates_p_to_c;         /* 2 bytes, 位域，Little-Endian */
    } __attribute__((packed)) cmd_data;  /* packed: 总大小 17 字节，无填充 */

    if (app_ble_get_conidx_from_conhdl(connhdl) < BLE_CONNECTION_MAX)
    {
        cmd_data.subcode      = 0x20;
        cmd_data.connhdl      = co_host_to_uint16_le(connhdl);
        memcpy(cmd_data.hdt_plus_features, hdt_plus_features, 5);
        cmd_data.br_c_to_p    = 0x00;
        cmd_data.br_p_to_c    = 0x00;
        cmd_data.rates_c_to_p = 0x1f;
        cmd_data.rates_p_to_c = 0x1f;

        gap_send_raw_hci_cmd(cmd_code, sizeof(cmd_data), (uint8_t *)&cmd_data, NULL, NULL);
    }
}

static void ble_throughput_update_acl_buffer_size_test(uint16_t acl_buffer_size)
{
    if (acl_buffer_size > g_throughput_acl_buffer_real_size)
    {
        RUNTIME_ASSERT(0, "test set acl_buffer_size is too large %d > %d", acl_buffer_size, g_throughput_acl_buffer_real_size);
        return;
    }

    g_throughput_acl_buffer_size = acl_buffer_size;

    DEBUG_INFO(0, "throughput test update acl tx buffer size %d", acl_buffer_size);
}

void ble_throughput_start(uint16_t connhdl, ble_throughput_phy_e phy, uint8_t hdt_format, ble_throughput_rate_e rate)
{
    g_hdt_format = hdt_format;
    g_rate = rate;

    if ((phy < g_current_phy) && (g_current_phy == BLE_THROUGHPUT_PHY_HDTPLUS))
    {
        g_current_phy = phy;
        g_hdtplus_enable = false;
        ble_throughput_set_hdtplus_features_enable(connhdl, g_hdt_plus_features_disable);
        return;
    }

    switch (phy)
    {
        case BLE_THROUGHPUT_PHY_GFSK:
        {
            switch (g_rate)
            {
                case BLE_THROUGHPUT_RATE_1M:
                    g_phy_bits = 0x01;
                    break;

                case BLE_THROUGHPUT_RATE_2M:
                    g_phy_bits = 0x02;
                    break;

                default:
                    DEBUG_INFO(0, "throughput invalid params");
                    return;
            }

            g_current_phy = BLE_THROUGHPUT_PHY_GFSK;
            gap_set_le_conn_phy(connhdl, g_phy_bits, g_phy_bits, GAP_CODED_PHY_NO_PREFER_CODING);
            break;
        }

        case BLE_THROUGHPUT_PHY_HDT:
        {
            switch (g_rate)
            {
                case BLE_THROUGHPUT_RATE_HDT2:
                    g_rate_ind = 1;
                    break;

                case BLE_THROUGHPUT_RATE_HDT3:
                    g_rate_ind = 2;
                    break;

                case BLE_THROUGHPUT_RATE_HDT4:
                    g_rate_ind = 3;
                    break;

                case BLE_THROUGHPUT_RATE_HDT6:
                    g_rate_ind = 4;
                    break;

                case BLE_THROUGHPUT_RATE_HDT7_5:
                    g_rate_ind = 5;
                    break;

                default:
                    DEBUG_INFO(0, "throughput invalid params");
                    return;
            }

            g_current_phy = BLE_THROUGHPUT_PHY_HDT;
            gap_set_le_conn_phy(connhdl, GAP_PHY_BIT_LE_HDT, GAP_PHY_BIT_LE_HDT, GAP_CODED_PHY_NO_PREFER_CODING);
            break;
        }

        case BLE_THROUGHPUT_PHY_HDTPLUS:
        {
            switch (g_rate)
            {
                case BLE_THROUGHPUT_RATE_HDTP_4:
                    g_rate_ind = 1;
                    break;

                case BLE_THROUGHPUT_RATE_HDTP_6:
                    g_rate_ind = 2;
                    break;

                case BLE_THROUGHPUT_RATE_HDTP_8:
                    g_rate_ind = 3;
                    break;

                case BLE_THROUGHPUT_RATE_HDTP_12:
                    g_rate_ind = 4;
                    break;

                case BLE_THROUGHPUT_RATE_HDTP_15:
                    g_rate_ind = 5;
                    break;

                default:
                    DEBUG_INFO(0, "throughput invalid params");
                    return;
            }

            g_current_phy = BLE_THROUGHPUT_PHY_HDTPLUS;
            gap_set_le_conn_phy(connhdl, GAP_PHY_BIT_LE_HDT, GAP_PHY_BIT_LE_HDT, GAP_CODED_PHY_NO_PREFER_CODING);
            break;
        }
        default:
            DEBUG_INFO(0, "throughput invalid params");
            break;
    }
}

static int ble_throughput_conn_event_handle(uintptr_t connhdl, gap_conn_event_t event,
                                            gap_conn_callback_param_t param)
{
    switch (event)
    {
        case GAP_CONN_EVENT_OPENED:
        {
            gap_conn_param_t *opened = param.conn_opened;

            DEBUG_INFO(0, "throughput conn opened connhdl %04x con_idx %d peer_type %d",
                       opened->connhdl, opened->con_idx, opened->peer_type);

            uint16_t status = gatt_start_att_mtu_exchange(opened->connhdl, GATT_PREFERRED_MTU);

            if (status == BT_STS_SUCCESS)
            {
                DEBUG_INFO(0, "throughput svc disc connhdl:%x uuid:%x", opened->connhdl, THROUGHPUT_SERVICE_UUID);
                status = ble_throughput_gattc_discover_service(g_prf_id, opened->connhdl, THROUGHPUT_SERVICE_UUID);
            }

            if (status == BT_STS_SUCCESS)
            {
                status = gap_set_le_data_length(connhdl, TX_ACL_SIZE_MAX, max_tx_time_us, LE_HDT_PHY);
            }

            if (status == BT_STS_SUCCESS)
            {
                status = gap_update_le_conn_parameters(connhdl, &conn_param_update_throughput);
            }

            ble_throughput_read_remote_hdtplus_features(connhdl);

            ble_throughput_hdt_set_ctrl_param(connhdl);

            gap_read_remote_version_info(opened->connhdl);
            break;
        }

        case GAP_CONN_EVENT_FAILED:
        {
            gap_conn_failed_t *failed = param.conn_failed;
            DEBUG_INFO(0, "throughput conn failed role %d error_code %02x",
                       failed->role, failed->error_code);
            break;
        }

        case GAP_CONN_EVENT_CLOSED:
        {
            gap_conn_param_t *closed = param.conn_closed;
            DEBUG_INFO(0, "throughput conn closed connhdl %04x con_idx %d error %02x",
                       closed->connhdl, closed->con_idx, closed->error_code);
            break;
        }

        case GAP_CONN_EVENT_MTU_EXCHANGED:
        {
            gap_conn_mtu_exchanged_t *mtu = param.mtu_exchanged;
            DEBUG_INFO(0, "throughput mtu exchanged connhdl %04x mtu %d",
                       mtu->connhdl, mtu->mtu);
            break;
        }

        case GAP_CONN_EVENT_RECV_MTU_EXC_REQ:
        {
            gap_conn_mtu_exc_req_t *req = param.mtu_exchange_req;
            DEBUG_INFO(0, "throughput recv mtu exc req connhdl %04x peer_mtu %d",
                       req->connhdl, req->mtu);

            gap_send_mtu_exchange_rsp(req->connhdl, req->mtu);
            break;
        }

        case GAP_CONN_EVENT_PARAMS_UPDATE:
        {
            gap_conn_param_t *update = param.params_update;
            DEBUG_INFO(0, "throughput conn params updated connhdl %04x interval %d latency %d timeout %d",
                       update->connhdl,
                       update->conn->timing.conn_interval_1_25ms,
                       update->conn->timing.peripheral_latency,
                       update->conn->timing.superv_timeout_10ms);
            break;
        }

        case GAP_CONN_EVENT_PHY_UPDATE:
        {
            gap_conn_phy_update_t *phy = param.phy_update;
            DEBUG_INFO(0, "throughput phy update connhdl %04x tx_phy %d rx_phy %d",
                       phy->connhdl, phy->tx_phy, phy->rx_phy);

            if (phy->tx_phy == GAP_PHY_LE_1M || phy->tx_phy == GAP_PHY_LE_2M)
            {
                ble_throughput_update_acl_buffer_size_test(DEFAULT_ACL_SIZE);
                ble_throughput_gatt_throughput_test(connhdl, THROUGHPUT_ATTR_HANDLE, GATT_WRITE_COMMAND, 0x01);
            }
            else if (phy->tx_phy == GAP_PHY_LE_HDT)
            {
                if (g_current_phy == BLE_THROUGHPUT_PHY_HDT || g_hdtplus_enable == true)
                {
                    ble_throughput_hdt_set_acl_transmit_control(connhdl, g_hdt_format, g_rate_ind);
                }
                else
                {
                    ble_throughput_set_hdtplus_features_enable(connhdl, g_hdt_plus_features_enable);
                }
            }
            break;
        }

        case GAP_CONN_EVENT_DATA_LEN_UPDATE:
        {
            const gap_le_data_length_t *info = param.le_data_len_update->info;
            DEBUG_INFO(0, "throughput data len update connhdl %04x tx_octets %d tx_time %d rx_octets %d rx_time %d",
                       param.le_data_len_update->connhdl,
                       info->max_tx_octets, info->max_tx_time,
                       info->max_rx_octets, info->max_rx_time);
            break;
        }
        case GAP_CONN_EVENT_SUGGEST_TX_SIZE:
        {
            const gap_le_suggest_tx_size_t *tx_size = param.suggest_tx_size;
            DEBUG_INFO(0, "throughput suggest tx size update connhdl %04x tx_octets %d",
                       tx_size->connhdl, tx_size->suggest_tx_pkt_size);

            if (g_current_phy == BLE_THROUGHPUT_PHY_HDT || g_hdtplus_enable == true)
            {
                ble_throughput_update_acl_buffer_size_test(tx_size->suggest_tx_pkt_size);
                ble_throughput_gatt_throughput_test(connhdl, THROUGHPUT_ATTR_HANDLE, GATT_WRITE_COMMAND, 0x01);
            }
            break;
        }
        case GAP_CONN_EVENT_REMOTE_VERSION:
        {
            gap_le_remote_version_t *version = param.le_remote_version;

            if (version->version_info == NULL)
            {
                break;
            }

            DEBUG_INFO(0, "throughput remote version connhdl %04x version %d company %04x subversion %04x",
                       version->connhdl,
                       version->version_info->lmp_version,
                       version->version_info->company_id,
                       version->version_info->lmp_subversion);
            break;
        }

        case GAP_CONN_EVENT_REMOTE_FEATURES:
        {
            gap_le_remote_features_t *feats = param.le_remote_features;
            DEBUG_INFO(0, "throughput remote features connhdl %04x feat0 %02x feat1 %02x",
                       feats->connhdl,
                       feats->feat_page_0 ? feats->feat_page_0->le_features[0] : 0,
                       feats->feat_page_0 ? feats->feat_page_0->le_features[1] : 0);
            break;
        }

        default:
            break;
    }

    return 0;
}

static void ble_throughput_vendor_event_handler(const ble_gap_evt_packet_t *pkt)
{
    uint8_t event_code = pkt->evt_code;
    uint8_t subcode = pkt->data[0];

    switch (event_code)
    {
        case 0xff:
            switch (subcode)
            {
                case 0xd5:
                    DEBUG_INFO(0, "%s event_code 0x%2x subcode 0x%2x", __func__, event_code, subcode);

                    if (g_current_phy != BLE_THROUGHPUT_PHY_HDTPLUS)
                    {
                        ble_throughput_start(0x0000, g_current_phy, g_hdt_format, g_rate);
                    }
                    else
                    {
                        g_hdtplus_enable = true;
                        ble_throughput_hdt_set_acl_transmit_control(0x0000, g_hdt_format, g_rate_ind);
                    }
                    break;
                default:
                    break;
            }
            break;
        default:
            break;
    }
}

void ble_throughput_start_initiating(gap_init_param_t *param)
{
    gap_start_initiating(param, ble_throughput_conn_event_handle);
}

void ble_throughput_peripheral_start(void)
{
    app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_208M);
}

void ble_throughput_start_connectable_adv(void)
{
    uint8_t adv_handle = GAP_INVALID_ADV_HANDLE;
    gap_dt_buf_t adv_data_buf = {0};
    const char *local_le_name = NULL;
    uint8_t len = 0;
    local_le_name = gap_local_le_name(&len);

    gap_adv_param_t adv = {0};
    adv.force_start = true;
    adv.enable_scan_req_notify = true;
    adv.connectable = true;
    adv.scannable = false;
    adv.use_legacy_pdu = false;
    adv.include_tx_power_data = true;
    adv.policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    adv.continue_advertising = false;
    adv.own_addr_type = BT_ADDR_TYPE_PUBLIC;

    adv_handle = gap_create_advertising_set(&adv, NULL);

    gap_dt_add_flags(&adv_data_buf, GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE, true);
    gap_dt_add_local_le_name(&adv_data_buf, false, local_le_name);
    gap_set_adv_data(adv_handle, ppb_get_data(adv_data_buf.ppb), adv_data_buf.ppb->len);
    gap_dt_buf_clear(&adv_data_buf);

    gap_enable_advertising(adv_handle, 0, 0);
}

#endif /* BLE_THROUGHPUT_TEST */
