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
#include "bthost_logger.h"
#if BLE_AUDIO_ENABLED
#include "app_gaf.h"
#include "app_ble.h"
#include "app_bap.h"
#include "app_arc.h"
#include "app_acc.h"
#include "app_atc.h"
#include "app_cap.h"
#include "app_hap.h"
#include "app_tmap.h"
#include "app_gmap.h"
#include "app_vap.h"
#include "app_gaf_custom_api.h"
#include "app_acc_dts_msg.h"
#include "cobuf.h"
#include "gaf_prf.h"

#include "gatt_service.h"
#include "app_ble.h"
#include "bt_common_define.h"

/*EXTERN ITF*/
/*BAP*/
#if APP_GAF_BAP_ENABLE
extern int app_bap_server_init(app_bap_capa_srv_dir_t *sink_capa_info, app_bap_capa_srv_dir_t *src_capa_info, uint32_t curr_role_bf);
extern int app_bap_server_deinit(void);
#ifdef AOB_MOBILE_ENABLED
extern int app_bap_client_init(void);
extern int app_bap_client_deinit(void);
#endif /// AOB_MOBILE_ENABLED
#endif /// APP_GAF_BAP_ENABLE
/*ARC*/
#if APP_GAF_ARC_ENABLE
extern int app_arc_server_init(void);
extern int app_arc_server_deinit(void);
#ifdef AOB_MOBILE_ENABLED
/* ble audio gaf arc(Audio Rendering Control) init */
extern int app_arc_client_init(void);
extern int app_arc_client_deinit(void);
#endif /// AOB_MOBILE_ENABLED
#endif /// APP_GAF_ARC_ENABLE
/*ACC*/
#if APP_GAF_ACC_ENABLE
/* ble audio gaf acc(Audio Content Control) init */
extern int app_acc_client_init(void);
extern int app_acc_client_deinit(void);
#ifdef AOB_MOBILE_ENABLED
extern int app_acc_server_init(void);
extern int app_acc_server_deinit(void);
#endif
#endif /// APP_GAF_ACC_ENABLE
/*ATC*/
#if APP_GAF_ATC_ENABLE
#ifdef AOB_MOBILE_ENABLED
/* ble audio gaf atc(Audio Topology Control) init */
extern int app_atc_client_init(void);
extern int app_atc_client_deinit(void);
#endif
extern int app_atc_server_init(void);
extern int app_atc_server_deinit(void);
#endif /// APP_GAF_ATC_ENABLE
/*GMAP*/
#if APP_GAF_GMAP_ENABLE
/* ble audio gaf gmap (Gaming Audio profile) init */
extern int app_gmap_client_init(void);
extern int app_gmap_client_deinit(void);
extern int app_gmap_server_init(uint8_t role_bf);
extern int app_gmap_server_deinit(void);
#endif /// APP_GAF_GMAP_ENABLE
/*SHP*/
#if APP_GAF_SHP_ENABLE
/* ble audio gaf shp (Spatial Headphone profile) init */
extern int app_shp_server_init(uint8_t sat_feat_bf);
extern int app_shp_server_deinit(void);
#endif /// APP_GAF_SHP_ENABLE
/*TMAP*/
#if APP_GAF_TMAP_ENABLE
/* ble audio gaf tmap (Telephony and Media AUdio profile) init */
extern int app_tmap_client_init(void);
extern int app_tmap_client_deinit(void);
extern int app_tmap_server_init(uint16_t role_bf, uint16_t feat_bf);
extern int app_tmap_server_deinit(void);
#endif /// APP_GAF_TMAP_ENABLE
/*VAP*/
#if APP_GAF_VAP_ENABLE
extern int app_vap_client_init(void);
extern int app_vap_client_deinit(void);
#ifdef AOB_MOBILE_ENABLED
extern int app_vap_server_init(void);
extern int app_vap_server_deinit(void);
#endif /* AOB_MOBILE_ENABLED */
#endif
/*HAP*/
#if APP_GAF_HAP_ENABLE
#ifdef AOB_MOBILE_ENABLED
extern int app_hap_client_init(void);
extern int app_hap_client_deinit(void);
#endif
extern int app_hap_server_init(void);
extern int app_hap_server_deinit(void);
#endif /// APP_GAF_HAP_ENABLE
/*CAP*/
#if APP_GAF_CAP_ENABLE
#ifdef AOB_MOBILE_ENABLED
/* ble audio gaf cap(Common Audio Control) init */
extern int app_cap_client_init(void);
extern int app_cap_client_deinit(void);
#endif /// AOB_MOBILE_ENABLED
extern int app_cap_server_init(void);
extern int app_cap_server_deinit(void);
#endif /// APP_GAF_CAP_ENABLE

