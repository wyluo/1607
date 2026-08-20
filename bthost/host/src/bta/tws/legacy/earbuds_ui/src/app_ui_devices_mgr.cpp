/***************************************************************************
 *
 * Copyright 2024-2034 BES.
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
#include "app_ui_devices_mgr.h"
#include "app_ui_monitor.h"
#include "bud_event_entry.h"
#include "app_ui_api.h"
#include "app_ui_evt_thread.h"
#include "app_ui_queues.h"
#include "app_ui_event_handler.h"
#include "app_audio_active_device_manager.h"
#include "bes_gap_api.h"
#include "bts_module_if.h"
#include "bts_ibrt_conn.h"
#include "bts_tws_channel.h"
#include "bluetooth_nv_mgr.h"
#if BLE_AUDIO_ENABLED
#include "nvrecord_ble.h"
#include "bt_svc_lea_gap.h"
#include "ble_audio_core_api.h"
#include "ble_audio_earphone_info.h"
#endif

#define  BLE_INVALID_CONIDX                 (0xff)
#define  DEVICE_SUPPORT                     (true)
#define  DEVICE_NONSUPPORT                  (false)
#define  DEVICE_SUPPORT_SRC_NUM             (4)

typedef struct
{
    bool                 used;
    uint8_t              src_lid;
    uint8_t              con_lid;
    uint8_t              bis_state;
} app_dev_bis_src_t;

typedef struct
{
    struct co_list_node     devices_list;
    bool                 initialized;
    bool                 trigger_reload_adv;
    bool                 enable_leaudio;
    bool                 leaudio_adv_paused;
    //The currently set connection mode
    multipoint_mode_t    multipoint_mode;
    //The current operational status of auracast
    uint8_t              current_bis_state;
    //The maximum allowable lea_device supported in auracast operating mode
    uint8_t              support_max_lea_devices_auracast;
    //The maximum supported BT LEA dual mode devices in Auracast operating mode
    uint8_t              support_dul_bt_lea_devices_auracast;
    //The maximum allowable lea_device supported in non auracast operating mode
    uint8_t              support_max_lea_devices_non_auracast;
    //The maximum supported BT LEA dual mode devices in non auracast operating mode
    uint8_t              support_dul_bt_lea_devices_non_auracast;
    app_dev_bis_src_t    bis_src_info[DEVICE_SUPPORT_SRC_NUM];
    uint8_t              limit_num;
    bt_bdaddr_t          limit_address[BT_DEVICE_NUM];
} app_dev_mgr_info_t;

typedef struct
{
    uint8_t                    cmd_type;
    uint8_t                    addr_count;
    ble_bdaddr_t               addr[BT_DEVICE_NUM + 1];
} app_dev_mgr_send_adv_list_t;

typedef struct
{
    uint8_t                    cmd_type;
    uint8_t                    addr_count;
    uint8_t                    trigger_evt;
} app_dev_mgr_sync_adv_trigger_t;

static app_dev_mgr_info_t g_app_dev_mgr_info = {0};

static bool app_dev_mgr_update_ibrt_state(uint8_t state, bt_bdaddr_t *addr, uint8_t device_id);
app_dev_mgr_dev_ctx_t *app_dev_mgr_update_le_state(uint8_t state, ble_bdaddr_t *ble_addr, uint8_t conidx);

#if BLE_AUDIO_ENABLED
static bool app_dev_mgr_bis_have_src_info(void);
#endif
static void app_dev_mgr_release_device(app_dev_mgr_dev_ctx_t *disconnect_device, uint8_t reason);
static bool app_dev_mgr_policy_evt_handle(app_dev_mgr_policy_type_t type, const bt_bdaddr_t *addr, bool param0 = false);
void app_dev_mgr_policy_handle_log(app_dev_mgr_policy_type_t type, const bt_bdaddr_t *addr, bool sync_info);
app_dev_mgr_dev_ctx_t *app_dev_mgr_get_disconnect_dev_by_nonsupport_state(uint8_t new_dev_type, const bt_bdaddr_t *addr, uint8_t trigger_evt);
static bt_bdaddr_t *(*g_devices_limite_cb)(bt_bdaddr_t *incomming_addr) = NULL;
static bt_bdaddr_t *app_dev_mgr_devices_limite_callback_handle(bt_bdaddr_t *incomming_addr);
static bool app_dev_mgr_free_device(const bt_bdaddr_t * addr);
static bool (*g_bt_conn_req_limite_adapter_cb)(const bt_bdaddr_t *addr, const uint8_t *cod, bt_bdaddr_t *preempt) = NULL;

static app_dev_mgr_info_t *app_dev_get_mgr_info(void)
{
    return &g_app_dev_mgr_info;
}

void app_dev_mgr_init(multipoint_mode_t multipoint_mode, bool enable_leaudio)
{
    app_dev_mgr_dev_ctx_t *p_devices_ctx = NULL;
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    if (devices_info->initialized == false)
    {
        devices_info->initialized = true;
        INIT_LIST_HEAD(&devices_info->devices_list);
    }
    devices_info->support_max_lea_devices_auracast = 2;
    devices_info->support_dul_bt_lea_devices_auracast = 2;
    devices_info->support_max_lea_devices_non_auracast = 2;
    devices_info->support_dul_bt_lea_devices_non_auracast = 2;
    devices_info->multipoint_mode = multipoint_mode;
    devices_info->enable_leaudio = enable_leaudio;
    devices_info->trigger_reload_adv = false;
    devices_info->leaudio_adv_paused = false;
    devices_info->limit_num = 0;
    for (uint8 i = 0; i < BT_DEVICE_NUM; i++)
    {
        memset(&devices_info->limit_address[i], 0, sizeof(bt_bdaddr_t));
    }
    LOG_I("%s:multipoint_mode=%d enable_leaudio=%d", __func__, multipoint_mode, enable_leaudio);
    for (uint8 index = 0; index < DEVICE_MGR_MAX_NUM; index++)
    {
        p_devices_ctx = (app_dev_mgr_dev_ctx_t *)app_ui_get_devices_ctx(index);
        memset(p_devices_ctx, 0, sizeof(app_dev_mgr_dev_ctx_t));
    }

    app_ui_set_notify_btmob_sm_destroyed((notify_btmob_sm_destroyed_t)app_dev_mgr_free_device);
}

bool app_dev_mgr_reconfig_lea_max_links(uint8_t lea_max_num, uint8_t dul_max_num)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    if (devices_info->initialized == false)
    {
        return false;
    }

    if (lea_max_num > BT_DEVICE_NUM)
    {
        lea_max_num = BT_DEVICE_NUM;
    }

    if (dul_max_num > BT_DEVICE_NUM)
    {
        dul_max_num = BT_DEVICE_NUM;
    }

    LOG_I("%s:lea_max_num=%d dul_max_num=%d", __func__, lea_max_num, dul_max_num);
    devices_info->support_max_lea_devices_auracast = lea_max_num;
    devices_info->support_dul_bt_lea_devices_auracast = dul_max_num;
    devices_info->support_max_lea_devices_non_auracast = lea_max_num;
    devices_info->support_dul_bt_lea_devices_non_auracast = dul_max_num;
#if BLE_AUDIO_ENABLED
    bool enable_leaudio = false;
    if (lea_max_num == 0 && dul_max_num == 0)
    {
        enable_leaudio = false;
    }
    if (devices_info->enable_leaudio != enable_leaudio)
    {
        devices_info->enable_leaudio = enable_leaudio;
        bt_svc_lea_gap_set_adv_enable_flag(enable_leaudio);
        if (enable_leaudio && app_ui_get_local_box_state() > IBRT_IN_BOX_CLOSED)
        {
            LOG_I("app_ui_dev:le enable,start reconnect le");
            bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_REQUEST_START, NULL, 0);
        }
        else
        {
            LOG_I("app_ui_dev:lea disable, stop adv");
            bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_CLOSE, NULL, 0);
        }
    }

    app_dev_mgr_dev_ctx_t *disconnect_dev = app_dev_mgr_get_disconnect_dev_by_nonsupport_state(APP_DEV_NONE, NULL, 0);
    if (disconnect_dev)
    {
        app_dev_mgr_release_device(disconnect_dev, APP_DEV_RELEASE_NOSUPPORT);
    }
#endif
    return true;
}

/***************************************************************
 *
 * if has lea nv record, open reconnect event send lea first
 *addr when tws connect fial or success
 *
 ***************************************************************/
void app_dev_mgr_add_limit_info(bt_bdaddr_t *bt_addr)
{
    bt_bdaddr_t zero_addr = {0};
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();

    for (uint8 index = 0; index < BT_DEVICE_NUM; index++)
    {
        if (memcmp((uint8_t *)&zero_addr, (uint8_t *)bt_addr, sizeof(bt_bdaddr_t)) == 0)
        {
            devices_info->limit_num++;
            memcpy(&devices_info->limit_address[index], bt_addr, sizeof(bt_bdaddr_t));
            return;
        }
    }
}

bool app_dev_mgr_check_is_limit_device(bt_bdaddr_t *bt_addr)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    if (devices_info->limit_num == 0)
        return false;

    for (uint8 index = 0; index < BT_DEVICE_NUM; index++)
    {
        if (memcmp((uint8_t *)&devices_info->limit_address[index], (uint8_t *)bt_addr, sizeof(bt_bdaddr_t)) == 0)
        {
            return true;
        }
    }
    return false;
}

void app_dev_mgr_clear_limit_info(void)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    devices_info->limit_num = 0;
    for (uint8 index = 0; index < BT_DEVICE_NUM; index++)
    {
        memset(&devices_info->limit_address[index], 0, sizeof(bt_bdaddr_t));
    }
}

void app_dev_mgr_ux_change_mode(multipoint_mode_t multipoint_mode)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    devices_info->multipoint_mode = multipoint_mode;
}

static app_dev_mgr_dev_ctx_t *app_dev_mgr_add_new_device(bt_bdaddr_t *bt_addr)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    app_dev_mgr_dev_ctx_t *device = NULL;
    app_dev_mgr_dev_ctx_t *p_devices_ctx = NULL;
    uint8 index = 0;
    if (!bt_addr)
    {
        return NULL;
    }
    for (index = 0; index < DEVICE_MGR_MAX_NUM; index++)
    {
        p_devices_ctx = (app_dev_mgr_dev_ctx_t *)app_ui_get_devices_ctx(index);
        if (p_devices_ctx->used == 0)
        {
            break;
        }
    }

    if (index == DEVICE_MGR_MAX_NUM)
    {
        p_devices_ctx = NULL;
        colist_iterate_safe(p, n, &dev_info->devices_list)
        {
            p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
            if (p_dev->mobile_state == APP_DEV_BT_DISCONNECTED && \
                p_dev->ibrt_state == APP_DEV_BT_DISCONNECTED && \
                p_dev->lea_state != APP_DEV_LEA_CONNECTED)
            {
                p_devices_ctx = p_dev;
            }
        }
        RUNTIME_ASSERT(p_devices_ctx, "app_ui_dev:add new device failed");
        app_dev_mgr_release_device(p_devices_ctx, APP_DEV_RELEASE_LIMIT);
    }

    LOG_I("app_ui_dev:add new device:%p index=%d addr=%02x:%02x:*:*:*:%02x node=%p",
                            device, index, bt_addr->address[0],
                            bt_addr->address[1], bt_addr->address[5], p_devices_ctx);
    device = p_devices_ctx;
    memset(device, 0, sizeof(app_dev_mgr_dev_ctx_t));
    device->used = 1;
    memcpy(&device->address, bt_addr, sizeof(bt_bdaddr_t));
    device->device_id = DEVICE_INVALID_ID;
    device->le_conidx = DEVICE_INVALID_ID;
    device->mobile_state = APP_DEV_BT_DISCONNECTED;
    device->ibrt_state = APP_DEV_BT_DISCONNECTED;
    device->lea_state = APP_DEV_LEA_DISCONNECTED;
    return device;
}

app_dev_mgr_dev_ctx_t *app_dev_mgr_find_device(const bt_bdaddr_t *addr)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_device = NULL;
    app_dev_mgr_dev_ctx_t *p_device_temp = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    if (!addr)
    {
        return NULL;
    }
    colist_iterate_safe(p, n, &devices_info->devices_list)
    {
        p_device_temp = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if (p_device_temp != NULL && (memcmp((uint8_t *)addr, (uint8_t *)&p_device_temp->address, sizeof(bt_bdaddr_t)) == 0))
        {
            p_device = p_device_temp;
            break;
        }
    }
    if (!p_device)
    {
        LOG_I("dev_mgr:cant find dev addr=%02x:%02x:*:*:*:%02x", addr->address[0], addr->address[1], addr->address[5]);
    }
    return p_device;
}

static app_dev_mgr_dev_ctx_t *app_dev_mgr_find_device_by_bt_id(uint8_t id)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_device = NULL;
    app_dev_mgr_dev_ctx_t *p_device_temp = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;

    colist_iterate_safe(p, n, &devices_info->devices_list)
    {
        p_device_temp = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if (p_device_temp != NULL && (p_device_temp->device_id == id))
        {
            p_device = p_device_temp;
            break;
        }
    }
    return p_device;
}

app_dev_mgr_dev_ctx_t *app_dev_mgr_find_device_by_le_id(uint8_t id)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_device = NULL;
    app_dev_mgr_dev_ctx_t *p_device_temp = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;

    colist_iterate_safe(p, n, &devices_info->devices_list)
    {
        p_device_temp = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if (p_device_temp != NULL && (p_device_temp->le_conidx == id))
        {
            p_device = p_device_temp;
            break;
        }
    }
    return p_device;
}


static bool app_dev_mgr_free_device(const bt_bdaddr_t * addr)
{
    bool ret = false;
    app_dev_mgr_dev_ctx_t *device = app_dev_mgr_find_device(addr);
    LOG_I("app_ui_dev:free device:%p addr=%02x:%02x:*:*:*:%02x",
                            device, addr->address[0],
                            addr->address[1], addr->address[5]);
    if (device)
    {
        colist_delete(&device->node);
        memset(device, 0, sizeof(app_dev_mgr_dev_ctx_t));
        device->used = 0;
        device->device_id = DEVICE_INVALID_ID;
        device->le_conidx = DEVICE_INVALID_ID;
        device->mobile_state = APP_DEV_BT_DISCONNECTED;
        device->ibrt_state = APP_DEV_BT_DISCONNECTED;
        device->lea_state = APP_DEV_LEA_DISCONNECTED;
        ret = true;
    }
    return ret;
}

