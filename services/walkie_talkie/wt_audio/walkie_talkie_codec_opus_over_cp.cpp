/**
 *
 * @copyright Copyright (c) 2015-2022 BES Technic.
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
 */
#ifdef WT_CODEC_CP
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "app_utils.h"
#include "plat_types.h"
#include "app_utils.h"
#include "app_audio.h"
#include "walkie_talkie_utils.h"
#include "walkie_talkie_dbg.h"
#include "app_overlay.h"
#include "walkie_talkie_codec_opus_over_cp.h"
#include "walkie_talkie_codec_over_cp.h"
#include "audio_dump.h"
#include "bt_drv_interface.h"
#include "opus_types.h"
#include "opus.h"
#include "opus_memory.h"

#ifdef WT_MOCK_AUDIO
#include "factory_section.h"
#include "walkie_talkie_mock_audio_data.h"
#endif


typedef struct
{
    uint32_t start_time_in_ms;
    uint32_t total_time_in_us;
    bool codec_started;
    uint32_t codec_mips;
} wt_codec_time_info_t;

uint32_t _frameSamples = 0;
uint32_t _encoded_frame_size = 0;

//#define DUMP_UPLOAD_ENCODE_DATA        1
//#define DUMP_DECODE_DATA               1

#ifdef WT_MOCK_AUDIO
const WT_AUD_MOCK_SRC_T* mock_audio_src;
uint32_t audio_data_offset = 0;
#endif

//static bool wt_audio_opus_init_done = false;
static uint8_t *_wt_codec_globle_pool = NULL;

static void wt_audio_opus_cp_decoder_buf_init(void* dec_ctx)
{
    LOG_I("%s %d", __func__, __LINE__);
}

static void wt_audio_opus_cp_decoder_buf_deinit(void* dec_ctx)
{
    LOG_I("%s %d", __func__, __LINE__);
}

static void wt_audio_opus_cp_decoder_init(void** dec_hd,void* stream_info)
{
    LOG_I("%s", __func__);
    wt_audio_opus_start_cp_process();

    if (!_wt_codec_globle_pool) {
        syspool_get_buff(&_wt_codec_globle_pool, 300 * 1024);
        opus_rt_system_heap_init((void*)_wt_codec_globle_pool, 300 * 1024);
    }

    APP_WT_AUDIO_STREAM_INFO_T* audio_stream_info = (APP_WT_AUDIO_STREAM_INFO_T*)stream_info;
    int err;
    uint32_t _scratch_buff_size = 0;
    if (audio_stream_info->sample_rate == 8000) {
        _scratch_buff_size = 1024*4;
    } else if (audio_stream_info->sample_rate == 16000) {
        _scratch_buff_size = 1024*8;
    } else {
       _scratch_buff_size = 1024*30;
    }

    *dec_hd = opus_decoder_create(audio_stream_info->sample_rate, audio_stream_info->num_channels, _scratch_buff_size, &err);
	ASSERT(err == OPUS_OK, "Cannot create decoder: %s\n", opus_strerror(err));
    LOG_I("%s dec handle = %p,end", __func__,*dec_hd);

    wt_audio_decode_cp_init(*dec_hd, stream_info, (void*)&opus_decode);
}

static void wt_audio_opus_cp_decoder_deinit(void** dec_hd)
{
    LOG_I("%s,dec_hdl = %p", __func__,*dec_hd);
    opus_decoder_destroy(*(OpusDecoder**)dec_hd);
    wt_audio_opus_stop_cp_process();
    *dec_hd = NULL;
}

static bool wt_audio_opus_cp_decode(
    void* dec_hd, uint8_t* inbuf, uint16_t input_len, void* output, uint16_t output_len, bool isPLC)
{
    int osize = 0;
    if (dec_hd == NULL)
    {
        return false;
    }

    osize = wt_audio_codec_decode_over_cp(WT_CODEC_CP_PROCESSING_TYPE_DECODE, (uint32_t)&opus_decode, dec_hd, inbuf, input_len, output, (int32_t)output_len, isPLC);

    LOG_I("%s, osize = %d", __func__, osize);
    return true;
}