/*INTERNAL VARIABLE*/
static GAF_EVT_REPORT_BUNDLE_T _report_bundle =
{
    .earbud_report = NULL,
#ifdef AOB_MOBILE_ENABLED
    .mobile_report = NULL,
#endif
};

void app_gaf_earbuds_init(app_bap_capa_srv_dir_t *sink_capa_info, app_bap_capa_srv_dir_t *src_capa_info, uint32_t role_bf)
{
    LOG_I("gaf core %s", BTH_VERSION);
#if APP_GAF_BAP_ENABLE
    //Notice: BAP services init on earbuds
    app_bap_server_init(sink_capa_info, src_capa_info, role_bf);
#endif

#if APP_GAF_VAP_ENABLE
    app_vap_client_init();
#endif

#if APP_GAF_ARC_ENABLE
    //Notice: ARC services init on earbuds
    app_arc_server_init();
#endif

#if APP_GAF_ACC_ENABLE
    //Notice: ACC Clients init on earbuds
    app_acc_client_init();
#endif

#if APP_GAF_ATC_ENABLE
    //Notice: ATC services init on earbuds
    app_atc_server_init();
#endif

#if APP_GAF_TMAP_ENABLE
    uint16_t feat_bf = 0;
    role_bf = GAF_TMAP_ROLE_ALLSUPP_MASK & (~GAF_TMAP_ROLE_CG_BIT);
    role_bf &= ~GAF_TMAP_ROLE_UMS_BIT;
#ifndef LEA_CAPTURE_SUPPORT
    role_bf &= ~GAF_TMAP_ROLE_CT_BIT;
#endif // LEA_CAPTURE_SUPPORT
#if (DSA_LE_SUPPORT)
    feat_bf = GAF_TMAP_FEAT_ALLSUPP_MASK;
#endif
    // TMAP services init on earbuds
    app_tmap_server_init(role_bf, feat_bf);
#ifdef AOB_MOBILE_ENABLED
    app_tmap_client_init();
#endif
#endif

#if APP_GAF_GMAP_ENABLE
    role_bf = GAF_GMAP_ROLE_UGT_BIT |
#if (APP_BLE_BIS_SRC_ENABLE)
              GAF_GMAP_ROLE_BGS_BIT |
#endif
              GAF_GMAP_ROLE_BGR_BIT;
    app_gmap_server_init(role_bf);
    app_gmap_client_init();
#endif

#if APP_GAF_SHP_ENABLE
    app_shp_server_init(APP_SHP_SAT_FEAT_ALLSUPP_MASK);
#endif

#if APP_GAF_HAP_ENABLE
    app_hap_server_init();
#endif

#if APP_GAF_CAP_ENABLE
    app_cap_server_init();
#endif
}

void app_gaf_earbuds_deinit_impl(void)
{
#if APP_GAF_BAP_ENABLE
    app_bap_server_deinit();
#endif

#if APP_GAF_VAP_ENABLE
    app_vap_client_deinit();
#endif

#if APP_GAF_ARC_ENABLE
    app_arc_server_deinit();
#endif

#if APP_GAF_ACC_ENABLE
    app_acc_client_deinit();
#endif

#if APP_GAF_ATC_ENABLE
    app_atc_server_deinit();
#endif

#if APP_GAF_TMAP_ENABLE
    app_tmap_server_deinit();
#ifdef AOB_MOBILE_ENABLED
    app_tmap_client_deinit();
#endif
#endif

#if APP_GAF_GMAP_ENABLE
    app_gmap_server_deinit();
    app_gmap_client_deinit();
#endif

#if APP_GAF_SHP_ENABLE
    app_shp_server_deinit();
#endif

#if APP_GAF_HAP_ENABLE
    app_hap_server_deinit();
#endif

#if APP_GAF_CAP_ENABLE
    app_cap_server_deinit();
#endif
}

