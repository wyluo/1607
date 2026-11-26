/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 ****************************************************************************/
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CFG_APP_OTAC

typedef enum
{
    APP_MOTA_CCC_CHANGED = 0,
    APP_MOTA_DIS_CONN_EVENT,
    APP_MOTA_RECEIVE_DATA,
    APP_MOTA_MTU_UPDATE,
    APP_MOTA_SEND_DONE,
} APP_MOTA_EVENT_TYPE_E;

typedef struct
{
    uint8_t event_type;
    uint8_t conidx;
    uint16_t connhdl;
    union
    {
        uint8_t ntf_en;
        uint16_t mtu;
        uint8_t status;
        struct
        {
            uint16_t data_len;
            uint8_t *data;
        } receive_data;
    } param;
} app_mota_event_param_t;

typedef void (*app_mota_event_callback)(app_mota_event_param_t *param);

void app_ble_mota_init(void);
void app_ble_mota_deinit(void);
void app_mota_event_reg(app_mota_event_callback cb);
void app_mota_event_unreg(void);
bool app_mota_send_notification(uint16_t connhdl, const uint8_t *data, uint32_t len);
bool app_mota_send_indication(uint16_t connhdl, const uint8_t *data, uint32_t len);

#endif /* CFG_APP_OTAC */

#ifdef __cplusplus
}
#endif
