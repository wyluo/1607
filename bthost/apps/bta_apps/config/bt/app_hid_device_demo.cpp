/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#ifdef BT_HID_DEVICE

#include <cstring>

#include "app_hid_device_demo.h"
#include "bta_hid_device_api.h"
#include "hal_trace.h"

#ifndef TRACE
#define TRACE(attr, str, ...)   TR_INFO(attr, str, ##__VA_ARGS__)
#endif

// HID Descriptor Type
#define HID_DESCRIPTOR_TYPE     0x22

// Main Item
#define HID_MAIN_ITEM_INPUT(d)          0x81,d
#define HID_MAIN_ITEM_OUTPUT(d)         0x91,d
#define HID_MAIN_ITEM_FEATURE(d)        0xb1,d
#define HID_MAIN_ITEM_COLLECTION(c)     0xa1,c
#define HID_MAIN_ITEM_END_COLLECTION()  0xc0

// Collection types
#define HID_COLLECTION_PHYSICAL         0x00
#define HID_COLLECTION_APPLICATION      0x01
#define HID_COLLECTION_LOGICAL          0x02

// Data/Constant, Array/Variable, Absolute/Relative
#define HID_DATA 0x00
#define HID_CNST 0x01
#define HID_ARR  0x00
#define HID_VAR  0x02
#define HID_ABS  0x00
#define HID_REL  0x04

// Global Item
#define HID_GLOBAL_ITEM_USAGE_PAGE(n)               0x05,n
#define HID_GLOBAL_ITEM_USAGE_PAGE_2B(n)            0x06,n
#define HID_GLOBAL_ITEM_LOGICAL_MIN(n)              0x15,n
#define HID_GLOBAL_ITEM_LOGICAL_MAX(n)              0x25,n
#define HID_GLOBAL_ITEM_LOGICAL_MIN_2B(l,h)         0x16,l,h
#define HID_GLOBAL_ITEM_LOGICAL_MAX_2B(l,h)         0x26,l,h
#define HID_GLOBAL_ITEM_PHYSICAL_MIN(n)             0x35,n
#define HID_GLOBAL_ITEM_PHYSICAL_MAX(n)             0x45,n
#define HID_GLOBAL_ITEM_PHYSICAL_MIN_4B(l,n,m,h)    0x37,l,n,m,h
#define HID_GLOBAL_ITEM_PHYSICAL_MAX_4B(l,n,m,h)    0x47,l,n,m,h
#define HID_GLOBAL_ITEM_UNIT_EXPONENT(n)            0x55,n
#define HID_GLOBAL_ITEM_UNIT(n)                     0x65,n
#define HID_GLOBAL_ITEM_UNIT_2B(n)                  0x66,n
#define HID_GLOBAL_ITEM_REPORT_SIZE(n)              0x75,n
#define HID_GLOBAL_ITEM_REPORT_ID(n)                0x85,n
#define HID_GLOBAL_ITEM_REPORT_COUNT(n)             0x95,n

// Local Item
#define HID_LOCAL_ITEM_USAGE_ID(n)          0x09,n
#define HID_LOCAL_ITEM_USAGE_ID_2B(n)       0x0a,n
#define HID_LOCAL_ITEM_USAGE_MIN(n)         0x19,n
#define HID_LOCAL_ITEM_USAGE_MAX(n)         0x29,n

// Usage Pages
#define HID_USAGE_PAGE_GENERIC_DESKTOP 0x01
#define HID_USAGE_PAGE_KEY_CODES       0x07
#define HID_USAGE_PAGE_LEDS            0x08
#define HID_USAGE_PAGE_BUTTONS         0x09
#define HID_USAGE_PAGE_CONSUMER        0x0c
#define HID_USAGE_PAGE_SENSOR          0x20

// Usage IDs - Generic Desktop
#define HID_USAGE_ID_POINTER    0x01
#define HID_USAGE_ID_MOUSE      0x02
#define HID_USAGE_ID_KEYBOARD   0x06
#define HID_USAGE_ID_KEYPAD     0x07
#define HID_USAGE_ID_X          0x30
#define HID_USAGE_ID_Y          0x31