#if BLE_AUDIO_ENABLED
static app_dev_bis_src_t *app_dev_mgr_bis_add_src_info(uint8_t src_lid, uint8_t con_lid)
{
    app_dev_mgr_info_t *p_mgr_info = app_dev_get_mgr_info();
    app_dev_bis_src_t *p_bis_src = NULL;
    for (uint32_t index = 0; index < DEVICE_SUPPORT_SRC_NUM; index++)
    {
        p_bis_src = &p_mgr_info->bis_src_info[index];
        if (p_bis_src->used == false)
        {
            p_bis_src->used = true;
            p_bis_src->src_lid = src_lid;
            p_bis_src->con_lid = con_lid;
            p_bis_src->bis_state = APP_DEV_BIS_ADD_SRC;
            break;
        }
    }
    return p_bis_src;
}

static app_dev_bis_src_t *app_dev_mgr_bis_rm_src_info(uint8_t src_lid, uint8_t con_lid)
{
    app_dev_mgr_info_t *p_mgr_info = app_dev_get_mgr_info();
    app_dev_bis_src_t *p_bis_src = NULL;
    for (uint32_t index = 0; index < DEVICE_SUPPORT_SRC_NUM; index++)
    {
        p_bis_src = &p_mgr_info->bis_src_info[index];
        if ((p_bis_src->src_lid == src_lid) && (p_bis_src->con_lid == con_lid))
        {
            p_bis_src->used = false;
            p_bis_src->src_lid = 0;
            p_bis_src->con_lid = 0;
            p_bis_src->bis_state = APP_DEV_BIS_IDLE;
            break;
        }
    }
    return p_bis_src;
}

static app_dev_bis_src_t *app_dev_mgr_bis_find_src_info(uint8_t src_lid, uint8_t con_lid)
{
    app_dev_mgr_info_t *p_mgr_info = app_dev_get_mgr_info();
    app_dev_bis_src_t *p_bis_src = NULL;
    for (uint32_t index = 0; index < DEVICE_SUPPORT_SRC_NUM; index++)
    {
        p_bis_src = &p_mgr_info->bis_src_info[index];
        if ((p_bis_src->src_lid == src_lid) && (p_bis_src->con_lid == con_lid))
        {
            break;
        }
    }
    return p_bis_src;
}

static bool app_dev_mgr_bis_have_src_info(void)
{
    bool ret = false;
    app_dev_mgr_info_t *p_mgr_info = app_dev_get_mgr_info();
    app_dev_bis_src_t *p_bis_src = NULL;
    for (uint32_t index = 0; index < DEVICE_SUPPORT_SRC_NUM; index++)
    {
        p_bis_src = &p_mgr_info->bis_src_info[index];
        if (p_bis_src->used)
        {
            ret = true;
            break;
        }
    }
    return ret;
}
#endif

/*******************************tws cmd exchange handle start****************************/

/**
 ****************************************************************************************
 * @brief               Sends the status of all local connected devices to the master
 *
 * @param[in] type              app_dev_mgr_policy_type_t
 * @param[in] addr              device addr pointer
 * @param[in] master_req        is master send
 *
 * @return ibrt_status_t
 ****************************************************************************************
 */

#if BLE_AUDIO_ENABLED
static void app_dev_mgr_trigger_peer_start_paring_adv(bt_svc_lea_gap_adv_ui_evt event, bool is_rsp)
{
    if (is_rsp)
    {
        return;
    }
    app_dev_mgr_sync_adv_trigger_t trigger_info = {0};
    trigger_info.cmd_type = APP_DEV_SYNC_TRIGGER_ADV_EVT;
    trigger_info.trigger_evt = event;
    app_ibrt_conn_send_dev_mgr((uint8_t *)&trigger_info, sizeof(app_dev_mgr_sync_adv_trigger_t));
}
#endif

bool app_dev_mgr_user_trigger_paring_adv(bool notify_peer)
{
    bool ret = true;

#if BLE_AUDIO_ENABLED
    bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_ENTER_PAIRING_MODE, NULL, 0);
    if (notify_peer)
    {
        app_dev_mgr_trigger_peer_start_paring_adv(BT_SVC_LEA_GAP_ADV_EVT_ENTER_PAIRING_MODE, false);
    }
#else
    ret = false;
#endif
    return ret;
}

ibrt_status_t app_dev_mgr_send_dev_mgr_info(uint8_t cmd_type, app_dev_mgr_policy_type_t type, const bt_bdaddr_t *addr, uint8_t reason)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_device = NULL;
    app_dev_mgr_send_dev_t *p_dev_conn = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    uint8_t index = 0;
    uint8_t state = 0;
    dev_send_mgr_t send_dev_info = {0};

    colist_iterate_safe(p, n, &devices_info->devices_list)
    {
        p_device = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if (!p_device)
        {
            break;
        }

        if ((p_device->mobile_state == APP_DEV_BT_PHONE_CONN_REQ) ||
                (p_device->mobile_state >= APP_DEV_BT_CONNECTED) ||
                (p_device->ibrt_state >= APP_DEV_BT_CONNECTED))
        {
            state |= APP_DEV_BT;
        }

        if (p_device->lea_state == APP_DEV_LEA_CONNECTED)
        {
            state  |= APP_DEV_LEA;
        }

        if (state)
        {
            p_dev_conn = &send_dev_info.device[index];
            p_dev_conn->connect_state = state;
            p_dev_conn->valid = true;
            memcpy((uint8_t *)&p_dev_conn->address, (uint8_t *)(&p_device->address), sizeof(bt_bdaddr_t));
            index++;
            state = 0;
        }
        if (index == (BT_DEVICE_NUM + 1)) //Maximum number of caches
        {
            break;
        }
    }
    send_dev_info.cmd_type = cmd_type;
    send_dev_info.device_num = index;
    send_dev_info.bis_mode = false;
#if BLE_AUDIO_ENABLED
    send_dev_info.bis_mode = app_dev_mgr_bis_have_src_info();
#endif
    send_dev_info.evt_type = type;
    send_dev_info.reason = reason;
    if (addr)
    {
        memcpy(&send_dev_info.address, addr, sizeof(bt_bdaddr_t));
    }
    return app_ibrt_conn_send_dev_mgr((uint8_t *)&send_dev_info, sizeof(dev_send_mgr_t));
}

static void app_dev_mgr_resort_nvrecord_after_device_disconnect(const bt_bdaddr_t *addr, bool local_disc, uint8_t err_code)
{
    bt_status_t nv_status = BT_STS_FAILED;
    btif_device_record_t record;
    LOG_I("app_ui_dev:%02x:%02x:...:%02x disc", addr->address[0], addr->address[1], addr->address[5]);

    nv_status = nv_record_ddbrec_find(addr, &record);
    if (nv_status == BT_STS_SUCCESS)
    {
        nv_record_add(section_usrdata_ddbrecord, &record);
    }

#if BLE_AUDIO_ENABLED
    BleDevicePairingInfo pair_info = {0};
    BLE_ADDR_INFO_T le_addr = {{0}, 0};
    memcpy(le_addr.addr, addr, sizeof(bt_bdaddr_t));
    le_addr.addr_type = BT_ADDR_TYPE_PUBLIC;
    if (local_disc)
    {
        if (err_code == IBRT_CONN_CONNECTION_TIMEOUT || err_code == IBRT_UI_EST_OR_SYNC_TIMEOUT \
            || err_code == IBRT_CONN_ERROR_LMP_RSP_TIMEOUT || err_code == IBRT_LMP_TX_BUFFER_OVERFLOW)
        {
            bt_svc_lea_gap_adv_add_new_addr_to_head((ble_bdaddr_t *)&le_addr, true);
        }
        else
        {
            bt_svc_lea_gap_adv_add_new_addr_to_head((ble_bdaddr_t *)&le_addr, false);
        }
    }
    if (nv_record_blerec_get_paired_dev_from_addr(&pair_info, &le_addr))
    {
        bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_REFRESH_INFO, &pair_info);
    }
#endif

    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;

    colist_iterate_safe(p, n, &devices_info->devices_list)
    {
        p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if (p_dev == NULL)
        {
            break;
        }

        if ((memcmp((uint8_t *)&p_dev->address, (uint8_t *)addr, sizeof(bt_bdaddr_t)) != 0) && \
            ((p_dev->mobile_state >= APP_DEV_BT_CONNECTED) || (p_dev->ibrt_state >= APP_DEV_BT_CONNECTED) || \
             (p_dev->lea_state == APP_DEV_LEA_CONNECTED) || (p_dev->peer_conn_state)))
        {
            nv_status = nv_record_ddbrec_find(&p_dev->address, &record);
            if (nv_status == BT_STS_SUCCESS)
            {
                nv_record_add(section_usrdata_ddbrecord, &record);
            }
#if BLE_AUDIO_ENABLED
            memcpy(le_addr.addr, &p_dev->address, sizeof(bt_bdaddr_t));
            if (local_disc)
            {
                if (err_code == IBRT_CONN_CONNECTION_TIMEOUT || err_code == IBRT_UI_EST_OR_SYNC_TIMEOUT \
                    || err_code == IBRT_CONN_ERROR_LMP_RSP_TIMEOUT || err_code == IBRT_LMP_TX_BUFFER_OVERFLOW)
                {
                    bt_svc_lea_gap_adv_add_new_addr_to_head((ble_bdaddr_t *)&le_addr, true);
                }
                else
                {
                    bt_svc_lea_gap_adv_add_new_addr_to_head((ble_bdaddr_t *)&le_addr, false);
                }
            }
            if (nv_record_blerec_get_paired_dev_from_addr(&pair_info, &le_addr))
            {
                bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_REFRESH_INFO, &pair_info);
            }
#endif
        }
    }
}

void app_dev_mgr_recv_req_dev_mgr_handle(dev_send_mgr_t *dev_mgr, uint16_t rsp_seq)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *trigger_dev = NULL;
    app_dev_mgr_dev_ctx_t *peer_dev = NULL;
    app_dev_mgr_dev_ctx_t *disconnect_dev = NULL;
    app_dev_mgr_send_adv_list_t *adv_list = NULL;
    bt_ui_role_t tws_role = bts_core_get_ui_role();
    LOG_I("app_ui_dev:dev mgr hand type %d num %d", dev_mgr->cmd_type, dev_mgr->device_num);
    if (dev_mgr->cmd_type == APP_DEV_SYNC_ADV_LIST)
    {
        adv_list = (app_dev_mgr_send_adv_list_t *)dev_mgr;
        if (adv_list->addr_count == 0)
        {
            return;
        }
#if BLE_AUDIO_ENABLED
        for (uint8_t index = 0; index < adv_list->addr_count; index++)
        {
            bt_svc_lea_gap_adv_add_new_addr(&adv_list->addr[index], false);
        }
#endif
        return;
    }
    else if (dev_mgr->cmd_type == APP_DEV_SYNC_TRIGGER_ADV_EVT)
    {
#if BLE_AUDIO_ENABLED
        bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_ENTER_PAIRING_MODE, NULL, 0);
        return;
#endif
    }

    trigger_dev = app_dev_mgr_find_device((const bt_bdaddr_t *)&dev_mgr->address);
    if (trigger_dev)
    {
        if (dev_mgr->evt_type == APP_DEV_POLICY_LEA_DISCONNECTED)
        {
            trigger_dev->peer_conn_state &= (~APP_DEV_LEA);
            app_dev_mgr_resort_nvrecord_after_device_disconnect((const bt_bdaddr_t *)&dev_mgr->address, false, 0);
        }
        else if (dev_mgr->evt_type == APP_DEV_POLICY_BT_DISCONNECTED)
        {
            trigger_dev->peer_conn_state &= (~APP_DEV_BT);
            if (tws_role == BT_IBRT_SLAVE)
            {
                app_dev_mgr_update_bt_state(APP_DEV_BT_DISCONNECTED, &dev_mgr->address, DEVICE_INVALID_ID);
            }
            app_dev_mgr_resort_nvrecord_after_device_disconnect((const bt_bdaddr_t *)&dev_mgr->address, false, 0);
        }
        else if (dev_mgr->evt_type == APP_DEV_POLICY_IBRT_DISCONNECTED)
        {
            if (trigger_dev->mobile_state != APP_DEV_BT_CONNECTED)
            trigger_dev->peer_conn_state &= (~APP_DEV_BT);
        }
    }

    for (uint8_t i = 0; i < dev_mgr->device_num; i++)
    {
        if (dev_mgr->device[i].valid)
        {
            peer_dev = app_dev_mgr_find_device((const bt_bdaddr_t *)&dev_mgr->device[i].address);
            if (!peer_dev && !app_dev_mgr_check_is_limit_device(&dev_mgr->device[i].address))
            {
                peer_dev = app_dev_mgr_add_new_device(&dev_mgr->device[i].address);
                if ((dev_mgr->device[i].connect_state) && peer_dev)
                {
                    peer_dev->peer_conn_state = dev_mgr->device[i].connect_state;
                    colist_addto_head(&peer_dev->node, &devices_info->devices_list);
                }
            }
            else
            {
                if (((dev_mgr->evt_type == APP_DEV_POLICY_LEA_CONNECTED) ||
                    (dev_mgr->evt_type == APP_DEV_POLICY_BT_CONNECTED)) &&
                    (peer_dev->mobile_state != APP_DEV_BT_CONNECTED) &&
                    (peer_dev->ibrt_state != APP_DEV_BT_CONNECTED) &&
                    (peer_dev->lea_state != APP_DEV_LEA_CONNECTED))
                {
                    colist_delete(&peer_dev->node);
                    colist_addto_head(&peer_dev->node, &devices_info->devices_list);
                }
                peer_dev->peer_conn_state = dev_mgr->device[i].connect_state;
            }
        }
    }

    if (dev_mgr->cmd_type == APP_DEV_SYNC_CONN_STATE)
    {
        if (tws_role == BT_IBRT_MASTER)
        {
            app_dev_mgr_policy_evt_handle(dev_mgr->evt_type, &dev_mgr->address, true);
        }
        else
        {
            app_dev_mgr_policy_handle_log(dev_mgr->evt_type, &dev_mgr->address, true);
        }
    }
    else if (dev_mgr->cmd_type == APP_DEV_SYNC_DISCONNECT)
    {
        disconnect_dev = app_dev_mgr_find_device(&dev_mgr->address);
        if (disconnect_dev)
        {
            app_dev_mgr_release_device(disconnect_dev, dev_mgr->reason);
        }
    }
}

void app_dev_mgr_recv_dev_mgr_rsp_handle(dev_send_mgr_t *dev_mgr)
{

}

void app_dev_mgr_recv_dev_mgr_rsp_timeout_handle(dev_send_mgr_t *dev_mgr)
{

}

/*********************************tws cmd exchange handle end****************************/

