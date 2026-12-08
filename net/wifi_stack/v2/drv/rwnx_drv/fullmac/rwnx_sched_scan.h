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

#ifndef _RWNX_SCHED_SCAN_H_
#define _RWNX_SCHED_SCAN_H_

#ifdef CONFIG_WIFI_SCHED_SCAN

#include "lmac_msg.h"
#include "lmac_mac_types.h"

/* Limits, must match the firmware definitions */
#define RWNX_SCHED_SCANU_SSIDS_NUM_LIMIT            SCAN_SSID_MAX
#define RWNX_SCHED_SCANU_MATCH_SETS_NUM_LIMIT       10
#define RWNX_SCHED_SCANU_CHANNELS_NUM_LIMIT         10
#define RWNX_SCHED_SCANU_IE_LEN_LIMIT               SCANU_MAX_IE_LEN
#define RWNX_SCHED_SCANU_SCHEME_NUM_LIMIT           3
#define RWNX_SCHED_SCANU_SCHEME_INTERVAL_LIMIT      4096
#define RWNX_SCHED_SCANU_SCHEME_ITERATIONS_LIMIT    (0xff - 1)
#define RWNX_SCHED_SCANU_DELAY_LIMIT                4096

/* Sched scan custom request ops, must match the firmware definition */
enum rwnx_sched_scan_ops {
    RWNX_SCHED_SCAN_OPS_SET_MATCH_SETS = 0,
    RWNX_SCHED_SCAN_OPS_SET_PLANS,
    RWNX_SCHED_SCAN_OPS_SET_CHANNELS,
    RWNX_SCHED_SCAN_OPS_SET_NORMAL_CFG,
    RWNX_SCHED_SCAN_OPS_START,
    RWNX_SCHED_SCAN_OPS_STOP,
};

struct rwnx_hw;
struct wpa_driver_scan_params;

struct rwnx_sched_scan_match_set_param {
    /// SSID to be matched; may be zero-length in case of BSSID match
    /// or no match (RSSI only)
    struct mac_ssid ssid;
    /// BSSID to be matched; may be all-zero BSSID in case of SSID match
    /// or no match (RSSI only)
    uint8_t bssid[MAC_ADDR_LEN];
    /// Don't report scan results below this threshold (in dBm)
    int8_t rssi_thold;
};

struct rwnx_sched_scan_plan_param {
    /// Number of scan iterations in this scan plan. Zero means
    /// infinite loop.
    /// The last scan plan will always have this parameter set to zero,
    /// all other scan plans will have a finite number of iterations.
    uint32_t iterations:8;
    /// Interval between scheduled scan iterations. In seconds.
    uint32_t interval:24;
};

struct rwnx_sched_scan_match_sets_param {
    /// Number of match sets
    int n_match_sets;
    /// Sets of parameters to be matched for a scan result
    /// entry to be considered valid and to be passed to the host
    /// (others are filtered out).
    /// If omitted, all results are passed.
    struct rwnx_sched_scan_match_set_param match_sets[RWNX_SCHED_SCANU_MATCH_SETS_NUM_LIMIT];
};

struct rwnx_sched_scan_plans_param {
    /// Delay in seconds to use before starting the first scan
    /// cycle.
    uint32_t delay;
    /// Number of scan plans, at least 1.
    int n_scan_plans;
    /// Scan plans to be executed in this scheduled scan. Lowest
    /// index must be executed first.
    struct rwnx_sched_scan_plan_param scan_plans[RWNX_SCHED_SCANU_SCHEME_NUM_LIMIT];
};

struct rwnx_sched_scan_channels_param {
    /// Total number of channels to scan. 0 means full channel scanning.
    uint8_t n_channels;
    /// Channels to scan on.
    struct mac_chan_def channels[RWNX_SCHED_SCANU_CHANNELS_NUM_LIMIT];
};

struct rwnx_bss_select_adjust {
    /// band of BSS which should match for RSSI level adjustment.
    uint8_t band;
    /// value of RSSI level adjustment.
    int8_t delta;
};

