/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_api.h"
#include "bthost_logger.h"
#include "app_ui_devices_mgr.h"


/* earbud event debounce timer define */
static void bud_box_event_debouce_timer_callback(void const *param);
osTimerDef(BUD_DEBOUCE_TIMER, bud_box_event_debouce_timer_callback);

/* earbud event mutex define */
osMutexDef(BUD_EVT_MUTEX);

typedef struct
{
    osTimerId debouce_timer;
    osMutexId lock_id;
    app_ui_evt_t cache_evt;
    bud_box_state box_state;
} bud_evt_ctl_t;

static bud_evt_ctl_t evt_ctl =
{
    .debouce_timer = NULL,
    .lock_id       = NULL,
    .cache_evt     = APP_UI_EV_NONE,
    .box_state     = 0,
};

static bud_box_state bud_get_next_box_state(bud_box_state box_state,app_ui_evt_t box_evt)
{
    static const bud_box_state box_transtion_tbl[5][7] =
    {
        {IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN},
        {IBRT_BOX_UNKNOWN,IBRT_IN_BOX_OPEN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN},
        {IBRT_BOX_UNKNOWN,IBRT_IN_BOX_OPEN,IBRT_IN_BOX_CLOSED,IBRT_BOX_UNKNOWN,IBRT_OUT_BOX,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN},
        {IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_IN_BOX_OPEN,IBRT_BOX_UNKNOWN,IBRT_OUT_BOX_WEARED,IBRT_BOX_UNKNOWN},
        {IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_BOX_UNKNOWN,IBRT_OUT_BOX}
    };

    return box_transtion_tbl[box_state][box_evt-IBRT_MGR_BOX_EVT_MASK];
}

static int bud_box_event_get_debouce_time(app_ui_evt_t box_evt)
{
    static const int box_map_tbl[7] = {0,0,600,50,50,50,50};

    if ((box_evt & IBRT_MGR_BOX_EVT_MASK) != IBRT_MGR_BOX_EVT_MASK) {
        RUNTIME_ASSERT(0, "BudEvt:input box event error 0x%x", box_evt);
    }

    return box_map_tbl[box_evt - IBRT_MGR_BOX_EVT_MASK];
}

bud_box_state bud_get_box_state_by_box_evt(app_ui_evt_t box_evt)
{
    static const bud_box_state box_map_tbl[7] =
    {
        IBRT_BOX_UNKNOWN,IBRT_IN_BOX_OPEN,IBRT_IN_BOX_CLOSED,IBRT_IN_BOX_OPEN,IBRT_OUT_BOX,IBRT_OUT_BOX_WEARED,IBRT_OUT_BOX
    };

    if ((box_evt & IBRT_MGR_BOX_EVT_MASK) != IBRT_MGR_BOX_EVT_MASK) {
        RUNTIME_ASSERT(0, "BudEvt:input box event error 0x%x", box_evt);
    }

    return box_map_tbl[box_evt-IBRT_MGR_BOX_EVT_MASK];
}

