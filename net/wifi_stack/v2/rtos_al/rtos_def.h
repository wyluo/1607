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

#ifndef RTOS_DEF_H_
#define RTOS_DEF_H_

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "plat_types.h"
#include "cmsis_os.h"
#include "cmsis.h"

/*
 * DEFINITIONS
 ****************************************************************************************
 */
/// RTOS task handle
typedef osThreadId_t        rtos_task_handle;

/// RTOS priority
typedef osPriority_t        rtos_prio;

/// RTOS task function
typedef osThreadFunc_t        rtos_task_fct;

/// RTOS queue
typedef osMessageQueueId_t      rtos_queue;

/// RTOS semaphore
typedef osSemaphoreId_t     rtos_semaphore;

/// RTOS mutex
typedef osMutexId_t         rtos_mutex;

/*
 * MACROS
 ****************************************************************************************
 */
/// Macro building the prototype of a RTOS task function
#define RTOS_TASK_FCT(name)       void name(void const *arg)

/// Macro building a task priority as an offset of the IDLE task priority
#define RTOS_TASK_PRIORITY(prio)  (osPriorityIdle + (prio))

/// Macro defining a null RTOS task handle
#define RTOS_TASK_NULL             NULL

#endif // RTOS_DEF_H_
