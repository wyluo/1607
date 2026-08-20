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
#include "hal_timer.h"
#include "bluetooth_bt_api.h"
#include "app_hfp.h"
#include "bts_tws_channel.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_api.h"
#include "app_ui_devices_mgr.h"
#include "app_ui_evt_thread.h"
#include "app_ibrt_nvrecord.h"
#include "app_ui_tws_fsm.h"
#include "app_ui_queues.h"
#include "app_ui_bt_device.h"
#include "app_ui_le_device.h"
#include "app_ui_mobile_cache_event.h"
#include "nvrecord_bt.h"
#include "nvrecord_ble.h"
#include "nvrecord_env.h"
#include "nvrecord_extension.h"
#include "bluetooth_nv_mgr.h"
#include "audio_policy.h"
#include "btapp.h"
#include "app_bt.h"
#include "app_spec_ostimer.h"
#include "bth_ef.h"
#include "app_audio_active_device_manager.h"
#include "app_ui_event_handler.h"
#include "app_ui_share_info.h"
#include "bthost_logger.h"
#include "bud_event_entry.h"
#include "app_ui_monitor.h"
#include "besux_cfg.h"
#include "besux_version.h"
#include "bt_service_buf.h"

#if (BLE_AUDIO_ENABLED||CTKD_ENABLE)
#include "app_ui_api.h"
#include "bluetooth_ble_api.h"
#include "bt_svc_lea_gap.h"
#if BLE_AUDIO_ENABLED
#include "ble_audio_core_api.h"
#endif
#endif

#ifdef BLE_HOST_SUPPORT
#include "ble_core_common.h"
#include "bes_gap_api.h"
#endif

#include "kfifo.h"
#include "bts_tws_role_switch_ble.h"
#include "bts_bt_callback_handler.h"
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bts_ibrt_tws_switch.h"
#include "bts_bt_if.h"
#include "bts_bt_conn.h"
#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "bts_ibrt_conn.h"

static const uint16_t DEV_ID_MAP_DEV_IDX_TBL[] = {0xFF,0,1,0xFF,2,0xFF,0xFF,0xFF,3};
#define LINK_SINZE 2
#define MASK_CONVERT_TO_IDX(mask)  \
    ((mask) < (sizeof(DEV_ID_MAP_DEV_IDX_TBL)/sizeof(DEV_ID_MAP_DEV_IDX_TBL[0])) ? DEV_ID_MAP_DEV_IDX_TBL[mask] : (uint16_t)0xFF)

#define PENDING_FIFO_SIZE   (32)
static uint8_t pending_fifo_buf[PENDING_FIFO_SIZE];

typedef struct
{
    uint8_t multipoint_mode : 4;
    uint8_t leaudio_mode : 4;
} app_conn_mode_t;

void app_ui_conn_mode_flush();
bool app_ui_sync_multipoint_mode(multipoint_mode_t mode, const bt_bdaddr_t reserved_addrs[], int reserved_count);
void app_ui_set_destroy_state(app_ui_btmob_sm_t* mobile_link, app_ui_destroy_state_t new_state);
void app_ui_send_mobile_connect_event(const bt_bdaddr_t *mobile_addr, uint8_t reconnect_type, uint16_t choice_max_try_times);

// extern API from other module, otherwise we should not use extern
extern "C" int system_shutdown(void);
extern void app_ui_btmob_sm_init_reconnect_param(app_ui_btmob_sm_t *mobile_link_sm, const app_ui_reconn_type_t reconnect_type, uint16_t max_try_times);
extern void app_ui_btmob_sm_get_evt_run_result(app_ui_btmob_sm_t* mobile_link_sm, link_evt_run_result_t* run_result);
extern bool app_ui_btmob_sm_get_evt_run_status(app_ui_btmob_sm_t* me);
typedef enum
{
    TRANS_REASON_NONE,
    /* Event have been processed by super and sub state machine */
    EVENT_RUN_COMPLETE,
    /*
     * Wait all mobile link state machine is idle,To solve the TWS connected
     * cause both side link run event at the same time.
    */
    WAIT_ALL_LINK_IDLE,
} state_tran_reason_t;

typedef struct
{
    uint16_t             notify_type;
    uint8_t              notify_link_id;
    uint8_t              peer_side_map_link_id;
    uint16_t             notify_extra_info;
    uint16_t             rsp_seq;
    peer_event_state_t peer_event_state;
    ibrt_ui_share_link_info share_link_info[BT_DEVICE_NUM];
} moblie_running_info_pkt;

typedef struct {
    tws_chnl_user_t               user;
    tws_chnl_recv_func_t        handle;
    bool                      is_valid;
} tws_chnl_member_t;

#define MAX_LINK_STATUS_HOOK_LIST_SIZE  (5)
typedef struct {
    ibrt_link_status_changed_cb_t *elements[MAX_LINK_STATUS_HOOK_LIST_SIZE];
    int size;
} link_status_hook_list_t;

#define MAX_MGR_STATUS_HOOK_LIST_SIZE  (5)
typedef struct {
    ibrt_mgr_status_changed_cb_t *elements[MAX_MGR_STATUS_HOOK_LIST_SIZE];
    int size;
} mgr_status_hook_list_t;

typedef struct
{
    app_ui_super_state               super_state;
    state_tran_reason_t             trans_reason;
    app_ui_evt_t                tran_trigger_evt;

    bool                             enable_page;
    bool                          enable_leaudio;

    app_conn_mode_t                    conn_mode;
    bool                     multipoint_onchange;

    app_ui_btmob_sm_t   mobile_sm[BT_DEVICE_NUM];

    bud_box_state                local_box_state;
    bud_box_state                 peer_box_state;
    app_ui_evt_queue_t               box_evt_que;

    bool                             need_reload;
    bool                   local_reload_complete;
    bool                    peer_reload_complete;

    bool                              rs_ongoing;

    /* indicate incoming connection request happen when super is busy */
    struct kfifo                    pending_fifo;

    /* record accepting device */
    bool                               accepting;
    bt_bdaddr_t                    accept_device;

    /* enter pairing mode flag */
    bool                           enter_pairing;

    /* for customer config */
    bta_tws_attributes_t                       config;
    link_status_hook_list_t     link_state_hooks;
    mgr_status_hook_list_t       mgr_state_hooks;
    ibrt_ext_conn_policy_cb_t   *ext_conn_policy;


    ibrt_vender_event_handler_ind   vender_event_handler;

#if BLE_AUDIO_ENABLED
    le_device_sm        le_device[BT_DEVICE_NUM + 1];
#endif

    tws_chnl_member_t tws_chnls[TWS_CHNL_USER_MAX];

    app_dev_mgr_dev_ctx_t  devices_ctx[DEVICE_MGR_MAX_NUM];
} mgr_ctxt_t;

void app_ui_super_state_machine_on_event(app_ui_evt_t evt, app_ui_evt_t extra_evt = APP_UI_EV_NONE, uint8_t link_id = MOBILE_LINK_ID_INVALID);
static void app_ui_mobile_link_sm_run_complete(uint16_t link_id, app_ui_evt_t event, app_ui_evt_t latest_evt);

static void app_ui_destroy_all_mobile_instance(void);
static bool app_ui_all_mobile_link_is_disconnected();

static void app_ui_state_on_tws_connect(void);
static void app_ui_send_reload_complete_event(void);
static void app_ui_user_switch_ui_role_handle(bool switch2master);
static void app_ui_user_switch_ui_role_cmp_handle(bool switch2master, uint8_t errCode);

void app_ui_load_mobile_link_from_nv_ext(void);

void app_ui_ready_to_accept_pending_conn_req(void);

uint8_t app_ui_get_link_id_by_mobile_addr(const bt_bdaddr_t *mobile_addr);

static void app_ui_super_fsm_pre_handle_box_event(app_ui_evt_t evt);

static osMutexId app_ui_queue_mutex_id = NULL;
osMutexDef(app_ui_queue_mutex);

#if BLE_AUDIO_ENABLED
static void app_ui_start_handle_le_link_event(const app_ui_event_t *trigger_evt);
static void app_ui_lea_connected_evt_handler(ble_bdaddr_t *remote);
le_device_sm *app_ui_find_le_device_by_addr(ble_addr_t *addr);
void app_ui_disconnect_the_correspond_le_link(uint8_t *pub_addr);

#endif

static mgr_ctxt_t ibrt_conn_mgr;

const char *super_state_to_string(app_ui_super_state state)
{
    switch (state)
    {
        case SUPER_STATE_IDLE:
            return "IDLE";
        case SUPER_STATE_W4_TWS:
            return "W4_TWS";
        case SUPER_STATE_W4_DEVICE:
            return "W4_DEVICE";
        case SUPER_STATE_RELOAD:
            return "W4_RELOAD";
        case SUPER_STATE_EXCHANGE_INFO:
            return "EXCH_INFO";
        default:
            LOG_D("invalid state=%d", state);
    }
    RUNTIME_ASSERT(0, "pls check state");
    return NULL;
}

bta_tws_attributes_t *app_ui_get_config()
{
    return &ibrt_conn_mgr.config;
}

static inline mgr_ctxt_t *app_ui_info_ctx()
{
    return &ibrt_conn_mgr;
}

void *app_ui_get_devices_ctx(uint8_t index)
{
    if (index < DEVICE_MGR_MAX_NUM)
    {
        return (void *)&ibrt_conn_mgr.devices_ctx[index];
    }
    else
    {
        return NULL;
    }
}

static void best_global_state_changed_hook(ibrt_global_state_change_event *state)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_global_state_changed;
        if (fn != nullptr) {
            fn(state);
        }
    }
}

static void best_a2dp_state_changed_hook(const bt_bdaddr_t *addr, ibrt_conn_a2dp_state_change *state)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_a2dp_state_changed;
        if (fn != nullptr) {
            fn(addr, state);
        }
    }
}

static void best_hfp_state_changed_hook(const bt_bdaddr_t *addr, ibrt_conn_hfp_state_change *state)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_hfp_state_changed;
        if (fn != nullptr) {
            fn(addr, state);
        }
    }
}

static void best_avrcp_state_changed_hook(const bt_bdaddr_t *addr, ibrt_conn_avrcp_state_change *state)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_avrcp_state_changed;
        if (fn != nullptr) {
            fn(addr, state);
        }
    }
}

static void best_tws_pairing_changed_hook(ibrt_conn_pairing_state state, uint8_t reason_code)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_tws_pairing_changed;
        if (fn != nullptr) {
            fn(state, reason_code);
        }
    }
}

static void best_tws_acl_state_changed_hook(ibrt_conn_tws_conn_state_event *state, uint8_t reason_code)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_tws_acl_state_changed;
        if (fn != nullptr) {
            fn(state, reason_code);
        }
    }
}

static void best_mobile_acl_state_changed_hook(const bt_bdaddr_t *addr, ibrt_mobile_conn_state_event *state, uint8_t reason_code)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_mobile_acl_state_changed;
        if (fn != nullptr) {
            fn(addr, state, reason_code);
        }
    }
}

static void best_sco_state_changed_hook(const bt_bdaddr_t *addr, ibrt_sco_conn_state_event *state, uint8_t reason_code)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_sco_state_changed;
        if (fn != nullptr) {
            fn(addr, state, reason_code);
        }
    }
}

static void best_ibrt_role_switch_state_changed_hook(const bt_bdaddr_t *addr, ibrt_conn_role_change_state state, bt_ibrt_role_t role)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_tws_role_switch_status_ind;
        if (fn != nullptr) {
            fn(addr, state, role);
        }
    }
}

static void best_ibrt_state_changed_hook(const bt_bdaddr_t *addr, ibrt_connection_state_event *state, bt_ibrt_role_t role, uint8_t reason_code)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_ibrt_state_changed;
        if (fn != nullptr) {
            fn(addr, state, role, reason_code);
        }
    }
}

static void best_access_mode_changed_hook(btif_accessible_mode_t mode)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_access_mode_changed;
        if (fn != nullptr) {
            fn(mode);
        }
    }
}

void best_mgr_event_run_comp_hook(app_ui_evt_t evt)
{
    auto hook_list = &app_ui_info_ctx()->mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_mgr_event_run_comp_hook;
        if (fn != nullptr) {
            fn(evt);
        }
    }
}

void best_mgr_pairing_mode_entry_hook()
{
    auto hook_list = &app_ui_info_ctx()->mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_mgr_pairing_mode_entry_hook;
        if (fn != nullptr) {
            fn();
        }
    }
}

void best_mgr_pairing_mode_exit_hook()
{
    auto hook_list = &app_ui_info_ctx()->mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_mgr_pairing_mode_exit_hook;
        if (fn != nullptr) {
            fn();
        }
    }
}

void best_mgr_pairing_mode_timeout_pre_hook()
{
    auto hook_list = &app_ui_info_ctx()->mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_mgr_pairing_mode_timeout_pre_hook;
        if (fn != nullptr) {
            fn();
        }
    }
}

void best_mgr_pairing_mode_timeout_post_hook()
{
    auto hook_list = &app_ui_info_ctx()->mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_mgr_pairing_mode_timeout_post_hook;
        if (fn != nullptr) {
            fn();
        }
    }
}

void best_mgr_tws_role_switch_comp_hook(bt_ui_role_t current_role, uint8_t errCode)
{
    auto hook_list = &app_ui_info_ctx()->mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->ibrt_mgr_tws_role_switch_comp_hook;
        if (fn != nullptr) {
            fn(current_role, errCode);
        }
    }
}

void best_mgr_peer_box_state_update_hook(bud_box_state box_state)
{
    auto hook_list = &app_ui_info_ctx()->mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->peer_box_state_update_hook;
        if (fn != nullptr) {
            fn(box_state);
        }
    }
}

static void best_mgr_local_box_state_update_hook(bud_box_state box_state)
{
    auto hook_list = &app_ui_info_ctx()->mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->local_box_state_update_hook;
        if (fn != nullptr) {
            fn(box_state);
        }
    }
}

void best_mgr_pre_handle_box_event_hook(app_ui_evt_t box_evt)
{
    auto hook_list = &app_ui_info_ctx()->mgr_state_hooks;

    for (int i = 0; i < hook_list->size; i ++) {
        auto fn = hook_list->elements[i]->pre_handle_box_event_hook;
        if (fn != nullptr) {
            fn(box_evt);
        }
    }
}

void app_ui_custom_role_switch_cb_ind(const bt_bdaddr_t *addr, ibrt_conn_role_change_state state, bt_ibrt_role_t role)
{
    best_ibrt_role_switch_state_changed_hook(addr, state, role);
    if (state == IBRT_CONN_ROLE_SWAP_COMPLETE)
    {
        app_ibrt_middleware_role_switch_complete_handler(role);
    }
}

static void app_ui_enter_pairing_mode_ext(uint32_t timeout=0, bool notify_peer=true)
{
    mgr_ctxt_t* ctx = app_ui_info_ctx();
    bta_tws_attributes_t *cfg = app_ui_get_config();

    bud_box_state local = app_ui_get_local_box_state();
    if ((local == IBRT_IN_BOX_CLOSED || ctx->tran_trigger_evt == APP_UI_EV_CASE_CLOSE) \
        || (ctx->tran_trigger_evt == APP_UI_EV_SYS_SHUTDOWN)) {
        LOG_I("reject enter pairing for %d %d", local, ctx->tran_trigger_evt);
        return;
    }

    if (timeout == 0) {
        timeout = cfg->pairing_timeout_value;
    }
    app_ui_enter_pairing_mode(timeout, notify_peer);
}

void app_ui_exit_pairing_mode_ext(bool notify_peer)
{
    app_ui_exit_pairing_mode(notify_peer);
}

void app_ui_update_scan_type_policy(scanUpdateEvent event)
{
    scanMgrUpdate(event);
}

static void app_ui_peer_event_run_complete_callback(app_ui_evt_t peer_latest_evt,bool peer_run_completed)
{
    moblie_running_info_pkt notify_info_pkt;
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_event_t usr_trigger_evt = {APP_UI_EV_NONE,};
    app_ui_queue_front(&p_app_ui_ctx->box_evt_que, &usr_trigger_evt);
    LOG_I("peer_evet_run_complet box_event: %d",usr_trigger_evt.event);

    memset(&notify_info_pkt, 0, sizeof(moblie_running_info_pkt));

    for (uint8_t id = 0; id < support_max_remote_link; id++)
    {
        if (!p_app_ui_ctx->mobile_sm[id].is_valid)
        {
            continue;
        }

        if (p_app_ui_ctx->mobile_sm[id].peer_event_state == PEER_INTERMEDIATE_RECEIVED)
        {
            app_ui_bt_device_set_peer_event_state(&p_app_ui_ctx->mobile_sm[id], PEER_IDLE);

            if (peer_run_completed == false)
            {
                LOG_I("tran link_status because maybe use by peer,while no exchange and link_run_complete send peer");
                bt_bdaddr_t dev_addr = p_app_ui_ctx->mobile_sm[id].current_addr;

                bool mobile_link_status = (bts_bt_if_is_dev_link_connected(&dev_addr) ||
                                    bts_bt_if_is_dev_link_connecting(&dev_addr));

                notify_info_pkt.share_link_info[id].mobile_link_status = mobile_link_status;
                notify_info_pkt.share_link_info[id].addr = dev_addr;
                notify_info_pkt.share_link_info[id].link_id = p_app_ui_ctx->mobile_sm[id].link_id;
            }
            else
            {
                LOG_I("tran link_status by each_link_run_complete");
            }
        }
    }

    if (peer_run_completed)
    {
        notify_info_pkt.peer_event_state = PEER_RUN_COMPLETED;
    }
    else
    {
        notify_info_pkt.peer_event_state = PEER_NOT_RUN_COMPLETED;
    }

    notify_info_pkt.notify_type = NOTIFY_PEER_EVENT_COMPLETE;
    notify_info_pkt.notify_extra_info = (uint16_t)peer_latest_evt;
    LOG_I("app_ui:notify peer type = NOTIFY_PEER_EVENT_COMPLETE");
    app_ibrt_conn_notify_run_complete_info((uint8_t*)&notify_info_pkt,sizeof(moblie_running_info_pkt));
}

void app_ui_start_ibrt_complete_continue_reconnect()
{
    mgr_ctxt_t *p_ui_ctx = app_ui_info_ctx();
    auto cfg = app_ui_get_config();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_btmob_sm_t * p_mobile_sm = NULL;
    uint16_t continue_try_max_times = 0;
    for (int i = 0; i < support_max_remote_link; i++)
    {
        p_mobile_sm = &p_ui_ctx->mobile_sm[i];
        switch (p_mobile_sm->continue_try_type)
        {
            case APP_UI_STREAM_STOP_CONTINUE_BY_OPEN_BOX:
            {
                continue_try_max_times = (cfg->open_reconnect_mobile_max_times > 0)
                                ? (cfg->open_reconnect_mobile_max_times)
                                : 0;
                break;
            }
            case APP_UI_STREAM_STOP_CONTINUE_BY_UNDOCK_BOX:
            {
                continue_try_max_times = (cfg->without_reconnect_when_fetch_out_wear_up > 0)
                        ? (0)
                        : (1);
                break;
            }
            case APP_UI_STREAM_STOP_CONTINUE_BY_OTHER_BOX:
            {
                continue_try_max_times = (p_mobile_sm->continue_run_max_times - p_mobile_sm->continue_run_try_times);
                break;
            }
            default:
                break;
        }
        if (p_mobile_sm->is_valid && continue_try_max_times != 0 && bts_tws_conn_get_ui_role() != BT_IBRT_SLAVE)
        {
            LOG_I("[link_id:%d] ibrt_complete_continue_reconnect curr_role:%d times:%d",p_mobile_sm->link_id,bts_tws_conn_get_ui_role(),continue_try_max_times);
            app_ui_send_mobile_connect_event(&p_mobile_sm->current_addr, APP_UI_MOBILE_IBRT_COMPLETED_CONTINUE_RECONNECT, 0);
        }
        app_ui_clear_page_continue_times(&p_mobile_sm->current_addr);
    }
}

static void app_ui_local_event_run_complete_callback(app_ui_evt_t local_evt)
{
    mgr_ctxt_t* ctx = app_ui_info_ctx();
    POSSIBLY_UNUSED bud_box_state local_box_state = ctx->local_box_state;
    switch (local_evt)
    {
        case APP_UI_EV_CASE_OPEN:
            break;
        case APP_UI_EV_CASE_CLOSE:
            if (bts_core_get_ui_role() != BT_IBRT_SLAVE && local_box_state < IBRT_IN_BOX_OPEN)
            {
                app_ui_destroy_all_mobile_instance();
            }
            ctx->need_reload = true;
            ctx->local_reload_complete = false;
            ctx->peer_reload_complete = false;
            break;
        case APP_UI_EV_ALL_DISCONNECT_SIG:
        case APP_UI_EV_ALL_BT_DISCONNECT_SIG:
            app_ui_destroy_all_mobile_instance();
            break;
        case APP_UI_EV_DESTROY_DEVICE:
            if (ctx->multipoint_onchange) {
                LOG_I("multipoint_mgr: change complete");
                ctx->multipoint_onchange = false;
            }
            break;
        case APP_UI_EV_SYS_SHUTDOWN:
            system_shutdown();
            break;
        case APP_UI_EV_TWS_PAIRING:
            app_ui_enter_pairing_mode_ext();
            break;
        case APP_UI_EV_USER_SWITCH2MASTER:
        case APP_UI_EV_USER_SWITCH2SLAVE:
        {
             bt_ui_role_t switch_to_role = BT_IBRT_UNKNOWN;
             bool switch2master = false;
             uint8_t errCode = 0x00;

            if (APP_UI_EV_USER_SWITCH2MASTER == local_evt)
            {
                switch_to_role = BT_IBRT_MASTER;
                switch2master = true;
            }
            else
            {
                switch_to_role = BT_IBRT_SLAVE;
            }

            app_ui_notify_switch_ui_role(!switch2master);
            best_mgr_tws_role_switch_comp_hook(switch_to_role, errCode);
            break;
        }
        case APP_UI_EV_EXIT_EARBUD_MODE:
        {
            //TODO:callback to upper layer, exit earbud mode success???
            app_ui_update_scan_type_policy(SCAN_EV_DISABLE);
        }
            break;
        case APP_UI_EV_PHONE_CONNECT:
        {
            app_ui_start_ibrt_complete_continue_reconnect();
        }
            break;
        default:
            break;
    }
}

static void app_ui_event_run_complete_callback(app_ui_evt_t evt)
{
    if (app_ui_is_peer_event(evt))
    {
        mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
        app_ui_event_t usr_trigger_evt1 = {APP_UI_EV_NONE,};
        app_ui_event_t usr_trigger_evt2 = {APP_UI_EV_NONE,};
        app_ui_queue_front(&p_app_ui_ctx->box_evt_que, &usr_trigger_evt1);
        LOG_I("%s run_complete_evnt:%d front_evnt:%d",__func__,evt,usr_trigger_evt1.event);

        app_ui_queue_pop_peer_event(&p_app_ui_ctx->box_evt_que);

        app_ui_queue_front(&p_app_ui_ctx->box_evt_que, &usr_trigger_evt2);
        app_ui_peer_event_run_complete_callback(evt,true);
    }
    else
    {
        app_ui_local_event_run_complete_callback(evt);
    }

    best_mgr_event_run_comp_hook(evt);
}

static void app_ui_super_state_transition_hook(app_ui_super_state src,
                                               app_ui_super_state dst,
                                               app_ui_evt_t evt,
                                               state_tran_reason_t reason)
{
    app_ui_evt_t active_evt = app_ui_info_ctx()->tran_trigger_evt;
    LOG_I("[SUPER-FSM]:TRAN:%s->%s, EVT:%s,%s R:%d",
          super_state_to_string(src), super_state_to_string(dst),
          app_ui_event_to_string(evt), app_ui_event_to_string(active_evt), reason);

    app_ui_mnt_record(SUPER_SM, src, dst, evt, reason);

    if (src == SUPER_STATE_RELOAD && dst == SUPER_STATE_IDLE) {
        app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
    }

    if (dst == SUPER_STATE_IDLE && reason == EVENT_RUN_COMPLETE) {
        LOG_I("[SUPER-FSM]:EVT RUN COMPLETE %s", app_ui_event_to_string(active_evt));
        app_ui_event_run_complete_callback(active_evt);
    }

    int pairing_count = app_ui_queue_find_data_count(&app_ui_info_ctx()->box_evt_que, APP_UI_EV_TWS_PAIRING);
    if (pairing_count == 0 && app_ui_is_enter_pairing_mode()) {
        app_ui_clr_enter_pairing_flag();
    }
}

static inline void app_ui_mgr_super_state_transition(
    app_ui_super_state target,
    app_ui_evt_t trigger_evt = APP_UI_EV_NONE,
    state_tran_reason_t trans_reason = TRANS_REASON_NONE)
{
    app_ui_super_state_transition_hook(ibrt_conn_mgr.super_state, target, trigger_evt, trans_reason);

    ibrt_conn_mgr.tran_trigger_evt = trigger_evt;
    ibrt_conn_mgr.super_state = target;
    ibrt_conn_mgr.trans_reason = trans_reason;

    if (target == SUPER_STATE_IDLE) {
        app_ui_mnt_stop();
        app_ui_trigger_role_switch_by_box_state();
        app_ui_ready_to_accept_pending_conn_req();
    } else {
        app_ui_mnt_start();
    }
}

void app_ui_register_link_status_callback(ibrt_link_status_changed_cb_t *cb)
{
    auto hook_list = &app_ui_info_ctx()->link_state_hooks;

    if (cb == nullptr) {
        LOG_D("Warning:input null pointer");
        return;
    }

    if (hook_list->size < MAX_LINK_STATUS_HOOK_LIST_SIZE) {
        hook_list->elements[hook_list->size] = cb;
        hook_list->size ++;
    }
}

void app_ui_register_mgr_status_callback(ibrt_mgr_status_changed_cb_t *cb)
{
    auto hook_list = &app_ui_info_ctx()->mgr_state_hooks;

    if (cb == nullptr) {
        LOG_D("Warning:input null pointer");
        return;
    }

    if (hook_list->size < MAX_MGR_STATUS_HOOK_LIST_SIZE) {
        hook_list->elements[hook_list->size] = cb;
        hook_list->size ++;
    }
}

void app_ui_register_local_stream_callback(bool(*cb)(const bt_bdaddr_t *addr, uint8_t state))
{
    app_bt_audio_register_local_stream_callback(cb);
}

void app_ui_register_ext_conn_policy_callback(ibrt_ext_conn_policy_cb_t *cb)
{
    ibrt_conn_mgr.ext_conn_policy = cb;
}

void app_ui_register_vender_event_update_ind(ibrt_vender_event_handler_ind handler)
{
    ibrt_conn_mgr.vender_event_handler = handler;
}

int app_ui_reconfig_env(const bta_tws_attributes_t *config)
{
    bta_tws_attributes_t *p_app_ui_config = app_ui_get_config();
    ibrt_core_param_t reconfig_core_param;
    ibrt_core_config_t reconfig_core_env;
    bts_tws_config_t tws_config = {0};

    if(config == NULL)
    {
        LOG_D("Warning,using null ptr to configure paramter");
        return -1;
    }

    memcpy((uint8_t*)p_app_ui_config,(uint8_t*)config,sizeof(bta_tws_attributes_t));

    reconfig_core_param.freeman_enable = config->freeman_enable;
    reconfig_core_param.reconnect_ibrt_max_times = config->reconnect_ibrt_max_times;
    reconfig_core_param.support_max_remote_link = BT_DEVICE_NUM; // default support BT_DEVICE_NUM in core.
    reconfig_core_param.lowlayer_monitor_enable = config->lowlayer_monitor_enable;
    reconfig_core_param.llmonitor_report_format = config->llmonitor_report_format;
    reconfig_core_param.llmonitor_report_count = config->llmonitor_report_count;
    reconfig_core_param.allow_sniff_in_sco = config->allow_sniff_in_sco;
    tws_config.is_changed_to_ui_master_on_tws_disconnected = config->is_changed_to_ui_master_on_tws_disconnected;
    reconfig_core_param.profile_concurrency_supported = config->profile_concurrency_supported;

    reconfig_core_env.tws_switch_tx_data_protect = config->tws_switch_tx_data_protect;

    app_tws_ibrt_core_reconfig(&reconfig_core_param,&reconfig_core_env);
    app_tws_conn_update_config(&tws_config);
    return 0;
}

static inline void app_ui_mgr_push_box_evt_into_queue(const app_ui_event_t* user_action_evt)
{
    osMutexWait(app_ui_queue_mutex_id, osWaitForever);
    app_ui_queue_push(&ibrt_conn_mgr.box_evt_que,user_action_evt);
    osMutexRelease(app_ui_queue_mutex_id);
}

static result_t app_ui_foreach_print_queue_event(void* ctx, void* data)
{
    POSSIBLY_UNUSED app_ui_event_t *event_iter = (app_ui_event_t*)data;

    LOG_D("app_ui:queue event = %s",app_ui_event_to_string(event_iter->event));

    return RET_OK;
}

/* reset request header bylink */
static inline void app_ui_reset_local_link_req_packet(ibrt_ui_req_hdr_t *req_packet_hdr)
{
    req_packet_hdr->req_type = REQ_NONE;
    req_packet_hdr->rsp_type = REQ_NONE;
}

static void app_ui_reset_all_local_links_req_packet()
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    //LOG_I("app_ui:reset all req type,call ca=%p",__builtin_return_address(0));

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        app_ui_reset_local_link_req_packet(&ibrt_conn_mgr.mobile_sm[idx].local_req_hdr);
    }
}

static inline void app_ui_set_peer_side_link_busy(app_ui_btmob_sm_t *p_local_mobile_link_sm,
                                                    ibrt_ui_share_link_info *peer_link_info)
{
    if (!p_local_mobile_link_sm->hold_run_permission) {
        peer_link_info->is_busy = true;
    }
}

static inline void app_ui_set_local_side_link_busy(ibrt_ui_share_link_info *peer_link_info,
                                                     app_ui_btmob_sm_t *p_local_mobile_link_sm)
{
    /*
     *only queue is not empty can lock permission
     */
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    if ((!peer_link_info->is_busy) && (!app_ui_queue_empty(&p_app_ui_ctx->box_evt_que))) {
        app_ui_btmob_sm_catch_hold_permission(p_local_mobile_link_sm);
    }
}

bool app_ui_is_valid_address(const bt_bdaddr_t *addr)
{
    uint8_t zero_addr[BD_ADDR_LEN] = {0};

    if (addr == NULL)
    {
        return false;
    }

    if (!memcmp((uint8_t *)addr, zero_addr, BD_ADDR_LEN))
    {
        return false;
    }

    return true;
}

bool app_ui_is_same_bt_address(const bt_bdaddr_t *addr1, const bt_bdaddr_t *addr2)
{
    if (addr1 == NULL || addr2 == NULL)
    {
        return false;
    }

    return memcmp(addr1, addr2, sizeof(bt_bdaddr_t)) == 0;
}

void app_ui_copy_bt_address(bt_bdaddr_t *dest, const bt_bdaddr_t *src)
{
    if (dest == NULL || src == NULL) {
        return;
    }

    memcpy(dest, src, sizeof(bt_bdaddr_t));
}

static void app_ui_fill_local_link_info(ibrt_ui_share_link_info *p_share_link_info,
                                          app_ui_btmob_sm_t *p_local_mobile_sm,
                                          ibrt_ui_share_link_info *p_peer_link_info = NULL)
{
    if(app_ui_is_valid_address(&p_local_mobile_sm->current_addr))
    {
        memcpy((uint8_t *)&p_share_link_info->addr, (uint8_t *)&p_local_mobile_sm->current_addr, sizeof(bt_bdaddr_t));
    }

    if (p_peer_link_info) {
        p_share_link_info->req_hdr.req_link_id = p_peer_link_info->req_hdr.req_link_id;
    }
    p_share_link_info->link_id = p_local_mobile_sm->link_id;
    p_share_link_info->is_busy = p_local_mobile_sm->hold_run_permission;
    p_share_link_info->box_event = p_local_mobile_sm->active_evt;
    p_share_link_info->mobile_link_status = (bts_bt_if_is_dev_link_connected(&p_local_mobile_sm->current_addr) || bts_bt_if_is_dev_link_connecting(&p_local_mobile_sm->current_addr));
    p_share_link_info->ibrt_link_status = bts_ibrt_conn_is_ibrt_connected(&p_local_mobile_sm->current_addr);
    p_share_link_info->peer_busy_status = p_local_mobile_sm->peer_share_info.is_busy;
    p_share_link_info->is_sco_active = btservice_hfp_is_sco_active();
    p_share_link_info->reconnect_type = p_local_mobile_sm->reconnect_type;
    p_share_link_info->mobile_reconnect_times = p_local_mobile_sm->mobile_try_reconnect_times;
    p_share_link_info->max_try_reconnect_times = p_local_mobile_sm->max_try_reconnect_times;
    p_share_link_info->continue_run_max_times  = p_local_mobile_sm->continue_run_max_times;
    p_share_link_info->continue_run_try_times  = p_local_mobile_sm->continue_run_try_times;
    p_share_link_info->continue_try_type       = p_local_mobile_sm->continue_try_type;
}

bool app_ui_curr_addr_is_exist_in_sms(const bt_bdaddr_t *addr)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_btmob_sm_t *p_mobile_link = NULL;

    bool addr_is_vaild = app_ui_is_valid_address(addr);

    if(!addr_is_vaild)
    {
        return false;
    }

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        p_mobile_link = &p_app_ui_ctx->mobile_sm[idx];
        if (p_mobile_link->is_valid &&
            memcmp((uint8_t *)addr, (uint8_t *)&p_mobile_link->current_addr, BD_ADDR_LEN) == 0)
        {
            return true;
        }
    }

    LOG_I("not find sms,input address: %02x:%02x:*:*:*:%02x",
        addr->address[0], addr->address[1], addr->address[5]);

    return false;
}

void app_ui_trigger_role_switch_by_box_state(void)
{
    auto ctx = app_ui_info_ctx();
    bud_box_state l_state = ctx->local_box_state;
    bud_box_state p_state = ctx->peer_box_state;
    bt_ui_role_t tws_role = bts_core_get_ui_role();
    bool is_sco_active = btservice_hfp_is_sco_active();

    LOG_I("[box_state]:local=%s, peer=%s",
          app_ui_box_state_to_string(ctx->local_box_state),
          app_ui_box_state_to_string(ctx->peer_box_state));

    if (!bts_tws_channel_is_connected())
    {
        LOG_I("RS-BY-BOX-STATE:tws not connected");
        return;
    }
    else if (!is_sco_active)
    {
        LOG_I("RS-BY-BOX-STATE:disallow_rs_by_box_state");
        return;
    }
    else if (l_state < IBRT_IN_BOX_OPEN || p_state < IBRT_IN_BOX_OPEN)
    {
        LOG_I("RS-BY-BOX-STATE:disallow_rs_by box_not_open");
        return;
    }
    else if (ctx->rs_ongoing == false)
    {
        if (tws_role == BT_IBRT_MASTER && l_state < p_state)
        {
            LOG_I("RS-BY-BOX-STATE:Master switch to Slave");
            app_ui_cancel_all_connecting_bt_device(true);
            app_ui_user_role_switch(false);
        }
        else if (tws_role == BT_IBRT_SLAVE && l_state > p_state)
        {
            LOG_I("RS-BY-BOX-STATE:Slave notfiy master do rs");
            app_ui_user_role_switch(true);
        }
    }
    else
    {
        LOG_I("disallow rs");
    }
}

static void app_ui_show_local_link_info(void)
{
    auto ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    POSSIBLY_UNUSED int cur_support_max_link = app_ui_support_max_links();
    app_ui_btmob_sm_t *device = NULL;

    LOG_I("DeviceDump: multipoint=%d", cur_support_max_link);

    for (int idx = 0; idx < support_max_remote_link; idx++) {
        device = &ctx->mobile_sm[idx];
        if (device->is_valid) {
             LOG_I("Device(%d): %02x:%02x:*:*:*:%02x", idx, device->current_addr.address[0],
                   device->current_addr.address[1], device->current_addr.address[5]);
        }
    }
}

app_ui_btmob_sm_t *app_ui_find_local_link_info_by_addr(const bt_bdaddr_t *addr)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_btmob_sm_t *p_mobile_link = NULL;

    bool addr_is_vaild = app_ui_is_valid_address(addr);

    if(!addr_is_vaild)
    {
        return NULL;
    }

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        p_mobile_link = &p_app_ui_ctx->mobile_sm[idx];
        if (p_mobile_link->is_valid &&
            memcmp((uint8_t *)addr, (uint8_t *)&p_mobile_link->current_addr, BD_ADDR_LEN) == 0)
        {
            return p_mobile_link;
        }
    }

    LOG_I("app_ui:can't find correspond device,input address: %02x:%02x:*:*:*:%02x",
        addr->address[0], addr->address[1], addr->address[5]);

    return NULL;
}

/**
 * Try to find an unused idle mobile link
 */
static app_ui_btmob_sm_t* app_ui_find_unused_mobile_link_sm(void)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (uint8_t idx = 0; idx < support_max_remote_link; idx++)
    {
        app_ui_btmob_sm_t *p_mobile_link_sm = &p_app_ui_ctx->mobile_sm[idx];

        if (!p_mobile_link_sm->is_valid &&
            !app_dev_mgr_check_lea_connected_by_addr(&p_mobile_link_sm->current_addr))
        {
            LOG_I("Found idle link %d", idx);
            return p_mobile_link_sm;
        }
    }

    return NULL;
}

/**
 * Try to find a reusable old connection (disconnected and not busy)
 */
