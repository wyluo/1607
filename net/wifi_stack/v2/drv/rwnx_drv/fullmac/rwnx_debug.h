/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef _RWNX_DEBUG_H_
#define _RWNX_DEBUG_H_

#include "net_defs.h"
#include "rwnx_statistic.h"
#ifdef CONFIG_RWNX_COEX
#include "coex_lmac.h"
#endif

/**
 * enum nl80211_he_gi - HE guard interval
 * @NL80211_RATE_INFO_HE_GI_0_8: 0.8 usec
 * @NL80211_RATE_INFO_HE_GI_1_6: 1.6 usec
 * @NL80211_RATE_INFO_HE_GI_3_2: 3.2 usec
 */
enum nl80211_he_gi {
    NL80211_RATE_INFO_HE_GI_0_8,
    NL80211_RATE_INFO_HE_GI_1_6,
    NL80211_RATE_INFO_HE_GI_3_2,
};

/**
 * enum nl80211_he_ru_alloc - HE RU allocation values
 * @NL80211_RATE_INFO_HE_RU_ALLOC_26: 26-tone RU allocation
 * @NL80211_RATE_INFO_HE_RU_ALLOC_52: 52-tone RU allocation
 * @NL80211_RATE_INFO_HE_RU_ALLOC_106: 106-tone RU allocation
 * @NL80211_RATE_INFO_HE_RU_ALLOC_242: 242-tone RU allocation
 * @NL80211_RATE_INFO_HE_RU_ALLOC_484: 484-tone RU allocation
 * @NL80211_RATE_INFO_HE_RU_ALLOC_996: 996-tone RU allocation
 * @NL80211_RATE_INFO_HE_RU_ALLOC_2x996: 2x996-tone RU allocation
 */
enum nl80211_he_ru_alloc {
    NL80211_RATE_INFO_HE_RU_ALLOC_26,
    NL80211_RATE_INFO_HE_RU_ALLOC_52,
    NL80211_RATE_INFO_HE_RU_ALLOC_106,
    NL80211_RATE_INFO_HE_RU_ALLOC_242,
    NL80211_RATE_INFO_HE_RU_ALLOC_484,
    NL80211_RATE_INFO_HE_RU_ALLOC_996,
    NL80211_RATE_INFO_HE_RU_ALLOC_2x996,
};

/**
 * enum station_info_rate_flags - bitrate info flags
 *
 * Used by the driver to indicate the specific rate transmission
 * type for 802.11n transmissions.
 *
 * @RATE_INFO_FLAGS_MCS: mcs field filled with HT MCS
 * @RATE_INFO_FLAGS_VHT_MCS: mcs field filled with VHT MCS
 * @RATE_INFO_FLAGS_SHORT_GI: 400ns guard interval
 * @RATE_INFO_FLAGS_DMG: 60GHz MCS
 * @RATE_INFO_FLAGS_HE_MCS: HE MCS information
 * @RATE_INFO_FLAGS_EDMG: 60GHz MCS in EDMG mode
 */
enum rate_info_flags {
    RATE_INFO_FLAGS_MCS      = BIT(0),
    RATE_INFO_FLAGS_VHT_MCS  = BIT(1),
    RATE_INFO_FLAGS_SHORT_GI = BIT(2),
    RATE_INFO_FLAGS_DMG      = BIT(3),
    RATE_INFO_FLAGS_HE_MCS   = BIT(4),
    RATE_INFO_FLAGS_EDMG     = BIT(5),
};

/**
 * enum rate_info_bw - rate bandwidth information
 *
 * Used by the driver to indicate the rate bandwidth.
 *
 * @RATE_INFO_BW_5: 5 MHz bandwidth
 * @RATE_INFO_BW_10: 10 MHz bandwidth
 * @RATE_INFO_BW_20: 20 MHz bandwidth
 * @RATE_INFO_BW_40: 40 MHz bandwidth
 * @RATE_INFO_BW_80: 80 MHz bandwidth
 * @RATE_INFO_BW_160: 160 MHz bandwidth
 * @RATE_INFO_BW_HE_RU: bandwidth determined by HE RU allocation
 */