void bud_box_event_entry(app_ui_evt_t box_evt)
{
    bud_box_state new_box_state;
    bud_box_state cache_box_state;
    bool state_not_changed;
    int debouce_time;

    osMutexWait(evt_ctl.lock_id, osWaitForever);

    if (evt_ctl.cache_evt == APP_UI_EV_NONE) {
        new_box_state = bud_get_next_box_state(evt_ctl.box_state, box_evt);
        state_not_changed = (new_box_state == evt_ctl.box_state);
        LOG_I("BudEvt:input=%s, ori_state=%s",
              app_ui_box_state_to_string(new_box_state),
              app_ui_box_state_to_string(evt_ctl.box_state));

        if (new_box_state == IBRT_BOX_UNKNOWN || state_not_changed) {
            LOG_I("BudEvt:false trigger!");
            osMutexRelease(evt_ctl.lock_id);
            return;
        }

        debouce_time = bud_box_event_get_debouce_time(box_evt);

        LOG_I("BudEvt:evt=%s, debouce_time=%dms", app_ui_event_to_string(box_evt), debouce_time);

        if (debouce_time) {
            evt_ctl.cache_evt = box_evt;
            osTimerStart(evt_ctl.debouce_timer, debouce_time);
        } else {
            evt_ctl.box_state = new_box_state;
            app_dev_mgr_send_box_msg(box_evt);
        }
    } else {
        cache_box_state = bud_get_box_state_by_box_evt(evt_ctl.cache_evt);
        new_box_state = bud_get_next_box_state(cache_box_state, box_evt);
        state_not_changed = (new_box_state == cache_box_state);
        LOG_I("BudEvt:input=%s, ori_state=%s, cache_state=%s",
              app_ui_box_state_to_string(new_box_state),
              app_ui_box_state_to_string(evt_ctl.box_state),
              app_ui_box_state_to_string(cache_box_state));
        if (new_box_state == IBRT_BOX_UNKNOWN || state_not_changed) {
            LOG_I("BudEvt:false trigger!");
            osMutexRelease(evt_ctl.lock_id);
            return;
        }

        osTimerStop(evt_ctl.debouce_timer);

        if (new_box_state == evt_ctl.box_state) {
            LOG_I("BudEvt:debouce happen, drop %s, %s!",
                  app_ui_event_to_string(evt_ctl.cache_evt), app_ui_event_to_string(box_evt));
            evt_ctl.cache_evt = APP_UI_EV_NONE;
        } else {
            evt_ctl.box_state = cache_box_state;
            app_dev_mgr_send_box_msg(evt_ctl.cache_evt);
            evt_ctl.cache_evt = APP_UI_EV_NONE;
            debouce_time = bud_box_event_get_debouce_time(box_evt);
            LOG_I("BudEvt:evt=%s, debouce_time=%dms", app_ui_event_to_string(box_evt), debouce_time);
            if (debouce_time) {
                evt_ctl.cache_evt = box_evt;
                osTimerStart(evt_ctl.debouce_timer, debouce_time);
            } else {
                evt_ctl.box_state = new_box_state;
                app_dev_mgr_send_box_msg(box_evt);
            }
        }
    }
    osMutexRelease(evt_ctl.lock_id);
}

void bud_box_event_handle_init(void)
{
    if (evt_ctl.lock_id == NULL)
        evt_ctl.lock_id = osMutexCreate(osMutex(BUD_EVT_MUTEX));

    RUNTIME_ASSERT(evt_ctl.lock_id, "mutex create failed in %s", __func__);

    if (evt_ctl.debouce_timer == NULL)
        evt_ctl.debouce_timer = osTimerCreate(osTimer(BUD_DEBOUCE_TIMER), osTimerOnce, NULL);

    RUNTIME_ASSERT(evt_ctl.debouce_timer, "timer create failed in %s", __func__);

    evt_ctl.cache_evt = APP_UI_EV_NONE;
    evt_ctl.box_state = IBRT_IN_BOX_CLOSED;
}

static void bud_box_event_debouce_timer_callback(void const *ctxt)
{
    bud_box_state cache_box_state;
    LOG_D("BudEvt:debouce timeout");
    osMutexWait(evt_ctl.lock_id, osWaitForever);

    if (evt_ctl.cache_evt == APP_UI_EV_NONE) {
        LOG_D("BudEvt:warning, why cache_evt lost!");
        osMutexRelease(evt_ctl.lock_id);
        return;
    }

    cache_box_state = bud_get_box_state_by_box_evt(evt_ctl.cache_evt);
    evt_ctl.box_state = cache_box_state;
    app_dev_mgr_send_box_msg(evt_ctl.cache_evt);
    evt_ctl.cache_evt = APP_UI_EV_NONE;
    osMutexRelease(evt_ctl.lock_id);
}
