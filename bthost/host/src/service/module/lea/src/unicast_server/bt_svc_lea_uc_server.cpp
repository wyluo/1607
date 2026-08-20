/***************************************************************************
 *
 * @brief Bluetooth Service Low Energy Audio Unicast Server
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
#include "hal_timer.h"
#include "hal_codec.h"
#include "nvrecord_ble.h"
#include "factory_section.h"
#include "bt_drv_interface.h"

#include "bthost_logger.h"
#include "bt_service_buf.h"

#include "bluetooth_bt_api.h"
#include "bluetooth_ble_api.h"
#include "app_bt_func.h"
#include "besbt.h"

#include "gaf_media_pid.h"
#include "gaf_media_stream.h"
#include "gaf_bis_media_stream.h"

#include "ble_tws.h"

#include "aob_stream_handler.h"
#include "aob_gaf_api.h"
#include "app_bt.h"
#include "app_tws_ibrt.h"
#include "bts_core_if.h"
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "gaf_bis_media_stream.h"

#include "bes_gap_api.h"
#include "bes_aob_api.h"

#include "bt_svc_lea_uc_server_api.h"
#include "bt_svc_lea_uc_server.h"
#include "bt_svc_lea_uc_server_stm.h"
#include "bt_svc_lea_uc_server_evt.h"
#include "bt_svc_lea_uc_client.h"

/*********************external declaration*************************/
extern bool app_ble_is_master(void);
extern uint8_t ble_addr[6];

/************************private macro defination***************************/
#define CHECK_STREAMING_TIMER_TIME_OUT_MS       10000
#define BLE_AUDIO_DIRECT_CONN_ADV_INTERVAL (20.00)

/************************private type defination****************************/
typedef struct
{
    ble_audio_core_config config;
    bt_svc_lea_uc_server_stm_t mobile_link_sm[AOB_COMMON_MOBILE_CONNECTION_MAX];
    const BLE_AUD_CORE_EVT_CB_T *event_cb;
}bt_svc_lea_uc_server_core_contxt_t;

/************************private variable defination************************/
static bt_svc_lea_uc_server_core_contxt_t uc_srv_context;
static AOB_EARPHONE_INFO_T uc_srv_info;
static uint32_t adv_interval = BLE_FAST_ADVERTISING_INTERVAL;

/**********************private function declaration*************************/
static void bt_svc_lea_uc_server_user_init(void);

static inline bt_svc_lea_uc_server_core_contxt_t* bt_svc_lea_uc_server_get_core_context()
{
    return &uc_srv_context;
}

ble_audio_core_config* bt_svc_lea_uc_server_get_core_config()
{
    return &uc_srv_context.config;
}

void bt_svc_lea_uc_service_update_adv_interval(uint32_t interval)
{
    adv_interval = interval;
}

void bt_svc_lea_uc_server_core_init(uint8_t aud_cfg)
{
    LOG_I("ble audio core init");
    uint32_t idx;
    bt_svc_lea_uc_server_core_contxt_t *p_bt_svc_lea_uc_server_core_ctx = bt_svc_lea_uc_server_get_core_context();
    for(idx = 0;idx < AOB_COMMON_MOBILE_CONNECTION_MAX;idx++)
    {
        p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[idx].link_id = idx;
        bt_svc_lea_uc_server_sm_timer_init(&p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[idx]);
        bt_svc_lea_uc_server_sm_init(&p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[idx]);
    }

    app_ble_audio_sink_streaming_init();

    gaf_bis_src_audio_stream_init();

    gaf_bis_audio_stream_init();

    bt_svc_lea_uc_server_info_init();

    bt_svc_lea_uc_server_info_set_audido_cfg_select((aob_audio_cfg_e)aud_cfg);

#if defined (BT_SVC_MODULE_TWS_ENABLED)
    ble_audio_tws_sync_init();
#endif

    /// must set tws nv role before tws init
    bt_svc_lea_uc_server_set_tws_nv_role_via_ibrt_mode();
    ble_audio_tws_init();   //Normal init cfg

}

bt_svc_lea_uc_server_stm_t* bt_svc_lea_uc_server_find_ble_mobile_sm_by_address(ble_bdaddr_t *addr)
{
    bt_svc_lea_uc_server_core_contxt_t *p_bt_svc_lea_uc_server_core_ctx = bt_svc_lea_uc_server_get_core_context();
    bt_svc_lea_uc_server_stm_t* iter = NULL;

    for (uint32_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        iter = &p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[index];
        if(iter->used
            &&(memcmp(addr->addr,(uint8_t*)iter->address.addr,BTIF_BD_ADDR_SIZE) == 0))
        {
            return iter;
        }
    }

    return NULL;
}

uint8_t bt_svc_lea_uc_server_query_ble_mobile_by_address(ble_bdaddr_t *addr)
{
    if (bt_svc_lea_uc_server_find_ble_mobile_sm_by_address(addr))
    {
        return 1;
    }

    return 0;
}

uint8_t bt_svc_lea_uc_server_get_mobile_lid_by_pub_address(uint8_t *pub_addr)
{
    bt_svc_lea_uc_server_core_contxt_t *p_bt_svc_lea_uc_server_core_ctx = bt_svc_lea_uc_server_get_core_context();
    bt_svc_lea_uc_server_stm_t* iter = NULL;

    for (uint32_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        iter = &p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[index];
        if(iter->used
            &&(memcmp(pub_addr,(uint8_t*)iter->public_addr,BTIF_BD_ADDR_SIZE) == 0))
        {
            return iter->conidx;
        }
    }

    return INVALID_CONNECTION_INDEX;
}

bt_svc_lea_uc_server_stm_t* bt_svc_lea_uc_server_find_ble_mobile_sm_by_conidx(uint8_t conidx)
{
    bt_svc_lea_uc_server_core_contxt_t *p_bt_svc_lea_uc_server_core_ctx = bt_svc_lea_uc_server_get_core_context();
    bt_svc_lea_uc_server_stm_t* iter = NULL;

    for (uint32_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        iter = &p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[index];
        if(iter->used && (iter->conidx == conidx))
        {
            return iter;
        }
    }

    return NULL;
}

uint8_t bt_svc_lea_uc_server_get_mobile_sm_index_by_addr(ble_bdaddr_t *addr)
{
    bt_svc_lea_uc_server_stm_t* p_ble_mobile_link = bt_svc_lea_uc_server_find_ble_mobile_sm_by_address(addr);

    if(p_ble_mobile_link)
    {
        return p_ble_mobile_link->conidx;
    }
    else
    {
        return 0xFF;
    }
}