static void app_dev_mgr_release_device(app_dev_mgr_dev_ctx_t *disconnect_device, uint8_t reason)
{
    bt_ui_role_t tws_role;
    bool is_master = false;
    uint8_t null_addr[BTIF_BD_ADDR_SIZE] = {0};

    if (!disconnect_device)
    {
        return;
    }
    if (memcmp((uint8_t *)&disconnect_device->address, (uint8_t *)&null_addr[0], BTIF_BD_ADDR_SIZE) == 0)
    {
        return;
    }
    tws_role = bts_core_get_ui_role();
    if (tws_role == BT_IBRT_MASTER)
    {
        is_master = true;
        app_dev_mgr_send_dev_mgr_info(APP_DEV_SYNC_DISCONNECT, APP_DEV_POLICY_NONE, &disconnect_device->address, reason);
    }
    // Ask the master to make the decision
    LOG_I("app_ui_dev:select release addr=%02x:%02x:*:*:*:%02x", disconnect_device->address.address[0],
                                        disconnect_device->address.address[1],
                                        disconnect_device->address.address[5]);
    LOG_I("app_ui_dev:select release state=%d %d %d %d!", disconnect_device->mobile_state,
                                        disconnect_device->ibrt_state, disconnect_device->lea_state,
                                        disconnect_device->peer_conn_state);
    if (reason == APP_DEV_RELEASE_LIMIT)
    {
        app_dev_mgr_add_limit_info(&disconnect_device->address);
    }

    disconnect_device->peer_conn_state = APP_DEV_NONE;
    if ((disconnect_device->mobile_state == APP_DEV_BT_PHONE_CONN_REQ && bts_bt_if_is_dev_link_connected(&disconnect_device->address)) ||
        (disconnect_device->mobile_state == APP_DEV_BT_CONNECTED) ||
        (disconnect_device->ibrt_state == APP_DEV_BT_CONNECTED))
    {
        app_dev_mgr_update_bt_state(APP_DEV_BT_DISCONNECTING, &disconnect_device->address, DEVICE_INVALID_ID);
        if (disconnect_device->ibrt_state >= APP_DEV_BT_CONNECTED)
        {
            app_dev_mgr_update_ibrt_state(APP_DEV_BT_DISCONNECTING, &disconnect_device->address, DEVICE_INVALID_ID);
        }
        if (tws_role != BT_IBRT_SLAVE)
        {
            app_ui_destroy_device(&disconnect_device->address, false);
        }
    }
    else if (disconnect_device->mobile_state == APP_DEV_BT_CONNECTING)
    {
        //cancle connecting and destory
        if (is_master)
        {
            LOG_I("app_ui_dev:master release addr");
            app_ui_cancel_page(&disconnect_device->address);
            app_ui_destroy_device(&disconnect_device->address, false);
        }
        app_dev_mgr_free_device(&disconnect_device->address);
    }
    else if (disconnect_device->mobile_state == APP_DEV_BT_RELOAD_INSTANCE)
    {
        app_dev_mgr_update_bt_state(APP_DEV_BT_DISCONNECTED, &disconnect_device->address, DEVICE_INVALID_ID);
        if (tws_role != BT_IBRT_SLAVE)
        {
            app_ui_destroy_device(&disconnect_device->address, false);
        }
    }

#if BLE_AUDIO_ENABLED
    if (disconnect_device->lea_state == APP_DEV_LEA_RELOAD_INSTANCE)
    {
        app_dev_mgr_update_le_state(APP_DEV_LEA_DISCONNECTED, (ble_bdaddr_t *)&disconnect_device->address, DEVICE_INVALID_ID);
    }
    else if (disconnect_device->lea_state == APP_DEV_LEA_ADD_WHITE_LIST)
    {

    }
    else if (disconnect_device->lea_state == APP_DEV_LEA_CONNECTED)
    {
        bes_ble_gap_disconnect_by_addr((ble_bdaddr_t *)&disconnect_device->address);
        app_dev_mgr_free_device(&disconnect_device->address);
    }
#endif

    if ((disconnect_device->mobile_state == APP_DEV_BT_DISCONNECTED) &&
        (disconnect_device->ibrt_state == APP_DEV_BT_DISCONNECTED) &&
        (disconnect_device->lea_state == APP_DEV_LEA_DISCONNECTED))
    {
        app_dev_mgr_free_device(&disconnect_device->address);
    }
}

static void app_dev_mgr_sync_connected_state(app_dev_mgr_policy_type_t type, const bt_bdaddr_t *addr)
{
    app_dev_mgr_send_dev_mgr_info(APP_DEV_SYNC_CONN_STATE, type, addr, 0);
}

static app_dev_mgr_dev_ctx_t *app_dev_get_active_device(void)
{
    uint8_t active_bt_device = app_audio_adm_get_bt_active_device();
    uint8_t active_ble_device = DEVICE_INVALID_ID;
    app_dev_mgr_dev_ctx_t *active_device = NULL;
    if(active_bt_device != DEVICE_INVALID_ID)
    {
        active_device = app_dev_mgr_find_device_by_bt_id(active_bt_device);
    }
#if BLE_AUDIO_ENABLED
    active_ble_device = app_audio_adm_get_le_audio_active_device();
    if (!active_device && active_ble_device != DEVICE_INVALID_ID)
    {
        active_device = app_dev_mgr_find_device_by_le_id(active_ble_device);
    }
#endif
    LOG_I("app_dev_mgr:get active device bt=%x lea=%x active_device%p", active_bt_device, active_ble_device, active_device);
    return active_device;
}

uint8_t app_dev_mgr_get_device_count(void)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    uint8_t dev_count = 0;
    uint8_t state = 0;
    colist_iterate_safe(p, n, &dev_info->devices_list)
    {
        p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if (!p_dev)
        {
            LOG_I("Expt:dev_count:%d",dev_count);
            return dev_count;
        }
        if ((p_dev->mobile_state == APP_DEV_BT_PHONE_CONN_REQ) ||
                (p_dev->mobile_state >= APP_DEV_BT_CONNECTED) ||
                (p_dev->ibrt_state >= APP_DEV_BT_CONNECTED))
        {
            state |= APP_DEV_BT;
        }

        if (p_dev->lea_state == APP_DEV_LEA_CONNECTED)
        {
            state  |= APP_DEV_LEA;
        }

        state |= p_dev->peer_conn_state;
        if (state)
        {
            dev_count++;
            state = 0;
        }
    }
    return dev_count;
}

uint8_t app_dev_mgr_get_connected_state_by_index(uint8_t index)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    uint8_t count = 0;
    uint8_t state = 0;
    POSSIBLY_UNUSED uint8_t local_state = 0;
    colist_iterate_safe(p, n, &dev_info->devices_list)
    {
        if (!p)
        {
            break;
        }
        p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if ((p_dev->mobile_state == APP_DEV_BT_PHONE_CONN_REQ) ||
                (p_dev->mobile_state >= APP_DEV_BT_CONNECTED) ||
                (p_dev->ibrt_state >= APP_DEV_BT_CONNECTED))
        {
            state |= APP_DEV_BT;
            local_state = state;
        }

        if (p_dev->lea_state == APP_DEV_LEA_CONNECTED)
        {
            state  |= APP_DEV_LEA;
            local_state = state;
        }

        state |= p_dev->peer_conn_state;

        if (state)
        {
            if (count == index)
            {
                LOG_I("app_dev_mgr:index=%d state=%d local_state=%d addr=%02x:*:*:*:*:%02x", count, state,
                         local_state, p_dev->address.address[0], p_dev->address.address[5]);
                break;
            }
            count++;
            state = 0;
            local_state = 0;
        }
    }
    return state;
}

uint8_t app_dev_mgr_get_dev_num_by_state(uint8_t check_state)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    uint8_t state = 0;
    uint8_t dev_num = 0;
    colist_iterate_safe(p, n, &dev_info->devices_list)
    {
        if (!p)
        {
            break;
        }
        p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if ((p_dev->mobile_state == APP_DEV_BT_PHONE_CONN_REQ) ||
                (p_dev->mobile_state >= APP_DEV_BT_CONNECTED) ||
                (p_dev->ibrt_state >= APP_DEV_BT_CONNECTED))
        {
            state |= APP_DEV_BT;
        }

        if (p_dev->lea_state == APP_DEV_LEA_CONNECTED)
        {
            state  |= APP_DEV_LEA;
        }

        state |= p_dev->peer_conn_state;

        if ((state & check_state) == check_state)
        {
            dev_num++;
        }
        state = 0;
    }
    return dev_num;
}

app_dev_mgr_dev_ctx_t *app_dev_mgr_get_connected_ctx_by_index(uint8_t index)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    app_dev_mgr_dev_ctx_t *p_dev_temp = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    uint8_t count = 0;
    uint8_t state = 0;
    POSSIBLY_UNUSED uint8_t local_state = 0;
    colist_iterate_safe(p, n, &dev_info->devices_list)
    {
        if (!p)
        {
            break;
        }
        p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);

        if ((p_dev->mobile_state == APP_DEV_BT_PHONE_CONN_REQ && bts_bt_if_is_dev_link_connected(&p_dev->address)) ||
            (p_dev->mobile_state >= APP_DEV_BT_CONNECTED) ||
            (p_dev->ibrt_state >= APP_DEV_BT_CONNECTED))
        {
            state |= APP_DEV_BT;
        }

        if (p_dev->lea_state == APP_DEV_LEA_CONNECTED)
        {
            state  |= APP_DEV_LEA;
        }

        state |= p_dev->peer_conn_state;
        local_state = state;

        if (state)
        {
            if (count == index)
            {
                p_dev_temp = p_dev;
                LOG_I("app_dev_mgr:index=%d state=%d local_state=%d addr=%02x:*:*:*:*:%02x", count, state,
                         local_state, p_dev->address.address[0], p_dev->address.address[5]);
                break;
            }
            count++;
            state = 0;
        }
    }
    return p_dev_temp;
}

uint8_t app_dev_mgr_get_connected_state_by_addr(const bt_bdaddr_t *addr)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    uint8_t state = 0;
    if (!addr)
    {
        return 0;
    }
    colist_iterate_safe(p, n, &dev_info->devices_list)
    {
        if (!p)
        {
            break;
        }
        p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if ((p_dev->mobile_state == APP_DEV_BT_PHONE_CONN_REQ) ||
                (p_dev->mobile_state >= APP_DEV_BT_CONNECTED) ||
                (p_dev->ibrt_state >= APP_DEV_BT_CONNECTED))
        {
            state |= APP_DEV_BT;
        }

        if (p_dev->lea_state == APP_DEV_LEA_CONNECTED)
        {
            state  |= APP_DEV_LEA;
        }

        state |= p_dev->peer_conn_state;

        if (state && (memcmp((uint8_t *)&p_dev->address, (uint8_t *)addr, sizeof(bt_bdaddr_t)) == 0))
        {
            break;
        }
        state = 0;
    }
    return state;
}

bool app_dev_mgr_get_local_lea_connected_state_by_addr(const bt_bdaddr_t *addr)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_dev = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    if (!addr)
    {
        return 0;
    }
    colist_iterate_safe(p, n, &dev_info->devices_list)
    {
        if (!p)
        {
            break;
        }
        p_dev = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if ((memcmp((uint8_t *)&p_dev->address, (uint8_t *)addr, sizeof(bt_bdaddr_t)) == 0) && (p_dev->lea_state == APP_DEV_LEA_CONNECTED))
        {
            return true;
        }
    }
    return false;
}

uint8_t app_dev_mgr_check_lea_connected_by_addr(const bt_bdaddr_t *addr)
{
    uint8_t state = app_dev_mgr_get_connected_state_by_addr(addr);
    return (state & APP_DEV_LEA);
}

bool app_dev_mgr_is_support_curr_connected(void)
{
    bool ret = true;
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    uint8_t bis_state = false;
#if BLE_AUDIO_ENABLED
    bis_state = app_dev_mgr_bis_have_src_info();
#endif
    // uint8_t bt_dev_num = app_dev_mgr_get_dev_num_by_state(APP_DEV_BT);
    uint8_t lea_dev_num = app_dev_mgr_get_dev_num_by_state(APP_DEV_LEA);
    uint8_t dul_dev_num = app_dev_mgr_get_dev_num_by_state(APP_DEV_BT_AND_LEA);
    if (bis_state)
    {
        if (lea_dev_num > dev_info->support_max_lea_devices_auracast)
        {
            ret = false;
        }
        else if (dul_dev_num > dev_info->support_dul_bt_lea_devices_auracast)
        {
            ret = false;
        }
    }
    else
    {
        if (lea_dev_num > dev_info->support_max_lea_devices_non_auracast)
        {
            ret = false;
        }
        else if (dul_dev_num > dev_info->support_dul_bt_lea_devices_non_auracast)
        {
            ret = false;
        }
    }
    return ret;
}

bool app_dev_mgr_is_different_device(const bt_bdaddr_t *cmp_addr, app_dev_mgr_dev_ctx_t *devce)
{
    if (cmp_addr && devce)
    {
        if (memcmp(cmp_addr, &devce ->address, sizeof(bt_bdaddr_t)))
        {
            return true;
        }
    }
    return false;
}

app_dev_mgr_dev_ctx_t *app_dev_mgr_get_disconnect_dev_by_nonsupport_state(uint8_t new_dev_type, const bt_bdaddr_t *addr, uint8_t trigger_evt)
{
    int8_t j = 0;
    app_dev_mgr_dev_ctx_t *active_dev = app_dev_get_active_device();
    app_dev_mgr_dev_ctx_t *p_dev[BT_DEVICE_NUM] = {0};
    for (uint8_t i = 0; i < BT_DEVICE_NUM; i++)
    {
        p_dev[i] = app_dev_mgr_get_connected_ctx_by_index(i);
        LOG_D("find dev_index[%d]=%p", i, p_dev[i]);
    }

    if (!active_dev)
    {
        active_dev = p_dev[0];
    }

    if (!p_dev[0])
    {
        LOG_E("%s: active device and dev(0) is NULL! ", __func__);
        return NULL;
    }

    if ((trigger_evt == APP_DEV_NSP_BT_START) || (trigger_evt == APP_DEV_NSP_LEA_START))
    {
        for (j = (BT_DEVICE_NUM-1); j >= 0; j--)
        {
            if (p_dev[j] && app_dev_mgr_is_different_device(addr, p_dev[j]))
            {
                LOG_I("%s: select device=%d line=%d dev=%p", __func__, j, __LINE__, p_dev[j]);
                return p_dev[j];
            }
        }
    }

    if (new_dev_type)
    {
        for (j = (BT_DEVICE_NUM-1); j >= 0; j--)
        {
            if (p_dev[j] && app_dev_mgr_is_different_device(&active_dev->address, p_dev[j]) &&
                    app_dev_mgr_is_different_device(addr, p_dev[j]))
            {
                LOG_I("%s: select device=%d line=%d dev=%p", __func__, j, __LINE__, p_dev[j]);
                return p_dev[j];
            }
        }
    }
    else
    {
        for (j = (BT_DEVICE_NUM-1); j >= 0; j--)
        {
            if (p_dev[j] && app_dev_mgr_is_different_device(&active_dev->address, p_dev[j]))
            {
                LOG_I("%s: select device=%d line=%d dev=%p", __func__, j, __LINE__, p_dev[j]);
                return p_dev[j];
            }
        }
    }
    LOG_D("%s: no select device line=%d ", __func__, __LINE__);
    return NULL;
}

