/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#include "bthost_logger.h"

#if defined(BT_HID_DEVICE)

#include <stdio.h>
#include "cmsis_os.h"
#include "hal_uart.h"
#include "hal_timer.h"
#include "lockcqueue.h"
#include "hal_cmu.h"
#include "hal_chipid.h"
#include "analog.h"
#include "app_audio.h"
#include "app_battery.h"
#include "app_trace_rx.h"
#include "app_status_ind.h"
#include "bluetooth.h"
#include "nvrecord_bt.h"
#include "nvrecord_env.h"
#include "nvrecord_dev.h"
#include "besbt.h"
#include "cqueue.h"
#include "btapp.h"
#include "app_bt.h"
#include "apps.h"
#include "bt_if.h"
#include "app_bt_func.h"
#include "me_api.h"
#include "app_hid_device.h"
#include "hid_api.h"
#include "bt_sys_config.h"

#ifdef IBRT
#include "app_tws_ibrt.h"
#include "app_ibrt_keyboard.h"
#include "bts_bt_conn.h"
#endif

#define BT_HID_CAPTURE_WAIT_SEND_MS 2000
static void app_bt_hid_send_capture_handler(const void *param);
osTimerDef (BT_HID_CAPTURE_WAIT_TIMER0, app_bt_hid_send_capture_handler);
#if BT_DEVICE_NUM > 1
osTimerDef (BT_HID_CAPTURE_WAIT_TIMER1, app_bt_hid_send_capture_handler);
#endif
#if BT_DEVICE_NUM > 2
osTimerDef (BT_HID_CAPTURE_WAIT_TIMER2, app_bt_hid_send_capture_handler);
#endif

#define BT_HID_DISC_CHANNEL_WAIT_MS (30*1000)
static void app_bt_hid_disc_chan_timer_handler(const void *param);
osTimerDef (BT_HID_DISC_CHAN_TIMER0, app_bt_hid_disc_chan_timer_handler);
#if BT_DEVICE_NUM > 1
osTimerDef (BT_HID_DISC_CHAN_TIMER1, app_bt_hid_disc_chan_timer_handler);
#endif
#if BT_DEVICE_NUM > 2
osTimerDef (BT_HID_DISC_CHAN_TIMER2, app_bt_hid_disc_chan_timer_handler);
#endif

static void app_bt_hid_start_disc_wait_timer(uint8_t device_id);

static void _bt_hid_send_capture(uint32_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

#if 0
    btif_hid_keyboard_input_report(curr_device->hid_channel, HID_MOD_KEY_NULL, HID_KEY_CODE_ENTER);
    btif_hid_keyboard_input_report(curr_device->hid_channel, HID_MOD_KEY_NULL, HID_KEY_CODE_NULL);
    btif_hid_keyboard_send_ctrl_key(curr_device->hid_channel, HID_CTRL_KEY_VOLUME_INC);
    btif_hid_keyboard_send_ctrl_key(curr_device->hid_channel, HID_CTRL_KEY_NULL);
#else
    static uint8_t vol_ctrl_key = HID_CTRL_KEY_VOLUME_INC;
    vol_ctrl_key = (vol_ctrl_key == HID_CTRL_KEY_VOLUME_INC) ? HID_CTRL_KEY_VOLUME_DEC : HID_CTRL_KEY_VOLUME_INC;
    btif_hid_keyboard_send_ctrl_key(curr_device->hid_channel, vol_ctrl_key);
    btif_hid_keyboard_send_ctrl_key(curr_device->hid_channel, HID_CTRL_KEY_NULL);
#endif

    if (app_bt_manager.config.hid_capture_non_invade_mode)
    {
        app_bt_hid_start_disc_wait_timer((uint8_t)device_id);
    }
}

static void app_bt_hid_send_capture_handler(const void *param)
{
    uint8_t device_id = (uint8_t)(uintptr_t)param;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (curr_device && curr_device->hid_conn_flag)
    {
        DEBUG_VERBOSE(2, "(d%x) %s", device_id, __func__);
        app_bt_start_custom_function_in_bt_thread((uint32_t)device_id, (uint32_t)NULL, (uint32_t)_bt_hid_send_capture);
    }
    else
    {
        DEBUG_VERBOSE(2, "(d%x) %s failed", device_id, __func__);
    }
}

