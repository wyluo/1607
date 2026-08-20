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
#include "asc_common.h"
#include "bap_unicast_server.h"
#include "bap_unicast_client.h"
#include "bap_broadcast_common.h"
#include "bap_broadcast_source.h"
#include "bap_broadcast_sink.h"
#include "bap_scan_delegator.h"
#include "bap_broadcast_assist.h"
#include "bap_broadcast_scan.h"

#if defined(BQB_PROFILE_TEST)

#if (BAP_PACS_ENABLE)
static void pts_bap_pacs_cb_bond_data(uint8_t con_lid, uint8_t char_type, uint16_t cli_cfg_bf, bool connected)
{
    if (connected == false)
    {
        return;
    }
    DEBUG_INFO(0, "%s con_lid %d char_type %d cli_cfg_bf %02x", __func__, con_lid, char_type, cli_cfg_bf);
}

static void pts_bap_pacs_cb_loc_change(uint8_t con_lid, uint8_t direction, uint32_t location_bf)
{
    DEBUG_INFO(0, "%s con_lid %d direction %d location_bf %02x", __func__, con_lid, direction, location_bf);
}

static void pts_bap_pacs_cb_cccd_written(uint8_t con_lid, uint8_t char_type)
{
    DEBUG_INFO(0, "%s con_lid %d char_type %d", __func__, con_lid, char_type);
}

static void pts_bap_pacs_cb_char_val_op(uint8_t con_lid, uint8_t char_type,
                                        pacs_char_val_op_e op, const pacs_char_val_param_t *p_param)
{
    DEBUG_INFO(0, "%s con_lid %d char_type %d op %d", __func__, con_lid, char_type, op);
}

static const bap_uc_srv_capa_evt_cb_t pacs_evt_cb =
{
    .cb_bond_data = pts_bap_pacs_cb_bond_data,
    .cb_location = pts_bap_pacs_cb_loc_change,
    .cb_cccd_written = pts_bap_pacs_cb_cccd_written,
    .cb_char_val_op = pts_bap_pacs_cb_char_val_op,
};

static int pts_bap_pacs_init(void)
{
    LOG_I("%s", __func__);

    bap_uc_srv_capa_init_cfg_t pacs_init_cfg =
    {
        .pref_mtu = 128,
        .num_sink_pac_supp = 1,
        .num_src_pac_supp = 1,
        .supp_context_bf_sink = 0x0FFF,
        .supp_context_bf_src = 0x0FFF,
        .location_bf_sink = 0x00000001 | 0x00000002,
        .location_bf_src = 0x00000001 | 0x00000002,
    };

    return bap_uc_srv_pacs_init(&pacs_init_cfg, &pacs_evt_cb);
}
#endif // BAP_PACS_ENABLE

#if (BAP_ASCS_ENABLE)
static void pts_bap_ascs_cb_bond_data(uint8_t con_lid, uint8_t char_type, uint16_t cli_cfg_bf, bool connected)
{
    DEBUG_INFO(0, "%s con_lid %d char_type %d cli_cfg_bf %02x connected %d",
               __func__, con_lid, char_type, cli_cfg_bf, connected);
}

static void pts_bap_ascs_cb_ase_codec_cfg_req(uint8_t con_lid, uint8_t ase_num,
                                              const bap_uc_srv_codec_cfg_req_t *p_req)
{
    DEBUG_INFO(0, "%s con_lid %d ase_num %d", __func__, con_lid, ase_num);

    bap_uc_srv_codec_cfg_qos_req_t *p_qos_req_param =
        (bap_uc_srv_codec_cfg_qos_req_t *)cobuf_malloc(sizeof(bap_uc_srv_codec_cfg_qos_req_t));
    if (p_qos_req_param == NULL)
    {
        DEBUG_INFO(0, "%s p_qos_req_param malloc fail", __func__);
        return;
    }

    p_qos_req_param->framing_type = 0;
    p_qos_req_param->max_trans_latency_ms = 10;
    p_qos_req_param->phy_bf = 0x02;
    p_qos_req_param->rtn = 2;
    p_qos_req_param->prefer_pd_max_us = 40000;
    p_qos_req_param->prefer_pd_min_us = 10000;
    p_qos_req_param->pres_delay_max_us = 40000;
    p_qos_req_param->pres_delay_min_us = 10000;

    for (uint8_t i = 0; i < ase_num; i++)
    {
        int ret = bap_uc_srv_configure_codec_req_upper_cfm(con_lid,
                                                           p_req[i].ase_id,
                                                           true,
                                                           ASCS_CP_RSP_CODE_REJECTED_CFG_PARAM,
                                                           ASCS_CP_REASON_APP_REJECTED,
                                                           p_qos_req_param);

        if (ret != 0)
        {
            LOG_I("bap_uc_srv_configure_codec_req_upper_cfm result=%d", ret);
        }
    }
    cobuf_free(p_qos_req_param);
}

static void pts_bap_ascs_cb_ase_enable_req(uint8_t con_lid, uint8_t ase_num,
                                           const bap_uc_srv_metadata_req_t *param)
{
    DEBUG_INFO(0, "%s con_lid %d ase_num %d", __func__, con_lid, ase_num);

    if (ase_num >= 4)
    {
        DEBUG_INFO(0, "invalid ase_num %d", ase_num);
        return;
    }

    uint8_t ase_id_list[4] = {0};

    uint8_t  i = 0;

    for (i = 0; i < ase_num; i++)
    {
        ase_id_list[i] = param[i].ase_id;
    }

    bap_uc_srv_enable_req_upper_cfm(con_lid, true, ASCS_CP_RSP_CODE_REJECTED_METADATA, 0, ase_num, ase_id_list);
}

static void pts_bap_ascs_cb_ase_update_metadata_req(uint8_t con_lid, uint8_t ase_num,
                                                    const bap_uc_srv_metadata_req_t *param)
{
    DEBUG_INFO(0, "%s con_lid %d ase_num %d", __func__, con_lid, ase_num);

    const bap_uc_srv_metadata_req_t *param_get = param;

    uint8_t ase_id_list[4] = {0};

    uint8_t  i = 0;

    for (i = 0; i < ase_num; i++)
    {
        ase_id_list[i] = param_get->ase_id;

        param_get++;
    }

    bap_uc_srv_update_metadata_req_upper_cfm(con_lid, true, 0, 0, ase_num, ase_id_list);
}

static void pts_bap_ascs_cb_ase_state_ind(uint8_t con_lid, uint8_t ase_id, uint8_t ase_state,
                                          const bap_uc_srv_qos_cfg_ind_t *p_qos_cfg_ind)
{
    DEBUG_INFO(0, "%s con_lid %d ase_id %d ase_state %d", __func__, con_lid, ase_id, ase_state);
}

static void pts_bap_ascs_cb_ase_op_local_cmp(uint8_t con_lid, uint8_t ase_id,
                                             uint8_t op_code, uint16_t status)
{
    DEBUG_INFO(0, "%s con_lid %d ase_id %d op_code %d status %d", __func__, con_lid, ase_id, op_code, status);
}

static void pts_bap_ascs_cb_cis_status_ind(enum bap_uc_srv_cis_evt cis_evt, uint8_t con_lid,
                                           uint16_t err_code, const bap_uc_srv_cis_info_t *p_cis_info)
{
    DEBUG_INFO(0, "%s con_lid %d cis_evt %d err_code %d", __func__, con_lid, cis_evt, err_code);
}

static void pts_bap_ascs_cb_cig_termianted_ind(uint8_t con_lid, uint8_t cig_id)
{
    DEBUG_INFO(0, "%s con_lid %d cig_id %d", __func__, con_lid, cig_id);
}

static void pts_bap_ascs_cb_iso_dp_state_ind(bool is_setup, uint8_t con_lid, uint8_t ase_id, uint8_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d ase_id %d err_code %d", __func__, con_lid, ase_id, err_code);
}

static void pts_bap_ascs_cb_ase_cp_rsp_sent(uint8_t con_lid, uint8_t op_code, uint8_t nb, const bap_ase_cp_rsp_t *p_cp_rsp)
{
    DEBUG_INFO(0, "%s con_lid %d op_code %d nb %d", __func__, con_lid, op_code, nb);
}

static const bap_uc_srv_ascs_evt_cb_t ascs_evt_cb =
{
    .cb_bond_data = pts_bap_ascs_cb_bond_data,
    .cb_ase_codec_cfg_req = pts_bap_ascs_cb_ase_codec_cfg_req,
    .cb_ase_enable_req = pts_bap_ascs_cb_ase_enable_req,
    .cb_ase_metadata_upd_req = pts_bap_ascs_cb_ase_update_metadata_req,
    .cb_ase_state_ind = pts_bap_ascs_cb_ase_state_ind,
    .cb_ase_op_local_cmp = pts_bap_ascs_cb_ase_op_local_cmp,
    .cb_cis_status_ind = pts_bap_ascs_cb_cis_status_ind,
    .cb_cig_term_ind = pts_bap_ascs_cb_cig_termianted_ind,
    .cb_iso_dp_status_ind = pts_bap_ascs_cb_iso_dp_state_ind,
    .cb_ase_cp_rsp_sent = pts_bap_ascs_cb_ase_cp_rsp_sent,
};

static int pts_bap_ascs_init(void)
{
    LOG_I("%s", __func__);

    bap_uc_srv_init_cfg_t ascs_init_cfg =
    {
        .pref_mtu = GAF_PREFERRED_MTU,
        .num_sink_ase_supp = 2,
        .num_src_ase_supp = 2,
        .auto_cis_disconn = false,
        .accept_qos_cis_req = true,
    };

    return bap_uc_srv_ascs_init(&ascs_init_cfg, &ascs_evt_cb);
}
#endif // BAP_ASCS_ENABLE

static const uint8_t pts_bap_lc3_codec_id[GEN_AUD_CODEC_ID_LEN] = {0x06, 0x00, 0x00, 0x00, 0x00};

