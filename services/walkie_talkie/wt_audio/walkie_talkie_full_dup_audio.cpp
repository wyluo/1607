/**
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
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "app_audio.h"

#include "app_bt_stream.h"
#include "walkie_talkie_dbg.h"
#include "app_bt_media_manager.h"
#include "walkie_talkie_utils.h"
#include "walkie_talkie_full_dup_audio.h"
#include "walkie_talkie_audio.h"
#include "walkie_talkie_config.h"
#include "walkie_talkie_decoder.h"
#include "walkie_talkie_ble_gap.h"
#include "walkie_talkie_trans_audio_buff.h"

typedef struct
{
    wt_stream_buff_list_t* list_key;
    wt_media_data_t*       data;
} Actv_audio_track_map_t;

osMutexDef(wt_encoder_buffer_mutex);

static list_t* audio_tracks_list = NULL;
static osMutexId audio_tracks_mutext_id = NULL;
osMutexDef(audio_tracks_mutex);

static walkie_audio_playbackinfo_t print_playbackinfo[WALKIE_DEVICE_MAX];
static uint8_t playbackinfo_count = 0;

bool wt_audio_full_dup_contains_audio_track(uint8_t playback_id)
{
    list_node_t *node = NULL;
    wt_stream_buff_list_t *list_iter = NULL;

    if (playback_id == 0xFF)
    {
        return false;
    }

    for (node = list_begin(audio_tracks_list); node != list_end(audio_tracks_list); node = list_next(node))
    {
        list_iter = (wt_stream_buff_list_t*)list_node_data(node);
        if (list_iter->playback_id == playback_id)
        {
            return true;
        }
    }

    return false;
}

void wt_audio_full_dup_close_all_track()
{
    list_node_t *node = NULL;
    wt_stream_buff_list_t *list_iter = NULL;
    Audio_device_t device;

    for (node = list_begin(audio_tracks_list); node != list_end(audio_tracks_list); node = list_next(node))
    {
        list_iter = (wt_stream_buff_list_t*)list_node_data(node);
        LOG_I("w-T-FD-AUD:d(%d) clear all playback", list_iter->playback_id);
        device.audio_device.device_type = AUDIO_TYPE_WALKIE_TALKIE;
        device.audio_device.device_id = list_iter->playback_id;
        audio_player_playback_stop(AUDIO_STREAM_W_T, &device);
    }
}

static void wt_audio_full_dup_add_audio_track(wt_stream_buff_list_t *pcm_data_list)
{
    osMutexWait(audio_tracks_mutext_id, osWaitForever);
    if (!pcm_data_list->start_receive)
    {
        pcm_data_list->start_receive = true;
    }
    bool result = list_append(audio_tracks_list, (void*)pcm_data_list);
    osMutexRelease(audio_tracks_mutext_id);
    LOG_I("W-T-FD-AUD:d(%d) add into audio track list len:%d,result = %d",
          pcm_data_list->playback_id,list_length(audio_tracks_list),result);
}

static void wt_audio_full_dup_remove_audio_track(wt_stream_buff_list_t *pcm_data_lis)
{
    osMutexWait(audio_tracks_mutext_id, osWaitForever);
    bool result = list_remove(audio_tracks_list, (void*)pcm_data_lis);
    osMutexRelease(audio_tracks_mutext_id);
    LOG_I("W-T-FD-AUD: remove d(%d) out of audio track list,len = %d,result:%d",
          pcm_data_lis->playback_id,list_length(audio_tracks_list),result);
}

void wt_audio_full_dup_capture_start(WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env)
{
}

void wt_audio_full_dup_capture_stop(WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env)
{
    wt_list_clear(&p_stream_env->capture_buff_list);
}

void wt_audio_full_dup_playback_init(uint8_t playback_id,WT_AUD_PLAYBACK_STREAM_ENV_T *p_stream_env)
{
    LOG_I("W-T-FD-AUD:d(%d) full_dup_playback_init",playback_id);
    p_stream_env->playback_dec_info[playback_id].last_playback_seq_num = 0;
    p_stream_env->playback_dec_info[playback_id].excepted_playback_seq_num = 0;
    p_stream_env->playback_dec_info[playback_id].already_playback_num = 0;
    p_stream_env->decoder_func_list->init(
        &p_stream_env->playback_dec_info[playback_id].decoder_handle,&p_stream_env->playback_stream_info);
}

bool wt_audio_full_dup_playback_deinit(uint8_t playback_id,WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env)
{
    LOG_I("W-T-FD-AUD:d(%d)full_dup_playback_deinit ",playback_id);
    size_t audio_track_len = list_length(audio_tracks_list);
    p_stream_env->playback_dec_info[playback_id].playback_encode_data_list.start_receive = false;
    p_stream_env->playback_dec_info[playback_id].playback_encode_data_list.last_seq_num = 0;
    // Move free list & decoder resource to decoder thread
    wt_decoder_notify_decode_pkg((void*)p_stream_env,SAFE_FREE_DECODER_RES_MSG,playback_id);

    if (audio_track_len == 1)
    {
        return true;
    }
    else
    {
        return false;
    }
}

static void wt_audio_full_dup_buf_init(
    WT_AUD_CAPTURE_STREAM_ENV_T* p_cap_stream_env, WT_AUD_PLAYBACK_STREAM_ENV_T *p_pb_stream_env)
{
    LOG_I("W-T-FD-AUD:full_dup_buf_init,reverse size = %u",APP_AUDIO_BUFFER_SIZE);
    uint32_t audio_cache_heap_size;
    uint8_t* heap_buf_start_addr = NULL;
    p_cap_stream_env->capture_info.dma_buf_ptr = NULL;
    p_pb_stream_env->playback_stream_info.dma_buf_ptr = NULL;

    syspool_init_specific_size(APP_AUDIO_BUFFER_SIZE);
    uint8_t each_list_malloc_size = p_pb_stream_env->playback_stream_info.encoded_frame_size + sizeof(wt_media_data_t) + 3 * 4 + 4;
    ///
    audio_cache_heap_size =
       (MAX_ENCODE_CACHE_SIZE * each_list_malloc_size +
       + p_cap_stream_env->capture_info.dma_chunk_size *MAX_PCM_CACHE_SIZE) * (WALKIE_DEVICE_MAX - 1) + 2*1024;/*add 2k to for redundance*/