bt_svc_lea_uc_server_stm_t* bt_svc_lea_uc_server_make_ble_mobile_sm_by_address(ble_bdaddr_t *addr)
{
    bt_svc_lea_uc_server_core_contxt_t *p_bt_svc_lea_uc_server_core_ctx = bt_svc_lea_uc_server_get_core_context();
    bt_svc_lea_uc_server_stm_t* iter = NULL;

    if(bt_svc_lea_uc_server_get_mobile_sm_index_by_addr(addr) != 0xFF)
    {
        return NULL;
    }

    for (uint32_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        iter = &p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[index];
        if(!iter->used)
        {
            return iter;
        }
    }

    return NULL;
}

bool bt_svc_lea_uc_server_make_new_le_core_sm(uint8_t conidx, uint8_t *peer_bdaddr)
{
    if (peer_bdaddr == NULL) {
        LOG_I("peer bd addr is NULL");
        return false;
    }

    ble_bdaddr_t remote_addr = {0,};
    memcpy(remote_addr.addr, peer_bdaddr, BTIF_BD_ADDR_SIZE);
    if (bt_svc_lea_uc_server_info_check_conn_exited(conidx, &remote_addr))
    {
        return false;
    }
    if (!bt_svc_lea_uc_server_info_connected_set(conidx, &remote_addr))
    {
        RUNTIME_ASSERT(0, "Connected Mobile Number Extends The Maximum!!!");
    }

    bt_svc_lea_uc_server_stm_t* mobile_sm = bt_svc_lea_uc_server_find_ble_mobile_sm_by_address(&remote_addr);
    if (mobile_sm == NULL)
    {
        mobile_sm = bt_svc_lea_uc_server_make_ble_mobile_sm_by_address(&remote_addr);
        if (mobile_sm == NULL)
        {
            RUNTIME_ASSERT(0, "MALLOC MOBILE SM FAILED, PLEASE CHECK");
        }
        memcpy(mobile_sm->address.addr, remote_addr.addr, BTIF_BD_ADDR_SIZE);
        mobile_sm->entry_connected = true;
        mobile_sm->conidx = conidx;
        bt_svc_lea_uc_server_sm_startup(mobile_sm);
    }
    else
    {
        if (!bt_svc_lea_uc_server_link_is_connected(mobile_sm))
        {
            bt_svc_lea_uc_server_mobile_sm_send_event_by_addr(&remote_addr, EVT_MOBILE_BLE_CONNECTED, conidx, 0);
        }
    }
    return true;
}

void bt_svc_lea_uc_server_start_mobile_connecting(ble_bdaddr_t *addr, uint8_t num_of_addr)
{
    bt_svc_lea_uc_server_stm_t* ble_mobile_link_ptr = NULL;

    bes_ble_gap_set_white_list(BLE_WHITE_LIST_USER_MOBILE, addr, num_of_addr);
    for(uint8_t idx = 0;idx < num_of_addr; idx++)
    {
        ble_mobile_link_ptr = bt_svc_lea_uc_server_make_ble_mobile_sm_by_address(addr);
        if(ble_mobile_link_ptr != NULL) {
            bt_svc_lea_uc_server_sm_init(ble_mobile_link_ptr);
            memcpy((uint8_t*)&ble_mobile_link_ptr->address, (uint8_t*)addr, sizeof(ble_bdaddr_t));
            bt_svc_lea_uc_server_sm_startup(ble_mobile_link_ptr);
        } else {
            LOG_W("already connecting/reach the max number");
            DUMP8_W(addr->addr, BT_ADDR_OUTPUT_PRINT_NUM);
        }
    }
}

void bt_svc_lea_uc_server_cancel_mobile_connecting(ble_bdaddr_t *addr)
{
    bt_svc_lea_uc_server_stm_t* p_ble_mobile_link = bt_svc_lea_uc_server_find_ble_mobile_sm_by_address(addr);

    if(p_ble_mobile_link)
    {
        bt_svc_lea_uc_server_link_send_message(p_ble_mobile_link,REQ_CANCEL_BLE_ACTION,0,0);
    }
    else
    {
        LOG_W("warning,cancel connecting on unknow device");
    }
}

void bt_svc_lea_uc_server_mobile_req_disconnect(ble_bdaddr_t *addr)
{
    bt_svc_lea_uc_server_stm_t* p_ble_mobile_link = bt_svc_lea_uc_server_find_ble_mobile_sm_by_address(addr);

    if(p_ble_mobile_link)
    {
        bt_svc_lea_uc_server_link_send_message(p_ble_mobile_link,REQ_MOBILE_BLE_DISCONNECT,0,0);
    }
    else
    {
        LOG_W("warning,disconnect unknow device");
    }
}

bool bt_svc_lea_uc_server_is_mobile_link_connected(ble_bdaddr_t *addr)
{
    bt_svc_lea_uc_server_stm_t *p_ble_mobile_link = bt_svc_lea_uc_server_find_ble_mobile_sm_by_address(addr);

    if (p_ble_mobile_link == NULL) {
        return false;
    }

    return bt_svc_lea_uc_server_link_is_connected(p_ble_mobile_link);
}

void bt_svc_lea_uc_server_mobile_disconnect_device(uint8_t conidx)
{
    bt_svc_lea_uc_server_mobile_sm_send_event_by_conidx(conidx,REQ_MOBILE_BLE_DISCONNECT,0,0);
}

void bt_svc_lea_uc_server_mobile_sm_send_event_by_conidx(uint8_t conidx,BLE_MOBILE_CONN_EVENT event,uint32_t param0,uint32_t param1)
{
    bt_svc_lea_uc_server_stm_t* p_ble_mobile_link = bt_svc_lea_uc_server_find_ble_mobile_sm_by_conidx(conidx);

    if(p_ble_mobile_link)
    {
        bt_svc_lea_uc_server_link_send_message(p_ble_mobile_link,event,param0,param1);
    }
    else
    {
        LOG_W("warning, can't find device by conidx, evt: 0x%x", event);
    }
}

void bt_svc_lea_uc_server_mobile_sm_send_event_by_addr(ble_bdaddr_t* bdaddr, BLE_MOBILE_CONN_EVENT event,uint32_t param0,uint32_t param1)
{
    bt_svc_lea_uc_server_stm_t* p_ble_mobile_link = NULL;

    p_ble_mobile_link = bt_svc_lea_uc_server_find_ble_mobile_sm_by_address((ble_bdaddr_t*)bdaddr);

    if(p_ble_mobile_link)
    {
        bt_svc_lea_uc_server_link_send_message(p_ble_mobile_link,event,param0,param1);
    }
    else
    {
        LOG_W("warning,can't find device by addr,evt;0x%x",event);
    }
}

