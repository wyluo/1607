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

#ifndef _RWNX_STATISTIC_H_
#define _RWNX_STATISTIC_H_

#include "bwifi_hal.h"
#include "rwnx_defs.h"

struct rwnx_rate_stats;

void rwnx_stats_update_peer_tx_rate(struct rwnx_hw *rwnx_hw,
                                    struct rwnx_sta *rwnx_sta,
                                    struct me_rc_stats_cfm *rc_stats);

void rwnx_stats_update_peer_rx_rate(struct rwnx_hw *rwnx_hw,
                                    struct rwnx_sta *sta,
                                    struct rx_vector_1 *rxvect);

void rwnx_stats_get_rate_info(struct rwnx_hw *rwnx_hw, struct rwnx_sta *sta,
                              struct bwifi_rate_stats *rate_stats);

void rwnx_stats_enable_rate_statistic(struct rwnx_hw *rwnx_hw, bool enable);

void rwnx_stats_get_tx_rate(struct rwnx_hw *rwnx_hw, struct rwnx_sta *sta,
                            struct bwifi_rate_cfg *tx_rate);

struct bwifi_rate_cfg rwnx_stats_get_last_rx_rate(struct rwnx_sta *sta);

void rwnx_stats_update_txcfm_delay(struct rwnx_sw_txhdr *sw_txhdr);

void rwnx_stats_get_tx_fail_info(struct rwnx_hw *rwnx_hw, struct rwnx_sta *sta,
                                 struct bwifi_tx_fail_stats *tx_fail);

void rwnx_stats_get_tx_delay_info(struct rwnx_hw *rwnx_hw, struct rwnx_sta *sta,
                                  struct bwifi_tx_delay_stats *tx_delay);

void rwnx_stats_get_tp_dbg_info(struct rwnx_hw *rwnx_hw,
                                struct bwifi_tp_dbg_stats *tp_dbg_stats);

#ifdef WIFI_HOST_UPLOAD_LATENCY_STATISTICS
void rwnx_stats_update_rx_latency(struct rwnx_hw *rwnx_hw, struct rwnx_ipc_buf *ipc_buf);
#endif

void rwnx_stats_update_irq_latency(struct rwnx_hw *rwnx_hw);

void rwnx_stats_sta_init(struct rwnx_hw *rwnx_hw, struct rwnx_sta *sta);

void rwnx_stats_sta_deinit(struct rwnx_hw *rwnx_hw, struct rwnx_sta *sta);

void rwnx_stats_hw_init(struct rwnx_hw *rwnx_hw);

#endif /* _RWNX_STATISTIC_H_ */
