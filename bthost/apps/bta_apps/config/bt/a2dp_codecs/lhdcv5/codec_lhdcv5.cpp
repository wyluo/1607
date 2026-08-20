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

#ifdef A2DP_LHDCV5_ON
#define MODULE BTH_MID
#include "bthost_logger.h"
#include <stdio.h>
#include "cmsis_os.h"
#include "tgt_hardware.h"
#include "codec_lhdcv5.h"
#include "a2dp_codec_sbc.h"
#include "codec_lhdc.h"

void lhdcv5_info_parse(uint8_t * elements, lhdcv5_info_t * info)
{
    info->vendor_id = (uint32_t) elements[0];
    info->vendor_id |= ((uint32_t) elements[1]) << 8;
    info->vendor_id |= ((uint32_t) elements[2]) << 16;
    info->vendor_id |= ((uint32_t) elements[3]) << 24;

    info->codec_id = (uint16_t) elements[4];
    info->codec_id |= ((uint16_t) elements[5]) << 8;
    uint8_t config = elements[6];

    if (info->vendor_id == A2DP_LHDCV5_VENDOR_ID && info->codec_id == A2DP_LHDCV5_CODEC_ID) {

        DEBUG_INFO(2,"Vendor ID = 0x%08x, Codec ID = 0x%04x, LHDC Codec\n", info->vendor_id, info->codec_id);
        info->flen_select = A2DP_LHDCV5_FLEN_SELECT_DATA(config);
        DEBUG_INFO(2,"%s:[LHDCV5] CodecCfg flen_select:0x%02x\n", __func__, info->flen_select);

        switch (A2DP_LHDCV5_SR_DATA(config)) {
            case A2DP_LHDCV5_SR_48000:
                info->sample_rater = A2D_SBC_IE_SAMP_FREQ_48;
                DEBUG_INFO(1,"%s:CodecCfg sample_rate 48000\n", __func__);
                break;
            case A2DP_LHDCV5_SR_44100:
                info->sample_rater = A2D_SBC_IE_SAMP_FREQ_44;
                DEBUG_INFO(1,"%s:CodecCfg sample_rate 44100\n", __func__);
                break;
            case A2DP_LHDCV5_SR_96000:
                info->sample_rater = A2D_SBC_IE_SAMP_FREQ_96;
                DEBUG_INFO(1,"%s:CodecCfg sample_rate 96000\n", __func__);
                break;
//#if 0
            case A2DP_LHDCV5_SR_192000:
                info->sample_rater = A2D_SBC_IE_SAMP_FREQ_192;
                DEBUG_INFO(1,"%s:CodecCfg sample_rate 192000\n", __func__);
                break;
//#endif
        }

        config = elements[7];

        switch (A2DP_LHDCV5_FMT_DATA(config)) {
            case A2DP_LHDCV5_FMT_24:
                DEBUG_INFO(1,"%s:CodecCfg bits per sampe = 24", __func__);
                info->bits = 24;
                break;
            case A2DP_LHDCV5_FMT_16:
                info->bits = 16;
                DEBUG_INFO(1,"%s:CodecCfg bits per sampe = 16", __func__);
                break;
//#if 0
            case A2DP_LHDCV5_FMT_32:
                DEBUG_INFO(1,"%s:CodecCfg bits per sampe = 32", __func__);
                info->bits = 32;
                break;
//#endif
        }

        // SVNY: Other codec use sample_rate to indicate bit rate?
        info->max_sample_rate = 0x30 & config;
        DEBUG_INFO(2,"%s:lhdc codec max sample rate:%x\n", __func__, info->max_sample_rate);
#if 0
        info->min_sample_rate = 0xC0 & config;
        DEBUG_INFO(2,"%s:lhdc codec min sample rate:%x\n", __func__, info->min_sample_rate);
#endif
        config = elements[8];

        info->version_num = 0x0f & config;
        DEBUG_INFO(2,"%s:lhdc codec version num:%x\n", __func__, info->version_num);

        info->frame_duration = A2DP_LHDCV5_FRAME_DATA(config);
        DEBUG_INFO(2,"%s:[LHDCV5] lhdc codec frame_duration:0x%02x (2.5ms:%d, 5ms:%d, 10ms:%d)\n", __func__,
            info->frame_duration,
            !!(info->frame_duration & A2DP_LHDCV5_FRAME_2P5MS),
            !!(info->frame_duration & A2DP_LHDCV5_FRAME_5MS),
            !!(info->frame_duration & A2DP_LHDCV5_FRAME_10MS));

        config = elements[9];

        info->llc_enable = 0x40 & config;
        DEBUG_INFO(2,"%s:lhdc codec llc enable:%x \n", __func__, info->llc_enable);
#if 0
        info->lossless_enable = 0x80 & config;
        DEBUG_INFO(2,"%s:lhdc codec lossless enable:%x \n", __func__, info->lossless_enable);
#endif
    }
}

