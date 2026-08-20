/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "cmsis.h"
#include "plat_types.h"
#include <string.h>
#include "heap_api.h"
#include "hal_location.h"
#include "a2dp_decoder_internal.h"
#include "sbc_api.h"
#include "sbc_error_code.h"
#include "hal_timer.h"
#include "cmsis_os.h"
#include "a2dp_decoder_cc_common.h"
#include "a2dp_decoder_cc_off_bth.h"
#include "mihc_dec_interface.h"
#include "mihc_dec_get_mtu_info.h"
// #include "audio_codec_mihc.h"

/************************private macro defination***************************/
#define MIHC_CC_MAX_FRAME 4
#define MIHC_CC_MAX_SAMPLES 960
//
#define MIHC_OUT_CHANNEL 2
//
#define A2DP_MIHC_VERSION_1    (0x01)
//

/************************private type defination****************************/
typedef struct  {
    void *mihc_dec_pool;
    void *mihc_dec_hd;
    MIHC_DEC_INFO mihc_dec_info;
    MIHC_DEC_OUT  *mihc_dec_out;
    MIHC_MTU_INFO mihc_mtu_info;
    bool inited;
    uint32_t version;
    int32_t channel_model;
} a2dp_audio_cc_mihc_decoder_t;

static a2dp_audio_cc_mihc_decoder_t a2dp_audio_cc_mihc_decoder;

/**********************private function declaration*************************/
static void a2dp_audio_cc_mihc_init(void)
{
    CC_DECODE_LOG_I("%s", __func__);

    uint32_t handle_size = mihc2_dec_get_malloc_size(MIHC_OUT_CHANNEL);
    ASSERT_A2DP_DECODER(handle_size, "mihc decoder get size wrong %d", handle_size);
    off_bth_syspool_get_buff((uint8_t **)&a2dp_audio_cc_mihc_decoder.mihc_dec_pool, handle_size);
    // off_bth_syspool_get_buff((uint8_t **)&a2dp_audio_cc_mihc_decoder.mihc_dec_info.output_data_L, output_data_size);
    // off_bth_syspool_get_buff((uint8_t **)&a2dp_audio_cc_mihc_decoder.mihc_dec_info.output_data_R, output_data_size);
    // off_bth_syspool_get_buff((uint8_t **)&a2dp_audio_cc_mihc_decoder.mihc_mtu_info.sub_len, MIHC_CC_MAX_FRAME * sizeof(int32_t));

    ASSERT_A2DP_DECODER(a2dp_audio_cc_mihc_decoder.mihc_dec_pool, "mihc_dec_pool = NULL");
    // ASSERT_A2DP_DECODER(a2dp_audio_cc_mihc_decoder.mihc_dec_info.output_data_L, "output_data_L = NULL");
    // ASSERT_A2DP_DECODER(a2dp_audio_cc_mihc_decoder.mihc_dec_info.output_data_R, "output_data_R = NULL");
    // ASSERT_A2DP_DECODER(a2dp_audio_cc_mihc_decoder.mihc_mtu_info.sub_len, "sub_len = NULL");
    A2DP_DECODER_CHANNEL_SELECT_E channel_sel = (A2DP_DECODER_CHANNEL_SELECT_E)a2dp_decoder_cc_get_channel_sel();
    switch (channel_sel)
    {
        case A2DP_AUDIO_CHANNEL_SELECT_STEREO:
        case A2DP_AUDIO_CHANNEL_SELECT_LRMERGE:
            a2dp_audio_cc_mihc_decoder.channel_model = MIHC_DEC_OUT_FULL;
            break;
        case A2DP_AUDIO_CHANNEL_SELECT_LCHNL:
            a2dp_audio_cc_mihc_decoder.channel_model = MIHC_DEC_OUT_ONLY_L;
            break;
        case A2DP_AUDIO_CHANNEL_SELECT_RCHNL:
            a2dp_audio_cc_mihc_decoder.channel_model = MIHC_DEC_OUT_ONLY_R;
            break;
        default:
            CC_DECODE_LOG_W("channel select err:%d", channel_sel);
            break;
    }
    a2dp_audio_cc_mihc_decoder.version = a2dp_decoder_cc_get_mihc_version();
    // TRACE_A2DP_DECODER_W("[MIHC] version:%d", a2dp_audio_cc_mihc_decoder.version);
    a2dp_audio_cc_mihc_decoder.inited = false;
}

void a2dp_audio_cc_mihc_deinit(void)
{
    memset(&a2dp_audio_cc_mihc_decoder, 0, sizeof(a2dp_audio_cc_mihc_decoder_t));
}