#ifdef WT_ROUTE_ENABLE
    audio_cache_heap_size += (MAX_TRANS_CACHE_SIZE * each_list_malloc_size)*(WALKIE_DEVICE_MAX - 1);
#endif

    app_audio_mempool_get_buff(&heap_buf_start_addr,audio_cache_heap_size);
    wt_stream_heap_init(heap_buf_start_addr, audio_cache_heap_size);

    // capture
    app_audio_mempool_get_buff(
        &(p_cap_stream_env->capture_info.dma_buf_ptr),
        p_cap_stream_env->capture_info.dma_chunk_size * CAPTURE_CHANNEL_NUM * CAPTURE_PINGPANG_CNT);

    p_cap_stream_env->encoder_func_list->init_buf(&p_cap_stream_env->encoder_frame,p_cap_stream_env->capture_info.dma_chunk_size);

    // playback
    app_audio_mempool_get_buff(&p_pb_stream_env->playback_stream_info.dma_buf_ptr,
                               p_pb_stream_env->playback_stream_info.dma_chunk_size * CAPTURE_PINGPANG_CNT);

    //
    wt_list_new(&p_cap_stream_env->capture_buff_list,
                (osMutex(wt_encoder_buffer_mutex)),
                wt_stream_data_free,
                wt_stream_heap_cmalloc,
                wt_stream_heap_free);

    for (uint32_t i= 0; i < WALKIE_DEVICE_MAX; i++)
    {
        wt_list_new(&p_pb_stream_env->playback_dec_info[i].playback_encode_data_list,
                    (&p_pb_stream_env->playback_dec_info[i].encode_buf_mutex),
                    wt_stream_data_free,
                    wt_stream_heap_cmalloc,
                    wt_stream_heap_free);
        p_pb_stream_env->playback_dec_info[i].playback_encode_data_list.last_pkt_path_dpth = 0;

        wt_list_new(&p_pb_stream_env->playback_dec_info[i].playback_pcm_data_list,
                    (&p_pb_stream_env->playback_dec_info[i].decode_buf_mutex),
                    wt_stream_data_free,
                    wt_stream_heap_cmalloc,
                    wt_stream_heap_free);
        p_pb_stream_env->playback_dec_info[i].playback_encode_data_list.playback_id = i;
        p_pb_stream_env->playback_dec_info[i].decoder_handle = NULL;
        p_pb_stream_env->playback_dec_info[i].playback_pcm_data_list.playback_id = i;
        p_pb_stream_env->playback_dec_info[i].playback_encode_data_list.start_receive = false;
        p_pb_stream_env->playback_dec_info[i].playback_encode_data_list.last_seq_num = 0;
        p_pb_stream_env->playback_dec_info[i].last_playback_seq_num = 0;
        p_pb_stream_env->playback_dec_info[i].excepted_playback_seq_num = 0;
        p_pb_stream_env->playback_dec_info[i].already_playback_num = 0;
    }

