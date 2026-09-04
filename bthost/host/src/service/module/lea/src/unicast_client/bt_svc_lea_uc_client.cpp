/***************************************************************************
 *
 * @brief Bluetooth Service Low Energy Audio Unicast Client
 *
 * Copyright 2015-2024 BES.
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

/*****************************header include********************************/
#include <stdlib.h>

#include "bt_service.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"
#include "gaf_bis_media_stream.h"
#include "nvrecord_ble.h"
#include "bes_gap_api.h"
#include "aob_gaf_api.h"
#include "bes_aob_api.h"
#include "app_gaf_custom_api.h"
#include "aob_media_api.h"
#include "gaf_mobile_media_stream.h"

#include "bt_service_thread.h"
#include "bt_svc_lea_uc_server.h"
#include "bt_svc_lea_uc_client_api.h"
#include "bt_svc_lea_uc_client.h"
#include "bt_svc_lea_uc_client_ase_stm.h"
#include "bt_svc_lea_uc_client_conn_stm.h"

#include "bt_svc_lea_uc_server.h"
#include "bt_svc_lea_uc_server_api.h"
#include "bt_svc_lea_uc_server_stm.h"
#include "hal_location.h"
#ifdef GAF_OFFLOAD_ENABLE
#include "bt_drv_reg_op.h"
#endif
#ifdef APP_BLE_USB_AUDIO_RESAMPLE_SYNC
#include "app_bt_stream.h"
#endif
#ifdef AOB_MOBILE_ENABLED
/*********************external function declaration*************************/

/************************private macro defination***************************/
#define BLE_AUDIO_CALL_INDEX_RESERVED              (0)
#define INVALID_BEARER_ID                          (0xFF)
#define INVALID_CONIDX                             (0xFF)
#define INVALID_LID                                (0xFF)

#define BLE_AUDIO_CALL_BEARER_NUMBER               (2)

/************************private type defination****************************/
typedef struct
{
    uint8_t input_type;
    uint8_t cig_cis_id[BTS_LEA_UC_CLI_CIG_MAX][BTS_LEA_UC_CLI_CIS_MAX];
    bt_svc_lea_uc_cli_param_t open_param;

    uint8_t  stream_start;

    bool conn_dev_failed;
    bt_svc_lea_uc_cli_input_func_t  input_func;
    ble_audio_mobile_core_config    config;
    AOB_CALL_ENV_INFO_T             call_info[AOB_COMMON_MOBILE_CONNECTION_MAX];
    bt_svc_lea_uc_client_conn_stm_t mobile_link_sm[AOB_COMMON_MOBILE_CONNECTION_MAX];
    const BLE_AUD_MOB_CORE_EVT_CB_T *event_cb;
    uint8_t                         cis_cnt_in_cig;
}bts_lea_uc_client_env_t;

/************************private variable defination************************/
static bts_lea_uc_client_env_t* bts_lea_uc_cli_env = NULL;

/**********************private function declaration*************************/
static inline bts_lea_uc_client_env_t* bt_svc_lea_uc_client_get_env()
{
    return bts_lea_uc_cli_env;
}

ble_audio_mobile_core_config* bt_svc_lea_uc_client_get_core_config()
{
    return &bts_lea_uc_cli_env->config;
}

const BLE_AUD_MOB_CORE_EVT_CB_T* bt_svc_lea_uc_client_get_evt_cb()
{
    if (!bts_lea_uc_cli_env)
    {
        return NULL;
    }

    return bts_lea_uc_cli_env->event_cb;
}

void bt_svc_lea_uc_client_core_register_event_cb(const BLE_AUD_MOB_CORE_EVT_CB_T *cb)
{
    if (bts_lea_uc_cli_env)
    {
        bts_lea_uc_cli_env->event_cb = cb;
    }
}

static bt_svc_lea_uc_client_conn_stm_t* bt_svc_lea_uc_client_find_sm_by_address(ble_bdaddr_t *addr)
{
    bt_svc_lea_uc_client_conn_state conn_state;
    bt_svc_lea_uc_client_conn_stm_t* iter = NULL;
    bts_lea_uc_client_env_t *env = NULL;

    env = bt_svc_lea_uc_client_get_env();
    if (!env)
    {
        LOG_W("[%s][%d]: LEA cli closed!", __FUNCTION__, __LINE__);
        return NULL;
    }

    for (uint32_t index = 0; index < AOB_COMMON_MAX_NUM_OF_MOBILE_CONNECT_TO; index++)
    {
        iter = &env->mobile_link_sm[index];
        conn_state = bt_svc_lea_uc_client_conn_get_connection_state(iter);
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, conn_state);
        DUMP8_W(iter->address.addr, BTIF_BD_ADDR_SIZE);

        if (conn_state == BLE_MOBILE_CONN_IDLE)
        {
            continue;
        }

        if(memcmp(addr->addr,(uint8_t*)iter->address.addr,BTIF_BD_ADDR_SIZE) == 0)
        {
            return iter;
        }
    }

    return NULL;
}

bt_svc_lea_uc_client_conn_stm_t* bt_svc_lea_uc_client_find_sm_by_conidx(uint8_t conidx)
{
    bt_svc_lea_uc_client_conn_state conn_state;
    bt_svc_lea_uc_client_conn_stm_t* iter = NULL;
    bts_lea_uc_client_env_t *env = NULL;

    env = bt_svc_lea_uc_client_get_env();
    if (!env)
    {
        return NULL;
    }

    for (uint32_t index = 0; index < AOB_COMMON_MAX_NUM_OF_MOBILE_CONNECT_TO; index++)
    {
        iter = &env->mobile_link_sm[index];
        conn_state = bt_svc_lea_uc_client_conn_get_connection_state(iter);
        if (conn_state == BLE_MOBILE_CONN_IDLE)
        {
            continue;
        }

        LOG_I("%s %d, %d %d", __func__, iter->conidx, conidx, conn_state);
        if(iter->conidx == conidx)
        {
            return iter;
        }
    }

    return NULL;
}

static bt_svc_lea_uc_client_conn_stm_t* bt_svc_lea_uc_client_find_sm_by_state(uint8_t state)
{
    bts_lea_uc_client_env_t* env = NULL;
    bt_svc_lea_uc_client_conn_stm_t* p_conn_stm= NULL;
    bt_svc_lea_uc_client_conn_state stm_state = BLE_MOBILE_CONN_UNKNOWN;

    env = bt_svc_lea_uc_client_get_env();
    if (!env)
    {
        return NULL;
    }

    for (uint32_t index = 0; index < AOB_COMMON_MAX_NUM_OF_MOBILE_CONNECT_TO; index++)
    {
        p_conn_stm = &env->mobile_link_sm[index];

        stm_state = bt_svc_lea_uc_client_conn_get_connection_state(p_conn_stm);
        if (stm_state == state)
        {
            return p_conn_stm;
        }
    }
    return NULL;
}

bool bt_svc_lea_uc_client_both_is_connected(void)
{
    for (uint8_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        if ((&bts_lea_uc_cli_env->mobile_link_sm[i].connected) !=
            bts_lea_uc_cli_env->mobile_link_sm[i].super.curr)
        {
            LOG_D("%s false", __func__);
            return false;
        }
    }
    LOG_D("%s true", __func__);
    return true;
}

