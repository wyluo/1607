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
#include "lhdcv5_util_dec.h"
#include "dwt.h"
#if defined(SPAZIO_ON)
#include "spazio_util.h"
#define SPAZIO_MEASUTE_DECODE_TIME
#define SPAZIO_AUTO_ANGLE_DEMO
#endif
#if defined(BASS_ENHANCEMENT_ON)
#include "BassEnhancement_util.h"
#define BASS_ENHANCEMENT_DECODE_TIME
#endif

#if defined(A2DP_LHDC_PLC_ENABLED)
#include "sbcplc.h"
static float *cos_buf = NULL;
#define LHDCV5_SMOOTH_FRAME 1
static struct PLC_State * lhdcv5_plc_state0;
static struct PLC_State * lhdcv5_plc_state1;
#define LHDCV5_PACKET_LEN (240)
#define LHDCV5_SMOOTH_LEN (LHDCV5_PACKET_LEN*4)
#endif

#ifndef LHDCV5_MTU_LIMITER
#define LHDCV5_MTU_LIMITER (120)
#endif
#define DECODE_LHDC_PCM_FRAME_LENGTH  (240)

#define LHDC_LIST_SAMPLES (960)

#define LHDC_EXT_FLAGS_LLAC   0x04
#define LHDC_EXT_FLAGS_V4     0x40
#define LHDC_DWT_DEBUG

#define BES_MEASURE_DECODE_TIMEx

static void print_log_cb_lhdcv5(char* msg) {
    //CC_DECODE_LOG_I("%s\n", msg);
}

#if defined(SPAZIO_ON)
spazio_param_t* spazio;
static void print_log_cb(char* msg) {
     CC_DECODE_LOG_I("%s\n", msg);
}
#if defined(SPAZIO_AUTO_ANGLE_DEMO)
uint32_t spazio_frame_cnt;
float angle;
#endif
#endif
#if defined(BASS_ENHANCEMENT_ON)
bass_enhancement_param_t* bass;

static void print_log_cb_bass(char* msg) {
     CC_DECODE_LOG_I("%s\n", msg);
}
/* temp global variable for test*/
lhdc_channel_t  channel_output;
uint8_t* out_l;
uint8_t* out_r;