static void app_bt_hid_start_capture_wait_timer(uint8_t device_id, hid_channel_t chan)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (!curr_device->capture_wait_timer_id)
    {
        DEBUG_VERBOSE(1, "%s timer is NULL", __func__);
        return;
    }

    DEBUG_VERBOSE(3, "%s channel %p %p", __func__, curr_device->hid_channel, chan);

    osTimerStop(curr_device->capture_wait_timer_id);

    osTimerStart(curr_device->capture_wait_timer_id, BT_HID_CAPTURE_WAIT_SEND_MS);
}

static int app_bt_hid_device_callback(const bt_bdaddr_t *remote, BTIF_HID_EVENT_E event, bt_hid_callback_param_t param)
{
    struct BT_DEVICE_T *curr_device = NULL;
    uint8_t device_id = param.opened->device_id;
    uint8_t error_code = param.opened->error_code;
    hid_channel_t chan = (hid_channel_t)param.opened->channel;

    if (device_id == BT_DEVICE_INVALID_ID && event == BT_HID_EVENT_CLOSED)
    {
        // hid profile is closed due to acl created fail
        DEBUG_VERBOSE(0, "::BT_HID_EVENT_CLOSED acl created error %x", param.closed->error_code);
        return 0;
    }

    curr_device = app_bt_get_device(device_id);
    RUNTIME_ASSERT(device_id < BT_DEVICE_NUM && curr_device->hid_channel == chan, "hid device channel must match");

    DEBUG_INFO(0, "(d%x) %s channel %p event %04x errno %02x %02x:%02x:***:%02x",
                device_id, __func__, chan, event, error_code,
                remote->address[0], remote->address[1], remote->address[5]);

    switch (event)
    {
        case BT_HID_EVENT_OPENED:
        {
            curr_device->hid_conn_flag = true;
            if (curr_device->wait_send_capture_key)
            {
                app_bt_hid_start_capture_wait_timer(device_id, chan);
                curr_device->wait_send_capture_key = false;
            }
            btif_report_bt_event(&curr_device->remote, BT_EVENT_HID_OPENED, param.opened);
            app_bt_notify_profile_evt_callback(device_id, BTIF_APP_HID_PROFILE_ID, (void *)BT_EVENT_HID_OPENED, chan, &curr_device->remote);
        }
        break;
        case BT_HID_EVENT_CLOSED:
        {
            curr_device->hid_conn_flag = false;
            curr_device->wait_send_capture_key = false;
            btif_report_bt_event(&curr_device->remote, BT_EVENT_HID_CLOSED, param.closed);
            app_bt_notify_profile_evt_callback(device_id, BTIF_APP_HID_PROFILE_ID, (void *)BT_EVENT_HID_CLOSED, chan, &curr_device->remote);
        }
        break;
        case BT_HID_EVENT_SENSOR_STATE_CHANGED:
        {
            uint8_t sensor_state = param.changed->sensor_state;
            uint8_t sensor_power_state = (sensor_state & 0x02) ? true : false;
            uint8_t sensor_reporting_state = (sensor_state & 0x01) ? true : false;
            uint8_t sensor_interval = 10 + ((sensor_state & 0xfc) >> 2);
            btif_report_bt_event(&curr_device->remote, BT_EVENT_HID_SENSOR_STATE_CHANGED, param.changed);
            DEBUG_INFO(0, "(d%x) %s sesnor power %d reporting %d interval %d ms", device_id, __func__,
                sensor_power_state, sensor_reporting_state, sensor_interval);
        }
        break;
        case BT_HID_EVENT_TXDONE:
            btif_report_bt_event(&curr_device->remote, BT_EVENT_HID_TXDONE, param.txdone);
        break;
        case BT_HID_EVENT_RCV_CTL_DATA:
            btif_report_bt_event(&curr_device->remote, BT_EVENT_HID_RCV_CTL_DATA, param.ctl_data);
        break;
        case BT_HID_EVENT_RCV_INT_DATA:
            btif_report_bt_event(&curr_device->remote, BT_EVENT_HID_RCV_INT_DATA, param.int_data);
        break;
    default:
        break;
    }

    return 0;
}