bool bt_svc_lea_uc_server_is_any_mobile_connnected()
{
    bt_svc_lea_uc_server_core_contxt_t *p_bt_svc_lea_uc_server_core_ctx = bt_svc_lea_uc_server_get_core_context();
    ble_bdaddr_t ble_connect_addr;

    for (uint32_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        if(bt_svc_lea_uc_server_link_is_connected(&p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[index]))
        {
            memcpy((uint8_t*)&ble_connect_addr,(uint8_t*)&p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[index].address,sizeof(ble_bdaddr_t));
            return true;
        }
    }

    return false;
}

void bt_svc_lea_uc_server_disconnect_all_connection(void)
{
    bt_svc_lea_uc_server_core_contxt_t *p_bt_svc_lea_uc_server_core_ctx = bt_svc_lea_uc_server_get_core_context();

    for (uint32_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        if(bt_svc_lea_uc_server_link_is_connected(&p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[index]))
        {
            bt_svc_lea_uc_server_mobile_req_disconnect(&p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[index].address);
        }
    }
}

uint8_t bt_svc_lea_uc_server_count_mobile_acl_connection()
{
    uint8_t acl_link_count = 0;
    bt_svc_lea_uc_server_core_contxt_t *p_bt_svc_lea_uc_server_core_ctx = bt_svc_lea_uc_server_get_core_context();

    for (uint32_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        if(bt_svc_lea_uc_server_link_is_connected(&p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[index]))
        {
            ++acl_link_count;
        }
    }

    return acl_link_count;
}

uint8_t bt_svc_lea_uc_server_get_mobile_connected_dev_lids(uint8_t con_lid[])
{
    uint8_t link_count = 0;
    bt_svc_lea_uc_server_core_contxt_t *lea_core_ctx = bt_svc_lea_uc_server_get_core_context();

    for (uint32_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        if(bt_svc_lea_uc_server_link_is_connected(&lea_core_ctx->mobile_link_sm[index]))
        {
            con_lid[link_count] = lea_core_ctx->mobile_link_sm[index].conidx;
            ++link_count;
        }
    }

    return link_count;
}

ble_bdaddr_t *bt_svc_lea_uc_server_get_mobile_address_by_lid(uint8_t con_lid)
{
    bt_svc_lea_uc_server_core_contxt_t *p_bt_svc_lea_uc_server_core_ctx = bt_svc_lea_uc_server_get_core_context();
    ble_bdaddr_t *p_addr = NULL;

    for (uint8_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        bt_svc_lea_uc_server_stm_t* iter = &p_bt_svc_lea_uc_server_core_ctx->mobile_link_sm[i];
        if ((NULL != iter) &&
            (iter->used) &&
            (con_lid == iter->conidx))
        {
            p_addr = &(iter->address);
            break;
        }
    }
    return p_addr;
}

void bt_svc_lea_uc_server_sync_info(void)
{
    LOG_I("app_bt_svc_lea_uc_server_sync_info");
    if (!nv_record_bleaudio_get_ptr()) {
        return;
    }

    tws_ctrl_send_cmd(APP_TWS_CMD_SYNC_DEV_INFO,
                              (uint8_t*)nv_record_bleaudio_get_ptr(),\
                              sizeof(NV_RECORD_BLE_AUDIO_DEV_INFO_T));
}

void bt_svc_lea_uc_server_connection_interval_mgr(uint8_t con_lid, lea_ci_mode_t mode)
{
    switch (mode)
    {
        case LEA_CI_MODE_SVC_DISC_START:
            bes_ble_gap_update_conn_param_mode(BLE_CONN_PARAM_MODE_SVC_DISC, true);
            break;
        case LEA_CI_MODE_SVC_DISC_CMP:
            bes_ble_gap_update_conn_param_mode(BLE_CONN_PARAM_MODE_SVC_DISC, false);
            break;
        case LEA_CI_MODE_ISO_DATA_STOP:
            bes_ble_gap_update_conn_param_mode(BLE_CONN_PARAM_MODE_ISO_DATA, false);
            break;
        case LEA_CI_MODE_ISO_DATA_ACT:
            bes_ble_gap_update_conn_param_mode(BLE_CONN_PARAM_MODE_ISO_DATA, true);
            break;
        default:
            bes_ble_gap_update_conn_param_mode(BLE_CONN_PARAM_MODE_DEFAULT, true);
            break;
    }
}

POSSIBLY_UNUSED static const char* bt_svc_lea_uc_server_tws_role_to_string(BLE_AUDIO_TWS_ROLE_E role)
{
    switch(role)
    {
        case BLE_AUDIO_TWS_MASTER:
            return "BLE_AUDIO_TWS_MASTER";
        case BLE_AUDIO_TWS_SLAVE:
            return "BLE_AUDIO_TWS_SLAVE";
        case BLE_AUDIO_MOBILE:
            return "BLE_AUDIO_MOBILE";
        default:
            return "BLE_AUDIO_ROLE_UNKNOW";
    }

    return " ";
}

#ifndef FPGA
bool bt_svc_lea_uc_server_is_ux_mobile(void)
{
    LOG_D("%s role %d", __func__, uc_srv_info.current_role);
    return (uc_srv_info.current_role == BLE_AUDIO_MOBILE);
}

bool bt_svc_lea_uc_server_is_ux_master(void)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    return (bts_tws_if_get_tws_link_bt_role() == BTIF_BCR_MASTER) ? true:false;
#else
    return true;
#endif
}

bool bt_svc_lea_uc_server_is_ux_slave(void)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    return (bts_tws_if_get_tws_link_bt_role() == BTIF_BCR_SLAVE) ? true:false;
#else
    return false;
#endif
}
#endif

int32_t bt_svc_lea_uc_server_gather_service_uuids(uint8_t in_uuid_size, uint8_t *out_buff,
                        uint32_t out_buff_len, uint32_t *out_len, uint32_t *out_real_len)
{
    uint32_t uuid_idx = 0;
    uint32_t offset = 0;
    uint16_t srv_uuid_lst[3] = {GATT_SVC_BCAST_AUDIO_SCAN, GATT_SVC_PUBLISHED_AUDIO_CAPA, GATT_SVC_AUDIO_STREAM_CTRL};

    if(in_uuid_size != 2)
    {
        return 1;
    }
    while(((out_buff_len - offset) > 2) &&  (uuid_idx < sizeof(srv_uuid_lst)/sizeof(uint16_t)))
    {
        out_buff[offset] = ( srv_uuid_lst[uuid_idx] >> 8 ) & 0xFF;
        out_buff[offset +1] = srv_uuid_lst[uuid_idx] & 0xFF;
        offset += 2;
        uuid_idx += 1;
    }

    *out_len = offset;
    *out_real_len = offset;

    LOG_I("%s offset = %d", __FUNCTION__, offset);
    return 0;
}

