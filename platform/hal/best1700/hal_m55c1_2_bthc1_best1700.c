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

#if defined(BTH_CMU_BASE) && ((defined(CHIP_SUBSYS_BTH) && defined(CHIP_ROLE_CP)) || \
        (!defined(CHIP_SUBSYS_BTH) && !defined(CHIP_SUBSYS_DSP) && defined(CHIP_SUBSYS_M55C1)))

#include "cmsis_nvic.h"
#include "hal_rmt_ipc_pri.h"

#define SYS2BTH_BIT_OFFSET                  10

#define SYS2BTH_IPC_NAME                    m55c1_2_bthc1
#define SYS2BTH_IPC_NAME_STR                "M55C1-BTHC1"

#ifndef CHIP_SUBSYS_BTH
// M55
#if (M55C1_AON_RAM_SIZE > 0)
#define SYS2BTH_SEND_DATA_RELAY
#define SYS2BTH_CHAN_RECORD_LOC             AON_MBX_BSS_LOC
#endif
#endif

#ifndef SYS2BTH_CHAN_MSG_CNT
#define SYS2BTH_CHAN_MSG_CNT                8
#endif

#if (M55C1_AON_RAM_SIZE > 0)
#define SYS_CFG_PTR_LOC                     (SYS_M55C1_AON_MAILBOX_BASE + 2 * sizeof(struct HAL_RMT_IPC_CFG_T *))
#define BTH_CFG_PTR_LOC                     (SYS_M55C1_AON_MAILBOX_BASE + 3 * sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((4 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= SYS_M55C1_AON_MAILBOX_SIZE, "SYS_M55C1_AON_MAILBOX_SIZE too small");
#else
#define SYS_CFG_PTR_LOC                     (SYS_M55C1_MAILBOX_BASE + 8 * sizeof(struct HAL_RMT_IPC_CFG_T *))
#define BTH_CFG_PTR_LOC                     (SYS_M55C1_MAILBOX_BASE + 9 * sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((10 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= SYS_M55C1_MAILBOX_SIZE, "SYS_M55C1_MAILBOX_SIZE too small");
#endif

#include CHIP_SPECIFIC_HDR(hal_sys2bth_pri)

static const IRQn_Type rx_irq_id[SYS2BTH_CHAN_QTY] = {
#ifdef CHIP_SUBSYS_BTH
    SENS2SYS_DATA2_IRQn,
    SENS2SYS_DATA3_IRQn,
#else
    // SENS2SYS_DATA2_IRQn in fact
    SENS2SYS_DATA_IRQn,
    // SENS2SYS_DATA3_IRQn in fact
    SENS2SYS_DATA1_IRQn,
#endif
};

static const IRQn_Type tx_irq_id[SYS2BTH_CHAN_QTY] = {
#ifdef CHIP_SUBSYS_BTH
    SYS2SENS_DONE2_IRQn,
    SYS2SENS_DONE3_IRQn,
#else
    // SYS2SENS_DONE2_IRQn in fact
    SYS2SENS_DONE_IRQn,
    // SYS2SENS_DONE3_IRQn in fact
    SYS2SENS_DONE1_IRQn,
#endif
};

#endif
