/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "bthost_logger.h"
#if BLE_AUDIO_ENABLED
#ifdef AOB_MOBILE_ENABLED
#include "app_gaf.h"
#include "app_arc.h"
#include "app_gaf_custom_api.h"

#include "vcc.h"

#define APP_ARC_MOBILE_CONNECTION_MAX        (BLE_AUDIO_CONNECTION_CNT)

typedef struct vcc_abs_vol_set_record
{
    uint8_t con_lid;
    uint8_t recored_vol;
    bool is_changing;
} vcc_abs_vol_set_record_t;

vcc_abs_vol_set_record_t vcc_abs_set_record[APP_ARC_MOBILE_CONNECTION_MAX] = {0};

/// Callback for vcc bond data
static void app_arc_vcc_cb_bond_data_evt(uint8_t con_lid, const vcc_prf_svc_t *param)
{
    LOG_D("app_arc vcc service found con_lid = %d, shdl = %04x, ehdl = %04x",
          con_lid, param->svc_range.shdl, param->svc_range.ehdl);
}

/// Callback for vcc discovery done
static void app_arc_vcc_cb_discovery_cmp_evt(uint8_t con_lid, uint16_t err_code)
{
    LOG_I("app_arc vcc discovery cmp, con_lid = %d, status = %d", con_lid, err_code);
}

/// Callback for vcc include service found
static void app_arc_vcc_cb_include_service_found_evt(uint8_t con_lid,
                                                     const gatt_prf_svc_range_t *p_srvc_rang, uint16_t uuid, uint8_t lid)
{
    LOG_D("app_arc vcc found included service con_lid = %d, uuid = %04x, shdl = %04x, ehdl = %04x, lid = %d",
          con_lid, uuid, p_srvc_rang->shdl, p_srvc_rang->ehdl, lid);
}

/// Callback for vcc gatt set cfg complete
static void app_arc_vcc_cb_set_cfg_cmp_evt(uint8_t con_lid, uint8_t char_type, uint16_t err_code)
{
    LOG_D("app_arc vcc set cfg cmp, char_type = %d, status = %d", char_type, err_code);
}

/// Callback for vcc cccd cfg value received or read
static void app_arc_vcc_cb_cfg_evt(uint8_t con_lid, uint8_t char_type, bool enabled, uint16_t err_code)
{
    LOG_D("app_arc vcc get cfg cmp, char_type = %d, status = %d, enable_ntf = %d", char_type, err_code,
          enabled);
}

/// Callback for vcc op control complete
static void app_arc_vcc_cb_vcp_control_cmp_evt(uint8_t con_lid, uint8_t op_code, uint16_t err_code)
{
    LOG_D("app_arc vcc control cmp, con_lid = %d, op_code = %d, status = %d", con_lid, op_code,
          err_code);
}

/// Callback for vcc vol state ntf or read
static void app_arc_vcc_cb_vol_state_evt(uint8_t con_lid, uint8_t vol_setting, bool mute,
                                         uint16_t err_code)
{
    LOG_I("app_arc vcc_volume_ind con_lid = %d, volume= %d, mute = %d, status = %d rd:%d", con_lid,
          vol_setting, mute, err_code, vcc_abs_set_record[con_lid].recored_vol);

    if (vcc_abs_set_record[con_lid].is_changing == true)
    {
        vcc_abs_set_record[con_lid].is_changing = false;
        if (vcc_abs_set_record[con_lid].recored_vol != vol_setting)
        {
            app_arc_vcc_control(con_lid, GAF_ARC_VC_OPCODE_VOL_SET_ABS, vcc_abs_set_record[con_lid].recored_vol);
        }
    }
    else
    {
        LOG_I("app_arc vcc_volume_ind cd:%x rd:%d",
              vcc_abs_set_record[con_lid].is_changing, vcc_abs_set_record[con_lid].recored_vol);
    }

#ifdef AOB_MOBILE_ENABLED
    app_gaf_vcc_volume_ind_t volume_ind =
    {
        .con_lid = con_lid,
        .mute = mute,
        .volume = vol_setting,
    };

    app_gaf_mobile_evt_report(APP_GAF_VCC_VOLUME_IND, (void *)&volume_ind, sizeof(volume_ind));
#endif
}

/// Callback for vcc vol flags or read
static void app_arc_vcc_cb_vol_flags_evt(uint8_t con_lid, bool vol_setting_persisted, uint16_t err_code)
{
    LOG_D("app_arc vcc_flags_ind con_lid = %d, flags = %d, status = %d", con_lid, vol_setting_persisted,
          err_code);
}

