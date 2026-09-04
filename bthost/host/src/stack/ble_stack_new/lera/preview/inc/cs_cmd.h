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
#ifndef __CHANNEL_SOUNDING_COMMAND_H__
#define __CHANNEL_SOUNDING_COMMAND_H__

#include "cs_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*cs_hci_configured_cb_t)(cs_configure_t *p_configured);
typedef int (*cs_hci_on_subevent_cb_t)(uint16_t connhdl, uint8_t config_id, const cs_sub_res_t *p_sub_res);
typedef int (*cs_hci_on_test_cb_t)(cs_sub_res_t *p_sub_res);

typedef struct cs_hci_cbs
{
    cs_hci_configured_cb_t configured;
    cs_hci_on_subevent_cb_t on_subevent;
    cs_hci_on_test_cb_t on_test;
} cs_hci_cbs_t;


int cs_hci_init(cs_hci_cbs_t cbs);
int cs_hci_deinit(void);

bt_status_t cs_cmd_read_local_supp_capas(void);
bt_status_t cs_cmd_read_remote_supp_capas(uint16_t connhdl);
bt_status_t cs_cmd_write_cached_remote_supp_capas(uint16_t connhdl, const cs_supp_capas_t *p_capas);
bt_status_t cs_cmd_security_enable(uint16_t connhdl);
bt_status_t cs_cmd_set_default_settings(uint16_t connhdl, const cs_default_settings_t *p_settings);
bt_status_t cs_cmd_read_remote_fae_table(uint16_t connhdl);
bt_status_t cs_cmd_write_cached_remote_fae_table(uint16_t connhdl, const cs_fae_table_t *p_fae_table);
bt_status_t cs_cmd_create_config(uint16_t connhdl, uint8_t config_id, cs_config_context_t context, const cs_config_t *p_config);
bt_status_t cs_cmd_remove_config(uint16_t connhdl, uint8_t config_id);
bt_status_t cs_cmd_set_channel_classification(const cs_channel_map_t *p_map);
bt_status_t cs_cmd_set_procedure_parameters(uint16_t connhdl, uint8_t config_id, const cs_params_settings_t *p_settings);
bt_status_t cs_cmd_procedure_enable(uint16_t connhdl, uint8_t config_id, uint8_t enable);
bt_status_t cs_cmd_test_start(const cs_iut_test_settings_t *p_settings);
bt_status_t cs_cmd_test_end(void);

#ifdef __cplusplus
}
#endif

#endif
