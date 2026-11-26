/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * OTAC GATT client adapted from the VIVO dongle branch to the RC07-03
 * BTA GATT client API.
 *
 ****************************************************************************/
#if defined(CFG_APP_OTAC) && defined(BLE_HOST_SUPPORT)

#include <string.h>

#include "bta_gatt_api.h"
#include "hal_trace.h"

#include "app_ble_ota.h"
#include "app_ble_otac.h"

#define APP_OTAC_PREF_MTU             512
#define APP_OTAC_INVALID_PRF_ID       0xFF
#define APP_OTAC_INVALID_CONIDX       0xFF
#define APP_OTAC_CCCD_UUID            0x2902
#define APP_OTAC_DEFAULT_ATT_MTU      23

static const bt_attr_uuid_t otac_service_uuid_128_le =
    {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66,
     0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66};
static const bt_attr_uuid_t otac_character_uuid_128_le =
    {0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77,
     0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77};

typedef struct
{
    bt_gatt_prf_t head;
    bool notification_enabled;
    bool notification_write_pending;
    bool pending_notification_enable;
    bool notification_write_queued;
    bool queued_notification_enable;
    bool ready;
    uint16_t mtu;
    bt_gatt_peer_serv_t *peer_service;
    bt_gatt_peer_char_t *peer_character;
} app_otac_prf_t;

typedef struct
{
    uint8_t prf_id;
    app_otac_event_cb_t *event_cb;
    app_otac_prf_t connections[BLE_CONNECTION_MAX];
} app_otac_env_t;

static app_otac_env_t app_otac_env =
{
    .prf_id = APP_OTAC_INVALID_PRF_ID,
};

static void app_otac_reset_connection(app_otac_prf_t *connection)
{
    memset(connection, 0, sizeof(*connection));
    connection->head.con_idx = APP_OTAC_INVALID_CONIDX;
    connection->head.connhdl = BT_INVALID_HANDLE;
    connection->mtu = APP_OTAC_DEFAULT_ATT_MTU;
}

static app_otac_prf_t *app_otac_find_by_conidx(uint8_t conidx)
{
    for (uint8_t i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        if (app_otac_env.connections[i].head.con_idx == conidx &&
            app_otac_env.connections[i].head.connhdl != BT_INVALID_HANDLE)
        {
            return &app_otac_env.connections[i];
        }
    }
    return NULL;
}

static app_otac_prf_t *app_otac_find_by_connhdl(uint16_t connhdl)
{
    for (uint8_t i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        if (app_otac_env.connections[i].head.connhdl == connhdl)
        {
            return &app_otac_env.connections[i];
        }
    }
    return NULL;
}

static app_otac_prf_t *app_otac_find_free(void)
{
    return app_otac_find_by_connhdl(BT_INVALID_HANDLE);
}

static void app_otac_start_discover(app_otac_prf_t *connection)
{
    connection->ready = false;
    connection->notification_enabled = false;
    connection->notification_write_pending = false;
    connection->notification_write_queued = false;
    connection->peer_service = NULL;
    connection->peer_character = NULL;
    bta_gattc_discover_service(&connection->head, 0,
                               otac_service_uuid_128_le.attr_uuid);
}

static int app_otac_set_notification(app_otac_prf_t *connection, bool enable)
{
    if (connection == NULL || connection->peer_character == NULL)
    {
        return -1;
    }

    if (connection->notification_write_pending)
    {
        connection->notification_write_queued = true;
        connection->queued_notification_enable = enable;
        return 0;
    }
    if (connection->notification_enabled == enable)
    {
        return 0;
    }

    uint16_t cccd = enable ? BT_GATT_CCCD_NOTIFICATION : 0;
    connection->notification_write_pending = true;
    connection->pending_notification_enable = enable;
    int status = bta_gattc_write_descriptor_value(&connection->head,
                                                  connection->peer_character,
                                                  APP_OTAC_CCCD_UUID,
                                                  (uint8_t *)&cccd,
                                                  sizeof(cccd));
    if (status != 0)
    {
        connection->notification_write_pending = false;
    }
    return status;
}