void static inline bt_svc_lea_uc_server_address_memcpy(unsigned char *dst, const unsigned char* src,uint32_t len)
{
    do
    {
        *dst++ = *(src + (--len));
    }while (len > 0);
}

void bt_svc_lea_uc_server_fill_eir_manufacture_data(uint8_t *buff, uint32_t* offset)
{
    unsigned char ble_peer_addr_empty[BT_ADDR_OUTPUT_PRINT_NUM] = {0};
    /*
     * Data format for EIR Manufacture specific data.
    */
    //uint8_t localAddr[6] = {0,};
    unsigned char *ble_local_addr = bt_get_ble_local_address();
    //unsigned char *ble_peer_addr = bt_svc_lea_uc_server_get_tws_peer_ble_addr();

    // bt stack ready but ble audio info haven't initialized.
    const unsigned char *ble_peer_addr = &ble_peer_addr_empty[0];

    //factory_section_original_btaddr_get(localAddr);
    uint32_t start_pos = *offset;

    LOG_I("offset start = %d",*offset);
    DUMP8_I(ble_local_addr, BT_ADDR_OUTPUT_PRINT_NUM);
    DUMP8_I(ble_peer_addr, BT_ADDR_OUTPUT_PRINT_NUM);

    // Length
    buff[start_pos] = 0x11;
    start_pos += 1;

    // AD Type
    buff[start_pos] = 0xFF;
    start_pos += 1;

    // Copany ID
    buff[start_pos] = 0x46;
    start_pos += 1;
    buff[start_pos] = 0x00;
    start_pos += 1;

    // BLE Addr Type
    buff[start_pos] = 0;
    start_pos += 1;
    // BLE local Adress

    bt_svc_lea_uc_server_address_memcpy(buff+start_pos,ble_local_addr, BLE_ADDR_SIZE);
    start_pos += 6;

    // BLE Addr Type
    buff[start_pos] = 0;
    start_pos += 1;

    bt_svc_lea_uc_server_address_memcpy(buff+start_pos,ble_peer_addr, BLE_ADDR_SIZE);
    start_pos += 6;

    *offset = start_pos;
    LOG_I("bt_svc_lea_uc_server_fill_eir_manufacture_data size = %d",*offset + 1);
}

void bt_svc_lea_uc_server_info_init(void)
{
    LOG_I("%s", __func__);
    uint8_t leVol = 0;
    memset(&uc_srv_info, 0, sizeof(AOB_EARPHONE_INFO_T));
    /// Defalut Audio configuration is BAP 6(ii)
    uc_srv_info.audio_cfg_select = AOB_AUD_CFG_TWS_MONO;
    uc_srv_info.tws_conidx = 0xFF;
    uc_srv_info.nv_role = BLE_AUDIO_ROLE_UNKNOW;
    for (uint8_t conidx = 0; conidx < AOB_COMMON_MOBILE_CONNECTION_MAX; conidx++)
    {
        for (uint8_t call_id = 0; call_id < AOB_COMMON_CALL_MAX_NB_IDS; call_id++)
        {
            uc_srv_info.mobile_info[conidx].call_env_info.single_call_info[call_id].state = AOB_CALL_STATE_IDLE;
            uc_srv_info.mobile_info[conidx].call_env_info.single_call_info[call_id].bearer_lid = 0xFF;
        }
        INIT_LIST_HEAD(&(uc_srv_info.mobile_info[conidx].call_env_info.action_ctx.action_list));
        uc_srv_info.mobile_info[conidx].muted = false;
        uc_srv_info.mobile_info[conidx].media_info.mic_mute = false;
#ifdef CODEC_DAC_A2DP_VOLUME_128_LEVEL
        leVol= bes_ble_aob_convert_local_vol_to_le_vol(AUDIO_A2DP_OUTPUT_VOLUME_DEFAULT);
#else
        leVol = bes_ble_aob_convert_local_vol_to_le_vol(hal_codec_get_default_dac_volume_index());
#endif
        uc_srv_info.mobile_info[conidx].volume = leVol;
    }

#ifdef FPGA
    if (app_ble_is_master())
    {
        uc_srv_info.current_role = BLE_AUDIO_TWS_MASTER;
        memcpy(uc_srv_info.local_ble_addr, ble_addr, 6);
        memcpy(uc_srv_info.peer_ble_addr, ble_addr, 6);
        uc_srv_info.peer_ble_addr[0] -= 1;
    }
    else
    {
        uc_srv_info.current_role = BLE_AUDIO_TWS_SLAVE;
        memcpy(uc_srv_info.local_ble_addr, ble_addr, 6);
        memcpy(uc_srv_info.peer_ble_addr, ble_addr, 6);
        uc_srv_info.peer_ble_addr[0] += 1;
    }
#endif
    bt_svc_lea_uc_server_user_init();
#if BLE_BUDS
    app_ble_tws_sync_is_connected_register(bt_svc_lea_uc_server_tws_link_is_connected);
#endif
    gaf_audio_stream_init();
}

static void bt_svc_lea_uc_server_user_init(void)
{
    LOG_I("%s", __func__);
}

void bt_svc_lea_uc_server_set_tws_nv_role(uint8_t role)
{
    BLE_AUDIO_TWS_ROLE_E _role = (BLE_AUDIO_TWS_ROLE_E)role;
    LOG_I("ble audio_set_tws_nv_role as [%d]%s", _role, bt_svc_lea_uc_server_tws_role_to_string(_role));
    uc_srv_info.nv_role = _role;
}

/*Used by external*/
void bt_svc_lea_uc_server_update_tws_nv_role(uint8_t role)
{
    BLE_AUDIO_TWS_ROLE_E _role = (BLE_AUDIO_TWS_ROLE_E)role;
    LOG_I("ble audio_update_tws_nv_role as [%d]%s", _role, bt_svc_lea_uc_server_tws_role_to_string(_role));
    uc_srv_info.nv_role = _role;
}

void bt_svc_lea_uc_server_set_tws_nv_role_via_ibrt_mode(void)
{
    if (uc_srv_info.nv_role != BLE_AUDIO_ROLE_UNKNOW)
    {
        LOG_I("already set tws nv role [%d]%s, do not update it again by nv",
              uc_srv_info.nv_role,
              bt_svc_lea_uc_server_tws_role_to_string(uc_srv_info.nv_role));
    }

#ifdef IBRT
    if (nv_record_get_ibrt_mode() == 0x01) // nv role - slave
    {
        bt_svc_lea_uc_server_set_tws_nv_role(BLE_AUDIO_TWS_SLAVE);
    }
    else
    {
        bt_svc_lea_uc_server_set_tws_nv_role(BLE_AUDIO_TWS_MASTER);
    }
#else
    bt_svc_lea_uc_server_set_tws_nv_role(BLE_AUDIO_TWS_MASTER);
#endif
}

