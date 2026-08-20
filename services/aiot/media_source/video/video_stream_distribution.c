/*
* Copyright 2015-2023 BES.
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
* Author: jianchen@bestechnic.com
* Date: 2023-05-08
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#if defined(VIDEO_PLAYER) && !defined(CHIP_ROLE_DSP)
#include "ap_vplayer_app.h"
#endif
#include "media_log.h"
#include "video_stream_distribution.h"

struct subscribe_callback_s {
    subscribe_func_t subscribe_func;
    void* user_data;
};

static struct subscribe_callback_s callbacks[MAX_VIDEO_STREAM_NUMBER] = {0};

#if defined(VIDEO_PLAYER) && !defined(CHIP_ROLE_DSP)
static void video_source_input(uint32_t id, uint32_t stream, uint32_t addr, uint32_t dlen, uint32_t seq)
{
    int i = 0;
    for(i = 0; i < MAX_VIDEO_STREAM_NUMBER; i++) {
        if(callbacks[i].subscribe_func) {
            callbacks[i].subscribe_func((unsigned char*)addr, dlen, callbacks[i].user_data);
        }
    }
}
#endif

int video_stream_distribution_init()
{
    static int inited = 0;
    if(inited == 0) {
        inited = 1;
#if defined(VIDEO_PLAYER) && !defined(CHIP_ROLE_DSP)
        ap_vplayer_app_register_stream_ready(video_source_input);
#else
        DBG_LOG_W("No video source!!!");
#endif
    }
    return 0;
}

int video_stream_distribution_subscribe(subscribe_func_t subscribe, void* user_data)
{
    // Find
    int i = 0;
    for(i = 0; i < MAX_VIDEO_STREAM_NUMBER; i++) {
        if(callbacks[i].subscribe_func == subscribe && callbacks[i].user_data == user_data) {
            return 0;
        }
    }

    // Set
    for(i = 0; i < MAX_VIDEO_STREAM_NUMBER; i++) {
        if(callbacks[i].subscribe_func == NULL) {
            callbacks[i].subscribe_func = subscribe;
            callbacks[i].user_data = user_data;
            return 0;
        }
    }

    return -1;
}

void video_stream_distribution_unsubscribe(subscribe_func_t subscribe, void* user_data)
{
    // Clear
    int i = 0;
    for(i = 0; i < MAX_VIDEO_STREAM_NUMBER; i++) {
        if(callbacks[i].subscribe_func == subscribe && callbacks[i].user_data == user_data) {
            callbacks[i].subscribe_func = NULL;
            callbacks[i].user_data = NULL;
            return;
        }
    }
}

int video_stream_distribution_deinit()
{
    return 0;
}