#ifdef WT_ROUTE_ENABLE
    walkie_trans_buf_init();
#endif

    p_pb_stream_env->decoder_func_list->init_buf(p_pb_stream_env);
    LOG_D("W-T-FD_AUD:%s end 0x%x", __func__, audio_cache_heap_size);
}

void wt_audio_full_dup_deinit(WT_AUD_CAPTURE_STREAM_ENV_T* p_cap_stream_env, WT_AUD_PLAYBACK_STREAM_ENV_T *p_pb_stream_env)
{
    LOG_I("W-T-FD_AUD:%s start", __func__);
    if (p_cap_stream_env->capture_buff_list.list != NULL)/*capture didn't start will lead to assert*/
    {
        wt_list_free(&p_cap_stream_env->capture_buff_list);
    }
    for (uint32_t i= 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if (p_pb_stream_env->playback_dec_info[i].playback_encode_data_list.list != NULL)
        {
            wt_list_free(&p_pb_stream_env->playback_dec_info[i].playback_encode_data_list);
        }
        if (p_pb_stream_env->playback_dec_info[i].playback_pcm_data_list.list != NULL)
        {
            wt_list_free(&p_pb_stream_env->playback_dec_info[i].playback_pcm_data_list);
        }
        p_pb_stream_env->decoder_func_list->deinit(&p_pb_stream_env->playback_dec_info[i].decoder_handle);
        p_pb_stream_env->playback_dec_info[i].decoder_handle = NULL;
        p_pb_stream_env->playback_dec_info[i].playback_pcm_data_list.playback_id = i;
        p_pb_stream_env->playback_dec_info[i].playback_encode_data_list.start_receive = false;
        p_pb_stream_env->playback_dec_info[i].playback_encode_data_list.last_seq_num = 0;
        p_pb_stream_env->playback_dec_info[i].playback_encode_data_list.last_pkt_path_dpth = 0;
        p_pb_stream_env->playback_dec_info[i].last_playback_seq_num = 0;
        p_pb_stream_env->playback_dec_info[i].excepted_playback_seq_num = 0;
        p_pb_stream_env->playback_dec_info[i].already_playback_num = 0;
        osMutexDelete(&p_pb_stream_env->playback_dec_info[i].encode_buf_mutex);
        osMutexDelete(&p_pb_stream_env->playback_dec_info[i].decode_buf_mutex);
    }
    if (p_cap_stream_env->encoder_handle)
    {
        p_cap_stream_env->encoder_func_list->deinit(&p_cap_stream_env->encoder_handle);
    }

    list_free(audio_tracks_list);
    /// Free buffer
    p_pb_stream_env->decoder_func_list->deinit_buf(p_pb_stream_env);

    p_cap_stream_env->encoder_func_list->deinit_buf(p_cap_stream_env);

    syspool_init();
    LOG_I("W-T-FD_AUD:%s end", __func__);
}

void wt_audio_full_dup_buf_reinit(
    WT_AUD_CAPTURE_STREAM_ENV_T* p_cap_stream_env, WT_AUD_PLAYBACK_STREAM_ENV_T *p_pb_stream_env)
{
    wt_audio_full_dup_deinit(p_cap_stream_env,p_pb_stream_env);
    wt_audio_full_dup_init(p_cap_stream_env,p_pb_stream_env);
}

void wt_audio_full_dup_init(
    WT_AUD_CAPTURE_STREAM_ENV_T* p_cap_stream_env, WT_AUD_PLAYBACK_STREAM_ENV_T *p_pb_stream_env)
{
    wt_audio_full_dup_buf_init(p_cap_stream_env,p_pb_stream_env);

    audio_tracks_list = list_new(NULL, NULL, NULL);
    if (audio_tracks_mutext_id == NULL)
    {
        audio_tracks_mutext_id = osMutexCreate((osMutex(audio_tracks_mutex)));
    }

#if (defined(WT_ROUTE_ENABLE) && defined(WT_AUDIO_MIXED))
    walkie_trans_audio_init(&p_cap_stream_env->capture_info);
#endif
}

