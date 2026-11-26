/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * Phone-facing MOTA GATT server for the end-to-end MOTA/OTAC relay.
 *
 ****************************************************************************/
#if defined(CFG_APP_OTAC) && defined(BLE_HOST_SUPPORT)

#include <cstddef>

#include "bta_gatt_api.h"

#include "app_ble_mota.h"

#define APP_BLE_MOTA_MAX_LEN (495)

typedef enum
{
    APP_BLE_MOTA_ATTR_TYPE_SERVICE = 0,
    APP_BLE_MOTA_ATTR_TYPE_CHARACTER,
    APP_BLE_MOTA_ATTR_TYPE_CCCD,
    APP_BLE_MOTA_ATTR_TYPE_MAX,
} app_ble_mota_attr_type_e;

typedef struct
{
    bool initialized;
    uint16_t cccd_config[BLE_CONNECTION_MAX];
    uint16_t connhdl[BLE_CONNECTION_MAX];
    app_mota_event_callback event_cb;
} app_ble_mota_env_t;

static const bt_attr_uuid_t ble_mota_service_uuid_128_le =
    {0x67, 0x67, 0x67, 0x67, 0x67, 0x67, 0x67, 0x67,
     0x67, 0x67, 0x67, 0x67, 0x67, 0x67, 0x67, 0x67};
static const bt_attr_uuid_t ble_mota_character_uuid_128_le =
    {0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
     0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78};
static const bt_attr_uuid_t ble_mota_cccd_uuid_16_le = {0x02, 0x29};

static bt_attr_mem_t ble_mota_attr_mem[APP_BLE_MOTA_ATTR_TYPE_MAX] = {{{0}}};
static bt_gatt_attr_t ble_mota_attr_list[APP_BLE_MOTA_ATTR_TYPE_MAX] = {{0}};
static app_ble_mota_env_t app_mota_env = {0};

static bool ble_mota_server_callback(bt_gatt_svc_t *svc,
                                     bt_gatts_event_t event,
                                     bt_gatts_callback_param_t param)
{
    if (svc->con_idx >= BLE_CONNECTION_MAX)
    {
        return false;
    }

    app_mota_event_param_t cb_param = {0};
    cb_param.conidx = svc->con_idx;
    cb_param.connhdl = svc->connhdl;

    switch (event)
    {
        case BT_GATTS_EVENT_CHAR_WRITE:
        {
            bt_gatts_char_write_t *p = param.char_write;
            if (p->value_offset != 0 || p->value_len == 0 || p->value == NULL)
            {
                return false;
            }
            if (app_mota_env.event_cb)
            {
                cb_param.event_type = APP_MOTA_RECEIVE_DATA;
                cb_param.param.receive_data.data_len = p->value_len;
                cb_param.param.receive_data.data = (uint8_t *)p->value;
                app_mota_env.event_cb(&cb_param);
            }
            bta_gatts_send_write_rsp(svc->connhdl, p->token, 0);
            return true;
        }
        case BT_GATTS_EVENT_DESC_WRITE:
        {
            bt_gatts_desc_write_t *p = param.desc_write;
            if (p->value_offset != 0 || p->value_len < sizeof(uint16_t) ||
                p->value == NULL)
            {
                return false;
            }
            uint16_t config = (uint16_t)p->value[0] |
                              ((uint16_t)p->value[1] << 8);
            app_mota_env.connhdl[svc->con_idx] = svc->connhdl;
            app_mota_env.cccd_config[svc->con_idx] = config &
                (BT_GATT_CCCD_NOTIFICATION | BT_GATT_CCCD_INDICATION);
            if (app_mota_env.event_cb)
            {
                cb_param.event_type = APP_MOTA_CCC_CHANGED;
                cb_param.param.ntf_en =
                    (app_mota_env.cccd_config[svc->con_idx] &
                     BT_GATT_CCCD_NOTIFICATION) != 0;
                app_mota_env.event_cb(&cb_param);
            }
            return true;
        }
        case BT_GATTS_EVENT_DESC_READ:
        {
            bt_gatts_desc_read_t *p = param.desc_read;
            uint16_t cccd_config = app_mota_env.cccd_config[svc->con_idx];
            uint8_t cccd_le[sizeof(uint16_t)] =
            {
                (uint8_t)(cccd_config & 0xFF),
                (uint8_t)(cccd_config >> 8),
            };
            bta_gatts_send_read_rsp(svc->connhdl, p->token, 0,
                                    cccd_le, sizeof(cccd_le));
            return true;
        }
        case BT_GATTS_EVENT_NTF_TX_DONE:
        case BT_GATTS_EVENT_INDICATE_CFM:
        {
            if (app_mota_env.event_cb)
            {
                cb_param.event_type = APP_MOTA_SEND_DONE;
                cb_param.param.status = param.confirm->error_code;
                app_mota_env.event_cb(&cb_param);
            }
            break;
        }
        case BT_GATTS_EVENT_MTU_CHANGED:
        {
            if (app_mota_env.event_cb)
            {
                cb_param.event_type = APP_MOTA_MTU_UPDATE;
                cb_param.param.mtu = param.mtu_changed->mtu;
                app_mota_env.event_cb(&cb_param);
            }
            break;
        }
        case BT_GATTS_EVENT_CONN_CLOSED:
        {
            app_mota_env.cccd_config[svc->con_idx] = 0;
            if (app_mota_env.event_cb)
            {
                cb_param.event_type = APP_MOTA_DIS_CONN_EVENT;
                cb_param.param.status = param.closed->error_code;
                app_mota_env.event_cb(&cb_param);
            }
            break;
        }
        default:
            break;
    }

    return false;
}