// static void wt_audio_codec_opus_over_cp_reg_heap()
// {
//     if (!wt_audio_opus_init_done)
//     {
//         //uint8_t *_smf_globle_pool = NULL;
//         //syspool_get_buff(&_smf_globle_pool, 598 * 1024);
//         //smf_register_globle_pool_with_buffer(_smf_globle_pool, 598 * 1024);
//         wt_audio_opus_init_done = true;
//     }
// }

static void wt_audio_opus_cp_encoder_buf_init(void** out_buf, uint16_t out_size)
{
#if 1
    uint8_t *buff = 0;
    app_audio_mempool_get_buff(&buff, sizeof(out_buff_t));
    *out_buf = buff;

    app_audio_mempool_get_buff(&buff, out_size);
    out_buff_t* temp = (out_buff_t*)*out_buf;
    temp->buff = buff;
    memset(temp->buff, 0, out_size);
    temp->size = out_size;
#endif
    LOG_I("%s, %d", __func__, __LINE__);
}

static uint32_t toOpusFrameDuration(uint32_t v)
{
    switch (v) {
    case 0u: return OPUS_FRAMESIZE_ARG;
    case 25u:return OPUS_FRAMESIZE_2_5_MS;
    case 50u:return OPUS_FRAMESIZE_5_MS;
    case 100u:return OPUS_FRAMESIZE_10_MS;
    case 200u:return OPUS_FRAMESIZE_20_MS;
    case 400u:return OPUS_FRAMESIZE_40_MS;
    case 600u:return OPUS_FRAMESIZE_60_MS;
    case 800u:return OPUS_FRAMESIZE_80_MS;
    case 1000u:return OPUS_FRAMESIZE_100_MS;
    case 1200u:return OPUS_FRAMESIZE_120_MS;
    default:
        LOG_I("unsupport:%ddms", v);
        return 0;
    }
}


static void wt_audio_opus_cp_encoder_init(void** enc_hdl,APP_WT_AUDIO_STREAM_INFO_T* enc_info)
{
    LOG_I("enc_info->sample_rate = %d", enc_info->sample_rate);
    LOG_I("enc_info->num_channels = %d", enc_info->num_channels);
    LOG_I("enc_info->bits_depth = %d", enc_info->bits_depth);
    LOG_I("enc_info->frame_ms = %d", (uint32_t)enc_info->frame_ms*10);
    LOG_I("enc_info->frame_bitrate = %d", enc_info->frame_bitrate);
    LOG_I("enc_info->encoded_frame_size = %d", enc_info->encoded_frame_size);

    wt_audio_opus_start_cp_process();
    if (!_wt_codec_globle_pool) {
        syspool_get_buff(&_wt_codec_globle_pool, 300 * 1024);
        opus_rt_system_heap_init((void*)_wt_codec_globle_pool, 300 * 1024);
    }

    APP_WT_AUDIO_STREAM_INFO_T* audio_stream_info = (APP_WT_AUDIO_STREAM_INFO_T*)enc_info;
    uint32_t _scratch_buff_size = 0;

    int err = 0;
    if(audio_stream_info->sample_rate == 8000) {
        _scratch_buff_size = 1024*16;
    } else {
        _scratch_buff_size = 1024*30;
    }
    *enc_hdl = opus_encoder_create(audio_stream_info->sample_rate
        , audio_stream_info->num_channels
        , OPUS_APPLICATION_VOIP
        , _scratch_buff_size
        , &err
    );
    ASSERT(err == OPUS_OK, "Cannot create encoder: %s\n", opus_strerror(err));

    opus_int32 skip = 0;
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_BITRATE(audio_stream_info->frame_bitrate));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_BANDWIDTH(OPUS_AUTO));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_VBR(0));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_VBR_CONSTRAINT(0));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_COMPLEXITY(0));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_INBAND_FEC(0));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_FORCE_CHANNELS(OPUS_AUTO));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_DTX(0));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_PACKET_LOSS_PERC(0));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_GET_LOOKAHEAD(&skip));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_LSB_DEPTH(audio_stream_info->bits_depth));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_FORCE_CHANNELS(audio_stream_info->num_channels));
    opus_encoder_ctl(*(OpusEncoder**)enc_hdl, OPUS_SET_EXPERT_FRAME_DURATION(toOpusFrameDuration((uint32_t)audio_stream_info->frame_ms*10)));

    _frameSamples = (long long)audio_stream_info->sample_rate * (uint32_t)enc_info->frame_ms * 10 / 10000;
    _encoded_frame_size = enc_info->encoded_frame_size;

