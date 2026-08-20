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
#include "tb_common.h"
#include "tbs.h"

#if defined(BQB_PROFILE_TEST)

#define PTS_ACC_DFT_TECHNO_VAL ACC_TB_TECHNO_4G
#define PTS_ACC_DFT_SIGN_STRENGTH_VAL (100)
#define PTS_ACC_DFT_PROV_NAME "CHINA MOBILE"
#define PTS_ACC_DFT_URI_SCHEMES_LIST "tel,sip,skype"
#define PTS_ACC_DFT_CALL_INCOMING_URI "tel:10086"
#define PTS_ACC_DFT_CALL_INCOMING_TGT_URI "tel:10086"
#define PTS_ACC_DFT_CALL_INCOMING_FRIENDLY_NAME "INCOMING CALL"
#define PTS_ACC_DFT_CALL1_INCOMING_URI "tel:1008611"
#define PTS_ACC_DFT_CALL1_INCOMING_TGT_URI "tel:1008611"
#define PTS_ACC_DFT_CALL1_INCOMING_FRIENDLY_NAME "INCOMING1 CALL11111"
#define PTS_ACC_DFT_CALL_OUTGOING_URI "tel:10086"
#define PTS_ACC_DFT_CALL_OUTGOING_URI_SKYPE "tel:+19991111234"
#define PTS_ACC_DFT_CALL_OUTGOING_FRIENDLY_NAME "OUTGOING CALL"

#if (ACC_TBS_ENABLE)
/// Callback for tbs bond data
static void pts_acc_tbs_cb_bond_data_evt(uint8_t bearer_lid, uint8_t con_lid, uint8_t char_type,
                                         uint16_t cli_cfg_bf)
{
    DEBUG_INFO(0, "%s con_lid %d bearer_lid %d char_type %d cli_cfg_bf %04x",
               __func__, con_lid, bearer_lid, char_type, cli_cfg_bf);
}

/// Callback function called when Signal Report intvl characteristic value has been updated
static void pts_acc_tbs_cb_report_intv(uint8_t bearer_lid, uint8_t con_lid, uint8_t sign_strength_intv_s)
{
    DEBUG_INFO(0, "%s con_lid %d bearer_lid %d sign_strength_intv_s %d",
               __func__, con_lid, bearer_lid, sign_strength_intv_s);
}

/// Callback function called to request from upper layer complete or piece of value for one of the following characteristics:
/*
 * - Bearer Provider Name characteristic
 * - Incoming Call Target Bearer URI characteristic
 * - Call Friendly Name characteristic
 */
static void pts_acc_tbs_cb_val_get_req(uint8_t bearer_lid, uint8_t call_id, uint8_t con_lid, uint8_t char_type, uint16_t offset)
{
    DEBUG_INFO(0, "%s bearer_lid %d call_id %d con_lid %d char_type %d offset %d",
               __func__, bearer_lid, call_id, con_lid, char_type, offset);

    uint16_t buf_len = 0;
    const char *p_val = NULL;

    if (TBS_CHAR_TYPE_PROV_NAME == char_type)
    {
        buf_len = sizeof(PTS_ACC_DFT_PROV_NAME);
        p_val = PTS_ACC_DFT_PROV_NAME;
    }
    else if (TBS_CHAR_TYPE_URI_SCHEMES_LIST == char_type)
    {
        buf_len = sizeof(PTS_ACC_DFT_URI_SCHEMES_LIST);
        p_val = PTS_ACC_DFT_URI_SCHEMES_LIST;
    }
    else if (TBS_CHAR_TYPE_IN_TGT_CALLER_ID == char_type)
    {
        buf_len = sizeof(PTS_ACC_DFT_CALL1_INCOMING_TGT_URI);
        p_val = PTS_ACC_DFT_CALL1_INCOMING_TGT_URI;
    }
    else if (TBS_CHAR_TYPE_CALL_FRIENDLY_NAME == char_type)
    {
        buf_len = sizeof(PTS_ACC_DFT_CALL1_INCOMING_FRIENDLY_NAME);
        p_val = PTS_ACC_DFT_CALL1_INCOMING_FRIENDLY_NAME;
    }
    else
    {
        return;
    }

    tbs_val_get_req_cfm(BT_STS_SUCCESS, bearer_lid, call_id, con_lid,
                        char_type, offset, buf_len - offset, (const uint8_t *)(p_val + offset));
}

