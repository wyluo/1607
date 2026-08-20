/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#include "app_pts_bthost.h"
#include "bthost_logger.h"
#include "gatt_service.h"
#include "gaf_cfg.h"
#include "va_common.h"
#include "vas.h"
#include "vac.h"

#if defined(BQB_PROFILE_TEST)

#if (VAP_VAS_ENABLE)
/// Callback for vas bond data
static void pts_vap_vas_cb_bond_data_evt(uint8_t va_lid, uint8_t con_lid, uint8_t char_type, uint16_t cli_cfg)
{
    DEBUG_INFO(0, "%s va_lid %d con_lid %d char_type %d cli_cfg %d",
               __func__, va_lid, con_lid, char_type, cli_cfg);
}

/// Callback function called to inform upper layer that a client device has requested an operation
static void pts_vap_vas_cb_cp_operation_req(uint8_t va_lid, uint8_t con_lid, uint8_t opcode)
{
    uint16_t status = vas_va_cp_operation_req_cfm(VAP_VA_CP_RESP_OP_RSP_VAL_SUCCESS, va_lid);

    DEBUG_INFO(0, "%s va_lid %d con_lid %d opcode %d cfm_status %d",
               __func__, va_lid, con_lid, opcode, status);
}

static const vas_evt_cb_t pts_vas_evt_cb =
{
    .cb_bond_data = pts_vap_vas_cb_bond_data_evt,
    .cb_cp_operation_req = pts_vap_vas_cb_cp_operation_req,
};

static uint16_t pts_vap_vas_init(void)
{
    vas_init_cfg_t vas_init_cfg =
    {
        .nb_vas_inst_supp = 1, // APP_VAP_VAS_DFT_NB_VA_SUPP
    };

    vas_inst_cfg_t vas_inst_cfg =
    {
        /// Preferred MTU size
        .pref_mtu = GAF_PREFERRED_MTU,
        /// Content Control ID
        .ccid = 0x03, // APP_VAP_GVAS_CCID
        /// VA supported features
        .va_supp_feat_bf = VAP_SUPP_FEAT_SESSION_FLAG_EN_BIT,
        /// Every string valye max len
        .per_str_val_len_max = 16,
        /// VA Name length
        .va_name_len = sizeof("BES AI Voice 1"),
        /// Installed loc length
        .installed_loc_len = sizeof("Living Room"),
        /// Suppoted languages
        .supp_languages_len = sizeof("ZH,EN"),
        /// VA Name value
        .p_va_name = (uint8_t *)"BES AI Voice 1",
        /// Installed loc value
        .p_installed_loc = (uint8_t *)"Living Room",
        /// Suppoted languages
        .p_supported_languages = (uint8_t *)"ZH,EN",
    };

    memcpy(vas_inst_cfg.va_uuid, (uint8_t *)"\x02\xB0", sizeof("\x02\xB0"));
    vas_init_cfg.p_gvas_inst_cfg = &vas_inst_cfg;

    uint16_t status = vas_init(&vas_init_cfg, &pts_vas_evt_cb);

    if (status == BT_STS_SUCCESS)
    {
        /// Preferred MTU size
        vas_inst_cfg.pref_mtu = GAF_PREFERRED_MTU;
        /// Content Control ID
        vas_inst_cfg.ccid = 0x04; // APP_VAP_VAS_CCID
        /// VA Name length
        vas_inst_cfg.va_name_len = sizeof("BES AI Voice 2");
        /// Installed loc length
        vas_inst_cfg.installed_loc_len = sizeof("Conference Room");
        /// Suppoted languages
        vas_inst_cfg.supp_languages_len = sizeof("ZH,EN");
        /// VA Name value
        vas_inst_cfg.p_va_name = (uint8_t *)"BES AI Voice 2";
        /// Installed loc value
        vas_inst_cfg.p_installed_loc = (uint8_t *)"Conference Room";
        /// Suppoted languages
        vas_inst_cfg.p_supported_languages = (uint8_t *)"ZH,EN";

        memcpy(vas_inst_cfg.va_uuid, (uint8_t *)"\x02\xB0", sizeof("\x02\xB0"));

        status = vas_add_vas_instant(&vas_inst_cfg, NULL);
    }

    DEBUG_INFO(0, "%s status %d", __func__, status);

    return status;
}
#endif // VAP_VAS_ENABLE

#if (VAP_VAC_ENABLE)
/// Callback for vac bond data
static void pts_vap_vac_cb_bond_data_evt(uint8_t con_lid, uint8_t va_lid, const vac_prf_svc_t *param)
{
    LOG_I("app_vap vac service found con_lid = %d, va_lid = %d, shdl = %04x, ehdl = %04x",
          con_lid, va_lid, param->svc_range.shdl, param->svc_range.ehdl);

    uint8_t char_type = VAS_CHAR_TYPE_MIN;

    for (char_type = VAS_CHAR_TYPE_MIN; char_type < VAS_CHAR_TYPE_MAX; char_type++)
    {
        vac_character_value_read(con_lid, va_lid, char_type);
        vac_character_cccd_write(con_lid, va_lid, char_type, true);
    }
}

