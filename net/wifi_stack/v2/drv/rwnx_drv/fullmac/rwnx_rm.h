/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

#ifndef _RWNX_RM_H_
#define _RWNX_RM_H_

#include "net_defs.h"
#include "rwnx_defs.h"

#define RWNX_AFH_MAX_CHANNELS_2G4     (13)
#define RWNX_AFH_MAX_RSSI_DEFAULT     (-1000)
#define RWNX_AFH_MIN_RSSI_DEFAULT     (1000)
#define RWNX_AFH_SM_RSSI_16B_DEFAULT  (-12800)
#define RWNX_AFH_CURR_RSSI_DEFAULT    (4095)

enum rwnx_rm_type {
    RWNX_RM_CCA_BUSY = 0,
    RWNX_RM_AFH_2G4 = 1,
    RWNX_RM_AFH_5G = 2,
    RWNX_RM_MAX,
};

enum {
    RWNX_AFH_BAND_2G4 = 0,
    RWNX_AFH_BAND_5G,
};

enum {
    AFH_DETECT_STOP = 0,
    AFH_DETECT_TX_IDLE_TRIGGER,
    AFH_DETECT_SCAN_ALL_CONTINUOUS,
    AFH_DETECT_MAX,
};

struct rwnx_cca_busy_detect {
    uint8_t channel;
    uint32_t detect_time;
    uint64_t start_tsf;
    uint32_t freq_hop;
    uint8_t  flags;
    bool is_6ghz;
};

#ifdef CONFIG_WIFI_RM_EXTEND_AFH_SUPPORT
struct rwnx_afh_detect_param {
    uint64_t start_tsf;
    uint32_t detect_time;
    uint32_t selected_channel;
    uint8_t diff_th;
    uint8_t max_acp;
    uint8_t beta;
    uint8_t target_ch_num;
    uint8_t mode;
    uint8_t detect_counter;
    uint8_t user_process_result;
    uint32_t detect_interval;
};
#endif

struct rwnx_rm_msg {
    uint8_t type;
    union {
        struct rwnx_cca_busy_detect cca_busy_detect;
#ifdef CONFIG_WIFI_RM_EXTEND_AFH_SUPPORT
        struct rwnx_afh_detect_param afh_detect;
#endif
    } val;
};

/**
 * rwnx_rm_cmd_process - Process the radio measurement related action.
 * @vif_idx: VIF index
 * @param: Pointer to the request param
*/
int rwnx_rm_cmd_process(uint8_t vif_idx, void *param);

#ifdef CONFIG_WIFI_RM_EXTEND_AFH_SUPPORT

/**
 * rwnx_afh_data_process - AFH detect data preprocess
 *
 * @afh_band_type: Detect band type
 * @vif: Pointer to the vif doing the AFH
 * @count: Count of data
 * @data: AFH measurement data
 *
*/
void rwnx_afh_data_process(uint8_t afh_band_type, struct rwnx_vif *vif,
                           uint8_t count, struct mm_afh_data *data);
#endif

#endif /* _RWNX_RM_H_ */
