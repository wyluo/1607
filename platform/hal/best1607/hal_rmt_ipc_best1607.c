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
#include "hal_rmt_ipc_pri.h"
#include "hal_trace.h"

extern const struct HAL_RMT_IPC_CFG_T m55c0_2_m55c1_cfg;
extern const struct HAL_RMT_IPC_CFG_T m55c0_2_m55c2_cfg;
extern const struct HAL_RMT_IPC_CFG_T m55c1_2_m55c2_cfg;

extern const struct HAL_RMT_IPC_CFG_T mcu2btc2_cfg;

extern const struct HAL_RMT_IPC_CFG_T mcu2wifi_cfg;

const struct HAL_RMT_IPC_CFG_T *hal_rmt_ipc_get_cfg(enum HAL_RMT_IPC_CORE_T core)
{
    if (0) {
#ifdef CHIP_SUBSYS_M55C1
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C0) {
        return &m55c0_2_m55c1_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C2) {
        return &m55c1_2_m55c2_cfg;
#elif defined(CHIP_SUBSYS_M55C2)
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C0) {
        return &m55c0_2_m55c2_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C1) {
        return &m55c1_2_m55c2_cfg;
#else
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C1) {
        return &m55c0_2_m55c1_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C2) {
        return &m55c0_2_m55c2_cfg;
#endif
    } else if (core == HAL_RMT_IPC_CORE_WIFI_C0) {
        return &mcu2wifi_cfg;
#if 0
    } else if (core == HAL_RMT_IPC_CORE_BTC_C0) {
        return &mcu2btc2_cfg;
#endif
    }
    return NULL;
}