#if (BAP_PACS_ENABLE)
static void pts_bap_pacs_add_pac_record(void)
{
    int ret = 0;
    /*
     * Register Sink PAC record (pac_lid=0, record_lid=0).
     * Sampling frequencies: 8 / 16 / 32 / 48 kHz — mirrors original
     * CUSTOM_CAPA_ALL_SAMPLING_FREQ_BF_SINK.
     */
    gen_aud_capa_t sink_capa;
    memset(&sink_capa, 0, sizeof(sink_capa));
    sink_capa.basic_capa_param.sampling_freq_bf =
        GEN_AUD_SAMPLING_FREQ_8000HZ_BIT  |
        GEN_AUD_SAMPLING_FREQ_16000HZ_BIT |
        GEN_AUD_SAMPLING_FREQ_24000HZ_BIT |
        GEN_AUD_SAMPLING_FREQ_32000HZ_BIT |
        GEN_AUD_SAMPLING_FREQ_48000HZ_BIT;
    sink_capa.basic_capa_param.frame_dur_bf =
        GEN_AUD_FRAME_DUR_7_5MS_BIT | GEN_AUD_FRAME_DUR_10MS_BIT;
    sink_capa.basic_capa_param.chan_cnt_bf    = 0x01; /* mono */
    sink_capa.basic_capa_param.frame_octet_min = 26;
    sink_capa.basic_capa_param.frame_octet_max = 155;
    sink_capa.basic_capa_param.max_frames_sdu  = 1;
    /* no vendor-specific additional capabilities */
    sink_capa.add_capa_param.len = 0;

    gen_aud_metadata_t sink_meta;

    memset(&sink_meta, 0, sizeof(sink_meta));
    /* Preferred Audio Context: Conversational + Media (most common PTS context) */
    sink_meta.basic_metadata.preferred_audio_context =
        GEN_AUD_CONTEXT_TYPE_CONVERSATIONAL_BIT | GEN_AUD_CONTEXT_TYPE_MEDIA_BIT;
    sink_meta.add_metadata.len = 0;

    ret = pacs_add_pac_record(0 /* pac_lid */, 0 /* record_lid */,
                              pts_bap_lc3_codec_id, &sink_capa, &sink_meta);
    if (ret != 0)
    {
        LOG_E("pts_bap_server_init: pacs_add_pac_record(sink) failed ret=%d", ret);
        return;
    }

    /*
         * Register Source PAC record (pac_lid=1, record_lid=1).
         * Sampling frequencies: 16 / 32 / 48 kHz — mirrors original
         * CUSTOM_CAPA_ALL_SAMPLING_FREQ_BF_SRC.
         */
    gen_aud_capa_t src_capa;
    memset(&src_capa, 0, sizeof(src_capa));
    src_capa.basic_capa_param.sampling_freq_bf =
        GEN_AUD_SAMPLING_FREQ_16000HZ_BIT |
        GEN_AUD_SAMPLING_FREQ_32000HZ_BIT |
        GEN_AUD_SAMPLING_FREQ_48000HZ_BIT;
    src_capa.basic_capa_param.frame_dur_bf =
        GEN_AUD_FRAME_DUR_7_5MS_BIT | GEN_AUD_FRAME_DUR_10MS_BIT;
    src_capa.basic_capa_param.chan_cnt_bf    = 0x01; /* mono */
    src_capa.basic_capa_param.frame_octet_min = 26;
    src_capa.basic_capa_param.frame_octet_max = 155;
    src_capa.basic_capa_param.max_frames_sdu  = 1;
    src_capa.add_capa_param.len = 0;

    gen_aud_metadata_t src_meta;
    memset(&src_meta, 0, sizeof(src_meta));
    src_meta.basic_metadata.preferred_audio_context =
        GEN_AUD_CONTEXT_TYPE_CONVERSATIONAL_BIT | GEN_AUD_CONTEXT_TYPE_MEDIA_BIT;
    src_meta.add_metadata.len = 0;

    /* Source PAC: pac_lid=1 (stack offsets source PACs after sink PACs) */
    ret = pacs_add_pac_record(1 /* pac_lid */, 1 /* record_lid */,
                              pts_bap_lc3_codec_id, &src_capa, &src_meta);
    if (ret != 0)
    {
        LOG_E("pts_bap_server_init: pacs_add_pac_record(src) failed ret=%d", ret);
        return;
    }

    pacs_set_ava_audio_context(GAF_INVALID_CON_LID, 0xffff, 0xffff);
}
#endif // BAP_PACS_ENABLE

#if (BAP_PACC_ENABLE)
static void pts_bap_pacc_cb_bond_data_evt(uint8_t con_lid, const bap_uc_cli_pacc_svc_info_t *param)
{
    DEBUG_INFO(0, "%s con_lid %d", __func__, con_lid);
}

static void pts_bap_pacc_cb_discovery_cmp_evt(uint8_t con_lid, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d err_code %d", __func__, con_lid, err_code);
}

static void pts_bap_pacc_cb_set_cfg_cmp_evt(uint8_t con_lid, uint8_t char_type, uint8_t pac_lid,
                                            uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d char_type %d pac_lid %d err_code %d", __func__, con_lid, char_type,
               pac_lid, err_code);
}

static void pts_bap_pacc_cb_cfg_evt(uint8_t con_lid, uint8_t char_type, uint8_t pac_lid,
                                    bool enabled, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d char_type %d pac_lid %d enable_ntf %d err_code %d", __func__, con_lid,
               char_type, pac_lid, enabled, err_code);
}

static void pts_bap_pacc_cb_ava_context_value_evt(uint8_t con_lid, uint16_t sink_ava_context,
                                                  uint16_t src_ava_context, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d sink_ava_context %d src_ava_context %d err_code %d", __func__,
               con_lid, sink_ava_context, src_ava_context, err_code);
}

static void pts_bap_pacc_cb_supp_context_value_evt(uint8_t con_lid, uint16_t sink_supp_context,
                                                   uint16_t src_supp_context, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d sink_supp_context %d src_supp_context %d err_code %d", __func__,
               con_lid, sink_supp_context, src_supp_context, err_code);
}

static uint32_t pts_dir_location_bf[2] = {0, 0};
static void pts_bap_pacc_cb_location_value_evt(uint8_t con_lid, uint8_t direction,
                                               uint32_t location_bf, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d direction %d location_bf %d err_code %d", __func__, con_lid,
               direction, location_bf, err_code);
    pts_dir_location_bf[direction] = location_bf;
}

static void pts_bap_pacc_cb_chan_type_record_value_evt(uint8_t con_lid, uint8_t num_record, uint8_t record_lid,
                                                       uint32_t channel_type, const pacs_chan_type_desc_u *p_desc, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d num_record %d record_lid %d channel_type %d err_code %d", __func__,
               con_lid, num_record, record_lid, channel_type, err_code);
}

static void pts_bap_pacc_cb_pref_aud_cfg_record_value_evt(uint8_t con_lid, uint8_t num_record, uint8_t record_lid,
                                                          uint16_t use_case_id, const pacs_pref_aud_cfg_data_set_ptr_t *p_pref_aud_cfg, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d num_record %d record_lid %d use_case_id %d err_code %d", __func__,
               con_lid, num_record, record_lid, use_case_id, err_code);

    if (err_code == BT_STS_SUCCESS && p_pref_aud_cfg != NULL)
    {
        LOG_I("pref data present bf = 0x%02x ", p_pref_aud_cfg->data_present_bits);
    }
}

static void pts_bap_pacc_cb_pac_record_value_evt(uint8_t con_lid, uint8_t direction, uint8_t pac_lid, uint8_t num_record,
                                                 uint8_t rec_lid, const pacc_pac_set_record_t *pac_record, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d direction %d pac_lid %d num_record %d rec_lid %d err_code %d", __func__,
               con_lid, direction, pac_lid, num_record, rec_lid, err_code);
}

static void pts_bap_pacc_cb_pac_v2_record_value_evt(uint8_t con_lid, uint8_t direction, uint8_t pac_lid,
                                                    uint8_t pac_set_id, uint8_t num_record, uint8_t rec_lid,
                                                    const pacc_pac_set_record_t *pac_record, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d direction %d pac_lid %d pac_set_id %d num_record %d rec_lid %d err_code %d",
               __func__, con_lid, direction, pac_lid, pac_set_id, num_record, rec_lid, err_code);
}

static void pts_bap_pacc_cb_set_location_cmp_evt(uint8_t con_lid, uint8_t direction, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d direction %d err_code %d", __func__, con_lid, direction, err_code);
}

static void pts_bap_pacc_cb_prf_status_event(uint8_t con_lid, bool is_central, gatt_prf_status_event_e event)
{
    DEBUG_INFO(0, "%s con_lid %d is_central %d event %d", __func__, con_lid, is_central, event);
    if (event == GATT_PRF_STATUS_EVENT_OPENED && is_central)
    {
        //pacc_service_discovery(con_lid);
    }
}

static const bap_uc_cli_pacc_evt_cb_t pts_pacc_evt_cb =
{
    .cb_bond_data = pts_bap_pacc_cb_bond_data_evt, // to do
    .cb_discovery_cmp = pts_bap_pacc_cb_discovery_cmp_evt, // to do
    .cb_set_cfg_cmp = pts_bap_pacc_cb_set_cfg_cmp_evt, // to do
    .cb_cfg_value = pts_bap_pacc_cb_cfg_evt, // to do
    .cb_ava_context_value = pts_bap_pacc_cb_ava_context_value_evt, // to do
    .cb_supp_context_value = pts_bap_pacc_cb_supp_context_value_evt, // to do
    .cb_location_bf_value = pts_bap_pacc_cb_location_value_evt, // to do
    .cb_chan_type_record_value = pts_bap_pacc_cb_chan_type_record_value_evt, // to do
    .cb_pref_aud_cfg_record_value = pts_bap_pacc_cb_pref_aud_cfg_record_value_evt, // to do
    .cb_pac_record_value = pts_bap_pacc_cb_pac_record_value_evt, // to do
    .cb_pac_v2_record_value = pts_bap_pacc_cb_pac_v2_record_value_evt, // to do
    .cb_set_location_cmp = pts_bap_pacc_cb_set_location_cmp_evt, // to do
    .cb_prf_status_event = pts_bap_pacc_cb_prf_status_event, // to do
};
static void pts_bap_pacc_init(void)
{
    pacc_init_cfg_t init_cfg =
    {
        .max_supp_sink_pac = 3,
        .max_supp_src_pac = 3,
    };

    bap_uc_cli_pacc_init(&init_cfg, &pts_pacc_evt_cb);
}
#endif // BAP_PACC_ENABLE

#if (BAP_ASCC_ENABLE)
static void pts_bap_ascc_cb_discovery_cmp(uint8_t con_lid, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d err_code %d", __func__, con_lid, err_code);
}

static void pts_bap_ascc_cb_bond_data(uint8_t con_lid, const bap_uc_cli_ascc_prf_svc_t *p_svc_info)
{
    DEBUG_INFO(0, "%s con_lid %d shdl %d, ehdl %d", __func__, con_lid,
               p_svc_info->svc_range.shdl, p_svc_info->svc_range.ehdl);

    // Register cp ntf
    bap_uc_cli_ascs_prepare_ase_cp(con_lid);
    // Register ase ntf
    bap_uc_cli_ascs_prepare_ase(con_lid, p_svc_info->num_sink_ase + p_svc_info->num_src_ase, false, true);
    // Read ase value for first time after discovery
    bap_uc_cli_ascs_prepare_ase(con_lid, p_svc_info->num_sink_ase + p_svc_info->num_src_ase, true, false);
}

static void pts_bap_ascc_cb_set_cfg_cmp_evt(uint8_t con_lid, uint8_t char_type, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d char_type %d err_code %d", __func__, con_lid, char_type, err_code);
}

