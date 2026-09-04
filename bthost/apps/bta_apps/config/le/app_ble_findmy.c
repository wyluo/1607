/***************************************************************************
 *
 * Copyright 2024-2029 BES.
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
#ifdef FINDMY_ENABLED   // Apple find my network server

#include <string.h>
#include "app_ble_findmy.h"
#include "findmy_config.h"
#include "findmy_internal.h"
#include "hal_trace.h"

enum acce_nonowner_opcode_e {
    OP_PRODUCT_DATA         = 0x0003,
    OP_MANU_NAME            = 0x0004,
    OP_MODEL_NAME           = 0x0005,
    OP_ACCE_CATEGORY        = 0x0006,
    OP_PROTOCOL_IMPL_VER    = 0x0007,
    OP_ACCE_CAPABILITIES    = 0x0008,
    OP_NETWORK_ID           = 0x0009,
    OP_FIRMWARE_VER         = 0x000A,
    OP_BATTERY_TYPE         = 0x000B,
    OP_BATTERY_LEVEL        = 0x000C,
    OP_FINDMY_VER           = 0x000D,
};

/* Find My service UUID 0xFD44 (16-bit) */
static const bt_attr_uuid_t findmy_svc_uuid_le        = {{0x44, 0xFD}};
/* Client Characteristic Configuration Descriptor 0x2902 */
static const bt_attr_uuid_t findmy_cccd_uuid_le      = {{0x02, 0x29}};

/* 128-bit control point UUIDs */
static const bt_attr_uuid_t findmy_pair_ctrl_uuid_le = {{0x7A,0x42,0x04,0x03,0x73,0x2F,0xD4,0xBE,0xEF,0x49,0x3B,0x94,0x01,0x00,0x86,0x4F}};
static const bt_attr_uuid_t findmy_config_ctrl_uuid_le = {{0x7A,0x42,0x04,0x03,0x73,0x2F,0xD4,0xBE,0xEF,0x49,0x3B,0x94,0x02,0x00,0x86,0x4F}};
static const bt_attr_uuid_t findmy_owner_ctrl_uuid_le = {{0x7A,0x42,0x04,0x03,0x73,0x2F,0xD4,0xBE,0xEF,0x49,0x3B,0x94,0x04,0x00,0x86,0x4F}};
#ifdef FINDMY_DEBUG
static const bt_attr_uuid_t findmy_debug_ctrl_uuid_le = {{0x7A,0x42,0x04,0x03,0x73,0x2F,0xD4,0xBE,0xEF,0x49,0x3B,0x94,0x05,0x00,0x86,0x4F}};
#endif

/* Accessory Non-Owner service / characteristic (128-bit) */
static const bt_attr_uuid_t acce_nonowner_srv_uuid_le = {{0x85,0x2A,0x9F,0x57,0xC5,0x2A,0xED,0x88,0x26,0xC2,0xF4,0x12,0x01,0x00,0x19,0x15}};
static const bt_attr_uuid_t acce_nonowner_char_uuid_le = {{0x0E,0x68,0x21,0x74,0x37,0x48,0x61,0xBF,0x92,0xFB,0x68,0x1D,0x01,0x00,0x0C,0x8E}};

/* --------------------------------------------------------------------------
 * Find My attribute table
 * --------------------------------------------------------------------- */
typedef enum
{
    FINDMY_ATTR_SERVICE = 0,
    FINDMY_ATTR_PAIR_CTRL_CHAR,
    FINDMY_ATTR_PAIR_CTRL_CCCD,
    FINDMY_ATTR_CONFIG_CTRL_CHAR,
    FINDMY_ATTR_CONFIG_CTRL_CCCD,
    FINDMY_ATTR_OWNER_CTRL_CHAR,
    FINDMY_ATTR_OWNER_CTRL_CCCD,
#ifdef FINDMY_DEBUG
    FINDMY_ATTR_DEBUG_CTRL_CHAR,
    FINDMY_ATTR_DEBUG_CTRL_CCCD,
#endif
    FINDMY_ATTR_MAX,
} findmy_attr_type_e;

