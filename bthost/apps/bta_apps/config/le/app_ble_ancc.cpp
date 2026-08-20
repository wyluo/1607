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

#if defined(ANCC_ENABLED)

#include <string.h>
#include "bta_ble_api.h"
#include "bta_gatt_api.h"
#include "app_ble_ancc.h"
#include "hal_trace.h"

#ifndef TRACE
#define TRACE(attr, str, ...) TR_INFO(attr, str, ##__VA_ARGS__)
#endif

#define ANCC_MAX_LEN (128)
#define ANCC_GATT_UUID_CCCD (0x2902)
#define ANCC_PENDING_QUEUE_SIZE (16)

/* ANCS 128-bit service / characteristic UUIDs, little-endian */
static const uint8_t ancc_service_uuid_le[16] = {0xD0, 0x00, 0x2D, 0x12, 0x1E, 0x4B, 0x0F, 0xA4,
                                                 0x99, 0x4E, 0xCE, 0xB5, 0x31, 0xF4, 0x05, 0x79
                                                };
static const uint8_t ancc_ntf_source_uuid_le[16] = {0xBD, 0x1D, 0xA2, 0x99, 0xE6, 0x25, 0x58, 0x8C,
                                                    0xD9, 0x42, 0x01, 0x63, 0x0D, 0x12, 0xBF, 0x9F
                                                   };
static const uint8_t ancc_data_source_uuid_le[16] = {0xFB, 0x7B, 0x7C, 0xCE, 0x6A, 0xB3, 0x44, 0xBE,
                                                     0xB5, 0x4B, 0xD6, 0x24, 0xE9, 0xC6, 0xEA, 0x22
                                                    };
static const uint8_t ancc_ctl_point_uuid_le[16] = {0xD9, 0xD9, 0xAA, 0xFD, 0xBD, 0x9B, 0x21, 0x98,
                                                   0xA8, 0x49, 0xE1, 0x45, 0xF3, 0xD8, 0xD1, 0x69
                                                  };

typedef enum
{
    ANCC_CHAR_DATA_SOURCE = 0,
    ANCC_CHAR_NTFY_SOURCE,
    ANCC_CHAR_CTRL_POINT,
    ANCC_CHAR_MAX_NUM,
} ancc_char_enum_t;

typedef struct
{
    uint8_t other;
    uint8_t incoming_call;
    uint8_t missed_call;
    uint8_t voice_mail;
    uint8_t social;
    uint8_t schedule;
    uint8_t email;
    uint8_t news;
    uint8_t health_fitness;
    uint8_t business_finance;
    uint8_t location;
    uint8_t entertainment;
} ancc_category_count_t;

typedef struct
{
    bt_gatt_prf_t head;
    bool in_use;
    bool peer_ds_notified;
    bool peer_ns_notified;
    /* NS CCCD write is pending DS CCCD write after NS write rsp succeeds */
    bool peer_ns_cccd_pending_ds;
    bool fetch_busy;
    uint32_t pending_uids[ANCC_PENDING_QUEUE_SIZE];
    uint8_t pending_head;
    uint8_t pending_tail;
    uint8_t pending_count;
    ancc_category_count_t count;
    bt_gatt_peer_serv_t *peer_service;
    bt_gatt_peer_char_t *peer_char[ANCC_CHAR_MAX_NUM];
} ancc_prf_t;

static uint8_t ancc_prf_id;
static ancc_prf_t ancc_prf_conn[BLE_CONNECTION_MAX];
static const app_ancc_callback_t *ancc_cb_list[ANCC_CALLBACK_LIST_MAX];

/* --------------------------------------------------------------------------
 * Profile slot management (connhdl-based, no conidx array indexing)
 * ------------------------------------------------------------------------*/

static ancc_prf_t *ancc_get_prf(uint16_t connhdl)
{
    for (int i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        if (ancc_prf_conn[i].in_use && ancc_prf_conn[i].head.connhdl == connhdl)
        {
            return &ancc_prf_conn[i];
        }
    }
    return NULL;
}

