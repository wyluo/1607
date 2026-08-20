/***************************************************************************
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

#ifdef BLE_HRPS_ENABLED

#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include "bta_ble_api.h"
#include "bta_gatt_api.h"

#include "app_ble_hrps.h"

#include "hal_trace.h"

#ifndef TRACE
#define TRACE(attr, str, ...)   TR_INFO(attr, str, ##__VA_ARGS__)
#endif

/* Default service configuration */
#define HRPS_DEFAULT_FEATURES   (APP_HRPS_BODY_SENSOR_LOC_SUP_BIT | APP_HRPS_ENGY_EXP_FEAT_SUP_BIT)
#define HRPS_DEFAULT_SENSOR_LOC (APP_HRS_LOC_WRIST)

/* -----------------------------------------------------------------------
 * Internal constants
 * --------------------------------------------------------------------- */

#define HRPS_HT_MEAS_MAX_LEN    (5 + (2 * APP_HRPS_MAX_RR_INTERVAL))

/* CCCD values */
#define HRPS_NTF_DISABLED       (0x0000)
#define HRPS_NTF_ENABLED        (0x0001)   /* BT_GATT_CCCD_NOTIFICATION */

/* Marks that bonded CCCD has been applied for this connection */
#define HRPS_BOND_CFG_APPLIED   (0x80)

/* Heart Rate Service UUIDs (16-bit, little-endian) */
static const bt_attr_uuid_t hrps_svc_uuid_le        = {0x0D, 0x18}; /* 0x180D */
static const bt_attr_uuid_t hrps_meas_uuid_le        = {0x37, 0x2A}; /* 0x2A37 */
static const bt_attr_uuid_t hrps_cccd_uuid_le        = {0x02, 0x29}; /* 0x2902 */
static const bt_attr_uuid_t hrps_sensor_loc_uuid_le  = {0x38, 0x2A}; /* 0x2A38 */
static const bt_attr_uuid_t hrps_ctrl_pt_uuid_le     = {0x39, 0x2A}; /* 0x2A39 */

/* -----------------------------------------------------------------------
 * Attribute list
 * --------------------------------------------------------------------- */

typedef enum app_ble_hrps_attr_type
{
    APP_HRPS_ATTR_SERVICE = 0,
    APP_HRPS_ATTR_MEAS_CHAR,
    APP_HRPS_ATTR_MEAS_CCCD,
    APP_HRPS_ATTR_SENSOR_LOC_CHAR,  /* optional */
    APP_HRPS_ATTR_CTRL_PT_CHAR,     /* optional */
    APP_HRPS_ATTR_MAX,
} app_ble_hrps_attr_type_e;

static bt_attr_mem_t  hrps_attr_mem[APP_HRPS_ATTR_MAX]  = {{{0}}};
static bt_gatt_attr_t hrps_attr_list[APP_HRPS_ATTR_MAX] = {{0}};

/* -----------------------------------------------------------------------
 * Per-connection state
 * --------------------------------------------------------------------- */

typedef struct hrps_conn_info
{
    uint16_t connhdl;
    uint16_t hr_meas_ntf; /* CCCD value | HRPS_BOND_CFG_APPLIED */
} hrps_conn_info_t;

/* -----------------------------------------------------------------------
 * Module environment
 * --------------------------------------------------------------------- */

typedef struct app_hrps_env
{
    const app_hrps_cb_t *p_cb;
    uint8_t              features;
    uint8_t              sensor_loc;
    uint8_t              attr_count;
    bool                 initialized;
    hrps_conn_info_t     conn_info[BLE_CONNECTION_MAX];
} app_hrps_env_t;

static app_hrps_env_t s_hrps_env = {0};

/* -----------------------------------------------------------------------
 * Helpers
 * --------------------------------------------------------------------- */

static inline uint16_t hrps_u16_le(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static inline void hrps_put_u16_le(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)(v >> 8);
}

static hrps_conn_info_t *hrps_find_conn(uint16_t connhdl)
{
    for (int i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        if (s_hrps_env.conn_info[i].connhdl == connhdl)
        {
            return &s_hrps_env.conn_info[i];
        }
    }
    return NULL;
}

