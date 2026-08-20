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
#ifdef CFG_APP_MCUS
#include "app_ble.h"
#include "gatt_service.h"
#include "ble_multi_chip_updata.h"

#define MCUS_MAX_LEN (495)

#define mcus_service_uuid_128_le 0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88
#define mcus_character_uuid_128_le 0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99

GATT_DECL_128_LE_PRI_SERVICE(g_ble_mcus_service,
    mcus_service_uuid_128_le);

GATT_DECL_128_LE_CHAR(g_ble_mcus_character,
    mcus_character_uuid_128_le,
    GATT_WR_REQ|GATT_WR_CMD|GATT_NTF_PROP,
    ATT_SEC_NONE);

GATT_DECL_CCCD_DESCRIPTOR(g_ble_mcus_desc_cccd,
    ATT_SEC_NONE);

static const gatt_attribute_t g_ble_mcus_attr_list[] = {
    /* Service */
    gatt_attribute(g_ble_mcus_service),
    /* Characteristics */
    gatt_attribute(g_ble_mcus_character),
        /* Descriptor */
        gatt_attribute(g_ble_mcus_desc_cccd),
};

static app_mcus_event_cb_t* mcus_event_cb = NULL;

static bool ntf_enabled[BLE_CONNECTION_MAX] = {0};

static bool ble_mcus_server_callback(gatt_svc_t *svc, gatt_server_event_t event, gatt_server_callback_param_t param)
{
    switch (event)
    {
        case GATT_SERV_EVENT_CHAR_WRITE:
        {
            gatt_server_char_write_t *p = param.char_write;
            if (p->value_offset != 0 || p->value_len == 0 || p->value == NULL)
            {
                return false;
            }
            uint8_t conidx = gap_zero_based_conidx(p->con_idx);
            if(mcus_event_cb && mcus_event_cb->mcus_data_received_cb)
            {
                mcus_event_cb->mcus_data_received_cb(conidx, (uint8_t *)p->value, p->value_len);
            }
            gatts_send_write_rsp(p->conn->connhdl, p->token, ATT_ERROR_NO_ERROR);
            return true;
        }
        case GATT_SERV_EVENT_DESC_WRITE:
        {
            gatt_server_desc_write_t *p = param.desc_write;
            uint16_t config = CO_COMBINE_UINT16_LE(p->value);
            bool notify_enabled = false;
            if (config & GATT_CCCD_SET_NOTIFICATION)
            {
                notify_enabled = true;
            }
            ntf_enabled[gap_zero_based_conidx(svc->con_idx)] = notify_enabled;
            uint8_t conidx = gap_zero_based_conidx(p->con_idx);
            if(mcus_event_cb && mcus_event_cb->mcus_connected_done_cb)
            {
                mcus_event_cb->mcus_connected_done_cb(conidx);
            }
            gatts_send_write_rsp(p->conn->connhdl, p->token, ATT_ERROR_NO_ERROR);
            return true;
        }
        case GATT_SERV_EVENT_DESC_READ:
        {
            gatt_server_desc_read_t *p = param.desc_read;
            uint16_t cccd_config = ntf_enabled[gap_zero_based_conidx(svc->con_idx)] ? 0x0001 : 0x0000;
            cccd_config = co_host_to_uint16_le(cccd_config);
            gatts_send_read_rsp(p->conn->connhdl, p->token, 0, (uint8_t *)&cccd_config, sizeof(uint16_t));
            return true;
        }
        case GATT_SERV_EVENT_NTF_TX_DONE:
        case GATT_SERV_EVENT_INDICATE_CFM:
        {
            gatt_server_indicate_cfm_t *p = param.confirm;
            uint8_t conidx = gap_zero_based_conidx(p->con_idx);
            if(mcus_event_cb && mcus_event_cb->mcus_tx_done_cb)
            {
                mcus_event_cb->mcus_tx_done_cb(conidx, p->error_code);
            }
            break;
        }
        case GATT_SERV_EVENT_MTU_CHANGED:
        {
            gatt_server_mtu_changed_t *p = param.mtu_changed;
            uint8_t conidx = gap_zero_based_conidx(p->con_idx);
            if(mcus_event_cb && mcus_event_cb->mcus_mtu_exchanged_done_cb)
            {
                mcus_event_cb->mcus_mtu_exchanged_done_cb(conidx, p->mtu);
            }
            break;
        }
        case GATT_SERV_EVENT_CONN_CLOSED:
        {
            gatt_server_conn_closed_t *p = param.closed;
            uint8_t conidx = gap_zero_based_conidx(p->con_idx);
            if(mcus_event_cb && mcus_event_cb->mcus_disconnected_done_cb)
            {
                mcus_event_cb->mcus_disconnected_done_cb(conidx);
            }
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}

void ble_mcus_init(void)
{
    gatts_cfg_t cfg = {.preferred_mtu = MCUS_MAX_LEN};
    gatts_register_service(g_ble_mcus_attr_list, ARRAY_SIZE(g_ble_mcus_attr_list), ble_mcus_server_callback, &cfg);
}

void app_mcus_register_callback(app_mcus_event_cb_t* cb)
{
    if (!mcus_event_cb)
    {
        mcus_event_cb = cb;
    }
}

void app_mcus_event_unreg(void)
{
    mcus_event_cb = NULL;
}

void app_mcus_send_rx_cfm(uint8_t conidx)
{

}

bool app_mcus_send_data_via_ntf(uint8_t conidx, uint8_t* data, uint32_t len)
{
    bt_status_t status = BT_STS_SUCCESS;
    uint8_t con_idx = gap_zero_based_conidx_to_ble_conidx(conidx);
    gatt_char_notify_t val_ntf=
    {
        .character = g_ble_mcus_character,
        .service = g_ble_mcus_service,
        .dummy = (uint32_t *)(uint32_t)data[0],
    };

    status = gatts_send_value_notification(gap_conn_bf(con_idx), &val_ntf, data, (uint16_t)len);

    return (status != BT_STS_FAILED);
}

bool app_mcus_send_data_via_ind(uint8_t conidx, uint8_t* data, uint32_t len)
{
    bt_status_t status = BT_STS_SUCCESS;
    uint8_t con_idx = gap_zero_based_conidx_to_ble_conidx(conidx);

    gatt_char_notify_t val_ind=
    {
        .character = g_ble_mcus_character,
        .service = g_ble_mcus_service,
    };

    status = gatts_send_value_indication(gap_conn_bf(con_idx), &val_ind, data, (uint16_t)len);

    return (status != BT_STS_FAILED);
}

#endif /* #ifdef CFG_APP_MCUS */
