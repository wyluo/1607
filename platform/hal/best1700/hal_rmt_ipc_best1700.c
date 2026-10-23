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
#include "hal_rmt_ipc_pri.h"
#include "hal_trace.h"

extern const struct HAL_RMT_IPC_CFG_T m55c0_2_m55c1_cfg;
extern const struct HAL_RMT_IPC_CFG_T m55c0_2_dspc0_cfg;
extern const struct HAL_RMT_IPC_CFG_T m55c1_2_dspc0_cfg;

extern const struct HAL_RMT_IPC_CFG_T m55c0_2_bthc0_cfg;
extern const struct HAL_RMT_IPC_CFG_T m55c0_2_bthc1_cfg;
extern const struct HAL_RMT_IPC_CFG_T m55c1_2_bthc0_cfg;
extern const struct HAL_RMT_IPC_CFG_T m55c1_2_bthc1_cfg;
extern const struct HAL_RMT_IPC_CFG_T dspc0_2_bthc0_cfg;
extern const struct HAL_RMT_IPC_CFG_T dspc0_2_bthc1_cfg;

extern const struct HAL_RMT_IPC_CFG_T mcu2cp_cfg;

extern const struct HAL_RMT_IPC_CFG_T mcu2btc2_cfg;

const struct HAL_RMT_IPC_CFG_T *hal_rmt_ipc_get_cfg(enum HAL_RMT_IPC_CORE_T core)
{
#ifdef CHIP_SUBSYS_BTH
    if (0) {
#ifdef CHIP_ROLE_CP
    } else if (core == HAL_RMT_IPC_CORE_BTH_C0) {
        return &mcu2cp_cfg;
#elif defined(CP_AS_SUBSYS)
    } else if (core == HAL_RMT_IPC_CORE_BTH_C1) {
        return &mcu2cp_cfg;
#endif
#ifdef CHIP_ROLE_CP
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C0) {
        return &m55c0_2_bthc1_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C1) {
        return &m55c1_2_bthc1_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_HIFIC0) {
        return &dspc0_2_bthc1_cfg;
#else
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C0) {
        return &m55c0_2_bthc0_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C1) {
        return &m55c1_2_bthc0_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_HIFIC0) {
        return &dspc0_2_bthc0_cfg;
#endif
#if 0
    } else if (core == HAL_RMT_IPC_CORE_BTC_C0) {
        return &mcu2btc2_cfg;
#endif
    }
#elif defined(CHIP_SUBSYS_DSP)
    if (0) {
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C0) {
        return &m55c0_2_dspc0_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C1) {
        return &m55c1_2_dspc0_cfg;
    } else if (core == HAL_RMT_IPC_CORE_BTH_C0) {
        return &dspc0_2_bthc0_cfg;
    } else if (core == HAL_RMT_IPC_CORE_BTH_C1) {
        return &dspc0_2_bthc1_cfg;
    }
#else
    if (0) {
#ifdef CHIP_SUBSYS_M55C1
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C0) {
        return &m55c0_2_m55c1_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_HIFIC0) {
        return &m55c1_2_dspc0_cfg;
    } else if (core == HAL_RMT_IPC_CORE_BTH_C0) {
        return &m55c1_2_bthc0_cfg;
    } else if (core == HAL_RMT_IPC_CORE_BTH_C1) {
        return &m55c1_2_bthc1_cfg;
#else
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C1) {
        return &m55c0_2_m55c1_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_HIFIC0) {
        return &m55c0_2_dspc0_cfg;
    } else if (core == HAL_RMT_IPC_CORE_BTH_C0) {
        return &m55c0_2_bthc0_cfg;
    } else if (core == HAL_RMT_IPC_CORE_BTH_C1) {
        return &m55c0_2_bthc1_cfg;
#endif
#if 0
    } else if (core == HAL_RMT_IPC_CORE_BTC_C0) {
        return &mcu2btc2_cfg;
#endif
    }
#endif
    return NULL;
}
