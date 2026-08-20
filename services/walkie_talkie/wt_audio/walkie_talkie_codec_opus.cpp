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

#if 1//WT_CODEC_CP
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
#include "smf_codec_opus.h"
#include "smf_opus_defines.h"
#include "smf_debug.h"
#include "SmfFCC.h"
#include "walkie_talkie_codec_opus.h"
#include "audio_dump.h"
#include "bt_drv_interface.h"

#ifdef WT_MOCK_AUDIO
#include "factory_section.h"
#include "walkie_talkie_mock_audio_data.h"
#endif

//#define DUMP_UPLOAD_ENCODE_DATA        1
//#define DUMP_DECODE_DATA             1
#ifdef WT_MOCK_AUDIO
const WT_AUD_MOCK_SRC_T* mock_audio_src;
uint32_t audio_data_offset = 0;
#endif

static bool wt_audio_opus_init_done = false;

static void wt_audio_opus_decoder_buf_init(void* dec_ctx)
{
}

static void wt_audio_opus_decoder_buf_deinit(void* dec_ctx)
{

}

static void wt_audio_opus_decoder_init(void** dec_hd,void* stream_info)
{
    LOG_I("%s", __func__);
    APP_WT_AUDIO_STREAM_INFO_T* audio_stream_info = (APP_WT_AUDIO_STREAM_INFO_T*)stream_info;

    smf_init();
    //unsigned char* data;
    //app_audio_mempool_get_buff(&data, 60*1024);
    //smf_register_globle_pool_with_buffer(data, 60*1024);
	smf_opus_decoder_register();
    void* hd = smf_create_decoder("opus");
    static smf_opus_dec_open_param_t param;
    param.media.codec = smf::fcc64("opus");
    param.media.audio.channels =  audio_stream_info->num_channels;
    param.media.audio.sample_rate = audio_stream_info->sample_rate;
    param.media.audio.sample_bits = audio_stream_info->bits_depth;
    param.media.audio.sample_width = 2;
    param.media.frame_dms = (uint32_t)audio_stream_info->frame_ms *10;    //600 means 60ms

    if (!smf_open(hd, &param))
    {
        smf_print_error(hd);
        ASSERT(0,"smf decoder init:smf_open error");
        return;
    }
    *dec_hd = hd;
    LOG_I("%s dec handle = %p,end", __func__,*dec_hd);
}

static void wt_audio_opus_decoder_deinit(void** dec_hd)
{
    LOG_I("%s,dec_hdl = %p", __func__,*dec_hd);
    smf_close(*dec_hd);
    smf_destroy(*dec_hd);
    *dec_hd = NULL;
    //smf_uninit();
}

static bool wt_audio_opus_decode(
    void* dec_hd, uint8_t* inbuf, uint16_t input_len, void* output, uint16_t output_len, bool isPLC)
{
    if (dec_hd == NULL)
    {
        return false;
    }

    bool ret;
    smf_frame_t out_frm;

    smf_frame_t i_frm;
    memset(&i_frm, 0, sizeof(smf_frame_t));
    i_frm.buff = inbuf;
    i_frm.max = input_len;
    i_frm.size = input_len;
    i_frm.offset = 0;
    i_frm.flags = isPLC;
    out_frm.offset = 0;
    out_frm.size = 0;
    out_frm.buff = output;
    out_frm.max = output_len;
    //dbgTestPDL(i_frm.size);
    //dbgTestDump(i_frm.buff, i_frm.size);
    //uint32_t pre_ticks = btdrv_syn_get_curr_ticks();
    // dbgTestPPL(dec_hd);
    ret = smf_decode(dec_hd, &i_frm, &out_frm);
    //LOG_I("W-T-Codec:decode result:%d,input:%d,out:%d",ret, input_len,out_frm.size);
    if (!ret)
    {
        LOG_W("W-T-Codec: decode opus error");
        return false;
    }

    if(out_frm.size == 0) //if output.size == 0,didn't need to playback this frame
    {
        return false;
    }

#ifdef DUMP_INPUT_ENCODE_DATA
    for(int ch = 0; ch < 1; ch++)
    {
        audio_dump_clear_up();
        audio_dump_add_channel_data(0, out_frm.buff, out_frm.size);
        audio_dump_run();
    }
#endif
    return ret;
}

static void wt_audio_codec_opus_reg_heap()
{
    if (!wt_audio_opus_init_done)
    {
#if defined(CHIP_BEST1502X)
        uint8_t *_smf_globle_pool = NULL;
        syspool_get_buff(&_smf_globle_pool, 598 * 1024);
        smf_register_globle_pool_with_buffer(_smf_globle_pool, 598 * 1024);
#endif
        wt_audio_opus_init_done = true;
    }
}

static void wt_audio_opus_encoder_buf_init(void** out_buf, uint16_t out_size)
{
    LOG_I("%s start", __func__);
    uint8_t *buff = 0;
    app_audio_mempool_get_buff(&buff, sizeof(smf_frame_t));
    *out_buf = buff;

    app_audio_mempool_get_buff(&buff, out_size);
    smf_frame_t* temp = (smf_frame_t*)*out_buf;
    temp->buff = buff;
    memset(temp->buff, 0, out_size);
    temp->max = out_size;

    wt_audio_codec_opus_reg_heap();
}

