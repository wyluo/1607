/****************************************************************************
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

#include "bts_rl2c_api.h"

#include "bes_me_api.h"
#include "bthost_logger.h"

#include "l2cap_i.h"

#define DEFAULT_TX_CREDITS 3

typedef struct
{
    struct co_list_node node;

    uint16_t psm;
    bt_rl2c_callbacks_t callbacks;

    uint16_t tx_credits;
} rl2c_port_t;

typedef struct
{
    bool init_done;
    struct co_list_node port_list;
} rl2c_context_t;

static rl2c_context_t g_rl2c_context;

static rl2c_port_t *rl2c_port_find(uint16_t psm)
{
    rl2c_port_t *port = NULL;
    struct co_list_node *node = NULL;

    colist_iterate(node, &g_rl2c_context.port_list)
    {
        if (NULL == node)
        {
            break;
        }

        port = colist_structure(node, rl2c_port_t, node);
        if (port && port->psm == psm)
        {
            break;
        }

        port = NULL;
    }

    return port;
}

static rl2c_port_t *rl2c_port_add(void)
{
    rl2c_port_t *port = (rl2c_port_t *)bes_bt_buf_malloc(sizeof(rl2c_port_t));
    memset(port, 0, sizeof(*port));

    colist_addto_tail(&port->node, &g_rl2c_context.port_list);

    return port;
}

static void rl2c_port_del(rl2c_port_t *port)
{
    colist_delete(&port->node);
    bes_bt_buf_free(port);
}

static void check_init_done(void)
{
    if (g_rl2c_context.init_done)
    {
        return;
    }

    g_rl2c_context.init_done = true;

    INIT_LIST_HEAD(&g_rl2c_context.port_list);
}

static bool rl2c_l2cap_accept_handler(const bt_l2cap_accept_t *accept)
{
    const rl2c_port_t *port = rl2c_port_find(accept->remote_req_psm);
    if (NULL == port)
    {
        return false;
    }

    if (NULL == port->callbacks.conn_req_cb)
    {
        return true;
    }

    return port->callbacks.conn_req_cb(accept->addr_type, &accept->peer_addr);
}

extern l2cap_conn_t *l2cap_get_conn_by_handle(hci_conn_type_t conn_type, uint16_t conn_handle);
static void rl2c_l2cap_event_handler(bt_l2cap_event_t event, const bt_l2cap_param_t *param)
{
    const l2cap_conn_t *l2cap_conn = l2cap_get_conn_by_handle(param->conn_type, param->connhdl);
    if (NULL == l2cap_conn)
    {
        return;
    }

    const l2cap_channel_t *l2cap_channel = l2cap_channel_search_dcid(l2cap_conn, param->remote_cid);
    if (NULL == l2cap_channel)
    {
        return;
    }

    rl2c_port_t *port = rl2c_port_find(l2cap_channel->psm_remote);
    if (NULL == port || NULL == port->callbacks.event_cb)
    {
        return;
    }

    LOG_I("%s 0x%04x event=0x%x credits=%d", __func__, port->psm, event, port->tx_credits);

    bt_rl2c_event_params_t rl2c_param = {};
    rl2c_param.connhdl = param->l2cap_handle;
    rl2c_param.error_code = param->error_code;

    switch (event)
    {
    case BT_L2CAP_EVENT_OPENED:
        port->tx_credits = DEFAULT_TX_CREDITS;

        rl2c_param.params.open.is_initiator = param->is_initiator;
        port->callbacks.event_cb(param->addr_type, &param->peer_addr, BT_RL2C_EVENT_OPEN, &rl2c_param);
        break;
    case BT_L2CAP_EVENT_CLOSED:
        port->tx_credits = 0;
        port->callbacks.event_cb(param->addr_type, &param->peer_addr, BT_RL2C_EVENT_CLOSED, &rl2c_param);
        break;
    case BT_L2CAP_EVENT_TX_DONE:
        ++port->tx_credits;
        port->tx_credits = MIN(DEFAULT_TX_CREDITS, port->tx_credits);

        rl2c_param.params.send_done.context = param->tx_priv_rx_ppb;
        rl2c_param.params.send_done.tx_credits = port->tx_credits;
        port->callbacks.event_cb(param->addr_type, &param->peer_addr, BT_RL2C_EVENT_SEND_DONE, &rl2c_param);
        break;
    case BT_L2CAP_EVENT_RX_DATA:
    {
        struct pp_buff *ppb = (struct pp_buff *)param->tx_priv_rx_ppb;
        rl2c_param.params.recv_data.size = ppb->len;
        rl2c_param.params.recv_data.data = ppb_get_data(ppb);
        port->callbacks.event_cb(param->addr_type, &param->peer_addr, BT_RL2C_EVENT_RECV_DATA, &rl2c_param);
    }
        break;
    default:
        break;
    }
}

static int rl2c_l2cap_callback(uintptr_t connhdl, bt_l2cap_event_t event, bt_l2cap_callback_param_t param)
{
    if (BT_L2CAP_EVENT_ACCEPT == event)
    {
        bool accept = rl2c_l2cap_accept_handler(param.accept);
        return accept ? BT_L2CAP_ACCEPT_REQ : BT_L2CAP_REJECT_REQ;
    }
    else
    {
        rl2c_l2cap_event_handler(event, param.opened);
        return 0;
    }
}

bool bts_rl2c_create_port(uint16_t psm, const bt_rl2c_callbacks_t *callbacks)
{
    bool ret = false;
    rl2c_port_t *port = NULL;

    osapi_lock_stack();

    check_init_done();

    if (rl2c_port_find(psm))
    {
        goto label_unlock;
    }

    port = rl2c_port_add();
    port->psm = psm;
    port->callbacks = *callbacks;

    bt_l2cap_create_port(psm, rl2c_l2cap_callback);
    ret = true;

label_unlock:
    osapi_unlock_stack();
    return ret;
}

bool bts_rl2c_remove_port(uint16_t psm)
{
    bool ret = false;

    osapi_lock_stack();
    rl2c_port_t *port = rl2c_port_find(psm);
    if (NULL == port)
    {
        goto label_unlock;
    }

    bt_l2cap_remove_port(psm);
    rl2c_port_del(port);
    ret = true;

label_unlock:
    osapi_unlock_stack();
    return ret;
}

bool bts_rl2c_listen(uint16_t psm)
{
    if (NULL == rl2c_port_find(psm))
    {
        return false;
    }

    bt_l2cap_channel_listen(psm);
    return true;
}

bool bts_rl2c_send_data(bt_rl2c_connhdl_t rl2c_handle, const uint8_t *data, uint16_t size, void *context)
{
    bool ret = false;
    rl2c_port_t *port = NULL;

    osapi_lock_stack();

    l2cap_channel_t *channel = l2cap_channel_search_l2caphandle(rl2c_handle, NULL); // both bt and le
    if (NULL == channel)
    {
        goto label_unlock;
    }

    port = rl2c_port_find(channel->psm_remote);
    if (NULL == port || 0 == port->tx_credits)
    {
        goto label_unlock;
    }

    --port->tx_credits;
    bt_l2cap_send_packet(channel->conn->conn_handle, rl2c_handle, data, size, context);
    ret = true;

label_unlock:
    osapi_unlock_stack();
    return ret;
}
