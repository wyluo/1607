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
#ifndef __NEAR_SSAP_H__
#define __NEAR_SSAP_H__
#include "near_dtcp.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum { // application identification (12-bit)
    NEAR_AID_ACTIVE_NOISE_REDUCTION         = 0,
    NEAR_AID_INCAR_CALL_VOICE               = 1,
    NEAR_AID_CARKIT_AUDIO_PLAY              = 2,
    NEAR_AID_CARKIT_HANDSFREE               = 3,
    NEAR_AID_STREAM_MEDIA_REARVIEW_MIRROR   = 4,
    NEAR_AID_360_LOOK_AROUND                = 5,
    NEAR_AID_VEHICLE_SCREEN_PROJECTION      = 6,
    NEAR_AID_INTELLIGENT_KEY                = 7,
    NEAR_AID_TIRE_PRESSURE_MONITORING       = 8,
    NEAR_AID_CONFIG_INFO_REFRESH            = 9,
    NEAR_AID_MOBILE_TERMINAL_DATA_TRNSPORT  = 10,
    // 11~2047 basic application layer reserved
    NEAR_AID_COMMON_MANAGEMENT              = 2048,
    NEAR_AID_SERVICE_MANAGEMENT             = 2049,
    NEAR_AID_RELAY_SERVICE_MANAGEMENT       = 2050,
    NEAR_AID_MULTI_DOMAIN_MANAGEMENT        = 2051,
    NEAR_AID_5G_INTERWORKING                = 2052,
    // 2053~2300 basic service layer reserved
    NEAR_AID_IPV4                           = 2301,
    NEAR_AID_IPV6                           = 2302,
    // 2303~3998 reserved
    NEAR_AID_INVALID                        = 3999,
    // 4000~4095 test
} near_aid_enum_t;

typedef enum {
    NEAR_DT_DISCOVERABLE_LEVEL       = 0x01, // 1-byte
    NEAR_DT_RADIO_LAYER_CAPS         = 0x02, // 1-byte
    NEAR_DT_16BIT_SERVICE_DATA       = 0x03, // [2, 255]
    NEAR_DT_128BIT_SERVICE_DATA      = 0x04, // [16, 255]
    NEAR_DT_CMPL_16BIT_UUID_LIST     = 0x05, // 2-byte * N
    NEAR_DT_CMPL_128BIT_UUID_LIST    = 0x06, // 16-byte * N
    NEAR_DT_PART_16BIT_UUID_LIST     = 0x07, // 2-byte * N
    NEAR_DT_PART_128BIT_UUID_LIST    = 0x08, // 16-byte * N
    NEAR_DT_SERVICE_STRUCT_HASH      = 0x09, // 16-byte
    NEAR_DT_SHORT_LOCAL_NAME         = 0x0A, // n-byte, max 128-byte utf-8 string
    NEAR_DT_COMPLETE_LOCAL_NAME      = 0x0B, // n-byte, max 128-byte utf-8 string
    NEAR_DT_BROADCAST_TX_POWER       = 0x0C, // 1-byte, per dBm, -127dBm ~ 127dBm
    NEAR_DT_SLB_DOMAIN_NAME          = 0x0D, // 1~128-byte decimal string, defined in YD/T 4007
    NEAR_DT_SLB_MAC_ADDRESS          = 0x0E, // 6-byte
    NEAR_DT_EXTEND_DATA_TYPE         = 0xFE, // min 2-byte for extend data type
    NEAR_DT_VENDOR_DATA              = 0xFF, // min 2-byte for vendor id (uuid)
} near_dt_enum_t; // little-endian byte order

typedef enum {
    DDS_NON_DISCOVERABLE                = 0x00, // shall not displayed on the ui
    DDS_GENERAL_DISCOVERABLE            = 0x01, // no special requirements
    DDS_PRIORITY_DISCOVERABLE           = 0x02, // shall process and display with high priority
    DDS_DISCOVERABLE_FOR_PAIRED_DEVICE  = 0x03, // basic service layer discard if not paired
    DDS_DISCOVERABLE_FOR_TARGET_DEVICE  = 0x04, // radio access layer discard if target not match local address
} dds_discoverable_level_t;

typedef enum {
    NEAR_RADIO_SUPPORT_SLB = 0x01,
    NEAR_RADIO_SUPPORT_SLE = 0x02,
} near_radio_layer_caps_t;

typedef enum {
    NEAR_RADIO_MODE_NONE = 0x00, // default select SLE, if SLE not support then select SLB
    NEAR_RADIO_MODE_SLB  = 0x01,
    NEAR_RADIO_MODE_SLE  = 0x02,
    NEAR_RADIO_MODE_BOTH = 0x03,
} near_radio_mode_t;

typedef struct {
    uint8_t data_type;
    uint8_t data_len;
} __attribute__ ((packed)) near_dt_head_t;

typedef struct {
    uint32_t interval_us;
    uint32_t duration_us;
    uint32_t broadcast_chn_map;
    uint8_t broadcast_type;
    uint8_t local_addr_type; // public or random
    uint8_t peer_addr_type;
    bt_bdaddr_t peer_addr;
    bt_bdaddr_t local_addr;
} dds_broadcast_param_t;

typedef struct {
    near_radio_mode_t radio_mode;
    dds_discoverable_level_t level;
    dds_broadcast_param_t sle_broadcast;
    near_dt_buf_t device_pubinfo;
    const uint8_t *slb_domain_name;
} dds_device_info_config_t;

typedef struct {
    uint8_t error_code;
} dds_publish_config_result_t;

typedef struct {
    uint8_t enable;
    uint8_t error_code;
} dds_publish_enable_result_t;

typedef struct {
    uint8_t error_code;
} dds_discover_config_result_t;

typedef struct {
    uint8_t enable;
    uint8_t error_code;
} dds_discover_enable_result_t;

typedef struct {
    uint8_t error_code;
} dds_discover_result_report_t;

typedef union {
    void *param_ptr;
    dds_publish_config_result_t *publish_config_result;
    dds_publish_enable_result_t *publish_enable_result;
    dds_discover_config_result_t *discover_config_result;
    dds_discover_enable_result_t *discover_enable_result;
    dds_discover_result_report_t *discover_result_report;
} dds_publish_callback_param_t;

typedef enum {
    DDS_EVENT_PUBLISH_CONFIG_RESULT,
    DDS_EVENT_PUBLISH_ENABLE_RESULT,
    DDS_EVENT_DISCOVER_CONFIG_RESULT,
    DDS_EVENT_DISCOVER_ENABLE_RESULT,
    DDS_EVENT_DISCOVER_RESULT_REPORT,
} dds_event_t;

typedef enum {
    DDS_REPORT_WHEN_SCANNED,
    DDS_REPORT_SCAN_PERIOD,
} dds_scan_event_type_t;

typedef struct {
    uint32_t sle_scan_window_us;
    uint32_t sle_scan_interval_us;
    uint32_t sle_scan_channles;
    bool sle_active_scan;
} dds_sle_scan_param_t;

typedef struct {
    uint32_t slb_scan_window_us;
    uint32_t slb_scan_duration_us;
    uint32_t slb_scan_period_us;
    dds_scan_event_type_t slb_scan_event_type;
    uint32_t slb_scan_freq_list;
} dds_slb_scan_param_t;

typedef struct {
    dds_sle_scan_param_t sle_scan;
    dds_slb_scan_param_t slb_scan;
} dds_scan_param_t;

typedef struct {
    near_radio_mode_t radio_mode;
    dds_scan_param_t scan_param;
    const uint8_t *filter_strategy;
} dds_discover_config_t;

