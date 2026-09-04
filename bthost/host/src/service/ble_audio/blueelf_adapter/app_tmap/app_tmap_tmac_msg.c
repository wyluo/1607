/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
 * @addtogroup APP_TMAP_TMAC
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bthost_logger.h"
#if BLE_AUDIO_ENABLED
#ifdef AOB_MOBILE_ENABLED
#include "app_gaf.h"
#include "app_gaf_custom_api.h"

#include "app_tmap_tmac_msg.h"

#include "tmac.h"

/*FUNCTIONS*/

/// Callback for tmac bond data
static void app_tmap_tmac_cb_bond_data_evt(uint8_t con_lid, const tmac_prf_svc_t *param)
{
    LOG_D("app_tmap_tmac bond_data shdl = %04x, ehdl = %04x",
          param->svc_range.shdl, param->svc_range.ehdl);
}

static void app_tmap_tmac_role_read_report(uint8_t con_lid, uint16_t status, uint16_t role_bf)
{
    app_gaf_tmap_role_evt_t role_value =
    {
        .status = status,
        .con_lid = con_lid,
        .role_bf = role_bf,
    };

    app_gaf_evt_report(APP_TMAP_ROLE_READ_CMP_IND, (void *)&role_value, sizeof(role_value));
}

#if (DSA_LE_SUPPORT)
static void app_tmap_tmac_feat_read_report(uint8_t con_lid, uint16_t status, uint16_t feat_bf)
{
    app_gaf_tmap_feat_evt_t feat_value =
    {
        .status = status,
        .con_lid = con_lid,
        .feat_bf = feat_bf,
    };

    app_gaf_evt_report(APP_TMAP_FEAT_READ_CMP_IND, (void *)&feat_value, sizeof(feat_value));
}
#endif /* DSA_LE_SUPPORT */

/// Callback for tmac discovery done
static void app_tmap_tmac_cb_discovery_cmp_evt(uint8_t con_lid, uint16_t err_code)
{
    LOG_I("app_tmap tmac discovery cmp, con_lid = %d, err_code = %d",
          con_lid, err_code);

    if (err_code != BT_STS_SUCCESS)
    {
        app_tmap_tmac_role_read_report(con_lid, err_code, 0);
    }
}
static void app_tmap_tmac_cb_char_value_evt(uint8_t con_lid, uint8_t char_type,
                                            const uint8_t *val, uint16_t val_len, uint16_t err_code)
{
    LOG_D("app_tmap_tmac_val_ind con_lid = %d, char_type = %d, err_code = %d",
          con_lid, char_type, err_code);

    uint16_t char_val = (val_len == sizeof(uint16_t)) ? CO_COMBINE_UINT16_LE(val) : 0;

    if (char_type == TMAP_CHAR_TYPE_ROLE)
    {
        app_tmap_tmac_role_read_report(con_lid, err_code, char_val);
    }
#if (DSA_LE_SUPPORT)
    else if (char_type == TMAP_CHAR_TYPE_FEAT)
    {
        app_tmap_tmac_feat_read_report(con_lid, err_code, char_val);
    }
#endif /* DSA_LE_SUPPORT */
}

static void app_tmap_tmac_cb_prf_status_event(uint8_t con_lid, bool is_central, gatt_prf_status_event_e event)
{
    // TMAP tmas may init one both side
    if (event == GATT_PRF_STATUS_EVENT_OPENED)
    {
        //tmac_service_discovery(con_lid);
    }
}

static tmac_evt_cb_t app_tmap_tmac_cb =
{
    .cb_bond_data = app_tmap_tmac_cb_bond_data_evt,
    .cb_discovery_cmp = app_tmap_tmac_cb_discovery_cmp_evt,
    .cb_char_value = app_tmap_tmac_cb_char_value_evt,
    .cb_prf_status_event = app_tmap_tmac_cb_prf_status_event,
};

int app_tmap_tmac_init(void)
{
    LOG_I("%s", __func__);
    tmac_init_cfg_t tmac_init_cfg;

    return tmac_init(&tmac_init_cfg, &app_tmap_tmac_cb);
}

int app_tmap_tmac_deinit(void)
{
    LOG_I("%s", __func__);

    return tmac_deinit();
}

int app_tmap_tmac_start(uint8_t con_lid)
{
    LOG_I("app_tmap tmac start, con_lid = %d", con_lid);
    return tmac_service_discovery(con_lid);
}

int app_tmap_tmac_restore_vendor_bond_data(uint8_t con_lid)
{
    enum { tmas_svc_char_num = 0x01 };
    /// Content description structure for Telephone and Media Audio Service
    static const struct app_gaf_tmap_tmas_info
    {
        /// Service description
        app_gaf_prf_svc_t svc_info;
        /// Characteristics description
        app_gaf_prf_char_t char_info[tmas_svc_char_num];
        /// Descriptors description
        app_gaf_prf_desc_t desc_info[tmas_svc_char_num];
        /// Characteristic UUID list
        uint16_t char_uuid_list[tmas_svc_char_num];
    } tmas_svc_info =
    {
        {
            0x5500, 0x5502,
        },
        {
            {0x5502, 0x02},
        },
        {
            {0x0000},
        },
        {
            GATT_CHAR_UUID_TMAP_ROLE,
        },
    };

    return app_gaf_restore_service_bond_data(con_lid, GATT_UUID_TMA_SERVICE, &tmas_svc_info.svc_info,
                                             tmas_svc_char_num, tmas_svc_info.char_info,
                                             tmas_svc_info.desc_info, tmas_svc_info.char_uuid_list);
}

#endif /* AOB_MOBILE_ENABLED */
#endif