static bool app_otac_write(uint8_t conidx, bool write_command,
                           const uint8_t *data, uint32_t len)
{
    app_otac_prf_t *connection = app_otac_find_by_conidx(conidx);
    if (connection == NULL || !connection->ready ||
        connection->peer_character == NULL || data == NULL ||
        len == 0 || len > UINT16_MAX)
    {
        return false;
    }

    if (write_command && len > (uint32_t)connection->mtu - 3)
    {
        return false;
    }

    int status;
    if (write_command)
    {
        status = bta_gattc_write_character_command(&connection->head,
                                                    connection->peer_character,
                                                    data, (uint16_t)len, false);
    }
    else
    {
        status = bta_gattc_write_character_value(&connection->head,
                                                  connection->peer_character,
                                                  data, (uint16_t)len);
    }
    return status == 0;
}

static void app_otac_opened(bt_gatt_prf_t *prf, uint16_t mtu)
{
    app_otac_prf_t *connection = app_otac_find_by_connhdl(prf->connhdl);
    if (connection == NULL)
    {
        connection = app_otac_find_free();
    }
    if (connection == NULL)
    {
        TRACE(0, "[OTAC] no free connection slot");
        return;
    }

    app_otac_reset_connection(connection);
    connection->head = *prf;
    if (mtu != 0)
    {
        connection->mtu = mtu;
    }
    if (app_otac_env.event_cb &&
        app_otac_env.event_cb->otac_connected_done_cb)
    {
        app_otac_env.event_cb->otac_connected_done_cb(prf->con_idx);
    }
    app_otac_start_discover(connection);
}

static void app_otac_closed(app_otac_prf_t *connection)
{
    uint8_t conidx = connection->head.con_idx;
    bool was_ready = connection->ready;
    if (app_otac_env.event_cb &&
        app_otac_env.event_cb->otac_disconnected_done_cb)
    {
        app_otac_env.event_cb->otac_disconnected_done_cb(conidx);
    }
    app_otac_reset_connection(connection);

    /* Promote an already validated target after the selected link is lost. */
    if (was_ready &&
        app_otac_env.event_cb &&
        app_otac_env.event_cb->otac_discover_done_cb)
    {
        for (uint8_t i = 0; i < BLE_CONNECTION_MAX; i++)
        {
            app_otac_prf_t *candidate = &app_otac_env.connections[i];
            if (candidate->ready)
            {
                app_otac_env.event_cb->otac_discover_done_cb(
                    candidate->head.con_idx, candidate->mtu);
                break;
            }
        }
    }
}

static void app_otac_discovery_complete(app_otac_prf_t *connection)
{
    if (connection->peer_character == NULL)
    {
        TRACE(0, "[OTAC] characteristic not found conidx=%d",
              connection->head.con_idx);
        return;
    }
    if (bta_gattc_read_character_value(&connection->head,
                                       connection->peer_character) != 0)
    {
        TRACE(0, "[OTAC] read target role failed conidx=%d",
              connection->head.con_idx);
    }
}

static bool app_otac_target_role_is_eligible(uint8_t role)
{
    return role == APP_BLE_OTA_TARGET_ROLE_STANDALONE ||
           role == APP_BLE_OTA_TARGET_ROLE_TWS_MASTER;
}

static void app_otac_target_info_read_done(
    app_otac_prf_t *connection, const bt_gattc_char_read_rsp_t *response)
{
    if (response->error_code != 0 || response->value == NULL ||
        response->value_len != sizeof(app_ble_ota_target_info_t))
    {
        TRACE(0, "[OTAC] invalid target info conidx=%d err=%d len=%d",
              connection->head.con_idx, response->error_code,
              response->value_len);
        return;
    }

    const app_ble_ota_target_info_t *target_info =
        (const app_ble_ota_target_info_t *)response->value;
    if (target_info->magic[0] != APP_BLE_OTA_TARGET_INFO_MAGIC_0 ||
        target_info->magic[1] != APP_BLE_OTA_TARGET_INFO_MAGIC_1 ||
        target_info->version != APP_BLE_OTA_TARGET_INFO_VERSION)
    {
        TRACE(0, "[OTAC] unsupported target info conidx=%d magic=%02x%02x ver=%d",
              connection->head.con_idx, target_info->magic[0],
              target_info->magic[1], target_info->version);
        return;
    }

    if (!app_otac_target_role_is_eligible(target_info->role))
    {
        TRACE(0, "[OTAC] reject target conidx=%d role=%d",
              connection->head.con_idx, target_info->role);
        return;
    }

    TRACE(0, "[OTAC] accept target conidx=%d role=%d",
          connection->head.con_idx, target_info->role);
    if (app_otac_set_notification(connection, true) != 0)
    {
        TRACE(0, "[OTAC] enable notification failed conidx=%d",
              connection->head.con_idx);
    }
}

