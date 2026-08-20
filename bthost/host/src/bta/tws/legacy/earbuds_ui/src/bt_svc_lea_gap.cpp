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
#if BLE_AUDIO_ENABLED
#include "cmsis_os.h"
#include "stdio.h"
#include "bluetooth_ble_api.h"
#include "app_bt.h"
#include "nvrecord_ble.h"
#include "bluetooth_nv_mgr.h"
#if defined(IBRT_UI)
#include "app_tws_ibrt.h"
#include "bts_core_if.h"
#include "bts_ibrt_conn.h"
#include "bts_tws_api.h"

#include "bta_tws_attributes.h"
#include "app_ui_api.h"
#endif

#include "bt_svc_lea_gap.h"
#include "bthost_logger.h"
#include "lea_adv_api.h"
#include "bes_gap_api.h"

#define BLE_AUDIO_ADV_TAKE_TURN                  (0)
#define BLE_AUDIO_HIGH_PRI_NUM                   (2)

#define BLE_AUDIO_DEV_MAX_NUM                    (2)

#define LEA_RECONNECT_MOBILE_MAX_TIMES           (50)
#define LEA_DISCONNECT_PROTECT_TIMES             (500)
#define LEA_ADV_FAST_INTERVAL                    (30)
#define LEA_ADV_GENERAL_INTERVAL                 (200)

typedef enum {
    LEA_ADV_IDLE_STATE = 0,
    LEA_ADV_TX_FIRST_DEV_STATE,
    LEA_ADV_TX_SECOND_DEV_STATE,
    LEA_ADV_TX_GENERAL_UNDIC_STATE,
    LEA_ADV_TX_GENERAL_DIC_STATE,
} bt_svc_lea_gap_adv_state_e;

typedef enum {
    LEA_ADV_ACL_DISCONNECT = 0,
    LEA_ADV_ACL_CONNECTED,
    LEA_ADV_ADV_SENDING,
    LEA_ADV_ACL_UNKOWN,
} bt_svc_lea_gap_adv_acl_state_e;

typedef struct
{
    struct co_list_node                node;
    bool                               used;
    bool                               error;
    bool                               is_initiate;
    uint8_t                            reconnect_count;
    bt_svc_lea_gap_adv_acl_state_e     state;
    ble_bdaddr_t                       address;
} bt_svc_lea_gap_adv_addr_list_t;

typedef struct
{
    bool                               initialized;
    bool                               adv_enable;
    uint8_t                            adv_super_state;
    uint8_t                            stop_reason;
    struct co_list_node                addr_list;
    osTimerId_t                        adv_timer;
    osTimerId_t                        adv_protect_timer;
    bt_svc_lea_gap_adv_addr_list_t     adv_addr_info[BLE_AUDIO_ADV_MAX_ADDR_NUM];
} bt_svc_lea_gap_adv_mgr_t;

static bt_svc_lea_gap_adv_mgr_t bt_svc_lea_gap_env = {0};

static bt_svc_lea_gap_adv_addr_list_t *bt_svc_lea_gap_adv_get_addr_info(uint8_t index);
static void bt_svc_lea_gap_adv_general_handle(void);

void bt_svc_lea_gap_del_ble_record_handler(const uint8_t *p_addr);
static bluetooth_nv_mgr_del_cb_t bluetooth_nv_mgr_cbs = {
    .nv_mgr_del_ble_record                  = bt_svc_lea_gap_del_ble_record_handler,
};

bt_svc_lea_gap_adv_mgr_t *bt_svc_lea_gap_adv_get_mgr(void)
{
    return &bt_svc_lea_gap_env;
}

static void bt_svc_lea_gap_adv_timer_callback(void* param)
{
    bt_svc_lea_gap_adv_addr_list_t *p_addr_info = NULL;
    LOG_I("LEA ADV Timer Timeout");
    for (uint8_t index = 0; index < BLE_AUDIO_ADV_MAX_ADDR_NUM; index++)
    {
        p_addr_info = bt_svc_lea_gap_adv_get_addr_info(index);
        if (p_addr_info->used && (p_addr_info->state == LEA_ADV_ADV_SENDING))
        {
            bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_MOBILE_CONNECTING_FAIL, &p_addr_info->address, 0);
        }
    }
}

static void bt_svc_lea_gap_adv_protect_timer_callback(void* param)
{
    LOG_I("LEA ADV Protect Timer Timeout");
    bt_svc_lea_gap_adv_general_handle();
}

