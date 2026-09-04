/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#ifndef __RANGING_SERVICE_TYPES_H__
#define __RANGING_SERVICE_TYPES_H__

#include <stdint.h>

#ifndef __GATT_OVER_BR_EDR__
#define RAS_MAX_CONN_NUM (BLE_CONNECTION_MAX)
#else
#define RAS_MAX_CONN_NUM (BLE_CONNECTION_MAX + BT_DEVICE_NUM)
#endif

#define RAS_INVALID_CONN_HDL        (0xFFFF)
#define RAS_INVALID_CONN_IDX        (0xFF)

#define RAS_PREFERRED_MIN_MTU       (247)
#define RAS_RANGING_DATA_MAX_LEN    (5 * 1024 + 512)

#define RAS_SEGMENT_COUNTER_MOD     (0x40)
#define RAS_RANGING_COUNTER_MOD     (0x1000)

typedef enum {
    RAS_CHAR_TYPE_FEATURES,
    RAS_CHAR_TYPE_REAL_TIME_RANGING_DATA,
    RAS_CHAR_TYPE_ON_DEMAND_RANGING_DATA,
    RAS_CHAR_TYPE_CONTROL_POINT,
    RAS_CHAR_TYPE_RANGING_DATA_READY,
    RAS_CHAR_TYPE_RANGING_DATA_OVERWRITTEN,
    RAS_CHAR_TYPE_NUM,
    RAS_CHAR_TYPE_INVALID = RAS_CHAR_TYPE_NUM,
} ras_char_type_t;

typedef enum {
    RAS_CCCD_TYPE_REAL_TIME_RANGING_DATA,
    RAS_CCCD_TYPE_ON_DEMAND_RANGING_DATA,
    RAS_CCCD_TYPE_CONTROL_POINT,
    RAS_CCCD_TYPE_RANGING_DATA_READY,
    RAS_CCCD_TYPE_RANGING_DATA_OVERWRITTEN,
    RAS_CCCD_TYPE_NUM,
    RAS_CCCD_TYPE_INVALID = RAS_CCCD_TYPE_NUM,
} ras_cccd_type_t;

typedef union ras_features
{
    uint32_t val;
    struct {
        uint32_t real_time_ranging_data : 1; /** bit0 */
        uint32_t retreive_lost_ranging_data_segments : 1; /** bit1 */
        uint32_t abort_operation : 1; /** bit2 */
        uint32_t filter_ranging_data : 1; /** bit3 */
    } bits;
} ras_features_t;

typedef enum {
    RAS_CP_CMD_OP_GET_RANGING_DATA = 0x00,
    RAS_CP_CMD_OP_ACK_RANGING_DATA = 0x01,
    RAS_CP_CMD_OP_RETRIEVE_LOST    = 0x02,
    RAS_CP_CMD_OP_ABORT_OPERATION  = 0x03,
    RAS_CP_CMD_OP_SET_FILTER       = 0x04,
} ras_cp_cmd_op_t;

typedef struct ras_cp_cmd
{
    uint8_t op;
    union {
        struct
        {
            uint16_t ranging_counter;
        } get_rad;
        struct
        {
            uint16_t ranging_counter;
        } ack_rad;
        struct
        {
            uint16_t ranging_counter;
            uint8_t first_seg_idx;
            uint8_t last_seg_idx;
        } retrv_lost;
        struct
        {
        } abort;
        struct
        {
            union {
                uint16_t config;
                struct
                {
                    uint16_t mode : 2; /** bit0 ~ bit1 */
                    uint16_t mask : 14; /** bit2 ~  bit15*/
                } bits;
            };
        } set_filter;
    };
} __attribute__((packed)) ras_cp_cmd_t;

typedef enum {
    RAS_CP_RSP_OP_CMPL_RANGING_DATA      = 0x00,
    RAS_CP_RSP_OP_CMPL_LOST_RANGING_DATA = 0x01,
    RAS_CP_RSP_OP_RSP_CODE               = 0x02
} ras_cp_rsp_op_t;

typedef enum {
    RAS_CP_RSP_CODE_SUCCESS             = 0x01, // Successful operation
    RAS_CP_RSP_CODE_NOT_SUPPORTED       = 0x02, // Op Code unsupported
    RAS_CP_RSP_CODE_INVALID_PARAM       = 0x03, // Parameter does not meet requirements
    RAS_CP_RSP_CODE_SUCCESS_PERSISTED   = 0x04, // Successful write with persistence
    RAS_CP_RSP_CODE_ABORT_UNSUCCESSFUL  = 0x05, // Abort request unsuccessful
    RAS_CP_RSP_CODE_PROC_NOT_CMPL       = 0x06, // Procedure not completed
    RAS_CP_RSP_CODE_SERVER_BUSY         = 0x07, // Server busy
    RAS_CP_RSP_CODE_NO_RECORDS_FOUND    = 0x08 // Requested record not found
} ras_cp_rsp_code_t;

