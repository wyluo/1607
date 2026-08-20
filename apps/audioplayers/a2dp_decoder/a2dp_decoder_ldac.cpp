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
// Standard C Included Files
#include "cmsis.h"
#include "plat_types.h"
#include <string.h>
#include "heap_api.h"
#include "hal_location.h"
#include "a2dp_decoder_internal.h"
#include "btapp.h"
#include "ldacBT.h"
#include "app_tws_ibrt_audio_analysis.h"
#ifndef A2DP_DECODER_CROSS_CORE
#include "bes_mem_api.h"
#endif
#if defined(A2DP_LDAC_PLC_ENABLED)
#include "sbcplc.h"
static float *cos_buf = NULL;
#define LDAC_SMOOTH_FRAME 1
#define LDAC_FADE_CNT 4
static struct PLC_State * ldac_plc_state0;
static struct PLC_State * ldac_plc_state1;
#endif

typedef struct
{
    A2DP_COMMON_MEDIA_FRAME_HEADER_T header;
    uint32_t frame_samples;

} a2dp_audio_ldac_decoder_frame_t;

#ifndef LDAC_MTU_LIMITER
#define LDAC_MTU_LIMITER (200)
#endif
static uint16_t decode_ldac_pcm_frame_length = 256*4*2*2;
static uint16_t ldac_list_samples = 256;
#define LDAC_HEADER_SYMBOL_WORD (0xaa)
#ifndef A2DP_DECODER_CROSS_CORE
static int a2dp_audio_ldac_decoder_init(void);
static void a2dp_audio_ldac_decoder_deinit(void);
#endif
#ifdef A2DP_CP_ACCEL
static bool cp_codec_reset;
#endif
static void inline a2dp_audio_convert_16bit_to_24bit(int32_t *out, int16_t *in, int pcm_len);
static A2DP_AUDIO_CONTEXT_T *a2dp_audio_context_p = NULL;
static A2DP_AUDIO_DECODER_LASTFRAME_INFO_T a2dp_audio_ldac_lastframe_info;
static uint16_t ldac_mtu_limiter = LDAC_MTU_LIMITER;
HANDLE_LDAC_BT LdacDecHandle = NULL;
heap_handle_t ldac_memhandle = NULL;
static btif_media_header_t ldac_decoder_last_valid_frame = {0,};
static bool ldac_decoder_last_valid_frame_ready = false;
/* Convert LDAC Error Code to string */
#define CASE_RETURN_STR(const) case const: return #const;
static const char * ldac_ErrCode2Str( int ErrCode )
{
    switch(ErrCode)
    {
            CASE_RETURN_STR(LDACBT_ERR_NONE);
            CASE_RETURN_STR(LDACBT_ERR_NON_FATAL);
            CASE_RETURN_STR(LDACBT_ERR_BIT_ALLOCATION);
            CASE_RETURN_STR(LDACBT_ERR_NOT_IMPLEMENTED);
            CASE_RETURN_STR(LDACBT_ERR_NON_FATAL_ENCODE);
            CASE_RETURN_STR(LDACBT_ERR_FATAL);
            CASE_RETURN_STR(LDACBT_ERR_SYNTAX_BAND);
            CASE_RETURN_STR(LDACBT_ERR_SYNTAX_GRAD_A);
            CASE_RETURN_STR(LDACBT_ERR_SYNTAX_GRAD_B);
            CASE_RETURN_STR(LDACBT_ERR_SYNTAX_GRAD_C);
            CASE_RETURN_STR(LDACBT_ERR_SYNTAX_GRAD_D);
            CASE_RETURN_STR(LDACBT_ERR_SYNTAX_GRAD_E);
            CASE_RETURN_STR(LDACBT_ERR_SYNTAX_IDSF);
            CASE_RETURN_STR(LDACBT_ERR_SYNTAX_SPEC);
            CASE_RETURN_STR(LDACBT_ERR_BIT_PACKING);
            CASE_RETURN_STR(LDACBT_ERR_ALLOC_MEMORY);
            CASE_RETURN_STR(LDACBT_ERR_FATAL_HANDLE);
            CASE_RETURN_STR(LDACBT_ERR_ILL_SYNCWORD);
            CASE_RETURN_STR(LDACBT_ERR_ILL_SMPL_FORMAT);
            CASE_RETURN_STR(LDACBT_ERR_ILL_PARAM);
            CASE_RETURN_STR(LDACBT_ERR_ASSERT_SAMPLING_FREQ);
            CASE_RETURN_STR(LDACBT_ERR_ASSERT_SUP_SAMPLING_FREQ);
            CASE_RETURN_STR(LDACBT_ERR_CHECK_SAMPLING_FREQ);
            CASE_RETURN_STR(LDACBT_ERR_ASSERT_CHANNEL_CONFIG);
            CASE_RETURN_STR(LDACBT_ERR_CHECK_CHANNEL_CONFIG);
            CASE_RETURN_STR(LDACBT_ERR_ASSERT_FRAME_LENGTH);
            CASE_RETURN_STR(LDACBT_ERR_ASSERT_SUP_FRAME_LENGTH);
            CASE_RETURN_STR(LDACBT_ERR_ASSERT_FRAME_STATUS);
            CASE_RETURN_STR(LDACBT_ERR_ASSERT_NSHIFT);
            CASE_RETURN_STR(LDACBT_ERR_ASSERT_CHANNEL_MODE);
            CASE_RETURN_STR(LDACBT_ERR_ENC_INIT_ALLOC);
            CASE_RETURN_STR(LDACBT_ERR_ENC_ILL_GRADMODE);
            CASE_RETURN_STR(LDACBT_ERR_ENC_ILL_GRADPAR_A);
            CASE_RETURN_STR(LDACBT_ERR_ENC_ILL_GRADPAR_B);
            CASE_RETURN_STR(LDACBT_ERR_ENC_ILL_GRADPAR_C);
            CASE_RETURN_STR(LDACBT_ERR_ENC_ILL_GRADPAR_D);
            CASE_RETURN_STR(LDACBT_ERR_ENC_ILL_NBANDS);
            CASE_RETURN_STR(LDACBT_ERR_PACK_BLOCK_FAILED);
            CASE_RETURN_STR(LDACBT_ERR_DEC_INIT_ALLOC);
            CASE_RETURN_STR(LDACBT_ERR_INPUT_BUFFER_SIZE);
            CASE_RETURN_STR(LDACBT_ERR_UNPACK_BLOCK_FAILED);
            CASE_RETURN_STR(LDACBT_ERR_UNPACK_BLOCK_ALIGN);
            CASE_RETURN_STR(LDACBT_ERR_UNPACK_FRAME_ALIGN);
            CASE_RETURN_STR(LDACBT_ERR_FRAME_LENGTH_OVER);
            CASE_RETURN_STR(LDACBT_ERR_FRAME_ALIGN_OVER);
            CASE_RETURN_STR(LDACBT_ERR_ALTER_EQMID_LIMITED);
            CASE_RETURN_STR(LDACBT_ERR_ILL_EQMID);
            CASE_RETURN_STR(LDACBT_ERR_ILL_SAMPLING_FREQ);
            CASE_RETURN_STR(LDACBT_ERR_ILL_NUM_CHANNEL);
            CASE_RETURN_STR(LDACBT_ERR_ILL_MTU_SIZE);
            CASE_RETURN_STR(LDACBT_ERR_HANDLE_NOT_INIT);
        default:
            return "unknown-error-code";
    }
}

char a_ErrorCodeStr[128];
const char * get_error_code_string( int error_code )
{
    int errApi, errHdl, errBlk;

    errApi = LDACBT_API_ERR( error_code );
    errHdl = LDACBT_HANDLE_ERR( error_code );
    errBlk = LDACBT_BLOCK_ERR( error_code );

    a_ErrorCodeStr[0] = '\0';
    strcat( a_ErrorCodeStr, "API:" );
    strcat( a_ErrorCodeStr, ldac_ErrCode2Str( errApi ) );
    strcat( a_ErrorCodeStr, " Handle:" );
    strcat( a_ErrorCodeStr, ldac_ErrCode2Str( errHdl ) );
    strcat( a_ErrorCodeStr, " Block:" );
    strcat( a_ErrorCodeStr, ldac_ErrCode2Str( errBlk ) );
    return a_ErrorCodeStr;
}