void app_gaf_earbuds_deinit(void)
{
    bt_exec_async_0(false, app_gaf_earbuds_deinit_impl);
}

#ifdef AOB_MOBILE_ENABLED
void app_gaf_mobile_init(void)
{
#if APP_GAF_BAP_ENABLE
    //Notice: BAP Clients init on mobile
    app_bap_client_init();
#endif

#if APP_GAF_VAP_ENABLE
    app_vap_server_init();
#endif

#if APP_GAF_ARC_ENABLE
    //Notice: ARC Clients init on mobile
    app_arc_client_init();
#endif

#if APP_GAF_ACC_ENABLE
    //Notice: ACC services init on mobile
    app_acc_server_init();
#endif

#if APP_GAF_ATC_ENABLE
    //Notice: ATC&CAP Clients init on mobile
    app_atc_client_init();
#endif

#if APP_GAF_TMAP_ENABLE
    uint16_t feat_bf = 0;
    uint16_t role_bf = GAF_TMAP_ROLE_ALLSUPP_MASK & (~GAF_TMAP_ROLE_CT_BIT);
    role_bf &= ~GAF_TMAP_ROLE_UMR_BIT;
#if (DSA_LE_SUPPORT)
    feat_bf = GAF_TMAP_FEAT_ALLSUPP_MASK;
#endif
    // TMAP services init on mobile
    app_tmap_server_init(role_bf, feat_bf);
#ifdef AOB_MOBILE_ENABLED
    app_tmap_client_init();
#endif
#endif

#if APP_GAF_GMAP_ENABLE
    role_bf = GAF_GMAP_ROLE_UGG_BIT |
#if (APP_BLE_BIS_SRC_ENABLE)
              GAF_GMAP_ROLE_BGS_BIT |
#endif
              GAF_GMAP_ROLE_BGR_BIT;
    app_gmap_server_init(role_bf);
    app_gmap_client_init();
#endif

#if APP_GAF_HAP_ENABLE
    app_hap_client_init();
#endif

#if APP_GAF_CAP_ENABLE
    app_cap_client_init();
#endif
}

void app_gaf_mobile_deinit_impl(void)
{
#if APP_GAF_BAP_ENABLE
    app_bap_client_deinit();
#endif

#if APP_GAF_VAP_ENABLE
    app_vap_server_deinit();
#endif

#if APP_GAF_ARC_ENABLE
    app_arc_client_deinit();
#endif

#if APP_GAF_ACC_ENABLE
    app_acc_server_deinit();
#endif

#if APP_GAF_ATC_ENABLE
    app_atc_client_deinit();
#endif

#if APP_GAF_TMAP_ENABLE
    app_tmap_server_deinit();
#ifdef AOB_MOBILE_ENABLED
    app_tmap_client_deinit();
#endif
#endif

#if APP_GAF_GMAP_ENABLE
    app_gmap_server_deinit();
    app_gmap_client_deinit();
#endif

#if APP_GAF_HAP_ENABLE
    app_hap_client_deinit();
#endif

#if APP_GAF_CAP_ENABLE
    app_cap_client_deinit();
#endif
}

void app_gaf_mobile_deinit(void)
{
    bt_exec_async_0(false, app_gaf_mobile_deinit_impl);
}
#endif

