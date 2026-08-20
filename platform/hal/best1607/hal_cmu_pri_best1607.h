
/***************************************************************************
 *
 * Copyright 2020-2025 BES.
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
#ifndef __HAL_CMU_PRI_BEST1607_H__
#define __HAL_CMU_PRI_BEST1607_H__

#if defined(SLEEP_MIN_SYS_FREQ_MHZ) && ( \
        (SLEEP_MIN_SYS_FREQ_MHZ == 48) || (SLEEP_MIN_SYS_FREQ_MHZ == 52) || \
        (SLEEP_MIN_SYS_FREQ_MHZ == 96) || (SLEEP_MIN_SYS_FREQ_MHZ == 104))
#define LPU_CLK_X2_X4
#endif

#define HAL_CMU_RC_STABLE_TIME          0 /* 50 */
#define HAL_CMU_OSC_STABLE_TIME         1200

#define HAL_CMU_PLL_LOCKED_TIMEOUT_US   200
#define HAL_CMU_X4_LOCKED_TIMEOUT_US    50 /* x2x4_pu: 32us, x2x4_locked: (1+10)us */
#define HAL_CMU_LPU_EXTRA_TIMEOUT_US    0
#define HAL_CMU_26M_READY_TIMEOUT_US    HAL_CMU_OSC_STABLE_TIME
#define HAL_CMU_RC_READY_TIMEOUT_US     HAL_CMU_RC_STABLE_TIME

#define HAL_CMU_PLL_LOCKED_TIMEOUT      US_TO_TICKS(HAL_CMU_PLL_LOCKED_TIMEOUT_US)
#define HAL_CMU_26M_READY_TIMEOUT       US_TO_TICKS(HAL_CMU_26M_READY_TIMEOUT_US)
#define HAL_CMU_LPU_EXTRA_TIMEOUT       US_TO_TICKS(HAL_CMU_LPU_EXTRA_TIMEOUT_US)

#define IS_X4_FREQ(f)                   (HAL_CMU_FREQ_48M < (f) && (f) <= HAL_CMU_FREQ_96M)
#define IS_AXI_X4_FREQ(f)               (HAL_CMU_AXI_FREQ_48M < (f) && (f) <= HAL_CMU_AXI_FREQ_96M)

struct SAVED_CMU_REGS_T;
struct SAVED_HPCMU_REGS_T;

void save_sys_cmu_regs(struct SAVED_CMU_REGS_T *sav);

void restore_sys_cmu_regs(const struct SAVED_CMU_REGS_T *sav);

void save_hp_cmu_regs(struct SAVED_HPCMU_REGS_T *sav);

void restore_hp_cmu_regs(const struct SAVED_HPCMU_REGS_T *sav);

void hal_cmu_rf_access_set_apb_mode(void);

#endif