#define LDAC_FRAME_LEN_INDEX_106         106
#define LDAC_FRAME_LEN_INDEX_128         128
#define LDAC_FRAME_LEN_INDEX_160         160
#define LDAC_FRAME_LEN_INDEX_216         216
#define LDAC_FRAME_LEN_INDEX_326         326
#define LDAC_FRAME_LEN_INDEX_161         161
#define LDAC_FRAME_LEN_INDEX_143         143
#define LDAC_FRAME_LEN_INDEX_69          69

uint8_t get_ldac_frame_num(uint16_t frame_length_index)
{
    uint8_t frame_num = 0;
    switch(frame_length_index)
    {
        case LDAC_FRAME_LEN_INDEX_69:
            frame_num = 9;
            break;
        case LDAC_FRAME_LEN_INDEX_106:
            frame_num = 6;
            break;
        case LDAC_FRAME_LEN_INDEX_128:
            frame_num = 5;
            break;
        case LDAC_FRAME_LEN_INDEX_143:
            frame_num = 5;
            break;
        case LDAC_FRAME_LEN_INDEX_160:
            frame_num = 4;
            break;
        case LDAC_FRAME_LEN_INDEX_161:
            frame_num = 4;
            break;
        case LDAC_FRAME_LEN_INDEX_216:
            frame_num = 3;
            break;
        case LDAC_FRAME_LEN_INDEX_326:
            frame_num = 2;
            break;
        default:
            TRACE(1,"######Unknown ldac frame format: %d !!!!!",frame_length_index);
            break;
    }
    return frame_num;
}

static uint8_t get_ldac_frame_num_by_rawdata(uint8_t *buffer, uint32_t buffer_bytes)
{
    uint32_t frame_len = 0;
    uint32_t frame_len_with_head = 0;
    uint16_t data1 = 0;
    uint16_t data2 = 0;
    uint8_t frame_cnt = 0;
    for(uint32_t i=0; i<buffer_bytes; i+=frame_len_with_head,frame_cnt++) {
        data1 = (uint16_t)(buffer[i+1]&0x07);
        data2 = (uint16_t)buffer[i+2];
        frame_len = ((data1<< 6 &0xFFFF) | (data2 >> 2 & 0xFFFF));
        frame_len_with_head = frame_len + 4;
    }
    return frame_cnt;
}

#define LDAC_READBUF_SIZE   1024    /* pick something big enough to hold a bunch of frames */

/**
 * Decode LDAC data...
 */
//#include "os_tcb.h"
extern const char * get_error_code_string( int error_code );

#define DCODE_LDAC_PCM_FRAME_LENGTH 10224 *2

void ldac_ldac_param_changed_report (int val)
{
    a2dp_audio_decoder_param_change(val);
}

int check_ldac_header(uint8_t *buffer,uint32_t buff_len)
{
    int channel_mode = 0;
    uint32_t sample_rate = 0;
    int sample_count = 0;
    int ret=0;

    if(buff_len < 2)
        ret = -1;
    sample_rate = bta_get_curr_a2dp_sample_rate();
    sample_count = bta_sample_rate_convert_to_sample_count(sample_rate);
    channel_mode = bta_get_curr_a2dp_channel_mode();
    uint32_t i = 0;
    unsigned char sync2 = 0;
    unsigned char cci = 0;
    static unsigned char prev_sync2 = 0;
    static unsigned char count = 0;


    switch(channel_mode)
    {
        case LDACBT_CHANNEL_MODE_MONO:
            cci = LDAC_CCI_MONO;
            break;
        case LDACBT_CHANNEL_MODE_DUAL_CHANNEL:
            cci = LDAC_CCI_DUAL_CHANNEL;
            break;
        case LDACBT_CHANNEL_MODE_STEREO:
        default:
            cci = LDAC_CCI_STEREO;
            break;
    }

    if(sample_count == 1*44100)
    {
        sync2 = (0 << 5) | (cci << 3);
    }
    else if(sample_count == 1*48000)
    {
        sync2 = (1 << 5) | (cci << 3);
    }
    else if(sample_count == 2*44100)
    {
        sync2 = (2 << 5) | (cci << 3);
    }
    else if(sample_count == 2*48000)
    {
        sync2 = (3 << 5) | (cci << 3);
    }
    else
    {
        TRACE(0,"sample rate not surpoort !");
        ret=-2;
        return ret;
    }

    for(i=0; i<buff_len; i++)
    {
        if(buffer[i]== LDAC_HEADER_SYMBOL_WORD)
        {
            if((buffer[i+1] & 0xF8)==sync2)
            {
                break;
            }else{
                //does param changed?
                TRACE(0,"buffer[0x%02x] 0x%02x 0x%02x 0x%02x",i,buffer[i],buffer[i+1],buffer[i+2]);
                if(!prev_sync2) {
                    prev_sync2 = buffer[i+1] & 0xf8;
                    count++;
                } else if (prev_sync2 == (buffer[i+1] & 0xf8)){
                    count++;
                } else {
                    count = 0;
                    prev_sync2 = 0;
                }
                ret = -3;
                if (count == 100) {
                    count = 0;
                    prev_sync2 = 0;
                    ldac_ldac_param_changed_report(buffer[i+1] & 0xF8);
                }
                break;
            }
        }
    }
    if(i >= buff_len)
    {
        TRACE(0,"no find ldac header fs[0x%02x][0x%02x] sync2 = 0x%02x len = %d",sample_count,cci,sync2,buff_len);
        ret = -3;
    }
    return ret;
}

//#define A2DP_CP_ACCEL
#ifdef A2DP_CP_ACCEL
struct A2DP_CP_LDAC_IN_FRM_INFO_T
{
    uint16_t sequenceNumber;
    uint32_t timestamp;
    uint16_t curSubSequenceNumber;
    uint16_t totalSubSequenceNumber;
};

struct A2DP_CP_LDAC_OUT_FRM_INFO_T
{
    struct A2DP_CP_LDAC_IN_FRM_INFO_T in_info;
    uint16_t frame_samples;
    uint16_t decoded_frames;
    uint16_t frame_idx;
    uint16_t pcm_len;
};

extern "C" uint32_t get_in_cp_frame_cnt(void);
extern "C" unsigned int set_cp_reset_flag(uint8_t evt);
extern "C" uint32_t app_bt_stream_get_dma_buffer_samples(void);

int a2dp_cp_ldac_cp_decode(void);

TEXT_LDAC_LOC
POSSIBLY_UNUSED static int a2dp_cp_ldac_after_cache_underflow(void)
{
    TRACE(1,"%s", __func__);
    a2dp_cp_deinit();
    int ret = a2dp_cp_init(a2dp_cp_ldac_cp_decode, CP_PROC_DELAY_2_FRAMES);
    ASSERT(ret == 0, "%s: a2dp_cp_init() failed: ret=%d", __func__, ret);
    return ret;
}