static app_ui_btmob_sm_t* app_ui_find_reusable_mobile_link_sm(const bt_bdaddr_t *mobile_addr)
{

    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    for (uint8_t idx = 0; idx < support_max_remote_link; idx++)
    {
        app_ui_btmob_sm_t *p_mobile_link_sm = &p_app_ui_ctx->mobile_sm[idx];
        bool is_idle = !app_ui_btmob_sm_is_hold_run_permission(p_mobile_link_sm) &&
                       !p_mobile_link_sm->peer_share_info.is_busy;

        bool is_disconnected = !bts_bt_if_is_dev_link_connected(&p_mobile_link_sm->current_addr) &&
                               !bts_ibrt_conn_is_ibrt_connected(&p_mobile_link_sm->current_addr) &&
                               !app_dev_mgr_check_lea_connected_by_addr(&p_mobile_link_sm->current_addr);

        LOG_I("Link %d: idle=%d, disconnected=%d", idx, is_idle, is_disconnected);

        if (is_idle && is_disconnected)
        {
            // Reset and assign new address
            LOG_D("Reset and assign new address:Reusing link %d", idx);

            // Record the old address and prepare to replace it with the new one
            bt_bdaddr_t old_addr;
            memcpy(&old_addr, &p_mobile_link_sm->current_addr, sizeof(bt_bdaddr_t));

            // Reset and update the link information
            app_ui_btmob_sm_reset_link_info(p_mobile_link_sm);
            memcpy(&p_mobile_link_sm->current_addr, mobile_addr, sizeof(bt_bdaddr_t));
            app_ui_copy_bt_address(&p_mobile_link_sm->destroy_device_info.destroyed_device_addr, &old_addr);
            p_mobile_link_sm->is_valid = true;

            // Update the shared information
            memcpy(&p_mobile_link_sm->peer_share_info.addr, mobile_addr, sizeof(bt_bdaddr_t));
            p_mobile_link_sm->peer_share_info.link_id = MOBILE_LINK_ID_INVALID;

            LOG_I("Old addr: %02x:%02x:*:*:*:%02x -> New addr: %02x:%02x:*:*:*:%02x",
                  old_addr.address[0], old_addr.address[1], old_addr.address[5],
                  mobile_addr->address[0], mobile_addr->address[1], mobile_addr->address[5]);

            return p_mobile_link_sm;
        }
    }

    return NULL;
}

/**
 * Create or reuse the mobile link state machine based on the address
 */
static app_ui_btmob_sm_t *app_ui_make_mobile_link_sm_by_addr(const bt_bdaddr_t *mobile_addr)
{
    LOG_I("Make new btmob sm addr: %02x:%02x:*:*:*:%02x",
          mobile_addr->address[0], mobile_addr->address[1], mobile_addr->address[5]);

    // Step 1: Check if there are already exist The mobile-sm corresponding to the address
    app_ui_btmob_sm_t * p_mobile_link_sm = app_ui_find_local_link_info_by_addr(mobile_addr);
    if (p_mobile_link_sm)
    {
        LOG_D("The mobile-sm of this addr is exist alredy, no need make again");
        goto find_mobile_sm;
    }

    // Step 2: Check if there are any completely free links available for use
    p_mobile_link_sm = app_ui_find_unused_mobile_link_sm();
    if (p_mobile_link_sm)
    {
        LOG_D("Using a new idle link");
        app_ui_btmob_sm_reset_link_info(p_mobile_link_sm);
        p_mobile_link_sm->is_valid = true;
        memcpy(&p_mobile_link_sm->current_addr, mobile_addr, sizeof(bt_bdaddr_t));
        goto find_mobile_sm;
    }

    // Step 3: If there is no completely idle one, try to reuse the disconnected connection
    p_mobile_link_sm = app_ui_find_reusable_mobile_link_sm(mobile_addr);
    if (p_mobile_link_sm)
    {
        LOG_D("Successfully reused a disconnected link");
        goto find_mobile_sm;
    }

    // Step 4: If no available link is found, return failure
    LOG_D("Failed to make mob_sm, input addr: %02x:%02x:*:*:*:%02x",
          mobile_addr->address[0], mobile_addr->address[1], mobile_addr->address[5]);
    RUNTIME_ASSERT(0, "Mobile link out of resource");

find_mobile_sm:
    app_ui_show_local_link_info();
    return p_mobile_link_sm;
}

static void app_ui_event_run_scheduling(app_ui_btmob_sm_t *p_mobile_link_sm,
                                          ibrt_ui_share_link_info *p_peer_link_info,
                                          ibrt_ui_share_link_info *p_rsp_local_share_info,
                                          bool *peer_pagescan_ongoing)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    auto cfg = app_ui_get_config();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    POSSIBLY_UNUSED bool is_local_ibrt_connected    = bts_ibrt_conn_is_ibrt_connected(&p_mobile_link_sm->current_addr);
    bool is_local_mobile_connected  = bts_bt_if_is_dev_link_connected(&p_mobile_link_sm->current_addr);
    bool is_local_mobile_connecting  = bts_bt_if_is_dev_link_connecting(&p_mobile_link_sm->current_addr);
    bool is_local_link_busy         = p_mobile_link_sm->hold_run_permission;
    bool is_peer_ibrt_connected     = p_peer_link_info->ibrt_link_status;
    bool is_peer_mobile_connected   = p_peer_link_info->mobile_link_status;
    POSSIBLY_UNUSED bool is_peer_link_busy          = p_peer_link_info->is_busy;
    bud_box_state local_box_state   = app_ui_get_local_box_state();
    bud_box_state peer_box_state    = app_ui_get_peer_box_state();
    bt_ui_role_t tws_role          = bts_core_get_ui_role();
    LOG_I("app_ui:Ex_If peer trigger evt = %s",\
        app_ui_event_to_string((app_ui_evt_t)p_peer_link_info->box_event));
    LOG_I("app_ui:Ex_If L req %s,P req %s",\
        app_ui_req_type_to_string(p_mobile_link_sm->local_req_hdr.req_type),\
        app_ui_req_type_to_string(p_peer_link_info->req_hdr.req_type));
    LOG_I("app_ui:Ex_If(%d) L ibrt:%d mob:%d,%d busy:%d",p_mobile_link_sm->link_id,\
        is_local_ibrt_connected,is_local_mobile_connecting,is_local_mobile_connected,is_local_link_busy);
    LOG_I("app_ui:Ex_If(%d) P ibrt:%d mob:%d busy:%d",p_peer_link_info->link_id,\
        is_peer_ibrt_connected, is_peer_mobile_connected, is_peer_link_busy);

    p_rsp_local_share_info->exchangeinfo_ongoing = (p_mobile_link_sm->local_req_hdr.req_type != REQ_NONE);

    if ((local_box_state == IBRT_IN_BOX_CLOSED || p_app_ui_ctx->tran_trigger_evt == APP_UI_EV_CASE_CLOSE)//local box closed
        && (peer_box_state == IBRT_OUT_BOX || peer_box_state == IBRT_OUT_BOX_WEARED))//peer out of box
    {
        LOG_I("app_ui:local closed, peer out of box, let peer run");
        p_rsp_local_share_info->req_hdr.rsp_type = is_local_link_busy ? RSP_LOCAL_RUN_DEFER: RSP_LOCAL_RUN;
    }
    else if (p_peer_link_info->req_hdr.req_type == REQ_LOCAL_RUN)
    {
        p_rsp_local_share_info->req_hdr.rsp_type = is_local_link_busy ? RSP_LOCAL_RUN_DEFER: RSP_LOCAL_RUN;
    }
    else
    {
        // only if ibrt haven't established will come here. the remaining work is start
        // ibrt, so give run permission to which side connected mobile
        if (is_peer_mobile_connected)
        {
            p_rsp_local_share_info->req_hdr.rsp_type = is_local_link_busy ? RSP_LOCAL_RUN_DEFER : RSP_LOCAL_RUN;
        }
        else if(is_peer_ibrt_connected)
        {
            // this link haven't add into group in both sides,notifying ?
            p_rsp_local_share_info->req_hdr.rsp_type = is_local_link_busy ? RSP_PEER_RUN : RSP_LOCAL_RUN;
        }
        else if (is_local_mobile_connected || is_local_mobile_connecting)
        {
            p_rsp_local_share_info->req_hdr.rsp_type = RSP_PEER_RUN;
        }
        else if (is_local_link_busy)
        {
            p_rsp_local_share_info->req_hdr.rsp_type = RSP_PEER_RUN;
        }
        else
        {
            if (tws_role == BT_IBRT_MASTER)
            {
                p_rsp_local_share_info->req_hdr.rsp_type = RSP_PEER_RUN;
            }
            else
            {
                p_rsp_local_share_info->req_hdr.rsp_type = RSP_LOCAL_RUN;
            }
        }
    }

    //keep the Atomicity of peer_event_Processing
    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        LOG_I("check if already exist peer_event");
        if (p_app_ui_ctx->mobile_sm[idx].peer_event_state != PEER_IDLE)
        {
            LOG_I("link:%d is_do_exchange_start_peer_process,other_link_should_local_run", idx);
            p_rsp_local_share_info->req_hdr.rsp_type = RSP_LOCAL_RUN;
            break;
        }
    }

    if ((app_ui_evt_t)p_peer_link_info->box_event == APP_UI_EV_DESTROY_DEVICE)
    {
        p_rsp_local_share_info->req_hdr.rsp_type = RSP_LOCAL_RUN;
    }

    if ( p_rsp_local_share_info->req_hdr.rsp_type == RSP_LOCAL_RUN )
    {
        LOG_I("app_ui:Ex_If set P run, try to set P busy");
        /*Get peer reconn reason and times*/
        if (tws_role == BT_IBRT_SLAVE)
        {
            if (p_peer_link_info->box_event != APP_UI_EV_CASE_CLOSE)
            {
                p_mobile_link_sm->peer_try_reconnect_times = p_peer_link_info->mobile_reconnect_times;
                p_mobile_link_sm->peer_try_reconnect_max_times = p_peer_link_info->max_try_reconnect_times;
            }

            p_mobile_link_sm->reconnect_type = (app_ui_reconn_type_t)p_peer_link_info->reconnect_type;
            p_mobile_link_sm->peer_continue_run_max_times  = p_peer_link_info->continue_run_max_times;
            p_mobile_link_sm->peer_continue_run_try_times  = p_peer_link_info->continue_run_try_times;
            p_mobile_link_sm->peer_continue_try_type       = (app_ui_stream_stop_continue_reconn_t)p_peer_link_info->continue_try_type;
        }
        else if (p_peer_link_info->box_event == APP_UI_EV_CASE_OPEN)
        {
            p_mobile_link_sm->peer_try_reconnect_times = 0;
            p_mobile_link_sm->peer_try_reconnect_max_times = cfg->open_reconnect_mobile_max_times;
            p_mobile_link_sm->reconnect_type = APP_UI_MOBILE_OPEN_BOX_RECONNCET;
        }
        app_ui_set_peer_side_link_busy(p_mobile_link_sm, p_peer_link_info);
    }
    else if ( p_rsp_local_share_info->req_hdr.rsp_type == RSP_PEER_RUN )
    {
        LOG_I("app_ui:Ex_If set L run, try to set L busy");
        //if help peer run should kown peer max and curr times
        if (p_peer_link_info->box_event == APP_UI_EV_MOBILE_RECONNECT)
        {
            p_mobile_link_sm->max_try_reconnect_times = p_peer_link_info->max_try_reconnect_times;
            p_mobile_link_sm->mobile_try_reconnect_times = p_peer_link_info->mobile_reconnect_times;
        }
        app_ui_set_local_side_link_busy(p_peer_link_info, p_mobile_link_sm);
    }
    else
    {
        LOG_I("app_ui:Ex_If P run later, do nothing");
    }
    LOG_I("app_ui:Ex_If link_status :L=%d,P=%d",p_mobile_link_sm->hold_run_permission,p_peer_link_info->is_busy);

    app_ui_fill_local_link_info(p_rsp_local_share_info,p_mobile_link_sm,p_peer_link_info);
}

static void app_ui_create_mobile_link_mapping(const ibrt_ui_share_link_info peer_links_info[],
                                              uint8_t peer_mapping_tbl[])
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    const ibrt_ui_share_link_info *p_peer_link_info = NULL;
    uint8_t null_addr[BTIF_BD_ADDR_SIZE] = {0};
    uint8_t L_Match[BT_DEVICE_NUM] ;

    memset(L_Match, 0xFF, sizeof(L_Match));
    // create map table
    for (int i = 0; i < support_max_remote_link; ++i)
    {
        for (uint8_t j = 0; j < support_max_remote_link; ++j)
        {
            if (memcmp((uint8_t*)&peer_links_info[j].addr.address[0],
                    null_addr, sizeof(bt_bdaddr_t)) == 0)
            {
                continue;
            }

            if (memcmp((uint8_t*)&p_app_ui_ctx->mobile_sm[i].current_addr.address[0],
                (uint8_t*)&peer_links_info[j].addr.address[0],BD_ADDR_LEN) == 0)
            {
                L_Match[i] = j;
                peer_mapping_tbl[j] = i;
                break;
            }
        }
    }

    for (int i = 0; i < support_max_remote_link; ++i)
    {
        uint8_t j = 0;

        p_peer_link_info  = &peer_links_info[i];
        if(!app_ui_find_local_link_info_by_addr(&p_peer_link_info->addr))
        {
            while (peer_mapping_tbl[i] == 0xFF)
            {
                if (L_Match[j] == 0xFF)
                {
                    peer_mapping_tbl[i] = j;
                    L_Match[j] = i;
                    break;
                }
                ++j;
            }
        }
    }
}

static void ibrt_mgr_sync_mobile_sm_when_exchange_info(app_ui_link_info_pkt *peer_mgr_info_pkt)
{
    mgr_ctxt_t* ctx = app_ui_info_ctx();
    uint8_t max_link = app_ibrt_conn_support_max_mobile_dev();
    uint8_t null_addr[BD_ADDR_LEN] = {0};
    for (int i = 0; i < max_link; i++) {
        app_ui_btmob_sm_t *mobsm = &ctx->mobile_sm[i];
        if (!mobsm->is_valid) {
            continue;
        }
        bt_bdaddr_t *local_addr = &mobsm->current_addr;
        bool find_in_peer = false;
        for (int j = 0; j < max_link; j++) {
            ibrt_ui_share_link_info *p_peer_link_info = &peer_mgr_info_pkt->link_info.share_link_info[j];
            bt_bdaddr_t *peer_addr = &p_peer_link_info->addr;
            if (!memcmp((uint8_t *)peer_addr, null_addr, BD_ADDR_LEN)) {
                LOG_D("warning line %d, all zero addr", __LINE__);
                continue;
            }
            if (!memcmp((uint8_t *)local_addr, (uint8_t *)peer_addr, BD_ADDR_LEN)) {
                find_in_peer = true;
                break;
            }
        }
        if (!find_in_peer) {
            bool idle_1 = !app_ui_btmob_sm_is_hold_run_permission(mobsm);
            bool idle_2 = !mobsm->peer_share_info.is_busy;
            bool mobe_link = bts_bt_if_is_dev_link_connected(&mobsm->current_addr);
            bool ibrt_link = bts_ibrt_conn_is_ibrt_connected(&mobsm->current_addr);
            LOG_I("IDLE=%d, %d; mobile=%d; ibrt=%d", idle_1, idle_2, mobe_link, ibrt_link);
            if (idle_1 && idle_2 && !mobe_link && !ibrt_link) {
                app_ui_btmob_sm_destroy(mobsm);
            }
        }
    }
}

bool app_ui_is_device_in_destroyng_state(const bt_bdaddr_t *mobile_addr)
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();

    for(uint8_t idx = 0; idx < support_max_remote_link; idx++)
    {
        app_ui_btmob_sm_t* p_mobile_link_sm = &p_app_ui_ctx->mobile_sm[idx];
        if (app_ui_is_valid_address(&p_mobile_link_sm->destroy_device_info.destroyed_device_addr) &&
            app_ui_is_same_bt_address(&p_mobile_link_sm->destroy_device_info.destroyed_device_addr, mobile_addr))
        {
            if (app_ui_is_destroying_bt_device(p_mobile_link_sm))
            {
                return true;
            }

            return false;
        }
    }

    return false;
}

static bool app_ui_bothside_link_busy_status_ambiguous(app_ui_link_info_pkt *peer_mgr_info_pkt, ibrt_ui_share_link_info rsp_local_share_info[])
{
    ibrt_ui_share_link_info *p_peer_link_info = NULL;
    app_ui_btmob_sm_t *p_mobile_link_sm = NULL;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    ibrt_mgr_sync_mobile_sm_when_exchange_info(peer_mgr_info_pkt);

    for (int i = 0; i < support_max_remote_link; ++i)
    {
        p_peer_link_info = &peer_mgr_info_pkt->link_info.share_link_info[i];

        if (!app_ui_is_valid_address(&p_peer_link_info->addr) || p_peer_link_info->req_hdr.req_type == REQ_NONE)
        {
            continue;
        }

        p_mobile_link_sm = app_ui_find_local_link_info_by_addr(&p_peer_link_info->addr);

        if (p_mobile_link_sm == NULL)
        {
            if (app_ui_is_device_in_destroyng_state(&p_peer_link_info->addr))
            {
                continue;
            }
            else
            {
                p_mobile_link_sm = app_ui_make_mobile_link_sm_by_addr(&p_peer_link_info->addr);
            }

        }

        if ((p_peer_link_info->is_busy != p_mobile_link_sm->peer_share_info.is_busy)
            || (p_mobile_link_sm->notify_type != REQ_NONE)
            || ((p_peer_link_info->peer_busy_status == true) && (p_mobile_link_sm->hold_run_permission == false)))
        {
            LOG_I("app_ui:L(%d) busy status, L:%d, P:%d", p_mobile_link_sm->link_id,
                p_mobile_link_sm->hold_run_permission, p_mobile_link_sm->peer_share_info.is_busy);
            LOG_I("app_ui:P(%d) busy status %d,%d", p_peer_link_info->link_id,
                p_peer_link_info->is_busy,p_peer_link_info->peer_busy_status);
            LOG_I("app_ui:L notify type: %d", p_mobile_link_sm->notify_type);
            rsp_local_share_info[i].req_hdr.rsp_type = RSP_RESTART;
            app_ui_fill_local_link_info(&rsp_local_share_info[i],p_mobile_link_sm,p_peer_link_info);
            return true;
        }
    }

    return false;
}

bool app_ui_both_sides_do_exchange_info(app_ui_link_info_pkt *peer_mgr_info_pkt, ibrt_ui_share_link_info rsp_local_share_info[])
{
    ibrt_ui_share_link_info *p_peer_link_info = NULL;
    app_ui_btmob_sm_t *p_mobile_link_sm = NULL;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    bt_ui_role_t ui_role = bts_core_get_ui_role();

    for (int i = 0; i < support_max_remote_link; ++i)
    {
        p_peer_link_info = &peer_mgr_info_pkt->link_info.share_link_info[i];
        if (p_peer_link_info->req_hdr.req_type == REQ_NONE || !app_ui_is_valid_address(&p_peer_link_info->addr))
        {
            continue;
        }

        p_mobile_link_sm = app_ui_find_local_link_info_by_addr(&p_peer_link_info->addr);
        RUNTIME_ASSERT(p_mobile_link_sm, "app_ui:Ex_If can not find local mobile sm!");

        if ((p_mobile_link_sm->local_req_hdr.req_type != REQ_NONE)
            || (!p_mobile_link_sm->exchangeinfo_req && p_mobile_link_sm->peer_share_info.exchangeinfo_ongoing))
        {
            LOG_I("app_ui:check both do Ex_if(%d),L req: %d, got_exif: %d, peer_exif: %d",
                i,p_mobile_link_sm->local_req_hdr.req_type, p_mobile_link_sm->exchangeinfo_req,
                p_mobile_link_sm->peer_share_info.exchangeinfo_ongoing);
            if (ui_role == BT_IBRT_MASTER)
            {
                rsp_local_share_info[i].req_hdr.rsp_type = RSP_RESTART;
                app_ui_fill_local_link_info(&rsp_local_share_info[i],p_mobile_link_sm,p_peer_link_info);
                return true;
            }
        }
    }

    return false;
}

void static app_ui_set_exchange_info_request_status(bool status)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int i = 0; i < support_max_remote_link; i++)
    {
        if (p_app_ui_ctx->mobile_sm[i].is_valid)
        {
            p_app_ui_ctx->mobile_sm[i].exchangeinfo_req = status;
        }
    }
}

bool app_ui_is_addr_null(bt_bdaddr_t *addr)
{
    uint8_t null_addr[BTIF_BD_ADDR_SIZE] = {0};

    return (memcmp(addr, null_addr, sizeof(bt_bdaddr_t)) == 0);
}

void app_ui_exchange_run_event_strategy_cb_handler(uint16_t rsp_req,
                                                   app_ui_link_info_pkt *peer_mgr_info_pkt,
                                                   ibrt_ui_share_link_info rsp_local_share_info[])
{
    app_ui_link_info_pkt rsp_local_info_pkt;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    ibrt_ui_share_link_info *p_peer_link_info  = NULL;
    app_ui_btmob_sm_t *p_mobile_link_sm  = NULL;
    rsp_local_info_pkt.header.type          = APP_UI_EVENT_EXCHANGE_LINK_INFO;
    rsp_local_info_pkt.status               = EXCHANGE_INFO_SUCCESS;
    bool peer_pagescan_ongoing              = false;

    LOG_I("app_ui:Ex_If cb (retry_cnt=%d)", peer_mgr_info_pkt->restart_cnt);

    if (peer_mgr_info_pkt->restart_cnt <= 20)
    {
        if (app_ui_bothside_link_busy_status_ambiguous(peer_mgr_info_pkt, rsp_local_share_info))
        {
            LOG_I("app_ui:ambiguous trigger restart");
            goto rsp_run_strategy;
        }
        if (app_ui_both_sides_do_exchange_info(peer_mgr_info_pkt, rsp_local_share_info))
        {
            LOG_I("app_ui:bothside exchange_info trigger restart");
            goto rsp_run_strategy;
        }
    }
    else
    {
        LOG_D("app_ui:please check status, anyway continue exchange info");
    }

    for (int i = 0; i < support_max_remote_link; ++i)
    {
        p_peer_link_info = &peer_mgr_info_pkt->link_info.share_link_info[i];

        if (!app_ui_is_valid_address(&p_peer_link_info->addr) || p_peer_link_info->req_hdr.req_type == REQ_NONE)
        {
            LOG_D("app_ui:Ex_If peer(idx:%d) is null/req none, continue",i);
            continue ;
        }
        p_mobile_link_sm = app_ui_find_local_link_info_by_addr(&p_peer_link_info->addr);
        RUNTIME_ASSERT(p_mobile_link_sm, "app_ui:Ex_If can not find local mobile sm!");
        if (p_mobile_link_sm->hold_run_permission && p_peer_link_info->is_busy)
        {
            RUNTIME_ASSERT(0,"app_ui:Ex_If both side busy link id %d!",p_mobile_link_sm->link_id);
        }

        memcpy((uint8_t *)&p_mobile_link_sm->peer_share_info, p_peer_link_info, sizeof(ibrt_ui_share_link_info));
        p_peer_link_info = &p_mobile_link_sm->peer_share_info;

        app_ui_event_run_scheduling(p_mobile_link_sm, p_peer_link_info, &rsp_local_share_info[i], &peer_pagescan_ongoing);
    }

rsp_run_strategy:
    app_ui_set_exchange_info_request_status(true);
    memcpy((uint8_t*)&rsp_local_info_pkt.link_info.share_link_info[0],\
        (uint8_t*)&rsp_local_share_info[0],sizeof(rsp_local_info_pkt.link_info.share_link_info));
    app_ibrt_conn_exchange_ibrt_mgr_info_rsp(rsp_req,(uint8_t*)&rsp_local_info_pkt,sizeof(app_ui_link_info_pkt));
}

static void app_ui_request_run_strategy_rsp_handler(app_ui_link_info_pkt *rsp_mgr_info_pkt)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    ibrt_ui_req_hdr_t  *p_local_req_hdr       = NULL;
    ibrt_ui_share_link_info *p_rsp_link_share_info = NULL;
    app_ui_btmob_sm_t *p_mobile_link_sm      = NULL;
    POSSIBLY_UNUSED uint8_t local_mobile_idx = 0;

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        p_rsp_link_share_info = &rsp_mgr_info_pkt->link_info.share_link_info[idx];

        if (app_ui_is_addr_null(&p_rsp_link_share_info->addr))
        {
            continue;
        }
        p_mobile_link_sm = app_ui_find_local_link_info_by_addr(&p_rsp_link_share_info->addr);
        /*
         * The previous address could not be found if receive peer side exchange profile.
         * hence use request link id to look for mobile link.
        */
        if(p_mobile_link_sm == NULL)
        {
            p_mobile_link_sm = &p_app_ui_ctx->mobile_sm[p_rsp_link_share_info->req_hdr.req_link_id];
        }
        local_mobile_idx = p_mobile_link_sm->link_id;
        p_local_req_hdr = &p_mobile_link_sm->local_req_hdr;

        if(p_local_req_hdr->req_type == REQ_NONE)
        {
            app_ui_reset_local_link_req_packet(p_local_req_hdr);
            LOG_D("app_ui:Ex_If no need to process %d,%d",
                p_mobile_link_sm->link_id,p_rsp_link_share_info->req_hdr.rsp_type);

            continue;
        }
        if (p_rsp_link_share_info->req_hdr.rsp_type == RSP_RESTART)
        {
            rsp_mgr_info_pkt->status = EXCHANGE_INFO_RESTART;
            app_ui_reset_all_local_links_req_packet();
            app_ui_bt_event_handler((ibrt_conn_evt_header *)rsp_mgr_info_pkt);
            return;
        }
        // update peer information
        memcpy((uint8_t*)&p_mobile_link_sm->peer_share_info,(uint8_t*)p_rsp_link_share_info,sizeof(ibrt_ui_share_link_info));
        if (p_rsp_link_share_info->req_hdr.rsp_type == RSP_LOCAL_RUN)
        {
            p_mobile_link_sm->peer_share_info.is_busy = p_rsp_link_share_info->is_busy;
            app_ui_set_local_side_link_busy(p_rsp_link_share_info, p_mobile_link_sm);
            LOG_I("app_ui:Ex_If link(%d) L run addr: %02x:%02x:*:*:*:%02x",
                local_mobile_idx, p_mobile_link_sm->current_addr.address[0],
                p_mobile_link_sm->current_addr.address[1], p_mobile_link_sm->current_addr.address[5]);
        }
        else if ((p_rsp_link_share_info->req_hdr.rsp_type == RSP_PEER_RUN)
            || (p_rsp_link_share_info->req_hdr.rsp_type == RSP_LOCAL_RUN_DEFER))
        {
            LOG_I("app_ui:Ex_If link(%d) P run set P busy",local_mobile_idx);
            app_ui_set_peer_side_link_busy(p_mobile_link_sm,&p_mobile_link_sm->peer_share_info);

            if (p_rsp_link_share_info->req_hdr.rsp_type == RSP_PEER_RUN && p_mobile_link_sm->peer_event_state == PEER_IDLE)
            {
                app_ui_bt_device_set_peer_event_state(p_mobile_link_sm, PEER_INTERMEDIATE_SENT);
            }
        }

        LOG_I("app_ui:Ex_If link(%d) busy: L=%d, P=%d",local_mobile_idx,
            app_ui_btmob_sm_is_hold_run_permission(p_mobile_link_sm),p_mobile_link_sm->peer_share_info.is_busy);
        app_ui_reset_local_link_req_packet(p_local_req_hdr);
    }
    app_ui_bt_event_handler((ibrt_conn_evt_header *)rsp_mgr_info_pkt);
}

static void app_ui_exchange_info_rsp_handler(app_ui_link_info_pkt *rsp_peer_info_pkt)
{
    LOG_I("app_ui:Ex_info rsp type 0x%x",rsp_peer_info_pkt->header.type);
    DUMP8_I(rsp_peer_info_pkt,sizeof(app_ui_link_info_pkt));
    app_ui_request_run_strategy_rsp_handler(rsp_peer_info_pkt);
    return;
}


void app_ui_accept_peer_event_and_help_run(ibrt_ui_share_link_info request_result[])
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_btmob_sm_t *p_btmob_sm = NULL;
    app_ui_event_pkt rcv_peer_evt_pkt;
    app_ui_event_t peer_req_event = { APP_UI_EV_NONE, };
    bool need_help_run = false;

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        if (request_result[idx].req_hdr.rsp_type == RSP_PEER_RUN)
        {
            p_btmob_sm = app_ui_find_local_link_info_by_addr(&request_result[idx].addr);

            if (p_btmob_sm->peer_event_state == PEER_IDLE)
            {
                LOG_I("[%s] [link:%d] recv peer_event set peer_state", __func__, p_btmob_sm->link_id);
                app_ui_bt_device_set_peer_event_state(p_btmob_sm, PEER_INTERMEDIATE_RECEIVED);
            }

            peer_req_event.event = app_ui_local_evt_convert_to_peer_evt((app_ui_evt_t)p_btmob_sm->peer_share_info.box_event);
            peer_req_event.mask |= CO_BIT_MASK(p_btmob_sm->link_id);
            need_help_run = true;
        }
    }

    if (need_help_run)
    {
        app_ui_mgr_push_box_evt_into_queue(&peer_req_event);
        rcv_peer_evt_pkt.header.type = APP_UI_EVENT_BOX_STATE;
        rcv_peer_evt_pkt.ui_evt = peer_req_event.event;
        rcv_peer_evt_pkt.param_0 = peer_req_event.mask;
        app_ui_notify_ui_event(&rcv_peer_evt_pkt);
    }
}

/*
 * mobile state machine run complete and request run tws state machine.
*/
static void app_ui_send_mobile_run_complete_event(uint16_t link_id,app_ui_evt_t event)
{
    app_ui_mobile_link_pkt mobile_link_evt_pkt;

    mobile_link_evt_pkt.header.type  = APP_UI_MOBILE_SM_RUN_COMPLETE;
    mobile_link_evt_pkt.link_type    = 0;
    mobile_link_evt_pkt.link_id      = link_id;
    mobile_link_evt_pkt.complete_evt = (uint16_t)event;

    app_ui_notify_ui_event((app_ui_evt_pkt *)&mobile_link_evt_pkt);
}

static int app_ui_bt_mobile_device_count(void)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    int count = 0;

    for (int i = 0; i < support_max_remote_link; i ++)
    {
        if (p_app_ui_ctx->mobile_sm[i].is_valid)
        {
            count ++;
        }
    }
    LOG_D("app_ui:count=%d", count);
    return count;
}

static bool app_ui_is_all_bt_link_evt_complete()
{
    auto *ctx = app_ui_info_ctx();
    uint8_t maxIndex = app_ibrt_conn_support_max_mobile_dev();

    for (uint8_t i = 0; i < maxIndex; i++) {

        if (!ctx->mobile_sm[i].is_valid) {
            continue;
        }

        bool idle = app_ui_btmob_sm_is_idle(&ctx->mobile_sm[i]);
        bool empty = app_ui_queue_empty(&ctx->mobile_sm[i].link_evt_que);

        if (!idle || !empty) {
            LOG_I("app_ui:link(%d) is busy, idle=%d, q_empty=%d", i, idle, empty);
            return false;
        }
    }

    return true;
}

static bool app_ui_is_all_bt_link_not_in_peer_process()
{
    auto *ctx = app_ui_info_ctx();
    uint8_t maxIndex = app_ibrt_conn_support_max_mobile_dev();

    for (uint8_t i = 0; i < maxIndex; i++)
    {

        if (!ctx->mobile_sm[i].is_valid)
        {
            continue;
        }

        if (ctx->mobile_sm[i].peer_event_state != PEER_IDLE)
        {
            return false;
        }
    }

    return true;
}

bool app_ui_high_priority_event_need_self_run_complete(app_ui_evt_t extra_evt)
{
    auto *ctx = app_ui_info_ctx();
    uint8_t count = app_ui_bt_mobile_device_count();
    uint8_t evt_complete = app_ui_is_all_bt_link_evt_complete();
    LOG_I("app_ui: need_self_run_complete %d %d %d %d", count, extra_evt, ctx->tran_trigger_evt, evt_complete);

    if (count == 0) {
        LOG_D("app_ui:no device, no need wait");
        return false;
    }

    if (extra_evt == ctx->tran_trigger_evt) {
        LOG_D("app_ui:trigge and extra same");
        return false;
    }

    if (evt_complete) {
        LOG_D("app_ui:all link execute complete");
        return false;
    }

    switch (ctx->tran_trigger_evt) {
        case APP_UI_EV_DESTROY_DEVICE:
        case APP_UI_EV_DELETE_RECORD:
        case APP_UI_EV_TWS_PAIRING:
        case APP_UI_EV_FREE_MAN_MODE:
        case APP_UI_EV_CASE_CLOSE:
        case APP_UI_EV_KEEP_ONLY_MOB_LINK:
        case APP_UI_EV_ALL_DISCONNECT_SIG:
        case APP_UI_EV_ALL_BT_DISCONNECT_SIG:
        case APP_UI_EV_SYS_SHUTDOWN:
        case APP_UI_EV_EXIT_EARBUD_MODE:
            LOG_D("app_ui:high evt and not same");
            return true;
        default:
            break;
    }

    return false;
}

bool app_ui_notify_peer_to_destroy_device(const bt_bdaddr_t* addr, bool delete_record)
{
    app_ui_destroy_pkt destroy_pkt;
    memcpy(&destroy_pkt.addr, addr, BTIF_BD_ADDR_SIZE);
    app_ui_btmob_sm_t *p_mobile_link_sm = app_ui_find_local_link_info_by_addr(addr);
    destroy_pkt.delete_record = delete_record;
    if (bts_tws_channel_is_connected())
    {
        app_ui_set_destroy_state(p_mobile_link_sm, DESTROY_SENDING);
        app_ibrt_conn_destroy_device((uint8_t *)&destroy_pkt, sizeof(app_ui_destroy_pkt));
        return true;
    }
    return false;
}

bool app_ui_remove_bt_device(const bt_bdaddr_t *del_nv_addr, bool need_delete_nv)
{
    uint8_t link_id = MOBILE_LINK_ID_INVALID;
    app_ui_btmob_sm_t *p_mobile_sm = NULL;
    app_ui_event_t destroy_device{APP_UI_EV_NONE,};
    app_ui_ibrt_pkt destroy_device_pkt;

    if (del_nv_addr == NULL)
    {
        LOG_D("app_ui:input addr is nullptr");
        return false;
    }

    p_mobile_sm = app_ui_find_local_link_info_by_addr(del_nv_addr);

    if (p_mobile_sm == NULL)
    {
        LOG_D("app_ui:cann't find corresponding mobile_sm");
        return false;
    }

    if (app_ui_is_destroying_bt_device(p_mobile_sm))
    {
        LOG_I("app_ui:already start destroy");
        return false;
    }

    app_ui_set_destroy_state(p_mobile_sm, DESTROY_PROCESSING);
    link_id = app_ui_get_link_id_by_mobile_addr(del_nv_addr);
    destroy_device.event = need_delete_nv ? APP_UI_EV_DELETE_RECORD : APP_UI_EV_DESTROY_DEVICE;
    destroy_device.mask = 0;
    destroy_device.mask |= (1 << link_id);
    app_ui_mgr_push_box_evt_into_queue(&destroy_device);

    destroy_device_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    destroy_device_pkt.ibrt_evt = need_delete_nv ? APP_UI_EV_DELETE_RECORD : APP_UI_EV_DESTROY_DEVICE;
    destroy_device_pkt.link_id = link_id;
    app_ui_notify_ui_event((app_ui_evt_pkt *)&destroy_device_pkt);

    return true;
}

static result_t app_ui_find_mobile_reconnect_event_by_link(void* ctx, void* data,uint8_t link_id)
{
    app_ui_event_t *cached_event = (app_ui_event_t*)data;

    if ((cached_event->mask == 0 || (cached_event->mask & (1 << link_id))) && (cached_event->event == APP_UI_EV_MOBILE_RECONNECT))
    {
        return RET_OK;
    }
    else
    {
        return RET_FAIL;
    }
}


bool app_ui_record_page_params(app_ui_btmob_sm_t *device)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();

    if (!device || device->is_valid == false)
    {
        return false;
    }

    if (device->continue_try_type != APP_UI_STREAM_STOP_CONTINUE_INVAILD)
    {
        if (APP_UI_STREAM_STOP_CONTINUE_BY_OTHER_BOX == device->continue_try_type)
        {
            device->continue_run_try_times = device->mobile_try_reconnect_times;
            LOG_I("[link:%d] continue_times_update:%d",device->link_id,device->continue_run_try_times);
        }
        else
        {
            LOG_I("[link:%d] continue_times_seted:%d",device->link_id,device->continue_run_try_times);
        }
    }
    else
    {
        switch (device->active_evt)
        {
            case APP_UI_EV_CASE_OPEN:
            case APP_UI_EV_PEER_CASE_OPEN:
            {
                device->continue_try_type = APP_UI_STREAM_STOP_CONTINUE_BY_OPEN_BOX;
                break;
            }
            case APP_UI_EV_MOBILE_RECONNECT:
            case APP_UI_EV_PEER_MOBILE_RECONNECT:
            {
                device->continue_run_max_times = device->max_try_reconnect_times;
                device->continue_run_try_times = device->mobile_try_reconnect_times;
                device->continue_try_type = APP_UI_STREAM_STOP_CONTINUE_BY_OTHER_BOX;
                break;
            }
            case APP_UI_EV_UNDOCK:
            case APP_UI_EV_WEAR_UP:
            case APP_UI_EV_PEER_WEAR_UP:
            case APP_UI_EV_PEER_UNDOCK:
            {
                device->continue_try_type = APP_UI_STREAM_STOP_CONTINUE_BY_UNDOCK_BOX;
                break;
            }
            case APP_UI_EV_NONE:
            {
                if (osTimerIsRunning(device->reconnect_delay_timer_id))
                {
                    device->continue_run_max_times = device->max_try_reconnect_times;
                    device->continue_run_try_times = device->mobile_try_reconnect_times;
                    device->continue_try_type = APP_UI_STREAM_STOP_CONTINUE_BY_OTHER_BOX;
                }
                else if (app_ui_queue_find_data_ext_by_link(&p_app_ui_ctx->box_evt_que, app_ui_find_mobile_reconnect_event_by_link, NULL,device->link_id))
                {
                    LOG_I("exist mobile_reconnect in box_queue");
                    device->continue_run_max_times = device->max_try_reconnect_times;
                    device->continue_run_try_times = device->mobile_try_reconnect_times;
                    device->continue_try_type = APP_UI_STREAM_STOP_CONTINUE_BY_OTHER_BOX;
                }
                break;
            }
            case APP_UI_EV_AUTO_CONNECT_SIG:
            {
                device->continue_run_max_times = 1;
                device->continue_run_try_times = 0;
                break;
            }
            default:
            {
                device->continue_run_max_times = 0;
                device->continue_run_try_times = 0;
                device->continue_try_type = APP_UI_STREAM_STOP_CONTINUE_BY_OTHER_BOX;
                break;
            }
        }
    }
    LOG_I("[link:%d]",device->link_id);
    LOG_I("%s active:%s max:%d curr:%d continue_try_type:%d continue:%d",__func__,app_ui_event_to_string(device->active_evt),device->max_try_reconnect_times,device->mobile_try_reconnect_times,device->continue_try_type,device->continue_run_try_times);
    return true;
}