/// Callback function called to inform upper layer that a client device has requested creation of an outgoing call
static void pts_acc_tbs_cb_call_req(uint8_t bearer_lid, uint8_t con_lid, uint8_t opcode, uint8_t call_id,
                                    uint8_t len, const uint8_t *p_val)
{
    DEBUG_INFO(0, "%s bearer_lid %d con_lid %d opcode %d call_id %d",
               __func__, bearer_lid, con_lid, opcode, call_id);

    if (p_val != NULL)
    {
        LOG_D("uri_len = %d, uri = %s", len, p_val);
    }

    uint8_t *cfm_val = NULL;
    uint8_t cfm_val_len = 0;

    if (opcode == TBS_OPCODE_ORIGINATE)
    {
        cfm_val = (uint8_t *)PTS_ACC_DFT_CALL_OUTGOING_FRIENDLY_NAME;
        cfm_val_len = sizeof(PTS_ACC_DFT_CALL_OUTGOING_FRIENDLY_NAME);
    }

    POSSIBLY_UNUSED uint16_t status = tbs_call_req_cfm(TBS_CP_NTF_RESULT_SUCCESS, bearer_lid,
                                                       cfm_val_len, cfm_val);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

/// Callback function called to inform upper layer that a call action is complete
static void pts_acc_tbs_cb_call_action_cmp(uint8_t bearer_lid, uint8_t action, uint16_t status, uint8_t call_id)
{
    DEBUG_INFO(0, "%s bearer_lid %d action %d status %d call_id %d",
               __func__, bearer_lid, action, status, call_id);
}

static const tbs_evt_cb_t pts_tbs_evt_cb =
{
    .cb_bond_data = pts_acc_tbs_cb_bond_data_evt,
    .cb_call_req = pts_acc_tbs_cb_call_req,
    .cb_report_intv = pts_acc_tbs_cb_report_intv,
    .cb_get_req = pts_acc_tbs_cb_val_get_req,
    .cb_action_cmp = pts_acc_tbs_cb_call_action_cmp,
};

static uint16_t pts_tbs_init(void)
{
    tbs_inst_cfg_t tbs_inst_cfg =
    {
        .pref_mtu = GAF_PREFERRED_MTU,
        .bearer_uci_len = sizeof("eyebm"), // APP_GAF_ACC_UCI_VAL1
        .p_bearer_uci = (uint8_t *)"eyebm", // APP_GAF_ACC_UCI_VAL1
        .ccid = 0, // APP_GAF_ACC_GTBS_CCID
        .opt_opcodes_bf = TBS_OPT_OPCODES_MASK,
    };

    tbs_init_cfg_t tbs_init_cfg =
    {
        .call_pool_size = 2, // APP_ACC_CALL_POOL_SIZE
        .call_pool_uri_len = 32, // APP_ACC_MAX_URI_LEN
        .uri_len_max = 32, // APP_ACC_MAX_URI_LEN
        .nb_tbs_inst_supp = 1, // APP_ACC_DFT_TBS_NUM
        .p_gtbs_inst_cfg = &tbs_inst_cfg,
    };

    uint16_t status = tbs_init(&tbs_init_cfg, &pts_tbs_evt_cb);

    // Add tbs instant
    if (status == BT_STS_SUCCESS)
    {
        tbs_inst_cfg.ccid = 1; // APP_GAF_ACC_TBS_CCID
        tbs_inst_cfg.bearer_uci_len = sizeof("qq"); // APP_GAF_ACC_UCI_VAL2
        tbs_inst_cfg.p_bearer_uci = (uint8_t *)"qq"; // APP_GAF_ACC_UCI_VAL2

        status = tbs_add_tbs_instant(&tbs_inst_cfg, NULL);
    }

    DEBUG_INFO(0, "%s status %d", __func__, status);

    return status;
}
#endif // ACC_TBS_ENABLE

void pts_ccp_service_init(void)
{
#if (ACC_TBS_ENABLE)
    pts_tbs_init();
#endif // ACC_TBS_ENABLE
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

#if (ACC_TBS_ENABLE)
static void pts_ccp_tbs_call_accept(const char *param, uint32_t param_len)
{
    uint8_t param_hex[2] = {0};
    /*
     * param_hex[0] bearer_lid
     * param_hex[1] call_id
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = tbs_call_action(param_hex[0], param_hex[1], TBS_ACTION_ACCEPT, TBS_TERM_REASON_UNSPECIFIED);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void pts_ccp_tbs_call_terminal(const char *param, uint32_t param_len)
{
    uint8_t param_hex[2] = {0};
    /*
     * param_hex[0] bearer_lid
     * param_hex[1] call_id
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = tbs_call_action(param_hex[0], param_hex[1], TBS_ACTION_TERMINATE, TBS_TERM_REASON_SRV_END);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void pts_ccp_tbs_call_incoming(const char *param, uint32_t param_len)
{
    uint8_t param_hex[1] = {0}; // bearer_lid

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    char str_buf[64] = {0};
    uint8_t len1 = 0;
    uint8_t len2 = 0;
    uint8_t len3 = 0;

    const char *from_uri = PTS_ACC_DFT_CALL1_INCOMING_URI;
    const char *to_uri = PTS_ACC_DFT_CALL1_INCOMING_URI;
    const char *call_username = PTS_ACC_DFT_PROV_NAME;

    len1 = strlen((const char *)from_uri);
    memcpy(str_buf, from_uri, len1);

    len2 = strlen((const char *)to_uri);
    memcpy(str_buf + len1, to_uri, len2);

    len3 = strlen((const char *)call_username);
    memcpy(str_buf + len1 + len2, call_username, len3);

    uint8_t *val = (uint8_t *)str_buf;

    uint16_t status = tbs_call_incoming(param_hex[0], len1, len2, len3,
                                        &val[0], &val[len1], &val[len1 + len2]);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void pts_ccp_tbs_call_remote_alert(const char *param, uint32_t param_len)
{
    uint8_t param_hex[2] = {0};
    /*
     * param_hex[0] bearer_lid
     * param_hex[1] call_id
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = tbs_call_action(param_hex[0], param_hex[1], TBS_ACTION_ALERT_START, TBS_TERM_REASON_UNSPECIFIED);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void pts_ccp_tbs_call_remote_answer(const char *param, uint32_t param_len)
{
    uint8_t param_hex[2] = {0};

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = tbs_call_action(param_hex[0], param_hex[1], TBS_ACTION_ANSWER, TBS_TERM_REASON_UNSPECIFIED);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}
#endif // ACC_TBS_ENABLE

static const app_bt_host_cmd_table_t g_ccp_pts_cmd_table[] =
{
#if (ACC_TBS_ENABLE)
    {"ccp_tbs_accept",              pts_ccp_tbs_call_accept},
    {"ccp_tbs_terminal",            pts_ccp_tbs_call_terminal},
    {"ccp_tbs_incoming",            pts_ccp_tbs_call_incoming},
    {"ccp_tbs_alert",               pts_ccp_tbs_call_remote_alert},
    {"ccp_tbs_answer",              pts_ccp_tbs_call_remote_answer},
#endif
};

#endif /* BQB_PROFILE_TEST */

void app_pts_ble_ccp_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_ccp_pts_cmd_table) / sizeof(g_ccp_pts_cmd_table[0]),
        g_ccp_pts_cmd_table);
#endif
}
