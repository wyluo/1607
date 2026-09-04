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
#include "app_bap.h"
#include "app_ble.h"

#include "app_gaf.h"
#include "app_bap_uc_cli_msg.h"
#include "app_bap_capa_cli_msg.h"
#include "app_bap_data_path_itf.h"

#include "app_gaf_custom_api.h"

#include "bap_unicast_client.h"

/*
 * DEFINES
 ****************************************************************************************
 */
/// We use  Codec Frame duration as SDU interval
#define APP_BAP_DFT_ASCC_LC3_BLOCKS_PER_SDU     (1)

/// TODO: use another alogi
#define APP_BAP_ASCC_ASE_ID_TO_ASE_LID(con_lid, ase_id)     ((con_lid * APP_BAP_DFT_ASCC_NB_ASE_CFG + ase_id - ASCS_ASE_ID_MIN) %\
                                                                            (1 + con_lid) *APP_BAP_DFT_ASCC_NB_ASE_CFG)
/*
 * INTERNAL VALUE
 ****************************************************************************************
 */

/// ASCC CIG Information structure
typedef struct app_bap_ascc_grp
{
    /// Maximum time (in milliseconds) for an SDU to be transported from master controller to slave
    /// controller. From 0x5 (5ms) to 0xFA0 (4s)
    uint16_t tlatency_c2p_ms;
    /// Maximum time (in milliseconds) for an SDU to be transported from slave controller to master
    /// controller. From 0x5 (5ms) to 0xFA0 (4s)
    uint16_t tlatency_p2c_ms;
    /// Sequential or interleaved scheduling
    uint8_t packing;
    /// Unframed or framed mode
    uint8_t framing;
    /// CIG configurations
    app_gaf_cig_config_t cig_cfg;
    /// cis numbers
    uint16_t cis_num;
    /// Upper provided cis param optional
    const app_gaf_cis_config_t *p_cis_param;
#if (DSA_LE_SUPPORT)
    /// CIG update configurations
    app_gaf_cig_upd_cfg_t cig_upd_cfg;
    /// CIS update configurations
    const app_gaf_cis_upd_cfg_t *p_cis_upd_cfg;
#endif /// DSA_LE_SUPPORT
} app_bap_ascc_grp_t;

/// Audio Stream Control Service Client environment structure
typedef struct app_bap_ascc_env
{
    /// Number of ASE configurations that can be maintained
    uint8_t nb_ases_cfg;
    /// Supported PHY Bitfield
    uint8_t phy_bf;
    /// Preferred PHY
    uint8_t phy;
    /// Preferred PHY Rates bitfield
    uint8_t rates_bf;
    /// Preferred Packet Format bitfield
    uint8_t packet_format;
    /// Operation lead ase state changed timer
    uint8_t ase_state_timer[BLE_CONNECTION_MAX];
    /// Number of CIG group that can be maintained
    uint8_t nb_cig_grp;
    /// Group Information
    app_bap_ascc_grp_t *grp_info;
    /// ASE Information
    app_bap_ascc_ase_t *ase_info;
    /// ASE pending cis disconnect
    uint32_t ase_lid_pending_disc;
} app_bap_ascc_env_t;

static app_bap_ascc_env_t *p_app_ascc_env = NULL;

/*
 * EXTERNAL VALUE
 ****************************************************************************************
 */
extern char *ase_state_str[ASCS_ASE_STATE_MAX + 1];

/*
 * FUNCTION
 ****************************************************************************************
 */

bool app_bap_uc_cli_is_already_bonded(uint8_t con_lid)
{
    if (p_app_ascc_env == NULL)
    {
        return false;
    }

    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

        if (p_ase_info->con_lid == con_lid)
        {
            return true;
        }
    }

    return false;
}

uint8_t app_bap_uc_get_ase_state_by_ase_id(uint8_t ase_id)
{
    app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_id];

    if (p_ase_info && (ase_id < p_app_ascc_env->nb_ases_cfg))
    {
        return p_ase_info->ase_state;
    }

    return APP_GAF_INVALID_CON_LID;
}

uint8_t app_bap_uc_cli_get_exist_ase_lid_by_ase_instance_idx(uint8_t con_lid, uint8_t instance_idx)
{
    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

        if ((p_ase_info->con_lid == con_lid) &&
                (p_ase_info->ase_instance_idx == instance_idx) &&
                p_ase_info->direction != APP_GAF_DIRECTION_MAX)
        {
            return p_ase_info->ase_lid;
        }
    }

    return APP_GAF_INVALID_CON_LID;
}

uint8_t app_bap_uc_cli_get_exist_ase_lid_list_by_cis_id(uint8_t cig_id, uint8_t cis_id,
                                                        uint8_t *ase_lid_list)
{
    if (ase_lid_list == NULL)
    {
        return 0;
    }

    uint8_t idx = 0;

    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

        if (p_ase_info->cis_id == cis_id)
        {
            ase_lid_list[idx++] = p_ase_info->ase_lid;
        }
    }

    return idx;
}

uint8_t app_bap_uc_cli_get_ase_under_enabling_by_ase_id(uint8_t con_lid, uint8_t instance_idx)
{
    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

        LOG_D("app_bap uc_cli get ase by instant con_lid:%d, aseIdx:%d, state:%d, input: %d, %d",
              p_ase_info->con_lid, p_ase_info->ase_instance_idx, p_ase_info->ase_state, con_lid, instance_idx);

        if ((p_ase_info->con_lid == con_lid) &&
                (p_ase_info->ase_instance_idx == instance_idx) &&
                (p_ase_info->ase_state <= ASCS_ASE_STATE_QOS_CONFIGURED))
        {
            return p_ase_info->ase_lid;
        }
    }

    return APP_GAF_INVALID_CON_LID;
}

uint8_t app_bap_uc_cli_get_ase_lid(uint8_t con_lid, uint8_t ase_state, uint8_t direction)
{
    if (!app_bap_uc_cli_is_already_bonded(con_lid))
    {
        LOG_D("%s the specified con[%d] has not beed bonded", __func__, con_lid);
        return APP_GAF_INVALID_CON_LID;
    }

    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

        if ((p_ase_info->con_lid == con_lid) &&
                (p_ase_info->ase_state == ase_state) &&
                (p_ase_info->direction == direction))
        {
            return p_ase_info->ase_lid;
        }
    }

    return APP_GAF_INVALID_CON_LID;
}

uint8_t app_bap_uc_cli_get_specific_state_ase_lid_list(uint8_t con_lid, uint8_t direction,
                                                       uint8_t ase_state, uint8_t *ase_lid_list)
{
    uint8_t ase_nb = 0;
    if (!ase_lid_list)
    {
        LOG_D("%s err ase_lid_list input", __func__);
        return 0;
    }

    if (!app_bap_uc_cli_is_already_bonded(con_lid))
    {
        LOG_D("app_bap uc_cli the specified con[%d] has not beed bonded", con_lid);
        return 0;
    }

    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

        if ((p_ase_info->con_lid == con_lid) &&
                (p_ase_info->ase_state == ase_state) &&
                (p_ase_info->direction == direction || direction == APP_GAF_DIRECTION_MAX))
        {
            ase_lid_list[ase_nb++] = ase_lid;
        }
    }

    return ase_nb;
}

uint8_t app_bap_uc_cli_get_streaming_ase_lid(uint8_t con_lid, enum app_gaf_direction direction)
{
    app_bap_ascc_ase_t *p_ase = NULL;

    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        p_ase = &p_app_ascc_env->ase_info[ase_lid];
        if ((p_ase->ase_state == ASCS_ASE_STATE_STREAMING) &&
                (direction == p_ase->direction) && (con_lid == p_ase->con_lid))
        {
            return ase_lid;
        }
    }

    return APP_GAF_INVALID_CON_LID;
}

uint8_t app_bap_uc_cli_get_ready_for_stream_ase_lid(uint8_t con_lid, enum app_gaf_direction direction)
{
    app_bap_ascc_ase_t *p_ase = NULL;

    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        p_ase = &p_app_ascc_env->ase_info[ase_lid];
        if ((p_ase->ase_state == ASCS_ASE_STATE_STREAMING ||
                p_ase->ase_state == ASCS_ASE_STATE_ENABLING) &&
                (direction == p_ase->direction) && (con_lid == p_ase->con_lid))
        {
            return ase_lid;
        }
    }

    return APP_GAF_INVALID_CON_LID;
}

uint8_t app_bap_uc_cli_tx_stream_start(app_bap_ascc_ase_t *p_ase_info)
{
    uint8_t status = BT_STS_SUCCESS;
    LOG_D("cis hdl 0x%x", p_ase_info->cis_hdl);
    const struct data_path_itf *_tx_dp_itf = data_path_itf_get(ISO_DP_ISOOHCI, ISO_SEL_TX);

    if (NULL == _tx_dp_itf)
    {
        LOG_D("app_bap uc_cli get tx data path interface failed");
        _tx_dp_itf = data_path_itf_get(ISO_DP_DISABLE, ISO_SEL_TX);
    }

    app_bap_set_tx_dp_itf((struct data_path_itf *)_tx_dp_itf);

    if (_tx_dp_itf && (NULL != _tx_dp_itf->cb_start))
    {
        app_bap_ascc_grp_t *p_grp_info = &p_app_ascc_env->grp_info[p_ase_info->cig_id];
        uint32_t sdu_interval = p_grp_info->cig_cfg.sdu_intv_c2p_us;
        uint32_t trans_latency = p_grp_info->tlatency_c2p_ms;
        uint16_t max_sdu = p_ase_info->qos_cfg.max_sdu_size;
        status = _tx_dp_itf->cb_start(p_ase_info->cis_hdl, sdu_interval, trans_latency * 1000, max_sdu);
        if (status != BT_STS_SUCCESS)
        {
            LOG_D("app_bap uc_cli start tx stream failed 0x%x cis_hdl:%d", status, p_ase_info->cis_hdl);
        }
        else
        {
            LOG_I("%s %d, %d", __func__, p_ase_info->ase_lid, p_ase_info->con_lid);

            app_gaf_ascc_cis_stream_started_t cis_stream_started;
            cis_stream_started.con_lid = p_ase_info->con_lid;
            cis_stream_started.ase_lid = p_ase_info->ase_lid;
            cis_stream_started.cis_hdl = p_ase_info->cis_hdl;
            cis_stream_started.direction = APP_GAF_DIRECTION_SINK;
            app_gaf_mobile_evt_report(APP_GAF_ASCC_CIS_STREAM_STARTED_IND, (void *)&cis_stream_started,
                                      sizeof(cis_stream_started));
        }
    }

    return status;
}

static void app_bap_uc_cli_tx_stream_stop(app_bap_ascc_ase_t *p_ase_info)
{
    struct data_path_itf *_tx_dp_itf = app_bap_get_tx_dp_itf();

    LOG_D("app_bap uc_cli stop tx stream, cis_hdl = %d _tx_dp_itf %p", p_ase_info->cis_hdl, _tx_dp_itf);
    if (_tx_dp_itf && (NULL != _tx_dp_itf->cb_stop))
    {
        app_gaf_ascc_cis_stream_stopped_t cis_stream_stopped;
        cis_stream_stopped.con_lid = p_ase_info->con_lid;
        cis_stream_stopped.ase_lid = p_ase_info->ase_lid;
        cis_stream_stopped.cis_hdl = p_ase_info->cis_hdl;
        cis_stream_stopped.direction = APP_GAF_DIRECTION_SINK;
        app_gaf_mobile_evt_report(APP_GAF_ASCC_CIS_STREAM_STOPPED_IND, (void *)&cis_stream_stopped,
                                  sizeof(app_gaf_ascc_cis_stream_stopped_t));
    }
}