void bt_svc_lea_gap_adv_init(bool adv_enable)
{
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    if (adv_mgr->initialized)
    {
        return;
    }
    memset(&bt_svc_lea_gap_env, 0, sizeof(bt_svc_lea_gap_adv_mgr_t));
    INIT_LIST_HEAD(&adv_mgr->addr_list);
    adv_mgr->adv_super_state = LEA_ADV_IDLE_STATE;
    adv_mgr->adv_enable = adv_enable;

    osTimerAttr_t timerattr;
    memset(&timerattr, 0, sizeof(timerattr));
    timerattr.name = "LEA_ADV_TIMER";
    adv_mgr->adv_timer = osTimerNew(bt_svc_lea_gap_adv_timer_callback, osTimerOnce, NULL, &timerattr);
    if (adv_mgr->adv_timer == NULL)
    {
        LOG_E("bts_adv: Warning creat timer fail!");
    }
    timerattr.name = "LEA_ADV_PROTECT_TIMER";
    adv_mgr->adv_protect_timer = osTimerNew(bt_svc_lea_gap_adv_protect_timer_callback, osTimerOnce, NULL, &timerattr);
    if (adv_mgr->adv_protect_timer == NULL)
    {
        LOG_E("bts_adv: Warning creat protect timer fail!");
    }
    bluetooth_nv_mgr_register_callback(&bluetooth_nv_mgr_cbs);
    adv_mgr->initialized = true;
}

void bt_svc_lea_gap_set_adv_enable_flag(bool adv_enable)
{
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    adv_mgr->adv_enable = adv_enable;
    LOG_I("bts_adv:set adv_enable %d", adv_enable);
}

static bool bt_svc_lea_gap_is_addr_null(bt_bdaddr_t *addr)
{
    uint8_t null_addr[BTIF_BD_ADDR_SIZE] = {0};

    return (memcmp(addr, null_addr, sizeof(bt_bdaddr_t)) == 0);
}

static bt_svc_lea_gap_adv_addr_list_t *bt_svc_lea_gap_adv_get_addr_info(uint8_t index)
{
    if (index < BLE_AUDIO_ADV_MAX_ADDR_NUM)
    {
        return &bt_svc_lea_gap_env.adv_addr_info[index];
    }
    else
    {
        return NULL;
    }
}

static bt_svc_lea_gap_adv_addr_list_t *bt_svc_lea_gap_adv_find_addr_info(const ble_bdaddr_t *addr)
{
    bt_svc_lea_gap_adv_addr_list_t *p_addr_info = NULL;
    bt_svc_lea_gap_adv_addr_list_t *p_addr_temp = NULL;

    if (!addr)
    {
        return NULL;
    }

    for (uint8_t index = 0; index < BLE_AUDIO_ADV_MAX_ADDR_NUM; index++)
    {
        p_addr_info = bt_svc_lea_gap_adv_get_addr_info(index);
        if (p_addr_info != NULL && (memcmp((uint8_t *)addr, (uint8_t *)&p_addr_info->address, sizeof(ble_bdaddr_t)) == 0))
        {
            p_addr_temp = p_addr_info;
            break;
        }
    }
    return p_addr_temp;
}

void *bt_svc_lea_gap_adv_add_new_addr(ble_bdaddr_t *addr, bool initiate)
{
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    bt_svc_lea_gap_adv_addr_list_t *p_addr_info = NULL;
    uint8 index = 0;
    p_addr_info = bt_svc_lea_gap_adv_find_addr_info(addr);
    if (p_addr_info)
    {
        if (initiate)
        {
            LOG_I("bts_adv:update %p %02x initiate 1 old addr", p_addr_info, p_addr_info->address.addr[0]);
            p_addr_info->is_initiate = initiate;
        }
        return p_addr_info;
    }
    LOG_I("bts_adv:add addr=%02x:%02x:*:*:*:%02x",
                            addr->addr[0], addr->addr[1], addr->addr[5]);

    for (index = 0; index < BLE_AUDIO_ADV_MAX_ADDR_NUM; index++)
    {
        p_addr_info = bt_svc_lea_gap_adv_get_addr_info(index);
        if (p_addr_info->used == false)
        {
            break;
        }
    }
    if (index == BLE_AUDIO_ADV_MAX_ADDR_NUM)
    {
        LOG_W("%s device mgr malloc fail,max=%d",__func__, BLE_AUDIO_ADV_MAX_ADDR_NUM);
        return NULL;
    }
    LOG_I("bts_adv:add new addr index=%d addr=%02x:%02x:*:*:*:%02x",
                            index, addr->addr[0], addr->addr[1], addr->addr[5]);
    memset(p_addr_info, 0, sizeof(bt_svc_lea_gap_adv_addr_list_t));
    p_addr_info->used = true;
    LOG_I("bts_adv:update %p %02x initiate %d new addr", p_addr_info, p_addr_info->address.addr[0], initiate);
    p_addr_info->is_initiate = initiate;
    memcpy((uint8_t *)&p_addr_info->address, (uint8_t *)(addr), sizeof(ble_bdaddr_t));
    colist_addto_tail(&p_addr_info->node, &adv_mgr->addr_list);
    return (void *)p_addr_info;
}