#define NEAR_INVALID_SSAP_HANDLE                0x0000
#define NEAR_SERVICE_CHANGE_EVENT_HANDLE        0x000E
#define NEAR_SERVICE_STRUCT_HASH_HANDLE         0x000F
#define NEAR_SERVICE_5GCS_START_HANDLE          0x0010
#define NEAR_SERVICE_MDCM_START_HANDLE          0x0020
#define NEAR_STANDARD_SERVICE_START_HANDLE      0x0100
#define NEAR_CUSTOM_16BIT_SERVICE_START_HANDLE  0x8000
#define NEAR_CUSTOM_128BIT_SERVICE_START_HANDLE 0xa000
#define NEAR_MAX_HANDLES_PER_SERVICE            0x0100 // 256

#define NEAR_SERVICE_UUID_START     0x0000
#define NEAR_SERVICE_UUID_LAST      0x0FFF
#define NEAR_PROPERTY_UUID_START    0x1000
#define NEAR_PROPERTY_UUID_LAST     0x6FFF
#define NEAR_METHOD_UUID_START      0x7000
#define NEAR_METHOD_UUID_LAST       0x7FFF
#define NEAR_EVENT_UUID_START   `   0x8000
#define NEAR_EVENT_UUID_LAST        0x8FFF
#define NEAR_UNIT_UUID_START        0x9000 // property format unit uuid
#define NEAR_UNIT_UUID_LAST         0x91FF
#define NEAR_DESCRIPTION_UUID_START 0x9200 // property format description uuid
#define NEAR_DESCRIPTION_UUID_LAST  0x97FF
#define NEAR_RESERVED_UUID_START    0x9800
#define NEAR_RESERVED_UUID_LAST     0xEFFF
#define NEAR_VENDOR_ID_UUID_START   0xF000
#define NEAR_VENDOR_ID_UUID_LAST    0xFFFF

#define NEAR_SERVICE_UUID_5GCS      0x0000 // 5G connection service
#define NEAR_SERVICE_UUID_MDCM      0x0001 // multi-domain coordination and management
#define NEAR_SERVICE_UUID_ASCS      0x0605 // audio stream control service
#define NEAR_SERVICE_UUID_PACS      0x0606 // published audio capability service
#define NEAR_SERVICE_UUID_BASS      0x0607 // broadcast audio stream management service
#define NEAR_SERVICE_UUID_ASMS      0x0608 // audio stream mixer service
#define NEAR_SERVICE_UUID_DIPS      0x0609 // device information management service
#define NEAR_SERVICE_UUID_BATT      0x060A // battery information management service
#define NEAR_SERVICE_UUID_HIDS      0x060B // human interface service
#define NEAR_SERVICE_UUID_CSET      0xabcd

#define NEAR_PROPERTY_UUID_SERVICE_STRUCT_HASH                  0x1000
#define NEAR_PROPERTY_UUID_PLMN                                 0x1001
#define NEAR_PROPERTY_UUID_CELLUAR_NETWORK_CONNECTIVITY         0x1002
#define NEAR_PROPERTY_UUID_BACKHAUL_TYPE                        0x1003
#define NEAR_PROPERTY_UUID_GRANT_NODE_NEGOTIATE_RESULT          0x1004
#define NEAR_PROPERTY_UUID_AUDIO_SOURCE_ENDPOINT                0x1015
#define NEAR_PROPERTY_UUID_AUDIO_SINK_ENDPOINT                  0x1016
#define NEAR_PROPERTY_UUID_AUDIO_CONTROL_POINT                  0x1017 // method
#define NEAR_PROPERTY_UUID_AUDIO_STREAM_STATE_CHANGE            0x1018 // event
#define NEAR_PROPERTY_UUID_AUDIO_SOURCE_PROPERTY_SET            0x1019
#define NEAR_PROPERTY_UUID_AUDIO_SOURCE_CAPABILITY              0x101A
#define NEAR_PROPERTY_UUID_AUDIO_SOURCE_LOCATION                0x101B
#define NEAR_PROPERTY_UUID_AUDIO_SOURCE_ARRAY                   0x101C
#define NEAR_PROPERTY_UUID_AUDIO_SOURCE_POSTURE                 0x101D
#define NEAR_PROPERTY_UUID_AUDIO_SOURCE_WAVE_DIRECTION          0x101E
#define NEAR_PROPERTY_UUID_AUDIO_SINK_PROPERTY_SET              0x101F
#define NEAR_PROPERTY_UUID_AUDIO_SINK_CAPABILITY                0x1020
#define NEAR_PROPERTY_UUID_AUDIO_SINK_LOCATION                  0x1021
#define NEAR_PROPERTY_UUID_AUDIO_SINK_ARRAY                     0x1022
#define NEAR_PROPERTY_UUID_AUDIO_SINK_POSTURE                   0x1023
#define NEAR_PROPERTY_UUID_AUDIO_SINK_WAVE_DIRECTION            0x1024
#define NEAR_PROPERTY_UUID_BROADCAST_AUDIO_SCAN_STATE           0x1025
#define NEAR_PROPERTY_UUID_BROADCAST_AUDIO_RECEIVE_STATE        0x1026
#define NEAR_PROPERTY_UUID_BROADCAST_AUDIO_CONTROL_POINT        0x1027 // method
#define NEAR_PROPERTY_UUID_BROADCAST_AUDIO_STREAM_STATE_CHANGE  0x1028 // event
#define NEAR_PROPERTY_UUID_AUDIO_MIXER_STRATEGY                 0x1029
#define NEAR_PROPERTY_UUID_AUDIO_MIXER_PERIOD                   0x102A
#define NEAR_PROPERTY_UUID_AUDIO_MIXER_AGENT                    0x102B
#define NEAR_PROPERTY_UUID_AUDIO_MIXER_STRATEGY_CONTROL_POINT   0x102C // method
#define NEAR_PROPERTY_UUID_AUDIO_MIXER_OVERFLOW_REMIND          0x102D // event
#define NEAR_PROPERTY_UUID_DEVICE_VENDOR_ID                     0x102E
#define NEAR_PROPERTY_UUID_DEVICE_PRODUCT_ID                    0x102F
#define NEAR_PROPERTY_UUID_DEVICE_SERIAL_NUMBER                 0x1030
#define NEAR_PROPERTY_UUID_DEVICE_HARDWARE_VERSION              0x1031
#define NEAR_PROPERTY_UUID_DEVICE_FIRMWARE_VERSION              0x1032
#define NEAR_PROPERTY_UUID_DEVICE_SOFTWARE_VERSION              0x1033
#define NEAR_PROPERTY_UUID_BATTERY_REMAINING_PERCENTAGE         0x1034
#define NEAR_PROPERTY_UUID_BATTERY_REMAINING_CAPACITY           0x1035
#define NEAR_PROPERTY_UUID_BATTERY_TOTAL_CAPACITY               0x1036
#define NEAR_PROPERTY_UUID_BATTERY_RATED_TOTAL_CAPACITY         0x1037
#define NEAR_PROPERTY_UUID_BATTERY_REMAINING_WORKING_TIME       0x1038
#define NEAR_PROPERTY_UUID_HID_DESCRIPTOR_FORMAT                0x1039
#define NEAR_PROPERTY_UUID_HID_WORKING_STATE                    0x103A
#define NEAR_PROPERTY_UUID_HID_REPORT_INFO                      0x103B
#define NEAR_PROPERTY_UUID_HID_INPUT_REPORT                     0x103C
#define NEAR_PROPERTY_UUID_HID_OUTPUT_REPORT                    0x103D
#define NEAR_PROPERTY_UUID_HID_FEATURE_REPORT                   0x103E
#define NEAR_PROPERTY_UUID_DEVICE_LOCAL_NAME                    0x103F
#define NEAR_PROPERTY_UUID_DEVICE_APPEARANCE                    0x1040
#define NEAR_PROPERTY_UUID_COOPERATIVE_SET_KEY_MATERIAL         0xabcd
#define NEAR_PROPERTY_UUID_COOPERATIVE_SET_MEMBER_COUNT         0xabcd
#define NEAR_PROPERTY_UUID_COOPERATIVE_SET_ROLE                 0xabcd
#define NEAR_PROPERTY_UUID_COOPERATIVE_SET_DISCOVER_MODE        0xabcd
#define NEAR_PROPERTY_UUID_COOPERATIVE_SET_SERVICE_LIST         0xabcd

