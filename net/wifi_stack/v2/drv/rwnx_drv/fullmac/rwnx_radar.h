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

#ifndef _RWNX_RADAR_H_
#define _RWNX_RADAR_H_

/**
 * enum rwnx_dfs_regions - regulatory DFS regions
 *
 * @RWNX_DFS_UNSET: Country has no DFS master region specified
 * @RWNX_DFS_FCC: Country follows DFS master rules from FCC
 * @RWNX_DFS_ETSI: Country follows DFS master rules from ETSI
 * @RWNX_DFS_JP: Country follows DFS master rules from JP/MKK/Telec
 * @RWNX_DFS_KR: Country follows DFS master rules from KR
 */
enum rwnx_dfs_regions {
    RWNX_DFS_UNSET  = 0,
    RWNX_DFS_FCC    = 1,
    RWNX_DFS_ETSI   = 2,
    RWNX_DFS_JP     = 3,
    RWNX_DFS_KR     = 4,
};

struct rwnx_vif;
struct rwnx_hw;

enum rwnx_radar_chain {
    RWNX_RADAR_RIU = 0,
    RWNX_RADAR_FCU,
    RWNX_RADAR_LAST
};

enum rwnx_radar_detector {
    RWNX_RADAR_DETECT_DISABLE = 0, /* Ignore radar pulses */
    RWNX_RADAR_DETECT_ENABLE  = 1, /* Process pattern detection but do not
                                      report radar to upper layer (for test) */
    RWNX_RADAR_DETECT_REPORT  = 2  /* Process pattern detection and report
                                      radar to upper layer. */
};

/**
 * struct dfs_setting - DFS setting
 * @dfs_enable: manually disable DFS if temporarily no need
 * @dfs_region: used dfs_region to detect, may corresponds to country code
*/
struct dfs_setting {
    u8 dfs_enable;
    enum rwnx_dfs_regions dfs_region;
};

#ifdef CONFIG_RWNX_RADAR

#define RWNX_RADAR_PULSE_MAX  16

/**
 * struct rwnx_radar_pulses - List of pulses reported by HW
 * @index: write index
 * @count: number of valid pulses
 * @buffer: buffer of pulses
 */
struct rwnx_radar_pulses {
    /* Last radar pulses received */
    int index;
    int count;
    u32 buffer[RWNX_RADAR_PULSE_MAX];
};

/**
 * struct dfs_pattern_detector - DFS pattern detector
 * @region: active DFS region, NL80211_DFS_UNSET until set
 * @num_radar_types: number of different radar types
 * @last_pulse_ts: time stamp of last valid pulse in usecs
 * @prev_time:
 * @radar_detector_specs: array of radar detection specs
 * @channel_detectors: list connecting channel_detector elements
 */
struct dfs_pattern_detector {
    u8 enabled;
    enum rwnx_dfs_regions region;
    u8 num_radar_types;
    u64 last_pulse_ts;
    u32 prev_time;
    const struct radar_detector_specs *radar_spec;
    struct dlist detectors[];
};

#define NX_NB_RADAR_DETECTED 4

/**
 * struct rwnx_radar_detected - List of radar detected
 */
struct rwnx_radar_detected {
    u16 index;
    u16 count;
    s64 time[NX_NB_RADAR_DETECTED];
    s16 freq[NX_NB_RADAR_DETECTED];
};


struct rwnx_radar {
    struct rwnx_radar_pulses pulses[RWNX_RADAR_LAST];
    struct dfs_pattern_detector *dpd[RWNX_RADAR_LAST];
    struct rwnx_radar_detected detected[RWNX_RADAR_LAST];
    struct work_struct detection_work;  /* Work used to process radar pulses */
    spinlock_t lock;                    /* lock for pulses processing */
    struct delayed_work cac_work;       /* Work used to handle CAC */
    struct rwnx_vif *cac_vif;           /* vif on which we started CAC */
    struct rwnx_vif *vif;               /* vif to handle radar event */
};

bool rwnx_radar_detection_init(struct rwnx_radar *radar);
void rwnx_radar_detection_deinit(struct rwnx_radar *radar);
bool rwnx_radar_set_domain(struct rwnx_radar *radar,
                           enum rwnx_dfs_regions region);
void rwnx_radar_detection_enable(struct rwnx_radar *radar, u8 enable, u8 chain);
bool rwnx_radar_detection_is_enable(struct rwnx_radar *radar, u8 chain);
void rwnx_radar_start_cac(struct rwnx_radar *radar, u32 cac_time_ms,
                          struct rwnx_vif *vif);
void rwnx_radar_cancel_cac(struct rwnx_radar *radar);
void rwnx_radar_detection_enable_on_cur_channel(struct rwnx_hw *rwnx_hw);
int  rwnx_radar_dump_pattern_detector(char *buf, size_t len,
                                      struct rwnx_radar *radar, u8 chain);
int  rwnx_radar_dump_radar_detected(char *buf, size_t len,
                                    struct rwnx_radar *radar, u8 chain);

void rwnx_radar_clear_pri_detector(struct rwnx_radar *radar);

enum rwnx_dfs_regions rwnx_radar_get_dfs_region(void);

void rwnx_radar_update_dfs_region(struct rwnx_radar *radar, char *country);
#else

struct rwnx_radar {
};

static inline bool rwnx_radar_detection_init(struct rwnx_radar *radar)
{return true;}

static inline void rwnx_radar_detection_deinit(struct rwnx_radar *radar)
{}

static inline bool rwnx_radar_set_domain(struct rwnx_radar *radar,
                                         enum rwnx_dfs_regions region)
{return true;}

static inline void rwnx_radar_detection_enable(struct rwnx_radar *radar,
                                               u8 enable, u8 chain)
{}

static inline bool rwnx_radar_detection_is_enable(struct rwnx_radar *radar,
                                                 u8 chain)
{return false;}

static inline void rwnx_radar_start_cac(struct rwnx_radar *radar,
                                        u32 cac_time_ms, struct rwnx_vif *vif)
{}

static inline void rwnx_radar_cancel_cac(struct rwnx_radar *radar)
{}

static inline void rwnx_radar_detection_enable_on_cur_channel(struct rwnx_hw *rwnx_hw)
{}

static inline int rwnx_radar_dump_pattern_detector(char *buf, size_t len,
                                                   struct rwnx_radar *radar,
                                                   u8 chain)
{return 0;}

static inline int rwnx_radar_dump_radar_detected(char *buf, size_t len,
                                                 struct rwnx_radar *radar,
                                                 u8 chain)
{return 0;}

static inline void rwnx_radar_update_dfs_region(struct rwnx_radar *radar, char *country)
{}

#endif /* CONFIG_RWNX_RADAR */

#endif // _RWNX_RADAR_H_