void app_ui_cancel_page_bt_device(const bt_bdaddr_t *mobile_addr)
{
    auto cfg = app_ui_get_config();
    app_ui_btmob_sm_t *p_mobile_sm = app_ui_find_local_link_info_by_addr(mobile_addr);
    app_ui_ibrt_pkt cancel_pkt;
    cancel_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    cancel_pkt.ibrt_evt = APP_UI_EV_MOBILE_CANCEL;

    if (!p_mobile_sm)
    {
        return;
    }

    if (p_mobile_sm->is_valid)
    {
        if (bts_bt_conn_is_dev_connecting(mobile_addr))
        {
            cancel_pkt.link_id = p_mobile_sm->link_id;
            app_ui_notify_ui_event((app_ui_evt_pkt *)&cancel_pkt);
        }

        LOG_I("[link:%d] active_event:%d open_cfg:%d",p_mobile_sm->link_id,p_mobile_sm->active_evt,cfg->open_reconnect_mobile_max_times);
        app_ui_btmob_sm_terminate_reconnect(p_mobile_sm);
    }
}

bool app_ui_destroy_device(const bt_bdaddr_t *del_nv_addr, bool need_delete_nv)
{
    uint8_t link_id = MOBILE_LINK_ID_INVALID;
    app_ui_btmob_sm_t *p_mobile_sm = NULL;
    app_ui_event_t destroy_device{APP_UI_EV_NONE,};
    app_ui_ibrt_pkt destroy_device_pkt;

    if (del_nv_addr == NULL) {
        LOG_D("app_ui:input addr is nullptr");
        return false;
    }

    p_mobile_sm = app_ui_find_local_link_info_by_addr(del_nv_addr);

    if (p_mobile_sm == NULL) {
        LOG_D("app_ui:cann't find corresponding mobile_sm");
        return false;
    }

    if (app_ui_is_destroying_bt_device(p_mobile_sm)) {
        LOG_I("app_ui:already start destroy");
        return false;
    }

    app_ui_set_destroy_state(p_mobile_sm, DESTROY_PROCESSING);
    app_ui_cancel_page_bt_device(&p_mobile_sm->current_addr);
    link_id = app_ui_get_link_id_by_mobile_addr(del_nv_addr);

#if BLE_AUDIO_ENABLED
    ble_bdaddr_t ble_addr;
    ble_addr.addr_type =0;
    memcpy(ble_addr.addr, del_nv_addr->address, 6);
    bt_exec_async_1(false, bes_ble_gap_disconnect_by_addr,
        bt_alloc_param(&ble_addr));
#endif

    destroy_device.event = need_delete_nv ? APP_UI_EV_DELETE_RECORD : APP_UI_EV_DESTROY_DEVICE;
    destroy_device.mask = 0;
    destroy_device.mask |= (1 << link_id);
    app_ui_mgr_push_box_evt_into_queue(&destroy_device);

    destroy_device_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    destroy_device_pkt.ibrt_evt = need_delete_nv ? APP_UI_EV_DELETE_RECORD : APP_UI_EV_DESTROY_DEVICE;
    destroy_device_pkt.link_id = link_id;
    app_ui_notify_ui_event((app_ui_evt_pkt *)&destroy_device_pkt);

    return true;
}

static void app_ui_destroy_device_handler(app_ui_destroy_pkt *destroy_pkt)
{
    app_ui_btmob_sm_t *p_device = NULL;
    POSSIBLY_UNUSED uint8_t *p = destroy_pkt->addr.address;

    LOG_D("app_ui:destroy device handle, addr: %02x:%02x:%02x:%02x:%02x:%02x:",
          p[0], p[1], p[2], p[3], p[4], p[5]);

    p_device = app_ui_find_local_link_info_by_addr(&destroy_pkt->addr);
    if (bts_bt_if_is_dev_link_connected(&destroy_pkt->addr))
    {
        app_ui_destroy_device(&destroy_pkt->addr, destroy_pkt->delete_record);
        app_ibrt_conn_destroy_device_rsp(destroy_pkt->rsp_seq, (uint8_t *)destroy_pkt, sizeof(app_ui_destroy_pkt));
        return;
    }

#if BLE_AUDIO_ENABLED
    app_ui_disconnect_the_correspond_le_link((uint8_t *)&destroy_pkt->addr);
#endif

    if (p_device) {
        mgr_ctxt_t *ctx = app_ui_info_ctx();
        app_ui_event_t last_evt = {APP_UI_EV_NONE,};
        bool super_state_is_block = false;
        app_ui_queue_back(&p_device->link_evt_que, &last_evt);
        LOG_I("app_ui:remove mobile link %d, 0x%x", p_device->link_id, last_evt.event);
        if (ctx->super_state == SUPER_STATE_W4_DEVICE && ctx->trans_reason == WAIT_ALL_LINK_IDLE) {
            super_state_is_block = true;
        } else {
            super_state_is_block = false;
        }
        if (((last_evt.event != APP_UI_EV_NONE) && super_state_is_block) || app_ui_is_destroying_bt_device(p_device)) {
            LOG_I("app_ui:this device was destroyed");
            app_ui_send_mobile_run_complete_event(p_device->link_id, last_evt.event);
        }
        app_ui_btmob_sm_destroy(p_device);
    } else {
        LOG_D("app_ui:can't find mobile link when destroy");
    }
    app_ibrt_conn_destroy_device_rsp(destroy_pkt->rsp_seq, (uint8_t *)destroy_pkt, sizeof(app_ui_destroy_pkt));
    if (destroy_pkt->delete_record) {
        bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_DESTROY_DEV, destroy_pkt->addr.address);
    }
}

static void app_ui_destroy_device_rsp_handler(app_ui_destroy_pkt* destroy_pkt)
{
    app_ui_ibrt_pkt destroy_device_success_pkt;
    app_ui_btmob_sm_t* p_device = NULL;
    POSSIBLY_UNUSED uint8_t *p = destroy_pkt->addr.address;

    LOG_D("app_ui:destroy device rsp handle, addr: %02x:%02x:%02x:%02x:%02x:%02x:",
          p[0], p[1], p[2], p[3], p[4], p[5]);

    p_device = app_ui_find_local_link_info_by_addr(&destroy_pkt->addr);

    if (p_device == NULL) {
        LOG_D("can not find the device, please check...");
        return ;
    }

    destroy_device_success_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    if (destroy_pkt->delete_record) {
        destroy_device_success_pkt.ibrt_evt = APP_UI_EV_DELETE_RECORD_SUCCESS;
    } else {
        destroy_device_success_pkt.ibrt_evt = APP_UI_EV_DESTROY_DEVICE_SUCCESS;
    }
    destroy_device_success_pkt.link_id = p_device->link_id;
    app_ui_notify_ui_event((app_ui_evt_pkt*)&destroy_device_success_pkt);
}

void app_ui_destroy_the_other_device(const bt_bdaddr_t *active_addr, bool need_delete_nv)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_btmob_sm_t *device = NULL;

    if (active_addr == NULL)
    {
        return;
    }

    for (int i = 0; i < support_max_remote_link; i++)
    {
        device = &p_app_ui_ctx->mobile_sm[i];
        if (device->is_valid)
        {
            if (memcmp(&device->current_addr, active_addr, sizeof(bt_bdaddr_t)) != 0)
            {
                LOG_D("destroy addr: %02x:%02x:xx:xx:%02x:%02x",
                      device->current_addr.address[0], device->current_addr.address[1],
                      device->current_addr.address[4], device->current_addr.address[5]);
                app_ui_destroy_device(&device->current_addr, need_delete_nv);
                break;
            }
        }
    }
}

bt_status_t app_ui_load_custom_mobile_nv_record(bt_bdaddr_t *remote, uint8_t *count)
{
    //mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    bt_status_t status = BT_STS_FAILED;
    // custom API
    if (0) {

    } else {
        status = app_ibrt_nvrecord_get_mobile_addr(remote, count);
        LOG_I("ibrt_link_mgr:normal nv address %d %02x:%02x:*:*:*:%02x %02x:%02x:*:*:*:%02x", *count,
            remote[BT_DEVICE_ID_1].address[0], remote[BT_DEVICE_ID_1].address[1], remote[BT_DEVICE_ID_1].address[5],
            remote[BT_DEVICE_ID_2].address[0], remote[BT_DEVICE_ID_2].address[1], remote[BT_DEVICE_ID_2].address[5]);
    }
    return status;
}

bool _app_ui_change_support_max_links_ext(multipoint_mode_t mode, const bt_bdaddr_t reserved_addrs[], int reserved_count)
{
    auto ctx = app_ui_info_ctx();
    app_ui_btmob_sm_t *device = NULL;
    app_dev_mgr_ux_change_mode(mode);
    auto addr_is_in_reserved_addrlist = [&](const bt_bdaddr_t *_addr)
    {
        if (!reserved_addrs)
        {
            LOG_I("custom not select device to reserve");
            return false;
        }

        for (int i = 0; i < reserved_count; i++)
        {
            if (memcmp(_addr, &reserved_addrs[i], sizeof(bt_bdaddr_t)) == 0)
            {
                return true;
            }
        }
        return false;
    };

    LOG_I("multipoint_mgr: chang mode request: cur=%d, req=%d", ctx->conn_mode.multipoint_mode, mode);

    if (ctx->multipoint_onchange) {
        LOG_I("multipoint_mgr: change to %d ongoing", ctx->conn_mode.multipoint_mode);
        return false;
    }

    if (mode == ctx->conn_mode.multipoint_mode) {
        return false;
    }

    if (mode < ctx->conn_mode.multipoint_mode)
    {
        int need_free_count = ctx->conn_mode.multipoint_mode - mode;
        int already_free_count = 0;

        if (mode < reserved_count){
            LOG_D("multipoint_mgr:param_chk: reserved_count %d is larger than support %d", reserved_count, mode);
            reserved_count = mode;
        } else {
            need_free_count = ctx->conn_mode.multipoint_mode - reserved_count;
            LOG_D("multipoint_mgr:param_chk: reserved_count %d is less than support %d", reserved_count, mode);
        }

        app_dev_sorted_result_t sorted_result = app_ui_dev_mgr_sort_device_by_priority(true,false);
        for (int i = sorted_result.count - 1; i >= 0; i--)
        {
            device = app_ui_find_local_link_info_by_addr((const bt_bdaddr_t *)&sorted_result.devices[i]->address);
            if (device == NULL)
            {
                continue;
            }
            if (addr_is_in_reserved_addrlist(&device->current_addr))
            {
                continue;
            }
            ctx->multipoint_onchange = true;
            app_ui_destroy_device(&device->current_addr, false);
            already_free_count++;
            if (already_free_count >= need_free_count)
            {
                break;
            }
        }
        ctx->conn_mode.multipoint_mode = mode;
    } else {
        /* try to load device */
        LOG_D("multipoint_mgr: need reload from nv record");
        ctx->conn_mode.multipoint_mode = mode;
        ctx->multipoint_onchange = true;
        app_ui_load_mobile_link_from_nv_ext();
        ctx->multipoint_onchange = false;
    }

    app_ui_conn_mode_flush();

    return true;
}

bool app_ui_change_support_max_links_ext(multipoint_mode_t mode, const bt_bdaddr_t reserved_addrs[], int reserved_count)
{
    if (bts_tws_channel_is_connected() && bts_core_get_ui_role() == BT_IBRT_SLAVE)
    {
        LOG_I("app_ui:only master can change multipoint mode when tws connected");
        return false;
    }
    _app_ui_change_support_max_links_ext(mode, reserved_addrs, reserved_count);
    app_ui_sync_multipoint_mode(mode, reserved_addrs, reserved_count);
    return true;
}

uint8_t app_ui_support_max_links()
{
    return app_ui_info_ctx()->conn_mode.multipoint_mode;
}

void app_ui_load_mobile_link_from_nv_ext(void)
{
    uint8_t null_addr[BTIF_BD_ADDR_SIZE] = {0};
    uint8_t nv_mobile_addr_cnt = 0;
    uint8_t cur_support_max_link = app_ui_support_max_links();
    uint8_t cur_links = app_ui_bt_mobile_device_count();
    uint8_t need_load_cnt = cur_support_max_link - cur_links;
    bt_bdaddr_t remote_addr[BT_DEVICE_NUM] = {{0},};
    app_ui_btmob_sm_t *device = NULL;

    LOG_I("app_ui:cur_links = %d, cur_support = %d", cur_links, cur_support_max_link);

    if (app_ui_load_custom_mobile_nv_record(remote_addr, &nv_mobile_addr_cnt) != BT_STS_SUCCESS)
    {
        LOG_D("app_ui:nv have not saved any remote address");
        return;
    }
    app_dev_mgr_ux_reload_mobile_instance(&remote_addr[0], need_load_cnt);

    for (uint8_t i = 0; i < nv_mobile_addr_cnt; i++)
    {
        if (memcmp((uint8_t *)&remote_addr[i].address[0], (uint8_t *)&null_addr[0], BTIF_BD_ADDR_SIZE))
        {
            device = app_ui_find_local_link_info_by_addr(&remote_addr[i]);
            if (device == NULL)
            {
                app_ui_make_mobile_link_sm_by_addr(&remote_addr[i]);
                cur_links++;
                if (cur_links >= cur_support_max_link)
                {
                    return;
                }
            }
        }
    }
}

void app_ui_set_page_enabled(bool enable)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();

    LOG_D("app_ui:%s page rmt device feature", enable? "enable":"disable");

    p_app_ui_ctx->enable_page = enable;
}

bool app_ui_enabled_page(void)
{
    return app_ui_info_ctx()->enable_page;
}

void app_ui_conn_mode_flush()
{
    auto ctx = app_ui_info_ctx();
    uint8_t mode_value;

    memcpy(&mode_value, &ctx->conn_mode, 1);

    nv_record_update_conn_mode(mode_value);
}

bool app_ui_sync_multipoint_mode(multipoint_mode_t mode, const bt_bdaddr_t reserved_addrs[], int reserved_count)
{
    app_ui_info_pkt ui_mode_pkt;

    if (!bts_tws_channel_is_connected())
    {
        return false;
    }

    memset((uint8_t *)&ui_mode_pkt, 0, sizeof(app_ui_info_pkt));

    ui_mode_pkt.type = APP_UI_MULTIPOINT_INFO;

    ui_mode_pkt.info.multipoint.mode = mode;
    ui_mode_pkt.info.multipoint.reserved_count = reserved_count;

    for (int i = 0; i < reserved_count; i ++)
    {
        memcpy(&ui_mode_pkt.info.multipoint.reserved_addrs[i], &reserved_addrs[i], sizeof(bt_bdaddr_t));
    }

    app_ibrt_conn_notify_ui_info((uint8_t *)&ui_mode_pkt, sizeof(app_ui_info_pkt));
    return true;
}

bool app_ui_sync_ui_mode(bool enable_leaudio, bool enable_multipoint, const bt_bdaddr_t *addr)
{
    LOG_E("%s:This api will remove later...", __func__);
    return false;
}

bool app_ui_notify_reload_complete_info(void)
{
    app_ui_info_pkt ui_info_pkt;

    memset((uint8_t *)&ui_info_pkt, 0, sizeof(app_ui_info_pkt));

    ui_info_pkt.type = APP_UI_RELOAD_COMPLETE_INFO;

    if (bts_tws_channel_is_connected())
    {
        app_ibrt_conn_notify_ui_info((uint8_t *)&ui_info_pkt, sizeof(app_ui_info_pkt));
        return true;
    }

    return false;
}

bool app_ui_notify_switch_ui_role(bool switch2master)
{
    app_ui_info_pkt ui_info_pkt;

    memset((uint8_t *)&ui_info_pkt, 0, sizeof(app_ui_info_pkt));

    ui_info_pkt.type = APP_UI_SWITCH_UI_ROLE;
    ui_info_pkt.info.switch_ui_role.switch2master = switch2master;

    if (bts_tws_channel_is_connected())
    {
        app_ibrt_conn_notify_ui_info((uint8_t *)&ui_info_pkt, sizeof(app_ui_info_pkt));
        return true;
    }

    return false;
}

bool app_ui_notify_switch_ui_role_cmplete(bool switch2master, uint8_t errCode)
{
    app_ui_info_pkt ui_info_pkt;

    memset((uint8_t *)&ui_info_pkt, 0, sizeof(app_ui_info_pkt));

    ui_info_pkt.type = APP_UI_SWITCH_UI_ROLE_COMPLETE;
    ui_info_pkt.info.switch_ui_role_cmp.switch2master = switch2master;
    ui_info_pkt.info.switch_ui_role_cmp.errCode = errCode;

    if (bts_tws_channel_is_connected())
    {
        app_ibrt_conn_notify_ui_info((uint8_t *)&ui_info_pkt, sizeof(app_ui_info_pkt));
        return true;
    }

    return false;
}

bool app_ui_sync_box_state(bud_box_state box_state)
{
    app_ui_info_pkt ui_mode_pkt;

    memset((uint8_t *)&ui_mode_pkt, 0, sizeof(app_ui_info_pkt));

    ui_mode_pkt.type = APP_UI_BOX_STATE_INFO;
    ui_mode_pkt.info.box_state = box_state;

    if (bts_tws_channel_is_connected())
    {
        app_ibrt_conn_notify_ui_info((uint8_t *)&ui_mode_pkt, sizeof(app_ui_info_pkt));
        return true;
    }
    return false;
}

#if BLE_AUDIO_ENABLED
bool app_ui_sync_peer_lea_mob_connected(ble_bdaddr_t *remote)
{
    LOG_I("app_ui:trigger peer lea mob connected");
    if (bts_tws_channel_is_connected() == false) {
        return false;
    }

    app_ui_info_pkt lea_connected_pkt;
    memset(&lea_connected_pkt, 0, sizeof(app_ui_info_pkt));
    lea_connected_pkt.type = APP_UI_LEA_CONNECTED;
    if (remote) {
        memcpy(&lea_connected_pkt.info.lea_connected.remote, remote, sizeof(ble_bdaddr_t));
    }
    app_ibrt_conn_notify_ui_info((uint8_t *)&lea_connected_pkt, sizeof(app_ui_info_pkt));

    return true;
}

static void app_ui_lea_connected_evt_handler(ble_bdaddr_t *remote)
{
    le_device_sm *device = app_ui_find_le_device_by_addr((ble_addr_t *)remote);
    if (device != NULL)
    {
        LOG_D("app_ui:device already connected, device_id=%d", device->id);
        return;
    }
}
#endif

static void app_ui_recv_peer_ui_info_handler(app_ui_info_pkt *ui_info)
{
    auto ctx = app_ui_info_ctx();
    switch (ui_info->type)
    {
        case APP_UI_MULTIPOINT_INFO:
        {
            app_ui_multipoint_pkt *multipoint_info = &ui_info->info.multipoint;
            LOG_I("multipoint_mgr: recv sync req: multipoint=%d",multipoint_info->mode);
            _app_ui_change_support_max_links_ext(multipoint_info->mode, multipoint_info->reserved_addrs, multipoint_info->reserved_count);
            break;
        }
        case APP_UI_UI_PAGE_INFO:
        {
            bt_bdaddr_t mobile_addr = ui_info->info.page_info.addr;
            uint16_t page_count = ui_info->info.page_info.page_count;
            uint16_t page_max_count = ui_info->info.page_info.page_max_count;

            app_ui_btmob_sm_t *p_mobile_sm = app_ui_find_local_link_info_by_addr((const bt_bdaddr_t *)&mobile_addr);
            if (p_mobile_sm && bts_core_get_ui_role() == BT_IBRT_SLAVE)
            {
                LOG_I("app_ui:recv peer page info, [link%d],page_count:%d,max_count:%d",p_mobile_sm->link_id,page_count,page_max_count);
                p_mobile_sm->peer_try_reconnect_times        = page_count;
                p_mobile_sm->peer_try_reconnect_max_times    = page_max_count;
                p_mobile_sm->reconnect_type                  = (app_ui_reconn_type_t)ui_info->info.page_info.reconnect_type;
                p_mobile_sm->peer_continue_run_max_times     = ui_info->info.page_info.continue_run_max_times;
                p_mobile_sm->peer_continue_run_try_times     = ui_info->info.page_info.continue_run_try_times;
                p_mobile_sm->peer_continue_try_type          = (app_ui_stream_stop_continue_reconn_t)ui_info->info.page_info.continue_try_type;
            }
        }
            break;
        case APP_UI_RELOAD_COMPLETE_INFO:
        {
            ctx->peer_reload_complete = true;
            app_ui_send_reload_complete_event();
            break;
        }
        case APP_UI_BOX_STATE_INFO:
        {
            ctx->peer_box_state = ui_info->info.box_state;
            LOG_I("[box_state]:local=%s, peer=%s, peer update",
                  app_ui_box_state_to_string(ctx->local_box_state),
                  app_ui_box_state_to_string(ctx->peer_box_state));

            if (bts_core_get_ui_role() == BT_IBRT_MASTER)
            {
                app_ui_trigger_role_switch_by_box_state();
            }
            best_mgr_peer_box_state_update_hook(ctx->peer_box_state);
            break;
        }
        case APP_UI_PRIRING_INFO:
        {
            app_ui_pairing_evt_handler(ui_info->info.pairing.evt, ui_info->info.pairing.timeout);
            break;
        }
        case APP_UI_SWITCH_UI_ROLE:
        {
            app_ui_rs_pkt *ui_role_pkt = &ui_info->info.switch_ui_role;
            app_ui_user_switch_ui_role_handle(ui_role_pkt->switch2master);
            break;
        }
        case APP_UI_SWITCH_UI_ROLE_COMPLETE:
        {
            app_ui_rs_cmp_pkt *ui_role_cmp_pkt = &ui_info->info.switch_ui_role_cmp;
            app_ui_user_switch_ui_role_cmp_handle(ui_role_cmp_pkt->switch2master, ui_role_cmp_pkt->errCode);
            break;
        }
#if BLE_AUDIO_ENABLED
        case APP_UI_LEA_ADV_INFO:
        {
            bt_svc_lea_gap_adv_evt_handler(ui_info->info.lea_adv.start,
                                       ui_info->info.lea_adv.duration,
                                       &ui_info->info.lea_adv.remote);
            break;
        }
        case APP_UI_LEA_CONNECTED:
        {
            app_ui_lea_connected_evt_handler(&ui_info->info.lea_connected.remote);
            break;
        }
#endif
        default:
            break;
    }
}

static void app_ui_common_chnl_recv_handler(uint8_t *data_buf, uint16_t data_len)
{
    auto ctx = app_ui_info_ctx();
    tws_chnl_user_t user = *(tws_chnl_user_t *)data_buf;
    uint8_t h = sizeof(tws_chnl_user_t);

    if (ctx->tws_chnls[user].is_valid) {
        ctx->tws_chnls[user].handle(data_buf + h, data_len - h);
    }

    bt_svc_base_buf_free(data_buf);
}

bool app_ui_support_bleaudio(void)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    return p_app_ui_ctx->enable_leaudio;
}

bool app_ui_support_multipoint(void)
{
    LOG_E("%s:This api will remove later...", __func__);
    return false;
}

POSSIBLY_UNUSED static app_ui_btmob_sm_t* app_ui_find_mobile_link_sm_by_mask(uint8_t target_mask)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    if (p_app_ui_ctx == NULL)
    {
        LOG_E("app_ui_ctx is NULL");
        return NULL;
    }

    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();


    for (uint8_t idx = 0; idx < support_max_remote_link; idx++)
    {
        if (!(target_mask & (1U << idx)))
        {
            continue;
        }

        app_ui_btmob_sm_t *p_mobile_link_sm = &p_app_ui_ctx->mobile_sm[idx];

        LOG_I("Found matched device by mask: link idx=%d, mask=0x%02X", idx, target_mask);
        return p_mobile_link_sm;
    }

    LOG_W("No matched device found for mask=0x%02X", target_mask);
    return NULL;
}

static void app_ui_queue_pop_all_mobile_reconnect_events_by_link(app_ui_evt_queue_t *que,bool skip_first,uint16_t link_id)
{
    osMutexWait(app_ui_queue_mutex_id, osWaitForever);

    if (que == NULL)
    {
        LOG_E("app_ui:pop target events fail by null queue");
        osMutexRelease(app_ui_queue_mutex_id);
        return;
    }

    uint16_t original_size = que->size;

    if (app_ui_queue_empty(que))
    {
        LOG_I("app_ui:pop target events fail by empty queue");
        osMutexRelease(app_ui_queue_mutex_id);
        return;
    }

    LOG_I("app_ui:pop all APP_UI_EV_MOBILE_RECONNECT start, original size: %d", original_size);
    app_ui_queue_foreach(que, app_ui_foreach_print_queue_event, NULL);

    app_ui_event_t original_events[original_size];

    for (uint16_t i = 0; i < original_size; i++)
    {
        app_ui_queue_front(que, &original_events[i]);
        app_ui_queue_pop(que);
    }

    uint16_t retain_count = 0;
    uint16_t remove_count = 0;

    for (uint16_t i = 0; i < original_size; i++)
    {
        app_ui_evt_t curr_evt = original_events[i].event;
        if (skip_first && i == 0 && curr_evt == APP_UI_EV_MOBILE_RECONNECT)
        {
            app_ui_queue_push(que, &original_events[i]);
            static app_ui_btmob_sm_t* mobile_sm = app_ui_find_mobile_link_sm_by_mask(original_events[i].mask);
            if (mobile_sm)
            {
                mobile_sm->is_reconnect_canceled = true;
            }
            retain_count++;
        }
        else
        {
            if (curr_evt == APP_UI_EV_MOBILE_RECONNECT &&
                (original_events[i].mask == 0 || (original_events[i].mask & (1 << link_id))))
            {
                LOG_D("app_ui:pop target event: %s (index: %d) link_id:%d",
                    app_ui_event_to_string(curr_evt), i, link_id);
                remove_count++;
            }
            else
            {
                LOG_D("app_ui:retain event: %s (index: %d)",
                    app_ui_event_to_string(curr_evt), i);
                app_ui_queue_push(que, &original_events[i]);
                retain_count++;
            }
        }
    }

    LOG_I("app_ui:pop target events finish, remove: %d, retain: %d",
          remove_count, retain_count);
    app_ui_queue_foreach(que, app_ui_foreach_print_queue_event, NULL);
    osMutexRelease(app_ui_queue_mutex_id);
}

bool app_ui_sync_page_params(app_ui_btmob_sm_t *me)
{
    app_ui_info_pkt ui_pkt;

    if (!bts_tws_channel_is_connected())
    {
        return false;
    }

    memset((uint8_t *)&ui_pkt, 0, sizeof(app_ui_info_pkt));

    ui_pkt.type = APP_UI_UI_PAGE_INFO;

    memcpy(&ui_pkt.info.page_info.addr, &me->current_addr, sizeof(bt_bdaddr_t));
    ui_pkt.info.page_info.page_count             = me->mobile_try_reconnect_times;
    ui_pkt.info.page_info.page_max_count         = me->max_try_reconnect_times;
    ui_pkt.info.page_info.reconnect_type         = (uint8_t)me->reconnect_type;
    ui_pkt.info.page_info.continue_run_max_times = me->continue_run_max_times;
    ui_pkt.info.page_info.continue_run_try_times = me->continue_run_try_times;
    ui_pkt.info.page_info.continue_try_type      = (uint16_t)me->continue_try_type;

    app_ibrt_conn_notify_ui_info((uint8_t *)&ui_pkt, sizeof(app_ui_info_pkt));
    return true;
}


void app_ui_cancel_all_connecting_bt_device(bool need_record_page_params)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    auto ctx = app_ui_info_ctx();
    app_ui_evt_t active_evt = ctx->tran_trigger_evt;
    int max_mobile_dev = app_ibrt_conn_support_max_mobile_dev();

    for (int i = 0; i < max_mobile_dev; i++)
    {
        if(!p_app_ui_ctx->mobile_sm[i].is_valid)
        {
            continue;
        }

        if (bts_bt_if_is_dev_link_connected(&p_app_ui_ctx->mobile_sm[i].current_addr))
        {
            LOG_I("[link:%d] acl connected should not cancel page by spec",p_app_ui_ctx->mobile_sm[i].link_id);
            continue;
        }

        if (need_record_page_params)
        {
            app_ui_record_page_params(&p_app_ui_ctx->mobile_sm[i]);
        }

        bool is_super_state_valid = (p_app_ui_ctx->super_state == SUPER_STATE_EXCHANGE_INFO) ||
                                    (p_app_ui_ctx->super_state == SUPER_STATE_IDLE);

        if (is_super_state_valid && active_evt == APP_UI_EV_MOBILE_RECONNECT)
        {
            app_ui_queue_pop_all_mobile_reconnect_events_by_link(&p_app_ui_ctx->box_evt_que, true, p_app_ui_ctx->mobile_sm[i].link_id);
        }
        else
        {
            app_ui_queue_pop_all_mobile_reconnect_events_by_link(&p_app_ui_ctx->box_evt_que, false, p_app_ui_ctx->mobile_sm[i].link_id);
        }

        if (osTimerIsRunning(p_app_ui_ctx->mobile_sm[i].reconnect_delay_timer_id) ||
            bts_bt_if_is_dev_link_connecting(&p_app_ui_ctx->mobile_sm[i].current_addr))
        {
            LOG_I("app_ui:link %d in connecting", i);
            app_ui_cancel_page_bt_device(&p_app_ui_ctx->mobile_sm[i].current_addr);
        }
    }
}

static void app_ui_exchange_info_handler(app_ui_link_info_pkt *peer_mgr_info_pkt)
{
    app_ui_link_info_pkt rsp_local_mgr_info_pkt;

    memset((uint8_t*)&rsp_local_mgr_info_pkt,0,sizeof(rsp_local_mgr_info_pkt));

    LOG_D("app_ui:Ex_If callback type 0x%x",peer_mgr_info_pkt->header.type);

    ibrt_ui_share_link_info requset_result[BT_DEVICE_NUM];

    memset((uint8_t*)requset_result,0,sizeof(requset_result));

    app_ui_exchange_run_event_strategy_cb_handler(peer_mgr_info_pkt->rsp_req,peer_mgr_info_pkt,requset_result);
    app_ui_accept_peer_event_and_help_run(requset_result);

}

static void app_ui_exchange_info_rsp_timeout_handler(app_ui_link_info_pkt *peer_mgr_info_pkt)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    LOG_I("app_ui:Ex_If send_info_cb_rsp_timeout type = %d",peer_mgr_info_pkt->header.type);
    // maybe TWS disconnected
    app_ui_set_exchange_info_request_status(false);
    for (int i = 0; i < support_max_remote_link; i++)
    {
        p_app_ui_ctx->mobile_sm[i].peer_share_info.box_event = APP_UI_EV_NONE;
    }

    memset((uint8_t*)peer_mgr_info_pkt,0,sizeof(app_ui_link_info_pkt));

    app_ui_reset_all_local_links_req_packet();
    peer_mgr_info_pkt->header.type = APP_UI_EVENT_EXCHANGE_LINK_INFO;
    if(bts_tws_channel_is_connected())
    {
        // try again
        peer_mgr_info_pkt->status = EXCHANGE_INFO_TIMEOUT;
    }
    else
    {
        LOG_D("app_ui:Ex_If warning rsp time out, do reset!");
        peer_mgr_info_pkt->status = EXCHANGE_INFO_FAILED;
    }
    app_ui_notify_ui_event((app_ui_evt_pkt*)peer_mgr_info_pkt);
}

static void app_ui_exchange_fail_handler(app_ui_link_info_pkt *peer_mgr_info_pkt)
{
    LOG_I("app_ui:exchange info fail type = %d",peer_mgr_info_pkt->header.type);
    peer_mgr_info_pkt->status = EXCHANGE_INFO_FAILED;
    app_ui_set_exchange_info_request_status(false);
    app_ui_reset_all_local_links_req_packet();
    app_ui_notify_ui_event((app_ui_evt_pkt*)peer_mgr_info_pkt);
}

static bool app_ui_exchange_info_multi_link_strategy(uint8_t idx,
                                                     ibrt_ui_share_link_info *p_local_link_info,
                                                     ibrt_ui_share_link_info *p_peer_link_info)
{
    app_ui_evt_t trigger_evt = (app_ui_evt_t)p_local_link_info->box_event;

    if ((trigger_evt == APP_UI_EV_PHONE_CONNECT) ||
        (trigger_evt == APP_UI_EV_CASE_CLOSE) ||
        (trigger_evt == APP_UI_EV_FREE_MAN_MODE) ||
        (trigger_evt == APP_UI_EV_DESTROY_DEVICE) ||
        (trigger_evt == APP_UI_EV_DELETE_RECORD) ||
        (trigger_evt == APP_UI_EV_TWS_PAIRING) ||
        (trigger_evt == APP_UI_EV_MOBILE_RECONNECT) ||
        (trigger_evt == APP_UI_EV_USER_SWITCH2MASTER) ||
        (trigger_evt == APP_UI_EV_USER_SWITCH2SLAVE) ||
        (trigger_evt == APP_UI_EV_KEEP_ONLY_MOB_LINK) ||
        (trigger_evt == APP_UI_EV_ALL_DISCONNECT_SIG) ||
        (trigger_evt == APP_UI_EV_SYS_SHUTDOWN) ||
        (trigger_evt == APP_UI_EV_EXIT_EARBUD_MODE) ||
        (trigger_evt == APP_UI_EV_ALL_BT_DISCONNECT_SIG))
    {
        p_local_link_info->req_hdr.req_type = REQ_LOCAL_RUN;
    }
    else
    {
        p_local_link_info->req_hdr.req_type = REQ_WAIT_DECISION;
    }
    LOG_I("app_ui:Ex_If link(%d) run stategy %s", idx,app_ui_req_type_to_string(p_local_link_info->req_hdr.req_type));

    if (p_local_link_info->is_busy)
    {
        LOG_I("app_ui:Ex_If link(%d) busy, req none", idx);
        p_local_link_info->req_hdr.req_type = REQ_NONE;
    }

    LOG_I("app_ui:Ex_If L(%d) busy:%d, P busy:%d",\
        idx, p_local_link_info->is_busy, p_peer_link_info->is_busy);

    return true;
}

bool app_ui_start_exchange_info(app_ui_evt_t trigger_evt,
                                uint8_t link_id = MOBILE_LINK_ID_INVALID,
                                uint8_t retry_cnt = 0)
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_link_info_pkt exchange_info_pkt;
    ibrt_ui_share_link_info local_exchange_info[BT_DEVICE_NUM];
    app_ui_btmob_sm_t *p_local_mobile_sm = NULL;
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    bool all_local_link_busy = true;      //Reduce the interaction
    bool all_peer_ibrt_link_busy = true;  //Reduce the interaction

    memset((uint8_t *)local_exchange_info, 0, sizeof(local_exchange_info));
    exchange_info_pkt.header.type = APP_UI_EVENT_EXCHANGE_LINK_INFO;
    exchange_info_pkt.restart_cnt = retry_cnt;

    app_ui_set_exchange_info_request_status(false);

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        if(link_id != MOBILE_LINK_ID_INVALID && (link_id != p_app_ui_ctx->mobile_sm[idx].link_id))
        {
            if(p_app_ui_ctx->mobile_sm[idx].is_valid)
            {
                app_ui_fill_local_link_info(&local_exchange_info[idx],&p_app_ui_ctx->mobile_sm[idx]);
                local_exchange_info[idx].req_hdr.req_type = REQ_NONE;
            }
            LOG_I("app_ui:Ex_If this link(%d) don't need to exchange info",idx);
            continue;
        }
        else
        {
            p_local_mobile_sm = &p_app_ui_ctx->mobile_sm[idx];
        }
        if ((p_local_mobile_sm == NULL) || !p_local_mobile_sm->is_valid)
        {
            LOG_I("app_ui:Ex_If not available device,link %d",idx);
            continue;
        }

        app_ui_reset_local_link_req_packet(&local_exchange_info[idx].req_hdr);
        app_ui_fill_local_link_info(&local_exchange_info[idx],p_local_mobile_sm);
        local_exchange_info[idx].box_event = trigger_evt;
        app_ui_exchange_info_multi_link_strategy(
            idx,&local_exchange_info[idx],&p_local_mobile_sm->peer_share_info);
        all_local_link_busy      &= p_local_mobile_sm->hold_run_permission;
        all_peer_ibrt_link_busy  &= (p_local_mobile_sm->peer_share_info.ibrt_link_status && p_local_mobile_sm->peer_share_info.is_busy);
        /* Save to global request header */
        p_local_mobile_sm->local_req_hdr.req_type = local_exchange_info[idx].req_hdr.req_type;
    }

    if(all_local_link_busy || all_peer_ibrt_link_busy)
    {
        LOG_I("app_ui:Ex_If don't need exchange.");
        LOG_I("app_ui:Ex_If local_busy=%d, peer_busy=%d.",all_local_link_busy, all_peer_ibrt_link_busy);
        app_ui_reset_all_local_links_req_packet();
        return false;
    }

    memcpy((uint8_t*)&exchange_info_pkt.link_info.share_link_info,(uint8_t*)&local_exchange_info[0],sizeof(local_exchange_info));
    if(app_ibrt_conn_exchange_earbuds_info(
        (uint8_t*)&exchange_info_pkt,sizeof(app_ui_link_info_pkt)) != IBRT_STATUS_PENDING)
    {
        LOG_I("app_ui:Ex_If fail");
        app_ui_reset_all_local_links_req_packet();
        return false;
    }

    return true;
}

