/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include <stdio.h>
#include <string.h>

#include "cmsis_os.h"

#include "ecomm.h"
#include "eplatform_log.h"

// timer
typedef void (*send_internal_pack_timer_callback_t)(void *arg);
static void send_internal_pack_timer_handler(void const *param);
osTimerDef (send_internal_pack_timer, send_internal_pack_timer_handler);
static osTimerId send_internal_pack_timer = NULL;
void *send_internal_pack_timer_data = NULL;
send_internal_pack_timer_callback_t send_internal_pack_timer_callback = NULL;

// task
#define STACK_SIZE (4096)
static osThreadId eapp_thread_id;
static void ecomm_task_func(void const *argument);
static void ecomm_impl_process(ecomm_t *ecomm);
#if defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A) || defined(CHIP_BEST1501) || defined(CHIP_BEST1600) || defined(CHIP_WIN32)
osThreadDef(ecomm_task_func, osPriorityAboveNormal, 1, STACK_SIZE, "ecomm_impl_task");
#else
osThreadDef(ecomm_task_func, osPriorityAboveNormal, 1, STACK_SIZE);
#endif

// signal
osSemaphoreDef(ecomm_process_semaphore);
osSemaphoreId ecomm_process_semaphore_id;
static int ecomm_process_queue_count = 0;

// lock
osMutexId stack_lock_mutex_id = NULL;
osMutexDef (stack_lock_mutex);

static void ecomm_task_func(void const *argument)
{
    ecomm_t *inst = (ecomm_t *)argument;
    ecomm_impl_process(inst);
}

int ecomm_impl_lock_stack(void)
{
    osMutexWait(stack_lock_mutex_id, osWaitForever);
    return 0;
}

int ecomm_impl_unlock_stack(void)
{
    osMutexRelease(stack_lock_mutex_id);
    return 0;
}

int ecomm_impl_process_sleep(void)
{
    --ecomm_process_queue_count;
    osSemaphoreWait(ecomm_process_semaphore_id, osWaitForever);
    return 0;
}

int ecomm_impl_process_wakeup(void)
{
    if (ecomm_process_queue_count < 5) {
        ++ecomm_process_queue_count;
        osSemaphoreRelease(ecomm_process_semaphore_id);
    }
    return 0;
}

int ecomm_impl_init(ecomm_t *ecomm)
{
    ecomm_process_queue_count = 0;
    stack_lock_mutex_id = osMutexCreate(osMutex(stack_lock_mutex));
    ecomm_process_semaphore_id = osSemaphoreCreate(osSemaphore(ecomm_process_semaphore), 5);
    send_internal_pack_timer = osTimerCreate(osTimer(send_internal_pack_timer), osTimerOnce, NULL);

    eapp_thread_id = osThreadCreate(osThread(ecomm_task_func), ecomm);

    return 0;
}

static void ecomm_impl_process(ecomm_t *ecomm)
{
    while (1) {
        ecomm_impl_process_sleep();
        ecomm_process(ecomm);
    }
}

static void send_internal_pack_timer_handler(const void *arg)
{
    if (send_internal_pack_timer_callback != NULL) {
        send_internal_pack_timer_callback((void *)send_internal_pack_timer_data);
    }
}

int ecomm_impl_start_send_internal_pack_timer(void (*timeout_callback)(void *arg), unsigned int timeout_ms, void *arg)
{
    if (send_internal_pack_timer != NULL) {
        send_internal_pack_timer_data = arg;
        send_internal_pack_timer_callback = timeout_callback;
        osTimerStop(send_internal_pack_timer);
        osTimerStart(send_internal_pack_timer, timeout_ms);
    }

    return 0;
}

int ecomm_impl_stop_send_internal_pack_timer(void)
{
    if (send_internal_pack_timer != NULL)
        osTimerStop(send_internal_pack_timer);

    return 0;
}
