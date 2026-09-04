/***************************************************************************
 *
 * Copyright (c) 2015-2023 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#ifndef __BAP_UC_CLI_H__
#define __BAP_UC_CLI_H__

#include "gaf_cfg.h"
#include "generic_audio.h"

#include "gaf_prf.h"

#include "pacc.h"
#include "asc_common.h"

#include "bap_service.h"

#if (BAP_ASCC_ENABLE)

#define BAP_UC_CLI_CONNECTION_MAX                     (GAF_CONNECTION_MAX)

#define BAP_UC_CLI_ASCC_WR_CP_TIMEOUT_MS              (gaf_prf_get_rx_ntf_ind_timeout_in_ms())

#define BAP_UC_CLI_MAX_SUPP_ASE_NUM_PER_CONN          (0b1111)

#define BAP_UC_CLI_MAX_SUPP_CIS_RETRY_CNT             (0b11)

#define BAP_UC_CLI_MAX_SUPP_CIS_NUM                   (GAF_SUPP_MAX_CIS_NUM)

#define BAP_UC_CLI_MAX_CIS_NUM_PREPARE_IN_GRP         (BAP_UC_CLI_MAX_SUPP_CIS_NUM)

#define BAP_UC_CLI_MAX_UPDATE_CFG_NUM_IN_GRP          (BAP_CIS_MAX_UPDATE_CONFIGS)

/// CIS EVENT
enum bap_uc_cli_cis_event
{
    // CIS connected
    BAP_UC_CLI_CIS_EVENT_CONNECTED = 0,
    // CIS establish fail
    BAP_UC_CLI_CIS_EVENT_ESTB_FAILED,
    // CIS disconnected
    BAP_UC_CLI_CIS_EVENT_DISCONNECTED,
    /// Read ISO TX SYNC complete
    BAP_UC_CLI_CIS_EVENT_TX_SYNC_INFO,
    /// Read ISO quality complete
    BAP_UC_CLI_CIS_EVENT_QUALITY_INFO,
    // CIS updated success
    BAP_UC_CLI_CIS_EVENT_UPDATE_STATE,
};

/// CIS EVENT
enum cig_event
{
    // CIG created
    BAP_UC_CLI_CIG_EVENT_CREATED = 0,
    // CIS removed
    BAP_UC_CLI_CIG_EVENT_REMOVED,
    // CIG Config add
    BAP_UC_CLI_CIG_EVENT_CFG_ADDED,
    // CIG Config remove
    BAP_UC_CLI_CIG_EVENT_CFG_REMOVED,
};
#endif /// (BAP_ASCC_ENABLE)

#if (BAP_PACC_ENABLE)
/*BAP ROLE STRUCT REDEFINE*/
typedef pacc_prf_svc_t bap_uc_cli_pacc_svc_info_t;
typedef pacc_evt_cb_t bap_uc_cli_pacc_evt_cb_t;
#endif /// (BAP_PACC_ENABLE)

#if (BAP_ASCC_ENABLE)
typedef struct bap_uc_cli_prf_svc_info bap_uc_cli_ascc_prf_svc_t;
typedef struct bap_uc_cli_ase_qos_cfg_param bap_uc_cli_ase_qos_cfg_t;
typedef struct bap_uc_cli_ase_qos_req_param bap_uc_cli_ase_qos_req_t;

typedef struct
{
    /// Valid when state is complete
    const bap_cis_timing_t *cis_timing;
    /// UPSN
    uint16_t upsn;
    /// Update state
    uint8_t state;
} bap_uc_cli_cis_update_t;

typedef struct
{
    /// CIG ID
    uint8_t  cig_id;
    /// CIS ID
    uint8_t  cis_id;
    /// CIS handle
    uint16_t cis_hdl;
    /// CFG ID
    uint8_t  cfg_id;
    /// TL GRP ID
    uint8_t  tl_grp_id;
    /// CIS info union
    union
    {
        /// CIS timing info
        const bap_cis_timing_t *cis_timing;
        /// CIS TX Sync info (Valid when @see BAP_UC_CLI_CIS_EVENT_TX_SYNC_INFO)
        const bap_iso_tx_sync_info_t *cis_tx_sync;
        /// CIS ISO info (Valid when @see BAP_UC_CLI_CIS_EVENT_QUALITY_INFO)
        const bap_iso_quality_info_t *cis_quality;
        /// CIS update info (Valid when @see BAP_UC_CLI_CIS_EVENT_UPDATE_STATE)
        const bap_uc_cli_cis_update_t *cis_update;
    };
} bap_uc_cli_cis_info_t;

