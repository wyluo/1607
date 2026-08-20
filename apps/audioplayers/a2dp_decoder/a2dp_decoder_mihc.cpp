/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "plat_types.h"
#include "heap_api.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "app_bt_audio.h"
#include "a2dp_decoder_internal.h"
#include "a2dp_decoder_cp.h"
#include "mihc_dec_interface.h"
#include "mihc_dec_get_mtu_info.h"
#include "app_tws_ibrt_audio_analysis.h"
#include "audio_dump.h"
#include "a2dp_codec_mihc.h"
#include "audio_policy.h"

/**mihc parameter
 * samplerate, 8/16/24/32/44.1/48/96 (KHz)
 * bitrate, Lossy 128~900, Lossless 800~900 (Kbps)
 * bit depth, 16/24 (bits)
 * duration, 5/10 (ms)
 * dec chMode, 0/1/2, L/R/LR
*/

#ifndef MIHC_MTU_LIMITER
#define MIHC_MTU_LIMITER (80)
#endif
//max frame per packet
#define MIHC_MAX_FRAME 4
//max bitrate 900Kbps 10ms
#define MIHC_READBUF_SIZE 1125
//8 16 24 32 44.1 48 96
static uint32_t MIHC_OUT_SAMPLES=480;
//
#define MIHC_OUT_CHANNEL 2
//
// #define MIHC_VER 2
// #define MIHC_MCPS_CALCULATE

typedef struct  {
    void *mihc_dec_pool;
    void *mihc_dec_hd;
    MIHC_DEC_INFO mihc_dec_info;
    MIHC_DEC_OUT  *mihc_dec_out;
    MIHC_MTU_INFO mihc_mtu_info;
    bool inited;
    uint32_t version;
    int32_t channel_model;
} a2dp_audio_mihc_decoder_t;

#ifdef MIHC_MCPS_CALCULATE
typedef struct
{
    uint64_t total_time_in_us;
    uint64_t total_etime_in_us;
    uint32_t total_mips;
    uint32_t cur_mips;
    uint32_t max_mips;
} aob_codec_time_info_t;

static aob_codec_time_info_t aob_decode_time_info = {0};
#endif

typedef struct {
    A2DP_COMMON_MEDIA_FRAME_HEADER_T header;
} a2dp_audio_mihc_decoder_frame_t;

int a2dp_audio_mihc_reorder_init(void);
int a2dp_audio_mihc_reorder_deinit(void);

static a2dp_audio_mihc_decoder_t a2dp_audio_mihc_decoder;

static A2DP_AUDIO_CONTEXT_T * a2dp_audio_context_p = NULL;
static uint16_t mihc_mtu_limiter = MIHC_MTU_LIMITER;
static A2DP_AUDIO_DECODER_LASTFRAME_INFO_T a2dp_audio_mihc_lastframe_info;
static a2dp_audio_mihc_decoder_frame_t mihc_decoder_last_valid_frame = {0,};
static bool mihc_decoder_last_valid_frame_ready = false;
// static A2DP_AUDIO_CHANNEL_SELECT_E _cur_ch;

static void * a2dp_audio_mihc_frame_malloc(uint32_t packet_len)
{
    a2dp_audio_mihc_decoder_frame_t * decoder_frame_p = NULL;
    uint32_t size = sizeof(a2dp_audio_mihc_decoder_frame_t);
    void * tmp = a2dp_audio_heap_malloc(size);
    decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)tmp;
    tmp = a2dp_audio_heap_malloc(packet_len);
    decoder_frame_p->header.ptrData = (uint8_t *)tmp;
    decoder_frame_p->header.dataLen = packet_len;
    decoder_frame_p->header.curSubSequenceNumber = 0;
    decoder_frame_p->header.totalSubSequenceNumber = 0;
    return (void *)decoder_frame_p;
}

static void a2dp_audio_mihc_free(void *packet)
{
    a2dp_audio_mihc_decoder_frame_t * decoder_frame_p = NULL;
    decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)packet;
    a2dp_audio_heap_free(decoder_frame_p->header.ptrData);
    a2dp_audio_heap_free(decoder_frame_p);
}

static void a2dp_audio_mihc_decoder_init()
{
#ifndef A2DP_DECODER_CROSS_CORE
    uint32_t handle_size = mihc2_dec_get_malloc_size(MIHC_OUT_CHANNEL);
    ASSERT_A2DP_DECODER(handle_size, "mihc decoder get size wrong %d", handle_size);
#if defined(A2DP_CP_ACCEL) && !defined(UNIFY_HEAP_ENABLED)
    a2dp_audio_mihc_decoder.mihc_dec_pool = a2dp_cp_heap_malloc(handle_size);
    a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len = (int32_t *)a2dp_cp_heap_malloc(MIHC_MAX_FRAME * sizeof(int32_t));
#else
    a2dp_audio_mihc_decoder.mihc_dec_pool = a2dp_audio_heap_malloc(handle_size);
    a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len = (int32_t *)a2dp_audio_heap_malloc(MIHC_MAX_FRAME * sizeof(int32_t));
#endif
    ASSERT_A2DP_DECODER(a2dp_audio_mihc_decoder.mihc_dec_pool, "mihc_dec_pool = NULL");
    ASSERT_A2DP_DECODER(a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len, "sub_len = NULL");
#else
    a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len = (int32_t *)a2dp_audio_heap_malloc(MIHC_MAX_FRAME * sizeof(int32_t));
    ASSERT_A2DP_DECODER(a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len, "sub_len = NULL");
#endif
    switch(a2dp_audio_context_p->chnl_sel)
    {
        case A2DP_AUDIO_CHANNEL_SELECT_STEREO:
        case A2DP_AUDIO_CHANNEL_SELECT_LRMERGE:
            a2dp_audio_mihc_decoder.channel_model = MIHC_DEC_OUT_FULL;
            break;
        case A2DP_AUDIO_CHANNEL_SELECT_LCHNL:
            a2dp_audio_mihc_decoder.channel_model = MIHC_DEC_OUT_ONLY_L;
            break;
        case A2DP_AUDIO_CHANNEL_SELECT_RCHNL:
            a2dp_audio_mihc_decoder.channel_model = MIHC_DEC_OUT_ONLY_R;
            break;
    }
    a2dp_audio_mihc_decoder.inited = false;
    a2dp_mihc_info_t *mihc_info = a2dp_codec_mihc_get_info(app_bt_audio_get_curr_a2dp_device());
    a2dp_audio_mihc_decoder.version = mihc_info->version;
}

static void a2dp_audio_mihc_decoder_deinit(void)
{
#ifndef A2DP_DECODER_CROSS_CORE
    if (a2dp_audio_mihc_decoder.mihc_dec_pool) {
#if defined(A2DP_CP_ACCEL) && !defined(UNIFY_HEAP_ENABLED)
        a2dp_cp_heap_free(a2dp_audio_mihc_decoder.mihc_dec_pool);
#else
        a2dp_audio_heap_free(a2dp_audio_mihc_decoder.mihc_dec_pool);
#endif
        a2dp_audio_mihc_decoder.mihc_dec_pool = NULL;
    }
#endif
    if(a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len){
#if defined(A2DP_CP_ACCEL) && !defined(UNIFY_HEAP_ENABLED)
        a2dp_cp_heap_free(a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len);
#else
        a2dp_audio_heap_free(a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len);
#endif
        a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len = NULL;
    }
}

#ifndef A2DP_DECODER_CROSS_CORE
static void a2dp_audio_mihc_decoder_reinit(void)
{
    if (a2dp_audio_mihc_decoder.mihc_dec_pool) {
        a2dp_audio_mihc_decoder_deinit();
    }
    a2dp_audio_mihc_decoder_init();
}