enum rate_info_bw {
    RATE_INFO_BW_20 = 0,
    RATE_INFO_BW_40,
    RATE_INFO_BW_80,
    RATE_INFO_BW_160,
    RATE_INFO_BW_HE_RU,
    RATE_INFO_BW_5,
    RATE_INFO_BW_10,
};

/**
 * struct rate_info - bitrate information
 *
 * Information about a receiving or transmitting bitrate
 *
 * @flags: bitflag of flags from &enum rate_info_flags
 * @mcs: mcs index if struct describes an HT/VHT/HE rate
 * @legacy: bitrate in 100kbit/s for 802.11abg
 * @nss: number of streams (VHT & HE only)
 * @bw: bandwidth (from &enum rate_info_bw)
 * @he_gi: HE guard interval (from &enum nl80211_he_gi)
 * @he_dcm: HE DCM value
 * @he_ru_alloc: HE RU allocation (from &enum nl80211_he_ru_alloc,
 *    only valid if bw is %RATE_INFO_BW_HE_RU)
 * @n_bonded_ch: In case of EDMG the number of bonded channels (1-4)
 */
struct rate_info {
    u8 flags;
    u8 mcs;
    u16 legacy;
    u8 nss;
    u8 bw;
    u8 he_gi;
    u8 he_dcm;
    u8 he_ru_alloc;
    u8 n_bonded_ch;
};

enum trace_compo {
    TRACE_COMPO_KERNEL,
    TRACE_COMPO_LMAC,
    TRACE_COMPO_CHAN,
    TRACE_COMPO_STA,
    TRACE_COMPO_AP,
    TRACE_COMPO_P2P,
    TRACE_COMPO_MESH,
    TRACE_COMPO_TDLS,
    TRACE_COMPO_RM,
    TRACE_COMPO_RTOS,
    TRACE_COMPO_FHOST,
    TRACE_COMPO_APP,
    TRACE_COMPO_TWT,
    TRACE_COMPO_FTM,
    TRACE_COMPO_COEX,
    /* keep it last */
    TRACE_COMPO_MAX,
};

/// Lmac Log operation type
enum lmac_log_ops {
    LMAC_LOG_OPS_LEVEL_GET = 0,
    LMAC_LOG_OPS_LEVEL_SET,
    LMAC_LOG_OPS_MODE_GET,
    LMAC_LOG_OPS_MODE_SET,
};

/// narrow bw operation type
enum narrow_bw_ops {
    NARROW_BW_OPS_SET_20M = 0,
    NARROW_BW_OPS_SET_10M,
    NARROW_BW_OPS_SET_5M,
    NARROW_BW_OPS_SET_2M5,
    NARROW_BW_OPS_SET_1M25,
};
/// narrow bw mode
enum narrow_bw_mode_ops
{
    NARROW_BW_MODE_OPS_2G4 = 0,
    NARROW_BW_MODE_OPS_5G,
    NARROW_BW_MODE_OPS_11B,
};

struct lmac_log_config {
    union {
        struct {
            /// When operating a component, its corresponding mask is 1
            uint32_t trace_compo_mask;
            /// Returned log printing level
            uint32_t trace_compo_level[TRACE_COMPO_MAX];
        };
        uint8_t log_mode;
    };
};

struct lmac_log_set_req {
    /// Message header
    struct mm_custom_req_hdr hdr;
    struct lmac_log_config config;
};

struct lmac_log_get_req {
    /// Message header
    struct mm_custom_req_hdr hdr;
};

struct lmac_log_get_cfm {
    struct lmac_log_config config;
};
enum linkinfo_ops {
    /// Get the information of the transmission rate
    LINKINFO_OPS_TX_RATE_GET = 0,
    /// Get the signal strength of the beacon frame
    LINKINFO_OPS_BEACON_RSSI_GET,
    /// Flush buffered data per station
    LINKINFO_OPS_FLUSH_DATA,
    /// Get tx delay statistics
    LINKINFO_OPS_TX_DELAY_GET,
};

struct linkinfo_get_tx_rate_req {
    struct mm_custom_req_hdr hdr;
    uint8_t sta_index;
};

struct linkinfo_get_tx_rate_cfm {
    struct tx_rate_vector tx_rate;
};

/// Structure containing the parameters of the request for CUSTOM_ID_LINK_INFO_REQ message
struct linkinfo_get_tx_delay_req {
    struct mm_custom_req_hdr hdr;
    u8 sta_index;
};