app_dev_mgr_dev_ctx_t *app_dev_mgr_get_disconnect_dev_by_limite_num(uint8_t dev_count,
                 uint8_t allow_count, uint8_t new_dev_type,
                 const bt_bdaddr_t *addr, app_dev_mgr_policy_type_t type)
{
    bt_bdaddr_t *custom_dev = NULL;
    app_dev_mgr_dev_ctx_t *custom_dev_ctx = NULL;
    app_dev_mgr_dev_ctx_t *active_dev = app_dev_get_active_device();
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_dev[BT_DEVICE_NUM + 1] = {0};
    int8_t j = 0;
#if BLE_AUDIO_ENABLED
    devices_info->leaudio_adv_paused = true;
    bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_PAUSED, NULL, 0);
#endif

    for (uint8_t i = 0; i < (BT_DEVICE_NUM + 1); i++)
    {
        p_dev[i] = app_dev_mgr_get_connected_ctx_by_index(i);
        LOG_D("find dev_index[%d]=%p", i, p_dev[i]);
    }

    // custom select disconnect device
    custom_dev = app_dev_mgr_devices_limite_callback_handle((bt_bdaddr_t *)addr);
    if (custom_dev)
    {
        custom_dev_ctx = app_dev_mgr_find_device(custom_dev);
    }
    if (custom_dev_ctx)
    {
        LOG_I("%s: line=%d ", __func__, __LINE__);
        return custom_dev_ctx;
    }
    // Not connected new device, local select disconnect device

    if (!active_dev)
    {
        active_dev = p_dev[0];
    }

    if (!p_dev[0])
    {
        LOG_E("%s: active device and dev(0) is NULL! ", __func__);
        return NULL;
    }

    if (devices_info->multipoint_mode == SINGLE_POINT_MODE)
    {
        for (j = BT_DEVICE_NUM; j >= 0; j--)
        {
            if (addr && p_dev[j] && app_dev_mgr_is_different_device(addr, p_dev[j]))
            {
                LOG_I("%s: select device=%d line=%d dev=%p", __func__, j, __LINE__, p_dev[j]);
                return p_dev[j];
            }
        }
    }

    if ((type == APP_DEV_POLICY_TWS_CONNECTED) || (type == APP_DEV_POLICY_BIS_SYNC_PA))
    {
        for (j = BT_DEVICE_NUM; j >= 0; j--)
        {
            if (p_dev[j] && app_dev_mgr_is_different_device(&active_dev->address, p_dev[j]))
            {
                LOG_I("%s: select device=%d line=%d dev=%p", __func__, j, __LINE__, p_dev[j]);
                return p_dev[j];
            }
        }
    }

    if (new_dev_type == APP_DEV_NONE && !addr)
    {
        LOG_I("%s: line=%d ", __func__, __LINE__);
        return NULL;
    }

    //current device is third device (A B C, C is curr_dev and active_dev, select A)
    for (j = BT_DEVICE_NUM; j >= 0; j--)
    {
        if (addr)
        {
            if (p_dev[j] && app_dev_mgr_is_different_device(&active_dev->address, p_dev[j]) &&
                app_dev_mgr_is_different_device(addr, p_dev[j]))
            {
                LOG_I("%s: select device=%d line=%d dev=%p", __func__, j, __LINE__, p_dev[j]);
                return p_dev[j];
            }
        }
        else
        {
            if (p_dev[j] && app_dev_mgr_is_different_device(&active_dev->address, p_dev[j]))
            {
                LOG_I("%s: select device=%d line=%d dev=%p", __func__, j, __LINE__, p_dev[j]);
                return p_dev[j];
            }
        }
    }
    return NULL;
}

void app_dev_mgr_lea_connected_policy_evt_handle(const bt_bdaddr_t *addr, bool sync_evt)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    uint8_t dev_count = app_dev_mgr_get_device_count();
    uint8_t allow_count = dev_info->multipoint_mode;
    app_dev_mgr_dev_ctx_t *disconnect_dev = NULL;
    bool support = app_dev_mgr_is_support_curr_connected();
    app_dev_mgr_link_type_t new_dev_type = APP_DEV_NONE;
    uint8_t dev_state = app_dev_mgr_get_connected_state_by_addr(addr);
    bta_tws_attributes_t* p_app_ui_config = app_ui_get_config();
    app_dev_mgr_dev_ctx_t *local_dev =app_dev_mgr_find_device(addr);
    uint8_t reason_code = APP_DEV_RELEASE_NONE;

    if (dev_state == APP_DEV_LEA) // connected new lea device
    {
        new_dev_type = APP_DEV_LEA;
    }

    if (dev_count > allow_count)
    {
        if ((local_dev->lea_state == APP_DEV_LEA_CONNECTED) && sync_evt)
        {
            //Not process
        }
        else
        {
            disconnect_dev = app_dev_mgr_get_disconnect_dev_by_limite_num(dev_count,
                        allow_count, new_dev_type, addr, APP_DEV_POLICY_LEA_CONNECTED);
        }
        reason_code = APP_DEV_RELEASE_LIMIT;
    }
    else if (!support && !p_app_ui_config->dev_idle_allow_nonsupport_stay_connected && !disconnect_dev)
    {
        disconnect_dev = app_dev_mgr_get_disconnect_dev_by_nonsupport_state(new_dev_type, addr, APP_DEV_NSP_LEA_CONN);
        reason_code = APP_DEV_RELEASE_NOSUPPORT;
    }

    if (disconnect_dev)
    {
        app_dev_mgr_release_device(disconnect_dev, reason_code);
    }
}

void app_dev_mgr_need_release_device_policy_evt_handle(const bt_bdaddr_t *addr, app_dev_mgr_policy_type_t type)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    uint8_t dev_count = app_dev_mgr_get_device_count();
    uint8_t allow_count = dev_info->multipoint_mode;
    app_dev_mgr_dev_ctx_t *p_device = app_dev_mgr_find_device(addr);
    POSSIBLY_UNUSED app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();

    if (!p_device)
    {
        return;
    }
    if (dev_count > allow_count)
    {
        if ((p_device->lea_state <= APP_DEV_LEA_RELOAD_INSTANCE) &&
            (p_device->ibrt_state <= APP_DEV_BT_RELOAD_INSTANCE) &&
            (p_device->mobile_state <= APP_DEV_BT_RELOAD_INSTANCE))
        {
            app_dev_mgr_free_device(addr);
        }
        app_dev_mgr_get_disconnect_dev_by_limite_num(dev_count, allow_count, APP_DEV_NONE, NULL, type);
    }
#if BLE_AUDIO_ENABLED
    else
    {
        if (devices_info->leaudio_adv_paused)
        {
            bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_RESUMED, NULL, 0);
        }
        devices_info->leaudio_adv_paused = false;
    }
#endif
}

bool app_dev_mgr_bt_conn_req_policy_evt_handle(const bt_bdaddr_t *addr, uint8_t *cod)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    uint8_t dev_count = app_dev_mgr_get_device_count();
    uint8_t allow_count = dev_info->multipoint_mode;
    bta_tws_attributes_t* p_app_ui_config = app_ui_get_config();
    app_dev_mgr_dev_ctx_t *disconnect_dev = NULL;
    app_dev_mgr_link_type_t new_dev_type = APP_DEV_NONE;
    uint8_t dev_state = app_dev_mgr_get_connected_state_by_addr(addr);

    if (dev_state == APP_DEV_BT) // connected new lea device
    {
        new_dev_type = APP_DEV_BT;
        if (dev_count > allow_count)
        {
            if (!p_app_ui_config->connected_max_device_num_allow_new_connect)
            {
                app_dev_mgr_free_device(addr);
                return false;
            }
            disconnect_dev = app_dev_mgr_get_disconnect_dev_by_limite_num(dev_count,
                     allow_count, new_dev_type, addr, APP_DEV_POLICY_BT_CONN_REQ);

            if (disconnect_dev)
            {
                if (g_bt_conn_req_limite_adapter_cb)
                {
                    bool reply = false;
                    bt_bdaddr_t notify_address = {0};
                    bt_bdaddr_t null_addr = {0};

                    memcpy(&notify_address, &disconnect_dev->address, sizeof(bt_bdaddr_t));
                    reply = g_bt_conn_req_limite_adapter_cb(addr, (const uint8_t *)cod, &notify_address);
                    if (reply == false)
                        return false;

                    int cmp_null = memcmp((uint8_t *)&notify_address, (uint8_t *)&null_addr, sizeof(bt_bdaddr_t));
                    int cmp_addr = memcmp((uint8_t *)&notify_address, &disconnect_dev->address, sizeof(bt_bdaddr_t));

                    if (cmp_null != 0 && cmp_addr != 0)
                    {
                        disconnect_dev = app_dev_mgr_find_device((const bt_bdaddr_t *)&notify_address);
                    }
                }

                app_dev_mgr_release_device(disconnect_dev, APP_DEV_RELEASE_LIMIT);
                return true;
            }
            else
            {
                return false;
            }
        }
        else
        {
            return true;
        }
    }
    else
    {
        return true;
    }
}

void app_dev_mgr_bt_connected_policy_evt_handle(const bt_bdaddr_t *addr, app_dev_mgr_policy_type_t type)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    uint8_t dev_count = app_dev_mgr_get_device_count();
    uint8_t destroying_count = app_ui_destroy_device_count();
    uint8_t allow_count = dev_info->multipoint_mode;
    app_dev_mgr_dev_ctx_t *disconnect_dev = NULL;
    bool support = app_dev_mgr_is_support_curr_connected();
    app_dev_mgr_link_type_t new_dev_type = APP_DEV_NONE;
    uint8_t dev_state = app_dev_mgr_get_connected_state_by_addr(addr);
    bta_tws_attributes_t* p_app_ui_config = app_ui_get_config();
    uint8_t reason_code = APP_DEV_RELEASE_NONE;

    if (dev_state == APP_DEV_BT) // connected new lea device
    {
        new_dev_type = APP_DEV_BT;
    }

    if ((dev_count-destroying_count) > allow_count)
    {
        disconnect_dev = app_dev_mgr_get_disconnect_dev_by_limite_num(dev_count,
                         allow_count, new_dev_type, addr, type);
        reason_code = APP_DEV_RELEASE_LIMIT;
    }
    else if (!support && !p_app_ui_config->dev_idle_allow_nonsupport_stay_connected && !disconnect_dev)
    {
        disconnect_dev = app_dev_mgr_get_disconnect_dev_by_nonsupport_state(new_dev_type, addr, APP_DEV_NSP_BT_CONN);
        reason_code = APP_DEV_RELEASE_NOSUPPORT;
    }

    if (disconnect_dev)
    {
        app_dev_mgr_release_device(disconnect_dev, reason_code);
    }
}

void app_dev_mgr_bis_sync_pa_policy_handle(void)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    uint8_t dev_count = app_dev_mgr_get_device_count();
    uint8_t allow_count = dev_info->multipoint_mode;
    app_dev_mgr_dev_ctx_t *disconnect_dev = NULL;
    bool support = app_dev_mgr_is_support_curr_connected();
    bta_tws_attributes_t* p_app_ui_config = app_ui_get_config();
    uint8_t reason_code = APP_DEV_RELEASE_NONE;

    if (dev_count > allow_count)
    {
        disconnect_dev = app_dev_mgr_get_disconnect_dev_by_limite_num(dev_count,
                         allow_count, APP_DEV_NONE, NULL, APP_DEV_POLICY_BIS_SYNC_PA);
        reason_code = APP_DEV_RELEASE_LIMIT;
    }
    else if (!support && !p_app_ui_config->dev_idle_allow_nonsupport_stay_connected && !disconnect_dev)
    {
        disconnect_dev = app_dev_mgr_get_disconnect_dev_by_nonsupport_state(APP_DEV_NONE, NULL, APP_DEV_NSP_BIS_SYNC);
        reason_code = APP_DEV_RELEASE_LIMIT;
    }

    if (disconnect_dev)
    {
        app_dev_mgr_release_device(disconnect_dev, reason_code);
    }
}

void app_dev_mgr_tws_connected_handle(void)
{
    uint8_t dev_count = app_dev_mgr_get_device_count();
    if (dev_count)
    {
        app_dev_mgr_sync_connected_state(APP_DEV_POLICY_TWS_CONNECTED, NULL);
    }
}

void app_dev_mgr_tws_connected_policy_handle(void)
{
    app_dev_mgr_info_t *dev_info = app_dev_get_mgr_info();
    uint8_t dev_count = app_dev_mgr_get_device_count();
    uint8_t allow_count = dev_info->multipoint_mode;
    app_dev_mgr_dev_ctx_t *disconnect_dev = NULL;
    bool support = app_dev_mgr_is_support_curr_connected();
    bta_tws_attributes_t* p_app_ui_config = app_ui_get_config();
    uint8_t reason_code = APP_DEV_RELEASE_NONE;

    if (dev_count > allow_count)
    {
        disconnect_dev = app_dev_mgr_get_disconnect_dev_by_limite_num(dev_count,
                         allow_count, APP_DEV_NONE, NULL, APP_DEV_POLICY_TWS_CONNECTED);
        reason_code = APP_DEV_RELEASE_LIMIT;
    }
    else if (!support && !p_app_ui_config->dev_idle_allow_nonsupport_stay_connected && !disconnect_dev)
    {
        disconnect_dev = app_dev_mgr_get_disconnect_dev_by_nonsupport_state(APP_DEV_NONE, NULL, APP_DEV_NSP_TWS_CONN);
        reason_code = APP_DEV_RELEASE_NOSUPPORT;
    }
    if (disconnect_dev)
    {
        app_dev_mgr_release_device(disconnect_dev, reason_code);
    }
}