static int a2dp_audio_mihc_list_checker(void)
{
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t * node = NULL;
    void * dec_frame = NULL;
    int cnt = 0;
    do {
        dec_frame = a2dp_audio_mihc_frame_malloc(MIHC_READBUF_SIZE);
        if (dec_frame){
            a2dp_audio_list_append(list, dec_frame);
        }
        cnt++;
    } while(dec_frame && cnt < MIHC_MTU_LIMITER);
    do {
        if ((node = a2dp_audio_list_begin(list)) != NULL){
            dec_frame = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);
            a2dp_audio_list_remove(list, dec_frame);
        }
    } while(node);
    TRACE_A2DP_DECODER_I("[MIHC][INIT] cnt:%d list:%d",  cnt, a2dp_audio_list_length(list));
    return 0;
}
#endif

//////////////////////////////////////////////////////////////////
#ifdef A2DP_CP_ACCEL
struct A2DP_CP_MIHC_IN_FRM_INFO_T {
    uint16_t sequenceNumber;
    uint32_t timestamp;
    uint16_t curSubSequenceNumber;
    uint16_t totalSubSequenceNumber;
};

struct A2DP_CP_MIHC_OUT_FRM_INFO_T {
    struct A2DP_CP_MIHC_IN_FRM_INFO_T in_info;
    uint16_t frame_samples;
    uint16_t decoded_frames;
    uint16_t frame_idx;
    uint16_t pcm_len;
};

extern "C" uint32_t get_in_cp_frame_cnt(void);
extern "C" unsigned int set_cp_reset_flag(uint8_t evt);
extern uint32_t app_bt_stream_get_dma_buffer_samples(void);

static int a2dp_cp_mihc_cp_decode(void);

static bool cp_codec_reset;

static int cp_codec_reset_count;

static int TEXT_MIHC_LOC a2dp_cp_mihc_after_cache_underflow(void)
{
#ifdef A2DP_CP_ACCEL
    cp_codec_reset_count++;
    if(cp_codec_reset_count > 10)
    {
        cp_codec_reset = true;
        cp_codec_reset_count = 0;
    }
#endif
    return 0;
}

static int a2dp_cp_mihc_mcu_decode(uint8_t *buffer, uint32_t buffer_bytes)
{
    a2dp_audio_mihc_decoder_frame_t *mihc_decoder_frame_p = NULL;
    audio_node_t *node = NULL;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    int ret, dec_ret;
    struct A2DP_CP_MIHC_IN_FRM_INFO_T in_info;
    struct A2DP_CP_MIHC_OUT_FRM_INFO_T *p_out_info;
    uint8_t *out;
    uint32_t out_len;
    uint32_t out_frame_len;
    uint32_t check_sum = 0;

    uint32_t cp_buffer_frames_max = 0;
    cp_buffer_frames_max = app_bt_stream_get_dma_buffer_samples()/2;
    if (cp_buffer_frames_max %(a2dp_audio_mihc_lastframe_info.frame_samples) ){
        cp_buffer_frames_max =  cp_buffer_frames_max /(a2dp_audio_mihc_lastframe_info.frame_samples) + 1;
    }else{
        cp_buffer_frames_max =  cp_buffer_frames_max /(a2dp_audio_mihc_lastframe_info.frame_samples) ;
    }

    out_frame_len = sizeof(*p_out_info) + buffer_bytes;

    ret = a2dp_cp_decoder_init(out_frame_len, cp_buffer_frames_max * 2);
    if (ret){
        TRACE_A2DP_DECODER_W("[MCU][mihc] cp_decoder_init failed: ret=%d", ret);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }
#if defined(BT_DONT_PLAY_MUTE_WHEN_A2DP_STUCK_PATCH)
    int8_t refill_subframes = app_tws_ibrt_audio_analysis_get_refill_frames();
    if(refill_subframes < 0){
        // leave at leaset one entry in the audio list
        while (a2dp_audio_list_length(list) > 1)
        {
            a2dp_audio_list_remove(list, a2dp_audio_list_node(a2dp_audio_list_begin(list)));
            refill_subframes = app_tws_ibrt_audio_analysis_update_refill_frames(1);
            if (refill_subframes >=0)
            {
                break;
            }
        }
    }else if(refill_subframes > 0){
        if (((node = a2dp_audio_list_begin(list)) != NULL)) {
            mihc_decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);
            if(mihc_decoder_frame_p){

                in_info.sequenceNumber = mihc_decoder_frame_p->header.sequenceNumber;
                in_info.timestamp = mihc_decoder_frame_p->header.timestamp;
                in_info.curSubSequenceNumber = mihc_decoder_frame_p->header.curSubSequenceNumber;
                in_info.totalSubSequenceNumber = mihc_decoder_frame_p->header.totalSubSequenceNumber;

                TRACE(0, "seq %d current seq %d seq cnt %d", in_info.sequenceNumber,
                        in_info.curSubSequenceNumber, in_info.totalSubSequenceNumber);
                while (1)
                {
                    if (in_info.curSubSequenceNumber > 0)
                    {
                        in_info.curSubSequenceNumber--;
                    }else{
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

                    ret = a2dp_cp_put_in_frame(&in_info, sizeof(in_info), mihc_decoder_frame_p->header.ptrData, mihc_decoder_frame_p->header.dataLen);
                    if (ret) {
                        TRACE_A2DP_DECODER_D("[MCU][mihc] piff !!!!!!ret: %d ", ret);
                        break;
                    }
                    check_sum = a2dp_audio_decoder_internal_check_sum_generate(mihc_decoder_frame_p->header.ptrData, mihc_decoder_frame_p->header.dataLen);

                    refill_subframes = app_tws_ibrt_audio_analysis_update_refill_frames(-1);
                    if (refill_subframes <= 0)
                    {
                        break;
                    }
                }
            }
        }
    }

    while (((node = a2dp_audio_list_begin(list)) != NULL)) {
        mihc_decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);
        if(mihc_decoder_frame_p){
            in_info.sequenceNumber = mihc_decoder_frame_p->header.sequenceNumber;
            in_info.timestamp = mihc_decoder_frame_p->header.timestamp;
            in_info.curSubSequenceNumber = mihc_decoder_frame_p->header.curSubSequenceNumber;
            in_info.totalSubSequenceNumber = mihc_decoder_frame_p->header.totalSubSequenceNumber;
            ret = a2dp_cp_put_in_frame(&in_info, sizeof(in_info), mihc_decoder_frame_p->header.ptrData, mihc_decoder_frame_p->header.dataLen);
            if (ret) {
                TRACE_A2DP_DECODER_D("[MCU][MIHC] piff !!!!!!ret: %d ", ret);
                break;
            }
            check_sum = a2dp_audio_decoder_internal_check_sum_generate(mihc_decoder_frame_p->header.ptrData, mihc_decoder_frame_p->header.dataLen);
        }
        a2dp_audio_list_remove(list, mihc_decoder_frame_p);
    }
#else
    while ((node = a2dp_audio_list_begin(list)) != NULL) {
        mihc_decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);

        in_info.sequenceNumber = mihc_decoder_frame_p->header.sequenceNumber;
        in_info.timestamp = mihc_decoder_frame_p->header.timestamp;
        in_info.curSubSequenceNumber = mihc_decoder_frame_p->header.curSubSequenceNumber;
        in_info.totalSubSequenceNumber = mihc_decoder_frame_p->header.totalSubSequenceNumber;

        ret = a2dp_cp_put_in_frame(&in_info, sizeof(in_info), mihc_decoder_frame_p->header.ptrData, mihc_decoder_frame_p->header.dataLen);
        if (ret) {
            TRACE_A2DP_DECODER_D("[MCU][mihc] piff !!!!!!ret: %d ", ret);
            break;
        }
        check_sum = a2dp_audio_decoder_internal_check_sum_generate(mihc_decoder_frame_p->header.ptrData, mihc_decoder_frame_p->header.dataLen);
        a2dp_audio_list_remove(list, mihc_decoder_frame_p);
    }
