/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "heap_api.h"
#include "hal_trace.h"
#include "walkie_talkie_trans_audio_buff.h"
#include "app_audio.h"
#include "walkie_talkie_route.h"
#include "walkie_talkie.h"
#include "walkie_talkie_dbg.h"
#include "walkie_talkie_audio.h"
#include "walkie_talkie_codec_opus.h"
#include "walkie_talkie_codec_opus_over_cp.h"
#include <multi_heap.h>

#ifdef WT_ROUTE_ENABLE


typedef struct
{
    void*  hdl;
    void*  out_buf;

    const WT_AUDIO_ENCODER_FUNC_LIST_T* func;
}walkie_trans_encoder_info;

walkie_trans_encoder_info wt_trans_enc_info;

typedef struct
{
    /// decoder handler
    void*                     decoder_handle;
    /// Encode Data
    wt_stream_buff_list_t     trans_data_list;
    osMutexDef_t              trans_buf_mutex;
} WT_TRANS_BUFF_INFO_T;

WT_TRANS_BUFF_INFO_T trans_buffer[WALKIE_DEVICE_MAX];

void walkie_trans_buf_init()
{
    for (uint32_t i= 0; i < WALKIE_DEVICE_MAX; i++)
    {
        wt_list_new(&trans_buffer[i].trans_data_list,
                    (&trans_buffer[i].trans_buf_mutex),
                    wt_stream_data_free,
                    wt_stream_heap_cmalloc,
                    wt_stream_heap_free);
    }
}

POSSIBLY_UNUSED static void walkie_talkie_print_tran_list(wt_stream_buff_list_t* trans_list)
{
   list_t *list = trans_list->list;
   osMutexWait((osMutexId)trans_list->mutex, osWaitForever);
   LOG_I("print_tran_list playback id %d start, list_len=%d" , trans_list->playback_id,list_length(list));
   for (list_node_t *list_node = list_begin(list);
        list_node !=  list_end(list); list_node = list_next(list_node))
   {
        wt_media_data_t *p_trans_data = (wt_media_data_t*)list_node->data;
        if (p_trans_data)
        {
            LOG_I("print_tran_list playback id = %d, audio sn %d, audio data len = %d",
                p_trans_data->route_header.audio_src_id, p_trans_data->frame_sn, p_trans_data->data_len);
        }
   }
   osMutexRelease((osMutexId)trans_list->mutex);
}

/**
 ****************************************************************************************
 * @brief walkie_trans_data_header_fill
 *
 * @param[in] p_data                    
 * @param[in] data_len                  
 * @param[in] p_trans_data             
 * @return    0: fill data success
              1: route patch error,can't find correct patch,drop it
              2: means reach max MTU,won't transmit data and keep it to next send achor point
 ****************************************************************************************
 */
uint8_t walkie_trans_data_header_fill(
    uint8_t *p_data, uint16_t *data_len, wt_media_route_header_t *route_hdr, uint8_t frame_len ,uint8_t *frame_buff)
{
    uint8_t temp[WALKIE_DEVICE_MAX + 5] = {0};
    uint8_t ctrl = route_hdr->ctrl_header;
    uint8_t temp_count = 0;
    uint8_t tran_route_len_index = 0;
    temp[temp_count++] = ctrl;
    if (ctrl & WT_CTRL_GROUP_BIT)
    {
        temp[temp_count++] = (uint8_t)(route_hdr->group_id >> 8);
        temp[temp_count++] = (uint8_t)(route_hdr->group_id & 0xff);
#if (WALKIE_CTRL_DEBUG_ENABLE)
        TRACE(0, "W-T-R: trans send group id: %x",route_hdr->group_id);
#endif
    }
    if (ctrl & WT_CTRL_ROUTE_BIT)
    {
        uint16_t tran_list = route_hdr->route_dest;
        uint8_t tran_dest[WALKIE_DEVICE_MAX];
        uint8_t tran_src = route_hdr->audio_src_id;
        uint8_t tran_hop = route_hdr->hop;
        uint8_t tran_dest_len = 0;
        uint8_t tran_dest_id = 0;
        while (tran_list != 0)
        {
            if (tran_list & 0x01)
            {
                tran_dest[tran_dest_len++] = tran_dest_id;
            }
            tran_list >>= 1;
            ++tran_dest_id;
        }

        temp[temp_count] = walkie_route_get_path_by_address(
            temp + temp_count + 1, tran_hop, tran_src, tran_dest, tran_dest_len, true);
        tran_route_len_index = temp_count;
        if(temp[temp_count] == 1)
        {
            TRACE(0, "W-T-R: %s,src addr %d fail find route fail",__FUNCTION__, tran_src);
        }
        else
        {
#if (WALKIE_ROUTE_DEBUG_ENABLE)
            TRACE(0, "W-T-R: trans send local data route %d", tran_src);
            DUMP8("0x%02x ", &temp[temp_count + 1], temp[temp_count]);
            DUMP8("0x%02x ", tran_dest, tran_dest_len);
#endif
        }
        temp_count += temp[temp_count] + 1;
    }
    if (temp[tran_route_len_index] <= 1)
    {
        LOG_W("W-T-R:%s route header error",__func__);
        return 1; // can't get a route path,drop this data
    }
    if (*data_len + temp_count + frame_len < WALKIE_PER_ADV_DATA_MAX)
    {
        memcpy(p_data + *data_len, temp, temp_count);
        *data_len += temp_count;
        p_data[(*data_len)++]= frame_len;
        memcpy(p_data + *data_len, frame_buff, frame_len);
        *data_len += frame_len;
        return 0;
    }
    else
    {
        LOG_W("W-T-R:%s reach max pdu",__func__);
        return 2;
    }
}