static ancc_prf_t *ancc_alloc_prf(const bt_gatt_prf_t *prf)
{
    for (int i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        if (!ancc_prf_conn[i].in_use)
        {
            memset(&ancc_prf_conn[i], 0, sizeof(ancc_prf_t));
            ancc_prf_conn[i].in_use = true;
            ancc_prf_conn[i].head = *prf;
            return &ancc_prf_conn[i];
        }
    }
    return NULL;
}

static void ancc_free_prf(ancc_prf_t *prf)
{
    memset(prf, 0, sizeof(ancc_prf_t));
}

/* --------------------------------------------------------------------------
 * Callback list dispatch helpers
 * ------------------------------------------------------------------------*/

#define ANCC_CB_DISPATCH(func, ...) \
    do { \
        for (int _i = 0; _i < ANCC_CALLBACK_LIST_MAX; _i++) { \
            if (ancc_cb_list[_i] && ancc_cb_list[_i]->func) { \
                ancc_cb_list[_i]->func(__VA_ARGS__); \
            } \
        } \
    } while (0)

static void ancc_write_cccd(ancc_prf_t *prf, bt_gatt_peer_char_t *c, bool enable)
{
    uint16_t cccd_val = enable ? BT_GATT_CCCD_NOTIFICATION : 0;
    bta_gattc_write_descriptor_value(&prf->head, c, ANCC_GATT_UUID_CCCD,
                                     (uint8_t *)&cccd_val, sizeof(cccd_val));
}

static int ancc_write_ctrl_point(ancc_prf_t *prf, const uint8_t *data, uint16_t len)
{
    if (prf->peer_char[ANCC_CHAR_CTRL_POINT] == NULL)
    {
        return -1;
    }
    return bta_gattc_write_character_value(&prf->head,
                                           prf->peer_char[ANCC_CHAR_CTRL_POINT],
                                           data, len);
}

/* --------------------------------------------------------------------------
 * Notification parsing
 * ------------------------------------------------------------------------*/

static void ancc_fetch_next(ancc_prf_t *prf);

static void ancc_enqueue_uid(ancc_prf_t *prf, uint32_t uid)
{
    if (prf->pending_count >= ANCC_PENDING_QUEUE_SIZE)
    {
        TRACE(0, "ANCC: pending queue full, dropping uid=%u", uid);
        return;
    }
    prf->pending_uids[prf->pending_tail] = uid;
    prf->pending_tail = (prf->pending_tail + 1) % ANCC_PENDING_QUEUE_SIZE;
    prf->pending_count++;
}

static void ancc_remove_uid(ancc_prf_t *prf, uint32_t uid)
{
    uint8_t i = prf->pending_head;
    for (uint8_t n = 0; n < prf->pending_count; n++)
    {
        uint8_t idx = (i + n) % ANCC_PENDING_QUEUE_SIZE;
        if (prf->pending_uids[idx] == uid)
        {
            /* Shift remaining entries down one slot */
            for (uint8_t m = n; m < prf->pending_count - 1; m++)
            {
                uint8_t cur  = (i + m)     % ANCC_PENDING_QUEUE_SIZE;
                uint8_t next = (i + m + 1) % ANCC_PENDING_QUEUE_SIZE;
                prf->pending_uids[cur] = prf->pending_uids[next];
            }
            prf->pending_tail = (prf->pending_tail + ANCC_PENDING_QUEUE_SIZE - 1)
                                 % ANCC_PENDING_QUEUE_SIZE;
            prf->pending_count--;
            TRACE(0, "ANCC: removed uid=%u from pending queue", uid);
            return;
        }
    }
}

static bool ancc_dequeue_uid(ancc_prf_t *prf, uint32_t *uid_out)
{
    if (prf->pending_count == 0)
    {
        return false;
    }
    *uid_out = prf->pending_uids[prf->pending_head];
    prf->pending_head = (prf->pending_head + 1) % ANCC_PENDING_QUEUE_SIZE;
    prf->pending_count--;
    return true;
}

