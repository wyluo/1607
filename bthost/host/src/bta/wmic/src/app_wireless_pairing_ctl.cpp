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

#include "cmsis_os.h"
#include "bthost_logger.h"
#include "app_wireless_ui_mgr.h"
#include "app_wireless_ipscan_mgr.h"

#if BLE_AUDIO_ENABLED
#include "bluetooth_ble_api.h"
#include "bt_svc_lea_gap.h"
#endif

static void app_wireless_pairing_timer_callback(void const *param);
osTimerDef(PAIRING_TIMER, app_wireless_pairing_timer_callback);

typedef struct {
    bool             in_pairing;
    bool             fake_enter;
    osTimerId        timer;
} pairing_ctl_t;

static pairing_ctl_t pairing_ctl;

const char *pairing_evt_to_str(pairing_evt_e evt)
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

void app_wireless_pairing_ctl_init(void)
{
    LOG_D("PAIRING:init");
    if (pairing_ctl.timer == NULL) {
        pairing_ctl.timer = osTimerCreate(osTimer(PAIRING_TIMER), osTimerOnce, NULL);
    }

    RUNTIME_ASSERT(pairing_ctl.timer, "timer create failed in %s", __func__);

    pairing_ctl.in_pairing = false;
    pairing_ctl.fake_enter = false;
}

bool app_wireless_in_pairing_mode(void)
{
    return pairing_ctl.in_pairing;
}

void app_wireless_enter_pairing_mode(uint32_t timeout)
{
    if (pairing_ctl.fake_enter) {
        pairing_ctl.fake_enter = false;
        LOG_I("PAIRING:already done pairing");
        return;
    }

    if (!pairing_ctl.in_pairing) {
#if BLE_AUDIO_ENABLED
        bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_ENTER_PAIRING_MODE, NULL, 0);
#endif
        app_wireless_update_scan(SCAN_EV_ENABLE);
        app_wireless_update_scan(SCAN_EV_ENTER_PAIRING);
        pairing_ctl.in_pairing = true;
        LOG_I("PAIRING:enable pairing mode");
        app_wireless_mgr_pairing_mode_entry_hook();
    }
    LOG_I("PAIRING:(re)strart %dms timer", timeout);
    osTimerStart(pairing_ctl.timer, timeout);
}

void app_wireless_exit_pairing_mode(void)
{
    if (pairing_ctl.in_pairing) {
        osTimerStop(pairing_ctl.timer);
        app_wireless_update_scan(SCAN_EV_EXIT_PAIRING);
        pairing_ctl.in_pairing = false;
        LOG_I("PAIRING:disable pairing mode");
        app_wireless_mgr_pairing_mode_exit_hook();
    }
}

void app_wireless_pairing_timer_callback(void const *param)
{
    LOG_I("PAIRING:pairing timeout");
    app_wireless_exit_pairing_mode();
}
