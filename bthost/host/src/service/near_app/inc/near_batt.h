/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef __NEAR_BATT_H__
#define __NEAR_BATT_H__
#if defined(NEARLINK_HOST_SUPPORT) && defined(NEAR_BATT_SUPPORT)
#include "near_app.h"
#ifdef __cplusplus
extern "C" {
#endif

#define NEAR_BATT_INST_LOCAL_DEVICE 0x00
#define NEAR_BATT_INST_PEER_TWS_BUD 0x01

#define NEAR_BATT_MAX_LOCAL_DESCRIPTION_SIZE (8)

typedef enum { // type-length-value
    NEAR_BATTERY_REMAINING_PERCENTAGE   = 0x00, // 1-byte
    NEAR_BATTERY_REMAINING_CAPACITY     = 0x01, // 2-byte
    NEAR_BATTERY_TOTAL_CAPACITY         = 0x02, // 2-byte
    NEAR_BATTERY_RATED_TOTAL_CAPACITY   = 0x03, // 2-byte
    NEAR_BATTERY_REMAINING_WORKING_TIME = 0x04, // 4-byte
    NEAR_BATTERY_PROPERTY_MAX_COUNT     = 0x05,
    NEAR_BATTERY_SERVICE_DESCRIPTION    = 0x05, // utf-8 string
    NEAR_BATTERY_INVALID_INFO_TYPE      = 0xFF,
} near_battery_info_type_t;

typedef struct {
    uint8_t battery_level; // 0 ~ 100
    uint16_t remaining_capacity;
    uint16_t total_capacity;
    uint16_t rated_total_capacity;
    uint32_t remaining_working_time;
    uint8_t description_len;
    uint8_t service_description[NEAR_BATT_MAX_LOCAL_DESCRIPTION_SIZE];
} near_batt_instance_t;

typedef struct {
    uint8_t battery_info_type;
    uint8_t battery_info_len;
} __attribute__ ((packed)) near_batt_info_item_t;

typedef struct { // a device can publish multiple batt service data, they shall have different property description
    uint16_t service_uuid;
} __attribute__ ((packed)) near_batt_service_data_t;

extern const near_attribute_t NEAR_BATT_SERVICE[];

void near_batt_init(void);
const near_batt_service_data_t *near_batt_get_service_data(uint8_t service_instance, uint16_t *service_data_len);
bt_status_t near_report_battery_level(uint8_t service_instance, uint8_t battery_level);

/**
 * near batt client
 *
*/

typedef struct {
    near_battery_info_type_t type;
    uint8_t con_idx;
    uint16_t connhdl;
    uint32_t value; // for other battery info types
    const char *service_description; // only if peer provide the description
    uint16_t description_len;
    uint8_t service_instance;
} near_batt_client_callback_param_t;

typedef void (*near_batt_client_callback_t)(const near_batt_client_callback_param_t *param);

bt_status_t near_batt_start_discover(uint16_t connhdl);
bt_status_t near_batt_read_peer_battery_info(uint16_t connhdl, uint8_t instance, near_battery_info_type_t type);
bt_status_t near_batt_register_client_callback(near_batt_client_callback_t callback);

#ifdef __cplusplus
}
#endif
#endif /* NEAR_BATT_SUPPORT */
#endif /* __NEAR_BATT_H__ */