typedef struct ras_cp_rsp
{
    uint8_t op;
    union {
        struct
        {
            uint16_t ranging_counter;
        } cmpl_rad;
        struct
        {
            uint16_t ranging_counter;
            uint8_t first_seg_idx;
            uint8_t last_seg_idx;
        } cmpl_lost_rad;
        struct
        {
            uint8_t value;
        } rsp_code;
    };
} __attribute__((packed)) ras_cp_rsp_t;


typedef struct ras_rad_header
{
    uint16_t ranging_counter : 12;
    uint16_t config_id : 4;
    uint8_t selected_tx_power; /** Transmit power level used for the CS Procedure. Range: -127 to 20. Units: decibels referenced to 1 milliwatt (dBm). */
    uint8_t antenna_paths_mask; /** Antenna paths that are reported: Bit0: 1 if Antenna Path_1 included; 0 if not. Bit1: 1 if Antenna Path_2 included; 0 if not. Bit2: 1 if Antenna Path_3 included; 0 if not. Bit3: 1 if Antenna Path_4 included; 0 if not. Bits 4-7: RFU. */
} ras_rad_header_t;

typedef struct ras_sub_res
{
    struct {
        uint16_t start_acl_connetion_event; /** Starting ACL connection event count for the results reported in the event. */
        uint16_t frequency_compensation; /** Frequency compensation value in units of 0.01 parts per million (ppm) (15-bit signed integer). */
        uint8_t ranging_done_status : 4; /** 0x0: All results complete for the CS Procedure; 0x1: Partial results with more to follow for the CS Procedure; 0xF: All subsequent CS Procedures aborted; All other values: RFU */
        uint8_t subevent_done_status : 4; /** 0x0: All results complete for the CS Subevent; 0xF: Current CS Subevent aborted; All other values: RFU. */
        uint8_t ranging_abort_reason : 4; /** Indicates the abort reason when the Procedure_Done Status received from the Core Controller is set to 0xF; otherwise, the value is set to zero. 0x0: Report with no abort; 0x1: Abort because of local Host or remote request; 0x2: Abort because filtered channel map has less than 15 channels; 0x3: Abort because the channel map update instant has passed; 0xF: Abort because of unspecified reasons; All other values: RFU */
        uint8_t subevent_abort_reason : 4; /** Indicates the abort reason when the Subevent_Done_Status received from the Core Controller is set to 0xF; otherwise, the default value is set to zero. 0x0: Report with no abort; 0x1: Abort because of local Host or remote request; 0x2: Abort because no CS_SYNC (mode 0) was received; 0x3: Abort because of scheduling conflicts or limited resources; 0xF: Abort because of unspecified reasons; All other values: RFU */
        uint8_t reference_power_level; /** Reference power level. Range: -127 to 20. Units: dBm */
        uint8_t num_steps_reported; /** Number of steps in the CS Subevent for which results are reported. If the Subevent is aborted, then the Number Of Steps Reported can be set to zero. */
    } header;
    uint8_t subevent_data[];
} ras_sub_res_t;

#define RAS_SEGMENT_COUNTER_MOD (0x40)

typedef struct ras_segment_header
{
    uint8_t first_seg : 1; /** First Segment: The characteristic contains the first segment of the Ranging Data that should be concatenated by the client. 0 = False; 1 = True */
    uint8_t last_seg : 1; /** Last Segment: The characteristic contains the last segment of the Ranging Data that should be concatenated by the client. 0 = False; 1 = True */
    uint8_t seg_idx : 6; /** Segment Index: 0 to 63. The Segment Index contains the value of the Rolling Segment Counter. */
} ras_segment_header_t;


typedef enum {
    RAS_MODE_INVALID, /** GATT Server Disconnected */
    RAS_MODE_IDLE, /** GATT Server Connected or all the CCCDs Disabled by the Client */
    RAS_MODE_ON_DEMAND, /** On-Demand mode Control Point CCCD, Ranging Data Ready CCCD, Ranging Data Overwritten CCCD Enabled by the Client () */
    RAS_MODE_REAL_TIME, /** Real-Time mode CCCD Enabled by the Client */
} ras_mode_t;


const char *ras_mode_str(ras_mode_t mode);
const char *ras_char_type_str(ras_char_type_t type);
const char *ras_cp_cmd_op_str(ras_cp_cmd_op_t op);
const char *ras_cp_rsp_op_str(ras_cp_rsp_op_t op);
const char *ras_cp_rsp_code_str(ras_cp_rsp_code_t code);

ras_char_type_t ras_char_uuid_to_type(uint16_t char_uuid);
uint16_t ras_convert_char_type_to_uuid(ras_char_type_t char_type);

ras_cccd_type_t ras_type_char_to_cccd(ras_char_type_t char_type);
ras_char_type_t ras_type_cccd_to_char(ras_cccd_type_t cccd_type);


uint8_t ras_cp_cmd_len(ras_cp_cmd_op_t op);
uint8_t ras_cp_rsp_len(ras_cp_rsp_op_t op);

#endif  /* __RANGING_SERVICE_H__ */