static uint8_t app_bap_uc_cli_rx_stream_start(app_bap_ascc_ase_t *p_ase_info)
{
    uint8_t status = BT_STS_SUCCESS;
    const struct data_path_itf *_rx_dp_itf = NULL;

    LOG_D("app_bap uc_cli start rx stream, cis_hdl = %d", p_ase_info->cis_hdl);

    _rx_dp_itf = data_path_itf_get(ISO_DP_ISOOHCI, ISO_SEL_RX);
    if (_rx_dp_itf == NULL)
    {
        LOG_D("app_bap uc_cli get rx data path interface failed");
        _rx_dp_itf = data_path_itf_get(ISO_DP_DISABLE, ISO_SEL_RX);
    }
    app_bap_set_rx_dp_itf((struct data_path_itf *)_rx_dp_itf);

    if (NULL != _rx_dp_itf->cb_start)
    {
        app_bap_ascc_grp_t *p_grp_info = &p_app_ascc_env->grp_info[p_ase_info->cig_id];
        uint32_t sdu_interval = p_grp_info->cig_cfg.sdu_intv_p2c_us;
        uint32_t trans_latency = p_grp_info->tlatency_p2c_ms;
        uint16_t max_sdu = p_ase_info->qos_cfg.max_sdu_size;
        status = _rx_dp_itf->cb_start(p_ase_info->cis_hdl, sdu_interval, trans_latency * 1000, max_sdu);
        if (status != BT_STS_SUCCESS)
        {
            LOG_D("app_bap uc_cli start rx stream failed 0x%x cis_hdl:%d", status, p_ase_info->cis_hdl);
        }
        else
        {
            app_gaf_ascc_cis_stream_started_t cis_stream_started;
            cis_stream_started.con_lid = p_ase_info->con_lid;
            cis_stream_started.ase_lid = p_ase_info->ase_lid;
            cis_stream_started.cis_hdl = p_ase_info->cis_hdl;
            cis_stream_started.direction = APP_GAF_DIRECTION_SRC;
            app_gaf_mobile_evt_report(APP_GAF_ASCC_CIS_STREAM_STARTED_IND, (void *)&cis_stream_started,
                                      sizeof(cis_stream_started));
        }
    }

    return status;
}

static void app_bap_uc_cli_rx_stream_stop(app_bap_ascc_ase_t *p_ase_info)
{
    struct data_path_itf *_rx_dp_itf = app_bap_get_rx_dp_itf();

    LOG_D("app_bap uc_cli stop rx stream, cis_hdl = %d _rx_dp_itf %p", p_ase_info->cis_hdl, _rx_dp_itf);
    if (_rx_dp_itf && (NULL != _rx_dp_itf->cb_stop))
    {
        app_gaf_ascc_cis_stream_stopped_t cis_stream_stopped;
        cis_stream_stopped.ase_lid = p_ase_info->ase_lid;
        cis_stream_stopped.cis_hdl = p_ase_info->cis_hdl;
        cis_stream_stopped.con_lid = p_ase_info->con_lid;
        cis_stream_stopped.direction = APP_GAF_DIRECTION_SRC;
        app_gaf_mobile_evt_report(APP_GAF_ASCC_CIS_STREAM_STOPPED_IND, (void *)&cis_stream_stopped,
                                  sizeof(app_gaf_ascc_cis_stream_stopped_t));
        _rx_dp_itf->cb_stop(p_ase_info->cis_hdl, 0);
    }
}

static uint8_t app_bap_uc_cli_qos_phy_judge(uint8_t phy_bf_in, uint8_t phy_pref_local)
{
    uint8_t phy_bf_capa = CO_BIT(phy_pref_local - 1);

    if (phy_bf_in == 0)
    {
        return phy_pref_local;
    }

    if ((phy_bf_in & phy_bf_capa) & APP_PHY_2MBPS_BIT)
    {
        return APP_PHY_2MBPS_VALUE;
    }
    else if ((phy_bf_in & phy_bf_capa) & APP_PHY_1MBPS_BIT)
    {
        return APP_PHY_1MBPS_VALUE;
    }
    else if ((phy_bf_in & phy_bf_capa) & APP_PHY_CODED_BIT)
    {
        return APP_PHY_CODED_VALUE;
    }
#if (HDTP_LE_SUPPORT)
    else if ((phy_bf_in & phy_bf_capa) & APP_PHY_HDTP_BIT)
    {
        return APP_PHY_HDTP_VALUE;
    }
#endif
#if (HDT_LE_SUPPORT)
    else if ((phy_bf_in & phy_bf_capa) & APP_PHY_HDT_BIT)
    {
        return APP_PHY_HDT_VALUE;
    }
#endif

    return APP_PHY_2MBPS_VALUE;
}

static void app_bap_uc_cli_qos_req_parse(app_bap_ascc_ase_t *p_ase_info,
                                         const bap_uc_cli_ase_qos_req_t *qos_req)
{
    app_bap_ascc_grp_t *p_grp_info = &p_app_ascc_env->grp_info[p_ase_info->cig_id];

    p_grp_info->packing = APP_BAP_DFT_ASCC_PACKING_TYPE;
    p_grp_info->framing = qos_req->framing;
    p_ase_info->qos_cfg.phy = app_bap_uc_cli_qos_phy_judge(qos_req->pref_phy, p_app_ascc_env->phy);
    p_ase_info->qos_cfg.retx_nb = qos_req->pref_rtn;
    p_ase_info->qos_cfg.pres_delay_us = qos_req->pres_delay_min_us;
    /// get codec cfg set location bf
    uint8_t allocation_cnt = app_bap_get_audio_location_l_r_cnt(p_ase_info->p_cfg->param.location_bf);

    if (ISO_UNFRAMED_MODE == qos_req->framing)
    {
        p_ase_info->qos_cfg.max_sdu_size = p_ase_info->p_cfg->param.frame_octet * allocation_cnt;
    }
    else
    {
        p_ase_info->qos_cfg.max_sdu_size = p_ase_info->p_cfg->param.frame_octet * allocation_cnt + 5;
    }

    if (p_ase_info->direction == APP_GAF_DIRECTION_SRC)
    {
        p_grp_info->tlatency_c2p_ms = qos_req->max_trans_latency_ms;
    }
    else
    {
        p_grp_info->tlatency_p2c_ms = qos_req->max_trans_latency_ms;
    }

    LOG_I("grp_lid %d, direction: %s, max sdu size:%d", p_ase_info->cig_id,
          (p_ase_info->direction == APP_GAF_DIRECTION_SRC) ? "SRC" : "SINK",
          p_ase_info->qos_cfg.max_sdu_size);
}

int app_bap_uc_cli_enable_stream_with_metadata(uint8_t ase_lid, uint16_t context_bf,
                                               uint8_t add_metadata_len, const uint8_t *p_add_metadata)
{
    gen_aud_metadata_t *p_md = NULL;
    uint16_t param_len;
    bap_uc_cli_ase_op_param_t *p_ase_enable_param = NULL;
    app_bap_ascc_ase_t *p_ase_info = app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);

    if (NULL != p_ase_info)
    {
        if (p_ase_info->p_metadata != NULL)
        {
            app_gaf_free_buff(p_ase_info->p_metadata);
        }

        p_ase_info->p_metadata = (app_gaf_bap_cfg_metadata_t *)app_gaf_malloc_buff(sizeof(app_gaf_bap_cfg_metadata_t));

        if (p_ase_info->p_metadata == NULL)
        {
            return BT_STS_NO_RESOURCES;
        }

        p_ase_info->p_metadata->param.context_bf = context_bf;
    }
    else
    {
        return BT_STS_INVALID_PARM;
    }

    param_len = sizeof(bap_uc_cli_ase_op_param_t) + sizeof(gen_aud_metadata_t);

    if (add_metadata_len && p_add_metadata)
    {
        param_len += add_metadata_len;
    }

    p_ase_enable_param = (bap_uc_cli_ase_op_param_t *)app_gaf_malloc_buff(param_len);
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

    p_ase_enable_param->con_lid = p_ase_info->con_lid;
    p_ase_enable_param->ase_id = p_ase_info->ase_instance_idx;

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_ENABLE, 1, p_ase_enable_param);

    app_gaf_free_buff(p_ase_enable_param);

    return status;
}

int app_bap_uc_cli_enable_stream(uint8_t ase_lid, uint16_t context_bf)
{
    return app_bap_uc_cli_enable_stream_with_metadata(ase_lid, context_bf, 0, NULL);
}

int app_bap_uc_cli_link_create_group_req(uint8_t grp_lid)
{
    if (p_app_ascc_env == NULL || grp_lid >= p_app_ascc_env->nb_cig_grp)
    {
        return BT_STS_NOT_ALLOW;
    }

    uint8_t i = 0;
    bap_cis_param_t cis_param[BAP_UC_CLI_MAX_CIS_NUM_PREPARE_IN_GRP] = {0};
    app_bap_ascc_grp_t *p_grp_info = &p_app_ascc_env->grp_info[grp_lid];

    bap_cig_param_t cig_cfg =
    {
        .framing = APP_ISO_UNFRAMED_MODE,
        .max_transport_latency_c2p_ms = p_grp_info->tlatency_c2p_ms,
        .max_transport_latency_p2c_ms = p_grp_info->tlatency_p2c_ms,
        .packing = APP_BAP_DFT_ASCC_PACKING_TYPE,
        .sdu_interval_c2p_us = p_grp_info->cig_cfg.sdu_intv_c2p_us,
        .sdu_interval_p2c_us = p_grp_info->cig_cfg.sdu_intv_p2c_us,
        .worst_case_sca = APP_BAP_DFT_ASCC_SCA,
        .test_iso_interval_1_25ms = 0,
        /// IPU features
        .anchor_upd_buffer_time_us = 0,
    };

    if (p_grp_info->cig_cfg.iso_interval_1_25ms != 0)
    {
        cig_cfg.test_iso_interval_1_25ms = p_grp_info->cig_cfg.iso_interval_1_25ms;
        cig_cfg.test_ft_c2p = p_grp_info->cig_cfg.ft_c2p;
        cig_cfg.test_ft_p2c = p_grp_info->cig_cfg.ft_p2c;
    }

    CHECK_SIZE_TYPE(app_gaf_cis_config_t, sizeof(bap_cis_config_t));

    for (i = 0; i < p_grp_info->cis_num; i++)
    {
        cis_param[i].cfg = (bap_cis_config_t *)&p_grp_info->p_cis_param[i];
    }

    uint16_t status = bap_uc_cli_set_uc_group_parameter(grp_lid, p_grp_info->cis_num,
                                                        &cig_cfg, cis_param);

    return status;
}

static void app_bap_uc_cli_stream_state_update(app_bap_ascc_ase_t *p_ase_info, uint8_t new_state,
                                               uint8_t old_state)
{
    LOG_I("%s %d, %d", __func__, p_ase_info->ase_lid, p_ase_info->con_lid);

    if (ASCS_ASE_STATE_STREAMING == new_state)
    {
        if (APP_GAF_DIRECTION_SINK == p_ase_info->direction)
        {
            app_bap_uc_cli_tx_stream_start(p_ase_info);
        }
        else if (APP_GAF_DIRECTION_SRC == p_ase_info->direction)
        {
            app_bap_uc_cli_rx_stream_start(p_ase_info);
        }
    }
    else if ((old_state == ASCS_ASE_STATE_STREAMING) &&
             ((ASCS_ASE_STATE_QOS_CONFIGURED == new_state) ||
              (ASCS_ASE_STATE_RELEASING == new_state) ||
              (ASCS_ASE_STATE_IDLE == new_state) ||
              (ASCS_ASE_STATE_DISABLING == new_state)))
    {
        if (APP_GAF_DIRECTION_SINK == p_ase_info->direction)
        {
            app_bap_uc_cli_tx_stream_stop(p_ase_info);
        }
        else if (APP_GAF_DIRECTION_SRC == p_ase_info->direction)
        {
            app_bap_uc_cli_rx_stream_stop(p_ase_info);
        }
    }
}

static void app_bap_ascc_ase_state_change_timer_cb(void *arg)
{
    uint8_t con_lid = (((uint32_t)(arg)) >> 8) & 0xFF;
    uint8_t ase_id = ((uint32_t)(arg)) & 0xFF;

    LOG_I("ASE state change timeout! read latest value, con_lid:%d, ase_id:%d", con_lid, ase_id);

    bap_uc_cli_ase_state_value_read(con_lid, ase_id);
}

static void app_bap_ascc_ase_state_change_timer_op(bool start, uint8_t con_lid, uint8_t ase_id)
{
    uint8_t *timer = &p_app_ascc_env->ase_state_timer[con_lid];
    uint32_t con_lid_ase_id = (con_lid << 8) | ase_id;

    if (start == true)
    {
        if (p_app_ascc_env->ase_state_timer[con_lid] == 0)
        {
            co_timer_new(timer, APP_BAP_DFT_ASE_STATE_TO_MS,
                         app_bap_ascc_ase_state_change_timer_cb, (void *)(uint32_t)con_lid_ase_id, 1);
        }
        else
        {
            co_timer_stop(timer);
        }

        if (p_app_ascc_env->ase_state_timer[con_lid] != 0)
        {
            LOG_I("ASE state change timer start:con_lid:%d, ase_id:%d, %d ms",
                  con_lid, ase_id, APP_BAP_DFT_ASE_STATE_TO_MS);
            co_timer_start(timer);
        }
    }

    // Stop ase state change timer
    else if (p_app_ascc_env->ase_state_timer[con_lid] != 0)
    {
        co_timer_stop(timer);
        co_timer_del(timer);
        p_app_ascc_env->ase_state_timer[con_lid] = 0;
    }
}