/// Structure containing the parameters of the cfm for CUSTOM_ID_LINK_INFO_REQ message
struct linkinfo_get_tx_delay_cfm {
    u32 delay;
};

struct linkinfo_get_rssi_req {
    struct mm_custom_req_hdr hdr;
    uint8_t sta_index;
};

struct linkinfo_get_rssi_cfm {
    int8_t beacon_rssi;
    int8_t filter_rssi;
};

/// List of monitor frame type
enum tp_dbg_mon_frame_type {
    /// The null data frame indicating absence
    TP_DBG_MON_FRAME_NULL_ABSENCE = 0,
    /// The null data frame indicating presence
    TP_DBG_MON_FRAME_NULL_PRESENCE,
    /// The CTS-to-Self frame
    TP_DBG_MON_FRAME_CTS2SELF,
    /// The CF-End frame
    TP_DBG_MON_FRAME_CFEND,

    /// Cnt of the monitor frame type
    TP_DBG_MON_FRAME_MAX,
};

/// Structure containing the statistics of monitor frame sending status
struct tp_dbg_mon_frame_stats {
    /// The count of successful sending frame
    uint32_t succ_cnt;
    /// The count of failed sending frame
    uint32_t fail_cnt;
};

/// Structure containing tp_dbg_info
struct tp_dbg_info_tag {
    /// The statistics for monitor frame sending status
    struct tp_dbg_mon_frame_stats mon_frame_stats[TP_DBG_MON_FRAME_MAX];
#ifdef CONFIG_RWNX_COEX
    /// Coex BT status
    uint32_t bt_state;
    /// Coex wifi duration
    uint32_t wifi_duration;
    /// Coex BT duration
    uint32_t bt_duration;
    /// Coex statistics information
    struct coex_stats_info_tag coex_stats_info;
#endif
    /// The count of host_rxbuf being unavailable
    uint32_t hostrxbuf_unavail;
};

/// Structure containing the parameters of the request for CUSTOM_ID_FW_LP_DBG message
struct lp_dbg_info_get_req {
    struct mm_custom_req_hdr hdr;
};

/// Structure containing the statistics of beacon receiving status per VIF
struct lp_dbg_bcn_stats
{
    /// The count of TBTTs after connected
    uint32_t tbtt_cnt;
    /// The count of successfully received beacons
    uint32_t recv_bcn_cnt;
    /// The count of TIM checking in Low Power mode
    uint32_t tim_check_cnt;
    /// The count of TIM indicating BC/MC traffic
    uint32_t tim_set_bcmc_cnt;
    /// The count of TIM indicating Unicast traffic
    uint32_t tim_set_uc_cnt;
    /// The beacon interval
    uint32_t bcn_int;
};

/// Structure containing the parameters of the cfm for CUSTOM_ID_FW_LP_DBG message
struct lp_dbg_info_get_cfm {
    struct lp_dbg_bcn_stats bcn_stats[NX_VIRT_DEV_MAX];
};

/// narrow_bw cmd ops
enum narrow_ops {
    /// set the narrow_bw information
    NARROW_BW_OPS_SET = 0,
    /// get the narrow_bw information
    NARROW_BW_OPS_GET,
};

/// Structure containing the parameters of the req for CUSTOM_ID_NARROW_BW message
struct narrow_bw_req {
    /// message header
    struct mm_custom_req_hdr hdr;
    /// bandwidth value
    uint8_t bw;
    /// mode value
    uint8_t mode;
};

/// Structure containing the parameters of the cfm for CUSTOM_ID_NARROW_BW message
struct narrow_bw_cfm {
    /// bandwidth value
    uint8_t bw;
    /// mode value
    uint8_t mode;
};

/// mib2 dbginfo ops type
enum mib2_dbginfo_ops
{
    /// Get mib2 dbg info
    LMAC_MIB2_DBG_OPS_GET = 0,
    /// set mib2 dbg info enable
    LMAC_MIB2_DBG_OPS_SET,
    /// clear mib2 dbg info
    LMAC_MIB2_DBG_OPS_CLR,
};

struct mib2_dbginfo_req {
    /// Message header
    struct mm_custom_req_hdr hdr;
};