static void wt_audio_opus_encoder_init(void** enc_hdl,APP_WT_AUDIO_STREAM_INFO_T* enc_info)
{
    LOG_I("%s", __func__);
    smf_init();

    smf_opus_encoder_register();
    void* hd = smf_create_encoder("opus");
    returnIfErrC0(!hd);
    static smf_opus_enc_open_param_t param;
    param.media.codec = smf::fcc64("opus");
    param.application = OPUS_APPLICATION_VOIP;
    param.complexity = 0;
    param.lsb_depth = 16;
    param.vad_mode = enc_info->vad_mode;
    param.media.bitrate = enc_info->frame_bitrate;
    param.media.audio.channels = enc_info->num_channels;
    param.media.audio.sample_rate = enc_info->sample_rate;
    param.media.frame_dms = (uint32_t)enc_info->frame_ms *10 ;    //600 means 60ms
    param.media.audio.sample_bits = enc_info->bits_depth;
    param.media.audio.sample_width = 2;
    if (!smf_open(hd, &param))
    {
        smf_print_error(hd);
        return;
    }
#ifdef DUMP_UPLOAD_ENCODE_DATA
    audio_dump_init(160, enc_info->bits_depth/8, 1);
#endif

#ifdef WT_MOCK_AUDIO
    uint8_t* local_ble_addr = factory_section_get_ble_address();
    mock_audio_src = wt_mock_audio_get_audio_src(local_ble_addr);
    ASSERT(mock_audio_src,"can't get mock audio source!");
#endif
    *enc_hdl = hd;
    LOG_I("%s handle = %p,end", __func__,*enc_hdl);
}

static void wt_audio_opus_encoder_deinit(void** enc_hdl)
{
    LOG_I("%s,enc_hdl = %p", __func__,*enc_hdl);
    smf_close(*enc_hdl);
    smf_destroy(*enc_hdl);
    *enc_hdl = NULL;
    //smf_uninit();
    dbgTestPXL("opus encode close.");
}

static uint8_t wt_audio_opus_encode(
    void* enc_hdl, uint8_t* input,uint16_t length,void *output, WT_AUDIO_SEND_DATA_CB send_data_cb, int vad_res)
{
    bool ret;
    smf_frame_t *out_frm = (smf_frame_t*)output;
    smf_frame_t i_frm;
    memset(&i_frm, 0, sizeof(smf_frame_t));
    i_frm.buff = input;
    i_frm.max = length;
    i_frm.size = length;
    i_frm.offset = 0;
    i_frm.flags = 0;
    out_frm->size = 0;
    out_frm->offset = 0;
    if(i_frm.size != 0)
    {
        ret = smf_encode(enc_hdl, &i_frm, out_frm);
    }
    else
    {
        ret = true;
    }
    //LOG_I("W-T-Codec:encode result:%d,input:%d,out:%d enc_hdl %p",ret, length, out_frm->size, enc_hdl);
    if(vad_res == WT_VAD_DEFAULT_OPEN)
    {
        vad_res = out_frm->size == 0 ? 0 : 1;
    }
    if(ret)
    {
#if WT_MOCK_AUDIO
        if ((audio_data_offset + 83) > mock_audio_src->data_len)
        {
            audio_data_offset = 0;
        }
        out_frm->size = 83;
        memcpy((uint8_t*)out_frm->buff,(uint8_t*)(mock_audio_src->audio_buf + audio_data_offset),out_frm->size);
        audio_data_offset += out_frm->size;
#endif
        if (send_data_cb)
        {
            send_data_cb((uint8_t*)out_frm->buff, out_frm->size);
        }

        // dbgTestPDL(out_frm->size);
        // dbgTestDump(out_frm->buff, out_frm->size);
    }
    else
    {
        dbgTestPXL("wt_audio_opus_encode smf_encode error");
    }
#ifdef DUMP_UPLOAD_ENCODE_DATA
    if (ret)
    {
        for (int ch = 0; ch < 1; ch++)
        {
            audio_dump_clear_up();
            LOG_I("encode size = %u",out_frm->size);
            audio_dump_add_channel_data(0, out_frm->buff, out_frm->size);
            audio_dump_run();
        }
    }
#endif

    if (ret && (vad_res != 0))
    {
        return WT_ENCODE_SUCCESS;
    }

    if (ret && (vad_res == 0))
    {
        return WT_ENCODE_INVAILD_DATA;
    }

    return WT_ENCODE_DATA_FAIL;
}

static void wt_audio_opus_encoder_buf_deinit(void* enc_ctx)
{
    wt_audio_opus_init_done = false;
    LOG_I("%s",__func__);
}

static const WT_AUDIO_DECODER_FUNC_LIST_T wt_opus_decoder_func_list =
{
    .init_buf        = wt_audio_opus_decoder_buf_init,
    .init            = wt_audio_opus_decoder_init,
    .deinit          = wt_audio_opus_decoder_deinit,
    .decode          = wt_audio_opus_decode,
    .deinit_buf      = wt_audio_opus_decoder_buf_deinit,
};

static const WT_AUDIO_ENCODER_FUNC_LIST_T wt_opus_encoder_func_list =
{
    .init_buf        = wt_audio_opus_encoder_buf_init,
    .init            = wt_audio_opus_encoder_init,
    .deinit          = wt_audio_opus_encoder_deinit,
    .encode          = wt_audio_opus_encode,
    .deinit_buf      = wt_audio_opus_encoder_buf_deinit,
};

const WT_AUDIO_DECODER_FUNC_LIST_T* wt_audio_codec_opus_decoder_funcs()
{
    return &wt_opus_decoder_func_list;
}

const WT_AUDIO_ENCODER_FUNC_LIST_T* wt_audio_codec_opus_encoder_funcs()
{
    return &wt_opus_encoder_func_list;
}
#endif