static void app_arc_vcc_cb_prf_status_event(uint8_t con_lid, bool is_central, gatt_prf_status_event_e event)
{
    if (event == GATT_PRF_STATUS_EVENT_OPENED && is_central == true)
    {
        //vcc_service_discovery(con_lid);
    }
}

static const vcc_evt_cb_t vcc_evt_cb =
{
    .cb_bond_data = app_arc_vcc_cb_bond_data_evt,
    .cb_discovery_cmp = app_arc_vcc_cb_discovery_cmp_evt,
    .cb_cfg_value = app_arc_vcc_cb_cfg_evt,
    .cb_inc_svc_found = app_arc_vcc_cb_include_service_found_evt,
    .cb_set_cfg_cmp = app_arc_vcc_cb_set_cfg_cmp_evt,
    .cb_vcp_ctrl_cmp = app_arc_vcc_cb_vcp_control_cmp_evt,
    .cb_vol_flags = app_arc_vcc_cb_vol_flags_evt,
    .cb_vol_state = app_arc_vcc_cb_vol_state_evt,
    .cb_prf_status_event = app_arc_vcc_cb_prf_status_event,
};

int app_arc_vcc_init(void)
{
    LOG_I("app_arc vcc init max_num:%x", APP_ARC_MOBILE_CONNECTION_MAX);

    for (uint8_t i = 0; i < APP_ARC_MOBILE_CONNECTION_MAX; i++)
    {
        vcc_abs_set_record[i].con_lid = 0xff;
        vcc_abs_set_record[i].recored_vol = 0xff;
        vcc_abs_set_record[i].is_changing = false;
    }

    vcc_cfg_t vcc_init_cfg;

    return vcc_init(&vcc_init_cfg, &vcc_evt_cb);
}

int app_arc_vcc_deinit(void)
{
    LOG_I("app_arc vcc deinit");

    for (uint8_t i = 0; i < APP_ARC_MOBILE_CONNECTION_MAX; i++)
    {
        vcc_abs_set_record[i].con_lid = 0xff;
        vcc_abs_set_record[i].recored_vol = 0xff;
        vcc_abs_set_record[i].is_changing = false;
    }

    return vcc_deinit();
}

int app_arc_vcc_start(uint8_t con_lid)
{
    LOG_I("app_arc vcc start, con_lid = %d", con_lid);
    return vcc_service_discovery(con_lid);
}

int app_arc_vcc_control(uint8_t con_lid, uint8_t opcode, uint8_t volume)
{
    LOG_I("app_arc vcc control, con_lid = %d opcode:%d volume:%d is_changing:%d %d",
          con_lid, opcode, volume, vcc_abs_set_record[con_lid].is_changing,
          vcc_abs_set_record[con_lid].recored_vol);

    if ((con_lid < APP_ARC_MOBILE_CONNECTION_MAX) && (opcode == GAF_ARC_VC_OPCODE_VOL_SET_ABS))
    {
        if (vcc_abs_set_record[con_lid].is_changing == true)
        {
            vcc_abs_set_record[con_lid].recored_vol = volume;
            return 0;
        }
        else
        {
            vcc_abs_set_record[con_lid].is_changing = true;
            vcc_abs_set_record[con_lid].recored_vol = volume;
            return vcc_vcp_control(con_lid, opcode, volume);
        }
    }

    return vcc_vcp_control(con_lid, opcode, volume);
}

int app_arc_vcc_restore_vendor_bond_data(uint8_t con_lid)
{
    enum { vcs_svc_char_num = 0x03 };
    /// Content description structure for Volume Control Service
    static const struct app_gaf_arc_vcs_info
    {
        /// Service description
        app_gaf_prf_svc_t svc_info;
        /// Characteristics description
        app_gaf_prf_char_t char_info[vcs_svc_char_num];
        /// Descriptors description
        app_gaf_prf_desc_t desc_info[vcs_svc_char_num];
        /// Characteristic UUID list
        uint16_t char_uuid_list[vcs_svc_char_num];
    } vcs_svc_info =
    {
        {
            0x4400, 0x4408
        },
        {
            {0x4402, 0x12}, {0x4405, 0x08}, {0x4407, 0x12},
        },
        {
            {0x4403}, {0x0000}, {0x4408},
        },
        {
            GATT_CHAR_UUID_VOLUME_STATE, GATT_CHAR_UUID_VOLUME_CTRL_POINT,
            GATT_CHAR_UUID_VOLUME_FLAGS,
        },
    };

    return app_gaf_restore_service_bond_data(con_lid, GATT_UUID_VCP_SERVICE, &vcs_svc_info.svc_info,
                                             vcs_svc_char_num, vcs_svc_info.char_info,
                                             vcs_svc_info.desc_info, vcs_svc_info.char_uuid_list);
}

#endif
#endif

/// @} APP