static hrps_conn_info_t *hrps_alloc_conn(uint16_t connhdl)
{
    hrps_conn_info_t *slot = hrps_find_conn(connhdl);
    if (slot)
    {
        return slot;
    }
    for (int i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        if (s_hrps_env.conn_info[i].connhdl == BT_INVALID_HANDLE)
        {
            s_hrps_env.conn_info[i].connhdl    = connhdl;
            s_hrps_env.conn_info[i].hr_meas_ntf = HRPS_NTF_DISABLED;
            return &s_hrps_env.conn_info[i];
        }
    }
    return NULL;
}

static void hrps_free_conn(uint16_t connhdl)
{
    hrps_conn_info_t *slot = hrps_find_conn(connhdl);
    if (slot)
    {
        slot->connhdl     = BT_INVALID_HANDLE;
        slot->hr_meas_ntf = HRPS_NTF_DISABLED;
    }
}

static const bt_attr_t *hrps_get_attr(app_ble_hrps_attr_type_e type)
{
    return hrps_attr_list[type].attr_data;
}

/* -----------------------------------------------------------------------
 * Measurement packing
 * --------------------------------------------------------------------- */

static uint8_t hrps_pack_meas(uint8_t *buf, const app_hrs_hr_meas_t *p_meas)
{
    uint8_t *p = buf;

    *p++ = p_meas->flags;

    if (p_meas->flags & (1 << APP_HRS_FLAG_HR_VALUE_FORMAT_POS))
    {
        hrps_put_u16_le(p, p_meas->heart_rate);
        p += 2;
    }
    else
    {
        *p++ = (uint8_t)p_meas->heart_rate;
    }

    if (p_meas->flags & (1 << APP_HRS_FLAG_ENERGY_EXPENDED_PRESENT_POS))
    {
        hrps_put_u16_le(p, p_meas->energy_expended);
        p += 2;
    }

    if (p_meas->flags & (1 << APP_HRS_FLAG_RR_INTERVAL_PRESENT_POS))
    {
        uint8_t n = p_meas->nb_rr_interval;
        if (n > APP_HRPS_MAX_RR_INTERVAL)
        {
            n = APP_HRPS_MAX_RR_INTERVAL;
        }
        for (uint8_t i = 0; i < n; i++)
        {
            hrps_put_u16_le(p, p_meas->rr_intervals[i]);
            p += 2;
        }
    }

    return (uint8_t)(p - buf);
}

/* -----------------------------------------------------------------------
 * Attribute list builder
 * --------------------------------------------------------------------- */

static const bt_gatt_attr_t *hrps_build_attr_list(uint8_t features, uint8_t *p_attr_count)
{
    bt_attr_info_t info = {0};

    /* Heart Rate Service */
    info.attr_uuid = hrps_svc_uuid_le;
    hrps_attr_list[APP_HRPS_ATTR_SERVICE] =
        bta_gatts_build_attr(BT_ATTR_TYPE_PRI_SERVICE, &info, &hrps_attr_mem[APP_HRPS_ATTR_SERVICE]);

    /* Heart Rate Measurement characteristic (notify only) */
    info.attr_prop = BT_GATT_PROP_NTF_PROP;
    info.attr_uuid = hrps_meas_uuid_le;
    hrps_attr_list[APP_HRPS_ATTR_MEAS_CHAR] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &info, &hrps_attr_mem[APP_HRPS_ATTR_MEAS_CHAR]);

    /* CCCD for Heart Rate Measurement */
    info.attr_prop = BT_GATT_PROP_WR_REQ | BT_GATT_PROP_RD_REQ;
    info.attr_uuid = hrps_cccd_uuid_le;
    hrps_attr_list[APP_HRPS_ATTR_MEAS_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &info, &hrps_attr_mem[APP_HRPS_ATTR_MEAS_CCCD]);

    uint8_t count = 3;

    /* Optional: Body Sensor Location */
    if (features & APP_HRPS_BODY_SENSOR_LOC_SUP_BIT)
    {
        info.attr_prop = BT_GATT_PROP_RD_REQ;
        info.attr_uuid = hrps_sensor_loc_uuid_le;
        hrps_attr_list[APP_HRPS_ATTR_SENSOR_LOC_CHAR] =
            bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &info, &hrps_attr_mem[APP_HRPS_ATTR_SENSOR_LOC_CHAR]);
        count++;
    }

    /* Optional: Heart Rate Control Point */
    if (features & APP_HRPS_ENGY_EXP_FEAT_SUP_BIT)
    {
        info.attr_prop = BT_GATT_PROP_WR_REQ | BT_GATT_PROP_WR_CMD;
        info.attr_uuid = hrps_ctrl_pt_uuid_le;
        hrps_attr_list[APP_HRPS_ATTR_CTRL_PT_CHAR] =
            bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &info, &hrps_attr_mem[APP_HRPS_ATTR_CTRL_PT_CHAR]);
        count++;
    }

    if (p_attr_count)
    {
        *p_attr_count = count;
    }
    return hrps_attr_list;
}