// Usage IDs - Key Codes
#define HID_USAGE_ID_KEYCODE_L_CTRL     0xe0
#define HID_USAGE_ID_KEYCODE_R_WIN      0xe7

// Usage IDs - LEDs
#define HID_USAGE_ID_NUM_LOCK           0x01
#define HID_USAGE_ID_KANA               0x05

// Usage IDs - Buttons
#define HID_USAGE_ID_BUTTON_1           0x01
#define HID_USAGE_ID_BUTTON_3           0x03

// Usage IDs - Consumer
#define HID_USAGE_ID_CONSUMER_CONTROL       0x01
#define HID_USAGE_ID_POWER                  0x30
#define HID_USAGE_ID_PLAY                   0xb0
#define HID_USAGE_ID_PAUSE                  0xb1
#define HID_USAGE_ID_STOP                   0xb7
#define HID_USAGE_ID_EJECT                  0xb8
#define HID_USAGE_ID_PLAY_PAUSE             0xcd
#define HID_USAGE_ID_VOLUME_INC             0xe9
#define HID_USAGE_ID_VOLUME_DEC             0xea
#define HID_USAGE_ID_CONSUMER_CONTROL_CONF  0x83,0x01
#define HID_USAGE_ID_NEXT_TRACK             0xb5
#define HID_USAGE_ID_PREV_TRACK             0xb6
#define HID_USAGE_ID_HOME                   0x23,0x02
#define HID_USAGE_ID_BACK                   0x24,0x02
#define HID_USAGE_ID_FORWARD                0x25,0x02

// Usage IDs - Sensor (Head Tracker)
#define HID_SENSOR_USAGE_ID_OTHER_CUSTOM        0xE1
#define HID_SENSOR_USAGE_ID_DESCRIPTION         0x08,0x03
#define HID_SENSOR_USAGE_ID_UNIQUE_ID           0x02,0x03
#define HID_SENSOR_USAGE_ID_REPORTING_STATE     0x16,0x03
#define HID_SENSOR_REPORTING_STATE_NO_EVENTS    0x40,0x08
#define HID_SENSOR_REPORTING_STATE_ALL_EVENTS   0x41,0x08
#define HID_SENSOR_USAGE_ID_POWER_STATE         0x19,0x03
#define HID_SENSOR_POWER_STATE_POWER_OFF        0x55,0x08
#define HID_SENSOR_POWER_STATE_FULL_POWER       0x51,0x08
#define HID_SENSOR_USAGE_ID_REPORT_INTERVAL     0x0E,0x03
#define HID_SENSOR_USAGE_ID_UNITS_SECOND        0x01,0x10
#define HID_SENSOR_USAGE_ID_CUSTOM_DATA_1       0x44,0x05
#define HID_SENSOR_USAGE_ID_CUSTOM_DATA_2       0x45,0x05
#define HID_SENSOR_USAGE_ID_CUSTOM_DATA_3       0x46,0x05

// Report IDs
#define HID_KEYBOARD_INPUT_REPORT_ID        0x01
#define HID_MOUSECLK_INPUT_REPORT_ID        0x02
#define HID_MEDIAKEY_INPUT_REPORT_ID        0x03
#define HID_MOUSECTL_INPUT_REPORT_ID        0x04
#define HID_SENSOR_DESCR_FEATURE_REPORT_ID  0x05
#define HID_SENSOR_STATE_FEATURE_REPORT_ID  0x06
#define HID_SENSOR_VALUE_INPUT_REPORT_ID    0x07