void *bt_svc_lea_gap_adv_add_new_addr_to_head(ble_bdaddr_t *addr, bool initiate)
{
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    bt_svc_lea_gap_adv_addr_list_t *p_addr_info = (bt_svc_lea_gap_adv_addr_list_t *)bt_svc_lea_gap_adv_add_new_addr(addr, initiate);
    if (!p_addr_info)
    {
        return NULL;
    }

    colist_delete(&p_addr_info->node);
    colist_addto_head(&p_addr_info->node, &adv_mgr->addr_list);
    return p_addr_info;
}

bool bt_svc_lea_gap_adv_free_addr_info(const ble_bdaddr_t * addr)
{
    bool ret = false;
    bt_svc_lea_gap_adv_addr_list_t *p_addr = bt_svc_lea_gap_adv_find_addr_info(addr);
    LOG_I("bts_adv:free addr=%02x:%02x:*:*:*:%02x",
                            addr->addr[0], addr->addr[1], addr->addr[5]);
    if (p_addr)
    {
        colist_delete(&p_addr->node);
        memset(p_addr, 0, sizeof(bt_svc_lea_gap_adv_addr_list_t));
        ret = true;
    }
    return ret;
}

static void bt_svc_lea_gap_adv_updata_addr_info(const ble_bdaddr_t *addr, bt_svc_lea_gap_adv_acl_state_e state, uint8_t reason)
{
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    bt_svc_lea_gap_adv_addr_list_t *p_addr = bt_svc_lea_gap_adv_find_addr_info(addr);
    
    if ((state != LEA_ADV_ACL_DISCONNECT) && !p_addr)
    {
        p_addr = (bt_svc_lea_gap_adv_addr_list_t *)bt_svc_lea_gap_adv_add_new_addr((ble_bdaddr_t *)addr, false);
    }
    if (!p_addr)
    {
        return;
    }
    p_addr->state = state;
    p_addr->error = reason;
    if (state == LEA_ADV_ACL_CONNECTED || state == LEA_ADV_ACL_DISCONNECT)
    {
        p_addr->reconnect_count = 0;
    }

    if (state == LEA_ADV_ACL_CONNECTED)
    {
        if (p_addr->is_initiate)
        {
            LOG_I("bts_adv:update %p %02x initiate 0 connect", p_addr, p_addr->address.addr[0]);
            p_addr->is_initiate = false;
        }
        colist_delete(&p_addr->node);
        colist_addto_head(&p_addr->node, &adv_mgr->addr_list);
    }
}

static uint8_t bt_svc_lea_gap_adv_find_initiate_addr_count(void)
{
    bt_svc_lea_gap_adv_addr_list_t *p_addr_info = NULL;
    uint8_t count = 0;
    for (uint8_t index = 0; index < BLE_AUDIO_ADV_MAX_ADDR_NUM; index++)
    {
        p_addr_info = bt_svc_lea_gap_adv_get_addr_info(index);
        if (p_addr_info != NULL && p_addr_info->used && p_addr_info->is_initiate)
        {
            count++;
        }
    }
    LOG_I("bts_adv:init count %d", count);
    return count;
}

static uint8_t bt_svc_lea_gap_adv_find_all_disconnected_addr(ble_bdaddr_t * addr)
{
    bt_svc_lea_gap_adv_addr_list_t *p_addr_info = NULL;
    uint8_t count = 0;
    for (uint8_t index = 0; index < BLE_AUDIO_ADV_MAX_ADDR_NUM; index++)
    {
        p_addr_info = bt_svc_lea_gap_adv_get_addr_info(index);
        if (p_addr_info != NULL && p_addr_info->used && (p_addr_info->state != LEA_ADV_ACL_CONNECTED))
        {
            memcpy((uint8_t *)(addr + count), (uint8_t *)&p_addr_info->address, sizeof(ble_bdaddr_t));
            count++;
        }
    }
    return count;
}

