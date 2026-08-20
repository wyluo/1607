/***************************************************************************
 *
 * @brief Bluetooth Service Low Energy Audio Broadcast Sink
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
#include <string.h>
#include "bt_common_define.h"
#include "cmsis_os.h"
#include "cqueue.h"
#include "list.h"
#include "audioflinger.h"

#include "bes_aob_api.h"

#include "bt_service.h"
#include "bthost_logger.h"
#include "bt_service_dbg.h"
#include "bt_service_buf.h"

#include "bt_svc_lea_bc_sink_api.h"
/*********************external function declaration*************************/

/************************private macro defination***************************/
#define BT_SVC_LEA_BC_SINK_BCAST_ID_EMPTY(bcast_id) (!(bcast_id[0]||bcast_id[1]||bcast_id[2]))

#define BT_SVC_LEA_BC_SINKBCAST_NAME            0x30
#define BT_SVC_LEA_BC_SINK_MANUFACTURER          0xFF

/************************private type defination****************************/
typedef struct
{
    uint8_t  element_len;
    uint8_t  element_type;
    uint16_t company_id;
    uint8_t  volume;
}__attribute__((packed)) bt_svc_lea_bc_sink_metadata_rece_t;

typedef struct
{
    char *     bcast_name;
    uint8_t    bcast_name_len;
    uint16     company_id;
    uint8_t    mfrs_data_len;
    uint8_t*   mfrs_data;
} bt_svc_lea_bc_sink_adv_data_t;

typedef struct
{
    uint8_t       state;
    uint32_t      ch_bf;
    uint8_t       bc_id[3];
    uint8_t       bc_code[16];
    char*         bcast_name;
    uint8_t       sync_policy;
    uint16_t      company_id;
    osMutexId     mutex_id;
    osMutexAttr_t mutex_attr;
    uint8_t       local_volume;
    uint8_t       remote_volume;
    uint8_t       sync_volume;
    void (*user_callback)(bt_svc_lea_bc_sink_event_t *event);
} bt_svc_lea_bc_sink_env_t;

/************************private variable defination************************/
static bt_svc_lea_bc_sink_env_t* bc_sink_env = NULL;

/**********************private function declaration*************************/
static void bt_svc_lea_bc_sink_start(bt_svc_lea_bc_sink_param_t *sink_param);