static void ancc_fetch_next(ancc_prf_t *prf)
{
    uint32_t uid;
    while (ancc_dequeue_uid(prf, &uid))
    {
        app_ancc_get_msg_detail_t detail =
        {
            .app_id = true,
            .title = true,
            .subtitle = true,
            .msg = true,
            .msg_size = true,
            .date = true,
            .title_max_len = 16,
            .subtitle_max_len = 16,
            .msg_max_len = 128,
        };

        TRACE(0, "ANCC: fetching detail uid=%u pending=%d", uid, prf->pending_count);
        prf->fetch_busy = true;
        if (app_ble_ancc_get_message_detail(prf->head.connhdl, uid, detail) == 0)
        {
            return;
        }
        /* Request failed — try next uid rather than stalling the queue */
        TRACE(0, "ANCC: get_message_detail failed for uid=%u, skipping", uid);
        prf->fetch_busy = false;
    }
    prf->fetch_busy = false;
}

static void ancc_parse_data_source(ancc_prf_t *prf, const uint8_t *value, uint16_t len)
{
    if (len == 0)
    {
        return;
    }

    uint8_t cmd_id = value[0];

    if (cmd_id != 0x00 && cmd_id != 0x01)
    {
        return;
    }

    TRACE(0, "ANCC: data source cmd_id=%d len=%d", cmd_id, len);

    ANCC_CB_DISPATCH(on_data_source, prf->head.connhdl, cmd_id, value, len);
    /* Upper layer processes on_data_source asynchronously and calls
     * app_ble_ancc_data_source_cfm when done, which triggers the next fetch. */
}

static void ancc_parse_ntf_source(ancc_prf_t *prf, const uint8_t *value, uint16_t len)
{
    if (len < sizeof(app_ancc_notification_info_t))
    {
        return;
    }

    const app_ancc_notification_info_t *info = (const app_ancc_notification_info_t *)value;
    uint8_t category_id = info->category_id;

    if (category_id < ANCC_CATEGORY_ID_ENTERTAINMENT + 1)
    {
        uint8_t *p_count = (uint8_t *)&prf->count;
        p_count[category_id] = info->category_count;
    }

    TRACE(0, "ANCC: ntf_source evt=%d category=%d count=%d uid=%u",
          info->evt_id, info->category_id, info->category_count, info->ntf_uid);

    if (info->evt_id == ANCC_EVENT_ID_NTF_ADDED)
    {
        ancc_enqueue_uid(prf, info->ntf_uid);
        if (!prf->fetch_busy)
        {
            ancc_fetch_next(prf);
        }
    }
    else if (info->evt_id == ANCC_EVENT_ID_NTF_REMOVED)
    {
        ancc_remove_uid(prf, info->ntf_uid);
    }

    ANCC_CB_DISPATCH(on_ntf_source, prf->head.connhdl, info);
}

/* --------------------------------------------------------------------------
 * Event handlers
 * ------------------------------------------------------------------------*/

static void ancc_on_opened(bt_gatt_prf_t *prf)
{
    ancc_prf_t *ancc = ancc_alloc_prf(prf);
    if (ancc == NULL)
    {
        TRACE(0, "ANCC: no free slot for connhdl=0x%04x", prf->connhdl);
        return;
    }
    bta_gattc_discover_service(&ancc->head, 0, ancc_service_uuid_le);
}

static void ancc_on_closed(ancc_prf_t *ancc)
{
    ANCC_CB_DISPATCH(on_disconnected, ancc->head.connhdl, ANCC_DISCONN_REASON_BLE_CLOSED);
    ancc_free_prf(ancc);
}

static void ancc_on_service(ancc_prf_t *ancc, bt_gattc_service_t *p)
{
    if (p->error_code != BT_ATT_ERR_NO_ERROR)
    {
        TRACE(0, "ANCC: service discovery error=0x%02x", p->error_code);
        return;
    }
    ancc->peer_service = p->service;
    bta_gattc_discover_all_characters(&ancc->head, p->service);
}

