/***************************************************************************
 *
 * @brief Bluetooth Service Low Energy Audio Broadcast Source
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
#include "cmsis_os.h"
#include "app_utils.h"
#include "cqueue.h"
#include "list.h"
#include "hal_dma.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "audioflinger.h"
#include "bluetooth_ble_api.h"

#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"
#include "bt_service.h"
#include "bthost_logger.h"
#include "bt_service_dbg.h"
#include "bt_service_buf.h"
#include "bt_service_thread.h"
#include "bts_bt_api.h"

/*********************external function declaration*************************/

/************************private macro defination***************************/
#define BT_SVC_LEA_BC_SRC_BCAST_ID_EMPTY(bcast_id) (!(bcast_id[0]||bcast_id[1]||bcast_id[2]))

//max times for each thread call read_pcm_data
#define BT_SVC_LEA_BC_SRC_MAX_READ_PCM_CNT   6

/// Add the btc cache threshold of mute packet
#define BT_SVC_LEA_BC_SRC_BTC_CACHE_THRESHOLD   5
#define BT_SVC_LEA_BC_SRC_BTC_CACHE_REFRESH_BIT 7

/// input pcm cache size
#define BT_SVC_LEA_BC_SRC_CACHE_NUM             6

/// buffer param
#define BT_SVC_LEA_BC_SRC_FETCH_PCM_BUFF_SIZE   (1024*5)
#define BT_SVC_LEA_BC_SRC_INPUT_PCM_QUEUE_SIZE  (1024*20)
#define BT_SVC_LEA_BC_SRC_LC3_CACHE_NUM         6

/// local audio play param
#define BT_SVC_LEA_BC_SRC_DEF_VOLUME            TGT_VOLUME_LEVEL_7
#define BT_SVC_LEA_BC_SRC_LOCAL_STREAM_MAX      2
#define BT_SVC_LEA_BC_SRC_PLAY_INTERVAL_MS      10  //af DMA irq interval
#define BT_SVC_LEA_BC_SRC_LC3_CODEC_DELAY_US    2500    //lc3 encode decode delay

/// codec param
#define BT_SVC_LEA_BC_SRC_CODEC_SAMPLE_RATE     AUD_SAMPRATE_48000
#define BT_SVC_LEA_BC_SRC_CODEC_LC3_BIT         AUD_BITS_16
#define BT_SVC_LEA_BC_SRC_CODEC_LC3_FRAME_MS    10

//bis adv data type
#define BT_SVC_LEA_BC_SRC_BCAST_NAME            0x30
#define BT_SVC_LEA_BC_SRC_BCAST_NAME_MAX        10
#define BT_SVC_LEA_BC_SRC_MANUFACTURER          0xFF
#define BT_SVC_LEA_BC_SRC_ADV_USER_DATA_MAX     20

/// big param
#define BT_SVC_LEA_BC_SRC_NUM_SUBGRP            1
#define BT_SVC_LEA_BC_SRC_ISO_INTERVAL_US       20000
#define BT_SVC_LEA_BC_SRC_SDU_INTERVAL_US       10000
#define BT_SVC_LEA_BC_SRC_PDU_MAX               251
#define BT_SVC_LEA_BC_SRC_BIG_TEST              1
#define BT_SVC_LEA_BC_SRC_NSE                   6
#define BT_SVC_LEA_BC_SRC_BN                    2
#define BT_SVC_LEA_BC_SRC_IRC                   3
#define BT_SVC_LEA_BC_SRC_PTO                   0
#define BT_SVC_LEA_BC_SRC_PRES_DELAY_US         40000   //trigger delay time
#define BT_SVC_LEA_BC_SRC_MAX_TRANS_LATENCY_MS  40
#define BT_SVC_LEA_BC_SRC_RTN                   2
#define BT_SVC_LEA_BC_SRC_VENDER_METADATA       0xFF

/// stream param
#define BT_SVC_LEA_BC_SRC_REMOT_STREAM_MAX      3
#define BT_SVC_LEA_BC_SRC_STREAM_MAX_CH         2
#define BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM  1
#define BT_SVC_LEA_BC_SRC_CODEC_ID              "\x06\0x00\0x00\0x00\0x00"
#define BT_SVC_LEA_BC_SRC_SAMPLE_FREQ           BES_BLE_GAF_SAMPLE_FREQ_48000
#define BT_SVC_LEA_BC_SRC_FRAM_DUR              BES_BLE_GAFFRAME_DUR_10MS
#define BT_SVC_LEA_BC_SRC_FRAME_OCTET           100

/************************private type defination****************************/
typedef struct
{
    uint16_t context_bf;
    uint8_t  metadata_len;
    uint8_t  element_len;
    uint8_t  element_type;
    uint16_t company_id;
    uint8_t  volume;
}__attribute__((packed)) bt_svc_lea_bc_src_metadata_send_t;

typedef struct
{
    char *     bcast_name;
    uint8_t    bcast_name_len;
    uint16     company_id;
    uint8_t    mfrs_data_len;
    uint8_t*   mfrs_data;
} bt_svc_lea_bc_src_adv_data_t;

typedef struct
{
    // input stream info
    uint8_t       stream_lid;
    CQueue        input_pcm_queue;
    CQueue        send_pcm_queue;
    osMutexId     mutex_id;
    osMutexAttr_t mutex_attr;
    bt_svc_lea_bc_src_stream_param_t stream_param;
    //codec info
    uint32_t      en_frame_pcm_size;
    void*         codec;
    bt_svc_lea_bc_src_codec_param_t  codec_param;
    bt_svc_lea_bc_src_buff_list_t lc3_data_list;
    // local paly size
    uint32_t      local_frame_size;
    // bis info
    uint8_t       btc_cache_num;
    bes_ble_bis_src_stream_param_t bis_stream_param;
} bt_svc_lea_bc_src_stream_info_t;

typedef struct
{
    // bis transpond state, see@BT_SVC_LEA_BC_SRC_STATE_E
    uint8_t     state;
    // bis transpond input source type, see@BT_SVC_DATA_PATH_TYPE_E
    uint8_t     input_type;
    uint8_t     sync_volume;

    /// creat bis param
    uint8_t     bis_stream_num;
    uint8_t     stream_max_channel;
    uint32_t    big_trans_latency;
    uint32_t    subgrp_location_bf;
    uint16_t    bcast_name;
    bes_ble_bis_src_big_param_t big_parameter;
    uint16_t    company_id;
    uint8_t     adv_data_len;
    uint8_t     adv_data[200];

    /// local and remote audio sync
    bool        first_frame_send;
    bool        local_triggered;

    /// stream info param
    bool        bis_data_out_start;
    uint8_t     data_tran_mode;
    uint8_t     stream_num;
    uint8_t     local_play_stream_num;
    uint8_t     remote_play_stream_num;
    uint8_t     *local_audio_temp_buf;
    uint8_t     *fetch_pcm_buf;
    uint32_t    input_pcm_buf_size;
    uint8_t     src_playback_vol;
    bt_svc_lea_bc_src_stream_info_t stream_info[BT_SVC_LEA_BC_SRC_STREAM_MAX+1];
    bt_svc_lea_bc_src_stream_info_t* local_play_stream[BT_SVC_LEA_BC_SRC_LOCAL_STREAM_MAX];
    bt_svc_lea_bc_src_stream_info_t* remote_play_stream[BT_SVC_LEA_BC_SRC_REMOT_STREAM_MAX];
    uint32_t (*read_data_cb)(uint8_t stream_idx, uint8_t *data, uint16_t data_len);
    void (*start_cache_cb)(uint8_t cache_num);

    bt_svc_lea_bc_src_metadata_send_t send_metadata;

    bt_svc_lea_bc_src_input_func_t input_func;
    void (*user_callback)(bt_svc_lea_bc_src_event_t *param);
    //os relate
    osMutexId      mutex_id;
    osMutexAttr_t  mutex_attr;
} bt_svc_lea_bc_src_env_t;

/************************private variable defination************************/
static bt_svc_lea_bc_src_env_t *bc_src_env = NULL;

/**********************private function declaration*************************/
static void bt_svc_lea_bc_src_local_play_trigger(uint32_t bis_send_current_time);