#ifdef DUMP_UPLOAD_ENCODE_DATA
    audio_dump_init(160, enc_info->bits_depth/8, 1);
#endif

#ifdef WT_MOCK_AUDIO
    uint8_t* local_ble_addr = factory_section_get_ble_address();
    mock_audio_src = wt_mock_audio_get_audio_src(local_ble_addr);
    ASSERT(mock_audio_src,"can't get mock audio source!");
#endif
    wt_audio_encode_cp_init(*enc_hdl, enc_info, (void*)&opus_encode);
    LOG_I("%s handle = %p,end", __func__,*enc_hdl);
}

static void wt_audio_opus_cp_encoder_deinit(void** enc_hdl)
{
    opus_encoder_destroy(*(OpusEncoder**)enc_hdl);
    wt_audio_opus_stop_cp_process();
    *enc_hdl = NULL;
}

static uint8_t wt_audio_opus_cp_encode(
    void* enc_hdl, uint8_t* input,uint16_t length,void *output, WT_AUDIO_SEND_DATA_CB send_data_cb, int vad_res)
{
    int osize = 0;
    out_buff_t* out_buff = (out_buff_t*)output;
    LOG_I("%s, %p, %d", __func__, out_buff->buff, out_buff->size);

    osize = wt_audio_codec_encode_over_cp(WT_CODEC_CP_PROCESSING_TYPE_ENCODE, (uint32_t)&opus_encode, enc_hdl, input, _frameSamples*2, out_buff->buff, _encoded_frame_size);
    if(osize == 0)
    {
        vad_res = 0;
    }
    else if(vad_res == WT_VAD_DEFAULT_OPEN)
    {
        vad_res = 1;
    }

    if (send_data_cb && osize)
    {
        out_buff->size = osize;
        send_data_cb((uint8_t*)out_buff->buff, out_buff->size);
    }
    if (vad_res != 0)
    {
        return WT_ENCODE_SUCCESS;
    }
    else
    {
        return WT_ENCODE_INVAILD_DATA;
    }
}

static void wt_audio_opus_cp_encoder_buf_deinit(void* enc_ctx)
{
    LOG_I("%s",__func__);
}

static const WT_AUDIO_DECODER_FUNC_LIST_T wt_opus_cp_decoder_func_list =
{
    .init_buf        = wt_audio_opus_cp_decoder_buf_init,
    .init            = wt_audio_opus_cp_decoder_init,
    .deinit          = wt_audio_opus_cp_decoder_deinit,
    .decode          = wt_audio_opus_cp_decode,
    .deinit_buf      = wt_audio_opus_cp_decoder_buf_deinit,
};

static const WT_AUDIO_ENCODER_FUNC_LIST_T wt_opus_cp_encoder_func_list =
{
    .init_buf        = wt_audio_opus_cp_encoder_buf_init,
    .init            = wt_audio_opus_cp_encoder_init,
    .deinit          = wt_audio_opus_cp_encoder_deinit,
    .encode          = wt_audio_opus_cp_encode,
    .deinit_buf      = wt_audio_opus_cp_encoder_buf_deinit,
};

const WT_AUDIO_DECODER_FUNC_LIST_T* wt_audio_codec_opus_cp_decoder_funcs()
{
    return &wt_opus_cp_decoder_func_list;
}

const WT_AUDIO_ENCODER_FUNC_LIST_T* wt_audio_codec_opus_cp_encoder_funcs()
{
    return &wt_opus_cp_encoder_func_list;
}
#endif