static void app_ui_prepare_link_info(ibrt_ui_req_info_type_t type,
                                     app_ui_btmob_sm_t *mobile_link_sm,
                                     ibrt_ui_share_link_info exchange_info_array[])
{
    ibrt_ui_share_link_info *p_exchange_link_info = NULL;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int i = 0; i < support_max_remote_link; i++)
    {
        p_exchange_link_info = &exchange_info_array[i];
        if(mobile_link_sm->link_id == i)
        {
            p_exchange_link_info->req_hdr.req_type = type;
        }
        else
        {
            p_exchange_link_info->req_hdr.req_type = REQ_NONE;
        }

        if(type == NOTIFY_LINK_IDLE)
        {
            p_exchange_link_info->is_busy = false;
        }
        else
        {
            p_exchange_link_info->is_busy = mobile_link_sm->hold_run_permission;
        }

        memcpy((uint8_t*)&p_exchange_link_info->addr,(uint8_t*)&mobile_link_sm->current_addr,sizeof(bt_bdaddr_t));
        p_exchange_link_info->link_id = mobile_link_sm->link_id;
        p_exchange_link_info->box_event = mobile_link_sm->active_evt;
        p_exchange_link_info->mobile_link_status = \
            bts_bt_if_is_dev_link_connected(&mobile_link_sm->current_addr);
        p_exchange_link_info->ibrt_link_status = bts_ibrt_conn_is_ibrt_connected(&mobile_link_sm->current_addr);
    }
}

static void app_ui_link_run_complete_notify(ibrt_ui_req_info_type_t type, app_ui_btmob_sm_t *mobile_link_sm)
{
    moblie_running_info_pkt notify_info_pkt;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    ibrt_ui_share_link_info prepare_notify_link_info[BT_DEVICE_NUM];

    memset((uint8_t*)&prepare_notify_link_info[0],0,sizeof(prepare_notify_link_info));

    if(!bts_tws_channel_is_connected())
    {
        LOG_D("app_ui:tws disconnected when notify %d",type);
        return;
    }

    if (!mobile_link_sm->is_valid)
    {
        LOG_D("app_ui:invaild dev,don't notify = %d", mobile_link_sm->link_id);
        return;
    }

    /* Reset request type */
    for (int i = 0; i < support_max_remote_link; i++)
    {
        app_ui_reset_local_link_req_packet(&prepare_notify_link_info[i].req_hdr);
        notify_info_pkt.notify_type = REQ_NONE;
    }

    notify_info_pkt.notify_type = type;
    notify_info_pkt.peer_event_state = mobile_link_sm->peer_event_state;
    notify_info_pkt.notify_link_id = mobile_link_sm->link_id;
    notify_info_pkt.peer_side_map_link_id = mobile_link_sm->peer_share_info.link_id;
    app_ui_prepare_link_info(type,mobile_link_sm,prepare_notify_link_info);

    // Save to globle vairable.
    mobile_link_sm->notify_type = type;
    memcpy((uint8_t*)&notify_info_pkt.share_link_info[0],
        (uint8_t*)&prepare_notify_link_info[0],sizeof(prepare_notify_link_info));

    LOG_I("app_ui:notify peer type = %s",\
        app_ui_req_type_to_string((ibrt_ui_req_info_type_t)notify_info_pkt.notify_type));
    if(app_ibrt_conn_notify_running_info(
        (uint8_t*)&notify_info_pkt,sizeof(moblie_running_info_pkt)) != IBRT_STATUS_PENDING)
    {
        app_ui_reset_all_local_links_req_packet();
    }
}

static void app_ui_update_peer_info_after_recv_notify(mgr_ctxt_t *p_app_ui_ctx,
                                                      const moblie_running_info_pkt *peer_info_pkt)
{
    app_ui_btmob_sm_t *p_mobile_link = NULL;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    /*
     * notify cb handler,only update link information which peer side notified.
    */
    for (int i = 0; i < support_max_remote_link; i++)
    {
        if(peer_info_pkt->share_link_info[i].req_hdr.req_type != REQ_NONE)
        {
            p_mobile_link = app_ui_find_local_link_info_by_addr(&peer_info_pkt->share_link_info[i].addr);
            if(p_mobile_link == NULL)
            {
                uint8_t P_Match[BT_DEVICE_NUM];
                memset(P_Match, 0xFF, sizeof(P_Match));

                app_ui_create_mobile_link_mapping(peer_info_pkt->share_link_info,P_Match);
                p_mobile_link = &p_app_ui_ctx->mobile_sm[P_Match[i]];
            }

            memcpy((uint8_t*)&p_mobile_link->peer_share_info,\
                    (uint8_t*)&peer_info_pkt->share_link_info[i],sizeof(ibrt_ui_share_link_info));
        }
    }
}

static result_t app_ui_link_que_cached_hight_priority_event_by_link(void* ctx, void* data,uint8_t link_id)
{
    app_ui_event_t *cached_event = (app_ui_event_t*)data;

    if ((cached_event->mask == 0 || (cached_event->mask & (1 << link_id))) && app_ui_is_high_priority_event(cached_event->event))
    {
        return RET_OK;
    }
    else
    {
        return RET_FAIL;
    }
}

static void app_ui_run_mobile_link_event_after_recv_notify(app_ui_btmob_sm_t *p_mobile_link)
{
    app_ui_event_t next_excute_evt = {APP_UI_EV_NONE,};
    app_ui_queue_front(&p_mobile_link->link_evt_que,&next_excute_evt);

    LOG_I("app_ui:link_id = %d, next_excute_evt %s,is_idle:%d",p_mobile_link->link_id,app_ui_event_to_string(next_excute_evt.event),app_ui_btmob_sm_is_idle(p_mobile_link));

    if(!p_mobile_link->is_valid || !app_ui_btmob_sm_is_idle(p_mobile_link))
    {
        LOG_I("mobile-sm is invaild or not is_running after recv link_idle");
    }
    else if (next_excute_evt.event == APP_UI_EV_NONE)
    {
        app_ui_send_mobile_run_complete_event(p_mobile_link->link_id, APP_UI_EV_NONE);
    }
    else
    {
        LOG_I("app_ui:run link evt %s after recv link_idle",app_ui_event_to_string(next_excute_evt.event));
        app_ui_mobile_push_evt_to_cache(p_mobile_link,next_excute_evt.event);
        app_ui_mobile_handle_cache_event();
    }

    app_ui_reset_local_link_req_packet(&p_mobile_link->peer_share_info.req_hdr);
    return;
}

/*
 * if current side don't need to start mobile state machine,handle noitfy event in
 * cb_handler function,otherwise, handle this notify in mobile thread.
*/
static void app_ui_link_run_complete_handler(moblie_running_info_pkt *peer_mgr_info_pkt)
{
    moblie_running_info_pkt notify_info_rsp_pkt;
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    ibrt_ui_share_link_info prepare_local_info[BT_DEVICE_NUM] = {{},};
    app_ui_btmob_sm_t *p_mobile_link = NULL;

    memset((uint8_t*)&prepare_local_info[0],0,sizeof(prepare_local_info));

    LOG_I("app_ui:recv notify info cb type = NOTIFY_LINK_IDLE");

    app_ui_update_peer_info_after_recv_notify(p_app_ui_ctx,peer_mgr_info_pkt);

    /* Rsp: prepare local information */
    for (int i = 0; i < support_max_remote_link; i++)
    {
        if (peer_mgr_info_pkt->share_link_info[i].req_hdr.req_type != REQ_NONE )
        {
            p_mobile_link = app_ui_find_local_link_info_by_addr(&peer_mgr_info_pkt->share_link_info[i].addr);
            if(p_mobile_link == NULL)
            {
                uint8_t P_Match[BT_DEVICE_NUM];
                memset(P_Match, 0xFF, sizeof(P_Match));

                app_ui_create_mobile_link_mapping(peer_mgr_info_pkt->share_link_info,P_Match);
                p_mobile_link = &p_app_ui_ctx->mobile_sm[P_Match[i]];
            }

            app_ui_fill_local_link_info(&prepare_local_info[i],p_mobile_link);
            //only rsp notified link
            prepare_local_info[i].req_hdr.rsp_type = peer_mgr_info_pkt->share_link_info[i].req_hdr.req_type;
        }
    }

    memcpy((uint8_t*)&notify_info_rsp_pkt.share_link_info[0],(uint8_t*)&prepare_local_info[0],sizeof(prepare_local_info));
    notify_info_rsp_pkt.notify_type = NOTIFY_LINK_IDLE;
    app_ibrt_conn_notify_running_info_rsp(peer_mgr_info_pkt->rsp_seq,(uint8_t*)&notify_info_rsp_pkt,sizeof(moblie_running_info_pkt));

    if (peer_mgr_info_pkt->peer_event_state == PEER_INTERMEDIATE_SENT ||
        peer_mgr_info_pkt->peer_event_state == PEER_IDLE)
    {
        /*If the local decision allows the peer to run, after receiving the `peer_local_event_run_complete`,
        the local process should not run until the peer has completed running the `peer_event_run_complete`.*/
        LOG_I("%s peer_state = %d ",__func__, peer_mgr_info_pkt->peer_event_state);

        if (p_mobile_link)
        {
            app_ui_run_mobile_link_event_after_recv_notify(p_mobile_link);
        }
        else
        {
            LOG_I("please check why not find mobile-sm");
        }
    }
}

static void app_ui_peer_run_complete_handler(moblie_running_info_pkt *peer_mgr_info_pkt)
{
    uint8_t count = app_ui_bt_mobile_device_count();
    LOG_I("app_ui:recv notify info cb type = NOTIFY_RUN_COMPLETE %d", count);
    moblie_running_info_pkt notify_info_rsp_pkt;
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_event_t first_event;

    memset(&notify_info_rsp_pkt, 0, sizeof(moblie_running_info_pkt));

    //no mobile_sm
    if (count == 0)
    {
        LOG_D("No mobile instance after run_complete.");
        app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
    }
    else
    {
        //have mobile-sm
        LOG_D("Have mobile instance after recv_run_complete.");
        for (uint8_t id = 0; id < support_max_remote_link; id++)
        {
            if (p_app_ui_ctx->mobile_sm[id].peer_event_state == PEER_INTERMEDIATE_SENT)
            {
                app_ui_bt_device_set_peer_event_state(&p_app_ui_ctx->mobile_sm[id], PEER_IDLE);
            }

            app_ui_queue_front(&p_app_ui_ctx->mobile_sm[id].link_evt_que,&first_event);
            LOG_I("link_que_event is 0x%x. peer_run_ccomplete_event:0x%x",first_event.event, peer_mgr_info_pkt->notify_extra_info);

            if (first_event.event == app_ui_peer_evt_convert_to_local_evt((app_ui_evt_t)peer_mgr_info_pkt->notify_extra_info))
            {
                if (peer_mgr_info_pkt->peer_event_state == PEER_RUN_COMPLETED)
                {
                    //peer_real_help_me_run
                    app_ui_btmob_sm_pop_link_queue_event(&p_app_ui_ctx->mobile_sm[id]);
                    app_ui_send_mobile_run_complete_event(p_app_ui_ctx->mobile_sm[id].link_id, (app_ui_evt_t)first_event.event);
                }
                else if (peer_mgr_info_pkt->peer_event_state == PEER_NOT_RUN_COMPLETED)
                {
                    //send_peer_but_not_real_help_me_run should self run
                    int max_mobile_dev = app_ibrt_conn_support_max_mobile_dev();
                    for (int device_idx = 0; device_idx < max_mobile_dev; device_idx++)
                    {
                        const auto& peer_link_info = peer_mgr_info_pkt->share_link_info[device_idx];
                        auto& mobile_state = p_app_ui_ctx->mobile_sm[device_idx];

                        if (memcmp(peer_link_info.addr.address,
                                mobile_state.current_addr.address,
                                BTIF_BD_ADDR_SIZE) == 0)
                        {
                            //fill mobile_status by peer_link_info
                            mobile_state.peer_share_info.mobile_link_status = peer_link_info.mobile_link_status;
                            LOG_I("app_ui: match addr at idx=%d, set mobile_status=%d",
                                device_idx, peer_link_info.mobile_link_status);
                        }
                    }
                    app_ui_run_mobile_link_event_after_recv_notify(&p_app_ui_ctx->mobile_sm[id]);
                }
            }
        }
    }

    app_ibrt_conn_notify_run_complete_info_rsp(peer_mgr_info_pkt->rsp_seq,(uint8_t*)&notify_info_rsp_pkt,sizeof(moblie_running_info_pkt));
}

static void app_ui_link_run_complete_info_rsp_timeout_handler(void)
{
    LOG_I("notify ibrt info rsp timeout");
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        p_app_ui_ctx->mobile_sm[idx].notify_type = REQ_NONE;
    }
}

static void app_ui_peer_run_complete_info_rsp_timeout_handler(void)
{
    LOG_I("notify peer run complete info rsp timeout");
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        p_app_ui_ctx->mobile_sm[idx].notify_type = REQ_NONE;
    }
}

static void app_ui_link_run_complete_rsp_handler(moblie_running_info_pkt *peer_mgr_info_pkt)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_btmob_sm_t *p_mobile_link = NULL;

    LOG_I("app_ui:recv notify info rsp type =%s",\
          app_ui_req_type_to_string((ibrt_ui_req_info_type_t)peer_mgr_info_pkt->notify_type));

    // update peer info
    for (int i = 0; i < support_max_remote_link; i++)
    {
        if(peer_mgr_info_pkt->share_link_info[i].req_hdr.rsp_type != REQ_NONE)
        {
            p_mobile_link = app_ui_find_local_link_info_by_addr(&peer_mgr_info_pkt->share_link_info[i].addr);
            if ( p_mobile_link == NULL  )
            {
                uint8_t P_Match[BT_DEVICE_NUM];
                memset(P_Match, 0xFF, sizeof(P_Match));

                app_ui_create_mobile_link_mapping(peer_mgr_info_pkt->share_link_info,P_Match);
                p_mobile_link = &p_app_ui_ctx->mobile_sm[P_Match[i]];
            }
            memcpy((uint8_t*)&p_mobile_link->peer_share_info,(uint8_t*)&peer_mgr_info_pkt->share_link_info[i],\
                    sizeof(ibrt_ui_share_link_info));
            // reset notify type
            p_mobile_link->notify_type = REQ_NONE;
        }
    }
}

static void app_ui_peer_run_complete_rsp_handler(moblie_running_info_pkt *peer_mgr_info_pkt)
{
    LOG_I("app_ui:recv notify info rsp type = PEER_RUN_COMPLETE");
}

void app_ui_process_received_side_peer_event_after_tws_disconnected(app_ui_btmob_sm_t *p_mobile_link_sm)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    bool skip_first = false;
    if (app_ui_is_peer_event(p_mobile_link_sm->active_evt))
    {
        LOG_I("peer event already run, can't stop it , so let it run");
        skip_first = true;
    }

    app_ui_queue_print_all_elements(&p_app_ui_ctx->box_evt_que);
    app_ui_queue_pop_all_peer_events(&p_app_ui_ctx->box_evt_que, false);
    app_ui_queue_print_all_elements(&p_app_ui_ctx->box_evt_que);

    app_ui_queue_print_all_elements(&p_mobile_link_sm->link_evt_que);
    app_ui_queue_pop_all_peer_events(&p_mobile_link_sm->link_evt_que, skip_first);
    app_ui_queue_print_all_elements(&p_mobile_link_sm->link_evt_que);
    LOG_I("%s recv side tws_disconnect peer_state:%d", __func__, p_mobile_link_sm->peer_event_state);
    app_ui_bt_device_set_peer_event_state(p_mobile_link_sm, PEER_IDLE);
}

static void app_ui_mobile_link_evt_productor();

void app_ui_process_send_side_peer_event_after_tws_disconnected(app_ui_btmob_sm_t *p_mobile_link_sm, uint8_t link_id)
{
    LOG_I("app_ui:idx=%d,peer_event_state=%d",p_mobile_link_sm->link_id,p_mobile_link_sm->peer_event_state);
    app_ui_bt_device_set_peer_event_state(p_mobile_link_sm, PEER_IDLE);
    app_ui_run_mobile_link_event_after_recv_notify(p_mobile_link_sm);
}

void app_ui_clear_peer_link_info_after_tws_disconnected(app_ui_btmob_sm_t *p_mobile_link)
{
    p_mobile_link->peer_share_info.box_event = APP_UI_EV_NONE;
    p_mobile_link->peer_share_info.is_busy = false;
    p_mobile_link->peer_share_info.ibrt_link_status = false;
    p_mobile_link->peer_share_info.mobile_link_status = false;
    p_mobile_link->peer_share_info.link_id = MOBILE_LINK_ID_INVALID;
    p_mobile_link->notify_type = REQ_NONE;
}

void app_ui_link_run_complete_for_tws_disconected()
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_btmob_sm_t *p_mobile_link = NULL;

    for (uint8_t idx = 0; idx < support_max_remote_link; idx++)
    {

        p_mobile_link = &p_app_ui_ctx->mobile_sm[idx];

        if(!p_mobile_link->is_valid)//vaild_check
        {
            LOG_D("%s INVAILD ADDR id:%d",__func__,p_mobile_link->link_id);
            app_ui_reset_local_link_req_packet(&p_app_ui_ctx->mobile_sm[idx].peer_share_info.req_hdr);
            continue;
        }

        LOG_I("id:%d hold permission %d peer busy %d peer_event_state %d",
            p_mobile_link->link_id,
            app_ui_btmob_sm_is_hold_run_permission(p_mobile_link),
            p_mobile_link->peer_share_info.is_busy,
            p_mobile_link->peer_event_state);

        if(app_ui_btmob_sm_is_hold_run_permission(p_mobile_link))//receive_side_run
        {
            if (p_mobile_link->peer_event_state == PEER_INTERMEDIATE_RECEIVED)//receive_side_run_peer
            {
                app_ui_process_received_side_peer_event_after_tws_disconnected(p_mobile_link);
            }
        }
        else if(p_mobile_link->peer_share_info.is_busy)//send_side_run
        {
            if (p_mobile_link->peer_event_state == PEER_INTERMEDIATE_SENT)//send_side_run_self_event
            {
                app_ui_process_send_side_peer_event_after_tws_disconnected(p_mobile_link, idx);
            }
            else if(p_mobile_link->peer_event_state == PEER_IDLE)//send_side_continue
            {
                app_ui_run_mobile_link_event_after_recv_notify(p_mobile_link);
            }
        }
        else
        {
            app_ui_run_mobile_link_event_after_recv_notify(p_mobile_link);
        }

        app_ui_clear_peer_link_info_after_tws_disconnected(p_mobile_link);
        app_ui_bt_device_set_peer_event_state(p_mobile_link, PEER_IDLE);
        app_ui_reset_local_link_req_packet(&p_app_ui_ctx->mobile_sm[idx].peer_share_info.req_hdr);
    }
}

void app_ui_start_run_evt_on_mobile_link(app_ui_btmob_sm_t *mobile_link_sm,
                                         app_ui_evt_t trigger_evt, uint32_t param0 = 0, uint32_t param1 = 0)
{
    link_evt_run_result_t run_result = {APP_UI_EV_NONE, APP_UI_EV_NONE};

    app_ui_btmob_sm_on_event(mobile_link_sm, (uint32_t)trigger_evt, param0, param1);
    if (app_ui_btmob_sm_get_evt_run_status(mobile_link_sm)) {
        app_ui_btmob_sm_get_evt_run_result(mobile_link_sm, &run_result);
        if (run_result.complete_evt != APP_UI_EV_NONE) {
            app_ui_mobile_link_sm_run_complete(mobile_link_sm->link_id, run_result.complete_evt, run_result.latest_evt);
        }
    } else {
        LOG_I("app_ui:evt %s on link %d haven't run complete",
              app_ui_event_to_string(mobile_link_sm->active_evt), mobile_link_sm->link_id);
    }
}

uint8_t app_ui_get_connected_remote_dev_count()
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    uint8_t connected_dev_count = 0;

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        if(!p_app_ui_ctx->mobile_sm[idx].is_valid)
        {
            continue;
        }

        if(bts_bt_if_is_dev_link_connected(&p_app_ui_ctx->mobile_sm[idx].current_addr)
           || p_app_ui_ctx->mobile_sm[idx].peer_share_info.mobile_link_status)
        {
            ++connected_dev_count;
        }
    }

    return connected_dev_count;
}

void app_ui_on_mobile_status_changed(uint16_t link_id,app_ui_evt_t status,uint8_t reason)
{
    bool is_any_lea_links = false;

    LOG_I("app_ui:mobile link %d status changed,reason = 0x%x",link_id,reason);

    if(APP_UI_EV_MOBILE_DISCONNECTED == status)
    {
        bta_tws_attributes_t* p_app_ui_config = app_ui_get_config();

        if(p_app_ui_config->enter_pairing_on_mobile_disconnect)
        {
            if(reason == IBRT_CONN_CONNECTION_TIMEOUT) // ignore 08 due to this event will trigger reconnect.
            {
                return;
            }

#if BLE_AUDIO_ENABLED
            is_any_lea_links = app_ui_any_ble_audio_links();
#endif

            if ((app_ui_all_mobile_link_is_disconnected()) && (is_any_lea_links == false))
            {
                LOG_I("app_ui:enter pairing on all mobile disconnected");
                app_ui_enter_pairing_mode_ext();
            }
        }
    }
}

bool app_ui_user_role_switch(bool switch2master)
{
    app_ui_event_t user_role_switch = {APP_UI_EV_NONE,};
    app_ui_ibrt_pkt user_role_switch_pkt;
    bt_ui_role_t ui_role = bts_core_get_ui_role();
    auto ctx = app_ui_info_ctx();
    auto ext_policy = app_ui_info_ctx()->ext_conn_policy;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    LOG_I("TWS-ROLE-SWITCH:request switch to=%s", switch2master ? "M": "S");

    if (ext_policy && ext_policy->disallow_tws_role_switch_hook)
    {
        if (ext_policy->disallow_tws_role_switch_hook())
        {
            LOG_I("TWS-ROLE-SWITCH:custom dis_allow_rs");
            return false;
        }
    }

    if (!bts_tws_channel_is_connected())
    {
        LOG_I("tws not connected.dis_allow_rs");
        return false;
    }
    else if (app_ui_role_switch_ongoing())
    {
        LOG_I("TWS-ROLE-SWITCH:already doing role switch,dis_allow_rs");
        return false;
    }
    else if ((switch2master && ui_role == BT_IBRT_MASTER) || (!switch2master && ui_role == BT_IBRT_SLAVE))
    {
        LOG_I("TWS-ROLE-SWITCH:already in target_role,dis_allow_rs");
        return false;
    }
    else if(bts_bt_if_is_any_profile_connecting())
    {
        LOG_I("TWS-ROLE-SWITCH:profile_connectiong,dis_allow_rs");
        return false;
    }
    else
    {
        for (int idx = 0; idx < support_max_remote_link; idx++)
        {
            if (bts_ibrt_conn_is_w4_data_exchange((const bt_bdaddr_t *)&ctx->mobile_sm[idx].current_addr))
            {
                LOG_I("TWS-ROLE-SWITCH:profile is exchanging,disallow role_switch");
                return false;
            }
        }
    }

    if (!bts_ibrt_conn_any_ibrt_connected())
    {
        app_ui_notify_switch_ui_role(!switch2master);
        LOG_I("TWS-ROLE-SWITCH:only rs ui_role");
        return true;
    }

    ctx->rs_ongoing = true;
    user_role_switch.mask = 0;
    user_role_switch.event = switch2master ? APP_UI_EV_USER_SWITCH2MASTER : APP_UI_EV_USER_SWITCH2SLAVE;
    app_ui_mgr_push_box_evt_into_queue(&user_role_switch);

    user_role_switch_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    user_role_switch_pkt.ibrt_evt = switch2master ? APP_UI_EV_USER_SWITCH2MASTER : APP_UI_EV_USER_SWITCH2SLAVE;
    user_role_switch_pkt.link_id = MOBILE_LINK_ID_INVALID;
    app_ui_notify_ui_event((app_ui_evt_pkt *)&user_role_switch_pkt);

    LOG_I("TWS-ROLE-SWITCH:doing ibrt switch first");
    return true;
}

bool app_ui_role_switch_ongoing(void)
{
    return app_ui_info_ctx()->rs_ongoing;
}

void app_ui_keep_only_mobile_link()
{
    uint8_t link_id = MOBILE_LINK_ID_INVALID;
    app_ui_event_t keepMobOnly = {APP_UI_EV_NONE,};
    app_ui_ibrt_pkt keepMobOnlyPkt;

    keepMobOnly.mask = 0;
    keepMobOnly.event = APP_UI_EV_KEEP_ONLY_MOB_LINK;
    app_ui_mgr_push_box_evt_into_queue(&keepMobOnly);

    keepMobOnlyPkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    keepMobOnlyPkt.ibrt_evt = APP_UI_EV_KEEP_ONLY_MOB_LINK;
    keepMobOnlyPkt.link_id = link_id;
    app_ui_notify_ui_event((app_ui_evt_pkt *)&keepMobOnlyPkt);
}

void app_ui_shutdown(void)
{
    uint8_t link_id = MOBILE_LINK_ID_INVALID;
    app_ui_event_t shutdown = {APP_UI_EV_NONE,};
    app_ui_ibrt_pkt shutdown_pkt;

    shutdown.mask = 0;
    shutdown.event = APP_UI_EV_SYS_SHUTDOWN;
    app_ui_mgr_push_box_evt_into_queue(&shutdown);

    shutdown_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    shutdown_pkt.ibrt_evt = APP_UI_EV_SYS_SHUTDOWN;
    shutdown_pkt.link_id = link_id;
    app_ui_notify_ui_event((app_ui_evt_pkt *)&shutdown_pkt);
}

void app_ui_exit_earbud_mode(void)
{
    LOG_D("app_ui:app_ui_exit_earbud_mode");
    uint8_t link_id = MOBILE_LINK_ID_INVALID;
    app_ui_event_t exit_earbud_mode = {APP_UI_EV_NONE,};
    app_ui_ibrt_pkt exit_earbud_mode_pkt;

    exit_earbud_mode.mask = 0;
    exit_earbud_mode.event = APP_UI_EV_EXIT_EARBUD_MODE;
    app_ui_mgr_push_box_evt_into_queue(&exit_earbud_mode);

    exit_earbud_mode_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    exit_earbud_mode_pkt.ibrt_evt = APP_UI_EV_EXIT_EARBUD_MODE;
    exit_earbud_mode_pkt.link_id = link_id;
    app_ui_notify_ui_event((app_ui_evt_pkt *)&exit_earbud_mode_pkt);
}

void app_ui_tws_sm_submit_msg(app_ui_evt_t evt,app_ui_evt_t extra_evt)
{
    app_ui_super_state_machine_on_event(evt,extra_evt,MOBILE_LINK_ID_INVALID);
}

/*
 * reslove start ibrt fail
*/
bool app_ui_high_priority_event_interrupt_reconnect(uint16_t link_id)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();

    if(app_ui_queue_find_data_ext_by_link(
        &p_app_ui_ctx->box_evt_que,app_ui_link_que_cached_hight_priority_event_by_link,NULL,link_id) ||
        app_ui_queue_find_data_ext_by_link(&p_app_ui_ctx->mobile_sm[link_id].link_evt_que,
                app_ui_link_que_cached_hight_priority_event_by_link,NULL,link_id))
    {
        LOG_I("app_ui:close/pairing/freeman in queue");
        return true;
    }
    else
    {
        return false;
    }
}


bool app_ui_disallow_reconnect_mobile_by_peer_status(void)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    app_ui_btmob_sm_t *p_mobile_link_sm = NULL;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        p_mobile_link_sm = &p_app_ui_ctx->mobile_sm[idx];
        if (!p_mobile_link_sm->is_valid)
        {
            continue;
        }
        /*
         * Peer mobile_link is connected and ibrt_link not connected
         * and peer mobile_link is sco active, we shouldn't to reconnect mobile
         */
        if (bts_tws_channel_is_connected()
            && (p_mobile_link_sm->peer_share_info.mobile_link_status == true)
            && (!p_mobile_link_sm->peer_share_info.ibrt_link_status)
            && (p_mobile_link_sm->peer_share_info.is_sco_active == true))
        {
            LOG_I("app_ui:link %d mobile & ibrt:%d,%d, is_sco_active:%d", idx, \
                  p_mobile_link_sm->peer_share_info.mobile_link_status, \
                  p_mobile_link_sm->peer_share_info.ibrt_link_status, \
                  p_mobile_link_sm->peer_share_info.is_sco_active);
            return true;
        }
    }

    return false;
}

void app_ui_mgr_link_sm_init(app_ui_btmob_sm_t mobile_link_array[],const bta_tws_attributes_t *configure)
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    static const app_ui_btmob_sm_cbs_t mobile_link_cbs =
    {
        .on_mobile_status_changed_cb     = app_ui_on_mobile_status_changed,
    };

    app_ui_tws_sm_init(app_ui_tws_sm_submit_msg);

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        app_ui_btmob_sm_init(idx,&mobile_link_array[idx]);
        app_ui_btmob_sm_register_cbs(&mobile_link_array[idx],&mobile_link_cbs);
    }
}

uint8_t app_ui_get_link_id_by_mobile_addr(const bt_bdaddr_t *mobile_addr)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    if(mobile_addr == NULL)
    {
        return MOBILE_LINK_ID_INVALID;
    }

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        if(!memcmp((uint8_t*)&p_app_ui_ctx->mobile_sm[idx].current_addr.address[0],\
                   (uint8_t*)&mobile_addr->address[0],BTIF_BD_ADDR_SIZE))
        {
            LOG_I("app_ui:get mobile link id = %d",p_app_ui_ctx->mobile_sm[idx].link_id);
            return p_app_ui_ctx->mobile_sm[idx].link_id;
        }
    }

    DUMP8_D(mobile_addr->address, BT_ADDR_OUTPUT_PRINT_NUM);
    RUNTIME_ASSERT(0,"get_link_id_by_mobile_addr fail %d",support_max_remote_link);

    return MOBILE_LINK_ID_INVALID;
}

static void app_ui_load_mobile_link_from_nv()
{
    uint8_t null_addr[BTIF_BD_ADDR_SIZE] = {0};
    uint8_t nv_mobile_addr_cnt = 0;
    bt_bdaddr_t remote_addr[BT_DEVICE_NUM] = {0};
    uint8_t current_max_support = app_ui_support_max_links();
    bt_status_t status = app_ibrt_nvrecord_get_mobile_addr(remote_addr,&nv_mobile_addr_cnt);

    LOG_I("app_ui: %d nv addr count = %d", status, nv_mobile_addr_cnt);
    // Load nv address as the mobile link default address
    if(status != BT_STS_SUCCESS)
    {
        return;
    }

    if (current_max_support < nv_mobile_addr_cnt) {
        nv_mobile_addr_cnt = current_max_support;
    }
    app_dev_mgr_ux_reload_mobile_instance(&remote_addr[0], nv_mobile_addr_cnt);
    for (uint8_t idx = 0; idx < nv_mobile_addr_cnt; idx++)
    {
        if (memcmp((uint8_t *)&remote_addr[idx].address[0], (uint8_t *)&null_addr[0], BTIF_BD_ADDR_SIZE))
        {
            app_ui_make_mobile_link_sm_by_addr(&remote_addr[idx]);
        }
    }

    app_dev_mgr_ux_reload_mobile_instance(&remote_addr[0], nv_mobile_addr_cnt);
}

static void app_ui_reset_mobile_link_info(void)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    ibrt_ui_share_link_info *share_info;

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        share_info = &p_app_ui_ctx->mobile_sm[idx].peer_share_info;
        share_info->req_hdr.req_type = REQ_NONE;
        share_info->req_hdr.rsp_type = REQ_NONE;
        share_info->link_id = MOBILE_LINK_ID_INVALID;
        share_info->box_event = APP_UI_EV_NONE;
        share_info->mobile_link_status = 0;
        share_info->ibrt_link_status = 0;
        share_info->is_busy = false;
        memset((uint8_t*)&share_info->addr,0,sizeof(bt_bdaddr_t));
    }
}

void app_ui_load_device_from_record_when_no_instance()
{
    int count = app_ui_bt_mobile_device_count();

    if (count == 0) {
        LOG_I("Load from record");
        app_ui_load_mobile_link_from_nv();
    } else {
        LOG_D("Load disallowed by valid instance");
    }

    app_ui_show_local_link_info();
}

static inline void app_ui_link_mgr_sync_flag_init()
{
    if (app_ui_queue_mutex_id == NULL)
    {
        app_ui_queue_mutex_id = osMutexCreate((osMutex(app_ui_queue_mutex)));
    }
}

void app_ui_init_incoming_pending_fifo(void)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();

    kfifo_init(&p_app_ui_ctx->pending_fifo, pending_fifo_buf, PENDING_FIFO_SIZE);
}

void app_ui_push_device_to_pending_list(bt_bdaddr_t *addr)
{
    LOG_I("conn_req_hdl:add conn req to list");

    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    struct kfifo *pkfifo = &p_app_ui_ctx->pending_fifo;

    RUNTIME_ASSERT((PENDING_FIFO_SIZE - kfifo_len(pkfifo)) > sizeof(bt_bdaddr_t),
           "pending fifo is full %d/%d", kfifo_len(pkfifo), sizeof(bt_bdaddr_t));

    kfifo_put(pkfifo, (uint8_t *)addr, sizeof(bt_bdaddr_t));
}

bool app_ui_pop_from_pending_list(bt_bdaddr_t *addr)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    struct kfifo *pkfifo = &p_app_ui_ctx->pending_fifo;

    if (kfifo_len(pkfifo) < sizeof(bt_bdaddr_t))
    {
        return false;
    }

    kfifo_get(pkfifo, (uint8_t *)addr, sizeof(bt_bdaddr_t));
    return true;
}

bool app_ui_get_from_pending_list(bt_bdaddr_t *addr)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    struct kfifo *pkfifo = &p_app_ui_ctx->pending_fifo;

    if (kfifo_len(pkfifo) < sizeof(bt_bdaddr_t))
    {
        return false;
    }

    kfifo_peek_to_buf(pkfifo, (uint8_t *)addr, sizeof(bt_bdaddr_t));
    return true;
}

uint16_t app_ui_pending_conn_req_list_size(void)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    return (kfifo_len(&p_app_ui_ctx->pending_fifo) / sizeof(bt_bdaddr_t));
}

static void app_ui_acl_conn_req_rsp(bt_bdaddr_t *remote, bool accept, uint8_t reason = BTIF_BEC_NO_ERROR)
{
    if(!accept) {
        app_dev_mgr_update_bt_state(APP_DEV_BT_DISCONNECTED, remote, DEVICE_INVALID_ID);
    }
    btif_me_response_acl_conn_req(remote, accept, reason);
}

void app_ui_clr_pending_incoming_conn_req(void)
{
    bt_bdaddr_t pend_addr;

    if (app_ui_pop_from_pending_list(&pend_addr)) {
        LOG_I("app_ui:clr pending conn req");
        app_ui_acl_conn_req_rsp(&pend_addr, false, BTIF_BEC_LIMITED_RESOURCE);
    }
}

bool app_ui_accept_pending_incoming_conn_req(bt_bdaddr_t *addr)
{
    bt_bdaddr_t pend_addr;

    if (app_ui_pop_from_pending_list(&pend_addr))
    {
        if (!memcmp(&pend_addr, addr, sizeof(bt_bdaddr_t)))
        {
            app_ui_set_accepting_device(addr);
            app_ui_acl_conn_req_rsp(addr, true);
            return true;
        }
        app_ui_push_device_to_pending_list(&pend_addr);
    }

    return false;
}

app_ui_btmob_sm_t *app_ui_find_mobile_connect_device(const bt_bdaddr_t *mobile_addr)
{
    nvrec_btdevicerecord *p_device_record = NULL;
    app_ui_btmob_sm_t *p_mobile_link_sm = NULL;
    p_mobile_link_sm = app_ui_find_local_link_info_by_addr(mobile_addr);

    if (p_mobile_link_sm == NULL)
    {
        if (!nv_record_btdevicerecord_find(mobile_addr, &p_device_record))
        {
            LOG_D("record exist");
        }
        else
        {
            btif_device_record_t record;
            memset(&record, 0, sizeof(record));
            record.bdAddr = *mobile_addr;
            nv_record_add(section_usrdata_ddbrecord, (void *)&record);
        }

        p_mobile_link_sm = app_ui_make_mobile_link_sm_by_addr(mobile_addr);
        RUNTIME_ASSERT(p_mobile_link_sm, "allocate mobile link error.");
    }

    return p_mobile_link_sm;
}

uint8_t app_ui_destroy_device_count(void)
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    app_ui_btmob_sm_t *p_mobile_dev = NULL;
    uint8_t destroying_devices_count = 0;

    for (int i = 0; i < support_max_remote_link; i++)
    {
        p_mobile_dev = &p_app_ui_ctx->mobile_sm[i];

        if (p_mobile_dev->is_valid && app_ui_is_destroying_bt_device(p_mobile_dev))
        {
            LOG_I("app_ui:link(%d) is on destroying", i);
            destroying_devices_count++;
        }
    }
    return destroying_devices_count;
}

app_ui_btmob_sm_t *app_ui_get_inactive_bt_device(void)
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    app_ui_btmob_sm_t *p_mobile_dev = NULL;
    app_ui_btmob_sm_t *device = NULL;
    struct BT_DEVICE_T *curr_device = NULL;

    curr_device = app_bt_get_device(app_audio_adm_get_bt_active_device());

    if (curr_device == NULL) {
        return NULL;
    }

    for (int i = 0; i < support_max_remote_link; i++) {
        p_mobile_dev = &p_app_ui_ctx->mobile_sm[i];
        if (p_mobile_dev->is_valid) {
            device = p_mobile_dev;
            if (memcmp(&device->current_addr, &curr_device->remote, sizeof(bt_bdaddr_t)) != 0) {
                return device;
            }
        }
    }
    return device;
}

bool app_ui_has_available_mobile_resource(void)
{
    int max_device_count = app_ui_support_max_links();
    int valid_device_count =  app_ui_bt_mobile_device_count();

    if (max_device_count > valid_device_count) {
        return true;
    } else {
        return false;
    }
}