/// Callback for vac discovery done
static void pts_vap_vac_cb_discovery_cmp_evt(uint8_t con_lid, uint16_t err_code)
{
    LOG_I("app_vap vac discovery cmp, con_lid = %d, status = %d", con_lid, err_code);
}

/// Callback for vac gatt set cfg complete
static void pts_vap_vac_cb_set_cfg_cmp_evt(uint8_t con_lid, uint8_t va_lid, uint8_t char_type, uint16_t err_code)
{
    LOG_I("app_vap vac set cfg cmp, con_lid = %d, va_lid = %d, char_type = %d, status = %d",
          con_lid, va_lid, char_type, err_code);
}

/// Callback for vac cccd cfg value received or read
static void pts_vap_vac_cb_cfg_val_evt(uint8_t con_lid, uint8_t va_lid, uint8_t char_type, bool enabled, uint16_t err_code)
{
    LOG_I("app_vap vac get cfg cmp, con_lid = %d, va_lid = %d, char_type = %d, status = %d, enable_ntf = %d",
          con_lid, va_lid, char_type, err_code, enabled);
}

/// Callback for vac op control complete
static void pts_vap_vac_cb_va_cp_cmp_evt(uint8_t con_lid, uint8_t va_lid, uint8_t op_code, const vac_resp_t *p_resp, uint16_t err_code)
{
    uint8_t rsp_code = 0xFF;
    uint8_t rsp_val = 0xFF;

    if (p_resp != NULL)
    {
        rsp_code = p_resp->resp_op;
        rsp_val = p_resp->val.rsp_val;
    }

    LOG_I("app_vap vac control cmp, con_lid = %d, va_lid = %d, op = %d, rsp_code = %d, val = %d, status = %d",
          con_lid, va_lid, op_code, rsp_code, rsp_val, err_code);
}

/// Callback for vac ccid value
static void pts_vap_vac_cb_va_ccid_val_evt(uint8_t con_lid, uint8_t va_lid, uint8_t ccid, uint16_t err_code)
{
    LOG_I("app_vap vac ccid val, con_lid = %d, va_lid = %d, ccid = %d, status = %d",
          con_lid, va_lid, ccid, err_code);
}

/// Callback for vac va supp features
static void pts_vap_vac_cb_va_supp_feat_evt(uint8_t con_lid, uint8_t va_lid, uint8_t supp_feats, uint16_t err_code)
{
    LOG_I("app_vap vac supp feat, con_lid = %d, va_lid = %d, supp feats = 0x%x, status = %d",
          con_lid, va_lid, supp_feats, err_code);
}

/// Callback for vac session state ntf or read
static void pts_vap_vac_cb_session_state_evt(uint8_t con_lid, uint8_t va_lid, uint8_t session_state, uint16_t err_code)
{
    LOG_I("app_vap vac_session_state_ind con_lid = %d, va_lid = %d, state= %d, status = %d",
          con_lid, va_lid, session_state, err_code);
}

/// Callback for vac session flag or read
static void pts_vap_vac_cb_session_flag_evt(uint8_t con_lid, uint8_t va_lid, uint8_t session_flag, uint16_t err_code)
{
    LOG_I("app_vap vac_session_flags_ind con_lid = %d, va_lid = %d, flags = %d, status = %d",
          con_lid, va_lid, session_flag, err_code);
}

/// Callback function called when a character value is received with status
static void pts_vap_vac_cb_char_value_evt(uint8_t con_lid, uint8_t va_lid, uint8_t char_type, const uint8_t *val, uint16_t val_len, uint16_t err_code)
{
    LOG_I("app_vap vac_char_val_ind con_lid = %d, va_lid = %d, char_type = %d, val_len = %d, status = %d",
          con_lid, va_lid, char_type, val_len, err_code);

    if (val != NULL && val_len != 0)
    {
        DUMP8("%c", val, val_len);
    }
}

static void pts_vap_vac_cb_prf_status_event(uint8_t con_lid, bool is_central, gatt_prf_status_event_e event)
{
    if (event == GATT_PRF_STATUS_EVENT_OPENED && is_central == true)
    {
        //vac_service_discovery(con_lid);
    }
}

