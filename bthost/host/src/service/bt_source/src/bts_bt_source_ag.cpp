/***************************************************************************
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
 * @brief xxx.
 *
 ****************************************************************************/

/****************************** header include ********************************/
#include <stdint.h>
#include "cqueue.h"

#include "bt_service.h"
#include "bt_service_buf.h"
#include "bthost_logger.h"

#include "bts_bt_src_if.h"

#include "app_audio.h"
#include "bluetooth_bt_api.h"
#include "sco_api.h"
#include "app_hfp.h"
#include "app_bt_stream.h"
#include "hfp_service.h"
#include "bt_source.h"

/***************************** external declaration *****************************/
#if defined(BT_SOURCE) && defined(BT_HFP_AG_ROLE)

/***************************** macro defination *******************************/
#define BTS_BT_SRC_SCO_AUDIO_BUF_SIZE (8*1024)

/*****************************  type defination ********************************/
typedef enum
{
    BTS_BT_SRC_AG_CLOSE = 0,
    BTS_BT_SRC_AG_OPEN,
    BTS_BT_SRC_AG_STREAM,
} BTS_BT_SRC_SCO_SETE_E;

typedef struct{
    CQueue   pcm_queue;
    uint8_t* audio_buf;
    uint16_t sample_rate;
    uint8_t  ch_num;
    uint8_t  bits_byte;
    uint16_t frame_size;
} bts_bt_src_stream_t;;

typedef struct
{
    uint8_t     state;
    bt_bdaddr_t remote_addr;
    bt_ag_phone_status_t ag_state_info;
    bts_bt_src_stream_t stream[BTS_BT_SRC_DIRECTION_MAX];
} bts_bt_src_ag_env_t;

/*****************************  variable defination *****************************/
static bts_bt_src_ag_env_t bts_bt_src_ag_env = {0};

/*****************************  function declaration ****************************/
static void bts_bt_src_ag_sco_palyback(uint8_t *pcm_buf, uint32_t len)
{
    int ret;
    bts_bt_src_stream_t* stream= &bts_bt_src_ag_env.stream[BTS_BT_SRC_DIRECTION_RX];

    if (!stream->audio_buf)
    {
        ret = app_audio_mempool_get_buff(&stream->audio_buf, BTS_BT_SRC_SCO_AUDIO_BUF_SIZE);
        if(!ret)
        {
            LOG_E("[%s][%d]: %d", __FUNCTION__, __LINE__, ret);
        }

        ret = InitCQueue(&stream->pcm_queue, BTS_BT_SRC_SCO_AUDIO_BUF_SIZE, stream->audio_buf);
        if(ret)
        {
            LOG_E("[%s][%d]: %d", __FUNCTION__, __LINE__, ret);
        }

        LOG_I("[%s][%d]:", __FUNCTION__, __LINE__);
        return;
    }

    if(AvailableOfCQueue(&stream->pcm_queue) < (int)len)
    {
        LOG_W("[%s][%d]: overflow, drop=%d", __FUNCTION__, __LINE__, len);
        return;
    }

    ret = EnCQueue(&stream->pcm_queue, pcm_buf, len);
    if (ret != CQ_OK)
    {
        LOG_I("[%s][%d]: EnCQueue fail, len=%d", __FUNCTION__, __LINE__, len);
    }
}

uint32_t bts_bt_src_ag_sco_capture(uint8_t *pcm_buf, uint32_t len)
{
    int ret;
    bts_bt_src_stream_t* stream= &bts_bt_src_ag_env.stream[BTS_BT_SRC_DIRECTION_TX];

    if (!stream->audio_buf)
    {
        ret = app_audio_mempool_get_buff(&stream->audio_buf, BTS_BT_SRC_SCO_AUDIO_BUF_SIZE);
        if(!ret)
        {
            LOG_E("[%s][%d]: %d", __FUNCTION__, __LINE__, ret);
        }

        ret = InitCQueue(&stream->pcm_queue, BTS_BT_SRC_SCO_AUDIO_BUF_SIZE, stream->audio_buf);
        if(ret)
        {
            LOG_E("[%s][%d]: %d", __FUNCTION__, __LINE__, ret);
        }

        LOG_I("[%s][%d]:", __FUNCTION__, __LINE__);
        return len;
    }

    if(LengthOfCQueue(&stream->pcm_queue) < (int)len)
    {
        LOG_W("[%s][%d]: remaining=%d, %d", __FUNCTION__, __LINE__, stream->pcm_queue.len, len);
        return len;
    }

    ret = DeCQueue(&stream->pcm_queue, pcm_buf, len);
    if (ret != CQ_OK)
    {
        LOG_I("[%s][%d]: DeCQueue fail, len=%d", __FUNCTION__, __LINE__, len);
    }

    return len;
}