static wt_stream_buff_list_t* wt_audio_full_dup_get_audio_data_list(
            WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env,uint8_t data_lst_type,uint8_t playback_id)
{
    WT_AUD_PLAYBACK_DEC_INFO_T *pb_dec_info = &p_stream_env->playback_dec_info[playback_id];
    wt_stream_buff_list_t* data_list = NULL;

    if (ENCODE_DATA_LIST == data_lst_type)
    {
        data_list = &pb_dec_info->playback_encode_data_list;
    }
    else
    {
        data_list = &pb_dec_info->playback_pcm_data_list;
    }

    /*
     * Device ID direct mapping array
    */
    if (data_list->playback_id == 0xFF)
    {
        data_list->playback_id = playback_id;
        LOG_W("W-T-FD-AUD:make new data list type = %d,playback_id:%d ", data_lst_type, playback_id);
        return data_list;
    }
    else
    {
        return data_list;
    }
}

void wt_audio_full_dup_safe_clear_data_list(
    WT_AUD_PLAYBACK_STREAM_ENV_T* stream_ctx,uint8_t playback_id)
{
    wt_stream_buff_list_t* enc_list = wt_audio_full_dup_get_audio_data_list(stream_ctx,ENCODE_DATA_LIST,playback_id);
    wt_stream_buff_list_t* pcm_data_list = wt_audio_full_dup_get_audio_data_list(stream_ctx,PCM_DATA_LIST,playback_id);
    enc_list->start_receive = false;
    enc_list->last_seq_num = 0;
    wt_list_clear(enc_list);
    wt_audio_full_dup_remove_audio_track(&stream_ctx->playback_dec_info[playback_id].playback_pcm_data_list);
    wt_list_clear(pcm_data_list);
    LOG_D("W-T-FD_AUD:%s end", __func__);
}

#ifdef WT_AUDIO_PLC_ENABLE
static uint8_t plc_in[AUDIO_DEFAULT_FRAMESIZE] = {0};
void wt_audio_full_dup_plc_packet(WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env,
                                      wt_stream_buff_list_t *pcm_data_list, const uint8_t playback_id)
{
    bool ret = false;
    wt_media_data_t* pcm_data = NULL;
    list_node_t *list_node = NULL;
    uint32_t pcm_data_len = p_stream_env->playback_stream_info.dma_chunk_size;

    if (wt_list_length(pcm_data_list) >= MAX_PCM_CACHE_SIZE)
    {
        LOG_W("W-T-FD-AUD: plc pcm list full,list_len:%d,remove first", wt_list_length(pcm_data_list));
        list_node = wt_list_begin(pcm_data_list);
        wt_list_remove(pcm_data_list, list_node->data);
    }

    pcm_data = (wt_media_data_t *)wt_stream_data_frame_malloc(pcm_data_len);
    pcm_data->data_len = pcm_data_len;
    ret = p_stream_env->decoder_func_list->decode(p_stream_env->playback_dec_info[playback_id].decoder_handle,
                    plc_in, p_stream_env->playback_stream_info.encoded_frame_size, pcm_data->data,pcm_data->data_len, true);
    if (ret)
    {
        //LOG_W("W-T-FD-AUD: PLC PKT, input_data_len = %d!!", p_stream_env->playback_stream_info.encoded_frame_size);
        wt_list_append(pcm_data_list, pcm_data);
    }
    else
    {
        wt_stream_data_free(pcm_data);
    }
}
#endif