struct mib2_dbginfo_cfm
{
    uint32_t txon_dur;
    uint32_t demod_dur;
    uint32_t he_txop_dur;
    uint32_t frame_dur;
    uint32_t ack_timeout_cnt;
    uint32_t ack_phyerr_cnt;
    uint32_t fcsok_unmatch_cnt;
    uint32_t lsig_parity_err_cnt;
    uint32_t lsig_rate_err_cnt;
    uint32_t htsig_crc_err_cnt;
    uint32_t vhtsig_crc_err_cnt;
    uint32_t hesiga_crc_err_cnt;
    uint32_t hesigb_crc_err_cnt;
    uint32_t dsss_phy_err_cnt;
    uint32_t ht_gf_cnt;
    uint32_t overflow_discard_cnt;
};

#define MACHW_CTSS_REGS_MAX  32

struct mm_ctss_config_param
{
    uint32_t cfg_bitmap;
    uint32_t ctss_regs[MACHW_CTSS_REGS_MAX];
};

struct machw_ctss_config {
    /// Message header
    struct mm_custom_req_hdr hdr;
    struct mm_ctss_config_param config;
};

struct pd_sleep_req {
    /// Message header
    struct mm_custom_req_hdr hdr;
};

/// Extra configuration ops type
enum ext_cfg_ops {
    EXT_CFG_OPS_BCN_LOST_THRES_SET = 0,
    EXT_CFG_OPS_NULL_KEEPALIVE_SET,
    EXT_CFG_OPS_GTK_REKEY_SET,
    EXT_CFG_OPS_GTK_REKEY_GET,
    EXT_CFG_OPS_LOGIC_DBG_SET,
    EXT_CFG_OPS_LOGIC_DBG_GET,
};

struct logic_dbg_set_req {
    struct mm_custom_req_hdr hdr;
    bool start;
    u8 report_types;
};

struct logic_dbg_get_req {
    struct mm_custom_req_hdr hdr;
};

struct logic_dbg_get_cfm {
    bool start;
    u8 report_types;
};

enum logic_dbg_report_type {
    /* Report the logic debug results by manual triggering */
    LOGIC_DBG_REPORT_TYPE_TRIGGER = 0,
    /* Report the logic debug results automatically */
    LOGIC_DBG_REPORT_TYPE_AUTO,
    /* The maximum value of the count of reporting types */
    LOGIC_DBG_REPORT_TYPE_MAX
};

struct lmac_dbg_trigger_crash_req {
    struct mm_custom_req_hdr hdr;
};

#ifdef WIFI_MULTICAST_ACK
enum multicast_ack_req_ops
{
    MULTICAST_ACK_CONFIG_SET,
    MULTICAST_ACK_CONFIG_GET,
};

struct multicast_ack_cfg
{
    uint8_t multicast_ack_en;               // Ack enable
    uint8_t multicast_ack_id;               // Ack id carry in the response ack frame
    uint16_t multicast_ack_duration;        // Ack duration, to calculate which time to response ack
    uint16_t multicast_ack_sifs;            // Ack sifs, to calculate which time to response ack
    uint16_t multicast_ack_bitmap;          // bitmap the multicast frame carry
    uint16_t multicast_ack_resp_ext;        // Ext ack response time out
    uint8_t tx_fcs_magic_word_en;           // Tx magic word en
    uint8_t rx_fcs_magic_word_en;           // Rx magic word en
    uint32_t fcs_magic_word;                // Magic word
    uint32_t rc_rate_tb;
    uint8_t rc_retry_tb;
    uint8_t rc_opt;
    uint16_t eth_type;                      // frame eth type to use multicast ack
    uint8_t protocol;
};

struct multicast_ack_config_set_req
{
    /// Header of custom request
    struct mm_custom_req_hdr hdr;
    /// Config to set
    struct multicast_ack_cfg cfg;
};
#endif

#ifdef HARQ_MODE_SUPPORT
#define HARQ_RATE_NUM       4
enum harq_req_ops
{
    HARQ_OPS_ENABLE,
    HARQ_OPS_CONFIG,
    HARQ_OPS_SEND,
};

struct harq_config {
    union {
        struct {
            uint8_t sta_id;
            uint8_t bw;
            uint8_t rate_idx[HARQ_RATE_NUM];
            uint8_t send_cnt[HARQ_RATE_NUM];
            uint8_t type_flag;
            uint16_t type_tid;
            uint16_t type_ether;
            uint8_t harq_use_lsig;
        };
        uint8_t harq_en;
        uint8_t send_en;
    };
};