bool bt_svc_lea_uc_client_info_get(uint8_t conidx, AOB_MOBILE_PHONE_INFO_T *info)
{
    LOG_I("%s conidx %d", __func__, conidx);

    if ((!info) || (!bts_lea_uc_cli_env))
    {
        return false;
    }

    for (uint8_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        if ((conidx == bts_lea_uc_cli_env->mobile_link_sm[i].conidx) &&
            ((&bts_lea_uc_cli_env->mobile_link_sm[i].connected) ==
            bts_lea_uc_cli_env->mobile_link_sm[i].super.curr))
        {
            info->connected = true;
            info->conidx = conidx;
            info->peer_ble_addr.addr_type = bts_lea_uc_cli_env->mobile_link_sm[i].address.addr_type;
            memcpy(info->peer_ble_addr.addr, bts_lea_uc_cli_env->mobile_link_sm[i].address.addr, BLE_ADDR_SIZE);
            return true;
        }
    }

    return false;
}

uint8_t bt_svc_lea_uc_client_get_active_conidx(void)
{
    uint8_t conidx = INVALID_CONIDX;

    for (uint8_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        if ((&bts_lea_uc_cli_env->mobile_link_sm[i].connected) ==
            bts_lea_uc_cli_env->mobile_link_sm[i].super.curr)
        {
            conidx = bts_lea_uc_cli_env->mobile_link_sm[i].conidx;
            break;
        }
    }

    return conidx;
}

AOB_SINGLE_CALL_INFO_T *bt_svc_lea_uc_client_get_call_info_by_state(uint8_t media_lid, AOB_CALL_STATE_E state)
{
    AOB_SINGLE_CALL_INFO_T *pCallInfo = NULL;

    for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++) {
        pCallInfo = &bts_lea_uc_cli_env->call_info[media_lid].single_call_info[i];
        if (state == pCallInfo->state) {
            break;
        }
    }
    if (!pCallInfo) {
        LOG_W("%s, expected info not found, media_lid:%d, state:%d, CA:%p",
            __func__, media_lid, state, __builtin_return_address(0));
    }
    return pCallInfo;
}