static bool a2dp_audio_cc_mihc_decode_frame(a2dp_decoder_cc_media_data_t* pEncodedPacket,
    a2dp_decoder_cc_media_data_t* pPcmFrame)
{
    uint8_t *ibuff = pEncodedPacket->data;
    uint16_t isize = pEncodedPacket->data_len;
    // bool ret = true;
    int32_t err = 0;
    if(a2dp_audio_cc_mihc_decoder.version == A2DP_MIHC_VERSION_1)
    {
        err = mihc1_dec_parse_header(ibuff, &a2dp_audio_cc_mihc_decoder.mihc_dec_info);
    }else{
        err = mihc2_dec_parse_header(ibuff, &a2dp_audio_cc_mihc_decoder.mihc_dec_info);
    }
    if(err != 0)
    {
        TRACE_A2DP_DECODER_W("[MIHC][INPUT] ERROR MIHC FRAME !!!");
        DUMP8("%02x ", ibuff, 12);
        a2dp_audio_cc_mihc_decoder.inited = false;
        return false;
    }

    if(!a2dp_audio_cc_mihc_decoder.inited)
    {
        a2dp_audio_cc_mihc_decoder.mihc_dec_hd = mihc2_dec_init_and_set(a2dp_audio_cc_mihc_decoder.mihc_dec_pool, &a2dp_audio_cc_mihc_decoder.mihc_dec_info, ibuff);
        a2dp_audio_cc_mihc_decoder.inited = true;
    }

    a2dp_audio_cc_mihc_decoder.mihc_dec_out = mihc_dec2_process(ibuff, isize, a2dp_audio_cc_mihc_decoder.mihc_dec_hd, 
                                &a2dp_audio_cc_mihc_decoder.mihc_dec_info, MIHC_DEC_OUT_INT32, a2dp_audio_cc_mihc_decoder.channel_model);


    if (a2dp_audio_cc_mihc_decoder.mihc_dec_out->dec_err != 0) {
        TRACE_A2DP_DECODER_W("[MCU][MIHC] decode failed: 0x%x", a2dp_audio_cc_mihc_decoder.mihc_dec_out->dec_err);
        a2dp_audio_cc_mihc_decoder.inited = false;
        return false;
    }

    switch(a2dp_audio_cc_mihc_decoder.channel_model)
    {
        case MIHC_DEC_OUT_FULL:
            if(a2dp_audio_cc_mihc_decoder.mihc_dec_info.bits_per_sample == 16)
            {
                int16_t *output = (int16_t *)pPcmFrame->data;
                int32_t size = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len;
                for(int i = 0; i < size; i++)
                {
                    output[i] = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_data_itl_int32[i] >> 16;
                }
                pPcmFrame->data_len = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len * sizeof(int16_t);
            }else{
                int32_t *output = (int32_t *)pPcmFrame->data;
                int32_t size = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len;
                for(int i = 0; i < size; i++)
                {
                    output[i] = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_data_itl_int32[i] >> 8;
                }
                pPcmFrame->data_len = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len * sizeof(int32_t);
            }
            break;
        case MIHC_DEC_OUT_ONLY_L:
            if(a2dp_audio_cc_mihc_decoder.mihc_dec_info.bits_per_sample == 16)
            {
                int16_t *output = (int16_t *)pPcmFrame->data;
                int32_t *input = (int32_t *)a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                int32_t size = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len;
                for(int i = 0; i < size; i += 2)
                {
                    output[i] = input[i] >> 16;
                }
                pPcmFrame->data_len = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len * sizeof(int16_t);
            }else{
                int32_t *output = (int32_t *)pPcmFrame->data;
                int32_t *input = (int32_t *)a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                int32_t size = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len;
                for(int i = 0; i < size; i += 2)
                {
                    output[i] = input[i] >> 8;
                }
                pPcmFrame->data_len = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len * sizeof(int32_t);
            }
            break;
        case MIHC_DEC_OUT_ONLY_R:
            if(a2dp_audio_cc_mihc_decoder.mihc_dec_info.bits_per_sample == 16)
            {
                int16_t *output = (int16_t *)pPcmFrame->data;
                int32_t *input = (int32_t *)a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                int32_t size = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len;
                for(int i = 1; i < size; i += 2)
                {
                    output[i] = input[i] >> 16;
                }
                pPcmFrame->data_len = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len * sizeof(int16_t);
            }else{
                int32_t *output = (int32_t *)pPcmFrame->data;
                int32_t *input = (int32_t *)a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                int32_t size = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len;
                for(int i = 1; i < size; i+=2)
                {
                    output[i] = input[i] >> 8;
                }
                pPcmFrame->data_len = a2dp_audio_cc_mihc_decoder.mihc_dec_out->output_len * sizeof(int32_t);
            }
            break;
    }

    return  true;
}

A2DP_AUDIO_CC_DECODER_T a2dp_audio_cc_mihc_decoder_config =
{
    {44100, 1},
    a2dp_audio_cc_mihc_init,
    a2dp_audio_cc_mihc_deinit,
    a2dp_audio_cc_mihc_decode_frame,
    NULL,
    NULL,
};