// HID Descriptor data macros
#define HID_REPORT_MODE_HEAD_TRACKER_DESCRIPTOR_DATA \
    HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_SENSOR), \
    HID_LOCAL_ITEM_USAGE_ID(HID_SENSOR_USAGE_ID_OTHER_CUSTOM), \
    HID_MAIN_ITEM_COLLECTION(HID_COLLECTION_APPLICATION), \
        HID_GLOBAL_ITEM_REPORT_ID(HID_SENSOR_DESCR_FEATURE_REPORT_ID), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_USAGE_ID_DESCRIPTION), \
            HID_GLOBAL_ITEM_LOGICAL_MIN(0), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(0xFF), \
            HID_GLOBAL_ITEM_REPORT_SIZE(8), \
            HID_GLOBAL_ITEM_REPORT_COUNT(23), \
            HID_MAIN_ITEM_FEATURE(HID_CNST|HID_VAR|HID_ABS), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_USAGE_ID_UNIQUE_ID), \
            HID_GLOBAL_ITEM_LOGICAL_MIN(0), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(0xFF), \
            HID_GLOBAL_ITEM_REPORT_SIZE(8), \
            HID_GLOBAL_ITEM_REPORT_COUNT(16), \
            HID_MAIN_ITEM_FEATURE(HID_CNST|HID_VAR|HID_ABS), \
        HID_GLOBAL_ITEM_REPORT_ID(HID_SENSOR_STATE_FEATURE_REPORT_ID), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_USAGE_ID_REPORTING_STATE), \
            HID_GLOBAL_ITEM_LOGICAL_MIN(0), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(1), \
            HID_GLOBAL_ITEM_REPORT_SIZE(1), \
            HID_GLOBAL_ITEM_REPORT_COUNT(1), \
            HID_MAIN_ITEM_COLLECTION(HID_COLLECTION_LOGICAL), \
                HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_REPORTING_STATE_NO_EVENTS), \
                HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_REPORTING_STATE_ALL_EVENTS), \
                HID_MAIN_ITEM_FEATURE(HID_DATA|HID_ARR|HID_ABS), \
            HID_MAIN_ITEM_END_COLLECTION(), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_USAGE_ID_POWER_STATE), \
            HID_GLOBAL_ITEM_LOGICAL_MIN(0), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(1), \
            HID_GLOBAL_ITEM_REPORT_SIZE(1), \
            HID_GLOBAL_ITEM_REPORT_COUNT(1), \
            HID_MAIN_ITEM_COLLECTION(HID_COLLECTION_LOGICAL), \
                HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_POWER_STATE_POWER_OFF), \
                HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_POWER_STATE_FULL_POWER), \
                HID_MAIN_ITEM_FEATURE(HID_DATA|HID_ARR|HID_ABS), \
            HID_MAIN_ITEM_END_COLLECTION(), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_USAGE_ID_REPORT_INTERVAL), \
            HID_GLOBAL_ITEM_LOGICAL_MIN(0x00), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(0x3F), \
            HID_GLOBAL_ITEM_PHYSICAL_MIN(10), \
            HID_GLOBAL_ITEM_PHYSICAL_MAX(100), \
            HID_GLOBAL_ITEM_REPORT_SIZE(6), \
            HID_GLOBAL_ITEM_REPORT_COUNT(1), \
            HID_GLOBAL_ITEM_UNIT_2B(HID_SENSOR_USAGE_ID_UNITS_SECOND), \
            HID_GLOBAL_ITEM_UNIT_EXPONENT(0xD), \
            HID_MAIN_ITEM_FEATURE(HID_DATA|HID_VAR|HID_ABS), \
        HID_GLOBAL_ITEM_REPORT_ID(HID_SENSOR_VALUE_INPUT_REPORT_ID), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_USAGE_ID_CUSTOM_DATA_1), \
            HID_GLOBAL_ITEM_LOGICAL_MIN_2B(0x01, 0x80), \
            HID_GLOBAL_ITEM_LOGICAL_MAX_2B(0xFF, 0x7F), \
            HID_GLOBAL_ITEM_PHYSICAL_MIN_4B(0x60, 0x4F, 0x46, 0xED), \
            HID_GLOBAL_ITEM_PHYSICAL_MAX_4B(0xA1, 0xB0, 0xB9, 0x12), \
            HID_GLOBAL_ITEM_UNIT_EXPONENT(0x08), \
            HID_GLOBAL_ITEM_REPORT_SIZE(16), \
            HID_GLOBAL_ITEM_REPORT_COUNT(3), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_ABS), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_USAGE_ID_CUSTOM_DATA_2), \
            HID_GLOBAL_ITEM_LOGICAL_MIN_2B(0x01, 0x80), \
            HID_GLOBAL_ITEM_LOGICAL_MAX_2B(0xFF, 0x7F), \
            HID_GLOBAL_ITEM_PHYSICAL_MIN(0xE0), \
            HID_GLOBAL_ITEM_PHYSICAL_MAX(0x20), \
            HID_GLOBAL_ITEM_UNIT_EXPONENT(0x00), \
            HID_GLOBAL_ITEM_REPORT_SIZE(16), \
            HID_GLOBAL_ITEM_REPORT_COUNT(3), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_ABS), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_SENSOR_USAGE_ID_CUSTOM_DATA_3), \
            HID_GLOBAL_ITEM_LOGICAL_MIN(0x00), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(0xFF), \
            HID_GLOBAL_ITEM_PHYSICAL_MIN(0x00), \
            HID_GLOBAL_ITEM_PHYSICAL_MAX(0x00), \
            HID_GLOBAL_ITEM_UNIT_EXPONENT(0x00), \
            HID_GLOBAL_ITEM_REPORT_SIZE(8), \
            HID_GLOBAL_ITEM_REPORT_COUNT(1), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_ABS), \
    HID_MAIN_ITEM_END_COLLECTION()

