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

enum rwnx_rm_type {
    RWNX_RM_CCA_BUSY = 0,
    RWNX_RM_MAX,
};

struct rwnx_cca_busy_detect {
    uint8_t channel;
    uint32_t detect_time;
    uint64_t start_tsf;
    uint32_t freq_hop;
    uint8_t  flags;
    bool is_6ghz;
};

struct rwnx_rm_msg {
    uint8_t type;
    union {
        struct rwnx_cca_busy_detect cca_busy_detect;
    } val;
};

/**
 * rwnx_rm_cmd_process - Process the radio measurement related action.
 * @vif_idx: VIF index
 * @param: Pointer to the request param
*/
int rwnx_rm_cmd_process(uint8_t vif_idx, void *param);

#endif /* _RWNX_RM_H_ */