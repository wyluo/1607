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

#ifndef _RWNX_VIFINFO_H_
#define _RWNX_VIFINFO_H_

#include "net_defs.h"

#ifdef WIFI_STA_BSS_LOST
#define VIF_INFO_BEACON_LOSS_DEFAULT                  WIFI_STA_BSS_LOST
#else
#define VIF_INFO_BEACON_LOSS_DEFAULT                  50   //5s
#endif
#define VIF_INFO_BEACON_LOSS_NULL_DATA_CHECK_DEFAULT  20   //2s, 20 cnt
#define VIF_INFO_AP_AGEOUT_NULL_DATA_CHECK_DEFAULT    5    //5 cnt
#define VIF_INFO_AP_AGEOUT_NULL_DATA_AWAKEN_DEFAULT   5    //5 cnt

#define VIF_INFO_REPARTION_UNUSED                        0xffffffff

struct vif_info_ext_tag {
    u8 bss_lst_thd;
    u8 bss_null_data_check_thd;
    u8 reserved8;
    u8 age_out_null_data_check_thd;
    u8 age_out_null_data_awaken_thd;
    u8 bcn_sync;
    /* rc module param start
       driver config rc_opt flag */
    u8 rc_opt;
    u8 prot_type;
    u8 prot_psr;
    u8 shortgi_psr;
    u8 tx_max_bw;
    /* lmac dynamic config rc_opt result */
    u8 up_rc_opt;
    /* rc module param end */
    /* umac config, 100000 = 102400us(default:beacon intervalue),
       50000=50000/100000 * 102400us */
    u32 config_tdd_repartition_dur;
    u8 flags;
    u8 reserved8_1;
    u8 reserved8_2;
    /* rc fix rate cnt */
    u8 rc_fix_cnt;
    /* rx fix rate table */
    u32 rc_fix_tb;
    /* must keep last */
    u8 reserved[12];
};

enum vif_info_ext_ops {
    VIF_INFO_EXT_OPS_SET = 0,
    VIF_INFO_EXT_OPS_GET,
};

struct vif_info_item {
    u8 offset;
    u8 length;
    u8 value[];
};

struct vif_info_ext_req {
    struct mm_custom_req_hdr hdr;
    u8 vif_index;
    struct vif_info_item item;
};

enum rc_opt_id {
    /// RC option, open rts/cts option
    RC_OPT_RTSCTS = 0,
    /// RC option, open shortgi option
    RC_OPT_SHORT_GI,
    /// RC option, open bw option
    RC_OPT_MAX_BW,
    /// RC option, open edca option
    RC_OPT_EDCA,
    /// RC option, open agv option
    RC_OPT_AGC,
    /// RC option, open cca option
    RC_OPT_CCA,
    /// RC option, fix set phy tx midable
    RC_OPT_FIX_MIDAMBLE,
    /// RC option, fix set he DCM enable
    RC_OPT_FIX_DCM,
};

enum vif_info_ops {
    // Get EDCA parameter
    VIF_INFO_OPS_EDCA_GET = 0,
    // Trigger switch channel operation
    VIF_INFO_OPS_SWITCH_CHANNEL,
    // Switch power save mode
    VIF_INFO_OPS_AP_PERFORM_PS,
    // Stop/start beacon transmitting
    VIF_INFO_OPS_AP_CHANGE_BEACONING,
    // Trigger NoA Update for STA+GO coex, used when config_tdd_repartition_dur changed
    VIF_INFO_OPS_GO_NOA_UPDATE,
    // Set CSA info, for advanced CSA operation
    VIF_INFO_OPS_SET_CSA_INFO,
    // Get VIF associated channel loading
    VIF_INFO_OPS_GET_CHAN_LOAD,
    // Remove all vif
    VIF_INFO_OPS_REMOVE_ALL_VIF,
    // Do CCA busy detect on specified chan
    VIF_INFO_OPS_CCA_BUSY_DETECT,
    // Notify the allocated IP address
    VIF_INFO_OPS_NOTIFY_IP,
    // Do AFH detection on specified channels
    VIF_INFO_OPS_AFH_DETECT,
    // Add BA agreement for a peer station/TID
    VIF_INFO_OPS_ADD_BA,
};

/// Scheduled channel switch flags
/// The specific support is subject to the implementation of each chip
enum sched_ch_sw_flag
{
    /// Direct frequency set flag - enables direct PHY channel setting
    SCHED_CH_SW_DIRECT_FREQ_SET = CO_BIT(0),
    /// Fast frequency set flag - requires DIRECT_FREQ_SET, enables fast PHY frequency switch
    SCHED_CH_SW_FAST_FREQ_SET = CO_BIT(1),
    /// Absolute timer trigger flag - requires DIRECT_FREQ_SET or FAST_FREQ_SET,
    /// uses absolute timer for precise channel switch
    SCHED_CH_SW_ABS_TIMER_TRIGGER = CO_BIT(2),
};