void wt_audio_full_dup_decode_data(WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_ctx,uint8_t playback_id)
{
    wt_stream_buff_list_t *encoded_data_list = NULL;
    wt_stream_buff_list_t *pcm_data_list = NULL;
    uint32_t pcm_data_len = p_stream_ctx->playback_stream_info.dma_chunk_size;
    POSSIBLY_UNUSED bool ret = false;
    list_node_t *list_node = NULL;
    WT_AUD_PLAYBACK_DEC_INFO_T *playback_info;

    encoded_data_list = wt_audio_full_dup_get_audio_data_list(p_stream_ctx,ENCODE_DATA_LIST,playback_id);
    // prepare pcm buffer list
    pcm_data_list = wt_audio_full_dup_get_audio_data_list(p_stream_ctx,PCM_DATA_LIST,playback_id);

    wt_media_data_t* pcm_data = NULL;
    uint8_t encode_data_num = wt_list_length(encoded_data_list);
    playback_info = &p_stream_ctx->playback_dec_info[playback_id];
    if (encode_data_num == 0)
    {
#ifdef WT_AUDIO_PLC_ENABLE
        //LOG_W("W-T-FD-AUD:pb d(%d) buf empty start plc, excpet_sn=%d", playback_id, playback_info->excepted_playback_seq_num);
        wt_audio_full_dup_plc_packet(p_stream_ctx, pcm_data_list, playback_id);
#endif
        if (playbackinfo_count < WALKIE_DEVICE_MAX)
        {
            print_playbackinfo[playbackinfo_count].playback_id = playback_id; /*use to printf playbackinfo instead of trace*/
            print_playbackinfo[playbackinfo_count].encode_data_list_len = encode_data_num;
            print_playbackinfo[playbackinfo_count].frame_sn = 0;
            print_playbackinfo[playbackinfo_count].excepted_playback_seq_num = playback_info->excepted_playback_seq_num;
            playbackinfo_count ++;
        }
        //LOG_I("W-T-FD-AUD:recv list empty,update playback seq num playback_id=%d",playback_id);
        playback_info->last_playback_seq_num = playback_info->excepted_playback_seq_num;
        playback_info->excepted_playback_seq_num = playback_info->last_playback_seq_num + 1;
        return;
    }

    list_node = wt_list_begin(encoded_data_list);
    wt_media_data_t* pkt_frame = (wt_media_data_t *)list_node->data;
    if (playbackinfo_count < WALKIE_DEVICE_MAX)
    {
        print_playbackinfo[playbackinfo_count].playback_id = playback_id;
        print_playbackinfo[playbackinfo_count].encode_data_list_len = encode_data_num;
        print_playbackinfo[playbackinfo_count].frame_sn = pkt_frame->frame_sn;
        print_playbackinfo[playbackinfo_count].excepted_playback_seq_num = playback_info->excepted_playback_seq_num;
        playbackinfo_count ++;
    }
    //LOG_I("W-T-FD-AUD:pd(%d),c=%u,ls=%d,eq=%d,buff len=%d",
        //playback_id,  pkt_frame->frame_sn, playback_info->last_playback_seq_num, playback_info->excepted_playback_seq_num,encode_data_num);
    //LOG_I("W-T-FD-AUD:playback d(%d),buffer data count:%d", playback_id, encode_data_num);

    uint16_t one_frame_length = pkt_frame->data_len;
    // check playback seq num.
    if (pkt_frame->frame_sn > playback_info->excepted_playback_seq_num)
    {
#ifdef WT_AUDIO_PLC_ENABLE
        wt_audio_full_dup_plc_packet(p_stream_ctx, pcm_data_list, playback_id);
#endif
        //LOG_W("W-T-FD-AUD:pb d(%d) pkt lost/mute %d,latest sn = %d",
           // playback_id, playback_info->excepted_playback_seq_num, pkt_frame->frame_sn);
        playback_info->last_playback_seq_num = playback_info->excepted_playback_seq_num;
        playback_info->excepted_playback_seq_num = playback_info->last_playback_seq_num + 1;
        return;
    }
    else if (pkt_frame->frame_sn < playback_info->excepted_playback_seq_num)
    {
        // maybe reversal
        LOG_W("W-T-FD-AUD:playback d(%d) curr pkt %d < expected seq num = %d",
               playback_id, pkt_frame->frame_sn, playback_info->excepted_playback_seq_num);
        playback_info->last_playback_seq_num = playback_info->excepted_playback_seq_num;
        playback_info->excepted_playback_seq_num = playback_info->last_playback_seq_num + 1;
        return;
    }

    playback_info->last_playback_seq_num = pkt_frame->frame_sn;
    playback_info->excepted_playback_seq_num = pkt_frame->frame_sn + 1;
    pcm_data = (wt_media_data_t *)wt_stream_data_frame_malloc(pcm_data_len);
    pcm_data->data_len = pcm_data_len;
    if (wt_list_length(pcm_data_list) >= MAX_PCM_CACHE_SIZE)
    {
        LOG_W("W-T-FD-AUD:playback d(%d) pcm lst full,list_len:%d,rmv first",
                        pcm_data_list->playback_id, wt_list_length(pcm_data_list));
        list_node = wt_list_begin(pcm_data_list);
        wt_list_remove(pcm_data_list, list_node->data);
    }


#if defined(CHIP_BEST1502X)
    uint32_t lock = int_lock();
#endif
    ret = p_stream_ctx->decoder_func_list->decode(p_stream_ctx->playback_dec_info[playback_id].decoder_handle,
                       pkt_frame->data, one_frame_length, pcm_data->data, pcm_data_len, false);
#if defined(CHIP_BEST1502X)
    int_unlock(lock);
#endif

#if (defined(WT_ROUTE_ENABLE)&&defined(WT_AUDIO_MIXED))
    memcpy(&pcm_data->route_header,
        &p_stream_ctx->playback_dec_info[playback_id].last_frame_header,sizeof(wt_media_route_header_t));
    memcpy(&p_stream_ctx->playback_dec_info[playback_id].last_frame_header,
        &pkt_frame->route_header,sizeof(wt_media_route_header_t));
    p_stream_ctx->playback_dec_info[playback_id].last_frame_len = pkt_frame->data_len;
#endif

    if (ret)
    {
        wt_list_append(pcm_data_list, pcm_data);
        if (!wt_audio_full_dup_contains_audio_track(playback_id))
        {
            wt_audio_full_dup_add_audio_track(&p_stream_ctx->playback_dec_info[playback_id].playback_pcm_data_list);
        }
    }
    else
    {
        wt_stream_data_free((void*)pcm_data);
    }

    playback_info->already_playback_num ++;
    //LOG_I("W-T-FD-AUD:playback d(%d) dec pkt sn:%d end", playback_id, pkt_frame->frame_sn);
    wt_list_remove(encoded_data_list, list_node->data);
}

