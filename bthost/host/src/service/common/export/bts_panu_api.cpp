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

#ifdef BT_PAN_SUPPORT

#include "bts_panu_api.h"
#include "pan_api.h"
#include "bt_if.h"
#include "app_bt.h"
#include "co_log.h"
#include "nvrecord_bt.h"
#include "string.h"

#define TAG "BTS_PANU"

static bt_panu_register_t *g_panu_register_callback = NULL;
static struct
{
    struct btif_pan_channel_t *channel;
    bt_bdaddr_t remote_addr;
    bt_panu_role_t role;
    bool is_connected;
} g_panu_devices[BT_DEVICE_NUM] = {0};

/**
 * @brief Convert bt_panu_role_t to pan_role_enum
 */
static pan_role_enum bts_panu_convert_role(bt_panu_role_t role)
{
    switch (role)
    {
        case PANU_ROLE_NA:
            return PAN_PANU_NA;
        case PANU_ROLE_GN:
            return PAN_PANU_GN;
        case PANU_ROLE_DIRECT:
            return PAN_PANU_DIRECT;
        default:
            DEBUG_WARNING(0, "%s: invalid PANU role %d!", __func__, role);
            return PAN_PANU_NA;
    }
}

/**
 * @brief Get device ID by remote address
 */
static uint8_t bts_panu_get_device_id_by_addr(const bt_bdaddr_t *remote_addr)
{
    if (!remote_addr)
    {
        DEBUG_WARNING(0, "%s: invalid remote address!", __func__);
        return BT_DEVICE_INVALID_ID;
    }

    for (uint8_t i = 0; i < BT_DEVICE_NUM; i++)
    {
        if (memcmp(&g_panu_devices[i].remote_addr, remote_addr, sizeof(bt_bdaddr_t)) == 0)
        {
            return i;
        }
    }

    // Allocate new device ID if available
    for (uint8_t i = 0; i < BT_DEVICE_NUM; i++)
    {
        if (g_panu_devices[i].channel == NULL)
        {
            return i;
        }
    }

    DEBUG_WARNING(0, "%s: no available device ID for remote addr!", __func__);
    return BT_DEVICE_INVALID_ID;
}

/**
 * @brief PANU callback function for btif layer
 */
static void bts_panu_callback(uint8_t device_id, struct btif_pan_channel_t *pan_ctl,
                              const struct pan_callback_parm_t *param)
{
    if (device_id >= BT_DEVICE_NUM || !g_panu_devices[device_id].channel)
    {
        DEBUG_WARNING(0, "%s: invalid device ID %d!", __func__, device_id);
        return;
    }

    const bt_bdaddr_t *remote_addr = &g_panu_devices[device_id].remote_addr;
    const struct pan_ethernet_data *ethernet_data = NULL;
    uint16_t protocol_type = 0;
    uint16_t payload_length = 0;
    uint8_t *payload_data = NULL;

    if (device_id == BT_DEVICE_INVALID_ID && param->pan_event == PAN_EVENT_CHANNEL_CLOSED)
    {
        DEBUG_VERBOSE(2, "%s: ACL create error (code:0x%02x)", __func__, param->error_code);
        return;
    }

    switch (param->pan_event)
    {
        case PAN_EVENT_CHANNEL_OPENED:
            g_panu_devices[device_id].is_connected = (param->error_code == PAN_SUCCESS);
            if (g_panu_register_callback && g_panu_register_callback->panu_opened)
            {
                g_panu_register_callback->panu_opened(remote_addr, g_panu_devices[device_id].is_connected);
            }
            DEBUG_INFO(1, "%s: PANU channel %s (remote:%02x:*:*:*:%02x:%02x)",
                       __func__,
                       g_panu_devices[device_id].is_connected ? "opened" : "open failed",
                       BTS_PANU_PRINT_MAC(remote_addr));
            break;

        case PAN_EVENT_CHANNEL_CLOSED:
            g_panu_devices[device_id].is_connected = false;
            if (g_panu_register_callback && g_panu_register_callback->panu_closed)
            {
                g_panu_register_callback->panu_closed(remote_addr, param->error_code);
            }
            DEBUG_INFO(1, "%s: PANU channel closed (remote:%02x:*:*:*:%02x:%02x, err:0x%02x)",
                       __func__,
                       BTS_PANU_PRINT_MAC(remote_addr),
                       param->error_code);
            break;

        case PAN_EVENT_ETHERNET_DATA_IND:
            ethernet_data = &param->ethernet_data;
            protocol_type = btif_pan_ethernet_protocol_type(ethernet_data);
            payload_length = btif_pan_ethernet_payload_length(ethernet_data);
            payload_data = btif_pan_ethernet_protocol_payload(ethernet_data);

            switch (protocol_type)
            {
                case PAN_PROTOCOL_ARP:
                    if (g_panu_register_callback && g_panu_register_callback->panu_receive_ARP_protocol_data)
                    {
                        g_panu_register_callback->panu_receive_ARP_protocol_data(remote_addr, payload_data, payload_length);
                    }
                    break;
                case PAN_PROTOCOL_IP:
                    if (g_panu_register_callback && g_panu_register_callback->panu_receive_IPv4_protocol_data)
                    {
                        g_panu_register_callback->panu_receive_IPv4_protocol_data(remote_addr, payload_data, payload_length);
                    }
                    break;
                case PAN_PROTOCOL_IPV6:
                    if (g_panu_register_callback && g_panu_register_callback->panu_receive_IPv6_protocol_data)
                    {
                        g_panu_register_callback->panu_receive_IPv6_protocol_data(remote_addr, payload_data, payload_length);
                    }
                    break;
                default:
                    DEBUG_VERBOSE(3, "%s: unhandled protocol type 0x%04x", __func__, protocol_type);
                    break;
            }
            break;

        default:
            DEBUG_VERBOSE(2, "%s: unknown PAN event %d", __func__, param->pan_event);
            break;
    }
}

