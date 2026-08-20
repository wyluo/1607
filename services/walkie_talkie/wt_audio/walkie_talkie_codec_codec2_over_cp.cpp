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
#include "walkie_talkie_codec_codec2_over_cp.h"
#include "walkie_talkie_codec_over_cp.h"
#include "audio_dump.h"
#include "bt_drv_interface.h"
#include "codec2.h"
//codec2 frame druration: 20ms

#define OUTPUT_MAX     (320)

//#define DUMP_UPLOAD_ENCODE_DATA        1
//#define DUMP_DECODE_DATA             1
static heap_handle_t codec2_heap = NULL;
static uint8_t *codec2_globle_pool = NULL;
static uint8_t instance_num = 0;
static void* _share_buff = 0;
static void wt_audio_codec2_cp_decoder_buf_init(void* dec_ctx)
{
}

static void wt_audio_codec2_cp_decoder_buf_deinit(void* dec_ctx)
{
}

static void wt_audio_codec2_cp_decoder_init(void** dec_hd,void* stream_info)
{
    //
    //LOG_I("%s, %d", __func__, __LINE__);
	wt_audio_codec2_start_cp_process();
    if (codec2_heap == NULL) {
        syspool_get_buff(&codec2_globle_pool, 300 * 1024);
        codec2_heap = heap_register(codec2_globle_pool, 300 * 1024);
    }
    if (_share_buff == 0) {
        int share_buff_size = codec2_codec_share_size();
        _share_buff = heap_malloc(codec2_heap, share_buff_size);
        LOG_I("%s, _share_buff_size:%d", __func__, share_buff_size);
    }

	int decode_hd_size = codec2_codec_get_decode_size();
	void* hd = heap_malloc(codec2_heap, decode_hd_size);
    if (!hd) {
        LOG_E("Err:%s, hd malloc fail", __func__);
    }
    LOG_I("%s, decode_hd_size:%d", __func__, decode_hd_size);
	struct CODEC2* codec2 = codec2_create_decode(hd, 0, _share_buff);
    instance_num++;
    *dec_hd = codec2;
	codec2_bytes_per_frame(codec2);
    //LOG_I("%s, %d, %d", __func__, __LINE__, inbytes);
	codec2_samples_per_frame(codec2);
    //LOG_I("%s, %d, %d", __func__, __LINE__, outsamples);
    wt_audio_decode_cp_init(*dec_hd, stream_info, (void*)&codec2_decode); //TODO
    return;
    //
}

static void wt_audio_codec2_cp_decoder_deinit(void** dec_hd)
{
    //LOG_I("%s,dec_hdl = %p", __func__,*dec_hd);
	wt_audio_codec2_stop_cp_process();
    wt_audio_decode_cp_deinit(*dec_hd);
    codec2_destroy(*(struct CODEC2**)dec_hd);
	heap_free(codec2_heap, *(struct CODEC2**)dec_hd);
	instance_num--;
	if(instance_num == 0){
		heap_free(codec2_heap, _share_buff);
        _share_buff = NULL;
	}
    *dec_hd = NULL;
}

static bool wt_audio_codec2_cp_decode(
    void* dec_hd,uint8_t* inbuf,uint16_t input_len,void* output, uint16_t output_len, bool isPLC)
{
    if (dec_hd == NULL)
    {
        return false;
    }
    //LOG_I("%s, %p, %d, %d", __func__, output, output_len, input_len);
    wt_audio_codec_decode_over_cp(WT_CODEC_CP_PROCESSING_TYPE_DECODE, (uint32_t)&codec2_decode, dec_hd, inbuf, input_len, output, (int32_t)output_len, isPLC);
    return true;
}


static void wt_audio_codec2_cp_encoder_buf_init(void** out_buf, uint16_t out_size)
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
    //LOG_I("%s, %d", __func__, __LINE__);
}

