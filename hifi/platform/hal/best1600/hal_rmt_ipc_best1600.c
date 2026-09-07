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

extern const struct HAL_RMT_IPC_CFG_T mcu2dsp_cfg;
extern const struct HAL_RMT_IPC_CFG_T mcu2sens_cfg;
extern const struct HAL_RMT_IPC_CFG_T m55_bth_cfg;
extern const struct HAL_RMT_IPC_CFG_T hifi4_bth_cfg;
extern const struct HAL_RMT_IPC_CFG_T bth2sens_cfg;

const struct HAL_RMT_IPC_CFG_T *hal_rmt_ipc_get_cfg(enum HAL_RMT_IPC_CORE_T core)
{
#ifdef CHIP_SUBSYS_BTH
    if (core == HAL_RMT_IPC_CORE_SYS_M55C0) {
        return &m55_bth_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SYS_HIFIC0) {
        return &hifi4_bth_cfg;
#ifdef BTH_AS_MAIN_MCU
    } else if (core == HAL_RMT_IPC_CORE_SENS_C0) {
        return &mcu2sens_cfg;
#else
    } else if (core == HAL_RMT_IPC_CORE_SENS_C0) {
        return &bth2sens_cfg;
#endif
    }
#elif defined(CHIP_SUBSYS_SENS)
    if (0) {
#ifdef BTH_AS_MAIN_MCU
    } else if (core == HAL_RMT_IPC_CORE_BTH_C0) {
        return &mcu2sens_cfg;
#else
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C0) {
        return &mcu2sens_cfg;
    } else if (core == HAL_RMT_IPC_CORE_BTH_C0) {
        return &bth2sens_cfg;
#endif
    }
#elif defined(CHIP_SUBSYS_DSP)
    if (0) {
#ifdef BTH_AS_MAIN_MCU
    } else if (core == HAL_RMT_IPC_CORE_BTH_C0) {
        return &hifi4_bth_cfg;
#else
    } else if (core == HAL_RMT_IPC_CORE_SYS_M55C0) {
        return &mcu2dsp_cfg;
#endif
    }
#else
    if (core == HAL_RMT_IPC_CORE_BTH_C0) {
        return &m55_bth_cfg;
#ifndef BTH_AS_MAIN_MCU
    } else if (core == HAL_RMT_IPC_CORE_SYS_HIFIC0) {
        return &mcu2dsp_cfg;
    } else if (core == HAL_RMT_IPC_CORE_SENS_C0) {
        return &mcu2sens_cfg;
#endif
    }
#endif
    return NULL;
}
