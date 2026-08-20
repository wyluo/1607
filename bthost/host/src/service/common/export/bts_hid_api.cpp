#include "adapter_service.h"
#include "app_bt.h"
#include "app_hid_device.h"
#include "app_hid_host.h"
#include "bts_hid_api.h"
#include "bthost_logger.h"

#if defined(BT_HID_DEVICE) || defined(BT_HID_HOST)
static bool hid_event_registered = false;
static bt_hid_callbacks_t *hid_cbs[BTS_HID_CB_USER_MAX];

#define HID_CBACK(P_CBACK, ...)                             \
    do                                                      \
    {                                                       \
        for (uint8_t i = 0; i < BTS_HID_CB_USER_MAX; i++)   \
        {                                                   \
            if (hid_cbs[i] && hid_cbs[i]->P_CBACK)          \
            {                                               \
                hid_cbs[i]->P_CBACK(__VA_ARGS__);           \
            }                                               \
        }                                                   \
    } while (0)

static int hid_event_callback(const bt_bdaddr_t *address, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    DEBUG_INFO(0, "%s event=%d", __func__, event);

    switch (event)
    {
        case BT_EVENT_HID_OPENED:
        {
            bt_hid_opened_t *opened = param.hid.opened;
            HID_CBACK(conn_state_cb, address, BT_HID_CONN_STATE_CONNECTED, opened->error_code);
            break;
        }
        case BT_EVENT_HID_CLOSED:
        {
            bt_hid_closed_t *closed = param.hid.closed;
            HID_CBACK(conn_state_cb, address, BT_HID_CONN_STATE_DISCONNECTED, closed->error_code);
            break;
        }
        case BT_EVENT_HID_SENSOR_STATE_CHANGED:
        {
            bt_hid_sensor_state_changed_t *changed = param.hid.changed;
            HID_CBACK(sensor_state_cb, address, changed->sensor_state, changed->error_code);
            break;
        }
        case BT_EVENT_HID_RCV_CTL_DATA:
        {
            bt_hid_ctl_data_t *ctl_data = param.hid.ctl_data;
            HID_CBACK(recv_control_data_cb, address, ctl_data->data, ctl_data->len, ctl_data->error_code);
            break;
        }
        case BT_EVENT_HID_RCV_INT_DATA:
        {
            bt_hid_int_data_t *int_data = param.hid.int_data;
            HID_CBACK(recv_interrupt_data_cb, address, int_data->data, int_data->len, int_data->error_code);
            break;
        }
        case BT_EVENT_HID_SDP_REC_DATA:
        {
            bt_hid_sdp_rec_t *sdp_data = param.hid.sdp_data;
            bt_hid_sdp_record_t record = {0};
            record.hid_version = sdp_data->hid_version;
            record.parser_version = sdp_data->parser_version;
            record.device_subclass = sdp_data->device_subclass;
            record.contry_code = sdp_data->contry_code;
            record.virtual_cable = sdp_data->virtual_cable;
            record.reconnect_initiate = sdp_data->reconnect_initiate;
            record.boot_device = sdp_data->boot_device;
            record.decrp_count = sdp_data->decrp_count;
            for (uint8_t i = 0; i < record.decrp_count; i++)
            {
                record.decrp[i].descriptor_type = sdp_data->decrp[i].descriptor_type;
                record.decrp[i].descriptor_list_len = sdp_data->decrp[i].descriptor_list_len;
                record.decrp[i].descriptor_list_data = sdp_data->decrp[i].descriptor_list_data;
            }
            HID_CBACK(recv_sdp_record_cb, address, &record, sdp_data->error_code);
            break;
        }
        case BT_EVENT_HID_TXDONE:
        {
            bt_hid_txdone_t *txdone = param.hid.txdone;
            HID_CBACK(send_done_cb, address, txdone->error_code);
            break;
        }
        default:
        {
            DEBUG_WARNING(0, "%s unknown event=%d", __func__, event);
            break;
        }
    }

    return 0;
}