#define HID_REPORT_MODE_MEDIAKEY_DESCRIPTOR_DATA \
    HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_CONSUMER), \
    HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_CONSUMER_CONTROL), \
    HID_MAIN_ITEM_COLLECTION(HID_COLLECTION_APPLICATION), \
        HID_GLOBAL_ITEM_REPORT_ID(HID_MEDIAKEY_INPUT_REPORT_ID), \
        HID_GLOBAL_ITEM_REPORT_SIZE(1), \
        HID_GLOBAL_ITEM_REPORT_COUNT(1), \
        HID_GLOBAL_ITEM_LOGICAL_MIN(0), \
        HID_GLOBAL_ITEM_LOGICAL_MAX(1), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_POWER), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_PLAY), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_PAUSE), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_STOP), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_EJECT), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_PLAY_PAUSE), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_VOLUME_INC), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_VOLUME_DEC), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
    HID_MAIN_ITEM_END_COLLECTION()

#define HID_DESCRIPTOR_MOUSE_BOOT_MODE_DATA \
    HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_CONSUMER), \
    HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_CONSUMER_CONTROL), \
    HID_MAIN_ITEM_COLLECTION(HID_COLLECTION_APPLICATION), \
        HID_GLOBAL_ITEM_REPORT_ID(HID_KEYBOARD_INPUT_REPORT_ID), \
        HID_GLOBAL_ITEM_LOGICAL_MIN(0), \
        HID_GLOBAL_ITEM_LOGICAL_MAX(1), \
        HID_GLOBAL_ITEM_REPORT_SIZE(1), \
        HID_GLOBAL_ITEM_REPORT_COUNT(1), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_PLAY_PAUSE), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_USAGE_ID_CONSUMER_CONTROL_CONF), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_NEXT_TRACK), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_PREV_TRACK), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_VOLUME_DEC), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_VOLUME_INC), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_USAGE_ID_FORWARD), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_LOCAL_ITEM_USAGE_ID_2B(HID_USAGE_ID_BACK), \
            HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
    HID_MAIN_ITEM_END_COLLECTION(), \
    HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_GENERIC_DESKTOP), \
    HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_KEYBOARD), \
    HID_MAIN_ITEM_COLLECTION(HID_COLLECTION_APPLICATION), \
        HID_GLOBAL_ITEM_REPORT_ID(HID_MOUSECLK_INPUT_REPORT_ID), \
        HID_GLOBAL_ITEM_REPORT_SIZE(1), \
        HID_GLOBAL_ITEM_REPORT_COUNT(8), \
        HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_ID_KEYPAD), \
        HID_LOCAL_ITEM_USAGE_MIN(0xe0), \
        HID_LOCAL_ITEM_USAGE_MAX(0xe7), \
        HID_GLOBAL_ITEM_LOGICAL_MIN(0), \
        HID_GLOBAL_ITEM_LOGICAL_MAX(1), \
        HID_MAIN_ITEM_INPUT(HID_VAR), \
        HID_GLOBAL_ITEM_REPORT_COUNT(1), \
        HID_GLOBAL_ITEM_REPORT_SIZE(8), \
        HID_MAIN_ITEM_INPUT(HID_CNST|HID_VAR), \
        HID_GLOBAL_ITEM_REPORT_COUNT(5), \
        HID_GLOBAL_ITEM_REPORT_SIZE(1), \
        HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_LEDS), \
        HID_LOCAL_ITEM_USAGE_MIN(0x01), \
        HID_LOCAL_ITEM_USAGE_MAX(0x05), \
        HID_MAIN_ITEM_OUTPUT(HID_VAR), \
        HID_GLOBAL_ITEM_REPORT_COUNT(1), \
        HID_GLOBAL_ITEM_REPORT_SIZE(3), \
        HID_MAIN_ITEM_OUTPUT(HID_CNST|HID_VAR), \
        HID_GLOBAL_ITEM_REPORT_COUNT(6), \
        HID_GLOBAL_ITEM_REPORT_SIZE(8), \
        HID_GLOBAL_ITEM_LOGICAL_MIN(0), \
        0x26, 0xff, 0x00, \
        HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_KEY_CODES), \
        HID_LOCAL_ITEM_USAGE_MIN(0x00), \
        HID_LOCAL_ITEM_USAGE_MAX(0xff), \
        HID_MAIN_ITEM_INPUT(HID_DATA), \
    HID_MAIN_ITEM_END_COLLECTION(), \
    HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_GENERIC_DESKTOP), \
    HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_MOUSE), \
    HID_MAIN_ITEM_COLLECTION(HID_COLLECTION_APPLICATION), \
        HID_GLOBAL_ITEM_REPORT_ID(HID_MEDIAKEY_INPUT_REPORT_ID), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_POINTER), \
        HID_MAIN_ITEM_COLLECTION(HID_COLLECTION_PHYSICAL), \
            HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_BUTTONS), \
            HID_LOCAL_ITEM_USAGE_MIN(0x01), \
            HID_LOCAL_ITEM_USAGE_MAX(0x08), \
            HID_GLOBAL_ITEM_LOGICAL_MIN(0), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(1), \
            HID_GLOBAL_ITEM_REPORT_COUNT(8), \
            HID_GLOBAL_ITEM_REPORT_SIZE(1), \
                HID_MAIN_ITEM_INPUT(HID_VAR), \
            HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_GENERIC_DESKTOP), \
            HID_LOCAL_ITEM_USAGE_ID(0x30), \
            HID_LOCAL_ITEM_USAGE_ID(0x31), \
            HID_LOCAL_ITEM_USAGE_ID(0x38), \
            HID_GLOBAL_ITEM_LOGICAL_MIN(0x81), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(0x7f), \
            HID_GLOBAL_ITEM_REPORT_SIZE(8), \
            HID_GLOBAL_ITEM_REPORT_COUNT(3), \
                HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
            HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_CONSUMER), \
            HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_VOLUME_INC), \
            HID_GLOBAL_ITEM_REPORT_SIZE(8), \
            HID_GLOBAL_ITEM_REPORT_COUNT(1), \
            HID_GLOBAL_ITEM_LOGICAL_MIN(0x81), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(0x7f), \
                HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_MAIN_ITEM_END_COLLECTION(), \
    HID_MAIN_ITEM_END_COLLECTION()