static void pts_bap_ascc_cb_ase_err_state_ind(uint8_t con_lid, uint8_t ase_id, uint8_t ase_state,
                                              uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d ase_id %d ase_state %d err_code %d", __func__, con_lid, ase_id, ase_state, err_code);
}

static void pts_bap_ascc_cb_ase_cp_op_cmp_evt(uint8_t con_lid, uint8_t op_code, uint8_t ase_id,
                                              uint16_t err_code, uint8_t cp_rsp_code, uint8_t reason)
{
    DEBUG_INFO(0, "%s con_lid %d op_code %d ase_id %d err_code %d cp_rsp_code %d reason %d",
               __func__, con_lid, op_code, ase_id, err_code, cp_rsp_code, reason);
}

static uint32_t pts_ase_location_bf[20] = {0};
static void pts_bap_ascc_cb_ase_idle_state_ind(uint8_t con_lid, uint8_t ase_id, uint8_t direction)
{
    DEBUG_INFO(0, "%s con_lid %d ase_id %d dir %d", __func__, con_lid, ase_id, direction);
    if (ase_id >= 20)
    {
        DEBUG_INFO(0, "%s ase_id %d out of range", __func__, ase_id);
        return;
    }
    pts_ase_location_bf[ase_id] = pts_dir_location_bf[direction] ? pts_dir_location_bf[direction] : 0;
}

static bap_uc_cli_ase_qos_req_t pts_qos_req = {0};
static void pts_bap_ascc_cb_ase_codec_cfg_state_ind(uint8_t con_lid, uint8_t ase_id, uint8_t direction,
                                                    const uint8_t *codec_id,
                                                    const gen_aud_cc_ptr_t *p_codec_cfg, const bap_uc_cli_ase_qos_req_t *p_qos_req)
{
    DEBUG_INFO(0, "%s con_lid %d ase_id %d dir %d", __func__, con_lid, ase_id, direction);
    memcpy(&pts_qos_req, p_qos_req, sizeof(bap_uc_cli_ase_qos_req_t));
}

static void pts_bap_ascc_cb_ase_qos_cfg_state_ind(uint8_t con_lid, uint8_t ase_id, uint8_t cig_id,
                                                  uint8_t cis_id, const bap_uc_cli_ase_qos_cfg_t *p_qos_cfg)
{
    DEBUG_INFO(0, "%s con_lid %d ase_id %d cig_id %d cis_id %d", __func__, con_lid, ase_id, cig_id, cis_id);
}

static void pts_bap_ascc_cb_ase_state_metadata_ind(uint8_t con_lid, uint8_t ase_id,
                                                   uint8_t ase_state,
                                                   const gen_aud_metadata_t *p_metadata)
{
    DEBUG_INFO(0, "%s con_lid %d ase_id %d state %d", __func__, con_lid, ase_id, ase_state);
}

static void pts_bap_ascc_cb_cig_status_evt(uint8_t cig_evt, uint8_t grp_lid, uint8_t cig_id, uint8_t cfg_id,
                                           uint16_t err_code, const bap_uc_cli_cig_info_t *created)
{
    DEBUG_INFO(0, "%s cig_evt %d grp_lid %d cig_id %d err_code %d", __func__, cig_evt, grp_lid, cig_id, err_code);
}

static void pts_bap_ascc_cb_cis_status_evt(enum bap_uc_cli_cis_event cis_evt, uint16_t err_code,
                                           const bap_uc_cli_cis_info_t *p_cis_info)
{
    DEBUG_INFO(0, "%s cig_evt %d err_code %d", __func__, cis_evt, err_code);
}

static void pts_bap_ascc_cb_iso_dp_status_evt(bool is_setup, uint8_t con_lid, uint8_t ase_id,
                                              uint16_t err_code)
{
    DEBUG_INFO(0, "%s is_setup %d con_lid %d ase_id %d err_code %d", __func__, is_setup, con_lid, ase_id, err_code);
}

static void pts_bap_ascc_cb_prf_status_event(uint8_t con_lid, bool is_central, gatt_prf_status_event_e event)
{
    DEBUG_INFO(0, "%s con_lid %d is_central %d event %d", __func__, con_lid, is_central, event);
    if (event == GATT_PRF_STATUS_EVENT_OPENED && is_central)
    {
        // bap_uc_cli_ascs_discovery(con_lid);
    }
}

static const bap_uc_cli_ascc_evt_cb_t pts_ascc_evt_cb =
{
    .cb_discovery_cmp = pts_bap_ascc_cb_discovery_cmp,
    .cb_bond_data = pts_bap_ascc_cb_bond_data,
    .cb_set_cfg_cmp = pts_bap_ascc_cb_set_cfg_cmp_evt,
    .cb_ase_state_err = pts_bap_ascc_cb_ase_err_state_ind,
    .cb_ase_cp_op_cmp = pts_bap_ascc_cb_ase_cp_op_cmp_evt,
    .cb_ase_idle = pts_bap_ascc_cb_ase_idle_state_ind,
    .cb_ase_codec_cfg = pts_bap_ascc_cb_ase_codec_cfg_state_ind,
    .cb_ase_qos_cfg = pts_bap_ascc_cb_ase_qos_cfg_state_ind,
    .cb_ase_metadata = pts_bap_ascc_cb_ase_state_metadata_ind,
    .cb_cig_status = pts_bap_ascc_cb_cig_status_evt,
    .cb_cis_status = pts_bap_ascc_cb_cis_status_evt,
    .cb_iso_dp_status = pts_bap_ascc_cb_iso_dp_status_evt,
    .cb_prf_status_event = pts_bap_ascc_cb_prf_status_event,
};

static void pts_bap_uc_cli_init(void)
{
    bap_uc_cli_ascc_init_cfg_t ascc_init_cfg =
    {
        .pref_mtu = 128,
        .cp_write_reliable = false,
        .cis_retry_cnt = 1,
        .ase_num_supp = 10,
    };

    int ret = bap_uc_cli_ascc_init(&ascc_init_cfg, &pts_ascc_evt_cb);
    DEBUG_INFO(0, "%s %d", __func__, ret);
}
#endif // BAP_ASCC_ENABLE

#if (BAP_BROADCAST_SRC)
static uint8_t big_state = 0;

static uint8_t nb_subgrp = 0;
static uint8_t nb_stream = 0;
static uint32_t sdu_intvl = 0;
static uint16_t max_sdu_size = 0;
static uint8_t *p_broadcast_id = NULL;
static uint8_t is_encrypted = 0;
static uint8_t *p_bcast_code = NULL;
gen_aud_cc_t cc = {0};

static uint8_t pts_grp_lid = 0xff;

static uint16_t pts_bap_bc_src_configure_grp(void)
{
    uint16_t status = 0;

    uint8_t subgrp_idx = 0;
    uint8_t stream_idx = 0;

    uint8_t p_codec_id[GEN_AUD_CODEC_ID_LEN] = {0x06, 0x00, 0x00, 0x00, 0x00};

    gen_aud_metadata_t md = {0};
    gen_aud_init_metadata(&md);
    md.basic_metadata.streaming_audio_context = (1 << 2);
    md.add_metadata.len = 0;

    for (subgrp_idx = 0; subgrp_idx < nb_subgrp; subgrp_idx++)
    {
        status = bap_bc_src_set_subgrp_parameter(pts_grp_lid, subgrp_idx, p_codec_id, &cc, &md);
        if (status != 0)
        {
            DEBUG_INFO(0, "bap_bc_src_set_subgrp_parameter failed %d", status);
        }
    }

    for (stream_idx = 0; stream_idx < nb_stream; stream_idx++)
    {
        if (nb_stream > 1)
        {
            cc.basic_cc_param.audio_chan_allocation_bf = cc.basic_cc_param.audio_chan_allocation_bf &
                                                         ((stream_idx % 2) ? 0x55555555 : 0xAAAAAAAA);
        }
        status = bap_bc_src_set_stream_parameter(pts_grp_lid, stream_idx, pts_grp_lid, &cc);
        if (status != 0)
        {
            DEBUG_INFO(0, "bap_bc_src_set_stream_parameter failed %d", status);
        }
    }

    bap_bc_src_pa_param_t *p_pa_adv_param = (bap_bc_src_pa_param_t *)cobuf_malloc(sizeof(bap_bc_src_pa_param_t));
    if (p_pa_adv_param == NULL)
    {
        DEBUG_INFO(0, "%s p_pa_adv_param no resources!!", __func__);
        return BT_STS_NO_RESOURCES;
    }

    memset(p_pa_adv_param, 0, sizeof(bap_bc_src_pa_param_t));

    p_pa_adv_param->pa_interval = 80; // APP_BAP_DFT_BC_SRC_PERIODIC_INTERVAL
    p_pa_adv_param->include_tx_pwr = true;
    p_pa_adv_param->add_pa_data.len = 0;

    bap_big_param_t *p_big_param = (bap_big_param_t *)cobuf_malloc(sizeof(bap_big_param_t));
    if (p_big_param == NULL)
    {
        DEBUG_INFO(0, "%s p_big_param no resources!!", __func__);
        cobuf_free(p_pa_adv_param);
        return BT_STS_NO_RESOURCES;
    }
    memset(p_big_param, 0, sizeof(bap_big_param_t));

    p_big_param->bis_count = nb_stream;
    p_big_param->encryption = is_encrypted;
    p_big_param->framing = 0; // APP_ISO_UNFRAMED_MODE
    p_big_param->max_sdu_size = max_sdu_size;
    p_big_param->max_transport_latency_us = 40; // APP_BAP_DFT_BC_SRC_MAX_TRANS_LATENCY_MS
    p_big_param->packing = 0; // APP_ISO_PACKING_SEQUENTIAL
    p_big_param->rtn = 2; // APP_BAP_DFT_BC_SRC_RTN
    p_big_param->phy_bits = (1 << 1); // APP_PHY_2MBPS_BIT
    p_big_param->sdu_interval_us = sdu_intvl;
    p_big_param->test_bn = 0; //2; // BT_SVC_LEA_BC_SRC_BN
    p_big_param->test_irc = 0; //3; // BT_SVC_LEA_BC_SRC_IRC
    p_big_param->test_iso_interval_1_25ms = 0; // 20000; // BT_SVC_LEA_BC_SRC_ISO_INTERVAL_US
    p_big_param->test_max_pdu_size = 0; // 251; // BT_SVC_LEA_BC_SRC_PDU_MAX
    p_big_param->test_nse = 0; // 6; // BT_SVC_LEA_BC_SRC_NSE
    p_big_param->test_pto = 0; // BT_SVC_LEA_BC_SRC_PTO

    if (is_encrypted == true)
    {
        memcpy(p_big_param->broadcast_code, p_bcast_code, 16);
    }

    status = bap_bc_src_configure_group(pts_grp_lid, 10000, p_pa_adv_param, p_big_param);
    if (status != 0)
    {
        DEBUG_INFO(0, "bap_bc_src_configure_group failed %d", status);
    }

    cobuf_free(p_pa_adv_param);
    cobuf_free(p_big_param);

    return status;
}