/* Accessory Non-Owner attribute table */
typedef enum
{
    ACCE_NONOWNER_ATTR_SERVICE = 0,
    ACCE_NONOWNER_ATTR_CHAR,
    ACCE_NONOWNER_ATTR_CCCD,
    ACCE_NONOWNER_ATTR_MAX,
} acce_nonowner_attr_type_e;

static bt_attr_mem_t  g_ble_findmy_attr_mem[FINDMY_ATTR_MAX] = {{{0}}};
static bt_gatt_attr_t g_ble_findmy_attr_list[FINDMY_ATTR_MAX] = {{0}};

static bt_attr_mem_t  g_ble_acce_nonowner_attr_mem[ACCE_NONOWNER_ATTR_MAX] = {{{0}}};
static bt_gatt_attr_t g_ble_acce_nonowner_attr_list[ACCE_NONOWNER_ATTR_MAX] = {{0}};

#define FINDMY_CHAR_PROP   (BT_GATT_PROP_WR_REQ | BT_GATT_PROP_IND_PROP | BT_GATT_PROP_RD_REQ)
#define FINDMY_CCCD_PROP   (BT_GATT_PROP_WR_REQ | BT_GATT_PROP_RD_REQ)

static const bt_gatt_attr_t *findmy_build_attr_list(uint8_t *p_attr_count)
{
    bt_attr_info_t attr_info = {0};

    /* Find My service (0xFD44, 16-bit UUID) */
    attr_info.is_128_bits_attr_uuid = false;
    attr_info.attr_uuid = findmy_svc_uuid_le;
    g_ble_findmy_attr_list[FINDMY_ATTR_SERVICE] =
        bta_gatts_build_attr(BT_ATTR_TYPE_PRI_SERVICE, &attr_info,
                             &g_ble_findmy_attr_mem[FINDMY_ATTR_SERVICE]);

    attr_info.is_128_bits_attr_uuid = true;
    attr_info.attr_prop = FINDMY_CHAR_PROP;

    /* Pairing control point (ATT_SEC_NONE) */
    attr_info.attr_perm = BT_GATT_PERM_SEC_NONE;
    attr_info.attr_uuid = findmy_pair_ctrl_uuid_le;
    g_ble_findmy_attr_list[FINDMY_ATTR_PAIR_CTRL_CHAR] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info,
                             &g_ble_findmy_attr_mem[FINDMY_ATTR_PAIR_CTRL_CHAR]);

    /* Pairing control point CCCD (0x2902, 16-bit UUID) */
    attr_info.is_128_bits_attr_uuid = false;
    attr_info.attr_prop = FINDMY_CCCD_PROP;
    attr_info.attr_uuid = findmy_cccd_uuid_le;
    g_ble_findmy_attr_list[FINDMY_ATTR_PAIR_CTRL_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &attr_info,
                             &g_ble_findmy_attr_mem[FINDMY_ATTR_PAIR_CTRL_CCCD]);

    /* Config control point (ATT_WR_ENC) */
    attr_info.is_128_bits_attr_uuid = true;
    attr_info.attr_prop = FINDMY_CHAR_PROP;
    attr_info.attr_perm = BT_GATT_PERM_WR_ENC;
    attr_info.attr_uuid = findmy_config_ctrl_uuid_le;
    g_ble_findmy_attr_list[FINDMY_ATTR_CONFIG_CTRL_CHAR] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info,
                             &g_ble_findmy_attr_mem[FINDMY_ATTR_CONFIG_CTRL_CHAR]);

    /* Config control point CCCD (0x2902, 16-bit UUID) */
    attr_info.is_128_bits_attr_uuid = false;
    attr_info.attr_prop = FINDMY_CCCD_PROP;
    attr_info.attr_uuid = findmy_cccd_uuid_le;
    g_ble_findmy_attr_list[FINDMY_ATTR_CONFIG_CTRL_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &attr_info,
                             &g_ble_findmy_attr_mem[FINDMY_ATTR_CONFIG_CTRL_CCCD]);

    /* Owner control point (ATT_SEC_NONE) */
    attr_info.is_128_bits_attr_uuid = true;
    attr_info.attr_prop = FINDMY_CHAR_PROP;
    attr_info.attr_perm = BT_GATT_PERM_SEC_NONE;
    attr_info.attr_uuid = findmy_owner_ctrl_uuid_le;
    g_ble_findmy_attr_list[FINDMY_ATTR_OWNER_CTRL_CHAR] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info,
                             &g_ble_findmy_attr_mem[FINDMY_ATTR_OWNER_CTRL_CHAR]);

    /* Owner control point CCCD (0x2902, 16-bit UUID) */
    attr_info.is_128_bits_attr_uuid = false;
    attr_info.attr_prop = FINDMY_CCCD_PROP;
    attr_info.attr_uuid = findmy_cccd_uuid_le;
    g_ble_findmy_attr_list[FINDMY_ATTR_OWNER_CTRL_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &attr_info,
                             &g_ble_findmy_attr_mem[FINDMY_ATTR_OWNER_CTRL_CCCD]);

