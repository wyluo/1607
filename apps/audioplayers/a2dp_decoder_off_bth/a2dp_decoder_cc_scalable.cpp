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
#ifdef A2DP_SCALABLE_ON
#include "cmsis.h"
#include "plat_types.h"
#include <string.h>
#include "heap_api.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "cmsis_os.h"
#include "a2dp_decoder_cc_common.h"
#include "ssc.h"
#include "app_dsp_m55.h"
/************************private macro defination***************************/
#define CC_SBM_FAST_SPEED                   (67380) // 840 2.76%
#define CC_SBM_SLOW_SPEED                   (63730) // 888 2.76%
#define CC_SBM_NUM_NORMAL                   (100)
#define CC_SCALABLE_MEMPOOL_SIZE            (30 * 1024)
#define CC_SCALABLE_MAX_FRAME_SIZE          (900)
#define CC_SCALABLE_FRAME_SIZE              (864)
#define CC_SCALABLE_HEAD_SIZE               (4)     /* pick something big enough to hold a bunch of frames */
#define CC_SCALABLE_DECODER_SIZE            (17456) /* pick something big enough to hold a bunch of frames */
#if defined(A2DP_SCALABLE_UHQ_SUPPORT)
#define CC_SCALABLE_READBUF_SIZE            (800)
#else
#define CC_SCALABLE_READBUF_SIZE            (600)
#endif
/**********************private function declaration*************************/
static void a2dp_audio_cc_scalable_init(void);
static void a2dp_audio_cc_scalable_deinit(void);
static bool a2dp_audio_cc_scalable_decode_frame(a2dp_decoder_cc_media_data_t* pEncodedPacket,
        a2dp_decoder_cc_media_data_t* pPcmFrame);
static void audio_audio_cc_scalable_get_sync_custom_data(uint8_t* customData);
static void audio_audio_cc_scalable_push_sync_custom_data(uint8_t* customData);

/************************private variable defination************************/
static void *cc_scalableDec_handle = NULL;
unsigned int cc_sbm_operation_fast = 0;
unsigned int cc_sbm_error_fast = 0;
unsigned int cc_sbm_operation_slow = 0;
unsigned int cc_sbm_error_slow = 0;
unsigned int cc_Frame_sequence_mismatch_Cnt;
unsigned int cc_FrameCnt;
unsigned int cc_frame_cnt_audio = 0;
static SBM_OPERATION_ENV_T cc_sbm_operation_env;
static SBM_STATUS_E cc_lastSbmStatus = SBM_IN_NORMAL_SPEED;
static uint8_t *cc_codec_mem_pool = NULL;
static uint8_t *cc_pcm_buff = NULL;
static uint8_t cc_24_bitdepth = 0;

int sbm_output_size = 0;


A2DP_AUDIO_CC_DECODER_T a2dp_audio_cc_scalable_decoder_config =
{
    {44100, 1},
    a2dp_audio_cc_scalable_init,
    a2dp_audio_cc_scalable_deinit,
    a2dp_audio_cc_scalable_decode_frame,
    audio_audio_cc_scalable_get_sync_custom_data,
    audio_audio_cc_scalable_push_sync_custom_data,
};


/****************************function defination****************************/
static osMutexId cc_sbm_mutex_id = NULL;
static bool cc_sbm_mutex_init(osMutexId * mutex)
{
    osMutexAttr_t mutex_attr = {
        .name = "a2dp_decoder_cc_scalable_sbm_mutex",
        .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
        .cb_mem = NULL,
        .cb_size = 0U,
    };
    if(*mutex == NULL) {
        *mutex = osMutexNew(&mutex_attr);
        if(*mutex == NULL) {
            TRACE(0, "%s create mutex failed", __func__);
            return false;
        } else {
            return true;
        }
    } else {
        TRACE(0, "mutex is ready");
        return true;
    }
}

static int inline cc_sbm_mutex_lock(osMutexId mutex)
{
    osMutexAcquire(mutex, osWaitForever);
    return 0;
}

static int inline cc_sbm_mutex_unlock(osMutexId mutex)
{
    osMutexRelease(mutex);
    return 0;
}

static void a2dp_audio_cc_scalable_sbm_operation_env_reset(void)
{
    cc_sbm_mutex_lock(cc_sbm_mutex_id);
    memset((uint8_t *)&cc_sbm_operation_env, 0, sizeof(cc_sbm_operation_env));
    cc_sbm_operation_env.sbmOperationToDo = SBM_USE_NORMAL_SPEED;
    cc_sbm_mutex_unlock(cc_sbm_mutex_id);

    // play speed setting for slow and fast speed
    // when normal or game mode triggered and vice versa. Default +-2.76%
    ssc_set_SBMspeed_test(CC_SBM_SLOW_SPEED, CC_SBM_FAST_SPEED, CC_SBM_NUM_NORMAL);
}