static void pts_bap_bc_src_cb_grp_state(uint8_t grp_lid, uint8_t state)
{
    DEBUG_INFO(0, "%s grp_lid %d state %d", __func__, grp_lid, state);

    if (state == 0)
    {
        if (big_state != 0)
        {
            bap_bc_src_delete_group(grp_lid);
            big_state = 0;
            pts_grp_lid = 0xff;
        }
        else
        {
            pts_bap_bc_src_configure_grp();
        }
    }
    if (state == 1)
    {
        if (big_state == 0)
        {
            bap_bc_src_enable_group_stream(grp_lid, CO_BIT(1));
        }
        else if (big_state == 2)
        {
            bap_bc_src_disable_group_related_pa(grp_lid);
        }
        big_state = state;
    }
    if (state == 2)
    {
        big_state = state;
    }
}

static void pts_bap_bc_src_cb_big_create_state(uint8_t grp_lid, const bap_big_opened_t *p_big_info)
{
    DEBUG_INFO(0, "%s grp_lid %d err_code %d", __func__, grp_lid, p_big_info->err_code);
}

static void pts_bap_bc_src_cb_big_term(uint8_t grp_lid, uint8_t big_id, uint16_t err_code)
{
    DEBUG_INFO(0, "%s grp_lid %d big_id %d err_code %d", __func__, grp_lid, big_id, err_code);
    bap_bc_src_delete_group(grp_lid);
}

static void pts_bap_bc_src_cb_iso_dp_state(bool is_create, uint8_t grp_lid, uint8_t big_id, uint8_t bis_idx, uint16_t iso_hdl, uint16_t err_code)
{
    DEBUG_INFO(0, "%s grp_lid %d big_id %d bis_idx %d iso_hdl %d err_code %d",
               __func__, grp_lid, big_id, bis_idx, iso_hdl, err_code);
}

static const bap_bc_src_evt_cb_t pts_bap_bc_src_callback =
{
    .cb_src_grp_state = pts_bap_bc_src_cb_grp_state,
    .cb_big_create_state = pts_bap_bc_src_cb_big_create_state,
    .cb_bis_iso_dp_state = pts_bap_bc_src_cb_iso_dp_state,
    .cb_big_term = pts_bap_bc_src_cb_big_term,
};

int pts_bap_bc_src_init(void)
{
    bap_bc_src_init_cfg_t init_cfg;
    memset(&init_cfg, 0, sizeof(init_cfg));
    
    uint16_t status = bap_bc_src_init(&init_cfg, &pts_bap_bc_src_callback);

    DEBUG_INFO(0, "%s %d", __func__, status);

    return status;
}
#endif // BAP_BROADCAST_SRC

#if (BAP_BROADCAST_SINK)
static void pts_bap_bc_sink_cb_big_sync_estb(uint16_t pa_sync_hdl, uint8_t big_id, uint8_t bis_cnt, const bap_bc_sink_stream_t *p_bis_stream_info,
                                             uint16_t err_code, const bap_bis_timing_t *p_bis_timing)
{
    DEBUG_INFO(0, "%s pa_sync_hdl 0x%x, big_id %d, bis_cnt %d err_code %d", __func__, pa_sync_hdl, big_id, bis_cnt, err_code);
}

static void pts_bap_bc_sink_cb_big_sync_term(uint8_t big_id, uint16_t err_code, bap_bc_common_user_e local_term_user)
{

    DEBUG_INFO(0, "%s err_code %d big_id %d", __func__, err_code, big_id);
}

static void pts_bap_bc_sink_cb_iso_dp_state(bool is_create, uint8_t big_id, uint8_t bis_idx, uint16_t err_code)
{
    DEBUG_INFO(0, "%s is_create %d big_id %d bis_idx %d err_code %d", __func__, is_create, big_id, bis_idx, err_code);
}

static void pts_bap_bc_sink_cb_big_sync_start(uint16_t pa_sync_hdl, uint16_t err_code)
{
    DEBUG_INFO(0, "%s pa_sync_hdl %d err_code %d", __func__, pa_sync_hdl, err_code);

    if (err_code != 0)
    {
        pts_bap_bc_sink_cb_big_sync_estb(pa_sync_hdl, 0, 0, NULL, err_code, NULL);
    }
}

static const bap_bc_sink_callback_t pts_bap_bc_sink_cb =
{
    .cb_big_sync_estb = pts_bap_bc_sink_cb_big_sync_estb,
    .cb_big_sync_term = pts_bap_bc_sink_cb_big_sync_term,
    .cb_bis_iso_dp_state = pts_bap_bc_sink_cb_iso_dp_state,
    .cb_big_sync_start = pts_bap_bc_sink_cb_big_sync_start,
};

static int pts_bap_bc_sink_init(void)
{
    uint16_t status = bap_bc_sink_init();

    if (status == BT_STS_SUCCESS)
    {
        status = bap_bc_sink_callback_register(BAP_BC_COMMON_USER_APPLICATION_IMPL, &pts_bap_bc_sink_cb);
    }

    DEBUG_INFO(0, "%s %d", __func__, status);

    return status;
}
#endif // BAP_BROADCAST_SINK

#if (BAP_SCAN_DELEGATOR)
static void pts_bap_scan_deleg_cb_bond_data_hadler(uint8_t con_lid, uint8_t char_type, uint8_t cli_cfg_bf)
{
    DEBUG_INFO(0, "%s con_lid %d char_type %d cli_cfg_bf %d", __func__, con_lid, char_type, cli_cfg_bf);
}

static void pts_bap_scan_deleg_cb_remote_scan_started_hadler(uint8_t con_lid)
{
    DEBUG_INFO(0, "%s con_lid %d", __func__, con_lid);
}

static void pts_bap_scan_deleg_cb_remote_scan_stopped_hadler(uint8_t con_lid)
{
    DEBUG_INFO(0, "%s con_lid %d", __func__, con_lid);
}

static uint8_t pts_broadcast_code[16] = {0};

static void pts_bap_scan_deleg_cb_add_source_req_hadler(uint8_t con_lid, uint8_t src_id, const bap_bc_bass_src_info_req_ptr_t *p_src_info)
{
    DEBUG_INFO(0, "%s con_lid %d, src_id %d", __func__, con_lid, src_id);
    uint16_t status = bap_scan_deleg_add_source_upper_cfm(src_id, true);
    DEBUG_INFO(0, "%s status %d", __func__, status);

    memset(pts_broadcast_code, 0, 16);
}