typedef struct
{
    /// CIS count in CIG
    uint8_t cis_cnt;
    /// CIS info
    struct
    {
        /// CIS ID
        uint8_t cis_id;
        /// CIS handle
        uint16_t cis_hdl;
    } cis[BAP_UC_CLI_MAX_SUPP_CIS_NUM];
} bap_uc_cli_cig_info_t;

/// Callback for ascs discovery cmp
typedef void (*bap_uc_cli_cb_discovery_cmp)(uint8_t con_lid, uint16_t err_code);
/// Callback for ascs bond data
typedef void (*bap_uc_cli_cb_bond_data)(uint8_t con_lid, const bap_uc_cli_ascc_prf_svc_t *p_svc_info);
/// Callback for ascc gatt set cfg cmp evt
typedef void (*bap_uc_cli_cb_set_cfg_cmp_evt)(uint8_t con_lid, uint8_t char_type, uint16_t err_code);
/// Callback for ascs ase state err occure
typedef void (*bap_uc_cli_cb_ase_err_state_ind)(uint8_t con_lid, uint8_t ase_id, uint8_t ase_state,
                                                uint16_t err_code);
/// Callback for ascs ase idle
typedef void (*bap_uc_cli_cb_ase_idle_state_ind)(uint8_t con_lid, uint8_t ase_id, uint8_t direction);
/// Callback for ascs ase codec configured
typedef void (*bap_uc_cli_cb_ase_codec_cfg_state_ind)(uint8_t con_lid, uint8_t ase_id, uint8_t direction,
                                                      const uint8_t *codec_id, const gen_aud_cc_ptr_t *p_codec_cfg,
                                                      const bap_uc_cli_ase_qos_req_t *p_qos_req);
/// Callback for ascs ase qos configured
typedef void (*bap_uc_cli_cb_ase_qos_cfg_state_ind)(uint8_t con_lid, uint8_t ase_id, uint8_t cig_id,
                                                    uint8_t cis_id, const bap_uc_cli_ase_qos_cfg_t *p_qos_cfg);
/// Callback for ascs enabling/disabling/streaming/releasing
typedef void (*bap_uc_cli_cb_ase_state_metadata_ind)(uint8_t con_lid, uint8_t ase_id, uint8_t ase_state,
                                                     const gen_aud_metadata_t *p_metadata);
/// Callback for ascs operation cmp evt
typedef void (*bap_uc_cli_cb_ase_cp_op_cmp_evt)(uint8_t con_lid, uint8_t op_code, uint8_t ase_id,
                                                uint16_t err_code, uint8_t cp_rsp_code, uint8_t reason);
/// Callback for ascs cig status report
typedef void (*bap_uc_cli_cb_set_cig_status_evt)(uint8_t cig_evt, uint8_t grp_lid, uint8_t cig_id,
                                                 uint8_t cfg_id, uint16_t err_code, const bap_uc_cli_cig_info_t *created);
/// Callback for ascs iso dp status evt
typedef void (*bap_uc_cli_cb_iso_dp_status_evt)(bool is_setup, uint8_t con_lid, uint8_t ase_id,
                                                uint16_t err_code);
/// Callback for ascs cis status evt
typedef void (*bap_uc_cli_cb_cis_status_evt)(enum bap_uc_cli_cis_event cis_evt, uint16_t err_code,
                                             const bap_uc_cli_cis_info_t *p_cis_info);
/// Callback function called when prf status event generated
typedef gatt_prf_status_event_callback bap_uc_cli_cb_prf_status_evt;
/// Callback for ascs cig update peripheral request
typedef void (*bap_uc_cli_cb_cig_update_req_evt)(uint8_t grp_lid, uint8_t cig_id, uint8_t cis_id,
                                                 uint16_t cis_hdl, uint8_t cfg_id, uint8_t con_lid);
/// Callback for ascs cis status evt
typedef void (*bap_uc_cli_cb_ascs_features_evt)(uint8_t con_lid,
                                                uint8_t feat_bf/* @see enum ascs_features_bf */, uint16_t err_code);

