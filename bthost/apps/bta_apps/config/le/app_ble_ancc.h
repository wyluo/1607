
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
#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(ANCC_ENABLED)

#define ANCC_CALLBACK_LIST_MAX (4)

typedef enum
{
    ANCC_EVENT_ID_NTF_ADDED    = 0,
    ANCC_EVENT_ID_NTF_MODIFIED = 1,
    ANCC_EVENT_ID_NTF_REMOVED  = 2,
} app_ancc_event_id_e;

typedef enum
{
    ANCC_CATEGORY_ID_OTHER            = 0,
    ANCC_CATEGORY_ID_INCOMING_CALL    = 1,
    ANCC_CATEGORY_ID_MISSED_CALL      = 2,
    ANCC_CATEGORY_ID_VOICE_MAIL       = 3,
    ANCC_CATEGORY_ID_SOCIAL           = 4,
    ANCC_CATEGORY_ID_SCHEDULE         = 5,
    ANCC_CATEGORY_ID_EMAIL            = 6,
    ANCC_CATEGORY_ID_NEWS             = 7,
    ANCC_CATEGORY_ID_HEALTH_FITNESS   = 8,
    ANCC_CATEGORY_ID_BUSINESS_FINANCE = 9,
    ANCC_CATEGORY_ID_LOCATION         = 10,
    ANCC_CATEGORY_ID_ENTERTAINMENT    = 11,
} app_ancc_category_id_e;

typedef enum
{
    ANCC_ACTION_ID_POSITIVE = 0,
    ANCC_ACTION_ID_NEGATIVE = 1,
} app_ancc_action_id_e;

typedef enum
{
    ANCC_ATTR_ID_APP_ID           = 0,
    ANCC_ATTR_ID_TITLE            = 1,
    ANCC_ATTR_ID_SUBTITLE         = 2,
    ANCC_ATTR_ID_MSG              = 3,
    ANCC_ATTR_ID_MSG_SIZE         = 4,
    ANCC_ATTR_ID_DATE             = 5,
    ANCC_ATTR_ID_POS_ACTION_LABEL = 6,
    ANCC_ATTR_ID_NEG_ACTION_LABEL = 7,
} app_ancc_ntf_attr_id_e;

typedef struct
{
    uint8_t  evt_id;
    uint8_t  evt_flag;
    uint8_t  category_id;
    uint8_t  category_count;
    uint32_t ntf_uid;
} app_ancc_notification_info_t;

typedef struct
{
    bool     app_id;
    bool     title;
    bool     subtitle;
    bool     msg;
    bool     msg_size;
    bool     date;
    uint16_t title_max_len;
    uint16_t subtitle_max_len;
    uint16_t msg_max_len;
} app_ancc_get_msg_detail_t;

typedef enum
{
    ANCC_DISCONN_REASON_BLE_CLOSED     = 0, /* BLE link dropped */
    ANCC_DISCONN_REASON_SERVICE_CHANGED = 1, /* peer sent Service Changed indication */
} app_ancc_disconn_reason_e;

typedef struct
{
    /* ANCS ready: both NS and DS CCCDs have been written successfully */
    void (*on_connected)(uint16_t connhdl);
    /* ANCS no longer usable: BLE closed or peer service changed */
    void (*on_disconnected)(uint16_t connhdl, app_ancc_disconn_reason_e reason);
    /* Notification Source: a notification was added / modified / removed */
    void (*on_ntf_source)(uint16_t connhdl, const app_ancc_notification_info_t *info);
    /* Data Source: attribute response for GetNotificationAttributes (cmd_id=0x00)
     *              or GetAppAttributes (cmd_id=0x01) */
    void (*on_data_source)(uint16_t connhdl, uint8_t cmd_id, const uint8_t *data, uint16_t len);
} app_ancc_callback_t;

/**
 * @brief Register a callback set. Up to ANCC_CALLBACK_LIST_MAX sets may be registered.
 *        Individual function pointers within the struct may be NULL.
 * @return 0 on success, -1 if the list is full.
 */
int app_ble_ancc_register_callback(const app_ancc_callback_t *cb);

/**
 * @brief Unregister a previously registered callback set.
 */
void app_ble_ancc_unregister_callback(const app_ancc_callback_t *cb);

/**
 * @brief Convenience wrapper: build and send a GetNotificationAttributes request
 *        for the given UID, requesting the attribute fields described by @p detail.
 */
int app_ble_ancc_get_message_detail(uint16_t connhdl, uint32_t ntf_uid,
                                    app_ancc_get_msg_detail_t detail);

/**
 * @brief Send a raw GetNotificationAttributes request to the control point.
 *        @p att points to the packed attribute-ID list (with length fields where required).
 */
int app_ble_ancc_get_notification_info(uint16_t connhdl, uint32_t ntf_uid,
                                       const uint8_t *att, uint16_t att_len);

/**
 * @brief Send a GetAppAttributes request to the control point.
 *        @p app_id must be a null-terminated string; @p app_id_len includes the null byte.
 */
int app_ble_ancc_get_app_info(uint16_t connhdl, const char *app_id, uint16_t app_id_len,
                              const uint8_t *att, uint16_t att_len);

/**
 * @brief Send a PerformNotificationAction request to the control point.
 */
int app_ble_ancc_perform_action(uint16_t connhdl, uint32_t ntf_uid,
                                app_ancc_action_id_e action_id);

/**
 * @brief Confirm that the upper layer has finished processing the last on_data_source
 *        callback. Triggers fetching the next queued notification, if any.
 *        Must be called once per on_data_source invocation (from any context).
 */
int app_ble_ancc_data_source_cfm(uint16_t connhdl);

#endif /* ANCC_ENABLED */
#ifdef __cplusplus
}
#endif
