/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author wangzhuli
 * @date 2023.02.27         v1.0
 *
 ****************************************************************************/
#include "app_ibrt_conn_evt.h"
#include "app_ui_api.h"
#include "bthost_logger.h"
#include "app_bt.h"
#ifdef BT_SVC_MODULE_IBRT_ENABLED
#endif
#include "bts_module_if.h"
#include "nvrecord_bt.h"

#define SCAN_STATE_DEFAULT              0x0000
#define SCAN_ENABLED_MSK                0x0001
#define SCAN_PAIR_EN_MSK                0x0002
#define SCAN_A2DP_ON_MSK                0x0004
#define SCAN_SCO_ON_MSK                 0x0008
#define SCAN_LIMITED_ON_MSK          0x0010

#define IS_SCAN_ENABLED_MSK_ON(state)       ((state & SCAN_ENABLED_MSK) == SCAN_ENABLED_MSK)
#define IS_SCAN_PAIR_EN_MSK_ON(state)       ((state & SCAN_PAIR_EN_MSK) == SCAN_PAIR_EN_MSK)
#define IS_SCAN_A2DP_ON_MSK_ON(state)       ((state & SCAN_A2DP_ON_MSK) == SCAN_A2DP_ON_MSK)
#define IS_SCAN_SCO_ON_MSK_ON(state)        ((state & SCAN_SCO_ON_MSK) == SCAN_SCO_ON_MSK)
#define IS_SCAN_LIMITED_ON_MSK_ON(state)    ((state & SCAN_LIMITED_ON_MSK) == SCAN_LIMITED_ON_MSK)

typedef struct {
    uint16_t            pscanInterval;
    uint16_t              pscanWindow;
    uint16_t            iscanInterval;
    uint16_t              iscanWindow;
} user_para_t;

typedef struct
{
    uint16_t                    state;
    uint16_t               stateStash;
    bool                    stashLock;
    btif_accessible_mode_t accessMode;
    uint16_t            pscanInterval;
    uint16_t              pscanWindow;
    uint16_t            iscanInterval;
    uint16_t              iscanWindow;
    user_para_t             user_para;
} ipscanMgr_t;

static ipscanMgr_t scanMgr;

const char *scanEvt2Str(scanUpdateEvent event)
{
    switch (event) {
        case SCAN_EV_ENABLE:
            return "SCAN_ENABLE";
        case SCAN_EV_DISABLE:
            return "SCAN_DISABLE";
        case SCAN_EV_ENTER_PAIRING:
            return "SCAN_ENTER_PAIRING";
        case SCAN_EV_EXIT_PAIRING:
            return "SCAN_EXIT_PAIRING";
        case SCAN_EV_A2DP_PLAYING:
            return "SCAN_A2DP_PLAYING";
        case SCAN_EV_A2DP_SUSPEND:
            return "SCAN_A2DP_SUSPEND";
        case SCAN_EV_SCO_PLAYING:
            return "SCAN_SCO_PLAYING";
        case SCAN_EV_SCO_SUSPEND:
            return "SCAN_SCO_SUSPEND";
        case SCAN_EV_ENTER_LIMITED_MODE:
            return "SCAN_ENTER_LIMITED_MODE";
        case SCAN_EV_EXIT_LIMITED_MODE:
            return "SCAN_EXIT_LIMITED_MODE";
        case SCAN_EV_UPDATE:
            return "SCAN_UPDATE";
        case SCAN_EV_TWS_CONN_REQUEST_UPDATE:
            return "SCAN_TWS_CONN_REQUEST_UPDATE";
        case SCAN_EV_MOBILE_CONN_REQUEST_UPDATE:
            return "SCAN_MOBILE_CONN_REQUEST_UPDATE";
        case SCAN_EV_MASTER_SYNC_IBRT_UPDATE:
            return "SCAN_EV_MASTER_SYNC_IBRT_UPDATE";
        default:
            return "SCAN_ERROR_EVT";
    }
}