#define HID_REPORT_MODE_MOUSE_DESCRIPTOR_DATA \
    HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_GENERIC_DESKTOP), \
    HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_MOUSE), \
    HID_MAIN_ITEM_COLLECTION(HID_COLLECTION_APPLICATION), \
        HID_GLOBAL_ITEM_REPORT_ID(HID_MOUSECLK_INPUT_REPORT_ID), \
        HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_POINTER), \
        HID_MAIN_ITEM_COLLECTION(HID_COLLECTION_PHYSICAL), \
            HID_GLOBAL_ITEM_REPORT_SIZE(1), \
            HID_GLOBAL_ITEM_REPORT_COUNT(3), \
            HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_BUTTONS), \
            HID_LOCAL_ITEM_USAGE_MIN(HID_USAGE_ID_BUTTON_1), \
            HID_LOCAL_ITEM_USAGE_MAX(HID_USAGE_ID_BUTTON_3), \
            HID_GLOBAL_ITEM_LOGICAL_MIN(0), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(1), \
                HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_ABS), \
            HID_GLOBAL_ITEM_REPORT_SIZE(5), \
            HID_GLOBAL_ITEM_REPORT_COUNT(1), \
                HID_MAIN_ITEM_INPUT(HID_CNST), \
            HID_GLOBAL_ITEM_REPORT_SIZE(8), \
            HID_GLOBAL_ITEM_REPORT_COUNT(2), \
            HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_GENERIC_DESKTOP), \
            HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_X), \
            HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_Y), \
            HID_GLOBAL_ITEM_LOGICAL_MIN((uint8_t)(int8_t)(-127)), \
            HID_GLOBAL_ITEM_LOGICAL_MAX(127), \
                HID_MAIN_ITEM_INPUT(HID_DATA|HID_VAR|HID_REL), \
        HID_MAIN_ITEM_END_COLLECTION(), \
        HID_GLOBAL_ITEM_REPORT_ID(HID_MOUSECTL_INPUT_REPORT_ID), \
            HID_GLOBAL_ITEM_USAGE_PAGE(HID_USAGE_PAGE_CONSUMER), \
            HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_VOLUME_INC), \
            HID_LOCAL_ITEM_USAGE_ID(HID_USAGE_ID_VOLUME_DEC), \
            HID_LOCAL_ITEM_USAGE_ID_2B(HID_USAGE_ID_BACK), \
            HID_LOCAL_ITEM_USAGE_ID_2B(HID_USAGE_ID_HOME), \
            HID_GLOBAL_ITEM_REPORT_COUNT(4), \
            HID_GLOBAL_ITEM_REPORT_SIZE(1), \
            HID_MAIN_ITEM_INPUT(HID_VAR), \
            HID_GLOBAL_ITEM_REPORT_COUNT(1), \
            HID_GLOBAL_ITEM_REPORT_SIZE(4), \
            HID_MAIN_ITEM_INPUT(HID_CNST), \
        HID_MAIN_ITEM_END_COLLECTION()