static void ancc_on_character(ancc_prf_t *ancc, bt_gattc_character_t *p)
{
    bt_gatt_peer_char_t *c = p->character;

    if (p->error_code == BT_ATT_ERR_NO_ERROR && c != NULL)
    {
        bt_gatt_peer_char_uuid_t uuid = {0};
        bta_gattc_get_character_uuid(c, &uuid);

        if (uuid.uuid_le != NULL && uuid.uuid_le != uuid.uuid_16_le)
        {
            if (memcmp(uuid.uuid_le, ancc_data_source_uuid_le, 16) == 0)
            {
                ancc->peer_char[ANCC_CHAR_DATA_SOURCE] = c;
            }
            else if (memcmp(uuid.uuid_le, ancc_ntf_source_uuid_le, 16) == 0)
            {
                ancc->peer_char[ANCC_CHAR_NTFY_SOURCE] = c;
            }
            else if (memcmp(uuid.uuid_le, ancc_ctl_point_uuid_le, 16) == 0)
            {
                ancc->peer_char[ANCC_CHAR_CTRL_POINT] = c;
            }
        }
    }

    if (p->discover_cmpl)
    {
        /* iOS requires NS CCCD to be written first, then DS CCCD after NS write rsp succeeds.
         * Also, both writes must happen on an encrypted link — if not yet encrypted the write
         * will fail with INSUFF_AUTHEN and be retried from ancc_on_conn_encrypted. */
        if (ancc->peer_char[ANCC_CHAR_NTFY_SOURCE])
        {
            ancc->peer_ns_cccd_pending_ds = true;
            ancc_write_cccd(ancc, ancc->peer_char[ANCC_CHAR_NTFY_SOURCE], true);
        }
        else if (ancc->peer_char[ANCC_CHAR_DATA_SOURCE])
        {
            ancc_write_cccd(ancc, ancc->peer_char[ANCC_CHAR_DATA_SOURCE], true);
        }
    }
}

static void ancc_on_desc_write_rsp(ancc_prf_t *ancc, bt_gattc_desc_write_rsp_t *p)
{
    if (p->error_code == BT_ATT_ERR_INSUFF_AUTHEN)
    {
        TRACE(0, "ANCC: CCCD write requires authentication, connhdl=0x%04x", ancc->head.connhdl);
        ble_bdaddr_t ble_addr = {0};
        bta_ble_get_addr_by_conhdl(ancc->head.connhdl, &ble_addr);
        bta_ble_start_authentication(&ble_addr, NULL);
        return;
    }

    if (p->error_code != BT_ATT_ERR_NO_ERROR)
    {
        TRACE(0, "ANCC: CCCD write error=0x%02x", p->error_code);
        return;
    }

    if (p->character == ancc->peer_char[ANCC_CHAR_NTFY_SOURCE])
    {
        ancc->peer_ns_notified = true;
        /* NS CCCD written successfully — now write DS CCCD as iOS requires this order */
        if (ancc->peer_ns_cccd_pending_ds && ancc->peer_char[ANCC_CHAR_DATA_SOURCE] &&
                !ancc->peer_ds_notified)
        {
            ancc->peer_ns_cccd_pending_ds = false;
            ancc_write_cccd(ancc, ancc->peer_char[ANCC_CHAR_DATA_SOURCE], true);
        }
    }
    else if (p->character == ancc->peer_char[ANCC_CHAR_DATA_SOURCE])
    {
        ancc->peer_ds_notified = true;
        /* Both CCCDs written — ANCS is now fully ready */
        ANCC_CB_DISPATCH(on_connected, ancc->head.connhdl);
    }
}

static void ancc_on_conn_encrypted(ancc_prf_t *ancc)
{
    /* Retry CCCD writes that failed with INSUFF_AUTHEN before encryption.
     * Maintain NS-first order: if NS is not yet written, start from NS and
     * let the write-rsp handler chain DS afterwards. */
    if (!ancc->peer_ns_notified && ancc->peer_char[ANCC_CHAR_NTFY_SOURCE])
    {
        ancc->peer_ns_cccd_pending_ds = true;
        ancc_write_cccd(ancc, ancc->peer_char[ANCC_CHAR_NTFY_SOURCE], true);
    }
    else if (!ancc->peer_ds_notified && ancc->peer_char[ANCC_CHAR_DATA_SOURCE])
    {
        ancc_write_cccd(ancc, ancc->peer_char[ANCC_CHAR_DATA_SOURCE], true);
    }
}

static void ancc_on_notify(ancc_prf_t *ancc, bt_gattc_recv_notify_t *p)
{
    if (p->character == ancc->peer_char[ANCC_CHAR_DATA_SOURCE])
    {
        ancc_parse_data_source(ancc, p->value, p->value_len);
    }
    else if (p->character == ancc->peer_char[ANCC_CHAR_NTFY_SOURCE])
    {
        ancc_parse_ntf_source(ancc, p->value, p->value_len);
    }
}