#ifdef FINDMY_DEBUG
    /* Debug control point (ATT_WR_ENC) */
    attr_info.is_128_bits_attr_uuid = true;
    attr_info.attr_prop = FINDMY_CHAR_PROP;
    attr_info.attr_perm = BT_GATT_PERM_WR_ENC;
    attr_info.attr_uuid = findmy_debug_ctrl_uuid_le;
    g_ble_findmy_attr_list[FINDMY_ATTR_DEBUG_CTRL_CHAR] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info,
                             &g_ble_findmy_attr_mem[FINDMY_ATTR_DEBUG_CTRL_CHAR]);

    /* Debug control point CCCD (0x2902, 16-bit UUID) */
    attr_info.is_128_bits_attr_uuid = false;
    attr_info.attr_prop = FINDMY_CCCD_PROP;
    attr_info.attr_uuid = findmy_cccd_uuid_le;
    g_ble_findmy_attr_list[FINDMY_ATTR_DEBUG_CTRL_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &attr_info,
                             &g_ble_findmy_attr_mem[FINDMY_ATTR_DEBUG_CTRL_CCCD]);
#endif

    if (p_attr_count)
    {
        *p_attr_count = FINDMY_ATTR_MAX;
    }
    return g_ble_findmy_attr_list;
}

static const bt_gatt_attr_t *acce_nonowner_build_attr_list(uint8_t *p_attr_count)
{
    bt_attr_info_t attr_info = {0};

    /* Accessory Non-Owner service */
    attr_info.is_128_bits_attr_uuid = true;
    attr_info.attr_uuid = acce_nonowner_srv_uuid_le;
    g_ble_acce_nonowner_attr_list[ACCE_NONOWNER_ATTR_SERVICE] =
        bta_gatts_build_attr(BT_ATTR_TYPE_PRI_SERVICE, &attr_info,
                             &g_ble_acce_nonowner_attr_mem[ACCE_NONOWNER_ATTR_SERVICE]);

    /* Accessory Non-Owner characteristic */
    attr_info.attr_prop = FINDMY_CHAR_PROP;
    attr_info.attr_perm = BT_GATT_PERM_SEC_NONE;
    attr_info.attr_uuid = acce_nonowner_char_uuid_le;
    g_ble_acce_nonowner_attr_list[ACCE_NONOWNER_ATTR_CHAR] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info,
                             &g_ble_acce_nonowner_attr_mem[ACCE_NONOWNER_ATTR_CHAR]);

    /* CCCD (0x2902, 16-bit UUID) */
    attr_info.is_128_bits_attr_uuid = false;
    attr_info.attr_prop = FINDMY_CCCD_PROP;
    attr_info.attr_uuid = findmy_cccd_uuid_le;
    g_ble_acce_nonowner_attr_list[ACCE_NONOWNER_ATTR_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &attr_info,
                             &g_ble_acce_nonowner_attr_mem[ACCE_NONOWNER_ATTR_CCCD]);

    if (p_attr_count)
    {
        *p_attr_count = ACCE_NONOWNER_ATTR_MAX;
    }
    return g_ble_acce_nonowner_attr_list;
}

typedef struct {
    ble_findmy_event_cb callback;
} ble_findmy_global_t;

static ble_findmy_dev_info_t g_findmy_devInfo;
static ble_findmy_global_t g_ble_findmy_global;
static uint8_t g_conn_adv_hdl = 0xFF;

