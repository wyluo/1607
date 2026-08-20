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
#if !defined(CHIP_SUBSYS_DSP)

#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "hal_rmt_ipc_pri.h"

#define MCU2CP_IPC_NAME                     m55c0_2_m55c1
#define MCU2CP_IPC_NAME_STR                 "M55C0-M55C1"

#if defined(M55C1_AS_MAIN_MCU)
#define MCU2CP_BIT_NAME                     M55C1_2_M55C0
#define CP2MCU_BIT_NAME                     M55C0_2_M55C1
#else
#define MCU2CP_BIT_NAME                     M55C0_2_M55C1
#define CP2MCU_BIT_NAME                     M55C1_2_M55C0
#endif

#if (defined(CHIP_SUBSYS_M55C1) ^ defined(M55C1_AS_MAIN_MCU))
#define CP_ROLE
#endif

// MCU IRQ Origination REG
#define MCU2CP_IRQ_SET                      M552DSP_IRQ_SET0
#define MCU2CP_IRQ_CLR                      M552DSP_IRQ_CLR0
// CP IRQ Origination REG
#define CP2MCU_IRQ_SET                      M552DSP_IRQ_SET0
#define CP2MCU_IRQ_CLR                      M552DSP_IRQ_CLR0

#ifndef MCU2CP_CHAN_MSG_CNT
#define MCU2CP_CHAN_MSG_CNT                 RMT_IPC_DEFAULT_CHAN_MSG_CNT
#endif

#if (defined(CHIP_SUBSYS_M55C1) ^ defined(M55C1_AS_MAIN_MCU))
// Make sure MCU has finished accessing CP TCM before CP enters sleep
#define WAKE_LOCK_ENABLE
#endif

#if defined(M55C1_AS_MAIN_MCU)
#define MCU_CFG_PTR_LOC                     (SYS_M55C0_MAILBOX_BASE + 0)
#define CP_CFG_PTR_LOC                      (SYS_M55C0_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((2 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= SYS_M55C0_MAILBOX_SIZE, "SYS_M55C1_MAILBOX_SIZE too small");
#else
#define MCU_CFG_PTR_LOC                     (SYS_M55C1_MAILBOX_BASE + 0)
#define CP_CFG_PTR_LOC                      (SYS_M55C1_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((2 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= SYS_M55C1_MAILBOX_SIZE, "SYS_M55C1_MAILBOX_SIZE too small");
#endif

#include CHIP_SPECIFIC_HDR(hal_mcu2cp_pri)

static const IRQn_Type rx_irq_id[MCU2CP_CHAN_QTY] = {
    M55C12M55C0_DATA_IRQn,
    M55C12M55C0_DATA1_IRQn,
};

static const IRQn_Type tx_irq_id[MCU2CP_CHAN_QTY] = {
    M55C02M55C1_DONE_IRQn,
    M55C02M55C1_DONE1_IRQn,
};

#endif

