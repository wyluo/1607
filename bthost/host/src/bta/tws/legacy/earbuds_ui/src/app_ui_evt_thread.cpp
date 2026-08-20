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
#include "cmsis_os.h"
#include "hal_timer.h"
#include "heap_api.h"
#include "bluetooth_bt_api.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_queues.h"
#include "app_ui_bt_device.h"
#include "app_ui_le_device.h"
#include "app_ui_entry.h"
#include "bthost_logger.h"
#include "app_ui_evt_thread.h"

#include "bt_service_buf.h"
#include "bt_service_thread.h"

typedef void (*adapter_func)(uint8_t *param, int param_len);
typedef void (*APP_UI_CALl_CB_T)(void *, void *, void *, void *);

APP_UI_BT_EVENT_HANDLER bt_event_handler_cb = NULL;

#if BLE_AUDIO_ENABLED
APP_UI_LE_EVENT_HANDLER le_event_handler_cb = NULL;
#endif

void app_ui_register_bt_event_handler(APP_UI_BT_EVENT_HANDLER handler)
{
    bt_event_handler_cb = handler;
}

void app_ui_register_le_event_handler(APP_UI_LE_EVENT_HANDLER handler)
{
#if BLE_AUDIO_ENABLED
    le_event_handler_cb = handler;
#endif
}

void app_ui_handle_func_event(uint8_t *pkt, int pkt_len)
{
    app_ui_func_pkt *f_pkt = (app_ui_func_pkt *)pkt;

    if (!f_pkt->func)
    {
        LOG_D("app_ui:warning, func pointer is null");
        return;
    }

    LOG_D("UX-THREAD:ui_thread execute fun(0x%x) type(%x)", f_pkt->func, f_pkt->type);
    LOG_D("UX-THREAD:para0(0x%x), para1(0x%x), para2(0x%x), para3(0x%x),",
          f_pkt->para0, f_pkt->para1, f_pkt->para2, f_pkt->para3);

    ((APP_UI_CALl_CB_T)f_pkt->func)(
        (void *)(f_pkt->para0),
        (void *)(f_pkt->para1),
        (void *)(f_pkt->para2),
        (void *)(f_pkt->para3));

    if (f_pkt->type == APP_FUNC_TYPE_COMPLEX)
    {
        bt_svc_base_buf_free((void *)f_pkt->para0);
    }
}


int app_ui_notify_bt_core_event(void *event)
{
    bool ret;

    ret = bt_svc_base_thread_run_func((adapter_func)bt_event_handler_cb,
        (uint8_t*)event, sizeof(ibrt_conn_event_packet));

    return ret? osOK:osErrorValue;
}

int app_ui_notify_ui_event(void *event)
{
    bool ret;

    ret = bt_svc_base_thread_run_func((adapter_func)bt_event_handler_cb, (uint8_t*)event, sizeof(app_ui_evt_pkt));

    return ret? osOK:osErrorValue;
}

int app_ui_notify_le_core_event(void *event)
{
    bool ret = false;

#if BLE_AUDIO_ENABLED
    ret = bt_svc_base_thread_run_func((adapter_func)le_event_handler_cb,
        (uint8_t*)event, sizeof(AOB_EVENT_PACKET));
#endif

    return ret? osOK:osErrorValue;
}

NOINLINE int app_ui_move_func_to_ui_thread(uint32_t func, uint32_t type,
                                  uint32_t para0, uint32_t para1, uint32_t para2, uint32_t para3)
{
    bool ret = false;
    app_ui_func_pkt func_pkt = {0};

    func_pkt.func = func;
    func_pkt.type = type;
    func_pkt.para0 = para0;
    func_pkt.para1 = para1;
    func_pkt.para2 = para2;
    func_pkt.para3 = para3;

    if (type == APP_FUNC_TYPE_COMPLEX)
    {
        func_pkt.para0 = (uint32_t)bt_svc_base_buf_malloc(sizeof(app_ui_evt_pkt));
        memcpy((uint8_t *)func_pkt.para0, (uint8_t *)para0, sizeof(app_ui_evt_pkt));
    }


    ret = bt_svc_base_thread_run_func(app_ui_handle_func_event, (uint8_t *)&func_pkt, sizeof(func_pkt));
    if ((!ret) && (type == APP_FUNC_TYPE_COMPLEX) && func_pkt.para0)
    {
        bt_svc_base_buf_free((void*)func_pkt.para0);
    }

    return ret? osOK:osErrorValue;
}