static void app_bap_uc_cli_update_ase_state(app_bap_ascc_ase_t *p_ase_info, uint8_t new_state,
                                            uint8_t old_state)
{
    if (new_state != old_state)
    {
        char *new_state_str;
        char *old_state_str;

        if (new_state >= ASCS_ASE_STATE_MAX)
        {
            new_state_str = ase_state_str[ASCS_ASE_STATE_MAX];
        }
        else
        {
            new_state_str = ase_state_str[new_state];
        }

        if (old_state >= ASCS_ASE_STATE_MAX)
        {
            old_state_str = ase_state_str[ASCS_ASE_STATE_MAX];
        }
        else
        {
            old_state_str = ase_state_str[old_state];
        }

        p_ase_info->ase_state = new_state;

        LOG_D("(d%d)app_bap uc_cli aseIdx:%d, ase_lid:%d, direction:%d",
              p_ase_info->con_lid, p_ase_info->ase_instance_idx, p_ase_info->ase_lid, p_ase_info->direction);
        LOG_I("(d%d-ase%d-dir%d)ase state from %s to %s", p_ase_info->con_lid, p_ase_info->ase_lid,
              p_ase_info->direction, old_state_str, new_state_str);

        app_gaf_cis_stream_state_updated_ind_t state_updated_ind;
        state_updated_ind.formerState = old_state;
        state_updated_ind.currentState = new_state;
        state_updated_ind.con_lid = p_ase_info->con_lid;
        state_updated_ind.ase_instance_idx = p_ase_info->ase_instance_idx;
        state_updated_ind.ase_lid = p_ase_info->ase_lid;

        app_gaf_mobile_evt_report(APP_GAF_ASCC_CIS_STREAM_STATE_UPDATED, (void *)&state_updated_ind,
                                  sizeof(state_updated_ind));

        // Clear context for this ase
        if (new_state == ASCS_ASE_STATE_MAX)
        {
            p_ase_info->direction = APP_GAF_DIRECTION_MAX;
        }
    }

    app_bap_ascc_ase_state_change_timer_op(false, p_ase_info->con_lid, 0);

    app_bap_uc_cli_stream_state_update(p_ase_info, new_state, old_state);
}

app_bap_ascc_ase_t *app_bap_uc_cli_get_ase_info_by_ase_lid(uint8_t ase_lid)
{
    if (ase_lid >= p_app_ascc_env->nb_ases_cfg)
    {
        LOG_D("%s: error ase_lid %d", __func__, ase_lid);
        return NULL;
    }

    app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];
    return p_ase_info;
}

uint8_t app_bap_uc_cli_get_ase_lid_list(uint8_t con_lid, uint8_t *ase_lid_list)
{
    uint8_t nb_ase = 0;

    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

        if (p_ase_info->con_lid == con_lid)
        {
            if (NULL != ase_lid_list)
            {
                ase_lid_list[nb_ase] = ase_lid;
            }

            nb_ase++;
        }
    }

    return nb_ase;
}

uint8_t app_bap_uc_cli_get_nb_ases_cfg()
{
    return p_app_ascc_env->nb_ases_cfg;
}

int app_bap_uc_cli_update_metadata(uint8_t ase_lid, app_gaf_bap_cfg_metadata_t *metadata)
{
    app_bap_ascc_ase_t *p_ase_info = app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);
    gen_aud_metadata_t *p_md = NULL;

    if (NULL == p_ase_info || NULL == metadata)
    {
        LOG_D("%s ase_lid %d", __func__, ase_lid);
        return BT_STS_NOT_FOUND;
    }

    bap_uc_cli_ase_op_param_t *p_ase_upd_md_param = (bap_uc_cli_ase_op_param_t *)app_gaf_malloc_buff(
                                                        sizeof(bap_uc_cli_ase_op_param_t) +
                                                        sizeof(gen_aud_metadata_t) + metadata->add_metadata.len);

    if (p_ase_upd_md_param == NULL)
    {
        return BT_STS_NO_RESOURCES;
    }

    p_md = (gen_aud_metadata_t *)(p_ase_upd_md_param + 1);

    p_ase_upd_md_param->update_metadata.p_metadata = p_md;

    gen_aud_init_metadata(p_md);

    p_md->basic_metadata.streaming_audio_context = metadata->param.context_bf;
    p_md->add_metadata.len = metadata->add_metadata.len;
    memcpy(&p_md->add_metadata.data[0], metadata->add_metadata.data, metadata->add_metadata.len);

    p_ase_upd_md_param->con_lid = p_ase_info->con_lid;
    p_ase_upd_md_param->ase_id = p_ase_info->ase_instance_idx;

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_UPDATE_METADATA, 1, p_ase_upd_md_param);

    LOG_I("%s status = %d", __func__, status);

    app_gaf_free_buff(p_ase_upd_md_param);

    return status;
}

int app_bap_uc_cli_discovery_start(uint8_t con_lid)
{
    LOG_D("app_bap uc_cli start discovery ASCS, con_lid = %d", con_lid);

    return bap_uc_cli_ascs_discovery(con_lid);
}

int app_bap_uc_cli_stream_disable(uint8_t ase_lid)
{
    app_bap_ascc_ase_t *p_ase_info = app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);
    LOG_I("%s ase_lid %d %p %d", __func__, ase_lid,
          p_ase_info, p_ase_info->ase_state);

    if ((p_ase_info) && ((ASCS_ASE_STATE_STREAMING == p_ase_info->ase_state) ||
                         (ASCS_ASE_STATE_ENABLING == p_ase_info->ase_state)))
    {
        bap_uc_cli_ase_op_param_t ase_disable_param =
        {
            .con_lid = p_ase_info->con_lid,
            .ase_id = p_ase_info->ase_instance_idx,
        };

        return bap_uc_cli_ase_operation(ASCS_OPCODE_DISABLE, 1, &ase_disable_param);
    }

    return BT_STS_INVALID_PARM;
}

/*Use to release sink media stream/sink call stream/src call stream*/
int app_bap_uc_cli_stream_release(uint8_t ase_lid)
{
    app_bap_ascc_ase_t *p_ase_info = app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);

    if (p_ase_info == NULL)
    {
        return BT_STS_INVALID_PARM;
    }

    LOG_I("%s ase_lid %d direction %d ase_state %d", __func__, ase_lid,
          p_ase_info->direction, p_ase_info->ase_state);

    bap_uc_cli_ase_op_param_t ase_release_param =
    {
        .con_lid = p_ase_info->con_lid,
        .ase_id = p_ase_info->ase_instance_idx,
    };

    return bap_uc_cli_ase_operation(ASCS_OPCODE_RELEASE, 1, &ase_release_param);
}

static int app_bap_uc_cli_fill_codec_cfg_param(app_bap_ascc_ase_t *p_ase_info, const app_gaf_codec_id_t *codec_id,
                                               const app_gaf_bap_cfg_t *p_cfg, uint8_t *p_tgt_latency)
{
    app_gaf_bap_cfg_t *p_ase_bap_cfg = p_ase_info->p_cfg;
    uint8_t tgt_latency = APP_GAF_BAP_UC_TGT_LATENCY_LOWER;

    memcpy(&p_ase_info->codec_id, codec_id, sizeof(app_gaf_codec_id_t));

    /// alloc mem for ase-bap_cfg
    p_ase_info->p_cfg = (app_gaf_bap_cfg_t *)app_gaf_malloc_buff(sizeof(app_gaf_bap_cfg_t) + p_cfg->add_cfg.len);

    if (NULL == p_ase_info->p_cfg)
    {
        p_ase_info->p_cfg = p_ase_bap_cfg;
        LOG_W("app_bap uc cli ase codec_cfg fill with cfg malloc failed");
        return BT_STS_NO_RESOURCES;
    }

    if (p_ase_bap_cfg != NULL)
    {
        app_gaf_free_buff(p_ase_bap_cfg);
    }

    memcpy(p_ase_info->p_cfg, p_cfg, sizeof(app_gaf_bap_cfg_t) + p_cfg->add_cfg.len);

    bool stereo_chan_supp = app_bap_capa_cli_is_peer_support_stereo_channel(p_ase_info->con_lid, p_ase_info->direction);

    // No specified allocation means mono or stereo over two cis
    if (p_cfg->param.location_bf == 0)
    {
        // stereo over two cis
        if (stereo_chan_supp == true)
        {
            // choose any one ASE to set location bf
            p_ase_info->p_cfg->param.location_bf =
                (p_ase_info->cis_id % 2) ? APP_GAF_BAP_AUDIO_LOCATION_FRONT_LEFT : APP_GAF_BAP_AUDIO_LOCATION_FRONT_RIGHT;
        }
        else
        {
            p_ase_info->p_cfg->param.location_bf =
                app_bap_capa_get_peer_audio_location_bf(p_ase_info->con_lid, p_ase_info->direction);
        }
    }

#ifdef LC3PLUS_SUPPORT
    if (app_bap_codec_is_lc3plus(codec_id) == true)
    {
        tgt_latency = APP_GAF_BAP_UC_TGT_LATENCY_RELIABLE;
    }
#endif
#ifdef LEA_LHDC
    if (app_bap_codec_is_lhdc(codec_id) == true)
    {
        tgt_latency = APP_GAF_BAP_UC_TGT_LATENCY_RELIABLE;
    }
#endif

    if (p_tgt_latency)
    {
        *p_tgt_latency = tgt_latency;
    }

    app_bap_cfg_print(p_ase_info->p_cfg);

    return BT_STS_SUCCESS;
}

static void app_bap_uc_cli_fill_qos_cfg_test_param(bap_uc_cli_ase_qos_cfg_t *p_qos_cfg, bap_uc_cli_cis_test_param_t *p_cis_test,
                                                   const app_bap_ascc_ase_t *p_ase_info, const app_bap_ascc_grp_t *p_grp_info)
{
    p_qos_cfg->framing = p_grp_info->framing;
    p_qos_cfg->max_sdu_size = p_ase_info->qos_cfg.max_sdu_size;
    p_qos_cfg->phy_bf = gap_filter_le_local_supported_phy(CO_BIT(p_ase_info->qos_cfg.phy - 1));
    p_qos_cfg->coded_rates_bf = p_app_ascc_env->rates_bf;
    p_qos_cfg->hdt_rates_bf = p_app_ascc_env->rates_bf;
    p_qos_cfg->hdt_mic_length = GAP_MIC_LEN_128BITS;
    p_qos_cfg->hdt_pkt_fmt = p_app_ascc_env->packet_format;
    p_qos_cfg->pres_delay = p_ase_info->qos_cfg.pres_delay_us;
    p_qos_cfg->rtn = p_ase_info->qos_cfg.retx_nb;

    if (p_qos_cfg->phy_bf == 0)
    {
        p_qos_cfg->phy_bf = APP_PHY_1MBPS_BIT;
    }

    /// Fill frame_dur with env set and pacs record
    if (p_ase_info->direction == APP_GAF_DIRECTION_SINK)
    {
        p_qos_cfg->max_trans_latency = p_grp_info->tlatency_c2p_ms;
        p_qos_cfg->sdu_interval = p_grp_info->cig_cfg.sdu_intv_c2p_us;
    }
    else
    {
        p_qos_cfg->max_trans_latency = p_grp_info->tlatency_p2c_ms;
        p_qos_cfg->sdu_interval = p_grp_info->cig_cfg.sdu_intv_p2c_us;
    }

    if (p_grp_info->cig_cfg.iso_interval_1_25ms == 0)
    {
        return;
    }

    uint32_t max_pdu_size = (uint32_t)(((float)(p_ase_info->qos_cfg.max_sdu_size * 1250) / \
                                        p_qos_cfg->sdu_interval) *\
                                       (p_grp_info->cig_cfg.iso_interval_1_25ms) / p_grp_info->cig_cfg.bn_c2p + 0.5f);

    LOG_I("app_bap uc cli fill qos cfg calculated max PDU size: %d", max_pdu_size);

    p_cis_test->bn = p_ase_info->direction == APP_GAF_DIRECTION_SINK ?
                     p_grp_info->cig_cfg.bn_c2p : p_grp_info->cig_cfg.bn_p2c;
    p_cis_test->max_pdu_size = max_pdu_size;
    p_cis_test->nse = p_grp_info->cig_cfg.nse;
}