struct rwnx_sched_scan_normal_cfgs_param {
    /// Number of SSIDs
    int n_ssids;
    /// SSIDs to scan for (passed in the probe_reqs in active scans)
    struct mac_ssid ssids[RWNX_SCHED_SCANU_SSIDS_NUM_LIMIT];
    /// Indicates whether @relative_rssi is set or not.
    bool relative_rssi_set;
    /// Relative RSSI threshold in dB to restrict scan result
    /// reporting in connected state to cases where a matching BSS is determined
    /// to have better or slightly worse RSSI than the current connected BSS.
    /// The relative RSSI threshold values are ignored in disconnected state.
    int8_t relative_rssi;
    /// Delta dB of RSSI preference to be given to the BSSs that belong
    /// to the specified band while deciding whether a better BSS is reported
    /// using @relative_rssi.
    struct rwnx_bss_select_adjust rssi_adjust;
};

struct mm_sched_scan_set_match_sets {
    /// Header of custom request
    struct mm_custom_req_hdr hdr;
    /// Index of vif
    uint8_t vif_idx;
    /// Identifies this request.
    uint64_t reqid;
    /// Parameter of custom request
    struct rwnx_sched_scan_match_sets_param param;
};

struct mm_sched_scan_set_plans {
    /// Header of custom request
    struct mm_custom_req_hdr hdr;
    /// Index of vif
    uint8_t vif_idx;
    /// Identifies this request.
    uint64_t reqid;
    /// Parameter of custom request
    struct rwnx_sched_scan_plans_param param;
};

struct mm_sched_scan_set_channels {
    /// Header of custom request
    struct mm_custom_req_hdr hdr;
    /// Index of vif
    uint8_t vif_idx;
    /// Identifies this request.
    uint64_t reqid;
    /// Parameter of custom request
    struct rwnx_sched_scan_channels_param param;
};

struct mm_sched_scan_set_normal_cfgs {
    /// Header of custom request
    struct mm_custom_req_hdr hdr;
    /// Index of vif
    uint8_t vif_idx;
    /// Identifies this request.
    uint64_t reqid;
    /// Parameter of custom request
    struct rwnx_sched_scan_normal_cfgs_param param;
};

struct mm_sched_scan_start {
    /// Header of custom request
    struct mm_custom_req_hdr hdr;
    /// Index of vif
    uint8_t vif_idx;
    /// Identifies this request.
    uint64_t reqid;
};

struct mm_sched_scan_stop {
    /// Header of custom request
    struct mm_custom_req_hdr hdr;
    /// Index of vif
    uint8_t vif_idx;
    /// Identifies this request.
    uint64_t reqid;
};

/**
 * rwnx_sched_scan_start - configure and start a sched scan
 *
 * Sends the custom requests in sequence: SET_MATCH_SETS, SET_PLANS,
 * SET_CHANNELS, SET_NORMAL_CFG and START. Aborts at the first failure.
 *
 * @rwnx_hw: driver main structure
 * @vif_idx: index of the vif to run the sched scan on
 * @params: sched scan configuration, the same parameters as the
 *          wpa_supplicant sched_scan() driver callback
 * @reqid: id identifying this request, used in the result indication
 *
 * Returns: 0 on success, negative errno on failure
 */
int rwnx_sched_scan_start(struct rwnx_hw *rwnx_hw, uint8_t vif_idx,
                          struct wpa_driver_scan_params *params,
                          uint32_t reqid);

/**
 * rwnx_sched_scan_stop - stop the running sched scan
 *
 * @rwnx_hw: driver main structure
 * @vif_idx: index of the vif the sched scan runs on
 * @reqid: request id of the running sched scan
 *
 * Returns: 0 on success, negative errno on failure
 */
int rwnx_sched_scan_stop(struct rwnx_hw *rwnx_hw, uint8_t vif_idx, uint32_t reqid);

/**
 * rwnx_sched_scan_result_ind - handle MM_SCHED_SCAN_RESULT_IND from firmware
 *
 * Forwards the match notification to the supplicant through the cfgrwnx
 * event channel, where the driver wrapper reports it to the supplicant
 * core as EVENT_SCAN_RESULTS.
 *
 * @rwnx_hw: driver main structure
 * @ind: indication payload carried in the LMAC message
 *
 * Returns: 0 on success, negative errno on failure
 */
int rwnx_sched_scan_result_ind(struct rwnx_hw *rwnx_hw, struct mm_sched_scan_result_ind *ind);

#endif /* CONFIG_WIFI_SCHED_SCAN */

#endif /* _RWNX_SCHED_SCAN_H_ */