struct vif_info_switch_channel_req {
    struct mm_custom_req_hdr hdr;
    u8 vif_index;
    /// Valid channel count of the channel list
    u8 ch_cnt;
    /// Flags to mark how to switch channel
    u16 sw_flag;
    /// Timed channel switch list
    struct rwnx_ch_switch_target targets[VIF_MAX_SCHED_CHAN_SWITCH];
};

struct vif_info_ap_perform_ps_req {
    struct mm_custom_req_hdr hdr;
    u8 vif_index;
    u8 ps_enable;
};

struct vif_info_ap_change_beaconing_req {
    struct mm_custom_req_hdr hdr;
    u8 vif_index;
    bool bcn_enable;
};

struct vif_info_set_csa_info_req {
    struct mm_custom_req_hdr hdr;
    u8 vif_index;
    u8 csa_count;
    u64 switch_tsf;
    struct mac_chan_op mac_chan;
};

struct vif_info_get_chan_load_req {
    struct mm_custom_req_hdr hdr;
    u8 vif_index;
};

struct vif_info_get_chan_load_cfm
{
    // CCA measurement duration (microsecond)
    u32 measure_time;
    // CCA busy time (microsecond)
    u32 busy_time;
};

#ifdef CONFIG_WIFI_RM_EXTEND
struct vif_info_cca_busy_detect_req
{
    struct mm_custom_req_hdr hdr;
    u8 vif_index;
    struct mac_chan_op mac_chan;
    u32 detect_time;
    u32 freq_hop;
    u64 start_tsf;
    u8  flags;
};

#ifdef CONFIG_WIFI_RM_EXTEND_AFH_SUPPORT
struct vif_info_afh_detect_req
{
    struct mm_custom_req_hdr hdr;
    uint8_t vif_index;
    uint8_t channel_count;
    uint8_t afh_band_type;
    uint8_t detect_counter;
    uint32_t ch_detect_interval;
    uint64_t start_tsf;
    uint32_t detect_time;
    struct mac_chan_op mac_chan[MM_AFH_MAX_CHANNELS];
    uint8_t mode;
};
#endif
#endif /* CONFIG_WIFI_RM_EXTEND */

struct vif_info_notify_ip_req
{
    /// Custom command header
    struct mm_custom_req_hdr hdr;
    /// Virtual interface id
    u8 vif_index;
    /// Reserved
    u8 reserved[3];
    /// IPV4 address(network byte order)
    u32 ip_addr;
};

struct vif_info_add_ba_req
{
    /// Custom command header
    struct mm_custom_req_hdr hdr;
    /// Virtual interface index
    u8 vif_index;
    /// Peer station index
    u8 sta_index;
    /// TID to add BA agreement
    u8 tid;
    /// Reserved
    u8 reserved;
};

/**
 * rwnx_vif_info_ext_set - set ext vif info
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @offset: member's offset in struct vif_info_ext_tag
 * @value_length: value length
 * @value: pointer to the value
 *
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_vif_info_ext_set(struct rwnx_vif *vif, size_t offset, size_t value_length, void *value);

/**
 * rwnx_set_vif_ext_param - set default vif info extend params to lmac
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 *
 *
 * @return: 0 on success and <0 upon error.
 */
void rwnx_set_vif_ext_param(struct rwnx_vif *vif);

/**
 * rwnx_set_tdd_repartion_dur - set set vif repartion durration ifor
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @thd: the tdd repartion duration
 *
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_set_tdd_repartion_dur(struct rwnx_vif *vif, uint32 thd);

/**
 * rwnx_set_rc_opt - set rate control optimize flag to lmac
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @rc_opt_flag: rate control optimize flag
 *
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_set_rc_opt(struct rwnx_vif *vif, uint8_t rc_opt_flag);

/**
 * rwnx_set_rc_opt - set rate control optimize flag to lmac
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @prot: rts/cts protection type, enum RC_RTS_CTS_PROT_T.
 *
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_set_rc_opt_prot_type(struct rwnx_vif *vif, uint8 prot);

/**
 * rwnx_set_rc_opt - set rate control optimize flag to lmac
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @psr: rts/cts protection psr, if tx psr < psr, enable rts/cts protetion. otherwith disable protection
 *
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_set_rc_opt_prot_psr(struct rwnx_vif *vif, uint8 psr);

/**
 * rwnx_set_rc_opt - set rate control optimize flag to lmac
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @psr: shortgi protection psr, if tx psr > psr when tx rate is max tx rate, enable shortgi.
 * otherwith disable shortGI
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_set_rc_opt_shortgi_psr(struct rwnx_vif *vif, uint8 psr);

/**
 * rwnx_set_rc_opt - set rate control optimize flag to lmac
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @fix_bw: fix bw set by umac.
 * otherwith disable shortGI
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_send_set_rc_opt_fix_bw(struct rwnx_vif *vif, uint8 fix_bw);

/**
 * rwnx_vif_info_switch_channel - switch channel directly, not in csa way.
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @target: channel information
 * @cnt: channel count
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_vif_info_switch_channel(struct rwnx_vif *vif, struct rwnx_ch_switch_target *target, u8 cnt);

/**
 * rwnx_vif_info_ap_perform_ps - used in AP mode, perform power save in in unconventional way.
 * set psm flag to lmac. a falg of non-zero indicates that the ap enter sleep,
 * regardless of the beacon frame.
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @ps_enable: ap psm flag
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_vif_info_ap_perform_ps(struct rwnx_vif *vif, uint8 ps_enable);

/**
 * rwnx_vif_info_ap_change_beaconing - used in AP mode, to start/stop bcn transmit.
 * non zero will do effect.
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @bcn_enable: on/off beacon transmit
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_vif_info_ap_change_beaconing(struct rwnx_vif *vif, bool bcn_enable);

/**
 * rwnx_set_rc_fix_table -  set lmac fix rate table.
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @tb: rate table
 *      bit[0-7] is rate table idx 0 value
 *      bit[8-15] is rate table idx 1 value
 *      bit[16-23] is rate table idx 2 value
 *      bit[24-31] is rate table idx 3 value
 * @return: 0 on success and <0 upon error.
 */
