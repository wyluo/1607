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

#ifdef BLE_HRPS_ENABLED

/// Maximum number of RR-Interval values in a measurement
#define APP_HRPS_MAX_RR_INTERVAL    (4)

/// Feature bit positions
#define APP_HRPS_BODY_SENSOR_LOC_SUP_POS    (0)
#define APP_HRPS_ENGY_EXP_FEAT_SUP_POS      (1)

/// Feature bit masks
#define APP_HRPS_BODY_SENSOR_LOC_SUP_BIT    (1 << APP_HRPS_BODY_SENSOR_LOC_SUP_POS)
#define APP_HRPS_ENGY_EXP_FEAT_SUP_BIT      (1 << APP_HRPS_ENGY_EXP_FEAT_SUP_POS)

/// Heart Rate Measurement Flags field bit positions
#define APP_HRS_FLAG_HR_VALUE_FORMAT_POS        (0)
#define APP_HRS_FLAG_ENERGY_EXPENDED_PRESENT_POS (3)
#define APP_HRS_FLAG_RR_INTERVAL_PRESENT_POS    (4)

/// Body Sensor Location
typedef enum app_hrp_sen_loc
{
    APP_HRS_LOC_OTHER    = 0,
    APP_HRS_LOC_CHEST    = 1,
    APP_HRS_LOC_WRIST    = 2,
    APP_HRS_LOC_FINGER   = 3,
    APP_HRS_LOC_HAND     = 4,
    APP_HRS_LOC_EAR_LOBE = 5,
    APP_HRS_LOC_FOOT     = 6,
} app_hrp_sen_loc_t;

/// Heart Rate measurement structure
typedef struct app_hrs_hr_meas
{
    uint8_t  flags;
    uint16_t heart_rate;
    uint16_t energy_expended;
    uint8_t  nb_rr_interval;
    uint16_t rr_intervals[APP_HRPS_MAX_RR_INTERVAL];
} app_hrs_hr_meas_t;

/// Event callback set
typedef struct app_hrps_cb
{
    void (*cb_meas_send_cmp)(uint16_t connhdl, uint16_t status);
    void (*cb_energy_exp_reset)(uint16_t connhdl);
} app_hrps_cb_t;

/**
 * @brief Register event callbacks (pass NULL to unregister)
 * @param[in] cb  Pointer to callback set, or NULL to unregister
 */
void app_hrps_event_reg(const app_hrps_cb_t *cb);

/**
 * @brief Unregister event callbacks
 */
void app_hrps_event_unreg(void);

/**
 * @brief Send a Heart Rate measurement notification
 *
 * Pass BT_INVALID_HANDLE to send to all connections with notifications enabled.
 * Wait for cb_meas_send_cmp before calling again for the same connhdl.
 *
 * @param[in] connhdl  Target connection handle, or BT_INVALID_HANDLE for all
 * @param[in] p_meas   Pointer to the measurement data
 * @return 0 on success, negative on error
 */
int app_ble_hrps_meas_send(uint16_t connhdl, const app_hrs_hr_meas_t *p_meas);

#endif /* BLE_HRPS_ENABLED */

#ifdef __cplusplus
}
#endif