void bts_hid_register_callbacks(BTS_HID_CALLBACK_USER_E user, bt_hid_callbacks_t *callbacks)
{
    if (callbacks == NULL)
    {
        DEBUG_WARNING(0, "%s invalid callbacks!", __func__);
        return;
    }

    if (user >= BTS_HID_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    hid_cbs[user] = callbacks;

    if (!hid_event_registered)
    {
        bt_add_event_callback(hid_event_callback, BT_EVENT_MASK_HID_GROUP);
        hid_event_registered = true;
    }
}

void bts_hid_deregister_callbacks(BTS_HID_CALLBACK_USER_E user)
{
    if (user >= BTS_HID_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    hid_cbs[user] = NULL;
}
#endif

/**
 ****************************************************************************************
 *    _   _ ___ ____       ____  _______     _____ ____ _____
 *   | | | |_ _|  _ \     |  _ \| ____\ \   / /_ _/ ___| ____|
 *   | |_| || || | | |    | | | |  _|  \ \ / / | | |   |  _|
 *   |  _  || || |_| |    | |_| | |___  \ V /  | | |___| |___
 *   |_| |_|___|____/     |____/|_____|  \_/  |___\____|_____|
 *
 ****************************************************************************************
 */

#ifdef BT_HID_DEVICE
static bool hid_device_initialized = false;
bts_status_t bts_hid_device_init(const bt_hidd_init_params_t *params)
{
    if (!params || !params->descriptor_list || params->descriptor_list_len == 0)
    {
        TRACE(0, "%s: invalid params", __func__);
        return BTS_ST_FAILED;
    }

    if (hid_device_initialized)
    {
        TRACE(0, "%s: already initialized", __func__);
        return BTS_ST_SUCCESS;
    }

    int status = app_hid_device_init();
    if (status != 0)
    {
        TRACE(0, "%s: app_hid_device_init failed", __func__);
        return BTS_ST_FAILED;
    }

    // Register HID SDP record with the descriptor
    bt_hid_descriptor_t descriptor;
    descriptor.descriptor_list = params->descriptor_list;
    descriptor.descriptor_list_len = params->descriptor_list_len;
    descriptor.device_subclass = params->device_subclass;
    descriptor.local_descriptor_has_report_id = params->has_report_id;

    btif_hid_init_sdp_record(&descriptor);

    hid_device_initialized = true;

    TRACE(0, "%s: initialized successfully", __func__);
    return BTS_ST_SUCCESS;
}

bts_status_t bts_hid_device_connect(const bt_bdaddr_t *address)
{
    bt_status_t status = app_hid_device_connect((bt_bdaddr_t *)address);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_hid_device_disconnect(const bt_bdaddr_t *address)
{
    bt_status_t status = app_hid_device_disconnect((bt_bdaddr_t *)address);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_hid_device_send_sensor_report(const bt_bdaddr_t *address, const bt_hid_sensor_report_t *report)
{
    bt_status_t status = app_hid_device_process_sensor_report((bt_bdaddr_t *)address, (struct hid_sensor_report_t *)report);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_hid_device_send_keyboard_report(const bt_bdaddr_t *address, uint8_t modifier_key, uint8_t key_code)
{
    bt_status_t status = app_hid_device_send_keyboard_report((bt_bdaddr_t *)address, modifier_key, key_code);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_hid_device_send_mouse_report(const bt_bdaddr_t *address, int8_t x_pos, int8_t y_pos, uint8_t clk_buttons)
{
    bt_status_t status = app_hid_device_send_mouse_report((bt_bdaddr_t *)address, x_pos, y_pos, clk_buttons);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_hid_device_send_mouse_control_report(const bt_bdaddr_t *address, uint8_t ctl_buttons)
{
    bt_status_t status = app_hid_device_send_mouse_control_report((bt_bdaddr_t *)address, ctl_buttons);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_hid_device_send_capture(const bt_bdaddr_t *address)
{
    bt_status_t status = app_hid_device_capture_process((bt_bdaddr_t *)address);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_hid_device_send_virtual_cable_unplug(const bt_bdaddr_t *address)
{
    bt_status_t status = app_hid_device_virtual_cable_unplug((bt_bdaddr_t *)address);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_hid_device_send_consumer_ctrl_request(uint8_t ctrl_key)
{
    bt_exec_async_1(false, app_hid_device_send_consumer_ctrl_key, bt_fixed_param(ctrl_key));
    return BTS_ST_FAILED;
}
#endif

/**
 ****************************************************************************************
 *    _   _ ___ ____       _   _  ___  ____ _____
 *   | | | |_ _|  _ \     | | | |/ _ \/ ___|_   _|
 *   | |_| || || | | |    | |_| | | | \___ \ | |
 *   |  _  || || |_| |    |  _  | |_| |___) || |
 *   |_| |_|___|____/     |_| |_|\___/|____/ |_|
 *
 ****************************************************************************************
 */
#ifdef BT_HID_HOST
static bool hid_host_initialized = false;

bts_status_t bts_hid_host_init(void)
{
    if (hid_host_initialized)
    {
        TRACE(0, "%s: already initialized", __func__);
        return BTS_ST_SUCCESS;
    }

    int status = app_hid_host_init();
    if (status != BT_STS_SUCCESS)
    {
        TRACE(0, "%s: app_hid_host_init failed", __func__);
        return BTS_ST_FAILED;
    }

    hid_host_initialized = true;

    TRACE(0, "%s: initialized successfully", __func__);
    return BTS_ST_SUCCESS;
}

bts_status_t bts_hid_host_connect(const bt_bdaddr_t *address)
{
    bt_status_t status = app_hid_host_connect((bt_bdaddr_t *)address);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_hid_host_disconnect(const bt_bdaddr_t *address)
{
    bt_status_t status = app_hid_host_disconnect((bt_bdaddr_t *)address);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

bts_status_t bts_hid_host_send_virtual_cable_unplug(const bt_bdaddr_t *address)
{
    bt_status_t status = app_hid_host_send_virtual_cable_unplug((bt_bdaddr_t *)address);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}
#endif