int app_bap_uc_cli_configure_qos(uint8_t ase_lid, uint8_t grp_lid, uint8_t cis_id, uint16_t max_sdu_size)
{
    if (p_app_ascc_env == NULL || grp_lid >= p_app_ascc_env->nb_cig_grp)
    {
        return BT_STS_NOT_ALLOW;
    }

    app_bap_ascc_grp_t *p_grp_info = &p_app_ascc_env->grp_info[grp_lid];

    app_bap_ascc_ase_t *p_ase_info = app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);

    if (p_ase_info == NULL)
    {
        LOG_D("app_bap cli config qos get ase err:%d ", ase_lid);
        return BT_STS_NOT_FOUND;
    }

    if (grp_lid != APP_GAF_INVALID_ANY_LID && grp_lid != p_ase_info->cig_id)
    {
        p_ase_info->cig_id = grp_lid;
    }

    if (cis_id != APP_GAF_INVALID_ANY_LID && cis_id != p_ase_info->cis_id)
    {
        p_ase_info->cis_id = cis_id;
    }

    if (max_sdu_size != 0)
    {
        LOG_D("app_bap cli config qos use external max sdu size: %d", max_sdu_size);
        p_ase_info->qos_cfg.max_sdu_size = max_sdu_size;
    }

    LOG_I("app_bap uc cli config qos grp id %d ase id %d cig_id %d cis id %d",
          grp_lid, p_ase_info->ase_lid, p_ase_info->cig_id, p_ase_info->cis_id);

    bap_uc_cli_ase_op_param_t *p_param = (bap_uc_cli_ase_op_param_t *)
                                         app_gaf_malloc_buff(sizeof(bap_uc_cli_ase_op_param_t));

    if (p_param == NULL)
    {
        LOG_D("%s no resources", __func__);
        return BT_STS_NO_RESOURCES;
    }

    memset(p_param, 0, sizeof(bap_uc_cli_ase_op_param_t));

    p_param->con_lid = p_ase_info->con_lid;
    p_param->ase_id = p_ase_info->ase_instance_idx;
    p_param->cfg_qos.grp_lid = grp_lid;
    p_param->cfg_qos.cis_id = (p_ase_info->cis_id == APP_GAF_INVALID_ANY_LID) ? p_ase_info->con_lid : p_ase_info->cis_id;

    app_bap_uc_cli_fill_qos_cfg_test_param(&p_param->cfg_qos.qos_cfg_param,
                                           &p_param->cfg_qos.cis_test_param, p_ase_info, p_grp_info);

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_CFG_QOS, 1, p_param);

    app_gaf_free_buff(p_param);

    return status;
}

int app_bap_uc_cli_configure_codec_with_cfg(uint8_t ase_lid, uint8_t grp_lid, uint8_t cis_id,
                                            const app_gaf_codec_id_t *codec_id,
                                            const app_gaf_bap_cfg_t *p_cfg)
{
    if (codec_id == NULL || p_cfg == NULL || grp_lid >= p_app_ascc_env->nb_cig_grp)
    {
        return BT_STS_INVALID_PARM;
    }

    app_bap_ascc_ase_t *p_ase_info = app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);
    uint8_t tgt_latency = APP_GAF_BAP_UC_TGT_LATENCY_LOWER;

    if ((p_ase_info == NULL) || (ASCS_ASE_STATE_QOS_CONFIGURED < p_ase_info->ase_state))
    {
        return BT_STS_INVALID_PARM;
    }

    LOG_I("Config codec with cfg, con_lid:%d, ase_id:%d, cig cis id:%d %d", p_ase_info->con_lid,
          p_ase_info->ase_instance_idx, grp_lid, cis_id);

    // Assign cig id and cis id for qos cfg use
    p_ase_info->cig_id = grp_lid;
    p_ase_info->cis_id = cis_id;

    if (app_bap_uc_cli_fill_codec_cfg_param(p_ase_info, codec_id, p_cfg, &tgt_latency) != BT_STS_SUCCESS)
    {
        return BT_STS_FAILED;
    }

    /***************************** Call ASCC directly *******************************/
    gen_aud_cc_t *p_cc = NULL;
    bap_uc_cli_ase_op_param_t *p_param =
        (bap_uc_cli_ase_op_param_t *)app_gaf_malloc_buff(sizeof(bap_uc_cli_ase_op_param_t) +
                                                         sizeof(gen_aud_cc_t) + p_ase_info->p_cfg->add_cfg.len);

    if (p_param == NULL)
    {
        return BT_STS_NO_RESOURCES;
    }

    p_param->con_lid = p_ase_info->con_lid;
    p_param->ase_id = p_ase_info->ase_instance_idx;
    p_param->cfg_codec.tgt_phy = p_app_ascc_env->phy;
    p_param->cfg_codec.tgt_latency = tgt_latency;
    memcpy(p_param->cfg_codec.codec_id, p_ase_info->codec_id.codec_id, sizeof(p_ase_info->codec_id.codec_id));

    // Codec Cfg
    p_cc = (gen_aud_cc_t *)(p_param + 1);
    p_param->cfg_codec.p_codec_cfg = p_cc;
    p_cc->basic_cc_param = *(gen_aud_codec_cfg_param_t *)(&p_ase_info->p_cfg->param);
    p_cc->add_cc_param.len = p_ase_info->p_cfg->add_cfg.len;
    memcpy(p_cc->add_cc_param.data, p_ase_info->p_cfg->add_cfg.data, p_ase_info->p_cfg->add_cfg.len);

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_CFG_CODEC, 1, p_param);

    app_gaf_free_buff(p_param);

    return status;
}

int app_bap_uc_cli_configure_codec(uint8_t ase_lid, uint8_t grp_lid, uint8_t cis_id,
                                   const app_gaf_codec_id_t *codec_id,
                                   uint8_t sampleRate, uint16_t frame_octet)
{
    app_gaf_bap_cfg_t *p_ase_bap_cfg = NULL;
    app_bap_ascc_ase_t *p_ase_info = app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);

    if ((p_ase_info == NULL) || (ASCS_ASE_STATE_QOS_CONFIGURED < p_ase_info->ase_state))
    {
        return BT_STS_INVALID_PARM;
    }

    LOG_I("Config codec, con_lid:%d, ase_instance_idx:%d", p_ase_info->con_lid,
          p_ase_info->ase_instance_idx);

    uint32_t codec_chn_support_cnt = 0;
    uint32_t peer_location_bf = 0;

    uint8_t con_lid = p_ase_info->con_lid;

    app_bap_ascc_grp_t *p_grp_info = &p_app_ascc_env->grp_info[p_ase_info->cig_id];
    // Get specific Pac Record
    app_bap_capa_record_cfg_t *record_cfg = app_bap_capa_cli_get_pac_record(con_lid,
                                                                            p_ase_info->direction,
                                                                            codec_id, sampleRate, 0, 0);

    if (NULL == record_cfg)
    {
        LOG_W("app_bap uc cli pick codec cfg failed");
        return BT_STS_FAILED;
    }

    codec_chn_support_cnt = app_bap_get_max_audio_channel_supp_cnt(record_cfg->capa.chan_cnt_bf);
    peer_location_bf = app_bap_capa_get_peer_audio_location_bf(con_lid, p_ase_info->direction);
    LOG_I("config codec, this codec record max_chn_cnt: %d channel cnt bf: %04x", codec_chn_support_cnt,
          record_cfg->capa.chan_cnt_bf);

    /// alloc mem for ase-bap_cfg
    p_ase_bap_cfg = (app_gaf_bap_cfg_t *)app_gaf_malloc_buff(sizeof(app_gaf_bap_cfg_t));

    if (NULL == p_ase_bap_cfg)
    {
        LOG_W("app_bap uc cli ase codec_cfg malloc failed");
        return BT_STS_NO_RESOURCES;
    }

    p_ase_bap_cfg->add_cfg.len = 0;
    /// Replace ase-bap_cfg's oct with input param set
    p_ase_bap_cfg->param.frame_octet = frame_octet;
    p_ase_bap_cfg->param.sampling_freq = sampleRate;
    p_ase_bap_cfg->param.frames_sdu = APP_BAP_DFT_ASCC_LC3_BLOCKS_PER_SDU;
    /// Fill frame_dur with env set and pacs record
    if (p_ase_info->direction == APP_GAF_DIRECTION_SINK)
    {
        p_ase_bap_cfg->param.frame_dur = app_bap_frame_dur_us_to_frame_dur_enum(
                                             p_grp_info->cig_cfg.sdu_intv_c2p_us /
                                             p_ase_bap_cfg->param.frames_sdu);
    }
    else
    {
        p_ase_bap_cfg->param.frame_dur = app_bap_frame_dur_us_to_frame_dur_enum(
                                             p_grp_info->cig_cfg.sdu_intv_c2p_us /
                                             p_ase_bap_cfg->param.frames_sdu);
    }

    // Only significant bit should set to 1, other bits set to 0
    /// TODO: Now we only want to support L And R not concern about location bf value
    bool stereo_chan_supp = app_bap_capa_cli_is_peer_support_stereo_channel(con_lid,
                                                                            p_ase_info->direction);
    /// BAP 4/5
    if (stereo_chan_supp && codec_chn_support_cnt == 2)
    {
        p_ase_bap_cfg->param.location_bf = APP_GAF_BAP_AUDIO_LOCATION_FRONT_LEFT |
                                           APP_GAF_BAP_AUDIO_LOCATION_FRONT_RIGHT;
    }
    // else codec_chn_support_cnt = 0 or 1, it means another ASE needed
    else if (stereo_chan_supp)
    {
        // choose any one ASE to set location bf
        if (p_ase_info->ase_instance_idx % 2)
        {
            p_ase_bap_cfg->param.location_bf = APP_GAF_BAP_AUDIO_LOCATION_FRONT_LEFT;
        }
        else
        {
            p_ase_bap_cfg->param.location_bf = APP_GAF_BAP_AUDIO_LOCATION_FRONT_RIGHT;
        }
    }
    else if (!stereo_chan_supp)
    {
        if ((peer_location_bf & (APP_GAF_BAP_AUDIO_LOCATION_SIDE_LEFT |
                                 APP_GAF_BAP_AUDIO_LOCATION_FRONT_LEFT)) != 0)
        {
            p_ase_bap_cfg->param.location_bf = APP_GAF_BAP_AUDIO_LOCATION_FRONT_LEFT;
        }
        else
        {
            p_ase_bap_cfg->param.location_bf = APP_GAF_BAP_AUDIO_LOCATION_FRONT_RIGHT;
        }
    }

    uint16_t status = app_bap_uc_cli_configure_codec_with_cfg(ase_lid, grp_lid, cis_id, codec_id, p_ase_bap_cfg);

    app_gaf_free_buff((void *)p_ase_bap_cfg);

    return status;
}