void scanMgrInit()
{
    scanMgr.state           = SCAN_STATE_DEFAULT;
    scanMgr.stateStash      = SCAN_STATE_DEFAULT;
    scanMgr.stashLock       = false;
    scanMgr.accessMode      = BTIF_BAM_NOT_ACCESSIBLE;
    scanMgr.pscanInterval   = BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL;
    scanMgr.pscanWindow     = BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW;
    scanMgr.iscanInterval   = BTIF_BT_DEFAULT_INQ_SCAN_INTERVAL;
    scanMgr.iscanWindow     = BTIF_BT_DEFAULT_INQ_SCAN_WINDOW;
    scanMgr.user_para.pscanInterval   = BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL;
    scanMgr.user_para.pscanWindow     = BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW;
    scanMgr.user_para.iscanInterval   = BTIF_BT_DEFAULT_INQ_SCAN_INTERVAL;
    scanMgr.user_para.iscanWindow     = BTIF_BT_DEFAULT_INQ_SCAN_WINDOW;
}


static btif_accessible_mode_t iscanJudgement(uint16_t state,scanUpdateEvent event)
{
    uint8_t snoop_count = bts_ibrt_if_get_dev_ibrt_connected_count();
    bool tws_connected = bts_tws_if_is_tws_link_connected();
    bool reload_complete = app_ui_is_both_sides_reload_complete();
    bt_ui_role_t ui_role = bts_core_get_ui_role();
    bool freeman = bts_core_is_freeman_mode();
    bool preempt_allowed = app_ui_allow_steal_connection();
    bool req_ongoing = app_ui_accept_conn_req_ongoing();

    uint8_t allow_max_conn_dev_count = bt_drv_reg_op_get_max_acl_nb();
    uint8_t curr_connected_mobile = 0;
    uint8_t curr_connecting_mobile = (event == SCAN_EV_MOBILE_CONN_REQUEST_UPDATE) ? (bts_bt_if_get_dev_acl_connecting_count() + 1) : bts_bt_if_get_dev_acl_connecting_count();

    if (SCAN_EV_MASTER_SYNC_IBRT_UPDATE == event)
    {
        curr_connected_mobile = app_ui_get_all_sides_connected_dev_count();
    }
    else
    {
        curr_connected_mobile = bts_bt_if_get_dev_acl_connected_count();
    }

    uint8_t tws_link_count = (event == SCAN_EV_TWS_CONN_REQUEST_UPDATE)
                         ? 1
                         : (bts_tws_if_is_tws_link_connected() || bts_tws_if_is_tws_link_connecting());

    uint8_t mobile_link_count = (curr_connecting_mobile + curr_connected_mobile);

    LOG_I("ACCESS-CTL:Judgement: %d %d %d %d %d %d %d", snoop_count, tws_connected, reload_complete, ui_role, freeman, preempt_allowed, req_ongoing);

    btif_accessible_mode_t accessMode = BTIF_BAM_NOT_ACCESSIBLE;
    if (!IS_SCAN_ENABLED_MSK_ON(state)) {
        LOG_D("ACCESS-CTL:Judgement:AccessMode Disabled");
        return accessMode;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    if (snoop_count) {
        LOG_D("ACCESS-CTL:Judgement:Ibrt slave should disable accessMode");
        return accessMode;
    }
#endif
    if (tws_connected && !reload_complete) {
        LOG_D("ACCESS-CTL:Judgement:Disable accessMode until tws finish");
        return accessMode;
    }

    if (tws_connected && ui_role == BT_IBRT_SLAVE) {
        LOG_D("ACCESS-CTL:Judgement:UI slave should disable accessMode");
        return accessMode;
    }

    LOG_I("ACCESS-CTL:Judgement:allow %d connected: %d  connecting:%d tws_link_count:%d", allow_max_conn_dev_count, curr_connected_mobile, curr_connecting_mobile,tws_link_count);
    if (allow_max_conn_dev_count == (tws_link_count + mobile_link_count))
    {
        LOG_I("ACCESS-CTL:Judgement:MAX ACL_NB_NUM match,disable psacn");
        return accessMode;
    }

    if (!tws_connected && !freeman) {
        LOG_D("ACCESS-CTL:Judgement:tws mode and tws not connect, enable pscan");
        goto enable_pscan;
    }

    if (!preempt_allowed) {
        LOG_D("ACCESS-CTL:Judgement:not support steal connection, disable pscan");
        return accessMode;
    }

    if (req_ongoing) {
        LOG_D("ACCESS-CTL:Judgement:accept conn req, disable pscan");
        return accessMode;
    }

enable_pscan:

    accessMode = BTIF_BAM_CONNECTABLE_ONLY;

    if (IS_SCAN_PAIR_EN_MSK_ON(state)) {
        accessMode |= BTIF_BAM_DISCOVERABLE_ONLY;
    }

    return accessMode;
}

static bool pscanParaJudgement(ipscanMgr_t *mgr)
{
    uint16_t interval = BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL;
    uint16_t window = BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW;

    bool link_connected = bts_tws_if_is_tws_link_connected();
    if (!link_connected && (app_bt_count_connected_device() == 0)) {
        // no tws link and no mobile link, use aggresive parameter
        interval = RADICAL_SCAN_INTERVAL_BY_NV_ROLE;
        window = BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW;
    }

    if (IS_SCAN_SCO_ON_MSK_ON(mgr->state)) {
        if (!link_connected) {
            // sco active single bud
            interval = SCAN_INTERVAL_IN_SCO_TWS_DISCONNECTED;
            window = SCAN_WINDOW_IN_SCO_TWS_DISCONNECTED;
        } else {
            // sco active tws connected
            interval = SCAN_INTERVAL_IN_SCO_TWS_CONNECTED;
            window = SCAN_WINDOW_IN_SCO_TWS_CONNECTED;
        }
    }

    if (IS_SCAN_A2DP_ON_MSK_ON(mgr->state)) {
        if (!link_connected) {
            // a2dp active single bud
            interval = SCAN_INTERVAL_IN_A2DP_TWS_DISCONNECTED;
            window = SCAN_WINDOW_IN_A2DP_TWS_DISCONNECTED;
        } else {
            // a2dp active tws connected
            interval = SCAN_INTERVAL_IN_A2DP_TWS_CONNECTED;
            window = SCAN_WINDOW_IN_A2DP_TWS_CONNECTED;
        }
    }

    bta_tws_attributes_t *configure = app_ui_get_config();

    uint8_t scan_type = BTIF_STANDARD_SCAN;
    if (link_connected  == false && bts_core_is_freeman_mode() == false) {
        scan_type = BTIF_INTERLACED_SCAN;
    } else if (app_bt_count_connected_device() == 0) {
        scan_type = BTIF_INTERLACED_SCAN;
    } else if (configure->always_interlaced_scan == true) {
        scan_type = BTIF_INTERLACED_SCAN;
    }

    if ((mgr->pscanInterval != interval) || (mgr->pscanWindow != window)) {
        LOG_D("ACCESS-CTL:pscanPara:interval=%d, win=%d, type=%d", interval, window, scan_type);
        mgr->pscanInterval = interval;
        mgr->pscanWindow = window;
        app_bt_set_access_mode(BTIF_BAM_NOT_ACCESSIBLE);
        btif_me_write_bt_page_scan_type(scan_type);
        btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_PAGE_SCAN_ACTIVITY, interval, window);
        return true;
    }
    return false;
}