static int a2dp_cp_ldac_mcu_decode(uint8_t *buffer, uint32_t buffer_bytes)
{
    if((buffer_bytes < decode_ldac_pcm_frame_length && (LDACBT_CHANNEL_MODE_MONO != bta_get_curr_a2dp_channel_mode()))
        || (buffer_bytes < decode_ldac_pcm_frame_length/2 && (LDACBT_CHANNEL_MODE_MONO == bta_get_curr_a2dp_channel_mode()))) {
        TRACE(1, "ldac_decode pcm_len = %d \n", buffer_bytes);
        return A2DP_DECODER_NO_ERROR;
    }

    if (cp_codec_reset) {
        cp_codec_reset = false;
        a2dp_audio_ldac_decoder_init();
    }

    if(!LdacDecHandle) {
        TRACE(0, "ldac decode not ready");
        return A2DP_DECODER_NO_ERROR;
    }

    uint32_t cp_buffer_frames_max = app_bt_stream_get_dma_buffer_samples()/2;
    if (cp_buffer_frames_max %(a2dp_audio_ldac_lastframe_info.frame_samples) ) {
        cp_buffer_frames_max =  cp_buffer_frames_max /(a2dp_audio_ldac_lastframe_info.frame_samples) + 1;
    } else {
        cp_buffer_frames_max =  cp_buffer_frames_max /(a2dp_audio_ldac_lastframe_info.frame_samples) ;
    }

    int dec_ret = 0;
    struct A2DP_CP_LDAC_OUT_FRM_INFO_T *p_out_info;
    uint32_t out_frame_len = sizeof(*p_out_info) + buffer_bytes;
    int ret = a2dp_cp_decoder_init(out_frame_len, cp_buffer_frames_max * 8);
    if (ret) {
        TRACE(2,"%s: a2dp_cp_decoder_init() failed: ret=%d", __func__, ret);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t * node = NULL;
    a2dp_audio_ldac_decoder_frame_t *ldac_decoder_frame_p = NULL;
    struct A2DP_CP_LDAC_IN_FRM_INFO_T in_info;
    // struct A2DP_CP_LDAC_OUT_FRM_INFO_T *p_out_info;
    int8_t refill_subframes = app_tws_ibrt_audio_analysis_get_refill_frames();
    if(refill_subframes < 0){
        // leave at leaset one entry in the audio list
        uint8_t delayCount = 0;
        while (1)
        {
            if (a2dp_audio_list_length(list)>1)
            {
                a2dp_audio_list_remove(list, a2dp_audio_list_node(a2dp_audio_list_begin(list)));
                refill_subframes = app_tws_ibrt_audio_analysis_update_refill_frames(1);
                if (refill_subframes >=0)
                {
                    break;
                }
            }
            else if (delayCount<3)
            {
                delayCount++;
                osDelay(2);
            }
            else
            {
                break;
            }
        }
    }
    else if(refill_subframes > 0){
        if (((node = a2dp_audio_list_begin(list)) != NULL)) {
            ldac_decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_list_node(node);
            if(ldac_decoder_frame_p){
                in_info.sequenceNumber = ldac_decoder_frame_p->header.sequenceNumber;
                in_info.timestamp = UINT32_MAX;
                in_info.curSubSequenceNumber = ldac_decoder_frame_p->header.curSubSequenceNumber;
                in_info.totalSubSequenceNumber = ldac_decoder_frame_p->header.totalSubSequenceNumber;

                TRACE(0, "seq %d current seq %d seq cnt %d", in_info.sequenceNumber,
                        in_info.curSubSequenceNumber, in_info.totalSubSequenceNumber);

                while (1)
                {
                    if (in_info.curSubSequenceNumber > 0)
                    {
                        in_info.curSubSequenceNumber--;
                    }
                    else
                    {
                        if (in_info.sequenceNumber > 0)
                        {
                            in_info.sequenceNumber--;
                        }
                        else
                        {
                            in_info.sequenceNumber = 0xFFFF;
                        }

                        in_info.curSubSequenceNumber = in_info.totalSubSequenceNumber-1;
                    }

                    ret = a2dp_cp_put_in_frame(&in_info, sizeof(in_info), ldac_decoder_frame_p->header.ptrData, ldac_decoder_frame_p->header.dataLen);
                    if (ret) {
                        TRACE_A2DP_DECODER_D("[MCU][LDAC] piff !!!!!!ret: %d ", ret);
                        break;
                    }

                    refill_subframes = app_tws_ibrt_audio_analysis_update_refill_frames(-1);
                    if (refill_subframes <= 0)
                    {
                        break;
                    }
                }
            }
        }
    }
    while ((node = a2dp_audio_list_begin(list)) != NULL) {
        a2dp_audio_ldac_decoder_frame_t * ldac_decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_list_node(node);
        struct A2DP_CP_LDAC_IN_FRM_INFO_T in_info;
        in_info.sequenceNumber = ldac_decoder_frame_p->header.sequenceNumber;
        in_info.timestamp = ldac_decoder_frame_p->header.timestamp;
        in_info.curSubSequenceNumber = ldac_decoder_frame_p->header.curSubSequenceNumber;
        in_info.totalSubSequenceNumber = ldac_decoder_frame_p->header.totalSubSequenceNumber;
        ret = a2dp_cp_put_in_frame(&in_info, sizeof(in_info), ldac_decoder_frame_p->header.ptrData, ldac_decoder_frame_p->header.dataLen);
        if (ret) {
            break;
        }
        a2dp_audio_list_remove(list, ldac_decoder_frame_p);
    }
    uint8_t * out = NULL;
    uint32_t out_len = 0;
    ret = a2dp_cp_get_full_out_frame((void **)&out, &out_len);
    if (ret) {
        if (!get_in_cp_frame_cnt()) {
            TRACE_A2DP_DECODER_I("[MCU][LDAC] cp cache underflow list:%d in_cp:%d", a2dp_audio_list_length(list), get_in_cp_frame_cnt());
            return A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
        }
        if (!a2dp_audio_sysfreq_boost_running()) {
            a2dp_audio_sysfreq_boost_start(1);
        }
        uint8_t delayCount = 0;
        do {
            osDelay(2);
            ret = a2dp_cp_get_full_out_frame((void **)&out, &out_len);
            if (ret) {
                if (delayCount >= 1) {
                    TRACE(2,"aud_list_len:%d. cp_get_in_frame:%d", a2dp_audio_list_length(list), get_in_cp_frame_cnt());
                    a2dp_cp_ldac_after_cache_underflow();
                    return A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
                }
            } else {
                break;
            }
            delayCount++;
        } while (1);
    }

    if (out_len == 0) {
        memset(buffer, 0, buffer_bytes);
        a2dp_cp_consume_full_out_frame();
        TRACE(1,"%s  olz!!!",__func__);
        return A2DP_DECODER_NO_ERROR;
    }

    if (out_len != out_frame_len)
    {
        TRACE(3,"%s: Bad out len %u (should be %u)", __func__, out_len, out_frame_len);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }

    p_out_info = (struct A2DP_CP_LDAC_OUT_FRM_INFO_T *)out;
        if (p_out_info->pcm_len) {
#if defined(A2DP_LDAC_PLC_ENABLED)
        if (p_out_info->in_info.sequenceNumber != UINT16_MAX)
#endif
        {
            a2dp_audio_ldac_lastframe_info.sequenceNumber = p_out_info->in_info.sequenceNumber;
            a2dp_audio_ldac_lastframe_info.timestamp = p_out_info->in_info.timestamp;
            a2dp_audio_ldac_lastframe_info.curSubSequenceNumber = p_out_info->in_info.curSubSequenceNumber;
            a2dp_audio_ldac_lastframe_info.totalSubSequenceNumber = p_out_info->in_info.totalSubSequenceNumber;
            a2dp_audio_ldac_lastframe_info.frame_samples = p_out_info->frame_samples;
            a2dp_audio_ldac_lastframe_info.decoded_frames += p_out_info->decoded_frames;
            a2dp_audio_ldac_lastframe_info.undecode_frames =
                a2dp_audio_list_length(list) + a2dp_cp_get_in_frame_cnt_by_index(p_out_info->frame_idx) - 1;
            a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_ldac_lastframe_info);
        }
    }

    if (p_out_info->pcm_len == buffer_bytes) {
        memcpy(buffer, p_out_info + 1, p_out_info->pcm_len);
        dec_ret = A2DP_DECODER_NO_ERROR;
    } else {
        TRACE(2,"%s  %d cp decoder error  !!!!!!", __func__, __LINE__);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }

    ret = a2dp_cp_consume_full_out_frame();
    if (ret) {
        TRACE(2,"%s: a2dp_cp_consume_full_out_frame() failed: ret=%d", __func__, ret);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }
    return dec_ret;
}