#define CFG_COD_MINOR_PERIPH_POINTING_DEVICE    0x80
#define CFG_COD_MINOR_PERIPH_KEYBOARD           0x40

#define DE_TYPE_DESEQ    6
#define DE_TYPE_TEXTSTR  4
#define DE_SIZE_5        5

#define SDP_U8_VALUE(v)  ((v)&0xFF)
#define SDP_DE_UINT_H1_D1   (0x08)

/* ========================================================================
 * HID Demo implementation
 * ======================================================================== */

#define MAX_DESCRIPTOR_ATTRIBUTE_LEN    300
static uint8_t g_hid_descriptor_list[MAX_DESCRIPTOR_ATTRIBUTE_LEN] = {0};

#if defined(BT_HID_HEAD_TRACKER_PROTOCOL)
static uint8_t report_mode_ht_descriptor[] = {HID_REPORT_MODE_HEAD_TRACKER_DESCRIPTOR_DATA};
static uint8_t report_mode_ht_subclass = 0x00;
#elif defined(BT_HID_REPORT_MODE_MOUSE)
static uint8_t report_mode_mouse_descriptor[] = {HID_REPORT_MODE_MOUSE_DESCRIPTOR_DATA};
static uint8_t report_mode_mouse_subclass = CFG_COD_MINOR_PERIPH_POINTING_DEVICE;
#elif defined(BT_HID_REPORT_MODE_MEDIAKEY)
static uint8_t report_mode_mediakey_descriptor[] = {HID_REPORT_MODE_MEDIAKEY_DESCRIPTOR_DATA};
static uint8_t report_mode_mediakey_subclass = CFG_COD_MINOR_PERIPH_KEYBOARD;
#else
static uint8_t boot_mode_mouse_descriptor[] = {HID_DESCRIPTOR_MOUSE_BOOT_MODE_DATA};
static uint8_t boot_mode_mouse_subclass = CFG_COD_MINOR_PERIPH_KEYBOARD;
#endif