#endif
    ret = a2dp_cp_get_full_out_frame((void **)&out, &out_len);
    if (ret) {
#if defined(BT_DONT_PLAY_MUTE_WHEN_A2DP_STUCK_PATCH)
        p_out_info = (struct A2DP_CP_MIHC_OUT_FRM_INFO_T *)out;
        if (get_in_cp_frame_cnt()) {
            a2dp_audio_set_freq_user_case(A2DP_AUDIO_BOOST_MODE_FREQ); //decoder 1 packet(7 frame) used 4ms@208mhz 7ms@104mhz

            uint8_t delayCount = 0;
            while (1)
            {
                //osDelay(2);
                ret = a2dp_cp_get_full_out_frame((void **)&out, &out_len);
                if (!ret)
                {
                    a2dp_audio_sysfreq_reset();
                    break;
                }
                else
                {
                    if (delayCount >= 8)
                    {
                        a2dp_audio_sysfreq_reset();
                        TRACE_A2DP_DECODER_I("[MCU][MIHC] cp cache underflow list:%d in_cp:%d",a2dp_audio_list_length(list), get_in_cp_frame_cnt());
                        a2dp_cp_mihc_after_cache_underflow();
                        return A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
                    }
                    else
                    {
                        delayCount++;
                    }
                }
            }
        } else {
            TRACE_A2DP_DECODER_I("[MCU][MIHC] cp cache underflow list:%d in_cp:%d",a2dp_audio_list_length(list), get_in_cp_frame_cnt());
            a2dp_cp_mihc_after_cache_underflow();
            return A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
        }
#else
        if (!get_in_cp_frame_cnt()){
            TRACE_A2DP_DECODER_I("[MCU][MIHC] cp cache underflow list:%d in_cp:%d",a2dp_audio_list_length(list), get_in_cp_frame_cnt());
            return A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
        }
        if (!a2dp_audio_sysfreq_boost_running()){
            a2dp_audio_sysfreq_boost_start(2,false);
        }

        uint8_t delayCount = 0;
        do
        {
            //osDelay(2);
            ret = a2dp_cp_get_full_out_frame((void **)&out, &out_len);
            if (ret) {
                if (delayCount >= 8)
                {
                    TRACE_A2DP_DECODER_I("[MCU][MIHC] cp cache underflow list:%d in_cp:%d",a2dp_audio_list_length(list), get_in_cp_frame_cnt());
                    a2dp_cp_mihc_after_cache_underflow();
                    return A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
                }
            }
            else
            {
                break;
            }

            delayCount++;
        } while (1);

#endif
    }

    if (out_len == 0) {
        memset(buffer, 0, buffer_bytes);
        a2dp_cp_consume_full_out_frame();
        TRACE_A2DP_DECODER_I("[MCU][MIHC] olz!!!%d ", __LINE__);
        return A2DP_DECODER_NO_ERROR;
    }
    if (out_len != out_frame_len){
        TRACE_A2DP_DECODER_I("[MCU][MIHC] Bad out len %u (should be %u)", out_len, out_frame_len);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }
    p_out_info = (struct A2DP_CP_MIHC_OUT_FRM_INFO_T *)out;
    if (p_out_info->pcm_len) {
        a2dp_audio_mihc_lastframe_info.sequenceNumber = p_out_info->in_info.sequenceNumber;
        a2dp_audio_mihc_lastframe_info.timestamp = p_out_info->in_info.timestamp;
        a2dp_audio_mihc_lastframe_info.curSubSequenceNumber = p_out_info->in_info.curSubSequenceNumber;
        a2dp_audio_mihc_lastframe_info.totalSubSequenceNumber = p_out_info->in_info.totalSubSequenceNumber;
        a2dp_audio_mihc_lastframe_info.frame_samples = p_out_info->frame_samples;
        a2dp_audio_mihc_lastframe_info.decoded_frames += p_out_info->decoded_frames;
        a2dp_audio_mihc_lastframe_info.undecode_frames =
            a2dp_audio_list_length(list) + a2dp_cp_get_in_frame_cnt_by_index(p_out_info->frame_idx) - 1;
        a2dp_audio_mihc_lastframe_info.check_sum= check_sum?check_sum:a2dp_audio_mihc_lastframe_info.check_sum;
        a2dp_audio_mihc_lastframe_info.chnl_sel = a2dp_audio_context_p->chnl_sel;
        a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_mihc_lastframe_info);
    }

    if (p_out_info->pcm_len == buffer_bytes) {
        memcpy(buffer, p_out_info + 1, p_out_info->pcm_len);
        dec_ret = A2DP_DECODER_NO_ERROR;
    } else {
        TRACE_A2DP_DECODER_I("[MCU][MIHC] olne!!!%d ", __LINE__);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }

    ret = a2dp_cp_consume_full_out_frame();
    if (ret){

        TRACE_A2DP_DECODER_I("[MCU][MIHC] cp consume_full_out_frame() failed: ret=%d", ret);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }
    return dec_ret;
}


#ifdef __CP_EXCEPTION_TEST__
static bool  _cp_assert = false;
 int cp_assert(void)
{
    _cp_assert = true;
    return 0;
}
#endif