void app_gaf_mobile_start_discovery(uint8_t con_lid)
{
#ifdef AOB_MOBILE_ENABLED
#if APP_GAF_BAP_ENABLE
    app_bap_start(con_lid);
#endif

#if APP_GAF_ARC_ENABLE
    app_arc_start(con_lid);
#endif

#if APP_GAF_ACC_ENABLE
    app_acc_start(con_lid, true);
#endif

#if APP_GAF_ATC_ENABLE
    app_cap_start(con_lid);
#endif

#if APP_GAF_HAP_ENABLE
    app_hap_start(con_lid);
#endif

    /// TODO:These two (tmap/gmap) can also init in both side, central or peripheral
#if APP_GAF_TMAP_ENABLE
    app_tmap_start(con_lid);
#endif

#if APP_GAF_GMAP_ENABLE
    app_gmap_start(con_lid);
#endif
#endif
}

void app_gaf_mobile_restore_vendor_bond_data(uint8_t con_lid)
{
#ifdef AOB_MOBILE_ENABLED
#if APP_GAF_BAP_ENABLE
    app_bap_restore_vendor_bond_data(con_lid);
#endif

#if APP_GAF_ARC_ENABLE
    app_arc_restore_vendor_bond_data(con_lid);
#endif

#if APP_GAF_ACC_ENABLE
#endif

#if APP_GAF_ATC_ENABLE
    app_atc_restore_vendor_bond_data(con_lid);
#endif

#if APP_GAF_HAP_ENABLE
#endif

#if APP_GAF_TMAP_ENABLE
    app_tmap_restore_vendor_bond_data(con_lid);
#endif

#if APP_GAF_GMAP_ENABLE
#endif

#endif
}

void app_gaf_evt_report_register(void *handler)
{
    /// input parameter check
    RUNTIME_ASSERT(handler, "NULL pointer received in %s", __func__);
    /// update the report handler
    memcpy(&_report_bundle, handler, sizeof(GAF_EVT_REPORT_BUNDLE_T));
}

void app_gaf_evt_report(uint16_t evt, uint8_t *param, uint32_t length)
{
    if (_report_bundle.earbud_report)
    {
        _report_bundle.earbud_report(evt, param, length);
    }
    else
    {
        LOG_D("Earbud report is null!");
    }
}

#ifdef AOB_MOBILE_ENABLED
void app_gaf_mobile_evt_report(uint16_t evt, uint8_t *param, uint32_t length)
{
    if (_report_bundle.mobile_report)
    {
        _report_bundle.mobile_report(evt, param, length);
    }
    else
    {
        LOG_D("Mobile report is null!");
    }
}
#endif

/**
 * @brief Blueelf adapter view as stack part using cobuf mem
 */

void *__app_gaf_malloc_buff(uint16_t size, uint32_t ca, uint32_t line)
{
    return bt_callback_stack_buf_malloc(size, ca, line);
}

void __app_gaf_free_buff(unsigned char *buf, uint32_t ca, uint32_t line)
{
    return bt_callback_stack_buf_free(buf, ca, line);
}

void app_gaf_control_service(uint8_t con_lid, bool visible)
{
    uint16_t connhdl = app_ble_get_conhdl_from_conidx(con_lid);

    if (connhdl == APP_GAF_INVALID_CON_HDL)
    {
        return;
    }

    gaf_prf_control_all_service(connhdl, visible);
}

void app_gaf_pre_discover_service(uint8_t con_lid)
{
    uint16_t connhdl = app_ble_get_conhdl_from_conidx(con_lid);

    if (connhdl == APP_GAF_INVALID_CON_HDL)
    {
        return;
    }

    gaf_prf_pre_discover_all_service(connhdl);
}

