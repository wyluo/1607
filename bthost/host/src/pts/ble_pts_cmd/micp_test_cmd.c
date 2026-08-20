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
#include "mic_common.h"
#include "mics.h"
#include "micc.h"
#include "aic_common.h"
#include "aicc.h"

#if defined(BQB_PROFILE_TEST)

#if (ARC_MICS_ENABLE)
/// Callback for mics bond data
void pts_arc_mics_cb_cb_bond_data(uint8_t con_lid, uint8_t cli_cfg_bf)
{
    DEBUG_INFO(0, "%s con_lid %d cli_cfg_bf %02x", __func__, con_lid, cli_cfg_bf);
}

/// Callback for mics mute
void pts_arc_mics_cb_cb_mute(uint8_t con_lid, uint8_t mute)
{
    DEBUG_INFO(0, "%s con_lid %d mute val %d", __func__, con_lid, mute);
}

static const mics_evt_cb_t pts_arc_mics_evt_cb =
{
    .cb_bond_data = pts_arc_mics_cb_cb_bond_data,
    .cb_mute = pts_arc_mics_cb_cb_mute,
};

static int pts_mics_init(void)
{
    mics_init_cfg_t mics_init_cfg =
    {
        .pref_mtu = GAF_PREFERRED_MTU,
        .mute = MICS_MUTE_VALUE_NOT_MUTED,
        .aics_inst_num_inc = 0,
    };

    uint16_t status = mics_init(&mics_init_cfg, &pts_arc_mics_evt_cb);
    DEBUG_INFO(0, "%s status %d", __func__, status);

    return status;
}
#endif // ARC_MICS_ENABLE

#if (ARC_MICC_ENABLE)
/// Callback for micc bond data
static void pts_arc_micc_cb_cb_bond_data_evt(uint8_t con_lid, const micc_prf_svc_t *param)
{
}

static void pts_arc_micc_cb_inc_service_evt(uint8_t con_lid,
                                            const gatt_prf_svc_range_t *p_srvc_rang, uint16_t uuid, uint8_t input_lid)
{
}

/// Callback for micc discovery done
static void pts_arc_micc_cb_cb_discovery_cmp_evt(uint8_t con_lid, uint16_t err_code)
{
}

/// Callback for micc gatt set cfg cmp evt
static void pts_arc_micc_cb_cb_set_cfg_cmp_evt(uint8_t con_lid, uint16_t err_code)
{
}

/// Callback for micc mute value received or read
static void pts_arc_micc_cb_cb_mute_value_evt(uint8_t con_lid, uint8_t mute, uint16_t err_code)
{
}

/// Callback for micc set sink/src audio location cmp evt
static void pts_arc_micc_cb_cb_set_mute_cmp_evt(uint8_t con_lid, uint16_t err_code)
{
}

static void pts_arc_micc_cb_prf_status_event(uint8_t con_lid, bool is_central, gatt_prf_status_event_e event)
{
}

static const micc_evt_cb_t pts_arc_micc_evt_cb =
{
    .cb_bond_data = pts_arc_micc_cb_cb_bond_data_evt,
    .cb_inc_service = pts_arc_micc_cb_inc_service_evt,
    .cb_discovery_cmp = pts_arc_micc_cb_cb_discovery_cmp_evt,
    .cb_set_cfg_cmp = pts_arc_micc_cb_cb_set_cfg_cmp_evt,
    .cb_mute_value = pts_arc_micc_cb_cb_mute_value_evt,
    .cb_set_mute_cmp = pts_arc_micc_cb_cb_set_mute_cmp_evt,
    .cb_prf_status_event = pts_arc_micc_cb_prf_status_event,
};

static int pts_micc_init(void)
{
    uint16_t status = micc_init(&pts_arc_micc_evt_cb);
    DEBUG_INFO(0, "%s status %d", __func__, status);

    return status;
}
#endif // ARC_MICC_ENABLE

#if (ARC_AICC_ENABLE)
/// Callback function called when Audio Input Control Service instance has been discovered in a peer server
/// database
static void pts_arc_aicc_cb_bond_data_evt(uint8_t con_lid, uint8_t input_lid, const aicc_prf_svc_t *param)
{
}

/// Callback for aicc discovery done
static void pts_arc_aicc_cb_discovery_cmp_evt(uint8_t con_lid, uint16_t err_code)
{
}

/// Callback for aicc gatt set cfg cmp evt
static void pts_arc_aicc_cb_set_cfg_cmp_evt(uint8_t con_lid, uint8_t char_type, uint8_t input_lid, uint16_t err_code)
{
}

/// Callback for aicc gatt set description cmp evt
static void pts_arc_aicc_cb_set_desc_cmp_evt(uint8_t con_lid, uint8_t input_lid, uint16_t err_code)
{
}

/// Callback function called when value for Audio Input State characteristic has been received from a peer server
/// device
static void pts_arc_aicc_cb_input_state(uint8_t con_lid, uint8_t input_lid, int8_t gain, uint8_t mute, uint8_t mode, uint16_t err_code)
{
}

/// Callback function called when value for Gain Setting Properties characteristic has been received from a peer
/// server device
static void pts_arc_aicc_cb_gain_prop(uint8_t con_lid, uint8_t input_lid, uint8_t units, int8_t min, int8_t max, uint16_t err_code)
{
}

/// Callback function called when value for Audio Input Description characteristic has been received from a peer
/// server device
static void pts_arc_aicc_cb_description(uint8_t con_lid, uint8_t input_lid, uint16_t desc_val_len, const uint8_t *p_desc_val, uint16_t err_code)
{
}