uint8_t a2dp_lhdcv5_get_flen_select(uint8_t * elements)
{
    uint32_t vendor_id = (uint32_t) elements[0];
    vendor_id |= ((uint32_t) elements[1]) << 8;
    vendor_id |= ((uint32_t) elements[2]) << 16;
    vendor_id |= ((uint32_t) elements[3]) << 24;
    uint16_t codec_id = (uint16_t) elements[4];
    codec_id |= ((uint16_t) elements[5]) << 8;

    if (vendor_id == A2DP_LHDCV5_VENDOR_ID && codec_id == A2DP_LHDCV5_CODEC_ID) {
        return A2DP_LHDCV5_FLEN_SELECT_DATA(elements[6]);
    }
    return A2DP_LHDCV5_FLEN_SELECT_5MS;
}

uint8_t a2dp_lhdcv5_get_frame_duration(uint8_t * elements)
{
    uint32_t vendor_id = (uint32_t) elements[0];
    vendor_id |= ((uint32_t) elements[1]) << 8;
    vendor_id |= ((uint32_t) elements[2]) << 16;
    vendor_id |= ((uint32_t) elements[3]) << 24;
    uint16_t codec_id = (uint16_t) elements[4];
    codec_id |= ((uint16_t) elements[5]) << 8;

    if (vendor_id == A2DP_LHDCV5_VENDOR_ID && codec_id == A2DP_LHDCV5_CODEC_ID) {
        return A2DP_LHDCV5_FRAME_DATA(elements[8]);
    }
    return A2DP_LHDCV5_FRAME_5MS;
}


uint8_t a2dp_lhdcv5_get_sample_rate(uint8_t * elements)
{
    uint32_t vendor_id = (uint32_t) elements[0];
    vendor_id |= ((uint32_t) elements[1]) << 8;
    vendor_id |= ((uint32_t) elements[2]) << 16;
    vendor_id |= ((uint32_t) elements[3]) << 24;
    uint16_t codec_id = (uint16_t) elements[4];
    codec_id |= ((uint16_t) elements[5]) << 8;

    uint8_t config = elements[6];
    if (vendor_id == A2DP_LHDCV5_VENDOR_ID && codec_id == A2DP_LHDCV5_CODEC_ID) {
	switch (A2DP_LHDCV5_SR_DATA(config)) {      
//#if 0
	case A2DP_LHDCV5_SR_192000:
	    return A2D_SBC_IE_SAMP_FREQ_192;
//#endif                
	case A2DP_LHDCV5_SR_96000:
	    return A2D_SBC_IE_SAMP_FREQ_96;
	case A2DP_LHDCV5_SR_48000:
	    return A2D_SBC_IE_SAMP_FREQ_48;
	case A2DP_LHDCV5_SR_44100:
	    return A2D_SBC_IE_SAMP_FREQ_44;
	}
    }
    return 0;
}

#endif