static ble_findmy_global_t *ble_findmy_get_global(void)
{
    return &g_ble_findmy_global;
}

void ble_findmy_register_event_callback(ble_findmy_event_cb func)
{
    ble_findmy_global_t *g = ble_findmy_get_global();
    if (g) {
        g->callback = func;
    }
}

void ble_findmy_init_dev_info(ble_findmy_dev_info_t *devInfo)
{
    if (devInfo) {
        memcpy((uint8_t *)&g_findmy_devInfo, devInfo, sizeof(ble_findmy_dev_info_t));
    }
}

void ble_findmy_set_service_visible(ble_findmy_services_e service, bool visible, uint16_t connHdl)
{
    const bt_gatt_attr_t *srvPtr = NULL;
    switch (service)
    {
        case BLE_FINDMY_SRV_PAIRING_CTRL:
            srvPtr = &g_ble_findmy_attr_list[FINDMY_ATTR_PAIR_CTRL_CHAR];
            break;

        case BLE_FINDMY_SRV_CONFIG_CTRL:
            srvPtr = &g_ble_findmy_attr_list[FINDMY_ATTR_CONFIG_CTRL_CHAR];
            break;

        case BLE_FINDMY_SRV_OWNER_CTRL:
            srvPtr = &g_ble_findmy_attr_list[FINDMY_ATTR_OWNER_CTRL_CHAR];
            break;

        case BLE_FINDMY_SRV_DEBUG_CTRL:
#ifdef FINDMY_DEBUG
            srvPtr = &g_ble_findmy_attr_list[FINDMY_ATTR_DEBUG_CTRL_CHAR];
#else
            srvPtr = NULL;
#endif
            break;

        default:
            break;
    }

    if (srvPtr)
    {
        bta_gatts_control_service(srvPtr, 0, visible, connHdl);
    }
}

void ble_findmy_enter_paired_mode(uint8_t conidx)
{
    uint16_t connHdl = bta_ble_get_conhdl_by_conidx(conidx);
    ble_findmy_set_service_visible(BLE_FINDMY_SRV_PAIRING_CTRL, false, connHdl);
    ble_findmy_set_service_visible(BLE_FINDMY_SRV_CONFIG_CTRL, false, connHdl);
}

void ble_findmy_notify_pair_complete_handler(uint8_t conidx, uint8_t *addr)
{
    ble_findmy_event_param_t entry;
    ble_findmy_global_t *g = ble_findmy_get_global();

    entry.conidx = gap_zero_based_conidx_to_ble_conidx(conidx);
    entry.event = BLE_FINDMY_EVT_LE_PAIR_CMP;
    memcpy(entry.peerAddr.address, addr, BT_BLE_GAP_ADDR_LEN);
    if (g && g->callback) {
        TRACE(0, "%s  %d",__func__,entry.conidx);
        g->callback(&entry);
    }
}

void ble_findmy_notify_encrypt_complete_handler(uint8_t conidx, uint8_t *addr, uint8_t *ltk)
{
    ble_findmy_event_param_t entry;
    ble_findmy_global_t *g = ble_findmy_get_global();

    entry.conidx = gap_zero_based_conidx_to_ble_conidx(conidx);
    entry.event = BLE_FINDMY_EVT_LE_ENCRYPTED;
    memcpy(entry.ltk, ltk, BT_BLE_GAP_KEY_LEN);
    memcpy(entry.peerAddr.address, addr, BT_BLE_GAP_ADDR_LEN);
    if (g && g->callback) {
        TRACE(0, "%s  %d",__func__,entry.conidx);
        g->callback(&entry);
    }
}