#define NEAR_METHOD_UUID_MULTI_DOMAIN_CAPS_EXCHANGE             0x7000
#define NEAR_METHOD_UUID_MULTI_DOMAIN_GRANT_NODE_NEGOTIATE      0x7001
#define NEAR_EVENT_UUID_SERVICE_CHANGE                          0x8000
#define NEAR_UNIT_UUID_NONE                                     0x9000
#define NEAR_UNIT_UUID_LENGTH_M                                 0x9001
#define NEAR_UNIT_UUID_MASS_KG                                  0x9002
#define NEAR_UNIT_UUID_TIME_S                                   0x9003
#define NEAR_UNIT_UUID_CURRENCY_A                               0x9004
#define NEAR_DESCRIPTION_UUID_UNKNOWN                           0x9200
#define NEAR_DESCRIPTION_UUID_INSIDE                            0x9201
#define NEAR_DESCRIPTION_UUID_OUTSIDE                           0x9202
#define NEAR_DESCRIPTION_UUID_LEFT                              0x9203
#define NEAR_DESCRIPTION_UUID_RIGHT                             0x9204

#define NEAR_DEVICE_APPEARANCE_UNKNOWN                  0x000100
#define NEAR_DEVICE_APPEARANCE_GENERAL_PHONE            0x000200
#define NEAR_DEVICE_APPEARANCE_SMART_PHONE              0x000201
#define NEAR_DEVICE_APPEARANCE_GENERAL_COMPUTER         0x000300
#define NEAR_DEVICE_APPEARANCE_NOTEBOOK_COMPUTER        0x000301
#define NEAR_DEVICE_APPEARANCE_TABLET_COMPUTER          0x000302
#define NEAR_DEVICE_APPEARANCE_INTEGRATED_PC            0x000303
#define NEAR_DEVICE_APPEARANCE_MINI_PC                  0x000304
#define NEAR_DEVICE_APPEARANCE_GENERAL_WATCH            0x000400
#define NEAR_DEVICE_APPEARANCE_SMART_WATCH              0x000401
#define NEAR_DEVICE_APPEARANCE_GENERAL_HID              0x000500
#define NEAR_DEVICE_APPEARANCE_KEYBOARD                 0x000501
#define NEAR_DEVICE_APPEARANCE_MOUSE                    0x000502
#define NEAR_DEVICE_APPEARANCE_JOYSTICK                 0x000503
#define NEAR_DEVICE_APPEARANCE_PENCIL                   0x000504
#define NEAR_DEVICE_APPEARANCE_TOUCHPAD                 0x000505
#define NEAR_DEVICE_APPEARANCE_AUDIO_PLAYBACK_DEVICE    0x000600
#define NEAR_DEVICE_APPEARANCE_SMART_SOUND_BOX          0x000601
#define NEAR_DEVICE_APPEARANCE_ECHO_WALL                0x000602
#define NEAR_DEVICE_APPEARANCE_AUDIO_CAPTURE_DEVICE     0x000700
#define NEAR_DEVICE_APPEARANCE_KARAOKE_MICROPHONE       0x000701
#define NEAR_DEVICE_APPEARANCE_LAVALIER_MICROPHONE      0x000702
#define NEAR_DEVICE_APPEARANCE_WEARABLE_AUDIO_DEVICE    0x000800
#define NEAR_DEVICE_APPEARANCE_EARBUDS                  0x000801
#define NEAR_DEVICE_APPEARANCE_HEADPHONE_AND_MIC        0x000802
#define NEAR_DEVICE_APPEARANCE_HEADSET                  0x000803
#define NEAR_DEVICE_APPEARANCE_NECKWEAR_EARPHONE        0x000804
#define NEAR_DEVICE_APPEARANCE_PERSONAL_CARE_DEVICE     0x000900
#define NEAR_DEVICE_APPEARANCE_SMART_TOOTCH_BRUSH       0x000901
#define NEAR_DEVICE_APPEARANCE_SMART_CUP                0x000902
#define NEAR_DEVICE_APPEARANCE_SMART_SHAVER             0x000903
#define NEAR_DEVICE_APPEARANCE_GENERAL_AIR_CONDITIONER  0x000A00
#define NEAR_DEVICE_APPEARANCE_AIR_CLEANER              0x000A01
#define NEAR_DEVICE_APPEARANCE_HUMIDFIER                0x000A02
#define NEAR_DEVICE_APPEARANCE_AIR_CIRCLE_FAN           0x000A03
#define NEAR_DEVICE_APPEARANCE_ELECTRIC_RIDE            0x000B00
#define NEAR_DEVICE_APPEARANCE_ELECTRIC_SCOOTER         0x000B01
#define NEAR_DEVICE_APPEARANCE_ELECTRIC_BIKE            0x000B02
#define NEAR_DEVICE_APPEARANCE_GENEARL_LANTERN  `       0x000C00
#define NEAR_DEVICE_APPEARANCE_SMART_DESK_LAMP          0x000C01
#define NEAR_DEVICE_APPEARANCE_REMOTE_CONTROL           0x000D00
#define NEAR_DEVICE_APPEARANCE_TV_REMOTE_CONTROL        0x000D01
#define NEAR_DEVICE_APPEARANCE_DISPLAY_DEVICE           0x000E00
#define NEAR_DEVICE_APPEARANCE_SMART_TV                 0x000E01
#define NEAR_DEVICE_APPEARANCE_IP_CAMERA                0x000E02
#define NEAR_DEVICE_APPEARANCE_PROJECTOR                0x000E03
#define NEAR_DEVICE_APPEARANCE_NETWORK_DEVICE           0x000F00
#define NEAR_DEVICE_APPEARANCE_IOT_GATEWAY              0x000F01
#define NEAR_DEVICE_APPEARANCE_ACCESS_CONTROL           0x001000
#define NEAR_DEVICE_APPEARANCE_SMART_GATE_LOCK          0x001001
#define NEAR_DEVICE_APPEARANCE_SMART_KEY                0x001002
#define NEAR_DEVICE_APPEARANCE_GENERAL_CARKIT           0x001100
#define NEAR_DEVICE_APPEARANCE_CARKIT_HOST              0x001101

