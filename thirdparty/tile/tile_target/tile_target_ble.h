
// Copyright 2018 Google LLC.
#ifndef TILE_TARGET_BLE_H
#define TILE_TARGET_BLE_H


#include "bluetooth_ble_api.h"
#include "cmsis_os.h"


#ifdef __cplusplus
extern "C" {
#endif


/**
 * Following declares the standard BLE
 * Interface API.
 */
#define TILE_BLE_CONNECTION_INTERVAL_MIN_IN_MS        20
#define TILE_BLE_CONNECTION_INTERVAL_MAX_IN_MS        40
#define TILE_BLE_CONNECTION_SUPERVISOR_TIMEOUT_IN_MS  6000
#define TILE_BLE_CONNECTION_SLAVELATENCY              0
#define TILE_GET_RSSI_TIME_VALUE      800

enum {
    APP_TILE_MESSAGE_ID_CUSTOMER_FUNC,
    APP_TILE_MESSAGE_ID_MAX
};

extern const struct app_subtask_handlers app_tile_table_handler;

typedef void(*app_tile_tx_done_t)(void);
void app_tile_init(void);
bool app_tile_disconnect(void);
uint8_t app_tile_ble_get_connection_index(void);
void app_tile_get_rssi_timer_init(void);
void app_tile_get_rssi_timer_cancel(void);
void tile_ble_data_fill_handler(void *param);

#ifdef __cplusplus
}
#endif

#endif  // TILE_TARGET_BLE_H