struct harq_set_req {
    struct mm_custom_req_hdr hdr;
    struct harq_config config;
};
#endif


struct bss_color_phy_cfg_req {
    struct mm_custom_req_hdr hdr;
    struct mm_bss_color_phy_cfg_req cfg;
};

enum bss_color_phy_cfg_req_ops
{
    BSS_COLOR_PHY_CFG_SET,
    BSS_COLOR_PHY_CFG_GET,
};

struct fix_policy_table_req {
    struct mm_custom_req_hdr hdr;
    struct mm_fix_policy_table_req cfg;
};

enum fix_policy_table_req_ops
{
    FIX_POLICY_TABLE_SET,
    FIX_POLICY_TABLE_GET,
};

struct nav_cfg_req {
    struct mm_custom_req_hdr hdr;
    struct mm_nav_cfg_req cfg;
};

enum nav_cfg_req_ops
{
    NAV_CFG_SET,
    NAV_CFG_GET,
};

#ifdef WIFI_HW_ADAPTIVE_CCA
enum {
    HW_ADAPT_CCA_OPS_ENABLE,
    HW_ADAPT_CCA_OPS_CONFIG,
};

struct hw_adapt_cca_params {
    uint8_t test_mode_cca_thd;
    uint32_t enter_test_mode_thd;
    uint32_t exit_test_mode_thd;
    uint32_t mac_record_cnt_limit;
    uint32_t rx_else_cnt_enter;
    uint32_t rx_else_cnt_exit;
    uint32_t noise_exit_cnt;
    uint32_t noise_enter_cnt;
    uint32_t noise_percentage_enter;
    uint32_t noise_percentage_exit;
};

struct hw_adapt_cca_config {
    union {
        uint8_t enable;
        struct hw_adapt_cca_params params;
    };
};

struct hw_adapt_cca_req
{
    struct mm_custom_req_hdr hdr;
    struct hw_adapt_cca_config config;
};
#endif

#ifdef WIFI_NAN_SUPPORT
#define BIT_MAP_MAX_BYTES 64

enum nan_req_ops
{
    NAN_OPS_ENABLE,
    NAN_OPS_SET_DW,
    NAN_OPS_SET_CLUSTER,
    NAN_OPS_SET_ROLE,
    NAN_OPS_ENABLE_ABS_MODE,
    NAN_OPS_SET_FAW,
    NAN_OPS_SET_S3,
    NAN_OPS_SET_ULW,
    NAN_OPS_SET_NDL,
    NAN_OPS_SET_NDC,
    NAN_OPS_ENABLE_PS,
    NAN_OPS_TX_D_BCN,
};

struct nan_faw_params {
    uint8_t map_id;
    // bit map ctrl
    uint8_t bit_duration;
    uint8_t bit_period;
    uint16_t start_offset;
    // bit map
    uint8_t bitmap_length;
    uint8_t bitmap[BIT_MAP_MAX_BYTES];
    // chan entry
    struct mac_chan_op chan;
    // entry info
    uint8_t entry_id;
};

struct nan_s3_params {
    uint8_t map_id;
    // S3 number used by one FAW
    uint8_t s3_count;
    uint8_t s3_id;
    // bit map ctrl
    uint8_t bit_duration;
    uint8_t bit_period;
    uint8_t start_offset;
    // bit map
    uint8_t bitmap_length;
    uint8_t bitmap[BIT_MAP_MAX_BYTES];
};

struct nan_ulw_params {
    // time map
    uint32_t start_tsf;
    uint32_t duration_us;
    uint32_t period_us;
    uint8_t count_down;
    // ULW Overwrite
    uint8_t schedule_id;
    uint8_t overwrite_all;
    uint8_t map_id;
    // chan entry
    uint8_t chan;
    uint8_t chan_avail;
};

struct nan_ndl_params
{
    uint8_t sta_idx;
    struct nan_faw_params faw_params;
};

