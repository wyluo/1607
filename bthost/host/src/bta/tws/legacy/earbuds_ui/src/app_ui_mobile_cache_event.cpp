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
#include "bluetooth_bt_api.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_queues.h"
#include "app_ui_bt_device.h"
#include "app_ui_le_device.h"
#include "app_ui_mobile_cache_event.h"
#include "app_ui_entry.h"
#include "bthost_logger.h"
#include "bts_core_if.h"
#include "app_audio_active_device_manager.h"
/*
 * As the prior design,it is a producter-consumer mode. it's a good
 * solution to decouple tws and mobile.but mul-thread module is not
 * perfect solution. hence here use "coroutines" to solve this problem.
 * but it is not really "coroutines",it's just a ideology.
*/

typedef struct
{
    void *device_sm;
    app_ui_evt_t event;
    uint32_t param0;
    uint32_t param1;
}ready_link_param_t;

static ready_link_param_t ready_bt_link[BT_DEVICE_NUM];

#if BLE_AUDIO_ENABLED
static ready_link_param_t ready_le_link[BT_DEVICE_NUM];
#endif

static inline void ibrt_mgr_mobile_reset_ready_link(ready_link_param_t *p_ready_mobile_link)
{
    p_ready_mobile_link->device_sm = NULL;
    p_ready_mobile_link->event = APP_UI_EV_NONE;
    p_ready_mobile_link->param0 = 0;
    p_ready_mobile_link->param1 = 0;
}

void app_ui_mobile_push_evt_to_cache(
    app_ui_btmob_sm_t *mobile_link_sm,
    app_ui_evt_t event,
    uint32_t param0,
    uint32_t param1)
{
    uint8_t link_id = mobile_link_sm->link_id;

    LOG_I("EVT-CACHE:event 0x%x link %d ready event 0x%x", event, link_id, ready_bt_link[link_id].event);

    ready_bt_link[link_id].device_sm = (void *)mobile_link_sm;
    ready_bt_link[link_id].event = event;
    ready_bt_link[link_id].param0 = param0;
    ready_bt_link[link_id].param1 = param1;
}

static uint8_t app_ui_mobile_pop_event_from_cache_queue(ready_link_param_t ready_link[])
{
    uint8_t ready_link_count = 0;
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (uint8_t idx = 0; idx < support_max_remote_link; idx++) {
        if ((ready_bt_link[idx].device_sm != NULL) && (ready_bt_link[idx].event != APP_UI_EV_NONE)) {
            memcpy((uint8_t *)&ready_link[ready_link_count], (uint8_t *)&ready_bt_link[idx], sizeof(ready_link_param_t));
            ibrt_mgr_mobile_reset_ready_link(&ready_bt_link[idx]);
            ready_link_count++;
        }
    }

    return ready_link_count;
}

