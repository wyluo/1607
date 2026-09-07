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
#ifndef __HAL_IPC_MCU2SYS_BEST1501__
#define __HAL_IPC_MCU2SYS_BEST1501__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdbool.h"
#include "plat_addr_map.h"
#include "hal_ipc.h"

int hal_ipc_mcu2sys_peer_irq_set(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type);
int hal_ipc_mcu2sys_local_irq_clear(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type);
int hal_ipc_mcu2sys_local_irq_mask_set(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type);
int hal_ipc_mcu2sys_local_irq_mask_clear(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type);
int hal_ipc_mcu2sys_irq_active(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type);
int hal_ipc_mcu2sys_rx_irq_pending(enum HAL_IPC_SUB_ID_T id);
int hal_ipc_mcu2sys_start_recv(enum HAL_IPC_SUB_ID_T id);
int hal_ipc_mcu2sys_stop_recv(enum HAL_IPC_SUB_ID_T id);
int hal_ipc_mcu2sys_open(void*ctx, enum HAL_IPC_SUB_ID_T id, struct HAL_IPC_IRQ_CB_T irq_cb);
int hal_ipc_mcu2sys_close(enum HAL_IPC_SUB_ID_T id);

#ifdef __cplusplus
}
#endif

#endif