typedef enum {
    NEAR_SSAP_ERROR_NO_ERROR            = 0x00,
    NEAR_SSAP_ERROR_INVALID_PDU         = 0x01,
    NEAR_SSAP_ERROR_PDU_NOT_SUPPORT     = 0x02,
    NEAR_SSAP_ERROR_UNKNOWN_ERROR       = 0x03,
    NEAR_SSAP_ERROR_INVALID_HANDLE      = 0x04,
    NEAR_SSAP_ERROR_INSUFF_RESOURCES    = 0x05,
    NEAR_SSAP_ERROR_READ_NOT_ALLOW      = 0x06,
    NEAR_SSAP_ERROR_WRITE_NOT_ALLOW     = 0x07,
    NEAR_SSAP_ERROR_NOT_AUTHENTICATED   = 0x08,
    NEAR_SSAP_ERROR_NOT_AUTHORIZED      = 0x09,
    NEAR_SSAP_ERROR_NOT_ENCRYPTED       = 0x0A,
    NEAR_SSAP_ERROR_ITEM_NOT_FOUND      = 0x0B,
    NEAR_SSAP_ERROR_DATA_NOT_FOUND      = 0x0C,
    NEAR_SSAP_ERROR_DATA_TYPE           = 0x0D,
    NEAR_SSAP_ERROR_DATA_LENGTH         = 0x0E,
    NEAR_SSAP_ERROR_VALUE_RANGE         = 0x0F, // 0x10 ~ 0xAE reserved
    NEAR_SSAP_ERROR_UPPER_PROTOCOL      = 0xAF, // 0xAF ~ 0xFF for upper protocol
    NEAR_SSAP_ERROR_LOCAL_ERROR_START   = 0xB0,
    NEAR_SSAP_ERROR_INVALID_ITEM_TYPE   = 0xB1,
    NEAR_SSAP_ERROR_INVALID_FIND_TYPE   = 0xB2,
    NEAR_SSAP_ERROR_INVALID_UUID_TYPE   = 0xB3,
    NEAR_SSAP_ERROR_INVALID_OPCODE      = 0xB4,
    NEAR_SSAP_ERROR_INVALID_PDU_LEN     = 0xB5,
    NEAR_SSAP_ERROR_STRUCT_NOT_FOUND    = 0xC0,
    NEAR_SSAP_ERROR_SERVICE_NOT_FOUND   = 0xC1,
    NEAR_SSAP_ERROR_PROPERTY_NOT_FOUND  = 0xC2,
    NEAR_SSAP_ERROR_METHOD_NOT_FOUND    = 0xC3,
    NEAR_SSAP_ERROR_EVENT_NOT_FOUND     = 0xC4,
    NEAR_SSAP_ERROR_RESULT_NOT_FOUND    = 0xC5,
    NEAR_SSAP_ERROR_ALLOC_FAILED        = 0xC6,
    NEAR_SSAP_ERROR_REQ_PB_FLAG         = 0xC7,
    NEAR_SSAP_ERROR_RSP_PB_FLAG         = 0xC8,
    NEAR_SSAP_ERROR_WAIT_MORE_PDU       = 0xC9,
    NEAR_SSAP_ERROR_SEND_CONT_REQ       = 0xCA,
    NEAR_SSAP_ERROR_REACH_MAX_COUNT     = 0xCB,
    NEAR_SSAP_ERROR_PDU_DATA_REACH_END  = 0xCC,
    NEAR_SSAP_ERROR_CONT_RECV_CURR_PDU  = 0xCD,
    NEAR_SSAP_ERROR_WAIT_CONT_REQ_CMPL  = 0xCE,
    NEAR_SSAP_ERROR_CURR_PROC_FINISHED  = 0xCF,
    NEAR_SSAP_ERROR_WRITE_VERIFY_FAILED = 0xD0,
    NEAR_SSAP_ERROR_RESPONSE_TIMEOUT    = 0xD1,
    NEAR_SSAP_ERROR_INVALID_CONN        = 0xD2,
    NEAR_SSAP_ERROR_INVALID_ATTRIBUTE   = 0xD3,
    NEAR_SSAP_ERROR_READ_VALUE_FAILED   = 0xD4,
    NEAR_SSAP_ERROR_WRITE_VALUE_FAILED  = 0xD5,
    NEAR_SSAP_ERROR_CALL_METHOD_FAILED  = 0xD6,
    NEAR_SSAP_ERROR_CHANNEL_CLOSED      = 0xD7,
} near_ssap_error_t;

#define NEAR_INVALID_ITEM_TYPE 0xFF

#define NEAR_SERVER_CONFIG_BROADCAST    0x01
#define NEAR_CLIENT_CONFIG_NOTIFY       0x01
#define NEAR_CLIENT_CONFIG_INDICATE     0x02
#define NEAR_CLIENT_CONFIG_MASK         0x0F
#define NEAR_SSAP_READ_CLIENT_CONFIG    0x80

typedef enum {
    NEAR_PRI_SERVICE        = 0x00, // standard item use 16-bit uuid
    NEAR_SEC_SERVICE        = 0x01, // RD, NEAR_SEC_NONE
    NEAR_SERVICE_PROPERTY   = 0x02,
    NEAR_SERVICE_METHOD     = 0x03,
    NEAR_SERVICE_EVENT      = 0x04,
    NEAR_SERVICE_REFERENCE  = 0x05, // RD, NEAR_SEC_NONE
    NEAR_ITEM_TYPE_MASK     = 0x07,
    NEAR_128_ITEM_MASK      = 0x08,
    NEAR_128_ITEM_OFFSET    = 0x08,
    NEAR_128_PRI_SERVICE    = 0x08, // vendor item use 128-bit uuid
    NEAR_128_SEC_SERVICE    = 0x09,
    NEAR_128_PROPERTY       = 0x0A,
    NEAR_128_METHOD         = 0x0B,
    NEAR_128_EVENT          = 0x0C,
    NEAR_128_REFERENCE      = 0x0D,
} near_item_type_t;

typedef enum {
    NEAR_ITEM_FLAG_NONE     = 0x00,
    NEAR_ITEM_128_UUID      = 0x01,
    NEAR_ITEM_IS_CONST      = 0x02,
    NEAR_ITEM_REFERENCE     = 0x04,
    NEAR_ITEM_DESC_LIST     = 0x08,
    NEAR_ITEM_CUSTOM_SEC    = 0x10,
} near_item_flag_t; // item_flag: 5, max 5 bits

typedef enum {
    NEAR_OP_NONE    = 0x00,
    NEAR_OP_RD      = 0x01, // data value readable
    NEAR_OP_WC      = 0x02, // data value writable without response
    NEAR_OP_WR      = 0x04, // data value writable with response
    NEAR_OP_NTF     = 0x08, // data value notifiable
    NEAR_OP_IND     = 0x10, // data value inidcatable
    NEAR_OP_BC      = 0x20, // data value can be sent in broadcast
} near_op_flag_t;

typedef enum {
    NEAR_DESC_OP_WR_PDSC = 0x01 // NEAR_DESC_PROP_DESCRIPTION is writable, desc is readable default
} near_desc_op_flag_t;

typedef enum {
    NEAR_SEC_NONE   = 0x0000,
    NEAR_RD_PERM    = 0x0001, // additional op_flag
    NEAR_WC_PERM    = 0x0002, // additional op_flag
    NEAR_WR_PERM    = 0x0004, // additional op_flag
    NEAR_NTF_PERM   = 0x0008, // additional op_flag
    NEAR_IND_PERM   = 0x0010, // additional op_flag
    NEAR_BC_PERM    = 0x0020, // additional op_flag
    NEAR_OP_MASK    = 0x003F,
    NEAR_CALL_AUTH  = 0x0040,
    NEAR_RD_AUTH    = 0x0040,
    NEAR_CALL_ENC   = 0x0080,
    NEAR_RD_ENC     = 0x0080,
    NEAR_RD_AUTHOR  = 0x0100,
    NEAR_WR_AUTH    = 0x0200,
    NEAR_WR_ENC     = 0x0400,
    NEAR_WR_AUTHOR  = 0x0800,
    NEAR_NTF_AUTH   = 0x1000,
    NEAR_NTF_ENC    = 0x2000,
    NEAR_BC_AUTH    = 0x4000,
    NEAR_BC_ENC     = 0x8000,
} near_sec_perm_t;

#define NEAR_CALL_AUTH      NEAR_WR_AUTH
#define NEAR_CALL_ENC       NEAR_WR_ENC
#define NEAR_CALL_AUTHOR    NEAR_WR_AUTHOR