const char* app_dev_mgr_policy_evt_to_string(app_dev_mgr_policy_type_t type)
{
    switch (type)
    {
        case APP_DEV_POLICY_LEA_RELOAD_INSTANCE:
            return "LEA_RELOAD_INSTANCE";
        case APP_DEV_POLICY_LEA_ADD_WHITE_LIST:
            return "LEA_ADD_ADDR_LIST";
        case APP_DEV_POLICY_LEA_CONNECTED:
            return "LEA_CONNECTED";
        case APP_DEV_POLICY_LEA_DISCONNECTED:
            return "LEA_DISCONNECTED";

        case APP_DEV_POLICY_BT_RELOAD_INSTANCE:
            return "BT_RELOAD_INSTANCE";
        case APP_DEV_POLICY_BT_CONN_REQ:
            return "BT_CONN_REQ";
        case APP_DEV_POLICY_BT_RECONNECTING:
            return "BT_RECONNECTING";
        case APP_DEV_POLICY_BT_CONNECTING_FAIL:
            return "BT_CONNECTING_FAIL";
        case APP_DEV_POLICY_BT_CONNECTED:
            return "BT_CONNECTED";
        case APP_DEV_POLICY_BT_DISCONNECTED:
            return "BT_DISCONNECTED";

        case APP_DEV_POLICY_IBRT_CONNECTED:
            return "IBRT_CONNECTED";
        case APP_DEV_POLICY_IBRT_ACL_CONNECTED:
            return "IBRT_ACL_CONNECTED";
        case APP_DEV_POLICY_IBRT_DISCONNECTED:
            return "IBRT_DISCONNECTED";

        case APP_DEV_POLICY_BIS_ADD_SRC:
            return "BIS_ADD_SRC";
        case APP_DEV_POLICY_BIS_SYNC_PA:
            return "BIS_SYNC_PA";
        case APP_DEV_POLICY_BIS_STREAM_CHANGE:
            return "BIS_STREAM_CHANGE";
        case APP_DEV_POLICY_BIS_RM_SRC:
            return "BIS_RM_SRC";

        case APP_DEV_POLICY_RELOAD_COMPLETE:
            return "RELOAD_COMPLETE";
        case APP_DEV_POLICY_TWS_CONNECTED:
            return "TWS_CONNECTED";
        default:
            return "UNKNOWN_STATE";
    }
}

void app_dev_mgr_policy_handle_log(app_dev_mgr_policy_type_t type, const bt_bdaddr_t *addr, bool sync_info)
{
    POSSIBLY_UNUSED uint8_t dev_count = app_dev_mgr_get_device_count();
    POSSIBLY_UNUSED uint8_t first_state = app_dev_mgr_get_connected_state_by_index(0);
    POSSIBLY_UNUSED uint8_t second_state= app_dev_mgr_get_connected_state_by_index(1);
    POSSIBLY_UNUSED uint8_t bis_state = false;
#if BLE_AUDIO_ENABLED
    bis_state = app_dev_mgr_bis_have_src_info();
#endif
    if (addr)
    {
        LOG_I("app_ui_dev_policy: addr=%02x:%02x:*:*:*:%02x", addr->address[0], addr->address[1], addr->address[5]);
    }
    LOG_I("app_ui_dev_policy: evt_type=%s, dev_count=%d d0=%d d1=%d bis=%d sync_info=%d", app_dev_mgr_policy_evt_to_string(type),
                                dev_count, first_state, second_state, bis_state, sync_info);
}

void app_dev_mgr_audio_start_handle_nonsupport_dev_release(const bt_bdaddr_t *addr, uint8_t trigger_evt)
{
    app_dev_mgr_dev_ctx_t *disconnect_dev = NULL;
    bool support = app_dev_mgr_is_support_curr_connected();
    bta_tws_attributes_t* p_app_ui_config = app_ui_get_config();

    if (!support && p_app_ui_config->dev_idle_allow_nonsupport_stay_connected)
    {
        disconnect_dev = app_dev_mgr_get_disconnect_dev_by_nonsupport_state(APP_DEV_NONE, addr, trigger_evt);
    }

    if (disconnect_dev)
    {
        app_dev_mgr_release_device(disconnect_dev, APP_DEV_RELEASE_NOSUPPORT);
    }
}

static void app_dev_mgr_trigger_reload_adv(app_dev_mgr_policy_type_t type)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    if (devices_info->trigger_reload_adv)
        return;

    if (type == APP_DEV_POLICY_RELOAD_COMPLETE)
    {
        if (bts_core_is_freeman_mode() || bts_tws_channel_is_connected())
        {
            devices_info->trigger_reload_adv = true;
#if BLE_AUDIO_ENABLED
            bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_RELOAD_COMPLETE, NULL, 0);
#endif
        }
        else
        {
            return;
        }
    }

    if (type == APP_DEV_POLICY_TWS_CONNECTED || type == APP_DEV_POLICY_TWS_DISCONNECTED)
    {
        devices_info->trigger_reload_adv = true;
#if BLE_AUDIO_ENABLED
        bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_RELOAD_COMPLETE, NULL, 0);
#endif
    }
}

/**
 ****************************************************************************************
 * @brief               Sends the status of all local connected devices to the master
 *
 * @param[in] type              app_dev_mgr_policy_type_t
 * @param[in] addr              device addr pointer
 * @param[in] param0            reserved
 * @param[in] peer_evt          true: recieved peer evt
 *                              false: recieved local evt
 *
 * @return bool
 ****************************************************************************************
 */

static bool app_dev_mgr_policy_evt_handle(app_dev_mgr_policy_type_t type,
                    const bt_bdaddr_t *addr, bool param0)
{
    bool ret = false;
    app_dev_mgr_policy_handle_log(type, addr, param0);
    switch (type)
    {
        case APP_DEV_POLICY_NONE:
            break;
        case APP_DEV_POLICY_LEA_ADD_WHITE_LIST:
            break;
        case APP_DEV_POLICY_RELOAD_COMPLETE:
#if BLE_AUDIO_ENABLED
            app_dev_mgr_trigger_reload_adv(APP_DEV_POLICY_RELOAD_COMPLETE);
#endif
            break;
        case APP_DEV_POLICY_LEA_CONNECTED:
            app_dev_mgr_lea_connected_policy_evt_handle(addr, param0);
            break;
        case APP_DEV_POLICY_LEA_DISCONNECTED:
        case APP_DEV_POLICY_LEA_RELOAD_INSTANCE:
            app_dev_mgr_need_release_device_policy_evt_handle(addr, type);
            break;
        case APP_DEV_POLICY_BT_CONN_REQ:
            break;
        case APP_DEV_POLICY_BT_CONNECTED:
        case APP_DEV_POLICY_IBRT_ACL_CONNECTED:
        case APP_DEV_POLICY_IBRT_CONNECTED:
            app_dev_mgr_bt_connected_policy_evt_handle(addr, type);
            break;
        case APP_DEV_POLICY_BT_RECONNECTING:
            break;
        case APP_DEV_POLICY_BT_RELOAD_INSTANCE:
        case APP_DEV_POLICY_BT_CONNECTING_FAIL:
        case APP_DEV_POLICY_BT_DISCONNECTED:
        case APP_DEV_POLICY_IBRT_DISCONNECTED:
            app_dev_mgr_need_release_device_policy_evt_handle(addr, type);
            break;
        case APP_DEV_POLICY_TWS_CONNECTED:
            app_dev_mgr_tws_connected_policy_handle();
            break;
        case APP_DEV_POLICY_BIS_ADD_SRC:
            break;
        case APP_DEV_POLICY_BIS_RM_SRC:
            break;
        case APP_DEV_POLICY_BIS_SYNC_PA:
            app_dev_mgr_bis_sync_pa_policy_handle();
            break;
        case APP_DEV_POLICY_BIS_STREAM_CHANGE:
            break;

        default:
            break;
    }
    return ret;
}

/***************************************************************
 *
 * Reconnect reload devices addr instance by nvrecord
 *
 ***************************************************************/

#if BLE_AUDIO_ENABLED
static void app_dev_mgr_get_ble_addr_from_nv_record(bt_bdaddr_t *bt_addr, uint8_t num)
{
    bool isGetInfoDone = false;
    bool isLeaDevice = false;
    bool initiate = false;
    uint8_t pairedDevListNum = nv_record_get_paired_ble_dev_info_list_num();
    app_dev_mgr_info_t * device_mgr_info = app_dev_get_mgr_info();
    uint8_t need_reload_ble_num = device_mgr_info->support_dul_bt_lea_devices_non_auracast;
    app_dev_mgr_send_adv_list_t adv_list = {0};
    device_mgr_info->trigger_reload_adv = false;

    BleDevicePairingInfo nvBleInfo;
    memset(&nvBleInfo, 0, sizeof(BleDevicePairingInfo));
    BLE_ADDR_INFO_T ble_connect_addr = {0};
    //Reload ble addresses corresponding to BT addresses and device num
    for (uint32_t index = 0; index < num; index++)
    {
        ble_connect_addr.addr_type = BES_ADDR_PUBLIC;
        memcpy(ble_connect_addr.addr, (uint8_t *)(bt_addr + index), BD_ADDR_LEN);
        isGetInfoDone = nv_record_blerec_get_paired_dev_from_addr(&nvBleInfo, &ble_connect_addr);
        // LEA device (the device that has connected LEA before)
        isLeaDevice = isGetInfoDone ? nvBleInfo.peer_lea_supp : false;

        if (isGetInfoDone && isLeaDevice)
        {
            app_dev_mgr_update_le_state(APP_DEV_LEA_RELOAD_INSTANCE, (ble_bdaddr_t *)&nvBleInfo.peer_addr, DEVICE_INVALID_ID);
            app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_LEA_RELOAD_INSTANCE, (bt_bdaddr_t *)&nvBleInfo.peer_addr);
            bt_svc_lea_gap_adv_add_new_addr((ble_bdaddr_t *)&nvBleInfo.peer_addr, !app_dev_mgr_check_lea_connected_by_addr((bt_bdaddr_t *)&nvBleInfo.peer_addr));
        }

        if (need_reload_ble_num)
        {
            need_reload_ble_num--;
        }
        else
        {
            break;
        }
    }

    //ble nv record order is different from bt and needs to be aligned
    for (uint32_t index = 0; index < pairedDevListNum; index++)
    {
        isGetInfoDone = nv_record_get_ble_pairing_info_through_list_index(index, &nvBleInfo);
        // LEA with secure connections and no demo app record
        isLeaDevice = isGetInfoDone ? ((nvBleInfo.bond_info_bf & CO_BIT_MASK(BONDED_WITH_DEMO_APP_ADV)) == 0 &&
                                            (nvBleInfo.bond_info_bf & CO_BIT_MASK(BONDED_SECURE_CONNECTION)) != 0) : false;
        if (isGetInfoDone && isLeaDevice)
        {
            initiate = false;
            if (need_reload_ble_num)
            {
                initiate = true;
                app_dev_mgr_update_le_state(APP_DEV_LEA_RELOAD_INSTANCE, (ble_bdaddr_t *)&nvBleInfo.peer_addr, DEVICE_INVALID_ID);
                app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_LEA_RELOAD_INSTANCE, (bt_bdaddr_t *)&nvBleInfo.peer_addr);
                need_reload_ble_num--;
            }
            if (initiate)
            {
                bt_svc_lea_gap_adv_add_new_addr((ble_bdaddr_t *)&nvBleInfo.peer_addr, !app_dev_mgr_check_lea_connected_by_addr((bt_bdaddr_t *)&nvBleInfo.peer_addr));
            }
            else
            {
                bt_svc_lea_gap_adv_add_new_addr((ble_bdaddr_t *)&nvBleInfo.peer_addr, initiate);
            }
            memcpy((uint8_t *)(&adv_list.addr[adv_list.addr_count]), (uint8_t *)&nvBleInfo.peer_addr, sizeof(ble_bdaddr_t));
            adv_list.addr_count++;
        }
    }
    app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_RELOAD_COMPLETE, (bt_bdaddr_t *)&ble_connect_addr);
    if (adv_list.addr_count)
    {
        adv_list.cmd_type = APP_DEV_SYNC_ADV_LIST;
        app_ibrt_conn_send_dev_mgr((uint8_t *)&adv_list, sizeof(app_dev_mgr_send_adv_list_t));
    }
}
#endif

/***************************************************************
 *
 * void app_ui_load_mobile_link_from_nv_ext(void)
 * record reload bt addr not handle
 * already handle open reload bt addr
 *
 ***************************************************************/

void app_dev_mgr_ux_reload_mobile_instance(bt_bdaddr_t *bt_addr, uint8_t num)
{
    uint8_t null_addr[BTIF_BD_ADDR_SIZE] = {0};
    if (num == 0)
    {
#if BLE_AUDIO_ENABLED
        app_dev_mgr_get_ble_addr_from_nv_record(bt_addr, num);
        return;
#endif
    }

    for (uint32_t index = 0; index < num; index++)
    {
        if (memcmp((uint8_t *)&bt_addr[index].address[0], (uint8_t *)&null_addr[0], BTIF_BD_ADDR_SIZE))
        {
            app_dev_mgr_update_bt_state(APP_DEV_BT_RELOAD_INSTANCE, (bt_addr + index), DEVICE_INVALID_ID);
            app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BT_RELOAD_INSTANCE, (bt_addr + index));
        }
    }

#if BLE_AUDIO_ENABLED
    app_dev_mgr_get_ble_addr_from_nv_record(bt_addr, num);
#endif
}

app_dev_mgr_dev_ctx_t *app_dev_mgr_update_le_state(uint8_t state, ble_bdaddr_t *ble_addr, uint8_t conidx)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_device = NULL;

    p_device = app_dev_mgr_find_device((bt_bdaddr_t *)ble_addr);

    if (!p_device && (state == APP_DEV_LEA_DISCONNECTED))
    {
        return NULL;
    }

    if (!p_device)
    {
        p_device = app_dev_mgr_add_new_device((bt_bdaddr_t *)ble_addr);
        if (!p_device)
        {
            LOG_D("warning device info malloc fail!");
            return NULL;
        }
        colist_addto_tail(&p_device->node, &devices_info->devices_list);
    }
    if (p_device->lea_state == state)
    {
        return p_device;
    }
    if ((state == APP_DEV_LEA_RELOAD_INSTANCE) && (p_device->lea_state > APP_DEV_LEA_RELOAD_INSTANCE))
    {
        return p_device;
    }
    if ((state == APP_DEV_LEA_CONNECTED) &&
            (p_device->mobile_state < APP_DEV_BT_CONNECTED) &&
            (p_device->ibrt_state < APP_DEV_BT_CONNECTED) &&
            (p_device->peer_conn_state == 0))
    {
        colist_delete(&p_device->node);
        colist_addto_head(&p_device->node, &devices_info->devices_list);
    }
    p_device->le_conidx = conidx;
    p_device->lea_state = state;
    p_device->addr_type = ble_addr->addr_type;
    LOG_I("app_dev_mgr:updata device lea state node=%p conidx=%d", p_device, conidx);
    return p_device;
}