static void pts_bap_scan_deleg_cb_get_bis_sync_pref_hadler(uint8_t con_lid, uint8_t src_id)
{
    DEBUG_INFO(0, "%s con_lid %d, src_id %d", __func__, con_lid, src_id);

    uint32_t bis_sync_pref = 1;
    uint16_t status = bap_scan_deleg_bis_sync_pref_upper_cfm(src_id, bis_sync_pref);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void pts_bap_scan_deleg_cb_modify_source_req_hadler(uint8_t con_lid, uint8_t src_id, const bap_bc_bass_src_info_req_ptr_t *p_src_info)
{
    DEBUG_INFO(0, "%s con_lid %d, src_id %d", __func__, con_lid, src_id);
}

static void pts_bap_scan_deleg_cb_remove_source_req_hadler(uint8_t con_lid, uint8_t src_id)
{
    DEBUG_INFO(0, "%s con_lid %d, src_id %d", __func__, con_lid, src_id);
    uint16_t status = bap_scan_deleg_remove_source_upper_cfm(src_id, true);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static void pts_bap_scan_deleg_cb_broadcast_coded_ind_hadler(uint8_t con_lid, uint8_t src_id, const uint8_t *p_broadcast_code, bool verified)
{
    DEBUG_INFO(0, "%s conlid %d, src_id %d, verified %d", __func__, con_lid, src_id, verified);
    if (verified == true)
    {
        memcpy(pts_broadcast_code, p_broadcast_code, 16);
    }
}

static void pts_bap_scan_deleg_cb_rx_src_info_ind(bool rx_state_ntf, uint8_t con_lid, uint8_t src_id, const bap_bc_deleg_rx_src_info_t *p_src_info)
{
    DEBUG_INFO(0, "%s rx_state_ntf %d con_lid %d src_id %d", __func__, rx_state_ntf, con_lid, src_id);
}

static void pts_bap_scan_deleg_cb_pa_sync_state(bap_bc_deleg_sync_state_e state, uint8_t src_id,
                                                uint16_t error_code, const bap_bc_deleg_sync_param_t *param_used)
{
    DEBUG_INFO(0, "%s state %d src_id %d error_code %d", __func__, state, src_id, error_code);
}

static const bap_scan_deleg_evt_cb_t pts_bap_scan_deleg_cb =
{
    .cb_bond_data = pts_bap_scan_deleg_cb_bond_data_hadler,
    .cb_remote_scan_started = pts_bap_scan_deleg_cb_remote_scan_started_hadler,
    .cb_remote_scan_stopped = pts_bap_scan_deleg_cb_remote_scan_stopped_hadler,
    .cb_add_src_req = pts_bap_scan_deleg_cb_add_source_req_hadler,
    .cb_modify_src_req = pts_bap_scan_deleg_cb_modify_source_req_hadler,
    .cb_broadcast_code_ind = pts_bap_scan_deleg_cb_broadcast_coded_ind_hadler,
    .cb_bis_sync_preferd_req = pts_bap_scan_deleg_cb_get_bis_sync_pref_hadler,
    .cb_remove_src_req = pts_bap_scan_deleg_cb_remove_source_req_hadler,
    .cb_rx_src_info_ind = pts_bap_scan_deleg_cb_rx_src_info_ind,
    .cb_pa_sync_state = pts_bap_scan_deleg_cb_pa_sync_state,
};

static int pts_bap_bc_deleg_init(void)
{
    bap_scan_deleg_init_cfg_t bap_scan_deleg_init_cfg =
    {
        .pref_mtu = GAF_PREFERRED_MTU,
        .num_rx_src_supp = 1, // APP_BAP_DFT_BC_DELEG_NB_SRCS,
        .big_sync_mse = 0, // APP_BAP_DFT_BC_DELEG_SYNC_BIG_MSE,
        .big_sync_to_10ms = 100, // APP_BAP_DFT_BC_DELEG_SYNC_BIG_TIMEOUT_10MS,
        .pa_sync_skip = 0, // APP_BAP_DFT_BC_DELEG_SKIP,
        .pa_sync_to_10ms = 300, // APP_BAP_DFT_BC_DELEG_SYNC_TO_10MS,
        .pa_sync_retry_max = 2, // APP_BAP_DFT_BC_DELEG_SYNC_PA_RETRY_CNT,
        .scan_for_pa_to_10ms = 0, // APP_BAP_DFT_BC_DELEG_TIMEOUT_S,
        .wait_past_to_10ms = 300, // APP_BAP_DFT_BC_DELEG_WAIT_PAST_TO_10MS,
    };

    uint16_t status = bap_scan_deleg_init(&bap_scan_deleg_init_cfg, &pts_bap_scan_deleg_cb);
    DEBUG_INFO(0, "%s status %d", __func__, status);
    return status;
}
#endif // BAP_SCAN_DELEGATOR

#if (BAP_BROADCAST_ASSIST)
static void pts_bap_bc_assist_cb_bond_data(uint8_t con_lid, const bap_bc_assist_prf_svc_t *p_svc_info)
{
    DEBUG_INFO(0, "%s con_lid %d", __func__, con_lid);
}

static void pts_bap_bc_assist_cb_discovery_cmp(uint8_t con_lid, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d, err_code %d", __func__, con_lid, err_code);
}

static void pts_bap_bc_assist_cb_set_cfg_cmp_evt(uint8_t con_lid, uint8_t char_type, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d, char_type %d, err_code %d", __func__, con_lid, char_type, err_code);
}

static void pts_bap_bc_assist_cb_scan_cp_err_ind(uint8_t con_lid, uint8_t src_lid, uint8_t src_id,
                                                 uint8_t op_code, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d, src_lid %d, op_code %d, err_code %d",
               __func__, con_lid, src_lid, op_code, err_code);
}

static void pts_bap_bc_assist_cb_empty_rx_state_ind(uint8_t con_lid, uint8_t src_lid)
{
    DEBUG_INFO(0, "%s con_lid %d, src_lid %d", __func__, con_lid, src_lid);
}

static void pts_bap_bc_assist_cb_rx_src_info_ind(uint8_t con_lid, uint8_t src_lid, uint8_t src_id,
                                                 const bap_bc_bass_src_info_ind_ptr_t *p_src_info)
{
    DEBUG_INFO(0, "%s con_lid %d, src_lid %d", __func__, con_lid, src_lid);
    DEBUG_INFO(0, "pa sync state %d, big encryption %d, subgrp number %d",
               p_src_info->pa_sync_state, p_src_info->big_encryption, p_src_info->sub_grp_num);

    if (p_src_info->p_subgrp_list != NULL)
    {
        DEBUG_INFO(0, "bis sync state %d", p_src_info->p_subgrp_list[0].bis_sync_req_bf);
    }
}

static uint8_t pts_bcast_code[16] = {0};
static void pts_bap_bc_assist_cb_broadcast_code_req(uint8_t con_lid, uint8_t src_lid, uint8_t src_id)
{
    DEBUG_INFO(0, "%s con_lid %d src_lid %d src_id %d", __func__, con_lid, src_lid, src_id);
    bap_bc_assist_broadcast_code_req_upper_cfm(con_lid, src_lid, pts_bcast_code);
}

static void pts_bap_bc_assist_cb_prf_status_event(uint8_t con_lid, bool is_central, gatt_prf_status_event_e event)
{
    DEBUG_INFO(0, "%s con_lid %d is_central %d event %d", __func__, con_lid, is_central, event);
}

static const bap_bc_assist_evt_cb_t pts_bap_bc_assist_cb =
{
    .cb_bond_data = pts_bap_bc_assist_cb_bond_data,
    .cb_discovery_cmp = pts_bap_bc_assist_cb_discovery_cmp,
    .cb_set_cfg_cmp = pts_bap_bc_assist_cb_set_cfg_cmp_evt,
    .cb_rx_state_empty_ind = pts_bap_bc_assist_cb_empty_rx_state_ind,
    .cb_scan_cp_err_ind = pts_bap_bc_assist_cb_scan_cp_err_ind,
    .cb_rx_src_info_ind = pts_bap_bc_assist_cb_rx_src_info_ind,
    .cb_broadcast_code_req = pts_bap_bc_assist_cb_broadcast_code_req,
    .cb_prf_status_event = pts_bap_bc_assist_cb_prf_status_event,
};

static int pts_bap_bc_assist_init(void)
{
    bap_bc_assist_init_cfg_t init_cfg =
    {
        .pref_mtu = 128, // APP_GAF_DFT_PREF_MTU
        .cp_write_reliable = 1, // APP_BAP_BC_ASSIST_WRITE_CP_RELIABLE
        .max_supp_rx_state = 1, // APP_BAP_BC_ASSIST_RX_STATE_SUPP_MAX
        .pa_sync_timeout_10ms = (1000 / 10), // APP_BAP_BC_ASSIST_PA_SYNC_TIMEOUT_MS / 10
        .scan_pa_use_filter_list = false,
        .scan_for_pa_to_10ms = 0,
    };

    uint16_t status = bap_bc_assist_init(&init_cfg, &pts_bap_bc_assist_cb);
    DEBUG_INFO(0, "%s status %d", __func__, status);
    return status;
}
#endif // BAP_BROADCAST_ASSIST

void pts_bap_service_init(void)
{
#if (BAP_PACS_ENABLE)
    pts_bap_pacs_init();
#endif // BAP_PACS_ENABLE

#if (BAP_ASCS_ENABLE)
    pts_bap_ascs_init();
#endif // BAP_ASCS_ENABLE

#if (BAP_PACS_ENABLE)
    pts_bap_pacs_add_pac_record();
#endif // BAP_PACS_ENABLE

#if (BAP_PACC_ENABLE)
    pts_bap_pacc_init();
#endif // BAP_PACC_ENABLE

#if (BAP_ASCC_ENABLE)
    pts_bap_uc_cli_init();
#endif // BAP_ASCC_ENABLE

#if (BAP_BROADCAST_SRC)
    pts_bap_bc_src_init();
#endif // BAP_BROADCAST_SRC

#if (BAP_BROADCAST_SINK)
    pts_bap_bc_sink_init();
#endif // BAP_BROADCAST_SINK

#if (BAP_SCAN_DELEGATOR)
    pts_bap_bc_deleg_init();
#endif // BAP_SCAN_DELEGATOR

#if (BAP_BROADCAST_ASSIST)
    pts_bap_bc_assist_init();
#endif // BAP_BROADCAST_ASSIST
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

#if (BAP_ASCS_ENABLE)
static void pts_bap_start_uc_srv_ase_operation(const char *param, uint32_t param_len)
{
    if (param != NULL)
    {
        uint8_t op_code_ase_lid_list[2] = {0};

        pts_str_to_hex(param, op_code_ase_lid_list, 2 * sizeof(uint8_t));

        if (op_code_ase_lid_list[0] == ASCS_OPCODE_DISABLE)
        {
            bap_uc_srv_disable_ase_local(0, op_code_ase_lid_list[1]);
        }
        else if (op_code_ase_lid_list[0] == ASCS_OPCODE_RELEASE)
        {
            bap_uc_srv_release_ase_local(0, op_code_ase_lid_list[1]);
        }
        else if (op_code_ase_lid_list[0] == ASCS_OPCODE_CFG_CODEC)
        {
            gen_aud_cc_t codec_cfg =
            {
                {
                    .audio_chan_allocation_bf = 0x01,
                    .frame_octets = 40,
                    .sampling_freq = 8,
                    .frame_dur = 0x01,
                    .frame_blocks_per_sdu = 0x01,
                },
                {
                    .len = 0,
                },
            };

            bap_uc_srv_codec_cfg_qos_req_t *qos_param =
                (bap_uc_srv_codec_cfg_qos_req_t *)cobuf_malloc(sizeof(bap_uc_srv_codec_cfg_qos_req_t));

            if (qos_param == NULL)
            {
                LOG_D("%s no resources", __func__);
                return;
            }

            qos_param->framing_type = 0;
            qos_param->max_trans_latency_ms = 10;
            qos_param->phy_bf = 0x2;
            qos_param->rtn = 2;
            qos_param->prefer_pd_max_us = 40000;
            qos_param->prefer_pd_min_us = 10000;
            qos_param->pres_delay_max_us = 40000;
            qos_param->pres_delay_min_us = 10000;

            uint8_t codec_id[5] = {0x06, 0x00, 0x00, 0x00, 0x00};

            bap_uc_srv_configure_codec_ase_local(0, op_code_ase_lid_list[1], codec_id, &codec_cfg, qos_param);
        }
        else
        {
            DEBUG_INFO(1, "OPCODE 0%d: DISABLE 05, RELEASE 08", op_code_ase_lid_list[0]);
            DEBUG_INFO(1, "eg. [AOB,uc_srv_ase_op|0501], will disable ase_lid = 1");
        }
    }
}
#endif // BAP_ASCS_ENABLE

#if (BAP_PACS_ENABLE)
static void pts_bap_pacs_set_location(const char *param, uint32_t param_len)
{
    uint32_t location_bf = 0;

    pts_str_to_hex(param, (uint8_t *)&location_bf, sizeof(location_bf));

    bap_uc_srv_set_audio_location(BAP_DIRECTION_SINK, location_bf);
    bap_uc_srv_set_audio_location(BAP_DIRECTION_SRC, location_bf);
}

static void pts_bap_pacs_set_local_ava_audio_context(const char *param, uint32_t param_len)
{
    uint8_t param_hex[5] = {0};
    //uint8_t  con_lid             1
    //uint16_t context_bf_ava_sink 2
    //uint16_t context_bf_ava_sr   2

    pts_str_to_hex(param, (uint8_t *)&param_hex, sizeof(param_hex));

    uint8_t con_lid = param_hex[0];
    uint16_t sink_ava_aud_context_bf = param_hex[1] | (param_hex[2] << 8);
    uint16_t src_ava_aud_context_bf = param_hex[3] | (param_hex[4] << 8);

    bap_uc_srv_set_ava_audio_context(con_lid, sink_ava_aud_context_bf, src_ava_aud_context_bf);
}
#endif // BAP_PACS_ENABLE

#if (BAP_PACC_ENABLE)
static void pts_bap_pacc_service_discovery(const char *param, uint32_t param_len)
{
    uint8_t param_hex[1] = {0};
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    memset(pts_dir_location_bf, 0, sizeof(pts_dir_location_bf));

    pacc_service_discovery(param_hex[0]);
}
static void pts_bap_start_pacc_set_audio_location(const char *param, uint32_t param_len)
{
    uint32_t location_bf = 0;
    pts_str_to_hex(param, (uint8_t *)&location_bf, sizeof(location_bf));
    bap_uc_cli_write_audio_location(0, BAP_DIRECTION_SINK, location_bf);
    bap_uc_cli_write_audio_location(0, BAP_DIRECTION_SRC, location_bf);
}
#endif // BAP_PACC_ENABLE

#if (BAP_SCAN_DELEGATOR)
static void pts_bap_start_deleg_add_source(const char *param, uint32_t param_len)
{
    uint8_t param_hex[sizeof(bap_bc_pa_addr_t) + 12] = {0};
    pts_str_to_hex(param, (uint8_t *)&param_hex, sizeof(param_hex));

    bap_bc_pa_addr_t pa_addr = *(bap_bc_pa_addr_t *)param_hex;

    uint8_t *bc_id = (uint8_t *)&param_hex[sizeof(bap_bc_pa_addr_t)];

    uint8_t nb_subgroups = param_hex[sizeof(bap_bc_pa_addr_t) + 3];

    uint8_t *add_metadata = NULL;

    uint8_t add_metadata_len = 0;

    uint16_t streaming_context_bf = *(uint16_t *)&param_hex[sizeof(bap_bc_pa_addr_t) + 4];

    uint32_t bis_sync_bf_deprecated = *(uint32_t *)&param_hex[sizeof(bap_bc_pa_addr_t) + 6];

    bap_bc_sub_grp_t *p_sub_grp = (bap_bc_sub_grp_t *)cobuf_malloc(sizeof(bap_bc_sub_grp_t) * nb_subgroups);
    if (p_sub_grp == NULL)
    {
        DEBUG_INFO(0, "%s no resources", __func__);
        return;
    }
    memset(p_sub_grp, 0, sizeof(bap_bc_sub_grp_t) * nb_subgroups);

    uint8_t i = 0;
    for (i = 0; i < nb_subgroups; i++)
    {
        p_sub_grp[i].p_metadata = (gen_aud_metadata_t *)cobuf_malloc(sizeof(gen_aud_metadata_t) + add_metadata_len);

        if (p_sub_grp[i].p_metadata == NULL)
        {
            DEBUG_INFO(0, "%s no resources", __func__);
            for (; i >= 1; i--)
            {
                cobuf_free(p_sub_grp[i-1].p_metadata);
            }
            cobuf_free(p_sub_grp);
            return;
        }

        memset(p_sub_grp[i].p_metadata, 0, sizeof(gen_aud_metadata_t) + add_metadata_len);

        gen_aud_init_metadata(p_sub_grp[i].p_metadata);

        p_sub_grp[i].p_metadata->basic_metadata.streaming_audio_context = streaming_context_bf;

        if (add_metadata != NULL)
        {
            p_sub_grp[i].p_metadata->add_metadata.len = add_metadata_len;
            memcpy(p_sub_grp[i].p_metadata->add_metadata.data, add_metadata, add_metadata_len);
        }

        p_sub_grp[i].bis_sync_req_bf = bis_sync_bf_deprecated;
    }

    bap_scan_deleg_add_source(&pa_addr, bc_id, true, nb_subgroups, p_sub_grp);

    for (i = 0; i < nb_subgroups; i++)
    {
        if (p_sub_grp[i].p_metadata != NULL)
        {
            cobuf_free(p_sub_grp[i].p_metadata);
        }
    }

    cobuf_free(p_sub_grp);
}
#endif // BAP_SCAN_DELEGATOR

#if (BAP_ASCC_ENABLE)
static void pts_bap_uc_cli_ascs_discovery(const char *param, uint32_t param_len)
{
    uint8_t param_hex[1] = {0};
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    memset(pts_ase_location_bf, 0, sizeof(pts_ase_location_bf));

    bap_uc_cli_ascs_discovery(param_hex[0]);
}

static bap_cig_param_t pts_cig_param = {0};
static bap_cis_config_t pts_cis_param = {0};
static gen_aud_cc_t *pts_codec_cfg = NULL;
static uint8_t pts_iso_framing = 0;
static void pts_bap_start_uc_cli_cfg_codec(const char *param, uint32_t param_len)
{
    uint8_t param_hex[20] = {0};
    /*
     * param_hex[0] = ase_id
     * param_hex[1] = cis_id
     * param_hex[2] = cis_timing
     * param_hex[3] = fs 03_16k 06_32k 07_44.1k 08_48k
     * param_hex[4] = fram_dur 00_7.5ms 01_10ms
     * param_hex[5,6] = octs
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    if (param_hex[2] == 0)
    {
        // dft_cis_timing
        pts_cig_param.sdu_interval_c2p_us = 10000;
        pts_cig_param.sdu_interval_p2c_us = 10000;
        pts_cig_param.test_ft_c2p = 4;
        pts_cig_param.test_ft_p2c = 4;
        pts_cig_param.test_iso_interval_1_25ms = 8;

        pts_iso_framing = 0;
    }
    else if (param_hex[2] == 1)
    {
        // dft_cis_timing_7_5ms
        pts_cig_param.sdu_interval_c2p_us = 7500;
        pts_cig_param.sdu_interval_p2c_us = 7500;
        pts_cig_param.test_ft_c2p = 4;
        pts_cig_param.test_ft_p2c = 4;
        pts_cig_param.test_iso_interval_1_25ms = 6;

        pts_iso_framing = 0;
    }
    else if (param_hex[2] == 2)
    {
        // dft_cis_timing_10884us
        pts_cig_param.sdu_interval_c2p_us = 10884;
        pts_cig_param.sdu_interval_p2c_us = 10884;
        pts_cig_param.test_ft_c2p = 4;
        pts_cig_param.test_ft_p2c = 4;
        pts_cig_param.test_iso_interval_1_25ms = 8;

        pts_iso_framing = 1;
    }
    else if (param_hex[2] == 3)
    {
        // dft_cis_timing_8163us
        pts_cig_param.sdu_interval_c2p_us = 8163;
        pts_cig_param.sdu_interval_p2c_us = 8163;
        pts_cig_param.test_ft_c2p = 4;
        pts_cig_param.test_ft_p2c = 4;
        pts_cig_param.test_iso_interval_1_25ms = 8;

        pts_iso_framing = 1;
    }

    if (pts_codec_cfg == NULL)
    {
        pts_codec_cfg = (gen_aud_cc_t *)cobuf_malloc(sizeof(gen_aud_cc_t) + 6);
        if (pts_codec_cfg == NULL)
        {
            return;
        }
        memset(pts_codec_cfg, 0, sizeof(gen_aud_cc_t) + 6);
    }

    pts_codec_cfg->basic_cc_param.sampling_freq = param_hex[3];
    pts_codec_cfg->basic_cc_param.frame_dur = param_hex[4];
    pts_codec_cfg->basic_cc_param.frame_octets = *(uint16_t *)&param_hex[5];
    pts_codec_cfg->add_cc_param.len = 0;

    if (pts_ase_location_bf[param_hex[0]] != 0)
    {
        pts_codec_cfg->add_cc_param.len = 6;
        pts_codec_cfg->add_cc_param.data[0] = 0x05;
        pts_codec_cfg->add_cc_param.data[1] = 0x03;
        if (pts_ase_location_bf[param_hex[0]] > 3)
        {
            pts_codec_cfg->add_cc_param.data[2] = 0x03;
            pts_codec_cfg->add_cc_param.data[3] = 0x00;
            pts_codec_cfg->add_cc_param.data[4] = 0x00;
            pts_codec_cfg->add_cc_param.data[5] = 0x00;
        }
        else
        {
            memcpy(&pts_codec_cfg->add_cc_param.data[2], &pts_ase_location_bf[param_hex[0]], 4);
        }
    }

    bap_uc_cli_ase_op_param_t op_param = {0};
    op_param.con_lid = 0;
    op_param.ase_id = param_hex[0];
    op_param.cfg_codec.tgt_latency = 1;
    op_param.cfg_codec.tgt_phy = ((1 << 0) | (1 << 1) | (1 << 2));
    memcpy(op_param.cfg_codec.codec_id, pts_bap_lc3_codec_id, GEN_AUD_CODEC_ID_LEN);
    op_param.cfg_codec.p_codec_cfg = pts_codec_cfg;

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_CFG_CODEC, 1, &op_param);
    DEBUG_INFO(0, "%s status %d", __func__, status);
}

static int pts_bap_uc_cli_link_create_group_req(uint8_t grp_lid)
{
    bap_cig_param_t cig_param =
    {
        .framing = pts_iso_framing, // 00_Unframed 01_framed
        .max_transport_latency_c2p_ms = pts_qos_req.max_trans_latency_ms,
        .max_transport_latency_p2c_ms = pts_qos_req.max_trans_latency_ms,
        .packing = 0, // Sequential stream packing
        .sdu_interval_c2p_us = pts_cig_param.sdu_interval_c2p_us,
        .sdu_interval_p2c_us = pts_cig_param.sdu_interval_p2c_us,
        .worst_case_sca = 4, // APP_BAP_DFT_ASCC_SCA
        .test_iso_interval_1_25ms = 0,
        /// IPU features
        .anchor_upd_buffer_time_us = 0,
    };

    if (pts_cig_param.test_iso_interval_1_25ms != 0)
    {
        cig_param.test_iso_interval_1_25ms = pts_cig_param.test_iso_interval_1_25ms;
        cig_param.test_ft_c2p = pts_cig_param.test_ft_c2p;
        cig_param.test_ft_p2c = pts_cig_param.test_ft_p2c;
    }
    
    pts_cis_param.max_sdu_c2p = 0x0050;
    pts_cis_param.max_sdu_p2c = 0x0050;
    pts_cis_param.test_max_pdu_c2p = 0x0050;
    pts_cis_param.test_max_pdu_p2c = 0x0050;
    pts_cis_param.phy_bits_c2p = 0x02;
    pts_cis_param.phy_bits_p2c = 0x02;
    pts_cis_param.test_bn_c2p = 1;
    pts_cis_param.test_bn_p2c = 1;
    pts_cis_param.test_nse = 2;

    bap_cis_param_t cis_param[2] = {0};

    uint8_t i = 0;

    for (i = 0; i < 2; i++)
    {
        cis_param[i].cfg = (bap_cis_config_t *)&pts_cis_param;
    }

    uint16_t status = bap_uc_cli_set_uc_group_parameter(grp_lid, 2, &cig_param, cis_param);
    DEBUG_INFO(0, "%s %d", __func__, status);
    return status;
}

static uint16_t pts_bap_uc_cli_configure_qos(uint8_t ase_lid, uint8_t grp_lid, uint8_t cis_id, uint16_t max_size)
{
    if (pts_codec_cfg == NULL)
    {
        DEBUG_INFO(0, "pts_codec_cfg is NULL");
        return BT_STS_INVALID_PARM;
    }
    bap_uc_cli_ase_op_param_t p_param = {0};

    p_param.con_lid = 0;
    p_param.ase_id = ase_lid;
    p_param.cfg_qos.grp_lid = grp_lid;
    p_param.cfg_qos.cis_id = cis_id;
    p_param.cfg_qos.qos_cfg_param.framing = pts_iso_framing;
    p_param.cfg_qos.qos_cfg_param.max_sdu_size = pts_codec_cfg->basic_cc_param.frame_octets * 2;
    p_param.cfg_qos.qos_cfg_param.phy_bf = CO_BIT(2 - 1);
    p_param.cfg_qos.qos_cfg_param.coded_rates_bf = 2; // LE HDT PHY HDT3
    p_param.cfg_qos.qos_cfg_param.hdt_rates_bf = 2; // LE HDT PHY HDT3
    p_param.cfg_qos.qos_cfg_param.hdt_mic_length = GAP_MIC_LEN_128BITS;
    p_param.cfg_qos.qos_cfg_param.hdt_pkt_fmt = 0;
    p_param.cfg_qos.qos_cfg_param.pres_delay = pts_qos_req.pres_delay_min_us;
    p_param.cfg_qos.qos_cfg_param.rtn = pts_qos_req.pref_rtn;

    p_param.cfg_qos.qos_cfg_param.max_trans_latency = pts_qos_req.max_trans_latency_ms;
    p_param.cfg_qos.qos_cfg_param.sdu_interval = pts_cig_param.sdu_interval_c2p_us;

    p_param.cfg_qos.qos_cfg_param.max_trans_latency = pts_qos_req.max_trans_latency_ms;
    p_param.cfg_qos.qos_cfg_param.sdu_interval = pts_cig_param.sdu_interval_c2p_us;

    if (pts_cig_param.test_iso_interval_1_25ms != 0)
    {
        uint32_t max_pdu_size = (uint32_t)(((float)(pts_codec_cfg->basic_cc_param.frame_octets * 2 * 1250) / \
                                            p_param.cfg_qos.qos_cfg_param.sdu_interval) *\
                                           (pts_cig_param.test_iso_interval_1_25ms) / pts_cis_param.test_bn_c2p + 0.5f);

        LOG_I("pts_bap uc cli config qos calculated max PDU size: %d", max_pdu_size);

        p_param.cfg_qos.cis_test_param.bn = pts_cis_param.test_bn_c2p;
        p_param.cfg_qos.cis_test_param.max_pdu_size = max_pdu_size;
        p_param.cfg_qos.cis_test_param.nse = pts_cis_param.test_nse;
    }

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_CFG_QOS, 1, &p_param);
    DEBUG_INFO(0, "%s %d", __func__, status);
    return status;
}

static void pts_bap_start_uc_cli_cfg_qos(const char *param, uint32_t param_len)
{
    /*
     * param_hex[0] = ase_id
     * param_hex[1] = grp_lid
     * param_hex[2] = cis_id
     */

    uint8_t param_hex[3] = {0};

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    pts_bap_uc_cli_link_create_group_req(param_hex[1]);

    pts_bap_uc_cli_configure_qos(param_hex[0], param_hex[1], param_hex[2], 0);

    cobuf_free(pts_codec_cfg);
    pts_codec_cfg = NULL;
}

static int pts_bap_uc_cli_enable(uint8_t ase_lid, uint16_t context_bf,
                                 uint8_t add_metadata_len, const uint8_t *p_add_metadata)
{
    gen_aud_metadata_t *p_md = NULL;

    bap_uc_cli_ase_op_param_t *p_ase_enable_param = NULL;

    uint16_t param_len = sizeof(bap_uc_cli_ase_op_param_t) + sizeof(gen_aud_metadata_t);

    if (add_metadata_len && p_add_metadata)
    {
        param_len += add_metadata_len;
    }

    p_ase_enable_param = (bap_uc_cli_ase_op_param_t *)cobuf_malloc(param_len);
    if (p_ase_enable_param == NULL)
    {
        return BT_STS_NO_RESOURCES;
    }

    p_md = (gen_aud_metadata_t *)(p_ase_enable_param + 1);

    p_ase_enable_param->enable.p_metadata = p_md;

    gen_aud_init_metadata(p_md);

    p_md->basic_metadata.streaming_audio_context = context_bf;
    p_md->add_metadata.len = 0;

    if (param_len != sizeof(bap_uc_cli_ase_op_param_t))
    {
        memcpy(p_md->add_metadata.data, p_add_metadata, add_metadata_len);
        p_md->add_metadata.len = add_metadata_len;
    }

    p_ase_enable_param->con_lid = 0;
    p_ase_enable_param->ase_id = ase_lid;

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_ENABLE, 1, p_ase_enable_param);
    cobuf_free(p_ase_enable_param);
    DEBUG_INFO(0, "%s %d", __func__, status);
    return status;
}

static void pts_bap_start_uc_cli_enable(const char *param, uint32_t param_len)
{
    /*
     * param_hex[0] = ase_id
     * param_hex[1,2] = stream_context_bf
     * param_hex[3] = add_metadata_len
     * param_hex[4,...] = add_metadata_data
     */
    uint8_t param_hex[10] = {0};
    uint8_t ccid_list[10] = {0};
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    if (param_hex[3] > 6)
    {
        DEBUG_INFO(0, "add_metadata_len too large");
        return;
    }

    memcpy(&ccid_list[2], &param_hex[4], param_hex[3]);
    ccid_list[0] = param_hex[3] + 1;
    ccid_list[1] = 5; //APP_GAF_BAP_METADATA_TYPE_CCID_LIST

    pts_bap_uc_cli_enable(param_hex[0], *(uint16_t *)&param_hex[1], ccid_list[0] + 1, ccid_list);
}

static void pts_bap_start_uc_cli_mult_enable(const char *param, uint32_t param_len)
{
    /*
     * param_hex[0] = ase_num
     * param_hex[1, ase_num] = ase_id
     * param_hex[ase_num+1, ase_num+2] = stream_context_bf
     * param_hex[ase_num+3] = add_metadata_len
     * param_hex[ase_num+4,...] = add_metadata_data
     */
    uint8_t param_hex[20] = {0};
    uint8_t ccid_list[10] = {0};
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint8_t ase_num = param_hex[0];
    uint16_t context_bf = *(uint16_t *)&param_hex[ase_num + 1];

    memcpy(&ccid_list[2], &param_hex[ase_num + 4], param_hex[ase_num + 3]);
    ccid_list[0] = param_hex[ase_num + 3] + 1;
    ccid_list[1] = 5; //APP_GAF_BAP_METADATA_TYPE_CCID_LIST

    uint8_t add_metadata_len = ccid_list[0] + 1;
    uint8_t *p_add_metadata = ccid_list;

    gen_aud_metadata_t *p_md = NULL;
    bap_uc_cli_ase_op_param_t *p_ase_enable_param = NULL;

    uint16_t md_len = sizeof(gen_aud_metadata_t);
    if (add_metadata_len && p_add_metadata)
    {
        md_len += add_metadata_len;
    }

    uint16_t total_len = sizeof(bap_uc_cli_ase_op_param_t) * ase_num + md_len * ase_num;

    p_ase_enable_param = (bap_uc_cli_ase_op_param_t *)cobuf_malloc(total_len);
    if (p_ase_enable_param == NULL)
    {
        DEBUG_INFO(0, "%s p_ase_enable_param malloc fail", __func__);
        return;
    }

    uint8_t *p_md_base = (uint8_t *)(p_ase_enable_param + ase_num);

    for (uint8_t i = 0; i < ase_num; i++)
    {
        p_md = (gen_aud_metadata_t *)(p_md_base + md_len * i);

        gen_aud_init_metadata(p_md);
        p_md->basic_metadata.streaming_audio_context = context_bf;
        p_md->add_metadata.len = 0;

        if (add_metadata_len && p_add_metadata)
        {
            memcpy(p_md->add_metadata.data, p_add_metadata, add_metadata_len);
            p_md->add_metadata.len = add_metadata_len;
        }

        p_ase_enable_param[i].enable.p_metadata = p_md;
        p_ase_enable_param[i].con_lid = 0;
        p_ase_enable_param[i].ase_id = param_hex[1 + i];
    }

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_ENABLE, ase_num, p_ase_enable_param);
    cobuf_free(p_ase_enable_param);
    DEBUG_INFO(0, "%s %d", __func__, status);
    return;
}