/* -----------------------------------------------------------------------
 * GATT server callback
 * --------------------------------------------------------------------- */

static bool app_ble_hrps_server_callback(bt_gatt_svc_t *svc, bt_gatts_event_t event, bt_gatts_callback_param_t param)
{
    if (!s_hrps_env.initialized)
    {
        return false;
    }

    uint16_t connhdl = svc->connhdl;

    switch (event)
    {
        case BT_GATTS_EVENT_CONN_OPENED:
        {
            hrps_alloc_conn(connhdl);
            return true;
        }
        case BT_GATTS_EVENT_CONN_CLOSED:
        {
            hrps_free_conn(connhdl);
            return true;
        }
        case BT_GATTS_EVENT_CHAR_READ:
        {
            bt_gatts_char_read_t *p = param.char_read;

            if (p->char_attr == &hrps_attr_list[APP_HRPS_ATTR_SENSOR_LOC_CHAR])
            {
                uint8_t loc = s_hrps_env.sensor_loc;
                bta_gatts_send_read_rsp(connhdl, p->token, BT_ATT_ERR_NO_ERROR, &loc, sizeof(loc));
                return true;
            }

            bta_gatts_send_read_rsp(connhdl, p->token, BT_ATT_ERR_ATTRIBUTE_NOT_FOUND, NULL, 0);
            return false;
        }
        case BT_GATTS_EVENT_DESC_READ:
        {
            bt_gatts_desc_read_t *p = param.desc_read;
            hrps_conn_info_t *conn  = hrps_find_conn(connhdl);
            uint16_t cccd = HRPS_NTF_DISABLED;

            if (conn)
            {
                cccd = conn->hr_meas_ntf & ~HRPS_BOND_CFG_APPLIED;
            }

            bta_gatts_send_read_rsp(connhdl, p->token, BT_ATT_ERR_NO_ERROR, (uint8_t *)&cccd, sizeof(cccd));
            return true;
        }
        case BT_GATTS_EVENT_DESC_WRITE:
        {
            bt_gatts_desc_write_t *p = param.desc_write;

            if (p->value_len != sizeof(uint16_t) || p->value == NULL)
            {
                return false;
            }

            uint16_t config = hrps_u16_le(p->value);

            if (config != HRPS_NTF_DISABLED && config != HRPS_NTF_ENABLED)
            {
                return false;
            }

            hrps_conn_info_t *conn = hrps_alloc_conn(connhdl);
            if (conn)
            {
                conn->hr_meas_ntf = config | HRPS_BOND_CFG_APPLIED;
            }
            return true;
        }
        case BT_GATTS_EVENT_CHAR_WRITE:
        {
            bt_gatts_char_write_t *p = param.char_write;

            if (p->char_attr != &hrps_attr_list[APP_HRPS_ATTR_CTRL_PT_CHAR])
            {
                bta_gatts_send_write_rsp(connhdl, p->token, BT_ATT_ERR_WR_NOT_PERMITTED);
                return false;
            }

            if (!(s_hrps_env.features & APP_HRPS_ENGY_EXP_FEAT_SUP_BIT))
            {
                bta_gatts_send_write_rsp(connhdl, p->token, BT_ATT_ERR_WR_NOT_PERMITTED);
                return false;
            }

            if (p->value_len < 1 || p->value == NULL)
            {
                bta_gatts_send_write_rsp(connhdl, p->token, BT_ATT_ERR_INVALID_ATTR_VALUE_LEN);
                return false;
            }

            if (p->value[0] != 0x01)
            {
                bta_gatts_send_write_rsp(connhdl, p->token, BT_ATT_ERR_VALUE_NOT_ALLOWED);
                return false;
            }

            if (s_hrps_env.p_cb && s_hrps_env.p_cb->cb_energy_exp_reset)
            {
                s_hrps_env.p_cb->cb_energy_exp_reset(connhdl);
            }

            bta_gatts_send_write_rsp(connhdl, p->token, BT_ATT_ERR_NO_ERROR);
            return true;
        }
        case BT_GATTS_EVENT_NTF_TX_DONE:
        {
            bt_gatts_indicate_cfm_t *p = param.confirm;
            if (s_hrps_env.p_cb && s_hrps_env.p_cb->cb_meas_send_cmp)
            {
                s_hrps_env.p_cb->cb_meas_send_cmp(connhdl, p->error_code);
            }
            return true;
        }
        default:
        {
            break;
        }
    }

    return false;
}

