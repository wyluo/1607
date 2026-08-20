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
#if !(defined(CHIP_SUBSYS_M55C1) || defined(CHIP_SUBSYS_M55C2) || defined(CHIP_SUBSYS_M55C3))

#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "hal_rmt_ipc_pri.h"

#define SYS2HP_BIT_OFFSET                  8

#define SYS2HP_IPC_NAME                     m55c0_2_dspc0
#define SYS2HP_IPC_NAME_STR                 "M55C0-DSPC0"

#ifndef SYS2HP_CHAN_MSG_CNT
#define SYS2HP_CHAN_MSG_CNT                 RMT_IPC_DEFAULT_CHAN_MSG_CNT
#endif

#ifdef CHIP_SUBSYS_DSP
#define SYS2HP_CFG_QUAL                    const
#else
// M55c0
#define SYS2HP_CFG_QUAL                    SYNC_DATA_LOC
#endif

#if defined(M55C1_AS_MAIN_MCU) || defined(CHIP_SUBSYS_DSP)
// Make sure MCU has finished accessing CP TCM before CP enters sleep
#define WAKE_LOCK_ENABLE
#endif

#define SYS_CFG_PTR_LOC                     (SYS_HIFI4C0_MAILBOX_BASE + 0)
#define HP_CFG_PTR_LOC                      (SYS_HIFI4C0_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((2 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= SYS_HIFI4C0_MAILBOX_SIZE, "SYS_HIFI4C0_MAILBOX_SIZE too small");

#include CHIP_SPECIFIC_HDR(hal_sys2hp_pri)

static const IRQn_Type rx_irq_id[SYS2HP_CHAN_QTY] = {
#ifdef CHIP_SUBSYS_DSP
    M55C0_DSPC0_DATA_IRQn,
    M55C0_DSPC0_DATA1_IRQn,
#else
    DSPC02M55C0_DATA_IRQn,
    DSPC02M55C0_DATA1_IRQn,
#endif
};

static const IRQn_Type tx_irq_id[SYS2HP_CHAN_QTY] = {
#ifdef CHIP_SUBSYS_DSP
    DSPC0_M55C0_DONE_IRQn,
    DSPC0_M55C0_DONE1_IRQn,
#else
    M55C02DSPC0_DONE_IRQn,
    M55C02DSPC0_DONE1_IRQn,
#endif
};
#endif