static bool iscanParaJudgement(ipscanMgr_t *mgr)
{
    uint16_t interval = BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL;
    uint16_t window = BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW;

    if (!bts_tws_if_is_tws_link_connected() && !bts_bt_if_has_any_dev_link_connected()) {
        // no tws link and no mobile link, use aggresive parameter
        interval = RADICAL_SCAN_INTERVAL_BY_NV_ROLE;
        window = BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW;
    }

    if ((mgr->iscanInterval != interval) || (mgr->iscanWindow != window)) {
        LOG_D("ACCESS-CTL:iscanPara:interval=%d,win=%d,type=%d", interval, window, BTIF_INTERLACED_SCAN);
        mgr->iscanInterval = interval;
        mgr->iscanWindow = window;
        app_bt_set_access_mode(BTIF_BAM_NOT_ACCESSIBLE);
        btif_me_write_bt_inquiry_scan_type(BTIF_INTERLACED_SCAN);
        btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_INQ_SCAN_ACTIVITY, interval, window);
        return true;
    }
    return false;
}

void scanMgrReset()
{
    scanMgr.state       = SCAN_STATE_DEFAULT;
    scanMgr.accessMode  = BTIF_BAM_NOT_ACCESSIBLE;
    app_bt_set_access_mode(BTIF_BAM_NOT_ACCESSIBLE);
    LOG_I("ACCESS-CTL:Reset AccessMode=0");
}

