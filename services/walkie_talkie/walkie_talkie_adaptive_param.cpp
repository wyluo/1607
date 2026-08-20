/**
 * @copyright Copyright (c) 2015-2023 BES Technic.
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
 */
#include "hal_trace.h"
#include "walkie_talkie_dbg.h"
#include "walkie_talkie_config.h"
#include "walkie_talkie_adaptive_param.h"
#include "walkie_talkie_build_network.h"
#include "walkie_talkie.h"
#include "gap.h"

#define WT_MAX_AUDIO_FRAME_RATE_OF_SECOND_LEVEL 8000
static int wt_direct_audio_frame_rate_param = 8000;

static inline int walkie_talkie_get_direct_link_audio_frame_bitrate()
{
    return wt_direct_audio_frame_rate_param;
}

void walkie_talkie_set_direct_link_audio_frame_bitrate(int frame_rate)
{
    wt_direct_audio_frame_rate_param = frame_rate;
    if(wt_direct_audio_frame_rate_param > WT_MAX_AUDIO_FRAME_RATE_OF_SECOND_LEVEL)
    {
        wt_direct_audio_frame_rate_param = WT_MAX_AUDIO_FRAME_RATE_OF_SECOND_LEVEL;
    }
    LOG_I("W-T-A-P: cur codec frame_bitrate %d", wt_direct_audio_frame_rate_param);
}

void walkie_talkie_get_adaptive_param(walkie_adaptive_param_t* param, uint8_t grp_mem_count)
{
// TODO:  10ms exist unknown issue.
    param->flush_timeout  = 4;
#if defined(CHIP_BEST1502X)
    param->actv_idx       = 1;               // 20ms
    param->interval_min   = WALKIE_PER_T;    // 20ms
    param->interval_max   = WALKIE_PER_T;    // 20ms
    if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
    {
        param->frame_bitrate  = 6000;
    }
    else
    {
        param->frame_bitrate  = walkie_talkie_get_direct_link_audio_frame_bitrate();
        param->flush_timeout  = 2;
    }
    param->frame_duration = 40;              // 20ms
    param->burst_num      = 1;
    param->max_mtu_size   = 180;
#else
    if (grp_mem_count <= 2)
    {
        param->actv_idx       = 1;               // 20ms
        param->interval_min   = WALKIE_PER_T;    // 20ms
        param->interval_max   = WALKIE_PER_T;    // 20ms
        param->frame_bitrate  = 16000;
        param->frame_duration = 20;              // 20ms
        param->burst_num      = 1;
        param->max_mtu_size   = 180;
    }
    else if (grp_mem_count <= 7)
    {
        param->actv_idx       = 1;
        param->interval_min   = WALKIE_PER_T;             // 20ms
        param->interval_max   = WALKIE_PER_T;             // 20ms
        param->frame_bitrate  = 12000;           // 30bytes of one frame
        param->frame_duration = 20;
        param->burst_num      = 1;
        param->max_mtu_size   = 180;
    }
    else
    {
        param->actv_idx       = 2;                    // 40ms
        param->interval_min   = WALKIE_PER_T_1;       // 40ms
        param->interval_max   = WALKIE_PER_T_1;       // 40ms
        param->frame_bitrate  = 8000;                 // 40byte on one frame
        param->frame_duration = 40;
        param->burst_num      = 1;
        param->max_mtu_size   = 230;
    }
#endif

    LOG_I("W-T-Apt:adv itv min:%d max:%d bitrate:%d duration:%d,bn:%d mtu=%d", param->interval_min,
        param->interval_max, param->frame_bitrate, (uint32_t)param->frame_duration, param->burst_num,param->max_mtu_size);
}

void walkie_talkie_get_default_param(walkie_adaptive_param_t* param)
{
    param->actv_idx       = 2;  // 1:20ms   2: 40ms
    param->interval_min   = WALKIE_PER_T_1;
    param->interval_max   = WALKIE_PER_T_1;
    param->frame_bitrate  = AUDIO_DEFAULT_BITRATE;
    param->frame_duration = 40;
    param->burst_num      = SDU_BURST_NUM;
    param->max_mtu_size   = 230;
    param->flush_timeout  = 3;
    LOG_I("W-T-Apt:def adv itv min:%d max:%d bitrate:%d duration:%d,bn:%d mtu=%d", param->interval_min,
        param->interval_max, param->frame_bitrate, (uint32_t)param->frame_duration, param->burst_num,param->max_mtu_size);
}