static void app_otac_notification_write_done(app_otac_prf_t *connection,
                                              uint8_t error_code)
{
    if (!connection->notification_write_pending)
    {
        TRACE(0, "[OTAC] unexpected CCCD write response conidx=%d",
              connection->head.con_idx);
        return;
    }

    bool enable = connection->pending_notification_enable;
    connection->notification_write_pending = false;
    if (error_code != 0)
    {
        TRACE(0, "[OTAC] CCCD write failed enable=%d err=%d",
              enable, error_code);
    }
    else
    {
        connection->notification_enabled = enable;
        if (enable)
        {
            connection->ready = true;
            if (app_otac_env.event_cb &&
                app_otac_env.event_cb->otac_discover_done_cb)
            {
                app_otac_env.event_cb->otac_discover_done_cb(
                    connection->head.con_idx, connection->mtu);
            }
        }
        else
        {
            connection->ready = false;
            if (app_otac_env.event_cb &&
                app_otac_env.event_cb->otac_notification_disabled_cb)
            {
                app_otac_env.event_cb->otac_notification_disabled_cb(
                    connection->head.con_idx);
            }
        }
    }

    if (connection->notification_write_queued)
    {
        bool queued_enable = connection->queued_notification_enable;
        connection->notification_write_queued = false;
        if (app_otac_set_notification(connection, queued_enable) != 0)
        {
            TRACE(0, "[OTAC] queued CCCD write failed enable=%d conidx=%d",
                  queued_enable, connection->head.con_idx);
        }
    }
}

static bool app_otac_gattc_callback(bt_gatt_prf_t *prf,
                                    bt_gattc_event_t event,
                                    bt_gattc_callback_param_t param)
{
    if (event == BT_GATTC_EVENT_OPENED)
    {
        app_otac_opened(prf, param.opened->mtu);
        return false;
    }

    app_otac_prf_t *connection = app_otac_find_by_connhdl(prf->connhdl);
    if (connection == NULL)
    {
        return false;
    }

    switch (event)
    {
        case BT_GATTC_EVENT_CLOSED:
            app_otac_closed(connection);
            break;
        case BT_GATTC_EVENT_MTU_CHANGED:
            connection->mtu = param.mtu_changed->mtu;
            if (app_otac_env.event_cb &&
                app_otac_env.event_cb->otac_mtu_exchanged_done_cb)
            {
                app_otac_env.event_cb->otac_mtu_exchanged_done_cb(
                    connection->head.con_idx, param.mtu_changed->mtu);
            }
            break;
        case BT_GATTC_EVENT_SERVICE_CHANGED:
            app_otac_start_discover(connection);
            break;
        case BT_GATTC_EVENT_SERVICE:
            if (param.service->error_code == 0 && param.service->service)
            {
                connection->peer_service = param.service->service;
                bta_gattc_discover_all_characters(&connection->head,
                                                   connection->peer_service);
            }
            break;
        case BT_GATTC_EVENT_CHARACTER:
        {
            bt_gattc_character_t *character = param.character;
            if (character->error_code == 0 && character->character &&
                memcmp(character->uuid_le,
                       otac_character_uuid_128_le.attr_uuid,
                       BT_GATT_UUID_128_LEN) == 0)
            {
                connection->peer_character = character->character;
            }
            if (character->discover_cmpl)
            {
                app_otac_discovery_complete(connection);
            }
            break;
        }
        case BT_GATTC_EVENT_DESC_WRITE_RSP:
            if (param.desc_write_rsp->character == connection->peer_character &&
                param.desc_write_rsp->desc_uuid == APP_OTAC_CCCD_UUID)
            {
                app_otac_notification_write_done(
                    connection, param.desc_write_rsp->error_code);
            }
            break;
        case BT_GATTC_EVENT_CHAR_READ_RSP:
            if (param.char_read_rsp->character == connection->peer_character)
            {
                app_otac_target_info_read_done(connection,
                                               param.char_read_rsp);
            }
            break;
        case BT_GATTC_EVENT_CHAR_WRITE_RSP:
            if (app_otac_env.event_cb &&
                app_otac_env.event_cb->otac_tx_done_cb)
            {
                app_otac_env.event_cb->otac_tx_done_cb(
                    connection->head.con_idx,
                    param.char_write_rsp->error_code);
            }
            break;
        case BT_GATTC_EVENT_NOTIFY:
            if (param.notify->character == connection->peer_character &&
                app_otac_env.event_cb &&
                app_otac_env.event_cb->otac_data_received_cb)
            {
                app_otac_env.event_cb->otac_data_received_cb(
                    connection->head.con_idx, param.notify->value,
                    param.notify->value_len);
            }
            break;
        default:
            break;
    }
    return false;
}