uint8_t ext_fac[256]={
    0x21, 0x40, 0x23, 0x24, 0x53, 0x61, 0x76, 0x69, 0x74, 0x65, 0x63, 0x68, 0x20, 0x42, 0x61, 0x73, 
    0x73, 0x45, 0x6E, 0x68, 0x61, 0x6E, 0x63, 0x65, 0x6D, 0x65, 0x6E, 0x74, 0x20, 0x45, 0x66, 0x66, 
    0x65, 0x63, 0x74, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x53, 0x61, 0x76, 0x65, 0x20, 0x46, 0x72, 0x6F, 0x6D, 0x20, 0x33, 0x44, 0x41, 0x52, 0x20, 0x44, 
    0x4C, 0x4C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x64, 0x00, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x80, 0x3E, 
    0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0xA0, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x41, 
    0x00, 0x00, 0xA0, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
#endif
extern "C"
{
    int32_t lhdcv5_util_set_license_check_period (void *ptr, uint8_t period);
    int32_t lhdcv5_util_dec_channel_selsect(void *ptr, lhdcv5_channel_t channel_type);

}
/**********************private function declaration*************************/
static void a2dp_decoder_cc_lhdc_init(void);
static void a2dp_decoder_cc_lhdc_deinit(void);
static bool a2dp_decoder_cc_lhdc_decode_frame(a2dp_decoder_cc_media_data_t* pEncodedPacket,
    a2dp_decoder_cc_media_data_t* pPcmFrame);
int a2dp_audio_lhdcv5_channel_select(A2DP_DECODER_CHANNEL_SELECT_E chnl_sel);


/************************private variable defination************************/

static uint8_t decoded_buf[1024 * 8] = {0};

static uint8_t *cc_codec_mem_pool = NULL;

A2DP_AUDIO_CC_DECODER_T a2dp_audio_cc_lhdcv5_decoder_config =
{
    {44100, 1},
    a2dp_decoder_cc_lhdc_init,
    a2dp_decoder_cc_lhdc_deinit,
    a2dp_decoder_cc_lhdc_decode_frame,
};

/****************************function defination****************************/
static void off_bth_syspool_decode_cb(void)
{
    cc_codec_mem_pool = NULL;
}
static void a2dp_decoder_cc_lhdc_init(void)
{
    lhdcv5_ver_t version            = VERSION_5;
    uint32_t lossless_enable        = 0;
    uint32_t cc_lhdcv5_mempool_size = 0;

    lhdcv5_util_dec_register_log_cb(&print_log_cb_lhdcv5);
    lhdcv5_util_dec_get_mem_req(VERSION_5, a2dp_decoder_cc_get_sample_rate(),
                                LHDCV5_AUDIO_FMT_OUT_PCM, lossless_enable,
                                &cc_lhdcv5_mempool_size);

    off_bth_syspool_init(SYSPOOL_USER_A2DP_DECODE, off_bth_syspool_decode_cb);

    if (!cc_codec_mem_pool) {
        // memory allocate
        off_bth_syspool_get_buff(&cc_codec_mem_pool, cc_lhdcv5_mempool_size);

#if defined(A2DP_LHDC_PLC_ENABLED)
        off_bth_syspool_get_buff((uint8_t **)(&lhdcv5_plc_state0), sizeof(PLC_State));
        off_bth_syspool_get_buff((uint8_t **)(&lhdcv5_plc_state1), sizeof(PLC_State));
        off_bth_syspool_get_buff((uint8_t **)(&cos_buf), sizeof(float) * LHDCV5_SMOOTH_LEN);

        a2dp_plc_init_with_samples(lhdcv5_plc_state0, DECODE_LHDC_PCM_FRAME_LENGTH);
        a2dp_plc_init_with_samples(lhdcv5_plc_state1, DECODE_LHDC_PCM_FRAME_LENGTH);
        cos_generate(cos_buf, LHDCV5_SMOOTH_LEN, LHDCV5_PACKET_LEN);
#endif
    }
    ASSERT(cc_codec_mem_pool, "%s size:%d", __func__, cc_lhdcv5_mempool_size);

    uint8_t *pLhdc_data = a2dp_decoder_cc_get_lhdc_data();
    CC_DECODE_LOG_D("[BRUCE DEBUG][M55] LIC first 8 byte Received:0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X",
                    pLhdc_data[0], pLhdc_data[1], pLhdc_data[2], pLhdc_data[3],
                    pLhdc_data[4], pLhdc_data[5], pLhdc_data[6], pLhdc_data[7]);
    uint8_t lhdc_license_key = 0;
    A2DP_DECODER_CHANNEL_SELECT_E channel_sel = (A2DP_DECODER_CHANNEL_SELECT_E)a2dp_decoder_cc_get_channel_sel();

    CC_DECODE_LOG_I("%s:LHDC V5 mempool size %d, lossless:%d", __func__,
                                cc_lhdcv5_mempool_size, lossless_enable);

    lhdcv5_util_init_decoder(cc_codec_mem_pool,
                            a2dp_decoder_cc_get_bits_depth(),
                            a2dp_decoder_cc_get_sample_rate(),
                            LHDCV5_AUDIO_FMT_OUT_PCM, 50,
                            lossless_enable, version);
    lhdcv5_util_set_license_check_period(cc_codec_mem_pool, 10);

    lhdc_license_key = lhdcv5_util_set_license(cc_codec_mem_pool, pLhdc_data, NULL);
    if (lhdc_license_key) {
        CC_DECODE_LOG_I("[BRUCE][M55] LHDC5 KEY OK");
    } else {
        CC_DECODE_LOG_W("[BRUCE][M55] LHDC5 KEY ERROR");
    }

    CC_DECODE_LOG_I("[BRUCE][M55] sample rate:%d bit depth:%d, version:%d, %d",
                                            a2dp_decoder_cc_get_sample_rate(),
                                            a2dp_decoder_cc_get_bits_depth(),
                                            version, channel_sel);

    a2dp_audio_lhdcv5_channel_select(channel_sel);

#ifdef SPAZIO_ON
    uint8_t *heap_buff = NULL;
    uint32_t heap_size = sizeof(spazio_param_t);

    CC_DECODE_LOG_I("Spazio-lite %s\n", spazio_util_get_version());
    spazio_util_reg_log_cb((void*)&print_log_cb);
    /*memory allocate*/
    off_bth_syspool_get_buff(&heap_buff, heap_size);
    ASSERT(heap_buff, "%s size:%d", __func__, heap_size);
    spazio = (spazio_param_t *)heap_buff;

    spazio->channel_num_in = 2;
    spazio->bits_per_sample_in = a2dp_decoder_cc_get_bits_depth();
    spazio->sample_rate_in = a2dp_decoder_cc_get_sample_rate();
    if (spazio->sample_rate_in == 44100){
        spazio->sample_per_frame = 220;
    }else if (spazio->sample_rate_in == 48000){
        spazio->sample_per_frame = 240;
    }

    if (spazio_util_get_mem_req_size(spazio) != SPAZIO_UTIL_SUCCESS){
        CC_DECODE_LOG_I("spazio_util_get_mem_req_size failed!\n");
    }else{
        CC_DECODE_LOG_I("mem_size:%d", spazio->mem_req_size);
        heap_size = spazio->mem_req_size;
        /*memory allocate*/
        off_bth_syspool_get_buff(&heap_buff, heap_size);
        ASSERT(heap_buff, "%s size:%d", __func__, heap_size);
        spazio->ptr = (spazio_param_t *)heap_buff;
        if (spazio_util_init(spazio) != SPAZIO_UTIL_SUCCESS){
            CC_DECODE_LOG_I("spazio_util_init failed!\n");
        }
    }
    if (channel_sel == 3){ //A2DP_AUDIO_CHANNEL_SELECT_RCHNL
        spazio->channel_out = SPAZIO_OUTPUT_CH_RIGHT;
    }
    else if (channel_sel == 2){ //A2DP_AUDIO_CHANNEL_SELECT_LCHNL
        spazio->channel_out = SPAZIO_OUTPUT_CH_LEFT;
    }
    else{
        spazio->channel_out = SPAZIO_OUTPUT_CH_LEFT;
    }
    spazio_util_set_channel(spazio);
#endif
#if defined(BASS_ENHANCEMENT_ON)
    uint8_t *heap_buff_bass = NULL;
    uint32_t heap_size_bass = sizeof(bass_enhancement_param_t);

    CC_DECODE_LOG_I("bass enhancement %s", bass_enhancement_util_get_version());
    bass_enhancement_util_reg_log_cb((void*)&print_log_cb_bass);
    /*memory allocate*/
    off_bth_syspool_get_buff(&heap_buff_bass, heap_size_bass);
    ASSERT(heap_buff_bass, "%s size:%d", __func__, heap_size_bass);
    bass = (bass_enhancement_param_t *)heap_buff_bass;

    bass->channel_num = 1;
    bass->sample_rate = a2dp_decoder_cc_get_sample_rate();
    bass->bits_per_sample = a2dp_decoder_cc_get_bits_depth();
    if (bass->sample_rate == 44100){
        bass->sample_per_frame = 220;
    }else if (bass->sample_rate == 48000){
        bass->sample_per_frame = 240;
    }
    /*bass enhancement active on*/
    bass->set_info.bass_active = 1;

    if (bass_enhancement_util_get_mem_req_size(bass) != BASS_ENHANCEMENT_UTIL_SUCCESS){
        CC_DECODE_LOG_I("[bass_enhancement_util_get_mem_req_size error");
    }else{
        CC_DECODE_LOG_I("mem_size:%d", bass->mem_req_size);
        heap_size_bass = bass->mem_req_size;
        /*memory allocate*/
        off_bth_syspool_get_buff(&heap_buff_bass, heap_size_bass);
        ASSERT(heap_buff_bass, "%s size:%d", __func__, heap_size_bass);
        bass->mem_addr  = (void*)heap_buff_bass;
        /* load script */
        memcpy(bass->set_info.factor, ext_fac, 256);

        if (bass_enhancement_util_init(bass) != BASS_ENHANCEMENT_UTIL_SUCCESS){
            CC_DECODE_LOG_I("bass_enhancement_util_init error");
        }else{
            if (bass_enhancement_util_set_bass_active(bass) != BASS_ENHANCEMENT_UTIL_SUCCESS){
                CC_DECODE_LOG_I("bass_enhancement_util_set_bass_active error");
            }
        }

        bass_enhancement_util_get_state(bass);

        /*Current bass enhancement only support one channel, need to convert*/
        heap_size_bass = bass->sample_per_frame * sizeof(float);
        off_bth_syspool_get_buff(&heap_buff_bass, heap_size_bass);
        ASSERT(heap_buff_bass, "%s size:%d", __func__, heap_size_bass);
        out_l = (uint8_t*)heap_buff_bass;

        off_bth_syspool_get_buff(&heap_buff_bass, heap_size_bass);
        ASSERT(heap_buff_bass, "%s size:%d", __func__, heap_size_bass);
        out_r = (uint8_t*)heap_buff_bass;
    }
#ifdef SPAZIO_AUTO_ANGLE_DEMO
    spazio_frame_cnt = 0;
    angle = 0;
#endif
#endif

}


static void a2dp_decoder_cc_lhdc_deinit(void)
{
    if (cc_codec_mem_pool) {
        lhdcv5_util_dec_destroy(cc_codec_mem_pool);
    }

    off_bth_syspool_deinit(SYSPOOL_USER_A2DP_DECODE);
}

static bool a2dp_decoder_cc_lhdc_decode_frame(a2dp_decoder_cc_media_data_t* pEncodedPacket,
    a2dp_decoder_cc_media_data_t* pPcmFrame)
{
    int encoded_len = pEncodedPacket->data_len;
    static uint32_t wrote_bytes = 1920;
    lhdcv5_frame_Info_t lhdc_frame_Info_dsp;
    uint8_t lhdc_should_decode = 1;

#ifdef BES_MEASURE_DECODE_TIME
    uint32_t start_time_lhdc = hal_sys_timer_get();
#endif

#ifdef LHDC_DWT_DEBUG
    watchpoint_enable(0, (uint32_t *)&pEncodedPacket->data, WPT_WRITE);
#endif

    lhdcv5_util_dec_fetch_frame_info(cc_codec_mem_pool,
                                     pEncodedPacket->data, encoded_len,
                                     &lhdc_frame_Info_dsp);
    if(lhdc_frame_Info_dsp.frame_len){
        if(lhdc_frame_Info_dsp.frame_len != pEncodedPacket->data_len){
            CC_DECODE_LOG_W("%s frame_info:%d data_len:%d", __func__,
            lhdc_frame_Info_dsp.frame_len, pEncodedPacket->data_len);
            lhdc_should_decode = 0;
        }
    } else{
        lhdc_should_decode = 0;
    }
#if defined(A2DP_LDAC_PLC_ENABLED)
    uint8_t chan = a2dp_decoder_cc_get_channel();
    int bits_depth = a2dp_decoder_cc_get_bits_depth();
#endif

    int32_t ret = 0;
#if defined(A2DP_LHDC_PLC_ENABLED)
    if (!pEncodedPacket->isPLC)
#else
    if (1)
#endif
    {
        if (lhdc_should_decode == 1) {
            ret = lhdcv5_util_dec_process(cc_codec_mem_pool,
                                          decoded_buf, pEncodedPacket->data,
                                          encoded_len, &wrote_bytes);
        } else {
            wrote_bytes = pPcmFrame->data_len;
            CC_DECODE_LOG_W("%s wrote_bytes:%d", __func__, wrote_bytes);
        }
#if defined(A2DP_LHDC_PLC_ENABLED)
        // TRACE_A2DP_DECODER_I("lhdcv5 good_frame:wrote_bytes=%d,enc_len=%d, chan=%d,bits_depth=%d",wrote_bytes,encoded_len,chan,bits_depth);
        // DUMP8("%x ",decoded_buf,32);
        if(A2DP_AUDIO_CHANNEL_SELECT_STEREO == chan){
            if(bits_depth == 16){
                a2dp_plc_good_frame(lhdcv5_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, 0);
                a2dp_plc_good_frame(lhdcv5_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, 1);
            }
            else {
                a2dp_plc_good_frame_24bit(lhdcv5_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, 0);
                a2dp_plc_good_frame_24bit(lhdcv5_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, 1);
            }
        }else {
            if(bits_depth == 16){
                a2dp_plc_good_frame(lhdcv5_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, chan - 2);
            }
            else {
                a2dp_plc_good_frame_24bit(lhdcv5_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, chan - 2);
            }
        }
#endif
    }
#if defined(A2DP_LHDC_PLC_ENABLED)
    else{
        TRACE_A2DP_DECODER_I("lhdcv5 PLC bad frame,seq:%d, total:%d",pEncodedPacket->pkt_seq_nb,pEncodedPacket->totalSubSequenceNumber);
        if(A2DP_AUDIO_CHANNEL_SELECT_STEREO == chan){
            if(bits_depth == 16){
                a2dp_plc_bad_frame(lhdcv5_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, 0);
                a2dp_plc_bad_frame(lhdcv5_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, 1);
            }
            else {
                a2dp_plc_bad_frame_24bit(lhdcv5_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, 0);
                a2dp_plc_bad_frame_24bit(lhdcv5_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, 1);
            }
        }else {
            if(bits_depth == 16){
                a2dp_plc_bad_frame(lhdcv5_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, chan - 2);
            }
            else {
                a2dp_plc_bad_frame_24bit(lhdcv5_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, LHDCV5_PACKET_LEN, 2, chan - 2);
            }
        }
    }
#endif

#ifdef LHDC_DWT_DEBUG
    watchpoint_disable(0);
#endif

#ifdef BES_MEASURE_DECODE_TIME
    uint32_t end_time_lhdc = hal_sys_timer_get();
    uint32_t deltaMs_lhdc = TICKS_TO_US(end_time_lhdc - start_time_lhdc);
    TRACE(2, ":[BRUCE DEBUG][M55][DECODE TIME] LHDC Decode time %d uS.", deltaMs_lhdc);
#endif
    if(wrote_bytes > 0 && wrote_bytes <= pPcmFrame->data_len) {
#ifdef SPAZIO_ON
#ifdef SPAZIO_AUTO_ANGLE_DEMO
        /* 5ms*1000(5s)=5000 */
        if (spazio_frame_cnt < 5000 ){
            spazio_frame_cnt++;
        }
        else{
            spazio_frame_cnt = 0;

            if (angle < 360){
                angle += 30;
            }else{
                angle = 0;
            }
            spazio->angle = angle;
            spazio_util_set_angle(spazio);
        }
#endif
        spazio->buf_in = decoded_buf;
        spazio->buf_out = decoded_buf;
#ifdef SPAZIO_MEASUTE_DECODE_TIME
        uint32_t start_time_spazio = hal_sys_timer_get();
#endif
        spazio_util_process(spazio);
#ifdef SPAZIO_MEASUTE_DECODE_TIME
        uint32_t end_time_spazio = hal_sys_timer_get();
        uint32_t deltaMs_spazio = TICKS_TO_US(end_time_spazio - start_time_spazio);
        TRACE(1, "spazio process time = %d uS", deltaMs_spazio);
#endif
#endif
#if defined(BASS_ENHANCEMENT_ON)
        // convet 2ch to 1ch
        uint32_t ns = bass->sample_per_frame;
        uint8_t* in = decoded_buf;
        uint32_t i;

        if (bass->bits_per_sample == 16){
            short* pwav_l = (short*)out_l;
            short* pwav_r = (short*)out_r;

            for (i = 0; i < ns; i++) {
                *(pwav_l + i) = *(short*)in; in += 2;
                *(pwav_r + i) = *(short*)in; in += 2;
            }
        } else{
            int* pwav_l = (int*)out_l;
            int* pwav_r = (int*)out_r;

            for (i = 0; i < ns; i++) {
                *(pwav_l + i) = *(int*)in; in += 4;
                *(pwav_r + i) = *(int*)in; in += 4;
            }
        }
        if (channel_output == LHDCV5_OUTPUT_RIGHT_CAHNNEL){
            bass->buf_in = out_r;
            bass->buf_out = out_r;
        }else{
            bass->buf_in = out_l;
            bass->buf_out = out_l;
        }
#ifdef BASS_ENHANCEMENT_DECODE_TIME
        uint32_t start_time_bass = hal_sys_timer_get();
#endif
        if (bass_enhancement_util_process(bass) != BASS_ENHANCEMENT_UTIL_SUCCESS){
            TRACE(1, "bass process error");
        }
#ifdef BASS_ENHANCEMENT_DECODE_TIME
        uint32_t end_time_bass = hal_sys_timer_get();
        uint32_t deltaMs_bass = TICKS_TO_US(end_time_bass - start_time_bass);
        TRACE(1, "bass time = %d uS", deltaMs_bass);
#endif
        // convet 1ch to 2ch
        uint8_t* in_l =  out_l;
        uint8_t* in_r =  out_r;
        if (bass->bits_per_sample == 16){
            short* pwav = (short*)decoded_buf;
            for (i = 0; i < ns; i++){
                *pwav = *(short*)in_l;
                pwav++; in_l += 2;
                *pwav = *(short*)in_r;
                pwav++; in_r += 2;
            }
        }else{
            int* pwav = (int*)decoded_buf;
            for (i = 0; i < ns; i++){
                *pwav = *(int*)in_l;
                pwav++; in_l += 4;
                *pwav = *(int*)in_r;
                pwav++; in_r += 4;
            }
        }
#endif //BASS_ENHANCEMENT_ON
        memcpy(pPcmFrame->data, decoded_buf, wrote_bytes);
        pPcmFrame->data_len = wrote_bytes;
    } else {
        CC_DECODE_LOG_E("[Bruce Debug][M55] LHDC WRONG DECODED BYTES: %d/%d", wrote_bytes, pPcmFrame->data_len);
        memcpy(pPcmFrame->data, decoded_buf, pPcmFrame->data_len);
    }
    return true;
}

int a2dp_audio_lhdcv5_channel_select(A2DP_DECODER_CHANNEL_SELECT_E chnl_sel)
{
    lhdcv5_channel_t channel_type;
    switch(chnl_sel){
        case A2DP_AUDIO_CHANNEL_SELECT_STEREO:
        channel_type = LHDCV5_OUTPUT_STEREO;
        TRACE_A2DP_DECODER_I("[BRUCE DEBUG][M55] channel select stereo.");
        break;
        case A2DP_AUDIO_CHANNEL_SELECT_LCHNL:
        channel_type = LHDCV5_OUTPUT_LEFT_CAHNNEL;
        TRACE_A2DP_DECODER_I("[BRUCE DEBUG][M55] channel select L channel.");
        break;
        case A2DP_AUDIO_CHANNEL_SELECT_RCHNL:
        channel_type = LHDCV5_OUTPUT_RIGHT_CAHNNEL;
        TRACE_A2DP_DECODER_I("[BRUCE DEBUG][M55] channel select R channel.");
        break;

        default:
        case A2DP_AUDIO_CHANNEL_SELECT_LRMERGE:
        TRACE_A2DP_DECODER_I("[BRUCE DEBUG][M55] Unsupported channel config(%d).", chnl_sel);
        return A2DP_DECODER_NOT_SUPPORT;
    }
    lhdcv5_util_dec_channel_selsect(cc_codec_mem_pool, channel_type);

#ifdef BASS_ENHANCEMENT_ON
    channel_output = channel_type;
#endif
    return A2DP_DECODER_NO_ERROR;
}