static uint8_t bt_svc_lea_gap_adv_get_dev_num_from_list(void)
{
    bt_svc_lea_gap_adv_addr_list_t *p_addr_info = NULL;
    uint8_t count = 0;
    for (uint8_t index = 0; index < BLE_AUDIO_ADV_MAX_ADDR_NUM; index++)
    {
        p_addr_info = bt_svc_lea_gap_adv_get_addr_info(index);
        if (p_addr_info != NULL && p_addr_info->used)
        {
            count++;
        }
    }
    return count;
}

static bt_svc_lea_gap_adv_addr_list_t *bt_svc_lea_gap_adv_find_initiate_addr_by_list_index(uint8_t index)
{
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    bt_svc_lea_gap_adv_addr_list_t *p_addr_info = NULL;
    bt_svc_lea_gap_adv_addr_list_t *p_addr_temp = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;

    colist_iterate_safe(p, n, &adv_mgr->addr_list)
    {
        p_addr_temp = colist_structure(p, bt_svc_lea_gap_adv_addr_list_t, node);
        if (p_addr_temp != NULL && p_addr_temp->is_initiate)
        {
            if (index == 0)
            {
                p_addr_info = p_addr_temp;
                LOG_I("bts_adv:find init %p %02x count %d", p_addr_temp, p_addr_temp->address.addr[0], p_addr_temp->reconnect_count);
                break;
            }
            else
            {
                index--;
            }
        }
    }
    return p_addr_info;
}

static void bt_svc_lea_gap_adv_updata_initiate_by_list_index(uint8_t index, bool flag)
{
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    bt_svc_lea_gap_adv_addr_list_t *p_addr_temp = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    colist_iterate_safe(p, n, &adv_mgr->addr_list)
    {
        p_addr_temp = colist_structure(p, bt_svc_lea_gap_adv_addr_list_t, node);
        if (p_addr_temp != NULL && (index == 0))
        {
            LOG_I("bts_adv:update %p %02x initiate %d update", p_addr_temp, p_addr_temp->address.addr[0], flag);
            p_addr_temp->is_initiate = flag;
            p_addr_temp->reconnect_count = 0;
            break;
        }
        index--;
    }
}

void bt_svc_lea_gap_del_ble_record_handler(const uint8_t *p_addr)
{
    if (!p_addr) {
        return;
    }

    ble_bdaddr_t ble_addr = {0};
    ble_addr.addr_type = BES_ADDR_PUBLIC;
    memcpy(ble_addr.addr, p_addr, BD_ADDR_LEN);

    bt_svc_lea_gap_adv_event_mgr(BT_SVC_LEA_GAP_ADV_EVT_NV_RECORD_DELETED, &ble_addr, 0);
}

static bool bt_svc_lea_gap_start_lea_adv(uint32_t adv_duration, ble_bdaddr_t *address,
                            uint8_t num, bool in_pairing, bool init_reconnect)
{
    ble_bdaddr_t *addr = NULL;
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    uint8_t index = 0;
    bt_bdaddr_t addr_list[BLE_RECORD_NUM];

    LOG_I("bts_adv:start ble audio adv");

    if(!adv_mgr->adv_enable)
    {
        LOG_W("bts_adv:adv is disabled, pls check!");
        return false;
    }

    osTimerStop(adv_mgr->adv_timer);

    if (address && !bt_svc_lea_gap_is_addr_null((bt_bdaddr_t *)address))
    {
        addr = address;
    }

    lea_adv_api_enter_pairing(false);
    lea_adv_api_stop_reconnect();

    if (in_pairing)
    {
        lea_adv_api_enter_pairing(true);
    }
    else if (init_reconnect)
    {
        lea_adv_api_start_mix_reconnect((bt_bdaddr_t *)addr, 1);
    }
    else if (addr != NULL)
    {
        for (index = 0; index < num; index++)
        {
            addr_list[index] = *(bt_bdaddr_t *)(&addr[index]);
        }

        lea_adv_api_bonded_update(addr_list, num);
    }

    if (true)
    {
        if (adv_duration != BLE_AUDIO_ADV_FOREVER)
        {
            bt_svc_lea_gap_adv_updata_addr_info(address, LEA_ADV_ADV_SENDING, 0);
            osTimerStart(adv_mgr->adv_timer, adv_duration);
            LOG_I("bts_adv:Timer Start(%d)", adv_duration);
        }
    }

    return true;
}