void app_ble_otac_init(void)
{
    if (app_otac_env.prf_id != APP_OTAC_INVALID_PRF_ID)
    {
        return;
    }

    for (uint8_t i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        app_otac_reset_connection(&app_otac_env.connections[i]);
    }
    bt_gattc_cfg_t cfg = {.preferred_mtu = APP_OTAC_PREF_MTU};
    app_otac_env.prf_id = bta_gattc_register_profile(app_otac_gattc_callback,
                                                     &cfg);
}

void app_ble_otac_deinit(void)
{
    if (app_otac_env.prf_id == APP_OTAC_INVALID_PRF_ID)
    {
        return;
    }
    bta_gattc_unregister_profile(app_otac_env.prf_id);
    app_otac_env.prf_id = APP_OTAC_INVALID_PRF_ID;
    for (uint8_t i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        app_otac_prf_t *connection = &app_otac_env.connections[i];
        if (connection->head.connhdl != BT_INVALID_HANDLE &&
            app_otac_env.event_cb &&
            app_otac_env.event_cb->otac_disconnected_done_cb)
        {
            app_otac_env.event_cb->otac_disconnected_done_cb(
                connection->head.con_idx);
        }
        app_otac_reset_connection(connection);
    }
}

void app_otac_register_callback(app_otac_event_cb_t *callback)
{
    app_otac_env.event_cb = callback;
    if (callback == NULL ||
        app_otac_env.prf_id == APP_OTAC_INVALID_PRF_ID)
    {
        return;
    }

    for (uint8_t i = 0; i < BLE_CONNECTION_MAX; i++)
    {
        app_otac_prf_t *connection = &app_otac_env.connections[i];
        if (connection->head.connhdl == BT_INVALID_HANDLE)
        {
            continue;
        }
        if (callback->otac_connected_done_cb)
        {
            callback->otac_connected_done_cb(connection->head.con_idx);
        }
        if (connection->ready && callback->otac_discover_done_cb)
        {
            callback->otac_discover_done_cb(connection->head.con_idx,
                                            connection->mtu);
        }
    }
}

void app_otac_control_notification(uint8_t conidx, bool enable)
{
    app_otac_prf_t *connection = app_otac_find_by_conidx(conidx);
    if (connection == NULL)
    {
        return;
    }
    if (app_otac_set_notification(connection, enable) != 0)
    {
        TRACE(0, "[OTAC] CCCD write request failed enable=%d conidx=%d",
              enable, conidx);
    }
}

bool app_otac_send_data_via_write_command(uint8_t conidx, const uint8_t *data,
                                          uint32_t len)
{
    return app_otac_write(conidx, true, data, len);
}

bool app_otac_send_data_via_write_request(uint8_t conidx, const uint8_t *data,
                                          uint32_t len)
{
    return app_otac_write(conidx, false, data, len);
}

#endif /* CFG_APP_OTAC && BLE_HOST_SUPPORT */
