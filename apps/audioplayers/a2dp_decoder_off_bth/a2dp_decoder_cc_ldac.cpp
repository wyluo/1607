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
#include "hal_timer.h"
#include "cmsis_os.h"
#include "a2dp_decoder_cc_common.h"
#include "a2dp_decoder_cc_off_bth.h"
#include "btapp.h"
#include "ldacBT.h"
#include "bes_mem_api.h"

#if defined(A2DP_LDAC_PLC_ENABLED)
#include "sbcplc.h"
static float *cos_buf = NULL;
#define LDAC_SMOOTH_FRAME 1
static struct PLC_State * ldac_plc_state0;
static struct PLC_State * ldac_plc_state1;
static int ldac_packet_len = 256;
#endif

#ifndef LDAC_MTU_LIMITER
#define LDAC_MTU_LIMITER (200)
#endif

// #define CC_LDAC_MEMPOOL_SIZE                (72*1024)


/**********************private function declaration*************************/
static void a2dp_decoder_cc_ldac_init(void);
static void a2dp_decoder_cc_ldac_deinit(void);
static bool a2dp_decoder_cc_ldac_decode_frame(a2dp_decoder_cc_media_data_t* pEncodedPacket,
    a2dp_decoder_cc_media_data_t* pPcmFrame);


/************************private variable defination************************/
static HANDLE_LDAC_BT LdacDecHandle = NULL;
// heap_handle_t ldac_memhandle = NULL;
// static uint8_t *a2dp_decoder_cc_codec_mem_pool = NULL;

A2DP_AUDIO_CC_DECODER_T a2dp_audio_cc_ldac_decoder_config =
{
    {44100, 1},
    a2dp_decoder_cc_ldac_init,
    a2dp_decoder_cc_ldac_deinit,
    a2dp_decoder_cc_ldac_decode_frame,
};

/****************************function defination****************************/
static void a2dp_decoder_cc_ldac_init(void)
{
    int result;
    int sample_count = a2dp_decoder_cc_get_sample_rate();
    CC_DECODE_LOG_I("%s %d %d", __func__, a2dp_decoder_cc_get_channnel_mode(), sample_count);

#if defined(A2DP_LDAC_PLC_ENABLED)
    int ldac_list_samples;
    A2DP_PLC_CODEC_TYPE ldac_type;

    if (sample_count > 96000) {
        ldac_list_samples = 512;
        ldac_type = A2DP_PLC_CODEC_TYPE_LDAC_256;
        CC_DECODE_LOG_E("Error: ldac_type do not support sample_count:%d!\n", sample_count);
    } else if (sample_count > 48000) {
        ldac_list_samples = 256;
        ldac_type = A2DP_PLC_CODEC_TYPE_LDAC_256;
    } else {
        ldac_list_samples = 128;
        ldac_type = A2DP_PLC_CODEC_TYPE_LDAC_128;
    }
    ldac_packet_len = ldac_list_samples * LDAC_SMOOTH_FRAME;
    int ldac_smooth_len = ldac_packet_len * 4;
    off_bth_syspool_get_buff((uint8_t **)(&ldac_plc_state0), sizeof(PLC_State));
    off_bth_syspool_get_buff((uint8_t **)(&ldac_plc_state1), sizeof(PLC_State));
    off_bth_syspool_get_buff((uint8_t **)(&cos_buf), sizeof(float)*ldac_smooth_len);

    a2dp_plc_init(ldac_plc_state0, ldac_type);
    a2dp_plc_init(ldac_plc_state1, ldac_type);
    cos_generate(cos_buf, ldac_smooth_len, ldac_packet_len);
#endif

    if(LdacDecHandle==NULL)
    {
        ldac_cc_mem_init();
        //syspool_init();
        // off_bth_syspool_get_buff(&a2dp_decoder_cc_codec_mem_pool, CC_LDAC_MEMPOOL_SIZE);
        // ASSERT(a2dp_decoder_cc_codec_mem_pool, "%s size:%d", __func__, CC_LDAC_MEMPOOL_SIZE);
        // ldac_memhandle = heap_register(a2dp_decoder_cc_codec_mem_pool, CC_LDAC_MEMPOOL_SIZE);
        if (( LdacDecHandle = ldacBT_get_handle()) == (HANDLE_LDAC_BT)NULL)
        {
            CC_DECODE_LOG_I("Error: Can not Get LDAC Handle!\n");
            osDelay(1);
        }

    }
    result = ldacBT_init_handle_decode(LdacDecHandle,a2dp_decoder_cc_get_channnel_mode(),a2dp_decoder_cc_get_sample_rate(),0,0,0);
    if(result != LDACBT_ERR_NONE)
    {
        CC_DECODE_LOG_I("ldacBT init failed,  Error code is %d", ldacBT_get_error_code(LdacDecHandle));
    }
}


static void a2dp_decoder_cc_ldac_deinit(void)
{
    if(LdacDecHandle != NULL)
    {
        ldacBT_free_handle(LdacDecHandle);
        LdacDecHandle = NULL;
    }
}


static uint8_t decoded_buf[4096] = {0};