static void off_bth_syspool_decode_cb(void)
{
    cc_codec_mem_pool = NULL;
}

static void a2dp_audio_cc_scalable_init(void)
{
    cc_sbm_mutex_init(&cc_sbm_mutex_id);

    off_bth_syspool_init(SYSPOOL_USER_A2DP_DECODE, off_bth_syspool_decode_cb);

    if (!cc_codec_mem_pool) {
        int cc_ssc_mempool_size = 0;
        cc_ssc_mempool_size = ssc_decoder_get_size(a2dp_audio_cc_scalable_decoder_config.stream_config.num_channels,
                                                    a2dp_audio_cc_scalable_decoder_config.stream_config.sample_rate);
        TRACE(0, "decoder size %d", cc_ssc_mempool_size);

        off_bth_syspool_get_buff(&cc_codec_mem_pool, cc_ssc_mempool_size);
        off_bth_syspool_get_buff(&cc_pcm_buff, CC_SCALABLE_FRAME_SIZE * 4 * 2);
    }
    ASSERT(cc_pcm_buff && cc_codec_mem_pool, "%s", __func__);

    if (cc_scalableDec_handle == NULL) {
        cc_scalableDec_handle = cc_codec_mem_pool;
        cc_sbm_operation_fast = 0;
        cc_sbm_error_fast = 0;
        cc_sbm_operation_slow = 0;
        cc_sbm_error_slow = 0;
        sbm_output_size = 0;
        CC_DECODE_LOG_I("%s, channels:%d, sample_rate:%d", __func__,
            a2dp_audio_cc_scalable_decoder_config.stream_config.num_channels,
            a2dp_audio_cc_scalable_decoder_config.stream_config.sample_rate);

        if (a2dp_audio_cc_scalable_decoder_config.stream_config.sample_rate != 44100) {
            cc_24_bitdepth = 1;
        } else{
            cc_24_bitdepth = 0;
        }
        if(a2dp_audio_cc_scalable_decoder_config.stream_config.sample_rate == 96000){
            TRACE(0,"SSC UHQ ssc_decoder_init sampling rate = %d",a2dp_audio_cc_scalable_decoder_config.stream_config.sample_rate);
            ssc_decoder_init(cc_scalableDec_handle, a2dp_audio_cc_scalable_decoder_config.stream_config.num_channels,
                a2dp_audio_cc_scalable_decoder_config.stream_config.sample_rate, false,
                cc_24_bitdepth);
        }else{
            TRACE(0,"SSC Normal ssc_decoder_init sampling rate = %d",a2dp_audio_cc_scalable_decoder_config.stream_config.sample_rate);
            ssc_decoder_init(cc_scalableDec_handle, a2dp_audio_cc_scalable_decoder_config.stream_config.num_channels,
                a2dp_audio_cc_scalable_decoder_config.stream_config.sample_rate, true,
                cc_24_bitdepth);
        }
        a2dp_audio_cc_scalable_sbm_operation_env_reset();
    }
}

static void a2dp_audio_cc_scalable_deinit(void)
{
    if (cc_scalableDec_handle) {
        cc_scalableDec_handle = NULL;
    }

    off_bth_syspool_deinit(SYSPOOL_USER_A2DP_DECODE);
}

static void a2dp_audio_cc_scalable_decoder_reinit(void)
{
    CC_DECODE_LOG_I("%s", __func__);
    a2dp_audio_cc_scalable_deinit();
    a2dp_audio_cc_scalable_init();
}

static void a2dp_audio_cc_scalable_send_sbm_status(void)
{
    SBM_STATUS_E cc_currentSbmStatus = (SBM_STATUS_E)ssc_SBM_getstatus();
    if (cc_lastSbmStatus != cc_currentSbmStatus)
    {
        cc_lastSbmStatus = cc_currentSbmStatus;
        CC_DECODE_LOG_I("SBM M55 cc_currentSbmStatus %d", cc_currentSbmStatus);
        if (SBM_IN_NORMAL_SPEED == cc_currentSbmStatus)
        {
            app_sysfreq_req(APP_SYSFREQ_USER_SBM, APP_SYSFREQ_32K);
        }
        else
        {
            app_sysfreq_req(APP_SYSFREQ_USER_SBM, APP_SYSFREQ_78M);
        }
        app_dsp_m55_bridge_send_cmd(
                    CROSS_CORE_TASK_CMD_A2DP_SCALABLE_SBM_STATUS,
                    (uint8_t *)&cc_currentSbmStatus, sizeof(uint8_t));
    }
}