static bt_hidd_init_params_t hid_descriptor;

typedef struct {
    bool connected;
} app_hid_demo_ctx_t;

static app_hid_demo_ctx_t app_hid_demo_ctx;

static bt_hidd_init_params_t* app_hid_demo_init_descriptor(void)
{
    uint8_t descriptor_size = 0;
    uint8_t* descriptor = NULL;
    uint8_t device_subclass;
    bool descriptor_contain_report_id = false;

#if defined(BT_HID_HEAD_TRACKER_PROTOCOL)
    descriptor = report_mode_ht_descriptor;
    descriptor_size = sizeof(report_mode_ht_descriptor);
    device_subclass = report_mode_ht_subclass;
    descriptor_contain_report_id = true;
#elif defined(BT_HID_REPORT_MODE_MOUSE)
    descriptor = report_mode_mouse_descriptor;
    descriptor_size = sizeof(report_mode_mouse_descriptor);
    device_subclass = report_mode_mouse_subclass;
    descriptor_contain_report_id = true;
#elif defined(BT_HID_REPORT_MODE_MEDIAKEY)
    descriptor = report_mode_mediakey_descriptor;
    descriptor_size = sizeof(report_mode_mediakey_descriptor);
    device_subclass = report_mode_mediakey_subclass;
    descriptor_contain_report_id = true;
#else
    descriptor = boot_mode_mouse_descriptor;
    descriptor_size = sizeof(boot_mode_mouse_descriptor);
    device_subclass = boot_mode_mouse_subclass;
    descriptor_contain_report_id = true;
#endif

    if (descriptor_size > 0xFF)
    {
        TRACE(0, "%s descriptor_size %d too long", __func__, descriptor_size);
        return NULL;
    }

    // The HIDDescriptorList is a data element sequence that consists of one or more HIDDescriptors
    g_hid_descriptor_list[0] = (DE_TYPE_DESEQ << 3 | DE_SIZE_5);
    g_hid_descriptor_list[1] = SDP_U8_VALUE((descriptor_size + 6));
    // A HIDDescriptor is a data element sequence containing, minimally, a pair of elements
    g_hid_descriptor_list[2] = (DE_TYPE_DESEQ << 3 | DE_SIZE_5);
    g_hid_descriptor_list[3] = SDP_U8_VALUE((descriptor_size + 4));
    g_hid_descriptor_list[4] = SDP_DE_UINT_H1_D1;    // ClassDescriptorType
    g_hid_descriptor_list[5] = HID_DESCRIPTOR_TYPE;
    g_hid_descriptor_list[6] = (DE_TYPE_TEXTSTR << 3 | DE_SIZE_5);   // ClassDescriptorData
    g_hid_descriptor_list[7] = SDP_U8_VALUE(descriptor_size);

    memcpy(&(g_hid_descriptor_list[8]), descriptor, descriptor_size);

    hid_descriptor.has_report_id = descriptor_contain_report_id;
    hid_descriptor.device_subclass = device_subclass;
    hid_descriptor.descriptor_list_len = (descriptor_size + 8);
    hid_descriptor.descriptor_list = g_hid_descriptor_list;

    return &hid_descriptor;
}

static void app_hid_device_demo_conn_state_cb(const bt_bdaddr_t *address, bt_hid_conn_state_t state, uint8_t error_code)
{
    TRACE(0, "%s state=%d error_code=%d %02x:%02x:***:%02x", __func__, state, error_code,
        address->address[0], address->address[1], address->address[5]);

    switch (state)
    {
        case BT_HID_CONN_STATE_CONNECTED:
            app_hid_demo_ctx.connected = true;
            break;
        case BT_HID_CONN_STATE_DISCONNECTED:
            app_hid_demo_ctx.connected = false;
            break;
        default:
            break;
    }
}

static void app_hid_device_demo_sensor_state_cb(const bt_bdaddr_t *address, uint8_t sensor_state, uint8_t error_code)
{
    TRACE(0, "%s sensor_state=0x%02x error_code=%d", __func__, sensor_state, error_code);
}