static bool ble_findmy_server_callback(bt_gatt_svc_t *svc, bt_gatts_event_t event, bt_gatts_callback_param_t param)
{
    ble_findmy_event_param_t entry;
    ble_findmy_global_t *g = ble_findmy_get_global();

    switch (event)
    {
        case BT_GATTS_EVENT_CONN_OPENED:
        {
            bt_gatts_conn_opened_t *p = param.opened;
            entry.conidx = p->con_idx;
            entry.event = BLE_FINDMY_EVT_LE_CONNECTED;
            ble_bdaddr_t peer_addr;
            if (bta_ble_get_addr_by_conidx(p->con_idx, &peer_addr))
            {
                memcpy(entry.peerAddr.address, peer_addr.addr, BT_ADDRESS_LEN);
            }
            g_conn_adv_hdl = BLE_FINDMY_ADV_HANDLE;
            break;
        }

        case BT_GATTS_EVENT_CONN_CLOSED:
        {
            bt_gatts_conn_closed_t *p = param.closed;
            entry.conidx = p->con_idx;
            entry.reason = p->error_code;
            entry.event = BLE_FINDMY_EVT_LE_DISCONNECTED;
            g_conn_adv_hdl = 0xFF;
            break;
        }

        case BT_GATTS_EVENT_CONN_ENCRYPTED:
        {
            break;
        }

        case BT_GATTS_EVENT_MTU_CHANGED:
        {
            bt_gatts_mtu_changed_t *p = param.mtu_changed;
            entry.conidx = p->con_idx;
            entry.mtu = p->mtu;
            entry.event = BLE_FINDMY_EVT_LE_MTU_EXC_DONE;
            break;
        }

        case BT_GATTS_EVENT_INDICATE_CFM:
        {
            bt_gatts_indicate_cfm_t *p = param.confirm;
            entry.conidx = p->con_idx;
            if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_PAIR_CTRL_CHAR]) {
                entry.event = BLE_FINDMY_EVT_PAIR_CTRL_IND_CFM;
            } else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_CONFIG_CTRL_CHAR]) {
                entry.event = BLE_FINDMY_EVT_CONFIG_CTRL_IND_CFM;
            } else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_OWNER_CTRL_CHAR]) {
                entry.event = BLE_FINDMY_EVT_OWNER_CTRL_IND_CFM;
            }
#ifdef FINDMY_DEBUG
            else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_DEBUG_CTRL_CHAR]) {
                entry.event = BLE_FINDMY_EVT_DEBUG_CTRL_IND_CFM;
            }
#endif
            else {
                TRACE(0, "%s[%d] indicate cfm is error!!!", __func__, __LINE__);
            }
            break;
        }

        case BT_GATTS_EVENT_CHAR_WRITE:
        {
            bt_gatts_char_write_t *p = param.char_write;
            entry.conidx = p->con_idx;
            entry.pBuf = (uint8_t *)p->value;
            entry.len = p->value_len;

            if (p->value_offset != 0 || p->value_len == 0 || p->value == NULL)
            {
                return false;
            }
            else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_PAIR_CTRL_CHAR])
            {
                entry.event = BLE_FINDMY_EVT_RX_REC_PAIR_CTRL;
            }
            else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_PAIR_CTRL_CCCD])
            {
                entry.event = BLE_FINDMY_EVT_RX_REC_PAIR_CTRL_CCCD;
            }
            else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_CONFIG_CTRL_CHAR])
            {
                entry.event = BLE_FINDMY_EVT_RX_REC_CFG_CTRL;
            }
            else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_CONFIG_CTRL_CCCD])
            {
                entry.event = BLE_FINDMY_EVT_RX_REC_CFG_CTRL_CCCD;
            }
            else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_OWNER_CTRL_CHAR])
            {
                entry.event = BLE_FINDMY_EVT_RX_REC_OWNER_CTRL;
            }
            else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_OWNER_CTRL_CCCD])
            {
                entry.event = BLE_FINDMY_EVT_RX_REC_OWNER_CTRL_CCCD;
            }
#ifdef FINDMY_DEBUG
            else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_DEBUG_CTRL_CHAR])
            {
                entry.event = BLE_FINDMY_EVT_RX_REC_DEBUG_CTRL;
            }
            else if (p->char_attr == &g_ble_findmy_attr_list[FINDMY_ATTR_DEBUG_CTRL_CCCD])
            {
                entry.event = BLE_FINDMY_EVT_RX_REC_DEBUG_CTRL_CCCD;
            }
#endif
            else
            {
                return false;
            }
            p->rsp_error_code = BT_ATT_ERR_NO_ERROR;
            bta_gatts_send_write_rsp(svc->connhdl, p->token, p->rsp_error_code);
            break;
        }

        default:
        {
            return false;
        }
    }

    if (g && g->callback)
    {
        g->callback(&entry);
    }
    return true;
}