typedef struct bap_uc_cli_evt_callback
{
    /*ASCC GATT callback*/
    bap_uc_cli_cb_discovery_cmp cb_discovery_cmp;
    bap_uc_cli_cb_bond_data cb_bond_data;
    bap_uc_cli_cb_set_cfg_cmp_evt cb_set_cfg_cmp;
    /*ASE err callback*/
    bap_uc_cli_cb_ase_err_state_ind cb_ase_state_err;
    /*ASE CP op cmp callback*/
    bap_uc_cli_cb_ase_cp_op_cmp_evt cb_ase_cp_op_cmp;
    /*ASE state callback*/
    bap_uc_cli_cb_ase_idle_state_ind cb_ase_idle;
    bap_uc_cli_cb_ase_codec_cfg_state_ind cb_ase_codec_cfg;
    bap_uc_cli_cb_ase_qos_cfg_state_ind cb_ase_qos_cfg;
    bap_uc_cli_cb_ase_state_metadata_ind cb_ase_metadata;
    /*ISO callback*/
    bap_uc_cli_cb_set_cig_status_evt cb_cig_status;
    bap_uc_cli_cb_cis_status_evt cb_cis_status;
    bap_uc_cli_cb_iso_dp_status_evt cb_iso_dp_status;
    /// Callback function called when prf status event generated
    bap_uc_cli_cb_prf_status_evt cb_prf_status_event;
    /// Callback function called when CIG update peripheral request event
    bap_uc_cli_cb_cig_update_req_evt cb_cig_update_req;
    /// Callback function called when ascs feat read rsp is received
    bap_uc_cli_cb_ascs_features_evt cb_ascs_feats;
} bap_uc_cli_ascc_evt_cb_t;

struct bap_uc_cli_ase_qos_req_param
{
    /// Framing
    uint8_t  framing;
    /// Preferred PHY
    uint8_t  pref_phy;
    /// Preferred Retransmission number
    uint8_t  pref_rtn;
    /// Maximum Transmission Latency
    uint16_t max_trans_latency_ms;
    /// Presentation Delay min
    uint32_t pres_delay_min_us;
    /// Presentation Delay max
    uint32_t pres_delay_max_us;
    /// Preferred Presentation Delay min
    uint32_t prefer_pd_min_us;
    /// Preferred Presentation Delay max
    uint32_t prefer_pd_max_us;
};

struct bap_uc_cli_ase_qos_cfg_param
{
    /// SDU interval
    uint32_t sdu_interval;
    /// QoS Framing
    uint8_t framing;
    /// QoS PHY Bitfield
    uint8_t phy_bf;
    /// QoS Max SDU size*/
    uint16_t max_sdu_size;
    /// QoS Retransmission Number
    uint8_t rtn;
    /// QoS Transport Latency
    uint16_t max_trans_latency;
    /// QoS Presentation Delay
    uint32_t pres_delay;
    /// Preferred rates bitfiled @see bap_phy_rates_bf
    /// Only valid when Coded PHY used
    uint8_t coded_rates_bf;
    /// Only valid when HDT PHY used
    uint16_t hdt_rates_bf;
    /// Only valid when HDT PHY used
    uint8_t hdt_mic_length;
    /// Only valid when HDT PHY used
    uint8_t hdt_pkt_fmt;
};

typedef struct bap_uc_cli_create_cis_test_param
{
    /// BN
    uint8_t bn;
    /// NSE
    uint8_t nse;
    /// MAX PDU SIZE
    uint16_t max_pdu_size;
} bap_uc_cli_cis_test_param_t;

typedef struct bap_uc_cli_update_cis_test_param
{
    /// CIG update configurations
    const bap_cig_update_cfg_t *p_update_cfg;
    /// Minimum offset, in units of 1.25 milliseconds, between the time when this
    /// command is received and the start time of the CIS event associated with the update instant
    uint16_t update_offset_1_25ms;
    /// The time offset to the anchor point of all the CIS(es) in the CIG in units of microseconds (signed integer)
    int16_t test_anchor_offset_us;
    /// 0x01 Perform a fast update on the CIG, 0x00, Do not perform a fast update on the CIG
    uint8_t test_fast_update_flag;
} bap_uc_cli_update_cig_params_t;

