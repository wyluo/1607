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
#if defined(BT_SOURCE) && defined(BT_A2DP_SRC_ROLE)

/****************************** header include ********************************/
#include <stdint.h>

#include "bt_service.h"
#include "bt_service_buf.h"
#include "bthost_logger.h"

#include "app_a2dp.h"
#include "bts_bt_src_if.h"

#include "usb_audio_app.h"

/***************************** external declaration *****************************/
extern const USB_AUDIO_SOURCE_EVENT_CALLBACK_T* app_a2dp_source_usb_get();
/***************************** macro defination *******************************/

/*****************************  type defination ********************************/
typedef struct
{
    const USB_AUDIO_SOURCE_EVENT_CALLBACK_T* usb_path;
} bts_bt_src_a2dp_env_t;
/*****************************  variable defination *****************************/
static bts_bt_src_a2dp_env_t bts_bt_src_a2dp_env = {0};

/*****************************  function declaration ****************************/
int bts_bt_src_a2dp_open()
{
    bts_bt_src_a2dp_env.usb_path = app_a2dp_source_usb_get();

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_a2dp_close()
{
    bts_bt_src_a2dp_env.usb_path = NULL;

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_a2dp_stream_start(uint8_t* dev_addr, bts_bt_src_stream_param_t* param)
{
    if (bts_bt_src_a2dp_env.usb_path && bts_bt_src_a2dp_env.usb_path->playback_start_cb)
    {
        bts_bt_src_a2dp_env.usb_path->playback_start_cb();
    }

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_a2dp_stream_stop()
{
    if (bts_bt_src_a2dp_env.usb_path && bts_bt_src_a2dp_env.usb_path->playback_stop_cb)
    {
        bts_bt_src_a2dp_env.usb_path->playback_stop_cb();
    }
    return BT_SVC_ERROR_NO;
}

int bts_bt_src_a2dp_stream_vol_set(uint8_t direction, int level)
{
    uint8_t a2dp_vol;

    if (direction == BTS_BT_SRC_DIRECTION_TX)
    {
        if (bts_bt_src_a2dp_env.usb_path && bts_bt_src_a2dp_env.usb_path->playback_vol_change_cb)
        {
            a2dp_vol = a2dp_convert_local_vol_to_bt_vol(level);
            bts_bt_src_a2dp_env.usb_path->playback_vol_change_cb(a2dp_vol);
        }
    }
    else
    {
        return BT_SVC_ERROR_UNKNOW;
    }
    return BT_SVC_ERROR_NO;
}

int bts_bt_src_a2dp_send_data(uint8_t* data, uint32_t data_len)
{
    if (bts_bt_src_a2dp_env.usb_path && bts_bt_src_a2dp_env.usb_path->data_recv_cb)
    {
        bts_bt_src_a2dp_env.usb_path->data_recv_cb(data, data_len);
    }

    return BT_SVC_ERROR_NO;
}

void bts_bt_src_a2dp_func_get(bts_bt_src_output_func_t* func)
{
    func->open           = bts_bt_src_a2dp_open;
    func->close          = bts_bt_src_a2dp_close;
    func->stream_start   = bts_bt_src_a2dp_stream_start;
    func->stream_stop    = bts_bt_src_a2dp_stream_stop;
    func->stream_vol_set = bts_bt_src_a2dp_stream_vol_set;
    func->data_send      = bts_bt_src_a2dp_send_data;
    func->data_get       = NULL;
}

#endif