typedef enum {
    NEAR_PROPERTY_DATA_VALUE            = 0x00, // property value
    NEAR_PROPERTY_DESCRIPTION           = 0x01, // PDSC
    NEAR_PROPERTY_CLIENT_CONFIG         = 0x02, // CCFG, uint16_t 0x01 notify 0x02 indicate
    NEAR_PROPERTY_SERVER_CONFIG         = 0x03, // SCFG, uint16_t 0x01 broadcast
    NEAR_PROPERTY_FORMAT_DESCRIPTION    = 0x04, // PFMT
    // 0x05 ~ 0x1F reserved for Service Management
    // 0x20 ~ 0xFE upper protocol use
    NEAR_PROPERTY_VENDOR_SPECIFIC       = 0xFF,
} near_property_data_type_t;

/**
 * Property Format Descriptor (PFMT)
 *
 * [desc_type:0x04][7-byte formt]
 *
 * format:
 *      byte-0 type
 *      byte-1 decimal exponent
 *      byte-2 binary exponent
 *      byte-3,4 unit
 *      byte-5,6 description
 *
 * Readable, no need sec perm.
 *
*/

typedef enum {
    NEAR_PFMT_UINT8     = 0x01,
    NEAR_PFMT_UINT16    = 0x02,
    NEAR_PFMT_UINT32    = 0x03,
    NEAR_PFMT_UINT64    = 0x04,
    NEAR_PFMT_SINT8     = 0x05,
    NEAR_PFMT_SINT16    = 0x06,
    NEAR_PFMT_SINT32    = 0x07,
    NEAR_PFMT_SINT64    = 0x08,
    NEAR_PFMT_BOOL      = 0x09,
    NEAR_PFMT_FLOAT32   = 0x0A, // IEEE-754 32-bit float point
    NEAR_PFMT_FLOAT64   = 0x0B, // IEEE-754 64-bit float point
    NEAR_PFMT_UTF8      = 0x0C,
    NEAR_PFMT_UTF16     = 0x0D,
    NEAR_PFMT_ARRAY     = 0x0E,
    NEAR_PFMT_STRUCT    = 0x0F,
} near_pfmt_type_t;

typedef struct {
    uint8_t desc_type; // 0x04
    uint8_t type; // data type
    int8_t dec_exp; // only for integer type, value * 10^d
    int8_t bin_exp; // only for integer type, value * 2^b
    uint16_t unit; // format unit uuid
    uint16_t description; // format description uuid
} __attribute__ ((packed)) near_desc_pfmt_t;

/**
 * Service Structure Cache (Optional)
 *
 * Service structure changed if any of below changed:
 *      handle,
 *      item_type,
 *      uuid,
 *      opflag (if exist),
 *      desc_type list (if exist)
 *
 * Service structure hash value (0x000F) can broadcast out using type
 * DDS_DT_SERVICE_STRUCT_HASH.
 *
 * If Service Structure always keep the same in the server, the Service
 * Change Event shall not exist in the server.
 *
*/

typedef struct {
    uint16_t handle; // 0x000F
    uint8_t item_type; // Property
    uint16_t service_hash_uuid;
    uint32_t data_opflag; // RD
    uint8_t hash[16];
} __attribute__ ((packed)) near_service_struct_hash_t;

typedef struct {
    uint16_t handle; // 0x000E
    uint8_t item_type; // Event
    uint16_t service_change_uuid;
    uint16_t start_handle;
    uint16_t end_handle;
} __attribute__ ((packed)) near_service_change_event_t;

typedef struct {
    uint8_t item_flag: 5;
    uint8_t item_type: 3;
    uint8_t op_flag; // or desc_type
    uint8_t uuid_le[2]; // or sec_perm
    // uint8_t value[1]
} __attribute__ ((packed)) near_item_byte_t;

typedef struct {
    near_item_byte_t head;
    uint8_t remain_128_uuid_le[14];
    // uint8_t value[1]
} __attribute__ ((packed)) near_128_item_byte_t;

typedef struct near_desc_item_t {
    uint8_t item_flag: 5;
    uint8_t item_type: 3;
    uint8_t desc_type;
    uint16_t sec_perm;
} __attribute__ ((packed)) near_desc_item_t;

typedef struct {
    const near_item_byte_t *byte_array;
    uint8_t array_size;
    uint8_t item_flag;
    uint16_t sec_perm;
} __attribute__ ((packed)) near_attribute_t;

typedef struct {
    const near_attribute_t *service_attribute_list_address;
    uint8_t service_inst_id;
    uint8_t item_flag;
    uint16_t sec_perm;
} __attribute__ ((packed)) near_reference_attribute_t;

typedef struct near_desc_list_attribute_t {
    const near_desc_item_t *desc_list;
    uint8_t desc_count;
    uint8_t item_flag;
    uint16_t sec_perm;
} __attribute__ ((packed)) near_desc_list_attribute_t;

#define near_attribute(a) near_sec_attribute((a), NEAR_SEC_NONE)

#define near_sec_attribute(a, sec_perm) {(near_item_byte_t *)(a), sizeof(a), NEAR_ITEM_FLAG_NONE, (sec_perm)}

#define near_reference_attribute(service_attribute_list_address, service_inst_id) \
    {(near_item_byte_t *)(service_attribute_list_address), (service_inst_id), NEAR_ITEM_REFERENCE, 0}

#define near_desc_list_sec_attribute_with_size(desc_item_list, size, sec_perm) \
    {(near_item_byte_t *)(desc_item_list), size, NEAR_ITEM_DESC_LIST, (sec_perm)}

#define near_desc_list_sec_attribute(desc_item_list, sec_perm) \
    near_desc_list_sec_attribute_with_size(desc_item_list, sizeof(desc_item_list)/sizeof(near_desc_item_t), sec_perm)

#define near_desc_list_attribute(desc_item_list) near_desc_list_sec_attribute(desc_item_list, NEAR_SEC_NONE)

extern const near_desc_item_t g_near_ssap_pdsc_cccd_desc_list[];
#define near_ssap_property_description() near_desc_list_sec_attribute_with_size(g_near_ssap_pdsc_cccd_desc_list, 1, NEAR_SEC_NONE)
#define near_ssap_client_config(sec_perm) near_desc_list_sec_attribute_with_size(g_near_ssap_pdsc_cccd_desc_list + 1, 1, sec_perm)
#define near_ssap_property_description_client_config(sec_perm) near_desc_list_sec_attribute_with_size(g_near_ssap_pdsc_cccd_desc_list, 2, sec_perm)

#define NEAR_DECL_DESC_TYPE(desc_type, sec_perm, item_flag) (near_desc_item_t){item_flag, 0, (desc_type), NEAR_RD_PERM|(sec_perm)}
#define NEAR_DECL_DESC_PROP_DESCRIPTION(sec_perm) NEAR_DECL_DESC_TYPE(NEAR_PROPERTY_DESCRIPTION, (sec_perm), NEAR_ITEM_FLAG_NONE)
#define NEAR_DECL_DESC_CLIENT_CONFIG(sec_perm) NEAR_DECL_DESC_TYPE(NEAR_PROPERTY_CLIENT_CONFIG, NEAR_WR_PERM|(sec_perm), NEAR_ITEM_CUSTOM_SEC)
#define NEAR_DECL_DESC_SERVER_CONFIG(sec_perm) NEAR_DECL_DESC_TYPE(NEAR_PROPERTY_SERVER_CONFIG, NEAR_WR_PERM|(sec_perm), NEAR_ITEM_CUSTOM_SEC)
#define NEAR_DECL_DESC_PROP_FORMAT() NEAR_DECL_DESC_TYPE(NEAR_PROPERTY_FORMAT_DESCRIPTION, NEAR_SEC_NONE, NEAR_ITEM_FLAG_NONE)
#define NEAR_DECL_DESC_VENDOR(sec_perm) NEAR_DECL_DESC_TYPE(NEAR_PROPERTY_VENDOR_SPECIFIC, (sec_perm), NEAR_ITEM_FLAG_NONE)

