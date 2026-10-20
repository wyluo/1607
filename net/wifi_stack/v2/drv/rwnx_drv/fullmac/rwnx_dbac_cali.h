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

#ifndef __RWNX_DBAC_CALI_H__
#define __RWNX_DBAC_CALI_H__

#include "rwnx_defs.h"

#ifdef DBAC_CALI_DEBUG
#define DBAC_CALI_DEBUG_TRACE(str, ...) printk(KERN_INFO, str, ##__VA_ARGS__)
#else
#define DBAC_CALI_DEBUG_TRACE(str, ...)
#endif

/* Request maximum ROC duration for WiFi RF calibration */
#define DBAC_CALI_ROC_DURATION   (800)

/**
 * enum rwnx_cali_suspend_flags - RF calibration suspend flag
 *
 * @RWNX_CALI_SUSPEND_BY_BT: RF calibration is suspended due to BT A2DP or SCO running
 * @RWNX_CALI_SUSPEND_BY_IPC_LP: RF calibration is suspended due to mcu/wifi sleep
 *
 * note: In Wi-Fi TWS scenario, RF calibration suspended by BT A2DP state can be
 *       resumed when Wi-Fi audio start.
 */
enum rwnx_cali_suspend_flags {
    RWNX_CALI_SUSPEND_BY_BT     = BIT(0),
    RWNX_CALI_SUSPEND_BY_IPC_LP = BIT(1),
};

/*
 * enum rwnx_dyna_cali_status - Dynamic calibration status flag
 *
 * @RWNX_DYNA_CALI_ON: Dynammic calibration is turned on
 * @RWNX_DYNA_CALI_PAUSE: Dynamic calibration is requested to pause
 */
enum rwnx_dyna_cali_status {
    RWNX_DYNA_CALI_ON           = BIT(0),
    RWNX_DYNA_CALI_PAUSE        = BIT(1),
};

bool rwnx_dbac_calculate_chan(struct rwnx_hw *rwnx_hw, const u8 *ht_oper,
                              const u8 *vht_oper, struct mac_chan_op *mac_chan);

int rwnx_dbac_cali(struct rwnx_vif *rwnx_vif, int freq, const u8 *bss_ie, u32 bss_ie_len);

void rwnx_dbac_cali_ask_roc(void *env, bool roc_en, u16 *roc_channel);

void rwnx_dbac_cali_check(struct rwnx_hw *rwnx_hw, bool connect_fail,
                          const struct mac_chan_op *connect_chan);

void rwnx_dbac_set_invalid_cali(struct rwnx_hw *rwnx_hw, const u8 ctx_idx);

void rwnx_dbac_cali_step3_suspend(struct rwnx_hw *rwnx_hw, u8 reason);

void rwnx_dbac_cali_step3_resume(struct rwnx_hw *rwnx_hw, u8 reason);

void rwnx_dbac_dyna_cali_start(struct rwnx_hw *rwnx_hw);

void rwnx_dbac_dyna_cali_stop(struct rwnx_hw *rwnx_hw);

void rwnx_dbac_dyna_cali_suspend(struct rwnx_hw *rwnx_hw, u8 reason);

void rwnx_dbac_dyna_cali_resume(struct rwnx_hw *rwnx_hw, u8 reason);

int rwnx_dbac_cali_init(struct rwnx_hw *rwnx_hw);

void rwnx_dbac_cali_deinit(struct rwnx_hw *rwnx_hw);

/* Ensure mutual exclusion between calibration and scanning */
static inline void rwnx_dbac_cali_lock(struct rwnx_hw *rwnx_hw)
{
    DBAC_CALI_DEBUG_TRACE("%s %d >>>dbac_cali_lock\n", __func__, __LINE__);
    down(&rwnx_hw->rf_cali.chan_sema_lock);
    DBAC_CALI_DEBUG_TRACE("%s %d dbac_cali_lock>>>\n", __func__, __LINE__);
}

static inline void rwnx_dbac_cali_unlock(struct rwnx_hw *rwnx_hw)
{
    up(&rwnx_hw->rf_cali.chan_sema_lock);
    DBAC_CALI_DEBUG_TRACE("%s %d dbac_cali_unlock\n", __func__, __LINE__);
}

#endif // __RWNX_DBAC_CALI_H__