TEXT_MIHC_LOC
static int a2dp_cp_mihc_cp_decode(void)
{
    int ret;
    enum CP_EMPTY_OUT_FRM_T out_frm_st;
    uint8_t *out;
    uint32_t out_len;
    bool need_refill = false;
    uint8_t *dec_start;
    uint32_t dec_len;
    struct A2DP_CP_MIHC_IN_FRM_INFO_T *p_in_info;
    struct A2DP_CP_MIHC_OUT_FRM_INFO_T *p_out_info;
    uint8_t *in_buf;
    uint32_t in_len;
    uint32_t dec_sum;
    int error;
    // uint32_t mihc_maxreadBytes = MIHC_READBUF_SIZE;

    // mihc_frame_t mihc_data;
    // mihc_pcm_frame_t pcm_data;
    // int decoder_err;
    int output_byte = 0;
    // mihc_streaminfo_t stream_info;
    if (cp_codec_reset) {
        cp_codec_reset = false;
        // a2dp_audio_mihc_decoder_init();
        a2dp_audio_mihc_decoder.inited = false;
    }

#ifdef __CP_EXCEPTION_TEST__
    if (_cp_assert){
         _cp_assert = false;
         *(int*) 0 = 1;
         //ASSERT_A2DP_DECODER(0, "ASSERT_A2DP_DECODER  %s %d", __func__, __LINE__);
    }
#endif
    out_frm_st = a2dp_cp_get_emtpy_out_frame((void **)&out, &out_len);
    if (out_frm_st != CP_EMPTY_OUT_FRM_OK && out_frm_st != CP_EMPTY_OUT_FRM_WORKING) {
        return 1;
    }
    ASSERT_A2DP_DECODER(out_len > sizeof(*p_out_info), "%s: Bad out_len %u (should > %u)", __func__, out_len, sizeof(*p_out_info));

    p_out_info = (struct A2DP_CP_MIHC_OUT_FRM_INFO_T *)out;
    if (out_frm_st == CP_EMPTY_OUT_FRM_OK) {
        p_out_info->pcm_len = 0;
        p_out_info->decoded_frames = 0;
    }
    ASSERT_A2DP_DECODER(out_len > sizeof(*p_out_info) + p_out_info->pcm_len, "%s: Bad out_len %u (should > %u + %u)", __func__, out_len, sizeof(*p_out_info), p_out_info->pcm_len);

    dec_start = (uint8_t *)(p_out_info + 1) + p_out_info->pcm_len;
    dec_len = out_len - (dec_start - (uint8_t *)out);

    if(!a2dp_audio_mihc_decoder.mihc_dec_hd || !a2dp_audio_mihc_decoder.inited){
        TRACE_A2DP_DECODER_W("[CP][MIHC] mihc_decode not ready");
        return 3;
    }

    dec_sum = 0;
    error = 0;

    while (dec_sum < dec_len && error == 0) {
        ret = a2dp_cp_get_in_frame((void **)&in_buf, &in_len);
        if (ret) {
            return 4;
        }
        ASSERT_A2DP_DECODER(in_len > sizeof(*p_in_info), "[CP][MIHC] Bad in_len %u (should > %u)", in_len, sizeof(*p_in_info));

        p_in_info = (struct A2DP_CP_MIHC_IN_FRM_INFO_T *)in_buf;
        if (need_refill){
            p_in_info->sequenceNumber = UINT16_MAX;
        }
        in_buf += sizeof(*p_in_info);
        in_len -= sizeof(*p_in_info);

        /* decode one mihc frame */
#ifdef MIHC_MCPS_CALCULATE
        auto stime = hal_fast_sys_timer_get();
#endif
        int32_t err = 0;
        if(a2dp_audio_mihc_decoder.version == A2DP_MIHC_VERSION_1)
        {
            err = mihc1_dec_parse_header(in_buf, &a2dp_audio_mihc_decoder.mihc_dec_info);
        }else{
            err = mihc2_dec_parse_header(in_buf, &a2dp_audio_mihc_decoder.mihc_dec_info);
        }
        if(!err)
        {
            a2dp_audio_mihc_decoder.mihc_dec_out = mihc_dec2_process(in_buf, in_len, a2dp_audio_mihc_decoder.mihc_dec_hd,
                        &a2dp_audio_mihc_decoder.mihc_dec_info, MIHC_DEC_OUT_INT32, a2dp_audio_mihc_decoder.channel_model);
#ifdef MIHC_MCPS_CALCULATE
            auto etime = hal_fast_sys_timer_get();
            auto cost_time = FAST_TICKS_TO_US(etime - stime);
            auto cpu_freq = hal_sys_timer_calc_cpu_freq(5, 0) / 1000 / 1000;
            aob_decode_time_info.total_time_in_us += cost_time;
            auto etime_in_us = 1000 * (a2dp_audio_mihc_decoder.mihc_dec_out->output_len / a2dp_audio_mihc_decoder.mihc_dec_info.totalCh) / a2dp_audio_mihc_decoder.mihc_dec_info.sample_rate;
            aob_decode_time_info.total_etime_in_us += etime_in_us;
            aob_decode_time_info.cur_mips = (uint64_t)cpu_freq * cost_time / etime_in_us;
            aob_decode_time_info.max_mips = aob_decode_time_info.max_mips > aob_decode_time_info.cur_mips? aob_decode_time_info.max_mips : aob_decode_time_info.cur_mips;
            aob_decode_time_info.total_mips = (uint64_t)cpu_freq * (aob_decode_time_info.total_time_in_us) / aob_decode_time_info.total_etime_in_us;
            TRACE(0, "cpu_freq:%d, enc_use_time_in_us:%d", cpu_freq, etime_in_us);
            TRACE(0, "[mihc][enc]cur_mips:%d, total_mips:%d, max_mips:%d", aob_decode_time_info.cur_mips, aob_decode_time_info.total_mips, aob_decode_time_info.max_mips);
#endif
        }
        TRACE_A2DP_DECODER_D("[CP][MIHC] decoder seq:%d len:%d output_samples:%d",
                                p_in_info->sequenceNumber,
                                in_len,
                                a2dp_audio_mihc_decoder.mihc_dec_out->output_len);
        if (a2dp_audio_mihc_decoder.mihc_dec_out->dec_err != 0 || err) {
            TRACE_A2DP_DECODER_W("[CP][MIHC] decode failed: %d, header_err:%d", a2dp_audio_mihc_decoder.mihc_dec_out->dec_err, err);
            //if mihc failed reopen it again
            a2dp_audio_mihc_decoder_reinit();
            TRACE_A2DP_DECODER_I("[CP][MIHC] reinit codec\n");
            if(!need_refill){
                need_refill = true;
                ret = a2dp_cp_consume_in_frame();
                ASSERT(ret == 0, "%s: a2dp_cp_consume_in_frame() failed: ret=%d", __func__, ret);
                continue;
            }else{
                need_refill = false;
                error = 1;
                goto end_decode;
            }
        }
        switch(a2dp_audio_mihc_decoder.channel_model)
        {
            case MIHC_DEC_OUT_FULL:
                if(a2dp_audio_mihc_lastframe_info.stream_info.bits_depth == 16)
                {
                    int16_t *output = (int16_t *)(dec_start + dec_sum);
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 0; i < size; i++)
                    {
                        output[i] = a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32[i] >> 16;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int16_t);
                }else{
                    int32_t *output = (int32_t *)(dec_start + dec_sum);
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 0; i < size; i++)
                    {
                        output[i] = a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32[i] >> 8;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int32_t);
                }
                break;
            case MIHC_DEC_OUT_ONLY_L:
                if(a2dp_audio_mihc_lastframe_info.stream_info.bits_depth == 16)
                {
                    int16_t *output = (int16_t *)(dec_start + dec_sum);
                    int32_t *input = (int32_t *)a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 0; i < size; i+=2)
                    {
                        output[i] = input[i] >> 16;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int16_t);
                }else{
                    int32_t *output = (int32_t *)(dec_start + dec_sum);
                    int32_t *input = (int32_t *)a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 0; i < size; i+=2)
                    {
                        output[i] = input[i] >> 8;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int32_t);
                }
                break;
            case MIHC_DEC_OUT_ONLY_R:
                if(a2dp_audio_mihc_lastframe_info.stream_info.bits_depth == 16)
                {
                    int16_t *output = (int16_t *)(dec_start + dec_sum);
                    int32_t *input = (int32_t *)a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 1; i < size; i+=2)
                    {
                        output[i] = input[i] >> 16;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int16_t);
                }else{
                    int32_t *output = (int32_t *)(dec_start + dec_sum);;
                    int32_t *input = (int32_t *)a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 1; i < size; i+=2)
                    {
                        output[i] = input[i] >> 8;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int32_t);
                }
                break;
        }

        dec_sum += output_byte;

end_decode:
        memcpy(&p_out_info->in_info, p_in_info, sizeof(*p_in_info));
        p_out_info->decoded_frames++;
        p_out_info->frame_samples = MIHC_OUT_SAMPLES;
        p_out_info->frame_idx = a2dp_cp_get_in_frame_index();
        if (need_refill){
            TRACE_A2DP_DECODER_W("[CP][MIHC] resume refill seq:%d", p_in_info->sequenceNumber);
        }else{
            ret = a2dp_cp_consume_in_frame();
            ASSERT_A2DP_DECODER(ret == 0, "[CP][MIHC] a2dp_cp_consume_in_frame() failed: ret=%d", ret);
        }
    }

    p_out_info->pcm_len += dec_sum;

    if (error || out_len <= sizeof(*p_out_info) + p_out_info->pcm_len) {
        ret = a2dp_cp_consume_emtpy_out_frame();
        ASSERT_A2DP_DECODER(ret == 0, "[CP][mihc] a2dp_cp_consume_emtpy_out_frame() failed: ret=%d", ret);
    }

    return error;
}
#endif