#if HOST_OS_LITTLE_ENDIAN
#define NEAR_ITEM_FLAG_TYPE(flag, type) (((flag) & 0x1F) | (((type) & 0x07) << 5))
#else
#define NEAR_ITEM_FLAG_TYPE(flag, type) ((((flag) & 0x1F) << 3) | ((type) & 0x07))
#endif

#define NEAR_EXTERN_SERVICE(name) \
    extern const near_attribute_t name[]

#define NEAR_DECL_PRI_SERVICE(name, service_uuid, ...) \
    const uint8_t name[] = { \
        NEAR_ITEM_FLAG_TYPE(NEAR_ITEM_FLAG_NONE, NEAR_PRI_SERVICE), \
        NEAR_OP_RD, \
        CO_SPLIT_UINT16_LE(service_uuid), \
        ## __VA_ARGS__, \
    }

#define NEAR_DECL_SEC_SERVICE(name, service_uuid, ...) \
    const uint8_t name[] = { \
        NEAR_ITEM_FLAG_TYPE(NEAR_ITEM_FLAG_NONE, NEAR_SEC_SERVICE), \
        NEAR_OP_RD, \
        CO_SPLIT_UINT16_LE(service_uuid), \
        ## __VA_ARGS__, \
    }

#define NEAR_DECL_128_PRI_SERVICE(name, service_128_uuid_le, ...) \
    const uint8_t name[] = { \
        NEAR_ITEM_FLAG_TYPE(NEAR_ITEM_128_UUID, NEAR_PRI_SERVICE), \
        NEAR_OP_RD, \
        service_128_uuid_le, \
        ## __VA_ARGS__, \
    }

#define NEAR_DECL_128_SEC_SERVICE(name, service_128_uuid_le, ...) \
    const uint8_t name[] = { \
        NEAR_ITEM_FLAG_TYPE(NEAR_ITEM_128_UUID, NEAR_SEC_SERVICE), \
        NEAR_OP_RD, \
        service_128_uuid_le, \
        ## __VA_ARGS__, \
    }

#define NEAR_IMPL_DECL_PROPERTY(name, property_type, property_uuid, item_flag, op_flag, ...) \
    const uint8_t name[] = { \
        NEAR_ITEM_FLAG_TYPE((item_flag), (property_type)), \
        (op_flag), \
        CO_SPLIT_UINT16_LE(property_uuid), \
        ## __VA_ARGS__, \
    }