TEXT_LDAC_LOC
int a2dp_cp_ldac_cp_decode(void)
{
    uint8_t * out = NULL;
    uint32_t out_len = 0;
    enum CP_EMPTY_OUT_FRM_T out_frm_st = a2dp_cp_get_emtpy_out_frame((void **)&out, &out_len);
    if (out_frm_st != CP_EMPTY_OUT_FRM_OK && out_frm_st != CP_EMPTY_OUT_FRM_WORKING) {
        return out_frm_st;
    }
    struct A2DP_CP_LDAC_OUT_FRM_INFO_T * p_out_info = (struct A2DP_CP_LDAC_OUT_FRM_INFO_T *)out;
    ASSERT(out_len > sizeof(*p_out_info), "%s: Bad out_len %u (should > %u)", __func__, out_len, sizeof(*p_out_info));
    if (out_frm_st == CP_EMPTY_OUT_FRM_OK) {
        p_out_info->pcm_len = 0;
        p_out_info->decoded_frames = 0;
    }
    ASSERT(out_len > sizeof(*p_out_info) + p_out_info->pcm_len, "%s: Bad out_len %u (should > %u + %u)", __func__, out_len, sizeof(*p_out_info), p_out_info->pcm_len);

    uint8_t * dec_start = (uint8_t *)(p_out_info + 1) + p_out_info->pcm_len;
    uint32_t dec_len = out_len - (dec_start - (uint8_t *)out);

#if defined(A2DP_LDAC_PLC_ENABLED)
    int chnl_sel = a2dp_audio_context_p->chnl_sel;
#endif
    int bits_depth = a2dp_audio_context_p->audio_decoder.stream_info.bits_depth;

    int ret = 0;
    static int wrote_bytes = 1024;
    int32_t dec_sum = 0;
    while (dec_sum < (int32_t)dec_len) {
        uint8_t * in_buf = NULL;
        uint32_t in_len = 0;
        ret = a2dp_cp_get_in_frame((void **)&in_buf, &in_len);
        if (ret==0)
        {
            struct A2DP_CP_LDAC_IN_FRM_INFO_T * p_in_info;
            ASSERT(in_len > sizeof(*p_in_info), "%s: Bad in_len %u (should > %u)", __func__, in_len, sizeof(*p_in_info));
            p_in_info = (struct A2DP_CP_LDAC_IN_FRM_INFO_T *)in_buf;
            in_buf += sizeof(*p_in_info);
            in_len -= sizeof(*p_in_info);
            //TRACE(2,"decode:seq %d %d %d", p_in_info->sequenceNumber, p_in_info->curSubSequenceNumber,p_in_info->totalSubSequenceNumber);

            if(in_buf[0] != LDAC_HEADER_SYMBOL_WORD) {
                TRACE(2, "decode:seq %d %d", p_in_info->sequenceNumber, p_in_info->curSubSequenceNumber);
                DUMP8("%x ",in_buf,30);
            }
#if defined(A2DP_LDAC_PLC_ENABLED)
            int16_t *decoded_buf = (int16_t *)(dec_start+dec_sum);
            int smooth_len = ldac_list_samples * LDAC_SMOOTH_FRAME;
#endif
#if defined(A2DP_LDAC_PLC_ENABLED)
            if (p_in_info->timestamp != UINT32_MAX)
#else
            if (1)
#endif
            {
                int used_bytes = 0;
                ret = ldacBT_decode(LdacDecHandle, in_buf, dec_start+dec_sum, LDACBT_SMPL_FMT_S16, in_len, &used_bytes, &wrote_bytes);

                if(bits_depth == 24) {
                    a2dp_audio_convert_16bit_to_24bit((int32_t *)(dec_start+dec_sum), (int16_t *)(dec_start+dec_sum), wrote_bytes / sizeof(int16_t));
                    wrote_bytes*=2;
                }
                dec_sum += wrote_bytes;
                if(ret != 0) {
                    TRACE(1,"ldac decode error %d",ret);
                    ret = a2dp_cp_consume_in_frame();
                    ASSERT(ret == 0, "a2dp_cp_consume_in_frame failed: ret=%d", ret);
                    return A2DP_DECODER_DECODE_ERROR;
                }
#if defined(A2DP_LDAC_PLC_ENABLED)
                if(chnl_sel == 0 || chnl_sel == 1)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_good_frame(ldac_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, 0);
                        a2dp_plc_good_frame(ldac_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, 1);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_good_frame_24bit(ldac_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, 0);
                        a2dp_plc_good_frame_24bit(ldac_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, 1);
                    }
                }
                else if (chnl_sel == 2)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_good_frame(ldac_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_good_frame_24bit(ldac_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                }
                else if (chnl_sel == 3)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_good_frame(ldac_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_good_frame_24bit(ldac_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                }
#endif
            }
#if defined(A2DP_LDAC_PLC_ENABLED)
            else
            {
                if(chnl_sel == 0 || chnl_sel == 1)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_bad_frame(ldac_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, 0);
                        a2dp_plc_bad_frame(ldac_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, 1);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_bad_frame_24bit(ldac_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, 0);
                        a2dp_plc_bad_frame_24bit(ldac_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, 1);
                    }
                }
                else if (chnl_sel == 2)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_bad_frame(ldac_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_bad_frame_24bit(ldac_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                }
                else if (chnl_sel == 3)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_bad_frame(ldac_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_bad_frame_24bit(ldac_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }                    
                }
                TRACE_A2DP_DECODER_I("[LDAC] PLC bad frame %d %d %d len %d", p_in_info->sequenceNumber, p_in_info->curSubSequenceNumber, p_in_info->totalSubSequenceNumber, wrote_bytes);
                dec_sum += wrote_bytes;
            }
#endif
            ret = a2dp_cp_consume_in_frame();
            if (ret != 0) {
                TRACE(2,"%s: a2dp_cp_consume_in_frame() failed: ret=%d", __func__, ret);
            }
            ASSERT(ret == 0, "%s: a2dp_cp_consume_in_frame() failed: ret=%d", __func__, ret);
            memcpy(&p_out_info->in_info, p_in_info, sizeof(*p_in_info));
            p_out_info->decoded_frames++;
            p_out_info->frame_samples = ldac_list_samples;
            p_out_info->frame_idx = a2dp_cp_get_in_frame_index();
        }
        else
        {
#if defined(A2DP_LDAC_PLC_ENABLED)
            int16_t *decoded_buf = (int16_t *)(dec_start+dec_sum);
            int smooth_len = ldac_list_samples * LDAC_SMOOTH_FRAME;
            if(chnl_sel == 0 || chnl_sel == 1)
            {
                if(bits_depth == 16)
                {
                    a2dp_plc_bad_frame(ldac_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, 0);
                    a2dp_plc_bad_frame(ldac_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, 1);
                }
                else if(bits_depth == 24)
                {
                    a2dp_plc_bad_frame_24bit(ldac_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, 0);
                    a2dp_plc_bad_frame_24bit(ldac_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, 1);
                }
            }
            else if (chnl_sel == 2)
            {
                if(bits_depth == 16)
                {
                    a2dp_plc_bad_frame(ldac_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                }
                else if(bits_depth == 24)
                {
                    a2dp_plc_bad_frame_24bit(ldac_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                }
            }
            else if (chnl_sel == 3)
            {
                if(bits_depth == 16)
                {
                    a2dp_plc_bad_frame(ldac_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                }
                else if(bits_depth == 24)
                {
                    a2dp_plc_bad_frame_24bit(ldac_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                }
            }
            TRACE_A2DP_DECODER_I("[LDAC] PLC bad frame len %d", wrote_bytes);
            dec_sum += wrote_bytes;
            p_out_info->in_info.sequenceNumber = UINT16_MAX;
            p_out_info->decoded_frames++;
            p_out_info->frame_samples = ldac_list_samples;
            TRACE_A2DP_DECODER_I("cp_get_int_frame fail, output plc bad frame");
#else
            p_out_info->pcm_len += dec_sum;
            TRACE_A2DP_DECODER_I("cp_get_int_frame fail, ret=%d", ret);
            return 4;
#endif
        }
    }
    if ( dec_sum != (int32_t)dec_len ) {
        TRACE(2,"error!!! dec_sum:%d  != dec_len:%d", dec_sum, dec_len);
        ASSERT(0, "%s", __func__);
    }
    p_out_info->pcm_len += dec_sum;

    if (out_len <= sizeof(*p_out_info) + p_out_info->pcm_len) {
        ret = a2dp_cp_consume_emtpy_out_frame();
        ASSERT(ret == 0, "%s: a2dp_cp_consume_emtpy_out_frame() failed: ret=%d", __func__, ret);
    }
    return 0;
}
#endif

static void inline a2dp_audio_convert_16bit_to_24bit(int32_t *out, int16_t *in, int pcm_len)
{
    for (int i = pcm_len - 1; i >= 0; i--) {
        out[i] = ((int32_t)in[i] << 8);
    }
}

int a2dp_audio_ldac_mcu_decode_frame(uint8_t *buffer,uint32_t buffer_bytes)
{
#ifndef A2DP_DECODER_CROSS_CORE
    if((buffer_bytes < decode_ldac_pcm_frame_length && (LDACBT_CHANNEL_MODE_MONO != bta_get_curr_a2dp_channel_mode()))
        || (buffer_bytes < decode_ldac_pcm_frame_length/2 && (LDACBT_CHANNEL_MODE_MONO == bta_get_curr_a2dp_channel_mode()))) {
        TRACE(1,"ldac_decode pcm_len = %d \n", buffer_bytes);
        return A2DP_DECODER_NO_ERROR;
    }
    if(!LdacDecHandle) {
        TRACE(0,"ldac decode not ready");
        return A2DP_DECODER_NO_ERROR;
    }
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    int bits_depth = a2dp_audio_context_p->audio_decoder.stream_info.bits_depth;
    bool cache_underflow = false;
    int result = 0;
    int wrote_bytes = 0;
    int output_count = 0;
    for(uint16_t pcm_output_bytes = 0; pcm_output_bytes < buffer_bytes; pcm_output_bytes += wrote_bytes) {
        audio_node_t * node = a2dp_audio_list_begin(list);
        a2dp_audio_ldac_decoder_frame_t * ldac_decoder_frame_p = NULL;
        if (!node) {
            TRACE(0,"ldac decode cache underflow !");
            cache_underflow = true;
            goto exit;
        } else {
            ldac_decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_list_node(node);
            uint8_t * temp_buf_ptr1 = ldac_decoder_frame_p->header.ptrData;
            uint8_t * temp_buf_ptr2 = buffer + wrote_bytes * output_count;
            if(temp_buf_ptr1[0] != LDAC_HEADER_SYMBOL_WORD) {
                TRACE(2,"decode:seq %d %d",ldac_decoder_frame_p->header.sequenceNumber,ldac_decoder_frame_p->header.curSubSequenceNumber);
                DUMP8("%x ",temp_buf_ptr1,30);
            }
            int used_bytes = 0;
            result = ldacBT_decode(LdacDecHandle,temp_buf_ptr1,temp_buf_ptr2, LDACBT_SMPL_FMT_S16, ldac_decoder_frame_p->header.dataLen, &used_bytes, &wrote_bytes);
            if(bits_depth == 24){
                a2dp_audio_convert_16bit_to_24bit((int32_t *)temp_buf_ptr2, (int16_t *)temp_buf_ptr2, wrote_bytes / sizeof(int16_t));
                wrote_bytes *= 2;
            }
            output_count++;
            if(result !=0) {
                output_count=0;
                TRACE(4,"%s wb:%d bb:%d pb:%d",__func__,wrote_bytes,buffer_bytes,pcm_output_bytes);
                TRACE(2,"decode:seq %d %d",ldac_decoder_frame_p->header.sequenceNumber,ldac_decoder_frame_p->header.curSubSequenceNumber);
                DUMP8("%x ",temp_buf_ptr1,10);
                TRACE(1,"ldac decode error %d",result);
                result=A2DP_DECODER_DECODE_ERROR;
                goto exit;
            }
        }
        a2dp_audio_ldac_lastframe_info.sequenceNumber=ldac_decoder_frame_p->header.sequenceNumber;
        a2dp_audio_ldac_lastframe_info.timestamp=ldac_decoder_frame_p->header.timestamp;
        a2dp_audio_ldac_lastframe_info.curSubSequenceNumber = ldac_decoder_frame_p->header.curSubSequenceNumber;
        a2dp_audio_ldac_lastframe_info.totalSubSequenceNumber = ldac_decoder_frame_p->header.totalSubSequenceNumber;
        a2dp_audio_ldac_lastframe_info.frame_samples =ldac_decoder_frame_p->frame_samples ;
        a2dp_audio_ldac_lastframe_info.decoded_frames++;
        a2dp_audio_ldac_lastframe_info.undecode_frames = a2dp_audio_list_length(list)-1;
        a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_ldac_lastframe_info);
        a2dp_audio_list_remove(list, ldac_decoder_frame_p);
    }

exit:
    if(cache_underflow) {
        a2dp_audio_ldac_lastframe_info.undecode_frames = 0;
        a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_ldac_lastframe_info);
        result = A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
    }
    return result;
#else
    return 0;
#endif
}

static int a2dp_audio_ldac_decode_frame(uint8_t *buffer, uint32_t buffer_bytes)
{
    int ret = A2DP_DECODER_NO_ERROR;
    if (bta_get_curr_a2dp_channel_mode() == LDACBT_CHANNEL_MODE_MONO)
    {
#ifdef A2DP_CP_ACCEL
        ret = a2dp_cp_ldac_mcu_decode(buffer, buffer_bytes / sizeof(int16_t));
#else
        ret = a2dp_audio_ldac_mcu_decode_frame(buffer, buffer_bytes / sizeof(int16_t));
#endif
        int16_t *out_int16 = (int16_t *)buffer;
        int16_t wrote_samples = buffer_bytes / sizeof(int16_t);
        for (int32_t i = wrote_samples - 1; i >= 0; i--) {
            out_int16[2 * i + 1] = out_int16[i];
            out_int16[2 * i] = out_int16[i];
        }
    }
    else
    {
#ifdef A2DP_CP_ACCEL
        ret = a2dp_cp_ldac_mcu_decode(buffer, buffer_bytes);
#else
        ret = a2dp_audio_ldac_mcu_decode_frame(buffer, buffer_bytes);
#endif
    }
    return ret;
}

int a2dp_audio_ldac_preparse_packet(btif_media_header_t * header, uint8_t *buffer, uint32_t buffer_bytes)
{
    a2dp_audio_ldac_lastframe_info.sequenceNumber = header->sequenceNumber;
    a2dp_audio_ldac_lastframe_info.timestamp = header->timestamp;
    a2dp_audio_ldac_lastframe_info.curSubSequenceNumber = 0;
    a2dp_audio_ldac_lastframe_info.totalSubSequenceNumber = 0;
    a2dp_audio_ldac_lastframe_info.frame_samples = ldac_list_samples;
    a2dp_audio_ldac_lastframe_info.list_samples = ldac_list_samples;
    a2dp_audio_ldac_lastframe_info.decoded_frames = 0;
    a2dp_audio_ldac_lastframe_info.undecode_frames = 0;
    a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_ldac_lastframe_info);

    TRACE(4,"%s seq:%d timestamp:%d frame samples:%d", __func__, header->sequenceNumber, header->timestamp, a2dp_audio_ldac_lastframe_info.frame_samples);

    return A2DP_DECODER_NO_ERROR;
}


