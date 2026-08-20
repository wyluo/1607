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
#if defined(CHIP_SUBSYS_M55C1) || defined(CHIP_SUBSYS_M55C2)

#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "hal_rmt_ipc_pri.h"

#define MCU2CP_IPC_NAME                     m55c1_2_m55c2
#define MCU2CP_IPC_NAME_STR                 "M55C1-M55C2"

#define MCU2CP_BIT_NAME                     M55C1_2_M55C2
#define CP2MCU_BIT_NAME                     M55C2_2_M55C1

#ifdef CHIP_SUBSYS_M55C2
#define CP_ROLE
#endif

// MCU IRQ Origination REG
#define MCU2CP_IRQ_SET                      M55C22M55C1_IRQ_SET
#define MCU2CP_IRQ_CLR                      M55C22M55C1_IRQ_CLR
// CP IRQ Origination REG
#define CP2MCU_IRQ_SET                      M55C22M55C1_IRQ_SET
#define CP2MCU_IRQ_CLR                      M55C22M55C1_IRQ_CLR

#ifndef MCU2CP_CHAN_MSG_CNT
#define MCU2CP_CHAN_MSG_CNT                 RMT_IPC_DEFAULT_CHAN_MSG_CNT
#endif

#if !defined(M55C1_AS_MAIN_MCU) || defined(CHIP_SUBSYS_M55C2)
// Make sure MCU has finished accessing CP TCM before CP enters sleep
#define WAKE_LOCK_ENABLE
#endif

#define MCU_CFG_PTR_LOC                     (SYS_M55C2_MAILBOX_BASE + 0)
#define CP_CFG_PTR_LOC                      (SYS_M55C2_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((2 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= SYS_M55C2_MAILBOX_SIZE, "SYS_M55C2_MAILBOX_SIZE too small");

#include CHIP_SPECIFIC_HDR(hal_mcu2cp_pri)

static const IRQn_Type rx_irq_id[MCU2CP_CHAN_QTY] = {
    M55C22M55C1_DATA_IRQn,
    M55C22M55C1_DATA1_IRQn,
};

static const IRQn_Type tx_irq_id[MCU2CP_CHAN_QTY] = {
    M55C12M55C2_DONE_IRQn,
    M55C12M55C2_DONE1_IRQn,
};

#endif