static const vac_evt_cb_t pts_vac_evt_cb =
{
    .cb_bond_data = pts_vap_vac_cb_bond_data_evt,
    .cb_discovery_cmp = pts_vap_vac_cb_discovery_cmp_evt,
    .cb_cfg_value = pts_vap_vac_cb_cfg_val_evt,
    .cb_set_cfg_cmp = pts_vap_vac_cb_set_cfg_cmp_evt,
    .cb_va_ctrl_cmp = pts_vap_vac_cb_va_cp_cmp_evt,
    .cb_va_ccid_val = pts_vap_vac_cb_va_ccid_val_evt,
    .cb_va_supp_feat = pts_vap_vac_cb_va_supp_feat_evt,
    .cb_session_flag = pts_vap_vac_cb_session_flag_evt,
    .cb_session_state = pts_vap_vac_cb_session_state_evt,
    .cb_char_val = pts_vap_vac_cb_char_value_evt,
    .cb_prf_status_event = pts_vap_vac_cb_prf_status_event,
};

static int pts_vap_vac_init(void)
{
    vac_cfg_t vac_init_cfg =
    {
        .max_supp_vas_inst = 2, // APP_VAP_VAC_DFT_NB_VA_SUPP
        .pref_mtu = GAF_PREFERRED_MTU,
    };

    uint16_t status = vac_init(&vac_init_cfg, &pts_vac_evt_cb);
    DEBUG_INFO(0, "%s status %d", __func__, status);

    return status;
}
#endif // VAP_VAC_ENABLE

void pts_vap_service_init(void)
{
#if (VAP_VAS_ENABLE)
    pts_vap_vas_init();
#endif // VAP_VAS_ENABLE

#if (VAP_VAC_ENABLE)
    pts_vap_vac_init();
#endif // VAP_VAC_ENABLE
}

POSSIBLY_UNUSED static void pts_str_to_hex(const char *pSrc, uint8_t *pDst, int len)
{
    uint8_t shift_H = 0;
    uint8_t shift_L = 0;
    memset(&pDst[0], 0, len);

    for (uint8_t i = 0; i < len; i++)
    {
        if (pSrc[i * 2] <= '9')
        {
            shift_H = 0 - '0';
        }
        else if (pSrc[i * 2] <= 'F')
        {
            shift_H = 0 - 'A' + 0x0A;
        }
        else
        {
            shift_H = 0 - 'a' + 0x0A;
        }

        if (pSrc[i * 2 + 1] <= '9')
        {
            shift_L = 0 - '0';
        }
        else if (pSrc[i * 2 + 1] <= 'F')
        {
            shift_L = 0 - 'A' + 0x0A;
        }
        else
        {
            shift_L = 0 - 'a' + 0x0A;
        }

        pDst[i] = (((pSrc[i * 2 ] + shift_H) << 4) & 0xF0) + ((pSrc[i * 2 + 1] + shift_L) & 0xF);
    }
}

#if (VAP_VAS_ENABLE)
static void vap_va_session_update_test(const char *param, uint32_t param_len)
{
    uint8_t param_hex[4] = {0};

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = vas_set_va_session_state_flag(param_hex[0], param_hex[1], param_hex[2], param_hex[3]);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void vap_va_char_val_update_test(const char *param, uint32_t param_len)
{
    uint8_t param_hex[50] = {0};

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    vas_update_char_val_u update_val =
    {
        .str_val =
        {
            .val_len = param_hex[2],
            .p_val = &param_hex[3],
        }
    };

    if (param_hex[1] == VAS_CHAR_TYPE_VA_CCID || param_hex[1] == VAS_CHAR_TYPE_VA_SUPP_FEAT)
    {
        update_val.va_supp_feat_bf = param_hex[3];
    }
    else if (param_hex[1] == VAS_CHAR_TYPE_VA_UUID)
    {
        memcpy(update_val.va_uuid, &param_hex[3], param_hex[2]);
    }

    uint16_t status = vas_update_character_value_req(param_hex[0], param_hex[1], &update_val);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}
#endif // VAP_VAS_ENABLE

#if (VAP_VAC_ENABLE)
static void pts_vap_vac_discovery(const char *param, uint32_t param_len)
{
    uint8_t con_lid = 0;

    pts_str_to_hex(param, (uint8_t *)&con_lid, sizeof(con_lid));

    uint16_t status = vac_service_discovery(con_lid);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void pts_vap_vac_control(const char *param, uint32_t param_len)
{
    uint8_t param_hex[3] = {0};

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = vac_va_control(param_hex[0], param_hex[1], param_hex[2]);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}
#endif // VAP_VAC_ENABLE

static const app_bt_host_cmd_table_t g_vap_pts_cmd_table[] =
{
#if (VAP_VAS_ENABLE)
    {"vap_session_update",          vap_va_session_update_test},
    {"vap_char_val_update",         vap_va_char_val_update_test},
#endif // VAP_VAS_ENABLE

#if (VAP_VAC_ENABLE)
    {"vap_vac_start",               pts_vap_vac_discovery},
    {"vap_vac_control",             pts_vap_vac_control},
#endif // VAP_VAC_ENABLE
};

#endif /* BQB_PROFILE_TEST */

void app_pts_ble_vap_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_vap_pts_cmd_table) / sizeof(g_vap_pts_cmd_table[0]),
        g_vap_pts_cmd_table);
#endif
}