AOB_SINGLE_CALL_INFO_T *bt_svc_lea_uc_client_get_call_info_by_bearer_lid(uint8_t bearer_lid, uint8_t call_id)
{
    for(int i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
    {
        LOG_I("%s bearer_lid %d call_info_id %d call_id %d", __func__,bearer_lid, bts_lea_uc_cli_env->call_info[bearer_lid].single_call_info[i].call_id, call_id);
        if(bts_lea_uc_cli_env->call_info[bearer_lid].single_call_info[i].call_id == call_id)
        {
            return &bts_lea_uc_cli_env->call_info[bearer_lid].single_call_info[i];
        }
    }
    
    return NULL;
}

void bt_svc_lea_uc_client_info_update_call_id(uint8_t bearer_lid, uint8_t call_id)
{
    uint8_t state = AOB_CALL_STATE_IDLE;

    for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
    {
        state = bts_lea_uc_cli_env->call_info[bearer_lid].single_call_info[i].state;
        if (AOB_CALL_STATE_IDLE == state)
        {
            bts_lea_uc_cli_env->call_info[bearer_lid].single_call_info[i].call_id = call_id;
            break;
        }
    }
}

void bt_svc_lea_uc_client_info_clear_call_info(uint8_t bearer_lid, uint8_t call_id)
{
    LOG_I("%s bearer_lid:%d call_id:%d", __func__, bearer_lid, call_id);
    AOB_SINGLE_CALL_INFO_T *call_info = bt_svc_lea_uc_client_get_call_info_by_bearer_lid(bearer_lid, call_id);

    if (!call_info)
    {
        LOG_E("NULL pointer in %s", __func__);
        return;
    }
    else
    {
        uint8_t bearer_lid = call_info->bearer_lid;
        memset(call_info, 0 , sizeof(AOB_SINGLE_CALL_INFO_T));
        call_info->state = AOB_CALL_STATE_IDLE;
        call_info->bearer_lid = bearer_lid;
    }
}


AOB_SINGLE_CALL_INFO_T *bt_svc_lea_uc_client_info_get_call_info_by_id(uint8_t bearer_lid, uint8_t call_id)
{
    return bt_svc_lea_uc_client_get_call_info_by_bearer_lid(bearer_lid, call_id);
}

bool bt_svc_lea_uc_client_is_any_device_connected(void)
{
    for (uint8_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        if ((&bts_lea_uc_cli_env->mobile_link_sm[i].connected) ==
            bts_lea_uc_cli_env->mobile_link_sm[i].super.curr)
        {
            return true;
        }
    }

    return false;
}

bool bt_svc_lea_uc_client_check_device_connected(uint8_t *p_addr)
{
    bool ret = false;

    for (uint8_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        if (((&bts_lea_uc_cli_env->mobile_link_sm[i].connected) ==
            bts_lea_uc_cli_env->mobile_link_sm[i].super.curr) &&
            (!memcmp(bts_lea_uc_cli_env->mobile_link_sm[i].address.addr, p_addr, BLE_ADDR_SIZE)))
        {
            ret = true;
            break;
        }
    }
    return ret;
}

int bt_svc_lea_uc_client_start_connecting(ble_bdaddr_t *addr, uint32_t timeout_ms)
{
    bt_svc_lea_uc_client_conn_stm_t* conn_stm = NULL;

    conn_stm = bt_svc_lea_uc_client_find_sm_by_state(BLE_MOBILE_CONN_RECONNECTING);
    if (conn_stm)
    {
        LOG_W("Busy connecting dev:");
        DUMP8_W(addr->addr, sizeof(addr->addr));
        DUMP8_W(conn_stm->address.addr, sizeof(conn_stm->address.addr));
        return BT_SVC_ERROR_BUSY;
    }

    conn_stm = bt_svc_lea_uc_client_find_sm_by_address(addr);
    if (conn_stm)
    {
        LOG_W("Already connecting dev: state=%d",
            bt_svc_lea_uc_client_conn_get_connection_state(conn_stm));
        DUMP8_W(conn_stm->address.addr, sizeof(conn_stm->address.addr));
        return BT_SVC_ERROR_BUSY;
    }

    conn_stm = bt_svc_lea_uc_client_find_sm_by_state(BLE_MOBILE_CONN_IDLE);
    if(conn_stm)
    {
        conn_stm->timeout_ms = timeout_ms;
        memcpy((uint8_t*)&conn_stm->address, (uint8_t*)addr, sizeof(ble_bdaddr_t));
        bt_svc_lea_uc_client_conn_link_send_message(conn_stm, REQ_BLE_RECONNECT, 0, 0);
    }
    else
    {
        LOG_W("already connecting/reach the max number");
        DUMP8_W(addr->addr, sizeof(addr->addr));
        return BT_SVC_ERROR_INS_RESOURCES;
    }

    return BT_SVC_ERROR_NO;
}

int bt_svc_lea_uc_client_cancel_connecting(void)
{
    bt_svc_lea_uc_client_conn_stm_t* conn_stm = NULL;

    conn_stm = bt_svc_lea_uc_client_find_sm_by_state(BLE_MOBILE_CONN_RECONNECTING);
    if (!conn_stm)
    {
        LOG_W("not device connecting");
        return BT_SVC_ERROR_OPER_PRO;
    }

    bt_svc_lea_uc_client_conn_link_send_message(conn_stm, REQ_BLE_CANCEL, 0, 0);

    return BT_SVC_ERROR_NO;
}

void bt_svc_lea_uc_client_disconnecting(ble_bdaddr_t *addr)
{
    bt_svc_lea_uc_client_conn_stm_t* bt_svc_lea_uc_client_link_ptr = NULL;

    bt_svc_lea_uc_client_link_ptr = bt_svc_lea_uc_client_find_sm_by_address(addr);
    if(bt_svc_lea_uc_client_link_ptr) {
        bt_svc_lea_uc_client_conn_link_send_message(bt_svc_lea_uc_client_link_ptr,
            REQ_BLE_DISCONNECT, 0, 0);
    }
}

void bt_svc_lea_uc_cli_conn_send_event(ble_bdaddr_t* bdaddr, BLE_MOBILE_CONNECT_EVENT event,uint32_t param0,uint32_t param1)
{
    bt_svc_lea_uc_client_conn_stm_t* p_conn_stm = NULL;

    if (event == EVT_BLE_RECONNECT_FAILED)
    {
        p_conn_stm = bt_svc_lea_uc_client_find_sm_by_state(BLE_MOBILE_CONN_RECONNECTING);
    }
    else if (event == EVT_BLE_CONNECTED)
    {
         p_conn_stm = bt_svc_lea_uc_client_find_sm_by_address(bdaddr);
        if (p_conn_stm == NULL)
        {
            p_conn_stm = bt_svc_lea_uc_client_find_sm_by_state(BLE_MOBILE_CONN_IDLE);
            if (p_conn_stm == NULL) {
                bes_ble_gap_start_disconnect(param0);
                LOG_W("MALLOC MOBILE SM FAILED, PLEASE CHECK");
            }
            p_conn_stm->address = *bdaddr;
            p_conn_stm->conidx  = param0;
        }
    }
    else
    {
        if (bdaddr)
        {
            p_conn_stm = bt_svc_lea_uc_client_find_sm_by_address((ble_bdaddr_t*)bdaddr);
        }
    }

    if (p_conn_stm) {
        bt_svc_lea_uc_client_conn_link_send_message(p_conn_stm, event, param0, param1);
    } else {
        LOG_W("warning,can't find device by addr,evt;0x%x",event);
    }
}

uint8_t* bt_svc_lea_uc_client_connecting_dev(void)
{
    bt_svc_lea_uc_client_conn_stm_t* p_conn_stm = NULL;

    p_conn_stm = bt_svc_lea_uc_client_find_sm_by_state(BLE_MOBILE_CONN_RECONNECTING);

    return p_conn_stm? p_conn_stm->address.addr : NULL;
}

void bt_svc_lea_uc_client_connect_failed(bool is_failed)
{
    if (!bts_lea_uc_cli_env)
    {
        return;
    }

    bts_lea_uc_cli_env->conn_dev_failed = is_failed;
}

bool bt_svc_lea_uc_client_is_connect_failed(void)
{
    if (!bts_lea_uc_cli_env)
    {
        return false;
    }

    return bts_lea_uc_cli_env->conn_dev_failed;
}

bool bt_svc_lea_uc_client_conn_next_paired_dev(ble_bdaddr_t *bdaddr)
{
    uint8_t connected_num = bes_ble_gap_connection_count();
    BleDevicePairingInfo nvBleInfo;
    bt_svc_lea_uc_client_conn_stm_t *p_iter = NULL;
    uint8_t pairedDevListNum = nv_record_get_paired_ble_dev_info_list_num();

    if (BLE_AUDIO_CONNECTION_CNT == connected_num)
    {
        LOG_I("Reach max number of connect");
        return true;
    }

    for (uint32_t index = 0; index < pairedDevListNum; index++)
    {
        if (nv_record_get_ble_pairing_info_through_list_index(index, &nvBleInfo))
        {
            // sanity check: zero address or already connected
            uint8_t addr_empty[BTIF_BD_ADDR_SIZE] = {0};
            if (!memcmp(nvBleInfo.peer_addr.addr, addr_empty, sizeof(addr_empty)))
            {
                continue;
            }

            // look up or make STM
            p_iter = bt_svc_lea_uc_client_find_sm_by_address((ble_bdaddr_t *)&nvBleInfo.peer_addr);
            if (!p_iter)
            {
                p_iter = bt_svc_lea_uc_client_find_sm_by_state(BLE_MOBILE_CONN_IDLE);
                if(!p_iter)
                {
                    LOG_I("already connecting/reach the max number");
                }
                else
                {
                    memcpy((uint8_t*)&p_iter->address, (uint8_t*)&nvBleInfo.peer_addr, sizeof(ble_bdaddr_t));
                    bt_svc_lea_uc_client_conn_link_send_message(p_iter, REQ_BLE_RECONNECT, 0, 0);
                }
                return true;
            }
            else
            {
                if (BLE_MOBILE_CONN_IDLE == bt_svc_lea_uc_client_conn_get_connection_state(p_iter))
                {
                    bt_svc_lea_uc_cli_conn_send_event((ble_bdaddr_t *)&nvBleInfo.peer_addr, 
                        REQ_BLE_RECONNECT, 0, 0);
                    return true;
                }
            }
        }
    }

    if (pairedDevListNum > connected_num)
    {
        LOG_I("connected_num %d < listnum %d", connected_num, pairedDevListNum);
        return false;
    }
    return true;
}

 void bt_svc_lea_uc_client_start_connect(void)
{
    LOG_I("%s", __func__);
    bes_ble_bap_set_activity_type(GAF_BAP_ACT_TYPE_CIS_AUDIO);
    ble_bdaddr_t ble_connect_addr;

    uint8_t *ble_addr = nvrecord_find_arbitrary_peer_ble_device_address();
    if (ble_addr == NULL) {
        LOG_I("%s, can not find paired dev in nv", __func__);
        return;
    }

    ble_connect_addr.addr_type = BES_GAP_STATIC_ADDR;
    memcpy(ble_connect_addr.addr, (uint8_t *)ble_addr, BTIF_BD_ADDR_SIZE);
    bt_svc_lea_uc_client_start_connecting(&ble_connect_addr, 0);
}

uint8_t bt_svc_lea_uc_client_discovery_modify_interval(uint8_t con_lid, DISCOVER_OPERATE operate, DISCOVER_SERVICE service)
{
    static uint8_t disc_used_flg = 0;
    uint32_t lock = 0;

    LOG_I("[%s][%d]: con=%d, opr=%d, svc%d, flag=%d", __FUNCTION__, __LINE__, con_lid,
                                                        operate, service, disc_used_flg);

    if((operate == DISCOVER_START) && (!disc_used_flg)){
        bt_svc_lea_uc_server_connection_interval_mgr(con_lid, LEA_CI_MODE_SVC_DISC_START);
    }

    lock = int_lock();
    switch(operate){
        case DISCOVER_START:
            disc_used_flg |= (1 << service);
            break;
        case DISCOVER_COMPLEPE:
            disc_used_flg &= ~(1 << service);
            break;
        default:
            break;
    }
    int_unlock(lock);

    if((operate == DISCOVER_COMPLEPE) && (!disc_used_flg)){
        bt_svc_lea_uc_server_connection_interval_mgr(con_lid, LEA_CI_MODE_ISO_DATA_ACT);
    }

    return 0;
}

#if (DSA_LE_SUPPORT)
void bt_svc_lea_uc_cli_cig_update_config()
{
    bt_svc_lea_uc_cli_output_param_t* output_param = NULL;

    output_param = &bts_lea_uc_cli_env->open_param.output_param;

    LOG_I("%s cig num %d", __func__, output_param->cig_count);

    // Set cig and cis parameter
    for (int i = 0; i < output_param->cig_count; i++)
    {
        bes_ble_bap_ascc_link_create_group_req(i);
    }
}
#endif /* DSA_LE_SUPPORT */

void bt_svc_lea_uc_cli_cig_param_config()
{
    bt_svc_lea_uc_cli_output_param_t* output_param = NULL;
    AOB_BAP_CIG_PARAM_T cig_param;
    AOB_BAP_CIS_CFG_T cis_param[BTS_LEA_UC_CLI_CIS_MAX] = {0};

    output_param = &bts_lea_uc_cli_env->open_param.output_param;

    // Set cig and cis parameter
    for (int i = 0; i < output_param->cig_count; i++)
    {
        cig_param.sdu_intv_c2p_us = output_param->cig_param[i].sdu_interval_us;
        cig_param.sdu_intv_p2c_us = output_param->cig_param[i].sdu_interval_us;
        cig_param.iso_interval_1_25ms= output_param->cig_param[i].iso_interval_us/1250;
        cig_param.ft_c2p = output_param->cig_param[i].ft;
        cig_param.ft_p2c = output_param->cig_param[i].ft;

        for (int j = 0; j < output_param->cig_param[i].cis_count; j++)
        {
            cig_param.bn_c2p = output_param->cig_param[i].cis_param[j].bn;
            cig_param.bn_p2c = output_param->cig_param[i].cis_param[j].bn;
            cig_param.nse    = output_param->cig_param[i].cis_param[j].nse;

            cis_param[j].cis_id           = j;
            cis_param[j].test_nse         = output_param->cig_param[i].cis_param[j].nse;
            cis_param[j].max_sdu_c2p      = output_param->cig_param[i].cis_param[j].sdu_max_tx;
            cis_param[j].max_sdu_p2c      = output_param->cig_param[i].cis_param[j].sdu_max_rx;
            cis_param[j].test_max_pdu_c2p = output_param->cig_param[i].cis_param[j].pdu_max_tx;
            cis_param[j].test_max_pdu_p2c = output_param->cig_param[i].cis_param[j].pdu_max_rx;
            cis_param[j].phy_bits_c2p     = output_param->cig_param[i].cis_param[j].phy;
            cis_param[j].phy_bits_p2c     = output_param->cig_param[i].cis_param[j].phy;
            cis_param[j].test_bn_c2p      = cis_param[j].test_max_pdu_c2p ? output_param->cig_param[i].cis_param[j].bn : 0;
            cis_param[j].test_bn_p2c      = cis_param[j].test_max_pdu_p2c ? output_param->cig_param[i].cis_param[j].bn : 0;

            // For stereo over one cis or mono cis, if upper forgot to fill this param
            if (cis_param[j].max_sdu_c2p == 0)
            {
                cis_param[j].max_sdu_c2p = cis_param[j].test_max_pdu_c2p;
            }

            // For stereo over one cis or mono cis, if upper forgot to fill this param
            if (cis_param[j].max_sdu_p2c == 0)
            {
                cis_param[j].max_sdu_p2c = cis_param[j].test_max_pdu_p2c;
            }

            if (output_param->cig_param[i].cis_param[j].phy & (APP_PHY_HDT_BIT | APP_PHY_HDTP_BIT))
            {
                cis_param[j].hdt_rates_bf_c2p           = output_param->cig_param[i].cis_param[j].hdt_rates_bf;
                cis_param[j].hdt_rates_bf_p2c           = output_param->cig_param[i].cis_param[j].hdt_rates_bf;
                cis_param[j].hdt_mic_length             = output_param->cig_param[i].cis_param[j].hdt_mic_length;
                cis_param[j].hdt_pkt_fmt                = output_param->cig_param[i].cis_param[j].hdt_pkt_fmt;
                cis_param[j].hdt_pld_window_size_c2p    = output_param->cig_param[i].cis_param[j].hdt_pld_window_size;
                cis_param[j].hdt_pld_window_size_p2c    = output_param->cig_param[i].cis_param[j].hdt_pld_window_size;
                memcpy(cis_param[j].bands, output_param->cig_param[i].cis_param[j].bands, sizeof(cis_param[j].bands));
                aob_media_mobile_set_pref_phy_rate((__builtin_ctz(output_param->cig_param[i].cis_param[j].phy) + 1),
                                                   output_param->cig_param[i].cis_param[j].hdt_rates_bf, 0);
            }

            LOG_I("Update USB AUDIO CIS param: %d", cis_param[j].cis_id);
            LOG_I("nse %d", cis_param[j].test_nse);
            LOG_I("max_sdu_c2p %d", cis_param[j].max_sdu_c2p);
            LOG_I("max_sdu_p2c %d", cis_param[j].max_sdu_p2c);
            LOG_I("phy %d", cis_param[j].phy_bits_c2p);
            LOG_I("bn %d", cis_param[j].test_bn_c2p);
        }

        LOG_I("Update USB AUDIO CIG param:");
        LOG_I("m2s_bn %d", cig_param.bn_c2p);
        LOG_I("m2s_nse %d", cig_param.nse);
        LOG_I("m2s_ft %d", cig_param.ft_c2p);
        LOG_I("s2m_bn %d", cig_param.bn_p2c);
        LOG_I("s2m_ft %d", cig_param.ft_p2c);
        LOG_I("iso_interval %d", cig_param.iso_interval_1_25ms);

        bes_ble_bap_ascc_prepare_cig_parameter(i, &cig_param,
            output_param->cig_param[i].cis_count, cis_param);

#if (DSA_LE_SUPPORT)
        /// TODO: Just test param
        cig_param.ft_c2p += 2;
        cig_param.ft_p2c += 2;

        bes_ble_bap_ascc_prepare_cig_update_cfg(i, &cig_param,
            output_param->cig_param[i].cis_count, cis_param);
#endif /* DSA_LE_SUPPORT */

    }

    // Set BTC parameter
#ifdef GAF_OFFLOAD_ENABLE
    //1.25ms = 4 slot
    bt_drv_reg_op_multi_cis_sch_plan_setting(1,
        (output_param->cig_param[0].sdu_interval_us/1250) * 4);
#endif
}

void bt_svc_lea_uc_cli_stream_vol_set(uint8_t direction, uint32_t vol)
{
    for (uint32_t i = 0; i < BLE_AUDIO_CONNECTION_CNT; i++)
    {
        if (direction == BTS_LEA_UC_DIRECTION_TX)
        {
            bes_ble_arc_mobile_set_abs_vol(i, vol);
        }
    }
}

void bt_svc_lea_uc_cli_conn_report(uint8_t conn_idx, uint8_t direction)
{
    bt_svc_lea_uc_client_conn_stm_t* conn_stm = NULL;
    bt_svc_lea_uc_cli_event_t event_report = {0};

    conn_stm = bt_svc_lea_uc_client_find_sm_by_conidx(conn_idx);
    if (!conn_stm)
    {
        return;
    }

    if (BTS_BT_UC_CLI_GET_BIT(conn_stm->conn_dir_bf, APP_GAF_DIRECTION_SINK) &&
        BTS_BT_UC_CLI_GET_BIT(conn_stm->conn_dir_bf, APP_GAF_DIRECTION_SRC))
    {
        return;
    }
    BTS_BT_UC_CLI_SET_BIT(conn_stm->conn_dir_bf, 1, direction);

    if (BTS_BT_UC_CLI_GET_BIT(conn_stm->conn_dir_bf, APP_GAF_DIRECTION_SINK) &&
        BTS_BT_UC_CLI_GET_BIT(conn_stm->conn_dir_bf, APP_GAF_DIRECTION_SRC))
    {
        event_report.event_type = BTS_LEA_UC_CLI_EVENT_ACL_CONN;
        event_report.param.conn.con_idx = conn_idx;
        memcpy(&event_report.param.conn.addr, conn_stm->address.addr, 6);
        bt_svc_lea_uc_cli_event_report(&event_report);
    }
}

bt_svc_lea_uc_cli_input_param_t* bts_lea_uc_cli_get_input_param(void)
{
    return &bts_lea_uc_cli_env->open_param.input_param;
}

int bt_svc_lea_uc_cli_stream_start(uint8_t direction, bt_svc_lea_uc_cli_stream_start_t*param)
{
    uint8_t conn_dev_num=0;
    uint8_t new_stream = 0;
    bt_svc_lea_uc_client_conn_state conn_state;
    bt_svc_lea_uc_client_conn_stm_t* conn_stm = NULL;

    if (!(bts_lea_uc_cli_env->stream_start ^ direction))
    {
        LOG_I("[%s][%d]: stream_start = %d", __FUNCTION__, __LINE__, bts_lea_uc_cli_env->stream_start);
        return BT_SVC_ERROR_STATE;
    }

    for(int idx = 0;idx < BLE_AUDIO_CONNECTION_CNT;idx++)
    {
        conn_state = bt_svc_lea_uc_client_conn_get_connection_state(&bts_lea_uc_cli_env->mobile_link_sm[idx]);
        if (conn_state != BLE_MOBILE_CONN_CONNECTED)
        {
            continue;
        }
        conn_dev_num++;
    }

    if (!conn_dev_num)
    {
        LOG_I("[%s][%d]: conn_dev=%d", __FUNCTION__, __LINE__, conn_dev_num);
        return BT_SVC_ERROR_OPER_PRO;
    }

    new_stream = (~bts_lea_uc_cli_env->stream_start) & direction;
    //ASE state set
    for(int idx = 0;idx < AOB_COMMON_MOBILE_CONNECTION_MAX;idx++)
    {
        conn_stm = &bts_lea_uc_cli_env->mobile_link_sm[idx];
        conn_state = bt_svc_lea_uc_client_conn_get_connection_state(conn_stm);
        if (conn_state != BLE_MOBILE_CONN_CONNECTED)
        {
            continue;
        }

        if (BTS_BT_UC_CLI_GET_BIT(new_stream, BTS_LEA_UC_DIRECTION_TX))
        {
            BTS_BT_UC_CLI_SET_BIT(bts_lea_uc_cli_env->stream_start, 1, BTS_LEA_UC_DIRECTION_TX);

            if (BTS_BT_UC_CLI_GET_BIT(conn_stm->direction_allow, BTS_LEA_UC_DIRECTION_TX))
            {
                bt_svc_lea_uc_client_ase_stream_start(conn_stm->conidx,
                    APP_GAF_DIRECTION_SINK, NULL);
            }
        }

        if (BTS_BT_UC_CLI_GET_BIT(new_stream, BTS_LEA_UC_DIRECTION_RX))
        {
            BTS_BT_UC_CLI_SET_BIT(bts_lea_uc_cli_env->stream_start, 1, BTS_LEA_UC_DIRECTION_RX);

            if (BTS_BT_UC_CLI_GET_BIT(conn_stm->direction_allow, BTS_LEA_UC_DIRECTION_RX))
            {
                bt_svc_lea_uc_client_ase_stream_start(conn_stm->conidx,
                    APP_GAF_DIRECTION_SRC, NULL);
            }
        }
    }

    return BT_SVC_ERROR_NO;
}

int bt_svc_lea_uc_cli_stream_stop(uint8_t direction)
{
    uint8_t ase_lid = INVALID_LID;
    uint8_t conn_dev_num=0;
    bt_svc_lea_uc_client_conn_state conn_state;

    for(int idx = 0;idx < BLE_AUDIO_CONNECTION_CNT;idx++)
    {
        conn_state = bt_svc_lea_uc_client_conn_get_connection_state(&bts_lea_uc_cli_env->mobile_link_sm[idx]);
        if (conn_state == BLE_MOBILE_CONN_CONNECTED)
        {
            conn_dev_num++;
        }
    }

    if (!conn_dev_num)
    {
        LOG_I("[%s][%d]: conn_dev=%d", __FUNCTION__, __LINE__, conn_dev_num);
        return BT_SVC_ERROR_ALREADY;
    }

    if (!(bts_lea_uc_cli_env->stream_start & direction))
    {
        LOG_I("[%s][%d]: stream_start = %d, %d", __FUNCTION__, __LINE__,
            bts_lea_uc_cli_env->stream_start, direction);
        return BT_SVC_ERROR_STATE;
    }

    if (BTS_BT_UC_CLI_GET_BIT(bts_lea_uc_cli_env->stream_start & direction, BTS_LEA_UC_DIRECTION_TX))
    {
        for (uint32_t i = 0; i < BLE_AUDIO_CONNECTION_CNT; i++)
        {
            ase_lid = app_bap_uc_cli_get_ase_lid(i, APP_GAF_BAP_UC_ASE_STATE_STREAMING, APP_GAF_DIRECTION_SINK);
            if (ase_lid != INVALID_LID)
            {
                bt_svc_lea_uc_client_ase_stm_send_msg(ase_lid, LEA_REQ_ASE_DISABLE, (uint32_t)ase_lid, 0);
                if (bts_lea_uc_cli_env->open_param.input_param.tx_rx_integrated)
                {
                    bt_svc_lea_uc_client_ase_stm_send_msg(ase_lid, LEA_REQ_ASE_RELEASE, (uint32_t)ase_lid, 0);
                }
            }
        }

        BTS_BT_UC_CLI_SET_BIT(bts_lea_uc_cli_env->stream_start, 0, BTS_LEA_UC_DIRECTION_TX);
    }

    if (BTS_BT_UC_CLI_GET_BIT(bts_lea_uc_cli_env->stream_start & direction, BTS_LEA_UC_DIRECTION_RX))
    {
        for (uint32_t i = 0; i < BLE_AUDIO_CONNECTION_CNT; i++)
        {
            ase_lid = app_bap_uc_cli_get_ase_lid(i, APP_GAF_BAP_UC_ASE_STATE_STREAMING, APP_GAF_DIRECTION_SRC);
            if (ase_lid != INVALID_LID)
            {
                bt_svc_lea_uc_client_ase_stm_send_msg(ase_lid, LEA_REQ_ASE_DISABLE, (uint32_t)ase_lid, 0);
                if (bts_lea_uc_cli_env->open_param.input_param.tx_rx_integrated)
                {
                    bt_svc_lea_uc_client_ase_stm_send_msg(ase_lid, LEA_REQ_ASE_RELEASE, (uint32_t)ase_lid, 0);
                }
            }
        }

        BTS_BT_UC_CLI_SET_BIT(bts_lea_uc_cli_env->stream_start, 0, BTS_LEA_UC_DIRECTION_RX);
    }

    return BT_SVC_ERROR_NO;
}

void bt_svc_lea_uc_cli_event_report(bt_svc_lea_uc_cli_event_t* event)
{
    uint8_t stream_cmp = 0;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, event->event_type);

    do
    {
        if (event->event_type == BTS_LEA_UC_CLI_EVENT_STREAM_START)
        {
            stream_cmp = bt_svc_lea_uc_cli_stream_all_cmp(true);
            LOG_I("[%s][%d]: %d, %d", __FUNCTION__, __LINE__, event->event_type, stream_cmp);
            if (!stream_cmp)
            {
                break;
            }

            bts_lea_uc_cli_env->input_func.stream_output_change(true);
        }
        else if (event->event_type == BTS_LEA_UC_CLI_EVENT_STREAM_STOP)
        {
            stream_cmp = bt_svc_lea_uc_cli_stream_all_cmp(false);
            LOG_I("[%s][%d]: %d, %d", __FUNCTION__, __LINE__, event->event_type, stream_cmp);
            if (!stream_cmp)
            {
                break;
            }

            if (event->param.stream_stop.direction == APP_GAF_DIRECTION_SINK)
            {
                BTS_BT_UC_CLI_SET_BIT(bts_lea_uc_cli_env->stream_start, 0, BTS_LEA_UC_DIRECTION_TX);
            }
            else if (event->param.stream_stop.direction == APP_GAF_DIRECTION_SRC)
            {
                BTS_BT_UC_CLI_SET_BIT(bts_lea_uc_cli_env->stream_start, 0, BTS_LEA_UC_DIRECTION_RX);
            }
            else
            {
                LOG_W("[%s][%d]: %d", __FUNCTION__, __LINE__, event->param.stream_stop.direction);
                return;
            }

            bts_lea_uc_cli_env->input_func.stream_output_change(false);
        }
    } while (0);

    if (bts_lea_uc_cli_env->open_param.event_callback)
    {
        bts_lea_uc_cli_env->open_param.event_callback(event);
    }
}

