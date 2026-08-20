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

#ifdef WIFI_BT_COEX_SUPPORT
/*****************************header include********************************/
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "heap_api.h"
#include "hal_trace.h"
#include "app_wifi_bt_coex_service_thread.h"
#include "malloc.h"
#include "coex_service_main.h"
/************************private macro defination***************************/
#define APP_WIFI_BT_TS_MAILQ_MAX 40
#define APP_WIFI_BT_TS_MAILQ_BUF_SIZE 2048

/************************private type defination****************************/

/************************extern function declearation***********************/

/**********************private function declearation************************/
static void app_wifi_bt_ts_thread(const void *arg);

/************************private variable defination************************/
static osThreadId app_wifi_bt_ts_thread_id;
osThreadDef(app_wifi_bt_ts_thread, osPriorityAboveNormal, 1, 3072, "app_wifi_bt_ts_thread");

osMailQDef(app_wifi_bt_ts, APP_WIFI_BT_TS_MAILQ_MAX, APP_WIFI_BT_TS_EVENT_T);
static osMailQId app_wifi_bt_ts_mailbox_id = NULL;
static uint8_t app_wifi_bt_ts_mailbox_cnt = 0;

uint8_t app_wifi_bt_ts_buf[APP_WIFI_BT_TS_MAILQ_BUF_SIZE];

app_wifi_bt_ts_cb_t app_wifi_bt_ts_cb_p[APP_WIFI_BT_TS_NUM];

/****************************function defination****************************/
static void app_wifi_bt_ts_heap_init(void)
{
}

void *app_wifi_bt_ts_heap_malloc(uint32_t size)
{
    void *ptr = malloc(size);
    ASSERT(ptr, "%s size:%d", __func__, size);
    return ptr;
}

void *app_wifi_bt_ts_heap_cmalloc(uint32_t size)
{
    void *ptr = malloc(size);
    ASSERT(ptr, "%s size:%d", __func__, size);
    memset(ptr, 0, size);
    return ptr;
}

void *app_wifi_bt_ts_heap_realloc(void *rmem, uint32_t newsize)
{
    void *ptr = realloc(rmem, newsize);
    ASSERT(ptr, "%s rmem:%p size:%d", __func__, rmem, newsize);
    return ptr;
}

void app_wifi_bt_ts_heap_free(void *rmem)
{
    ASSERT(rmem, "%s rmem:%p", __func__, rmem);
    free(rmem);
}

static int app_wifi_bt_ts_mailbox_init(void)
{
    if (app_wifi_bt_ts_mailbox_id == NULL)
    {
        app_wifi_bt_ts_mailbox_id = osMailCreate(osMailQ(app_wifi_bt_ts), NULL);
        if (app_wifi_bt_ts_mailbox_id == NULL)
        {
            TRACE(0, "Failed to Create app_wifi_bt_ts_mbox\n");
            return -1;
        }
        app_wifi_bt_ts_mailbox_cnt = 0;
    }
    return 0;
}

int app_wifi_bt_ts_get_maibox_cnt(void)
{
    return app_wifi_bt_ts_mailbox_cnt;
}

int app_wifi_bt_ts_mailbox_get(APP_WIFI_BT_TS_EVENT_T **msg_p)
{
    if (msg_p == NULL)
    {
        TRACE(1, "%s msg_p null error", __func__);
        return -1;
    }
    osEvent evt;
    evt = osMailGet(app_wifi_bt_ts_mailbox_id, osWaitForever);
    if (evt.status == osEventMail)
    {
        *msg_p = (APP_WIFI_BT_TS_EVENT_T *)evt.value.p;
        return 0;
    }
    return -1;
}

int app_wifi_bt_ts_mailbox_free(APP_WIFI_BT_TS_EVENT_T *msg_p)
{
    osStatus status;

    status = osMailFree(app_wifi_bt_ts_mailbox_id, msg_p);
    if (osOK == status)
    {
        app_wifi_bt_ts_mailbox_cnt--;
    }

    return (int)status;
}

