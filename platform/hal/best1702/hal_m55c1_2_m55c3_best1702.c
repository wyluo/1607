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
#if !defined(CHIP_SUBSYS_DSP)

#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "hal_rmt_ipc_pri.h"

#define SYS2HP_BIT_OFFSET                  2

#define SYS2HP_IPC_NAME                     m55c1_2_m55c3
#define SYS2HP_IPC_NAME_STR                 "M55C1-M55C3"

#ifndef SYS2HP_CHAN_MSG_CNT
#define SYS2HP_CHAN_MSG_CNT                 RMT_IPC_DEFAULT_CHAN_MSG_CNT
#endif

#ifdef CHIP_SUBSYS_M55C3
#define SYS2HP_CFG_QUAL                    const
#else
// M55c1
#define SYS2HP_CFG_QUAL                    SYNC_DATA_LOC
#endif

#if !defined(M55C1_AS_MAIN_MCU) || defined(CHIP_SUBSYS_M55C3)
// Make sure MCU has finished accessing CP TCM before CP enters sleep
#define WAKE_LOCK_ENABLE
#endif

#define SYS_CFG_PTR_LOC                     (SYS_M55C3_MAILBOX_BASE + 0)
#define HP_CFG_PTR_LOC                      (SYS_M55C3_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((2 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= SYS_M55C3_MAILBOX_SIZE, "SYS_M55C3_MAILBOX_SIZE too small");

#include CHIP_SPECIFIC_HDR(hal_sys2hp_pri)

static const IRQn_Type rx_irq_id[SYS2HP_CHAN_QTY] = {
    M55C32M55C1_DATA_IRQn,
    M55C32M55C1_DATA1_IRQn,
};

static const IRQn_Type tx_irq_id[SYS2HP_CHAN_QTY] = {
    M55C12M55C3_DONE_IRQn,
    M55C12M55C3_DONE1_IRQn,
};

#endif

