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
#include "hal_trace.h"
#include "oppo_bt_adapter.h"
#include "cstring"
void oppo_adapt_get_profiles_info(oppo_adapt_profiles_info_t *out_info)
{
    bt_hfp_local_caps_t hfp_caps = {};
    bta_hf_get_local_caps(&hfp_caps);
    out_info->hfp_role = 1; // hf
    out_info->hfp_version = hfp_caps.version;
    out_info->hfp_sdp_features = hfp_caps.sdp_features;
    out_info->hfp_features = hfp_caps.support_features;
    out_info->hfp_server_channel = hfp_caps.server_channel;

    TRACE(0, "hfp_caps version 0x%04x sdp_features 0x%04x support_features 0x%08x server_channel 0x%02x",
        out_info->hfp_version, out_info->hfp_sdp_features, out_info->hfp_features, out_info->hfp_server_channel);

#if defined(SCO_FORCE_CVSD)
    out_info->hfp_codec_type = BT_HFP_AUDIO_CODEC_CVSD;
#else
    out_info->hfp_codec_type = BT_HFP_AUDIO_CODEC_MSBC;
#endif
    bt_a2dp_local_sep_info_t sep_info = {0};
    out_info->a2dp_role = 1; // sink
    for (int i = 0; i < MAX_SEP_NUM; i++)
    {
        memset(&sep_info, 0, sizeof(bt_a2dp_local_sep_info_t));

        if (bta_a2dp_get_local_sep_info(i, &sep_info) != 0)
        {
            break;
        }
        if (i == 0)
        {
            out_info->a2dp_avdtp_version = sep_info.avdtp_version;
            out_info->a2dp_version = sep_info.a2dp_version;
            out_info->a2dp_features = sep_info.support_features;
        }

        out_info->sep_id[i] = sep_info.seid;
        out_info->sep_inuse[i] = sep_info.inuse;
        out_info->raw_codec_type[i] = sep_info.spec_codec_type;
        if (sep_info.spec_codec_type == 0)
        {
            out_info->sub_codec_type[i] = BT_A2DP_CODEC_SBC;
        }
        else if (sep_info.spec_codec_type == 2)
        {
            out_info->sub_codec_type[i] = BT_A2DP_CODEC_AAC;
        }
        else if (sep_info.sub_codec_type != 0 && sep_info.spec_codec_type == 0xFF)
        {
            out_info->sub_codec_type[i] = (bt_a2dp_codec_type_t)(sep_info.sub_codec_type + 2);
        }

        out_info->sep_num++;
        TRACE(0, "a2dp_sep %d/%d seid 0x%02x sep_inuse 0x%02x raw_codec_type 0x%02x sub_codec_type 0x%02x",
            i, MAX_SEP_NUM,
            out_info->sep_id[i], out_info->sep_inuse[i],
            out_info->raw_codec_type[i], out_info->sub_codec_type[i]);
    }
    TRACE(0, "a2dp_caps avdtp_version 0x%04x a2dp_version 0x%04x support_features 0x%04x",
        out_info->a2dp_avdtp_version, out_info->a2dp_version, out_info->a2dp_features);
}