uint8_t bt_svc_lea_uc_server_get_tws_nv_role(void)
{
    return uc_srv_info.nv_role;
}

void bt_svc_lea_uc_server_update_tws_current_role(uint8_t role)
{
    BLE_AUDIO_TWS_ROLE_E _role = (BLE_AUDIO_TWS_ROLE_E)role;
    LOG_I("role set as [%d]%s", _role, bt_svc_lea_uc_server_tws_role_to_string(_role));
    uc_srv_info.current_role = _role;
}

uint8_t bt_svc_lea_uc_server_request_tws_current_role(void)
{
    //LOG_I("%s", __func__);
    return uc_srv_info.current_role;
}

uint8_t bt_svc_lea_uc_server_get_tws_conidx(void)
{
    return uc_srv_info.tws_conidx;
}

void bt_svc_lea_uc_server_set_tws_local_ble_addr(uint8_t *addr)
{
    LOG_D("%s", __func__);
    memcpy(uc_srv_info.local_ble_addr, addr, BLE_ADDR_SIZE);
}

uint8_t *bt_svc_lea_uc_server_get_tws_local_ble_addr(void)
{
    LOG_D("%s", __func__);
    return uc_srv_info.local_ble_addr;
}

void bt_svc_lea_uc_server_set_tws_peer_ble_addr(const uint8_t *addr)
{
    LOG_D("%s", __func__);
    memcpy(uc_srv_info.peer_ble_addr, addr, BLE_ADDR_SIZE);
}

uint8_t *bt_svc_lea_uc_server_get_tws_peer_ble_addr(void)
{
    LOG_D("%s", __func__);
    return uc_srv_info.peer_ble_addr;
}

void bt_svc_lea_uc_server_set_bis_src_ble_addr(const uint8_t *addr)
{
    LOG_D("%s", __func__);
    memcpy(uc_srv_info.bis_src_ble_addr, addr, BLE_ADDR_SIZE);
}

uint8_t *bt_svc_lea_uc_server_get_bis_src_ble_addr(void)
{
    LOG_D("%s", __func__);
    return uc_srv_info.bis_src_ble_addr;
}

bool bt_svc_lea_uc_server_info_connected_set(uint8_t conidx, ble_bdaddr_t *mobile_addr)
{
    bool ret = false;
    RUNTIME_ASSERT((conidx <= AOB_COMMON_MOBILE_CONNECTION_MAX) && (mobile_addr != NULL),
        "Please check parameter, conidx:%d", conidx);

    for (uint32_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        if (uc_srv_info.mobile_info[i].connected == false)
        {
            uc_srv_info.mobile_info[i].connected = true;
            uc_srv_info.mobile_info[i].conidx = conidx;
            uc_srv_info.mobile_info[i].muted = false;
            uc_srv_info.mobile_info[i].media_info.mic_mute = false;
            memcpy(uc_srv_info.mobile_info[i].peer_ble_addr.addr, mobile_addr->addr, BLE_ADDR_SIZE);
            uc_srv_info.mobile_info[i].peer_ble_addr.addr_type = mobile_addr->addr_type;
            ret = true;
            break;
        }
        else
        {
            if ((memcmp(uc_srv_info.mobile_info[i].peer_ble_addr.addr, mobile_addr->addr, BLE_ADDR_SIZE) == 0)
                && (conidx == uc_srv_info.mobile_info[i].conidx)) {
                ret = true;
                LOG_I("%s aleady exit conidx:%d", __func__, conidx);
                break;
            }
        }
    }

    LOG_I("%s conidx:%d", __func__, conidx);
    return ret;
}

bool bt_svc_lea_uc_server_info_check_conn_exited(uint8_t conidx, ble_bdaddr_t *mobile_addr)
{
    bool ret = false;
    RUNTIME_ASSERT((conidx <= AOB_COMMON_MOBILE_CONNECTION_MAX) && (mobile_addr != NULL),
        "Please check parameter, conidx:%d", conidx);

    for (uint32_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        LOG_D("%s i:%x with conn_status:%x", __func__, i,uc_srv_info.mobile_info[i].connected);
        if ((memcmp(uc_srv_info.mobile_info[i].peer_ble_addr.addr, mobile_addr->addr, BLE_ADDR_SIZE) == 0)
            && (conidx == uc_srv_info.mobile_info[i].conidx))
            {
                ret = true;
                LOG_I("%s aleady exist conidx:%d", __func__, conidx);
                return ret;
            }
    }
    return ret;
}

AOB_MOBILE_INFO_T *bt_svc_lea_uc_server_info_get_ava_mobile_info(void)
{
    for (uint32_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        if (uc_srv_info.mobile_info[i].connected == false)
        {
            return &uc_srv_info.mobile_info[i];
        }
    }
    return NULL;
}

