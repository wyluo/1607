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

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "cmsis_os.h"
#include "hal_trace.h"
#include "wifi_tws.h"

osMessageQDef(wifi_tws_status_queue, 16, sizeof(WIFI_TWS_STATUS_T));
static osMessageQId wifi_tws_status_queue_id = NULL;

static osThreadId wifi_tws_thread_id = NULL;

int wifi_tws_status_set(WIFI_TWS_STATUS_T status)
{
    osStatus send_status = osMessagePut(wifi_tws_status_queue_id, status, 0);
    if (send_status != osOK) {
        TRACE(0, "[WIFI_TWS] Failed to set status: %d\n", status);
        return -1;
    }

    return 0;
}

void wifi_tws_monitor_thread(void const *arg)
{
    osEvent event;
    static WIFI_TWS_STATUS_T status = STATUS_IDLE;

    while (1) {
        event = osMessageGet(wifi_tws_status_queue_id, osWaitForever);

        if (event.status == osEventMessage) {
            TRACE(0, "[WIFI_TWS] Status change, current_status : %d -> new_status : %d \n",
                 status, (WIFI_TWS_STATUS_T)event.value.v);

            status = (WIFI_TWS_STATUS_T)event.value.v;
        }
    }

    osThreadExit();
}

osThreadDef(wifi_tws_monitor_thread, osPriorityNormal, 1, 2048, "wifi_tws_monitor_thread");

int wifi_tws_status_monitor_init(void)
{
    if (wifi_tws_status_queue_id == NULL) {
        wifi_tws_status_queue_id = osMessageCreate(osMessageQ(wifi_tws_status_queue), NULL);
        if (wifi_tws_status_queue_id == NULL) {
            TRACE(0, "[WIFI_TWS] Message queue create failed \n");
            return -1;
        }
    }

    if (wifi_tws_thread_id == NULL) {
        wifi_tws_thread_id = osThreadCreate(osThread(wifi_tws_monitor_thread), NULL);
        if (wifi_tws_thread_id == NULL) {
            osMessageQueueDelete(wifi_tws_status_queue_id);
            wifi_tws_status_queue_id = NULL;

            TRACE(0, "[WIFI_TWS] Create TWS monitor thread failed \n");
            return -1;
        } else {
            TRACE(0, "[WIFI_TWS] Create TWS monitor thread success \n");
        }
    } else {
        TRACE(0, "[WIFI_TWS] TWS monitor thread is already running!\n");
    }

    return 0;
}

int wifi_tws_status_monitor_deinit(void)
{
    if (wifi_tws_thread_id != NULL) {
        osThreadTerminate(wifi_tws_thread_id);
        wifi_tws_thread_id = NULL;

        if (wifi_tws_status_queue_id != NULL) {
            osEvent event;

            do {
                event = osMessageGet(wifi_tws_status_queue_id, 0);
            } while (event.status == osEventMessage);

            osMessageQueueDelete(wifi_tws_status_queue_id);
            wifi_tws_status_queue_id = NULL;
        }
    } else {
        TRACE(0, "[WIFI_TWS] TWS monitor thread is not running!\n");
        return -1;
    }

    return 0;
}