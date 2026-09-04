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
#ifndef __RANGING_SERVICE_H__
#define __RANGING_SERVICE_H__

#include <stdint.h>

#include "bt_stack_status.h"

#include "ras_types.h"

typedef enum {
    RAS_EXCEPTION_NONE = 0,
} ras_exception_t;

typedef void (*ras_mode_changed_cb_t)(uint16_t connhdl, ras_mode_t mode);

typedef void (*ras_mtu_changed_cb_t)(uint16_t connhdl, uint16_t mtu);

typedef void (*ras_recv_cp_cmd_cb_t)(uint16_t connhdl, const ras_cp_cmd_t *p_cmd);

typedef void (*ras_ntf_tx_done_cb_t)(uint16_t connhdl, ras_char_type_t char_type, const uint8_t *p_data);
typedef void (*ras_ind_confirm_cb_t)(uint16_t connhdl, ras_char_type_t char_type, const uint8_t *p_data);

typedef void (*ras_exception_cb_t)(uint16_t connhdl, ras_exception_t exception);

typedef struct {
    ras_mode_changed_cb_t mode_changed_cb;

    ras_mtu_changed_cb_t mtu_changed_cb;

    ras_recv_cp_cmd_cb_t recv_cp_cmd_cb;

    ras_ntf_tx_done_cb_t ntf_tx_done_cb;
    ras_ind_confirm_cb_t ind_confirm_cb;

    ras_exception_cb_t exception_cb;
} ras_callbacks_t;

bt_status_t ras_init(ras_features_t supp_feat, ras_callbacks_t *p_cbs);

uint16_t ras_get_mtu(uint16_t connhdl);
ras_mode_t ras_get_current_mode(uint16_t connhdl);

bt_status_t ras_send_real_time_ranging_data(uint16_t connhdl, uint8_t *p_data, uint16_t len);
bt_status_t ras_send_on_demand_ranging_data(uint16_t connhdl, uint8_t *p_data, uint16_t len);
bt_status_t ras_send_control_point_rsp(uint16_t connhdl, ras_cp_rsp_t *p_cp_rsp);
bt_status_t ras_send_ranging_data_ready(uint16_t connhdl, uint16_t ranging_counter);
bt_status_t ras_send_ranging_data_overwritten(uint16_t connhdl, uint16_t ranging_counter);

#endif  /* __RANGING_SERVICE_H__ */