uint8_t walkie_get_relay_playback_count()
{
    uint8_t playback_count = 0;

    for (uint8_t i= 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if (wt_list_length(&trans_buffer[i].trans_data_list))
        {
            playback_count += 1;
        }
    }

    return playback_count;
}

uint16_t walkie_trans_get_trans_data(uint8_t *p_data, uint16_t *data_len, uint8_t data_num_by_one_device)
{
    POSSIBLY_UNUSED uint8_t fill_result = 0;
    uint8_t offset = 0;
    uint8_t frame_buf[MAX_AUDIO_DATA_SIZE] = {0};
    uint32_t j = 0;
    list_node_t *list_node = NULL;
    wt_media_data_t *p_trans_data = NULL;
    walkie_audio_frame_t* p_frame = NULL;
    uint8_t trans_frame_length = 0;

    if (data_num_by_one_device == 0)
    {
        return 0;
    }

    for (uint8_t i= 0; i < WALKIE_DEVICE_MAX; i++)
    {
        offset = 0;
        j = 0;
        list_node = NULL;
        p_trans_data = NULL;
        memset(frame_buf, 0 , MAX_AUDIO_DATA_SIZE);

        osMutexWait((osMutexId)trans_buffer[i].trans_data_list.mutex, osWaitForever);
        list_t *list = trans_buffer[i].trans_data_list.list;
        if (list_is_empty(list))
        {
            osMutexRelease((osMutexId)trans_buffer[i].trans_data_list.mutex);
            continue;
        }
        list_node = list_begin(list);
        do
        {
            p_frame = (walkie_audio_frame_t *)(frame_buf + offset);
            p_trans_data = (wt_media_data_t*)list_node->data;
            memcpy(p_frame->frame_data, p_trans_data->data, p_trans_data->data_len);
            p_frame->frame_sn = p_trans_data->frame_sn;
            p_frame->frame_length = p_trans_data->data_len;
            offset += (p_trans_data->data_len + sizeof(walkie_audio_frame_t));
            //if (!(p_trans_data->frame_sn % 20))
            {
                LOG_I("idx = %d send seq = %d, len = %d , %d", j,p_trans_data->frame_sn,p_trans_data->data_len , offset);
            }
            ++j;
            list_node = list_next(list_node);
        } while((list_node != NULL) && j < data_num_by_one_device);
        list_node = list_begin(list);
        fill_result = walkie_trans_data_header_fill(p_data, data_len, &p_trans_data->route_header,offset,frame_buf);
        if (fill_result != 2)
        {
            list_remove(trans_buffer[i].trans_data_list.list, list_node->data);
            trans_frame_length += offset;
        }
        osMutexRelease((osMutexId)trans_buffer[i].trans_data_list.mutex);
    }

    return trans_frame_length;
}