/* --------------------------------------------------------------------------
 * GATT client callback
 * ------------------------------------------------------------------------*/

static bool ancc_gattc_callback(bt_gatt_prf_t *prf, bt_gattc_event_t event,
                                bt_gattc_callback_param_t param)
{
    if (event == BT_GATTC_EVENT_OPENED)
    {
        ancc_on_opened(prf);
        return true;
    }

    ancc_prf_t *ancc = ancc_get_prf(prf->connhdl);
    if (ancc == NULL)
    {
        return false;
    }

    switch (event)
    {
        case BT_GATTC_EVENT_CLOSED:
            ancc_on_closed(ancc);
            break;
        case BT_GATTC_EVENT_SERVICE_CHANGED:
            ANCC_CB_DISPATCH(on_disconnected, ancc->head.connhdl, ANCC_DISCONN_REASON_SERVICE_CHANGED);
            /* Reset discovery state so re-discovery can proceed cleanly */
            ancc->peer_service = NULL;
            ancc->peer_ds_notified = false;
            ancc->peer_ns_notified = false;
            ancc->peer_ns_cccd_pending_ds = false;
            for (int i = 0; i < ANCC_CHAR_MAX_NUM; i++)
            {
                ancc->peer_char[i] = NULL;
            }
            break;
        case BT_GATTC_EVENT_SERVICE:
            ancc_on_service(ancc, param.service);
            break;
        case BT_GATTC_EVENT_CHARACTER:
            ancc_on_character(ancc, param.character);
            break;
        case BT_GATTC_EVENT_DESC_WRITE_RSP:
            ancc_on_desc_write_rsp(ancc, param.desc_write_rsp);
            break;
        case BT_GATTC_EVENT_CONN_ENCRYPTED:
            ancc_on_conn_encrypted(ancc);
            break;
        case BT_GATTC_EVENT_NOTIFY:
            ancc_on_notify(ancc, param.notify);
            break;
        case BT_GATTC_EVENT_CHAR_WRITE_RSP:
        case BT_GATTC_EVENT_CHAR_READ_RSP:
        case BT_GATTC_EVENT_DESC_READ_RSP:
        case BT_GATTC_EVENT_MTU_CHANGED:
        case BT_GATTC_EVENT_CONN_UPDATED:
            break;
        default:
            break;
    }

    return true;
}

/* --------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------*/

void app_ble_ancc_init(void)
{
    bt_gattc_cfg_t cfg = {0};
    memset(ancc_prf_conn, 0, sizeof(ancc_prf_conn));
    memset(ancc_cb_list, 0, sizeof(ancc_cb_list));
    ancc_prf_id = bta_gattc_register_profile(ancc_gattc_callback, &cfg);
}

void app_ble_ancc_deinit(void)
{
    bta_gattc_unregister_profile(ancc_prf_id);
    memset(ancc_prf_conn, 0, sizeof(ancc_prf_conn));
    memset(ancc_cb_list, 0, sizeof(ancc_cb_list));
}

int app_ble_ancc_register_callback(const app_ancc_callback_t *cb)
{
    if (cb == NULL)
    {
        return -1;
    }
    for (int i = 0; i < ANCC_CALLBACK_LIST_MAX; i++)
    {
        if (ancc_cb_list[i] == NULL)
        {
            ancc_cb_list[i] = cb;
            return 0;
        }
    }
    return -1;
}

void app_ble_ancc_unregister_callback(const app_ancc_callback_t *cb)
{
    for (int i = 0; i < ANCC_CALLBACK_LIST_MAX; i++)
    {
        if (ancc_cb_list[i] == cb)
        {
            ancc_cb_list[i] = NULL;
            return;
        }
    }
}