bool app_dev_mgr_update_bt_state(uint8_t state, bt_bdaddr_t *addr, uint8_t device_id)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_device = NULL;
    bool ret = false;

    p_device = app_dev_mgr_find_device(addr);

    if (!p_device && ((state == APP_DEV_BT_DISCONNECTED) || (state == APP_DEV_BT_DISCONNECTING)))
    {
        return false;
    }

    if (!p_device)
    {
        p_device = app_dev_mgr_add_new_device(addr);
        if (!p_device)
        {
            LOG_D("warning device info malloc fail!");
            return false;
        }
        colist_addto_tail(&p_device->node, &devices_info->devices_list);
        app_dev_mgr_clear_limit_info();
    }
    if (p_device->mobile_state == state)
    {
        return p_device;
    }
    if ((state == APP_DEV_BT_RELOAD_INSTANCE) && (p_device->mobile_state > APP_DEV_BT_RELOAD_INSTANCE))
    {
        return false;
    }
    if ((state == APP_DEV_BT_CONNECTED) &&
            (p_device->lea_state < APP_DEV_LEA_CONNECTED) &&
            (p_device->peer_conn_state == 0))
    {
        colist_delete(&p_device->node);
        colist_addto_head(&p_device->node, &devices_info->devices_list);
    }
    p_device->device_id = device_id;
    p_device->mobile_state = state;
    ret = true;
    if (state == APP_DEV_BT_DISCONNECTED)
    {
        p_device->peer_conn_state &= (~APP_DEV_BT);
    }
    return ret;
}

static void app_dev_mgr_update_peer_state(uint8_t state, bt_bdaddr_t *addr)
{
    app_dev_mgr_dev_ctx_t *p_device = app_dev_mgr_find_device(addr);
    if (!p_device)
    {
        return;
    }
    switch (state)
    {
        case APP_DEV_SET_PEER_BT_STATE:
            p_device->peer_conn_state |= APP_DEV_BT;
            break;
        case APP_DEV_CLEAR_PEER_BT_STATE:
            p_device->peer_conn_state &= (~APP_DEV_BT);
            break;
        case APP_DEV_SET_PEER_BLE_STATE:
            p_device->peer_conn_state |= APP_DEV_LEA;
            break;

        case APP_DEV_CLEAR_PEER_BLE_STATE:
            p_device->peer_conn_state &= (~APP_DEV_BT);
            break;
        default:
            break;
    }
}

static bool app_dev_mgr_update_ibrt_state(uint8_t state, bt_bdaddr_t *addr, uint8_t device_id)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *p_device = NULL;
    bool ret = false;

    p_device = app_dev_mgr_find_device(addr);

    if (!p_device && ((state == APP_DEV_BT_DISCONNECTED) || (state == APP_DEV_BT_DISCONNECTING)))
    {
        return false;
    }

    if (!p_device)
    {
        p_device = app_dev_mgr_add_new_device(addr);
        if (!p_device)
        {
            LOG_D("warning device info malloc fail!");
            return false;
        }
        colist_addto_tail(&p_device->node, &devices_info->devices_list);
        app_dev_mgr_clear_limit_info();
    }
    if (p_device->ibrt_state == state)
    {
        return p_device;
    }
    if ((state == APP_DEV_BT_RELOAD_INSTANCE) && (p_device->ibrt_state > APP_DEV_BT_RELOAD_INSTANCE))
    {
        return false;
    }
    if ((state == APP_DEV_BT_CONNECTED) &&
            (p_device->mobile_state < APP_DEV_BT_CONNECTED) &&
            (p_device->lea_state < APP_DEV_LEA_CONNECTED) &&
            (p_device->peer_conn_state == 0))
    {
        colist_delete(&p_device->node);
        colist_addto_head(&p_device->node, &devices_info->devices_list);
    }
    p_device->device_id = device_id;
    p_device->ibrt_state = state;
    if ((p_device->ibrt_state == APP_DEV_BT_ACL_CONNECTED) && (p_device->mobile_state != APP_DEV_BT_CONNECTED))
    {
        p_device->mobile_state = APP_DEV_BT_DISCONNECTED;
    }
    ret = true;
    return ret;
}

/***************************************************************
 *
 * ui mgr to device mgr bt device conn request handle
 *
 *
 ***************************************************************/

bool app_dev_mgr_bt_conn_request_handle(bt_bdaddr_t *addr, uint8_t *cod)
{
    //handle current device conn req policy
    bool ret = false;
    app_dev_mgr_update_bt_state(APP_DEV_BT_PHONE_CONN_REQ, addr, DEVICE_INVALID_ID);
    app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BT_CONN_REQ, addr);
    ret = app_dev_mgr_bt_conn_req_policy_evt_handle(addr, cod);
    LOG_I("app_ui_dev: %02x:%02x:*:*:*:%02x is_accepte=%d", addr->address[0], addr->address[1], addr->address[5], ret);
    return ret;
}

void app_dev_mgr_update_last_user_event(app_ui_evt_t evt)
{
#if BLE_AUDIO_ENABLED
    if (evt == APP_UI_EV_CASE_CLOSE)
    {
        app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
        devices_info->trigger_reload_adv = false;
        bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_CLOSE, NULL, 0);
    }
    else if (evt == APP_UI_EV_CASE_OPEN)
    {
        bt_svc_lea_gap_set_adv_enable_flag(true);
        bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_REQUEST_START, NULL, 0);
    }
#endif
}

//prio only exist in ui_master side
app_dev_mgr_link_state_t app_dev_mgr_get_dev_link_state(const bt_bdaddr_t  *addr)
{
    app_dev_mgr_dev_ctx_t *p_dev = app_dev_mgr_find_device(addr);
    if (p_dev == NULL)
    {
        LOG_E("app_dev_mgr: invalid device context");
        return APP_DEV_INVAILD;
    }

    if (p_dev->mobile_state >= APP_DEV_BT_CONNECTED
        || p_dev->lea_state == APP_DEV_LEA_CONNECTED)
    {
        return APP_DEV_CONNECTED;
    }
    else if (p_dev->mobile_state == APP_DEV_BT_CONNECTING
            || p_dev->mobile_state == APP_DEV_BT_PHONE_CONN_REQ
            || p_dev->lea_state == APP_DEV_LEA_ADD_WHITE_LIST)
    {
        //earbus_le_not_existing_connecting state
        return APP_DEV_CONNECTING;
    }
    else if (p_dev->mobile_state == APP_DEV_BT_DISCONNECTING
            || p_dev->lea_state == APP_DEV_LEA_DISCONNECTING)
    {
        //earbus_le_not_existing_disonncting state
        return APP_DEV_DISCONNECTING;
    }
    else if (p_dev->mobile_state == APP_DEV_BT_DISCONNECTED
            || p_dev->mobile_state == APP_DEV_BT_RELOAD_INSTANCE
            || p_dev->lea_state == APP_DEV_LEA_RELOAD_INSTANCE
            || p_dev->lea_state == APP_DEV_LEA_DISCONNECTED)
    {
        return APP_DEV_DISCONNECTED;
    }

    return APP_DEV_INVAILD;
}

static app_dev_mgr_link_type_t app_dev_mgr_get_device_type(app_dev_mgr_dev_ctx_t *p_dev)
{
    uint8_t  dev_type = 0;

    if (p_dev == NULL)
    {
        return APP_DEV_NONE;
    }

    if ((p_dev->mobile_state == APP_DEV_BT_PHONE_CONN_REQ) ||
            (p_dev->mobile_state >= APP_DEV_BT_CONNECTED) ||
            (p_dev->ibrt_state >= APP_DEV_BT_CONNECTED))
    {
        dev_type |= APP_DEV_BT;
    }

    if (p_dev->lea_state == APP_DEV_LEA_CONNECTED)
    {
        dev_type |= APP_DEV_LEA;
    }

    return (app_dev_mgr_link_type_t)dev_type;
}


bt_bdaddr_t *app_dev_mgr_find_low_bt_prio_dev(const bt_bdaddr_t  *reserved_device)
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();

    if (devices_info == NULL)
    {
        LOG_E("devices_info is NULL");
        return NULL;
    }

    app_dev_mgr_dev_ctx_t *active_dev = app_dev_get_active_device();
    const uint8_t dev_multipoint_mode = devices_info->multipoint_mode;
    app_dev_mgr_dev_ctx_t *p_device = NULL;
    struct co_list_node *p = NULL;
    uint8_t connected_links     = 0;

    colist_iterate_prev(p, &devices_info->devices_list)
    {
        p_device = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if (p_device == NULL) continue;

        app_dev_mgr_link_type_t device_type = app_dev_mgr_get_device_type(p_device);

        if (device_type== APP_DEV_LEA)
        {
            continue;
        }

        if (device_type == APP_DEV_NONE && !app_ui_curr_addr_is_exist_in_sms((const bt_bdaddr_t*)&p_device->address))
        {
            continue;
        }

        app_dev_mgr_link_state_t dev_state = app_dev_mgr_get_dev_link_state((const bt_bdaddr_t*)&p_device->address);

        switch (dev_state)
        {
            case APP_DEV_CONNECTED:     connected_links++;     break;
            default: break;
        }
    }

    LOG_I("links_status: multipoint_mode:%d, connected:%d",dev_multipoint_mode, connected_links);

    colist_iterate_prev(p, &devices_info->devices_list)
    {
        p_device = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        app_dev_mgr_link_type_t dev_type = app_dev_mgr_get_device_type(p_device);
        if (p_device == NULL || reserved_device == NULL ||
            memcmp(reserved_device, &p_device->address, sizeof(bt_bdaddr_t)) == 0)
        {
            continue;
        }

        if (dev_type== APP_DEV_LEA)
        {
            continue;
        }

        if (dev_type == APP_DEV_NONE && !app_ui_curr_addr_is_exist_in_sms((const bt_bdaddr_t*)&p_device->address))
        {
            continue;
        }

        LOG_I("MOBILE:%d,ibrt:%d,LE:%d,peer_conn:%d",p_device->mobile_state,p_device->ibrt_state,p_device->lea_state,p_device->peer_conn_state);
        app_dev_mgr_link_state_t dev_state = app_dev_mgr_get_dev_link_state((const bt_bdaddr_t*)&p_device->address);

        if (connected_links == dev_multipoint_mode)
        {
            if (dev_multipoint_mode == SINGLE_POINT_MODE)
            {
                return &p_device->address;
            }
            else
            {
                if (active_dev != NULL)
                {
                    if (memcmp(&active_dev->address, &p_device->address, sizeof(bt_bdaddr_t)) != 0)
                    {
                        return &p_device->address;
                    }
                }
                else
                {
                    return &p_device->address;
                }
            }
        }
        else if (connected_links < dev_multipoint_mode)
        {
            if (dev_state != APP_DEV_CONNECTED && dev_state != APP_DEV_INVAILD)
            {
                return &p_device->address;
            }
            else
            {
                LOG_I("continue connected and invaild node");
                continue;
            }
        }
        else
        {
            ASSERT(0,"The number of devices has overflowed. Please check!!!!");
        }
    }
    return NULL;
}

app_dev_sorted_result_t app_ui_dev_mgr_sort_device_by_priority(bool need_sort_bt, bool need_sort_lea)
{
    app_dev_sorted_result_t result = {0};
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    app_dev_mgr_dev_ctx_t *active_dev = app_dev_get_active_device();
    app_dev_mgr_dev_ctx_t *p_device = NULL;
    struct co_list_node *p = NULL;

    app_dev_mgr_dev_ctx_t *connected_array[BT_DEVICE_NUM] = {NULL};
    app_dev_mgr_dev_ctx_t *connecting_array[BT_DEVICE_NUM] = {NULL};
    app_dev_mgr_dev_ctx_t *disconnecting_array[BT_DEVICE_NUM] = {NULL};
    app_dev_mgr_dev_ctx_t *disconnected_array[BT_DEVICE_NUM] = {NULL};

    uint8_t connected_cnt = 0;
    uint8_t connecting_cnt = 0;
    uint8_t disconnecting_cnt = 0;
    uint8_t disconnected_cnt = 0;

    colist_iterate_prev(p, &devices_info->devices_list)
    {
        p_device = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
        if (p_device == NULL) continue;

        app_dev_mgr_link_state_t dev_state = app_dev_mgr_get_dev_link_state((const bt_bdaddr_t*)&p_device->address);
        app_dev_mgr_link_type_t device_type = app_dev_mgr_get_device_type(p_device);

        if (need_sort_bt == false && (device_type== APP_DEV_BT || device_type == APP_DEV_BT_AND_LEA))
        {
            continue;
        }

        if (need_sort_lea == false && (device_type== APP_DEV_LEA))
        {
            continue;
        }

        switch (dev_state)
        {
            case APP_DEV_CONNECTED:
                if (connected_cnt < BT_DEVICE_NUM)
                    connected_array[connected_cnt++] = p_device;
                break;
            case APP_DEV_CONNECTING:
                if (connecting_cnt < BT_DEVICE_NUM)
                    connecting_array[connecting_cnt++] = p_device;
                break;
            case APP_DEV_DISCONNECTING:
                if (disconnecting_cnt < BT_DEVICE_NUM)
                    disconnecting_array[disconnecting_cnt++] = p_device;
                break;
            case APP_DEV_DISCONNECTED:
                if (disconnected_cnt < BT_DEVICE_NUM)
                    disconnected_array[disconnected_cnt++] = p_device;
                break;
            default:
                break;
        }
    }

    if (active_dev != NULL && connected_cnt > 0)
    {
        uint8_t active_idx = BT_DEVICE_NUM;

        for (uint8_t i = 0; i < connected_cnt; i++)
        {
            if (connected_array[i] == active_dev)
            {
                active_idx = i;
                break;
            }
        }

        if (active_idx != BT_DEVICE_NUM && active_idx > 0)
        {
            app_dev_mgr_dev_ctx_t *temp = connected_array[active_idx];
            for (uint8_t i = active_idx; i > 0; i--)
                connected_array[i] = connected_array[i - 1];
            connected_array[0] = temp;
        }
    }

    uint8_t sorted_idx = 0;

    for (uint8_t i = 0; i < connected_cnt && sorted_idx < BT_DEVICE_NUM; i++)
        if (connected_array[i] != NULL)
            result.devices[sorted_idx++] = connected_array[i];

    for (uint8_t i = 0; i < connecting_cnt && sorted_idx < BT_DEVICE_NUM; i++)
        if (connecting_array[i] != NULL)
            result.devices[sorted_idx++] = connecting_array[i];

    for (uint8_t i = 0; i < disconnecting_cnt && sorted_idx < BT_DEVICE_NUM; i++)
        if (disconnecting_array[i] != NULL)
            result.devices[sorted_idx++] = disconnecting_array[i];

    for (uint8_t i = 0; i < disconnected_cnt && sorted_idx < BT_DEVICE_NUM; i++)
        if (disconnected_array[i] != NULL)
            result.devices[sorted_idx++] = disconnected_array[i];

    result.count = sorted_idx;

    return result;
}

