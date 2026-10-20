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

void rwnx_ll_msg_init(struct rwnx_plat *rwnx_plat);
int rwnx_ll_switch_channel(struct rwnx_hw *rwnx_hw, struct rwnx_vif *rwnx_vif,
                           struct rwnx_ch_switch_target *target, u8 cnt);
int rwnx_ll_cca_busy_detect(struct rwnx_hw *rwnx_hw, uint8_t vif_idx, struct rwnx_cca_busy_detect *cca);
void rwnx_ll_bcn_change(struct rwnx_hw *rwnx_hw, u8 vif_idx, u32 bcn_addr,
                         u16 bcn_len, u16 tim_oft, u16 fhss_tx_cnt, u16 *csa_oft, u64 timestamp);
int rwnx_ll_set_narrow_bw(struct rwnx_hw *rwnx_hw, uint8_t bw, uint8_t mode);
#endif /*CONFIG_RWNX_LOW_LATENCY_MSG*/
#endif /*_RWNX_CONTROL_H_*/