void app_ui_destroy_all_mobile_instance(void)
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    app_ui_event_t destroy_device{APP_UI_EV_NONE,};
    app_ui_ibrt_pkt destroy_device_pkt;
    uint32_t mask = 0;
    bool need_destroy_device = false;
    // Step 1: Collect all the masks of the devices that need to be destroyed and set the destruction status
    for (int i = 0; i < support_max_remote_link; i++)
    {
        app_ui_btmob_sm_t *p_mobile_dev = &p_app_ui_ctx->mobile_sm[i];
        if (p_mobile_dev->is_valid && !app_ui_is_destroying_bt_device(p_mobile_dev))
        {
            app_ui_set_destroy_state(p_mobile_dev, DESTROY_PROCESSING);
            mask |= (1 << i); // Collect all the device masks that need to be destroyed
            need_destroy_device = true;
#if BLE_AUDIO_ENABLED
            // Perform the BLE disconnection operation on each device
            ble_bdaddr_t ble_addr;
            ble_addr.addr_type = 0;
            memcpy(ble_addr.addr, p_mobile_dev->current_addr.address, 6);
            bt_exec_async_1(false, bes_ble_gap_disconnect_by_addr, bt_alloc_param(&ble_addr));
#endif
        }
    }

    if (need_destroy_device == false)
    {
        return; // There is no equipment to be destroyed
    }

    // Step 2: Send a single event to the queue (consistent with app_ui_destroy_device)
    destroy_device.event = APP_UI_EV_DESTROY_DEVICE;
    destroy_device.mask = mask;
    app_ui_mgr_push_box_evt_into_queue(&destroy_device);

    // Step 3: Send a single notification event (consistent with app_ui_destroy_device)
    destroy_device_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    destroy_device_pkt.ibrt_evt = APP_UI_EV_DESTROY_DEVICE;
    destroy_device_pkt.link_id = MOBILE_LINK_ID_INVALID; // all_link
    app_ui_notify_ui_event((app_ui_evt_pkt *)&destroy_device_pkt);
}

bool app_ui_reconnect_device_ongoing(const bt_bdaddr_t *addr)
{
    if (addr)
    {
        return bts_bt_conn_is_dev_connecting(addr);
    }

    return false;
}

void app_ui_set_enter_pairing_flag(void)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    LOG_I("Prepare pairing start");
    p_app_ui_ctx->enter_pairing = true;
}

void app_ui_clr_enter_pairing_flag(void)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    LOG_I("Prepare pairing done");
    p_app_ui_ctx->enter_pairing = false;
}

bool app_ui_is_enter_pairing_mode(void)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    return p_app_ui_ctx->enter_pairing;
}

// connection request handle
void app_ui_set_accepting_device(const bt_bdaddr_t *addr)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    memcpy(&p_app_ui_ctx->accept_device, addr, sizeof(bt_bdaddr_t));
    p_app_ui_ctx->accepting = true;
    LOG_I("app_ui:set accepting ongoing");
}

bool app_ui_is_accepting_device(const bt_bdaddr_t *addr)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    if (!p_app_ui_ctx->accepting) {
        return false;
    }

    if (memcmp(addr, &p_app_ui_ctx->accept_device, sizeof(bt_bdaddr_t)) == 0) {
        LOG_I("app_ui:the device in accepting");
        return true;
    }

    return false;
}

bool app_ui_custom_disallow_reconn_dev(const bt_bdaddr_t *addr, uint16_t active_event)
{
    auto ext_policy = app_ui_info_ctx()->ext_conn_policy;

    RUNTIME_ASSERT(addr, "Please check para addr");

    if (ext_policy && ext_policy->disallow_start_reconnect_mob_hook) {
        if (ext_policy->disallow_start_reconnect_mob_hook(addr, active_event)) {
            LOG_I("Disallow reconnect mob by ext policy");
            return true;
        }
    }
    return false;
}

bool app_ui_custom_disallow_reconn_tws(void)
{
    auto ext_policy = app_ui_info_ctx()->ext_conn_policy;

    if (ext_policy && ext_policy->disallow_start_reconnect_tws_hook)
    {
        if (ext_policy->disallow_start_reconnect_tws_hook()) {
            LOG_I("Disallow reconnect tws by ext policy");
            return true;
        }
    }
    return false;
}

void app_ui_custom_set_page_para(const bt_bdaddr_t *addr, app_ui_reconn_type_t  reconnect_type, uint16_t page_times, uint32_t *page_timeout, uint32_t *time_to_next_page)
{
    auto ext_policy = app_ui_info_ctx()->ext_conn_policy;
    app_ui_page_para_t upper_page_para;

    ASSERT(addr, "Please check para addr");
    if (ext_policy && ext_policy->set_page_para_hook) {
        memcpy(&upper_page_para.addr, addr, BD_ADDR_LEN);
        upper_page_para.reconnect_type = reconnect_type;
        upper_page_para.page_times = page_times;
        upper_page_para.page_timeout = 0;
        upper_page_para.time_to_next_page = 0;
        ext_policy->set_page_para_hook(&upper_page_para);

        *page_timeout = upper_page_para.page_timeout;
        *time_to_next_page = upper_page_para.time_to_next_page;
    }
    else {
        *page_timeout = 0;
        *time_to_next_page = 0;
    }
    LOG_I("Customer page para: r %d, t %d, time out 0x%x, idle %d", reconnect_type, page_times, *page_timeout, *time_to_next_page);
    return;
}

bool app_ui_clr_accepting_device(const bt_bdaddr_t *addr)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();

    if (!p_app_ui_ctx->accepting)
    {
        LOG_D("app_ui:not wait accepting");
        return false;
    }

    LOG_I("app_ui:current address: %02x:%02x:*:*:*:%02x",
        addr->address[0], addr->address[1], addr->address[5]);

    LOG_I("app_ui:accept address: %02x:%02x:*:*:*:%02x", p_app_ui_ctx->accept_device.address[0],
        p_app_ui_ctx->accept_device.address[1], p_app_ui_ctx->accept_device.address[5]);

    if (memcmp(addr, &p_app_ui_ctx->accept_device, sizeof(bt_bdaddr_t)) != 0)
    {
        LOG_D("app_ui:address not match");
        return false;
    }

    p_app_ui_ctx->accepting = false;
    LOG_I("app_ui:clr accepting ongoing");
    return true;
}

bool app_ui_accept_conn_req_ongoing()
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    return p_app_ui_ctx->accepting;
}

static result_t app_ui_link_que_cached_disc_event(void* ctx, void* data)
{
    app_ui_event_t *cached_event = (app_ui_event_t*)data;

    if(app_ui_is_disconnect_evt(cached_event->event))
    {
        return RET_OK;
    }
    else
    {
        return RET_FAIL;
    }
}

static app_ui_btmob_sm_t* app_ui_find_vaild_sm_not_in_dev_mgr()
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        if(!p_app_ui_ctx->mobile_sm[idx].is_valid)
        {
            continue;
        }

        if (app_dev_mgr_find_device(&p_app_ui_ctx->mobile_sm[idx].current_addr) == NULL ||
            app_dev_mgr_get_dev_link_state(&p_app_ui_ctx->mobile_sm[idx].current_addr) == APP_DEV_INVAILD)
        {
            LOG_I("find in ux_sm,pointer:%p",app_dev_mgr_find_device(&p_app_ui_ctx->mobile_sm[idx].current_addr));
            return &p_app_ui_ctx->mobile_sm[idx];
        }
    }
    LOG_I("not find in ux_sm");
    return NULL;
}


void app_ui_incoming_conn_req_handle(bt_bdaddr_t *addr)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
     POSSIBLY_UNUSED nvrec_btdevicerecord *p_device_record = NULL;
    app_ui_btmob_sm_t *device = app_ui_find_local_link_info_by_addr(addr);
    bool device_idle = false;
    POSSIBLY_UNUSED bool is_new_device = nv_record_btdevicerecord_find(addr, &p_device_record) ? true : false;

    if (app_ui_get_local_box_state() == IBRT_IN_BOX_CLOSED)
    {
        LOG_I("conn_req_hdl:already in box closed");
        app_ui_acl_conn_req_rsp(addr, false, BTIF_BEC_LIMITED_RESOURCE);
        return;
    }

    if (is_new_device && !app_ui_in_pairing_mode())
    {
        LOG_I("conn_req_hdl:accept_new_dev_only_in_pairing");
        app_ui_acl_conn_req_rsp(addr, false, BTIF_BEC_LIMITED_RESOURCE);
        return;
    }

    if (p_app_ui_ctx->super_state == SUPER_STATE_IDLE && app_ui_reconnect_device_ongoing(addr))
    {
        LOG_I("conn_req_hdl:accept for reconnecting");
        app_ui_acl_conn_req_rsp(addr, true);
        return;
    }

    if (app_ui_pending_conn_req_list_size() != 0) {
        LOG_I("conn_req_hdl:pending conn req");
        app_ui_acl_conn_req_rsp(addr, false, BTIF_BEC_LIMITED_RESOURCE);
        return;
    }

    /* Add to list is accept incoming conn req on process */
    if (app_ui_accept_conn_req_ongoing() && memcmp(&p_app_ui_ctx->accept_device, addr, sizeof(bt_bdaddr_t))) {
        LOG_I("conn_req_hdl:pend for accepting");
        app_ui_push_device_to_pending_list(addr);
        return;
    }

    if (p_app_ui_ctx->super_state == SUPER_STATE_RELOAD) {
        LOG_I("conn_req_hdl:pend for reload");
        app_ui_push_device_to_pending_list(addr);
        return;
    }

    if (device && app_ui_btmob_sm_is_idle(device)) {
        device_idle = true;
    }

    if (!device_idle && !app_ui_has_available_mobile_resource())
    {
        app_ui_push_device_to_pending_list(addr);

        if (!device)
        {
            bt_bdaddr_t * dev_mgr_low_prio_addr = app_dev_mgr_find_low_bt_prio_dev((const bt_bdaddr_t *)addr);

            if (dev_mgr_low_prio_addr == NULL)
            {
                LOG_I("low bt prio device not in dev_mgr,try to find in mobile-sm");
                device = app_ui_find_vaild_sm_not_in_dev_mgr();
            }
            else
            {
                LOG_I("low bt prio device success find in dev_mgr,tran to mobile sm");
                device = app_ui_find_local_link_info_by_addr((const bt_bdaddr_t *)dev_mgr_low_prio_addr);
            }
        }

        LOG_I("conn_req_hdl:free the low priority device");

        if (device)
        {
            LOG_I("find low device succecss");
        }
        else
        {
            ASSERT(0,"find low device fail");
        }

        if (!app_ui_destroy_device_count() && device)
        {
            app_ui_destroy_device(&device->current_addr, false);
        }
        return;
    }


    if (p_app_ui_ctx->super_state == SUPER_STATE_IDLE && !app_ui_queue_find_data_ext(&p_app_ui_ctx->box_evt_que,app_ui_link_que_cached_disc_event,NULL)) {
        LOG_I("conn_req_hdl:accept for sm idle");
        app_ui_set_accepting_device(addr);
        app_ui_acl_conn_req_rsp(addr, true);
        return;
    }

    app_ui_push_device_to_pending_list(addr);
}

static bool app_ui_remote_cod_same_as_local(uint8_t *cod)
{
    uint32_t class_of_device = bes_bt_get_class_of_device();
    uint8_t mycod[3];

    mycod[0] = class_of_device & 0xFF;
    mycod[1] = (class_of_device >> 8) & 0xFF;
    mycod[2] = (class_of_device >> 16) & 0xFF;

    LOG_I("-------------My COD=[%02x:%02x:%02x]", mycod[0], mycod[1], mycod[2]);

    if ((mycod[0] == cod[0]) && (mycod[1] == cod[1]) && (mycod[2] == cod[2])) {
        return true;
    }
    return false;
}

bool app_ui_allow_steal_connection()
{
    auto cfg = app_ui_get_config();

    if (app_ui_max_mobile_device_connected()) {
        if (!cfg->support_steal_connection) {
            LOG_I("not support steal in default");
            return false;
        }
#ifdef BT_A2DP_SUPPORT
        if (!cfg->support_steal_connection_in_a2dp_steaming && app_bt_audio_count_streaming_a2dp()) {
            LOG_I("not support steal in a2dp streaming");
            return false;
        }
#endif
#ifdef BT_HFP_SUPPORT
        if (!cfg->support_steal_connection_in_sco && app_bt_audio_count_connected_sco()) {
            LOG_I("not support steal in sco");
            return false;
        }
#endif
    }

    return true;
}

static bool app_ui_capability_request_handler(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req);

bool app_ui_incoming_conn_req_callback(bt_bdaddr_t *addr, uint8_t *cod)
{
    auto ctx = app_ui_info_ctx();
    bool ret = true;

    LOG_I("Incoming device COD=[%02x:%02x:%02x]", cod[0], cod[1], cod[2]);

    auto ext_policy = ctx->ext_conn_policy;

    if (ext_policy && ext_policy->accept_incoming_conn_req_hook)
    {
        if (!ext_policy->accept_incoming_conn_req_hook(addr, cod))
        {
            LOG_I("Reject incoming connection by extra policy");
            app_ui_acl_conn_req_rsp(addr, false, BTIF_BEC_LIMITED_RESOURCE);
            return ret;
        }
    }

    nvrec_btdevicerecord *record = NULL;
    if (nv_record_btdevicerecord_find(addr, &record) &&
         !app_ui_capability_request_handler((void *)addr, 0, true, true))
    {
        LOG_I("reject due to not in pairing mode");
        app_ui_acl_conn_req_rsp(addr, false, BTIF_BEC_PERSONAL_DEVICE);
        return ret;
    }

#if !defined(PLD_SIMU_MASTER) && !defined(PLD_SIMU_SLAVE)
    auto cfg = app_ui_get_config();

    if (cfg->reject_same_cod_device_conn_req && app_ui_remote_cod_same_as_local(cod))
    {
        app_ui_acl_conn_req_rsp(addr, false, BTIF_BEC_PERSONAL_DEVICE);
        return ret;
    }
#endif

    if (!app_ui_allow_steal_connection())
    {
        LOG_I("not support steal connection");
        app_ui_acl_conn_req_rsp(addr, false, BTIF_BEC_PERSONAL_DEVICE);
        return ret;
    }

    if (!app_dev_mgr_bt_conn_request_handle(addr, cod))
    {
        LOG_I("not devices mgr disallow");
        app_ui_acl_conn_req_rsp(addr, false, BTIF_BEC_PERSONAL_DEVICE);
        return ret;
    }

    if (app_ui_in_pairing_mode())
    {
        LOG_I("Phone incoming, in pairing mode");
        app_ui_update_scan_type_policy(SCAN_EV_EXIT_PAIRING);
    }

    app_ui_incoming_conn_req_handle(addr);

    return ret;
}

void app_ui_mobile_ssp_failed_callback(bt_bdaddr_t *addr)
{
    LOG_I("ssp failed");
    return;
}

bool app_ui_incoming_sco_req_callback(uint8_t device_id, void *addr)
{
    bt_bdaddr_t *remote_addr = (bt_bdaddr_t *)addr;
    app_ui_btmob_sm_t *device = app_ui_find_local_link_info_by_addr(remote_addr);
    bt_ui_role_t role = bts_core_get_ui_role();

    if (device == NULL || addr == NULL)
    {
        LOG_D("app_ui:no found any device");
        return true;
    }

    /*
     * In some 1-bring-2 situations, when original master side recieves a close box evt,
     * it would commence role switch first and then disconnect the link, but one last mobile link still exits,
     * so there would be one mobile link on per-side, if both sides recieve a sco incoming reqeust at this time,
     * controller will crash down. So we need reject the sco request on the orginal master side which started case close.
     * */
    if (device->active_evt == APP_UI_EV_CASE_CLOSE)
    {
        LOG_I("app_ui:reject sco when case close running");
        return false;
    }

    /*
     * In some utmost cases, we need reject sco inming on UI slave side to avoid situation above occuring
     * */
     if (role == BT_IBRT_SLAVE)
    {
        LOG_I("app_ui:reject sco when current role is slave");
        return false;
    }

    return true;
}

bool app_ui_incoming_extra_conn_req_callback(uint8_t *addr, uint8_t *cod)
{
    auto cfg = app_ui_get_config();
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    bt_bdaddr_t *remote = (bt_bdaddr_t *)addr;

    LOG_I("extra_conn_req_hdl:incoming device COD=[%02x:%02x:%02x]", cod[0], cod[1], cod[2]);

    nvrec_btdevicerecord *record = NULL;
    if (nv_record_btdevicerecord_find(remote, &record) &&
         !app_ui_capability_request_handler((void *)remote, 0, true, true))
    {
        LOG_I("ibrt_core:reject dev link due to not in pairing mode");
        app_ui_acl_conn_req_rsp(remote, false, BTIF_BEC_PERSONAL_DEVICE);
        return false;
    }

    if (cfg->reject_same_cod_device_conn_req && app_ui_remote_cod_same_as_local(cod))
    {
        app_ui_acl_conn_req_rsp(remote, false, BTIF_BEC_PERSONAL_DEVICE);
        return false;
    }

    if (app_ui_pending_conn_req_list_size())
    {
        LOG_I("extra_conn_req_hdl:already handle one, reject the extra");
        app_ui_acl_conn_req_rsp(remote, false, BTIF_BEC_LIMITED_RESOURCE);
        return false;
    }

    if (app_ui_accept_conn_req_ongoing() && memcmp(&p_app_ui_ctx->accept_device, addr, sizeof(bt_bdaddr_t)))
    {
        LOG_I("extra_conn_req_hdl:pend for accepting");
        app_ui_push_device_to_pending_list((bt_bdaddr_t *)addr);
        return true;
    }

    if (app_ui_find_local_link_info_by_addr((const bt_bdaddr_t *)addr))
    {
        /* extra incoming conn req dev already in mob-sm, should accept*/
        LOG_I("extra_conn_req_hdl:warning, fake steal connection!!! ");
        app_dev_mgr_bt_conn_request_handle((bt_bdaddr_t *)addr, cod);
        return true;
    }

    if (!app_ui_allow_steal_connection())
    {
        LOG_I("extra_conn_req_hdl:reject due to not support steal connection");
        app_ui_acl_conn_req_rsp(remote, false, BTIF_BEC_LIMITED_RESOURCE);
        return false;
    }

    if (!app_dev_mgr_bt_conn_request_handle((bt_bdaddr_t *)addr, cod))
    {
        LOG_I("reject due to not devices mgr disallow");
        app_ui_acl_conn_req_rsp((bt_bdaddr_t *)addr, false, BTIF_BEC_PERSONAL_DEVICE);
        return false;
    }

    if (app_ui_reconnect_device_ongoing((bt_bdaddr_t *)addr))
    {
        LOG_I("extra_conn_req_hdl:conn_req addr is already in state machine");
        return true;
    }

    return true;
}

void app_ui_ready_to_accept_pending_conn_req(void)
{
    bt_bdaddr_t pendAddr;

    if (app_ui_pop_from_pending_list(&pendAddr))
    {
        LOG_I("conn_req_hdl:handle pending request");
        app_ui_incoming_conn_req_handle(&pendAddr);
    }
}

void app_ui_conn_req_handle_on_connection_complete(const bt_bdaddr_t *addr, uint8_t reason_code)
{
    LOG_I("app_ui:%d, will send phone connect event", reason_code);
    /* will report phone connect to ui */
    if (reason_code == IBRT_UI_NO_ERROR)
    {
        return;
    }

    if (!app_ui_clr_accepting_device(addr))
    {
        return;
    }

    if (app_ui_pending_conn_req_list_size() == 0) {
        if (app_ui_in_pairing_mode()) {
            app_ui_update_dev_pairing_state(false);
            app_ui_update_scan_type_policy(SCAN_EV_ENTER_PAIRING);
        }
    }

    app_ui_ready_to_accept_pending_conn_req();
}

void app_ui_connection_complete_callback(const bt_bdaddr_t* addr, uint8_t error_code)
{
    bt_bdaddr_t pend_addr;

    if (app_ui_pop_from_pending_list(&pend_addr))
    {
        if (!memcmp(&pend_addr, addr, sizeof(bt_bdaddr_t)))
        {
            LOG_D("app_ui:err_code 0x%x clear pending list", error_code);
        }
        else
        {
            LOG_D("app_ui:addr not match pend_addr, not clear");
            LOG_D("pend_addr: %02x:%02x:xx:xx:%02x:%02x",
                  pend_addr.address[0], pend_addr.address[1],
                  pend_addr.address[4], pend_addr.address[5]);
            app_ui_push_device_to_pending_list(&pend_addr);
        }
    }

    app_ui_conn_req_handle_on_connection_complete(addr, error_code);
}

static bool app_ui_is_curr_side_all_le_device_evt_complete()
{
#if BLE_AUDIO_ENABLED
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    for (int i = 0; i <= support_max_remote_link; i++)
    {
        le_device_sm *device = &p_app_ui_ctx->le_device[i];

        if (!device->used)
        {
            continue;
        }

        if (le_device_is_running(device) || !app_ui_queue_empty(&device->evt_que))
        {
            LOG_I("app_ui:le link(%d) is running", device->id);
            return false;
        }
    }
#endif

#ifdef BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH
    if(bt_svc_tws_ble_switch_link_check())
    {
        LOG_I("[%s][%d]: ", __FUNCTION__, __LINE__);
        return false;
    }
#endif

    return true;
}

static bool app_ui_is_curr_side_busy_link_not_connected()
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        if(!p_app_ui_ctx->mobile_sm[idx].is_valid)
        {
            continue;
        }
        if((!app_ui_btmob_sm_is_idle(&p_app_ui_ctx->mobile_sm[idx]))
           || !app_ui_queue_empty(&p_app_ui_ctx->mobile_sm[idx].link_evt_que))
        {
            LOG_I("app_ui:local link =%d,is busy,reason:%d,%d",idx,
                  app_ui_btmob_sm_is_idle(&p_app_ui_ctx->mobile_sm[idx]),
                  app_ui_queue_empty(&p_app_ui_ctx->mobile_sm[idx].link_evt_que));

            if (!bts_ibrt_conn_is_ibrt_connected(&p_app_ui_ctx->mobile_sm[idx].current_addr))
            {
                LOG_I("app_ui:device-%d is busy but not connected.", p_app_ui_ctx->mobile_sm[idx].link_id);
                continue;
            }
            return false;
        }
    }

    return true;
}

POSSIBLY_UNUSED static bool app_ui_check_other_link_evt_run_complete(uint16_t link_id)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_btmob_sm_t *p_mobile_link = NULL;

    for(uint8_t link_id_iter = 0; link_id_iter < support_max_remote_link; link_id_iter++)
    {
        p_mobile_link = &p_app_ui_ctx->mobile_sm[link_id_iter];
        if(link_id_iter == link_id && link_id != 0xFF)
        {
            continue;
        }
        if(!p_mobile_link->is_valid)
        {
            continue;
        }

        if (app_ui_btmob_sm_is_hold_run_permission(p_mobile_link) || !app_ui_btmob_sm_is_idle(p_mobile_link))
        {
            LOG_I("app_ui:link %d run evt ongoing",p_mobile_link->link_id);
            return false;
        }
        if(!app_ui_queue_empty(&p_mobile_link->link_evt_que))
        {
            app_ui_queue_foreach(
                &p_app_ui_ctx->mobile_sm[link_id_iter].link_evt_que,app_ui_foreach_print_queue_event,NULL);
            LOG_I("app_ui:link %d que is not empty",link_id_iter);
            return false;
        }
        if( bts_tws_channel_is_connected()
            && p_mobile_link->peer_share_info.is_busy
            && !app_ui_queue_empty(&p_mobile_link->link_evt_que))
        {
            LOG_I("app_ui:link %d busy status %d",link_id_iter,p_mobile_link->peer_share_info.is_busy);
            return false;
        }
    }

#if BLE_AUDIO_ENABLED
    for (int i = 0; i <= support_max_remote_link; i++)
    {
        le_device_sm *device = &p_app_ui_ctx->le_device[i];

        if (!device->used)
        {
            continue;
        }

        if (le_device_is_running(device) || !app_ui_queue_empty(&device->evt_que))
        {
            LOG_I("app_ui:le link(%d) is running", device->id);
            return false;
        }
    }
#endif

    return true;
}

static bool app_ui_all_mobile_link_is_disconnected()
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int i = 0; i < support_max_remote_link; i++) {
        if (!p_app_ui_ctx->mobile_sm[i].is_valid) {
            continue;
        }

        if (bts_bt_if_is_dev_link_connected(&p_app_ui_ctx->mobile_sm[i].current_addr) ||
            bts_ibrt_conn_is_ibrt_connected(&p_app_ui_ctx->mobile_sm[i].current_addr)) {
            return false;
        }

        if (app_ui_btmob_sm_is_hold_run_permission(&p_app_ui_ctx->mobile_sm[i]) ||
            !app_ui_btmob_sm_is_idle(&p_app_ui_ctx->mobile_sm[i])) {
            LOG_I("app_ui:link %d run evt ongoing", p_app_ui_ctx->mobile_sm[i].link_id);

            return false;
        }

        if (!app_ui_queue_empty(&p_app_ui_ctx->mobile_sm[i].link_evt_que)) {
            LOG_I("app_ui:link %d que is not empty", p_app_ui_ctx->mobile_sm[i].link_id);
            return false;
        }
    }

    return true;
}

static void app_ui_clear_link_queue_cached_event(const app_ui_event_t *trigger_evt,
                                                    app_ui_btmob_sm_t *mobile_link)
{
    app_ui_event_t link_que_first_evt = {APP_UI_EV_NONE,};
    app_ui_event_t link_que_last_evt = {APP_UI_EV_NONE,};
    uint8_t left_event_count = 0;

    if(!app_ui_is_high_priority_event(trigger_evt->event))
    {
        return;
    }

    if((mobile_link->active_evt != APP_UI_EV_NONE)
       && (mobile_link->active_evt == trigger_evt->event))
    {
        return;
    }

    app_ui_queue_front(&mobile_link->link_evt_que,&link_que_first_evt);
    app_ui_queue_back(&mobile_link->link_evt_que,&link_que_last_evt);
    LOG_I("app_ui:L_Q (%d) queue size = %d first event = %s last event = %s",
        mobile_link->link_id,
        app_ui_queue_size(&mobile_link->link_evt_que),
        app_ui_event_to_string(link_que_first_evt.event),
        app_ui_event_to_string(link_que_last_evt.event));

    // run directlly
    if(app_ui_btmob_sm_is_idle(mobile_link)
       && !mobile_link->peer_share_info.is_busy)
    {
        if(app_ui_queue_size(&mobile_link->link_evt_que) > 1)
        {
            app_ui_queue_init(&mobile_link->link_evt_que);
            app_ui_btmob_sm_push_event_to_link_queue(mobile_link,&link_que_last_evt);
        }
        return; //only keep high priority event
    }

    // There are only two cases, either the local side is running or the peer side is running
    if(mobile_link->active_evt != APP_UI_EV_NONE)
    {
        left_event_count = 2; //keep current running event & high priority event

    }
    else
    {
        if(app_ui_queue_empty(&mobile_link->link_evt_que))
        {
            left_event_count = 0;

            return;
        }
        left_event_count = 1; //only keep high priority event
    }

    LOG_I("app_ui:L_Q allow left size=%d",left_event_count);
    if(left_event_count == 1)
    {
        app_ui_queue_init(&mobile_link->link_evt_que);
        app_ui_btmob_sm_push_event_to_link_queue(mobile_link,&link_que_last_evt);
    }
    else if(left_event_count == 2)
    {
        app_ui_queue_init(&mobile_link->link_evt_que);
        app_ui_btmob_sm_push_event_to_link_queue(mobile_link,&link_que_first_evt);
        app_ui_btmob_sm_push_event_to_link_queue(mobile_link,&link_que_last_evt);
    }
}

/*
 * case close event/TWS pairing/freeman mode as the high priority event should interrupt
 * pending state and clear queue event except for current running event.
*/
static void app_ui_start_handle_mobile_link_event(const app_ui_event_t *trigger_evt)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for(uint8_t link_idx = 0; link_idx < support_max_remote_link; link_idx++)
    {
        app_ui_event_t next_excute_evt = {APP_UI_EV_NONE,};
        app_ui_btmob_sm_t *p_mobile_link_sm = &p_app_ui_ctx->mobile_sm[link_idx];
        LOG_I("app_ui:link %d busy status L,P = %d,%d", link_idx,\
            p_mobile_link_sm->hold_run_permission,p_mobile_link_sm->peer_share_info.is_busy);

        if(!p_mobile_link_sm->is_valid)
        {
            continue;
        }

        /*
         * if event mask != 0,it means that this event does not belong to all links,but to one link.
        */
        if((trigger_evt->mask != 0) && !(trigger_evt->mask &(0x1 << link_idx)))
        {
            LOG_D("app_ui:this is not link %d's event",link_idx);
            continue;
        }

        // Hight priority event clear link queue
        app_ui_clear_link_queue_cached_event(trigger_evt,p_mobile_link_sm);

        LOG_I("app_ui:start mobile sm(%d),L & P busy status %d,%d",link_idx,\
                !app_ui_btmob_sm_is_idle(p_mobile_link_sm),\
                p_mobile_link_sm->peer_share_info.is_busy);

        if(!app_ui_btmob_sm_is_idle(p_mobile_link_sm))
        {
            LOG_I("app_ui:break run due to local %d is busy",link_idx);
            continue;
        }

        if (p_app_ui_ctx->mobile_sm[link_idx].peer_event_state == PEER_INTERMEDIATE_SENT)
        {
            LOG_I("app_ui:mobile_link %d already let peer run", p_app_ui_ctx->mobile_sm[link_idx].link_id);
            continue;
        }

        if(p_mobile_link_sm->peer_share_info.is_busy)
        {
            if((trigger_evt->event == APP_UI_EV_CASE_CLOSE
                || trigger_evt->event == APP_UI_EV_KEEP_ONLY_MOB_LINK
                || trigger_evt->event == APP_UI_EV_ALL_DISCONNECT_SIG
                || trigger_evt->event == APP_UI_EV_SYS_SHUTDOWN
                || trigger_evt->event == APP_UI_EV_EXIT_EARBUD_MODE
                || trigger_evt->event == APP_UI_EV_ALL_BT_DISCONNECT_SIG)
                && (!bts_ibrt_conn_is_ibrt_connected(&p_mobile_link_sm->current_addr)))
            {
                LOG_I("app_ui:link %d force run case close evt",link_idx);
            }
            else
            {
                LOG_I("app_ui:break run due to peer %d is busy,evt = %s",link_idx,\
                    app_ui_event_to_string((app_ui_evt_t)p_mobile_link_sm->peer_share_info.box_event));
                continue;
            }
        }

        /*
            * mobile thread will peek next event which just pushed by mgr thread.
        */
        if(app_ui_queue_empty(&p_mobile_link_sm->link_evt_que))
        {
            LOG_I("app_ui:evt 0x%x already run",trigger_evt->event);
            continue;
        }

        app_ui_queue_front(&p_mobile_link_sm->link_evt_que,&next_excute_evt);
        if(next_excute_evt.event != trigger_evt->event)
        {
            LOG_I("app_ui:link %d (mask:0x%x) waiting last evt %s,%s",link_idx,\
                    trigger_evt->mask,
                    app_ui_event_to_string(next_excute_evt.event),
                    app_ui_event_to_string(trigger_evt->event));
            continue;
        }

        /* Limitation, only one device can initiate paging,HCI layer start page one by one */
        LOG_I("app_ui:mob(%d) will run evt=%s, addr: %02x:%02x:*:*:*:%02x",
            link_idx, app_ui_event_to_string(next_excute_evt.event), p_mobile_link_sm->current_addr.address[0],
            p_mobile_link_sm->current_addr.address[1], p_mobile_link_sm->current_addr.address[5]);

        app_ui_mobile_push_evt_to_cache(p_mobile_link_sm,next_excute_evt.event);
    }
}

/*
 * responsible for push local event into each mobile link queue.
*/
static void app_ui_mobile_link_evt_productor()
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_event_t usr_trigger_evt = {APP_UI_EV_NONE,};
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    bool startup_mobile_sm = false;
    // uint8_t q_size_1, q_size_2 = 0;

    // protect customer thread and mgr thread write/read mgr queue at the same time.
    osMutexWait(app_ui_queue_mutex_id, osWaitForever);
    if (app_ui_queue_empty(&p_app_ui_ctx->box_evt_que))
    {
        LOG_D("app_ui:mgr queue is empty!");
        osMutexRelease(app_ui_queue_mutex_id);
        return;
    }

    // q_size_1 = app_ui_queue_size(&p_app_ui_ctx->box_evt_que);
    app_ui_queue_front(&p_app_ui_ctx->box_evt_que, &usr_trigger_evt);
    app_ui_queue_pop(&p_app_ui_ctx->box_evt_que);
    osMutexRelease(app_ui_queue_mutex_id);
    LOG_I("app_ui:super product event(mask:0x%x) %s,%d,%d", usr_trigger_evt.mask,
          app_ui_event_to_string(usr_trigger_evt.event), p_app_ui_ctx->super_state, p_app_ui_ctx->trans_reason);

    // LOG_I("app_ui:que size change %d->%d",q_size_1,q_size_2);
    for (int idx = 0; idx < support_max_remote_link; idx++)
    {

        if (!p_app_ui_ctx->mobile_sm[idx].is_valid)
        {
            LOG_D("app_ui:invaild mobile link %d", p_app_ui_ctx->mobile_sm[idx].link_id);
            continue;
        }

        if (usr_trigger_evt.mask != 0)
        {

            if (usr_trigger_evt.mask & (1 << p_app_ui_ctx->mobile_sm[idx].link_id))
            {
                LOG_I("app_ui:push evt %s to link(%d) link_que",
                    app_ui_event_to_string(usr_trigger_evt.event), p_app_ui_ctx->mobile_sm[idx].link_id);
                app_ui_btmob_sm_push_event_to_link_queue(&p_app_ui_ctx->mobile_sm[idx], &usr_trigger_evt);
                startup_mobile_sm = true;
            }
        }
        else
        {
            app_ui_btmob_sm_push_event_to_link_queue(&p_app_ui_ctx->mobile_sm[idx], &usr_trigger_evt);
            startup_mobile_sm = true;
        }

    }

    if (startup_mobile_sm)
    {
        app_ui_start_handle_mobile_link_event(&usr_trigger_evt);
    }
    else
    {
        /* that means this device already destroyed. So make notify event to drive super state machine. */
        if (usr_trigger_evt.mask != 0)
        {
            for (int idx = 0; idx < support_max_remote_link; idx++)
            {
                if (usr_trigger_evt.mask & (1 << idx))
                {
                    LOG_D("app_ui:fake runcomplete due to device(%d) already destroyed", idx);
                    app_ui_send_mobile_run_complete_event(idx, usr_trigger_evt.event);
                }
            }
        }
    }
#if BLE_AUDIO_ENABLED
    startup_mobile_sm = false;
    if (usr_trigger_evt.mask == 0)
    {
        for (int idx = 0; idx <= support_max_remote_link; idx++)
        {
            if (p_app_ui_ctx->le_device[idx].used)
            {
                app_ui_queue_push(&p_app_ui_ctx->le_device[idx].evt_que, &usr_trigger_evt);
                startup_mobile_sm = true;
            }
        }
    }

    if (startup_mobile_sm)
    {
        app_ui_start_handle_le_link_event(&usr_trigger_evt);
    }
#endif
}

static bool app_ui_super_state_start_exchange_info(app_ui_evt_t trigger_evt,
                                                   uint8_t link_id = MOBILE_LINK_ID_INVALID,
                                                   uint16_t retry_cnt = 0)
{
    LOG_I("app_ui:Ex_If start, trigger_evt %s ", app_ui_event_to_string(trigger_evt));
    if (trigger_evt == APP_UI_EV_NONE || app_ui_is_peer_event(trigger_evt)) {
        return false;
    }

    if (app_ui_is_both_sides_reload_complete() &&
        app_ui_start_exchange_info(trigger_evt, link_id, retry_cnt)) {
        return true;
    } else {
        return false;
    }
}

static bool check_user_event_match_queue(app_ui_evt_t evt)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    if (app_ui_is_user_action_event(evt)) {
        app_ui_event_t usr_trigger_evt = {APP_UI_EV_NONE,};
        app_ui_queue_front(&p_app_ui_ctx->box_evt_que, &usr_trigger_evt);

        p_app_ui_ctx->tran_trigger_evt = usr_trigger_evt.event;
        LOG_I("usr_trigger_evt.event %d evt %d",usr_trigger_evt.event,evt);
        if (usr_trigger_evt.event != evt) {
            LOG_D("app_ui:warning, user evt not in queue, skip, loop next");
            app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
            return false;
        }
    }
    return true;
}

static bool _event_need_tws_connection(app_ui_evt_t evt)
{
    if (bts_core_is_freeman_mode()) {
        LOG_D("Freeman mode, no need tws connection");
        return false;
    }

    if (bts_tws_peer_earbuds_addr_null()) {
        LOG_D("Peer addr is invalid, no need tws connection");
        return false;
    }

    if (evt == APP_UI_EV_CASE_OPEN || evt == APP_UI_EV_TWS_PAIRING || evt == APP_UI_EV_TWS_RECONNECT) {
        return true;
    }

    if (evt == APP_UI_EV_AUTO_CONNECT_SIG
        || evt == APP_UI_EV_TWS_CONNECT_SIG)
    {
        return true;
    }

    return false;
}

static bool _event_need_tws_disconnection(app_ui_evt_t evt)
{
    if (evt == APP_UI_EV_CASE_CLOSE || evt == APP_UI_EV_FREE_MAN_MODE ||
        evt == APP_UI_EV_SYS_SHUTDOWN ||
        evt == APP_UI_EV_KEEP_ONLY_MOB_LINK || evt == APP_UI_EV_EXIT_EARBUD_MODE ||
        evt == APP_UI_EV_ALL_DISCONNECT_SIG)
        return true;
    return false;
}