static void wt_audio_full_dup_set_playback_initial_seq(
        WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env, uint16_t frame_sn, uint8_t playback_id, uint8_t first_frame_ft)
{
    uint8_t first_rt = (first_frame_ft > p_stream_env->playback_stream_info.flush_timeout) ? 1 : first_frame_ft;
    /// set first playback seq num.
    if (p_stream_env->playback_state >= WT_PLAYBACK_STREAMING_TRIGGERED)
    {
        p_stream_env->playback_dec_info[playback_id].last_playback_seq_num =
                frame_sn - (p_stream_env->playback_stream_info.flush_timeout - first_rt) - 1;
        p_stream_env->playback_dec_info[playback_id].excepted_playback_seq_num =
                        p_stream_env->playback_dec_info[playback_id].last_playback_seq_num;
    }
    else
    {
        p_stream_env->playback_dec_info[playback_id].last_playback_seq_num = frame_sn;
        p_stream_env->playback_dec_info[playback_id].excepted_playback_seq_num =
                        p_stream_env->playback_dec_info[playback_id].last_playback_seq_num;
    }
    LOG_I("W-T-FD-Audio:playback id(%d) recv audio sn:%d, set first sn:%d,first_ft=%d",
        playback_id, frame_sn, p_stream_env->playback_dec_info[playback_id].last_playback_seq_num, first_frame_ft);
}

POSSIBLY_UNUSED static void wt_audio_full_dup_print_recv_data_list(wt_stream_buff_list_t *data_list)
{

   LOG_D("print recv list:");
   list_t *list = data_list->list;
   osMutexWait((osMutexId)data_list->mutex, osWaitForever);
   for (list_node_t *list_node = list_begin(list);
        list_node !=  list_end(list); list_node = list_next(list_node))
   {
        wt_media_data_t *p_trans_data = (wt_media_data_t*)list_node->data;
        if (p_trans_data)
        {
            LOG_I("print list id = %d, audio sn %d, audio data len = %d",
                data_list->playback_id, p_trans_data->frame_sn, p_trans_data->data_len);
        }
   }
   osMutexRelease((osMutexId)data_list->mutex);
}

static void wt_audio_full_dup_new_data(uint8_t playback_id, wt_media_data_t** store_data, walkie_audio_frame_t *frame_data)
{
    /// Receive package statistics
    LOG_I("store d(%d) recv sn:%d,frame_len:%d ", playback_id, frame_data->frame_sn,frame_data->frame_length);
    *store_data = (wt_media_data_t *)wt_stream_data_frame_malloc(frame_data->frame_length);
    (*store_data)->data_len = frame_data->frame_length;
    memcpy((*store_data)->data, frame_data->frame_data, frame_data->frame_length);
    (*store_data)->frame_sn           = frame_data->frame_sn;
}