int a2dp_audio_mihc_channel_select(A2DP_AUDIO_CHANNEL_SELECT_E chnl_sel)
{
    // _cur_ch = chnl_sel;
    switch(chnl_sel)
    {
        case A2DP_AUDIO_CHANNEL_SELECT_STEREO:
        case A2DP_AUDIO_CHANNEL_SELECT_LRMERGE:
            a2dp_audio_mihc_decoder.channel_model = MIHC_DEC_OUT_FULL;
            break;
        case A2DP_AUDIO_CHANNEL_SELECT_LCHNL:
            a2dp_audio_mihc_decoder.channel_model = MIHC_DEC_OUT_ONLY_L;
            break;
        case A2DP_AUDIO_CHANNEL_SELECT_RCHNL:
            a2dp_audio_mihc_decoder.channel_model = MIHC_DEC_OUT_ONLY_R;
            break;
    }
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_mihc_init(A2DP_AUDIO_OUTPUT_CONFIG_T *config, void *context)
{
    TRACE_A2DP_DECODER_I("[mihc] init");
    a2dp_audio_context_p = (A2DP_AUDIO_CONTEXT_T *)context;
    ASSERT_A2DP_DECODER(a2dp_audio_context_p->dest_packet_mut < MIHC_MTU_LIMITER, "%s MTU OVERFLOW:%u/%u",
                        __func__, a2dp_audio_context_p->dest_packet_mut, MIHC_MTU_LIMITER);

    memset(&a2dp_audio_mihc_lastframe_info, 0, sizeof(A2DP_AUDIO_DECODER_LASTFRAME_INFO_T));
    a2dp_audio_mihc_lastframe_info.stream_info = *config;
    a2dp_audio_mihc_lastframe_info.frame_samples = MIHC_OUT_SAMPLES;
    // _cur_ch = a2dp_audio_context_p->chnl_sel;

    a2dp_audio_mihc_decoder_init();
#ifdef A2DP_CP_ACCEL
    cp_codec_reset = false;
    cp_codec_reset_count = 0;
    int ret = a2dp_cp_init(a2dp_cp_mihc_cp_decode, CP_PROC_DELAY_1_FRAME);
    ASSERT_A2DP_DECODER(ret == 0, "%s: a2dp_cp_init() failed: ret=%d", __func__, ret);
    uint32_t cnt = 0;
    while(is_cp_init_done() == false) {
        hal_sys_timer_delay_us(100);
        cnt++;
        if (cnt % 10 == 0) {
            if (cnt == 10 * 200) { // 200ms
                ASSERT(0, "[%s] ERROR: Can not init cp!!!", __func__);
            } else {
                TRACE(1, "[%s] Wait CP init done...%d(ms)", __func__, cnt / 10);
            }
        }
    }
#endif
    a2dp_audio_mihc_reorder_init();
#ifndef A2DP_DECODER_CROSS_CORE
    a2dp_audio_mihc_list_checker();
#endif
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_mihc_deinit(void)
{
#ifdef A2DP_CP_ACCEL
    a2dp_cp_deinit();
#endif
    a2dp_audio_mihc_decoder_deinit();
    a2dp_audio_mihc_reorder_deinit();
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_mihc_mcu_decode_frame(uint8_t *buffer, uint32_t buffer_bytes)
{
#ifndef A2DP_DECODER_CROSS_CORE
    int output_byte = 0;
    if(!a2dp_audio_mihc_decoder.mihc_dec_hd || !a2dp_audio_mihc_decoder.inited){
        TRACE_A2DP_DECODER_W("[MCU][MIHC] mihc_decode not ready");
        return output_byte;
    }
    bool cache_underflow = false;
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t * node = a2dp_audio_list_begin(list);
    if (!node) {
        TRACE_A2DP_DECODER_W("[MCU][MIHC] cache underflow");
        cache_underflow = true;
    } else {
        void * ptr_tmp = a2dp_audio_list_node(node);
        a2dp_audio_mihc_decoder_frame_t *dec_frame = NULL;
        dec_frame = (a2dp_audio_mihc_decoder_frame_t *)ptr_tmp;
        // decode one frame
        int32_t err = 0;
        if(a2dp_audio_mihc_decoder.version == A2DP_MIHC_VERSION_1)
        {
            err = mihc1_dec_parse_header(dec_frame->header.ptrData, &a2dp_audio_mihc_decoder.mihc_dec_info);
        }else{
            err = mihc2_dec_parse_header(dec_frame->header.ptrData, &a2dp_audio_mihc_decoder.mihc_dec_info);
        }
        if(!err)
        {
            a2dp_audio_mihc_decoder.mihc_dec_out = mihc_dec2_process(dec_frame->header.ptrData, dec_frame->header.dataLen, a2dp_audio_mihc_decoder.mihc_dec_hd, 
                                        &a2dp_audio_mihc_decoder.mihc_dec_info, MIHC_DEC_OUT_INT32, a2dp_audio_mihc_decoder.channel_model);
        }
        TRACE_A2DP_DECODER_D("[MCU][MIHC] decoder seq:%d len:%d output_samples:%d",
                            dec_frame->header.sequenceNumber,
                            dec_frame->header.dataLen,
                            a2dp_audio_mihc_decoder.mihc_dec_out->output_len);
        if (a2dp_audio_mihc_decoder.mihc_dec_out->dec_err != 0) {
            TRACE_A2DP_DECODER_W("[MCU][MIHC] decode failed: 0x%x", a2dp_audio_mihc_decoder.mihc_dec_out->dec_err);
            //if mihc failed reopen it again
            a2dp_audio_mihc_decoder_reinit();
            TRACE_A2DP_DECODER_I("[MCU][MIHC] reinit codec\n");
        }

        switch(a2dp_audio_mihc_decoder.channel_model)
        {
            case MIHC_DEC_OUT_FULL:
                if(a2dp_audio_mihc_lastframe_info.stream_info.bits_depth == 16)
                {
                    int16_t *output = (int16_t *)buffer;
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 0; i < size; i++)
                    {
                        output[i] = a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32[i] >> 16;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int16_t);
                }else{
                    int32_t *output = (int32_t *)buffer;
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 0; i < size; i++)
                    {
                        output[i] = a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32[i] >> 8;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int32_t);
                }
                break;
            case MIHC_DEC_OUT_ONLY_L:
                if(a2dp_audio_mihc_lastframe_info.stream_info.bits_depth == 16)
                {
                    int16_t *output = (int16_t *)buffer;
                    int32_t *input = (int32_t *)a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 0; i < size; i+=2)
                    {
                        output[i] = input[i] >> 16;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int16_t);
                }else{
                    int32_t *output = (int32_t *)buffer;
                    int32_t *input = (int32_t *)a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 0; i < size; i+=2)
                    {
                        output[i] = input[i] >> 8;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int32_t);
                }
                break;
            case MIHC_DEC_OUT_ONLY_R:
                if(a2dp_audio_mihc_lastframe_info.stream_info.bits_depth == 16)
                {
                    int16_t *output = (int16_t *)buffer;
                    int32_t *input = (int32_t *)a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 1; i < size; i+=2)
                    {
                        output[i] = input[i] >> 16;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int16_t);
                }else{
                    int32_t *output = (int32_t *)buffer;
                    int32_t *input = (int32_t *)a2dp_audio_mihc_decoder.mihc_dec_out->output_data_itl_int32;
                    int32_t size = a2dp_audio_mihc_decoder.mihc_dec_out->output_len;
                    for(int i = 1; i < size; i+=2)
                    {
                        output[i] = input[i] >> 8;
                    }
                    output_byte = a2dp_audio_mihc_decoder.mihc_dec_out->output_len * sizeof(int32_t);
                }
                break;
        }

        a2dp_audio_mihc_lastframe_info.sequenceNumber = dec_frame->header.sequenceNumber;
        a2dp_audio_mihc_lastframe_info.timestamp = dec_frame->header.timestamp;
        a2dp_audio_mihc_lastframe_info.curSubSequenceNumber = dec_frame->header.curSubSequenceNumber;
        a2dp_audio_mihc_lastframe_info.totalSubSequenceNumber = dec_frame->header.totalSubSequenceNumber;
        a2dp_audio_mihc_lastframe_info.frame_samples =  MIHC_OUT_SAMPLES;
        a2dp_audio_mihc_lastframe_info.decoded_frames++;
        a2dp_audio_mihc_lastframe_info.undecode_frames = a2dp_audio_list_length(list) - 1;
        uint32_t len = dec_frame->header.dataLen;
        uint8_t *data = dec_frame->header.ptrData;
        uint32_t check_sum = a2dp_audio_decoder_internal_check_sum_generate(data, len);
        a2dp_audio_mihc_lastframe_info.check_sum = check_sum;
        a2dp_audio_mihc_lastframe_info.chnl_sel = a2dp_audio_context_p->chnl_sel;
        a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_mihc_lastframe_info);
        a2dp_audio_list_remove(list, dec_frame);
    }
    if(cache_underflow){
        a2dp_audio_mihc_lastframe_info.undecode_frames = 0;
        a2dp_audio_mihc_lastframe_info.check_sum = 0;
        a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_mihc_lastframe_info);
        output_byte = A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
    }
    return output_byte;
