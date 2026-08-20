/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#undef MODULE_TAG
#define MODULE_TAG  "spp"

#include "test.h"
#include "test_spp.h"

#include "bta_spp.h"


const bta_uuid_t bta_test_spp_uuid = {
    .data = { 0x6B, 0x68 },
    .len = sizeof(uint16_t),
};

bt_spp_connhdl_t bta_test_spp_connhdl = 0xFF; // * multiple variables needed for multiple devices

static bool bta_test_spp_connect_req_cb(const bt_bdaddr_t *address, bt_rfcomm_channel_t local_server_channel)
{
    LOG_I(
        "%s conn req {addr:0x%02x%02x%02x%02x%02x%02x,server_channel:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        local_server_channel
    );
    return true;
}

static void bta_test_spp_client_event_cb(const bt_bdaddr_t *address, bta_spp_event_t event, const bt_spp_event_params_t *param)
{
    const char *p_event_s = "UNKNOWN";

    switch (event)
    {
    case BT_SPP_EVENT_CONNECTED:
    {
        p_event_s = "CONNECTED";
        bta_test_spp_connhdl = param->connhdl;
    }   break;
    case BT_SPP_EVENT_DISCONNECTED:
    {
        p_event_s = "DISCONNECTED";
        bta_test_spp_connhdl = 0xFF;
    }   break;
    case BT_SPP_EVENT_SEND_DONE:    p_event_s = "SEND_DONE"; break;
    case BT_SPP_EVENT_RECV_DATA:    p_event_s = "RECV_DATA"; break;
    case BT_SPP_EVENT_RECV_CREDIT:  p_event_s = "RECV_CREDIT"; break;
    default: break;
    }

    LOG_I(
        "%s client cb {addr:0x%02x%02x%02x%02x%02x%02x,event:%s,chan:%d,hdl:%d,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_event_s, param->local_server_channel, param->connhdl, param->error_code
    );
}

static void bta_test_spp_server_event_cb(const bt_bdaddr_t *address, bta_spp_event_t event, const bt_spp_event_params_t *param)
{
    const char *p_event_s = "UNKNOWN";

    switch (event)
    {
    case BT_SPP_EVENT_CONNECTED:    p_event_s = "CONNECTED"; break;
    case BT_SPP_EVENT_DISCONNECTED: p_event_s = "DISCONNECTED"; break;
    case BT_SPP_EVENT_SEND_DONE:    p_event_s = "SEND_DONE"; break;
    case BT_SPP_EVENT_RECV_DATA:    p_event_s = "RECV_DATA"; break;
    case BT_SPP_EVENT_RECV_CREDIT:  p_event_s = "RECV_CREDIT"; break;
    default: break;
    }

    LOG_I(
        "%s server cb {addr:0x%02x%02x%02x%02x%02x%02x,event:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_event_s
    );
}

static void cmd_spp_init(const char *p, uint32_t p_len)
{
    static const bt_spp_callbacks_t callbacks = {
        .client_event_cb = bta_test_spp_client_event_cb,
        .server_event_cb = bta_test_spp_server_event_cb,
        .conn_req_cb = bta_test_spp_connect_req_cb,
    };
    const char *name = "bta_spp_test";
    const uint16_t rx_buf_size = 256;
    bta_spp_init(
        BT_RFCOMM_CHANNEL_CUSTOM_1,
        &bta_test_spp_uuid,
        &callbacks,
        NULL,
        name,
        strlen(name),
        rx_buf_size
    );
}

static void cmd_spp_connect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    parse_btAddr(p, p_len, &btAddr);
    bta_spp_initiate_connect(&btAddr, BT_RFCOMM_CHANNEL_CUSTOM_1, &bta_test_spp_uuid);
}

static void cmd_spp_disconnect(const char *p, uint32_t p_len)
{
    bta_spp_initiate_disconnect(bta_test_spp_connhdl, 0x00);
}

static void cmd_spp_send_data(const char *p, uint32_t p_len)
{
    bta_spp_send_data(bta_test_spp_connhdl, (const uint8_t *)p, p_len);
}

static const cmd_table_item_t cmd_item [ ] = {
    { "spp_init", cmd_spp_init },
    { "spp_connect", cmd_spp_connect },
    { "spp_disconnect", cmd_spp_disconnect },
    { "spp_send_data", cmd_spp_send_data },
};


void cmd_bta_spp_init(void)
{
    test_register_cmd_table(MODULE_TAG, cmd_item, ARRAY_SIZE(cmd_item));
}
