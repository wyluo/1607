/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "plat_addr_map.h"

#if !defined(CHIP_SUBSYS_BTH) && \
        ((!defined(CHIP_SUBSYS_DSP) && defined(CHIP_SUBSYS_M55C1)) || \
        (defined(CHIP_SUBSYS_DSP) && !defined(CHIP_ROLE_CP)))

#include "cmsis_nvic.h"
#include "hal_rmt_ipc_pri.h"

#define MCU2CP_IPC_NAME                     m55c1_2_dspc0
#define MCU2CP_IPC_NAME_STR                 "M55C1-DSPC0"

#define MCU2CP_BIT_NAME                     M55C1_2_DSPC0
#define CP2MCU_BIT_NAME                     DSPC0_2_M55C1

#ifdef CHIP_SUBSYS_DSP
#define CP_ROLE
#endif

// MCU IRQ Origination REG
#define MCU2CP_IRQ_SET                      M552DSP_IRQ_SET1
#define MCU2CP_IRQ_CLR                      M552DSP_IRQ_CLR1
// CP IRQ Origination REG
#define CP2MCU_IRQ_SET                      M552DSP_IRQ_SET1
#define CP2MCU_IRQ_CLR                      M552DSP_IRQ_CLR1

#ifndef MCU2CP_CHAN_MSG_CNT
#define MCU2CP_CHAN_MSG_CNT                 RMT_IPC_DEFAULT_CHAN_MSG_CNT
#endif

// Make sure receiver has finished accessing sender TCM before sender enters sleep
#define WAKE_LOCK_ENABLE

#define MCU_CFG_PTR_LOC                     (SYS_HIFI4C0_MAILBOX_BASE + 2 * sizeof(struct HAL_RMT_IPC_CFG_T *))
#define CP_CFG_PTR_LOC                      (SYS_HIFI4C0_MAILBOX_BASE + 3 * sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((4 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= SYS_HIFI4C0_MAILBOX_SIZE, "SYS_HIFI4C0_MAILBOX_SIZE too small");

#include CHIP_SPECIFIC_HDR(hal_mcu2cp_pri)

static const IRQn_Type rx_irq_id[MCU2CP_CHAN_QTY] = {
#ifdef CHIP_SUBSYS_DSP
    M55C1_DSPC0_DATA_IRQn,
    M55C1_DSPC0_DATA1_IRQn,
#else
    DSPC0_MCU_DATA_IRQn,
    DSPC0_MCU_DATA1_IRQn,
#endif
};

static const IRQn_Type tx_irq_id[MCU2CP_CHAN_QTY] = {
#ifdef CHIP_SUBSYS_DSP
    DSPC0_M55C1_DONE_IRQn,
    DSPC0_M55C1_DONE1_IRQn,
#else
    MCU_DSPC0_DONE_IRQn,
    MCU_DSPC0_DONE1_IRQn,
#endif
};

#endif

