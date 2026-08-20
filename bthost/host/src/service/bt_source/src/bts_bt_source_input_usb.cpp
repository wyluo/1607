/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#if defined(BT_SOURCE)

/****************************** header include ********************************/
#include <stdint.h>

#include "bt_service.h"
#include "bthost_logger.h"

#include "bts_bt_src_if.h"
#include "usb_audio_app.h"
#include "usb_audio_frm_defs.h"

/***************************** external declaration *****************************/

/***************************** macro defination *******************************/

/*****************************  type defination ********************************/
typedef struct
{
    struct USB_AUDIO_PARAM audio_param;
} bts_bt_src_usb_env_t;

/*****************************  variable defination *****************************/
static bts_bt_src_usb_env_t bts_bt_src_usb_env = {0};

/*****************************  function declaration ****************************/
static void bts_bt_src_usb_data_palyback_cb(uint8_t *pcm_buf, uint32_t len)
{
    bts_bt_src_data_send(pcm_buf, len);
}

static void bts_bt_src_usb_data_capture_cb(uint8_t* pcm_buf, uint32_t len)
{
    bts_bt_src_data_get(pcm_buf, len);
}

static void bts_bt_src_usb_playback_start_cb(void)
{
    bts_bt_src_stream_start(BTS_BT_SRC_DIRECTION_TX, 
        (bts_bt_src_stream_param_t*)&bts_bt_src_usb_env.audio_param);
}

static void  bts_bt_src_usb_playback_stop_cb(void)
{
    bts_bt_src_stream_stop(BTS_BT_SRC_DIRECTION_TX);
}

static void bts_bt_src_usb_capture_start_cb(void)
{
    bts_bt_src_stream_start(BTS_BT_SRC_DIRECTION_RX, 
        (bts_bt_src_stream_param_t*)&bts_bt_src_usb_env.audio_param);
}

static void bts_bt_src_usb_capture_stop_cb(void)
{
    bts_bt_src_stream_stop(BTS_BT_SRC_DIRECTION_RX);
}

static void bts_bt_src_usb_playback_vol_cb(uint32_t level)
{
    bts_bt_src_vol_set(BTS_BT_SRC_DIRECTION_TX, level);
}

static void bts_bt_src_usb_capture_vol_cb(uint32_t level)
{
    bts_bt_src_vol_set(BTS_BT_SRC_DIRECTION_RX, level);
}

static struct USB_AUDIO_SOURCE_EVENT_CALLBACK_T bts_bt_src_usb_cb_list =
{
    .data_recv_cb           = bts_bt_src_usb_data_palyback_cb,
    .data_send_cb           = bts_bt_src_usb_data_capture_cb,
    .data_prep_cb           = NULL,
    .playback_start_cb      = bts_bt_src_usb_playback_start_cb,
    .playback_stop_cb       = bts_bt_src_usb_playback_stop_cb,
    .capture_start_cb       = bts_bt_src_usb_capture_start_cb,
    .capture_stop_cb        = bts_bt_src_usb_capture_stop_cb,
    .playback_vol_change_cb = bts_bt_src_usb_playback_vol_cb,
    .capture_vol_change_cb  = bts_bt_src_usb_capture_vol_cb,
};

int bts_bt_src_input_usb_stream(bool operate, uint8_t directiom)
{
    if (operate)
    {
        usb_audio_app(true);
    }
    else
    {
        usb_audio_app(false);
    }

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_input_usb_open(uint8_t input_type)
{
    bts_bt_src_input_usb_stream(false, BTS_BT_SRC_DIRECTION_TX_RX);
    usb_audio_source_config_init(&bts_bt_src_usb_cb_list);
    usb_audio_get_param(&bts_bt_src_usb_env.audio_param);
    LOG_I("[%s][%d]:%d, %d, %d", __FUNCTION__, __LINE__,
        bts_bt_src_usb_env.audio_param.playback_sample_rate,
        bts_bt_src_usb_env.audio_param.playback_ch_num,
        bts_bt_src_usb_env.audio_param.playback_bits_byte);

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_input_usb_close(void)
{
    usb_audio_source_config_init(NULL);

    return BT_SVC_ERROR_NO;
}

static bts_bt_src_input_func_t bts_bt_src_input_usb_list = 
{
    .open         = bts_bt_src_input_usb_open,
    .close        = bts_bt_src_input_usb_close,
    .stream_set   = bts_bt_src_input_usb_stream,
};

void bts_bt_src_input_usb_get(bts_bt_src_input_func_t** input)
{
    *input = &bts_bt_src_input_usb_list;
}

#endif //BT_SOURCE