static void _common_event_handle_on_idle(app_ui_evt_t evt, uint8_t link_id)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    bta_tws_attributes_t *p_app_ui_config = app_ui_get_config();
    if (!bts_tws_channel_is_connected()) {
        if (_event_need_tws_connection(evt)) {
            app_ui_mgr_super_state_transition(SUPER_STATE_W4_TWS, evt);
            app_ui_tws_sm_handle_event(evt);
        } else if (app_ui_bt_mobile_device_count()) {
            app_ui_mgr_super_state_transition(SUPER_STATE_W4_DEVICE, evt, WAIT_ALL_LINK_IDLE);
        } else {
            app_ui_queue_pop(&p_app_ui_ctx->box_evt_que);
            if (p_app_ui_config->enter_pairing_on_empty_record && app_ui_is_reconnect_evt(evt)) {
                app_ui_enter_pairing_mode_ext();
            }
            app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
        }
    } else {
        if (app_ui_bt_mobile_device_count()) {
            if (app_ui_super_state_start_exchange_info(evt, link_id)) {
                app_ui_mgr_super_state_transition(SUPER_STATE_EXCHANGE_INFO, evt);
            } else {
                app_ui_mgr_super_state_transition(SUPER_STATE_W4_DEVICE, evt, WAIT_ALL_LINK_IDLE);
            }
        } else {
            app_ui_queue_pop(&p_app_ui_ctx->box_evt_que);
            if (_event_need_tws_disconnection(evt)) {
                app_ui_mgr_super_state_transition(SUPER_STATE_W4_TWS, evt);
                app_ui_tws_sm_handle_event(evt);
            } else {
                if (p_app_ui_config->enter_pairing_on_empty_record && app_ui_is_reconnect_evt(evt)) {
                    app_ui_enter_pairing_mode_ext();
                }
                app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
            }
        }
    }
}

static void _common_event_handle_on_mob_run_complete(app_ui_evt_t evt)
{
    bta_tws_attributes_t *cfg = app_ui_get_config();
    nvrec_btdevicerecord* l_NvRecord;
    int record_num = nv_record_get_paired_dev_list(&l_NvRecord);
    int mobile_paired_num = 0;

    for (int i = 0; i < record_num; i++)
    {
        ibrt_link_type_e link_type = app_tws_ibrt_get_link_type_by_addr(&l_NvRecord[i].record.bdAddr);

        if (link_type == MOBILE_LINK)
        {
            mobile_paired_num++;
        }
    }

    if (_event_need_tws_disconnection(evt))
    {
        if (bts_tws_channel_is_connected())
        {
            app_ui_mgr_super_state_transition(SUPER_STATE_W4_TWS, evt);
            app_ui_tws_sm_handle_event(evt);
        }
        else
        {
            app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
        }
    }
    else
    {
        if (cfg->enter_pairing_on_empty_record &&
            !app_ui_pending_conn_req_list_size() &&
            mobile_paired_num == 0)
        {
            app_ui_enter_pairing_mode_ext();
        }
        app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
    }
}

void app_ui_super_idle_state_on_evt(app_ui_evt_t evt,app_ui_evt_t extra_evt,uint8_t link_id)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    bta_tws_attributes_t *cfg = app_ui_get_config();
    LOG_I("[SUPER-FSM]:idle state on evt=%s",app_ui_event_to_string(evt));

    if (!check_user_event_match_queue(evt))
        return;

    if ((evt & IBRT_MGR_BOX_EVT_MASK) == IBRT_MGR_BOX_EVT_MASK) {
        best_mgr_pre_handle_box_event_hook(evt);
    }

    if(app_ui_is_peer_event(evt))
    {
        _common_event_handle_on_idle(evt, link_id);
        return;
    }

    switch(evt)
    {
        case APP_UI_EV_BESAUD_CONNECTED:
            app_ui_state_on_tws_connect();
            break;
        case APP_UI_EV_CASE_OPEN:
            app_ui_tws_sm_reset_timers();
            if (cfg->open_without_auto_reconnect) {
                app_ui_load_device_from_record_when_no_instance();
                app_ui_update_scan_type_policy(SCAN_EV_ENABLE);
                app_ui_queue_pop(&p_app_ui_ctx->box_evt_que);
                app_ui_event_run_complete_callback(evt);
                break;
            }
        //fall through
        case APP_UI_EV_AUTO_CONNECT_SIG:
        {
            if (bts_tws_channel_is_connected())
            {
                app_ui_update_scan_type_policy(SCAN_EV_ENABLE);

                if (p_app_ui_ctx->need_reload && p_app_ui_ctx->peer_reload_complete == false)
                {
                    if (bts_core_get_ui_role() == BT_IBRT_MASTER || \
                        (app_ui_get_peer_box_state() > IBRT_IN_BOX_OPEN && app_ui_get_local_box_state() <= IBRT_IN_BOX_OPEN))
                    {
                        app_ui_share_info_callback();
                    }
                    app_ui_mgr_super_state_transition(SUPER_STATE_W4_TWS, evt);
                    break;
                }
            }
            else
            {
                app_ui_load_device_from_record_when_no_instance();
                app_ui_update_scan_type_policy(SCAN_EV_ENABLE);
            }
        }
        //fall through
        case APP_UI_EV_UNDOCK:
        case APP_UI_EV_WEAR_UP:
        case APP_UI_EV_DOCK:
        case APP_UI_EV_WEAR_DOWN:
            _common_event_handle_on_idle(evt, link_id);
            break;
        case APP_UI_EV_CASE_CLOSE:
        //fall through
        case APP_UI_EV_KEEP_ONLY_MOB_LINK:
        case APP_UI_EV_ALL_DISCONNECT_SIG:
        case APP_UI_EV_SYS_SHUTDOWN:
        case APP_UI_EV_EXIT_EARBUD_MODE:
        case APP_UI_EV_ALL_BT_DISCONNECT_SIG:
            app_ui_clear_reconnect_timer();
        //fall through
        case APP_UI_EV_TWS_PAIRING:
            if (evt == APP_UI_EV_TWS_PAIRING && !bts_tws_peer_earbuds_addr_null()) {
                app_ibrt_conn_clear_freeman_enable();
            }
            _common_event_handle_on_idle(evt, link_id);
            break;
        case APP_UI_EV_FREE_MAN_MODE:
            app_ibrt_conn_set_freeman_enable();
            _common_event_handle_on_idle(evt, link_id);
            break;
        case APP_UI_EV_PHONE_CONNECT:
            /* for the timing issue, report phone connect after execute close box */
            if (app_ui_get_local_box_state() == IBRT_IN_BOX_CLOSED)
            {
                app_ui_queue_pop(&p_app_ui_ctx->box_evt_que);
                app_ui_destroy_device(&p_app_ui_ctx->mobile_sm[link_id].current_addr, false);
                break;
            }
            app_ui_mgr_super_state_transition(SUPER_STATE_W4_DEVICE, evt, WAIT_ALL_LINK_IDLE);
            break;
        case APP_UI_EV_TWS_RECONNECT:
        case APP_UI_EV_TWS_CONNECT_SIG:
            if (app_ui_is_both_sides_reload_complete())
            {
                app_ui_queue_pop(&p_app_ui_ctx->box_evt_que);
                app_ui_event_run_complete_callback(evt);
                break;
            }
        //fall through
        case APP_UI_EV_MOBILE_RECONNECT:
        case APP_UI_EV_DESTROY_DEVICE:
        case APP_UI_EV_DELETE_RECORD:
        case APP_UI_EV_USER_SWITCH2MASTER:
        case APP_UI_EV_USER_SWITCH2SLAVE:
            _common_event_handle_on_idle(evt, link_id);
            break;
        case APP_UI_EV_MOBILE_RUN_COMPLETE:
            if ((extra_evt == APP_UI_EV_CASE_CLOSE)
                && app_ui_is_all_bt_link_evt_complete()) {
                _common_event_handle_on_mob_run_complete(extra_evt);
            }
            break;
        default:
            LOG_D("app_ui:idle state ignore evt=%s",app_ui_event_to_string(evt));
            break;
    }
}

void app_ui_super_w4_tws_state_on_evt(app_ui_evt_t evt,app_ui_evt_t extra_evt)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    app_ui_event_t current_event = {APP_UI_EV_NONE,};
    bta_tws_attributes_t *p_app_ui_config = app_ui_get_config();

    app_ui_queue_front(&p_app_ui_ctx->box_evt_que,&current_event);
    LOG_I("[SUPER-FSM]:w4 tws state on evt=%s,%s,reason=%d",app_ui_event_to_string(evt),
        app_ui_event_to_string(extra_evt),p_app_ui_ctx->trans_reason);

    LOG_I("app_ui:front box event is %s",app_ui_event_to_string(current_event.event));

    switch(evt)
    {
        case APP_UI_EV_BESAUD_CONNECTED:
            app_ui_state_on_tws_connect();
            break;
        case APP_UI_EV_TWS_FSM_IGNORE:
            LOG_D("app_ui:TWS no need to handle evt %s",app_ui_event_to_string(extra_evt));
        //fall through
        case APP_UI_EV_TW_DISCONNECTED:
            if (_event_need_tws_disconnection(p_app_ui_ctx->tran_trigger_evt)) {
                app_ui_mgr_super_state_transition(SUPER_STATE_IDLE,APP_UI_EV_NONE,EVENT_RUN_COMPLETE);
                break;
            }
        //fall through
        case APP_UI_EV_TW_CONNECTING_FAILURE:
            if (app_ui_bt_mobile_device_count() == 0)
            {
                if (p_app_ui_config->enter_pairing_on_empty_record || extra_evt == APP_UI_EV_TWS_PAIRING) {
                    app_ui_enter_pairing_mode_ext();
                }
                app_ui_queue_pop(&p_app_ui_ctx->box_evt_que);
                app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
            }
            else if (extra_evt == APP_UI_EV_TWS_RECONNECT)
            {
                app_ui_queue_pop(&p_app_ui_ctx->box_evt_que);
                app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
            }
            else
            {
                app_ui_mgr_super_state_transition(SUPER_STATE_W4_DEVICE, extra_evt, WAIT_ALL_LINK_IDLE);
            }
        default:
            break;
    }
}

void app_ui_super_w4_device_state_on_evt(app_ui_evt_t evt, app_ui_evt_t extra_evt)
{
    auto ctx = app_ui_info_ctx();
    app_ui_evt_t active_evt = ctx->tran_trigger_evt;
    app_ui_event_t current_event = {APP_UI_EV_NONE,};

    app_ui_queue_front(&ctx->box_evt_que, &current_event);
    LOG_I("[SUPER-FSM]:w4 device state on evt=%s,%s,reason=%d,front box evt=%s,active evt=%s",
        app_ui_event_to_string(evt),
        app_ui_event_to_string(extra_evt),
        ctx->trans_reason,
        app_ui_event_to_string(current_event.event),
        app_ui_event_to_string(active_evt));

    switch(evt)
    {
        case APP_UI_EV_BESAUD_CONNECTED:
            app_ui_state_on_tws_connect();
            break;

        case APP_UI_EV_MOBILE_RUN_COMPLETE:

            if (app_ui_high_priority_event_need_self_run_complete(extra_evt))
            {
                LOG_D("w4-device:high_priority event wait self run_complete");
                break;
            }

            if (_event_need_tws_disconnection(active_evt))
            {

                if (app_ui_is_all_bt_link_evt_complete() && app_ui_is_curr_side_all_le_device_evt_complete())
                {
                    LOG_I("w4-device:all device run complete, will loop next event");
                    _common_event_handle_on_mob_run_complete(active_evt);
                }
            }
            else if (app_ui_is_all_bt_link_evt_complete())
            {
                LOG_I("app_ui:all device run complete, will loop next event");
                _common_event_handle_on_mob_run_complete(active_evt);
            }
            else if (app_ui_is_curr_side_busy_link_not_connected())
            {

                if (app_ui_is_high_priority_event(active_evt))
                {
                    LOG_I("w4-device:high priority event should wait all device idle");
                }
                else if(!app_ui_is_all_bt_link_not_in_peer_process())
                {
                    LOG_I("w4-device:peer event is processing wait process done");
                }
                else
                {
                    LOG_I("w4-device:busy device is not connected, just loop next event");
                    _common_event_handle_on_mob_run_complete(active_evt);
                }
            }
            else
            {
                LOG_I("w4-device:wait other devices run complete");
            }

            break;
        default:
            break;
    }
}

static void app_ui_send_reload_complete_event(void)
{
    app_ui_evt_pkt evt;
    evt.ibrt_event.header.type = APP_UI_EVENT_OPERATION_STATE;
    evt.ibrt_event.ibrt_evt = APP_UI_EV_PEER_RELOAD_COMPLETE;
    app_ui_notify_ui_event(&evt);
}

static void app_ui_continue_reconnect_after_role_switch(bt_ui_role_t new_role)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        app_ui_btmob_sm_t* p_mobile_sm = &p_app_ui_ctx->mobile_sm[idx];
        if (p_mobile_sm->is_valid)
        {
            if (new_role == BT_IBRT_SLAVE)
            {
                if (bts_bt_conn_is_dev_connecting(&p_mobile_sm->current_addr) || osTimerIsRunning(p_mobile_sm->reconnect_delay_timer_id))
                {
                    LOG_I("app_ui:link(%d) new S stop reconnect", idx);
                    app_ui_btmob_sm_terminate_reconnect(p_mobile_sm);
                    app_ui_cancel_page_bt_device(&p_mobile_sm->current_addr);
                }
            }
            else
            {
                LOG_I("app_ui:link(%d) new M try reconnect", idx);
                app_ui_send_mobile_connect_event(&p_mobile_sm->current_addr,APP_UI_MOBILE_RS_CONTINUE_RECONNECT,0);
            }
        }
    }
}

static void app_ui_user_switch_ui_role_handle(bool switch2master)
{
    bt_ui_role_t switch_to_role = switch2master ? BT_IBRT_MASTER : BT_IBRT_SLAVE;

    if (switch_to_role != bts_core_get_ui_role())
    {
        LOG_I("%s start switch ui role to %s", __func__, switch2master ? "M": "S");
        bts_core_set_ui_role(switch_to_role);
        app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
        app_ui_continue_reconnect_after_role_switch(switch_to_role);
    }

    app_ui_notify_switch_ui_role_cmplete(!switch2master, 0x00);
}

static void app_ui_user_switch_ui_role_cmp_handle(bool switch2master, uint8_t errCode)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    bt_ui_role_t switch_to_role = switch2master ? BT_IBRT_MASTER : BT_IBRT_SLAVE;

    if ((0x00 == errCode) && (switch_to_role != bts_core_get_ui_role()))
    {
        LOG_I("%s start switch ui role to %s", __func__, switch2master ? "M": "S");
        bts_core_set_ui_role(switch_to_role);
        app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
        app_ui_continue_reconnect_after_role_switch(switch_to_role);
    }
    p_app_ui_ctx->rs_ongoing = false;
}

bool app_ui_is_both_sides_reload_complete(void)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();

    if (bts_tws_channel_is_connected() &&
        p_app_ui_ctx->local_reload_complete &&
        p_app_ui_ctx->peer_reload_complete)
    {
        p_app_ui_ctx->need_reload = false;
        return true;
    }
    return false;
}

static void app_ui_clr_mobile_destroy_flag(void)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int i = 0; i < support_max_remote_link; i++)
    {
        if (p_app_ui_ctx->mobile_sm[i].is_valid)
        {
            app_ui_set_destroy_state(&p_app_ui_ctx->mobile_sm[i], DESTROY_NONE);
        }
    }
}

static void app_ui_super_queue_remove(app_ui_evt_queue_t *super_que, app_ui_evt_t evt)
{
    app_ui_event_t event;
    LOG_D("app_ui:queue optimize start");
    app_ui_queue_foreach(super_que, app_ui_foreach_print_queue_event, NULL);

    while (app_ui_queue_move_event_to_head(super_que, evt))
    {
        app_ui_queue_front(super_que, &event);
        app_ui_queue_pop(super_que);
        LOG_I("app_ui:pop head evt %s", app_ui_event_to_string(event.event));
    }

    LOG_D("app_ui:queue optimize result");
    app_ui_queue_foreach(super_que, app_ui_foreach_print_queue_event, NULL);
}

bool app_ui_reload_mobile_instance_from_nv_record(void)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    app_ui_btmob_sm_t *device = NULL;
    bt_bdaddr_t remote_addr[BT_DEVICE_NUM] = {{0},};
    bt_bdaddr_t *pending_addr = NULL;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    uint8_t curr_support = app_ui_support_max_links();
    uint8_t record_cnt = 0;
    uint8_t match_flag[BT_DEVICE_NUM] = {0,};
    bool ret = true;
    bool need_reduce_merge_record = false;

    app_ui_super_queue_remove(&p_app_ui_ctx->box_evt_que, APP_UI_EV_DESTROY_DEVICE);
    app_ui_super_queue_remove(&p_app_ui_ctx->box_evt_que, APP_UI_EV_DELETE_RECORD);
    app_ui_clr_mobile_destroy_flag();

    if (app_ibrt_nvrecord_get_mobile_addr(remote_addr, &record_cnt) != BT_STS_SUCCESS)
    {
        record_cnt = 0;
    }

    LOG_I("app_ui:nv addr count = %d, current support %d", record_cnt, curr_support);

    if (record_cnt > curr_support)
        record_cnt = curr_support;
    app_dev_mgr_ux_reload_mobile_instance(&remote_addr[0], record_cnt);
    if (app_ui_sync_info_get_local_pending_req())
    {
        pending_addr = app_ui_sync_info_get_local_pending_addr();
        LOG_I("app_ui:local_pending_req:%02x:%02x:*:*:*:%02x",
            pending_addr->address[0], pending_addr->address[1], pending_addr->address[5]);
    }
    else if (app_ui_sync_info_get_peer_pending_req())
    {
        pending_addr = app_ui_sync_info_get_peer_pending_addr();
        LOG_I("app_ui:peer_pending_req:%02x:%02x:*:*:*:%02x",
            pending_addr->address[0], pending_addr->address[1], pending_addr->address[5]);
    }
    else
    {
        LOG_D("app_ui:local & peer not any pending req");
    }

    if (pending_addr != NULL)
    {
        need_reduce_merge_record = true;
        for (int ni = 0; ni < support_max_remote_link; ni ++)
        {
            if (!memcmp(pending_addr, &remote_addr[ni], BTIF_BD_ADDR_SIZE))
            {
                need_reduce_merge_record = false;
                break;
            }
        }
    }

    LOG_I("app_ui:need_reduce_merge_record: %d", need_reduce_merge_record);
    //only need destroy device when record >= curr support
    if (need_reduce_merge_record && (record_cnt > 0) && (record_cnt >= curr_support))
    {
        record_cnt --;
    }

    for (int ni = 0; ni < record_cnt; ni ++)
    {
        device = app_ui_find_local_link_info_by_addr(&remote_addr[ni]);
        if (device != NULL)
        {
            LOG_I("app_ui:valid device(%d) match nv record", device->link_id);
            match_flag[device->link_id] = 1;
            continue;
        }
        for (uint8_t si = 0; si < support_max_remote_link; si++)
        {
            device = &p_app_ui_ctx->mobile_sm[si];
            if (!device->is_valid)
            {
                LOG_D("app_ui:invalid device(%d), load from nv record", device->link_id);
                app_ui_make_mobile_link_sm_by_addr(&remote_addr[ni]);
                match_flag[device->link_id] = 1;
                break;
            }
        }
    }

    for (int i = 0; i < support_max_remote_link; i++)
    {
        device = &p_app_ui_ctx->mobile_sm[i];

        if (app_ui_is_destroying_bt_device(device))
        {
            LOG_I("app_ui:current device destroy ongoing");
            ret = false;
            continue;
        }

        if (device->is_valid && !match_flag[device->link_id])
        {
            LOG_I("app_ui:not match nv record, destroy it");
            app_ui_destroy_device(&device->current_addr, false);
            ret = false;
        }
    }

    return ret;
}

static void app_ui_clean_device_state_on_tws_connect()
{
    auto ctx = app_ui_info_ctx();
    app_ui_btmob_sm_t *device = NULL;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    bt_ui_role_t tws_role = bts_core_get_ui_role();

    if (tws_role == BT_IBRT_SLAVE)
    {
        LOG_I("slave clear all connecting devices");
        app_ui_cancel_all_connecting_bt_device(false);
    }
    else if (tws_role == BT_IBRT_MASTER && bts_bt_if_get_dev_acl_connected_count())
    {
        LOG_I("first start_ibrt,cancel all connecting devices,after start ibrt complete,continue run reconnect");
        app_ui_cancel_all_connecting_bt_device(true);
    }
    else
    {
        LOG_I("master wait links connecting,no need clear");
    }

    for (int i = 0; i < support_max_remote_link; i++)
    {
        device = &ctx->mobile_sm[i];
        if (device->is_valid)
        {
            app_ui_queue_init(&device->link_evt_que);
        }
    }
}

static void app_ui_try_start_ibrt_after_reload_complete(void)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    bt_ui_role_t tws_role = bts_core_get_ui_role();
    app_ui_update_scan_type_policy(SCAN_EV_MASTER_SYNC_IBRT_UPDATE);
    for (int idx = 0; idx < support_max_remote_link; idx++)
    {
        app_ui_btmob_sm_t *p_mobile_sm = &p_app_ui_ctx->mobile_sm[idx];

        if (bts_bt_conn_dev_acl_link_connected((&p_mobile_sm->current_addr)))
        {
            best_btmgr_send_msg(APP_UI_EV_AUTO_CONNECT_SIG);
        }
        else if (bts_bt_conn_is_dev_connecting(&p_mobile_sm->current_addr) || osTimerIsRunning(p_mobile_sm->reconnect_delay_timer_id))
        {
            if (tws_role == BT_IBRT_SLAVE)
            {
                app_ui_btmob_sm_terminate_reconnect(p_mobile_sm);
                app_ui_cancel_page_bt_device(&p_mobile_sm->current_addr);
                LOG_I("app_ui:link(%d) S stop reconnect", idx);
            }
            else
            {
                LOG_I("app_ui:link(%d) M is in reconnecting", idx);
            }
        }
    }
}

static void app_ui_state_on_tws_connect(void)
{
    auto ctx = app_ui_info_ctx();
    app_ui_evt_t active_evt = ctx->tran_trigger_evt;

    app_ui_clean_device_state_on_tws_connect();

    if (app_ui_is_all_bt_link_evt_complete())
    {
        if (app_ui_reload_mobile_instance_from_nv_record())
        {
            ctx->local_reload_complete = true;
            app_ui_notify_reload_complete_info();
        }
    }

    if (app_ui_is_both_sides_reload_complete())
    {
        app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
        if (active_evt == APP_UI_EV_TWS_RECONNECT)
        {
            app_ui_queue_pop(&ctx->box_evt_que);
        }
        app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
        app_ui_try_start_ibrt_after_reload_complete();
    }
    else
    {
        app_ui_mgr_super_state_transition(SUPER_STATE_RELOAD, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
    }
}

void app_ui_super_w4_reload_state_on_evt(app_ui_evt_t evt,app_ui_evt_t extra_evt)
{
    auto ctx = app_ui_info_ctx();
    app_ui_evt_t active_evt = ctx->tran_trigger_evt;

    if (!app_ui_is_all_bt_link_evt_complete())
    {
        LOG_I("reload:peer load complete, wait all link run complete");
        return;
    }

    LOG_I("[SUPER-FSM]:w4 reload on evt=%s,%s", app_ui_event_to_string(evt), app_ui_event_to_string(extra_evt));

    switch (evt)
    {
        case APP_UI_EV_TW_DISCONNECTED:
        case APP_UI_EV_MOBILE_RUN_COMPLETE:
            if (app_ui_reload_mobile_instance_from_nv_record())
            {
                ctx->local_reload_complete = true;
                app_ui_notify_reload_complete_info();
            }
            if (app_ui_is_both_sides_reload_complete())
            {
                app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
                app_ui_try_start_ibrt_after_reload_complete();
            }
            else
            {
                if (bts_tws_channel_is_connected())
                {
                    /*The purpose of cutting the state here is because there is a destroy event placed in the ui layer
                    above,but it needs to be driven，resaon is set to EVENT_RUN_COMPLETE to loop destroy events in the
                    app_ui_super_state_handle_event_complete interface pre_trans_state_reason is WAIT_ALL_LINK_IDLE
                    Here may need to solve the reload/reload problem later*/
                    app_ui_mgr_super_state_transition(SUPER_STATE_RELOAD, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
                }
                else if (app_ui_bt_mobile_device_count() && !app_ui_queue_empty(&ctx->box_evt_que))
                {
                    app_ui_event_t device_evt = {APP_UI_EV_NONE,};
                    app_ui_queue_front(&ctx->box_evt_que, &device_evt);
                    LOG_I("reload:complete, but tws break, push current event to device");
                    app_ui_mgr_super_state_transition(SUPER_STATE_W4_DEVICE, device_evt.event, WAIT_ALL_LINK_IDLE);
                }
                else
                {
                    app_ui_queue_pop(&ctx->box_evt_que);
                    LOG_I("reload:complete, all mobile link is invaild or queue is empty");
                    app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
                }
            }
            break;
        case APP_UI_EV_PEER_RELOAD_COMPLETE:
            if (app_ui_is_both_sides_reload_complete())
            {
                //reload complete super:w4_device---->idle
                if (active_evt == APP_UI_EV_TWS_RECONNECT)
                {
                    app_ui_queue_pop(&ctx->box_evt_que);
                }
                app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
                app_ui_try_start_ibrt_after_reload_complete();
            }
            break;
        case APP_UI_EV_DESTROY_DEVICE:
            /* Here change the reason from EVENT_RUN_COMPLETE to WAIT_ALL_LINK_IDLE to go to
            app_ui_super_state_handle_event_complete ，The mobile state machine is started*/
            app_ui_mgr_super_state_transition(SUPER_STATE_RELOAD,evt,WAIT_ALL_LINK_IDLE);
            break;
        default:
            LOG_D("reload:cannot handle %s", app_ui_event_to_string(evt));
            break;
    }
}

void app_ui_super_w4_exchange_info_state_on_evt(app_ui_evt_t evt,app_ui_evt_t extra_evt)
{
    static uint16_t restart_cnt = 0;
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    app_ui_event_t current_event = {APP_UI_EV_NONE,};

    LOG_I("[SUPER-FSM]:w4 exchange state on evt=%s,%s", app_ui_event_to_string(evt),
          app_ui_event_to_string(extra_evt));

    app_ui_queue_front(&p_app_ui_ctx->box_evt_que, &current_event);
    LOG_I("app_ui:front box event is %s", app_ui_event_to_string(current_event.event));

    switch(evt)
    {
        case APP_UI_EV_EXCHANG_INFO_COMPLETE:
        {
            restart_cnt = 0;
            app_ui_reset_all_local_links_req_packet();

            if (app_ui_bt_mobile_device_count() == 0)
            {
                LOG_D("No mobile instance after exch_info.");
                app_ui_queue_pop(&p_app_ui_ctx->box_evt_que);
                app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
            }
            else
            {
                app_ui_mgr_super_state_transition(SUPER_STATE_W4_DEVICE, current_event.event, WAIT_ALL_LINK_IDLE);
            }
            break;
        }
        case APP_UI_EV_EXCHANG_INFO_FAIL:
        case APP_UI_EV_TW_DISCONNECTED:
            restart_cnt = 0;
            app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
            break;
        case APP_UI_EV_EXCHANGE_INFO_RESTART:
        {
            restart_cnt ++;
            LOG_I("app_ui:Ex_If restart 0x%x, cnt=%d",p_app_ui_ctx->tran_trigger_evt, restart_cnt);
            app_ui_event_t mgr_queue_evt = {APP_UI_EV_NONE,};

            app_ui_queue_front(&p_app_ui_ctx->box_evt_que,&mgr_queue_evt);
            if(!app_ui_super_state_start_exchange_info(mgr_queue_evt.event,MASK_CONVERT_TO_IDX(mgr_queue_evt.mask), restart_cnt))
            {
                if (bts_core_get_ui_role() == BT_IBRT_MASTER)
                {
                    app_ui_mgr_super_state_transition(SUPER_STATE_W4_DEVICE, p_app_ui_ctx->tran_trigger_evt, WAIT_ALL_LINK_IDLE);
                }
                else
                {
                    app_ui_mgr_super_state_transition(SUPER_STATE_IDLE, APP_UI_EV_NONE, EVENT_RUN_COMPLETE);
                }
            }
            break;
        }
        default:
            break;
    }
}

static void app_ui_all_links_reconnect_failed_enter_pairing(app_ui_evt_t evt)
{
    bta_tws_attributes_t  *p_app_ui_config = app_ui_get_config();
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    app_ui_btmob_sm_t *p_mobile_link_sm = NULL;
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    if (p_app_ui_config->enter_pairing_on_reconnect_mobile_failed == false)
    {
        LOG_I("not allow enter pairing,config diabled");
        return;
    }

    if (p_app_ui_ctx->super_state == SUPER_STATE_RELOAD)
    {
        LOG_I("reload devices not complete,disallow enter pairing");
        return;
    }

    if (app_ui_is_reconnect_evt(evt) == false)
    {
        LOG_I("not allow enter pairing,excuting_event is not reconnect_event");
        return;
    }

    if (bts_bt_if_get_dev_acl_connected_count()
        || bts_ibrt_conn_any_ibrt_connected())
    {
        LOG_I("not allow enter pairing,exist connected_devices");
        return;
    }

    for (int i = 0; i < support_max_remote_link; i++)
    {
        p_mobile_link_sm = &p_app_ui_ctx->mobile_sm[i];

        LOG_I("try:%d max:%d",p_mobile_link_sm->mobile_try_reconnect_times,p_mobile_link_sm->max_try_reconnect_times);
        if (p_mobile_link_sm->is_valid
            && p_mobile_link_sm->mobile_try_reconnect_times != 0
            && p_mobile_link_sm->mobile_try_reconnect_times != p_mobile_link_sm->max_try_reconnect_times)
        {
            LOG_I("app_ui:mobile_link_sm(%d) not finish reconnect", i);
            return;
        }
    }

    for (int i = 0; i < support_max_remote_link; i++)
    {
        p_mobile_link_sm = &p_app_ui_ctx->mobile_sm[i];
        if (app_ui_is_box_event(evt))
        {
            if (p_mobile_link_sm->active_evt == evt)
            {
                LOG_I("app_ui:mobile_link_sm(%d) not finish box_reconnect", i);
                return;
            }
            else
            {
                continue;
            }
        }
    }

    LOG_I("app_ui:reconnect fail try to entry pairing mode");
    app_ui_enter_pairing_mode_ext();
}

static void app_ui_exec_mobile_link_que_next_event(app_ui_btmob_sm_t *mobile_link,
                                                        app_ui_evt_t complete_evt)
{
    app_ui_event_t next_evt = {APP_UI_EV_NONE,};
    app_ui_btmob_sm_pop_link_queue_event(mobile_link);
    app_ui_queue_front(&mobile_link->link_evt_que, &next_evt);
    if (next_evt.event == APP_UI_EV_NONE)
    {
        app_ui_btmob_sm_release_hold_permission(mobile_link);
        app_ui_link_run_complete_notify(NOTIFY_LINK_IDLE, mobile_link);
    }
    else
    {
        app_ui_mobile_push_evt_to_cache(mobile_link,next_evt.event);
    }
}

static void app_ui_link_event_run_complete(uint16_t link_id, app_ui_evt_t complete_event)
{
    auto ctx = app_ui_info_ctx();
    app_ui_btmob_sm_t *p_mobile_link = &ctx->mobile_sm[link_id];

    if (!app_ui_in_pairing_mode())
    {
        app_ui_all_links_reconnect_failed_enter_pairing(complete_event);
    }

    app_ui_exec_mobile_link_que_next_event(p_mobile_link, complete_event);
}

/*
 * Below code for resolve controller don't allow start multi page at the same time.
 * TWS Reconnect should be blocked while multi remote device in reconnecting process.
 * notify super state machine sub state event run complete.
*/
static void app_ui_unlock_super_sm_waiting_state(uint16_t link_id, app_ui_evt_t complete_event)
{
    auto ctx = app_ui_info_ctx();

    if ((ctx->super_state == SUPER_STATE_W4_DEVICE) && (ctx->trans_reason == WAIT_ALL_LINK_IDLE)) {
        app_ui_send_mobile_run_complete_event(link_id, complete_event);
    } else if (ctx->super_state == SUPER_STATE_RELOAD) {
        app_ui_send_mobile_run_complete_event(link_id, complete_event);
    }
}

static void app_ui_mobile_link_sm_run_complete(uint16_t link_id,
                                               app_ui_evt_t complete_event,
                                               app_ui_evt_t latest_evt)
{
    LOG_I("app_ui:mob link(%d) evt=%s run complete",
          link_id, app_ui_event_to_string(complete_event));

    app_ui_link_event_run_complete(link_id, complete_event);
    app_ui_unlock_super_sm_waiting_state(link_id, complete_event);
}

static void app_ui_super_queue_optimize(app_ui_evt_queue_t *super_que)
{
    osMutexWait(app_ui_queue_mutex_id, osWaitForever);
    uint16_t original_size = super_que->size;

    if (app_ui_queue_empty(super_que))
    {
        LOG_I("app_ui:optimize fail by empty");
        osMutexRelease(app_ui_queue_mutex_id);
        return;
    }

    LOG_I("app_ui:super queue optimize start");
    app_ui_queue_foreach(super_que, app_ui_foreach_print_queue_event, NULL);


    /**************************************************************************/
    /******************STEP 1: Cache original events and init markers*********************/
    /**************************************************************************/
    // Cache all events in original order (index = original position)
    app_ui_event_t original_events[original_size];
    for (uint16_t i = 0; i < original_size; i++)
    {
        app_ui_queue_front(super_que, &original_events[i]);
        app_ui_queue_pop(super_que);
    }

    // Marker array: true = event is eliminated, false = retained
    bool is_eliminated[original_size] = {false};

    // Track last event position of each group (for pairing elimination)
    // Index: group type (app_ui_evt_group_type_t), Value: last event position in this group
    int last_group_event_pos[EVT_GROUP_MAX] = {-1, -1, -1}; // -1 means no event in the group


    /**************************************************************************/
    /**********STEP 2: Mark events to eliminate (disconnect first + group pairing)***********/
    /**************************************************************************/
    int last_disconnect_idx = -1; // Position of the last disconnect event (-1 = none)

    // First pass: process disconnect events and group pairing
    for (uint16_t i = 0; i < original_size; i++)
    {
        app_ui_evt_t curr_evt = original_events[i].event;

        // 1. Update last disconnect event position first
        if ((curr_evt == APP_UI_EV_CASE_CLOSE)
        || (curr_evt == APP_UI_EV_SYS_SHUTDOWN)
        || (curr_evt == APP_UI_EV_EXIT_EARBUD_MODE)
        || (curr_evt == APP_UI_EV_ALL_DISCONNECT_SIG)
        || (curr_evt == APP_UI_EV_ALL_BT_DISCONNECT_SIG))
        {
            last_disconnect_idx = i;
        }

        // 2. Eliminate all events before the last disconnect event
        if (last_disconnect_idx != -1 && i < last_disconnect_idx)
        {
            is_eliminated[i] = true;
            continue;
        }

        // 3. Process group events (only for events at/after last disconnect)
        app_ui_evt_group_type_t curr_group = app_ui_get_event_group_type(curr_evt);
        if (curr_group != EVT_GROUP_MAX) // Current event belongs to a valid group
        {
            // Check if there was a previous event in the same group
            if (last_group_event_pos[curr_group] != -1)
            {
                int prev_pos = last_group_event_pos[curr_group];
                app_ui_evt_t prev_evt = original_events[prev_pos].event;

                // If current event and previous event are in the same group (mutually exclusive)
                if (app_ui_is_event_group(prev_evt, curr_evt))
                {
                    if (curr_evt > prev_evt)
                    {
                        // Eliminate both paired events
                        is_eliminated[prev_pos] = true;
                        is_eliminated[i] = true;
                        // Clear group track (paired, no need to track previous)
                        last_group_event_pos[curr_group] = -1;
                        continue;
                    }
                    else
                    {
                        LOG_D("no need eliminated");//keep The unidirectionality of elimination
                    }
                }
                else
                {
                    LOG_I("event_put_erro,It does not conform to temporal continuity:event= %s",app_ui_event_to_string(curr_evt));
                }
            }
            // No paired event in the group: track current event as the latest in the group
            last_group_event_pos[curr_group] = i;
        }
        // Non-group events: retain by default (no action, is_eliminated remains false)
    }


    /**************************************************************************/
    /**********STEP 3: Rebuild queue (retain non-eliminated events in order)*****************/
    /**************************************************************************/
    for (uint16_t i = 0; i < original_size; i++)
    {
        bool is_last_event = (i == original_size - 1);

        if (!is_eliminated[i] || is_last_event)
        {
            LOG_D("push event:%s", app_ui_event_to_string(original_events[i].event));
            app_ui_queue_push(super_que, &original_events[i]);
        }
        else
        {
            LOG_D("pop event:%s", app_ui_event_to_string(original_events[i].event));
            if (app_ui_is_peer_event(original_events[i].event))
            {
                app_ui_peer_event_run_complete_callback(original_events[i].event, false);
            }
        }
    }
    LOG_I("app_ui:super queue optimize result");
    app_ui_queue_foreach(super_que, app_ui_foreach_print_queue_event, NULL);
    osMutexRelease(app_ui_queue_mutex_id);
}

static void app_ui_loop_next_super_event(app_ui_evt_queue_t *super_mgr_que)
{
    app_ui_event_t next_mgr_evt = {APP_UI_EV_NONE, };

    app_ui_super_queue_optimize(super_mgr_que);

    if (RET_OK == app_ui_queue_front(super_mgr_que, &next_mgr_evt)) {
        if (next_mgr_evt.event == APP_UI_EV_NONE) {
            return;
        }
        app_ui_evt_set_next_event(next_mgr_evt.event, APP_UI_EV_NONE, MASK_CONVERT_TO_IDX(next_mgr_evt.mask));
    }
}

static void app_ui_super_state_handle_event_complete(state_tran_reason_t pre_trans_state_reason)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();

    switch (p_app_ui_ctx->super_state) {
    case SUPER_STATE_IDLE:
        if (p_app_ui_ctx->trans_reason == EVENT_RUN_COMPLETE) {
            app_ui_loop_next_super_event(&p_app_ui_ctx->box_evt_que);
        }
        break;
    case SUPER_STATE_W4_DEVICE:
        if (p_app_ui_ctx->trans_reason == WAIT_ALL_LINK_IDLE && pre_trans_state_reason != WAIT_ALL_LINK_IDLE) {
            app_ui_mobile_link_evt_productor();
        }
        break;
    case SUPER_STATE_RELOAD:
        if (p_app_ui_ctx->trans_reason == WAIT_ALL_LINK_IDLE && pre_trans_state_reason != WAIT_ALL_LINK_IDLE) {
            app_ui_mobile_link_evt_productor();
        } else if (p_app_ui_ctx->trans_reason == EVENT_RUN_COMPLETE && pre_trans_state_reason != EVENT_RUN_COMPLETE) {
            app_ui_loop_next_super_event(&p_app_ui_ctx->box_evt_que);
        }
        break;
    default:
        break;
    }
}

bt_bdaddr_t* app_ui_get_peer_tws_device_address()
{
    uint8_t *bt_peer_addr = bts_tws_if_get_peer_addr();

    return (bt_bdaddr_t *)bt_peer_addr;
}


void app_ui_cancel_page(bt_bdaddr_t *addr)
{
    ibrt_link_type_e link_type = NO_LINK_TYPE;

    if(app_ui_is_valid_address(addr))
    {
        link_type = app_tws_ibrt_get_link_type_by_addr(addr);
    }

    switch(link_type) {
        case MOBILE_LINK:
            if(addr)
            {
                app_ui_cancel_page_bt_device(addr);
            }
            break;
        case TWS_LINK:
            if (!bts_tws_channel_is_connected()) {
                app_ui_tws_sm_handle_event(APP_UI_EV_TW_CANCEL_PAGE);
            }
            break;
        default:
            LOG_D("%s invaild link_type maybe erro addr !!!",__func__);
            break;
    }

}

void app_ui_super_state_machine_on_event(app_ui_evt_t evt,app_ui_evt_t extra_evt,uint8_t link_id)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    app_ui_super_state prev_state = p_app_ui_ctx->super_state;
    state_tran_reason_t pre_trans_state_reason = p_app_ui_ctx->trans_reason;

    app_ui_mnt_record(SUPER_SM, prev_state, evt, extra_evt);

    switch (p_app_ui_ctx->super_state)
    {
        case SUPER_STATE_IDLE:
            app_ui_super_idle_state_on_evt(evt,extra_evt,link_id);
            break;
        case SUPER_STATE_W4_TWS:
            app_ui_super_w4_tws_state_on_evt(evt,extra_evt);
            break;
        case SUPER_STATE_W4_DEVICE:
            app_ui_super_w4_device_state_on_evt(evt,extra_evt);
            break;
        case SUPER_STATE_RELOAD:
            app_ui_super_w4_reload_state_on_evt(evt, extra_evt);
            break;
        case SUPER_STATE_EXCHANGE_INFO:
            app_ui_super_w4_exchange_info_state_on_evt(evt,extra_evt);
            break;
        default:
            break;
    }

    app_ui_super_state_handle_event_complete(pre_trans_state_reason);
}