static bool ble_acce_nonowner_write_handler(uint8_t conidx, uint16_t connhdl, const uint8_t *value, uint16_t length)
{
    uint16_t opCode = *(uint16_t *)value;
    TRACE(0, "%s[%d] opCode: 0x%04x", __func__, __LINE__, opCode);

    bt_gatt_char_notify_t val_ind = {
        .service   = g_ble_acce_nonowner_attr_list[ACCE_NONOWNER_ATTR_SERVICE].attr_data,
        .character = g_ble_acce_nonowner_attr_list[ACCE_NONOWNER_ATTR_CHAR].attr_data,
    };

    uint8_t send_data[ACCE_NONOWNER_SEND_LEN_MAX] = {0};
    uint16_t send_len = 0;

    switch (opCode) {
        case OP_PRODUCT_DATA:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            memcpy(send_data + sizeof(opCode), g_findmy_devInfo.productData, sizeof(g_findmy_devInfo.productData));
            send_len = sizeof(opCode) + sizeof(g_findmy_devInfo.productData);
            break;
        }
        case OP_MANU_NAME:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            memcpy(send_data + sizeof(opCode), g_findmy_devInfo.manuName, sizeof(g_findmy_devInfo.manuName));
            send_len = sizeof(opCode) + sizeof(g_findmy_devInfo.manuName);
            break;
        }
        case OP_MODEL_NAME:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            memcpy(send_data + sizeof(opCode), g_findmy_devInfo.modelName, sizeof(g_findmy_devInfo.modelName));
            send_len = sizeof(opCode) + sizeof(g_findmy_devInfo.modelName);
            break;
        }
        case OP_ACCE_CATEGORY:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            memcpy(send_data + sizeof(opCode), g_findmy_devInfo.category, sizeof(g_findmy_devInfo.category));
            send_len = sizeof(opCode) + sizeof(g_findmy_devInfo.category);
            break;
        }
        case OP_PROTOCOL_IMPL_VER:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            memcpy(send_data + sizeof(opCode), &g_findmy_devInfo.protocolImplVer, sizeof(g_findmy_devInfo.protocolImplVer));
            send_len = sizeof(opCode) + sizeof(g_findmy_devInfo.protocolImplVer);
            break;
        }
        case OP_ACCE_CAPABILITIES:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            memcpy(send_data + sizeof(opCode), &g_findmy_devInfo.capability, sizeof(g_findmy_devInfo.capability));
            send_len = sizeof(opCode) + sizeof(g_findmy_devInfo.capability);
            break;
        }
        case OP_FINDMY_VER:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            memcpy(send_data + sizeof(opCode), &g_findmy_devInfo.findmyVer, sizeof(g_findmy_devInfo.findmyVer));
            send_len = sizeof(opCode) + sizeof(g_findmy_devInfo.findmyVer);
            break;
        }
        case OP_FIRMWARE_VER:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            memcpy(send_data + sizeof(opCode), &g_findmy_devInfo.fwVer, sizeof(g_findmy_devInfo.fwVer));
            send_len = sizeof(opCode) + sizeof(g_findmy_devInfo.fwVer);
            break;
        }
        case OP_BATTERY_TYPE:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            memcpy(send_data + sizeof(opCode), &g_findmy_devInfo.batteryType, sizeof(g_findmy_devInfo.batteryType));
            send_len = sizeof(opCode) + sizeof(g_findmy_devInfo.batteryType);
            break;
        }
        case OP_BATTERY_LEVEL:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            uint8_t batt_level = findmy_get_battery_state();
            memcpy(send_data + sizeof(opCode), &batt_level, sizeof(batt_level));
            send_len = sizeof(opCode) + sizeof(batt_level);
            break;
        }
        case OP_NETWORK_ID:
        {
            opCode |= 0x0800;
            memcpy(send_data, &opCode, sizeof(opCode));
            memcpy(send_data + sizeof(opCode), &g_findmy_devInfo.networkId, sizeof(g_findmy_devInfo.networkId));
            send_len = sizeof(opCode) + sizeof(g_findmy_devInfo.networkId);
            break;
        }
        default:
        {
            uint8_t *ctrl_opcode = (uint8_t *)value;
            findmy_non_owner_ctrl(conidx, ctrl_opcode, length);
            return true;
        }
    }
    bta_gatts_send_character_value(connhdl, false, &val_ind, send_data, send_len);
    return true;
}
static bool ble_acce_nonowner_server_callback(bt_gatt_svc_t *svc, bt_gatts_event_t event, bt_gatts_callback_param_t param)
{
    switch (event)
    {
        case BT_GATTS_EVENT_CONN_OPENED:
            TRACE(0, "%s[%d]: connection opened", __func__, __LINE__);
            return true;
        case BT_GATTS_EVENT_CONN_CLOSED:
            TRACE(0, "%s[%d]: connection closed", __func__, __LINE__);
            return true;
        case BT_GATTS_EVENT_CHAR_WRITE:
        {
            bt_gatts_char_write_t *p = param.char_write;
            if (p->value_offset != 0 || p->value_len == 0 || p->value == NULL) {
                TRACE(0, "%s[%d]: invalid write, offset = %d, value_len = %d, value = %p",
                                __func__, __LINE__, p->value_offset, p->value_len, p->value);
                return false;
            }

            if (p->char_attr == &g_ble_acce_nonowner_attr_list[ACCE_NONOWNER_ATTR_CHAR]) {
                ble_acce_nonowner_write_handler(p->con_idx, svc->connhdl, p->value, p->value_len);
            } else {
                TRACE(0, "%s[%d]: invalid write, character = %p",
                                __func__, __LINE__, p->char_attr);
            }
            p->rsp_error_code = BT_ATT_ERR_NO_ERROR;
            bta_gatts_send_write_rsp(svc->connhdl, p->token, p->rsp_error_code);
            return true;
        }
        default:
        {
            return false;
        }
    }

    return true;
}

