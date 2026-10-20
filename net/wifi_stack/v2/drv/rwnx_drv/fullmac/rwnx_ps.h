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

#ifndef _RWNX_PS_H_
#define _RWNX_PS_H_

#include "rwnx_defs.h"
#include "net_defs.h"

enum {
    RWNX_PS_STAT_OFF,
    RWNX_PS_STAT_ON,
};

enum p2p_noa_advanced_ps_req_ops {
    GC_ABS_EXTEND,
};

struct noa_abs_extend_req {
    struct mm_custom_req_hdr hdr;
    u8 vif_idx;
    s8 abs_oft;
};

int rwnx_ps_set_mode(struct rwnx_hw *rwnx_hw, u8 vif_idx, u8 ps);

#ifdef CONFIG_WIFI_PM_EXTEND
int rwnx_ps_set_mode_ext(struct rwnx_hw *rwnx_hw, u8 vif_idx, u8 ps);
#endif

int rwnx_ps_noa_request(struct rwnx_hw *rwnx_hw, struct rwnx_vif *rwnx_vif,
                        u8 count, u16 interval, u16 duration, bool dyn_noa);

int rwnx_ps_noa_gc_abs_extend(struct rwnx_hw *rwnx_hw, struct rwnx_vif *rwnx_vif, s8 abs_oft);

#endif /* _RWNX_PS_H_ */