bt_status_t app_hid_device_profile_connect(const bt_bdaddr_t *remote, int capture)
{
    uint8_t device_id = app_bt_get_connected_device_id_byaddr(remote);
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (curr_device == NULL || !curr_device->acl_is_connected)
    {
        DEBUG_VERBOSE(3, "(d%x) %s acl is not connected %d", device_id, __func__, capture);
        return BT_STS_FAILED;
    }

    DEBUG_VERBOSE(8, "(d%x) %s %d %02x:%02x:%02x:%02x:%02x:%02x", device_id, __func__, capture,
            curr_device->remote.address[0], curr_device->remote.address[1], curr_device->remote.address[2],
            curr_device->remote.address[3], curr_device->remote.address[4], curr_device->remote.address[5]);

    curr_device->wait_send_capture_key = capture ? true : false;

    app_bt_start_custom_function_in_bt_thread((uint32_t)(uintptr_t)&curr_device->remote, (uint32_t)NULL, (uint32_t)btif_hid_connect);

    return BT_STS_SUCCESS;
}

bt_status_t app_hid_device_profile_disconnect(const bt_bdaddr_t *remote)
{
    uint8_t device_id = app_bt_get_connected_device_id_byaddr(remote);
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    DEBUG_VERBOSE(1, "(d%x) %s", device_id, __func__);

    if (curr_device)
    {
        app_bt_start_custom_function_in_bt_thread((uint32_t)curr_device->hid_channel, (uint32_t)NULL, (uint32_t)btif_hid_disconnect);
    }

    return BT_STS_SUCCESS;
}

bt_status_t app_hid_device_virtual_cable_unplug(const bt_bdaddr_t *bd_addr)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(bd_addr);

    if (!curr_device || !curr_device->hid_conn_flag)
    {
        DEBUG_VERBOSE(3, "(d%x) %s hid not connected", curr_device->device_id, __func__);
        return BT_STS_FAILED;
    }

    app_bt_start_custom_function_in_bt_thread((uint32_t)curr_device->hid_channel, (uint32_t)NULL, (uint32_t)btif_hid_send_virtual_cable_unplug);

    return BT_STS_SUCCESS;
}

bt_status_t app_hid_device_capture_process(const bt_bdaddr_t *bd_addr)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(bd_addr);

    if (!curr_device || !curr_device->hid_conn_flag)
    {
        DEBUG_VERBOSE(3, "(d%x) %s hid not connected", curr_device->device_id, __func__);
        return BT_STS_FAILED;
    }

    curr_device->wait_send_capture_key = false;

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (bts_tws_channel_is_connected())
    {
        uint8_t ibrt_role = bts_bt_sink_conn_get_ibrt_role(&curr_device->remote);
        DEBUG_VERBOSE(3, "(d%x) %s role %d", curr_device->device_id, __func__, ibrt_role);

        if (BT_IBRT_MASTER == ibrt_role)
        {
            app_bt_hid_send_capture_handler((void *)(uintptr_t)curr_device->device_id);
        }
        else if (BT_IBRT_SLAVE == ibrt_role)
        {
            app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_HID_SEND_CAPTURE, 0, 0);
        }
    }
    else
    {
        app_bt_hid_send_capture_handler((void *)(uintptr_t)curr_device->device_id);
    }
#else
    app_bt_hid_send_capture_handler((void *)(uintptr_t)curr_device->device_id);
#endif

    return BT_STS_SUCCESS;
}

static void app_bt_hid_open_shutter_mode(uint8_t device_id, bool capture)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (!curr_device->acl_is_connected)
    {
        DEBUG_VERBOSE(3, "(d%x) %s acl is not connected %d", device_id, __func__, capture);
        return;
    }

    if (!curr_device->hid_conn_flag)
    {
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
        app_ibrt_internal_profile_connect(device_id, APP_IBRT_HID_PROFILE_ID, capture);
#else
        app_hid_device_profile_connect(&curr_device->remote, capture);
#endif
        return;
    }

    if (capture)
    {
        app_hid_device_capture_process(&curr_device->remote);
    }
}

static void app_bt_hid_close_shutter_mode(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    DEBUG_VERBOSE(3, "(d%x) %s hid_conn_flag %d", device_id, __func__, curr_device->hid_conn_flag);

    if (curr_device->hid_conn_flag)
    {
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
        app_ibrt_internal_profile_disconnect(device_id, APP_IBRT_HID_PROFILE_ID);
#else
        app_hid_device_profile_disconnect(&curr_device->remote);
#endif
    }

    curr_device->wait_send_capture_key = false;
}