/// Callback function called when value for Audio Input Type or Audio Audio Input Status characteristic has been
/// received from a peer server device
static void pts_arc_aicc_cb_value(uint8_t con_lid, uint8_t input_lid, uint8_t char_type, uint8_t val, uint16_t err_code)
{
}

/// Callback for aicc cp write cmp evt
static void pts_arc_aicc_cb_ctrl_op_cmp_evt(uint8_t con_lid, uint8_t input_lid, uint8_t opcode, uint16_t err_code)
{
}

static void pts_arc_aicc_cb_prf_status_event(uint8_t con_lid, bool iscentral, gatt_prf_status_event_e event)
{
}

static const aicc_evt_cb_t pts_arc_aicc_cb =
{
    .cb_bond_data = pts_arc_aicc_cb_bond_data_evt,
    .cb_ctrl_op_cmp = pts_arc_aicc_cb_ctrl_op_cmp_evt,
    .cb_description = pts_arc_aicc_cb_description,
    .cb_discovery_cmp = pts_arc_aicc_cb_discovery_cmp_evt,
    .cb_gain_prop = pts_arc_aicc_cb_gain_prop,
    .cb_input_state = pts_arc_aicc_cb_input_state,
    .cb_set_cfg_cmp = pts_arc_aicc_cb_set_cfg_cmp_evt,
    .cb_set_desc_cmp = pts_arc_aicc_cb_set_desc_cmp_evt,
    .cb_value = pts_arc_aicc_cb_value,
    .cb_prf_status_event = pts_arc_aicc_cb_prf_status_event,
};

int pts_aicc_init(void)
{
    aicc_init_cfg_t aicc_init_cfg =
    {
        .aics_found_num_supp_max = 2,
    };

    uint16_t status = aicc_init(&aicc_init_cfg, &pts_arc_aicc_cb);
    DEBUG_INFO(0, "%s status %d", __func__, status);

    return status;
}
#endif // ARC_AICC_ENABLE

void pts_micp_service_init(void)
{
#if (ARC_MICS_ENABLE)
    pts_mics_init();
#endif // ARC_MICS_ENABLE

#if (ARC_MICC_ENABLE)
    pts_micc_init();
#endif // ARC_MICC_ENABLE

#if (ARC_AICC_ENABLE)
    pts_aicc_init();
#endif // ARC_AICC_ENABLE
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

#if (ARC_MICS_ENABLE)
static void pts_mics_set_mic_mute(const char *param, uint32_t param_len)
{
    uint8_t mute = 0;

    pts_str_to_hex(param, &mute, sizeof(mute));

    uint16_t status = mics_set_mute(mute);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}
#endif // ARC_MICS_ENABLE

#if (ARC_MICC_ENABLE)
static void pts_micc_service_discovery(const char *param, uint32_t param_len)
{
    micc_service_discovery(0);
}

static void pts_micc_set_mic_mute(const char *param, uint32_t param_len)
{
    uint8_t mute = 0;

    pts_str_to_hex(param, &mute, sizeof(mute));

    uint16_t status = micc_mute_control(0, mute == 0 ? false : true);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}
#endif // ARC_MICC_ENABLE

#if (ARC_AICC_ENABLE)
static void pts_micp_set_mic_input_gain(const char *param, uint32_t param_len)
{
    uint8_t param_hex[3] = {0};

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    int16_t gain = *(uint16_t *)&param_hex[1];

    gain *= param[0] == 0 ? (-1) : (1);

    uint16_t status = aicc_control_operation(0, 0, AICS_SET_TYPE_GAIN, gain);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void pts_micp_set_mic_input_mute(const char *param, uint32_t param_len)
{
    uint8_t mute = 0;

    pts_str_to_hex(param, &mute, sizeof(mute));

    uint16_t status = aicc_control_operation(0, 0, mute ? AICS_OPCODE_MUTE : AICS_OPCODE_UNMUTE, 0);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void pts_micp_set_mic_input_gain_mode(const char *param, uint32_t param_len)
{
    uint8_t gain_mode = 0;

    pts_str_to_hex(param, &gain_mode, sizeof(gain_mode));

    uint16_t status = aicc_control_operation(0, 0, gain_mode ?
                                             AICS_OPCODE_SET_AUTO_MODE : AICS_OPCODE_SET_MANUAL_MODE, 0);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void pts_aicc_read_character(const char *param, uint32_t param_len)
{
    uint8_t char_type = 0;

    pts_str_to_hex(param, &char_type, sizeof(char_type));

    uint16_t status = aicc_character_value_read(0, 0, char_type);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}
#endif // ARC_AICC_ENABLE

static const app_bt_host_cmd_table_t g_micp_pts_cmd_table[] =
{
#if (ARC_MICS_ENABLE)
    {"mics_set_mic_mute",           pts_mics_set_mic_mute},
#endif // ARC_MICS_ENABLE

#if (ARC_MICC_ENABLE)
    {"micc_service_disc",           pts_micc_service_discovery},
    {"micc_set_mic_mute",           pts_micc_set_mic_mute},
#endif // ARC_MICC_ENABLE

#if (ARC_AICC_ENABLE)
    {"micc_set_input_gain",         pts_micp_set_mic_input_gain},
    {"micc_set_input_mute",         pts_micp_set_mic_input_mute},
    {"micc_set_input_gain_mode",    pts_micp_set_mic_input_gain_mode},
    {"aicc_read_character",         pts_aicc_read_character},
#endif // ARC_AICC_ENABLE
};

#endif /* BQB_PROFILE_TEST */

void app_pts_ble_micp_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_micp_pts_cmd_table) / sizeof(g_micp_pts_cmd_table[0]),
        g_micp_pts_cmd_table);
#endif
}
