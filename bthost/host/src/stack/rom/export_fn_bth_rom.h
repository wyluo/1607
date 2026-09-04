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
 * @brief xxx.
 *
 ****************************************************************************/
#ifndef __EXPORT_FN_BTH_ROM_H__
#define __EXPORT_FN_BTH_ROM_H__

/****************************** header include ********************************/
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "stddef.h"
#include "stdint.h"
#include "stdbool.h"
#include "cmsis_os.h"

/***************************** external declaration *****************************/

/***************************** macro defination *******************************/

/*****************************  type defination ********************************/

typedef void (*__BTHOST_LOG)(uint32_t attr, const char *fmt, va_list ap);
typedef void (*__BTHOST_DUMP)(uint32_t attr, uint8_t size, const void *data, size_t count);

typedef uint32_t (*__HAL_SYS_TIMER_GET)(void);
typedef uint32_t (*__HAL_SYS_TIMER_GET_MAX)(void);

typedef osStatus (*__OS_DELAY)(uint32_t millisec);

typedef osThreadId (*__OS_THREAD_ID)(void);

typedef osMutexId (*__OS_MUTEX_NEW)(const osMutexAttr_t *mutex_def);
typedef osStatus_t (*__OS_MUTEX_DELETE)(osMutexId_t mutex_id);
typedef osStatus_t (*__OS_MUTEX_ACQUIRE)(osMutexId_t mutex_id, uint32_t timeout);
typedef osStatus_t (*__OS_MUTEX_RELEASE)(osMutexId_t mutex_id);
typedef uint32_t (*__OS_MUTEX_OWNER)(osMutexId_t mutex_id);

typedef osSemaphoreId_t (*__OS_SEMAPHORE_NEW) (uint32_t max_count, uint32_t initial_count, const osSemaphoreAttr_t *attr);
typedef osStatus_t (*__OS__SEMAPHORE_ACCQUIRE) (osSemaphoreId_t semaphore_id, uint32_t timeout);
typedef osStatus (*__OS__SEMAPHORE_RELEASE) (osSemaphoreId semaphore_id);
typedef osStatus (*__OS__SEMAPHORE_DELETE) (osSemaphoreId semaphore_id);

typedef osTimerId (*__OS_TIMER_NEW)(osTimerFunc_t func, osTimerType_t type, void *argument, const osTimerAttr_t *attr);
typedef osStatus_t (*__OS_TIMER_START)(osTimerId_t timer_id, uint32_t ticks);
typedef uint32_t (*__OS_TIMER_IS_RUNNING)(osTimerId_t timer_id);
typedef osStatus_t (*__OS_TIMER_STOP)(osTimerId_t timer_id);
typedef osStatus_t (*__OS_TIMER_DEL)(osTimerId_t timer_id);

typedef osMessageQId (*__OS_MSG_CREATE)(const osMessageQDef_t *queue_def, osThreadId thread_id);
typedef uint32_t (*__OS_MSG_GET_SPACE)(osMessageQId queue_id);
typedef osEvent (*__OS_MSG_GET)(osMessageQId queue_id, uint32_t millisec);
typedef osStatus (*__OS_MSG_PUT)(osMessageQId queue_id, uint32_t info, uint32_t millisec);

typedef bool (*__OSIF_INIT)(void);
typedef void (*__OSIF_STOP_HARDWARE)(void);
typedef void (*__OSIF_RESUME_HARDWARE)(void);
typedef void (*__OSIF_LOCK_STACK)(void);
typedef void (*__OSIF_UNLOCK_STACK)(void);
typedef void (*__OSIF_NOTIFY_EVM)(void);
typedef uint8_t (*__OSIF_LOCK_IS_EXIST)(void);

struct EXPORT_SYS_FN_ROM_T {
    void *reserved;

    __BTHOST_DUMP bthost_dump;
    __BTHOST_LOG bthost_log;

    __HAL_SYS_TIMER_GET hal_sys_timer_get;
    __HAL_SYS_TIMER_GET_MAX hal_sys_timer_get_max;

    __OS_DELAY         osDelay;

    __OS_THREAD_ID     osThreadGetId;

    __OS_MUTEX_NEW     osMutexNew;
    __OS_MUTEX_DELETE  osMutexDelete;
    __OS_MUTEX_ACQUIRE osMutexAcquire;
    __OS_MUTEX_RELEASE osMutexRelease;

    __OS_SEMAPHORE_NEW osSemaphoreNew;
    __OS__SEMAPHORE_ACCQUIRE osSemaphoreAcquire;
    __OS__SEMAPHORE_RELEASE osSemaphoreRelease;
    __OS__SEMAPHORE_DELETE osSemaphoreDelete;

    __OS_TIMER_NEW  osTimerNew;
    __OS_TIMER_IS_RUNNING osTimerIsRunning;
    __OS_TIMER_START   osTimerStart;
    __OS_TIMER_STOP    osTimerStop;
    __OS_TIMER_DEL     osTimerDelete;

    __OS_MSG_CREATE    osMessageCreate;
    __OS_MSG_GET_SPACE osMessageGetSpace;
    __OS_MSG_GET       osMessageGet;
    __OS_MSG_PUT       osMessagePut;
};


/*****************************  variable defination *****************************/

/*****************************  function declaration ****************************/
void export_register_sys_fn(const struct EXPORT_SYS_FN_ROM_T* fn);

#endif