static void bt_svc_lea_gap_stop_lea_adv(void)
{
    LOG_I("bts_adv:Timer Stop");
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    if (adv_mgr->adv_timer)
    {
        osTimerStop(adv_mgr->adv_timer);
    }

    lea_adv_api_stop_reconnect();
    lea_adv_api_enter_pairing(false);
    lea_adv_api_enter_conenctable(false, 0);
}

static void bt_svc_lea_gap_adv_general_handle(void)
{
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    ble_bdaddr_t ready_adv_addr[BLE_AUDIO_ADV_MAX_ADDR_NUM] = {0};
    uint8_t adv_addr_count = 0;
    if (adv_mgr->stop_reason == BT_SVC_LEA_GAP_CLOSE_BOX_STOP)
    {
        return;
    }
    adv_addr_count = bt_svc_lea_gap_adv_find_all_disconnected_addr(&ready_adv_addr[0]);
    if (adv_addr_count)
    {
        adv_mgr->adv_super_state = LEA_ADV_TX_GENERAL_UNDIC_STATE;
        bt_svc_lea_gap_start_lea_adv(BLE_AUDIO_ADV_FOREVER, &ready_adv_addr[0], adv_addr_count, false, false);
        LOG_I("LEA-ADV-MGR send general adv num=%d", adv_addr_count);
        for (uint8_t index=0; index<adv_addr_count; index++)
        {
            DUMP8_I(&ready_adv_addr[index], 6);
        }
    }
    else
    {
        bt_svc_lea_gap_stop_lea_adv();
        adv_mgr->stop_reason = BT_SVC_LEA_GAP_NORMAL_STOP;
        adv_mgr->adv_super_state = LEA_ADV_IDLE_STATE;
    }
}

static void bt_svc_lea_gap_adv_reconnect_count_handle(bt_svc_lea_gap_adv_addr_list_t *adv_info)
{
    adv_info->reconnect_count++;
    if (adv_info->reconnect_count >= LEA_RECONNECT_MOBILE_MAX_TIMES)
    {
        LOG_I("bts_adv:update %p %02x initiate EX", adv_info, adv_info->address.addr[0]);
        adv_info->is_initiate = false;
    }
}

