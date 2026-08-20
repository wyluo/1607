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

#define TAG "BTA_HIDD"

#ifdef BT_HID_DEVICE

#include "bta_hid_device_api.h"
#include "bt_common_addr.h"
#include "bts_hid_api.h"
#include "bthost_logger.h"

int bta_hid_device_init(const bt_hidd_init_params_t *params)
{
    DEBUG_INFO(0, "%s", __func__);

    if (!params)
    {
        DEBUG_ERROR(0, "%s: null params", __func__);
        return -1;
    }

    bts_status_t ret = bts_hid_device_init(params);
    if (ret != BTS_ST_SUCCESS)
    {
        DEBUG_ERROR(0, "%s: bts_hid_init failed, ret=%d", __func__, ret);
        return -1;
    }

    return 0;
}

void bta_hid_device_register_callbacks(bt_hid_callbacks_t *callbacks)
{
    DEBUG_INFO(0, "%s", __func__);

    if (!callbacks)
    {
        DEBUG_WARNING(0, "%s: null callbacks", __func__);
        return;
    }

    bts_hid_register_callbacks(BTS_HID_CB_USER_APP, callbacks);
}

void bta_hid_device_deregister_callbacks(void)
{
    DEBUG_INFO(0, "%s", __func__);
    bts_hid_deregister_callbacks(BTS_HID_CB_USER_APP);
}

int bta_hid_device_connect(const bt_bdaddr_t *addr)
{
    if (!addr)
    {
        DEBUG_WARNING(0, "%s: null address", __func__);
        return -1;
    }

    DEBUG_INFO(8, "%s: addr=" BT_ADDR_PRINT_FMT,
        __func__, BT_ADDR_PRINT_ARG(addr));

    bts_status_t ret = bts_hid_device_connect(addr);
    return (ret == BTS_ST_SUCCESS) ? 0 : -1;
}

int bta_hid_device_disconnect(const bt_bdaddr_t *addr)
{
    if (!addr)
    {
        DEBUG_WARNING(0, "%s: null address", __func__);
        return -1;
    }

    DEBUG_INFO(8, "%s: addr=" BT_ADDR_PRINT_FMT,
        __func__, BT_ADDR_PRINT_ARG(addr));

    bts_status_t ret = bts_hid_device_disconnect(addr);
    return (ret == BTS_ST_SUCCESS) ? 0 : -1;
}

int bta_hid_device_send_report(const bt_bdaddr_t *addr,
                                const bt_hid_report_data_t *report)
{
    if (!addr || !report)
    {
        DEBUG_WARNING(0, "%s: null address or report", __func__);
        return -1;
    }

    DEBUG_INFO(8, "%s: addr=" BT_ADDR_PRINT_FMT " type=%d",
        __func__, BT_ADDR_PRINT_ARG(addr), report->type);

    bts_status_t ret;
    switch (report->type)
    {
    case BT_HID_REPORT_TYPE_SENSOR:
        ret = bts_hid_device_send_sensor_report(addr, &report->data.sensor);
        break;
    case BT_HID_REPORT_TYPE_KEYBOARD:
        ret = bts_hid_device_send_keyboard_report(addr,
            report->data.keyboard.modifier_key, report->data.keyboard.key_code);
        break;
    case BT_HID_REPORT_TYPE_MOUSE:
        ret = bts_hid_device_send_mouse_report(addr,
            report->data.mouse.x_pos, report->data.mouse.y_pos,
            report->data.mouse.clk_buttons);
        break;
    case BT_HID_REPORT_TYPE_MOUSE_CONTROL:
        ret = bts_hid_device_send_mouse_control_report(addr,
            report->data.mouse_control.ctl_buttons);
        break;
    case BT_HID_REPORT_TYPE_CAPTURE:
        ret = bts_hid_device_send_capture(addr);
        break;
    case BT_HID_REPORT_TYPE_VIRTUAL_CABLE_UNPLUG:
        ret = bts_hid_device_send_virtual_cable_unplug(addr);
        break;
    case BT_HID_REPORT_TYPE_CONSUMER_CTRL:
        ret = bts_hid_device_send_consumer_ctrl_request(
            report->data.consumer_ctrl.ctrl_key);
        break;
    default:
        DEBUG_ERROR(0, "%s: unknown report type %d", __func__, report->type);
        return -1;
    }

    return (ret == BTS_ST_SUCCESS) ? 0 : -1;
}

#endif /* BT_HID_DEVICE */