struct nan_config {
    uint8_t nan_en;
    uint8_t vif_index;
    /// NAN DW params
    uint16_t dw_pre_time;
    uint16_t dw_duration;
    uint16_t dw_interval;
    /// NAN cluster params
    uint16_t cluster_id[3];
    uint8_t hop_count;
    /// NAN anchor master mac
    uint16_t anchor_mac[3];
    /// Device role
    uint8_t role;
    /// AC in abs mode
    uint8_t abs_ac;
    /// abs duration
    uint32_t abs_duration;
    union {
        /// FAW schedule params
        struct nan_faw_params faw_params;
        /// Sub Slot schedule params
        struct nan_s3_params s3_params;
        /// Unaligned schedule params
        struct nan_ulw_params ulw_params;
        /// NDL schedule params
        struct nan_ndl_params ndl_params;
    };
};

struct nan_req {
    struct mm_custom_req_hdr hdr;
    struct nan_config config;
};
#endif

#ifdef WIFI_ACKINFO
enum ackinfo_req_ops
{
    ACKINFO_OPS_ENABLE,
    ACKINFO_OPS_SET,
};

struct ackinfo_config {
    /// ACK INFO enable mode
    uint8_t ackinfo_mode;
    /// ACK INFO content
    uint32_t ackinfo_val;
};

struct ackinfo_set_req {
    struct mm_custom_req_hdr hdr;
    struct ackinfo_config config;
};
#endif

#ifdef WIFI_HT_GF
struct ht_gf_req
{
    /// message header
    struct mm_custom_req_hdr hdr;
    /// enable
    uint8_t enable;
};
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
int rwnx_dbg_set_arp_keepalive(u8 vif_idx, u8 enable);
#endif

int rwnx_dbg_set_ifa_ip_addr(uint8_t vif_idx, uint32_t *ip);

int rwnx_dbg_twt_request(const u8 *mac_addr,
                         u8 setup_command, u8 flow_type, u8 flow_id,
                         u8 wake_dur_unit, u8 min_wake_dur,
                         u8 wake_int_exp,
                         u8 wake_int_mantissa);

int rwnx_dbg_twt_teardown(const u8 *mac_addr, u8 flow_id);

int rwnx_dbg_set_rate(const u8 *mac_addr, int fixed_rate_idx);

int rwnx_dbg_rc_fix_table(const u8 *mac_addr, int fix_table);

int rwnx_dbg_get_station_linkinfo(const u8 *mac_addr, LINKINFO_ID id, void *arg);

int rwnx_dbg_sta_p2p_timeslot_repartition_param(int sta_dur, int p2p_dur);

int rwnx_dbg_get_lmac_log_level(char *modules, int *level);

int rwnx_dbg_set_lmac_log_level(char *modules, int level);

int rwnx_dbg_get_lmac_log_mode(uint8_t *log_mode);

int rwnx_dbg_set_lmac_log_mode(uint8_t log_mode);

int rwnx_dbg_set_mc_scan_param(uint8_t *param);

int rwnx_dbg_trigger_send(uint8_t vif_idx, uint32_t bcn_addr, uint16_t bcn_len, uint16_t tim_oft);

int rwnx_dbg_tbtt_move_req(int32_t offset);

#ifdef CSI_REPORT
int rwnx_dbg_csi_cap_req(void *param);
int rwnx_dbg_csi_cap_poll(void *param);
#endif

#ifdef WIFI_NARROW_BW_SUPPORT
/* @bw: 0-20M, 1-10M, 2-5M
 * @mode: mode: 0-2.4g_ofdm(default), 1-5g, 2-2.4g_11b
*/
int rwnx_dbg_set_narrow_bw(uint8_t bw, uint8_t mode);
#endif

int rwnx_dbg_set_listen_interval(u8 vif_idx, u32 value);

int rwnx_dbg_get_mib2_dbginfo(struct mib2_dbginfo_cfm *mib2_dbginfo);

int rwnx_dbg_set_mib2_dbginfo_enable(void);

int rwnx_dbg_set_mib2_dbginfo_clear(void);

int rwnx_dbg_machw_ctss_config(int cfg_bitmap, int *ctss_regs);

#ifdef WIFI_PD_SLEEP
int rwnx_dbg_set_pd_sleep(uint8_t sleep_en);
#endif

#ifdef WIFI_LOGIC_DBG
int rwnx_dbg_get_logic_dbg_param(bool *start, u8 *report_types);
int rwnx_dbg_set_logic_dbg_param(bool start, u8 report_types);
#endif

