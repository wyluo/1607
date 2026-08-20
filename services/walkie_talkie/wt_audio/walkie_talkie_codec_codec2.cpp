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
#ifndef WT_CODEC_CP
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
#include "smf_codec_codec2.h"
#include "smf_debug.h"
#include "SmfFCC.h"
#include "walkie_talkie_codec_codec2.h"
#include "audio_dump.h"
#include "bt_drv_interface.h"

//codec2 frame druration: 20ms

#define OUTPUT_MAX     (320)

//#define DUMP_UPLOAD_ENCODE_DATA        1
//#define DUMP_DECODE_DATA             1

static bool wt_audio_codec2_init_done = false;

static void wt_audio_codec2_decoder_buf_init(void* dec_ctx)
{
}

static void wt_audio_codec2_decoder_buf_deinit(void* dec_ctx)
{

}

static void wt_audio_codec2_decoder_init(void** dec_hd,void* stream_info)
{
    LOG_I("%s", __func__);
    smf_init();
    smf_codec2_decoder_register();
    *dec_hd = smf_create_decoder("codec2");
    static smf_codec2_dec_open_param_t param;
    param.media.codec = smf::fcc64("codec2");
    param.media.audio.channels = 1;
    param.media.audio.sample_rate = 8000;
    param.media.audio.sample_bits = 16;
    param.media.audio.sample_width = 2;
    param.bitRateMode = CODEC2_BR_MODE_3200;
    if (!smf_open(*dec_hd, &param))
    {
        smf_print_error(*dec_hd);
        ASSERT(0,"smf decoder init:smf_open error");
        return;
    }
    LOG_I("%s dec handle = %p,end", __func__,*dec_hd);
}

static void wt_audio_codec2_decoder_deinit(void** dec_hd)
{
    LOG_I("%s,dec_hdl = %p", __func__,*dec_hd);
    smf_close(*dec_hd);
    smf_destroy(*dec_hd);
    *dec_hd = NULL;
    LOG_I("%s", __func__);
}

static bool wt_audio_codec2_decode(
    void* dec_hd,uint8_t* inbuf,uint16_t input_len,void* output, uint16_t output_len, bool isPLC)
{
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
    ret = smf_decode(dec_hd, &i_frm, &out_frm);
    if (!ret)
    {
        LOG_W("W-T-Codec: decode codec2 error");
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

static void wt_audio_codec_codec2_reg_heap()
{
    if (!wt_audio_codec2_init_done)
    {
#if defined(CHIP_BEST1502X)
        uint8_t *_smf_globle_pool = NULL;
        syspool_get_buff(&_smf_globle_pool, 598 * 1024);
        smf_register_globle_pool_with_buffer(_smf_globle_pool, 598 * 1024);
#endif
        wt_audio_codec2_init_done = true;
    }
}

static void wt_audio_codec2_encoder_buf_init(void** out_buf, uint16_t out_size)
{
    uint8_t *buff = 0;

    app_audio_mempool_get_buff(&buff, sizeof(smf_frame_t));
    *out_buf = buff;

    app_audio_mempool_get_buff(&buff, OUTPUT_MAX);
    smf_frame_t* temp = (smf_frame_t*)*out_buf;
    temp->buff = buff;
    memset(temp->buff, 0, OUTPUT_MAX);
    temp->max = OUTPUT_MAX;

    wt_audio_codec_codec2_reg_heap();
}

static void wt_audio_codec2_encoder_init(void** enc_hdl,APP_WT_AUDIO_STREAM_INFO_T* enc_info)
{
    LOG_I("%s", __func__);
    smf_init();
    //unsigned char* data;
    //app_audio_mempool_get_buff(&data, 60*1024);
    smf_codec2_encoder_register();
    *enc_hdl = smf_create_encoder("codec2");
    returnIfErrC0(!*enc_hdl);
    static smf_codec2_enc_open_param_t param;
    param.media.codec = smf::fcc64("codec2");
    param.vad_mode = enc_info->vad_mode;
    param.bitRateMode = CODEC2_BR_MODE_3200;
    param.media.bitrate = 3200;
    param.media.audio.channels = enc_info->num_channels;
    param.media.audio.sample_rate = enc_info->sample_rate;
    //param.media.frame_dms = (uint32_t)p_stream_ctx->capture_info.frame_ms;
    param.media.audio.sample_bits = enc_info->bits_depth;
    param.media.audio.sample_width = 2;
    if (!smf_open(*enc_hdl, &param))
    {
        smf_print_error(*enc_hdl);
        return;
    }
#ifdef DUMP_UPLOAD_ENCODE_DATA
    audio_dump_init(160, enc_info->bits_depth/8, 1);
#endif
    LOG_I("%s end", __func__);
}

static void wt_audio_codec2_encoder_deinit(void** enc_hdl)
{
    LOG_I("%s,enc_hdl = %p", __func__,*enc_hdl);
    smf_close(*enc_hdl);
    smf_destroy(*enc_hdl);
    *enc_hdl = NULL;
    //smf_uninit();
    dbgTestPXL("codec2 encode close.");
}

static uint8_t wt_audio_codec2_encode(void* enc_hdl, uint8_t* input,
            uint16_t length, void *output, WT_AUDIO_SEND_DATA_CB send_data_cb, int vad_res)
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
    //LOG_I("W-T-Codec:encode result:%d,input:%d,out:%d",ret, length,out_frm->size);
    if(vad_res == WT_VAD_DEFAULT_OPEN)
    {
        vad_res = out_frm->size == 0 ? 0 : 1;
    }
    if(ret)
    {
        send_data_cb((uint8_t*)out_frm->buff, out_frm->size);
        // dbgTestPDL(out_frm->size);
        // dbgTestDump(out_frm->buff, out_frm->size);
    }
    else
    {
        dbgTestPXL("wt_audio_codec2_encode smf_encode error");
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

static void wt_audio_codec2_encoder_buf_deinit(void* enc_ctx)
{
    wt_audio_codec2_init_done = false;
    LOG_I("%s",__func__);
}

static const WT_AUDIO_DECODER_FUNC_LIST_T wt_codec2_decoder_func_list =
{
    .init_buf     = wt_audio_codec2_decoder_buf_init,
    .init         = wt_audio_codec2_decoder_init,
    .deinit       = wt_audio_codec2_decoder_deinit,
    .decode       = wt_audio_codec2_decode,
    .deinit_buf   = wt_audio_codec2_decoder_buf_deinit,
};

static const WT_AUDIO_ENCODER_FUNC_LIST_T wt_codec2_encoder_func_list =
{
    .init_buf     = wt_audio_codec2_encoder_buf_init,
    .init         = wt_audio_codec2_encoder_init,
    .deinit       = wt_audio_codec2_encoder_deinit,
    .encode       = wt_audio_codec2_encode,
    .deinit_buf   = wt_audio_codec2_encoder_buf_deinit,
};

const WT_AUDIO_DECODER_FUNC_LIST_T* wt_audio_codec_codec2_decoder_funcs()
{
    return &wt_codec2_decoder_func_list;
}

const WT_AUDIO_ENCODER_FUNC_LIST_T* wt_audio_codec_codec2_encoder_funcs()
{
    return &wt_codec2_encoder_func_list;
}
#endif
