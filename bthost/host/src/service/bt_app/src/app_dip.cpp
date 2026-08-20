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
#include "bthost_logger.h"

#ifdef BT_DIP_SUPPORT
#include <stdio.h>
#include "cmsis_os.h"
#include "dip_api.h"
#include "plat_types.h"
#include "app_bt.h"
#include "app_dip.h"
#include "app_bt_func.h"
#include "btapp.h"
#include "sdp_api.h"
#include "me_api.h"
#include "spp_api.h"
#include "bts_tws_channel.h"
#include "bluetooth.h"

#include "bluetooth_nv_mgr.h"

#if defined(IBRT)
#include "bts_bt_conn.h"
#include "bts_bt_if.h"
#include "bts_ibrt_conn.h"
#include "bts_core_if.h"
#include "bts_tws_api.h"
#endif

#if defined(__AI_VOICE__) || defined(BISTO_ENABLED)
#include "app_ai_if.h"
#endif

#if defined(__AI_VOICE__)
#include "ai_thread.h"
#endif

#ifdef WATCH_AI_ENABLED
#include "app_ai_control.h"
#endif

#if defined(NEW_NV_RECORD_ENABLED)
#include "nvrecord_bt.h"
#endif

void app_dip_sync_dip_info(void);

static app_dip_info_queried_callback_func_t dip_info_queried_callback = NULL;

static void app_dip_callback(bt_bdaddr_t *_addr, struct dip_callback_param cb_para)
{
    enum dip_event event = cb_para.event;
    nvrec_btdevicerecord *record = NULL;
    dip_pnp_info_t quired_pnp_info = {0};

    DEBUG_INFO(2,"%s event %d addr :", __func__, event);
    DUMP8_I(_addr->address, BT_ADDR_OUTPUT_PRINT_NUM);

    if (event == DIP_EVENT_SDP_REQ_FAIL)
    {
        DEBUG_VERBOSE(2,"%s DIP req fail", __func__);
        bt_dip_queried_state_t fail = {0};
        fail.error_code = cb_para.p.fail.reason;
        btif_report_bt_event(_addr, BT_EVENT_DIP_QUIRED_FAIL, &fail);
        return;
    }

    if (!nv_record_btdevicerecord_find(_addr, &record))
    {
        nv_record_btdevicerecord_set_pnp_info(record, (dip_pnp_info_t *)&cb_para.p.info);
    }
    else
    {
        DEBUG_WARNING(1,"%s: cant find NV, %2x:%2x:..:%2x", __func__, _addr->address[0], _addr->address[1], _addr->address[5]);
    }

    bt_dip_queried_state_t res = {0};
    btif_report_bt_event(_addr, BT_EVENT_DIP_QUIRED_SUCCESS, &res);

#if defined(BT_SVC_MODULE_IBRT_ENABLED)

    if (TWS_LINK == app_tws_ibrt_get_link_type_by_addr(_addr))
    {
        DEBUG_VERBOSE(1,"%s connect type is TWS", __func__);
        return;
    }

    app_dip_sync_dip_info();
#endif

#if defined(__AI_VOICE__) || defined(BISTO_ENABLED)
    app_ai_if_mobile_connect_handle((void*)_addr);
#endif

#if defined(WATCH_AI_ENABLED)
    app_watch_ai_mobile_connect_handle((void*)_addr);
#endif

    if (dip_info_queried_callback)
    {
        dip_pnp_info_t* pnp_info = btif_dip_get_device_info(_addr);
        if(pnp_info == NULL)
        {
            nv_record_get_pnp_info(_addr, &quired_pnp_info);
            DEBUG_INFO(2,"from nv get pnp_info");
        }
        else
        {
            quired_pnp_info = *pnp_info;
        }
        DEBUG_INFO(2,"%s event %d vend_id 0x%04x prod_id 0x%04x", __func__, event, quired_pnp_info.vend_id, quired_pnp_info.prod_id);
        dip_info_queried_callback(_addr->address, (dip_pnp_info_t *)(&quired_pnp_info));
    }
}

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
void app_dip_sync_info_prepare_handler(uint8_t *buf,
    uint16_t *totalLen, uint16_t *len, uint16_t expectLen)
{
    uint32_t offset = 0;
    dip_pnp_info_t pnp_info;
    bt_bdaddr_t *mobile_addr = NULL;

    ibrt_mobile_info_t *mInfo = bts_bt_sink_conn_get_mobile_info_ext();
    mobile_addr = &(mInfo->mobile_addr);

    bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
    uint8_t connected_mobile_num = bts_bt_conn_get_dev_connected_list(mobile_addr_list);

    for(uint8_t i=0; i<connected_mobile_num; i++)
    {
        mobile_addr = &mobile_addr_list[i];
        nv_record_get_pnp_info(mobile_addr, &pnp_info);
        memcpy(buf+offset, mobile_addr->address, 6);
        offset += 6;
        memcpy(buf+offset, (uint8_t *)&pnp_info, sizeof(pnp_info));
        offset += sizeof(pnp_info);
    }
    *totalLen = *len = offset;
}