static void pts_bap_start_uc_cli_disable(const char *param, uint32_t param_len)
{
    uint8_t param_hex[1] = {0};

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    bap_uc_cli_ase_op_param_t ase_disable_param =
    {
        .con_lid = 0,
        .ase_id = param_hex[0],
    };

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_DISABLE, 1, &ase_disable_param);
    DEBUG_INFO(0, "%s %d", __func__, status);
}

static void pts_bap_start_uc_cli_release(const char *param, uint32_t param_len)
{
    uint8_t param_hex[1] = {0};

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    bap_uc_cli_ase_op_param_t ase_release_param =
    {
        .con_lid = 0,
        .ase_id = param_hex[0],
    };

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_RELEASE, 1, &ase_release_param);
    DEBUG_INFO(0, "%s %d", __func__, status);
}

static void pts_bap_start_uc_cli_upd_md(const char *param, uint32_t param_len)
{
    uint8_t param_hex[10] = {0};

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    bap_uc_cli_ase_op_param_t *p_ase_upd_md_param = (bap_uc_cli_ase_op_param_t *)cobuf_malloc(
                                                        sizeof(bap_uc_cli_ase_op_param_t) +
                                                        sizeof(gen_aud_metadata_t) + param_hex[3]);

    if (p_ase_upd_md_param == NULL)
    {
        DEBUG_INFO(0, "%s %d", __func__, BT_STS_NO_RESOURCES);
        return;
    }

    gen_aud_metadata_t *p_md = (gen_aud_metadata_t *)(p_ase_upd_md_param + 1);

    p_ase_upd_md_param->update_metadata.p_metadata = p_md;

    gen_aud_init_metadata(p_md);

    p_ase_upd_md_param->con_lid = 0;
    p_ase_upd_md_param->ase_id = param_hex[0];

    p_md->basic_metadata.streaming_audio_context = *(uint16_t *)&param_hex[1];
    p_md->add_metadata.len = param_hex[3];
    memcpy(&p_md->add_metadata.data[0], &param_hex[4], param_hex[3]);

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_UPDATE_METADATA, 1, p_ase_upd_md_param);

    cobuf_free(p_ase_upd_md_param);

    DEBUG_INFO(0, "%s %d", __func__, status);
}
#endif // BAP_ASCC_ENABLE