static int ble_acce_send_char_indication(uint8_t conidx, const bt_attr_t *character, const uint8_t *value, uint16_t len)
{
    bt_gatt_char_notify_t val_ind=
    {
        .service   = g_ble_acce_nonowner_attr_list[ACCE_NONOWNER_ATTR_SERVICE].attr_data,
        .character = character,
    };

    uint16_t connhdl = bta_ble_get_conhdl_by_conidx(conidx);
    return bta_gatts_send_character_value(connhdl, false, &val_ind, value, len);
}

int ble_findmy_send_nonowner_data(uint8_t conidx, const uint8_t *value, uint16_t len)
{
    return ble_acce_send_char_indication(conidx, g_ble_acce_nonowner_attr_list[ACCE_NONOWNER_ATTR_CHAR].attr_data, value, len);
}

static int ble_findmy_send_char_indication(uint8_t conidx, const bt_attr_t *character, const uint8_t *value, uint16_t len)
{
    bt_gatt_char_notify_t val_ind=
    {
        .service   = g_ble_findmy_attr_list[FINDMY_ATTR_SERVICE].attr_data,
        .character = character,
    };

    uint16_t connhdl = bta_ble_get_conhdl_by_conidx(conidx);
    return bta_gatts_send_character_value(connhdl, false, &val_ind, value, len);
}

int ble_findmy_send_pairing_data(uint8_t conidx, const uint8_t *value, uint16_t len)
{
    return ble_findmy_send_char_indication(conidx, g_ble_findmy_attr_list[FINDMY_ATTR_PAIR_CTRL_CHAR].attr_data, value, len);
}

int ble_findmy_send_config_data(uint8_t conidx, const uint8_t *value, uint16_t len)
{
    return ble_findmy_send_char_indication(conidx, g_ble_findmy_attr_list[FINDMY_ATTR_CONFIG_CTRL_CHAR].attr_data, value, len);
}

int ble_findmy_send_paired_owner_data(uint8_t conidx, const uint8_t *value, uint16_t len)
{
    return ble_findmy_send_char_indication(conidx, g_ble_findmy_attr_list[FINDMY_ATTR_OWNER_CTRL_CHAR].attr_data, value, len);
}