void app_dip_sync_info_received_handler(uint8_t *buf, uint16_t length, bool isContinueInfo)
{
    bt_bdaddr_t mobile_addr;
    dip_pnp_info_t pnp_info;
    pnp_info.vend_id = 0;
    uint32_t offset = 0;
    nvrec_btdevicerecord *record = NULL;

    while((length - offset) >= (sizeof(mobile_addr.address) + sizeof(bt_dip_pnp_info_t)))
    {
        memcpy(mobile_addr.address, buf+offset, sizeof(mobile_addr.address));
        offset += sizeof(mobile_addr.address);
        memcpy((uint8_t *)&pnp_info, buf+offset, sizeof(pnp_info));
        offset += sizeof(pnp_info);
        DEBUG_INFO(2, "%s vend_id 0x%x vend_id_source 0x%x addr:", __func__,
            pnp_info.vend_id, pnp_info.vend_id_source);
        DUMP8_I(mobile_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);

        if (BT_IBRT_SLAVE != bts_bt_sink_conn_get_ibrt_role((const bt_bdaddr_t *)&mobile_addr))
        {
            return;
        }
        if (pnp_info.vend_id)
        {
            if (0 != nv_record_btdevicerecord_find(&mobile_addr, &record))
            {
                //update prams to record
                nvrec_btdevicerecord btdevicerecord;
                memset(&btdevicerecord, 0, sizeof(nvrec_btdevicerecord));
                memcpy(btdevicerecord.record.bdAddr.address, mobile_addr.address, sizeof(mobile_addr.address));
                //add new record
                bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_DIP_SYNC_INFO_RECV, (void *)&btdevicerecord);

                if (!nv_record_btdevicerecord_find(&mobile_addr, &record))
                {
                    nv_record_btdevicerecord_set_pnp_info(record, &pnp_info);
                }
            }
            else
            {
                nv_record_btdevicerecord_set_pnp_info(record, &pnp_info);
            }
        }
    }
}

void app_dip_sync_init(void)
{
    TWS_SYNC_USER_T user_app_dip_t = {
        app_dip_sync_info_prepare_handler,
        app_dip_sync_info_received_handler,
        NULL,
        NULL,
        NULL,
    };

    bts_tws_if_register_tws_sync_user(TWS_SYNC_USER_DIP, &user_app_dip_t);
}

void app_dip_sync_dip_info(void)
{
    bts_tws_if_prepare_user_sync_tws_info();
    bts_tws_if_user_sync_tws_info(TWS_SYNC_USER_DIP);
    bts_tws_if_flush_user_sync_tws_info();
}
#endif

static void app_dip_info_queried_default_callback(uint8_t *remote_addr, dip_pnp_info_t *pnp_info)
{
    if (pnp_info)
    {
        DEBUG_INFO(4, "get dip info vendor_id 0x%04x product_id 0x%04x product_version 0x%04x",
                pnp_info->vend_id, pnp_info->prod_id, pnp_info->prod_ver);
    }
    else
    {
        DEBUG_VERBOSE(1, "%s N/A", __func__);
    }
}

void app_dip_register_dip_info_queried_callback(app_dip_info_queried_callback_func_t func)
{
    dip_info_queried_callback = func;
}

void app_dip_init(const bt_dip_pnp_info_t *pnp_info)
{
    btif_dip_init(app_dip_callback, (const dip_pnp_info_t *)pnp_info);

    app_dip_register_dip_info_queried_callback(app_dip_info_queried_default_callback);
}

void app_dip_query_remote_info(const bt_bdaddr_t *addr)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(addr);
    struct dip_callback_param cb_param;
    dip_pnp_info_t pnp_info = {0};
    bool isNvExist = false;

    if (curr_device)
    {
#ifdef BT_SVC_MODULE_IBRT_ENABLED
        if (bts_tws_channel_is_connected() &&
            bts_bt_sink_conn_get_ibrt_role(addr) == BT_IBRT_SLAVE)
        {
            return;
        }
#endif
        pnp_info.vend_id = 0;
        isNvExist = nv_record_get_pnp_info((bt_bdaddr_t *)addr, &pnp_info);

        if (isNvExist && (0 != pnp_info.vend_id))
        {
            cb_param.event = DIP_EVENT_SDP_REQ_SUCCESS;
            cb_param.p.info =  *((struct dip_device_info *)&pnp_info);
            app_dip_callback((bt_bdaddr_t *)addr, cb_param);

            DEBUG_VERBOSE(2, "has dip info vend_id 0x%x vend_id_source 0x%x", pnp_info.vend_id, pnp_info.vend_id_source);
        }
        else
        {
            struct bt_defer_param_t param_a = bt_alloc_param_size(addr, 6);
            bt_exec_async_1(false, (uint32_t)btif_dip_query_remote_info, param_a);
        }
    }
}

#endif