bool bt_svc_lea_uc_server_info_disconnected_clear(uint8_t conidx)
{
    AOB_MOBILE_INFO_T *p_info = NULL;

    p_info = bt_svc_lea_uc_server_info_get_mobile_info(conidx);
    LOG_I("%s conidx:%d", __func__, conidx);

    if (NULL != p_info) {
        p_info->connected = false;
        p_info->conidx = 0xFF;
        p_info->muted = false;
        ble_bdaddr_t resert_addr = {0,};

        for (uint32_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
        {
            if ((memcmp(uc_srv_info.mobile_info[i].peer_ble_addr.addr, p_info->peer_ble_addr.addr,
                BLE_ADDR_SIZE) == 0) && (conidx == uc_srv_info.mobile_info[i].conidx))
            {
                uc_srv_info.mobile_info[i].connected = false;
                memcpy(uc_srv_info.mobile_info[i].peer_ble_addr.addr, resert_addr.addr, BLE_ADDR_SIZE);
                uc_srv_info.mobile_info[i].conidx = 0xFF;
            }
        }
#ifdef CODEC_DAC_A2DP_VOLUME_128_LEVEL
        uint8_t leVol= bes_ble_aob_convert_local_vol_to_le_vol(AUDIO_A2DP_OUTPUT_VOLUME_DEFAULT);
#else
        uint8_t leVol = bes_ble_aob_convert_local_vol_to_le_vol(hal_codec_get_default_dac_volume_index());
#endif
        p_info->volume = leVol;
        p_info->nv_vol_invalid = false;
        memset(&p_info->call_env_info.status_flags, 0x0, sizeof(AOB_CALL_STATUS_FLAGS_T));
        memset(&p_info->call_env_info.opt_opcode_flags, 0x0, sizeof(AOB_CALL_OPT_OPCODE_FEATURE_T));
        for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
        {
            AOB_SINGLE_CALL_INFO_T *pCallInfo = &p_info->call_env_info.single_call_info[i];
            pCallInfo->state = AOB_CALL_STATE_IDLE;
            pCallInfo->call_id = AOB_COMMON_INVALID_CALL_ID;
            pCallInfo->bearer_lid = 0xFF;
            if (pCallInfo->uri)
            {
                bt_svc_base_buf_free((void *)pCallInfo->uri);
                pCallInfo->uri = NULL;
            }
        }
        p_info->call_env_info.action_ctx.is_busy = false;
        bes_ble_aob_call_if_free_pending_actions(&(p_info->call_env_info.action_ctx.action_list));
        return true;
    }

    return false;
}

void bt_svc_lea_uc_server_info_cache_vol_to_nv(uint8_t con_lid)
{
    ble_bdaddr_t remote_addr = {{0}};
    AOB_MOBILE_INFO_T *p_info = bt_svc_lea_uc_server_info_get_mobile_info(con_lid);

    if (p_info)
    {
        /// Only volume is changed and solved addr not get, invalid flag will turn to true
        bes_ble_gap_get_peer_solved_addr(con_lid, &remote_addr);
        if ((true == p_info->nv_vol_invalid)
             && (nv_record_ble_write_volume_via_bdaddr(remote_addr.addr, p_info->volume)))
        {
            p_info->nv_vol_invalid = false;
        }
        else
        {
            LOG_I("%s set nv_vol_invalid %d", __func__, p_info->nv_vol_invalid);
        }
        return;
    }
    LOG_E("%s cann not get mobile %d info!", __func__, con_lid);
}

AOB_MOBILE_INFO_T *bt_svc_lea_uc_server_info_get_mobile_info(uint8_t conidx)
{
    AOB_MOBILE_INFO_T *pInfo = NULL;

    for (uint32_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        if ((uc_srv_info.mobile_info[i].connected) &&
            (conidx == uc_srv_info.mobile_info[i].conidx))
        {
            pInfo = &uc_srv_info.mobile_info[i];
            break;
        }
    }

    return pInfo;
}

void bt_svc_lea_uc_server_info_update_call_info(uint8_t conidx, AOB_CALL_ENV_INFO_T *callInfo)
{
    AOB_MOBILE_INFO_T *pInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);

    if (pInfo) {
        LOG_I("(d%d)Update earphone call info", conidx);
        memcpy(&pInfo->call_env_info, callInfo, sizeof(AOB_CALL_ENV_INFO_T));
    }
}

void bt_svc_lea_uc_server_info_clear_call_info(uint8_t conidx, uint8_t call_id)
{
    LOG_I("%s conidx:%d call_id:%d", __func__, conidx, call_id);
    AOB_SINGLE_CALL_INFO_T *call_info = bt_svc_lea_uc_server_info_find_call_info(conidx, call_id);

    if (!call_info)
    {
        LOG_E("NULL pointer in %s", __func__);
        return;
    }
    else
    {
        uint8_t bearer_lid = call_info->bearer_lid;
        if (call_info->uri)
        {
            bt_svc_base_buf_free((void *)call_info->uri);
        }
        memset(call_info, 0 , sizeof(AOB_SINGLE_CALL_INFO_T));
        call_info->state = AOB_CALL_STATE_IDLE;
        call_info->bearer_lid = bearer_lid;
    }
}

bool bt_svc_lea_uc_server_info_set_bearer_lid(uint8_t conidx, uint8_t call_id, uint8_t bearer_lid)
{
    bool ret = false;
    AOB_MOBILE_INFO_T *pInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);

    if (pInfo) {
        LOG_I("(d%d)Update earphone,call_id:%d bearer_lid:%d", conidx, call_id, bearer_lid);
        pInfo->call_env_info.single_call_info[0].bearer_lid = bearer_lid;
        pInfo->call_env_info.single_call_info[1].bearer_lid = bearer_lid;
        ret = true;
    }
    return ret;
}

AOB_CALL_ENV_INFO_T *bt_svc_lea_uc_server_info_get_call_env_info(uint8_t con_lid)
{
    AOB_MOBILE_INFO_T *p_info = NULL;

    p_info = bt_svc_lea_uc_server_info_get_mobile_info(con_lid);
    if (NULL != p_info) {
        return &p_info->call_env_info;
    }

    return NULL;
}

AOB_SINGLE_CALL_INFO_T *bt_svc_lea_uc_server_info_find_call_info(uint8_t conidx, uint8_t call_id)
{
    AOB_SINGLE_CALL_INFO_T *pCallinfo = NULL;
    AOB_MOBILE_INFO_T *pInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);

    if (pInfo) {
        for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
        {
            if ((call_id == pInfo->call_env_info.single_call_info[i].call_id))
            {
                pCallinfo = &pInfo->call_env_info.single_call_info[i];
                break;
            }
        }
    }

    LOG_I("(d%d)get single call info, call_id:%d,call_info:%p", conidx, call_id, pCallinfo);
    return pCallinfo;
}

AOB_SINGLE_CALL_INFO_T *bt_svc_lea_uc_server_info_find_call_info_by_uri(uint8_t conidx, uint8_t uri_len, const uint8_t *p_uri)
{
    if (uri_len == 0 || p_uri == NULL)
    {
        return NULL;
    }

    POSSIBLY_UNUSED uint8_t call_id = AOB_COMMON_INVALID_CALL_ID;
    AOB_SINGLE_CALL_INFO_T *pCallinfo = NULL;
    AOB_MOBILE_INFO_T *pInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);

    if (pInfo)
    {
        for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
        {
            const uint8_t *p_uri_get = pInfo->call_env_info.single_call_info[i].uri;
            uint8_t uri_len_cmp = CO_MIN_VALUE(uri_len, pInfo->call_env_info.single_call_info[i].uri_len);

            if (p_uri_get == NULL || uri_len_cmp == 0)
            {
                continue;
            }

            // If uri is matched
            if (!memcmp(p_uri_get, p_uri, uri_len_cmp))
            {
                pCallinfo = &pInfo->call_env_info.single_call_info[i];
                call_id = pCallinfo->call_id;
                break;
            }
        }
    }

    LOG_I("(d%d)get single call info by uri, call_id:%d, call_info:%p", conidx, call_id, pCallinfo);
    return pCallinfo;
}

