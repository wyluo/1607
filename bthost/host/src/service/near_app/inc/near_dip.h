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
#ifndef __NEAR_DIP_H__
#define __NEAR_DIP_H__
#if defined(NEARLINK_HOST_SUPPORT) && defined(NEAR_DIP_SUPPORT)
#include "near_app.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum { // type-length-value
    NEAR_DEVICE_VENDOR_ID       = 0x00, // 0~255
    NEAR_DEVICE_PRODUCT_ID      = 0x01, // 0~255
    NEAR_DEVICE_SERIAL_NUMBER   = 0x02, // 0~255
    NEAR_DEVICE_HW_VERSION      = 0x03, // 0~255
    NEAR_DEVICE_FW_VERSION      = 0x04, // 0~255
    NEAR_DEVICE_SW_VERSION      = 0x05, // 0~255
    NEAR_DEVICE_LOCAL_NAME      = 0x06, // 0~255
    NEAR_DEVICE_APPEARANCE      = 0x07, // 3-byte
    NEAR_DEVICE_INVALID_INFO    = 0xFF,
} near_device_info_type_t;

typedef struct {
    uint8_t device_info_type;
    uint8_t device_info_len;
} __attribute__ ((packed)) near_device_info_item_t;

typedef struct { // a device can publish only one dip service data
    uint16_t service_uuid;
} __attribute__ ((packed)) near_dip_service_data_t;

extern const near_attribute_t NEAR_DIP_SERVICE[];

void near_dip_init(void);
const near_dip_service_data_t *near_dip_get_service_data(uint16_t *service_data_len);

/**
 * near dip client
 *
*/

typedef struct {
    near_device_info_type_t type;
    uint8_t con_idx;
    uint16_t connhdl;
    uint32_t appearance; // for NEAR_DEVICE_APPEARANCE
    const char *value; // for other device info
    uint16_t value_len;
} near_dip_client_callback_param_t;

typedef void (*near_dip_client_callback_t)(const near_dip_client_callback_param_t *param);

bt_status_t near_dip_start_discover(uint16_t connhdl);
bt_status_t near_dip_read_peer_device_info(uint16_t connhdl, near_device_info_type_t type);
bt_status_t near_dip_register_client_callback(near_dip_client_callback_t callback);

#ifdef __cplusplus
}
#endif
#endif /* NEAR_DIP_SUPPORT */
#endif /* __NEAR_DIP_H__ */