static void *a2dp_audio_ldac_frame_malloc(uint32_t packet_len)
{
    a2dp_audio_ldac_decoder_frame_t *decoder_frame_p = NULL;
    uint8_t *buffer = NULL;

    buffer = (uint8_t *)a2dp_audio_heap_malloc(packet_len);
    decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_heap_malloc(sizeof(a2dp_audio_ldac_decoder_frame_t));
    decoder_frame_p->header.ptrData = buffer;
    decoder_frame_p->header.dataLen = packet_len;
    return (void *)decoder_frame_p;
}

void a2dp_audio_ldac_free(void *packet)
{
    a2dp_audio_ldac_decoder_frame_t *decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)packet;
    a2dp_audio_heap_free(decoder_frame_p->header.ptrData);
    a2dp_audio_heap_free(decoder_frame_p);
}

static int a2dp_audio_ldac_header_parser_init(void)
{
    ldac_decoder_last_valid_frame_ready = false;
    memset(&ldac_decoder_last_valid_frame, 0, sizeof(ldac_decoder_last_valid_frame));
    return 0;
}

static int a2dp_audio_ldac_packet_recover_save_last(btif_media_header_t *ldac_decoder_frame)
{
    ldac_decoder_last_valid_frame = *ldac_decoder_frame;
    ldac_decoder_last_valid_frame_ready = true;
    return 0;
}