static void app_ui_handle_operation_evt(app_ui_evt_pkt* evt_pkt,app_ui_evt_t event)
{
    if ((event == APP_UI_EV_MOBILE_RECONNECT) ||
        (event == APP_UI_EV_AUTO_CONNECT_SIG) ||
        (event == APP_UI_EV_TWS_CONNECT_SIG)  ||
        (event == APP_UI_EV_DELETE_RECORD) ||
        (event == APP_UI_EV_DESTROY_DEVICE) ||
        (event == APP_UI_EV_USER_SWITCH2MASTER) ||
        (event == APP_UI_EV_USER_SWITCH2SLAVE) ||
        (event == APP_UI_EV_KEEP_ONLY_MOB_LINK) ||
        (event == APP_UI_EV_ALL_DISCONNECT_SIG) ||
        (event == APP_UI_EV_SYS_SHUTDOWN) ||
        (event == APP_UI_EV_EXIT_EARBUD_MODE) ||
        (event == APP_UI_EV_ALL_BT_DISCONNECT_SIG))
    {
        app_ui_super_state_machine_on_event(event,APP_UI_EV_NONE,evt_pkt->ibrt_event.link_id);
    }
    else if ((event == APP_UI_EV_TWS_PAIRING) ||
             (event == APP_UI_EV_FREE_MAN_MODE) ||
             (event == APP_UI_EV_TWS_RECONNECT) ||
             (event == APP_UI_EV_PEER_RELOAD_COMPLETE))
    {
        app_ui_super_state_machine_on_event(event);
    }
    else if (APP_UI_EV_PHONE_CONNECT == event)
    {
        /*Make sure start_ibrt first,cancel other reconnecting links*/
        app_ui_cancel_all_connecting_bt_device(true);

        app_ui_event_t phone_connect_evt = {APP_UI_EV_NONE,};
        uint16_t link_id;
        app_ui_btmob_sm_t *p_mobile = app_ui_find_local_link_info_by_addr(&evt_pkt->ibrt_event.addr);
        app_ui_clr_accepting_device(&evt_pkt->ibrt_event.addr);

        if (app_ui_in_pairing_mode())
        {
            LOG_D("Phone connect, exit pairing mode");
            app_ui_exit_pairing_mode_ext(true);
        }
        else
        {
            app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
        }

        if (p_mobile == NULL)
        {
            LOG_D("app_ui:no mobile instance, drop the phone connect event");
            return;
        }
        link_id = app_ui_get_link_id_by_mobile_addr(&evt_pkt->ibrt_event.addr);
        phone_connect_evt.event = event;
        phone_connect_evt.mask = 0x01 << link_id;
        app_ui_mgr_push_box_evt_into_queue(&phone_connect_evt);
        app_ui_super_state_machine_on_event(event,APP_UI_EV_NONE,link_id);
    }
    else if ((event == APP_UI_EV_DESTROY_DEVICE_SUCCESS) ||
             (event == APP_UI_EV_DELETE_RECORD_SUCCESS) ||
             (event == APP_UI_EV_MOBILE_CANCEL))
    {
        mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
        app_ui_btmob_sm_t* p_mobile_device = NULL;

        p_mobile_device = &p_app_ui_ctx->mobile_sm[evt_pkt->ibrt_event.link_id];
        app_ui_mobile_push_evt_to_cache(p_mobile_device,event,0);
    }
}

static void app_ui_handle_tws_pairing_evt(ibrt_conn_event_packet *evt_pkt, app_ui_evt_t event)
{
    ibrt_conn_tws_pairing_state_evt *tws_pairing_state = &evt_pkt->tws_pairing_state;

    app_ui_tws_sm_handle_event(event, tws_pairing_state->connection_state.bluetooth_reason_code);
    if (tws_pairing_state->connection_state.bluetooth_reason_code != IBRT_BT_CANCEL_PAGE) {
        best_tws_pairing_changed_hook(tws_pairing_state->pairing_state,
                                      tws_pairing_state->connection_state.bluetooth_reason_code);
    }
}

static void app_ui_handle_tws_connection_evt(ibrt_conn_event_packet *evt_pkt, app_ui_evt_t event)
{
    mgr_ctxt_t *ctx = app_ui_info_ctx();
    POSSIBLY_UNUSED bta_tws_attributes_t *p_link_config = app_ui_get_config();
    ibrt_conn_tws_conn_state_event *tws_acl_state = &evt_pkt->tws_conn_state;
    bud_box_state  box_state = app_ui_get_local_box_state();
    uint8_t reason_code = tws_acl_state->state.bluetooth_reason_code;
    app_ui_evt_queue_t *box_event_queue = &ctx->box_evt_que;
    switch (event)
    {
        case APP_UI_EV_TW_CONNECTED:
            app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
            break;
        case APP_UI_EV_BESAUD_CONNECTED:
            if (app_ui_in_pairing_mode()) {
                app_ui_enter_pairing_mode_ext();
            }
            bts_tws_conn_connected_sync_user_info();
            break;
        case APP_UI_EV_TW_DISCONNECTED:
            LOG_I("app_ui:tws disconnected");

            // The TWS connection may have already been terminated by the 10-second delayed disconnect_tws_timer.
            // The disconnection process cannot be stopped, so allow it to run to completion, then initiate reconnection.
            if (box_state >= IBRT_IN_BOX_OPEN && reason_code == IBRT_CONN_CONNECTION_TIMEOUT)
            {
                app_ui_set_tws_page_max_times(p_link_config->open_reconnect_tws_max_times);
                best_btmgr_send_msg(APP_UI_EV_TWS_CONNECT_SIG);
            }
            else if (box_state >= IBRT_IN_BOX_OPEN &&
                    (reason_code == IBRT_CONN_TERM_BY_LOCAL_HOST
                    || reason_code == IBRT_UI_CONN_TERM_LOW_RESOURCES))
            {
                app_ui_set_tws_page_max_times(p_link_config->reconnect_tws_max_times);
                best_btmgr_send_msg(APP_UI_EV_TWS_CONNECT_SIG);
            }
            else if (box_state < IBRT_IN_BOX_OPEN)
            {
                int event_count = app_ui_queue_find_data_count(box_event_queue, APP_UI_EV_TWS_CONNECT_SIG);
                while (event_count)
                {
                    app_ui_queue_pop_target_event(box_event_queue,APP_UI_EV_TWS_CONNECT_SIG);
                    LOG_I("app_ui:pop APP_UI_EV_TWS_CONNECT_SIG");
                    event_count = app_ui_queue_find_data_count(box_event_queue, APP_UI_EV_CASE_CLOSE);
                }
                app_ui_set_tws_page_max_times(0);
            }
            ctx->need_reload = true;
            ctx->local_reload_complete = false;
            ctx->peer_reload_complete = false;
            ctx->rs_ongoing = false;
            ctx->peer_box_state = IBRT_BOX_UNKNOWN;
            app_ui_set_exchange_info_request_status(false);
            app_ui_reset_all_local_links_req_packet();
            app_ui_link_run_complete_for_tws_disconected();
            app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
            break;
        default:
            break;
    }

    app_ui_tws_sm_handle_event(event, tws_acl_state->state.bluetooth_reason_code);

    best_tws_acl_state_changed_hook(tws_acl_state, tws_acl_state->state.bluetooth_reason_code);
}

static void app_ui_handle_mobile_connection_evt(ibrt_conn_event_packet *evt_pkt, app_ui_evt_t event)
{
    ibrt_mobile_conn_state_event *mobile_acl_state = &evt_pkt->mobile_conn_state;
    uint8_t reason_code = mobile_acl_state->state.bluetooth_reason_code;
    app_ui_btmob_sm_t *p_mobile_link_sm = NULL;
    app_ui_update_scan_type_policy(SCAN_EV_UPDATE);

    switch (event)
    {
        case APP_UI_EV_MOBILE_DISCONNECTED:
        {
            if (reason_code == BTIF_BEC_AUTHENTICATE_FAILURE || reason_code == BTIF_BEC_MISSING_KEY)
            {
                LOG_D("Bt disconnect with (auth failed/key missing), destroy and delete nv");
                if (!app_ui_destroy_device(&mobile_acl_state->addr, true))
                {
                    bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_DISC_ERR_KEY,
                                                    mobile_acl_state->addr.address);
                }
            }
        }
            break;
        case APP_UI_EV_MOBILE_AUTH_COMPLETE:
        {
            if (reason_code == BTIF_BEC_AUTHENTICATE_FAILURE)
            {
                LOG_I("Bt auth failed, destroy and delete nv");
                bts_bt_if_dev_disconnect_acl_link(&mobile_acl_state->addr);
                if (!app_ui_destroy_device(&mobile_acl_state->addr, true))
                {
                    bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_AUTHEN_FAILED,
                                                    mobile_acl_state->addr.address);
                }
                app_ui_start_ibrt_complete_continue_reconnect();
            }
#ifdef BT_DISC_ACL_AFTER_AUTH_KEY_MISSING
            else if (reason_code == BTIF_BEC_MISSING_KEY)
            {
                LOG_I("Bt auth key missing, destroy and delete nv");
                bts_bt_if_dev_disconnect_acl_link(&mobile_acl_state->addr);
                if (!app_ui_destroy_device(&mobile_acl_state->addr, true))
                {
                    bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_AUTHEN_FAILED,
                                                    mobile_acl_state->addr.address);
                }
            }
            app_ui_start_ibrt_complete_continue_reconnect();
#endif
        }
            break;
        case APP_UI_EV_MOBILE_SIMPLE_PIARING_COMPLETE:
        {
            if (reason_code == BTIF_BEC_AUTHENTICATE_FAILURE || reason_code == BTIF_BEC_LMP_RESPONSE_TIMEOUT)
            {
                uint8_t disc_reason = (reason_code == BTIF_BEC_AUTHENTICATE_FAILURE) ? reason_code :
                BTIF_BEC_USER_TERMINATED;
                LOG_I("Bt pairing with (auth failed/timeout), destroy and delete nv");
                uint16_t connhdl = btif_me_get_acl_conn_handle(&mobile_acl_state->addr);
                btif_me_force_disconnect_link_with_reason(connhdl, disc_reason, TRUE);
                if (!app_ui_destroy_device(&mobile_acl_state->addr, true))
                {
                    bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_PAIRING_FAILED,
                                                    mobile_acl_state->addr.address);
                }
                app_ui_start_ibrt_complete_continue_reconnect();
            }
        }
            break;
        default:
            break;
    }

    if (event == APP_UI_EV_MOBILE_CONNECTED)
    {
        /* fix timing issue to check if support multipoint */
        if (bts_bt_if_get_dev_acl_connected_count() > app_ui_support_max_links())
        {
            LOG_D("Not support multipoint, disc this connection");
            bts_bt_if_dev_disconnect_acl_link(&mobile_acl_state->addr);
            return;
        }
    }
    else if (event == APP_UI_EV_MOBILE_DISCONNECTED)
    {
        app_ui_start_ibrt_complete_continue_reconnect();
    }

    if (event == APP_UI_EV_MOBILE_ACL_CONNECTED)
    {
        LOG_I("wait enctry done");
        return;
    }
    else
    {
        p_mobile_link_sm = app_ui_find_local_link_info_by_addr(&mobile_acl_state->addr);
    }

    if (p_mobile_link_sm == NULL)
    {
        if ((event == APP_UI_EV_MOBILE_DISCONNECTED) ||
            (event == APP_UI_EV_MOBILE_CONNECTING_FAILURE) ||
            (event == APP_UI_EV_MOBILE_SIMPLE_PIARING_COMPLETE))
        {
            best_mobile_acl_state_changed_hook(&mobile_acl_state->addr, mobile_acl_state, reason_code);
            return;
        }
        p_mobile_link_sm = app_ui_make_mobile_link_sm_by_addr(&mobile_acl_state->addr);
    }

    LOG_I("app_ui:mobile status changed,evt=%s,reason code 0x%x,role %x %x",
          app_ui_event_to_string(event), reason_code, mobile_acl_state->current_role, p_mobile_link_sm->current_role);
    app_ui_mobile_push_evt_to_cache(p_mobile_link_sm, event, reason_code);

    best_mobile_acl_state_changed_hook(&mobile_acl_state->addr, mobile_acl_state, reason_code);
}

static void app_ui_handle_ibrt_connection_evt(ibrt_conn_event_packet *evt_pkt, app_ui_evt_t event)
{
    app_ui_btmob_sm_t *p_mobile_link_sm = NULL;
    ibrt_connection_state_event *ibrt_state = &evt_pkt->ibrt_conn_state;
    uint8_t reason_code = ibrt_state->state.ibrt_reason_code;

    if (event == APP_UI_EV_IBRT_CONNECTED)
    {
        app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
    }
    else if (event == APP_UI_EV_IBRT_DISCONNECTED)
    {
        app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
    }

    p_mobile_link_sm = app_ui_find_local_link_info_by_addr(&ibrt_state->addr);

    if (p_mobile_link_sm == NULL)
    {
        p_mobile_link_sm = app_ui_make_mobile_link_sm_by_addr(&ibrt_state->addr);
    }

    LOG_D("app_ui:ibrt status changed,evt=%s,reason code 0x%x,role %x %x",
          app_ui_event_to_string(event), reason_code, ibrt_state->current_role, p_mobile_link_sm->current_role);

    app_ui_mobile_push_evt_to_cache(p_mobile_link_sm, event, (uint32_t)reason_code);
    best_ibrt_state_changed_hook(&ibrt_state->addr, ibrt_state, ibrt_state->current_role, ibrt_state->state.ibrt_reason_code);
}

static void app_ui_handle_role_change_evt(ibrt_conn_event_packet *evt_pkt, app_ui_evt_t event)
{
    app_ui_btmob_sm_t *p_mobile_link_sm = NULL;
    ibrt_conn_tw_role_change_state_event *role_changed_state = &evt_pkt->role_change_state;

    if (role_changed_state->role_state == IBRT_CONN_ROLE_SWAP_LE_DONE)
    {
        auto ctx = app_ui_info_ctx();
        app_ui_evt_t active_evt = ctx->tran_trigger_evt;

        app_ui_send_mobile_run_complete_event(MOBILE_LINK_ID_INVALID, active_evt);
        return;
    }

    p_mobile_link_sm = app_ui_find_local_link_info_by_addr(&role_changed_state->addr);
    if (p_mobile_link_sm) {
        app_ui_mobile_push_evt_to_cache(p_mobile_link_sm, event, (uint32_t)role_changed_state->role);
    }

    if (role_changed_state->role_state == IBRT_CONN_ROLE_SWAP_COMPLETE) {
        if (app_bt_audio_count_streaming_a2dp()) {
            if (role_changed_state->role == BT_IBRT_MASTER) {
                bt_drv_reg_op_afh_assess_en(true);
            } else {
                bt_drv_reg_op_afh_assess_en(false);
            }
        }

        app_ibrt_middleware_role_switch_complete_handler(role_changed_state->role);
    }

    best_ibrt_role_switch_state_changed_hook(&role_changed_state->addr,
                                             role_changed_state->role_state,
                                             role_changed_state->role);
}


void app_ui_sreaming_close_continue_reconnect_other_links()
{
    mgr_ctxt_t *p_ui_ctx = app_ui_info_ctx();
    auto cfg = app_ui_get_config();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_btmob_sm_t * p_mobile_sm = NULL;
    uint16_t continue_try_max_times = 0;
    for (int i = 0; i < support_max_remote_link; i++)
    {
        p_mobile_sm = &p_ui_ctx->mobile_sm[i];
        LOG_I("[link:%d] %s",p_mobile_sm->link_id,__func__);
        LOG_I("curr_role:%d run_max_times:%d run_try_times:%d type:%d",bts_tws_conn_get_ui_role(),p_mobile_sm->continue_run_max_times,p_mobile_sm->continue_run_try_times,p_mobile_sm->continue_try_type);
        switch (p_mobile_sm->continue_try_type)
        {
            case APP_UI_STREAM_STOP_CONTINUE_BY_OPEN_BOX:
            {
                continue_try_max_times = (cfg->open_reconnect_mobile_max_times > 0)
                                ? (cfg->open_reconnect_mobile_max_times)
                                : 0;
                break;
            }
            case APP_UI_STREAM_STOP_CONTINUE_BY_UNDOCK_BOX:
            {
                continue_try_max_times = (cfg->without_reconnect_when_fetch_out_wear_up > 0)
                        ? (0)
                        : (1);
                break;
            }
            case APP_UI_STREAM_STOP_CONTINUE_BY_OTHER_BOX:
            {
                continue_try_max_times = (p_mobile_sm->continue_run_max_times - p_mobile_sm->continue_run_try_times);
            }
            default:
                break;
        }
        LOG_I("%d continue_try_times:%d",p_mobile_sm->link_id,continue_try_max_times);
        if (p_mobile_sm->is_valid && continue_try_max_times != 0 && bts_tws_conn_get_ui_role() != BT_IBRT_SLAVE)
        {
            app_ui_send_mobile_connect_event(&p_mobile_sm->current_addr,APP_UI_MOBILE_STRAMING_CLOSED_CONTINUE_RECONNECT, 0);
        }
        app_ui_clear_page_continue_times(&p_mobile_sm->current_addr);
    }
}

static void app_ui_handle_hfp_change_evt(ibrt_conn_event_packet *evt_pkt)
{
#ifdef BT_HFP_SUPPORT
    ibrt_conn_hfp_state_change *hfp_state = &evt_pkt->hfp_state;
    bta_tws_attributes_t *p_link_config = app_ui_get_config();

    if (hfp_state->hfp_state == IBRT_CONN_HFP_SCO_OPEN)
    {
        if (p_link_config->disallow_reconnect_bt_device_in_streaming_state)
        {
            app_ui_cancel_all_connecting_bt_device(true);
        }
        app_ui_update_scan_type_policy(SCAN_EV_SCO_PLAYING);

        if (p_link_config->exit_pairing_on_streaming)
        {
            app_ui_exit_pairing_mode_ext(true);
        }

        app_ui_trigger_role_switch_by_box_state();

        if (app_bt_audio_count_connected_sco() == 2)
        {
            uint8_t support_max_links = app_ui_support_max_links();
            uint8_t device_count = app_ui_bt_mobile_device_count();
            if (support_max_links == 3 && device_count == 3)
            {
                for (int i = 0; i < BT_DEVICE_NUM; ++i)
                {
                    struct BT_DEVICE_T *curr_device = app_bt_get_device(i);
                    if (curr_device->hf_audio_state != BT_HFP_AUDIO_CON)
                    {
                        app_bt_disconnect_hfp_profile(curr_device->hf_channel);
                    }
                }
            }
        }
    }
    else if (hfp_state->hfp_state == IBRT_CONN_HFP_SCO_CLOSED)
    {
        if (app_bt_audio_count_connected_sco() == 0)
        {
            app_ui_update_scan_type_policy(SCAN_EV_SCO_SUSPEND);
        }
        app_ui_sreaming_close_continue_reconnect_other_links();
    }
#endif
}

static void app_ui_handle_a2dp_change_evt(ibrt_conn_event_packet* evt_pkt)
{
#ifdef BT_A2DP_SUPPORT
    ibrt_conn_a2dp_state_change *a2dp_state = &evt_pkt->a2dp_state;
    bta_tws_attributes_t *p_link_config = app_ui_get_config();

    if (a2dp_state->a2dp_state == IBRT_CONN_A2DP_STREAMING)
    {
        if (p_link_config->disallow_reconnect_bt_device_in_streaming_state)
        {
            app_ui_cancel_all_connecting_bt_device(true);
        }

        if (bts_ibrt_conn_is_ibrt_link_connected(&a2dp_state->addr))
        {
            bt_drv_reg_op_afh_assess_en(false);
        }
        else
        {
            bt_drv_reg_op_afh_assess_en(true);
        }
        app_ui_update_scan_type_policy(SCAN_EV_A2DP_PLAYING);

        if (p_link_config->exit_pairing_on_streaming)
        {
            app_ui_exit_pairing_mode_ext(true);
        }
    }
    else
    {
        if (a2dp_state->a2dp_state == IBRT_CONN_A2DP_SUSPENED ||
            a2dp_state->a2dp_state == IBRT_CONN_A2DP_CLOSED ||
            a2dp_state->a2dp_state == IBRT_CONN_A2DP_IDLE)
        {
            app_ui_sreaming_close_continue_reconnect_other_links();
        }

        if (app_bt_audio_count_streaming_a2dp() == 0)
        {
            app_ui_update_scan_type_policy(SCAN_EV_A2DP_SUSPEND);
        }
    }

    if (app_bt_audio_count_streaming_a2dp() == 0)
    {
        bt_drv_reg_op_afh_assess_en(false);
    }
#endif
}

static void app_ui_handle_ibrt_core_event(ibrt_conn_event_type evt_type,app_ui_evt_t mgr_evt,ibrt_conn_event_packet *pkt)
{
    switch(evt_type)
    {
        case IBRT_CONN_EVENT_TW_PAIRING_STATE:
            app_ui_handle_tws_pairing_evt(pkt,mgr_evt);
            break;
        case IBRT_CONN_EVENT_TW_CONNECTION_STATE:
            app_ui_handle_tws_connection_evt(pkt,mgr_evt);
            break;
        case IBRT_CONN_EVENT_MOBILE_CONNECTION_STATE:
            app_ui_handle_mobile_connection_evt(pkt,mgr_evt);
            break;
        case IBRT_CONN_EVENT_IBRT_CONNECTION_STATE:
            app_ui_handle_ibrt_connection_evt(pkt,mgr_evt);
            break;
        case IBRT_CONN_EVENT_TW_ROLE_CHANGE_STATE:
            app_ui_handle_role_change_evt(pkt,mgr_evt);
            break;
        case IBRT_CONN_EVENT_AVRCP_STATE:
            if (pkt->avrcp_state.avrcp_state == IBRT_CONN_AVRCP_REMOTE_CT_0104 &&
                (!bts_tws_channel_is_connected() || bts_bt_sink_conn_get_ibrt_role(&pkt->avrcp_state.addr) == BT_IBRT_MASTER))
            {
                app_bt_a2dp_abs_volume_mix_version_handled(pkt->avrcp_state.device_id);
            }
            break;
        case IBRT_CONN_EVENT_A2DP_STATE:
            app_ui_handle_a2dp_change_evt(pkt);
            break;
        case IBRT_CONN_EVENT_HFP_STATE:
            app_ui_handle_hfp_change_evt(pkt);
            break;
        case IBRT_CONN_EVENT_GLOBAL_STATE:
            best_global_state_changed_hook(&pkt->global_state);
            break;
        case IBRT_CONN_EVENT_SCO_CONNECTION_STATE:
            best_sco_state_changed_hook(&pkt->sco_conn_state.addr,
                                        &pkt->sco_conn_state,
                                        pkt->sco_conn_state.state.sco_reason_code);
            break;
        case IBRT_CONN_EVENT_ACCESS_MODE:
            best_access_mode_changed_hook(pkt->access_mode_state.access_mode);
            break;
#if BLE_AUDIO_ENABLED
        case IBRT_CONN_EVENT_SMP_IA_EXCH_CMP:
        {
            ibrt_conn_smp_ia_exch_cmp_t* p_smp_ia_pkt = (ibrt_conn_smp_ia_exch_cmp_t*)pkt;
            app_ui_btmob_sm_t *p_mobile_link_sm = app_ui_find_local_link_info_by_addr((bt_bdaddr_t*)&p_smp_ia_pkt->addr);
            if (p_mobile_link_sm != NULL)  // peer device delete this address
            {
                LOG_I("app_ui:mobile device(%d) smp irk exchanged",p_mobile_link_sm->link_id);
                app_ui_mobile_push_evt_to_cache(p_mobile_link_sm,mgr_evt,0);
            }
            else
            {
                LOG_D("app_ui:can't find bt device addr: %02x:%02x:*:*:*:%02x",
                    p_smp_ia_pkt->addr.addr[0], p_smp_ia_pkt->addr.addr[1], p_smp_ia_pkt->addr.addr[5]);
            }
        }
            break;
#endif
        default:
            break;
    }
}


static void app_ui_super_fsm_pre_handle_box_event(app_ui_evt_t evt)
{
    bt_bdaddr_t *peer_tws_addr = app_ui_get_peer_tws_device_address();
    switch(evt)
    {
        case APP_UI_EV_FREE_MAN_MODE:
#ifdef BLE_HOST_SUPPORT
            bes_ble_recv_enter_freeman_mode(true);
#endif /* BLE_HOST_SUPPORT */
            app_ui_cancel_page(peer_tws_addr);
        //fall through
        case APP_UI_EV_TWS_PAIRING:
            app_ui_cancel_all_connecting_bt_device(false);
            app_dev_mgr_pairing_disconnect_device();
            break;
        case APP_UI_EV_CASE_OPEN:
            app_ui_tws_sm_reset_timers();
#ifdef BLE_HOST_SUPPORT
            bes_ble_gap_force_switch_adv(BLE_SWITCH_USER_BOX, true);
#endif /* BLE_HOST_SUPPORT */
            break;
        case APP_UI_EV_CASE_CLOSE:
        case APP_UI_EV_EXIT_EARBUD_MODE:
        {
#ifdef __IAG_BLE_INCLUDE__
            bes_ble_gap_disconnect_all();
            bes_ble_gap_stop_generic_adv();
            bes_ble_gap_force_switch_adv(BLE_SWITCH_USER_BOX, false);
#endif
            app_ui_exit_pairing_mode_ext(app_ui_get_config()->exit_pairing_on_peer_close);
            app_ui_update_scan_type_policy(SCAN_EV_DISABLE);
            app_ui_cancel_all_connecting_bt_device(true);
            app_ui_cancel_page(peer_tws_addr);
#if BLE_AUDIO_ENABLED
            bes_ble_bis_scan_pa_sync_stop();
            bes_ble_bis_sink_stop();
#endif
        }
        default:
            break;
    }
}

static void app_ui_handle_ibrt_ui_event(app_ui_event_type evt_type,app_ui_evt_t mgr_evt,app_ui_evt_pkt *pkt)
{
    switch(evt_type)
    {
        case APP_UI_EVENT_BOX_STATE:
            app_ui_super_state_machine_on_event(mgr_evt);
            break;
        case APP_UI_EVENT_OPERATION_STATE:
            app_ui_handle_operation_evt(pkt,mgr_evt);
            break;
        case APP_UI_EVENT_EXCHANGE_LINK_INFO:
            app_ui_super_state_machine_on_event(mgr_evt);
            break;
        case APP_UI_MOBILE_SM_RUN_COMPLETE:
            app_ui_super_state_machine_on_event(mgr_evt,(app_ui_evt_t)pkt->mobile_complete_evt.complete_evt);
            break;
        default:
            break;
    }
}

void app_ui_handle_event(ibrt_conn_evt_header *pkt)
{
    ibrt_conn_event_type evt_type = pkt->type;
    app_ui_evt_t ibrt_ui_evt = app_ui_map_event(pkt);
    if (ibrt_ui_evt == APP_UI_EV_UI_IGNORE)
    {
        LOG_I("app_ui:ignore evt type 0x%x", evt_type);
        return;
    }

    if ((evt_type != IBRT_CONN_EVENT_AVRCP_STATE) &&
        (evt_type != IBRT_CONN_EVENT_A2DP_STATE) &&
        (evt_type != IBRT_CONN_EVENT_HFP_STATE) &&
        (evt_type != IBRT_CONN_EVENT_SCO_CONNECTION_STATE)) {
        LOG_I("app_ui:evt_dispatch,type=0x%x,evt=%s", evt_type, app_ui_event_to_string(ibrt_ui_evt));
    }

    if ((app_ui_event_type)evt_type == APP_UI_EVENT_BOX_STATE || (app_ui_event_type)evt_type == APP_UI_EVENT_OPERATION_STATE) {
        app_ui_super_fsm_pre_handle_box_event((app_ui_evt_t)ibrt_ui_evt);
    }

    if ((evt_type & IBRT_CONN_EVENT_FIRST) == IBRT_CONN_EVENT_FIRST) {
        app_ui_handle_ibrt_core_event(evt_type, ibrt_ui_evt, (ibrt_conn_event_packet *)pkt);
    } else if ((evt_type & APP_UI_EVENT_FIRST) == APP_UI_EVENT_FIRST) {
        app_ui_handle_ibrt_ui_event((app_ui_event_type)evt_type, ibrt_ui_evt, (app_ui_evt_pkt *)pkt);
    } else {
        LOG_D("app_ui:unknown event type = 0x%x", evt_type);
    }
}

bud_box_state app_ui_get_local_box_state(void)
{
    return ibrt_conn_mgr.local_box_state;
}

void app_ui_set_local_box_state(bud_box_state state)
{
    ibrt_conn_mgr.local_box_state = state;

    best_mgr_local_box_state_update_hook(state);
}

bud_box_state app_ui_get_peer_box_state(void)
{
    return ibrt_conn_mgr.peer_box_state;
}

void app_ui_set_peer_box_state(bud_box_state box_state)
{
    ibrt_conn_mgr.peer_box_state = box_state;
}

static result_t app_ui_link_que_cached_hight_priority_event(void* ctx, void* data)
{
    app_ui_event_t *cached_event = (app_ui_event_t*)data;

    if (app_ui_is_high_priority_event(cached_event->event))
    {
        return RET_OK;
    }
    else
    {
        return RET_FAIL;
    }
}

void app_ui_send_tws_reconnect_event(app_ui_evt_t reconect_event)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    app_ui_event_t tws_reconnect_evt;
    app_ui_ibrt_pkt tws_reconnect_evt_pkt;

    if (app_ui_get_local_box_state() == IBRT_IN_BOX_CLOSED)
    {
        LOG_I("app_ui:disallow tws reconnect by box closed");
        return;
    }

    if (app_ui_queue_find_data_ext(&p_app_ui_ctx->box_evt_que,
                                     app_ui_link_que_cached_hight_priority_event, NULL))
    {
        LOG_I("app_ui:high priority event already in super que");
        return;
    }

    tws_reconnect_evt.event = reconect_event;
    tws_reconnect_evt.mask = 0;
    app_ui_mgr_push_box_evt_into_queue(&tws_reconnect_evt);

    tws_reconnect_evt_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    tws_reconnect_evt_pkt.ibrt_evt = reconect_event;
    app_ui_notify_ui_event((app_ui_evt_pkt *)&tws_reconnect_evt_pkt);
}

void *app_ui_get_box_evt_que(void)
{
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    return (void *)&p_app_ui_ctx->box_evt_que;
}

void app_ui_push_box_evt_into_queue(const void* user_action_evt)
{
    app_ui_mgr_push_box_evt_into_queue((const app_ui_event_t*)user_action_evt);
}

bool best_btmgr_tws_chnl_register(tws_chnl_user_t user, tws_chnl_recv_func_t user_handle)
{
    auto ctx = app_ui_info_ctx();

    if (ctx->tws_chnls[user].is_valid) {
        LOG_W("override user[%d] handle", user);
    }

    ctx->tws_chnls[user].user = user;
    ctx->tws_chnls[user].handle = user_handle;
    ctx->tws_chnls[user].is_valid = true;

    return true;
}

bool best_btmgr_tws_chnl_send_data(tws_chnl_user_t user, uint8_t *data_buf, uint16_t data_len)
{
    auto ctx = app_ui_info_ctx();
    uint8_t new_buf[APP_TWS_CTRL_BUFFER_MAX_LEN];
    uint8_t h = sizeof(tws_chnl_user_t);

    if (!ctx->tws_chnls[user].is_valid) {
        LOG_W("This user not registered");
        return false;
    }

    if (h + data_len > APP_TWS_CTRL_BUFFER_MAX_LEN) {
        LOG_W("Data length too large, header=%d curr=%d max=%d", h, data_len, APP_TWS_CTRL_BUFFER_MAX_LEN);
        return false;
    }

    *(tws_chnl_user_t *)new_buf = user;

    memcpy(new_buf+h, data_buf, data_len);

    return app_ibrt_common_chnl_send_data(new_buf, data_len + h);
}

bool best_btmgr_send_msg(app_ui_evt_t e)
{
    app_ui_ibrt_pkt msg;
    app_ui_event_t e_pkt;

    e_pkt.event = e;
    e_pkt.mask = 0;
    app_ui_mgr_push_box_evt_into_queue(&e_pkt);

    msg.header.type = APP_UI_EVENT_OPERATION_STATE;
    msg.ibrt_evt = e;
    msg.link_id = MOBILE_LINK_ID_INVALID;
    app_ui_notify_ui_event((app_ui_evt_pkt *)&msg);

    return true;
}

bool app_ui_bt_open()
{
    if (app_ui_get_local_box_state() != IBRT_IN_BOX_CLOSED) {
        LOG_D("already open");
        return false;
    }
    app_dev_mgr_event_entry(APP_UI_EV_CASE_OPEN);
    return true;
}

bool app_ui_bt_close()
{
    if (app_ui_get_local_box_state() != IBRT_IN_BOX_OPEN) {
        LOG_D("already close");
        return false;
    }
    app_dev_mgr_event_entry(APP_UI_EV_CASE_CLOSE);
    return true;
}

void app_ui_start_reconnect_all_mobile(uint8_t page_count)
{
    mgr_ctxt_t *ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    app_ui_btmob_sm_t *device = NULL;
    bt_ui_role_t tws_role = bts_core_get_ui_role();

    for (int i = 0; i < support_max_remote_link; i++)
    {
        device = &ctx->mobile_sm[i];
        if (device->is_valid)
        {
            if (bts_bt_if_is_dev_link_connecting(&device->current_addr) || osTimerIsRunning(device->reconnect_delay_timer_id))
            {
                LOG_I("Link %d is already in reconnecting", device->link_id);
                continue;
            }

            if (tws_role == BT_IBRT_SLAVE)
            {
                LOG_I("disallow reconnect in salve side");
            }
            else
            {
                app_ui_send_mobile_connect_event(&device->current_addr, APP_UI_MOBILE_MASTER_CHOICE_CONNECT, page_count);
            }
        }
    }
}

void app_ui_map_valid_device2nvrecord()
{
    return;
}

static bool app_ui_is_mobile_create_connection_allowed(const bt_bdaddr_t *mobile_addr, app_ui_event_t reconnect_evt, uint8_t reconnect_type)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    uint8_t link_id=app_ui_get_link_id_by_mobile_addr(mobile_addr);

    if (!app_ui_is_valid_address(mobile_addr))
    {
        LOG_I("invaild_address Shouldn't reconnect");
        return false;
    }

    // Reconnection is prohibited in pairing mode
    if (app_ui_in_pairing_mode())
    {
        LOG_I("app_ui:pairing mode should not reconnect");
        return false;
    }

    //whether the connection has been made by other means
    if (bts_bt_if_is_dev_link_connected(&p_app_ui_ctx->mobile_sm[link_id].current_addr)
        || bts_ibrt_conn_is_ibrt_link_connected(&p_app_ui_ctx->mobile_sm[link_id].current_addr))
    {
        LOG_I("app_ui:already connected should not reconnect");
        return false;
    }

    //whether related events exist in the queue
    if (app_ui_queue_find_data(&p_app_ui_ctx->mobile_sm[link_id].link_evt_que, &reconnect_evt)
        || app_ui_queue_find_data_ext_by_link(&p_app_ui_ctx->mobile_sm[link_id].link_evt_que, app_ui_link_que_cached_hight_priority_event_by_link, NULL,link_id))
    {
        LOG_I("app_ui:reconnect/case close event already in L que should not start internel reconnect");
        return false;
    }

    return true;
}

