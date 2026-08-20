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
 ****************************************************************************/
/* Scheduler includes. */
#include "FreeRTOS.h"
#include "task.h"
#include <stdlib.h>

static void freertos_thread_show(TaskStatus_t * taskStatu)
{
    uint32_t stack_end;
    uint32_t search_cnt, print_cnt;

    const char *thread_st_str = NULL;

    if (taskStatu) {
        switch (taskStatu->eCurrentState) {
            case eReady:
                thread_st_str = "READY";
                break;
            case eRunning:
                thread_st_str = "RUNNING";
                break;
            case eDeleted:
                thread_st_str = "TERMINAT";
                break;
            case eBlocked:
                thread_st_str = "WAIT_DLY";
                break;
            case eSuspended:
                thread_st_str = "SUSPENDED";
                break;
            default:
                thread_st_str = "BAD";
                break;
        }
    }
    StaticTask_t * xHandle = (StaticTask_t *)taskStatu->xHandle;

    // entry info dump
    REL_TRACE_NOCRLF_NOTS(0,"--- Thread  %lu ", taskStatu->xTaskNumber);
    REL_TRACE_NOTS(1,"name=%s thread=%p", taskStatu->pcTaskName ? taskStatu->pcTaskName : "NULL", xHandle);
    REL_TRACE_NOTS(4,"    curr prio=%lu base prio=%lu state=%-9s ",
        taskStatu->uxCurrentPriority, taskStatu->uxBasePriority, thread_st_str);


    // thread dump
    REL_TRACE_NOTS(3,"    stack_mem=0x%08X stack_size=%ubytes sp:0x%08x min_stack_free=%ubytes",
                    (uint32_t)xHandle->pxDummy6, (uint8_t *)xHandle->pxDummy8 - (uint8_t *)xHandle->pxDummy6,
                    (uint32_t)xHandle->pxDummy1, taskStatu->usStackHighWaterMark * sizeof( StackType_t ));

    // CPU TIME STATISTICS
    REL_TRACE_NOTS(2,"    ulRunTimeCounter=%u", taskStatu->ulRunTimeCounter);

    // thread call stack backtrace
    stack_end = (uint32_t)xHandle->pxDummy8;
    if (stack_end > (uint32_t)xHandle->pxDummy1) {
        search_cnt = (stack_end - (uint32_t)xHandle->pxDummy1) / 4;
        if (search_cnt > 512) {
            search_cnt = 512;
        }
        print_cnt = 10;
        hal_trace_print_backtrace((uint32_t)xHandle->pxDummy1, search_cnt, print_cnt);
        hal_trace_output_linefeed();
    }
    hal_trace_output_linefeed();
    hal_trace_flush_buffer();

}

void freertos_show_all_threads(void)
{
    vTaskSuspendAll();

    uint32_t taskNum;
    uint32_t totalTime;
    char* dump_array = NULL;
    uint32_t taskStatusSize;
    TaskStatus_t * taskStatu;

    hal_trace_output_linefeed();
    REL_TRACE_NOTS(0, "Threads Info");
    hal_trace_output_linefeed();

    taskNum = uxTaskGetNumberOfTasks();

    taskStatusSize = (taskNum) * sizeof(TaskStatus_t);
    do {
        dump_array = (char *)pvPortMalloc(taskStatusSize);
        if (dump_array) {
            break;
        }

        dump_array = (char *)malloc(taskStatusSize);
        if (dump_array) {
            break;
        }

        // TODO malloc fail?
        while (1);
    } while (1);

    taskNum = uxTaskGetSystemState((TaskStatus_t *)dump_array, taskNum, &totalTime);
    taskStatu = (TaskStatus_t * )dump_array;

    REL_TRACE_NOTS(0,"Thread List:");
    hal_trace_output_linefeed();

    REL_TRACE_NOTS(0,"Current List");
    for (int taskCnt = 0; taskCnt < taskNum; taskCnt++) {
        if (taskStatu[taskCnt].eCurrentState == eRunning) {
            freertos_thread_show(&taskStatu[taskCnt]);
        }
    }

    REL_TRACE_NOTS(0,"Ready List");
    for (int taskCnt = 0; taskCnt < taskNum; taskCnt++) {
        if (taskStatu[taskCnt].eCurrentState == eReady) {
            freertos_thread_show(&taskStatu[taskCnt]);
        }
    }

    REL_TRACE_NOTS(0,"Delay List");
    for (int taskCnt = 0; taskCnt < taskNum; taskCnt++) {
        if (taskStatu[taskCnt].eCurrentState == eBlocked) {
            freertos_thread_show(&taskStatu[taskCnt]);
        }
    }

    REL_TRACE_NOTS(0,"Wait List");
    for (int taskCnt = 0; taskCnt < taskNum; taskCnt++) {
        if (taskStatu[taskCnt].eCurrentState == eSuspended) {
            freertos_thread_show(&taskStatu[taskCnt]);
        }
    }

    REL_TRACE_NOTS(0,"Terminate List");
    for (int taskCnt = 0; taskCnt < taskNum; taskCnt++) {
        if (taskStatu[taskCnt].eCurrentState == eDeleted) {
            freertos_thread_show(&taskStatu[taskCnt]);
        }
    }
    xTaskResumeAll();
}