static void app_gaf_parse_character_cache(gattc_cache_svc_t *p_svc, uint8_t count, gattc_cache_char_t *p_chars, gattc_cache_desc_t *p_desc,
                                          const app_gaf_prf_char_t *p_char_cache, const app_gaf_prf_desc_t *p_desc_cache, const uint16_t *char_uuid_list)
{
    uint8_t i = 0;
    uint8_t size = 0;
    const uint8_t uuid_cccd_16_le[sizeof(uint16_t)] = {CO_SPLIT_UINT16_LE(GATT_DESC_UUID_CHAR_CLIENT_CONFIG)};

    // Parse characters
    for (i = 0; i < count; p_char_cache++, p_desc_cache++, i++)
    {
        if (p_char_cache->val_hdl == 0)
        {
            continue;
        }

        if (p_desc_cache->desc_hdl != 0)
        {
            p_chars->desc_count = 1;
            p_chars->p_desc = p_desc;
            p_chars->end_hdl = p_desc_cache->desc_hdl;
            p_desc->desc_hdl = p_desc_cache->desc_hdl;
            p_desc->uuid_len = 2;
            memcpy(p_desc->uuid, uuid_cccd_16_le, sizeof(uuid_cccd_16_le));
            p_desc++;
        }
        else
        {
            p_chars->desc_count = 0;
            p_chars->p_desc = NULL;
            p_chars->end_hdl = p_char_cache->val_hdl;
        }

        // Other params
        p_chars->handle = p_char_cache->val_hdl - 1;
        p_chars->val_hdl = p_char_cache->val_hdl;
        p_chars->reliable_write = false;
        p_chars->writable_aux = false;
        p_chars->prop = p_char_cache->prop;
        p_chars->uuid_len = 2;
        // Split uuid
        uint8_t uuid_16_le[sizeof(uint16_t)] = {CO_SPLIT_UINT16_LE(char_uuid_list[i])};
        // UUID
        memcpy(p_chars->uuid, uuid_16_le, sizeof(uuid_16_le));

        p_chars++;
        size++;
    }

    p_svc->char_count = size;
}

int app_gaf_restore_service_bond_data(uint8_t con_lid, uint16_t uuid, const app_gaf_prf_svc_t *range,
                                      uint8_t count, const app_gaf_prf_char_t *chars,
                                      const app_gaf_prf_desc_t *descs, const uint16_t *p_uuid_list)
{
    if (con_lid >= BLE_CONNECTION_MAX || uuid == 0 || count == 0 ||
            range == NULL || chars == NULL || descs == NULL || p_uuid_list == NULL)
    {
        return BT_STS_INVALID_PARM;
    }

    uint16_t size = 0;
    uint16_t status = 0;
    uint16_t connhdl = app_ble_get_conhdl_from_conidx(con_lid);

    gattc_cache_desc_t *p_descs = NULL;
    gattc_cache_char_t *p_chars = NULL;
    gattc_cache_svc_t *p_svcs = NULL;

    size = sizeof(*p_svcs) + sizeof(*p_chars) * (count) + sizeof(*p_descs) * (count);

    p_svcs = (gattc_cache_svc_t *)app_gaf_malloc_buff(size);

    if (p_svcs == NULL)
    {
        return BT_STS_NO_RESOURCES;
    }

    p_chars = (gattc_cache_char_t *)(p_svcs + 1);
    p_descs = (gattc_cache_desc_t *)(p_chars + count);

    memset(p_svcs, 0, sizeof(*p_svcs));
    // Assign character list
    p_svcs->p_char = p_chars;

    do
    {

        // Validate service param
        if (range->shdl == 0 || range->ehdl == 0 || (range->shdl > range->ehdl))
        {
            status = BT_STS_INVALID_PARM;
            break;
        }

        // start handle
        p_svcs->shdl = range->shdl;
        // end handle
        p_svcs->ehdl = range->ehdl;
        // UUID length
        p_svcs->uuid_len = sizeof(uint16_t);
        // Split uuid
        uint8_t uuid_16_le[sizeof(uint16_t)] = {CO_SPLIT_UINT16_LE(uuid)};
        // UUID
        memcpy(p_svcs->uuid, uuid_16_le, sizeof(uuid_16_le));
        // Start restore this service
        app_gaf_parse_character_cache(p_svcs, count, p_chars, p_descs, chars, descs, p_uuid_list);

        // Check status about restore
        if (gatts_client_restore_service(connhdl, 1, p_svcs) != BT_STS_SUCCESS)
        {
            DEBUG_ERROR(0, "0x%04x", CO_COMBINE_UINT16_LE(p_svcs->uuid));
            status = BT_STS_FAILED;
            break;
        }
    } while (0);

    app_gaf_free_buff(p_svcs);

    return status;
}

#endif

/// @} APP