static void app_bt_hid_disc_chan_timer_handler(const void *param)
{
    uint8_t device_id = (uint8_t)(uintptr_t)param;

    DEBUG_VERBOSE(2, "(d%x) %s", device_id, __func__);

    app_bt_hid_close_shutter_mode(device_id);
}

static void app_bt_hid_start_disc_wait_timer(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (!curr_device->hid_wait_disc_timer_id)
    {
        DEBUG_VERBOSE(1, "%s timer is NULL", __func__);
        return;
    }

    DEBUG_VERBOSE(2, "(d%x) %s", device_id, __func__);

    osTimerStop(curr_device->hid_wait_disc_timer_id);

    osTimerStart(curr_device->hid_wait_disc_timer_id, BT_HID_DISC_CHANNEL_WAIT_MS);
}

static void app_bt_hid_stop_wait_disc_chan_timer(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (!curr_device->hid_wait_disc_timer_id)
    {
        return;
    }

    osTimerStop(curr_device->hid_wait_disc_timer_id);
}

bool app_hid_device_is_in_shutter_mode(void)
{
    struct BT_DEVICE_T *curr_device = NULL;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);

        if (curr_device->hid_conn_flag)
        {
            return true;
        }
    }

    return false;
}

void app_hid_device_enter_shutter_mode(void)
{
    struct BT_DEVICE_T *curr_device = NULL;
    int i = 0;

    DEBUG_VERBOSE(1, "%s", __func__);

    for (i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if (!curr_device->acl_is_connected)
        {
            DEBUG_VERBOSE(2, "%s acl d%x is not connected", __func__, i);
            continue;
        }
        app_bt_hid_open_shutter_mode(i, false);
    }
}

void app_hid_device_exit_shutter_mode(void)
{
    int i = 0;

    DEBUG_VERBOSE(1, "%s", __func__);

    for (i = 0; i < BT_DEVICE_NUM; ++i)
    {
        app_bt_hid_stop_wait_disc_chan_timer(i);

        app_bt_hid_close_shutter_mode(i);
    }
}

void app_hid_device_disconnect_all_channels(void)
{
    struct BT_DEVICE_T *curr_device = NULL;

    DEBUG_VERBOSE(1, "%s", __func__);

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);

        if (curr_device->hid_conn_flag)
        {
            app_hid_device_profile_disconnect(&curr_device->remote);
        }

        app_bt_hid_stop_wait_disc_chan_timer(i);

        curr_device->wait_send_capture_key = false;
    }
}

void app_hid_device_send_capture(void)
{
    struct BT_DEVICE_T *curr_device = NULL;
    int i = 0;

    DEBUG_VERBOSE(1, "%s", __func__);

    for (i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if (!curr_device->acl_is_connected)
        {
            DEBUG_VERBOSE(2, "%s acl d%x is not connected", __func__, i);
            continue;
        }
        app_bt_hid_stop_wait_disc_chan_timer(i);
        app_bt_hid_open_shutter_mode(i, true);
    }
}

void app_hid_device_send_consumer_ctrl_key(uint8_t ctrl_key)
{
    struct BT_DEVICE_T *curr_device = NULL;
    int i = 0;

    DEBUG_VERBOSE(1, "%s", __func__);

    for (i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if (!curr_device->acl_is_connected)
        {
            DEBUG_VERBOSE(2, "%s acl d%x is not connected", __func__, i);
            continue;
        }
        btif_hid_consumer_send_ctrl_key(curr_device->hid_channel, ctrl_key);
        btif_hid_consumer_send_ctrl_key(curr_device->hid_channel, HID_CONSUMER_CTRL_KEY_NULL);
    }
}