void app_dev_mgr_pairing_disconnect_device()
{
    app_dev_mgr_info_t *devices_info = app_dev_get_mgr_info();
    uint8_t dev_count = app_dev_mgr_get_device_count();
    uint8_t pairing_disc_dev_num = app_ui_get_config()->paring_with_disc_mob_num;
    app_dev_mgr_dev_ctx_t *active_dev = app_dev_get_active_device();
    uint8_t dev_multipoint_mode = devices_info->multipoint_mode;

    app_dev_mgr_dev_ctx_t *p_device = NULL;
    struct co_list_node *p = NULL;

    LOG_I("config:%d,multi_point_mode:%d",pairing_disc_dev_num,dev_multipoint_mode);

    if (pairing_disc_dev_num == BTA_TWS_PAIRING_DISC_ONE_MOB && (dev_count == dev_multipoint_mode))
    {
        colist_iterate_prev(p, &devices_info->devices_list)
        {
            p_device = colist_structure(p, app_dev_mgr_dev_ctx_t, node);

            if (p_device != NULL)
            {
                if (active_dev != NULL)
                {
                    if (memcmp((uint8_t *)&active_dev->address, (uint8_t *)&p_device->address, sizeof(bt_bdaddr_t)) != 0)
                    {
                        app_dev_mgr_user_disconnect_dev(&p_device->address);
                        break;
                    }
                }
                else
                {
                    app_dev_mgr_user_disconnect_dev(&p_device->address);
                    break;
                }
            }
        }
    }
    else if (pairing_disc_dev_num == BTA_TWS_PAIRING_DISC_ALL_MOB)
    {
        colist_iterate_prev(p, &devices_info->devices_list)
        {
            p_device = colist_structure(p, app_dev_mgr_dev_ctx_t, node);
            if (p_device != NULL)
            {
                app_dev_mgr_user_disconnect_dev(&p_device->address);
            }
        }
    }
    else
    {
        LOG_I("pairing_not_disconnect_device");
    }
}

void app_dev_mgr_event_entry(app_ui_evt_t evt)
{
#if BLE_AUDIO_ENABLED
    if (ble_audio_is_ux_mobile()) {
        LOG_W("Mobile should not call UI");
        return;
    }
#endif
    LOG_I("app_ui_dev:input event = %s", app_ui_event_to_string(evt));

    if (in_isr()) {
        LOG_W("Warning, not irq safe, please move to a thread");
        return;
    }

    app_ui_mnt_record(IO_EVENT, evt);
    if ((evt & IBRT_MGR_BOX_EVT_MASK) == IBRT_MGR_BOX_EVT_MASK) {
        bud_box_event_entry(evt);
    } else {
        /* only freeman and pairing mode now,these events are trigger by user,so it is
         * also need to push it into queue in customer thread.
         */
        app_ui_evt_queue_t *p_box_evt = (app_ui_evt_queue_t *)app_ui_get_box_evt_que();
        app_ui_ibrt_pkt ibrt_evt_pkt;
        app_ui_event_t usr_action_evt = {APP_UI_EV_NONE,};
        usr_action_evt.event = evt;
        app_ui_event_t latest_evt = {APP_UI_EV_NONE,};
        app_ui_queue_back(p_box_evt, &latest_evt);

        if (latest_evt.event == evt) {
            LOG_I("app_ui_dev:dumplicate evt and igore");
            return;
        }

        if (evt == APP_UI_EV_TWS_PAIRING)
        {
            bud_box_state box_state = app_ui_get_local_box_state();
            if (app_ui_in_pairing_mode())
            {
                LOG_I("app_ui_dev:false trigger tws pairing");
                return;
            }
            if (box_state == IBRT_BOX_UNKNOWN || box_state == IBRT_IN_BOX_CLOSED)
            {
                LOG_I("app_ui_dev:false trigger due to box state unknown or closed");
                return;
            }
            app_ui_set_enter_pairing_flag();
        }

        app_ui_push_box_evt_into_queue((const app_ui_event_t*)&usr_action_evt); // customer thread push the event queue

        ibrt_evt_pkt.header.type = APP_UI_EVENT_OPERATION_STATE;
        ibrt_evt_pkt.ibrt_evt = evt;
        // ble ibrt handle input event
        // yao chu li
        // app_ui_notify_le_core_event((app_ui_evt_pkt *)&ibrt_evt_pkt);
        // bt ibrt handle input event
        app_ui_notify_ui_event((app_ui_evt_pkt *)&ibrt_evt_pkt);
    }
}

void app_dev_mgr_send_box_msg(app_ui_evt_t box_evt)
{
    app_ui_event_t usr_box_evt = {APP_UI_EV_NONE,};
    bud_box_state new_box_state;

    new_box_state = bud_get_box_state_by_box_evt(box_evt);
    app_ui_set_local_box_state(new_box_state);
    app_ui_sync_box_state(new_box_state);

    POSSIBLY_UNUSED bud_box_state peer_box_state = app_ui_get_peer_box_state();
    POSSIBLY_UNUSED bud_box_state local_box_state =  app_ui_get_local_box_state();
    LOG_I("[box_state]:local=%s, peer=%s, send msg %s to update",
          app_ui_box_state_to_string(local_box_state),
          app_ui_box_state_to_string(peer_box_state),
          app_ui_event_to_string(box_evt));

    usr_box_evt.event = box_evt;
    app_ui_push_box_evt_into_queue((const app_ui_event_t*)&usr_box_evt);
    app_dev_mgr_update_last_user_event(box_evt);

    app_ui_box_state_pkt evt;
    evt.header.type = APP_UI_EVENT_BOX_STATE;
    evt.box_evt = box_evt;
    // notify ble ui sm
    // yao chu li
    // app_ui_notify_le_core_event((app_ui_evt_pkt *)&ibrt_evt_pkt);
    // notify bt ui sm
    app_ui_notify_ui_event((app_ui_evt_pkt *)&evt);

    if (bts_core_get_ui_role() == BT_IBRT_MASTER)
    {
        app_ui_trigger_role_switch_by_box_state();
    }
}

static void app_dev_mgr_tws_connection_evt(ibrt_conn_event_packet *evt_pkt, app_ui_evt_t event)
{
    switch (event)
    {
        case APP_UI_EV_TW_CONNECTED:
            app_dev_mgr_trigger_reload_adv(APP_DEV_POLICY_TWS_CONNECTED);
            break;
        case APP_UI_EV_BESAUD_CONNECTED:
            app_dev_mgr_tws_connected_handle();
            break;
        case APP_UI_EV_TW_DISCONNECTED:
            break;
        case APP_UI_EV_TW_CONNECTING_FAILURE:
            app_dev_mgr_trigger_reload_adv(APP_DEV_POLICY_TWS_DISCONNECTED);
            break;
        default:
            break;
    }
}

static void app_dev_mgr_mobile_connection_evt(ibrt_conn_event_packet *evt_pkt, app_ui_evt_t event)
{
    ibrt_mobile_conn_state_event *mobile_acl_state = &evt_pkt->mobile_conn_state;
    uint8_t reason_code = mobile_acl_state->state.bluetooth_reason_code;
    // auto cfg = app_ui_get_config();

    switch (event) {
        case APP_UI_EV_MOBILE_CONNECTING://APP_DEV__BT_OUTGONG_
            if (reason_code == BTIF_BEC_NO_ERROR)
            {
                app_dev_mgr_update_bt_state(APP_DEV_BT_CONNECTING, &mobile_acl_state->addr, mobile_acl_state->device_id);
                app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BT_RECONNECTING, (const bt_bdaddr_t *)&mobile_acl_state->addr);
            }
            break;
        case APP_UI_EV_MOBILE_CONNECTED:
            if (reason_code == BTIF_BEC_NO_ERROR)
            {
                app_dev_mgr_update_bt_state(APP_DEV_BT_CONNECTED, &mobile_acl_state->addr, mobile_acl_state->device_id);
                app_dev_mgr_sync_connected_state(APP_DEV_POLICY_BT_CONNECTED, (const bt_bdaddr_t *)&mobile_acl_state->addr);
                if (bts_bt_if_is_dev_link_connected(&mobile_acl_state->addr))
                {
                    app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BT_CONNECTED, (const bt_bdaddr_t *)&mobile_acl_state->addr);
                }
            }
            break;
        case APP_UI_EV_MOBILE_DISCONNECTED:
        {
            app_dev_mgr_update_bt_state(APP_DEV_BT_DISCONNECTED, &mobile_acl_state->addr, mobile_acl_state->device_id);
            app_dev_mgr_update_ibrt_state(APP_DEV_BT_DISCONNECTED, &mobile_acl_state->addr, mobile_acl_state->device_id);
            app_dev_mgr_update_peer_state(APP_DEV_CLEAR_PEER_BT_STATE, &mobile_acl_state->addr);
            if (bts_bt_if_is_dev_link_connected(&mobile_acl_state->addr))
            {
                app_dev_mgr_sync_connected_state(APP_DEV_POLICY_BT_DISCONNECTED, (const bt_bdaddr_t *)&mobile_acl_state->addr);
                app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BT_DISCONNECTED, (const bt_bdaddr_t *)&mobile_acl_state->addr);
            }
            app_dev_mgr_resort_nvrecord_after_device_disconnect((const bt_bdaddr_t *)&mobile_acl_state->addr, true, reason_code);
        }
            break;
        case APP_UI_EV_MOBILE_CONNECTING_FAILURE:
            app_dev_mgr_update_bt_state(APP_DEV_BT_DISCONNECTED, &mobile_acl_state->addr, mobile_acl_state->device_id);
            app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BT_CONNECTING_FAIL, (const bt_bdaddr_t *)&mobile_acl_state->addr);
            break;

        case APP_UI_EV_MOBILE_AUTH_COMPLETE:
            break;
        case APP_UI_EV_MOBILE_SIMPLE_PIARING_COMPLETE:
            break;
        default:
            break;
    }
}

static void app_dev_mgr_ibrt_connection_evt(ibrt_conn_event_packet *evt_pkt, app_ui_evt_t event)
{
    ibrt_connection_state_event *ibrt_state = &evt_pkt->ibrt_conn_state;
    uint8_t state = APP_DEV_BT_MAX_STATE;
    app_dev_mgr_policy_type_t policy_evt = APP_DEV_POLICY_NONE;
    // uint8_t reason_code = ibrt_state->state.ibrt_reason_code;
    switch (event)
    {
        case APP_UI_EV_IBRT_ACL_CONNECTED:
            state = APP_DEV_BT_ACL_CONNECTED;
            policy_evt = APP_DEV_POLICY_IBRT_ACL_CONNECTED;
            break;

        case APP_UI_EV_IBRT_CONNECTED:
            state = APP_DEV_BT_CONNECTED;
            policy_evt = APP_DEV_POLICY_IBRT_CONNECTED;
            break;

        case APP_UI_EV_IBRT_DISCONNECTED:
            state = APP_DEV_BT_DISCONNECTED;
            policy_evt = APP_DEV_POLICY_IBRT_DISCONNECTED;
            break;

        case APP_UI_EV_IBRT_CONNECTING_FAILURE:
            state = APP_DEV_BT_DISCONNECTED;
            policy_evt = APP_DEV_POLICY_IBRT_DISCONNECTED;
            break;
        default:
            break;
    }
    if ((state != APP_DEV_BT_MAX_STATE) && (policy_evt != APP_DEV_POLICY_NONE))
    {
        app_dev_mgr_update_ibrt_state(state, &ibrt_state->addr, ibrt_state->device_id);
        app_dev_mgr_policy_evt_handle(policy_evt, (const bt_bdaddr_t *)&ibrt_state->addr);
    }
}

static void app_dev_mgr_a2dp_state_changed_evt(ibrt_conn_event_packet *pkt, app_ui_evt_t event)
{
    app_dev_mgr_dev_ctx_t *device = NULL;
    bt_bdaddr_t *remote_addr = NULL;
    ibrt_conn_a2dp_state_change *a2dp_state_cb = &pkt->a2dp_state;
    if (a2dp_state_cb->a2dp_state == IBRT_CONN_A2DP_STREAMING)
    {
        device = app_dev_mgr_find_device_by_bt_id(a2dp_state_cb->device_id);
        if (device)
        {
            remote_addr = &device->address;
        }
        app_dev_mgr_audio_start_handle_nonsupport_dev_release(remote_addr, APP_DEV_NSP_BT_START);
    }
}

static void app_dev_mgr_hfp_state_changed_evt(ibrt_conn_event_packet *pkt, app_ui_evt_t event)
{
    app_dev_mgr_dev_ctx_t *device = NULL;
    bt_bdaddr_t *remote_addr = NULL;
    ibrt_conn_hfp_state_change *hfp_state_cb = &pkt->hfp_state;
    if (hfp_state_cb->hfp_state == IBRT_CONN_HFP_SCO_OPEN)
    {
        device = app_dev_mgr_find_device_by_bt_id(hfp_state_cb->device_id);
        if (device)
        {
            remote_addr = &device->address;
        }
        app_dev_mgr_audio_start_handle_nonsupport_dev_release(remote_addr, APP_DEV_NSP_BT_START);
    }
}