void app_ui_send_mobile_connect_event(const bt_bdaddr_t *mobile_addr, uint8_t reconnect_type, uint16_t choice_max_try_times)
{
    app_ui_ibrt_pkt reconnect_evt_pkt;
    app_ui_event_t reconnect_evt = {APP_UI_EV_MOBILE_RECONNECT,};
    app_ui_btmob_sm_t *mobile_link_sm = app_ui_find_mobile_connect_device(mobile_addr);

    if (app_ui_is_mobile_create_connection_allowed(mobile_addr, reconnect_evt, reconnect_type) == false)
    {
        LOG_I("not allow send_connect");
        return;
    }

    app_ui_btmob_sm_init_reconnect_param(mobile_link_sm, (app_ui_reconn_type_t)reconnect_type, choice_max_try_times);

    if (mobile_link_sm->max_try_reconnect_times == 0)
    {
        LOG_I("not allow send_connect");
        return;
    }

    reconnect_evt.event = APP_UI_EV_MOBILE_RECONNECT;
    reconnect_evt.mask |= (1<< mobile_link_sm->link_id);
    app_ui_mgr_push_box_evt_into_queue(&reconnect_evt);

    reconnect_evt_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
    reconnect_evt_pkt.ibrt_evt = APP_UI_EV_MOBILE_RECONNECT;
    reconnect_evt_pkt.link_id = mobile_link_sm->link_id;
    LOG_D("app_ui:send reconnect mobile link %d event",mobile_link_sm->link_id);
    app_ui_notify_ui_event((app_ui_evt_pkt *)&reconnect_evt_pkt);
}

void app_ui_choice_mobile_connect(const bt_bdaddr_t *mobile_addr, uint8_t max_try_count)
{
    if(!app_ui_max_mobile_device_connected())
    {
       if (bts_core_get_ui_role() == BT_IBRT_SLAVE)
        {
            LOG_I("plesase choice in master side,ignore");
        }
        else
        {
            app_ui_send_mobile_connect_event(mobile_addr, APP_UI_MOBILE_MASTER_CHOICE_CONNECT, max_try_count);
        }
    }
    else
    {
        LOG_I("MAX_NUM mobile,,ignore");
    }
}

bool app_ui_any_mobile_device_connected(void)
{
    int cur_connect = bts_bt_if_get_dev_acl_connected_count();

    return cur_connect != 0;
}

bool app_ui_max_mobile_device_connected(void)
{
    int cur_support = app_ui_support_max_links();
    int cur_connect = bts_bt_if_get_dev_acl_connected_count();

    return cur_support == cur_connect;
}


bool app_ui_event_has_been_queued(const bt_bdaddr_t* remote_addr,app_ui_evt_t event)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    app_ui_event_t *find_evt = (app_ui_event_t*)&event;
    app_ui_btmob_sm_t *p_remote_link = NULL;

    if(remote_addr == NULL)
    {
        return false;
    }

    /* first find from super queue */
    if(app_ui_queue_find_data(&p_app_ui_ctx->box_evt_que,find_evt))
    {
        LOG_D("app_ui:event cached in super queue");
        return true;
    }

    /* secondly, find from link queue */
    p_remote_link = app_ui_find_local_link_info_by_addr(remote_addr);
    if(p_remote_link == NULL)
    {
        return false;
    }

    if(app_ui_queue_find_data(&p_remote_link->link_evt_que,find_evt))
    {
        LOG_D("app_ui:event cached in link queue");
        return true;
    }
    else
    {
        return false;
    }
}

app_ui_evt_t app_ui_get_active_event(const bt_bdaddr_t* remote_addr)
{
    app_ui_btmob_sm_t *p_remote_link = NULL;

    if(remote_addr == NULL)
    {
        return APP_UI_EV_NONE;
    }

    p_remote_link = app_ui_find_local_link_info_by_addr(remote_addr);
    if(p_remote_link != NULL)
    {
        return p_remote_link->active_evt;
    }
    else
    {
        return APP_UI_EV_NONE;
    }
}

bool app_ui_get_remote_name(const bt_bdaddr_t *remote_addr, char *nameStr, uint8_t *nameLen)
{
    btif_device_record_t record;
    if (BT_STS_SUCCESS != bth_ef_nv_find_record(remote_addr, &record)) {
        LOG_D("Warning! Not find record");
        return false;
    }

    POSSIBLY_UNUSED const uint8_t *addr = remote_addr->address;
    uint8_t len = strlen(record.remote_dev_name);

    memcpy(nameStr, record.remote_dev_name, len + 1);
    *nameLen = len;
    LOG_D("Remote name=%s, addr=%02x:%02x:%02x:%02x:%02x:%02x", nameStr,
          addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);
    return true;
}

void app_ui_handle_vender_event(uint8_t evt_type, uint8_t * buffer, uint32_t length)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();

    if (p_app_ui_ctx->vender_event_handler)
    {
        p_app_ui_ctx->vender_event_handler(evt_type, buffer, length);
    }
}

#if BLE_AUDIO_ENABLED
/* below are le functions realization, all functions will wrap up with "BLE_AUDIO_ENABLED" */



void app_ui_send_le_device_run_complete_event(uint16_t link_id,app_ui_evt_t event)
{
    app_ui_mobile_link_pkt mobile_link_evt_pkt;

    mobile_link_evt_pkt.header.type  = APP_UI_MOBILE_SM_RUN_COMPLETE;
    mobile_link_evt_pkt.link_type    = 1;
    mobile_link_evt_pkt.link_id      = link_id;
    mobile_link_evt_pkt.complete_evt = (uint16_t)event;

    app_ui_notify_ui_event((app_ui_evt_pkt *)&mobile_link_evt_pkt);
}

static void app_ui_start_handle_le_link_event(const app_ui_event_t *trigger_evt)
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for(uint8_t link_idx = 0; link_idx <= support_max_remote_link; link_idx++)
    {
        app_ui_event_t next_excute_evt = {APP_UI_EV_NONE,};
        le_device_sm *device = &p_app_ui_ctx->le_device[link_idx];

        if(!device->used)
        {
            LOG_D("app_ui:le device(%d) not active", device->id);
            continue;
        }

        if((trigger_evt->mask != 0) && !(trigger_evt->mask &(0x1 << link_idx)))
        {
            LOG_D("app_ui:this is not le link%d's event", link_idx);
            continue;
        }

        if (app_ui_queue_empty(&device->evt_que))
        {
            LOG_D("app_ui:evt %s already run", app_ui_event_to_string(trigger_evt->event));
            continue;
        }

        app_ui_queue_front(&device->evt_que,&next_excute_evt);

        if (next_excute_evt.event != trigger_evt->event)
        {
            LOG_I("app_ui:le link %d (mask:0x%x) waiting last evt %s,%s", link_idx,trigger_evt->mask,
                  app_ui_event_to_string(next_excute_evt.event),app_ui_event_to_string(trigger_evt->event));
            continue;
        }

        LOG_I("app_ui:run le link evt,idx %d,%s", link_idx, app_ui_event_to_string(next_excute_evt.event));

        le_device_set_active_evt(device,next_excute_evt.event);
        app_ui_le_push_link_to_cache(device,next_excute_evt.event);
    }
}

void app_ui_le_device_sm_init(void)
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();

    for (int i = 0; i <= support_max_remote_link; i++)
    {
        le_device_sm_init(i,&p_app_ui_ctx->le_device[i]);
    }
}

le_device_sm *app_ui_find_le_device_by_conidx(uint8_t conidx)
{
    uint8_t max_support_link = app_ibrt_conn_support_max_mobile_dev();
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();

    for (uint8_t i = 0; i <= max_support_link; i ++)
    {
        le_device_sm *device = &p_app_ui_ctx->le_device[i];
        if (device->used && device->conidx == conidx)
        {
            return device;
        }
    }
    LOG_D("app_ui:can't find conidx=%d device", conidx);

    return NULL;
}

le_device_sm *app_ui_find_le_device_by_addr(ble_addr_t *addr)
{
    uint8_t max_support_link = app_ibrt_conn_support_max_mobile_dev();
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();

    for (uint8_t i = 0; i <= max_support_link; i ++)
    {
        le_device_sm *device = &p_app_ui_ctx->le_device[i];
        if (device->used && (memcmp(addr, &device->address, sizeof(ble_addr_t))==0))
        {
            return device;
        }
    }
    LOG_D("app_ui:can't not find device, addr_type=%d, addr: %02x:%02x:*:*:*:%02x", addr->addr_type,
        addr->addr[0], addr->addr[1], addr->addr[5]);
    return NULL;
}

le_device_sm *app_ui_make_new_le_device(ble_addr_t *addr, uint8_t conidx)
{
    uint8_t max_support_link = app_ibrt_conn_support_max_mobile_dev();
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();

    LOG_I("app_ui:make new le device, conidx=%d, addr_type=%d, addr: %02x:%02x:*:*:*:%02x",
        conidx, addr->addr_type, addr->addr[0], addr->addr[1], addr->addr[5]);

    le_device_sm *device = app_ui_find_le_device_by_addr(addr);
    if (device != NULL)
    {
        LOG_D("app_ui:device already exist, device_id=%d", device->id);
        return device;
    }

    for (uint8_t i = 0; i <= max_support_link; i ++)
    {
        device = &p_app_ui_ctx->le_device[i];
        if (!device->used)
        {
            device->used = true;
            device->conidx = conidx;
            memcpy(&device->address, addr, sizeof(ble_addr_t));
            le_device_sm_start(device);
            LOG_I("app_ui:new le device, device_id=%d", device->id);
            return device;
        }
    }
    RUNTIME_ASSERT(0, "app_ui:no more res, plz check");
    return NULL;
}

static void app_ui_handle_le_mobile_link_event(app_ui_evt_t evt, void* evt_pkt)
{
    AOB_EVENT_MOB_STATE_T *pkt = (AOB_EVENT_MOB_STATE_T *)evt_pkt;
    le_device_sm *device = NULL;
    BleDevicePairingInfo pair_info = { 0 };
    BLE_ADDR_INFO_T peer_le_addr = { 0 };
    bool found = false;

    LOG_I("app_ui:handle_le_mobile evt:%s", app_ui_event_to_string(evt));
    if (evt == APP_UI_EV_LE_MOB_CONNECTED)
    {
        device = app_ui_make_new_le_device((ble_addr_t *)(&pkt->peer_bdaddr), pkt->conidx);
        RUNTIME_ASSERT(device, "no more resource, please check");
        // Trigger peer that lea is connected
        app_ui_sync_peer_lea_mob_connected((ble_bdaddr_t *)(&pkt->peer_bdaddr));

        // record lea supp
        memcpy(peer_le_addr.addr, &pkt->peer_bdaddr, sizeof(bt_bdaddr_t));
        found = nv_record_blerec_get_paired_dev_from_addr(&pair_info, &peer_le_addr);
        pair_info.peer_lea_supp = true;
        if (found)
        {
            bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_REFRESH_INFO, &pair_info);
        }
    }
    else if (evt == APP_UI_EV_LE_MOB_DISCONNECTED)
    {
        bta_tws_attributes_t* p_app_ui_config = app_ui_get_config();
        if(p_app_ui_config->enter_pairing_on_mobile_disconnect)
        {
            if ((app_ui_all_mobile_link_is_disconnected()) && (app_ui_any_ble_audio_links() == false))
            {
                LOG_I("app_ui:enter pairing on all mobile disconnected");
                app_ui_enter_pairing_mode_ext();
            }
        }
    }

    if (device == NULL)
    {
        device = app_ui_find_le_device_by_addr((ble_addr_t *)&pkt->peer_bdaddr);
    }

    if (device)
    {
        app_ui_le_push_link_to_cache(device, evt,pkt->state.err_code);
    }
}

static void app_ui_handle_le_core_event(app_ui_evt_t evt, void *evt_pkt)
{
    AOB_EVENT_HEADER_T* evt_hdr = (AOB_EVENT_HEADER_T*)evt_pkt;
    switch (evt_hdr->type)
    {
        case AOB_EVENT_MOB_CONNECTION_STATE:
            app_ui_handle_le_mobile_link_event(evt, evt_pkt);
            break;
        case AOB_EVENT_SIRK_REFRESHED:
            LOG_D("app_ui:sirk refreshed");
            app_ui_super_state_machine_on_event(evt);
            break;
        default:
            break;
     }
}

void app_ui_handle_le_event(void *event)
{
    app_ui_evt_t ui_evt = app_ui_map_le_event(event);

    if (ui_evt == APP_UI_EV_UI_IGNORE)
    {
        return;
    }

    if ((ui_evt & LE_DEVICE_CONN_EVT_MASK) == LE_DEVICE_CONN_EVT_MASK)
    {
        app_ui_handle_le_core_event(ui_evt, event);
    }
    else
    {
        LOG_D("app_ui:warning,not le event(0x%x), plz check",ui_evt);
    }
}

void app_ui_le_link_event_run_complete(le_device_sm *device, app_ui_evt_t complete_evt, app_ui_evt_t latest_evt)
{
    app_ui_queue_pop(&device->evt_que);
    app_ui_event_t next_excute_evt = {APP_UI_EV_NONE,};

    if (app_ui_queue_empty(&device->evt_que))
    {
        if (app_ui_is_high_priority_event(complete_evt) && app_ui_check_other_link_evt_run_complete(0xFF))
        {
            app_ui_send_le_device_run_complete_event(device->id, complete_evt);
        }
        return ;
    }

    app_ui_queue_front(&device->evt_que,&next_excute_evt);
    le_device_set_active_evt(device,next_excute_evt.event);
    app_ui_le_push_link_to_cache(device,next_excute_evt.event);
}

void app_ui_start_run_evt_on_le_link(le_device_sm *device, app_ui_evt_t trigger_evt, uint32_t param0 = 0, uint32_t param1 = 0)
{
    le_device_sm_on_evt(device, (uint32_t)trigger_evt, param0, param1);

    if (le_device_is_run_complete(device))
    {
        app_ui_evt_t complete_evt, latest_evt;
        le_device_pop_run_complete_info(device, &complete_evt, &latest_evt);
        app_ui_le_link_event_run_complete(device, complete_evt, latest_evt);
    }
    else
    {
        LOG_I("app_ui:%s(0x%x) on le link(%d) haven't run complete",
            app_ui_event_to_string(device->active_evt),device->active_evt,device->id);
    }

    // free le link when disconnect
    if (le_device_is_disconnected(device))
    {
        le_device_destroy(device);
    }
}

void app_ui_notify_bt_nv_recored_changed(bt_bdaddr_t* mobile_addr)
{
    LOG_D("app_ui:notify peer bt nv changed role:%d, addr: %02x:%02x:*:*:*:%02x",bts_core_get_ui_role(),
        mobile_addr->address[0], mobile_addr->address[1], mobile_addr->address[5]);

    app_ibrt_conn_notify_bt_nv_changed(mobile_addr);
}

static void app_ui_recv_nv_record_changed_handler(const bt_bdaddr_t* mobile_addr)
{
    BleDevicePairingInfo ble_record;
    BLE_ADDR_INFO_T ble_connect_addr;

    ble_connect_addr.addr_type = BES_ADDR_PUBLIC;
    memcpy(ble_connect_addr.addr, (uint8_t *)mobile_addr, BD_ADDR_LEN);
    LOG_D("app_ui:recv trigger peer start adv role:%d", bts_core_get_ui_role());
    if(nv_record_blerec_get_paired_dev_from_addr(&ble_record, &ble_connect_addr))
    {
        bluetooth_nv_mgr_ble_record_del(BLE_NV_REC_DEL_BT_NV_REC_CHG, (uint8_t *)mobile_addr);
    }
}

/*
 * salve first time connect ble device.
*/
static void app_ui_sync_smp_device_handler(app_ui_smp_info_pkt *p_pkt)
{
    LOG_D(" %s.",__func__);

    bes_ble_gap_set_rpa_list(&p_pkt->ble_addr, p_pkt->irk);
}

bool app_ui_any_ble_audio_links(void)
{
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    le_device_sm *device = NULL;

    for (int i = 0; i <= support_max_remote_link; i++) {
        device = &p_app_ui_ctx->le_device[i];
        if (device->used && le_device_using_audio(device)) {
            LOG_D("le conidx=%d, support leaudio", device->conidx);
            return true;
        }
    }
    return false;
}

void app_ui_keep_only_the_leaudio_device(uint8_t conidx)
{
    ble_bdaddr_t remote_addr = {{0}};
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mgr_ctxt_t *p_app_ui_ctx = app_ui_info_ctx();
    app_ui_btmob_sm_t *device = NULL;

    if (!bes_ble_gap_get_peer_solved_addr(conidx, &remote_addr))
    {
        LOG_D("app_ui:failed to get solved addr");
        return;
    }

    LOG_D("%s addr: %02x:%02x:*:*:*:%02x", __func__,
        remote_addr.addr[0], remote_addr.addr[1], remote_addr.addr[5]);

    for (int i = 0; i < support_max_remote_link; i++)
    {
        device = &p_app_ui_ctx->mobile_sm[i];
        if (device->is_valid)
        {
            if (memcmp(&device->current_addr, remote_addr.addr, sizeof(bt_bdaddr_t)) != 0)
            {
                LOG_D("destroy addr: %02x:%02x:xx:xx:%02x:%02x",
                      device->current_addr.address[0], device->current_addr.address[1],
                      device->current_addr.address[4], device->current_addr.address[5]);
                app_ui_destroy_device(&device->current_addr, false);
            }
        }
    }
}

void app_ui_disconnect_the_correspond_le_link(uint8_t *pub_addr)
{
    uint8_t lid = ble_audio_get_mobile_lid_by_pub_address(pub_addr);

    if (lid != INVALID_CONNECTION_INDEX)
    {
        LOG_D("app_ui:%s", __func__);
        /* for current only support one leaudio, so just call disc all */
        ble_audio_mobile_disconnect_device(lid);
    }
}

#endif /* BLE_AUDIO_ENABLE */

/*
 * below are callbacks from other modules, need handle them in ui thread
*/

/* exchange info callbacks */
static void app_ui_exchange_info_callback(uint16_t rsp_req, uint8_t *p_buff, uint16_t length)
{
    app_ui_link_info_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(app_ui_link_info_pkt));

    p_pkt.rsp_req = rsp_req;

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_exchange_info_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_exchange_info_rsp_callback(uint8_t *p_buff, uint16_t length)
{
    app_ui_link_info_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(app_ui_link_info_pkt));

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_exchange_info_rsp_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_exchange_info_rsp_timeout_callback(uint8_t *p_buff, uint16_t length)
{
    app_ui_link_info_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(app_ui_link_info_pkt));

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_exchange_info_rsp_timeout_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_exchange_info_fail_callback(uint8_t *p_buff)
{
    app_ui_link_info_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(app_ui_link_info_pkt));

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_exchange_fail_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

/* notify info callbacks */
static void app_ui_link_run_complete_callback(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    moblie_running_info_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(moblie_running_info_pkt));

    p_pkt.rsp_seq = rsp_seq;

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_link_run_complete_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_link_run_complete_rsp_callback(uint8_t *p_buff, uint16_t length)
{
    moblie_running_info_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(moblie_running_info_pkt));

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_link_run_complete_rsp_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_link_run_complete_info_rsp_timeout_callback(uint8_t *p_buff, uint16_t length)
{
    app_ui_move_func_to_ui_thread((uint32_t)app_ui_link_run_complete_info_rsp_timeout_handler,
                                  APP_FUNC_TYPE_BASIC,
                                  0, 0, 0, 0);
}

static void app_ui_peer_run_complete_callback(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    moblie_running_info_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(moblie_running_info_pkt));

    p_pkt.rsp_seq = rsp_seq;

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_peer_run_complete_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_peer_run_complete_rsp_callback(uint8_t *p_buff, uint16_t length)
{
    moblie_running_info_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(moblie_running_info_pkt));

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_peer_run_complete_rsp_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_peer_run_complete_info_rsp_timeout_callback(uint8_t *p_buff, uint16_t length)
{
    app_ui_move_func_to_ui_thread((uint32_t)app_ui_peer_run_complete_info_rsp_timeout_handler,
                                  APP_FUNC_TYPE_BASIC,
                                  0, 0, 0, 0);
}

/* destroy device callbacks */
static void app_ui_destroy_device_callback(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ui_destroy_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(app_ui_destroy_pkt));

    p_pkt.rsp_seq = rsp_seq;

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_destroy_device_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_destroy_device_rsp_callback(uint8_t *p_buff, uint16_t length)
{
    app_ui_destroy_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(app_ui_destroy_pkt));

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_destroy_device_rsp_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_destroy_device_rsp_timeout_callback(uint8_t *p_buff, uint16_t length)
{
    app_ui_destroy_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(app_ui_destroy_pkt));

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_destroy_device_rsp_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_reveirv_peer_ui_info_callback(uint8_t *p_buff, uint16_t length)
{
    app_ui_evt_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, length);

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_recv_peer_ui_info_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_common_chnl_recv_callback(uint8_t *p_buff, uint16_t length)
{
    uint32_t new_buf = (uint32_t)bt_svc_base_buf_malloc(length);

    memcpy((uint8_t *)new_buf, p_buff, length);

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_common_chnl_recv_handler,
                                  APP_FUNC_TYPE_BASIC,
                                  new_buf, length, 0, 0);
}

bool app_ui_need_delay_mob_reconn()
{
    if (bts_core_is_freeman_mode()) {
        LOG_D("Freeman mode, no need delay mobile conn");
        return false;
    }
    return app_ui_tws_need_delay_mob_reconn();
}

#if BLE_AUDIO_ENABLED
static void app_ui_recv_nv_record_changed_callback(uint8_t* p_buf,uint16_t length)
{
    app_ui_evt_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt.address, (uint8_t *)p_buf, sizeof(bt_bdaddr_t));

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_recv_nv_record_changed_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_sync_smp_device_callback(uint8_t* p_buf,uint16_t length)
{
    app_ui_evt_pkt p_pkt;

    memcpy((uint8_t *)&p_pkt.smp_pkt, (uint8_t *)p_buf, length);

    app_ui_move_func_to_ui_thread((uint32_t)app_ui_sync_smp_device_handler,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}
#endif

static void app_ui_send_dev_mgr_callback(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    dev_send_mgr_t p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(dev_send_mgr_t));
    app_ui_move_func_to_ui_thread((uint32_t)app_dev_mgr_recv_req_dev_mgr_handle,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, rsp_seq, 0, 0);
}

static void app_ui_send_dev_mgr_rsp_callback(uint8_t *p_buff, uint16_t length)
{
    dev_send_mgr_t p_pkt;

    memcpy((uint8_t *)&p_pkt, p_buff, sizeof(dev_send_mgr_t));
    app_ui_move_func_to_ui_thread((uint32_t)app_dev_mgr_recv_dev_mgr_rsp_handle,
                                  APP_FUNC_TYPE_COMPLEX,
                                  (uint32_t)&p_pkt, 0, 0, 0);
}

static void app_ui_send_dev_mgr_timeout_callback(uint8_t *p_buff, uint16_t length)
{
    app_ui_move_func_to_ui_thread((uint32_t)app_dev_mgr_recv_dev_mgr_rsp_timeout_handle,
                                  APP_FUNC_TYPE_BASIC,
                                  0, 0, 0, 0);
}

static const app_ibrt_cmd_ui_handler_cb ibrt_ui_cmd_handler_cbs =
{
    .send_mgr_info_hanlder_cb                   = app_ui_exchange_info_callback,
    .send_mgr_info_rsp_handler_cb               = app_ui_exchange_info_rsp_callback,
    .send_mgr_info_rsp_timeout_hanlder_cb       = app_ui_exchange_info_rsp_timeout_callback,
    .send_mgr_info_fail_cb                      = app_ui_exchange_info_fail_callback,

    .link_run_complete_info_handler             = app_ui_link_run_complete_callback,
    .link_run_complete_info_rsp_handler         = app_ui_link_run_complete_rsp_callback,
    .link_run_complete_info_rsp_timeout_handler = app_ui_link_run_complete_info_rsp_timeout_callback,

    .peer_run_complete_info_handler             = app_ui_peer_run_complete_callback,
    .peer_run_complete_info_rsp_handler         = app_ui_peer_run_complete_rsp_callback,
    .peer_run_complete_info_rsp_timeout_handler = app_ui_peer_run_complete_info_rsp_timeout_callback,

    .sync_info_handler                          = app_ui_sync_info_cb_handler,
    .sync_info_rsp_handler                      = app_ui_sync_info_cb_rsp_handler,
    .sync_info_rsp_timeout_handler              = app_ui_sync_info_cb_rsp_timeout_handler,

    .destroy_device_handler                     = app_ui_destroy_device_callback,
    .destroy_device_rsp_handler                 = app_ui_destroy_device_rsp_callback,
    .destroy_device_rsp_timeout_handler         = app_ui_destroy_device_rsp_timeout_callback,

    .notify_ui_info_handler                     = app_ui_reveirv_peer_ui_info_callback,

    .common_chnl_recv_handler                   = app_ui_common_chnl_recv_callback,
#if BLE_AUDIO_ENABLED
    .notify_peer_bt_nv_recored_changed_handler  = app_ui_recv_nv_record_changed_callback,
    .sync_deivce_irk_handler                    = app_ui_sync_smp_device_callback,
#endif

    .send_dev_mgr_hanlder_cb                    = app_ui_send_dev_mgr_callback,
    .send_dev_mgr_rsp_handler_cb                = app_ui_send_dev_mgr_rsp_callback,
    .send_dev_mgr_rsp_timeout_hanlder_cb        = app_ui_send_dev_mgr_timeout_callback,
};

static const app_ibrt_profiles_hook_cb profiles_hook_cb =
{
    .ibrt_a2dp_state_changed_hook                   = best_a2dp_state_changed_hook,
    .ibrt_hfp_state_changed_hook                    = best_hfp_state_changed_hook,
    .ibrt_avrcp_state_changed_hook                  = best_avrcp_state_changed_hook,
};

bool app_ui_is_reconnect_evt(app_ui_evt_t evt)
{
    if ((evt == APP_UI_EV_CASE_OPEN) || (evt == APP_UI_EV_PEER_CASE_OPEN)
        || (evt == APP_UI_EV_UNDOCK) || (evt == APP_UI_EV_PEER_UNDOCK)
        || (evt == APP_UI_EV_WEAR_UP) || (evt == APP_UI_EV_PEER_WEAR_UP)
        || (evt == APP_UI_EV_MOBILE_RECONNECT) || (evt == APP_UI_EV_PEER_MOBILE_RECONNECT)
        || (evt == APP_UI_EV_TWS_RECONNECT) || (evt == APP_UI_EV_PHONE_CONNECT))
    {
        return true;
    }

    if (evt == APP_UI_EV_AUTO_CONNECT_SIG || evt == APP_UI_EV_PEER_AUTO_CONNECT_SIG) {
        return true;
    }

    return false;
}

bool app_ui_is_disconnect_evt(app_ui_evt_t evt)
{
    if ((evt == APP_UI_EV_CASE_CLOSE)
        || (evt == APP_UI_EV_SYS_SHUTDOWN)
        || (evt == APP_UI_EV_EXIT_EARBUD_MODE)
        || (evt == APP_UI_EV_DELETE_RECORD)
        || (evt == APP_UI_EV_DESTROY_DEVICE)
        || (evt == APP_UI_EV_ALL_DISCONNECT_SIG)
        || (evt == APP_UI_EV_ALL_BT_DISCONNECT_SIG))
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool app_ui_is_changed_to_ui_master_on_tws_disconnected(void)
{
    return app_ui_get_config()->is_changed_to_ui_master_on_tws_disconnected;
}

void app_ui_device_connect_notify(const bt_bdaddr_t *addr)
{
    app_ui_ibrt_pkt phone_connect_evt;

    phone_connect_evt.header.type = APP_UI_EVENT_OPERATION_STATE;
    phone_connect_evt.ibrt_evt = APP_UI_EV_PHONE_CONNECT;
    memcpy((uint8_t*)&phone_connect_evt.addr,addr,sizeof(bt_bdaddr_t));

    LOG_D("notify phone connect indication");
    app_ui_notify_ui_event((app_ui_evt_pkt*)&phone_connect_evt);
}

static bool (*g_ui_secure_request_callback)(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req) = NULL;

void app_ui_register_ui_secure_request_callback(bool (*cb)(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req))
{
    g_ui_secure_request_callback = cb;
}

uint8_t app_ui_user_secure_request_handler(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req)
{
    uint8_t ret = 0xff;
    if (g_ui_secure_request_callback)
    {
        ret = (uint8_t)g_ui_secure_request_callback(bdaddr, local_initiate, is_bt_acl, conn_req);
    }
    return ret;
}

static bool app_ui_capability_request_handler(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req)
{
    uint8_t user_ret = 0xff;
    bool pairing_mode = app_ui_in_pairing_mode();
    bool dev_pairing = app_ui_is_dev_pairing_state();

    LOG_I("ui secure request state:%d->%d", pairing_mode, dev_pairing);
    if (pairing_mode && !dev_pairing)
    {
        if (conn_req == false)
        {
            app_ui_update_dev_pairing_state(true);
        }
        return true;
    }
    //Need to accept connection requests,because peer LEA delay smp pairing,
    if ((is_bt_acl == false) && !bts_tws_if_is_nv_master())
    {
#if BLE_AUDIO_ENABLED
        BLE_ADDR_INFO_T ble_connect_addr;

        ble_connect_addr.addr_type = BES_ADDR_PUBLIC;
        memcpy(ble_connect_addr.addr, (uint8_t *)bdaddr, BD_ADDR_LEN);

        if (app_dev_mgr_check_lea_connected_by_addr((const bt_bdaddr_t *)bdaddr))
        {
            return true;
        }
#endif
    }

    if (bts_bt_conn_io_capbility_request_notify_gfps((const bt_bdaddr_t *)bdaddr, local_initiate))
    {
        return true;
    }

    user_ret = app_ui_user_secure_request_handler(bdaddr, local_initiate, is_bt_acl, conn_req);
    LOG_I("user secure request=%d", user_ret);
    if (user_ret != 0xff && user_ret != 0)
    {
        return true;
    }

    return false;
}

static bool app_ui_check_allow_profile_connect(void)
{
    bud_box_state  box_state = app_ui_get_local_box_state();

    if(box_state == IBRT_IN_BOX_CLOSED)
    {
        LOG_D("######app_ibrt_internal_profile_connect failed,box is closed!!!");
        return false;
    }
    return true;
}

const static bts_bt_to_ui_cbs_t bt_cbs = {
    .bt_event_notify                     = app_ui_notify_bt_core_event,
    .dev_connect_ind                     = app_ui_device_connect_notify,
    .io_capbility_request                = app_ui_capability_request_handler,
    .ui_allow_profile_connect            = app_ui_check_allow_profile_connect,
};

const static bts_tws_to_ui_cbs_t tws_cbs = {
    .tws_event_notify                     = app_ui_notify_bt_core_event,
    .tws_disconnect_update_ui_master_cfg  = app_ui_is_changed_to_ui_master_on_tws_disconnected,
};

const static bts_ibrt_to_ui_cbs_t ibrt_cbs = {
    .ibrt_event_notify                    = app_ui_notify_bt_core_event,
    .vendor_event_notify                  = app_ui_handle_vender_event,
};

void app_ui_init()
{
    LOG_I("UX VERSION: 0x%x", UX_VERSION);
    LOG_I("UX  COMMIT: %s", UX_COMMIT_ID);
    LOG_I("Build Date %s, %s", __DATE__, __TIME__);
    mgr_ctxt_t *ctx = app_ui_info_ctx();

    memset(ctx, 0, sizeof(mgr_ctxt_t));

    ctx->need_reload = true;
    ctx->local_reload_complete = false;
    ctx->peer_reload_complete = false;
    ctx->rs_ongoing = false;
    ctx->local_box_state = IBRT_IN_BOX_CLOSED;
    ctx->super_state = SUPER_STATE_IDLE;
    ctx->tran_trigger_evt = APP_UI_EV_NONE;
    ctx->enable_page = true;
    ctx->peer_box_state = IBRT_BOX_UNKNOWN;
    ctx->accepting = false;
    ctx->enter_pairing = false;

    auto load_mode_from_nv = [ctx]() {
        uint8_t mode = nv_record_get_conn_mode();

        memcpy(&ctx->conn_mode, &mode, 1);

        LOG_I("load_nv: mode=%d", mode);
        LOG_I("load_nv: multipoint=%d, leaudio=%d",
                ctx->conn_mode.multipoint_mode, ctx->conn_mode.leaudio_mode);
        LOG_I("bt_cfg: BT_DEVICE_NUM=%d", BT_DEVICE_NUM);
    };

    load_mode_from_nv();
    app_ibrt_conn_clear_freeman_enable();
    app_dev_mgr_init((multipoint_mode_t)ctx->conn_mode.multipoint_mode, ctx->conn_mode.leaudio_mode);
    app_ui_queue_init(&ctx->box_evt_que);
    app_ui_reset_all_local_links_req_packet();
    app_ui_reset_mobile_link_info();
    app_ui_link_mgr_sync_flag_init();
    app_ibrt_conn_reg_cmd_handler_cbs(&ibrt_ui_cmd_handler_cbs);
    bts_bt_sink_register_ui_profile_hook_callbcak(&profiles_hook_cb);
    bts_tws_reg_tws_share_info_cb(app_ui_share_info_callback);
    app_ibrt_conn_set_mobile_ssp_fail_cb(app_ui_mobile_ssp_failed_callback);
    bts_bt_sink_register_connection_complate_callback(app_ui_connection_complete_callback);
    app_ui_mgr_link_sm_init(ctx->mobile_sm, &ctx->config);
    app_ui_init_incoming_pending_fifo();
    app_ibrt_conn_reg_super_handle_connect_req_cb(app_ui_incoming_conn_req_callback);
#if BLE_AUDIO_ENABLED
    bt_svc_lea_gap_adv_init(ctx->conn_mode.leaudio_mode);
    app_ui_le_device_sm_init();
    bt_svc_lea_gap_set_adv_enable_flag(false);
#endif
    app_ui_load_mobile_link_from_nv();
    app_ui_event_handler_init();
    bts_bt_conn_register_ui_cbs(&bt_cbs);
    bts_tws_conn_register_ui_cbs(&tws_cbs);
    bts_ibrt_conn_register_ui_cbs(&ibrt_cbs);
    app_ui_mobile_cache_event_init();
    app_ui_pairing_ctl_init();
    bud_box_event_handle_init();
    scanMgrInit();
}

void app_ui_dump_status()
{
    mgr_ctxt_t* p_app_ui_ctx = app_ui_info_ctx();
    int support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    POSSIBLY_UNUSED tws_role_e current_link_role = TWS_ROLE_UNKNOW;

    LOG_D("UX VERSION: 0x%x", UX_VERSION);
    LOG_D("UX  COMMIT: %s", UX_COMMIT_ID);
    LOG_D("Build Date %s, %s", __DATE__, __TIME__);
    LOG_D("Box State:local=%s, peer=%s",
          app_ui_box_state_to_string(p_app_ui_ctx->local_box_state),
          app_ui_box_state_to_string(p_app_ui_ctx->peer_box_state));
    LOG_D("TWS link status=%d, UI Role=%s",
          bts_tws_if_is_tws_link_connected(),
          bts_core_uirole2str(bts_core_get_ui_role()));
    LOG_D("Super State=[%s], event queue:", super_state_to_string(p_app_ui_ctx->super_state));
    app_ui_queue_foreach(&p_app_ui_ctx->box_evt_que,app_ui_foreach_print_queue_event,NULL);

    for(int idx = 0; idx < support_max_remote_link; idx++)
    {
        if(!p_app_ui_ctx->mobile_sm[idx].is_valid) {
            LOG_D("Local link(%d) is invalid", idx);
            continue;
        }
        current_link_role = bts_bt_sink_conn_get_ibrt_role(&p_app_ui_ctx->mobile_sm[idx].current_addr);
        DUMP8_D(p_app_ui_ctx->mobile_sm[idx].current_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
        uint8_t remoteCod[3] = {0};
        app_bt_get_remote_cod_by_addr(&p_app_ui_ctx->mobile_sm[idx].current_addr, remoteCod);
        LOG_D("Device COD = %02x %02x %02x ",remoteCod[0],remoteCod[1],remoteCod[2]);
        LOG_D("Local link(%d) role=%d", idx, current_link_role);
        LOG_D("Local link(%d) box evt = %s",idx,app_ui_event_to_string(p_app_ui_ctx->mobile_sm[idx].active_evt));
        LOG_D("Local link(%d) is_busy status = %d",idx,p_app_ui_ctx->mobile_sm[idx].hold_run_permission);
        LOG_D("Local link(%d) mobile connected status = %d",idx,bts_bt_if_is_dev_link_connected(&p_app_ui_ctx->mobile_sm[idx].current_addr));
        LOG_D("Local link(%d) ibrt connected status = %d",idx,bts_ibrt_conn_is_ibrt_connected(&p_app_ui_ctx->mobile_sm[idx].current_addr));
        LOG_D("Local link(%d) tws role = %d",idx,current_link_role);
        LOG_D("Local link(%d) link event queue:", idx);
        app_ui_queue_foreach(&p_app_ui_ctx->mobile_sm[idx].link_evt_que,app_ui_foreach_print_queue_event,NULL);
        LOG_D("Peer link(%d) box evt = %s",idx,app_ui_event_to_string((app_ui_evt_t)p_app_ui_ctx->mobile_sm[idx].peer_share_info.box_event));
        LOG_D("Peer link(%d) is_busy status = %d",idx,p_app_ui_ctx->mobile_sm[idx].peer_share_info.is_busy);
        LOG_D("Peer link(%d) mobile connected status = %d",idx,p_app_ui_ctx->mobile_sm[idx].peer_share_info.mobile_link_status);
        LOG_D("Peer link(%d) ibrt connected status = %d",idx,p_app_ui_ctx->mobile_sm[idx].peer_share_info.ibrt_link_status);
    }
#if BLE_AUDIO_ENABLED
    for (int i = 0; i <= support_max_remote_link; i++)
    {
        le_device_sm *device = &p_app_ui_ctx->le_device[i];

        if (!device->used)
        {
            continue;
        }

        LOG_D("le link(%d) busy status %d", device->id, le_device_is_running(device));
        LOG_D("le link(%d) box event %s", device->id, app_ui_event_to_string(device->active_evt));
        LOG_D("le link(%d) event queue:", device->id);
        app_ui_queue_foreach(&device->evt_que,app_ui_foreach_print_queue_event,NULL);
    }
#endif
}

void app_ui_monitor_dump(void)
{
    app_ui_mnt_dump();
}
