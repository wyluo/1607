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
#ifndef __RANGING_PROFILE_H__
#define __RANGING_PROFILE_H__

#include <stdbool.h>

#include "bt_stack_status.h"

#include "ras_types.h"


typedef enum {
    RAP_DISCOVERY_STATE_COMPLETE, /** service discovery complete */
    RAP_DISCOVERY_STATE_SVC_CHANGED, /** service changed */
    RAP_DISCOVERY_STATE_FEATURES_READY, /** recv read feature response */
} rap_discovery_state_t;

typedef enum {
    RAP_EXCEPTION_W4_REAL_TIME_RANGING_DATA_TIMEOUT, /** 5 seconds or a shorter configurable value */
    RAP_EXCEPTION_W4_RANGING_DATA_READY_TIMEOUT, /** 5 seconds or a shorter configurable value */
    RAP_EXCEPTION_W4_FIRST_ON_DEMAND_RANGING_DATA_TIMEOUT, /** 5 seconds */
    RAP_EXCEPTION_W4_SUBSEQ_ON_DEMAND_RANGING_DATA_TIMEOUT, /** 1 second */
} rap_exception_t;

typedef enum {
    RAP_CONN_STATE_DISCONNECTED,
    RAP_CONN_STATE_CONNECTED,
} rap_conn_state_t;

typedef void (*rap_conn_changed_cb_t)(uint16_t connhdl, rap_conn_state_t state);

typedef void (*rap_cccd_changed_cb_t)(uint16_t connhdl, ras_cccd_type_t type, uint16_t value);

typedef void (*rap_discovery_state_cb_t)(uint16_t connhdl, rap_discovery_state_t state);

typedef void (*rap_recv_cp_rsp_cb_t)(uint16_t connhdl, const ras_cp_rsp_t *p_rsp);

typedef void (*rap_ranging_data_ready_cb_t)(uint16_t connhdl, uint16_t ranging_counter);
typedef void (*rap_ranging_data_overwritten_cb_t)(uint16_t connhdl, uint16_t ranging_counter);
typedef void (*rap_segment_cb_t)(uint16_t connhdl, const uint8_t *p_data, uint16_t len);

typedef void (*rap_exception_cb_t)(uint16_t connhdl, rap_exception_t exception);

typedef struct {
    rap_conn_changed_cb_t conn_changed_cb;
    rap_discovery_state_cb_t discovery_cb;
    rap_cccd_changed_cb_t cccd_changed_cb;

    rap_recv_cp_rsp_cb_t recv_cp_rsp_cb;

    rap_ranging_data_ready_cb_t ready_cb;
    rap_ranging_data_overwritten_cb_t overwritten_cb;
    rap_segment_cb_t segment_cb;

    rap_exception_cb_t exception_cb;
} rap_callbacks_t;

bt_status_t rap_init(rap_callbacks_t *p_cbs);

bt_status_t rap_write_cccd(uint16_t connhdl, ras_cccd_type_t cccd_type, bool enable_ntf, bool enable_ind);

bt_status_t rap_send_control_point_cmd(uint16_t connhdl, const ras_cp_cmd_t *p_cmd);

#endif