int rwnx_set_rc_fix_table(struct rwnx_vif *vif, uint32 tb);

/**
 * rwnx_set_rc_fix_cnt -  set lmac fix rate table.
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @cnt: rate table
 *      bit[0-1] rate table idx 0 retry cnt
 *      bit[2-3] rate table idx 1 retry cnt
 *      bit[4-5] rate table idx 2 retry cnt
 *      bit[6-7] rate table idx 3 retry cnt
 * @return: 0 on success and <0 upon error.
 */
int rwnx_set_rc_fix_cnt(struct rwnx_vif *vif, u8 cnt);

/**
 * rwnx_vif_info_set_csa_info - to set CSA info
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @chan: channel information
 * @csa_count: CSA count
 * @switch_tsf: TSF time to switch channel
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_vif_info_set_csa_info(struct rwnx_vif *vif, struct mac_chan_op *chan,
                               uint8_t csa_count, uint64_t switch_tsf);

/**
 * rwnx_vif_info_get_chan_loading - to get CCA busy info in current work channel
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @busy_time: pointer to get busy time
 * @measure_time: pointer to get measure time
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_vif_info_get_chan_loading(struct rwnx_vif *vif, uint32_t *busy_time, uint32_t *measure_time);

#ifdef CONFIG_WIFI_RM_EXTEND
/**
 * rwnx_vif_info_chan_cca_busy_detect - to detect CCA busy in given chan and time
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @chan: channel information on which to do the CCA detection
 * @detect_time: detection duration
 * @start_tsf: detection start timestamp
 * @flags: specific flags for detection behavior, @ref enum cca_detect_flag
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_vif_info_chan_cca_busy_detect(struct rwnx_vif *vif, struct mac_chan_op *chan,
                                       uint32_t detect_time, uint64_t start_tsf, uint8_t flags);

#ifdef CONFIG_WIFI_RM_EXTEND_AFH_SUPPORT
/**
 * rwnx_vif_info_chan_afh_detect - AFH detect with given parameters
 *
 *
 * @vif: struct rwnx_vif(virtual Interface)
 * @chan: the chan to detect
 * @detect_time: detection duration
 * @start_time: detect start time
 * @channel_count: total number of channels to be detected
 * @type: detect band type, 2.4 GHz or 5 GHz
 * @mode: detect mode
 * @detect_counter: total detect counters
 * @ch_detect_interval: Channel detect interval
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_vif_info_chan_afh_detect(struct rwnx_vif *vif, struct mac_chan_op *chan,
                                  uint32_t detect_time, uint64_t start_time, uint8_t channel_count,
                                  uint8_t type, uint8_t mode, uint8_t detect_counter, uint32_t ch_detect_interval);
#endif
#endif /* CONFIG_WIFI_RM_EXTEND */

/**
 * rwnx_vif_info_notify_ip - notify the IP address to the firmware
 *
 * @vif: struct rwnx_vif (Virtual Interface)
 * @ip: IP address of the vif
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_vif_info_notify_ip(struct rwnx_vif *vif, u32 ip);

/**
 * rwnx_vif_info_add_ba - add BA agreement for a peer station/TID
 *
 * @vif: struct rwnx_vif (Virtual Interface)
 * @mac_addr: Peer station MAC address
 * @tid: TID for which the BA agreement is added
 *
 * @return: 0 on success and <0 upon error.
 */
int rwnx_vif_info_add_ba(struct rwnx_vif *vif, const u8 *mac_addr, u8 tid);

#endif /* _RWNX_DEBUG_H_ */