static void a2dp_audio_cc_scalable_send_sbm_env(void)
{
    app_dsp_m55_bridge_send_cmd(
                    CROSS_CORE_TASK_CMD_A2DP_SCALABLE_SBM_TO_BTH,
                    (uint8_t *)&cc_sbm_operation_env, sizeof(SBM_OPERATION_ENV_T));
}

static bool a2dp_audio_cc_scalable_pre_decoding_handler(uint32_t currentSeqNum)
{
    bool isNeedToRetrigger = false;

    cc_sbm_mutex_lock(cc_sbm_mutex_id);
    if (cc_sbm_operation_env.isToProcess)
    {
        // check for the SBM parameter validity
        if(cc_sbm_operation_env.sbmOperationToDo != SBM_USE_NORMAL_SPEED)
        {
            if(ssc_SBM_getstatus() != 0)
            {
                CC_DECODE_LOG_W("[SSC] while SBM, request SBM again");
            }
            switch(cc_sbm_operation_env.chunkOffset)
            {
                case 3:
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                case 9:
                case 11:
                    //normal operation!!
                    break;
                default :
                    if(cc_sbm_operation_env.sbmOperationToDo == 1)
                    {
                        if(cc_sbm_error_fast != cc_sbm_operation_env.chunkOffset)
                        {
                            cc_sbm_operation_fast++;
                        }
                        cc_sbm_error_fast = cc_sbm_operation_env.chunkOffset;
                    }
                    else if (cc_sbm_operation_env.sbmOperationToDo == -1)
                    {
                        if(cc_sbm_error_slow != cc_sbm_operation_env.chunkOffset)
                        {
                            cc_sbm_operation_slow++;
                        }
                        cc_sbm_error_slow = cc_sbm_operation_env.chunkOffset;
                    }
                    CC_DECODE_LOG_I("[SSC] SBM direction = %d, Offset = %d", cc_sbm_operation_env.sbmOperationToDo,
                        cc_sbm_operation_env.chunkOffset);
                    break;
            }
        }
        if (currentSeqNum == cc_sbm_operation_env.sequenceNumToApplyNewSpeed)
        {
            CC_DECODE_LOG_I("[SSC] SBM direction = %d, SBM offsets = %d",cc_sbm_operation_env.sbmOperationToDo,cc_sbm_operation_env.chunkOffset);
            ssc_sbm_interface(cc_sbm_operation_env.sbmOperationToDo,
                cc_sbm_operation_env.chunkOffset);
            a2dp_audio_cc_scalable_send_sbm_status();
        }
        else if (currentSeqNum > cc_sbm_operation_env.sequenceNumToApplyNewSpeed)
        {
            if (!(cc_sbm_operation_env.isSequenceNumToApplyRollBack))
            {
                CC_DECODE_LOG_W("SBM: miss the applying speed sequence number!!!");
                isNeedToRetrigger = true;
            }
            else
            {
                ssc_sbm_interface(SBM_USE_NORMAL_SPEED, 0);
                a2dp_audio_cc_scalable_send_sbm_status();
                cc_sbm_mutex_unlock(cc_sbm_mutex_id);
                return false;
            }
        }
        else
        {
            ssc_sbm_interface(SBM_USE_NORMAL_SPEED, 0);
            a2dp_audio_cc_scalable_send_sbm_status();
            cc_sbm_mutex_unlock(cc_sbm_mutex_id);
            return false;
        }

        CC_DECODE_LOG_I("SBM start updating.");
        CC_DECODE_LOG_I("SBM: expected seq %d current seq %d",
            cc_sbm_operation_env.sequenceNumToApplyNewSpeed, currentSeqNum);

        cc_sbm_operation_env.isToProcess = false;

        a2dp_audio_cc_scalable_send_sbm_env();
    }
    else
    {
        ssc_sbm_interface(SBM_USE_NORMAL_SPEED, 0);
        a2dp_audio_cc_scalable_send_sbm_status();
    }
    cc_sbm_mutex_unlock(cc_sbm_mutex_id);

    return isNeedToRetrigger;
}

static void a2dp_audio_cc_scalable_covert_to_24bit_buf(int32_t * out, int32_t * in, int size)
{
    memcpy((uint8_t *)out, (uint8_t *)in, sizeof(int32_t)*size);
}

static void a2dp_audio_cc_scalable_covert_to_24bit_buf_HQ(int32_t *out, uint8_t *in, int size)
{
    for(int i=0; i< 2*size; i++){
        out[i] = (int32_t)in[3*i] + (((int32_t)in[3*i+1])<<8) + (((int32_t)in[3*i+2])<<16);
        out[i] = (int32_t)(out[i]<<8);
        out[i] = out[i]>>8;
    }
}