#else
    return 0;
#endif
}

int a2dp_audio_mihc_decode_frame(uint8_t *buffer, uint32_t buffer_bytes)
{
#ifdef A2DP_CP_ACCEL
    return a2dp_cp_mihc_mcu_decode(buffer, buffer_bytes);
#else
    return a2dp_audio_mihc_mcu_decode_frame(buffer, buffer_bytes);
#endif
}

int a2dp_audio_mihc_preparse_packet(btif_media_header_t * header, uint8_t * buffer, uint32_t buffer_bytes)
{
    a2dp_mihc_info_t *mihc_info = a2dp_codec_mihc_get_info(app_bt_audio_get_curr_a2dp_device());
    if (mihc_info == NULL) {
        return A2DP_DECODER_NOT_SUPPORT;
    }
    uint32_t sample_rate = (a2dp_audio_context_p->output_cfg.sample_rate == AUD_SAMPRATE_44100 ? \
        AUD_SAMPRATE_48000 : a2dp_audio_context_p->output_cfg.sample_rate);
    MIHC_OUT_SAMPLES =  mihc_info->frame_duration * sample_rate / 1000;
    TRACE_A2DP_DECODER_I("[MIHC][PRE] sample:%d, sample_rate:%d", MIHC_OUT_SAMPLES, a2dp_audio_context_p->output_cfg.sample_rate);

    a2dp_audio_mihc_lastframe_info.sequenceNumber = header->sequenceNumber;
    a2dp_audio_mihc_lastframe_info.timestamp = header->timestamp;
    a2dp_audio_mihc_lastframe_info.curSubSequenceNumber = 0;
    a2dp_audio_mihc_lastframe_info.totalSubSequenceNumber = 0;
    a2dp_audio_mihc_lastframe_info.frame_samples = MIHC_OUT_SAMPLES;
    a2dp_audio_mihc_lastframe_info.list_samples = MIHC_OUT_SAMPLES;
    a2dp_audio_mihc_lastframe_info.decoded_frames = 0;
    a2dp_audio_mihc_lastframe_info.undecode_frames = 0;
    a2dp_audio_mihc_lastframe_info.check_sum = 0;
    a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_mihc_lastframe_info);
    TRACE_A2DP_DECODER_I("[MIHC][PRE] seq:%d timestamp:%08x", header->sequenceNumber, header->timestamp);
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_mihc_reorder_init(void)
{
    mihc_decoder_last_valid_frame_ready = false;
    mihc_decoder_last_valid_frame.header.sequenceNumber = 0;
    mihc_decoder_last_valid_frame.header.timestamp = 0;
    mihc_decoder_last_valid_frame.header.ptrData = NULL;
    mihc_decoder_last_valid_frame.header.dataLen = 0;

    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_mihc_reorder_deinit(void)
{
    mihc_decoder_last_valid_frame_ready = false;
    mihc_decoder_last_valid_frame.header.sequenceNumber = 0;
    mihc_decoder_last_valid_frame.header.timestamp = 0;
    mihc_decoder_last_valid_frame.header.ptrData = NULL;
    mihc_decoder_last_valid_frame.header.dataLen = 0;
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_mihc_packet_recover_save_last(a2dp_audio_mihc_decoder_frame_t *mihc_decoder_frame)
{
    mihc_decoder_last_valid_frame_ready = true;
    mihc_decoder_last_valid_frame.header.sequenceNumber = mihc_decoder_frame->header.sequenceNumber;
    mihc_decoder_last_valid_frame.header.timestamp = mihc_decoder_frame->header.timestamp;
    return 0;
}

int a2dp_audio_mihc_packet_recover_find_missing(a2dp_audio_mihc_decoder_frame_t *mihc_decoder_frame)
{
    uint32_t need_recover_pkt = 0;
    if (!mihc_decoder_last_valid_frame_ready){
        return need_recover_pkt;
    }
    uint16_t diff_seq = a2dp_audio_get_passed(mihc_decoder_frame->header.sequenceNumber, mihc_decoder_last_valid_frame.header.sequenceNumber, UINT16_MAX);
    uint32_t diff_timestamp = a2dp_audio_get_passed(mihc_decoder_frame->header.timestamp, mihc_decoder_last_valid_frame.header.timestamp, UINT32_MAX);
    if (diff_seq > 1){
        TRACE_A2DP_DECODER_W("[MIHC][INPUT][PLC] seq:%d/%d stmp:%d/%d",
                                mihc_decoder_frame->header.sequenceNumber, mihc_decoder_last_valid_frame.header.sequenceNumber,
                                mihc_decoder_frame->header.timestamp, mihc_decoder_last_valid_frame.header.timestamp);
        float tmp_pkt_cnt = 0;
        uint32_t diff = diff_timestamp / diff_seq;
        uint32_t frame_samples = MIHC_OUT_SAMPLES;
        if (diff % frame_samples == 0){
            tmp_pkt_cnt = (float)diff_timestamp / frame_samples;
        }else{
            tmp_pkt_cnt = (float)diff_timestamp /
            ((1000.f / (float)a2dp_audio_context_p->output_cfg.sample_rate) * (float)frame_samples);
        }
        need_recover_pkt = (uint32_t)(tmp_pkt_cnt + 0.5f);
        TRACE_A2DP_DECODER_W("[mihc][INPUT][PLC] diff_seq:%d diff_stmp:%d diff:%d missing:%d", diff_seq, diff_timestamp, diff, need_recover_pkt);
        if (need_recover_pkt == diff_seq){
            need_recover_pkt--;
            TRACE_A2DP_DECODER_W("[mihc][INPUT][PLC] need_recover_pkt seq:%d", need_recover_pkt);
        }else{
            need_recover_pkt = 0;
        }
    }
    return need_recover_pkt;
}

int a2dp_audio_mihc_packet_recover_proc(a2dp_audio_mihc_decoder_frame_t *mihc_decoder_frame)
{
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    int missing_pkt_cnt = 0;
    missing_pkt_cnt = a2dp_audio_mihc_packet_recover_find_missing(mihc_decoder_frame);
    if (missing_pkt_cnt <= 4 && a2dp_audio_list_length(list) + missing_pkt_cnt < mihc_mtu_limiter){
        for (uint8_t i=0; i<missing_pkt_cnt; i++){
            a2dp_audio_mihc_decoder_frame_t *mihc_decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_mihc_frame_malloc(mihc_decoder_frame->header.dataLen);
            mihc_decoder_frame_p->header.sequenceNumber = UINT16_MAX;
            mihc_decoder_frame_p->header.timestamp = UINT32_MAX;
            memcpy(mihc_decoder_frame_p->header.ptrData, mihc_decoder_frame->header.ptrData, mihc_decoder_frame->header.dataLen);
            mihc_decoder_frame_p->header.dataLen = mihc_decoder_frame->header.dataLen;
            a2dp_audio_list_append(list, mihc_decoder_frame_p);
        }
    }

    return A2DP_DECODER_NO_ERROR;
}

int inline a2dp_audio_mihc_packet_append(a2dp_audio_mihc_decoder_frame_t * mihc_decoder_frame)
{
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    a2dp_audio_mihc_packet_recover_proc(mihc_decoder_frame);
    a2dp_audio_mihc_packet_recover_save_last(mihc_decoder_frame);
    a2dp_audio_list_append(list, mihc_decoder_frame);

    return 0;
}
// static uint32_t last_time = 0;
int a2dp_audio_mihc_store_packet(btif_media_header_t * header, uint8_t *buffer, uint32_t buffer_bytes)
{
    // TRACE(0, "%s, %d, VERSION:%d, %d", __func__, __LINE__, a2dp_audio_mihc_decoder.version, buffer_bytes);
    // DUMP8("%02x,", buffer, 12);
    mihc_dec_get_mtu_info(buffer, buffer_bytes, &a2dp_audio_mihc_decoder.mihc_mtu_info, a2dp_audio_mihc_decoder.version);
    if(a2dp_audio_mihc_decoder.mihc_mtu_info.ok == false)
    {
        TRACE_A2DP_DECODER_W("[MIHC][INPUT] ERROR MIHC PACKET !!!");
        DUMP8("%02x ", buffer, 12);
        return A2DP_DECODER_DECODE_ERROR;
    }
    if(a2dp_audio_mihc_decoder.mihc_mtu_info.frame_num > MIHC_MAX_FRAME)
    {
        TRACE_A2DP_DECODER_W("[MIHC][INPUT] ERROR MIHC FRAME SIZE:%d!!!", a2dp_audio_mihc_decoder.mihc_mtu_info.frame_num);
        DUMP8("%02x ", buffer, 12);
        return A2DP_DECODER_DECODE_ERROR;
    }
    buffer += 2;

    int nRet = A2DP_DECODER_NO_ERROR;
#ifndef A2DP_DECODER_CROSS_CORE
    if(!a2dp_audio_mihc_decoder.inited)
    {
        audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
        a2dp_audio_mihc_decoder_frame_t *decoder_frame_p = NULL;
        MIHC_DEC_INFO mihc_dec_init_info;
        int32_t err = 0; 
        if(a2dp_audio_mihc_decoder.version == A2DP_MIHC_VERSION_1)
        {
            err = mihc1_dec_parse_header(buffer, &mihc_dec_init_info);
        }else{
            err = mihc2_dec_parse_header(buffer, &mihc_dec_init_info);
        }
        if(err != 0)
        {
            TRACE_A2DP_DECODER_W("[MIHC][INPUT] ERROR MIHC FRAME !!!");
            DUMP8("%02x ", buffer, 12);
            a2dp_audio_mihc_decoder.inited = false;
            return A2DP_DECODER_DECODE_ERROR;
        }
        a2dp_audio_mihc_decoder.mihc_dec_info = mihc_dec_init_info;
        a2dp_audio_mihc_decoder.mihc_dec_hd = mihc2_dec_init_and_set(a2dp_audio_mihc_decoder.mihc_dec_pool, &a2dp_audio_mihc_decoder.mihc_dec_info, buffer);
        a2dp_audio_mihc_decoder.inited = true;
        for(int i = 0; i < a2dp_audio_mihc_decoder.mihc_mtu_info.frame_num; i++)
        {
            int32_t frame_len = a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len[i];
            if (a2dp_audio_list_length(list) < mihc_mtu_limiter && frame_len <= MIHC_READBUF_SIZE)
            {
                decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_mihc_frame_malloc(frame_len);
                if(decoder_frame_p == NULL) {
                    TRACE_A2DP_DECODER_W("[mihc] malloc failed");
                    nRet = A2DP_DECODER_MEMORY_ERROR;
                    break;
                }
                decoder_frame_p->header.sequenceNumber = header->sequenceNumber;
                decoder_frame_p->header.timestamp = header->timestamp;
                decoder_frame_p->header.curSubSequenceNumber = i;
                decoder_frame_p->header.totalSubSequenceNumber = a2dp_audio_mihc_decoder.mihc_mtu_info.frame_num;
                memcpy(decoder_frame_p->header.ptrData, buffer, frame_len);
                decoder_frame_p->header.dataLen = frame_len;
                a2dp_audio_list_append(list, decoder_frame_p);
                buffer += frame_len;
                nRet = A2DP_DECODER_NO_ERROR;
            }else{
                TRACE_A2DP_DECODER_W("[MIHC][INPUT] list full current list_len:%d buff_len:%d", a2dp_audio_list_length(list), frame_len);
                nRet = A2DP_DECODER_MTU_LIMTER_ERROR;
                break;
            }
        }
    }
    else
#endif
    {
        audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
        a2dp_audio_mihc_decoder_frame_t *decoder_frame_p = NULL;
        for(int i = 0; i < a2dp_audio_mihc_decoder.mihc_mtu_info.frame_num; i++)
        {
            int32_t frame_len = a2dp_audio_mihc_decoder.mihc_mtu_info.sub_len[i];
            if (a2dp_audio_list_length(list) < mihc_mtu_limiter && frame_len <= MIHC_READBUF_SIZE)
            {
                decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_mihc_frame_malloc(frame_len);
                if(decoder_frame_p == NULL) {
                    TRACE_A2DP_DECODER_W("[mihc] malloc failed");
                    nRet = A2DP_DECODER_MEMORY_ERROR;
                    break;
                }
                decoder_frame_p->header.sequenceNumber = header->sequenceNumber;
                decoder_frame_p->header.timestamp = header->timestamp;
                memcpy(decoder_frame_p->header.ptrData, buffer, frame_len);
                decoder_frame_p->header.dataLen = frame_len;
                decoder_frame_p->header.curSubSequenceNumber = i;
                decoder_frame_p->header.totalSubSequenceNumber = a2dp_audio_mihc_decoder.mihc_mtu_info.frame_num;
                a2dp_audio_list_append(list, decoder_frame_p);
                buffer += frame_len;
                nRet = A2DP_DECODER_NO_ERROR;
            }else{
                TRACE_A2DP_DECODER_W("[MIHC][INPUT] list full current list_len:%d buff_len:%d", a2dp_audio_list_length(list), frame_len);
                nRet = A2DP_DECODER_MTU_LIMTER_ERROR;
                break;
            }
        }
    }
    return nRet;
}

int a2dp_audio_mihc_discards_packet(uint32_t packets)
{
    int nRet = A2DP_DECODER_MEMORY_ERROR;
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t * node = NULL;
    a2dp_audio_mihc_decoder_frame_t * mihc_decoder_frame_p = NULL;
#ifdef A2DP_CP_ACCEL
    a2dp_cp_reset_frame();
#endif
    if (packets <= a2dp_audio_list_length(list)){
        for (uint8_t i = 0; i < packets; i++){
            if ((node = a2dp_audio_list_begin(list)) != NULL){
                mihc_decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);
                a2dp_audio_list_remove(list, mihc_decoder_frame_p);
            }
        }
        nRet = A2DP_DECODER_NO_ERROR;
    }
    TRACE_A2DP_DECODER_I("[MIHC][DISCARDS] packets:%d nRet:%d", packets, nRet);
    return nRet;
}

int a2dp_audio_mihc_headframe_info_get(A2DP_AUDIO_HEADFRAME_INFO_T* headframe_info)
{
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t * node = NULL;
    a2dp_audio_mihc_decoder_frame_t * mihc_decoder_frame = NULL;

    if (a2dp_audio_list_length(list) && ((node = a2dp_audio_list_begin(list)) != NULL)){
        mihc_decoder_frame = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);
        headframe_info->sequenceNumber = mihc_decoder_frame->header.sequenceNumber;
        headframe_info->timestamp = mihc_decoder_frame->header.timestamp;
        headframe_info->curSubSequenceNumber = mihc_decoder_frame->header.curSubSequenceNumber;
        headframe_info->totalSubSequenceNumber = mihc_decoder_frame->header.totalSubSequenceNumber;
    }else{
        memset(headframe_info, 0, sizeof(A2DP_AUDIO_HEADFRAME_INFO_T));
    }

    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_mihc_info_get(void *info)
{
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_mihc_synchronize_packet(A2DP_AUDIO_SYNCFRAME_INFO_T *sync_info, uint32_t mask)
{
    int nRet = A2DP_DECODER_SYNC_ERROR;
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t * node = NULL;
    a2dp_audio_mihc_decoder_frame_t * mihc_decoder_frame_p = NULL;
#ifdef A2DP_CP_ACCEL
    a2dp_cp_reset_frame();
#endif
    int list_len = a2dp_audio_list_length(list);
    for (uint16_t i = 0; i < list_len; i++){
        node = a2dp_audio_list_begin(list);
        if (node){
            mihc_decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);
            TRACE_A2DP_DECODER_I("[synchronize_packet]%d/%d %d/%d %d/%d", mihc_decoder_frame_p->header.sequenceNumber, sync_info->sequenceNumber,
                                  mihc_decoder_frame_p->header.curSubSequenceNumber, sync_info->curSubSequenceNumber
                                  ,mihc_decoder_frame_p->header.totalSubSequenceNumber, sync_info->totalSubSequenceNumber);
            if (A2DP_AUDIO_SYNCFRAME_CHK(mihc_decoder_frame_p->header.sequenceNumber  == sync_info->sequenceNumber, A2DP_AUDIO_SYNCFRAME_MASK_SEQ,       mask)&&
                A2DP_AUDIO_SYNCFRAME_CHK(mihc_decoder_frame_p->header.curSubSequenceNumber   == sync_info->curSubSequenceNumber,  A2DP_AUDIO_SYNCFRAME_MASK_CURRSUBSEQ, mask)&&
                A2DP_AUDIO_SYNCFRAME_CHK(mihc_decoder_frame_p->header.totalSubSequenceNumber == sync_info->totalSubSequenceNumber,A2DP_AUDIO_SYNCFRAME_MASK_TOTALSUBSEQ,mask))
            {
                nRet = A2DP_DECODER_NO_ERROR;
                break;
            }
            a2dp_audio_list_remove(list, mihc_decoder_frame_p);
        }
    }
    TRACE_A2DP_DECODER_I("[MCU][SYNC][MIHC] sync pkt nRet:%d", nRet);
    node = a2dp_audio_list_begin(list);
    if (node) {
        mihc_decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);
    }
    if (mihc_decoder_frame_p) {
        TRACE_A2DP_DECODER_I("[MCU][SYNC][MIHC] sync pkt nRet:%d SEQ:%d timestamp:%d", nRet,
            mihc_decoder_frame_p->header.sequenceNumber, mihc_decoder_frame_p->header.timestamp);
    }
    return nRet;
}

