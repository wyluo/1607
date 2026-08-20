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

#include "bta_panu_api.h"
#include "bts_panu_api.h"
#include "co_log.h"

#define TAG "BTA_PANU"

void bta_panu_register_callbacks(bt_panu_register_t *panu_register_callbacks)
{
    if (panu_register_callbacks == NULL)
    {
        DEBUG_WARNING(0, "%s: panu_register_callbacks is NULL", __func__);
        return;
    }

    bts_panu_register_callbacks(panu_register_callbacks);
}

bool bta_panu_is_connected(const bt_bdaddr_t *remote_addr)
{
    if (remote_addr == NULL)
    {
        DEBUG_WARNING(0, "%s: remote_addr is NULL", __func__);
        return false;
    }

    bool result = bts_panu_is_connected(remote_addr);
    DEBUG_VERBOSE(2, "%s: PANU connected - remote:%02x:*:*:*:%02x:%02x, %d",
                  __func__,
                  BTS_PANU_PRINT_MAC(remote_addr),
                  result);

    return result;
}

int bta_panu_connect_profile(const bt_bdaddr_t *remote_addr)
{
    if (remote_addr == NULL)
    {
        DEBUG_WARNING(0, "%s: remote_addr is NULL", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    // Only PANU_NA role is supported for current products
    int ret = bts_panu_connect(remote_addr, PANU_ROLE_NA);
    if (ret == BTS_PANU_SUCCESS)
    {
        DEBUG_INFO(1, "%s: PANU connect req - remote:%02x:*:*:*:%02x:%02x (NA)",
                   __func__,
                   BTS_PANU_PRINT_MAC(remote_addr));
    }
    else
    {
        DEBUG_WARNING(0, "%s: PANU connect fail - remote:%02x:*:*:*:%02x:%02x, ret:%d",
                      __func__,
                      BTS_PANU_PRINT_MAC(remote_addr),
                      ret);
    }

    return ret;
}

void bta_panu_disconnect_profile(const bt_bdaddr_t *remote_addr)
{
    if (remote_addr == NULL)
    {
        DEBUG_WARNING(0, "%s: remote_addr is NULL", __func__);
        return;
    }

    bts_panu_disconnect(remote_addr);
}

int bta_panu_send_ARP_protocol_data(const bt_bdaddr_t *remote_addr,
                                    const uint8_t *payload_data,
                                    uint16_t payload_length)
{
    if (remote_addr == NULL)
    {
        DEBUG_WARNING(0, "%s: remote_addr is NULL", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    if (payload_data == NULL)
    {
        DEBUG_WARNING(0, "%s: payload_data is NULL", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    if (payload_length == 0)
    {
        DEBUG_WARNING(0, "%s: payload_length is 0", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    int ret = bts_panu_send_ARP_protocol_data(remote_addr, payload_data, payload_length);
    DEBUG_VERBOSE(2, "%s: Send ARP - remote:%02x:*:*:*:%02x:%02x, len:%d, ret:%d",
                  __func__,
                  BTS_PANU_PRINT_MAC(remote_addr),
                  payload_length, ret);

    return ret;
}

int bta_panu_send_IPv4_protocol_data(const bt_bdaddr_t *remote_addr,
                                     const uint8_t *payload_data,
                                     uint16_t payload_length)
{
    if (remote_addr == NULL)
    {
        DEBUG_WARNING(0, "%s: remote_addr is NULL", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    if (payload_data == NULL)
    {
        DEBUG_WARNING(0, "%s: payload_data is NULL", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    if (payload_length == 0)
    {
        DEBUG_WARNING(0, "%s: payload_length is 0", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    int ret = bts_panu_send_IPv4_protocol_data(remote_addr, payload_data, payload_length);
    DEBUG_VERBOSE(2, "%s: Send IPv4 - remote:%02x:*:*:*:%02x:%02x, len:%d, ret:%d",
                  __func__,
                  BTS_PANU_PRINT_MAC(remote_addr),
                  payload_length, ret);

    return ret;
}

int bta_panu_send_IPv6_protocol_data(const bt_bdaddr_t *remote_addr,
                                     const uint8_t *payload_data,
                                     uint16_t payload_length)
{
    if (remote_addr == NULL)
    {
        DEBUG_WARNING(0, "%s: remote_addr is NULL", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    if (payload_data == NULL)
    {
        DEBUG_WARNING(0, "%s: payload_data is NULL", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    if (payload_length == 0)
    {
        DEBUG_WARNING(0, "%s: payload_length is 0", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    int ret = bts_panu_send_IPv6_protocol_data(remote_addr, payload_data, payload_length);
    DEBUG_VERBOSE(2, "%s: Send IPv6 - remote:%02x:*:*:*:%02x:%02x, len:%d, ret:%d",
                  __func__,
                  BTS_PANU_PRINT_MAC(remote_addr),
                  payload_length, ret);

    return ret;
}

int bta_panu_send_address_specified_protocol_data(const bt_bdaddr_t *remote_addr,
                                                 const bt_panu_ethernet_data_info *data)
{
    if (remote_addr == NULL)
    {
        DEBUG_WARNING(0, "%s: remote_addr is NULL", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    if (data == NULL)
    {
        DEBUG_WARNING(0, "%s: ethernet data info is NULL", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    if (data->payload_data == NULL)
    {
        DEBUG_WARNING(0, "%s: payload_data is NULL", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    if (data->payload_length == 0)
    {
        DEBUG_WARNING(0, "%s: payload_length is 0", __func__);
        return BTS_PANU_ERR_INVALID_PARAM;
    }

    int ret = bts_panu_send_address_specified_protocol_data(remote_addr, data);
    DEBUG_VERBOSE(2, "%s: Send eth data - remote:%02x:*:*:*:%02x:%02x, proto:0x%04x, len:%d, ret:%d",
                  __func__,
                  BTS_PANU_PRINT_MAC(remote_addr),
                  data->network_protocol_type, data->payload_length, ret);

    return ret;
}

void bta_panu_init(void)
{
    static bool initialized = false;
    if (initialized)
    {
        DEBUG_VERBOSE(1, "%s: PANU already initialized", __func__);
        return;
    }

    bts_panu_init();
    initialized = true;

    DEBUG_INFO(1, "%s: PANU initialized successfully (NA role only)", __func__);
}

#endif