static void wt_audio_full_dup_store_packet(wt_stream_buff_list_t *data_list, walkie_audio_frame_t *frame_data ,
                                                       WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env, uint8_t first_frame_ft)
{
    wt_media_data_t *p_store_data = NULL;
    if (wt_list_length(data_list) == 0)
    {
        wt_audio_full_dup_new_data(data_list->playback_id, &p_store_data, frame_data);
        wt_list_append(data_list, p_store_data);
        return;
    }

    osMutexWait((osMutexId)data_list->mutex, osWaitForever);
    list_node_t* node = list_begin(data_list->list);
    wt_media_data_t *node_data = (wt_media_data_t*)list_node_data(node);

    if ((node_data->frame_sn > frame_data->frame_sn)
       && (node_data->frame_sn - frame_data->frame_sn > p_stream_env->playback_stream_info.flush_timeout + 1))
    {
        // drop sn 0 when received sn is 65534,65535,0 to advoid overflow */
        LOG_W("store packet to late list sn = %d, recv sn:%d ,playback_id=%d,list_len=%d",
               node_data->frame_sn, frame_data->frame_sn,data_list->playback_id,list_length(data_list->list));
        osMutexRelease((osMutexId)data_list->mutex);
        if (((node_data->frame_sn - frame_data->frame_sn) < 0xFFFF - p_stream_env->playback_stream_info.flush_timeout)
           && (node_data->frame_sn - frame_data->frame_sn) > 50)
        {
            wt_audio_full_dup_set_playback_initial_seq(p_stream_env, frame_data->frame_sn, data_list->playback_id, first_frame_ft);
            wt_list_clear(data_list);
        }
        return;
    }

    while ( node != NULL && node_data->frame_sn < frame_data->frame_sn)
    {
        node = list_next(node);
        if (node != NULL)
        {
            node_data = (wt_media_data_t*)list_node_data(node);
        }
    }

    if (node == NULL)
    {
        wt_audio_full_dup_new_data(data_list->playback_id, &p_store_data, frame_data);
        wt_list_append(data_list, p_store_data);
    }
    else if (node_data->frame_sn < frame_data->frame_sn)
    {
        wt_audio_full_dup_new_data(data_list->playback_id, &p_store_data, frame_data);
        list_insert_after(data_list->list, node, p_store_data);
    }
    else if (node_data->frame_sn > frame_data->frame_sn)
    {
        wt_audio_full_dup_new_data(data_list->playback_id, &p_store_data, frame_data);
        list_prepend(data_list->list, p_store_data);
    }

    osMutexRelease((osMutexId)data_list->mutex);
}

void wt_audio_full_dup_on_received_packet(WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env, void *data)
{
    wt_stream_buff_list_t *encode_data_list = NULL;

    walkie_audio_data_t *audio_data = (walkie_audio_data_t *)data;
    uint8_t device_id = audio_data->playback_id;
    uint8_t *buffer = audio_data->data;
    uint8_t offset  = 0;
    uint16_t length = audio_data->frame_len;
    walkie_audio_frame_t* p_frame = (walkie_audio_frame_t *)(buffer);
    encode_data_list = wt_audio_full_dup_get_audio_data_list(p_stream_env,ENCODE_DATA_LIST,device_id);
    if (wt_list_length(encode_data_list) >= MAX_ENCODE_CACHE_SIZE)
    {
        LOG_W("W-T-FD-AUD:d(%d) recv list full,len:%d data_len:%d,sn = %d",
            device_id, wt_list_length(encode_data_list), length, audio_data->audio_sn);
        wt_audio_full_dup_set_playback_initial_seq(p_stream_env, p_frame->frame_sn, audio_data->playback_id, audio_data->first_frame_rt);
        wt_list_clear(encode_data_list);
    }
    // set the excepted playback seq num.
    if (!encode_data_list->start_receive)
    {
        /// set first playback seq num.
        LOG_I("W-T-FD-Audio:playback id(%d) recv first pkt", audio_data->playback_id);
        wt_audio_full_dup_set_playback_initial_seq(p_stream_env, p_frame->frame_sn, audio_data->playback_id, audio_data->first_frame_rt);
        encode_data_list->start_receive = true;
    }

#ifdef WT_ROUTE_ENABLE
    if ((encode_data_list->start_receive)&&
       (encode_data_list->last_pkt_path_dpth != audio_data->hop))
    {
        LOG_I("W-T-FD-Audio:playback id(%d) route changed, update seq num", audio_data->playback_id);
        wt_audio_full_dup_set_playback_initial_seq(p_stream_env, p_frame->frame_sn, audio_data->playback_id, audio_data->first_frame_rt);
        wt_list_clear(encode_data_list);
    }
    encode_data_list->last_pkt_path_dpth = audio_data->hop;
#else
    encode_data_list->last_pkt_path_dpth = 0;
#endif

    uint16_t one_frame_length = p_stream_env->playback_stream_info.encoded_frame_size;
    walkie_audio_frame_t* frame_data = NULL;

    do
    {
        frame_data =  (walkie_audio_frame_t *)(buffer + offset);
        // LOG_I("d(%d) recv data sn = %d, len = %d", device_id, frame_data->frame_sn,frame_data->frame_length);
        if (frame_data->frame_length != one_frame_length)
        {
            LOG_W("bad data err,device id = %d,sn:%d len:%d", device_id, frame_data->frame_sn,frame_data->frame_length);
            return;
        }
        else
        {
            wt_audio_full_dup_store_packet(encode_data_list,frame_data,p_stream_env,audio_data->first_frame_rt);
        }
        offset += sizeof(walkie_audio_frame_t) + frame_data->frame_length;
    } while(offset < audio_data->frame_len);
}