static int a2dp_audio_ldac_packet_recover_find_missing(btif_media_header_t *ldac_decoder_frame, uint8_t frame_cnt)
{
    uint16_t diff_seq = 0;
    uint32_t diff_timestamp = 0;
    uint32_t need_recover_pkt = 0;

    if (!ldac_decoder_last_valid_frame_ready){
        return need_recover_pkt;
    }

    diff_seq = a2dp_audio_get_passed(ldac_decoder_frame->sequenceNumber, ldac_decoder_last_valid_frame.sequenceNumber, UINT16_MAX);
    diff_timestamp = a2dp_audio_get_passed(ldac_decoder_frame->timestamp, ldac_decoder_last_valid_frame.timestamp, UINT32_MAX);
    if (diff_seq > 1){
        if (diff_timestamp%ldac_list_samples == 0){
            need_recover_pkt = diff_timestamp/ldac_list_samples;
            if (need_recover_pkt > frame_cnt){
                need_recover_pkt -= frame_cnt;
            }
        }else{
            diff_seq--;
            need_recover_pkt = diff_seq * frame_cnt;
        }

        TRACE_A2DP_DECODER_W("[LDAC][INPUT][PLC] seq:%d/%d stmp:%d/%d", ldac_decoder_frame->sequenceNumber, ldac_decoder_last_valid_frame.sequenceNumber,
                                                                                  ldac_decoder_frame->timestamp, ldac_decoder_last_valid_frame.timestamp);
        TRACE_A2DP_DECODER_W("[LDAC][INPUT][PLC] diff_seq:%d diff_stmp:%d missing:%d", diff_seq, diff_timestamp, need_recover_pkt);
    }

    return need_recover_pkt;
}

static int a2dp_audio_ldac_packet_recover_proc(btif_media_header_t *ldac_decoder_frame, a2dp_audio_ldac_decoder_frame_t *ldac_raw_frame, uint8_t frame_cnt)
{
    int nRet = A2DP_DECODER_NO_ERROR;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    int missing_pkt_cnt = 0;
    uint16_t diff_seq = 0;
    missing_pkt_cnt = a2dp_audio_ldac_packet_recover_find_missing(ldac_decoder_frame, frame_cnt);
    diff_seq = ldac_decoder_frame->sequenceNumber - ldac_decoder_last_valid_frame.sequenceNumber;
    if (missing_pkt_cnt && ldac_raw_frame && (a2dp_audio_list_length(list)+diff_seq*ldac_raw_frame->header.totalSubSequenceNumber) < ldac_mtu_limiter){
        for (uint8_t i =0; i<(diff_seq-1); i++)
        {
            for (uint8_t j =0; j<ldac_raw_frame->header.totalSubSequenceNumber; j++)
            {
                a2dp_audio_ldac_decoder_frame_t *frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_ldac_frame_malloc(ldac_raw_frame->header.dataLen);
                if (!frame_p){
                    nRet = A2DP_DECODER_MEMORY_ERROR;
                    goto exit;
                }
                frame_p->header.sequenceNumber = ldac_decoder_last_valid_frame.sequenceNumber + i + 1;
                frame_p->header.totalSubSequenceNumber = ldac_raw_frame->header.totalSubSequenceNumber;
                frame_p->header.curSubSequenceNumber = j;
                frame_p->header.timestamp = UINT32_MAX;
                memcpy(frame_p->header.ptrData, ldac_raw_frame->header.ptrData, ldac_raw_frame->header.dataLen);
                frame_p->header.dataLen = ldac_raw_frame->header.dataLen;
                a2dp_audio_list_append(list, frame_p);
            }
            TRACE(0, "ldac insert seq %d totalsub %d", ldac_decoder_last_valid_frame.sequenceNumber + i + 1, ldac_raw_frame->header.totalSubSequenceNumber);
        }
    }
exit:
    return nRet;
}

