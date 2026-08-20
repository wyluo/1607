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
#include "bthost_logger.h"
#include "bts_tws_channel.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_api.h"
#include "app_ui_queues.h"
#include "app_ui_bt_device.h"
#include "bts_module_if.h"
#include "bts_ibrt_conn.h"
#if BLE_AUDIO_ENABLED
#include "app_ui_api.h"
#include "ble_audio_core_api.h"
#include "bt_svc_lea_gap.h"
#include "bluetooth_ble_api.h"
#endif

static void app_ui_pairing_timer_callback(void const *param);
osTimerDef(PAIRING_TIMER, app_ui_pairing_timer_callback);

typedef struct {
    bool        in_pairing;
    bool        fake_enter;
    bool             dev_pairing;
    osTimerId        timer;
} pairing_ctl_t;

static pairing_ctl_t pairing_ctl;

POSSIBLY_UNUSED static const char *pairing_evt_to_str(pairing_evt_e evt)
{
    switch (evt)
    {
        case Enter_pairing:
            return "EnterPairing";
        case Exit_pairing:
            return "ExitPairing";
        default:
            LOG_D("Invalid pairing event=%d", evt);
    }
    RUNTIME_ASSERT(0, "plz check pairing event");
    return NULL;
}

static bool app_ui_send_pairing_evt(pairing_evt_e evt, uint32_t para = 0)
{
    app_ui_info_pkt pairing_pkt;

    memset((uint8_t *)&pairing_pkt, 0, sizeof(app_ui_info_pkt));

    LOG_I("PAIRING:trs_evt=%s, para=%d", pairing_evt_to_str(evt), para);

    pairing_pkt.type = APP_UI_PRIRING_INFO;
    pairing_pkt.info.pairing.evt = evt;
    pairing_pkt.info.pairing.timeout = para;

    if (bts_tws_channel_is_connected()) {
        app_ibrt_conn_notify_ui_info((uint8_t *)&pairing_pkt, sizeof(app_ui_info_pkt));
        LOG_D("PAIRING:trs success");
        return true;
    }
    LOG_D("PAIRING:trs failed");
    return false;
}

static void set_nv_master_as_tws_master_before_enter_pairing()
{
    bool is_nv_master = bts_tws_if_is_nv_master();
    bool is_ui_master = (bts_core_get_ui_role() == BT_IBRT_MASTER);
    LOG_I("%s", __func__);

    if (is_ui_master && !is_nv_master)
    {
        app_ui_notify_switch_ui_role(true);
    }
}

static void pre_enter_pairing_mode_handle()
{
    auto cfg = app_ui_get_config();

    if (bts_tws_channel_is_connected()) {
        if (cfg->pairing_with_set_nv_master_as_master) {
            set_nv_master_as_tws_master_before_enter_pairing();
        }
    }
}

void app_ui_pairing_evt_handler(pairing_evt_e evt, uint32_t para)
{
    LOG_I("PAIRING:rev_evt=%s, para=%d", pairing_evt_to_str(evt), para);

    if (evt == Enter_pairing) {
        app_ui_enter_pairing_mode(para, false);
        if (app_ui_is_enter_pairing_mode()) {
            pairing_ctl.fake_enter = true;
        }
    }

    if (evt == Exit_pairing) {
        app_ui_exit_pairing_mode(false);
    }
}

void app_ui_pairing_ctl_init(void)
{
    LOG_D("PAIRING:init");
    if (pairing_ctl.timer == NULL) {
        pairing_ctl.timer = osTimerCreate(osTimer(PAIRING_TIMER), osTimerOnce, NULL);
    }

    RUNTIME_ASSERT(pairing_ctl.timer, "timer create failed in %s", __func__);

    pairing_ctl.in_pairing = false;
    pairing_ctl.fake_enter = false;
    pairing_ctl.dev_pairing = false;
}

bool app_ui_in_pairing_mode(void)
{
    return pairing_ctl.in_pairing;
}

bool app_ui_is_dev_pairing_state(void)
{
    return pairing_ctl.dev_pairing;
}

void app_ui_update_dev_pairing_state(bool state)
{
    pairing_ctl.dev_pairing = state;
}

void app_ui_enter_pairing_mode(uint32_t timeout, bool notify_peer)
{
    pairing_ctl.dev_pairing = false;
    if (pairing_ctl.fake_enter) {
        pairing_ctl.fake_enter = false;
        LOG_I("PAIRING:already done pairing");
        return;
    }

    pre_enter_pairing_mode_handle();

    if (!pairing_ctl.in_pairing) {
#if BLE_AUDIO_ENABLED
        bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_ENTER_PAIRING_MODE, NULL, 0);
#endif
        app_ui_update_scan_type_policy(SCAN_EV_ENTER_PAIRING);
        pairing_ctl.in_pairing = true;
        LOG_I("PAIRING:enable pairing mode");
        best_mgr_pairing_mode_entry_hook();
    }
    LOG_I("PAIRING:(re)strart %dms timer", timeout);
    osTimerStart(pairing_ctl.timer, timeout);

    if (notify_peer) {
        app_ui_send_pairing_evt(Enter_pairing, timeout);
    }
}

void app_ui_exit_pairing_mode(bool notify_peer)
{
    pairing_ctl.dev_pairing = false;
    if (pairing_ctl.in_pairing) {
        osTimerStop(pairing_ctl.timer);
        app_ui_update_scan_type_policy(SCAN_EV_EXIT_PAIRING);
#if BLE_AUDIO_ENABLED
        bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_EXIT_PAIRING_MODE, NULL, 0);
#endif
        pairing_ctl.in_pairing = false;
        LOG_I("PAIRING:disable pairing mode");
        best_mgr_pairing_mode_exit_hook();
    }

    if (notify_peer) {
        app_ui_send_pairing_evt(Exit_pairing);
    }
}

void app_ui_pairing_timer_callback(void const *param)
{
    LOG_I("PAIRING:pairing timeout");
    if (!app_ui_in_pairing_mode())
    {
        return;
    }
    best_mgr_pairing_mode_timeout_pre_hook();
    app_ui_exit_pairing_mode(true);
    best_mgr_pairing_mode_timeout_post_hook();
}