int app_wifi_bt_ts_put_mailbox(APP_WIFI_BT_TS_EVENT_T *evt)
{
    //restore origin event packet content
    APP_WIFI_BT_TS_EVENT_T *pkt = NULL;
    osStatus status = (osStatus)osErrorValue;

    if (evt)
    {
        pkt = (APP_WIFI_BT_TS_EVENT_T *)osMailCAlloc(app_wifi_bt_ts_mailbox_id, 0);

        if (pkt == NULL)
        {
            TRACE(0, "%s osMailCAlloc fail", __func__);
            return (int)status;
        }

        memcpy((void *)pkt, evt, sizeof(APP_WIFI_BT_TS_EVENT_T));

        //put into evt thread queue
        status = osMailPut(app_wifi_bt_ts_mailbox_id, pkt);
        if (osOK == status)
        {
            app_wifi_bt_ts_mailbox_cnt++;
        }
        else
        {
            TRACE(2, "%s osMailPut fail,status=%x", __func__, status);
        }
    }

    return (int)status;
}

static void app_wifi_bt_ts_cb_init(void)
{
    for (uint8_t type = 0; type < APP_WIFI_BT_TS_NUM; type++)
    {
        app_wifi_bt_ts_cb_p[type] = NULL;
    }
}

void app_wifi_bt_ts_cb_register(APP_WIFI_BT_EVENT_T type, app_wifi_bt_ts_cb_t cb)
{
    TRACE(3, "%s type %d cb %p", __func__, type, cb);
    app_wifi_bt_ts_cb_p[type] = cb;
}

void app_wifi_bt_ts_cb_unregister(APP_WIFI_BT_EVENT_T type)
{
    TRACE(3, "%s type %d", __func__, type);
    app_wifi_bt_ts_cb_p[type] = NULL;
}

void app_wifi_bt_ts_cb(APP_WIFI_BT_TS_EVENT_T *evt)
{
    if (evt->type < APP_WIFI_BT_TS_NUM)
    {
        if (app_wifi_bt_ts_cb_p[evt->type])
        {
            app_wifi_bt_ts_cb_p[evt->type](evt->p_data, evt->data_len);
        }
    }
    else
    {
        TRACE(2, "%s the wrong type %d", __func__, evt->type);
    }
}

int app_wifi_bt_ts_request(APP_WIFI_BT_EVENT_T type, uint8_t *data, uint32_t len)
{
    int ret = -1;
    APP_WIFI_BT_TS_EVENT_T wifi_bt_ts_event;

    if (coex_service_is_init() == false)
    {
        return ret;
    }

    // As of Coexistence 2.0, the coex service command for
    // coexistence configuration is no longer supported.
#if (WIFI_BT_COEX_VER >= 2)
    if (type == APP_BT_STATUS_NOTIFY_CMD)
    {
        TRACE(0, "%s warning coex ver not support", __func__);
        return ret;
    }
#endif

    memset(&wifi_bt_ts_event, 0, sizeof(APP_WIFI_BT_TS_EVENT_T));
    wifi_bt_ts_event.type = type;
    if ((NULL != data) && (0 != len))
    {
        wifi_bt_ts_event.p_data = app_wifi_bt_ts_heap_cmalloc(len);
        wifi_bt_ts_event.data_len = len;
        memcpy(wifi_bt_ts_event.p_data, data, len);
    }

    ret = app_wifi_bt_ts_put_mailbox(&wifi_bt_ts_event);
    return ret;
}

static void app_wifi_bt_ts_thread(const void *arg)
{
    while (true)
    {
        APP_WIFI_BT_TS_EVENT_T *pkt = NULL;

        if (app_wifi_bt_ts_mailbox_get(&pkt) == -1)
        {
            continue;
        }
        app_wifi_bt_ts_cb(pkt);

        if (pkt->p_data)
        {
            app_wifi_bt_ts_heap_free(pkt->p_data);
        }
        app_wifi_bt_ts_mailbox_free(pkt);
    }
}

void app_wifi_bt_ts_thread_init(void)
{
    app_wifi_bt_ts_heap_init();
    app_wifi_bt_ts_mailbox_init();
    app_wifi_bt_ts_cb_init();

    if (app_wifi_bt_ts_thread_id == NULL) {
        app_wifi_bt_ts_thread_id = osThreadCreate(osThread(app_wifi_bt_ts_thread), NULL);
        ASSERT(app_wifi_bt_ts_thread_id, "app_wifi_bt_ts_thread create fail");
    }
}

#endif