int bts_bt_src_ag_open()
{
    if (bts_bt_src_ag_env.state != BTS_BT_SRC_AG_CLOSE)
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, bts_bt_src_ag_env.state);
        return BT_SVC_ERROR_STATE;
    }

    bts_bt_src_ag_env.state = BTS_BT_SRC_AG_OPEN;
    return BT_SVC_ERROR_NO;
}

int bts_bt_src_ag_close()
{
    if (bts_bt_src_ag_env.state != BTS_BT_SRC_AG_OPEN)
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, bts_bt_src_ag_env.state);
        return BT_SVC_ERROR_STATE;
    }

    bts_bt_src_ag_env.state = BTS_BT_SRC_AG_CLOSE;
    return BT_SVC_ERROR_NO;
}

int bts_bt_src_ag_stream_start(uint8_t* dev_addr, bts_bt_src_stream_param_t* param)
{
    int ret;
    bts_bt_src_stream_t* rx_stream= &bts_bt_src_ag_env.stream[BTS_BT_SRC_DIRECTION_RX];
    bts_bt_src_stream_t* tx_stream= &bts_bt_src_ag_env.stream[BTS_BT_SRC_DIRECTION_TX];

    if (!dev_addr)
    {
        LOG_I("[%s][%d]: %p, %p", __FUNCTION__, __LINE__, dev_addr, param);
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    if (bts_bt_src_ag_env.state != BTS_BT_SRC_AG_OPEN)
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, bts_bt_src_ag_env.state);
        return BT_SVC_ERROR_STATE;
    }
    memcpy(&bts_bt_src_ag_env.remote_addr, dev_addr, 6);

    if (param)
    {
        tx_stream->audio_buf   = NULL;
        tx_stream->sample_rate = param->playback_sample_rate;
        tx_stream->ch_num      = param->playback_ch_num;
        tx_stream->bits_byte   = param->playback_bits_byte;
        tx_stream->frame_size  = param->playback_frame_size;
        rx_stream->audio_buf   = NULL;
        rx_stream->sample_rate = param->capture_sample_rate;
        rx_stream->ch_num      = param->capture_ch_num;
        rx_stream->bits_byte   = param->capture_bits_byte;
        rx_stream->frame_size  = param->capture_frame_size;

        DUMP8_I(dev_addr, 6);
        LOG_I("[%s][%d]: play=%d, %d, %d, %d; cap=%d, %d, %d, %d", __FUNCTION__, __LINE__,
            param->playback_sample_rate, param->playback_ch_num, param->playback_bits_byte, param->playback_frame_size,
            param->capture_sample_rate, param->capture_ch_num, param->capture_bits_byte, param->capture_frame_size);

        app_bt_stream_set_ext_sco_data_path(bts_bt_src_ag_sco_palyback, bts_bt_src_ag_sco_capture);
    }

    bts_bt_src_ag_env.ag_state_info.call_state = BT_HF_CALL_STATE_ACTIVE;
    ret = bt_ag_phone_status_change(&bts_bt_src_ag_env.remote_addr,
            &bts_bt_src_ag_env.ag_state_info);
    if (ret)
    {
        LOG_E("[%s][%d]: %d", __FUNCTION__, __LINE__, ret);
    }

    bt_source_create_audio_link(&bts_bt_src_ag_env.remote_addr);

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_ag_stream_stop()
{
    int ret;

    LOG_I("[%s][%d]:", __FUNCTION__, __LINE__);

    if (bts_bt_src_ag_env.state != BTS_BT_SRC_AG_OPEN)
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, bts_bt_src_ag_env.state);
        return BT_SVC_ERROR_STATE;
    }

    bts_bt_src_ag_env.ag_state_info.call_state = BT_HF_CALL_STATE_HELD;
    ret = bt_ag_phone_status_change(&bts_bt_src_ag_env.remote_addr,
            &bts_bt_src_ag_env.ag_state_info);
    if (ret)
    {
        LOG_E("[%s][%d]: %d", __FUNCTION__, __LINE__, ret);
    }
    bt_source_disc_audio_link(&bts_bt_src_ag_env.remote_addr);

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_ag_vol_set(uint8_t direction, int level)
{
    uint8_t hfp_vol = hfp_convert_local_vol_to_bt_vol(level);

    if (direction == BTS_BT_SRC_DIRECTION_TX)
    {
        bt_ag_volume_control(&bts_bt_src_ag_env.remote_addr, BT_HF_VOLUME_TYPE_SPK, hfp_vol);
    }
    else
    {
        bt_ag_volume_control(&bts_bt_src_ag_env.remote_addr, BT_HF_VOLUME_TYPE_MIC, hfp_vol);
    }

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_ag_send_data(uint8_t* data, uint32_t data_len)
{
    int ret;
    uint16_t loop_num;
    int16_t *dest_data_ptr;
    int16_t *src_data_ptr;
    bts_bt_src_stream_t* stream= &bts_bt_src_ag_env.stream[BTS_BT_SRC_DIRECTION_TX];

    if (!stream->audio_buf)
    {
        return 0;
    }

    //mix audio data
    if (stream->ch_num == 2)
    {
        src_data_ptr = (int16_t *)data;
        dest_data_ptr = (int16_t *)data;
        loop_num = data_len/stream->ch_num/stream->bits_byte;
        for (int i=0; i<loop_num; ++i)
        {
            dest_data_ptr[i] = ((uint32_t)src_data_ptr[2 * i] + (uint32_t)src_data_ptr[2 * i + 1])/2;
        }
    }

    // save audio data
    ret = EnCQueue(&stream->pcm_queue, data, data_len/stream->ch_num);
    if (ret != CQ_OK)
    {
        LOG_I("input_pcm_queue Warning: discarded %d bytes from queue!", data_len);
        return BT_SVC_ERROR_NO;
    }

    return 0;
}

uint32_t bts_bt_src_ag_get_data(uint8_t* data, uint32_t data_len)
{
    int ret;
    uint16_t loop_num;
    int16_t *dest_data_ptr;
    int16_t *src_data_ptr;
    bts_bt_src_stream_t* stream= &bts_bt_src_ag_env.stream[BTS_BT_SRC_DIRECTION_RX];

    if (!stream->audio_buf)
    {
        return 0;
    }

    ret = DeCQueue(&stream->pcm_queue, data, data_len/stream->ch_num);
    if (ret != CQ_OK)
    {
        LOG_I("output_pcm_queue Warning: discarded %d bytes from queue!", data_len);
        return 0;
    }

    // Copy channel data
    if (stream->ch_num == 2)
    {
        src_data_ptr  = (int16_t*)(data + data_len/stream->ch_num) - 1;
        dest_data_ptr = (int16_t *)(data + data_len) - 1;
        loop_num = data_len/stream->ch_num/stream->bits_byte;
        for (int i=0; i<loop_num; ++i)
        {
            *dest_data_ptr     = *src_data_ptr;
            *(dest_data_ptr-1) = *src_data_ptr;
            dest_data_ptr     -= stream->ch_num;
            src_data_ptr      -= 1;
        }
    }

    return data_len;
}

void bts_bt_src_ag_func_get(bts_bt_src_output_func_t* func)
{
    func->open           = bts_bt_src_ag_open;
    func->close          = bts_bt_src_ag_close;
    func->stream_start   = bts_bt_src_ag_stream_start;
    func->stream_stop    = bts_bt_src_ag_stream_stop;
    func->stream_vol_set = bts_bt_src_ag_vol_set;
    func->data_send      = bts_bt_src_ag_send_data;
    func->data_get       = bts_bt_src_ag_get_data;
}

#endif