bool wt_audio_full_dup_get_playback_data(WT_AUD_PLAYBACK_STREAM_ENV_T *p_stream_env,uint8_t* outbuf)
{
    wt_media_data_t *pcm_frame_data = NULL;
    wt_stream_buff_list_t *list_iter = NULL;
    int32_t mix_pcm_data = 0;
    int16_t* mix_data_buf = (int16_t*)outbuf;
    list_node_t *node = NULL;
    Actv_audio_track_map_t all_actv_tracks_pcm[WALKIE_DEVICE_MAX] = {NULL,};
    uint8_t actv_track_count = 0;
    //uint32_t local_timestamp_us;
    POSSIBLY_UNUSED bool ret;
    uint32_t sample_cnt = p_stream_env->playback_stream_info.dma_chunk_size >> 1;

    //sample_cnt = sample_cnt / p_stream_env->playback_stream_info.num_channels;
    //local_timestamp_us = TICKS_TO_US(hal_sys_timer_get());
    //LOG_D("W-T-FD-AUD: get_playback_data sample cnt = %d,playback audio track count = %d",
    //      sample_cnt,list_length(audio_tracks_list));
    osMutexWait(audio_tracks_mutext_id, osWaitForever);
    /// pick each link pcm data
    for (node = list_begin(audio_tracks_list); node != list_end(audio_tracks_list); node = list_next(node))
    {
        list_iter = (wt_stream_buff_list_t*)list_node_data(node);
        list_iter->node = wt_list_begin(list_iter);
        if (list_iter->node == NULL)
        {
            continue;
        }

        pcm_frame_data = (wt_media_data_t*)wt_list_node(list_iter);
        all_actv_tracks_pcm[actv_track_count].list_key = list_iter;
        all_actv_tracks_pcm[actv_track_count].data = pcm_frame_data;
        actv_track_count += 1;
    }

    /// mix data
    for (uint32_t offset = 0; offset < sample_cnt; offset++)
    {
        mix_pcm_data = 0;
        for (uint32 i = 0; i < actv_track_count; i++)
        {
            pcm_frame_data = all_actv_tracks_pcm[i].data;
            if (offset < pcm_frame_data->data_len >> 1)
            {
                mix_pcm_data += *((int16_t*)pcm_frame_data->data + offset);
            }
        }
        if (mix_pcm_data >  INT16_MAX)
        {
            mix_pcm_data = INT16_MAX;
        }
        else if( mix_pcm_data < INT16_MIN)
        {
            mix_pcm_data = INT16_MIN;
        }

        mix_data_buf[offset] = (int16_t)mix_pcm_data;
    }

    // remove packet from cache list
    for (uint32 i = 0; i < actv_track_count; i++)
    {
        ret = wt_list_remove(all_actv_tracks_pcm[i].list_key,(void*)all_actv_tracks_pcm[i].data);
        //LOG_I("W-T-FD-AUD:d(%d) pcm cache list len left = %d,result = %d",
        //    all_actv_tracks_pcm[i].list_key->device_id,wt_list_length(all_actv_tracks_pcm[i].list_key),ret);
    }

    osMutexRelease(audio_tracks_mutext_id);
    LOG_I("W-T-FD-AUD: dump playbakc info data");
    DUMP8("%02x ", print_playbackinfo, playbackinfo_count*sizeof(walkie_audio_playbackinfo_t));
    playbackinfo_count = 0;
    return true;
}