bt_status_t app_hid_device_send_sensor_report(const bt_bdaddr_t *remote, const struct hid_sensor_report_t *report)
{
    uint32_t a, b, c, d;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(remote);
    if (!curr_device)
    {
        DEBUG_VERBOSE(0, "app_hid_device_send_sensor_report: %02x:%02x:***:%02x not connected",
            remote->address[0], remote->address[1], remote->address[5]);
        return BT_STS_FAILED;
    }

    a = (((uint32_t)((uint16_t)report->ry)) << 16) | ((uint16_t)report->rx);
    b = (((uint32_t)((uint16_t)report->vx)) << 16) | ((uint16_t)report->rz);
    c = (((uint32_t)((uint16_t)report->vz)) << 16) | ((uint16_t)report->vy);
    d = (((uint32_t)curr_device->device_id) << 8) | report->counter;

    app_bt_call_func_in_bt_thread(a, b, c, d, (uint32_t)(uintptr_t)btif_hid_sensor_send_input_report);
    return BT_STS_SUCCESS;
}

bt_status_t app_hid_device_process_sensor_report(const bt_bdaddr_t *remote, const struct hid_sensor_report_t *report)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(remote);

    if (!curr_device || !curr_device->hid_conn_flag)
    {
        DEBUG_VERBOSE(0, "app_hid_device_process_sensor_report: not connected");
        return BT_STS_FAILED;
    }

    curr_device->wait_send_capture_key = false;

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (bts_tws_channel_is_connected())
    {
        uint8_t ibrt_role = bts_bt_sink_conn_get_ibrt_role(&curr_device->remote);
        DEBUG_VERBOSE(3, "(d%x) %s role %d", curr_device->device_id, __func__, ibrt_role);

        if (BT_IBRT_MASTER == ibrt_role)
        {
            app_hid_device_send_sensor_report(remote, report);
        }
        else if (BT_IBRT_SLAVE == ibrt_role)
        {
            app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_HID_SENSOR_REPORT, (uint32_t)(uintptr_t)report, 0);
        }
    }
    else
    {
        app_hid_device_send_sensor_report(remote, report);
    }
#else
    app_hid_device_send_sensor_report(remote, report);
#endif

    return BT_STS_SUCCESS;
}

bt_status_t app_hid_device_connect(const bt_bdaddr_t *remote)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(remote);

    if (!curr_device)
    {
        DEBUG_VERBOSE(0, "%s: no connection", __func__);
        return BT_STS_FAILED;
    }

    if (curr_device->hid_conn_flag)
    {
        DEBUG_VERBOSE(0, "(d%x) %s: hid already connected", curr_device->device_id, __func__);
        return BT_STS_FAILED;
    }

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    app_ibrt_internal_profile_connect(curr_device->device_id, APP_IBRT_HID_PROFILE_ID, false);
#else
    app_hid_device_profile_connect(&curr_device->remote, false);
#endif

    return BT_STS_SUCCESS;
}

bt_status_t app_hid_device_disconnect(const bt_bdaddr_t *remote)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(remote);

    if (!curr_device)
    {
        DEBUG_VERBOSE(0, "app_hid_device_disconnect: no connection");
        return BT_STS_FAILED;
    }

    if (!curr_device->hid_conn_flag)
    {
        DEBUG_VERBOSE(0, "(d%x) %s: hid not connected", curr_device->device_id, __func__);
        return BT_STS_FAILED;
    }

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    app_ibrt_internal_profile_disconnect(curr_device->device_id, APP_IBRT_HID_PROFILE_ID);
#else
    app_hid_device_profile_disconnect(&curr_device->remote);
#endif

    return BT_STS_SUCCESS;
}

bt_status_t app_hid_device_send_keyboard_report(const bt_bdaddr_t *remote, uint8_t modifier_key, uint8_t key_code)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(remote);
    if (!curr_device)
    {
        DEBUG_VERBOSE(0, "app_hid_device_send_keyboard_report: %02x:%02x:***:%02x not connected",
            remote->address[0], remote->address[1], remote->address[5]);
        return BT_STS_FAILED;
    }

    if (!curr_device->hid_channel)
    {
        DEBUG_WARNING(0, "%s: hid channel is null, HID profile not established", __func__);
        return BT_STS_FAILED;
    }

    app_bt_call_func_in_bt_thread((uint32_t)(uintptr_t)curr_device->hid_channel,
        modifier_key, key_code, 0, (uint32_t)(uintptr_t)btif_hid_keyboard_input_report);
    return BT_STS_SUCCESS;
}