#ifdef BT_SERVICE_TEST_ENABLE
static int test_input_src = 0;
static int test_play_mode = 0;
static uint16_t test_company_id = 0x02B0;
static uint8_t test_broadcast_id[3] = {1,2,3};
static uint8_t test_broadcast_key[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
static const char *test_bcast_name = "BEST_BCAST_TEST";

static void bt_svc_lea_bc_src_open_cmd_handler(const char* BufPtr, uint32_t BufLen)
{
    uint8_t *cmd_buf = (uint8_t *)BufPtr;
    int input_type;
    int encrypt_en;
    bt_svc_lea_bc_src_param_t tran_param = {0};

    if((cmd_buf) && (BufLen))
    {
        LOG_I("[%s][%d]para: %s", __FUNCTION__, __LINE__, (char *)cmd_buf);
        sscanf((char *)cmd_buf, "%d|%d|%d", &input_type, &test_play_mode,&encrypt_en);
    }

    switch (input_type)
    {
    case 0:
        test_input_src = BT_SVC_AUD_PATH_LINEIN;
        break;
    case 1:
        test_input_src = BT_SVC_AUD_PATH_A2DP;
        break;
    case 2:
        test_input_src = BT_SVC_AUD_PATH_USB;
        break;
    case 3:
        test_input_src = BT_SVC_AUD_PATH_WIFI;
        break;
    default:
        test_input_src = BT_SVC_AUD_PATH_MAX;
        LOG_D("unkonw open param!");
    }

    tran_param.input_type = test_input_src;
    tran_param.input_mode = test_play_mode;
    memcpy(tran_param.broadcast_id, test_broadcast_id, 3);
    tran_param.encrypt_enable = encrypt_en;
    tran_param.company_id = test_company_id;
    tran_param.bcast_name = test_bcast_name;
    tran_param.sync_volume       = 1;
    if (encrypt_en)
    {
        memcpy(tran_param.encrypt_key, test_broadcast_key, sizeof(tran_param.encrypt_key));
    }

    bt_svc_lea_bc_src_open(&tran_param);
}

static void bt_svc_lea_bc_src_close_cmd_handler(const char* BufPtr, uint32_t BufLen)
{
    bt_svc_lea_bc_src_close();
}

static void bt_svc_lea_bc_src_stream_start_cmd_handler(const char* BufPtr, uint32_t BufLen)
{
    switch (test_input_src)
    {
    case BT_SVC_AUD_PATH_LINEIN:
        bt_svc_lea_bc_src_stream(true);
        break;
    case BT_SVC_AUD_PATH_WIFI:
        break;
    case BT_SVC_AUD_PATH_A2DP:
        break;
    default:
        LOG_D("unkonw open param!");
    }
}

static void bt_svc_lea_bc_src_stream_stop_cmd_handler(const char* BufPtr, uint32_t BufLen)
{
    switch (test_input_src)
    {
    case BT_SVC_AUD_PATH_LINEIN:
        bt_svc_lea_bc_src_stream(false);
        break;
    default:
        LOG_D("unkonw open param!");
    }
}

static void bt_svc_lea_bc_src_set_volume_cmd_handler(const char* BufPtr, uint32_t BufLen)
{
    uint8_t *cmd_buf = (uint8_t *)BufPtr;
    int volume = 0;

    if((cmd_buf) && (BufLen))
    {
        LOG_I("[%s][%d]para: %s", __FUNCTION__, __LINE__, (char *)cmd_buf);
        sscanf((char *)cmd_buf, "%d", &volume);
    }
    bt_svc_lea_bc_src_set_volume(BT_SVC_LEA_BC_SRC_VOL_ABS, volume);
}

static void bt_svc_lea_bc_src_set_broadcast_id_cmd_handler(const char* BufPtr, uint32_t BufLen)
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

void bt_svc_lea_bc_src_stop_bt_src(void)
{
    LOG_I("%s",__func__);
    bt_svc_lea_bc_src_stream(false);
    bt_svc_lea_bc_src_close();
    bt_svc_lea_bc_src_stream(true);
}

static void bt_svc_lea_bc_src_start_bt_src_cmd_handler(const char* BufPtr, uint32_t BufLen)
{
    bc_src_env->input_func.stream_set(true);
}

static void bt_svc_lea_bc_src_stop_bt_src_cmd_handler(const char* BufPtr, uint32_t BufLen)
{
    bc_src_env->input_func.stream_set(false);
}

static void bt_svc_lea_bc_src_assert_handler(const char* BufPtr, uint32_t BufLen)
{
    RUNTIME_ASSERT(0,"bt_svc_lea_bc_src_assert");
}

static const bt_svc_base_dbg_cmd_table_t test_cmd_tab[]=
{
    {"bis_src_open",         bt_svc_lea_bc_src_open_cmd_handler},
    {"bis_src_close",        bt_svc_lea_bc_src_close_cmd_handler},
    {"bis_src_stream_start", bt_svc_lea_bc_src_stream_start_cmd_handler},
    {"bis_src_stream_stop",  bt_svc_lea_bc_src_stream_stop_cmd_handler},
    {"bis_src_set_volume",   bt_svc_lea_bc_src_set_volume_cmd_handler},
    {"bis_src_set_broadcast_id",   bt_svc_lea_bc_src_set_broadcast_id_cmd_handler},

    {"bis_src_start_bt_src",     bt_svc_lea_bc_src_start_bt_src_cmd_handler},
    {"bis_src_stop_bt_src",      bt_svc_lea_bc_src_stop_bt_src_cmd_handler},
    {"bis_src_assert",           bt_svc_lea_bc_src_assert_handler},
};

void bt_svc_lea_bc_src_cmd_init(void)
{
    bt_svc_base_dbg_cmd_table_add(
        sizeof(test_cmd_tab)/sizeof(test_cmd_tab[0]), test_cmd_tab);
}

void bt_svc_lea_bc_src_cmd_deinit(void)
{
    bt_svc_base_dbg_cmd_table_delete(test_cmd_tab);
}
#endif /* BT_SERVICE_TEST_ENABLE */

static int bt_svc_lea_bc_src_prefetch_EnCQueue(CQueue *Q, CQItemType *e, unsigned int len)
{
    Q->len += len;
    uint32_t bytesToTheEnd = Q->size - Q->write;
    if (bytesToTheEnd > len)
    {
        Q->write += len;
    }
    else
    {
        Q->write = len - bytesToTheEnd;
    }

    return CQ_OK;
}

/*********************************
* Bes bis src api interaction part
**********************************/
static uint8_t bt_svc_lea_bc_src_adv_data_packet(uint8_t *buf, bt_svc_lea_bc_src_adv_data_t *adv_data_info)
{
    uint8_t data_len = 0;
    uint16  *company_id = NULL;

    if (adv_data_info->bcast_name)
    {
        buf[data_len]     = strlen(adv_data_info->bcast_name) + 1;
        buf[data_len + 1] = BT_SVC_LEA_BC_SRC_BCAST_NAME;
        memcpy(&buf[data_len + 2], adv_data_info->bcast_name, strlen(adv_data_info->bcast_name));
    }
    data_len += buf[data_len]+1;

    if (adv_data_info->company_id)
    {
        company_id = (uint16_t *)&buf[data_len + 2];
        buf[data_len]     = adv_data_info->mfrs_data_len + 3;
        buf[data_len + 1] = BT_SVC_LEA_BC_SRC_MANUFACTURER;
        company_id = (uint16_t *)&buf[data_len + 2];
        *company_id = adv_data_info->company_id;
        memcpy(&buf[data_len + 4], adv_data_info->mfrs_data, adv_data_info->mfrs_data_len);
    }
    data_len += buf[data_len]+1;

    return data_len;
}

static void bt_svc_lea_bc_src_stream_read_data_ind(uint8_t stream_id, uint8_t **data,
                                                           uint16_t *data_len, uint8_t cache_num)
{
    bt_svc_lea_bc_src_stream_info_t *stream = NULL;

    //May muti thread call func,so protect env the entire process
    if(bc_src_env)
    {
        stream = bc_src_env->remote_play_stream[stream_id];
    }

    if ((!bc_src_env) || (!stream) || (bc_src_env->state != BT_SVC_LEA_BC_SRC_STATE_STREAM_STARTED))
    {
        *data = NULL;
        *data_len = 0;
        return;
    }

    if ((!bc_src_env) || (!bc_src_env->bis_data_out_start))
    {
        if (bt_svc_lea_bc_src_buf_list_get_data_pkt_num(&stream->lc3_data_list) < BT_SVC_LEA_BC_SRC_LC3_CACHE_NUM)
        {
            *data = NULL;
            *data_len = 0;
            return;
        }
        else
        {
            bc_src_env->bis_data_out_start = 1;
        }
    }

    stream->btc_cache_num = cache_num | (1<<BT_SVC_LEA_BC_SRC_BTC_CACHE_REFRESH_BIT);

    bt_svc_base_thread_send_signal();

    *data = bt_svc_lea_bc_src_buf_list_get_data_packet(&stream->lc3_data_list, data_len);
}

static void bt_svc_lea_bc_src_stream_buf_free_ind(uint8_t stream_id, uint8_t *buf)
{
    bt_svc_lea_bc_src_stream_info_t *stream = NULL;

    stream = bc_src_env->remote_play_stream[stream_id];
    if ((!buf) ||
        (!stream) ||
        (bc_src_env->state != BT_SVC_LEA_BC_SRC_STATE_STREAM_STARTED))
    {
        return;
    }

    bt_svc_lea_bc_src_buf_list_push_free_packet(&stream->lc3_data_list, buf);

    if ((!bc_src_env->first_frame_send) && (bc_src_env->local_play_stream_num))
    {
        uint32_t anchor_time;
        anchor_time = bes_ble_bis_src_get_stream_anchor_time(0, stream_id);
        bt_svc_lea_bc_src_local_play_trigger(anchor_time);
        bc_src_env->first_frame_send = 1;
    }
}

static void bt_svc_lea_bc_src_stream_start_ind(uint8_t stream_id, bes_ble_bis_src_started_param_t *param)
{
    bc_src_env->big_trans_latency = param->big_trans_latency;
}

static void bt_svc_lea_bc_src_stream_stop_ind(uint8_t stream_id)
{
}

static bes_ble_bis_src_start_param_t bt_svc_lea_bc_src_bis_src_event_cb =
{
    .bis_stream_get_data      = bt_svc_lea_bc_src_stream_read_data_ind,
    .bis_stream_get_buf_free  = bt_svc_lea_bc_src_stream_buf_free_ind,
    .bis_stream_start_ind     = bt_svc_lea_bc_src_stream_start_ind,
    .bis_stream_stop_ind      = bt_svc_lea_bc_src_stream_stop_ind,
};

static void bt_svc_lea_bc_src_save_big_info(bt_svc_lea_bc_src_param_t *param_info)
{
    uint8_t adv_data_len = 0;
    bt_svc_lea_bc_src_adv_data_t adv_data_info = {0};

    memcpy(bc_src_env->big_parameter.bcast_id, param_info->broadcast_id, 3);
    bc_src_env->big_parameter.encrypted = param_info->encrypt_enable;
    memcpy(bc_src_env->big_parameter.bcast_code, param_info->encrypt_key, 16);
    bc_src_env->company_id = param_info->company_id;
    adv_data_info.bcast_name = (char *)param_info->bcast_name;
    adv_data_info.company_id = param_info->company_id;
    adv_data_info.mfrs_data_len = param_info->adv_mfrs_data_len;
    adv_data_info.mfrs_data = param_info->adv_mfrs_data;

    LOG_I("[%s][%d]: sink, bc_id:", __FUNCTION__, __LINE__);
    DUMP8_I(param_info->broadcast_id, 3);
    LOG_I("[%s][%d]: sink, bc_code: en=%d", __FUNCTION__, __LINE__, param_info->encrypt_enable);
    DUMP8_I(param_info->encrypt_key, 16);

    if (adv_data_info.bcast_name)
    {
        // adv length:1 byte, adv type: 1byte, name leng: string length + '\0'
        adv_data_len += strlen(adv_data_info.bcast_name) + 3;
    }

    if (adv_data_info.company_id)
    {
        //adv length:1 byte, adv type: 1byte, company_id: 2 byte, user data: user_data_len
        adv_data_len += sizeof(adv_data_info.company_id) +2;
        if ((adv_data_info.mfrs_data_len) && (adv_data_info.mfrs_data))
        {
            adv_data_len += adv_data_info.mfrs_data_len;
        }
    }

    if (adv_data_len)
    {
        bc_src_env->adv_data_len = bt_svc_lea_bc_src_adv_data_packet(bc_src_env->adv_data, &adv_data_info);
    }
    else
    {
        bc_src_env->adv_data_len = 0;
    }
}

static void bt_svc_lea_bc_src_clean_big_info(void)
{
    memset(bc_src_env->big_parameter.bcast_id, 0, 3);
    bc_src_env->big_parameter.encrypted = 0;
    memset(bc_src_env->big_parameter.bcast_code, 0, 16);
    bc_src_env->company_id = 0;
    bc_src_env->adv_data_len = 0;
}

static void bt_svc_lea_bc_src_set_big_param(uint8_t big_lid, uint8_t stream_num)
{
    bes_ble_bis_src_big_param_t *big_param = &bc_src_env->big_parameter;

    big_param->nb_streams    = stream_num;
    big_param->nb_subgroups  = BT_SVC_LEA_BC_SRC_NUM_SUBGRP;
    big_param->sdu_intv_us   = BT_SVC_LEA_BC_SRC_SDU_INTERVAL_US * BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM;
    big_param->max_sdu       = BT_SVC_LEA_BC_SRC_FRAME_OCTET * BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM * bc_src_env->stream_max_channel;
    big_param->pres_delay_us = BT_SVC_LEA_BC_SRC_PRES_DELAY_US;
    big_param->test          = BT_SVC_LEA_BC_SRC_BIG_TEST;

    if (big_param->test)
    {
        big_param->test_big_param.iso_intv_frame = BT_SVC_LEA_BC_SRC_ISO_INTERVAL_US/1000*8/10;
        big_param->test_big_param.nse     = BT_SVC_LEA_BC_SRC_NSE;
        big_param->test_big_param.max_pdu = (big_param->max_sdu > BT_SVC_LEA_BC_SRC_PDU_MAX)? BT_SVC_LEA_BC_SRC_PDU_MAX : big_param->max_sdu;
        big_param->test_big_param.bn      = BT_SVC_LEA_BC_SRC_BN;
        big_param->test_big_param.irc     = BT_SVC_LEA_BC_SRC_IRC;
        big_param->test_big_param.pto     = BT_SVC_LEA_BC_SRC_PTO;
    }
    else
    {
        big_param->big_param.max_tlatency_ms = BT_SVC_LEA_BC_SRC_MAX_TRANS_LATENCY_MS;
        big_param->big_param.rtn             = BT_SVC_LEA_BC_SRC_RTN;
    }

    if (bc_src_env->adv_data_len)
    {
        big_param->adv_data_len = bc_src_env->adv_data_len;
        big_param->adv_data = bc_src_env->adv_data;
    }

    bes_ble_bis_src_set_big_param(big_lid, big_param);

}

static void bt_svc_lea_bc_src_set_subgroup_param(uint8_t big_lid, uint8_t subgrp_lid)
{
    bes_ble_bis_src_subgrp_param_t subgrp_param = {0};

    subgrp_param.sgrp_lid = subgrp_lid;
    memcpy(subgrp_param.codec_id, BT_SVC_LEA_BC_SRC_CODEC_ID, sizeof(BT_SVC_LEA_BC_SRC_CODEC_ID));
    subgrp_param.frame_octet   = BT_SVC_LEA_BC_SRC_FRAME_OCTET;
    subgrp_param.sampling_freq = BT_SVC_LEA_BC_SRC_SAMPLE_FREQ;
    subgrp_param.frame_dur     = BT_SVC_LEA_BC_SRC_FRAM_DUR;
    subgrp_param.frames_sdu    = BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM;
    subgrp_param.context_bf    = BES_BLE_GAF_CONTEXT_TYPE_MEDIA;
    subgrp_param.location_bf   = bc_src_env->subgrp_location_bf;

    bc_src_env->send_metadata.context_bf   = BES_BLE_GAF_CONTEXT_TYPE_MEDIA;
    bc_src_env->send_metadata.metadata_len = sizeof(bc_src_env->send_metadata)-
        sizeof(bc_src_env->send_metadata.context_bf) - sizeof(bc_src_env->send_metadata.metadata_len);
    bc_src_env->send_metadata.element_len  = bc_src_env->send_metadata.metadata_len - 1;
    bc_src_env->send_metadata.element_type = BT_SVC_LEA_BC_SRC_VENDER_METADATA;
    bc_src_env->send_metadata.company_id   = bc_src_env->company_id;
    bc_src_env->send_metadata.volume       = bc_src_env->src_playback_vol;

    if (bc_src_env->sync_volume)
    {
        subgrp_param.add_metadata_len = bc_src_env->send_metadata.metadata_len;
        subgrp_param.add_metadata_data = &bc_src_env->send_metadata.element_len;
    }

    bes_ble_bis_src_set_subgrp_param(big_lid, &subgrp_param);
}

static void bt_svc_lea_bc_src_set_stream_param(uint8_t big_lid, uint8_t subgrp_lid)
{
    bt_svc_lea_bc_src_stream_info_t *stream_info_p = NULL;

    for (int i=0; i<bc_src_env->remote_play_stream_num; i++)
    {
        stream_info_p = bc_src_env->remote_play_stream[i];
        if ((stream_info_p->stream_param.playback_dev == BT_SVC_LEA_BC_SRC_ONLY_REMOTE)
            || (stream_info_p->stream_param.playback_dev == BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE))
        {
            stream_info_p->bis_stream_param.sgrp_lid = subgrp_lid;
            bes_ble_bis_src_set_stream_param(big_lid, &stream_info_p->bis_stream_param);
        }
    }
}

uint8_t bt_svc_lea_bc_src_send_start(bt_svc_lea_bc_src_stream_info_t *stream_info)
{
    uint8_t channel_num;
    bt_svc_lea_bc_src_stream_info_t* temp_stream=NULL;

    bc_src_env->bis_stream_num = bc_src_env->remote_play_stream_num;

    bt_svc_lea_bc_src_set_big_param(0, bc_src_env->bis_stream_num);
    bt_svc_lea_bc_src_set_subgroup_param(0, 0);
    bt_svc_lea_bc_src_set_stream_param(0, 0);

    for (int i=0; i < bc_src_env->bis_stream_num; ++i)
    {
        temp_stream = bc_src_env->remote_play_stream[i];
        channel_num = temp_stream->stream_param.channel_num;
        temp_stream->btc_cache_num = 0;
        temp_stream->lc3_data_list.pack_num = BT_SVC_LEA_BC_SRC_LC3_CACHE_NUM;
        temp_stream->lc3_data_list.pack_size = BT_SVC_LEA_BC_SRC_FRAME_OCTET * channel_num * BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM;
        bt_svc_lea_bc_src_buf_list_creat(&temp_stream->lc3_data_list);
    }

    bes_ble_bis_src_start(0, &bt_svc_lea_bc_src_bis_src_event_cb);

    return BT_SVC_ERROR_NO;
}

uint8_t bt_svc_lea_bc_src_send_stop(void)
{
    bes_ble_bis_src_stop(0);
    for (int i=0; i < bc_src_env->bis_stream_num; ++i)
    {
        bt_svc_lea_bc_src_buf_list_destroy(&bc_src_env->remote_play_stream[i]->lc3_data_list);
    }
    bc_src_env->bis_stream_num = 0;

    return BT_SVC_ERROR_NO;
}


/*********************************
* app bis transpond main part
**********************************/
static void bt_svc_lea_bc_src_local_play_trigger(uint32_t bis_anchor_time)
{
    uint32_t expected_play_time;
    uint32_t bis_current_time = btdrv_reg_op_bt_time_to_bts(btdrv_reg_op_syn_get_curr_ticks(),624);

    if (!bc_src_env->local_play_stream_num)
    {
        LOG_I("no local play audio stream, not audio sync");
        return;
    }
    LOG_I("anchor_time=%u, current_time=%u", bis_anchor_time, bis_current_time);

    if (bis_anchor_time < bis_current_time)
    {
        bis_anchor_time += BT_SVC_LEA_BC_SRC_ISO_INTERVAL_US;
    }

    expected_play_time = bis_anchor_time + bc_src_env->big_trans_latency +
                         bc_src_env->big_parameter.pres_delay_us + BT_SVC_LEA_BC_SRC_LC3_CODEC_DELAY_US +
                         BT_SVC_LEA_BC_SRC_ISO_INTERVAL_US;

    LOG_I("current_bt_time %u expected_bt_time %u big_trans_latency %u, %u",
          bis_current_time, expected_play_time, bc_src_env->big_trans_latency, bc_src_env->big_parameter.sdu_intv_us);

    bt_svc_lea_bc_src_media_audio_trigger(expected_play_time);
}

static void bt_svc_lea_bc_src_local_play_retrigger()
{
    uint32_t curr_bt_time = btdrv_reg_op_bt_time_to_bts(btdrv_reg_op_syn_get_curr_ticks(),624);;
    uint32_t anchor_time;

    if (curr_bt_time > (bt_svc_lea_bc_src_media_audio_get_start_play_time() + 5000))
    {
        LOG_I("%s retrigger once again !!!!",__func__);

        anchor_time = bes_ble_bis_src_get_stream_anchor_time(0, 0);
        bt_svc_lea_bc_src_local_play_trigger(anchor_time);
    }
}

static uint32_t bt_svc_lea_bc_src_local_play_read_data(uint8_t *data_buf, uint32_t data_len)
{
    uint32_t stream_pcm_len_0=0, stream_pcm_len_1=0;

    if (!bc_src_env->local_play_stream_num)
    {
        return 0;
    }

    if (!bc_src_env->bis_data_out_start)
    {
        return 0;
    }

    if (bc_src_env->local_play_stream_num == 1)
    {
        osMutexAcquire(bc_src_env->local_play_stream[0]->mutex_id, osWaitForever);
        if (CQ_OK != DeCQueue(&bc_src_env->local_play_stream[0]->input_pcm_queue, data_buf, data_len))
        {
            LOG_E("local read data fail, q_len=%d, read_len=%d",
                  LengthOfCQueue(&bc_src_env->local_play_stream[0]->input_pcm_queue), data_len);
        }
        osMutexRelease(bc_src_env->local_play_stream[0]->mutex_id);
    }
    else
    {
        int ret;
        uint32_t output_buf_idx,temp_buf_idx;
        uint8_t bits_depth = bc_src_env->local_play_stream[0]->stream_param.bits_depth/8;
        uint32_t frame_size = data_len/2;

        osMutexAcquire(bc_src_env->local_play_stream[0]->mutex_id, osWaitForever);
        stream_pcm_len_0 = LengthOfCQueue(&bc_src_env->local_play_stream[0]->input_pcm_queue);
        osMutexRelease(bc_src_env->local_play_stream[0]->mutex_id);

        osMutexAcquire(bc_src_env->local_play_stream[1]->mutex_id, osWaitForever);
        stream_pcm_len_1 = LengthOfCQueue(&bc_src_env->local_play_stream[1]->input_pcm_queue);
        osMutexRelease(bc_src_env->local_play_stream[1]->mutex_id);
        if ((stream_pcm_len_0 < frame_size) || (stream_pcm_len_1 < frame_size))
        {
            LOG_E("local read data fail,len_stream0=%d, len_cstream1=%d, read_len=%d",
                stream_pcm_len_0, stream_pcm_len_1, frame_size);
            return 0;
        }

        /// read stream audio data save to af buf
        for (int i=0; i<BT_SVC_LEA_BC_SRC_LOCAL_STREAM_MAX; ++i)
        {
            // read pcm data form input_pcm_queue
            osMutexAcquire(bc_src_env->local_play_stream[i]->mutex_id, osWaitForever);
            ret = DeCQueue(&bc_src_env->local_play_stream[i]->input_pcm_queue,
                bc_src_env->local_audio_temp_buf, frame_size);
            osMutexRelease(bc_src_env->local_play_stream[i]->mutex_id);

            // save pcm data to af play buffer
            // Cross-saving of multi-channel audio data
            if (ret == CQ_OK)
            {
                output_buf_idx = 0;
                temp_buf_idx = 0;
                for (uint32_t j=0; j<frame_size/bits_depth; ++j)
                {
                    output_buf_idx = i*bits_depth+j*(bits_depth*BT_SVC_LEA_BC_SRC_LOCAL_STREAM_MAX);
                    temp_buf_idx   = j*bits_depth;
                    for (int n=0 ; n<bits_depth; ++n)
                    {
                        data_buf[output_buf_idx+n] =  bc_src_env->local_audio_temp_buf[temp_buf_idx+n];
                    }
                }
            }
            else
            {
                LOG_E("local read data fail,ret=%d", ret);
            }
        }

    }

    bt_svc_base_thread_send_signal();

    return data_len;
}

static void bt_svc_lea_bc_src_local_play_triggered()
{
    bc_src_env->local_triggered = true;
}

static void bt_svc_lea_bc_src_local_paly_stream_param_get(bt_svc_lea_bc_src_media_param_t *media_param)
{
    bt_svc_lea_bc_src_stream_info_t *stream_info_p = NULL;

    media_param->external_trig       = (bc_src_env->remote_play_stream_num != 0)? true:false;
    media_param->volume_level        = bc_src_env->src_playback_vol;
    media_param->play_read_data_cb   = bt_svc_lea_bc_src_local_play_read_data;
    media_param->play_prompt_data_cb = bt_svc_lea_bc_src_prompt_data_get;
    media_param->triggered_cb        = bt_svc_lea_bc_src_local_play_triggered;
    media_param->duration_ms         = BT_SVC_LEA_BC_SRC_PLAY_INTERVAL_MS;
    for (int i=0; i<bc_src_env->stream_num; ++i)
    {
        stream_info_p = &bc_src_env->stream_info[i];

        if ((stream_info_p->stream_param.playback_dev == BT_SVC_LEA_BC_SRC_ONLY_LOCAL)
            || (stream_info_p->stream_param.playback_dev == BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE))
        {
            if (!bc_src_env->local_play_stream[0])
            {
                media_param->bits_depth  = stream_info_p->stream_param.bits_depth;
                media_param->channel_num = stream_info_p->stream_param.channel_num;
                media_param->sample_rate = stream_info_p->stream_param.sample_rate;
                stream_info_p->local_frame_size = media_param->sample_rate * media_param->channel_num * \
                        media_param->bits_depth/8 * media_param->duration_ms/1000;
                bc_src_env->local_play_stream[0] = stream_info_p;
            }
            else
            {
                if ((media_param->bits_depth  == stream_info_p->stream_param.bits_depth) &&
                    (media_param->sample_rate = stream_info_p->stream_param.sample_rate) &&
                    (media_param->channel_num + stream_info_p->stream_param.channel_num < 3))
                {
                    media_param->channel_num++;
                    stream_info_p->local_frame_size = media_param->sample_rate * \
                        media_param->bits_depth/8 * media_param->duration_ms/1000;
                    bc_src_env->local_play_stream[1] = stream_info_p;
                }
            }
        }

        if (media_param->channel_num == 2)
        {
            break;
        }
    }
}

void bt_svc_lea_bc_src_read_pcm_data_from_user()
{
    uint32_t pcm_queue_free_size = 0;
    uint32_t read_data_size;
    bt_svc_lea_bc_src_stream_info_t *stream_info;

    if (!bc_src_env->read_data_cb)
    {
        return;
    }

    for (int i=0; i<bc_src_env->stream_num; ++i)
    {
        stream_info = &bc_src_env->stream_info[i];
        read_data_size = stream_info->stream_param.frame_samples;
        for(int j=0; j<BT_SVC_LEA_BC_SRC_MAX_READ_PCM_CNT; ++j)
        {
            osMutexAcquire(stream_info->mutex_id, osWaitForever);
            pcm_queue_free_size = (uint32_t)AvailableOfCQueue(&stream_info->input_pcm_queue);
            osMutexRelease(stream_info->mutex_id);

            if(pcm_queue_free_size >= read_data_size)
            {
               read_data_size = bc_src_env->read_data_cb(i, bc_src_env->fetch_pcm_buf, read_data_size);
                if(read_data_size)
                {
                    bt_svc_lea_bc_src_write_pcm_data(i, bc_src_env->fetch_pcm_buf, read_data_size);
                }
                else
                {
                    break;
                }
            }
            else
            {
                break;
            }
        }
    }
}

static uint8_t bt_svc_lea_bc_src_encode_check_stream_data(bt_svc_lea_bc_src_stream_info_t *stream_info)
{
    uint32_t cache_len;
    CQueue   *temp_queue;

    if(stream_info->stream_param.playback_dev == BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE)
    {
        temp_queue = &stream_info->send_pcm_queue;
    }
    else
    {
        temp_queue = &stream_info->input_pcm_queue;;
    }
    osMutexAcquire(stream_info->mutex_id, osWaitForever);
    cache_len = (uint32_t)temp_queue->len;
    osMutexRelease(stream_info->mutex_id);

    if (cache_len < (stream_info->en_frame_pcm_size*BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM))
    {
        return false;
    }

    return true;
}

static void bt_svc_lea_bc_src_encode_data()
{
    int enc_ret;
    int q_ret;
    uint8_t *encode_output_buf=NULL;
    uint8_t *pcm_temp_buf = bc_src_env->fetch_pcm_buf;
    uint32_t encode_lc3_len;
    uint16_t save_lc3_offset;
    uint32_t encode_pcm_size;
    CQueue *temp_q = NULL;
    bt_svc_lea_bc_src_stream_info_t *temp_stream = NULL;

    if (bt_svc_lea_bc_src_codec_ready() == bc_src_env->remote_play_stream_num)
    {
        LOG_I("ERROR! codec init not ready!");
        return;
    }

    for (int i=0; i<bc_src_env->remote_play_stream_num; ++i)
    {
        temp_stream = bc_src_env->remote_play_stream[i];
        if (!temp_stream)
        {
            return;
        }

        encode_pcm_size = temp_stream->en_frame_pcm_size;
        if(temp_stream->stream_param.playback_dev == BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE)
        {
            temp_q = &temp_stream->send_pcm_queue;
        }
        else
        {
            temp_q = &temp_stream->input_pcm_queue;
        }

        while(bc_src_env->remote_play_stream[i])
        {
            enc_ret = -1;
            save_lc3_offset = 0;

            //check stream pcm data
            if (!bt_svc_lea_bc_src_encode_check_stream_data(temp_stream))
            {
                break;
            }

            encode_output_buf = bt_svc_lea_bc_src_buf_list_get_free_packet(&temp_stream->lc3_data_list);
            if(!encode_output_buf)
            {
                break;
            }

            /// read and encode pcm data,save to lc3 list
            for (int j=0; j<BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM; ++j)
            {
                osMutexAcquire(temp_stream->mutex_id, osWaitForever);
                q_ret = DeCQueue(temp_q, pcm_temp_buf, encode_pcm_size);
                osMutexRelease(temp_stream->mutex_id);


                if (q_ret == CQ_OK)
                {
                    enc_ret = bt_svc_lea_bc_src_codec_encode(temp_stream->codec,
                        pcm_temp_buf, encode_pcm_size, encode_output_buf+save_lc3_offset, &encode_lc3_len);
                }

                if (!enc_ret)
                {
                    save_lc3_offset += (uint16_t)encode_lc3_len;
                }
                else
                {
                    bt_svc_lea_bc_src_buf_list_push_free_packet(&temp_stream->lc3_data_list, encode_output_buf);
                    LOG_E("Encode ERROR!");
                    return;
                }
            }

            if (save_lc3_offset)
            {
                bt_svc_lea_bc_src_buf_list_push_data_packet(&temp_stream->lc3_data_list,
                    encode_output_buf, (uint16_t)save_lc3_offset);
            }
            else
            {
                bt_svc_lea_bc_src_buf_list_push_free_packet(&temp_stream->lc3_data_list, encode_output_buf);
            }
        }
    }
}

void bt_svc_lea_bc_src_check_pcm_data_add_mute_data()
{
    bool     add_mute_pkt = false;
    bool     btc_cache_refresh;
    uint8_t  btc_cache_num;
    uint32_t stream_idx;
    uint32_t input_available_len;
    uint32_t bis_send_available_len;
    uint32_t mute_data_num;
    bt_svc_lea_bc_src_stream_info_t *temp_stream = NULL;

    /// If there is no local and remote synchronization requirement,
    /// you do not need to add mute packets
    if ((!bc_src_env->local_play_stream_num) || (!bc_src_env->remote_play_stream_num))
    {
        return;
    }

    /// One audio channel data is insufficient,
    /// and all audio channels supplement the same length of mute data
    for (stream_idx=0; stream_idx<bc_src_env->stream_num; ++stream_idx)
    {
        temp_stream = &bc_src_env->stream_info[stream_idx];

        osMutexAcquire(temp_stream->mutex_id, osWaitForever);
        input_available_len = (uint32_t)temp_stream->input_pcm_queue.len;
        bis_send_available_len = (uint32_t)temp_stream->send_pcm_queue.len;
        osMutexRelease(temp_stream->mutex_id);

        if (temp_stream->stream_param.playback_dev == BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE)
        {
            btc_cache_refresh = temp_stream->btc_cache_num & (1<<BT_SVC_LEA_BC_SRC_BTC_CACHE_REFRESH_BIT);
            btc_cache_num     = temp_stream->btc_cache_num & ~(1<<BT_SVC_LEA_BC_SRC_BTC_CACHE_REFRESH_BIT);
            if (btc_cache_refresh && (btc_cache_num < BT_SVC_LEA_BC_SRC_BTC_CACHE_THRESHOLD)&&
                (bis_send_available_len < (temp_stream->en_frame_pcm_size*BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM)) &&
                (!bt_svc_lea_bc_src_buf_list_get_data_pkt_num(&temp_stream->lc3_data_list)))
            {
                add_mute_pkt  = true;
                // clear refresh bit
                temp_stream->btc_cache_num &= (~(1<<BT_SVC_LEA_BC_SRC_BTC_CACHE_REFRESH_BIT));
                mute_data_num = temp_stream->en_frame_pcm_size*BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM;
                break;
            }
            else
            {
                if ((btc_cache_num <=2)&&
                    (bis_send_available_len < (temp_stream->en_frame_pcm_size*BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM)))
                {
                    add_mute_pkt  = true;
                    // clear refresh bit
                    temp_stream->btc_cache_num &= (~(1<<BT_SVC_LEA_BC_SRC_BTC_CACHE_REFRESH_BIT));
                    mute_data_num = temp_stream->en_frame_pcm_size*BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM;
                    break;
                }
            }
        }
        else if (temp_stream->stream_param.playback_dev == BT_SVC_LEA_BC_SRC_ONLY_REMOTE)
        {
            btc_cache_refresh = temp_stream->btc_cache_num & (1<<BT_SVC_LEA_BC_SRC_BTC_CACHE_REFRESH_BIT);
            btc_cache_num     = temp_stream->btc_cache_num & ~(1<<BT_SVC_LEA_BC_SRC_BTC_CACHE_REFRESH_BIT);
            if (btc_cache_refresh && (btc_cache_num < BT_SVC_LEA_BC_SRC_BTC_CACHE_THRESHOLD)&&
                (input_available_len < (temp_stream->en_frame_pcm_size*BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM)) &&
                (!bt_svc_lea_bc_src_buf_list_get_data_pkt_num(&temp_stream->lc3_data_list)))
            {
                add_mute_pkt  = true;
                // clear refresh bit
                temp_stream->btc_cache_num &= (~(1<<BT_SVC_LEA_BC_SRC_BTC_CACHE_REFRESH_BIT));
                mute_data_num = temp_stream->en_frame_pcm_size*BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM;
                break;
            }
        }
        else if(temp_stream->stream_param.playback_dev == BT_SVC_LEA_BC_SRC_ONLY_LOCAL)
        {
            if (input_available_len < temp_stream->local_frame_size)
            {
                add_mute_pkt  = true;
                mute_data_num = temp_stream->stream_param.frame_samples;
                break;
            }
        }
    }

    if (add_mute_pkt)
    {
        LOG_I("en mute data ptk,stream_lid=%d, stream_lid=%d, p_d=%d, av_size=%d, fr_size=%d",
        temp_stream->stream_lid, stream_idx, temp_stream->stream_param.playback_dev,
        bis_send_available_len, mute_data_num);

        if (bc_src_env->start_cache_cb)
        {
            bc_src_env->start_cache_cb(BT_SVC_LEA_BC_SRC_CACHE_NUM);
        }

        memset(bc_src_env->fetch_pcm_buf, 0, mute_data_num);
        for (stream_idx=0; stream_idx<bc_src_env->stream_num; ++stream_idx)
        {
            bt_svc_lea_bc_src_write_pcm_data(stream_idx, bc_src_env->fetch_pcm_buf, mute_data_num);
            LOG_I("add mute data ptk,ch_idx=%d, len=%d", stream_idx, mute_data_num);
        }
    }
}

static void bt_svc_lea_bc_src_stream_info_init(uint8_t stream_num, bt_svc_lea_bc_src_stream_param_t *stream_param)
{
    uint8_t *pcm_queue_buf;
    uint16_t audio_frame_size;
    uint16_t pcm_buf_len;
    bt_svc_lea_bc_src_stream_info_t *stream_info_p = NULL;

    /// Initialize audio stream information according to the type of playback device
    for (int i = 0; i < stream_num; ++i)
    {
        stream_info_p = &bc_src_env->stream_info[i];
        if ((stream_param[i].playback_dev == BT_SVC_LEA_BC_SRC_ONLY_LOCAL)
                || (stream_param[i].playback_dev == BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE))
        {
            bc_src_env->local_play_stream_num++;
        }
        if ((stream_param[i].playback_dev == BT_SVC_LEA_BC_SRC_ONLY_REMOTE)
                || (stream_param[i].playback_dev == BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE))
        {
            bc_src_env->remote_play_stream_num++;
        }

        /// init pcm queue
        pcm_buf_len = bc_src_env->input_pcm_buf_size * stream_param[i].channel_num;
        pcm_queue_buf = bt_svc_lea_bc_src_buffer_malloc(pcm_buf_len);
        if (pcm_queue_buf)
        {
            InitCQueue(&stream_info_p->input_pcm_queue, pcm_buf_len, pcm_queue_buf);
            InitCQueue(&stream_info_p->send_pcm_queue, pcm_buf_len, pcm_queue_buf);
            stream_info_p->mutex_id = osMutexNew(&stream_info_p->mutex_attr);
            if (!stream_info_p->mutex_id)
            {
                RUNTIME_ASSERT(0, "[%s][%d] New mutex fail!", __FUNCTION__,  __LINE__);
            }
        }

        /// save stream parameter
        memcpy(&stream_info_p->stream_param, &stream_param[i], sizeof(stream_param[i]));
        bc_src_env->stream_num++;

        if (stream_param[i].playback_dev != BT_SVC_LEA_BC_SRC_ONLY_LOCAL)
        {
            // creat codec
            stream_info_p->codec_param.codec_index       = i;
            stream_info_p->codec_param.codec_type        = BT_SVC_LEA_BC_SRC_ENCODER;
            stream_info_p->codec_param.bits_depth        = stream_param[i].bits_depth;
            stream_info_p->codec_param.channel           = (stream_param[i].channel_num > BT_SVC_LEA_BC_SRC_STREAM_MAX_CH)? \
                                                             BT_SVC_LEA_BC_SRC_STREAM_MAX_CH:stream_param[i].channel_num;
            stream_info_p->codec_param.pcm_interlaced    = (stream_param[i].channel_num > 1)? 1:0;
            stream_info_p->codec_param.sample_rate       = stream_param[i].sample_rate;
            stream_info_p->codec_param.frame_duration_ms = BT_SVC_LEA_BC_SRC_CODEC_LC3_FRAME_MS;
            stream_info_p->codec_param.frame_size        = BT_SVC_LEA_BC_SRC_FRAME_OCTET * stream_info_p->codec_param.channel;
            stream_info_p->en_frame_pcm_size             = stream_info_p->codec_param.sample_rate \
                                                         * stream_info_p->codec_param.channel \
                                                         * (stream_info_p->codec_param.bits_depth/8) \
                                                         * stream_info_p->codec_param.frame_duration_ms/1000;
            stream_info_p->codec = bt_svc_lea_bc_src_codec_creat(&stream_info_p->codec_param);


            // set bis parameter
            if (stream_param[i].channel_num > bc_src_env->stream_max_channel)
            {
                bc_src_env->stream_max_channel = stream_param[i].channel_num;
            }
            bc_src_env->subgrp_location_bf |= stream_param[i].channel_bf;
            stream_info_p->bis_stream_param.stream_lid    = bc_src_env->remote_play_stream_num-1;

            stream_info_p->bis_stream_param.location_bf   = stream_param[i].channel_bf;
            stream_info_p->bis_stream_param.frame_octet   = BT_SVC_LEA_BC_SRC_FRAME_OCTET;
            stream_info_p->bis_stream_param.sampling_freq = BT_SVC_LEA_BC_SRC_SAMPLE_FREQ;
            stream_info_p->bis_stream_param.frame_dur     = BT_SVC_LEA_BC_SRC_FRAM_DUR;
            stream_info_p->bis_stream_param.frames_sdu    = BT_SVC_LEA_BC_SRC_SEND_FRAME_BLOCK_NUM;

            bc_src_env->remote_play_stream[stream_info_p->bis_stream_param.stream_lid] = stream_info_p;
        }
    }

    //get pcm data from user, lc3 encode , transit buffer
    bc_src_env->fetch_pcm_buf = bt_svc_lea_bc_src_buffer_malloc(BT_SVC_LEA_BC_SRC_FETCH_PCM_BUFF_SIZE);

    // Multi-stream audio is played locally,
    // and this transit buffer is required for data merging
    if (bc_src_env->local_play_stream_num > 1)
    {
        bt_svc_lea_bc_src_stream_param_t *temp_param = &bc_src_env->stream_info[0].stream_param;
        audio_frame_size = temp_param->bits_depth/8 * temp_param->sample_rate * BT_SVC_LEA_BC_SRC_PLAY_INTERVAL_MS/1000;

        bc_src_env->local_audio_temp_buf = bt_svc_lea_bc_src_buffer_malloc(audio_frame_size);
    }
}

static void bt_svc_lea_bc_src_stream_info_deinit(void)
{
    bt_svc_lea_bc_src_stream_info_t *stream_info_p = NULL;

    if (bc_src_env->local_audio_temp_buf)
    {
        bt_svc_lea_bc_src_buffer_free(bc_src_env->local_audio_temp_buf);
        bc_src_env->local_audio_temp_buf = NULL;
    }

    for (int i=0; i<bc_src_env->stream_num; ++i)
    {
        stream_info_p = &bc_src_env->stream_info[i];
        if (stream_info_p->input_pcm_queue.base)
        {
            bt_svc_lea_bc_src_buffer_free(stream_info_p->input_pcm_queue.base);
        }

        if (stream_info_p->codec)
        {
            bt_svc_lea_bc_src_codec_delete(stream_info_p->codec);
            stream_info_p->codec = NULL;
        }

        if (stream_info_p->mutex_id)
        {
            osMutexDelete(stream_info_p->mutex_id);
        }
        memset(stream_info_p, 0, sizeof(bt_svc_lea_bc_src_stream_info_t));
    }

    if (bc_src_env->fetch_pcm_buf)
    {
        bt_svc_lea_bc_src_buffer_free(bc_src_env->fetch_pcm_buf);
        bc_src_env->fetch_pcm_buf = NULL;
    }

    memset(bc_src_env->local_play_stream, 0, sizeof(bc_src_env->local_play_stream));
    memset(bc_src_env->remote_play_stream, 0, sizeof(bc_src_env->remote_play_stream));

    bc_src_env->stream_max_channel = 0;
    bc_src_env->subgrp_location_bf = 0;
    bc_src_env->remote_play_stream_num = 0;
    bc_src_env->local_play_stream_num = 0;
    bc_src_env->stream_num = 0;
}

static void bt_svc_lea_bc_src_thread()
{
    osStatus_t mutex_status = osOK;
    mutex_status = osMutexAcquire(bc_src_env->mutex_id, osWaitForever);
    if(mutex_status != osOK)
    {
        LOG_D("%s %d %d",__func__,__LINE__,mutex_status);
    }
    /// in stream state
    if (bc_src_env->state != BT_SVC_LEA_BC_SRC_STATE_STREAM_STARTED)
    {
        LOG_D("%s BIS isn't run current !!!", __func__);
    }
    else
    {
        // read pcm data
        if (bc_src_env->data_tran_mode == BT_SVC_LEA_BC_SRC_SVC_READ)
        {
            bt_svc_lea_bc_src_read_pcm_data_from_user();
        }

        if (bc_src_env->bis_data_out_start)
        {
            bt_svc_lea_bc_src_check_pcm_data_add_mute_data();
        }

        if (bc_src_env->remote_play_stream_num)
        {
            bt_svc_lea_bc_src_encode_data();
        }

        if (bc_src_env->local_play_stream_num
                && bc_src_env->first_frame_send
                && (!bc_src_env->local_triggered))
        {
            bt_svc_lea_bc_src_local_play_retrigger();
        }
    }

    mutex_status = osMutexRelease(bc_src_env->mutex_id);
    if(mutex_status != osOK)
    {
        LOG_D("%s %d %d",__func__,__LINE__,mutex_status);
    }

}

/************************public function implementation************************/
int bt_svc_lea_bc_src_produce_data_ntf(uint8_t stream_idx)
{
    if (bc_src_env->state != BT_SVC_LEA_BC_SRC_STATE_STREAM_STARTED)
    {
        LOG_W("[%s]curren state=%d", __FUNCTION__, bc_src_env->state);
        return BT_SVC_ERROR_STATE;
    }

    bt_svc_base_thread_send_signal();

    return BT_SVC_ERROR_NO;
}

int bt_svc_lea_bc_src_write_pcm_data(uint8_t stream_idx, uint8_t *data, uint16_t data_len)
{
    bt_svc_lea_bc_src_stream_info_t *temp_stream_info = NULL;

    if (bc_src_env->state != BT_SVC_LEA_BC_SRC_STATE_STREAM_STARTED)
    {
        LOG_W("[%s]curren state=%d", __FUNCTION__, bc_src_env->state);
        return BT_SVC_ERROR_STATE;
    }

    if (stream_idx >= bc_src_env->stream_num)
    {
        LOG_E("not find stream error! idx=%d", stream_idx);
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    temp_stream_info = &bc_src_env->stream_info[stream_idx];

    if(AvailableOfCQueue(&temp_stream_info->input_pcm_queue) < data_len)
    {
        LOG_I("Warning discarded:stream_lid=%d input_pcm:%d len:%d", stream_idx, AvailableOfCQueue(&temp_stream_info->input_pcm_queue),data_len);
        bt_svc_base_thread_send_signal();
        return BT_SVC_ERROR_NO;
    }

    if (CQ_OK != EnCQueue(&temp_stream_info->input_pcm_queue, data, data_len))
    {
        LOG_I("input_pcm_queue Warning: discarded %d bytes from queue!", data_len);
        return BT_SVC_ERROR_NO;
    }

    if (temp_stream_info->stream_param.playback_dev == BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE)
    {
        bt_svc_lea_bc_src_prefetch_EnCQueue(&temp_stream_info->send_pcm_queue, data, data_len);
    }

    bt_svc_base_thread_send_signal();

    return BT_SVC_ERROR_NO;
}

int  bt_svc_lea_bc_src_set_volume(uint8_t type, uint8_t input_vol_level)
{
    uint8_t current_vol;
    uint8_t set_vol = BT_SVC_LEA_BC_SRC_VOLUME_INVALID;

    if ((bc_src_env->state != BT_SVC_LEA_BC_SRC_STATE_OPENED) &&
        (bc_src_env->state != BT_SVC_LEA_BC_SRC_STATE_STREAM_STARTED))
    {
        LOG_W("[%s]curren state=%d", __FUNCTION__, bc_src_env->state);
        return BT_SVC_ERROR_STATE;
    }

    current_vol = bt_svc_lea_bc_src_media_audio_get_volume();
    if (current_vol == BT_SVC_LEA_BC_SRC_VOLUME_INVALID)
    {
        LOG_W("[%s][%d]: current not volume", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_OPER_PRO;
    }

    uint8_t min_vol = bts_bt_get_min_dac_volume_level();
    uint8_t max_vol = bts_bt_get_max_dac_volume_level();
    switch (type)
    {
        case BT_SVC_LEA_BC_SRC_VOL_ABS:
        {
            if ((input_vol_level >= min_vol) &&
                (input_vol_level <= max_vol) &&
                (input_vol_level != current_vol))
            {
                set_vol = input_vol_level;
            }
        } break;
        case BT_SVC_LEA_BC_SRC_VOL_UP:
        {
            if (current_vol < max_vol)
            {
                set_vol = current_vol + 1;
            }
        } break;
        case BT_SVC_LEA_BC_SRC_VOL_DOWN:
        {
            if (current_vol > min_vol)
            {
                set_vol = current_vol - 1;
            }
        } break;
        default:
        {
            LOG_D("[%s]unknow type=%d", __FUNCTION__, type);
        }break;
    }

    if ((set_vol != BT_SVC_LEA_BC_SRC_VOLUME_INVALID) &&
        (set_vol != current_vol))
    {
        if (bc_src_env->sync_volume)
        {
            bc_src_env->send_metadata.volume = set_vol;
            bes_ble_bis_src_update_metadata(0, 0, (bes_ble_bis_src_metadata_update_t *)&bc_src_env->send_metadata);
        }

        LOG_I("%s is_bis_run: vol:%d", __func__, set_vol);
        bt_svc_lea_bc_src_media_audio_set_volume(APP_BIS_LOCAL_SOURCE, set_vol);
    }

    return BT_SVC_ERROR_NO;
}

int bt_svc_lea_bc_src_stream_start(bt_svc_lea_bc_src_start_param_t *param)
{
    bt_svc_lea_bc_src_event_t report_event;

    if (bc_src_env == NULL)
    {
        LOG_W("[%s] bc_src_env is NULL", __FUNCTION__);
        return BT_SVC_ERROR_STATE;
    }

    if (bc_src_env->state != BT_SVC_LEA_BC_SRC_STATE_OPENED)
    {
        LOG_W("[%s]curren state=%d", __FUNCTION__, bc_src_env->state);
        return BT_SVC_ERROR_STATE;
    }
    bc_src_env->state = BT_SVC_LEA_BC_SRC_STATE_STREAM_STARTED;

    app_sysfreq_req(APP_SYSFREQ_USER_BIS_TRAN, APP_SYSFREQ_208M);
    LOG_I("%s start", __func__);

    bt_svc_lea_bc_src_stream_info_init(param->stream_num, param->stream_param);
    bc_src_env->src_playback_vol = param->volume;
    if (bc_src_env->remote_play_stream_num)
    {
        bt_svc_lea_bc_src_send_start(bc_src_env->stream_info);
    }
    bc_src_env->data_tran_mode = param->data_tran_mode;

    if (param->data_tran_mode == BT_SVC_LEA_BC_SRC_SVC_READ)
    {
        bc_src_env->read_data_cb = param->read_data_cb;
    }

    bc_src_env->start_cache_cb = param->start_cache_cb;

    /// media start
    if (bc_src_env->local_play_stream_num)
    {
        bt_svc_lea_bc_src_media_param_t media_param;
        bt_svc_lea_bc_src_local_paly_stream_param_get(&media_param);
        bt_svc_lea_bc_src_media_start(&media_param);
    }
    bc_src_env->first_frame_send   = 0;
    bc_src_env->local_triggered    = 0;
    bc_src_env->bis_data_out_start = false;

    if (bc_src_env->user_callback)
    {
        report_event.event_type = BT_SVC_LEA_BC_SRC_EVENT_STREAM_START;
        bc_src_env->user_callback(&report_event);
    }

    bt_svc_base_thread_send_signal();
    return BT_SVC_ERROR_NO;
}

int bt_svc_lea_bc_src_stream_stop()
{
    osStatus_t mutex_status = osOK;
    bt_svc_lea_bc_src_event_t report_event;

    if (bc_src_env == NULL)
    {
        LOG_W("[%s] bc_src_env is NULL", __FUNCTION__);
        return BT_SVC_ERROR_STATE;
    }

    LOG_I("[%s]curren state=%d", __FUNCTION__, bc_src_env->state);

    if (bc_src_env->state != BT_SVC_LEA_BC_SRC_STATE_STREAM_STARTED)
    {
        return BT_SVC_ERROR_STATE;
    }

    mutex_status = osMutexAcquire(bc_src_env->mutex_id, 1000);
    if(mutex_status != osOK)
    {
        LOG_D("%s %d %d",__func__,__LINE__,mutex_status);
        if(mutex_status == osErrorTimeout)
        {
            RUNTIME_ASSERT(0,"%s osMutexAcquire timeout!",__func__);
        }
    }

    if (bc_src_env->bis_stream_num)
    {
        bt_svc_lea_bc_src_send_stop();
    }

    if (bc_src_env->local_play_stream_num)
    {
        bt_svc_lea_bc_src_media_stop();
    }

    bt_svc_lea_bc_src_stream_info_deinit();

    bc_src_env->read_data_cb   = NULL;
    bc_src_env->start_cache_cb = NULL;
    bc_src_env->data_tran_mode = 0xFF;
    bc_src_env->state = BT_SVC_LEA_BC_SRC_STATE_OPENED;
    app_sysfreq_req(APP_SYSFREQ_USER_BIS_TRAN, APP_SYSFREQ_32K);

    mutex_status = osMutexRelease(bc_src_env->mutex_id);

    if(mutex_status != osOK)
    {
        LOG_D("%s %d %d",__func__,__LINE__,mutex_status);
    }

    if (bc_src_env->user_callback)
    {
        report_event.event_type = BT_SVC_LEA_BC_SRC_EVENT_STREAM_STOP;
        bc_src_env->user_callback(&report_event);
    }

    return BT_SVC_ERROR_NO;
}

int app_bis_tran_src_play_prompt(uint8_t prompt_id)
{
    if (bc_src_env->state != BT_SVC_LEA_BC_SRC_STATE_OPENED)
    {
        return BT_SVC_ERROR_STATE;
    }

    return bt_svc_lea_bc_src_prompt_play(prompt_id);
}

int bt_svc_lea_bc_src_stream(bool operate)
{
    uint8_t ret = BT_SVC_ERROR_NO;

    if (!bc_src_env)
    {
        LOG_W("[%s][%d]: Start!", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    if (bc_src_env->input_func.stream_set)
    {
        ret = bc_src_env->input_func.stream_set(operate);
    }
    else
    {
        ret = BT_SVC_ERROR_UNSUPPORT;
    }

    return ret;
}

int bt_svc_lea_bc_src_open(bt_svc_lea_bc_src_param_t *param_info)
{
    int ret = BT_SVC_ERROR_NO;

    LOG_I("[%s][%d]: Start!", __FUNCTION__, __LINE__);
    if (bc_src_env)
    {
        LOG_D("[%s][%d]: Start!", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    // Check input parameter
    if (BT_SVC_LEA_BC_SRC_BCAST_ID_EMPTY(param_info->broadcast_id))
    {
        LOG_W("[%s][%d]: broadcast_id is invalid!!!", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    bc_src_env = (bt_svc_lea_bc_src_env_t *)bt_svc_base_buf_malloc(sizeof(bt_svc_lea_bc_src_env_t));
    if (!bc_src_env)
    {
        LOG_D("[%s][%d]: malloc fail!", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_INS_RESOURCES;
    }
    memset(bc_src_env, 0, sizeof(bt_svc_lea_bc_src_env_t));

    // Initialize module buffer
    bc_src_env->input_pcm_buf_size = BT_SVC_LEA_BC_SRC_INPUT_PCM_QUEUE_SIZE;

    LOG_I("[%s]input type:%d", __FUNCTION__, param_info->input_type);
    // Initialize input source
    switch (param_info->input_type)
    {
    case BT_SVC_AUD_PATH_LINEIN:
    case BT_SVC_AUD_PATH_I2S:
    case BT_SVC_AUD_PATH_AMIC:
    case BT_SVC_AUD_PATH_DMIC:
        ret = bts_lea_bc_src_input_af_func_get(&bc_src_env->input_func);
        break;
    case BT_SVC_AUD_PATH_WIFI:
        ret = bts_lea_bc_src_input_wifi_func_get(&bc_src_env->input_func);
        break;
    case BT_SVC_AUD_PATH_USB:
        ret = bts_lea_bc_src_input_usb_func_get(&bc_src_env->input_func);
        break;
    case BT_SVC_AUD_PATH_A2DP:
        ret = bts_lea_bc_src_input_a2dp_func_get(&bc_src_env->input_func);
        break;
    case BT_SVC_AUD_PATH_SMF:
        ret = bts_lea_bc_src_input_smf_func_get(&bc_src_env->input_func);
        break;
    default:
        LOG_I("Open bis transpond fail, input source type error, %d", param_info->input_type);
        return BT_SVC_ERROR_PARAM_INVALID;
    }
    if (ret != BT_SVC_ERROR_NO)
    {
        goto RESULT_RETURN;
    }

    ret = bc_src_env->input_func.open(param_info->input_mode);
    if (ret != BT_SVC_ERROR_NO)
    {
        goto RESULT_RETURN;
    }

    //new mutex for bc_src_thread
    bc_src_env->mutex_attr.attr_bits =osMutexRecursive | osMutexPrioInherit | osMutexRobust;
    bc_src_env->mutex_id = osMutexNew(&bc_src_env->mutex_attr);
    if (!bc_src_env->mutex_id)
    {
        ret = BT_SVC_ERROR_INS_RESOURCES;
        goto RESULT_RETURN;
    }

    // Creat bis transport thread
    bt_svc_base_thread_add_task(bt_svc_lea_bc_src_thread);

    // Initialize module environment variables
    bc_src_env->input_type   = param_info->input_type;
    bc_src_env->sync_volume  = param_info->sync_volume;
    bc_src_env->state        = BT_SVC_LEA_BC_SRC_STATE_OPENED;
    bc_src_env->user_callback = param_info->event_callback;

    // Save user set big parameter
    bt_svc_lea_bc_src_save_big_info(param_info);

    LOG_D("[%s][%d]: End!", __FUNCTION__, __LINE__);

RESULT_RETURN:
    if (ret != BT_SVC_ERROR_NO)
    {
        bt_svc_base_buf_free(bc_src_env);
        bc_src_env = NULL;
    }

    return ret;
}

int bt_svc_lea_bc_src_close()
{
    LOG_I("[%s][%d]: Start!", __FUNCTION__, __LINE__);
    // Check module state
    if ((!bc_src_env) || (bc_src_env->state == BT_SVC_LEA_BC_SRC_STATE_CLOSE))
    {
        LOG_D("app bis transpond feature is closed, state=%d!!",
            bc_src_env->state);
        return BT_SVC_ERROR_STATE;
    }

    // Stop stream
    if (bc_src_env->state == BT_SVC_LEA_BC_SRC_STATE_STREAM_STARTED)
    {
        bt_svc_lea_bc_src_stream(false);
        while (bc_src_env->state == BT_SVC_LEA_BC_SRC_STATE_STREAM_STARTED)
        {
            osDelay(50);
        }
    }

    // Clean user set big parameter
    bt_svc_lea_bc_src_clean_big_info();

    // Deinitialize input source
    bc_src_env->input_func.close();

    // Terminate bis transport thread
    bt_svc_base_thread_delete_task(bt_svc_lea_bc_src_thread);

    // Deinitialize module environment variables
    if (bc_src_env)
    {
        osMutexDelete(bc_src_env->mutex_id);
        bt_svc_base_buf_free(bc_src_env);
        bc_src_env = NULL;
    }

    LOG_D("[%s][%d]: End!", __FUNCTION__, __LINE__);
    return BT_SVC_ERROR_NO;
}

int bt_svc_lea_bc_src_get_info(bt_svc_lea_bc_src_get_info_t *info)
{
    if (bc_src_env && info)
    {
        info->state = bc_src_env->state;
        info->input_type = bc_src_env->input_type;
        return BT_SVC_ERROR_NO;
    }

    return BT_SVC_ERROR_PARAM_INVALID;
}

int bt_svc_lea_bc_src_register_cross_core_encoder(int (*codec_ready_handler)(void),
    void (*creat_handler)(uint8_t codec_index, uint8_t codec_type, uint8_t pcm_interlaced, uint8_t bits_depth,
                          uint8_t channel, uint32_t sample_rate, uint32_t frame_duration_ms, uint32_t frame_size),
    void (*delete_handler)(uint8_t codec_index),
    int (*encode_handler)(uint8_t codec_index,
        uint8_t *input, uint32_t input_len, uint8_t *output, uint32_t *output_len))
{
    if (!codec_ready_handler || !creat_handler || !delete_handler || !encode_handler) {
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    bt_svc_lea_bc_src_codec_set_cross_core_encoder_callbacks(codec_ready_handler, creat_handler, delete_handler, encode_handler);

    return BT_SVC_ERROR_NO;
}