#ifdef FINDMY_DEBUG
int ble_findmy_send_debug_data(uint8_t conidx, const uint8_t *value, uint16_t len)
{
    return ble_findmy_send_char_indication(conidx, g_ble_findmy_attr_list[FINDMY_ATTR_DEBUG_CTRL_CHAR].attr_data, value, len);
}
#endif

void ble_findmy_get_irk_handler(uint16_t connhdl, uint8_t **p_irk, bt_bdaddr_t **p_ia)
{
    // Only if from bt acl or le acl with adv using demo app adv
    if (g_conn_adv_hdl == BLE_FINDMY_ADV_HANDLE && p_irk)
    {
        *p_irk = g_findmy_devInfo.irk;
    }
    g_conn_adv_hdl = 0xFF;
}

void ble_findmy_adv_refresh(void)
{
    uint8_t adv_data[FINDMY_ADV_DATA_MAX_LEN] = {0};
    bt_ble_gap_cus_adv_param_t adv_param;
    memset(&adv_param, 0, sizeof(adv_param));

    adv_param.actv_user = BT_BLE_GAP_ADV_ACTIVITY_USER_2;
    adv_param.adv_user = BT_BLE_GAP_ADV_USER_FINDMY;
    adv_param.adv_data = adv_data;
    if (ble_findmy_get_adv_data(&adv_param))
    {
        bta_ble_custom_adv_write_info(&adv_param);
        bta_ble_custom_adv_start(BT_BLE_GAP_ADV_ACTIVITY_USER_2);
    }
    else
    {
        bta_ble_custom_adv_stop(BT_BLE_GAP_ADV_ACTIVITY_USER_2);
    }
}

void ble_findmy_adv_stop(void)
{
    bta_ble_custom_adv_stop(BT_BLE_GAP_ADV_ACTIVITY_USER_2);
}

void ble_findmy_adv_evt_handler(const bt_ble_custom_adv_evt_t *evt)
{
    if (evt == NULL)
    {
        return;
    }

    /* Only handle events belonging to FindMy */
    if (evt->started.adv_user != BT_BLE_GAP_ADV_USER_FINDMY &&
        evt->started.actv_user != BT_BLE_GAP_ADV_ACTIVITY_USER_2)
    {
        TRACE(0, "%s %d %d",__func__, evt->started.adv_user, evt->started.actv_user);
        return;
    }

    switch (evt->evt)
    {
        case BT_BLE_CUSTOM_ADV_STATE_STARTED:
            TRACE(0, "findmy adv started, err_code=%d", evt->started.err_code);
            if (evt->started.err_code != 0)
            {
                TRACE(0, "findmy adv start failed, retry");
                ble_findmy_adv_refresh();
            }
            break;

        case BT_BLE_CUSTOM_ADV_STATE_STOPPED:
            TRACE(0, "findmy adv stopped, err_code=%d", evt->stopped.err_code);
            break;

        case BT_BLE_CUSTOM_ADV_STATE_REFRESH:
            TRACE(0, "findmy adv refresh, peer_addr updated");
            ble_findmy_adv_refresh();
            break;

        default:
            break;
    }
}

void app_ble_findmy_init(void)
{
    findmy_init();
    bta_ble_custom_adv_evt_cb_register(ble_findmy_adv_evt_handler);

    bt_gatts_cfg_t cfg = {0};
    cfg.preferred_mtu = FINDMY_PREF_MTU;
    cfg.eatt_preferred = false;

    uint8_t findmy_attr_cnt = 0;
    uint8_t acce_attr_cnt = 0;
    const bt_gatt_attr_t *findmy_attrs = findmy_build_attr_list(&findmy_attr_cnt);
    const bt_gatt_attr_t *acce_attrs = acce_nonowner_build_attr_list(&acce_attr_cnt);

    bta_gatts_register_service(findmy_attrs, findmy_attr_cnt, ble_findmy_server_callback, &cfg);
    bta_gatts_register_service(acce_attrs, acce_attr_cnt, ble_acce_nonowner_server_callback, &cfg);
}

void app_ble_findmy_deinit(void)
{
    findmy_disable();
    findmy_set_state(FINDMY_STATE_SEPARATED);
    ble_findmy_adv_refresh();
}

#endif /* FINDMY_ENABLED */