bt_status_t app_hid_device_send_mouse_report(const bt_bdaddr_t *remote, int8_t x_pos, int8_t y_pos, uint8_t clk_buttons)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(remote);
    if (!curr_device)
    {
        DEBUG_VERBOSE(0, "app_hid_device_send_mouse_report: %02x:%02x:***:%02x not connected",
            remote->address[0], remote->address[1], remote->address[5]);
        return BT_STS_FAILED;
    }

    if (!curr_device->hid_channel)
    {
        DEBUG_WARNING(0, "%s: hid channel is null, HID profile not established", __func__);
        return BT_STS_FAILED;
    }

    app_bt_call_func_in_bt_thread((uint32_t)(uintptr_t)curr_device->hid_channel,
        (uint32_t)x_pos, (uint32_t)y_pos, clk_buttons, (uint32_t)(uintptr_t)btif_hid_mouse_input_report);

    if (app_bt_manager.config.hid_capture_non_invade_mode)
    {
        app_bt_hid_start_disc_wait_timer((uint8_t)curr_device->device_id);
    }

    return BT_STS_SUCCESS;
}

bt_status_t app_hid_device_send_mouse_control_report(const bt_bdaddr_t *remote, uint8_t ctl_buttons)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(remote);
    if (!curr_device)
    {
        DEBUG_VERBOSE(0, "app_hid_device_send_mouse_control_report: %02x:%02x:***:%02x not connected",
            remote->address[0], remote->address[1], remote->address[5]);
        return BT_STS_FAILED;
    }

    if (!curr_device->hid_channel)
    {
        DEBUG_WARNING(0, "%s: hid channel is null, HID profile not established", __func__);
        return BT_STS_FAILED;
    }

    app_bt_call_func_in_bt_thread((uint32_t)(uintptr_t)curr_device->hid_channel,
        (uint32_t)ctl_buttons, 0, 0, (uint32_t)(uintptr_t)btif_hid_mouse_control_report);

    if (app_bt_manager.config.hid_capture_non_invade_mode)
    {
        app_bt_hid_start_disc_wait_timer((uint8_t)curr_device->device_id);
    }

    return BT_STS_SUCCESS;
}

static bool hid_device_initialized = false;
bt_status_t app_hid_device_init(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
    DEBUG_INFO(2, "%s sink_enable %d", __func__, bt_host_cfg->bt_sink_enable);

    if (hid_device_initialized)
    {
        return BT_STS_SUCCESS;
    }

    hid_device_initialized = true;

    btif_hid_init(app_bt_hid_device_callback);

    if (bt_host_cfg->bt_sink_enable)
    {
        struct BT_DEVICE_T *curr_device = NULL;
        for (int i = 0; i < BT_DEVICE_NUM; ++i)
        {
            curr_device = app_bt_get_device(i);
            curr_device->hid_channel = btif_hid_channel_alloc_and_init(i, true, (btif_hid_callback_t)app_bt_hid_device_callback);
            if (i == 0)
            {
                curr_device->capture_wait_timer_id = osTimerCreate(osTimer(BT_HID_CAPTURE_WAIT_TIMER0), osTimerOnce, (void *)i);
                curr_device->hid_wait_disc_timer_id = osTimerCreate(osTimer(BT_HID_DISC_CHAN_TIMER0), osTimerOnce, (void *)i);
            }
#if BT_DEVICE_NUM > 1
            else if (i == 1)
            {
                curr_device->capture_wait_timer_id = osTimerCreate(osTimer(BT_HID_CAPTURE_WAIT_TIMER1), osTimerOnce, (void *)i);
                curr_device->hid_wait_disc_timer_id = osTimerCreate(osTimer(BT_HID_DISC_CHAN_TIMER1), osTimerOnce, (void *)i);
            }
#endif
#if BT_DEVICE_NUM > 2
            else if (i == 2)
            {
                curr_device->capture_wait_timer_id = osTimerCreate(osTimer(BT_HID_CAPTURE_WAIT_TIMER2), osTimerOnce, (void *)i);
                curr_device->hid_wait_disc_timer_id = osTimerCreate(osTimer(BT_HID_DISC_CHAN_TIMER2), osTimerOnce, (void *)i);
            }
#endif
            curr_device->hid_conn_flag = false;
            curr_device->wait_send_capture_key = false;
        }
    }

    return BT_STS_SUCCESS;
}

#endif /*BT_HID_DEVICE*/