void bt_svc_lea_gap_adv_event_mgr(bt_svc_lea_gap_adv_ui_evt event, ble_bdaddr_t *address, uint32_t param)
{
    bt_svc_lea_gap_adv_mgr_t *adv_mgr = bt_svc_lea_gap_adv_get_mgr();
    POSSIBLY_UNUSED uint8_t prev_state = adv_mgr->adv_super_state;
    LOG_I("LEA-ADV-MGR input event:%d, super_state:%d", event, adv_mgr->adv_super_state);

    switch (event)
    {
        case BT_SVC_LEA_GAP_ADV_EVT_ENTER_PAIRING_MODE:
            // Here for adv with non-discoverable mode for some case:
            // LE only - Dongle or other device
            adv_mgr->stop_reason = 0;
            bt_svc_lea_gap_start_lea_adv(BLE_AUDIO_ADV_FOREVER, NULL, 0, true, false);
            adv_mgr->adv_super_state = LEA_ADV_TX_GENERAL_DIC_STATE;
            break;

        case BT_SVC_LEA_GAP_ADV_EVT_EXIT_PAIRING_MODE:
            // Add exit paring mode, flow br/edr, adv flag will set DISCOVERABLE_ADV_BIT 0
            adv_mgr->stop_reason = 0;
            bt_svc_lea_gap_start_lea_adv(BLE_AUDIO_ADV_FOREVER, NULL, 0, false, false);
            adv_mgr->adv_super_state = LEA_ADV_TX_GENERAL_UNDIC_STATE;
            break;

        case BT_SVC_LEA_GAP_ADV_EVT_CLOSE:
            bt_svc_lea_gap_stop_lea_adv();
            adv_mgr->adv_super_state = LEA_ADV_IDLE_STATE;
            adv_mgr->stop_reason = BT_SVC_LEA_GAP_CLOSE_BOX_STOP;
            break;
        case BT_SVC_LEA_GAP_ADV_EVT_RECONNECT_SECOND:
            break;
        case BT_SVC_LEA_GAP_ADV_EVT_REQUEST_START:
        {
            adv_mgr->stop_reason = 0;
            bt_svc_lea_gap_adv_updata_initiate_by_list_index(0, true);
            bt_svc_lea_gap_adv_updata_initiate_by_list_index(1, true);

            bt_svc_lea_gap_adv_addr_list_t *p_addr_info =  NULL;
            p_addr_info = bt_svc_lea_gap_adv_find_initiate_addr_by_list_index(0);
            if (p_addr_info)
            {
                bt_svc_lea_gap_adv_reconnect_count_handle(p_addr_info);
                bt_svc_lea_gap_start_lea_adv(BLE_RECONNECT_ADV_DURATION, &p_addr_info->address, 1, false, true);
                adv_mgr->adv_super_state = LEA_ADV_TX_FIRST_DEV_STATE;
                break;
            }
            bt_svc_lea_gap_adv_general_handle();
            break;
        }
        case BT_SVC_LEA_GAP_ADV_EVT_RECONNECT_FIRST:
        case BT_SVC_LEA_GAP_ADV_EVT_RELOAD_COMPLETE:
        {
            uint8_t initiate_count = bt_svc_lea_gap_adv_find_initiate_addr_count();
            adv_mgr->stop_reason = 0;
            bt_svc_lea_gap_adv_addr_list_t *p_addr_info =  NULL;
            if (initiate_count)
            {
                p_addr_info = bt_svc_lea_gap_adv_find_initiate_addr_by_list_index(0);
                if (p_addr_info)
                {
                    bt_svc_lea_gap_adv_reconnect_count_handle(p_addr_info);
                    bt_svc_lea_gap_start_lea_adv(BLE_RECONNECT_ADV_DURATION, &p_addr_info->address, 1, false, true);
                    adv_mgr->adv_super_state = LEA_ADV_TX_FIRST_DEV_STATE;
                    break;
                }
            }

            bt_svc_lea_gap_adv_general_handle();
        }
            break;

        case BT_SVC_LEA_GAP_ADV_EVT_MOBILE_CONNECTED:
        {
            uint8_t reason = (uint8_t)param & 0x0F;
            bt_svc_lea_gap_adv_addr_list_t *next_addr_info = NULL;
            uint8_t initiate_count = 0;

            bt_svc_lea_gap_adv_updata_addr_info(address, LEA_ADV_ACL_CONNECTED, reason);
            if (adv_mgr->adv_super_state == LEA_ADV_TX_GENERAL_DIC_STATE)
            {
                bt_svc_lea_gap_adv_general_handle();
                break;
            }

            initiate_count = bt_svc_lea_gap_adv_find_initiate_addr_count();
            if (initiate_count)
            {
                next_addr_info = bt_svc_lea_gap_adv_find_initiate_addr_by_list_index(0);
                if (next_addr_info && (next_addr_info->reconnect_count < LEA_RECONNECT_MOBILE_MAX_TIMES))
                {
                    bt_svc_lea_gap_adv_reconnect_count_handle(next_addr_info);
                    adv_mgr->adv_super_state = LEA_ADV_TX_SECOND_DEV_STATE;
                    bt_svc_lea_gap_start_lea_adv(BLE_RECONNECT_ADV_DURATION, &next_addr_info->address, 1, false, true);
                    break;
                }
            }
            bt_svc_lea_gap_adv_general_handle();
        }
            break;

        case BT_SVC_LEA_GAP_ADV_EVT_MOBILE_CONNECTING_FAIL:
        {
            bt_svc_lea_gap_adv_addr_list_t *first_addr_info = NULL;
            bt_svc_lea_gap_adv_addr_list_t *second_addr_info = NULL;
            uint8_t initiate_count = bt_svc_lea_gap_adv_find_initiate_addr_count();
            if (initiate_count == 0)
            {
                break;
            }

            first_addr_info = bt_svc_lea_gap_adv_find_initiate_addr_by_list_index(0);
            if (memcmp(address, &first_addr_info->address, sizeof(bt_bdaddr_t)) == 0)
            {
                second_addr_info  = bt_svc_lea_gap_adv_find_initiate_addr_by_list_index(1);
                if (second_addr_info && (second_addr_info->reconnect_count < LEA_RECONNECT_MOBILE_MAX_TIMES))
                {
                    bt_svc_lea_gap_adv_reconnect_count_handle(second_addr_info);
                    adv_mgr->adv_super_state = LEA_ADV_TX_SECOND_DEV_STATE;
                    bt_svc_lea_gap_start_lea_adv(BLE_RECONNECT_ADV_DURATION, &second_addr_info->address, 1, false, true);
                    break;
                }
                else if (first_addr_info->reconnect_count < LEA_RECONNECT_MOBILE_MAX_TIMES)
                {
                    bt_svc_lea_gap_adv_reconnect_count_handle(first_addr_info);
                    adv_mgr->adv_super_state = LEA_ADV_TX_FIRST_DEV_STATE;
                    bt_svc_lea_gap_start_lea_adv(BLE_RECONNECT_ADV_DURATION, &first_addr_info->address, 1, false, true);
                    break;
                }
                else
                {
                    bt_svc_lea_gap_adv_general_handle();
                }
                break;
            }
            else
            {
                first_addr_info = bt_svc_lea_gap_adv_find_initiate_addr_by_list_index(1);
                if (first_addr_info && first_addr_info->reconnect_count < LEA_RECONNECT_MOBILE_MAX_TIMES)
                {
                    bt_svc_lea_gap_adv_reconnect_count_handle(first_addr_info);
                    adv_mgr->adv_super_state = LEA_ADV_TX_FIRST_DEV_STATE;
                    bt_svc_lea_gap_start_lea_adv(BLE_RECONNECT_ADV_DURATION, &first_addr_info->address, 1, false, true);
                }
                else
                {
                    bt_svc_lea_gap_adv_general_handle();
                }
            }
        }
            break;

        case BT_SVC_LEA_GAP_ADV_EVT_MOBILE_DISCONNECTED:
            bt_svc_lea_gap_adv_updata_addr_info(address, LEA_ADV_ACL_DISCONNECT, (uint8_t)param & 0xFF);
            if ((adv_mgr->adv_super_state == LEA_ADV_TX_GENERAL_UNDIC_STATE) ||
                (adv_mgr->adv_super_state == LEA_ADV_TX_GENERAL_DIC_STATE) ||
                (adv_mgr->adv_super_state == LEA_ADV_IDLE_STATE))
            {
                if ((adv_mgr->adv_protect_timer) && (param & 0xFF) == BTIF_BEC_LOCAL_TERMINATED && (adv_mgr->stop_reason != BT_SVC_LEA_GAP_CLOSE_BOX_STOP))
                {
                    osTimerStart(adv_mgr->adv_protect_timer, LEA_DISCONNECT_PROTECT_TIMES);
                }
                else
                {
                    if ((param & 0xFF) == BTIF_BEC_CONNECTION_TIMEOUT || (param & 0xFF) == 0x3E)
                    {
                        uint8_t dev_num = bt_svc_lea_gap_adv_get_dev_num_from_list();
                        if (dev_num <= BLE_AUDIO_DEV_MAX_NUM)
                        {
                            ble_bdaddr_t ready_adv_addr[BLE_AUDIO_ADV_MAX_ADDR_NUM] = {0};
                            uint8_t adv_addr_count = bt_svc_lea_gap_adv_find_all_disconnected_addr(&ready_adv_addr[0]);
                            bt_svc_lea_gap_start_lea_adv(BLE_RECONNECT_ADV_DURATION, &ready_adv_addr[0], adv_addr_count, false, true);
                        }
                        else
                        {
                            bt_svc_lea_gap_adv_general_handle();
                        }
                    }
                    else
                    {
                        bt_svc_lea_gap_adv_general_handle();
                    }
                }
            }
            break;
        case BT_SVC_LEA_GAP_ADV_EVT_PAUSED:
            if (adv_mgr->adv_super_state != LEA_ADV_IDLE_STATE)
            {
                adv_mgr->adv_super_state = LEA_ADV_IDLE_STATE;
                bt_svc_lea_gap_stop_lea_adv();
            }
            break;
        case BT_SVC_LEA_GAP_ADV_EVT_RESUMED:
            if (adv_mgr->adv_super_state == LEA_ADV_IDLE_STATE)
            {
                bt_svc_lea_gap_adv_general_handle();
            }
            break;
        case BT_SVC_LEA_GAP_ADV_EVT_NV_RECORD_DELETED:
            if (adv_mgr->adv_super_state == LEA_ADV_IDLE_STATE
             || adv_mgr->adv_super_state == LEA_ADV_TX_GENERAL_DIC_STATE)
            {
                bt_svc_lea_gap_adv_free_addr_info(address);
            }
            else if (adv_mgr->adv_super_state == LEA_ADV_TX_GENERAL_UNDIC_STATE)
            {
                bt_svc_lea_gap_adv_free_addr_info(address);
                bt_svc_lea_gap_adv_general_handle();
            }
            else
            {
                // LEA_ADV_TX_FIRST_DEV_STATE or LEA_ADV_TX_SECOND_DEV_STATE
                bt_svc_lea_gap_adv_addr_list_t *p_addr_info = NULL;
                uint8_t initiate_count = 0;

                bt_svc_lea_gap_adv_free_addr_info(address);

                initiate_count = bt_svc_lea_gap_adv_find_initiate_addr_count();
                if (initiate_count)
                {
                    p_addr_info = bt_svc_lea_gap_adv_find_initiate_addr_by_list_index(0); // find a new device to reconnect
                    ASSERT(p_addr_info, "%s panic!!!, check internal api", __func__);
                    bt_svc_lea_gap_adv_reconnect_count_handle(p_addr_info);
                    bt_svc_lea_gap_start_lea_adv(BLE_RECONNECT_ADV_DURATION, &p_addr_info->address, 1, false, true);
                    adv_mgr->adv_super_state = (adv_mgr->adv_super_state == LEA_ADV_TX_FIRST_DEV_STATE) ? LEA_ADV_TX_SECOND_DEV_STATE : LEA_ADV_TX_FIRST_DEV_STATE;
                }
                else
                {
                    bt_svc_lea_gap_adv_general_handle();
                }
            }
            break;
        default:
            LOG_D("LEA-ADV-MGR:Invalid event: %d", event);
            break;
    }
    LOG_I("LEA-ADV-MGR enter=:%d, exit=%d", prev_state, adv_mgr->adv_super_state);
}