static void inline a2dp_audio_convert_16bit_to_24bit(int32_t *out, int16_t *in, int pcm_len)
{
    for (int i = pcm_len - 1; i >= 0; i--) {
        out[i] = ((int32_t)in[i] << 8);
    }
}

static int a2dp_decoder_cc_ldac_convert_24bit_to_4byte(char * buf, int lens)
{
    int i = 0;
    int * p = (int*)(buf+lens/3*4 - 4);
    int val;
    /* start processing from the end of buf, no need to apply for memory */
    for(i=lens-3; i>=0; i=i-3, p--){
        val  = 0x000000ff & (buf[i]);
        val |= 0x0000ff00 & (buf[i+1] << 8);
        val |= 0xffff0000 & (buf[i+2] << 16);
        *p = (int)(val);
    }
    return lens/3*4;
}

static bool a2dp_decoder_cc_ldac_decode_frame(a2dp_decoder_cc_media_data_t* pEncodedPacket,
    a2dp_decoder_cc_media_data_t* pPcmFrame)
{
    ASSERT(LdacDecHandle != NULL, "LdacDecHandle is invalid");
    CC_DECODE_LOG_D("%s dataLen = %d %d",__func__, pEncodedPacket->data_len, pPcmFrame->data_len);
    POSSIBLY_UNUSED int used_bytes = 0;
    POSSIBLY_UNUSED int result = 0;
    int encoded_len = pEncodedPacket->data_len;
    static int wrote_bytes = 2048;
    int bits_depth = a2dp_decoder_cc_get_bits_depth();
    uint32_t pcm_output_len = 0;

#if defined(A2DP_LDAC_PLC_ENABLED)
    uint8_t chan = a2dp_decoder_cc_get_channel();
#endif

#if defined(A2DP_LDAC_PLC_ENABLED)
    if (!pEncodedPacket->isPLC)
#else
    if (1)
#endif
    {
        result = ldacBT_decode(LdacDecHandle, pEncodedPacket->data, decoded_buf, LDACBT_SMPL_FMT_S24, encoded_len, (int *)&used_bytes, (int *)&wrote_bytes);
        if(bits_depth == 24) {
            pcm_output_len = a2dp_decoder_cc_ldac_convert_24bit_to_4byte((char*)decoded_buf, wrote_bytes);
        }else{
            pcm_output_len = wrote_bytes;
        }

        if (result != LDACBT_ERR_NONE) {
            CC_DECODE_LOG_I("ldacBT decode failed[%d], Error code is %d", result,ldacBT_get_error_code(LdacDecHandle));
            return false;
        }
        // TRACE_A2DP_DECODER_I("ldac a2dp_plc_good_frame:wrote_bytes=%d,encoded_len=%d,used_bytes=%d",wrote_bytes,encoded_len,used_bytes);
#if defined(A2DP_LDAC_PLC_ENABLED)
        if(A2DP_AUDIO_CHANNEL_SELECT_STEREO == chan){
            if(bits_depth == 16){
                a2dp_plc_good_frame(ldac_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, ldac_packet_len, 2, 0);
                a2dp_plc_good_frame(ldac_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, ldac_packet_len, 2, 1);
            }
            else {
                a2dp_plc_good_frame_24bit(ldac_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, ldac_packet_len, 2, 0);
                a2dp_plc_good_frame_24bit(ldac_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, ldac_packet_len, 2, 1);
            }
        }else {
            if(bits_depth == 16){
                a2dp_plc_good_frame(ldac_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, ldac_packet_len, 2, chan - 2);
            }
            else {
                a2dp_plc_good_frame_24bit(ldac_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, ldac_packet_len, 2, chan - 2);
            }
        }
#endif
    }
#if defined(A2DP_LDAC_PLC_ENABLED)
    else{
        pcm_output_len = ldac_packet_len * 2 * ((bits_depth == 16) ? 2 : 4);
        TRACE_A2DP_DECODER_I("ldac PLC bad frame,seq:%d, total:%d pcm_output_len:%d(%d/%d/%d) wrote_bytes:%d",
                                                                        pEncodedPacket->pkt_seq_nb,
                                                                        pEncodedPacket->totalSubSequenceNumber,
                                                                        pcm_output_len,
                                                                        ldac_packet_len,
                                                                        chan,
                                                                        bits_depth,
                                                                        wrote_bytes);
        if(A2DP_AUDIO_CHANNEL_SELECT_STEREO == chan){
            if(bits_depth == 16){
                a2dp_plc_bad_frame(ldac_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, ldac_packet_len, 2, 0);
                a2dp_plc_bad_frame(ldac_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, ldac_packet_len, 2, 1);
            }
            else {
                a2dp_plc_bad_frame_24bit(ldac_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, ldac_packet_len, 2, 0);
                a2dp_plc_bad_frame_24bit(ldac_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, ldac_packet_len, 2, 1);
            }
        }else {
            if(bits_depth == 16){
                a2dp_plc_bad_frame(ldac_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, ldac_packet_len, 2, chan - 2);
            }
            else {
                a2dp_plc_bad_frame_24bit(ldac_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, ldac_packet_len, 2, chan - 2);
            }
        }
    }
#endif
    pPcmFrame->data_len = pcm_output_len;
    memcpy(pPcmFrame->data, decoded_buf, pcm_output_len);
    return true;
}
