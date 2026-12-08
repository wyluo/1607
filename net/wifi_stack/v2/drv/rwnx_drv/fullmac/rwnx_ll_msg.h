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

#ifndef _RWNX_LL_MSG_H_
#define _RWNX_LL_MSG_H_
#ifdef CONFIG_RWNX_LOW_LATENCY_MSG

#include "plat_types.h"
#include "rwnx_defs.h"
#include "rwnx_platform.h"
#include "reg_ipc_app.h"
#include "reg_access.h"
#include "rwnx_rm.h"
#include "rwnx_vifinfo.h"
#include "rwnx_debug.h"

enum LL_MSG_ENUM {
    LL_IRQ_TRIGGER = 0,
    LL_BCN_CHANGE_REQ,
    LL_REQ_SWITCH_CHANNEL,
    LL_REQ_NARROW_BW,
    LL_REQ_CCA_BUSY_DETECT,
};

struct mm_low_latency_msg
{
    uint32_t msg_mask;

    /// Beacon change message
    struct {
        struct mm_bcn_change_req bcn_param;
        uint64_t tx_time;
        uint8_t  fhss_tx_cnt;
    } bcn_req;

    /// Custom request message - switch channel
    struct vif_info_switch_channel_req switch_channel;

    /// Custom request message - narrow bandwidth
    struct narrow_bw_req narrow_bw;

    /// Custom request message - CCA busy detect
    struct vif_info_cca_busy_detect_req cca_busy_detect;

    /// Other low latency message
};

/* Compile-time guard: struct mm_low_latency_msg must fit within the
 * shared memory (1024 bytes). If it grows beyond this
 * limit the low-latency message transfer would be truncated, so fail the
 * build instead of silently overflowing at run time. */
STATIC_ASSERT(sizeof(struct mm_low_latency_msg) <= 1024,
              "struct mm_low_latency_msg exceeds 1024 bytes");

void rwnx_ll_msg_init(struct rwnx_plat *rwnx_plat);
int rwnx_ll_switch_channel(struct rwnx_hw *rwnx_hw, struct rwnx_vif *rwnx_vif,
                           struct rwnx_ch_switch_target *target, u8 cnt);
int rwnx_ll_cca_busy_detect(struct rwnx_hw *rwnx_hw, uint8_t vif_idx, struct rwnx_cca_busy_detect *cca);
void rwnx_ll_bcn_change(struct rwnx_hw *rwnx_hw, u8 vif_idx, u32 bcn_addr,
                         u16 bcn_len, u16 tim_oft, u16 fhss_tx_cnt, u16 *csa_oft, u64 timestamp);
int rwnx_ll_set_narrow_bw(struct rwnx_hw *rwnx_hw, uint8_t bw, uint8_t mode);
#endif /*CONFIG_RWNX_LOW_LATENCY_MSG*/
#endif /*_RWNX_CONTROL_H_*/