AOB_SINGLE_CALL_INFO_T *bt_svc_lea_uc_server_info_make_call_info(uint8_t conidx, uint8_t call_id, uint8_t uriLen)
{
    AOB_SINGLE_CALL_INFO_T *info = NULL;
    AOB_SINGLE_CALL_INFO_T *pCallInfo = NULL;
    AOB_MOBILE_INFO_T *pMobInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);

    if (pMobInfo) {
        for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
        {
            pCallInfo = &pMobInfo->call_env_info.single_call_info[i];
            if (AOB_CALL_STATE_IDLE == pCallInfo->state)
            {
                if (uriLen == 0)
                {
                    uriLen = 1;
                }

                pCallInfo->uri = (uint8_t *)bt_svc_base_buf_malloc(uriLen);
                RUNTIME_ASSERT(pCallInfo->uri, "(d%d)make_call_info,URI malloc failed call_id:%d, len:%d",
                    conidx, call_id, uriLen);
                memset((uint8_t *)pCallInfo->uri, 0, uriLen);
                pCallInfo->uri_len = uriLen;
                info = pCallInfo;
                break;
            }
        }
    }
    LOG_I("(d%d)make call info call_id:%d,call_info:%p", conidx, call_id, info);
    return info;
}

uint8_t bt_svc_lea_uc_server_bearer_id_get_call_id(uint8_t conidx, uint8_t bearer_lid)
{
    uint8_t call_id = AOB_COMMON_INVALID_CALL_ID;
    AOB_MOBILE_INFO_T *pInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);

    if (pInfo) {
        for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
        {
            if ((bearer_lid == pInfo->call_env_info.single_call_info[i].bearer_lid))
            {
                call_id = uc_srv_info.mobile_info[i].call_env_info.single_call_info[i].call_id;
                break;
            }
        }
    }
    LOG_I("get single call info [conidx:%d, bearer_lid:%d] call_id:%d", conidx, bearer_lid, call_id);
    return call_id;
}

AOB_MEDIA_INFO_T * bt_svc_lea_uc_server_info_get_media_info(uint8_t con_lid)
{
    AOB_MOBILE_INFO_T *p_info = NULL;

    p_info = bt_svc_lea_uc_server_info_get_mobile_info(con_lid);
    if (NULL != p_info) {
        return &p_info->media_info;
    }

    return NULL;
}

bool bt_svc_lea_uc_server_info_set_vol_info(uint8_t con_lid, uint8_t vol, bool muted)
{
    bool status = true;
    AOB_MOBILE_INFO_T *p_info = NULL;

    p_info = bt_svc_lea_uc_server_info_get_mobile_info(con_lid);
    /// If set vol info is triggered by peer and remote is not connected
    if (NULL == p_info)
    {
        p_info = bt_svc_lea_uc_server_info_get_ava_mobile_info();
        /// Nv is not valid because can not find connected moblie info
        if (p_info)
        {
            p_info->nv_vol_invalid = true;
        }
        status = false;
    }

    if (p_info)
    {
        p_info->muted = muted;
        p_info->volume = vol;
    }
    return status;
}

bool bt_svc_lea_uc_server_info_get_vol_info(uint8_t con_lid, uint8_t *vol, bool *muted)
{
    AOB_MOBILE_INFO_T *p_info = NULL;

    p_info = bt_svc_lea_uc_server_info_get_mobile_info(con_lid);
    if (NULL != p_info) {
        *vol = p_info->volume;
        *muted = p_info->muted;
        return true;
    }

    return false;
}

AOB_BIS_GROUP_INFO_T *bt_svc_lea_uc_server_info_get_bis_group_info(void)
{
    return &uc_srv_info.bis_group_info;
}

void bt_svc_lea_uc_server_info_clear_bis_group_info(void)
{
    memset(&uc_srv_info.bis_group_info, 0, sizeof(uc_srv_info.bis_group_info));
}

uint8_t bt_svc_lea_uc_server_info_bis_stream_pos_2_stream_lid(uint8_t stream_pos)
{
    if (stream_pos == 0)
    {
        return 0xFF;
    }

    uint32_t stream_pos_bf = uc_srv_info.bis_group_info.stream_sink_pos_bf;
    uint8_t stream_lid = 0;
    uint8_t idx = 0;

    for (idx = 1; idx <= 31; idx++)
    {
        if (stream_pos_bf & CO_BIT_MASK(idx))
        {
            if (stream_pos == idx)
            {
                return stream_lid;
            }
            stream_lid++;

            if (stream_lid >= AOB_COMMON_IAP_NB_STREAMS)
            {
                return 0xFF;
            }
        }
    }

    return 0xFF;
}

void bt_svc_lea_uc_server_info_set_bis_grp_lid(uint8_t grp_lid)
{
    uc_srv_info.bis_group_info.grp_lid = grp_lid;
}

uint8_t bt_svc_lea_uc_server_info_get_bis_grp_lid(void)
{
    return uc_srv_info.bis_group_info.grp_lid;
}

void bt_svc_lea_uc_server_info_set_bis_bcast_id(uint8_t *bcast_id_p)
{
    if (bcast_id_p)
    {
        memcpy(&uc_srv_info.bis_group_info.bcast_id[0], bcast_id_p, AOB_COMMON_BC_ID_LEN);
    }
}

uint8_t *bt_svc_lea_uc_server_info_get_bis_bcast_id(void)
{
    return &uc_srv_info.bis_group_info.bcast_id[0];
}

void bt_svc_lea_uc_server_info_set_bis_bcast_code(uint8_t *bcast_code_p)
{
    if (bcast_code_p)
    {
        memcpy(&uc_srv_info.bis_group_info.bcast_code[0], bcast_code_p, AOB_COMMON_GAP_KEY_LEN);
    }
}

uint8_t *bt_svc_lea_uc_server_info_get_bis_bcast_code(void)
{
    return &uc_srv_info.bis_group_info.bcast_code[0];
}

void bt_svc_lea_uc_server_info_set_bis_pa_lid(uint8_t pa_lid)
{
    uc_srv_info.bis_group_info.pa_lid = pa_lid;
}

uint8_t bt_svc_lea_uc_server_info_get_bis_pa_lid(void)
{
    return uc_srv_info.bis_group_info.pa_lid;
}

uint8_t bt_svc_lea_uc_server_info_get_bis_src_lid(void)
{
    return uc_srv_info.bis_group_info.src_lid;
}

void bt_svc_lea_uc_server_info_set_bis_src_lid(uint8_t src_lid)
{
    uc_srv_info.bis_group_info.src_lid = src_lid;
}

void bt_svc_lea_uc_server_info_set_bis_stream_pos_bf(uint32_t stream_pos_bf)
{
    uc_srv_info.bis_group_info.stream_pos_bf |= stream_pos_bf;
}

void bt_svc_lea_uc_server_info_set_bis_stream_sink_pos_bf(uint32_t stream_pos_bf)
{
    uc_srv_info.bis_group_info.stream_sink_pos_bf = stream_pos_bf;
}