static void scanMgrStateUpdate(uint16_t &state, scanUpdateEvent event)
{
    switch (event) {
        case SCAN_EV_ENABLE:
            state |= SCAN_ENABLED_MSK;
            break;
        case SCAN_EV_DISABLE:
            state &= ~SCAN_ENABLED_MSK;
            break;
        case SCAN_EV_ENTER_PAIRING:
            state |= SCAN_PAIR_EN_MSK;
            break;
        case SCAN_EV_EXIT_PAIRING:
            state &= ~SCAN_PAIR_EN_MSK;
            break;
        case SCAN_EV_A2DP_PLAYING:
            state |= SCAN_A2DP_ON_MSK;
            break;
        case SCAN_EV_A2DP_SUSPEND:
            state &= ~SCAN_A2DP_ON_MSK;
            break;
        case SCAN_EV_SCO_PLAYING:
            state |= SCAN_SCO_ON_MSK;
            break;
        case SCAN_EV_SCO_SUSPEND:
            state &= ~SCAN_SCO_ON_MSK;
            break;
        case SCAN_EV_ENTER_LIMITED_MODE:
            state |= SCAN_LIMITED_ON_MSK;
            break;
        case SCAN_EV_EXIT_LIMITED_MODE:
            state &= ~SCAN_LIMITED_ON_MSK;
            break;
        default:
            break;
    }
}

void scanMgrUpdate(scanUpdateEvent event)
{
    LOG_I("ACCESS-CTL:[ENABLED=%d, PAIRING=%d, A2DP=%d, SCO=%d] on event=[%s]",
          IS_SCAN_ENABLED_MSK_ON(scanMgr.state), IS_SCAN_PAIR_EN_MSK_ON(scanMgr.state),
          IS_SCAN_A2DP_ON_MSK_ON(scanMgr.state), IS_SCAN_SCO_ON_MSK_ON(scanMgr.state),
          scanEvt2Str(event));

    if (scanMgr.stashLock) {
        scanMgrStateUpdate(scanMgr.stateStash, event);
        return;
    }

    scanMgrStateUpdate(scanMgr.state, event);

    btif_accessible_mode_t newMode = iscanJudgement(scanMgr.state,event);

    if (IS_SCAN_LIMITED_ON_MSK_ON(scanMgr.state)) {
        LOG_I("ACCESS-CTL: Search ui enter limited discoverable mode");
        newMode = BTIF_BAM_LIMITED_ACCESSIBLE;
    }

    bool update = false;

    if ((newMode & BTIF_BAM_CONNECTABLE_ONLY) == BTIF_BAM_CONNECTABLE_ONLY) {
        update = pscanParaJudgement(&scanMgr);
    }

    if ((newMode & BTIF_BAM_DISCOVERABLE_ONLY) == BTIF_BAM_DISCOVERABLE_ONLY) {
        update = (update || iscanParaJudgement(&scanMgr));
    }

    if (scanMgr.accessMode != newMode || update) {
        app_bt_set_access_mode(newMode);
        scanMgr.accessMode = newMode;
        LOG_I("ACCESS-CTL:Set AccessMode=%d", newMode);
    }
}

bool scanMgrModeStash()
{
    if (scanMgr.stashLock) {
        return false;
    }

    LOG_D("ACCESS-CTL:Stash AccessMode=%d", scanMgr.state);
    scanMgr.stashLock = true;
    scanMgr.stateStash = scanMgr.state;

    return true;
}