int app_ble_ancc_get_notification_info(uint16_t connhdl, uint32_t ntf_uid,
                                       const uint8_t *att, uint16_t att_len)
{
    ancc_prf_t *ancc = ancc_get_prf(connhdl);
    if (ancc == NULL || att == NULL || att_len == 0)
    {
        return -1;
    }

    /* Wire format: [CmdID(1B)][NotificationUID(4B LE)][AttributeList] */
    uint16_t total = 1 + 4 + att_len;
    if (total > ANCC_MAX_LEN)
    {
        return -1;
    }

    uint8_t buf[ANCC_MAX_LEN];
    buf[0] = 0x00; /* CmdIdGetNtfAttr */
    buf[1] = (uint8_t)(ntf_uid);
    buf[2] = (uint8_t)(ntf_uid >> 8);
    buf[3] = (uint8_t)(ntf_uid >> 16);
    buf[4] = (uint8_t)(ntf_uid >> 24);
    memcpy(buf + 5, att, att_len);

    return ancc_write_ctrl_point(ancc, buf, total);
}

int app_ble_ancc_get_app_info(uint16_t connhdl, const char *app_id, uint16_t app_id_len,
                              const uint8_t *att, uint16_t att_len)
{
    ancc_prf_t *ancc = ancc_get_prf(connhdl);
    if (ancc == NULL || app_id == NULL || app_id_len == 0 || att == NULL || att_len == 0)
    {
        return -1;
    }

    /* Wire format: [CmdID(1B)][AppIdentifier(null-terminated)][AttributeList] */
    uint16_t total = 1 + app_id_len + att_len;
    if (total > ANCC_MAX_LEN)
    {
        return -1;
    }

    uint8_t buf[ANCC_MAX_LEN];
    buf[0] = 0x01; /* CmdIdGetAppAttr */
    memcpy(buf + 1, app_id, app_id_len);
    memcpy(buf + 1 + app_id_len, att, att_len);

    return ancc_write_ctrl_point(ancc, buf, total);
}

int app_ble_ancc_perform_action(uint16_t connhdl, uint32_t ntf_uid,
                                app_ancc_action_id_e action_id)
{
    ancc_prf_t *ancc = ancc_get_prf(connhdl);
    if (ancc == NULL)
    {
        return -1;
    }

    /* Wire format: [CmdID(1B)][NotificationUID(4B LE)][ActionID(1B)] */
    uint8_t buf[6];
    buf[0] = 0x02; /* CmdIdPerformNtfAction */
    buf[1] = (uint8_t)(ntf_uid);
    buf[2] = (uint8_t)(ntf_uid >> 8);
    buf[3] = (uint8_t)(ntf_uid >> 16);
    buf[4] = (uint8_t)(ntf_uid >> 24);
    buf[5] = (uint8_t)action_id;

    return ancc_write_ctrl_point(ancc, buf, sizeof(buf));
}

int app_ble_ancc_data_source_cfm(uint16_t connhdl)
{
    ancc_prf_t *ancc = ancc_get_prf(connhdl);
    if (ancc == NULL)
    {
        return -1;
    }
    ancc->fetch_busy = false;
    ancc_fetch_next(ancc);
    return 0;
}

int app_ble_ancc_get_message_detail(uint16_t connhdl, uint32_t ntf_uid,
                                    app_ancc_get_msg_detail_t detail)
{
    uint8_t att[32];
    uint8_t len = 0;

    if (detail.app_id)
    {
        att[len++] = ANCC_ATTR_ID_APP_ID;
    }
    if (detail.title)
    {
        att[len++] = ANCC_ATTR_ID_TITLE;
        att[len++] = (uint8_t)(detail.title_max_len & 0xFF);
        att[len++] = (uint8_t)(detail.title_max_len >> 8);
    }
    if (detail.subtitle)
    {
        att[len++] = ANCC_ATTR_ID_SUBTITLE;
        att[len++] = (uint8_t)(detail.subtitle_max_len & 0xFF);
        att[len++] = (uint8_t)(detail.subtitle_max_len >> 8);
    }
    if (detail.msg)
    {
        att[len++] = ANCC_ATTR_ID_MSG;
        att[len++] = (uint8_t)(detail.msg_max_len & 0xFF);
        att[len++] = (uint8_t)(detail.msg_max_len >> 8);
    }
    if (detail.msg_size)
    {
        att[len++] = ANCC_ATTR_ID_MSG_SIZE;
    }
    if (detail.date)
    {
        att[len++] = ANCC_ATTR_ID_DATE;
    }

    return app_ble_ancc_get_notification_info(connhdl, ntf_uid, att, len);
}

#endif /* ANCC_ENABLED */