static void bt_svc_lea_uc_client_discovery(uint8_t con_lid)
{
    gaf_bap_activity_type_e type = bes_ble_bap_get_actv_type();

    /*
    * Macro AOB_MOBILE_ENABLED is not well isolated, so this judgment is needed
    */
    if (bt_svc_lea_uc_server_is_ux_mobile())
    {
        if (type == GAF_BAP_ACT_TYPE_CIS_AUDIO)
        {
#if !defined(WIRELESS_MIC_RX)
            bes_ble_start_gaf_discovery(con_lid);
#endif
        }
        else if (type == GAF_BAP_ACT_TYPE_BIS_SHARE)
        {
            bes_ble_bap_start_discovery(con_lid);
        }
    }
}

void bt_svc_lea_uc_client_start_ble_audio(uint8_t con_lid)
{
    if (bts_lea_uc_cli_env != NULL &&
            bts_lea_uc_cli_env->open_param.manual_discovery == true)
    {
        LOG_I("[%s][%d]: manually %d", __FUNCTION__, __LINE__, con_lid);
        return;
    }

    bt_svc_lea_uc_client_discovery(con_lid);
}

int bts_lea_uc_cli_stream(bool operate, bts_lea_uc_cli_stream_start_t* param)
{
    uint8_t cis_id;
    uint8_t idle_cis_id = INVALID_LID;
    uint8_t ret = BT_SVC_ERROR_NO;
    uint8_t operate_bf = 0;
    bt_svc_lea_uc_client_conn_stm_t* conn_dev = NULL;
    ble_bdaddr_t dev_addr = {{0}, 0};
    bt_svc_lea_uc_cli_audio_param_t* input_playback_param = NULL;
    bt_svc_lea_uc_cli_audio_param_t* input_capture_param = NULL;
    LEA_ASE_STM_CFG_INFO_T rx_ase_param = {0};
    LEA_ASE_STM_CFG_INFO_T tx_ase_param = {0};
    LEA_ASE_STM_CFG_INFO_T *rx_ase = NULL;
    LEA_ASE_STM_CFG_INFO_T *tx_ase = NULL;
    gaf_mobile_audio_param_t gaf_param = {0};
    AOB_BAP_CFG_T *p_cc = NULL;
    bt_svc_lea_uc_cli_output_param_t* output_param = NULL;

    if (!bts_lea_uc_cli_env)
    {
        LOG_W("[%s][%d]: Start!", __func__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    memcpy(dev_addr.addr, param->addr, 6);
    conn_dev = bt_svc_lea_uc_client_find_sm_by_address(&dev_addr);
    if (!conn_dev)
    {
        LOG_W("[%s][%d]: not find dev, %x:%x:%x:%x:%x:%x, %d",
            __func__, __LINE__, param->addr[0],  param->addr[1],
            param->addr[2], param->addr[3], param->addr[4], param->addr[5], operate);
        //may before close acl,if stop also need ntf input src
        if (operate == false && bts_lea_uc_cli_env->input_func.stream_set)
        {
            ret = bts_lea_uc_cli_env->input_func.stream_set(operate, param->source, param->sink);
        }
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    // Set cis_id
    for (cis_id = 0; cis_id < BTS_LEA_UC_CLI_CIS_MAX; cis_id++)
    {
        if ((idle_cis_id == INVALID_LID) &&
            (bts_lea_uc_cli_env->cig_cis_id[param->cig_id][cis_id] == INVALID_LID))
        {
            idle_cis_id = cis_id;
        }

        if (bts_lea_uc_cli_env->cig_cis_id[param->cig_id][cis_id] == conn_dev->conidx)
        {
            break;
        }
    }

    if (cis_id == BTS_LEA_UC_CLI_CIS_MAX)
    {
        cis_id = idle_cis_id;
        bts_lea_uc_cli_env->cig_cis_id[param->cig_id][cis_id] = conn_dev->conidx;
    }

    // Set ASE codec parameter
    bts_lea_uc_cli_env->input_func.stream_param_get(&input_playback_param , &input_capture_param);

    output_param = &bts_lea_uc_cli_env->open_param.output_param;

    tx_ase_param.cig_lid      = param->cig_id;
    tx_ase_param.cis_lid      = cis_id;
    tx_ase_param.direction    = BES_BLE_GAF_DIRECTION_SINK;
    tx_ase_param.context_type = BES_BLE_GAF_CONTEXT_TYPE_MEDIA_BIT;
    tx_ase_param.codec_id     = *(AOB_CODEC_ID_T *)(output_param->codec_id);

    rx_ase_param.cig_lid      = param->cig_id;
    rx_ase_param.cis_lid      = cis_id;
    rx_ase_param.direction    = BES_BLE_GAF_DIRECTION_SRC;
    rx_ase_param.context_type = BES_BLE_GAF_CONTEXT_TYPE_LIVE_BIT;
    rx_ase_param.codec_id     = tx_ase_param.codec_id;

    if (param->source)
    {
        tx_ase = &tx_ase_param;
        p_cc = &tx_ase_param.codec_cfg;

        memset(p_cc, 0, sizeof(*p_cc));

        p_cc->param.sampling_freq = app_bap_get_sample_type(input_playback_param->sample_rate);
        p_cc->param.frame_octet   = output_param->cig_param[param->cig_id].cis_param[0].sdu_max_tx;
        p_cc->param.frames_sdu    = 0x01;
        p_cc->param.frame_dur     = app_bap_frame_dur_us_to_frame_dur_enum(
                                    output_param->cig_param[param->cig_id].sdu_interval_us / p_cc->param.frames_sdu);

        // Stereo over one cis
        if (input_playback_param->ch_num > 1 && output_param->cig_param[param->cig_id].cis_count == 1)
        {
            p_cc->param.frame_octet = output_param->cig_param[param->cig_id].cis_param[0].sdu_max_tx / 2;
            p_cc->param.location_bf = 0x03;
        }

        LOG_I("SRC:IN CH %d, SDU %d", input_playback_param->ch_num, output_param->cig_param[param->cig_id].cis_param[0].sdu_max_tx);

        BTS_BT_UC_CLI_SET_BIT(conn_dev->direction_allow, operate, BTS_LEA_UC_DIRECTION_TX);
    }

    if (param->sink)
    {
        rx_ase = &rx_ase_param;
        p_cc = &rx_ase_param.codec_cfg;

        memset(p_cc, 0, sizeof(*p_cc));

        p_cc->param.sampling_freq = app_bap_get_sample_type(input_capture_param->sample_rate);
        p_cc->param.frame_octet   = output_param->cig_param[param->cig_id].cis_param[0].sdu_max_rx;
        p_cc->param.frames_sdu    = 0x01;
        p_cc->param.frame_dur     = app_bap_frame_dur_us_to_frame_dur_enum(
                                    output_param->cig_param[param->cig_id].sdu_interval_us / p_cc->param.frames_sdu);

        // Stereo over one cis
        if (input_capture_param->ch_num > 1 && output_param->cig_param[param->cig_id].cis_count == 1)
        {
            p_cc->param.frame_octet = output_param->cig_param[param->cig_id].cis_param[0].sdu_max_rx / 2;
            p_cc->param.location_bf = 0x03;
        }

        LOG_I("SNK:IN CH %d, SDU %d", input_capture_param->ch_num, output_param->cig_param[param->cig_id].cis_param[0].sdu_max_rx);

        BTS_BT_UC_CLI_SET_BIT(conn_dev->direction_allow, operate, BTS_LEA_UC_DIRECTION_RX);
    }

    // Input playback exist, but out tx ase is NULL, should be set
    if (input_playback_param->ch_num != 0 && tx_ase == NULL)
    {
        LOG_I("SRC:IN CH %d, but TX ASE == NULL, align to RX", input_playback_param->ch_num);
        tx_ase = rx_ase;
    }

    // Input capture exist, but out tx ase is NULL, should be set
    if (input_capture_param->ch_num != 0 && rx_ase == NULL)
    {
        LOG_I("SNK:IN CH %d, but RX ASE == NULL, align to TX", input_capture_param->ch_num);
        rx_ase = tx_ase;
    }

#if (DSA_LE_SUPPORT)
    bt_svc_lea_uc_cli_cig_update_config();
#endif /* DSA_LE_SUPPORT */

    bt_svc_lea_uc_client_set_ase_info(conn_dev->conidx, rx_ase, tx_ase);

    // set gaf audio param
    gaf_param.stream_type = 0;
    gaf_param.audio_path  = bts_lea_uc_cli_env->input_type;
    if (input_capture_param)
    {
        gaf_param.play_sample_rate = input_capture_param->sample_rate;
        gaf_param.play_frame_size  = input_capture_param->frame_size;
        gaf_param.play_ch_num      = input_capture_param->ch_num;
        gaf_param.play_bits        = input_capture_param->bits_byte*8;
    }

    if (input_playback_param)
    {
        gaf_param.cap_sample_rate = input_playback_param->sample_rate;
        gaf_param.cap_frame_size  = input_playback_param->frame_size;
        gaf_param.cap_ch_num      = input_playback_param->ch_num;
        gaf_param.cap_bits        = input_playback_param->bits_byte*8;
    }

    gaf_mobile_audio_param_set(&gaf_param);

    if (param->sink && BTS_BT_UC_CLI_GET_BIT(bts_lea_uc_cli_env->stream_start, BTS_LEA_UC_DIRECTION_RX))
    {
        bt_svc_lea_uc_client_ase_stream_start(conn_dev->conidx,
            APP_GAF_DIRECTION_SRC, NULL);
        return BT_SVC_ERROR_NO;
    }

    if (param->source && BTS_BT_UC_CLI_GET_BIT(bts_lea_uc_cli_env->stream_start, BTS_LEA_UC_DIRECTION_TX))
    {
        bt_svc_lea_uc_client_ase_stream_start(conn_dev->conidx,
            APP_GAF_DIRECTION_SINK, NULL);
        return BT_SVC_ERROR_NO;
    }

    if (bts_lea_uc_cli_env->input_func.stream_set)
    {
        if (operate)
        {
            BTS_BT_UC_CLI_SET_BIT(operate_bf, operate, BTS_LEA_UC_CLI_OPERATE_STATE_BIT);
            if (param->force)
            {
                BTS_BT_UC_CLI_SET_BIT(operate_bf, 1, BTS_LEA_UC_CLI_OPERATE_FORCE_BIT);
            }
        }

        ret = bts_lea_uc_cli_env->input_func.stream_set(operate_bf, param->source, param->sink);
    }
    else
    {
        ret = BT_SVC_ERROR_UNSUPPORT;
    }

    return ret;
}

int bts_lea_uc_cli_open(bt_svc_lea_uc_cli_param_t* param)
{
    int ret = BT_SVC_ERROR_NO;
    uint32_t idx;

    LOG_I("[%s][%d]: start! ", __FUNCTION__, __LINE__);
    if (bts_lea_uc_cli_env)
    {
        LOG_E("[%s][%d] opened, %p", __FUNCTION__, __LINE__, bts_lea_uc_cli_env);
        return BT_SVC_ERROR_STATE;
    }

    bts_lea_uc_cli_env = (bts_lea_uc_client_env_t*)bt_svc_base_buf_malloc(sizeof(bts_lea_uc_client_env_t));
    if (!bts_lea_uc_cli_env)
    {
        LOG_E("[%s][%d]:malloc fail", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_INS_RESOURCES;
    }
    memset(bts_lea_uc_cli_env, 0, sizeof(bts_lea_uc_client_env_t));
    memset(&bts_lea_uc_cli_env->cig_cis_id, INVALID_LID,
        sizeof(bts_lea_uc_cli_env->cig_cis_id));

    // Set local role
    bt_svc_lea_uc_server_set_tws_nv_role(BLE_AUDIO_MOBILE);
    bt_svc_lea_uc_server_update_tws_current_role(BLE_AUDIO_MOBILE);

    // BT stack init
    aob_gaf_mobile_init();

    // Connect device information init
    for(idx = 0;idx < AOB_COMMON_MAX_NUM_OF_MOBILE_CONNECT_TO;idx++)
    {
        bts_lea_uc_cli_env->mobile_link_sm[idx].link_id = idx;

        for (uint8_t j = 0; j < AOB_COMMON_CALL_MAX_NB_IDS; j++)
        {
            bts_lea_uc_cli_env->call_info[idx].single_call_info[j].bearer_lid = idx;
            bts_lea_uc_cli_env->call_info[idx].single_call_info[j].state = AOB_CALL_STATE_IDLE;
        }

        bt_svc_lea_uc_client_conn_sm_init(&bts_lea_uc_cli_env->mobile_link_sm[idx]);
    }

    // Media init
    gaf_mobile_audio_stream_init();

    // Save open parameter
    memcpy(&bts_lea_uc_cli_env->open_param, param, sizeof(bt_svc_lea_uc_cli_param_t));

    // Input init
    bts_lea_uc_cli_env->input_type = param->input_type;
    switch (param->input_type)
    {
        case BT_SVC_AUD_PATH_LINEIN:
        case BT_SVC_AUD_PATH_I2S:
        case BT_SVC_AUD_PATH_AMIC:
        case BT_SVC_AUD_PATH_DMIC:
        {
            ret = bts_lea_uc_cli_input_af_func_get(&bts_lea_uc_cli_env->input_func);
        } break;
        case BT_SVC_AUD_PATH_USB:
        {
            ret = bts_lea_uc_cli_input_usb_func_get(&bts_lea_uc_cli_env->input_func);
        } break;
        case BT_SVC_AUD_PATH_USER:
        {
            ret = bts_lea_uc_cli_input_user_func_get(&bts_lea_uc_cli_env->input_func);
        } break;
        default:
            LOG_E("%d", param->input_type);
            ret = BT_SVC_ERROR_UNSUPPORT;
    }
    if (ret != BT_SVC_ERROR_NO)
    {
        goto RETURN_RESULT;
    }

    if (param->input_param.tx_rx_integrated)
    {
        ret = bts_lea_uc_cli_env->input_func.open(param->input_type, BTS_LEA_UC_INPUT_MODE_TXRX_INTE);
    }
    else
    {
        ret = bts_lea_uc_cli_env->input_func.open(param->input_type, BTS_LEA_UC_INPUT_MODE_NORMAL);
    }
    if (ret != BT_SVC_ERROR_NO)
    {
        goto RETURN_RESULT;
    }

    // ASE information init
    if (param->input_param.tx_rx_integrated)
    {
        bt_svc_lea_uc_client_ase_stm_init(false);
    }
    else
    {
        bt_svc_lea_uc_client_ase_stm_init(true);
    }

    bt_svc_lea_uc_cli_cig_param_config();

    // Pairing init
    bt_svc_base_thread_run_func(bts_lea_uc_client_pairing_init,
        &param->auto_pair, sizeof(param->auto_pair));

RETURN_RESULT:
    if ((ret != BT_SVC_ERROR_NO) && (bts_lea_uc_cli_env))
    {
        bt_svc_base_buf_free(bts_lea_uc_cli_env);
        bts_lea_uc_cli_env = NULL;
    }

    LOG_I("[%s][%d]: end! ", __FUNCTION__, __LINE__);
    return ret;
}

int bts_lea_uc_cli_close(void)
{
    uint32_t idx;

    LOG_I("[%s][%d]: start! ", __FUNCTION__, __LINE__);
    if (!bts_lea_uc_cli_env)
    {
        LOG_E("[%s][%d] closed, %p", __FUNCTION__, __LINE__, bts_lea_uc_cli_env);
        return BT_SVC_ERROR_STATE;
    }

    if (bts_lea_uc_cli_env->input_func.close) {
        bts_lea_uc_cli_env->input_func.close();
    }

    bts_lea_uc_cli_scan_stop();

    for(idx = 0;idx < BLE_AUDIO_CONNECTION_CNT;idx++)
    {
        if (bts_lea_uc_cli_env->mobile_link_sm[idx].super.curr ==
            &bts_lea_uc_cli_env->mobile_link_sm[idx].connecting)
        {
            //cancel connect
        }

        if (bts_lea_uc_cli_env->mobile_link_sm[idx].super.curr ==
            &bts_lea_uc_cli_env->mobile_link_sm[idx].connected)
        {
            bt_svc_lea_uc_client_disconnecting(&bts_lea_uc_cli_env->mobile_link_sm[idx].address);
        }
    }

    bt_svc_lea_uc_client_ase_stm_deinit();

    for(idx = 0;idx < AOB_COMMON_MAX_NUM_OF_MOBILE_CONNECT_TO;idx++)
    {
        bt_svc_lea_uc_client_conn_sm_deinit(&bts_lea_uc_cli_env->mobile_link_sm[idx]);
    }

    bt_svc_base_buf_free(bts_lea_uc_cli_env);
    bts_lea_uc_cli_env = NULL;

    LOG_I("[%s][%d]: end! ", __FUNCTION__, __LINE__);
    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_reconfig(bt_svc_lea_uc_cli_input_param_t *audio_in, bt_svc_lea_uc_cli_output_param_t *cis_out)
{
    if (bts_lea_uc_cli_env == NULL || (audio_in == NULL && cis_out == NULL))
    {
        return BT_SVC_ERROR_OPER_PRO;
    }

    bt_svc_lea_uc_cli_audio_param_t* input_playback_param = NULL;
    bt_svc_lea_uc_cli_audio_param_t* input_capture_param = NULL;

    // Reconfig ASE codec parameter
    bts_lea_uc_cli_env->input_func.stream_param_get(&input_playback_param , &input_capture_param);

    if (audio_in != NULL)
    {
        if (input_playback_param != NULL)
        {
            *input_playback_param = audio_in->playback;
        }

        if (input_capture_param != NULL)
        {
            *input_capture_param = audio_in->capture;
        }
    }

    if (cis_out != NULL)
    {
        bts_lea_uc_cli_env->open_param.output_param = *cis_out;
    }

    bt_svc_lea_uc_cli_cig_param_config();

    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_discovery(const uint8_t *ble_addr)
{
    ble_bdaddr_t addr = {{0}, BLE_PEER_PUBLIC};

    if (ble_addr == NULL || bts_lea_uc_cli_env == NULL ||
            bts_lea_uc_cli_env->open_param.manual_discovery == false)
    {
        return BT_SVC_ERROR_OPER_PRO;
    }

    memcpy(addr.addr, ble_addr, sizeof(addr.addr));

    uint8_t conidx = bes_ble_get_con_id_by_addr(&addr);

    if (conidx >= BLE_CONNECTION_MAX)
    {
        addr.addr_type = BLE_PEER_RANDOM;
        conidx = bes_ble_get_con_id_by_addr(&addr);
    }

    if (conidx >= BLE_CONNECTION_MAX)
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    bt_svc_lea_uc_client_discovery(conidx);

    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_release_all_stream(void)
{
    uint8_t ase_lid = 0;
    uint8_t ase_cnt = 0;
    uint8_t ase_lid_list[APP_BAP_DFT_ASCC_NB_ASE_CFG] = {0};

    for (uint32_t i = 0; i < BLE_AUDIO_CONNECTION_CNT; i++)
    {
        ase_cnt = app_bap_uc_cli_get_ase_lid_list(i, ase_lid_list);

        if (ase_cnt == 0)
        {
            continue;
        }

        for (uint32_t j = 0; j < ase_cnt; j++)
        {
            ase_lid = ase_lid_list[j];

            if (app_bap_uc_get_ase_state_by_ase_id(ase_lid) == LEA_ASE_STATE_IDLE)
            {
                continue;
            }

            bt_svc_lea_uc_client_ase_stm_send_msg(ase_lid, LEA_REQ_ASE_RELEASE, (uint32_t)ase_lid, 0);
        }
    }

    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_read_cis_quality(const uint8_t *ble_addr, uint8_t ase_id)
{
    uint8_t ase_lid = 0;
    ble_bdaddr_t addr = {{0}, 0};

    if (bts_lea_uc_cli_env == NULL)
    {
        return BT_SVC_ERROR_OPER_PRO;
    }

    memcpy(addr.addr, ble_addr, sizeof(addr.addr));

    uint8_t conidx = bes_ble_get_con_id_by_addr(&addr);

    if (conidx >= BLE_CONNECTION_MAX)
    {
        addr.addr_type = 0x01;
        conidx = bes_ble_get_con_id_by_addr(&addr);
    }

    ase_lid = app_bap_uc_cli_get_exist_ase_lid_by_ase_instance_idx(conidx, ase_id);

    if (app_bap_uc_cli_read_cis_quality(ase_lid) != 0)
    {
        return BT_SVC_ERROR_OPER_PRO;
    }

    return BT_SVC_ERROR_NO;
}

#endif
