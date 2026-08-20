/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#ifndef __WALKIE_TALKIE_TRANS_AUDIO_BUF_H__
#define __WALKIE_TALKIE_TRANS_AUDIO_BUF_H__
#include "walkie_talkie_utils.h"
#include "walkie_talkie_config.h"
#include "list.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef WT_ROUTE_ENABLE

typedef struct
{
    uint8_t audio_src_id[WALKIE_KEEP_SPEAKING_USR_CNT];
    uint8_t audio_sn[WALKIE_KEEP_SPEAKING_USR_CNT];
    uint8_t mix_user_array_size;
    bool    last_pcm;
}wt_mix_header_t;

void walkie_trans_audio_init(APP_WT_AUDIO_STREAM_INFO_T* stream_info);

void walkie_trans_buf_init();

uint16_t walkie_trans_get_trans_data(uint8_t *p_data, uint16_t *data_len, uint8_t data_num_by_one_device);

void wt_audio_forward_audio_data_on_receive(uint8_t *p_data, uint16_t data_len, wt_media_route_header_t *route_header);

uint8_t walkie_get_relay_playback_count();

#endif

void walkie_trans_free_resource();


#ifdef __cplusplus
}
#endif

#endif /* __WALKIE_TALKIE_TRANS_AUDIO_BUF_H__ */
