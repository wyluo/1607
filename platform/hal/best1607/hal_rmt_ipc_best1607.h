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
#ifndef __HAL_RMT_IPC_BEST1607_H__
#define __HAL_RMT_IPC_BEST1607_H__

#ifdef __cplusplus
extern "C" {
#endif

enum HAL_RMT_IPC_CORE_T {
    HAL_RMT_IPC_CORE_SYS_M55C0,
    HAL_RMT_IPC_CORE_SYS_M55C1,
    HAL_RMT_IPC_CORE_SYS_M55C2,
    HAL_RMT_IPC_CORE_WIFI_C0,

    HAL_RMT_IPC_CORE_QTY,
};

#define HAL_RMT_IPC_CORE_MCU                HAL_RMT_IPC_CORE_SYS_M55C0
#if defined(CP_AS_SUBSYS) || defined(CHIP_ROLE_CP) || defined(CP1_AS_SUBSYS)
#define HAL_RMT_IPC_CORE_CORE0              HAL_RMT_IPC_CORE_SYS_M55C0
#define HAL_RMT_IPC_CORE_CORE1              HAL_RMT_IPC_CORE_SYS_M55C1
#define HAL_RMT_IPC_CORE_CORE2              HAL_RMT_IPC_CORE_SYS_M55C2
#endif

#ifdef __cplusplus
}
#endif

#endif