static const bt_attr_t *app_ble_mota_get_attribute(app_ble_mota_attr_type_e type)
{
    return ble_mota_attr_list[type].attr_data;
}

static const bt_gatt_attr_t *app_ble_mota_build_attr_list(uint8_t *attr_size)
{
    bt_attr_info_t attr_info = {0};

    if (app_mota_env.initialized)
    {
        if (attr_size)
        {
            *attr_size = APP_BLE_MOTA_ATTR_TYPE_MAX;
        }
        return ble_mota_attr_list;
    }

    attr_info.is_128_bits_attr_uuid = true;
    attr_info.attr_uuid = ble_mota_service_uuid_128_le;
    ble_mota_attr_list[APP_BLE_MOTA_ATTR_TYPE_SERVICE] =
        bta_gatts_build_attr(BT_ATTR_TYPE_PRI_SERVICE, &attr_info,
                             &ble_mota_attr_mem[APP_BLE_MOTA_ATTR_TYPE_SERVICE]);

    attr_info.attr_prop = BT_GATT_PROP_WR_REQ | BT_GATT_PROP_WR_CMD |
                          BT_GATT_PROP_NTF_PROP | BT_GATT_PROP_IND_PROP;
    attr_info.attr_uuid = ble_mota_character_uuid_128_le;
    ble_mota_attr_list[APP_BLE_MOTA_ATTR_TYPE_CHARACTER] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info,
                             &ble_mota_attr_mem[APP_BLE_MOTA_ATTR_TYPE_CHARACTER]);

    attr_info.is_128_bits_attr_uuid = false;
    attr_info.attr_prop = BT_GATT_PROP_WR_REQ | BT_GATT_PROP_RD_REQ;
    attr_info.attr_uuid = ble_mota_cccd_uuid_16_le;
    ble_mota_attr_list[APP_BLE_MOTA_ATTR_TYPE_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &attr_info,
                             &ble_mota_attr_mem[APP_BLE_MOTA_ATTR_TYPE_CCCD]);

    if (attr_size)
    {
        *attr_size = APP_BLE_MOTA_ATTR_TYPE_MAX;
    }
    return ble_mota_attr_list;
}

void app_ble_mota_init(void)
{
    if (app_mota_env.initialized)
    {
        return;
    }

    bt_gatts_cfg_t cfg = {.preferred_mtu = APP_BLE_MOTA_MAX_LEN};
    uint8_t attr_size = 0;
    const bt_gatt_attr_t *attr_list = app_ble_mota_build_attr_list(&attr_size);
    if (bta_gatts_register_service(attr_list, attr_size,
                                   ble_mota_server_callback, &cfg) == 0)
    {
        app_mota_env.initialized = true;
    }
}

void app_ble_mota_deinit(void)
{
    if (!app_mota_env.initialized)
    {
        return;
    }
    bta_gatts_unregister_service(app_ble_mota_build_attr_list(NULL));
    app_mota_env.initialized = false;
    for (uint8_t conidx = 0; conidx < BLE_CONNECTION_MAX; conidx++)
    {
        app_mota_env.cccd_config[conidx] = 0;
        app_mota_env.connhdl[conidx] = 0;
    }
    app_mota_env.event_cb = NULL;
}

void app_mota_event_reg(app_mota_event_callback cb)
{
    app_mota_env.event_cb = cb;
}

void app_mota_event_unreg(void)
{
    app_mota_env.event_cb = NULL;
}

static bool app_mota_send_character_value(uint16_t connhdl, bool is_ntf,
                                         const uint8_t *data, uint32_t len)
{
    if (!app_mota_env.initialized || data == NULL || len > UINT16_MAX)
    {
        return false;
    }
    uint16_t cccd_bit = is_ntf ? BT_GATT_CCCD_NOTIFICATION :
                                BT_GATT_CCCD_INDICATION;
    uint8_t conidx = 0;
    for (; conidx < BLE_CONNECTION_MAX; conidx++)
    {
        if ((app_mota_env.cccd_config[conidx] & cccd_bit) != 0 &&
            app_mota_env.connhdl[conidx] == connhdl)
        {
            break;
        }
    }
    if (conidx == BLE_CONNECTION_MAX)
    {
        return false;
    }
    bt_gatt_char_notify_t notify =
    {
        .service = app_ble_mota_get_attribute(APP_BLE_MOTA_ATTR_TYPE_SERVICE),
        .character = app_ble_mota_get_attribute(APP_BLE_MOTA_ATTR_TYPE_CHARACTER),
    };
    return bta_gatts_send_character_value(connhdl, is_ntf, &notify,
                                           data, (uint16_t)len) == 0;
}

bool app_mota_send_notification(uint16_t connhdl, const uint8_t *data, uint32_t len)
{
    return app_mota_send_character_value(connhdl, true, data, len);
}

bool app_mota_send_indication(uint16_t connhdl, const uint8_t *data, uint32_t len)
{
    return app_mota_send_character_value(connhdl, false, data, len);
}

#endif /* CFG_APP_OTAC && BLE_HOST_SUPPORT */