#define FRAME_LIST_MAX (8)
int a2dp_audio_ldac_store_packet(btif_media_header_t * header, uint8_t *buffer, uint32_t buffer_bytes)
{
    int nRet = A2DP_DECODER_NOT_SUPPORT;
    buffer++;
    buffer_bytes--;
    uint32_t frame_num = get_ldac_frame_num_by_rawdata(buffer, buffer_bytes);
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
#ifndef A2DP_LDAC_STORE_FRAMES_NO_CHECK
    a2dp_audio_ldac_decoder_frame_t *frame_list[FRAME_LIST_MAX] = {0,};
    uint8_t frame_list_idx = 0;
    bool find_err = false;
#endif
    if ((a2dp_audio_list_length(list) + frame_num) < ldac_mtu_limiter) {
        uint32_t frame_len = 0;
        uint32_t frame_cnt = 0;
        uint32_t frame_len_with_head = 0;
        for(uint32_t i=0; i<buffer_bytes; i+=frame_len_with_head,frame_cnt++) {
            uint16_t data1 = (uint16_t)(buffer[i+1]&0x07);
            uint16_t data2 = (uint16_t)buffer[i+2];
            frame_len = ((data1<< 6 &0xFFFF) | (data2 >> 2 & 0xFFFF));
            frame_len_with_head = frame_len + 4;
            int check_header_status = check_ldac_header(buffer+i, frame_len_with_head);
            if(!check_header_status) {
                a2dp_audio_ldac_decoder_frame_t *ldac_decoder_frame_p =
                    (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_ldac_frame_malloc(frame_len_with_head);
                ldac_decoder_frame_p->header.sequenceNumber = header->sequenceNumber;
                ldac_decoder_frame_p->header.curSubSequenceNumber = frame_cnt;
                ldac_decoder_frame_p->header.totalSubSequenceNumber = frame_num;
                ldac_decoder_frame_p->header.timestamp = header->timestamp;
                ldac_decoder_frame_p->header.dataLen = frame_len_with_head;
                ldac_decoder_frame_p->frame_samples = ldac_list_samples;
                memcpy(ldac_decoder_frame_p->header.ptrData, buffer+i, frame_len_with_head);
                //TRACE(0, "seq:%d len:%d i:%d buffer bytes:%d data:%x",header->sequenceNumber, frame_len,i,buffer_bytes,ldac_decoder_frame_p->header.ptrData[0]);
                //TRACE(0, "store seq:%d %d %d",header->sequenceNumber,ldac_decoder_frame_p->header.curSubSequenceNumber,ldac_decoder_frame_p->header.totalSubSequenceNumber);
#ifdef A2DP_LDAC_STORE_FRAMES_NO_CHECK
                if (frame_cnt == 0)
                {
                    nRet = a2dp_audio_ldac_packet_recover_proc(header, ldac_decoder_frame_p, frame_num);
                    if (nRet)
                    {
                        TRACE_A2DP_DECODER_W("[LDAC][INPUT] FIND ERR !!!");
                        return nRet;
                    }
                    a2dp_audio_ldac_packet_recover_save_last(header);
                }
                a2dp_audio_list_append(list, ldac_decoder_frame_p);
#else
                frame_list[frame_list_idx++] = ldac_decoder_frame_p;
                if (frame_list_idx >= FRAME_LIST_MAX){
                    find_err = true;
                    break;
                }
#endif
            } else {
                TRACE(1,"ERROR LDAC FRAME ret:%d",check_header_status);
                DUMP8("%02x ",buffer+i, 6);
                break;
            }
            nRet = A2DP_DECODER_NO_ERROR;
        }
#ifndef A2DP_LDAC_STORE_FRAMES_NO_CHECK
            if (find_err){
                TRACE_A2DP_DECODER_W("[LDAC][INPUT] FIND ERR !!!");
                for (int i = 0; i<frame_list_idx; i++){
                    a2dp_audio_ldac_free(frame_list[i]);
                }
                nRet = A2DP_DECODER_DECODE_ERROR;
            }else{
                nRet = a2dp_audio_ldac_packet_recover_proc(header, frame_list[0], frame_num);
                a2dp_audio_ldac_packet_recover_save_last(header);
                for (int i = 0; i<frame_list_idx; i++){
                    // TRACE(5,"store seq:%d %d %d",frame_list[i]->sequenceNumber,frame_list[i]->curSubSequenceNumber,frame_list[i]->totalSubSequenceNumber);
                    a2dp_audio_list_append(list, frame_list[i]);
                }
            }
#endif
    } else {
        TRACE(3,"%s list full current list_len step1:%d buff_len:%d", __func__, a2dp_audio_list_length(list), buffer_bytes);
        nRet = A2DP_DECODER_MTU_LIMTER_ERROR;

    }
    return nRet;
}

int a2dp_audio_ldac_discards_packet(uint32_t packets)
{
    int nRet = A2DP_DECODER_MEMORY_ERROR;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t *node = NULL;
    a2dp_audio_ldac_decoder_frame_t *ldac_decoder_frame_p = NULL;
#ifdef A2DP_CP_ACCEL
    a2dp_cp_reset_frame();
#endif
    if (packets <= a2dp_audio_list_length(list))
    {
        for (uint8_t i=0; i<packets; i++)
        {
            node = a2dp_audio_list_begin(list);
            if (node)
            {
                ldac_decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_list_node(node);
                a2dp_audio_list_remove(list, ldac_decoder_frame_p);
            }
        }
        nRet = A2DP_DECODER_NO_ERROR;
    }
    TRACE(3,"%s packets:%d nRet:%d", __func__, packets, nRet);
    return nRet;

}

int a2dp_audio_ldac_info_get(void *info)
{
    return A2DP_DECODER_NO_ERROR;
}



#ifndef A2DP_DECODER_CROSS_CORE
static int a2dp_audio_ldac_decoder_init(void)
{
    int sample_count = 0;
    uint32_t sample_rate = bta_get_curr_a2dp_sample_rate();
    int channel_mode = bta_get_curr_a2dp_channel_mode();
    sample_count = bta_sample_rate_convert_to_sample_count(sample_rate);
    if(LdacDecHandle == NULL) {
        ldac_cc_mem_init_with_extra_alloc(a2dp_audio_heap_malloc, a2dp_audio_heap_cmalloc, a2dp_audio_heap_free);
        if (( LdacDecHandle= ldacBT_get_handle()) == (HANDLE_LDAC_BT)NULL) {
            TRACE(0,"Error: Can not Get LDAC Handle!\n");
            return 1;
        }
    }

    TRACE(2,"a2dp_audio_ldac_decoder_init sample count=%d, channel_mode = %d\n", sample_count, channel_mode);
    TRACE(0,"ldac need init here!!!! \n");
    if ((LdacDecHandle = ldacBT_get_handle()) == (HANDLE_LDAC_BT)NULL) {
        TRACE(0,"Error: Can not Get LDAC Handle!\n");
        return 1;
    }
    int result = ldacBT_init_handle_decode(LdacDecHandle,channel_mode,sample_count,0,0,0);
    if (result) {
        TRACE(1,"[ERR] Initializing LDAC Handle for synthesis! Error code %s\n", get_error_code_string(ldacBT_get_error_code(LdacDecHandle)));
        return 2;
    }
    return 0;
}

static void a2dp_audio_ldac_decoder_deinit(void)
{
    if(LdacDecHandle != NULL)
    {
        ldacBT_free_handle(LdacDecHandle);
        LdacDecHandle = NULL;
    }
}

static int a2dp_audio_ldac_list_checker(void)
{
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t *node = NULL;
    a2dp_audio_ldac_decoder_frame_t *ldac_decoder_frame_p = NULL;
    int cnt = 0;

    do
    {

        // TRACE(1,"cnt:%d",cnt);
        ldac_decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_ldac_frame_malloc(216+4);
        if (ldac_decoder_frame_p)
        {
            a2dp_audio_list_append(list, ldac_decoder_frame_p);
        }
        cnt++;
    }
    while(ldac_decoder_frame_p && cnt < LDAC_MTU_LIMITER);

    do
    {
        node = a2dp_audio_list_begin(list);
        if (node)
        {
            ldac_decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_list_node(node);
            a2dp_audio_list_remove(list, ldac_decoder_frame_p);
        }
    }
    while(node);

    TRACE(3,"%s cnt:%d list:%d", __func__, cnt, a2dp_audio_list_length(list));


    return 0;
}
#endif

int a2dp_audio_ldac_channel_select(A2DP_AUDIO_CHANNEL_SELECT_E chnl_sel)
{
#ifndef A2DP_DECODER_CROSS_CORE
    LDAC_DECODER_CHANNEL_SELECT_E ldac_decoder_channel_select = LDAC_DECODER_CHANNEL_SELECT_SELECT_STEREO;
    switch(chnl_sel)
    {
        case A2DP_AUDIO_CHANNEL_SELECT_STEREO:
            ldac_decoder_channel_select = LDAC_DECODER_CHANNEL_SELECT_SELECT_STEREO;
            break;
        case A2DP_AUDIO_CHANNEL_SELECT_LRMERGE:
            ldac_decoder_channel_select = LDAC_DECODER_CHANNEL_SELECT_SELECT_LRMERGE;
            break;
        case A2DP_AUDIO_CHANNEL_SELECT_LCHNL:
            ldac_decoder_channel_select = LDAC_DECODER_CHANNEL_SELECT_LCHNL;
           break;
        case A2DP_AUDIO_CHANNEL_SELECT_RCHNL:
            ldac_decoder_channel_select = LDAC_DECODER_CHANNEL_SELECT_RCHNL;
        default:
            break;
    }
    ldacBT_set_channel_sel(ldac_decoder_channel_select);

    TRACE(2, "[%s] chnl sel: %d", __FUNCTION__, chnl_sel);
#endif
    return 0;
}

int a2dp_audio_ldac_init(A2DP_AUDIO_OUTPUT_CONFIG_T *config, void *context)
{
    TRACE_A2DP_DECODER_I("[LDAC INIT]");

    a2dp_audio_context_p = (A2DP_AUDIO_CONTEXT_T *)context;

    int sample_count = 0;
    uint32_t sample_rate = bta_get_curr_a2dp_sample_rate();
    sample_count = bta_sample_rate_convert_to_sample_count(sample_rate);
    TRACE_A2DP_DECODER_I("ldac init sample_count %d",sample_count);
    if (sample_count > 96000) {
        ldac_list_samples = 512;
        decode_ldac_pcm_frame_length = 512*4*2*2;
    }else if (sample_count > 48000) {
        ldac_list_samples = 256;
        decode_ldac_pcm_frame_length = 256*4*2*2;
    }
    else {
        ldac_list_samples = 128;
        decode_ldac_pcm_frame_length = 128*4*2*2;
    }

    a2dp_audio_ldac_header_parser_init();
    memset(&a2dp_audio_ldac_lastframe_info, 0, sizeof(A2DP_AUDIO_DECODER_LASTFRAME_INFO_T));
    a2dp_audio_ldac_lastframe_info.stream_info = *config;
    a2dp_audio_ldac_lastframe_info.frame_samples= ldac_list_samples;
    a2dp_audio_ldac_lastframe_info.list_samples = ldac_list_samples;
    a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_ldac_lastframe_info);

    ASSERT(a2dp_audio_context_p->dest_packet_mut < LDAC_MTU_LIMITER, "%s MTU OVERFLOW:%u/%u", __func__, a2dp_audio_context_p->dest_packet_mut, LDAC_MTU_LIMITER);
#ifndef A2DP_DECODER_CROSS_CORE
#if defined(A2DP_LDAC_PLC_ENABLED)
    int smooth_len = ldac_list_samples * LDAC_SMOOTH_FRAME;
    cos_buf = (float *)a2dp_audio_heap_malloc((smooth_len*LDAC_FADE_CNT)*sizeof(float));
    cos_generate(cos_buf, smooth_len*LDAC_FADE_CNT, smooth_len);
    A2DP_PLC_CODEC_TYPE ldac_type = sample_count > 48000 ? A2DP_PLC_CODEC_TYPE_LDAC_256 : A2DP_PLC_CODEC_TYPE_LDAC_128;
    ldac_plc_state0 = (struct PLC_State*)a2dp_audio_heap_malloc(sizeof(struct PLC_State));
    a2dp_plc_init(ldac_plc_state0, ldac_type);
    ldac_plc_state1 = (struct PLC_State*)a2dp_audio_heap_malloc(sizeof(struct PLC_State));
    a2dp_plc_init(ldac_plc_state1, ldac_type);
#endif
#ifdef A2DP_CP_ACCEL
    int ret;
    cp_codec_reset = true;
    ret = a2dp_cp_init(a2dp_cp_ldac_cp_decode, CP_PROC_DELAY_1_FRAME);
    ASSERT(ret == 0, "%s: a2dp_cp_init() failed: ret=%d", __func__, ret);
#else
    a2dp_audio_ldac_decoder_init();
#endif
    a2dp_audio_ldac_list_checker();
#endif
    return A2DP_DECODER_NO_ERROR;
}