bool bt_svc_lea_gap_start_ble_connecteable_adv(uint32_t adv_duration, ble_bdaddr_t *bt_address)
{
    if (!app_ui_get_config()->sdk_lea_adv_enable) {
        return false;
    }
    return bt_svc_lea_gap_start_lea_adv(adv_duration, bt_address, 1, false, false);
}

void bt_svc_lea_gap_stop_ble_connecteable_adv(void)
{
    if (!app_ui_get_config()->sdk_lea_adv_enable) {
        return;
    }
    bt_svc_lea_gap_stop_lea_adv();
}

/*USER interface*/
static void bt_svc_lea_gap_trigger_peer_start_lea_adv(bool start, uint32_t duration, ble_bdaddr_t *remote)
{
    LOG_I("app_ui:trigger peer start ? %d adv", start);
    if (bts_tws_if_is_besaud_connnected())
    {
        app_ui_info_pkt lea_adv_pkt;
        memset(&lea_adv_pkt, 0, sizeof(app_ui_info_pkt));
        lea_adv_pkt.type = APP_UI_LEA_ADV_INFO;
        lea_adv_pkt.info.lea_adv.start = start;
        lea_adv_pkt.info.lea_adv.duration = duration;
        if (remote) {
            memcpy(&lea_adv_pkt.info.lea_adv.remote, remote, sizeof(ble_bdaddr_t));
        }
        app_ibrt_conn_notify_ui_info((uint8_t *)&lea_adv_pkt, sizeof(app_ui_info_pkt));
    }
}

bool bt_svc_lea_gap_user_start_lea_adv(uint32_t duration, ble_bdaddr_t *remote, bool notify_peer = false)
{
    if (app_ui_get_config()->sdk_lea_adv_enable) {
        return false;
    }

    bool ret = bt_svc_lea_gap_start_lea_adv(duration, remote, 1, false, false);

    if (notify_peer) {
        bt_svc_lea_gap_trigger_peer_start_lea_adv(true, duration, remote);
    }

    return ret;
}

void bt_svc_lea_gap_user_stop_lea_adv(bool notify_peer = false)
{
    if (app_ui_get_config()->sdk_lea_adv_enable) {
        return;
    }

    bt_svc_lea_gap_stop_lea_adv();

    if (notify_peer) {
        bt_svc_lea_gap_trigger_peer_start_lea_adv(false, 0, NULL);
    }
}

void bt_svc_lea_gap_adv_evt_handler(bool start, uint32_t timeout, ble_bdaddr_t *remote)
{
    if (start) {
        bt_svc_lea_gap_start_lea_adv(timeout, remote, 1, true, false);
    } else {
        bt_svc_lea_gap_stop_lea_adv();
    }
}
#endif