static void app_ui_handle_bt_device_cache_event(void)
{
    ready_link_param_t ready_link_queue[BT_DEVICE_NUM];
    uint8_t ready_link_count = app_ui_mobile_pop_event_from_cache_queue(ready_link_queue);

    while (ready_link_count > 0)
    {
        ready_link_param_t straming_links[BT_DEVICE_NUM] = {0};
        ready_link_param_t normal_links[BT_DEVICE_NUM] = {0};
        uint8_t straming_links_cnt = 0, normal_links_cnt = 0;

        for (uint8_t i = 0; i < ready_link_count; i++)
        {
            ready_link_param_t *ready = &ready_link_queue[i];
            app_ui_btmob_sm_t *device = (app_ui_btmob_sm_t *)ready->device_sm;

            if (device == NULL)
            {
                continue;
            }

            auto* curr_device = app_bt_get_device(app_audio_adm_get_bt_active_device());

            if (curr_device != NULL && (memcmp(&device->current_addr, &curr_device->remote, BD_ADDR_LEN) == 0))
            {
                straming_links[straming_links_cnt++] = *ready;
            }
            else
            {
                normal_links[normal_links_cnt++] = *ready;
            }
        }

        for (uint8_t i = 0; i < straming_links_cnt; i++)
        {
            ready_link_param_t *ready = &straming_links[i];
            app_ui_btmob_sm_t *device = (app_ui_btmob_sm_t *)ready->device_sm;
            LOG_I("[streaming_link_First]:bt link %d,run event = %s",
                  device->link_id, app_ui_event_to_string(ready->event));
            app_ui_start_run_evt_on_mobile_link(device, ready->event, ready->param0, ready->param1);
            ibrt_mgr_mobile_reset_ready_link(ready);
        }

        for (uint8_t i = 0; i < normal_links_cnt; i++)
        {
            ready_link_param_t *ready = &normal_links[i];
            app_ui_btmob_sm_t *device = (app_ui_btmob_sm_t *)ready->device_sm;
            LOG_I("[Normal_Last]:bt link %d,run event = %s",
                  device->link_id, app_ui_event_to_string(ready->event));
            app_ui_start_run_evt_on_mobile_link(device, ready->event, ready->param0, ready->param1);
            ibrt_mgr_mobile_reset_ready_link(ready);
        }

        ready_link_count = app_ui_mobile_pop_event_from_cache_queue(ready_link_queue);
    }
}

#if BLE_AUDIO_ENABLED
void app_ui_le_push_link_to_cache(le_device_sm *device, app_ui_evt_t event, uint32_t param0, uint32_t param1)
{
    uint8_t id = device->id;

    LOG_I("EVT-CACHE:event 0x%x link %d ready event 0x%x", event, id, ready_le_link[id].event);

    ready_le_link[id].device_sm = (void *)device;
    ready_le_link[id].event = event;
    ready_le_link[id].param0 = param0;
    ready_le_link[id].param1 = param1;
}

static uint8_t app_ui_le_pop_event_from_cache_queue(ready_link_param_t ready_link[])
{
    uint8_t ready_link_count = 0;
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (uint8_t idx = 0; idx < support_max_remote_link; idx++) {
        if ((ready_le_link[idx].device_sm != NULL) && (ready_le_link[idx].event != APP_UI_EV_NONE)) {
            memcpy((uint8_t *)&ready_link[ready_link_count], (uint8_t *)&ready_le_link[idx], sizeof(ready_link_param_t));
            ibrt_mgr_mobile_reset_ready_link(&ready_le_link[idx]);
            ready_link_count++;
        }
    }
    return ready_link_count;
}

void app_ui_handle_le_device_cache_event(void)
{
    ready_link_param_t ready_link_queue[BT_DEVICE_NUM];
    uint8_t ready_link_count = app_ui_le_pop_event_from_cache_queue(ready_link_queue);

    while (ready_link_count) {
        for (uint8_t i = 0; i < ready_link_count; i++) {
            ready_link_param_t *ready = &ready_link_queue[i];
            le_device_sm *device = (le_device_sm *)ready_link_queue[i].device_sm;
            LOG_I("EVT-CACHE:le audio link %d,run event = %s", device->id, app_ui_event_to_string(ready->event));
            app_ui_start_run_evt_on_le_link(device, ready->event, ready->param0, ready->param1);
            ibrt_mgr_mobile_reset_ready_link(ready);
        }
        ready_link_count = app_ui_le_pop_event_from_cache_queue(ready_link_queue);
    }
}
#endif

void app_ui_mobile_handle_cache_event()
{
    app_ui_handle_bt_device_cache_event();
}

void app_ui_mobile_cache_event_init()
{
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (uint8_t idx = 0; idx < support_max_remote_link; idx++) {
        ibrt_mgr_mobile_reset_ready_link(&ready_bt_link[idx]);
#if BLE_AUDIO_ENABLED
        ibrt_mgr_mobile_reset_ready_link(&ready_le_link[idx]);
#endif
    }
}