int a2dp_audio_ldac_deinit(void)
{
#ifndef A2DP_DECODER_CROSS_CORE
#if defined(A2DP_LDAC_PLC_ENABLED)
    a2dp_audio_heap_free(cos_buf);
    a2dp_audio_heap_free(ldac_plc_state0);
    a2dp_audio_heap_free(ldac_plc_state1);
#endif
#ifdef A2DP_CP_ACCEL
    a2dp_cp_deinit();
#endif
    a2dp_audio_ldac_decoder_deinit();
#endif
    return A2DP_DECODER_NO_ERROR;
}


int  a2dp_audio_ldac_synchronize_packet(A2DP_AUDIO_SYNCFRAME_INFO_T *sync_info,uint32_t mask)
{
    int nRet = A2DP_DECODER_SYNC_ERROR;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t *node = NULL;
    a2dp_audio_ldac_decoder_frame_t *ldac_decoder_frame_p = NULL;

    int list_len = a2dp_audio_list_length(list);

    for (uint16_t i=0; i<list_len; i++)
    {
        node = a2dp_audio_list_begin(list);
        if (node)
        {
            ldac_decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_list_node(node);
            //  if (A2DP_AUDIO_SYNCFRAME_CHK(ldac_decoder_frame_p->header.sequenceNumber  == sync_info->sequenceNumber, A2DP_AUDIO_SYNCFRAME_MASK_SEQ,       mask)&&
            //      A2DP_AUDIO_SYNCFRAME_CHK(ldac_decoder_frame_p->header.timestamp       == sync_info->timestamp,      A2DP_AUDIO_SYNCFRAME_MASK_TIMESTAMP, mask))

            if(A2DP_AUDIO_SYNCFRAME_CHK(ldac_decoder_frame_p->header.sequenceNumber         == sync_info->sequenceNumber,        A2DP_AUDIO_SYNCFRAME_MASK_SEQ,        mask)&&
                A2DP_AUDIO_SYNCFRAME_CHK(ldac_decoder_frame_p->header.curSubSequenceNumber   == sync_info->curSubSequenceNumber,  A2DP_AUDIO_SYNCFRAME_MASK_CURRSUBSEQ, mask)&&
                A2DP_AUDIO_SYNCFRAME_CHK(ldac_decoder_frame_p->header.totalSubSequenceNumber == sync_info->totalSubSequenceNumber,A2DP_AUDIO_SYNCFRAME_MASK_TOTALSUBSEQ,mask))
            {
                nRet = A2DP_DECODER_NO_ERROR;
                break;
            }
            a2dp_audio_list_remove(list, ldac_decoder_frame_p);
        }
    }

    node = a2dp_audio_list_begin(list);
    if (node)
    {
        ldac_decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_list_node(node);
        TRACE(4,"%s nRet:%d SEQ:%d timestamp:%d", __func__, nRet, ldac_decoder_frame_p->header.sequenceNumber, ldac_decoder_frame_p->header.timestamp);
    }
    else
    {
        //TRACE(2,"%s nRet:%d", __func__, nRet);
        if((ldac_decoder_frame_p != NULL) && (sync_info != NULL))
        {
            TRACE(5,"%s, nRet:%d SEQ:%d timestamp:%d sync %d/%d", __func__, \
                nRet, ldac_decoder_frame_p->header.sequenceNumber, ldac_decoder_frame_p->header.timestamp,sync_info->sequenceNumber,sync_info->timestamp);
        }
    }

    return nRet;
}

int a2dp_audio_ldac_synchronize_dest_packet_mut(uint16_t packet_mut)
{
    audio_node_t *node = NULL;
    uint32_t list_len = 0;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    a2dp_audio_ldac_decoder_frame_t *ldac_decoder_frame_p = NULL;

    list_len = a2dp_audio_list_length(list);
    if (list_len > packet_mut)
    {
        do
        {
            node = a2dp_audio_list_begin(list);
            if (node)
            {
                ldac_decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_list_node(node);
                a2dp_audio_list_remove(list, ldac_decoder_frame_p);
            }     
        }
        while(a2dp_audio_list_length(list) > packet_mut);
    }

    TRACE(2,"%s list:%d", __func__, a2dp_audio_list_length(list));
    return A2DP_DECODER_NO_ERROR;

}

static int a2dp_audio_ldac_headframe_info_get(A2DP_AUDIO_HEADFRAME_INFO_T* headframe_info)
{
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t *node = NULL;
    a2dp_audio_ldac_decoder_frame_t *decoder_frame_p = NULL;

    if (a2dp_audio_list_length(list))
    {
        node = a2dp_audio_list_begin(list);
        if(!node)
        {
            memset(headframe_info, 0, sizeof(A2DP_AUDIO_HEADFRAME_INFO_T));
            return A2DP_DECODER_DECODE_ERROR;
        }
        decoder_frame_p = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_list_node(node);
        headframe_info->sequenceNumber = decoder_frame_p->header.sequenceNumber;
        headframe_info->timestamp = decoder_frame_p->header.timestamp;
        headframe_info->curSubSequenceNumber = decoder_frame_p->header.curSubSequenceNumber;
        headframe_info->totalSubSequenceNumber = decoder_frame_p->header.totalSubSequenceNumber;
    }
    else
    {
        memset(headframe_info, 0, sizeof(A2DP_AUDIO_HEADFRAME_INFO_T));
        return A2DP_DECODER_AUDIO_LIST_ERROR;
    }

    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_ldac_convert_list_to_samples(uint32_t *samples)
{
    uint32_t list_len = 0;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;

    list_len = a2dp_audio_list_length(list);
    *samples = ldac_list_samples*list_len;

    TRACE(3, "%s list:%d samples:%d", __func__, list_len, *samples);

    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_ldac_discards_samples(uint32_t samples)
{
    int nRet = A2DP_DECODER_SYNC_ERROR;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    a2dp_audio_ldac_decoder_frame_t *ldac_decoder_frame = NULL;
    audio_node_t *node = NULL;
    int need_remove_list = 0;
    uint32_t list_samples = 0;
    ASSERT(!(samples%ldac_list_samples), "%s samples err:%d", __func__, samples);

    a2dp_audio_ldac_convert_list_to_samples(&list_samples);
    if (list_samples >= samples)
    {
        need_remove_list = samples/ldac_list_samples;
        for (int i=0; i<need_remove_list; i++)
        {
            node = a2dp_audio_list_begin(list);
            if (node)
            {
                ldac_decoder_frame = (a2dp_audio_ldac_decoder_frame_t *)a2dp_audio_list_node(node);

                // TRACE(1,"discard seq:%d %d %d",ldac_decoder_frame->header.sequenceNumber,ldac_decoder_frame->header.curSubSequenceNumber,ldac_decoder_frame->header.totalSubSequenceNumber);
                a2dp_audio_list_remove(list, ldac_decoder_frame);
            } 
        }
        nRet = A2DP_DECODER_NO_ERROR;
    }

    return nRet;
}


extern const A2DP_AUDIO_DECODER_T a2dp_audio_ldac_decoder_config =
{
    {96000, 2, 16},
    0,{0},
    a2dp_audio_ldac_init,
    a2dp_audio_ldac_deinit,
    a2dp_audio_ldac_decode_frame,
    a2dp_audio_ldac_preparse_packet,
    a2dp_audio_ldac_store_packet,
    a2dp_audio_ldac_discards_packet,
    a2dp_audio_ldac_synchronize_packet,
    a2dp_audio_ldac_synchronize_dest_packet_mut,
    a2dp_audio_ldac_convert_list_to_samples,
    a2dp_audio_ldac_discards_samples,
    a2dp_audio_ldac_headframe_info_get,
    a2dp_audio_ldac_info_get,
    a2dp_audio_ldac_free,
    a2dp_audio_ldac_channel_select,
};