static void walkie_trans_malloc_data(wt_media_data_t** store_data, wt_media_route_header_t *route_header, walkie_audio_frame_t *frame_data)
{
    *store_data = (wt_media_data_t *)wt_stream_data_frame_malloc(frame_data->frame_length);
    LOG_I("malloc trans data sn = %d, len = %d",frame_data->frame_sn,frame_data->frame_length);
    (*store_data)->data_len = frame_data->frame_length;
    memcpy((*store_data)->data, frame_data->frame_data, frame_data->frame_length);
    memcpy(&(*store_data)->route_header, route_header, sizeof(wt_media_route_header_t));
    (*store_data)->frame_sn           = frame_data->frame_sn;
}

void walkie_talkie_save_one_audio_data(uint8_t playback_id,
                    wt_media_route_header_t *route_header, walkie_audio_frame_t* frame)
{
    wt_stream_buff_list_t* trans_list = &trans_buffer[playback_id].trans_data_list;
    wt_media_data_t *new_data = NULL;
    
    osMutexWait((osMutexId)trans_list->mutex, osWaitForever);//mutex use too much time ,need a new way to avoid list change when save
    if (list_length(trans_list->list) == 0)
    {
        walkie_trans_malloc_data(&new_data, route_header, frame);
        list_append(trans_list->list, new_data);
        osMutexRelease((osMutexId)trans_list->mutex);
        return;
    }

    if (list_length(trans_list->list) >= MAX_TRANS_CACHE_SIZE)
    {
        list_node_t *list_node = list_begin(trans_list->list);
        LOG_I("W-T-DATA:trans lst full drop data 0x%02x ,sn=%d",
            ((wt_media_data_t *)(list_node->data))->route_header.audio_src_id,((wt_media_data_t *)(list_node->data))->frame_sn);
        list_remove(trans_list->list, list_node->data);
    }

    list_node_t* node = list_begin(trans_list->list);
    wt_media_data_t *node_data = (wt_media_data_t*)list_node_data(node);

    while ( node != NULL && node_data->frame_sn < frame->frame_sn)
    {
        node = list_next(node);
        if (node != NULL)
        {
            node_data = (wt_media_data_t*)list_node_data(node);
        }
    }

    if (node == NULL)
    {
        walkie_trans_malloc_data(&new_data, route_header, frame);
        list_append(trans_list->list, new_data);
    }
    else if (node_data->frame_sn < frame->frame_sn)
    {
        walkie_trans_malloc_data(&new_data, route_header, frame);
        list_insert_after(trans_list->list, node, new_data);
    }
    else if (node_data->frame_sn > frame->frame_sn)
    {
        walkie_trans_malloc_data(&new_data, route_header, frame);
        list_prepend(trans_list->list, new_data);
    }
    LOG_I("save trans data list_len=%d playback_id=%d",list_length(trans_list->list),playback_id);
    osMutexRelease((osMutexId)trans_list->mutex);
}

void wt_audio_forward_audio_data_on_receive( 
    uint8_t *p_data, uint16_t data_len, wt_media_route_header_t *route_header)
{
#ifdef WT_ROUTE_ENABLE
    if (p_data == NULL || data_len == 0)
    {
        return;
    }
    uint8_t offset = 0;
    walkie_audio_frame_t* frame_data = NULL;

    do
    {
         frame_data =  (walkie_audio_frame_t *)(p_data + offset);
         if ((frame_data->frame_length == 0) || ((frame_data->frame_length > MAX_AUDIO_FRAME_SIZE)))
         {
            LOG_I("data len error len=%d,sn=%d",frame_data->frame_length,frame_data->frame_sn);
            return;
         }
         walkie_talkie_save_one_audio_data(route_header->audio_src_id, route_header, frame_data);
         offset += sizeof(walkie_audio_frame_t) + frame_data->frame_length;
    } while(offset < data_len);
#endif
}

void walkie_trans_audio_init(APP_WT_AUDIO_STREAM_INFO_T* stream_info)
{
#ifdef WT_CODEC_CP
    wt_trans_enc_info.func = wt_audio_codec_opus_cp_encoder_funcs();
#else
    wt_trans_enc_info.func = wt_audio_codec_opus_encoder_funcs();
#endif
    wt_trans_enc_info.func->init_buf(&wt_trans_enc_info.out_buf,WALKIE_ENCODE_DATA_MAX_SIZE);
    wt_trans_enc_info.func->init(&wt_trans_enc_info.hdl, stream_info);
}

void walkie_trans_free_resource()
{
    for (uint32_t i= 0; i < WALKIE_DEVICE_MAX; i++)
    {
        wt_list_clear(&trans_buffer[i].trans_data_list);
    }
}

#endif
