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
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "app_audio_bt_device.h"
#include "app_audio_route_manager.h"
#include "app_audio_route_manager_ut.h"


#ifdef AUDIO_MANAGER_TEST_ENABLE
typedef struct 
{
    uint32_t sample_rate;
    uint8_t bits_depth;
    uint8_t num_channels;
    uint32_t frame_samples;
    app_audio_arm_stream_read_callback read_cb;
} demo_output_info_t;

uint8_t read_data_buff[1024*10];
demo_output_info_t demo_env = {0};

static void demo_output_start(uint32_t sample_rate, uint8_t bits_depth, uint8_t num_channels, uint32_t frame_samples)
{
    demo_env.sample_rate = sample_rate;
    demo_env.bits_depth  = bits_depth;
    demo_env.num_channels = num_channels;
    demo_env.frame_samples = frame_samples;
    TRACE(0,"###demo route start param: %d, %d, %d, %d ###", sample_rate, bits_depth, num_channels, frame_samples);
}
static void demo_output_stop()
{
    TRACE(0,"###demo route stop ###");
}
static void demo_output_data(uint8_t *data_ptr, uint32_t data_len)
{
    TRACE(0,"###demo route data: len = %d ###", data_len);
    DUMP8("%02x ", data_ptr, 8);
}

static void demo_receive_ntf(void)
{
    uint32_t data_len;

    TRACE(0,"###demo route receive data ntf ###");
    data_len = demo_env.read_cb(read_data_buff, demo_env.frame_samples);
    TRACE(0,"###demo route read data: %d###", data_len);
    DUMP8("%02x ", read_data_buff, 8);
}

static void demo_reg_read_data_cb(app_audio_arm_stream_read_callback cb)
{
    demo_env.read_cb = cb;
    TRACE(0,"###demo route reg read callback, cb=%p ###", cb);
}

app_audio_arm_output_device_t route_demo = {
    .data_transfer_mode = 0,
    .output_start = demo_output_start,
    .output_stop  = demo_output_stop,
    .output_data  = demo_output_data,
    .output_receive_ntf = demo_receive_ntf,
    .output_reg_read_cb = demo_reg_read_data_cb,
};

void app_audio_arm_api_ut(int test_id)
{
    TRACE(0,"###app_audio_arm_api_ut: arm_test_id=%d", test_id);
    if (test_id ==0)
    {
        app_audio_arm_set_output(NULL);
    }
    else if (test_id ==1)
    {
        route_demo.data_transfer_mode = 0;
        app_audio_arm_set_output(&route_demo);
    }
    else
    {
        route_demo.data_transfer_mode = 1;
        app_audio_arm_set_output(&route_demo);
    }
}
#endif