#if (BAP_BROADCAST_SRC)
static void pts_bap_start_bis_src_grp(const char *param, uint32_t param_len)
{
    /*02021027000028000200000028000301010001000000*/
    /*
    uint8_t nb_subgrp;1
    uint8_t nb_stream;1
    uint32_t sdu_intvl;4
    uint16_t max_sdu_size;2
    uint32_t location_bf;4
    uint16_t frame_octet;2
    uint8_t sampling_freq;1
    uint8_t frame_dur;1
    uint8_t frames_sdu;1
    p_cfg->add_cfg.len;1
    */
    // Total:18
    /*
    uint8_t bc_id[3];3
    bool encrypt;1
    uint8_t bcast_code[16];16
    */
    // Total:20

    //Total:20+18 = 38
    uint8_t param_hex[38] = {0};
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = 0;

    nb_subgrp = param_hex[0];
    nb_stream = param_hex[1];
    sdu_intvl = *(uint32_t *)&param_hex[2];
    max_sdu_size = *(uint16_t *)&param_hex[6];
    memcpy(&cc, (gen_aud_cc_t *)&param_hex[8], sizeof(gen_aud_cc_t));
    cc.add_cc_param.len = 0;
    p_broadcast_id = &param_hex[18];
    is_encrypted = param_hex[21];
    p_bcast_code = &param_hex[22];

    pbp_broadcast_name_ptr_t pba_name = {0};
    pba_name.name_length = sizeof("bis_adv_test");
    pba_name.p_name = (uint8_t *)("bis_adv_test");

    pbp_pba_info_t *p_pba_info = (pbp_pba_info_t *)cobuf_malloc(sizeof(pbp_pba_info_t));
    if (p_pba_info == NULL)
    {
        DEBUG_INFO(0, "p_pba_info malloc fail");
        return;
    }

    gen_aud_var_info_t *p_ext_add_adv_data = (gen_aud_var_info_t *)cobuf_malloc(sizeof(gen_aud_var_info_t));
    if (p_ext_add_adv_data == NULL)
    {
        DEBUG_INFO(0, "p_ext_add_adv_data malloc fail");
        cobuf_free(p_pba_info);
        return;
    }
    gap_adv_param_t *p_ext_adv_param = (gap_adv_param_t *)cobuf_malloc(sizeof(gap_adv_param_t));
    if (p_ext_adv_param == NULL)
    {
        DEBUG_INFO(0, "p_ext_adv_param malloc fail");
        cobuf_free(p_pba_info);
        cobuf_free(p_ext_add_adv_data);
        return;

    }

    memset(p_pba_info, 0, sizeof(pbp_pba_info_t));

    p_pba_info->pba_features = PBA_FEAT_STAND_QUAL_AUD_CFG_PRESENT_BIT | PBA_FEAT_HIGH_QUAL_AUD_CFG_PRESENT_BIT;
    if (is_encrypted)
    {
        p_pba_info->pba_features |= PBA_FEAT_BC_STREAMS_ENCRYPTED_BIT;
    }
    gen_aud_init_metadata(&p_pba_info->metadata);

    memset(p_ext_adv_param, 0, sizeof(gap_adv_param_t));

    p_ext_adv_param->adv_channel_map = 0x07; // ADV_ALL_CHNLS_EN
    p_ext_adv_param->has_custom_adv_timing = true;
    p_ext_adv_param->start_bg_advertising = true;
    p_ext_adv_param->adv_timing.min_adv_bg_interval_slot = 256; // APP_BAP_DFT_BC_SRC_ADV_INTERVAL
    p_ext_adv_param->adv_timing.max_adv_bg_interval_slot = 256; // APP_BAP_DFT_BC_SRC_ADV_INTERVAL
    p_ext_adv_param->primary_adv_phy = (1 << 0); // APP_PHY_1MBPS_BIT
    p_ext_adv_param->secondary_adv_phy = (1 << 1); // APP_PHY_2MBPS_BIT

    memset(p_ext_add_adv_data, 0, sizeof(gen_aud_var_info_t));
    p_ext_add_adv_data->len = 0;

    status = bap_bc_src_create_group(p_broadcast_id, nb_subgrp, nb_stream, &pba_name,
                                     p_pba_info, p_ext_adv_param, p_ext_add_adv_data, &pts_grp_lid);
    if (status != 0)
    {
        DEBUG_INFO(0, "bap_bc_src_create_group failed %d", status);
    }

    cobuf_free(p_ext_add_adv_data);
    cobuf_free(p_ext_adv_param);
    cobuf_free(p_pba_info);
}