typedef struct bap_uc_cli_ase_op_param
{
    /// Connection Local Index
    uint8_t con_lid;
    /// ASE ID
    uint8_t ase_id;
    union
    {
        struct
        {
            /// Codec Target Latency
            uint8_t tgt_latency;
            /// Codec Target PHY
            uint8_t tgt_phy;
            /// Codec Codec ID
            uint8_t codec_id[GEN_AUD_CODEC_ID_LEN];
            /// Codec Specific Parameters
            const gen_aud_cc_t *p_codec_cfg;
        } cfg_codec;
        struct
        {
            /// Group Local ID, shall be the same in all the cfg_qos
            uint8_t grp_lid;
            /// Assign cis id if needed, 0xFF means auto choose
            uint8_t cis_id;
            /// Qos cfg parameters
            bap_uc_cli_ase_qos_cfg_t qos_cfg_param;
            /// Create CIG CIS test param
            bap_uc_cli_cis_test_param_t cis_test_param;
        } cfg_qos;
        struct
        {
            /// Metadata
            const gen_aud_metadata_t *p_metadata;
        } enable;
        struct
        {
            /// Metadata
            const gen_aud_metadata_t *p_metadata;
        } update_metadata;
        struct
        {
            /// CFG ID for which CIS cfg updated to
            /// @see bap_uc_cli_set_uc_group_update_cfg
            uint8_t cfg_id;
            /// Codec Target Latency
            uint8_t tgt_latency;
            /// Codec Target PHY
            uint8_t tgt_phy;
            /// Codec Codec ID
            uint8_t codec_id[GEN_AUD_CODEC_ID_LEN];
            /// Codec Specific Parameters
            const gen_aud_cc_t *p_codec_cfg;
            /// Group Local ID, shall be the same in all the cfg_qos
            uint8_t grp_lid;
            /// Assign cis id if needed, 0xFF means auto choose
            uint8_t cis_id;
            /// Qos cfg parameters
            bap_uc_cli_ase_qos_cfg_t qos_cfg_param;
            /// Fast Enable Metadata parameters
            const gen_aud_metadata_t *p_metadata;
            /// Create CIG CIS test param
            bap_uc_cli_cis_test_param_t cis_test_param;
        } fast_enable;
    };
} bap_uc_cli_ase_op_param_t;

struct bap_uc_cli_prf_svc_info
{
    /// Service handler range
    gatt_prf_svc_range_t svc_range;
    /// Service UUID
    uint16_t uuid;
    /// Number of sink ase
    uint8_t num_sink_ase;
    /// Number of source ase
    uint8_t num_src_ase;
    /// ASCS feat char support
    bool ascs_feat_support;
};

typedef struct bap_uc_cli_ascc_init_cfg
{
    /// Supported ASE number
    uint8_t ase_num_supp;
    /// CP write reliable
    bool cp_write_reliable;
    /// CIS auto retry cnt after estb fail
    uint8_t cis_retry_cnt;
    /// Preferred MTU size
    uint16_t pref_mtu;
    /// CIS initate immediately after enable is sent out
    bool create_cis_imm;
} bap_uc_cli_ascc_init_cfg_t;
#endif /// (BAP_ASCC_ENABLE)

/*FUNCTION DECLARATION*/
#if (BAP_ASCC_ENABLE)
/**
 * @brief BAP unicast client initilization
 *
 * @param  p_init_cfg  Initialization configuration
 * @param  p_cb        Event callbacks
 *
 * @return int         status
 */
int bap_uc_cli_ascc_init(const bap_uc_cli_ascc_init_cfg_t *p_init_cfg, const bap_uc_cli_ascc_evt_cb_t *p_cb);

/**
 * @brief BAP unicast client deinitialization
 *
 * @return int         status
 */
int bap_uc_cli_ascc_deinit(void);

/**
 * @brief BAP unicast client ascs service discovery
 *
 * @param  con_lid     Connection local index
 *
 * @return int         status
 */
int bap_uc_cli_ascs_discovery(uint8_t con_lid);

/**
 * @brief BAP unicast client ascs prepare ase info for init state and set cfg
 * @warning Only use this api when service discovery is done to init ase(s) for one time
 *
 * @param  con_lid     Connection local index
 * @param  ase_cnt     ASE need do value read or cfg set
 * @param  read_value  ASE init state value read
 * @param  set_cfg     ASE CCCD notification cfg set
 *
 * @return int         status
 */
int bap_uc_cli_ascs_prepare_ase(uint8_t con_lid, uint8_t ase_cnt, bool read_value, bool set_cfg);

/**
 * @brief BAP unicast client ascs prepare ase control point for set cfg
 * @warning Only use this api when service discovery is done to init ase cp for one time
 *
 * @param  con_lid     Connection local index
 *
 * @return int         status
 */
int bap_uc_cli_ascs_prepare_ase_cp(uint8_t con_lid);

/**
 * @brief BAP unicast client ASE operation
 *
 * @param  op_code     Operation code @see enum ascs_opcode
 * @param  ase_num     Number of ASE operation parameters
 * @param  p_param_list
 *                     Operation parameters list
 *
 * @return int         status
 */
int bap_uc_cli_ase_operation(uint8_t op_code, uint8_t ase_num, const bap_uc_cli_ase_op_param_t *p_param_list);

/**
 * @brief BAP unicast client ASE state value read
 *
 * @param  con_lid     Connection local index
 * @param  ase_id      ASE ID
 *
 * @return int         status
 */
int bap_uc_cli_ase_state_value_read(uint8_t con_lid, uint8_t ase_id);

