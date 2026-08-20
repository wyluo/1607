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
#include "gap_service.h"
#include "gatt_service.h"
#include "gaf_cfg.h"
#include "csi_common.h"
#include "atc_csis_member.h"

#if defined(BQB_PROFILE_TEST)

#if (ATC_CSISM_ENABLE)
static void pts_atc_csism_cb_bond_data(uint8_t con_lid, uint8_t char_type_written, uint16_t cli_cfg_bf)
{
}

static void pts_atc_csism_cb_char_val_sent(uint8_t con_lid, bool is_read_rsp, uint8_t char_type,
                                           const uint8_t *p_val_rsp, uint8_t val_len)
{
    DEBUG_INFO(0, "%s con_lid %d", __func__, con_lid);
}

static void pts_atc_csism_cb_ltk_req(uint8_t con_lid)
{
    csism_atc_ltk_upper_cfm(con_lid, NULL);
}

uint8_t pts_rsi[CSIS_RSI_LEN] = {0};
static void pts_atc_csism_cb_rsi_generated(uint16_t err_code, uint8_t *rsi)
{
    DEBUG_INFO(0, "%s err_code %d", __func__, err_code);
    DUMP8_D(rsi, CSIS_RSI_LEN);

    memcpy(pts_rsi, rsi, CSIS_RSI_LEN);
}

static void pts_atc_csism_cb_lock_state(uint8_t con_lid, bool lock)
{
    DEBUG_INFO(0, "%s con_lid %d lock %d reason = %d",
               __func__, con_lid, lock, 0xFF);
}

static const csism_atc_evt_cb_t pts_csism_evt_cb =
{
    .cb_bond_data = pts_atc_csism_cb_bond_data,
    .cb_val_sent = pts_atc_csism_cb_char_val_sent,
    .cb_lock = pts_atc_csism_cb_lock_state,
    .cb_ltk_req = pts_atc_csism_cb_ltk_req,
    .cb_rsi = pts_atc_csism_cb_rsi_generated,
};

static int pts_csis_init(void)
{
    uint8_t sirk[CSIS_SIRK_VAL_LEN] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                                       0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f
                                      };

    csism_atc_init_cfg_t csism_init_cfg =

    {
        .lock_bf = 0,
        .rank = 0,
        .size = 1,
        .sirk_encrypt_needed = true,
        .pref_mtu = GAF_PREFERRED_MTU,
    };

    memcpy(csism_init_cfg.sirk, sirk, CSIS_SIRK_VAL_LEN);

    uint8_t set_lid = 0;

    uint16_t status = csism_atc_init(&csism_init_cfg, &pts_csism_evt_cb, &set_lid);

    DEBUG_INFO(0, "%s status %d", __func__, status);

    return status;
}
#endif // ATC_CSISM_ENABLE

void pts_csip_service_init(void)
{
#if (ATC_CSISM_ENABLE)
    pts_csis_init();
#endif // ATC_CSISM_ENABLE
}

static void pts_str_to_hex(const char *pSrc, uint8_t *pDst, int len)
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

#if (ATC_CSISM_ENABLE)
static void pts_csis_set_sirk(const char *param, uint32_t param_len)
{
    uint8_t param_hex[1] = {0};
    uint8_t sirk[CSIS_SIRK_VAL_LEN] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                                       0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f
                                      };

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = csism_atc_set_sirk(sirk, param_hex[0]);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}
#endif // ATC_CSISM_ENABLE

static const app_bt_host_cmd_table_t g_csip_pts_cmd_table[] =
{
#if (ATC_CSISM_ENABLE)
    {"csis_set_sirk",               pts_csis_set_sirk},
#endif // ATC_CSISM_ENABLE
};

#endif /* BQB_PROFILE_TEST */

void app_pts_ble_csip_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_csip_pts_cmd_table) / sizeof(g_csip_pts_cmd_table[0]), g_csip_pts_cmd_table);
#endif
}
