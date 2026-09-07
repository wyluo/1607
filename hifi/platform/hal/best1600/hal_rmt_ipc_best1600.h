/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifndef __HAL_RMT_IPC_BEST1600_H__
#define __HAL_RMT_IPC_BEST1600_H__

#ifdef __cplusplus
extern "C" {
#endif

enum HAL_RMT_IPC_CORE_T {
    HAL_RMT_IPC_CORE_SYS_M55C0,
    HAL_RMT_IPC_CORE_SYS_HIFIC0,
    HAL_RMT_IPC_CORE_BTH_C0,
    HAL_RMT_IPC_CORE_SENS_C0,

    HAL_RMT_IPC_CORE_QTY,
};

#ifdef BTH_AS_MAIN_MCU
#define HAL_RMT_IPC_CORE_MCU                HAL_RMT_IPC_CORE_BTH_C0
#else
#define HAL_RMT_IPC_CORE_MCU                HAL_RMT_IPC_CORE_SYS_M55C0
#endif

#ifdef __cplusplus
}
#endif

#endif