int app_bap_uc_cli_prepare_cig_param(uint8_t grp_lid, const app_gaf_cig_config_t *cig_cfg,
                                     uint8_t cis_num, const app_gaf_cis_config_t *cis_param)
{
    app_bap_ascc_grp_t *p_grp_info = NULL;

    if (p_app_ascc_env == NULL || grp_lid >= APP_BAP_DFT_ASCC_CIG_NUM_MAX || cig_cfg == NULL)
    {
        return BT_STS_NOT_ALLOW;
    }

    LOG_I("app_bap uc_cli use grp_lid = %d, sdu_intv c2p = %d, p2c = %d",
          grp_lid, cig_cfg->sdu_intv_c2p_us, cig_cfg->sdu_intv_p2c_us);
    LOG_I("app_bap uc_cli use cis num in cig = %d, param provided = %d", cis_num, cis_param != NULL);

    if (grp_lid >= p_app_ascc_env->nb_cig_grp)
    {
        p_grp_info = (app_bap_ascc_grp_t *)app_gaf_malloc_buff(sizeof(app_bap_ascc_grp_t) * (grp_lid + 1));

        if (p_grp_info == NULL)
        {
            return BT_STS_NO_RESOURCES;
        }

        memset(p_grp_info, 0, sizeof(app_bap_ascc_grp_t) * (grp_lid + 1));

        if (p_app_ascc_env->nb_cig_grp != 0)
        {
            memcpy(p_grp_info, p_app_ascc_env->grp_info, p_app_ascc_env->nb_cig_grp * sizeof(app_bap_ascc_grp_t));
            app_gaf_free_buff(p_app_ascc_env->grp_info);
        }

        p_app_ascc_env->grp_info = p_grp_info;
        p_app_ascc_env->nb_cig_grp = (grp_lid + 1);
    }

    p_grp_info = &p_app_ascc_env->grp_info[grp_lid];
    p_grp_info->cis_num = cis_num ? cis_num : 1;
    p_grp_info->cig_cfg = *cig_cfg;
    p_grp_info->tlatency_c2p_ms = APP_BAP_DFT_ASCC_MAX_TRANS_LATENCY_MS;
    p_grp_info->tlatency_p2c_ms = APP_BAP_DFT_ASCC_MAX_TRANS_LATENCY_MS;

    if (cis_param != NULL)
    {
        if (p_grp_info->p_cis_param)
        {
            app_gaf_free_buff((void *)p_grp_info->p_cis_param);
            p_grp_info->p_cis_param = NULL;
        }

        p_grp_info->p_cis_param =
            (app_gaf_cis_config_t *)app_gaf_malloc_buff(sizeof(app_gaf_cis_config_t) * cis_num);

        if (p_grp_info->p_cis_param == NULL)
        {
            LOG_D("prepare cis param alloc failed");
            return BT_STS_NO_RESOURCES;
        }

        memcpy((void *)p_grp_info->p_cis_param,
               cis_param, sizeof(app_gaf_cis_config_t) * cis_num);
    }
    else if (p_grp_info->p_cis_param != NULL)
    {
        app_gaf_free_buff((void *)p_grp_info->p_cis_param);
        p_grp_info->p_cis_param = NULL;
    }

    return BT_STS_SUCCESS;
}

int app_bap_uc_cli_prepare_cig_update_cfg(uint8_t grp_lid, const app_gaf_cig_upd_cfg_t *cig_upd_cfg,
                                          uint8_t cis_num, const app_gaf_cis_upd_cfg_t *cis_upd_cfg_list)
{
#if (DSA_LE_SUPPORT)
    app_bap_ascc_grp_t *p_grp_info = NULL;

    if (p_app_ascc_env == NULL || grp_lid >= p_app_ascc_env->nb_cig_grp ||
            cis_upd_cfg_list == NULL || cig_upd_cfg == NULL)
    {
        return BT_STS_NOT_ALLOW;
    }

    LOG_I("app_bap uc_cli upd use grp_lid = %d, sdu_intv c2p = %d, p2c = %d",
          grp_lid, cig_upd_cfg->sdu_intv_c2p_us, cig_upd_cfg->sdu_intv_p2c_us);

    p_grp_info = &p_app_ascc_env->grp_info[grp_lid];

    if (p_grp_info->cis_num != cis_num)
    {
        return BT_STS_NOT_ALLOW;
    }

    if (p_grp_info->p_cis_upd_cfg)
    {
        app_gaf_free_buff((void *)p_grp_info->p_cis_upd_cfg);
        p_grp_info->p_cis_upd_cfg = NULL;
    }

    p_grp_info->cig_upd_cfg = *cig_upd_cfg;

    p_grp_info->p_cis_upd_cfg =
        (app_gaf_cis_upd_cfg_t *)app_gaf_malloc_buff(sizeof(app_gaf_cis_upd_cfg_t) * p_grp_info->cis_num);

    if (p_grp_info->p_cis_upd_cfg == NULL)
    {
        LOG_D("prepare cis upd alloc failed");
        return BT_STS_NO_RESOURCES;
    }

    memcpy((void *)p_grp_info->p_cis_upd_cfg,
           cis_upd_cfg_list, sizeof(app_gaf_cis_upd_cfg_t) * p_grp_info->cis_num);

    p_grp_info->cig_upd_cfg.worst_case_sca = APP_BAP_DFT_ASCC_SCA;
    p_grp_info->cig_upd_cfg.packing = APP_BAP_DFT_ASCC_PACKING_TYPE;
    p_grp_info->cig_upd_cfg.framing = APP_ISO_UNFRAMED_MODE;
    p_grp_info->cig_upd_cfg.max_transport_latency_c2p_ms = p_grp_info->tlatency_c2p_ms;
    p_grp_info->cig_upd_cfg.max_transport_latency_p2c_ms = p_grp_info->tlatency_p2c_ms;
    p_grp_info->cig_upd_cfg.test_anchor_upd_buf_time_us = APP_BAP_DFT_TEST_CIG_UPD_OFFSET_US;

    return BT_STS_SUCCESS;
#else
    return BT_STS_NOT_SUPPORT;
#endif /* DSA_LE_SUPPORT */
}

int app_bap_uc_cli_set_preferred_phy_rates(uint8_t phy, uint8_t rates_bf, uint8_t pkt_fmt)
{
    LOG_I("app_bap uc_cli use phy and rates bf in cig = %d 0x%x, pf = %d", phy, rates_bf, pkt_fmt);
    p_app_ascc_env->phy = phy;
    p_app_ascc_env->rates_bf = rates_bf;
    p_app_ascc_env->packet_format = pkt_fmt;

    return BT_STS_SUCCESS;
}

int app_bap_uc_cli_fast_enable_while_streaming(uint8_t ase_lid, uint8_t cfg_id, uint16_t context_bf)
{
#if (DSA_LE_SUPPORT)
    if (p_app_ascc_env == NULL)
    {
        return BT_STS_NOT_ALLOW;
    }

    gen_aud_metadata_t *p_md = NULL;
    gen_aud_cc_t *p_cc = NULL;
    uint16_t param_len;
    uint8_t tgt_latency = APP_GAF_BAP_UC_TGT_LATENCY_LOWER;
    bap_uc_cli_ase_op_param_t *p_param = NULL;
    app_bap_ascc_ase_t *p_ase_info = app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);

    if (NULL == p_ase_info || (p_ase_info->ase_state != ASCS_ASE_STATE_STREAMING))
    {
        return BT_STS_INVALID_PARM;
    }

    app_bap_ascc_grp_t *p_grp_info = &p_app_ascc_env->grp_info[p_ase_info->cig_id];

    param_len = sizeof(bap_uc_cli_ase_op_param_t) + sizeof(gen_aud_cc_t) + p_ase_info->p_cfg->add_cfg.len +
                sizeof(gen_aud_metadata_t);

    p_param = (bap_uc_cli_ase_op_param_t *)app_gaf_malloc_buff(param_len);
    if (p_param == NULL)
    {
        return BT_STS_NO_RESOURCES;
    }

    p_param->con_lid = p_ase_info->con_lid;
    p_param->ase_id = p_ase_info->ase_instance_idx;
    p_param->fast_enable.cfg_id = cfg_id;
    p_param->fast_enable.grp_lid = p_ase_info->cig_id;
    p_param->fast_enable.cis_id = p_ase_info->cis_id;

#ifdef LC3PLUS_SUPPORT
    if (app_bap_codec_is_lc3plus(p_ase_info->codec_id.codec_id) == true)
    {
        tgt_latency = APP_GAF_BAP_UC_TGT_LATENCY_RELIABLE;
    }
#endif
#ifdef LEA_LHDC
    if (app_bap_codec_is_lhdc(p_ase_info->codec_id.codec_id) == true)
    {
        tgt_latency = APP_GAF_BAP_UC_TGT_LATENCY_RELIABLE;
    }
#endif

    p_param->fast_enable.tgt_phy = p_app_ascc_env->phy;
    p_param->fast_enable.tgt_latency = tgt_latency;
    memcpy(p_param->fast_enable.codec_id, p_ase_info->codec_id.codec_id, sizeof(p_ase_info->codec_id.codec_id));

    // Codec Cfg
    p_cc = (gen_aud_cc_t *)(p_param + 1);
    p_param->fast_enable.p_codec_cfg = p_cc;
    p_cc->basic_cc_param = *(gen_aud_codec_cfg_param_t *)(&p_ase_info->p_cfg->param);
    p_cc->add_cc_param.len = p_ase_info->p_cfg->add_cfg.len;
    memcpy(p_cc->add_cc_param.data, p_ase_info->p_cfg->add_cfg.data, p_ase_info->p_cfg->add_cfg.len);

    app_bap_cfg_print(p_ase_info->p_cfg);

    app_bap_uc_cli_fill_qos_cfg_test_param(&p_param->fast_enable.qos_cfg_param,
                                           &p_param->fast_enable.cis_test_param,
                                           p_ase_info, p_grp_info);

    p_md = (gen_aud_metadata_t *)((uint32_t)p_cc + sizeof(gen_aud_cc_t) + p_ase_info->p_cfg->add_cfg.len);

    p_param->fast_enable.p_metadata = p_md;

    gen_aud_init_metadata(p_md);

    p_md->basic_metadata.streaming_audio_context = context_bf;
    p_md->add_metadata.len = 0;

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_FAST_ENABLE, 1, p_param);

    app_gaf_free_buff(p_param);

    return status;
#else
    return BT_STS_NOT_SUPPORT;
#endif /* DSA_LE_SUPPORT */
}

int app_bap_uc_cli_fast_enable_stream(uint8_t ase_lid, uint8_t grp_lid, uint8_t cis_id, uint8_t cfg_id,
                                      const app_gaf_codec_id_t *codec_id, const app_gaf_bap_cfg_t *p_cfg,
                                      const app_bap_uc_cli_qos_cfg_t *p_qos_cfg, uint16_t context_bf)
{
    gen_aud_metadata_t *p_md = NULL;
    gen_aud_cc_t *p_cc = NULL;
    uint16_t param_len;
    uint8_t tgt_latency = APP_GAF_BAP_UC_TGT_LATENCY_LOWER;
    bap_uc_cli_ase_op_param_t *p_param = NULL;
    app_bap_ascc_ase_t *p_ase_info = app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);

    if (NULL == p_ase_info || (p_ase_info->ase_state > ASCS_ASE_STATE_STREAMING) || p_qos_cfg == NULL)
    {
        return BT_STS_INVALID_PARM;
    }

    LOG_I("Fast enable with cfg, con_lid:%d, ase_id:%d, cig cis cfg id:%d %d %d", p_ase_info->con_lid,
          p_ase_info->ase_instance_idx, grp_lid, cis_id, cfg_id);

    app_bap_ascc_grp_t *p_grp_info = &p_app_ascc_env->grp_info[grp_lid];

    param_len = sizeof(bap_uc_cli_ase_op_param_t) + sizeof(gen_aud_cc_t) + p_cfg->add_cfg.len +
                sizeof(gen_aud_metadata_t);

    p_param = (bap_uc_cli_ase_op_param_t *)app_gaf_malloc_buff(param_len);
    if (p_param == NULL)
    {
        return BT_STS_NO_RESOURCES;
    }

    // Assign cig id and cis id for qos cfg use
    p_ase_info->cig_id = grp_lid;
    p_ase_info->cis_id = cis_id;
    p_ase_info->qos_cfg = *p_qos_cfg;

    if (app_bap_uc_cli_fill_codec_cfg_param(p_ase_info, codec_id, p_cfg, &tgt_latency) != BT_STS_SUCCESS)
    {
        app_gaf_free_buff(p_param);
        return BT_STS_FAILED;
    }

    p_param->con_lid = p_ase_info->con_lid;
    p_param->ase_id = p_ase_info->ase_instance_idx;
    p_param->fast_enable.cfg_id = cfg_id;
    p_param->fast_enable.grp_lid = p_ase_info->cig_id;
    p_param->fast_enable.cis_id = p_ase_info->cis_id;
    p_param->fast_enable.tgt_phy = p_app_ascc_env->phy;
    p_param->fast_enable.tgt_latency = tgt_latency;
    memcpy(p_param->fast_enable.codec_id, p_ase_info->codec_id.codec_id, sizeof(p_ase_info->codec_id.codec_id));

    // Codec Cfg
    p_cc = (gen_aud_cc_t *)(p_param + 1);
    p_param->fast_enable.p_codec_cfg = p_cc;
    p_cc->basic_cc_param = *(gen_aud_codec_cfg_param_t *)(&p_ase_info->p_cfg->param);
    p_cc->add_cc_param.len = p_ase_info->p_cfg->add_cfg.len;
    memcpy(p_cc->add_cc_param.data, p_ase_info->p_cfg->add_cfg.data, p_ase_info->p_cfg->add_cfg.len);

    // Qos Cfg
    app_bap_uc_cli_fill_qos_cfg_test_param(&p_param->fast_enable.qos_cfg_param,
                                           &p_param->fast_enable.cis_test_param,
                                           p_ase_info, p_grp_info);

    if (p_ase_info->p_metadata == NULL)
    {
        p_ase_info->p_metadata = (app_gaf_bap_cfg_metadata_t *)app_gaf_malloc_buff(sizeof(app_gaf_bap_cfg_metadata_t));
    }

    if (p_ase_info->p_metadata == NULL)
    {
        app_gaf_free_buff(p_param);
        return BT_STS_NO_RESOURCES;
    }

    // Enable
    p_ase_info->p_metadata->param.context_bf = context_bf;
    p_ase_info->p_metadata->add_metadata.len = 0;

    p_md = (gen_aud_metadata_t *)((uint32_t)p_cc + sizeof(gen_aud_cc_t) + p_ase_info->p_cfg->add_cfg.len);

    p_param->fast_enable.p_metadata = p_md;

    gen_aud_init_metadata(p_md);

    p_md->basic_metadata.streaming_audio_context = context_bf;
    p_md->add_metadata.len = 0;

    uint16_t status = bap_uc_cli_ase_operation(ASCS_OPCODE_FAST_ENABLE, 1, p_param);

    app_gaf_free_buff(p_param);

    return status;
}

