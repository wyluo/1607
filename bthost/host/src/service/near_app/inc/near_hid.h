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
#ifndef __NEAR_HID_H__
#define __NEAR_HID_H__
#include "hid_service.h"
#include "near_ssap.h"
#ifdef __cplusplus
extern "C" {
#endif

#define NEAR_HID_DEVICE_TYPE_CUSTOMIZED         0x00
#define NEAR_HID_DEVICE_TYPE_BOOT_KEYBOARD      0x01
#define NEAR_HID_DEVICE_TYPE_BOOT_MOUSED        0x02
#define NEAR_HID_DEVICE_TYPE_NORMAL_USB_HID     0x03
#define NEAR_HID_DEVICE_TYPE_HIGH_PRICISE_PEN   0x04
#define NEAR_HID_DEVICE_TYPE_1KHZ_MOUSE         0x05
#define NEAR_HID_DEVICE_TYPE_2KHZ_MOUSE         0x06
#define NEAR_HID_DEVICE_TYPE_4KHZ_MOUSE         0x07

#define NEAR_HID_WORKING_STATE_NORMAL   0x00
#define NEAR_HID_WORKING_STATE_SUSPEND  0x01

#define NEAR_HID_INPUT_REPORT_TYPE      0x01 // hid device send to hid host, can be read
#define NEAR_HID_OUTPUT_REPORT_TYPE     0x02 // hid host send to hid device, can be read write
#define NEAR_HID_FEATURE_REPORT_TYPE    0x03 // hid device send to hid host, can be read write

#define NEAR_HID_SRC_PORT 0x1001
#define NEAR_HID_DST_PORT 0x1002

typedef enum {
    NEAR_HID_HOST_READ_WORKING_STATE,
    NEAR_HID_HOST_READ_INPUT_REPORT,
    NEAR_HID_HOST_READ_FEATURE_REPORT,
} near_hid_host_read_opcode_t;

typedef enum {
    NEAR_HID_HOST_WRITE_WORKING_STATE,
    NEAR_HID_HOST_WRITE_OUTPUT_REPORT,
    NEAR_HID_HOST_WRITE_FEATURE_REPORT,
} near_hid_host_write_opcode_t;

typedef struct { // a device can publish multiple hid service data
    uint16_t service_uuid;
    uint8_t device_type;
} __attribute__ ((packed)) near_hid_service_data_t;

typedef struct {
    uint8_t device_type; // 0x00 customized, 0x01 Boot Keyboard, 0x02 Boot Mouse
    // uint8_t report_descriptor[1]; // only exist if type is 0x00
} __attribute__ ((packed)) near_hid_descriptor_format_t;

typedef struct {
    uint8_t state; // 0x00 normal, 0x01 suspend
} __attribute__ ((packed)) near_hid_working_state_t;

typedef struct { // the client and the server can exchange data using the src_port and dst_port
    uint8_t report_id;
    uint8_t report_type; // 0x01 input report, 0x02 output report, 0x03 feature report
    uint16_t handle;
    uint16_t src_port; // 0x0000 report info not exchanged in data plane, 0xffff if transparent mode
    uint16_t dst_port; // 0x0000 report info not exchanged in data plane, 0xffff if transparent mode, if not transparent mode and support write, client can modify dest port
} __attribute__ ((packed)) near_hid_report_info_t;

#ifdef NEAR_HID_DEVICE_SUPPORT
void near_hid_device_init(void);
bt_status_t near_hid_device_send_sensor_report(const struct hid_sensor_report_t *report);
bt_status_t near_hid_device_send_mouse_input_report(const hid_mouse_boot_input_report_t *report);
bt_status_t near_hid_device_send_mouse_control_report(const hid_mousectl_report_t *report);
bt_status_t near_hid_device_send_mediakey_report(const struct keyboard_control_key_t *report);
#endif

#ifdef NEAR_HID_HOST_SUPPORT
void near_hid_host_init(void);
bt_status_t near_hid_host_start_discover(uint16_t connhdl);
bt_status_t near_hid_host_read_request(near_hid_host_read_opcode_t read_op, uint16_t service_handle, uint8_t report_id);
bt_status_t near_hid_host_write_request(near_hid_host_write_opcode_t write_op, uint16_t service_handle, uint8_t report_id, const uint8_t *data, uint16_t data_len);
#endif

#ifdef __cplusplus
}
#endif
#endif /* __NEAR_HID_H__ */
