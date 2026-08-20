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
/**
 ****************************************************************************************
 * @addtogroup APP
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#if BLE_AUDIO_ENABLED
#ifdef AOB_MOBILE_ENABLED

#include "app_gaf_custom_api.h"

#if (APP_GAF_VAP_ENABLE)
#include "app_gaf.h"
#include "app_vap.h"
#include "bthost_logger.h"

#include "app_vap_vas_msg.h"

#include "vas.h"

/// Callback for vas bond data
static void app_vap_vas_cb_bond_data_evt(uint8_t va_lid, uint8_t con_lid, uint8_t char_type, uint16_t cli_cfg)
{
    LOG_I("%s va_lid = %d, con_lid = %d, char_type = %d, cli_cfg = %d",
          __func__, va_lid, con_lid, char_type, cli_cfg);
}

/// Callback function called to inform upper layer that a client device has requested an operation
static void app_vap_vas_cb_cp_operation_req(uint8_t va_lid, uint8_t con_lid, uint8_t opcode)
{
    uint16_t status = vas_va_cp_operation_req_cfm(VAP_VA_CP_RESP_OP_RSP_VAL_SUCCESS, va_lid);

    LOG_I("%s va_lid = %d, con_lid = %d, opcode = %d, cfm_status = %d",
          __func__, va_lid, con_lid, opcode, status);
}

static const vas_evt_cb_t vas_evt_cb =
{
    .cb_bond_data = app_vap_vas_cb_bond_data_evt,
    .cb_cp_operation_req = app_vap_vas_cb_cp_operation_req,
};

int app_vap_vas_init(void)
{
    LOG_I("app_vap vas init");

    vas_init_cfg_t vas_init_cfg =
    {
        .nb_vas_inst_supp = APP_VAP_VAS_DFT_NB_VA_SUPP,
    };

    vas_inst_cfg_t vas_inst_cfg =
    {
        /// Preferred MTU size
        .pref_mtu = GAF_PREFERRED_MTU,
        /// Content Control ID
        .ccid = APP_VAP_GVAS_CCID,
        /// VA supported features
        .va_supp_feat_bf = VAP_SUPP_FEAT_SESSION_FLAG_EN_BIT,
        /// Every string valye max len
        .per_str_val_len_max = 16,
        /// VA Name length
        .va_name_len = sizeof(APP_VAP_GVAS_VA_NAME),
        /// Installed loc length
        .installed_loc_len = sizeof(APP_VAP_GVAS_INSTALLED_LOC),
        /// Suppoted languages
        .supp_languages_len = sizeof(APP_VAP_GVAS_VA_SUPP_LANGUAGES),
        /// VA Name value
        .p_va_name = (uint8_t *)APP_VAP_GVAS_VA_NAME,
        /// Installed loc value
        .p_installed_loc = (uint8_t *)APP_VAP_GVAS_INSTALLED_LOC,
        /// Suppoted languages
        .p_supported_languages = (uint8_t *)APP_VAP_GVAS_VA_SUPP_LANGUAGES,
    };

    memcpy(vas_inst_cfg.va_uuid, (uint8_t *)APP_VAP_GVAS_VA_UUID, sizeof(APP_VAP_GVAS_VA_UUID));
    vas_init_cfg.p_gvas_inst_cfg = &vas_inst_cfg;

    uint16_t status = vas_init(&vas_init_cfg, &vas_evt_cb);

    if (status == BT_STS_SUCCESS)
    {
        /// Preferred MTU size
        vas_inst_cfg.pref_mtu = GAF_PREFERRED_MTU,
        /// Content Control ID
        vas_inst_cfg.ccid = APP_VAP_VAS_CCID,
        /// VA Name length
        vas_inst_cfg.va_name_len = sizeof(APP_VAP_VAS_VA_NAME),
        /// Installed loc length
        vas_inst_cfg.installed_loc_len = sizeof(APP_VAP_VAS_INSTALLED_LOC),
        /// Suppoted languages
        vas_inst_cfg.supp_languages_len = sizeof(APP_VAP_VAS_VA_SUPP_LANGUAGES),
        /// VA Name value
        vas_inst_cfg.p_va_name = (uint8_t *)APP_VAP_VAS_VA_NAME,
        /// Installed loc value
        vas_inst_cfg.p_installed_loc = (uint8_t *)APP_VAP_VAS_INSTALLED_LOC,
        /// Suppoted languages
        vas_inst_cfg.p_supported_languages = (uint8_t *)APP_VAP_VAS_VA_SUPP_LANGUAGES,

        memcpy(vas_inst_cfg.va_uuid, (uint8_t *)APP_VAP_VAS_VA_UUID, sizeof(APP_VAP_VAS_VA_UUID));

        status = vas_add_vas_instant(&vas_inst_cfg, NULL);
    }

    return status;
}

int app_vap_vas_deinit(void)
{
    LOG_I("app_vap vas deinit");

    return vas_deinit();
}

int app_vap_vas_session_update(uint8_t con_lid, uint8_t va_lid, uint8_t state, uint8_t flag)
{
    return vas_set_va_session_state_flag(con_lid, va_lid, state, flag);
}

int app_vap_vas_update_char_value_req(uint8_t va_lid, uint8_t char_type, uint8_t *val, uint8_t val_len)
{
    vas_update_char_val_u update_val =
    {
        .str_val =
        {
            .val_len = val_len,
            .p_val = val,
        }
    };

    if (val == NULL && val_len != 0)
    {
        return BT_STS_INVALID_PARM;
    }

    if (char_type == APP_VAS_CHAR_TYPE_VA_CCID ||
            char_type == APP_VAS_CHAR_TYPE_VA_SUPP_FEAT)
    {
        update_val.va_supp_feat_bf = val ? *val : 0;
    }
    else if (char_type == APP_VAS_CHAR_TYPE_VA_UUID)
    {
        memcpy(update_val.va_uuid, val, val_len);
    }

    return vas_update_character_value_req(va_lid, char_type, &update_val);
}

#endif /* APP_GAF_VAP_ENABLE */
#endif /* AOB_MOBILE_ENABLED */
#endif /* BLE_AUDIO_ENABLED */

/// @} APP