static void pts_bap_update_subgrp_metadata(const char *param, uint32_t param_len)
{
    uint8_t param_hex[8] = {0};
    /*
     * param_hex[0] : sgrp_lid
     * param_hex[1,2] : streaming_audio_context
     * param_hex[3] : add_metadata.len
     * param_hex[4...] : add_metadata.data
     */

    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    gen_aud_metadata_t *p_md_update = (gen_aud_metadata_t *)
                                      cobuf_malloc(param_hex[3] + sizeof(gen_aud_metadata_t));

    if (p_md_update == NULL)
    {
        DEBUG_INFO(0, "%s p_md_update no resources", __func__);
        return;
    }

    gen_aud_init_metadata(p_md_update);

    p_md_update->basic_metadata.streaming_audio_context = *(uint16_t *)&param_hex[1];
    p_md_update->add_metadata.len = param_hex[3];
    memcpy(p_md_update->add_metadata.data, &param_hex[4], param_hex[3]);

    uint16_t status = bap_bc_src_update_group_metadata(0, param_hex[0], p_md_update);
    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }

    cobuf_free(p_md_update);
}

static void pts_bap_stop_bis_src_grp(const char *param, uint32_t param_len)
{
    uint16_t status = 0;
    if (big_state == 2)
    {
        status = bap_bc_src_disable_group_stream(pts_grp_lid, CO_BIT(1));
    }
    else if (big_state == 1)
    {
        status = bap_bc_src_release_group(pts_grp_lid);
    }

    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }
}

static void pts_bap_stop_bis_src_streaming(const char *param, uint32_t param_len)
{
    // stop audio straming, then disable src
    uint16_t status = bap_bc_src_disable_group_stream(pts_grp_lid, CO_BIT(1));
    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }
}
#endif // BAP_BROADCAST_SRC

#if (BAP_BROADCAST_ASSIST)
static void pts_bap_bc_assist_bass_discovery(const char *param, uint32_t param_len)
{
    uint8_t param_hex[1] = {0}; // con_lid
    pts_str_to_hex(param, param_hex, sizeof(param_hex));
    bap_bc_assist_bass_discovery(param_hex[0]);
}

static void pts_bap_start_assist_add_source(const char *param, uint32_t param_len)
{
    uint8_t param_hex[17] = {0};
    /*
     * BT_HOST:bc_assist_add_src|6466666666840001010000020101000000
     * param_hex[0,5] 646666666684 bd addr
     * param_hex[6] 00 addr type
     * param_hex[7] 01 adv sid
     * param_hex[8,10] 010000 broadcast ID
     * param_hex[11] 02 pa sync with no past
     * param_hex[12] 01 nbsubgrp
     * param_hex[13,16] 01000000 bis sync bf
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    bap_bc_sub_grp_t *p_sub_grp = (bap_bc_sub_grp_t *)cobuf_malloc(sizeof(bap_bc_sub_grp_t) * param_hex[12]);

    if (p_sub_grp == NULL)
    {
        DEBUG_INFO(0, "%s p_sub_grp no resources", __func__);
        return;
    }

    memset(p_sub_grp, 0, sizeof(bap_bc_sub_grp_t) * param_hex[12]);

    uint8_t subgrp_id = 0;

    for (subgrp_id = 0; subgrp_id < param_hex[12]; subgrp_id++)
    {
        p_sub_grp[subgrp_id].bis_sync_req_bf = *(uint32_t *)&param_hex[13];
        p_sub_grp[subgrp_id].p_metadata = NULL;
    }

    bap_bc_pa_addr_t pa_addr =
    {
        .adv_sid = param_hex[7],
        .adv_addr.addr_type = param_hex[6],
    };

    memcpy(pa_addr.adv_addr.addr, param_hex, sizeof(pa_addr.adv_addr.addr));

    bap_bc_bass_src_info_req_ptr_t src_info =
    {
        .p_broadcast_id = &param_hex[8],
        .pa_sync_req = param_hex[11],
        .pa_interval = 80, // APP_BAP_DFT_BC_SRC_PERIODIC_INTERVAL
        .sub_grp_num = param_hex[12],
        .p_subgrp_list = p_sub_grp,
        .p_src_addr = &pa_addr,
    };

    uint16_t status = bap_bc_assist_add_source(0, 0, &src_info);
    if (status != BT_STS_SUCCESS)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
        cobuf_free(p_sub_grp);
        return;
    }

    // bap_bc_scan_stop_scan();

    cobuf_free(p_sub_grp);
}

static void pts_bap_assist_set_bcast_code(const char *param, uint32_t param_len)
{
    uint8_t param_hex[16] = {0};
    pts_str_to_hex(param, param_hex, sizeof(param_hex));
    memcpy(pts_bcast_code, param_hex, sizeof(param_hex));
}

static void pts_bap_start_assist_remove_source(const char *param, uint32_t param_len)
{
    uint16_t status = bap_bc_assist_remove_source(0, 0);
    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }
}
#endif // BAP_BROADCAST_ASSIST

static const app_bt_host_cmd_table_t g_bap_pts_cmd_table[] =
{
#if (BAP_ASCS_ENABLE)
    {"uc_srv_ase_op",               pts_bap_start_uc_srv_ase_operation},
#endif // BAP_ASCS_ENABLE

#if (BAP_PACS_ENABLE)
    {"pacs_set_loc",                pts_bap_pacs_set_location},
    {"pacs_update_ava",             pts_bap_pacs_set_local_ava_audio_context},
#endif // BAP_PACS_ENABLE

#if (BAP_PACC_ENABLE)
    {"bap_pacs_disc",               pts_bap_pacc_service_discovery},
    {"pacc_set_aud_loc",            pts_bap_start_pacc_set_audio_location},
#endif // BAP_PACC_ENABLE

#if (BAP_ASCC_ENABLE)
    {"uc_cli_ascs_disc",            pts_bap_uc_cli_ascs_discovery},
    {"uc_cli_cfg_codec",            pts_bap_start_uc_cli_cfg_codec},
    {"uc_cli_cfg_qos",              pts_bap_start_uc_cli_cfg_qos},
    {"uc_cli_enable",               pts_bap_start_uc_cli_enable},
    {"uc_cli_mult_enable",          pts_bap_start_uc_cli_mult_enable},
    {"uc_cli_disable",              pts_bap_start_uc_cli_disable},
    {"uc_cli_release",              pts_bap_start_uc_cli_release},
    {"uc_cli_upd_md",               pts_bap_start_uc_cli_upd_md},
#endif // BAP_ASCC_ENABLE

#if (BAP_SCAN_DELEGATOR)
    {"bc_deleg_add_src",            pts_bap_start_deleg_add_source},
#endif // BAP_SCAN_DELEGATOR

#if (BAP_BROADCAST_SRC)
    {"bc_src_start_grp",            pts_bap_start_bis_src_grp},
    {"bc_src_upd_md",               pts_bap_update_subgrp_metadata},
    {"bc_src_stop_grp",             pts_bap_stop_bis_src_grp},
    {"bc_src_stop_stream",          pts_bap_stop_bis_src_streaming},
#endif // BAP_BROADCAST_SRC

#if (BAP_BROADCAST_ASSIST)
    {"bc_assist_bass_disc",         pts_bap_bc_assist_bass_discovery},
    {"bc_assist_add_src",           pts_bap_start_assist_add_source},
    {"bc_assist_set_bcast_code",    pts_bap_assist_set_bcast_code},
    {"bc_assist_remove_src",        pts_bap_start_assist_remove_source},
#endif // BAP_BROADCAST_ASSIST
};

#endif /* BQB_PROFILE_TEST */

void app_pts_ble_bap_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_bap_pts_cmd_table) / sizeof(g_bap_pts_cmd_table[0]),
        g_bap_pts_cmd_table);
#endif
}