/* -----------------------------------------------------------------------
 * Public API
 * --------------------------------------------------------------------- */

int app_ble_hrps_init(void)
{
    if (s_hrps_env.initialized)
    {
        return -1;
    }

    memset(&s_hrps_env, 0, sizeof(s_hrps_env));

    for (int i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        s_hrps_env.conn_info[i].connhdl = BT_INVALID_HANDLE;
    }

    s_hrps_env.features   = HRPS_DEFAULT_FEATURES;
    s_hrps_env.sensor_loc = (uint8_t)HRPS_DEFAULT_SENSOR_LOC;

    uint8_t attr_count = 0;
    const bt_gatt_attr_t *attr_list = hrps_build_attr_list(s_hrps_env.features, &attr_count);

    s_hrps_env.attr_count = attr_count;

    bt_gatts_cfg_t svc_cfg = {0};
    int ret = bta_gatts_register_service(attr_list, attr_count, app_ble_hrps_server_callback, &svc_cfg);
    if (ret == 0)
    {
        s_hrps_env.initialized = true;
    }

    return ret;
}

int app_ble_hrps_deinit(void)
{
    if (!s_hrps_env.initialized)
    {
        return -1;
    }

    bta_gatts_unregister_service(hrps_attr_list);

    memset(&s_hrps_env, 0, sizeof(s_hrps_env));

    return 0;
}

void app_hrps_event_reg(const app_hrps_cb_t *cb)
{
    s_hrps_env.p_cb = cb;
}

void app_hrps_event_unreg(void)
{
    s_hrps_env.p_cb = NULL;
}

int app_ble_hrps_meas_send(uint16_t connhdl, const app_hrs_hr_meas_t *p_meas)
{
    if (!s_hrps_env.initialized || p_meas == NULL)
    {
        return -1;
    }

    if (p_meas->nb_rr_interval > APP_HRPS_MAX_RR_INTERVAL)
    {
        return -2;
    }

    uint8_t buf[HRPS_HT_MEAS_MAX_LEN];
    uint8_t len = hrps_pack_meas(buf, p_meas);

    bt_gatt_char_notify_t ntf =
    {
        .service   = hrps_get_attr(APP_HRPS_ATTR_SERVICE),
        .character = hrps_get_attr(APP_HRPS_ATTR_MEAS_CHAR),
    };

    if (connhdl != BT_INVALID_HANDLE)
    {
        hrps_conn_info_t *conn = hrps_find_conn(connhdl);
        if (conn == NULL)
        {
            return -1;
        }
        return bta_gatts_send_character_value(connhdl, true, &ntf, buf, len);
    }

    /* Broadcast to all connections with notifications enabled */
    int ret = -1;
    for (int i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        hrps_conn_info_t *conn = &s_hrps_env.conn_info[i];
        if (conn->connhdl == BT_INVALID_HANDLE)
        {
            continue;
        }
        int r = bta_gatts_send_character_value(conn->connhdl, true, &ntf, buf, len);
        if (r == 0)
        {
            ret = 0;
        }
    }

    return ret;
}

#endif /* BLE_HRPS_ENABLED */