/**
 * @brief  Read CIS Tx Sync info @see BAP_UC_CLI_CIS_EVENT_TX_SYNC_INFO
 *
 * @param  con_lid     Connection local index
 * @param  ase_id      ASE ID (>=1) and should be Source Direction ASE
 *
 * @return int         status
 */
int bap_uc_cli_read_tx_sync_request(uint8_t con_lid, uint8_t ase_id);

/**
 * @brief  Read CIS Link Quality @see BAP_UC_CLI_CIS_EVENT_QUALITY_INFO
 *
 * @param  con_lid     Connection local index
 * @param  ase_id      ASE ID (>=1)
 *
 * @return int         status
 */
int bap_uc_cli_read_quality_request(uint8_t con_lid, uint8_t ase_id);

/**
 * @brief BAP unicast client set unicast stream group parameters
 *
 * @param  grp_lid     Unicast group local index upper specific
 * @param  grp_prepare_cis_num
 *                     Prepare CIS num in group
 * @param  p_cig_param CIG param to create CIG
 * @param  p_cis_param CIS param to create CIG and never change the cis param if any stream use it,
 *                     leave it to NULL means using qos cfg param to fill cis param
 *
 * @return int         status
 */
int bap_uc_cli_set_uc_group_parameter(uint8_t grp_lid, uint8_t grp_prepare_cis_num,
                                      const bap_cig_param_t *p_cig_param, const bap_cis_param_t *p_cis_param);

/**
 * @brief BAP unicast client add unicast stream group update configuration
 *
 * @param  grp_lid     Unicast group local index upper specific
 * @param  cfg_id      CIG update configuration index to be added
 * @param  p_cig_upd_params
 *                     CIG update params to add CIG update cfg and update CIG
 * @param  p_cis_upd_cfgs
 *                     CIS update cfgs to add CIG update cfg, size should align with group stream number
 *
 * @return int         status
 */
int bap_uc_cli_set_uc_group_update_cfg(uint8_t grp_lid, uint8_t cfg_id,
                                       const bap_uc_cli_update_cig_params_t *p_cig_upd_params,
                                       const bap_cis_update_cfg_t *p_cis_upd_cfgs);

/**
 * @brief BAP unicast client CIG update request confirm
 *
 * @param  cis_hdl     CIS handle
 * @param  config_index   Configuration ID
 * @param  update_status
 *                     CIG update status
 * @param  update_offset_1_25ms
 *                     CIG update offset in 1.25ms units
 *
 * @return int         status
 */
int bap_uc_cli_cig_update_request_cfm(uint16_t cis_hdl, uint8_t config_index,
                                      uint8_t update_status, uint16_t update_offset_1_25ms);

#if 0
int bap_uc_cli_disconnect_ase_cis(uint8_t con_lid, uint8_t ase_id);
int bap_uc_cli_update_configuration(bool cp_write_reliable, uint8_t cis_retry_cnt);
#endif
#endif /// (BAP_ASCC_ENABLE)

/*FUNCTION DECLARATION REDEFINE*/
#define bap_uc_cli_pacc_init(p_init_cfg, p_cb)          pacc_init((pacc_init_cfg_t *)p_init_cfg, (pacc_evt_cb_t *)p_cb)
#define bap_uc_cli_pacc_deinit()                        pacc_deinit()
#define bap_uc_cli_pacs_discovery(con_lid)              pacc_service_discovery((uint8_t)con_lid)
#define bap_uc_cli_write_pacs_cccd(con_lid, char_type, pac_lid, enable_ntf)\
                                                        pacc_character_cccd_write((uint8_t)con_lid, (uint8_t)char_type, \
                                                                                (uint8_t)pac_lid, (bool)enable_ntf)
#define bap_uc_cli_read_ava_audio_context(con_lid)\
                                                        pacc_ava_context_read((uint8_t)con_lid)
#define bap_uc_cli_read_supp_audio_context(con_lid)\
                                                        pacc_supp_context_read((uint8_t)con_lid)
#define bap_uc_cli_read_audio_location(con_lid, direction)\
                                                        pacc_audio_location_value_read((uint8_t)con_lid, (uint8_t)direction)
#define bap_uc_cli_read_pac_value(con_lid, direction, pac_lid)\
                                                        pacc_pac_value_read((uint8_t)con_lid, (uint8_t)direction, (uint8_t)pac_lid)
#define bap_uc_cli_write_audio_location(con_lid, direction, location_bf)\
                                                        pacc_audio_location_write((uint8_t)con_lid, (uint8_t)direction, (uint32_t)location_bf)

#endif /// __BAP_UC_CLI_INC__