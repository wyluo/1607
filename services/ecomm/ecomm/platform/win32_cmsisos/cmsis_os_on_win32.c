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
#if defined(CHIP_WIN32)

#include <windows.h>
#include <assert.h>
#include "cmsis_os.h"

#pragma comment(lib,"Winmm.lib")

// thread
static DWORD WINAPI ThreadFunc(LPVOID p)
{
    MSG msg;
    osThreadDef_t *def = (osThreadDef_t *)p;

    // this action make sure thread gets a message queue
    PeekMessage(&msg, NULL, WM_USER, WM_USER, PM_NOREMOVE);

    if(!SetEvent(def->win_thread_event)) {
        return -1;
    }

    if (def != NULL && def->pthread != NULL) {
        def->pthread(def->win_thread_arg);
    }

    return 0;
}

osThreadId osThreadCreate (osThreadDef_t *thread_def, void *argument)
{
    thread_def->win_thread_arg = argument;
    thread_def->win_thread_event = CreateEvent(0,FALSE,FALSE,0);
    thread_def->win_thread_handle = CreateThread(NULL, 0, ThreadFunc, (PVOID)thread_def, 0, &thread_def->win_thread_id);

    WaitForSingleObject(thread_def->win_thread_event,INFINITE);
    CloseHandle(thread_def->win_thread_event);

    return (osThreadId)thread_def;
}

osStatus osThreadTerminate (osThreadId thread_id)
{
    osThreadDef_t *thread_def = (osThreadDef_t *)thread_id;
    if (thread_def != NULL) {
        return TerminateThread(thread_def->win_thread_handle, 0);
    }

    return osOK;
}

// mail
#define EP_MSG (WM_USER+100)
typedef struct ep_win_mail_queue {
    osMailQDef_t *def;
    osThreadId thread_id;
} ep_win_mail_queue_t;

osMailQId osMailCreate (const osMailQDef_t *queue_def, osThreadId thread_id)
{
    ep_win_mail_queue_t *queue = (void *)malloc(sizeof(ep_win_mail_queue_t));
    assert(queue!=NULL);

    queue->def = (osMailQDef_t *)queue_def;
    queue->thread_id = thread_id;

    return (osMailQId)queue;
}

void *osMailAlloc (osMailQId queue_id, uint32_t millisec)
{
    void *data = NULL;
    ep_win_mail_queue_t *queue = (ep_win_mail_queue_t *)queue_id;
    data = malloc(queue->def->item_sz);
    assert(data!=NULL);

    return data;
}

void *osMailCAlloc (osMailQId queue_id, uint32_t millisec)
{
    return osMailAlloc(queue_id, millisec);
}

osStatus osMailPut (osMailQId queue_id, void *mail)
{
    BOOL ret = FALSE;
    ep_win_mail_queue_t *queue = (ep_win_mail_queue_t *)queue_id;
    osThreadDef_t *def = (osThreadDef_t *)queue->thread_id;
    ret = PostThreadMessage((DWORD)def->win_thread_id, EP_MSG, (WPARAM)mail, 0);

    return ret;
}

os_InRegs osEvent osMailGet (osMailQId queue_id, uint32_t millisec)
{
    MSG msg;
    osEvent evt;
    GetMessage(&msg, 0, 0, 0);
    evt.status = osEventMail;
    evt.value.p = (void *)msg.wParam;

    return evt;
}

osStatus osMailFree (osMailQId queue_id, void *mail)
{
    if (mail != NULL)
        free(mail);

    return osOK;
}

osMutexId osMutexCreate (const osMutexDef_t *mutex_def)
{
    HANDLE hMutex = CreateMutex(NULL, FALSE, NULL);

    return (osMutexId)hMutex;
}

osStatus osMutexWait (osMutexId mutex_id, uint32_t millisec)
{
    HANDLE handle = (HANDLE)mutex_id;
    WaitForSingleObject(handle, INFINITE);
    return 0;
}

osStatus osMutexRelease (osMutexId mutex_id)
{
    HANDLE handle = (HANDLE)mutex_id;
    ReleaseMutex(handle);
    return 0;
}

osSemaphoreId osSemaphoreCreate (const osSemaphoreDef_t *semaphore_def, int32_t count)
{
    DWORD error = 0;
    HANDLE handle = CreateSemaphore(NULL, 0, count, NULL);

    if (handle == 0) {
        error = GetLastError();
    }

    return (osSemaphoreId)handle;
}

int32_t osSemaphoreWait (osSemaphoreId semaphore_id, uint32_t millisec)
{
    HANDLE handle = (HANDLE)semaphore_id;
    WaitForSingleObject(handle, INFINITE);
    return 0;
}

osStatus osSemaphoreRelease (osSemaphoreId semaphore_id)
{
    HANDLE handle = (HANDLE)semaphore_id;
    ReleaseSemaphore(handle, 1, NULL);
    return 0;
}

osStatus osSemaphoreDelete (osSemaphoreId semaphore_id)
{
    return 0;
}

//// timer
#define CMSIS_TIMER_NUM (50)
typedef struct cmsis_timer_wrap {
    int inuse;
    MMRESULT win_timer_id;
    int timer_id;
    osTimerDef_t *def;
    UINT type;
    void *arg;
} cmsis_timer_wrap_t;

cmsis_timer_wrap_t cmsis_timers[CMSIS_TIMER_NUM];

static void CALLBACK TimerProc(UINT uID, UINT uMsg, DWORD dwUser, DWORD dw1, DWORD dw2)
{
    cmsis_timer_wrap_t *wrap = (cmsis_timer_wrap_t *)dwUser;
    osTimerDef_t *def = wrap->def;

    def->ptimer(wrap->arg);
}

osTimerId osTimerCreate (const osTimerDef_t *timer_def, os_timer_type type, void *argument)
{
    int i = 0;
    cmsis_timer_wrap_t *wrap = NULL;
    UINT win_timer_type = TIME_PERIODIC;
    if (osTimerOnce == type)
        win_timer_type = TIME_ONESHOT;

    for (i = 0; i < CMSIS_TIMER_NUM; ++i) {
        if (cmsis_timers[i].inuse == 0) {
            wrap = &cmsis_timers[i];
            wrap->timer_id = 1000+i;
        }
    }

    if (wrap != NULL) {
        wrap->def = timer_def;
        wrap->arg = argument;
        wrap->type = win_timer_type;
    }

	return (osTimerId)wrap;
}

osStatus osTimerStart (osTimerId timer_id, uint32_t millisec)
{
    cmsis_timer_wrap_t *wrap = (cmsis_timer_wrap_t *)timer_id;
    wrap->win_timer_id = timeSetEvent(wrap->timer_id, 0, TimerProc, wrap, (UINT)wrap->type);
}

osStatus osTimerStop (osTimerId timer_id)
{
    cmsis_timer_wrap_t *wrap = (cmsis_timer_wrap_t *)timer_id;
    timeKillEvent(wrap->win_timer_id);
}

osStatus osTimerDelete (osTimerId timer_id)
{
	return 0;
}

#endif /* CHIP_WIN32 */