static void app_bap_ascc_cb_discovery_cmp(uint8_t con_lid, uint16_t err_code)
{
    LOG_I("%s con_lid = %d, status = %d", __func__, con_lid, err_code);
}

static void app_bap_ascc_cb_bond_data(uint8_t con_lid, const bap_uc_cli_ascc_prf_svc_t *p_svc_info)
{
    LOG_D("app_bap uc_cli uc bond con_lid = %d, shdl = %d, ehdl = %d", con_lid,
          p_svc_info->svc_range.shdl, p_svc_info->svc_range.ehdl);

    // Register cp ntf
    bap_uc_cli_ascs_prepare_ase_cp(con_lid);
    // Register ase ntf
    bap_uc_cli_ascs_prepare_ase(con_lid, p_svc_info->num_sink_ase + p_svc_info->num_src_ase, false, true);
    // Read ase value for first time after discovery
    bap_uc_cli_ascs_prepare_ase(con_lid, p_svc_info->num_sink_ase + p_svc_info->num_src_ase, true, false);
}

static void app_bap_ascc_cb_set_cfg_cmp_evt(uint8_t con_lid, uint8_t char_type, uint16_t err_code)
{
    LOG_I("%s, %d, %d, %d", __func__, con_lid, char_type, err_code);
}

static void app_bap_ascc_cb_ase_err_state_ind(uint8_t con_lid, uint8_t ase_id, uint8_t ase_state,
                                              uint16_t err_code)
{
    LOG_E("d(%d) ase_id %d err occured!!! %d, disconnect it", con_lid, ase_id, err_code);

    if (!app_bap_uc_cli_is_already_bonded(con_lid))
    {
        LOG_D("%s the specified con[%d] has not beed bonded", __func__, con_lid);
        return;
    }

#if 0
    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

        if (p_ase_info->con_lid == con_lid)
        {
            app_bap_uc_cli_stream_release(p_ase_info->ase_lid);
        }
    }
#else
    app_ble_start_disconnect(con_lid);
#endif
}

static void app_bap_ascc_cb_ase_cp_op_cmp_evt(uint8_t con_lid, uint8_t op_code, uint8_t ase_id,
                                              uint16_t err_code, uint8_t cp_rsp_code, uint8_t reason)
{
    LOG_I("uc_cli_cmp_evt_handler: con_lid = %d, opcode = %d status = %d, cp_rsp = %d,reason = %d, ase_id = %d",
          con_lid, op_code, err_code, cp_rsp_code, reason, ase_id);

    /* Report cmd cmp evt here if the command failed.
    *  otherwise report when the ASE state changes
    */
    uint8_t ase_lid = app_bap_uc_cli_get_exist_ase_lid_by_ase_instance_idx(con_lid, ase_id);

    if (err_code)
    {
        app_gaf_bap_ascc_cmd_cmp_t cmd_info;
        cmd_info.op_code = op_code;
        cmd_info.status = err_code;
        cmd_info.con_lid = con_lid;
        cmd_info.ase_lid = ase_lid;

        app_gaf_mobile_evt_report(APP_GAF_ASCC_CMD_CMP_IND, (void *)&cmd_info, sizeof(cmd_info));
    }

    if (err_code == 0 && cp_rsp_code == 0 && reason == 0)
    {
        app_bap_ascc_ase_state_change_timer_op(true, con_lid, ase_id);
    }
}

static void app_bap_ascc_cb_ase_idle_state_ind(uint8_t con_lid, uint8_t ase_id, uint8_t direction)
{
    uint8_t ase_lid = app_bap_uc_cli_get_exist_ase_lid_by_ase_instance_idx(con_lid, ase_id);
    app_bap_ascc_ase_t *p_ase_info = NULL;
    app_gaf_uc_cli_found_ind_t fond_ase;

    if (ASCS_INVALID_ASE_INDEX == ase_lid)
    {
        ase_lid = ase_id - ASCS_ASE_ID_MIN + con_lid * APP_BAP_DFT_ASCC_NB_ASE_CFG;

        fond_ase.con_lid   = con_lid;
        fond_ase.ase_id    = ase_lid;
        fond_ase.direction = direction;
        app_gaf_mobile_evt_report(APP_GAF_ASCC_ASE_FOUND_IND, (void *)&fond_ase, sizeof(fond_ase));
    }

    if (ASCS_INVALID_ASE_INDEX != ase_lid)
    {
        p_ase_info = &p_app_ascc_env->ase_info[ase_lid];
        p_ase_info->con_lid = con_lid;
        p_ase_info->ase_instance_idx = ase_id;
    }
    else
    {
        LOG_E("%s cannot find valid con_lid = %d, ase id = %d, direction = %d", __func__, con_lid, ase_id,
              direction);
        return;
    }

    p_ase_info->direction = direction;

    uint8_t old_state = p_ase_info->ase_state;

    app_bap_uc_cli_update_ase_state(p_ase_info, ASCS_ASE_STATE_IDLE, old_state);

    if (old_state == ASCS_ASE_STATE_RELEASING)
    {
        app_gaf_bap_ascc_cmd_cmp_t cmd_info;
        cmd_info.op_code = ASCS_OPCODE_RELEASE;
        cmd_info.status = 0;
        cmd_info.con_lid = con_lid;
        cmd_info.ase_lid = p_ase_info->ase_lid;
        app_gaf_mobile_evt_report(APP_GAF_ASCC_CMD_CMP_IND, (void *)&cmd_info, sizeof(cmd_info));
    }

    // Free mem
    if (p_ase_info->p_cfg != NULL)
    {
        app_gaf_free_buff(p_ase_info->p_cfg);
        p_ase_info->p_cfg = NULL;
    }

    if (p_ase_info->p_cfg != NULL)
    {
        app_gaf_free_buff(p_ase_info->p_metadata);
        p_ase_info->p_cfg = NULL;
    }

    if (p_ase_info->p_metadata != NULL)
    {
        app_gaf_free_buff(p_ase_info->p_metadata);
        p_ase_info->p_metadata = NULL;
    }
}

static void app_bap_ascc_cb_ase_codec_cfg_state_ind(uint8_t con_lid, uint8_t ase_id, uint8_t direction,
                                                    const uint8_t *codec_id,
                                                    const gen_aud_cc_ptr_t *p_codec_cfg, const bap_uc_cli_ase_qos_req_t *p_qos_req)
{
    uint8_t ase_lid = app_bap_uc_cli_get_exist_ase_lid_by_ase_instance_idx(con_lid, ase_id);

    if (ase_lid == ASCS_INVALID_ASE_INDEX)
    {
        app_bap_ascc_cb_ase_idle_state_ind(con_lid, ase_id, direction);
        ase_lid = app_bap_uc_cli_get_exist_ase_lid_by_ase_instance_idx(con_lid, ase_id);
    }

    if (ase_lid == ASCS_INVALID_ASE_INDEX)
    {
        return;
    }

    app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

    uint8_t old_state = p_ase_info->ase_state;
    // If uc srv restore ase state to codec cfg, so local value is invalid
    // TODO: maybe uc srv changes codec cfg params, so we need update it
    // ase stm also should update, when it is idle state, ase stm is NULL
    if (p_ase_info->p_cfg == NULL)
    {
        uint8_t add_cc_len = p_codec_cfg->add_cc_param_ptr.data != NULL ? p_codec_cfg->add_cc_param_ptr.len : 0;

        /// alloc mem for ase-bap_cfg
        p_ase_info->p_cfg = (app_gaf_bap_cfg_t *)app_gaf_malloc_buff(sizeof(*p_ase_info->p_cfg) + add_cc_len);

        if (NULL == p_ase_info->p_cfg)
        {
            LOG_D("app_bap uc cli ase state ind, codec cfg malloc failed");
            return;
        }

        memcpy(&p_ase_info->p_cfg->param, &p_codec_cfg->basic_cc_param,
               sizeof(p_codec_cfg->basic_cc_param));

        if (add_cc_len != 0)
        {
            p_ase_info->p_cfg->add_cfg.len = add_cc_len;
            memcpy(p_ase_info->p_cfg->add_cfg.data, p_codec_cfg->add_cc_param_ptr.data, add_cc_len);
        }

        memcpy(&p_ase_info->codec_id, codec_id, sizeof(app_gaf_codec_id_t));
    }

    app_bap_uc_cli_qos_req_parse(p_ase_info, p_qos_req);

    app_bap_uc_cli_update_ase_state(p_ase_info, ASCS_ASE_STATE_CODEC_CONFIGURED, old_state);

    LOG_D("app_bap_uc_cli Codec Configure OK, ase_lid = %d, state = %d", p_ase_info->ase_lid,
          p_ase_info->ase_state);

    if (old_state <= ASCS_ASE_STATE_QOS_CONFIGURED)
    {
        app_gaf_bap_ascc_cmd_cmp_t cmd_info;
        cmd_info.op_code = ASCS_OPCODE_CFG_CODEC;
        cmd_info.status = 0;
        cmd_info.con_lid = p_ase_info->con_lid;
        cmd_info.ase_lid = p_ase_info->ase_lid;
        app_gaf_mobile_evt_report(APP_GAF_ASCC_CMD_CMP_IND, (void *)&cmd_info, sizeof(cmd_info));
    }
}

static void app_bap_ascc_cb_ase_qos_cfg_state_ind(uint8_t con_lid, uint8_t ase_id, uint8_t cig_id,
                                                  uint8_t cis_id, const bap_uc_cli_ase_qos_cfg_t *p_qos_cfg)
{
    app_gaf_bap_ascc_cmd_cmp_t cmd_info;
    uint8_t ase_lid = app_bap_uc_cli_get_exist_ase_lid_by_ase_instance_idx(con_lid, ase_id);

    if (ase_lid == ASCS_INVALID_ASE_INDEX)
    {
        return;
    }

    app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

    uint8_t old_state = p_ase_info->ase_state;

    app_bap_uc_cli_update_ase_state(p_ase_info, ASCS_ASE_STATE_QOS_CONFIGURED, old_state);

    LOG_D("app_bap_uc_cli QOS Configure OK, ase_lid = %d, state = %d", p_ase_info->ase_lid,
          p_ase_info->ase_state);

    p_ase_info->cis_id = cis_id;
    p_ase_info->cig_id = cig_id;

    cmd_info.status = 0;
    cmd_info.con_lid = p_ase_info->con_lid;
    cmd_info.ase_lid = p_ase_info->ase_lid;

    if (old_state == ASCS_ASE_STATE_CODEC_CONFIGURED)
    {
        cmd_info.op_code = ASCS_OPCODE_CFG_QOS;
    }
    else if (old_state == ASCS_ASE_STATE_STREAMING || old_state == ASCS_ASE_STATE_DISABLING)
    {
        // Another direction is not in streaming state, should wait until cis disconnected
        if (p_ase_info->cis_hdl != ASCS_INVALID_CIS_HDL
                && app_bap_uc_cli_get_ready_for_stream_ase_lid(con_lid, (p_ase_info->direction + 1) % 2) == APP_GAF_INVALID_CON_LID)
        {
            p_app_ascc_env->ase_lid_pending_disc |= CO_BIT_MASK(ase_lid);
            return;
        }
        else
        {
            p_app_ascc_env->ase_lid_pending_disc &= ~CO_BIT_MASK(ase_lid);
        }

        cmd_info.op_code = ASCS_OPCODE_DISABLE;
    }

    app_gaf_mobile_evt_report(APP_GAF_ASCC_CMD_CMP_IND, (void *)&cmd_info, sizeof(cmd_info));
}

