/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#pragma once

#include "bta_bt_api.h"

#define MAX_SEP_NUM 10

#ifdef __cplusplus
extern "C" {
#endif

typedef struct{
    uint16_t                    hfp_version;
    uint8_t                     hfp_role;
    uint32_t                    hfp_features;
    uint16_t                    hfp_sdp_features;
    uint8_t                     hfp_server_channel;
    bt_hfp_audio_codec_t        hfp_codec_type;

    uint16_t                    a2dp_version;
    uint16_t                    a2dp_avdtp_version;
    uint8_t                     a2dp_role;
    uint16_t                    a2dp_features;

    uint8_t                     sep_num;
    uint8_t                     sep_inuse[MAX_SEP_NUM];
    uint8_t                     sep_id[MAX_SEP_NUM];
    uint8_t                     raw_codec_type[MAX_SEP_NUM];
    bt_a2dp_codec_type_t        sub_codec_type[MAX_SEP_NUM];
} oppo_adapt_profiles_info_t;

void oppo_adapt_get_profiles_info(oppo_adapt_profiles_info_t *out_info);

#ifdef __cplusplus
}
#endif