#define NEAR_DECL_PROPERTY(name, property_uuid, op_flag, ...) \
    NEAR_IMPL_DECL_PROPERTY((name), NEAR_SERVICE_PROPERTY, (property_uuid), NEAR_ITEM_FLAG_NONE, (op_flag), ## __VA_ARGS__)

#define NEAR_DECL_CONST_PROPERTY(name, property_uuid, op_flag, ...) \
    NEAR_IMPL_DECL_PROPERTY((name), NEAR_SERVICE_PROPERTY, (property_uuid), NEAR_ITEM_IS_CONST, (op_flag), ## __VA_ARGS__)

#define NEAR_DECL_METHOD(name, method_uuid, ...) \
    NEAR_IMPL_DECL_PROPERTY((name), NEAR_SERVICE_METHOD, (method_uuid), NEAR_ITEM_FLAG_NONE, NEAR_OP_NONE, ## __VA_ARGS__)

#define NEAR_DECL_EVENT(name, event_uuid, ...) \
    NEAR_IMPL_DECL_PROPERTY((name), NEAR_SERVICE_EVENT, (event_uuid), NEAR_ITEM_FLAG_NONE, NEAR_OP_NONE, ## __VA_ARGS__)

#define NEAR_DECL_128_PROPERTY(name, property_128_uuid_le, op_flag, ...) \
    const uint8_t name[] = { \
        NEAR_ITEM_FLAG_TYPE(NEAR_ITEM_128_UUID, NEAR_SERVICE_PROPERTY), \
        (op_flag), \
        property_128_uuid_le, \
        ## __VA_ARGS__, \
    }

#define NEAR_DECL_128_CONST_PROPERTY(name, property_128_uuid_le, op_flag, ...) \
    const uint8_t name[] = { \
        NEAR_ITEM_FLAG_TYPE(NEAR_ITEM_128_UUID|NEAR_ITEM_IS_CONST, NEAR_SERVICE_PROPERTY), \
        (op_flag), \
        property_128_uuid_le, \
        ## __VA_ARGS__, \
    }

#define NEAR_DECL_128_METHOD(name, method_128_uuid_le, ...) \
    const uint8_t name[] = { \
        NEAR_ITEM_FLAG_TYPE(NEAR_ITEM_128_UUID, NEAR_SERVICE_METHOD), \
        (NEAR_OP_NONE), \
        method_128_uuid_le, \
        ## __VA_ARGS__, \
    }

#define NEAR_DECL_128_EVENT(name, event_128_uuid_le, ...) \
    const uint8_t name[] = { \
        NEAR_ITEM_FLAG_TYPE(NEAR_ITEM_128_UUID, NEAR_SERVICE_EVENT), \
        (NEAR_OP_NONE), \
        event_128_uuid_le, \
        ## __VA_ARGS__, \
    }

/**
 * ssap server
 *
*/

struct near_attr_node_t;

typedef struct {
    uint8_t uuid_le[16];
    uint8_t uuid_128_bit;
    uint8_t uuid_len;
} near_attr_uuid_t;

typedef struct {
    uint8_t service_inst_id;
    uint8_t con_idx;
    uint16_t connhdl;
} near_svc_t;

typedef struct {
    uint16_t svc_size;
    uint16_t preferred_mtu;
    uint8_t dont_delay_report_conn_open: 1;
    uint8_t service_inst_id;
} near_svc_cfg_t;

typedef struct {
    void *author_context;
} near_server_author_ctx_t;

typedef struct {
    void *response_context;
} near_server_response_ctx_t;

typedef struct {
    const near_attribute_t *service;
    uint8_t service_inst_id;
    uint8_t property_index;
    const uint8_t *value;
    uint16_t value_len;
    bool force_send_value;
} near_notify_by_attribute_t;

typedef struct {
    uint16_t property_handle;
    const uint8_t *value;
    uint16_t value_len;
    bool force_send_value;
} near_notify_by_handle_t;

typedef struct {
    const near_attribute_t *service; // only for notify by attribute
    uint8_t service_inst_id; // only for notify by attribute
    uint8_t property_index; // only for notify by attribute
    uint16_t property_handle; // only for notify by handle
    const uint8_t *value;
    uint16_t value_len;
    bool force_send_value;
    // following field only for internal use
    struct near_attr_node_t *property;
} near_property_notify_t;

typedef struct {
    const near_attribute_t *attribute;
    const uint8_t *uuid_le;
    uint16_t start_handle;
    uint16_t end_handle;
    uint16_t service_uuid;
    uint8_t service_inst_id;
    uint8_t has_reference: 1;
    uint8_t has_property: 1;
    uint8_t has_method: 1;
    uint8_t has_event: 1;
    uint8_t service_128_uuid: 1;
} near_local_service_t;

typedef struct {
    near_conn_item_t *conn;
    const near_local_service_t *service;
    near_ssap_error_t error_code;
    uint8_t con_idx;
    uint16_t mtu;
} near_server_conn_param_t;

typedef struct {
    const near_attribute_t *attribute;
    const uint8_t *uuid_le;
    uint16_t handle;
    uint8_t attr_index;
    uint8_t item_type;
    uint16_t op_flag_rd: 1;
    uint16_t op_flag_wc: 1;
    uint16_t op_flag_wr: 1;
    uint16_t op_flag_ntf: 1;
    uint16_t op_flag_ind: 1;
    uint16_t op_flag_bc: 1;
    uint16_t property_128_uuid: 1;
    uint16_t property_uuid;
} near_local_property_t;

typedef struct {
    near_conn_item_t *conn;
    const near_local_service_t *service;
    const near_local_property_t *property;
} near_server_recv_author_req_t;

typedef struct {
    near_conn_item_t *conn;
    const near_local_service_t *service;
    const near_local_property_t *property;
    near_property_data_type_t data_type;
    near_ssap_error_t rsp_error_code;
    near_server_response_ctx_t *ctx;
} near_server_recv_read_req_t;

typedef struct {
    near_conn_item_t *conn;
    const near_local_service_t *service;
    const near_local_property_t *property;
    near_property_data_type_t data_type;
    near_ssap_error_t rsp_error_code;
    const uint8_t *value;
    uint16_t value_len;
} near_server_recv_write_req_t;

typedef struct {
    near_conn_item_t *conn;
    const near_local_service_t *service;
    const near_local_property_t *property;
    const uint8_t *method_param;
    uint16_t param_len;
    near_ssap_error_t rsp_error_code;
    near_server_response_ctx_t *ctx;
} near_server_recv_method_req_t;

typedef struct {
    near_local_service_t service;
    near_local_property_t property;
    near_ssap_error_t error_code;
} near_ssap_notify_result_t;

typedef struct {
    near_conn_item_t *conn;
    const near_ssap_notify_result_t *notify_result;
    uint16_t result_count;
    uint8_t is_indicate;
    uint8_t is_event_notify;
} near_server_recv_notify_done_t;

typedef union {
    void *param_ptr;
    near_server_conn_param_t *conn_param;
    near_server_conn_param_t *conn_opened;
    near_server_conn_param_t *conn_closed;
    near_server_conn_param_t *mtu_changed;
    near_server_conn_param_t *conn_updated;
    near_server_conn_param_t *conn_encrypted;
    near_server_recv_author_req_t *author_req;
    near_server_recv_read_req_t *read_req;
    near_server_recv_write_req_t *write_req;
    near_server_recv_method_req_t *method_req;
    near_server_recv_notify_done_t *notify_done;
} near_server_callback_param_t;

typedef enum {
    NEAR_SERV_EVENT_CONN_OPENED,
    NEAR_SERV_EVENT_CONN_CLOSED,
    NEAR_SERV_EVENT_MTU_CHANGED,
    NEAR_SERV_EVENT_CONN_UPDATED,
    NEAR_SERV_EVENT_CONN_ENCRYPTED,
    NEAR_SERV_EVENT_RECV_AUTHOR_REQ,
    NEAR_SERV_EVENT_RECV_READ_REQ,
    NEAR_SERV_EVENT_RECV_WRITE_REQ,
    NEAR_SERV_EVENT_RECV_METHOD_REQ,
    NEAR_SERV_EVENT_RECV_NOTIFY_DONE,
} near_server_event_t;

typedef int (*near_server_callback_t)(near_svc_t *svc, near_server_event_t event, near_server_callback_param_t param);

bt_status_t near_ssaps_register_service(const near_attribute_t *service, uint16_t attr_count, near_server_callback_t cb, const near_svc_cfg_t *cfg);
bt_status_t near_ssaps_unregister_service(const near_attribute_t *service);
bt_status_t near_ssaps_write_response_data(near_server_response_ctx_t *ctx, const uint8_t *data, uint16_t len);
bt_status_t near_ssaps_send_notification(uint32_t con_bfs, bool is_indicate, const near_notify_by_attribute_t *notify);
bt_status_t near_ssaps_send_notify_by_handle(uint32_t con_bfs, bool is_indicate, const near_notify_by_handle_t *notify);
bt_status_t near_ssaps_send_multi_notifications(uint32_t con_bfs, bool is_indicate, near_property_notify_t *property, uint16_t count);
near_svc_t *near_ssaps_get_service(uint16_t connhdl, const near_attribute_t *service, uint8_t service_inst_id);
uint16_t near_ssaps_get_local_handle(const near_attribute_t *service, uint8_t service_inst_id, uint8_t attr_index);
uint8_t *near_ssaps_put_response_buffer(near_server_response_ctx_t *ctx, uint16_t len);

/**
 * ssap client
 *
*/

#define NEAR_PRF_NONE       0x00
#define NEAR_PRF_FIRST_ID   0x01
#define NEAR_PRF_LAST_ID    0xFE
#define NEAR_PRF_INVALID    0xFF

#define NEAR_MAX_ADDITIONAL_DESC_NUM (8)

typedef struct {
    uint16_t start_handle;
    uint16_t end_handle;
    uint16_t property_start_index;
    uint16_t property_128_start_index;
    uint16_t property_count;
    uint16_t property_128_count;
    uint16_t member_bits: 4;
    uint16_t peer_not_exist: 1;
    uint16_t primary_service: 1;
    uint16_t reference_service: 1;
    uint16_t service_128_uuid: 1;
    uint16_t has_desc_pdsc: 1;
    uint16_t has_desc_ccfg: 1;
    uint16_t has_desc_scfg: 1;
    uint16_t has_desc_pfmt: 1;
    uint16_t has_desc_vnds: 1;
    uint8_t uuid_le[2];
} __attribute__ ((packed)) near_service_cache_t;

typedef struct {
    near_service_cache_t head;
    uint8_t part_uuid_le[14];
} __attribute__ ((packed)) near_128_service_cache_t;

typedef struct {
    uint16_t item_type: 3;
    uint16_t item_128_uuid: 1;
    uint16_t item_is_inuse: 1;
    uint16_t has_desc_pdsc: 1;
    uint16_t has_desc_ccfg: 1;
    uint16_t has_desc_scfg: 1;
    uint16_t has_desc_pfmt: 1;
    uint16_t has_desc_vnds: 1;
    uint16_t op_flag_rd: 1;
    uint16_t op_flag_wc: 1;
    uint16_t op_flag_wr: 1;
    uint16_t op_flag_ntf: 1;
    uint16_t op_flag_ind: 1;
    uint16_t op_flag_bc: 1;
    uint16_t desc_op_flag;
    uint8_t additional_desc_count;
    uint8_t additional_desc_start_index;
    uint16_t handle;
    uint8_t uuid_le[2];
} __attribute__ ((packed)) near_property_cache_t;

typedef struct {
    near_property_cache_t head;
    uint8_t part_uuid_le[14];
} __attribute__ ((packed)) near_128_property_cache_t;

typedef struct {
    uint8_t prf_id;
    uint8_t con_idx;
    uint16_t connhdl;
} near_prf_t;

typedef struct {
    uint16_t prf_size;
    uint16_t preferred_mtu;
    bool enc_required; // encrypt required to read/write peer service
} near_prf_cfg_t;

typedef struct {
    uint16_t handle;
    near_property_data_type_t data_type;
} near_ssap_read_value_item_t;

typedef struct {
    uint16_t handle;
    near_property_data_type_t data_type;
    uint16_t value_len;
    const uint8_t *value;
    // following field only for internal use
    near_service_cache_t *service;
    near_property_cache_t *property;
} near_write_value_item_t;

typedef struct {
    near_conn_item_t *conn;
    near_ssap_error_t error_code;
    uint8_t con_idx;
    uint16_t mtu;
} near_profile_conn_param_t;

typedef struct {
    uint16_t start_handle;
    uint16_t end_handle;
    uint16_t has_reference: 1;
    uint16_t has_property: 1;
    uint16_t has_method: 1;
    uint16_t has_event: 1;
    uint16_t has_desc_pdsc: 1;
    uint16_t has_desc_ccfg: 1;
    uint16_t has_desc_scfg: 1;
    uint16_t has_desc_pfmt: 1;
    uint16_t has_desc_vnds: 1;
    uint16_t primary_service: 1;
    uint16_t reference_service: 1;
} near_profile_service_t;

typedef struct {
    near_conn_item_t *conn;
    near_ssap_error_t error_code;
    bool uuid_128_bit;
    uint8_t uuid_le[16];
    uint16_t service_uuid;
    uint16_t service_count;
    near_profile_service_t *service;
} near_profile_recv_service_t;

typedef struct {
    uint16_t handle;
    uint16_t desc_op_flag;
    uint16_t op_flag_rd: 1;
    uint16_t op_flag_wc: 1;
    uint16_t op_flag_wr: 1;
    uint16_t op_flag_ntf: 1;
    uint16_t op_flag_ind: 1;
    uint16_t op_flag_bc: 1;
    uint16_t has_desc_pdsc: 1;
    uint16_t has_desc_ccfg: 1;
    uint16_t has_desc_scfg: 1;
    uint16_t has_desc_pfmt: 1;
    uint16_t has_desc_vnds: 1;
    uint8_t item_type;
    uint8_t additional_desc_count;
    uint8_t additional_desc_type[NEAR_MAX_ADDITIONAL_DESC_NUM];
} near_profile_property_t;

typedef struct {
    near_conn_item_t *conn;
    near_ssap_error_t error_code;
    uint8_t discover_cmpl;
    uint8_t discover_idx;
    uint8_t property_128_uuid: 1;
    uint8_t service_128_uuid: 1;
    uint16_t service_handle;
    uint16_t service_uuid;
    uint8_t service_uuid_le[16];
    uint8_t property_uuid_le[16];
    uint16_t property_uuid;
    uint16_t property_count;
    near_profile_property_t *property;
} near_profile_recv_property_t;

typedef struct {
    near_conn_item_t *conn;
    bool event_notify;
    bool is_indicate;
    bool property_128_uuid;
    bool service_128_uuid;
    uint16_t service_handle;
    uint16_t service_uuid;
    uint8_t service_uuid_le[16];
    uint16_t property_handle;
    uint16_t property_uuid;
    uint8_t property_uuid_le[16];
    uint8_t item_type;
    uint16_t value_len;
    const uint8_t *value;
} near_profile_recv_notify_t;

typedef struct {
    near_conn_item_t *conn;
    near_ssap_error_t error_code;
    bool has_more_item;
    bool uuid_128_bit;
    uint8_t data_type;
    uint16_t curr_item_index;
    uint16_t handle;
    uint8_t uuid_le[16];
    uint16_t item_uuid;
    uint16_t value_len;
    const uint8_t *value;
} near_profile_recv_read_rsp_t;

typedef struct {
    near_ssap_error_t error_code;
    uint8_t data_type;
    bool property_128_uuid;
    bool service_128_uuid;
    uint16_t service_handle;
    uint16_t service_uuid;
    uint8_t service_uuid_le[16];
    uint16_t property_handle;
    uint16_t property_uuid;
    uint8_t property_uuid_le[16];
} near_profile_write_rsp_t;

typedef struct {
    near_conn_item_t *conn;
    bool is_write_cmd;
    uint16_t write_count;
    near_profile_write_rsp_t *write_rsp;
} near_profile_recv_write_rsp_t;

typedef struct {
    near_conn_item_t *conn;
    near_ssap_error_t error_code;
    bool is_method_cmd;
    bool property_128_uuid;
    bool service_128_uuid;
    uint16_t service_handle;
    uint16_t service_uuid;
    uint8_t service_uuid_le[16];
    uint16_t property_handle;
    uint16_t property_uuid;
    uint8_t property_uuid_le[16];
    uint16_t result_size;
    const uint8_t *result_param;
} near_profile_recv_method_rsp_t;

typedef union {
    void *param_ptr;
    near_profile_conn_param_t *conn_opened;
    near_profile_conn_param_t *conn_closed;
    near_profile_conn_param_t *mtu_changed;
    near_profile_conn_param_t *conn_updated;
    near_profile_conn_param_t *conn_encrypted;
    near_profile_conn_param_t *service_changed;
    near_profile_recv_service_t *recv_service;
    near_profile_recv_property_t *recv_property;
    near_profile_recv_notify_t *recv_notify;
    near_profile_recv_read_rsp_t *recv_read_rsp;
    near_profile_recv_write_rsp_t *recv_write_rsp;
    near_profile_recv_method_rsp_t *recv_method_rsp;
} near_profile_callback_param_t;

typedef enum {
    NEAR_PROF_EVENT_CONN_OPENED,
    NEAR_PROF_EVENT_CONN_CLOSED,
    NEAR_PROF_EVENT_MTU_CHANGED,
    NEAR_PROF_EVENT_CONN_UPDATED,
    NEAR_PROF_EVENT_CONN_ENCRYPTED,
    NEAR_PROF_EVENT_SERVICE_CHANGED,
    NEAR_PROF_EVENT_RECV_SERVICE,
    NEAR_PROF_EVENT_RECV_PROPERTY,
    NEAR_PROF_EVENT_RECV_NOTIFY, // profile shall check notify belong self or not
    NEAR_PROF_EVENT_RECV_READ_RSP,
    NEAR_PROF_EVENT_RECV_WRITE_RSP,
    NEAR_PROF_EVENT_RECV_METHOD_RSP,
} near_profile_event_t;

typedef int (*near_profile_callback_t)(near_prf_t *prf, near_profile_event_t event, near_profile_callback_param_t param);

uint8_t near_ssapc_register_profile(near_profile_callback_t cb, const near_prf_cfg_t *cfg);
bt_status_t near_ssapc_activate_profile(uint8_t prf_id, bool active);
bt_status_t near_ssapc_unregister_profile(uint8_t prf_id);
bt_status_t near_ssapc_discover_service(near_prf_t *prf, uint16_t service_uuid, const uint8_t *service_128_uuid_le);
bt_status_t near_ssapc_discover_service_struct(near_prf_t *prf, uint16_t service_handle);
bt_status_t near_ssapc_discover_reference(near_prf_t *prf, uint16_t service_handle, const near_attr_uuid_t *service_uuid_list, uint16_t service_uuid_count);
bt_status_t near_ssapc_discover_all_reference(near_prf_t *prf, uint16_t service_handle);
bt_status_t near_ssapc_discover_property(near_prf_t *prf, uint16_t service_handle, near_item_type_t property_type, const near_attr_uuid_t *uuid_list, uint16_t uuid_count);
bt_status_t near_ssapc_discover_all_property(near_prf_t *prf, uint16_t service_handle, near_item_type_t property_type);
bt_status_t near_ssapc_read_multi_value(near_prf_t *prf, const near_ssap_read_value_item_t *req_item, uint16_t item_count);
bt_status_t near_ssapc_read_value(near_prf_t *prf, uint16_t property_handle, near_property_data_type_t data_type);
bt_status_t near_ssapc_write_multi_value(near_prf_t *prf, near_write_value_item_t *write_item, uint16_t item_count, bool write_cmd);
bt_status_t near_ssapc_write_value(near_prf_t *prf, uint16_t handle, near_property_data_type_t data_type, const uint8_t *value, uint16_t value_len, bool write_cmd);
bt_status_t near_ssapc_write_client_config(near_prf_t *prf, uint16_t property_handle, bool notify, bool indicate);
bt_status_t near_ssapc_write_server_config(near_prf_t *prf, uint16_t property_handle, bool broadcast);
bt_status_t near_ssapc_call_method(near_prf_t *prf, uint16_t method_handle, const uint8_t *method_param, uint16_t param_len, bool method_cmd);
near_prf_t *near_ssapc_get_profile(uint8_t prf_id, uint16_t connhdl);

#ifdef __cplusplus
}
#endif
#endif /* __NEAR_SSAP_H__ */