static void app_bap_ascc_cb_ase_state_metadata_ind(uint8_t con_lid, uint8_t ase_id,
                                                   uint8_t ase_state,
                                                   const gen_aud_metadata_t *p_metadata)
{
    uint8_t ase_lid = app_bap_uc_cli_get_exist_ase_lid_by_ase_instance_idx(con_lid, ase_id);

    if (ase_lid == ASCS_INVALID_ASE_INDEX)
    {
        return;
    }

    app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

    uint8_t old_state = p_ase_info->ase_state;

    app_bap_uc_cli_update_ase_state(p_ase_info, ase_state, old_state);

    if ((old_state == ASCS_ASE_STATE_ENABLING) &&
            (ase_state == ASCS_ASE_STATE_STREAMING))
    {
        LOG_I("app_bap_uc_cli ENABLE OK");
        app_gaf_bap_ascc_cmd_cmp_t cmd_info;
        cmd_info.op_code = ASCS_OPCODE_ENABLE;
        cmd_info.status = 0;
        cmd_info.con_lid = p_ase_info->con_lid;
        cmd_info.ase_lid = p_ase_info->ase_lid;
        app_gaf_mobile_evt_report(APP_GAF_ASCC_CMD_CMP_IND, (void *)&cmd_info, sizeof(cmd_info));
    }
}

#if (DSA_LE_SUPPORT)
static void app_bap_ascc_cb_cig_created_handler(uint8_t grp_lid, uint8_t cig_id,
                                                const bap_uc_cli_cig_info_t *created)
{
    uint8_t cis_id = 0;
    uint8_t cis_num = created->cis_cnt;
    CHECK_SIZE_TYPE(app_gaf_cis_upd_cfg_t, sizeof(bap_cis_upd_cfg_t));
    CHECK_SIZE_TYPE(app_gaf_cig_upd_cfg_t, sizeof(bap_cig_update_cfg_t));

    app_bap_ascc_grp_t *p_grp_info = &p_app_ascc_env->grp_info[grp_lid];

    bap_cis_upd_cfg_t *p_cfg = app_gaf_malloc_buff(sizeof(bap_cis_upd_cfg_t) * cis_num +
                                                   sizeof(bap_cis_update_cfg_t) * cis_num);

    if (p_cfg == NULL)
    {
        return;
    }

    bap_uc_cli_update_cig_params_t cig_upd_param = {0};
    bap_cis_update_cfg_t *p_cis_upd_cfg = (bap_cis_update_cfg_t *)((uint32_t)p_cfg + sizeof(bap_cis_upd_cfg_t) * cis_num);

    cig_upd_param.p_update_cfg = (bap_cig_update_cfg_t *)&p_grp_info->cig_upd_cfg;
    cig_upd_param.update_offset_1_25ms = APP_BAP_DFT_TEST_UPDATE_OFFSET_1_25MS;
    cig_upd_param.test_anchor_offset_us = APP_BAP_DFT_TEST_CIS_UPD_OFFSET_US;
    cig_upd_param.test_fast_update_flag = APP_BAP_DFT_TEST_FAST_UPDATE_FLAG;

    for (cis_id = 0; cis_id < created->cis_cnt; cis_id++)
    {
        p_cis_upd_cfg[cis_id].cfg = p_cfg + cis_id;
        *(p_cfg + cis_id) = *(bap_cis_upd_cfg_t *)(p_grp_info->p_cis_upd_cfg + cis_id);
        (p_cfg + cis_id)->cis_hdl = created->cis[cis_id].cis_hdl;
    }

    bap_uc_cli_set_uc_group_update_cfg(grp_lid, APP_BAP_DFT_CIG_UPDATE_CFG_ID,
                                       &cig_upd_param, p_cis_upd_cfg);

    app_gaf_free_buff(p_cfg);
}
#endif /* DSA_LE_SUPPORT */

static void app_bap_ascc_cb_cig_status_evt(uint8_t cig_evt, uint8_t grp_lid, uint8_t cig_id,
                                           uint8_t cfg_id, uint16_t err_code, const bap_uc_cli_cig_info_t *created)
{
    app_gaf_bap_ascc_grp_state_t cig_status =
    {
        .cig_grp_lid = grp_lid,
        .status = err_code,
    };

    LOG_I("app_bap uc_cli cig evt %d, grp_lid %d, cig_id %d, cfg_id %d, err %d",
          cig_evt, grp_lid, cig_id, cfg_id, err_code);

    if (cig_evt == BAP_UC_CLI_CIG_EVENT_REMOVED)
    {
        cig_status.isCreate = false;

        app_gaf_mobile_evt_report(APP_GAF_ASCC_CIS_GRP_STATE_IND, (void *)&cig_status,  sizeof(cig_status));
    }
    else if (cig_evt == BAP_UC_CLI_CIG_EVENT_CREATED)
    {
        cig_status.isCreate = true;

        app_gaf_mobile_evt_report(APP_GAF_ASCC_CIS_GRP_STATE_IND, (void *)&cig_status,  sizeof(cig_status));

#if (DSA_LE_SUPPORT)
        if (err_code == BT_STS_SUCCESS && created != NULL)
        {
            app_bap_ascc_cb_cig_created_handler(grp_lid, cig_id, created);
        }
#endif /* DSA_LE_SUPPORT */

    }
}

static void app_bap_ascc_cb_cis_quality_event(uint8_t ase_num, const uint8_t *ase_lid_list, uint16_t cis_hdl,
                                              const bap_iso_quality_info_t *p_cis_quality, uint16_t err_code)
{
    app_gaf_iso_quality_rpt_evt_t cis_quality =
    {
        .ase_lid_sink = APP_GAF_INVALID_ANY_LID,
        .ase_lid_src = APP_GAF_INVALID_ANY_LID,
        .status = err_code,
        .cis_hdl = cis_hdl,
    };

    uint8_t idx = 0;

    app_bap_ascc_ase_t *p_ase_info = NULL;

    for (idx = 0; idx < ase_num; idx++)
    {
        p_ase_info = &p_app_ascc_env->ase_info[ase_lid_list[idx]];

        if (p_ase_info->direction == (uint8_t)BAP_DIRECTION_SINK)
        {
            cis_quality.ase_lid_sink = p_ase_info->ase_lid;
        }
        else
        {
            cis_quality.ase_lid_src = p_ase_info->ase_lid;
        }

        cis_quality.con_lid = p_ase_info->con_lid;
    }

    if (p_cis_quality != NULL)
    {
        /// Number of packets transmitted and unacked
        cis_quality.tx_unacked_packets = p_cis_quality->tx_unacked_packets;
        /// Number of flushed transmitted packets
        cis_quality.tx_flushed_packets = p_cis_quality->tx_flushed_packets;
        /// Number of packets transmitted during last subevent
        cis_quality.tx_last_subevent_packets = p_cis_quality->tx_last_subevent_packets;
        /// Number of retransmitted packets
        cis_quality.retx_packets = p_cis_quality->retransmitted_packets;
        /// Number of packets received with a CRC error
        cis_quality.crc_error_packets = p_cis_quality->crc_error_packets;
        /// Number of unreceived packets
        cis_quality.rx_unrx_packets = p_cis_quality->rx_unreceived_packets;
        /// Number of duplicate packets received
        cis_quality.duplicate_packets = p_cis_quality->duplicate_packets;
    }

    app_gaf_mobile_evt_report(APP_GAF_ASCC_CIS_QUALITY_IND, (void *)&cis_quality, sizeof(cis_quality));
}

static void app_bap_ascc_cb_cis_status_evt(enum bap_uc_cli_cis_event cis_evt, uint16_t err_code,
                                           const bap_uc_cli_cis_info_t *p_cis_info)
{
    if (p_cis_info == NULL)
    {
        LOG_E("%s", __func__);
        return;
    }

    uint8_t cig_id = p_cis_info->cig_id;
    uint8_t cis_id = p_cis_info->cis_id;
    uint16_t cis_hdl = p_cis_info->cis_hdl;
    const bap_cis_timing_t *p_cis_timing = p_cis_info->cis_timing;

    LOG_I("cis_status = %d, cis_hdl = 0x%x, cig_id = %d, cis_id = %d", err_code, cis_hdl, cig_id,
          cis_id);

    uint8_t ase_lid_list[APP_BAP_DFT_ASCC_TOTAL_NB_ASE_CFG] = {0};

    uint8_t ase_num = app_bap_uc_cli_get_exist_ase_lid_list_by_cis_id(cig_id, cis_id, ase_lid_list);

    uint8_t idx = 0;

    app_bap_ascc_ase_t *p_ase_info = NULL;

    if (cis_evt == BAP_UC_CLI_CIS_EVENT_QUALITY_INFO)
    {
        app_bap_ascc_cb_cis_quality_event(ase_num, ase_lid_list, cis_hdl, p_cis_info->cis_quality, err_code);
        return;
    }

    for (idx = 0; idx < ase_num; idx++)
    {
        p_ase_info = &p_app_ascc_env->ase_info[ase_lid_list[idx]];

        LOG_I("%s ase_lid_%s = %d", __func__,
              (p_ase_info->direction == (uint8_t)BAP_DIRECTION_SINK ? "sink" : "src"), p_ase_info->ase_lid);

        if (cis_evt == BAP_UC_CLI_CIS_EVENT_CONNECTED)
        {
            p_ase_info->cis_hdl = cis_hdl;
            p_ase_info->cig_sync_delay = p_cis_timing->cig_sync_delay_us;
            p_ase_info->cis_sync_delay = p_cis_timing->cis_sync_delay_us;
            p_ase_info->bn_m2s = p_cis_timing->bn_c2p;
            p_ase_info->bn_s2m = p_cis_timing->bn_p2c;
            p_ase_info->iso_interval_us = p_cis_timing->iso_interval_1_25ms * 1250;

            app_gaf_uc_cli_cis_state_ind_t cis_status =
            {
                .con_lid = p_ase_info->con_lid,
                .cis_id = cis_id,
                .grp_lid = cig_id,
                .conhdl = cis_hdl,
                .cig_config.iso_intv_frames = p_cis_timing->iso_interval_1_25ms,
                .cig_config.sync_delay_us = p_cis_timing->cig_sync_delay_us,
                .cig_config.tlatency_m2s_us = p_cis_timing->transport_latency_c2p_us,
                .cig_config.tlatency_s2m_us = p_cis_timing->transport_latency_p2c_us,
                .cis_config.max_pdu_m2s = p_cis_timing->max_pdu_c2p,
                .cis_config.max_pdu_s2m = p_cis_timing->max_pdu_p2c,
                .cis_config.bn_m2s = p_cis_timing->bn_c2p,
                .cis_config.bn_s2m = p_cis_timing->bn_p2c,
                .cis_config.ft_m2s = p_cis_timing->ft_c2p,
                .cis_config.ft_s2m = p_cis_timing->ft_p2c,
                .cis_config.nse = p_cis_timing->nse,
            };

            app_gaf_mobile_evt_report(APP_GAF_ASCC_CIS_ESTABLISHED_IND, (void *)&cis_status,
                                      sizeof(cis_status));
        }
        else if (cis_evt == BAP_UC_CLI_CIS_EVENT_DISCONNECTED)
        {
            if (p_ase_info->cis_hdl == ASCS_INVALID_CIS_HDL)
            {
                continue;
            }

            p_ase_info->cis_hdl = ASCS_INVALID_CIS_HDL;

            app_gaf_uc_cli_cis_state_ind_t cis_status =
            {
                .con_lid = p_ase_info->con_lid,
                .cis_id = cis_id,
                .grp_lid = cig_id,
                .conhdl = cis_hdl,
                .reason = (uint8_t)err_code,
            };

            app_gaf_mobile_evt_report(APP_GAF_ASCC_CIS_DISCONNETED_IND, (void *)&cis_status,
                                      sizeof(cis_status));

            if ((p_app_ascc_env->ase_lid_pending_disc & CO_BIT_MASK(ase_lid_list[idx])) == 0)
            {
                continue;
            }

            p_app_ascc_env->ase_lid_pending_disc &= ~CO_BIT_MASK(ase_lid_list[idx]);

            app_gaf_bap_ascc_cmd_cmp_t cmd_info =
            {
                .op_code = ASCS_OPCODE_DISABLE,
                .con_lid = p_ase_info->con_lid,
                .ase_lid = ase_lid_list[idx],
            };

            app_gaf_mobile_evt_report(APP_GAF_ASCC_CMD_CMP_IND, (void *)&cmd_info, sizeof(cmd_info));
        }
        else
        {
            /// TODO: Rejected
        }
    }
}

