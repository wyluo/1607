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
#if !defined(CHIP_SUBSYS_M33C2)

#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "hal_rmt_ipc_pri.h"

#define MCU2CP_IPC_NAME                     m33c0_2_m33c1
#define MCU2CP_IPC_NAME_STR                 "M33C0-M33C1"

#define MCU2CP_BIT_NAME                     M33C0_2_M33C1
#define CP2MCU_BIT_NAME                     M33C1_2_M33C0

#ifdef CHIP_SUBSYS_M33C1
#define CP_ROLE
#endif

// MCU IRQ Origination REG
#define MCU2SUBSYS_IRQ_SET                      M33C02M33C1_IRQ_SET
#define MCU2SUBSYS_IRQ_CLR                      M33C02M33C1_IRQ_CLR
// CP IRQ Origination REG
#define SUBSYS2MCU_IRQ_SET                      M33C12M33C0_IRQ_SET
#define SUBSYS2MCU_IRQ_CLR                      M33C12M33C0_IRQ_CLR

#ifndef MCU2CP_CHAN_MSG_CNT
#define MCU2CP_CHAN_MSG_CNT                 RMT_IPC_DEFAULT_CHAN_MSG_CNT
#endif

#ifdef CHIP_SUBSYS_M33C1
// Make sure MCU has finished accessing CP TCM before CP enters sleep
#define WAKE_LOCK_ENABLE
#endif

#define MCU_CFG_PTR_LOC                     (SYS_M33C1_MAILBOX_BASE + 0)
#define CP_CFG_PTR_LOC                      (SYS_M33C1_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((2 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= SYS_M33C1_MAILBOX_SIZE, "SYS_M33C1_MAILBOX_SIZE too small");

#include CHIP_SPECIFIC_HDR(hal_mcu2cp_pri)

static const IRQn_Type rx_irq_id[MCU2CP_CHAN_QTY] = {
    M33C12M33C0_DATA_IRQn,
    M33C12M33C0_DATA1_IRQn,
};

static const IRQn_Type tx_irq_id[MCU2CP_CHAN_QTY] = {
    M33C02M33C1_DONE_IRQn,
    M33C02M33C1_DONE1_IRQn,
};

#endif

