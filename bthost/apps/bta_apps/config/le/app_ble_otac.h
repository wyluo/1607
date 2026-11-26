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

typedef struct
{
    void (*otac_connected_done_cb)(uint8_t conidx);
    void (*otac_disconnected_done_cb)(uint8_t conidx);
    void (*otac_mtu_exchanged_done_cb)(uint8_t conidx, uint16_t mtu);
    void (*otac_discover_done_cb)(uint8_t conidx, uint16_t mtu);
    void (*otac_data_received_cb)(uint8_t conidx, const uint8_t *data,
                                  uint16_t len);
    void (*otac_tx_done_cb)(uint8_t conidx, uint8_t err_code);
    void (*otac_notification_disabled_cb)(uint8_t conidx);
} app_otac_event_cb_t;

void app_ble_otac_init(void);
void app_ble_otac_deinit(void);
void app_otac_register_callback(app_otac_event_cb_t *callback);
void app_otac_control_notification(uint8_t conidx, bool enable);
bool app_otac_send_data_via_write_command(uint8_t conidx, const uint8_t *data,
                                          uint32_t len);
bool app_otac_send_data_via_write_request(uint8_t conidx, const uint8_t *data,
                                          uint32_t len);

#endif /* CFG_APP_OTAC */

#ifdef __cplusplus
}
#endif