#ifdef BT_SERVICE_TEST_ENABLE
static uint16_t test_company_id = 0x02B0;
static uint8_t test_broadcast_id[3] = {1,2,3};
static uint8_t test_broadcast_key[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
static const char *test_bcast_name = "BEST_BCAST_TEST";

static void bt_svc_lea_bc_sink_open_cmd_handler(const char* param, uint32_t param_len)
{
    bt_svc_lea_bc_sink_param_t sink_param = {0};
    int encrypt_en;

    if((param) && (param_len))
    {
        LOG_I("[%s][%d]para: %s", __FUNCTION__, __LINE__, (char *)param);
        sscanf((char *)param, "%d", &encrypt_en);
    }

    sink_param.ch_bf = 3;
    memcpy(sink_param.broadcast_id, test_broadcast_id, 3);
    if (encrypt_en)
    {
        memcpy(sink_param.encrypt_key, test_broadcast_key, sizeof(sink_param.encrypt_key));
    }
    sink_param.sync_policy = BT_SVC_LEA_BC_SINK_SYNC_POLICY_BCAST_ID|BT_SVC_LEA_BC_SINK_SYNC_POLICY_COMPANY_ID;
    sink_param.company_id  = test_company_id;
    sink_param.bcast_name  = test_bcast_name;
    sink_param.sync_volume = 1;

    bt_svc_lea_bc_sink_open(&sink_param);
}

static void bt_svc_lea_bc_sink_close_cmd_handler(const char* param, uint32_t param_len)
{
    bt_svc_lea_bc_sink_close();
}

static void bt_svc_lea_bc_sink_set_broadcast_id_cmd_handler(const char* BufPtr, uint32_t BufLen)
{
    uint8_t *cmd_buf = (uint8_t *)BufPtr;
    int broadcast_id1 = 0;
    int broadcast_id2 = 0;
    int broadcast_id3 = 0;

    if((cmd_buf) && (BufLen))
    {
        LOG_I("[%s][%d]para: %s", __FUNCTION__, __LINE__, (char *)cmd_buf);
        sscanf((char *)cmd_buf, "%x:%x:%x",&broadcast_id1,&broadcast_id2,&broadcast_id3);
    }

    test_broadcast_id[0]=(uint8_t)broadcast_id1;
    test_broadcast_id[1]=(uint8_t)broadcast_id2;
    test_broadcast_id[2]=(uint8_t)broadcast_id3;
}

static const bt_svc_base_dbg_cmd_table_t test_cmd_tab[]=
{
    {"bis_sink_open",  bt_svc_lea_bc_sink_open_cmd_handler},
    {"bis_sink_close", bt_svc_lea_bc_sink_close_cmd_handler},

    {"bis_sink_set_broadcast_id", bt_svc_lea_bc_sink_set_broadcast_id_cmd_handler},
};

void bt_svc_lea_bc_sink_cmd_init(void)
{
    bt_svc_base_dbg_cmd_table_add(
        sizeof(test_cmd_tab)/sizeof(test_cmd_tab[0]), test_cmd_tab);
}

void bt_svc_lea_bc_sink_cmd_deinit(void)
{
    bt_svc_base_dbg_cmd_table_delete(test_cmd_tab);
}
#endif /* BT_SERVICE_TEST_ENABLE */

void bt_svc_lea_bc_sink_media_audio_volume_clean(void)
{
    bc_sink_env->local_volume  = BT_SVC_LEA_BC_SINK_VOLUME_INVALID;
    bc_sink_env->remote_volume = BT_SVC_LEA_BC_SINK_VOLUME_INVALID;
}

void bt_svc_lea_bc_sink_media_audio_set_volume(bool source, uint8_t volume)
{
    uint32_t ret;
    uint8_t old_vol;
    uint8_t target_vol;

    ret = af_stream_get_vol(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &old_vol, true);
    if (ret != 0)
    {
        LOG_I("[%s]get_vol error", __FUNCTION__);
        return;
    }

    if (source == BT_SVC_LEA_BC_SINK_LOCAL)
    {
        if (bc_sink_env->local_volume != volume)
        {
            bc_sink_env->local_volume = volume;
        }
        target_vol = bc_sink_env->local_volume;
    }
    else
    {
        if (bc_sink_env->remote_volume != volume)
        {
            bc_sink_env->remote_volume = volume;
        }
        target_vol = bc_sink_env->remote_volume;
    }

    if (old_vol != target_vol)
    {
        af_stream_set_vol(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, target_vol);
    }
}

static void bt_svc_lea_bc_sink_adv_data_unpacket(const uint8_t *buf, uint8_t buf_len, bt_svc_lea_bc_sink_adv_data_t *adv_data_info)
{
    uint8_t data_len = 0;
    uint16  *company_id = NULL;

    while (data_len < buf_len)
    {
        switch(buf[data_len+1])
        {
            case BT_SVC_LEA_BC_SINKBCAST_NAME:
                adv_data_info->bcast_name = (char *)&buf[data_len+2];
                adv_data_info->bcast_name_len = buf[data_len] - 1;
                break;
            case BT_SVC_LEA_BC_SINK_MANUFACTURER:
                company_id = (uint16_t *)&buf[data_len+2];
                adv_data_info->company_id = *company_id;
                adv_data_info->mfrs_data_len = buf[data_len] - 3;
                adv_data_info->mfrs_data     = (uint8_t *)&buf[data_len+4];
                break;
             default:
                LOG_I("unkonw type=0x%x", buf[data_len+1]);
                break;
        }
        data_len += buf[data_len] + 1;
    }
}

static void bt_svc_lea_bc_sink_save_big_info(bt_svc_lea_bc_sink_param_t *sink_param)
{
    uint8_t name_len;

    bc_sink_env->company_id  = sink_param->company_id;
    bc_sink_env->ch_bf       = sink_param->ch_bf;
    bc_sink_env->sync_policy = sink_param->sync_policy;
    memcpy(bc_sink_env->bc_id, sink_param->broadcast_id, 3);
    memcpy(bc_sink_env->bc_code, sink_param->encrypt_key, 16);
    if (sink_param->bcast_name)
    {
        name_len = strlen(sink_param->bcast_name) + 1;
        bc_sink_env->bcast_name = (char *)bt_svc_base_buf_malloc(name_len);
        strcpy(bc_sink_env->bcast_name, sink_param->bcast_name);
    }

    bc_sink_env->mutex_id = osMutexNew(& bc_sink_env->mutex_attr);
    if (!bc_sink_env->mutex_id)
    {
        RUNTIME_ASSERT(0, "[%s][%d] New mutex fail!", __FUNCTION__,  __LINE__);
    }

    LOG_I("[%s][%d]: bc_id:", __FUNCTION__, __LINE__);
    DUMP8_I(bc_sink_env->bc_id, 3);
    LOG_I("[%s][%d]: bc_code:", __FUNCTION__, __LINE__);
    DUMP8_I(bc_sink_env->bc_code, 16);
}

static void bt_svc_lea_bc_sink_clean_big_info(void)
{
    osMutexAcquire(bc_sink_env->mutex_id, osWaitForever);
    if (bc_sink_env && bc_sink_env->bcast_name)
    {
        bt_svc_base_buf_free(bc_sink_env->bcast_name);
    }
    osMutexRelease(bc_sink_env->mutex_id);
    osMutexDelete(bc_sink_env->mutex_id);
}

static bool bt_svc_lea_bc_sink_select_source_handler(const ble_bdaddr_t* addr, uint8_t adv_sid, const uint8_t *bcast_id,
                                                     const uint8_t *adv_data, uint8_t adv_data_len, int8_t rssi)
{
    bool ret = false;
    bt_svc_lea_bc_sink_adv_data_t adv_data_info = {0};
    bt_svc_lea_bc_sink_event_t report_event;

    if (!bc_sink_env)
    {
        return ret;
    }

    osMutexAcquire(bc_sink_env->mutex_id, osWaitForever);
    if ((bc_sink_env->state == BT_SVC_LEA_BC_SINK_STATE_CLOSE))
    {
        LOG_W("[%s][%d]:, state=%d!!", __FUNCTION__, __LINE__, bc_sink_env->state);
        goto RETURN_RESULT;
    }

    LOG_I("sink_select sync_policy= 0x%x,%p,%p,%p,%d", bc_sink_env->sync_policy,
        addr, bcast_id, adv_data, adv_data_len);
    DUMP8_I(addr, 6);

    if (bcast_id) DUMP8_I(bcast_id, 3);
    DUMP8_I(bc_sink_env->bc_id, 3);

    if ((bc_sink_env->sync_policy & BT_SVC_LEA_BC_SINK_SYNC_POLICY_BCAST_ID) &&
        memcmp(bcast_id, bc_sink_env->bc_id, 3))
    {
        goto RETURN_RESULT;
    }

    bt_svc_lea_bc_sink_adv_data_unpacket(adv_data, adv_data_len, &adv_data_info);
    LOG_I("sink_select company_id, rec=0x%x, exp=0x%x", adv_data_info.company_id, bc_sink_env->company_id);
    LOG_I("sink_select bcast_name, exp:%s", bc_sink_env->bcast_name? bc_sink_env->bcast_name:"NULL");
    LOG_I("sink_select bcast_name, rec:name_len=%d", adv_data_info.bcast_name_len);
    if (adv_data_info.bcast_name_len)
    {
        LOG_I("%.*s", adv_data_info.bcast_name_len, adv_data_info.bcast_name);
    }

    if ((bc_sink_env->sync_policy & BT_SVC_LEA_BC_SINK_SYNC_POLICY_COMPANY_ID) &&
        ((!bc_sink_env->company_id) || (bc_sink_env->company_id != adv_data_info.company_id)))
    {
        goto RETURN_RESULT;
    }

    if ((bc_sink_env->sync_policy & BT_SVC_LEA_BC_SINK_SYNC_POLICY_BCAST_NAME) &&
        ((!bc_sink_env->bcast_name) || (adv_data_info.bcast_name_len != strlen(bc_sink_env->bcast_name)) ||
        (memcmp(bc_sink_env->bcast_name, adv_data_info.bcast_name, adv_data_info.bcast_name_len))))
    {
        goto RETURN_RESULT;
    }

    if (adv_data_info.mfrs_data && adv_data_info.mfrs_data_len)
    {
        if (bc_sink_env->user_callback)
        {
            report_event.event_type = BT_SVC_LEA_BC_SINK_EVENT_SINK_ADV_DATA_MANUFACTURER;
            report_event.param.adv_manu_data.data = adv_data_info.mfrs_data;
            report_event.param.adv_manu_data.data_len = adv_data_info.mfrs_data_len;
            bc_sink_env->user_callback(&report_event);
        }
    }
    ret = true;

RETURN_RESULT:
    osMutexRelease(bc_sink_env->mutex_id);

    return ret;
}

static void bt_svc_lea_bc_sink_rece_medadata_handler(uint16_t sync_hdl, const uint8_t *pa_data, uint8_t pa_data_len,
                                                     const bes_ble_bap_bc_big_info_t *big_info)
{
    uint8_t buf_len = 0;
    const uint8_t *buf = NULL;
    bt_svc_lea_bc_sink_metadata_rece_t *metadata = NULL;

    if (!bc_sink_env)
    {
        return;
    }

    osMutexAcquire(bc_sink_env->mutex_id, osWaitForever);
    if (bc_sink_env->state == BT_SVC_LEA_BC_SINK_STATE_CLOSE)
    {
        LOG_W("[%s][%d]:, state=%d!!", __FUNCTION__, __LINE__, bc_sink_env->state);
        goto RETURN_RESULT;
    }

    if (buf_len != sizeof(bt_svc_lea_bc_sink_metadata_rece_t))
    {
        LOG_I("[%s][%d]: %d, %d", __FUNCTION__, __LINE__, buf_len, sizeof(bt_svc_lea_bc_sink_metadata_rece_t));
        DUMP8_I(buf, buf_len);
        goto RETURN_RESULT;
    }

    if (bc_sink_env->sync_volume)
    {
        bt_svc_lea_bc_sink_media_audio_set_volume(BT_SVC_LEA_BC_SINK_REMOTE, metadata->volume);
        LOG_I("[%s][%d]: volume=%d", __FUNCTION__, __LINE__, metadata->volume);
    }

RETURN_RESULT:
    osMutexRelease(bc_sink_env->mutex_id);
}

static void bt_svc_lea_bc_sink_started_handler(uint8_t grp_lid)
{
    bt_svc_lea_bc_sink_event_t report_event = {0};

    if (!bc_sink_env)
    {
        return;
    }

    osMutexAcquire(bc_sink_env->mutex_id, osWaitForever);
    bc_sink_env->state = BT_SVC_LEA_BC_SINK_STATE_STREAM_STARTED;
    LOG_I("[%s][%d]: started! state:%d", __FUNCTION__, __LINE__, bc_sink_env->state);
    if (bc_sink_env->user_callback)
    {
        report_event.event_type = BT_SVC_LEA_BC_SINK_EVENT_STREAM_START;
        bc_sink_env->user_callback(&report_event);
    }
    osMutexRelease(bc_sink_env->mutex_id);
}

static void bt_svc_lea_bc_sink_stoped_handler(uint8_t grp_lid, uint16_t err_code)
{
    bt_svc_lea_bc_sink_event_t report_event = {0};

    if (!bc_sink_env)
    {
        return;
    }

    LOG_I("[%s][%d]: Start! err_code:%x state:%d", __FUNCTION__, __LINE__, err_code, bc_sink_env->state);

    osMutexAcquire(bc_sink_env->mutex_id, osWaitForever);
    if (bc_sink_env->state == BT_SVC_LEA_BC_SINK_STATE_STREAM_STARTED)
    {
        if(bc_sink_env->user_callback)
        {
            report_event.event_type = BT_SVC_LEA_BC_SINK_EVENT_STREAM_STOP;
            bc_sink_env->user_callback(&report_event);
        }
    }

    bt_svc_lea_bc_sink_param_t sink_param;
    sink_param.ch_bf = bc_sink_env->ch_bf;
    memcpy(sink_param.broadcast_id, bc_sink_env->bc_id, sizeof(sink_param.broadcast_id));
    memcpy(sink_param.encrypt_key, bc_sink_env->bc_code, sizeof(sink_param.encrypt_key));
    sink_param.event_callback = bc_sink_env->user_callback;
    if(bc_sink_env->state != BT_SVC_LEA_BC_SINK_STATE_CLOSE)
    {
        LOG_I("[%s][%d]: restart! state:%d", __FUNCTION__, __LINE__, bc_sink_env->state);
        bc_sink_env->state = BT_SVC_LEA_BC_SINK_STATE_OPENED;
        bt_svc_lea_bc_sink_start(&sink_param);
    }
    else
    {
        LOG_I("[%s][%d]: SINK_STATE:%x", __FUNCTION__, __LINE__,bc_sink_env->state);
    }
    osMutexRelease(bc_sink_env->mutex_id);
}

static void bt_svc_lea_bc_sink_scan_state_handler(bool started, uint16_t err_code)
{
    LOG_I("[%s][%d]: Start! scan started:%x err:%x", __FUNCTION__, __LINE__, started, err_code);
    if (!bc_sink_env)
    {
        LOG_E("[%s][%d]: bc_sink_env NULL", __FUNCTION__, __LINE__);
        return;
    }

    if (started == false)
    {
        osMutexAcquire(bc_sink_env->mutex_id, osWaitForever);
        bt_svc_lea_bc_sink_param_t sink_param;
        sink_param.ch_bf = bc_sink_env->ch_bf;
        memcpy(sink_param.broadcast_id, bc_sink_env->bc_id, sizeof(sink_param.broadcast_id));
        memcpy(sink_param.encrypt_key, bc_sink_env->bc_code, sizeof(sink_param.encrypt_key));
        sink_param.event_callback = bc_sink_env->user_callback;
        if(bc_sink_env->state == BT_SVC_LEA_BC_SINK_STATE_OPENED)
        {
            bt_svc_lea_bc_sink_start(&sink_param);
        }
        else
        {
            LOG_I("[%s][%d]: SINK_STATE:%x", __FUNCTION__, __LINE__,bc_sink_env->state);
        }
        osMutexRelease(bc_sink_env->mutex_id);
    }
}

static void bt_svc_lea_bc_sink_pa_state_handler(bool pa_synced, const ble_bdaddr_t *p_addr,
                                                uint8_t ea_sid, uint16_t sync_hdl, uint16_t err_code)
{
    LOG_I("[%s][%d]: Start! pa_sync synced:%x err:%x", __FUNCTION__, __LINE__, pa_synced, err_code);
    if (!bc_sink_env)
    {
        LOG_E("[%s][%d]: bc_sink_env NULL", __FUNCTION__, __LINE__);
        return;
    }

    if (pa_synced == true)
    {
        bc_sink_env->state = BT_SVC_LEA_BC_SINK_STATE_PA_ESTABLISHED;
        LOG_I("[%s][%d]: SINK_STATE:%x", __FUNCTION__, __LINE__,bc_sink_env->state);
    }
}

static void bt_svc_lea_bc_sink_state_handler(bool sink_started, uint16_t sync_hdl, uint8_t grp_lid, uint16_t err_code)
{
    if (sink_started == true)
    {
        bt_svc_lea_bc_sink_started_handler(grp_lid);
    }
    else
    {
        bt_svc_lea_bc_sink_stoped_handler(grp_lid, err_code);
    }
}

static void bt_svc_lea_bc_sink_start(bt_svc_lea_bc_sink_param_t *sink_param)
{
    LOG_I("[%s][%d]: Start!", __FUNCTION__, __LINE__);
    bes_ble_bis_sink_start_param_t param = {0};

    param.ch_bf = sink_param->ch_bf;
    param.bc_id = sink_param->broadcast_id;
    param.bc_code = sink_param->encrypt_key;

    param.evt_cbs.bis_sink_scan_state_cb     = bt_svc_lea_bc_sink_scan_state_handler,
    param.evt_cbs.bis_sink_scan_report_cb    = bt_svc_lea_bc_sink_select_source_handler;
    param.evt_cbs.bis_sink_pa_state_cb       = bt_svc_lea_bc_sink_pa_state_handler;
    param.evt_cbs.bis_sink_big_state_cb      = bt_svc_lea_bc_sink_state_handler;
    param.evt_cbs.bis_sink_pa_report_cb      = bt_svc_lea_bc_sink_rece_medadata_handler;

    bes_ble_bis_sink_start(&param);
}

uint8_t bt_svc_lea_bc_sink_open(bt_svc_lea_bc_sink_param_t *sink_param)
{
    LOG_I("[%s][%d]: Start!", __FUNCTION__, __LINE__);
    if (bc_sink_env)
    {
        LOG_W("[%s][%d]: Start!", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    bc_sink_env = (bt_svc_lea_bc_sink_env_t *)bt_svc_base_buf_malloc(sizeof(bt_svc_lea_bc_sink_env_t));
    if (!bc_sink_env)
    {
        LOG_E("[%s][%d]: malloc fail!", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_INS_RESOURCES;
    }

    // Check module state
    if (bc_sink_env->state != BT_SVC_LEA_BC_SINK_STATE_CLOSE)
    {
        LOG_W("app bis transpond feature is opend, state=%d!!", bc_sink_env->state);
        return BT_SVC_ERROR_STATE;
    }

    // Check input parameter
    if (BT_SVC_LEA_BC_SINK_BCAST_ID_EMPTY(sink_param->broadcast_id))
    {
        LOG_W("[%s][%d]: broadcast_id is invalid!!!", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    if (sink_param->ch_bf == 0)
    {
        LOG_W("[%s][%d]: ch_bf:%d invalid!!!", __FUNCTION__, __LINE__, sink_param->ch_bf);
        sink_param->ch_bf = 3;
    }

    // Save user set big parameter
    bt_svc_lea_bc_sink_save_big_info(sink_param);

    // Clean volume cache info
    bt_svc_lea_bc_sink_media_audio_volume_clean();

    // Start bis sink
    bt_svc_lea_bc_sink_start(sink_param);

    // Initialize module environment variables
    bc_sink_env->state = BT_SVC_LEA_BC_SINK_STATE_OPENED;
    bc_sink_env->user_callback = sink_param->event_callback;

    LOG_I("[%s][%d]: End!", __FUNCTION__, __LINE__);
    return BT_SVC_ERROR_NO;
}

uint8_t bt_svc_lea_bc_sink_close(void)
{
    LOG_I("[%s][%d]: Start!", __FUNCTION__, __LINE__);

    if (!bc_sink_env)
    {
        LOG_W("[%s][%d]: Start!", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    // Check module state
    if (bc_sink_env->state == BT_SVC_LEA_BC_SINK_STATE_CLOSE)
    {
        LOG_W("app bis transpond feature is closed, state=%d!!", bc_sink_env->state);
        return BT_SVC_ERROR_STATE;
    }

    // Deinitialize module environment variables
    bc_sink_env->state = BT_SVC_LEA_BC_SINK_STATE_CLOSE;
    bc_sink_env->user_callback = NULL;

    LOG_I("[%s][%d]: state_closed! state:%d", __FUNCTION__, __LINE__, bc_sink_env->state);

    // Clean bis sink
    bt_svc_lea_bc_sink_clean_big_info();

    // Clean user set big parameter
    bes_ble_bis_sink_stop();

    if (bc_sink_env)
    {
        bt_svc_base_buf_free(bc_sink_env);
        bc_sink_env = NULL;
    }

    LOG_I("[%s][%d]: End!", __FUNCTION__, __LINE__);
    return BT_SVC_ERROR_NO;
}

uint8_t bt_svc_lea_bc_sink_get_info(bt_svc_lea_bc_sink_get_info_t *info)
{
    if (bc_sink_env && info)
    {
        info->state = bc_sink_env->state;
        return BT_SVC_ERROR_NO;
    }

    return BT_SVC_ERROR_PARAM_INVALID;
}

