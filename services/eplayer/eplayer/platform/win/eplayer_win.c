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
#include <windows.h>
#include <assert.h>
#include "cmsis_os.h"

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