#if BLE_AUDIO_ENABLED
static void app_dev_mgr_le_mobile_link_event(app_ui_evt_t evt, void* evt_pkt)
{
    AOB_EVENT_MOB_STATE_T *pkt = (AOB_EVENT_MOB_STATE_T *)evt_pkt;

    LOG_I("app_ui_dev:handle_le_mobile evt:%s", app_ui_event_to_string(evt));
    if (evt == APP_UI_EV_LE_MOB_CONNECTED)
    {
        LOG_I("app_ui_dev:handle_le_mobile connected conid=%x", pkt->conidx);
        DUMP8("%02x ", &pkt->peer_bdaddr, 6);

        if (app_dev_mgr_check_is_limit_device((bt_bdaddr_t *)&pkt->peer_bdaddr))
        {
            bes_ble_gap_disconnect_by_addr((ble_bdaddr_t *)&pkt->peer_bdaddr);
        }
        else
        {
            app_dev_mgr_clear_limit_info();
        }

        app_dev_mgr_update_le_state(APP_DEV_LEA_CONNECTED, &pkt->peer_bdaddr, pkt->conidx);
        //Determine the device connection scheme
        app_dev_mgr_sync_connected_state(APP_DEV_POLICY_LEA_CONNECTED, (const bt_bdaddr_t *)&pkt->peer_bdaddr);
        if (bts_core_get_ui_role() != BT_IBRT_SLAVE)
        {
            app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_LEA_CONNECTED, (const bt_bdaddr_t *)&pkt->peer_bdaddr);
        }
        if (app_dev_mgr_get_local_lea_connected_state_by_addr((const bt_bdaddr_t *)&pkt->peer_bdaddr))
        {
            bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_MOBILE_CONNECTED, &pkt->peer_bdaddr, (uint32_t)pkt->state.err_code);
        }
    }
    else if (evt == APP_UI_EV_LE_MOB_DISCONNECTED)
    {
        // bta_tws_attributes_t* p_app_ui_config = app_ui_get_config();
        // if(p_app_ui_config->enter_pairing_on_mobile_disconnect)
        // {
        //     if ((app_ui_all_mobile_link_is_disconnected()) && (app_ui_any_ble_audio_links() == false))
        //     {
        //         LOG_I("app_ui:enter pairing on all mobile disconnected");
        //         app_ui_enter_pairing_mode_ext();
        //     }
        // }
        // Because the nv recrd index of bt changes only according to the connection situation
        // of bt, and does not take into account the connection situation of LEA, it leads to
        // an error in open box event reconnect select device

        app_dev_mgr_update_le_state(APP_DEV_LEA_DISCONNECTED, &pkt->peer_bdaddr, DEVICE_INVALID_ID);
        app_dev_mgr_sync_connected_state(APP_DEV_POLICY_LEA_DISCONNECTED, (const bt_bdaddr_t *)&pkt->peer_bdaddr);
        app_dev_mgr_update_peer_state(APP_DEV_CLEAR_PEER_BLE_STATE, (bt_bdaddr_t *)&pkt->peer_bdaddr);
        if (bts_core_get_ui_role() != BT_IBRT_SLAVE)
        {
            app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_LEA_DISCONNECTED, (const bt_bdaddr_t *)&pkt->peer_bdaddr);
        }
        if (!app_dev_mgr_get_local_lea_connected_state_by_addr((const bt_bdaddr_t *)&pkt->peer_bdaddr))
        {
            bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_MOBILE_DISCONNECTED, &pkt->peer_bdaddr, (uint32_t)pkt->state.err_code);
            app_dev_mgr_resort_nvrecord_after_device_disconnect((bt_bdaddr_t *)pkt->peer_bdaddr.addr, true, pkt->state.err_code);
        }
    }
}

static void app_dev_mgr_le_stream_status_changed_event(app_ui_evt_t evt, void* evt_pkt)
{
    app_dev_mgr_dev_ctx_t *device = NULL;
    bt_bdaddr_t *remote_addr = NULL;
    AOB_EVENT_STREAM_STATUS_CHANGED_T *pkt = (AOB_EVENT_STREAM_STATUS_CHANGED_T *)evt_pkt;
    if (pkt->curr_state == AOB_MGR_STREAM_STATE_STREAMING)
    {
        device = app_dev_mgr_find_device_by_le_id(pkt->con_lid);
        if (device)
        {
            remote_addr = &device->address;
        }
        app_dev_mgr_audio_start_handle_nonsupport_dev_release(remote_addr, APP_DEV_NSP_LEA_START);
    }
}

static void app_dev_mgr_bis_add_src_evt(void* evt_pkt)
{
    bt_bdaddr_t bt_addr = {0,};
    AOB_EVENT_BIS_DELEG_SOURCE_ADD_T *pkt = (AOB_EVENT_BIS_DELEG_SOURCE_ADD_T *)evt_pkt;
    // evt.pa_syn_req = pa_sync_req;
    app_dev_bis_src_t *p_bis_src = app_dev_mgr_bis_add_src_info(pkt->src_lid, pkt->con_lid);
    if (pkt->pa_syn_req == 0)
    {
        p_bis_src->bis_state = APP_DEV_W4_BIS_SYNC;
        app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BIS_ADD_SRC, &bt_addr);
    }
    else
    {
        p_bis_src->bis_state = APP_DEV_BIS_SYNCING;
        app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BIS_SYNC_PA, &bt_addr);
    }
}

static void app_dev_mgr_bis_remove_src_evt(void* evt_pkt)
{
    bt_bdaddr_t bt_addr = {0,};
    AOB_EVENT_BIS_DELEG_SOURCE_RM_T *pkt = (AOB_EVENT_BIS_DELEG_SOURCE_RM_T *)evt_pkt;
    app_dev_mgr_bis_rm_src_info(pkt->src_lid, pkt->con_lid);
    app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BIS_RM_SRC, &bt_addr);
}

static void app_dev_mgr_bis_stream_change_evt(void* evt_pkt, bool is_start)
{
    bt_bdaddr_t bt_addr = {0,};
    AOB_EVENT_BIS_DELEG_SOURCE_RM_T *pkt = (AOB_EVENT_BIS_DELEG_SOURCE_RM_T *)evt_pkt;
    app_dev_bis_src_t *p_bis_src = app_dev_mgr_bis_find_src_info(pkt->src_lid, pkt->con_lid);
    if (is_start)
    {
        p_bis_src->bis_state = APP_DEV_BIS_STREAM_START;
    }
    else
    {
        p_bis_src->bis_state = APP_DEV_BIS_STREAM_STOP;
    }
    app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BIS_STREAM_CHANGE, &bt_addr);
}

static void app_dev_mgr_bis_updata_src_evt(void* evt_pkt)
{
    bt_bdaddr_t bt_addr = {0,};
    AOB_EVENT_BIS_DELEG_SOURCE_ADD_T *pkt = (AOB_EVENT_BIS_DELEG_SOURCE_ADD_T *)evt_pkt;
    app_dev_bis_src_t *p_bis_src = app_dev_mgr_bis_find_src_info(pkt->src_lid, pkt->con_lid);
    if (!p_bis_src || (p_bis_src->bis_state != APP_DEV_W4_BIS_SYNC))
    {
        LOG_I("app_ui_dev: error updata source info!");
        return;
    }
    if (pkt->pa_syn_req)
    {
        p_bis_src->bis_state = APP_DEV_BIS_SYNCING;
        app_dev_mgr_policy_evt_handle(APP_DEV_POLICY_BIS_SYNC_PA, &bt_addr);
    }
}
#endif

void app_dev_mgr_bt_event_handler(ibrt_conn_evt_header *pkt, int pkt_len)
{
    //bt ui sm notify
    // bt and ble dul mode,tws connect event needs to be processed
    ibrt_conn_event_type evt_type = pkt->type;
    app_ui_event_type ui_evt_type = (app_ui_event_type) evt_type;
    app_ui_evt_t ibrt_ui_evt = app_ui_map_event(pkt);
    if ((evt_type & IBRT_CONN_EVENT_FIRST) == IBRT_CONN_EVENT_FIRST)
    {
        switch(evt_type)
        {
            case IBRT_CONN_EVENT_TW_PAIRING_STATE:
                break;
            case IBRT_CONN_EVENT_TW_CONNECTION_STATE:
            {
                app_dev_mgr_tws_connection_evt((ibrt_conn_event_packet *)pkt, ibrt_ui_evt);
            }
                break;
            case IBRT_CONN_EVENT_MOBILE_CONNECTION_STATE:
            {
                app_dev_mgr_mobile_connection_evt((ibrt_conn_event_packet *)pkt, ibrt_ui_evt);
            }
                break;
            case IBRT_CONN_EVENT_IBRT_CONNECTION_STATE:
            {
                if (ibrt_ui_evt == APP_UI_EV_IBRT_CONNECTING_FAILURE ||
                    ibrt_ui_evt == APP_UI_EV_IBRT_CONNECTED)
                {
                    app_ui_start_ibrt_complete_continue_reconnect();
                }
                app_dev_mgr_ibrt_connection_evt((ibrt_conn_event_packet *)pkt, ibrt_ui_evt);
            }
                break;
            case IBRT_CONN_EVENT_TW_ROLE_CHANGE_STATE:
            {
                ibrt_conn_tw_role_change_state_event *tw_role_change_pkt = (ibrt_conn_tw_role_change_state_event *)pkt;

                if (tw_role_change_pkt->role_state == IBRT_CONN_ROLE_SWAP_COMPLETE
                    && tw_role_change_pkt->role_change_status == IBRT_CONN_STATUS_SUCCESS)
                {
                    app_dev_mgr_dev_ctx_t *p_device = app_dev_mgr_find_device(&tw_role_change_pkt->addr);
                    LOG_I("dev_state:peer:%d bt:%d le:%d role:%d", p_device->peer_conn_state,p_device->mobile_state,p_device->lea_state,tw_role_change_pkt->role);
                    /**
                     * Note: Both 'mobile_state' and 'ibrt_state' have the possible values:
                     *       disconnected, disconnecting, connected, connecting.
                     *
                     *       However, there is a difference:
                     *       - 'ibrt_state' is symmetric for the left and right earbuds (i.e., both ears are synchronized),
                     *       - 'mobile_state' only reflects the connection status with the mobile device,
                     *         and the slave earbud does NOT have a 'connected' state here.
                     */
                    if (tw_role_change_pkt->role == BT_IBRT_MASTER)
                    {
                        app_dev_mgr_update_bt_state(APP_DEV_BT_CONNECTED, &tw_role_change_pkt->addr, bt_adapter_get_device_id_byaddr((const bt_bdaddr_t *)&tw_role_change_pkt->addr));
                    }
                    else if (tw_role_change_pkt->role == BT_IBRT_SLAVE)
                    {
                        app_dev_mgr_update_bt_state(APP_DEV_BT_DISCONNECTED, &tw_role_change_pkt->addr, bt_adapter_get_device_id_byaddr((const bt_bdaddr_t *)&tw_role_change_pkt->addr));
                    }
                    else
                    {
                        LOG_I("rs_complete,codition not Satisfied,do_noting");
                    }
                }
                break;
            }
            case IBRT_CONN_EVENT_AVRCP_STATE:
                break;
            case IBRT_CONN_EVENT_A2DP_STATE:
                app_dev_mgr_a2dp_state_changed_evt((ibrt_conn_event_packet *)pkt, ibrt_ui_evt);
                break;
            case IBRT_CONN_EVENT_HFP_STATE:
                app_dev_mgr_hfp_state_changed_evt((ibrt_conn_event_packet *)pkt, ibrt_ui_evt);
                break;
            case IBRT_CONN_EVENT_GLOBAL_STATE:
                break;
            case IBRT_CONN_EVENT_SCO_CONNECTION_STATE:
                break;
            case IBRT_CONN_EVENT_ACCESS_MODE:
                break;
            case IBRT_CONN_EVENT_SMP_IA_EXCH_CMP:
                break;
            default:
                break;
        }
    }
    else if ((evt_type & APP_UI_EVENT_FIRST) == APP_UI_EVENT_FIRST) 
    {
        switch(ui_evt_type)
        {
            case APP_UI_EVENT_BOX_STATE:
                break;
            case APP_UI_EVENT_OPERATION_STATE:
                break;
            case APP_UI_EVENT_EXCHANGE_LINK_INFO:
                break;
            case APP_UI_MOBILE_SM_RUN_COMPLETE:
                break;
            default:
                break;
        }
    }

    LOG_D("%s:line=%d evt_type=%x", __func__, __LINE__, evt_type);
    app_ui_bt_event_handler(pkt);
}

void app_dev_mgr_le_audio_event_handler(void *event, int event_len)
{
#if BLE_AUDIO_ENABLED
    //ble ui sm notify
    app_ui_evt_t ui_evt = app_ui_map_le_event(event);
    LOG_I("%s:line=%d evt_type=%x", __func__, __LINE__, ui_evt);
    if ((ui_evt & LE_DEVICE_CONN_EVT_MASK) == LE_DEVICE_CONN_EVT_MASK)
    {
        AOB_EVENT_HEADER_T* evt_hdr = (AOB_EVENT_HEADER_T*)event;
        switch (evt_hdr->type)
        {
            case AOB_EVENT_ADV_STATE:
                break;

            case AOB_EVENT_MOB_CONNECTION_STATE:
                app_dev_mgr_le_mobile_link_event(ui_evt, event);
                break;

            case AOB_EVENT_STREAM_STATUS_CHANGED:
                app_dev_mgr_le_stream_status_changed_event(ui_evt, event);
                break;

            case AOB_EVENT_MCP_MCC_CHAR_VALUE:
                break;

            case AOB_EVENT_CALL_STATE_CHANGE:
                break;

            case AOB_EVENT_SIRK_REFRESHED:
                break;

            case AOB_EVENT_BIS_SINK_STATUS_IND:
                break;
            case AOB_EVENT_BIS_SINK_ENABLE_IND:
                break;
            case AOB_EVENT_BIS_SINK_DISABLE_IND:
                break;
            case AOB_EVENT_BIS_SINK_STREAM_START_IND:
                app_dev_mgr_bis_stream_change_evt(event, true);
                break;
            case AOB_EVENT_BIS_SINK_STREAM_STOP_IND:
                app_dev_mgr_bis_stream_change_evt(event, false);
                break;
            case AOB_EVENT_BIS_DELEGE_SOURCE_ADD_IND:
                app_dev_mgr_bis_add_src_evt(event);
                break;
            case AOB_EVENT_BIS_DELEGE_SOURCE_RM_IND:
                app_dev_mgr_bis_remove_src_evt(event);
                break;
            case AOB_EVENT_BIS_DELEGE_SOURCE_UPD_IND:
                app_dev_mgr_bis_updata_src_evt(event);
                break;
            default:
                break;
         }
    }
    app_ui_le_audio_event_handler(event);
#endif
}

/*******************************user action api handle****************************/
void app_dev_mgr_user_disconnect_dev(const bt_bdaddr_t *addr)
{
    app_dev_mgr_dev_ctx_t *find_dev =app_dev_mgr_find_device(addr);
    app_dev_mgr_release_device(find_dev, APP_DEV_RELEASE_USER);
}

void app_dev_mgr_register_devices_limite_callback(bt_bdaddr_t *(*cb)(bt_bdaddr_t *incomming_addr))
{
    g_devices_limite_cb = cb;
}

static bt_bdaddr_t *app_dev_mgr_devices_limite_callback_handle(bt_bdaddr_t *incomming_addr)
{
    if (g_devices_limite_cb)
    {
        return g_devices_limite_cb(incomming_addr);
    }
    return NULL;
}

/*******************************bta adapter api****************************/

void app_dev_mgr_register_adapter_devices_limite_callback(bool (*cb)(const bt_bdaddr_t *addr, const uint8_t *cod, bt_bdaddr_t *preempt))
{
    g_bt_conn_req_limite_adapter_cb = cb;
}