uint8_t bt_svc_lea_uc_server_info_get_call_id_by_conidx(uint8_t conidx)
{
    uint8_t call_id = AOB_COMMON_INVALID_CALL_ID;
    for (uint8_t i = 0; i < AOB_COMMON_MOBILE_CONNECTION_MAX; i++)
    {
        for (uint8_t j = 0; j < AOB_COMMON_CALL_MAX_NB_IDS; j++)
        {
            if (uc_srv_info.mobile_info[i].connected && (conidx == uc_srv_info.mobile_info[i].conidx))
            {
                call_id = uc_srv_info.mobile_info[i].call_env_info.single_call_info[j].call_id;
                LOG_I("get single call info [conidx:%d] call_id:%d", conidx, call_id);
            }
        }
    }
    return call_id;
}

uint8_t bt_svc_lea_uc_server_info_get_calling_call_id_by_conidx(uint8_t conidx)
{
    AOB_MOBILE_INFO_T *pInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);
    uint8_t call_id = AOB_COMMON_INVALID_CALL_ID;
    if (pInfo) {
        for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
        {
            if (pInfo->call_env_info.single_call_info[i].state == AOB_CALL_STATE_ACTIVE)
            {
                call_id = pInfo->call_env_info.single_call_info[i].call_id;
                break;
            }
        }
    }
    return call_id;
}

uint8_t bt_svc_lea_uc_server_info_get_incoming_call_id_by_conidx(uint8_t conidx)
{
    AOB_MOBILE_INFO_T *pInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);
    uint8_t call_id = AOB_COMMON_INVALID_CALL_ID;
    if (pInfo) {
        for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
        {
            if ((pInfo->call_env_info.single_call_info[i].state == AOB_CALL_STATE_INCOMING))
            {
                call_id = pInfo->call_env_info.single_call_info[i].call_id;
                break;
            }
        }
    }
    return call_id;
}

uint8_t bt_svc_lea_uc_server_info_get_call_id_by_conidx_and_type(uint8_t conidx, AOB_CALL_STATE_E call_state)
{
    AOB_MOBILE_INFO_T *pInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);
    uint8_t call_id = AOB_COMMON_INVALID_CALL_ID;
    if (pInfo) {
        for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
        {
            if (pInfo->call_env_info.single_call_info[i].state == call_state)
            {
                call_id = pInfo->call_env_info.single_call_info[i].call_id;
                break;
            }
        }
    }
    return call_id;
}

uint8_t bt_svc_lea_uc_server_info_get_another_valid_call_id(uint8_t call_id, AOB_CALL_ENV_INFO_T *call_info)
{
    uint8_t other_call_id = AOB_COMMON_INVALID_CALL_ID;
    if(call_info){
        for (uint8_t i = 0; i < AOB_COMMON_CALL_MAX_NB_IDS; i++)
        {
            if(call_info->single_call_info[i].call_id == call_id)
            {
                continue;
            }
            if(call_info->single_call_info[i].state != AOB_CALL_STATE_IDLE)
            {
                other_call_id = call_info->single_call_info[i].call_id;
            }
        }
    }
    return other_call_id;
}

bool bt_svc_lea_uc_server_info_get_acc_bond_status(uint8_t conidx, uint8_t type)
{
    AOB_MOBILE_INFO_T *pInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);

    if (pInfo == NULL)
    {
        return false;
    }

    if(type == BLE_AUDIO_ACC_MCC)
    {
        return pInfo->mcc_bond;
    }
    else
    {
        return pInfo->tbc_bond;
    }
}

void bt_svc_lea_uc_server_info_set_acc_bond_status(uint8_t conidx, uint8_t type, bool status)
{
    AOB_MOBILE_INFO_T *pInfo = bt_svc_lea_uc_server_info_get_mobile_info(conidx);

    if (pInfo == NULL)
    {
        return;
    }

    if(type == BLE_AUDIO_ACC_MCC)
    {
        pInfo->mcc_bond = status;
    }
    else if(type == BLE_AUDIO_ACC_TBC)
    {
        pInfo->tbc_bond = status;
    }
}

POSSIBLY_UNUSED static const char* bt_svc_lea_uc_server_info_print_audido_cfg_select(aob_audio_cfg_e aud_cfg)
{

    switch(aud_cfg)
    {
        case AOB_AUD_CFG_TWS_MONO:
            return "TWS_MONO";
        case AOB_AUD_CFG_TWS_STEREO_ONE_CIS:
            return "TWS_STEREO_ONE_CIS";
        case AOB_AUD_CFG_TWS_STEREO_TWO_CIS:
            return "TWS_STEREO_TWO_CIS";
        case AOB_AUD_CFG_FREEMAN_STEREO_ONE_CIS:
            return "FREEMAN_STEREO_ONE_CIS";
        case AOB_AUD_CFG_FREEMAN_STEREO_TWO_CIS:
            return "FREEMAN_STEREO_TWO_CIS";
        default:
            return "INVALID AUD CFG";
    }
}

void bt_svc_lea_uc_server_info_set_audido_cfg_select(aob_audio_cfg_e aud_cfg)
{
    if (aud_cfg >= AOB_AUD_CFG_MAX)
    {
        LOG_E("%s unsupport %d", __func__, aud_cfg);
        return;
    }

    LOG_I("%s %s", __func__, bt_svc_lea_uc_server_info_print_audido_cfg_select(aud_cfg));
    uc_srv_info.audio_cfg_select = aud_cfg;
}

aob_audio_cfg_e bt_svc_lea_uc_server_info_get_audido_cfg_select(void)
{
    return uc_srv_info.audio_cfg_select;
}

void bt_svc_lea_uc_server_dump_core_status(void)
{

    for (uint8_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        // dump mobile state
        AOB_MOBILE_INFO_T *p_mobileInfo =bt_svc_lea_uc_server_info_get_mobile_info(index);

        if (NULL != p_mobileInfo && true == p_mobileInfo->connected)
        {
            POSSIBLY_UNUSED BLE_ADDR_INFO_T bleAddr = p_mobileInfo->peer_ble_addr;
            LOG_I("[BLE Audio]: mobile: %d mute: %d, volume: %d, address: %02x:%02x:%02x:%02x:%02x:%02x",
                p_mobileInfo->conidx, p_mobileInfo->muted, p_mobileInfo->volume,
                bleAddr.addr[0], bleAddr.addr[1], bleAddr.addr[2],bleAddr.addr[3], bleAddr.addr[4], bleAddr.addr[5]);
            //dump ble cis and ase state

            const bes_ble_bap_ascs_ase_t *p_ase = bes_ble_get_ascs_ase_info(p_mobileInfo->conidx);

            if (NULL != p_ase)
            {
                LOG_I("[BLE Audio]: index: %d, cis state: %d, handle: %d", p_mobileInfo->conidx, p_ase->con_lid, p_ase->cis_hdl);
            }
        }
    }
}

void bt_svc_lea_uc_server_open()
{
}

void bt_svc_lea_uc_server_close()
{
}