static bool a2dp_audio_cc_scalable_is_valid_frame(uint8_t *inputData)
{
    // Add more condition here
    if ((0xFF != inputData[0]) || (0xE0 != (inputData[1] & 0xF0)))
    {
        CC_DECODE_LOG_W("scalable_decode:invalid a2dp frame,sync words not right");
        return false;
    }
    return true;
}

static bool a2dp_audio_cc_scalable_decode_frame(a2dp_decoder_cc_media_data_t* pEncodedPacket,
    a2dp_decoder_cc_media_data_t* pPcmFrame)
{
    int output_samples = 0;
#if defined(A2DP_SCALABLE_UHQ_SUPPORT)
    //unsigned char uhq_syncword;
#endif

    if (!cc_scalableDec_handle) {
        CC_DECODE_LOG_E("scalable_decode not ready");
        return false;
    }

    bool isNeedToRetrigger = a2dp_audio_cc_scalable_pre_decoding_handler(pEncodedPacket->pkt_seq_nb);
    if (isNeedToRetrigger)
    {
        CC_DECODE_LOG_E("scalable_decode retrigger");
        return false;
    }

    if ((!pEncodedPacket->isPLC) &&
        (!a2dp_audio_cc_scalable_is_valid_frame(pEncodedPacket->data))) {
        pEncodedPacket->isPLC = true;
    }

    /* decode one SSC frame */
#if defined(A2DP_SCALABLE_UHQ_SUPPORT)
    // uhq_syncword = (pEncodedPacket->data[3])&(0x1F);  // take 5 bit to get bitrate info.
    // if(uhq_syncword == 0x00 || uhq_syncword == 0x06 || uhq_syncword == 0x03) // 291kbps (0x00), 154kbps(0x06), 584kbps(0x03)
    // {
	//     TRACE(0,"UHQ uhq_syncword %x, bit size = %d seq %d",uhq_syncword,pEncodedPacket->data_len, pEncodedPacket->pkt_seq_nb);
    //     TRACE(0,"data[0] = %x,data[1] = %x,data[2] = %x,data[3] = %x",pEncodedPacket->data[0],pEncodedPacket->data[1],pEncodedPacket->data[2],pEncodedPacket->data[3]);
    // }
#endif

    output_samples = ssc_decode(cc_scalableDec_handle, &pEncodedPacket->data[0],
    cc_pcm_buff, CC_SCALABLE_FRAME_SIZE, pEncodedPacket->isPLC,
    a2dp_audio_cc_scalable_decoder_config.stream_config.num_channels);

    if(sbm_output_size != output_samples || pEncodedPacket->isPLC == true)
    {
        CC_DECODE_LOG_W("[SSC] sbm_output_size = %d, output_samples = %d",sbm_output_size, output_samples);
        sbm_output_size = output_samples;
    }

    if (0 == output_samples)
    {
        a2dp_audio_cc_scalable_decoder_reinit();
        CC_DECODE_LOG_W("scalable_decode reint codec");
        return false;
    }

    if (!cc_24_bitdepth) {
        a2dp_audio_cc_scalable_covert_to_24bit_buf((int32_t *)(pPcmFrame->data), (int32_t *)cc_pcm_buff, output_samples);
        pPcmFrame->data_len = output_samples * 4;
    } else {
        a2dp_audio_cc_scalable_covert_to_24bit_buf_HQ((int32_t *)(pPcmFrame->data), cc_pcm_buff, output_samples);
        pPcmFrame->data_len = output_samples * 4 * 2;
    }

    return true;
}

void audio_audio_cc_scalable_get_sync_custom_data(uint8_t* custom_data)
{
    cc_sbm_mutex_lock(cc_sbm_mutex_id);
    memcpy(custom_data, (uint8_t *)&cc_sbm_operation_env, sizeof(cc_sbm_operation_env));
    cc_sbm_mutex_unlock(cc_sbm_mutex_id);
}

void audio_audio_cc_scalable_push_sync_custom_data(uint8_t* custom_data)
{
    cc_sbm_mutex_lock(cc_sbm_mutex_id);
    memcpy((uint8_t *)&cc_sbm_operation_env, custom_data, sizeof(cc_sbm_operation_env));
    cc_sbm_mutex_unlock(cc_sbm_mutex_id);
    CC_DECODE_LOG_I("receive bth sbm env %d, %d, %d, %d, %d",
                cc_sbm_operation_env.isToProcess,
                cc_sbm_operation_env.sbmOperationToDo,
                cc_sbm_operation_env.chunkOffset,
                cc_sbm_operation_env.sequenceNumToApplyNewSpeed,
                cc_sbm_operation_env.isSequenceNumToApplyRollBack);
}
#endif
