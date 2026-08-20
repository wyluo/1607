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

#ifndef __WALKIE_TALKIE_ADAPTIVE_PARAM_H__
#define __WALKIE_TALKIE_ADAPTIVE_PARAM_H__

typedef struct
{
    uint8_t actv_idx;
    /// Minimum periodic advertising interval (in unit of 1.25ms). Must be greater than 20ms
    uint16_t    interval_min;
    /// Maximum periodic advertising interval (in unit of 1.25ms). Must be greater than 20ms
    uint16_t    interval_max;

    int         frame_bitrate;
    int         frame_duration;
    uint8_t     burst_num;
    uint8_t     max_mtu_size;
    uint8_t     flush_timeout;
}walkie_adaptive_param_t;

void walkie_talkie_get_adaptive_param(walkie_adaptive_param_t* param, uint8_t grp_mem_count);

void walkie_talkie_get_default_param(walkie_adaptive_param_t* param);

void walkie_talkie_set_direct_link_audio_frame_bitrate(int frame_rate);

#endif /* __WALKIE_TALKIE_ADAPTIVE_PARAM_H__ */