static void app_bap_ascc_cb_iso_dp_status_evt(bool is_setup, uint8_t con_lid, uint8_t ase_id,
                                              uint16_t err_code)
{
    LOG_I("iso_dp_is_setup = %d, con_lid = %d, ase_id = %d, status = %d", is_setup, con_lid, ase_id,
          err_code);
}

static void app_bap_ascc_cleanup_ase_found(uint8_t con_lid)
{
    uint8_t ase_lid = 0;

    for (ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

        if (p_ase_info->con_lid == con_lid)
        {
            app_bap_uc_cli_update_ase_state(p_ase_info, ASCS_ASE_STATE_MAX, p_ase_info->ase_state);
        }
    }
}

static void app_bap_ascc_cb_prf_status_event(uint8_t con_lid, bool is_central, gatt_prf_status_event_e event)
{
    // Cleanup ASE record
    if (event == GATT_PRF_STATUS_EVENT_CLOSED && is_central)
    {
        LOG_I("uc cli disconnected with con_lid = %d", con_lid);
        // Stop ase state change timer
        app_bap_ascc_ase_state_change_timer_op(false, con_lid, 0);
        // We clear ase info after all things done
        bt_exec_async_1(true, app_bap_ascc_cleanup_ase_found, bt_fixed_param(con_lid));
    }
    else if (event == GATT_PRF_STATUS_EVENT_SVC_CHANGED && is_central == true)
    {
        // TODO:
    }
}

#if (DSA_LE_SUPPORT)
static void app_bap_ascc_cb_cig_update_req_event(uint8_t grp_lid, uint8_t cig_id, uint8_t cis_id,
                                                 uint16_t cis_hdl, uint8_t cfg_id, uint8_t con_lid)
{
    /// TODO:Test

    LOG_I("%s %d, %d, 0x%x, %d, %d", __func__, cig_id, cis_id, cis_hdl, cfg_id, con_lid);

    if (cfg_id > APP_BAP_DFT_CIG_UPDATE_CFG_ID)
    {
        bap_uc_cli_cig_update_request_cfm(cis_hdl, cfg_id, BT_LL_ERR_UNSUPPORTED, 0);
        return;
    }

    uint8_t idx = 0;
    uint8_t ase_lid_list[APP_BAP_DFT_ASCC_TOTAL_NB_ASE_CFG] = {0};

    uint8_t ase_num = app_bap_uc_cli_get_exist_ase_lid_list_by_cis_id(cig_id, cis_id, ase_lid_list);

    if (ase_num == 0)
    {
        bap_uc_cli_cig_update_request_cfm(cis_hdl, cfg_id, BT_LL_ERR_UNSPECIFIED_ERROR, 0);
        return;
    }

    bap_uc_cli_cig_update_request_cfm(cis_hdl, cfg_id, 0, 0);

    for (idx = 0; idx < ase_num; idx++)
    {
        app_bap_uc_cli_fast_enable_while_streaming(ase_lid_list[idx], cfg_id, APP_GAF_BAP_CONTEXT_TYPE_MEDIA);
    }
}

static void app_bap_ascc_cb_ascs_features_event(uint8_t con_lid, uint8_t feat_bf, uint16_t err_code)
{
    LOG_I("%s con_lid:%d ascs_feat_bf:0x%x err_code:0x%x", __func__, con_lid, feat_bf, err_code);
}
#endif /* DSA_LE_SUPPORT */

static const bap_uc_cli_ascc_evt_cb_t ascc_evt_cb =
{
    .cb_discovery_cmp = app_bap_ascc_cb_discovery_cmp,
    .cb_bond_data = app_bap_ascc_cb_bond_data,
    .cb_set_cfg_cmp = app_bap_ascc_cb_set_cfg_cmp_evt,
    .cb_ase_state_err = app_bap_ascc_cb_ase_err_state_ind,
    .cb_ase_cp_op_cmp = app_bap_ascc_cb_ase_cp_op_cmp_evt,
    .cb_ase_idle = app_bap_ascc_cb_ase_idle_state_ind,
    .cb_ase_codec_cfg = app_bap_ascc_cb_ase_codec_cfg_state_ind,
    .cb_ase_qos_cfg = app_bap_ascc_cb_ase_qos_cfg_state_ind,
    .cb_ase_metadata = app_bap_ascc_cb_ase_state_metadata_ind,
    .cb_cig_status = app_bap_ascc_cb_cig_status_evt,
    .cb_cis_status = app_bap_ascc_cb_cis_status_evt,
    .cb_iso_dp_status = app_bap_ascc_cb_iso_dp_status_evt,
    .cb_prf_status_event = app_bap_ascc_cb_prf_status_event,
#if (DSA_LE_SUPPORT)
    .cb_cig_update_req = app_bap_ascc_cb_cig_update_req_event,
    .cb_ascs_feats = app_bap_ascc_cb_ascs_features_event,
#endif /* DSA_LE_SUPPORT */
};

int app_bap_uc_cli_init(void)
{
    LOG_I("%s", __func__);

    bap_uc_cli_ascc_init_cfg_t ascc_init_cfg =
    {
        .pref_mtu = APP_GAF_DFT_PREF_MTU,
        .cp_write_reliable = false,
        .cis_retry_cnt = 1,
        .ase_num_supp = APP_BAP_DFT_ASCC_NB_ASE_CFG,
    };

    return bap_uc_cli_ascc_init(&ascc_init_cfg, &ascc_evt_cb);
}

int app_bap_uc_cli_deinit(void)
{
    LOG_I("%s", __func__);

    return bap_uc_cli_ascc_deinit();
}

int app_bap_uc_cli_info_init(void)
{
    LOG_I("%s", __func__);

    if (p_app_ascc_env != NULL)
    {
        return BT_STS_SUCCESS;
    }

    uint16_t size = sizeof(app_bap_ascc_env_t) + APP_BAP_DFT_ASCC_TOTAL_NB_ASE_CFG * sizeof(app_bap_ascc_ase_t);
    p_app_ascc_env = (app_bap_ascc_env_t *)app_gaf_malloc_buff(size);
    if (NULL == p_app_ascc_env)
    {
        LOG_D("app_bap uc cli env init malloc error");
        return BT_STS_NO_RESOURCES;
    }

    memset(p_app_ascc_env, 0, size);
    p_app_ascc_env->nb_ases_cfg = APP_BAP_DFT_ASCC_TOTAL_NB_ASE_CFG;
    p_app_ascc_env->phy_bf = APP_BAP_DFT_ASCC_SUPP_PHY_BF;
    p_app_ascc_env->phy = APP_BAP_DFT_ASCC_PRFE_PHY;
    p_app_ascc_env->rates_bf = APP_BAP_DFT_ASCC_PRFE_RATES_BF;
    p_app_ascc_env->ase_info = (app_bap_ascc_ase_t *)((uint32_t)p_app_ascc_env + sizeof(app_bap_ascc_env_t));

    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase = &p_app_ascc_env->ase_info[ase_lid];
        p_ase->con_lid = (ase_lid / APP_BAP_DFT_ASCC_NB_ASE_CFG);
        p_ase->ase_state = ASCS_ASE_STATE_MAX;
        p_ase->direction = APP_GAF_DIRECTION_MAX;
        p_ase->cis_id = GATT_INVALID_IDX;
        p_ase->cis_hdl = GATT_INVALID_HDL;
        p_ase->ase_instance_idx = (ase_lid % APP_BAP_DFT_ASCC_NB_ASE_CFG) + ASCS_ASE_ID_MIN;
        p_ase->ase_lid = ase_lid;
    }

    return BT_STS_SUCCESS;
}

int app_bap_uc_cli_info_deinit(void)
{
    LOG_I("%s", __func__);

    if (p_app_ascc_env == NULL)
    {
        return BT_STS_SUCCESS;
    }

    app_bap_ascc_grp_t *p_grp_info = p_app_ascc_env->grp_info;

    for (uint8_t ase_lid = 0; ase_lid < p_app_ascc_env->nb_ases_cfg; ase_lid++)
    {
        app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];
        // Free mem
        if (p_ase_info->p_cfg != NULL)
        {
            app_gaf_free_buff(p_ase_info->p_cfg);
        }

        if (p_ase_info->p_cfg != NULL)
        {
            app_gaf_free_buff(p_ase_info->p_metadata);
        }

        if (p_ase_info->p_metadata != NULL)
        {
            app_gaf_free_buff(p_ase_info->p_metadata);
        }
    }

    for (uint8_t grp_lid = 0; grp_lid < p_app_ascc_env->nb_cig_grp; grp_lid++, p_grp_info++)
    {
        if (p_grp_info->p_cis_param != NULL)
        {
            app_gaf_free_buff((void *)p_grp_info->p_cis_param);
        }
    }

    if (p_app_ascc_env->nb_cig_grp != 0)
    {
        app_gaf_free_buff(p_app_ascc_env->grp_info);
    }

    for (uint8_t con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
    {
        app_bap_ascc_ase_state_change_timer_op(false, con_lid, 0);
    }

    app_gaf_free_buff(p_app_ascc_env);

    p_app_ascc_env = NULL;

    return BT_STS_SUCCESS;
}

int app_bap_uc_cli_restore_vendor_bond_data(uint8_t con_lid)
{
    enum { ascs_svc_char_num = 0x05 };
    /// Content description structure for Audio Stream Control Service
    static const struct app_gaf_bap_ascs_info
    {
        /// Service description
        app_gaf_prf_svc_t svc_info;
        /// Characteristics description
        app_gaf_prf_char_t char_info[ascs_svc_char_num];
        /// Descriptors description
        app_gaf_prf_desc_t desc_info[ascs_svc_char_num];
        /// Characteristic UUID list
        uint16_t char_uuid_list[ascs_svc_char_num];
    } ascs_svc_info =
    {
        {
            0x4E00, 0x4E0F
        },
        {
            {0x4E02, 0x1C}, {0x4E05, 0x12}, {0x4E08, 0x12}, {0x4E0B, 0x12}, {0x4E0E, 0x12},
        },
        {
            {0x4E03}, {0x4E06}, {0x4E09}, {0x4E0C}, {0x4E0F},
        },
        {
            GATT_CHAR_UUID_ASE_CTRL_POINT, GATT_CHAR_UUID_SINK_ASE,
            GATT_CHAR_UUID_SINK_ASE, GATT_CHAR_UUID_SOURCE_ASE, GATT_CHAR_UUID_SOURCE_ASE,
        },
    };

    return app_gaf_restore_service_bond_data(con_lid, GATT_UUID_ASC_SERVICE, &ascs_svc_info.svc_info,
                                             ascs_svc_char_num, ascs_svc_info.char_info,
                                             ascs_svc_info.desc_info, ascs_svc_info.char_uuid_list);
}

#if 0
int app_bap_uc_cli_check_disonnect_cis(uint8_t ase_lid)
{
    app_bap_ascc_ase_t *p_ase_info = &p_app_ascc_env->ase_info[ase_lid];

    if (p_ase_info == NULL)
    {
        return BT_STS_NOT_FOUND;
    }

    return bap_uc_cli_disconnect_ase_cis(p_ase_info->con_lid, p_ase_info->ase_instance_idx);
}
#endif

int app_bap_uc_cli_read_cis_quality(uint8_t ase_lid)
{
    app_bap_ascc_ase_t *p_ase_info = app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);

    if (p_ase_info == NULL)
    {
        return BT_STS_NOT_FOUND;
    }

    if (p_ase_info->ase_state != APP_GAF_BAP_UC_ASE_STATE_STREAMING)
    {
        return BT_STS_NOT_ALLOW;
    }

    return bap_uc_cli_read_quality_request(p_ase_info->con_lid, p_ase_info->ase_instance_idx);
}

#endif
#endif

/// @} APP