int a2dp_audio_mihc_synchronize_dest_packet_mut(uint16_t packet_mut)
{
    audio_node_t * node = NULL;
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    a2dp_audio_mihc_decoder_frame_t * mihc_decoder_frame_p = NULL;
    uint32_t list_len = a2dp_audio_list_length(list);
    if (list_len > packet_mut){
        do{
            node = a2dp_audio_list_begin(list);
            if (node){
                mihc_decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);
                a2dp_audio_list_remove(list, mihc_decoder_frame_p);
            }
        }while(a2dp_audio_list_length(list) > packet_mut);
    }
    TRACE_A2DP_DECODER_I("[MCU][SYNC][MIHC] dest pkt list:%d", a2dp_audio_list_length(list));
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_mihc_convert_list_to_samples(uint32_t * samples)
{
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    uint32_t list_len = a2dp_audio_list_length(list);
    *samples = MIHC_OUT_SAMPLES * list_len;
    TRACE_A2DP_DECODER_I("[AUD][DECODER][MCU][MIHC] list:%d samples:%d", list_len, *samples);
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_mihc_discards_samples(uint32_t samples)
{
    int nRet = A2DP_DECODER_SYNC_ERROR;
    audio_list_t * list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    a2dp_audio_mihc_decoder_frame_t * mihc_decoder_frame_p = NULL;
    audio_node_t * node = NULL;
    int need_remove_list = 0;
    uint32_t list_samples = 0;
    uint32_t frame_samples = MIHC_OUT_SAMPLES;
    ASSERT_A2DP_DECODER(!(samples % frame_samples), "%s samples err:%d", __func__, samples);

    a2dp_audio_mihc_convert_list_to_samples(&list_samples);
    if (list_samples >= samples){
        need_remove_list = samples / frame_samples;
        for (int i = 0; i < need_remove_list; i++){
            node = a2dp_audio_list_begin(list);
            if (node){
                mihc_decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);
                a2dp_audio_list_remove(list, mihc_decoder_frame_p);
            }
        }
        nRet = A2DP_DECODER_NO_ERROR;
        node = a2dp_audio_list_begin(list);
        if (node)
        {
            mihc_decoder_frame_p = (a2dp_audio_mihc_decoder_frame_t *)a2dp_audio_list_node(node);
            TRACE_A2DP_DECODER_I("%s discard %d sample cur seq:%d", __func__, samples, mihc_decoder_frame_p->header.sequenceNumber);
        }
    }
    return nRet;
}

extern const A2DP_AUDIO_DECODER_T a2dp_audio_mihc_decoder_config = {
    {48000, 2, 16},
    1, {0},
    a2dp_audio_mihc_init,
    a2dp_audio_mihc_deinit,
    a2dp_audio_mihc_decode_frame,
    a2dp_audio_mihc_preparse_packet,
    a2dp_audio_mihc_store_packet,
    a2dp_audio_mihc_discards_packet,
    a2dp_audio_mihc_synchronize_packet,
    a2dp_audio_mihc_synchronize_dest_packet_mut,
    a2dp_audio_mihc_convert_list_to_samples,
    a2dp_audio_mihc_discards_samples,
    a2dp_audio_mihc_headframe_info_get,
    a2dp_audio_mihc_info_get,
    a2dp_audio_mihc_free,
    a2dp_audio_mihc_channel_select,
};