static void app_hid_device_demo_recv_control_data_cb(const bt_bdaddr_t *address, const uint8_t *data, uint8_t len, uint8_t error_code)
{
    TRACE(0, "%s len=%d error_code=%d", __func__, len, error_code);
    DUMP8("%02x ", data, len);
}

static void app_hid_device_demo_recv_interrupt_data_cb(const bt_bdaddr_t *address, const uint8_t *data, uint8_t len, uint8_t error_code)
{
    TRACE(0, "%s len=%d error_code=%d", __func__, len, error_code);
    DUMP8("%02x ", data, len);
}

static void app_hid_device_demo_recv_sdp_record_cb(const bt_bdaddr_t *address, const bt_hid_sdp_record_t *record, uint8_t error_code)
{
    TRACE(0, "%s error_code=%d", __func__, error_code);
}

static void app_hid_device_demo_send_done_cb(const bt_bdaddr_t *address, uint8_t error_code)
{
    TRACE(0, "%s error_code=%d", __func__, error_code);
}

static bt_hid_callbacks_t hid_device_demo_cbs = {
    .conn_state_cb = app_hid_device_demo_conn_state_cb,
    .sensor_state_cb = app_hid_device_demo_sensor_state_cb,
    .recv_control_data_cb = app_hid_device_demo_recv_control_data_cb,
    .recv_interrupt_data_cb = app_hid_device_demo_recv_interrupt_data_cb,
    .recv_sdp_record_cb = app_hid_device_demo_recv_sdp_record_cb,
    .send_done_cb = app_hid_device_demo_send_done_cb,
};

void app_hid_device_demo_init(void)
{
    TRACE(0, "%s", __func__);

    // Init HID descriptor and SDP record
    bt_hidd_init_params_t *descriptor = app_hid_demo_init_descriptor();
    if (descriptor == NULL)
    {
        TRACE(0, "%s init descriptor failed", __func__);
        return;
    }

    bta_hid_device_init(descriptor);

    // Register HID device callbacks
    bta_hid_device_register_callbacks(&hid_device_demo_cbs);
}

void app_hid_device_demo_connect(const bt_bdaddr_t *addr)
{
    TRACE(0, "%s", __func__);
    bta_hid_device_connect(addr);
}

void app_hid_device_demo_disconnect(const bt_bdaddr_t *addr)
{
    TRACE(0, "%s", __func__);
    bta_hid_device_disconnect(addr);
}

void app_hid_device_demo_send_keyboard_report(const bt_bdaddr_t *addr, uint8_t modifier_key, uint8_t key_code)
{
    TRACE(0, "%s mod=0x%02x key=0x%02x", __func__, modifier_key, key_code);
    bt_hid_report_data_t report;
    memset(&report, 0, sizeof(report));
    report.type = BT_HID_REPORT_TYPE_KEYBOARD;
    report.data.keyboard.modifier_key = modifier_key;
    report.data.keyboard.key_code = key_code;
    bta_hid_device_send_report(addr, &report);
}

void app_hid_device_demo_send_mouse_control_report(const bt_bdaddr_t *addr, int8_t x_pos, int8_t y_pos, uint8_t clk_buttons)
{
    TRACE(0, "%s x=%d y=%d btn=0x%02x", __func__, x_pos, y_pos, clk_buttons);
    bt_hid_report_data_t report;
    memset(&report, 0, sizeof(report));
    report.type = BT_HID_REPORT_TYPE_MOUSE;
    report.data.mouse.x_pos = x_pos;
    report.data.mouse.y_pos = y_pos;
    report.data.mouse.clk_buttons = clk_buttons;
    bta_hid_device_send_report(addr, &report);
}

void app_hid_device_demo_send_consumer_ctrl_request(const bt_bdaddr_t *addr)
{
    TRACE(0, "%s", __func__);
    bt_hid_report_data_t report;
    memset(&report, 0, sizeof(report));
    report.type = BT_HID_REPORT_TYPE_CONSUMER_CTRL;
    bta_hid_device_send_report(addr, &report);
}

#endif /* BT_HID_DEVICE */
