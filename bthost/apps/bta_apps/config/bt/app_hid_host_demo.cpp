/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

#ifdef BT_HID_HOST

#include "app_hid_host_demo.h"
#include "bta_hid_host_api.h"
#include "hal_trace.h"

#ifndef TRACE
#define TRACE(attr, str, ...)   TR_INFO(attr, str, ##__VA_ARGS__)
#endif

typedef struct {
    bool connected;
    bt_bdaddr_t connected_addr;
} app_hid_host_ctx_t;

static app_hid_host_ctx_t app_hid_host_ctx;

static void app_hid_host_demo_conn_state_cb(const bt_bdaddr_t *address, bt_hid_conn_state_t state, uint8_t error_code)
{
    TRACE(0, "%s state=%d error_code=%d %02x:%02x:%02x:%02x:%02x:%02x", __func__, state, error_code,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5]);

    switch (state)
    {
        case BT_HID_CONN_STATE_CONNECTED:
            app_hid_host_ctx.connected = true;
            memcpy(&app_hid_host_ctx.connected_addr, address, sizeof(bt_bdaddr_t));
            break;
        case BT_HID_CONN_STATE_DISCONNECTED:
            app_hid_host_ctx.connected = false;
            break;
        default:
            break;
    }
}

static void app_hid_host_demo_recv_control_data_cb(const bt_bdaddr_t *address, const uint8_t *data, uint8_t len, uint8_t error_code)
{
    TRACE(0, "%s len=%d error_code=%d", __func__, len, error_code);
    DUMP8("%02x ", data, len);
}

static void app_hid_host_demo_recv_interrupt_data_cb(const bt_bdaddr_t *address, const uint8_t *data, uint8_t len, uint8_t error_code)
{
    TRACE(0, "%s len=%d error_code=%d", __func__, len, error_code);
    DUMP8("%02x ", data, len);
}

static void app_hid_host_demo_recv_sdp_record_cb(const bt_bdaddr_t *address, const bt_hid_sdp_record_t *record, uint8_t error_code)
{
    TRACE(0, "%s error_code=%d", __func__, error_code);
    if (record)
    {
        TRACE(0, "SDP Record: vendor_id=0x%04x product_id=0x%04x version=0x%04x",
            record->vendor_id, record->product_id, record->version);
    }
}

static void app_hid_host_demo_send_done_cb(const bt_bdaddr_t *address, uint8_t error_code)
{
    TRACE(0, "%s error_code=%d", __func__, error_code);
}

static bt_hid_callbacks_t hid_host_demo_cbs = {
    .conn_state_cb = app_hid_host_demo_conn_state_cb,
    .recv_control_data_cb = app_hid_host_demo_recv_control_data_cb,
    .recv_interrupt_data_cb = app_hid_host_demo_recv_interrupt_data_cb,
    .recv_sdp_record_cb = app_hid_host_demo_recv_sdp_record_cb,
    .send_done_cb = app_hid_host_demo_send_done_cb,
};

void app_hid_host_demo_init(void)
{
    TRACE(0, "%s", __func__);

    // Initialize HID Host module
    if (bta_hid_host_init() != 0)
    {
        TRACE(0, "%s init failed", __func__);
        return;
    }

    // Register HID host callbacks
    bta_hid_host_register_callbacks(&hid_host_demo_cbs);

    TRACE(0, "%s initialized successfully", __func__);
}

void app_hid_host_demo_connect(const bt_bdaddr_t *addr)
{
    TRACE(0, "%s %02x:%02x:%02x:%02x:%02x:%02x", __func__,
        addr->address[0], addr->address[1], addr->address[2],
        addr->address[3], addr->address[4], addr->address[5]);

    bta_hid_host_connect(addr);
}

void app_hid_host_demo_disconnect(const bt_bdaddr_t *addr)
{
    TRACE(0, "%s %02x:%02x:%02x:%02x:%02x:%02x", __func__,
        addr->address[0], addr->address[1], addr->address[2],
        addr->address[3], addr->address[4], addr->address[5]);

    bta_hid_host_disconnect(addr);
}

void app_hid_host_demo_send_virtual_cable_unplug(const bt_bdaddr_t *addr)
{
    TRACE(0, "%s %02x:%02x:%02x:%02x:%02x:%02x", __func__,
        addr->address[0], addr->address[1], addr->address[2],
        addr->address[3], addr->address[4], addr->address[5]);

    bta_hid_host_send_virtual_cable_unplug(addr);
}

#endif /* BT_HID_HOST */