static void wt_audio_codec2_cp_encoder_init(void** enc_hdl,APP_WT_AUDIO_STREAM_INFO_T* enc_info)
{
    //LOG_I("%s", __func__);
    wt_audio_codec2_start_cp_process();
    if (codec2_heap == NULL) {
        syspool_get_buff(&codec2_globle_pool, 300 * 1024);
        codec2_heap = heap_register(codec2_globle_pool,300 * 1024);
    }

    if (_share_buff == 0) {
        int share_buff_size = codec2_codec_share_size();
        _share_buff = heap_malloc(codec2_heap, share_buff_size);
        LOG_I("%s, share_buff_size:%d", __func__, share_buff_size);
    }

	int encode_hd_size = codec2_codec_get_encode_size();
	void* hd = heap_malloc(codec2_heap, encode_hd_size);
    if (!hd) {
        LOG_E("Err:%s, hd malloc fail", __func__);
    }
    LOG_I("%s, encode_hd_size:%d", __func__, encode_hd_size);
	struct CODEC2* codec2 = codec2_create_encode(hd, 0, _share_buff); //todo

    instance_num++;
    *enc_hdl = codec2;
	int inbytes = codec2_bytes_per_frame(codec2);
    LOG_I("%s, %d, %d", __func__, __LINE__, inbytes);
	int outsamples = codec2_samples_per_frame(codec2);
    LOG_I("%s, %d, %d", __func__, __LINE__, outsamples);
    wt_audio_encode_cp_init(*enc_hdl, enc_info, (void*)&codec2_encode);

    //LOG_I("%s end", __func__);
}

static void wt_audio_codec2_cp_encoder_deinit(void** enc_hdl)
{
    //LOG_I("%s,enc_hdl = %p", __func__,*enc_hdl);
    wt_audio_codec2_stop_cp_process();
    wt_audio_encode_cp_deinit();
	codec2_destroy(*(struct CODEC2**)enc_hdl);
	heap_free(codec2_heap, *(struct CODEC2**)enc_hdl);
	instance_num--;
	if(instance_num == 0){
		heap_free(codec2_heap, _share_buff);
        _share_buff = NULL;
	}
    *enc_hdl = NULL;
}

static uint8_t wt_audio_codec2_cp_encode(
    void* enc_hdl, uint8_t* input,uint16_t length,void *output, WT_AUDIO_SEND_DATA_CB send_data_cb, int vad_res)
{
    int osize = 0;
    out_buff_t* out_buff = (out_buff_t*)output;
    //LOG_I("%s, %p, %d, %d", __func__, out_buff->buff, out_buff->size, length);

    osize = wt_audio_codec_encode_over_cp(WT_CODEC_CP_PROCESSING_TYPE_ENCODE, (uint32_t)&codec2_encode, enc_hdl, input, length, out_buff->buff, out_buff->size);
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

static void wt_audio_codec2_cp_encoder_buf_deinit(void* enc_ctx)
{
    LOG_I("%s",__func__);
}

static const WT_AUDIO_DECODER_FUNC_LIST_T wt_codec2_cp_decoder_func_list =
{
    .init_buf     = wt_audio_codec2_cp_decoder_buf_init,
    .init         = wt_audio_codec2_cp_decoder_init,
    .deinit       = wt_audio_codec2_cp_decoder_deinit,
    .decode       = wt_audio_codec2_cp_decode,
    .deinit_buf   = wt_audio_codec2_cp_decoder_buf_deinit,
};

static const WT_AUDIO_ENCODER_FUNC_LIST_T wt_codec2_cp_encoder_func_list =
{
    .init_buf     = wt_audio_codec2_cp_encoder_buf_init,
    .init         = wt_audio_codec2_cp_encoder_init,
    .deinit       = wt_audio_codec2_cp_encoder_deinit,
    .encode       = wt_audio_codec2_cp_encode,
    .deinit_buf   = wt_audio_codec2_cp_encoder_buf_deinit,
};


const WT_AUDIO_DECODER_FUNC_LIST_T* wt_audio_codec_codec2_cp_decoder_funcs()
{
    return &wt_codec2_cp_decoder_func_list;
}

const WT_AUDIO_ENCODER_FUNC_LIST_T* wt_audio_codec_codec2_cp_encoder_funcs()
{
    return &wt_codec2_cp_encoder_func_list;
}
#endif