void scanMgrModeRecover()
{
    uint16_t stateOld = scanMgr.stateStash;

    LOG_D("ACCESS-CTL:Recover AccessMode=%d", stateOld);

    scanMgr.stateStash = SCAN_STATE_DEFAULT;
    scanMgr.stashLock = false;

    if (IS_SCAN_ENABLED_MSK_ON(stateOld)) {
        scanMgrUpdate(SCAN_EV_ENABLE);
    }

    if (IS_SCAN_PAIR_EN_MSK_ON(stateOld)) {
        scanMgrUpdate(SCAN_EV_ENTER_PAIRING);
    }

    if (IS_SCAN_A2DP_ON_MSK_ON(stateOld)) {
        scanMgrUpdate(SCAN_EV_A2DP_PLAYING);
    }

    if (IS_SCAN_SCO_ON_MSK_ON(stateOld)) {
        scanMgrUpdate(SCAN_EV_SCO_PLAYING);
    }
}

void bt_update_pscan_para(uint16_t scan_interval, uint16_t scan_window)
{
    ipscanMgr_t *mgr = &scanMgr;

    mgr->user_para.pscanInterval = scan_interval;
    mgr->user_para.pscanWindow = scan_window;
}

void bt_update_iscan_para(uint16_t scan_interval, uint16_t scan_window)
{
    ipscanMgr_t *mgr = &scanMgr;

    mgr->user_para.iscanInterval = scan_interval;
    mgr->user_para.iscanWindow = scan_window;
}

void bt_set_pscan_enabled(bool enable)
{
    ipscanMgr_t *mgr = &scanMgr;
    btif_accessible_mode_t cur = mgr->accessMode;

    if (bts_tws_if_is_tws_link_connected()) {
        return ;
    }

    LOG_D("ACCESS-CTL:user %s pscan", enable ? "enable" : "disable");

    if (enable) {
        if (!(cur & BTIF_BAM_CONNECTABLE_ONLY)) {
            cur |= BTIF_BAM_CONNECTABLE_ONLY;

            if ((mgr->pscanInterval != mgr->user_para.pscanInterval) ||
                (mgr->pscanWindow != mgr->user_para.pscanWindow)) {
                mgr->pscanInterval = mgr->user_para.pscanInterval;
                mgr->pscanWindow = mgr->user_para.pscanWindow;
                app_bt_set_access_mode(BTIF_BAM_NOT_ACCESSIBLE);
                btif_me_write_bt_page_scan_type(BTIF_INTERLACED_SCAN);
                btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_PAGE_SCAN_ACTIVITY, mgr->pscanInterval, mgr->pscanWindow);
            }
            app_bt_set_access_mode(cur);
            mgr->accessMode = cur;
        }
    } else {
        if (cur & BTIF_BAM_CONNECTABLE_ONLY) {
            cur &= (~BTIF_BAM_CONNECTABLE_ONLY);
            app_bt_set_access_mode(cur);
            mgr->accessMode = cur;
        }
    }
}

void bt_set_iscan_enabled(bool enable)
{
    ipscanMgr_t *mgr = &scanMgr;
    btif_accessible_mode_t cur = scanMgr.accessMode;

    if (bts_tws_if_is_tws_link_connected()) {
        return ;
    }

    LOG_D("ACCESS-CTL:user %s iscan", enable ? "enable" : "disable");

    if (enable) {
        if (!(cur & BTIF_BAM_DISCOVERABLE_ONLY)) {
            cur |= BTIF_BAM_DISCOVERABLE_ONLY;
            if ((mgr->iscanInterval != mgr->user_para.iscanInterval) ||
                (mgr->iscanWindow != mgr->user_para.iscanWindow)) {
                mgr->iscanInterval = mgr->user_para.iscanInterval;
                mgr->iscanWindow = mgr->user_para.iscanWindow;
                app_bt_set_access_mode(BTIF_BAM_NOT_ACCESSIBLE);
                btif_me_write_bt_inquiry_scan_type(BTIF_INTERLACED_SCAN);
                btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_INQ_SCAN_ACTIVITY, mgr->iscanInterval, mgr->iscanWindow);
            }
            app_bt_set_access_mode(cur);
            mgr->accessMode = cur;
        }
    } else {
        if (cur & BTIF_BAM_DISCOVERABLE_ONLY) {
            cur &= (~BTIF_BAM_DISCOVERABLE_ONLY);
            app_bt_set_access_mode(cur);
            mgr->accessMode = cur;
        }
    }
}