void bts_panu_register_callbacks(bt_panu_register_t *panu_register_callbacks)
{
    if (!panu_register_callbacks)
    {
        DEBUG_WARNING(0, "%s: invalid callback pointer!", __func__);
        return;
    }
    g_panu_register_callback = panu_register_callbacks;
    DEBUG_INFO(1, "%s: PANU callbacks registered", __func__);
}

bool bts_panu_is_connected(const bt_bdaddr_t *remote_addr)
{
    uint8_t device_id = bts_panu_get_device_id_by_addr(remote_addr);
    if (device_id == BT_DEVICE_INVALID_ID)
    {
        return false;
    }

    bool connected = false;
    btif_osapi_lock_stack();
    if (g_panu_devices[device_id].channel)
    {
        connected = btif_pan_is_connected(g_panu_devices[device_id].channel) &&
                    g_panu_devices[device_id].is_connected;
    }
    btif_osapi_unlock_stack();

    return connected;
}

int bts_panu_connect(const bt_bdaddr_t *remote_addr, bt_panu_role_t role)
{
    if (!remote_addr)
    {
        DEBUG_WARNING(0, "%s: invalid remote address!", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    // Only PANU_NA is supported currently
    if (role != PANU_ROLE_NA)
    {
        DEBUG_WARNING(0, "%s: only PANU_ROLE_NA is supported (req:%d)",
                      __func__, role);
        return BTS_PANU_ERR_UNSUPPORTED_ROLE;
    }

    uint8_t device_id = bts_panu_get_device_id_by_addr(remote_addr);
    if (device_id == BT_DEVICE_INVALID_ID)
    {
        DEBUG_WARNING(0, "%s: no device ID available!", __func__);
        return BTS_PANU_ERR_NO_DEVICE_ID;
    }

    // Allocate PANU channel if not exist
    if (!g_panu_devices[device_id].channel)
    {
        g_panu_devices[device_id].channel = btif_alloc_pan_channel(
                                                device_id,
                                                bts_panu_convert_role(role)
                                            );
        g_panu_devices[device_id].role = role;

        if (!g_panu_devices[device_id].channel)
        {
            DEBUG_WARNING(0, "%s: allocate PANU channel failed!", __func__);
            return BTS_PANU_ERR_CHANNEL_ALLOC_FAIL;
        }
    }

    memcpy(&g_panu_devices[device_id].remote_addr, remote_addr, sizeof(bt_bdaddr_t));

    // Call btif_pan_connect in BT thread
    bes_bt_call_custom_function_in_bt_thread(
        (uint32_t)remote_addr,
        (uint32_t)NULL,
        (uint32_t)btif_pan_connect
    );

    DEBUG_INFO(1, "%s: connect to PANU (remote:%02x:*:*:*:%02x:%02x, role:NA)",
               __func__,
               BTS_PANU_PRINT_MAC(remote_addr));

    return BTS_PANU_SUCCESS;
}

void bts_panu_disconnect(const bt_bdaddr_t *remote_addr)
{
    uint8_t device_id = bts_panu_get_device_id_by_addr(remote_addr);
    if (device_id == BT_DEVICE_INVALID_ID || !g_panu_devices[device_id].channel)
    {
        DEBUG_WARNING(0, "%s: no connected PANU channel!", __func__);
        return;
    }

    // Call btif_pan_disconnect in BT thread
    bes_bt_call_custom_function_in_bt_thread(
        (uint32_t)(uintptr_t)g_panu_devices[device_id].channel,
        (uint32_t)NULL,
        (uint32_t)(uintptr_t)btif_pan_disconnect
    );

    DEBUG_INFO(1, "%s: disconnect PANU (remote:%02x:*:*:*:%02x:%02x)",
               __func__,
               BTS_PANU_PRINT_MAC(remote_addr));
}

int bts_panu_send_ARP_protocol_data(const bt_bdaddr_t *remote_addr,
                                    const uint8_t *payload_data,
                                    uint16_t payload_length)
{
    if (!remote_addr || !payload_data || payload_length == 0)
    {
        DEBUG_WARNING(0, "%s: invalid parameters!", __func__);
        return PAN_ERROR;
    }

    uint8_t device_id = bts_panu_get_device_id_by_addr(remote_addr);
    if (device_id == BT_DEVICE_INVALID_ID ||
        !g_panu_devices[device_id].channel ||
        !g_panu_devices[device_id].is_connected)
    {
        DEBUG_WARNING(0, "%s: PANU not connected (remote:%02x:*:*:*:%02x:%02x)",
                      __func__,
                      BTS_PANU_PRINT_MAC(remote_addr));
        return BTS_PANU_ERR_NOT_CONNECTED;
    }

    int ret = btif_pan_send_ethernet_data(
                g_panu_devices[device_id].channel,
                PAN_PROTOCOL_ARP,
                payload_data,
                payload_length
              );
    if (ret != PAN_SUCCESS)
    {
        DEBUG_VERBOSE(2, "%s: send ARP data failed (ret:%d)", __func__, ret);
    }

    return ret;
}

int bts_panu_send_IPv4_protocol_data(const bt_bdaddr_t *remote_addr,
                                     const uint8_t *payload_data,
                                     uint16_t payload_length)
{
    if (!remote_addr || !payload_data || payload_length == 0)
    {
        DEBUG_WARNING(0, "%s: invalid parameters!", __func__);
        return PAN_ERROR;
    }

    uint8_t device_id = bts_panu_get_device_id_by_addr(remote_addr);
    if (device_id == BT_DEVICE_INVALID_ID ||
        !g_panu_devices[device_id].channel ||
        !g_panu_devices[device_id].is_connected)
    {
        DEBUG_WARNING(0, "%s: PANU not connected (remote:%02x:*:*:*:%02x:%02x)",
                      __func__,
                      BTS_PANU_PRINT_MAC(remote_addr));
        return BTS_PANU_ERR_NOT_CONNECTED;
    }

    int ret = btif_pan_send_ethernet_data(
                g_panu_devices[device_id].channel,
                PAN_PROTOCOL_IP,
                payload_data,
                payload_length
              );
    if (ret != PAN_SUCCESS)
    {
        DEBUG_VERBOSE(2, "%s: send IPv4 data failed (ret:%d)", __func__, ret);
    }

    return ret;
}

int bts_panu_send_IPv6_protocol_data(const bt_bdaddr_t *remote_addr,
                                     const uint8_t *payload_data,
                                     uint16_t payload_length)
{
    if (!remote_addr || !payload_data || payload_length == 0)
    {
        DEBUG_WARNING(0, "%s: invalid parameters!", __func__);
        return PAN_ERROR;
    }

    uint8_t device_id = bts_panu_get_device_id_by_addr(remote_addr);
    if (device_id == BT_DEVICE_INVALID_ID ||
        !g_panu_devices[device_id].channel ||
        !g_panu_devices[device_id].is_connected)
    {
        DEBUG_WARNING(0, "%s: PANU not connected (remote:%02x:*:*:*:%02x:%02x)",
                      __func__,
                      BTS_PANU_PRINT_MAC(remote_addr));
        return BTS_PANU_ERR_NOT_CONNECTED;
    }

    int ret = btif_pan_send_ethernet_data(
                g_panu_devices[device_id].channel,
                PAN_PROTOCOL_IPV6,
                payload_data,
                payload_length
              );
    if (ret != PAN_SUCCESS)
    {
        DEBUG_VERBOSE(2, "%s: send IPv6 data failed (ret:%d)", __func__, ret);
    }

    return ret;
}

int bts_panu_send_address_specified_protocol_data(const bt_bdaddr_t *remote_addr,
                                                 const bt_panu_ethernet_data_info *data)
{
    if (!remote_addr || !data || !data->payload_data || data->payload_length == 0)
    {
        DEBUG_WARNING(0, "%s: invalid parameters!", __func__);
        return PAN_ERROR;
    }

    uint8_t device_id = bts_panu_get_device_id_by_addr(remote_addr);
    if (device_id == BT_DEVICE_INVALID_ID ||
        !g_panu_devices[device_id].channel ||
        !g_panu_devices[device_id].is_connected)
    {
        DEBUG_WARNING(0, "%s: PANU not connected (remote:%02x:*:*:*:%02x:%02x)",
                      __func__,
                      BTS_PANU_PRINT_MAC(remote_addr));
        return BTS_PANU_ERR_NOT_CONNECTED;
    }

    int ret = PAN_ERROR;
    if (!app_bt_is_besbt_thread())
    {
        if (btif_pan_can_send_data())
        {
            ret = btif_pan_send_data_sem_wait();
            if (ret > 0)
            {
                btif_pan_send_data_event_ind();
                ret = btif_pan_send_address_specified_ethernet_data(
                        g_panu_devices[device_id].channel,
                        (const pan_ethernet_data_info *)data
                      );
            }
        }
        else
        {
            ret = btif_pan_send_data_sem_wait();
            if (ret > 0)
            {
                btif_pan_send_data_event_ind();
                ret = btif_pan_send_address_specified_ethernet_data(
                        g_panu_devices[device_id].channel,
                        (const pan_ethernet_data_info *)data
                      );
            }
            else
            {
                DEBUG_WARNING(0, "%s: get send sem failed!", __func__);
                ret = PAN_BUF_FULL;
            }
        }
    }
    else
    {
        if (btif_pan_can_send_data())
        {
            btif_pan_send_data_event_ind();
            ret = btif_pan_send_address_specified_ethernet_data(
                    g_panu_devices[device_id].channel,
                    (const pan_ethernet_data_info *)data
                  );
        }
        else
        {
            DEBUG_WARNING(0, "%s: TX queue full!", __func__);
            ret = PAN_BUF_FULL;
        }
    }

    if (ret != PAN_SUCCESS)
    {
        DEBUG_VERBOSE(2, "%s: send address specified data failed (ret:%d)",
                      __func__, ret);
    }

    return ret;
}

void bts_panu_init(void)
{
    static bool initialized = false;
    if (initialized)
    {
        DEBUG_VERBOSE(1, "%s: PANU already initialized", __func__);
        return;
    }

    btif_pan_init(bts_panu_callback);

    // Initialize PANU device context
    memset(g_panu_devices, 0, sizeof(g_panu_devices));
    for (int i = 0; i < BT_DEVICE_NUM; i++)
    {
        g_panu_devices[i].channel = btif_alloc_pan_channel(i, PAN_PANU_NA);
        g_panu_devices[i].role = PANU_ROLE_NA;
        g_panu_devices[i].is_connected = false;
        memset(&g_panu_devices[i].remote_addr, 0, sizeof(bt_bdaddr_t));
    }

    initialized = true;
    DEBUG_INFO(1, "%s: PANU initialized (only NA role supported)", __func__);
}

#endif