int rwnx_dbg_bcn_prefin(void* param);

void rwnx_dbg_send_lmac_crash_event(void);

int rwnx_dbg_trigger_lmac_crash(uint8_t ops);

#ifdef WIFI_MULTICAST_ACK
int rwnx_dbg_set_multicast_ack(void *param, int len);
#endif

#ifdef HARQ_MODE_SUPPORT
int rwnx_dbg_harq_enable(uint8_t enable, uint8_t use_lsig);
int rwnx_dbg_harq_config(uint8_t sta_id, uint8_t bw, uint8_t *rate_idx, uint8_t *send_cnt, uint8_t type_flag, uint16_t type_id, uint16_t type_ether);
int rwnx_dbg_harq_send_test(uint8_t send_en);
#endif

int rwnx_dbg_fix_policy_table_set(void* param, int len);

int rwnx_dbg_bss_color_phy_cfg_set(void* param, int len);

int rwnx_dbg_nav_cfg_set(void* param, int len);

void idx_to_rate_cfg(int idx, union rwnx_rate_ctrl_info *r_cfg, int *ru_size);

int rwnx_dbg_read_fw_mem(uint32_t addr, uint32_t *value);

int rwnx_dbg_write_fw_mem(uint32_t addr, uint32_t value);

int rwnx_dbg_get_fw_sys_stats(struct bwifi_fw_sys_stats *stats);

#ifdef WIFI_BT_COEX_SUPPORT
int rwnx_dbg_dump_coex_win_stats(void);
#endif

int rwnx_dbg_get_tp_dbg_stats(struct bwifi_tp_dbg_stats *stats);

int rwnx_dbg_get_lp_dbg_info(struct bwifi_lp_dbg_info *info);

int rwnx_dbg_get_survey(struct bwifi_chan_survey_info *survey, int max_cnt);

int rwnx_dbg_enable_rate_stats(bool enable);

#ifdef WIFI_HW_ADAPTIVE_CCA
int rwnx_dbg_enable_hw_adaptive_cca(uint8_t enable);

int rwnx_dbg_config_hw_adaptive_cca(struct hw_adapt_cca_params *params);
#endif

#ifdef WIFI_NAN_SUPPORT
int rwnx_dbg_set_nan_culster(uint16_t *cluster_id, uint8_t hop_count);
int rwnx_dbg_set_nan_dw(uint16_t pre_time, uint16_t duration, uint16_t interval);
int rwnx_dbg_enable_nan(uint8_t enable, struct rwnx_vif *vif);
int rwnx_dbg_set_nan_role(uint16_t *anchor_mac, uint8_t role);
int rwnx_dbg_enable_nan_abs_mode(uint8_t ac, uint32_t duration);
int rwnx_dbg_set_nan_faw(struct nan_faw_params *params);
int rwnx_dbg_set_nan_s3(struct nan_s3_params *params);
int rwnx_dbg_set_nan_ulw(struct nan_ulw_params *params);
int rwnx_dbg_set_nan_ndl(struct nan_faw_params *params, uint8_t sta_idx);
int rwnx_dbg_set_nan_ndc(struct nan_faw_params *params);
int rwnx_dbg_enable_nan_ps(uint8_t ps_enable);
int rwnx_dbg_disable_discovery_bcn_tx(uint8_t disable);
#endif
int rwnx_dbg_set_txq_params(uint8_t vif_idx, uint16_t ac, uint16_t txop,
                            uint16_t cwmin, uint16_t cwmax, uint8_t aifs);

#ifdef WIFI_ACKINFO
int rwnx_dbg_enable_ackinfo(uint8_t mode);
int rwnx_dbg_set_ackinfo(uint32_t val);
#endif

#ifdef WIFI_HT_GF
int rwnx_dbg_set_ht_gf(uint8_t en);
#endif

int rwnx_dbg_set_phy_misc_config(uint16_t type, uint16_t val);
int rwnx_dbg_set_mac_misc_config(uint16_t type, uint16_t val);
#ifdef WIFI_AGC_DYN_UPDATE
int rwnx_dbg_set_phy_agc_update(uint16_t type, uint16_t agc_idx, uint32_t data_addr, uint16_t data_len);
#endif
#endif /* _RWNX_DEBUG_H_ */
