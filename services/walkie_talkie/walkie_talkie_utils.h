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

#ifndef __WALKIE_TALKIE_UTILS_H__
#define __WALKIE_TALKIE_UTILS_H__
#include "list.h"
#include "cmsis_os.h"
#include "walkie_talkie_config.h"

/// ping-pang count, MUST be a constant value
#define CAPTURE_PINGPANG_CNT                    (2)

#ifndef WALKIE_DEVICE_MAX
#define WALKIE_DEVICE_MAX                       (10)
#endif

// TODO:
#define WT_LIST_HEAD_CACHE_BUF_SIZE            (4 * 1024)

#define WT_AUDIO_MEDIA_DATA_PACKET_NUM_LIMITER   (20)

#define OPUS_MAX_ENCODE_SIZE                     (100)


#define ENCODE_DATA_LIST                      (0)

#define PCM_DATA_LIST                         (1)

#define MAX_PCM_CACHE_SIZE                    (2)

#define MAX_ENCODE_CACHE_SIZE                 (15) //20ms pcm_ms cache 300ms frame

#define WT_ENCODE_SUCCESS                     (0)
#define WT_ENCODE_DATA_FAIL                   (1)
#define WT_ENCODE_INVAILD_DATA                (2)
#define WT_VAD_DEFAULT_OPEN                   (0xFF)
typedef enum
{
    APP_WT_STREAM_PLAYBACK = 0,
    APP_WT_STREAM_CAPTURE  = 1,

    APP_WT_STREAM_TYPE_MAX,
} APP_WT_STREAM_TYPE_E;

typedef enum
{
    WT_PLAYBACK_IDLE                = 0,
    WT_PLAYBACK_INITIALIZED         = 1,
    WT_PLAYBACK_START_TRIGGERING    = 2,
    WT_PLAYBACK_STREAMING_TRIGGERED = 3,
} WT_PLAYBACK_STATE_E;

typedef enum
{
    WT_CAPTURE_STREAM_IDLE                 = 0,
    WT_CAPTURE_STREAM_INITIALIZED          = 1,
    WT_CAPTURE_STREAM_START_TRIGGERING     = 2,
    WT_CAPTURE_STREAM_STREAMING_TRIGGERED  = 3,
} WT_CAPTURE_STREAM_STATE_E;

typedef enum
{
    VAD_OFF     = 0,
    VAD_MODE0   = 1,
    VAD_MODE1   = 2,
    VAD_MODE2   = 3,
    VAD_MODE3   = 4,
} VAD_MODE_E;

typedef struct
{
    uint32_t    sample_rate;
    uint8_t     num_channels;
    uint8_t     bits_depth;
    float       frame_ms;
    uint32_t    frame_bitrate;
    uint16_t    encoded_frame_size;
    VAD_MODE_E  vad_mode;

    uint8_t*    stored_dma_buf_ptr;
    uint8_t*    dma_buf_ptr;
    uint32_t    dma_chunk_size;
    uint32_t    dma_chunk_interval_us;
    uint16_t    max_cached_encoded_audio_count;
    uint32_t    playback_delay;
    uint8_t     burst_num;
    uint8_t     flush_timeout;
} APP_WT_AUDIO_STREAM_INFO_T;

typedef struct
{
    uint8_t playback_id;
    bool    start_receive;
    uint8_t last_seq_num;
    /// always save the last pkt path depth,one hope or two hope.
    uint8_t last_pkt_path_dpth;
    void *mutex;
    list_t *list;
    list_node_t *node;
} wt_stream_buff_list_t;

typedef void (*WT_AUDIO_SEND_DATA_CB)(uint8_t* data, uint16_t length);

typedef struct
{
    void (*init_buf)(void* decoder_ctx);
    void (*init)(void** dec_hd,void* stream_info);
    void (*deinit)(void** dec_hd);
    bool (*decode)(void* dec_hd, uint8_t* inbuf, uint16_t input_len, void* output, uint16_t output_len, bool isPLC);
    void (*deinit_buf)(void* dec_ctx);
} WT_AUDIO_DECODER_FUNC_LIST_T;

typedef struct
{
    void (*init_buf)(void** out_buf, uint16_t out_size);
    void (*init)(void** enc_hdl,APP_WT_AUDIO_STREAM_INFO_T* enc_info);
    void (*deinit)(void** enc_hdl);
    uint8_t (*encode)(void* enc_hdl,uint8_t* input,uint16_t length, void *output, WT_AUDIO_SEND_DATA_CB send_data_cb, int vad_res);
    void (*deinit_buf)(void* enc_ctx);
} WT_AUDIO_ENCODER_FUNC_LIST_T;

#ifdef WT_ROUTE_ENABLE
typedef struct
{
    uint8_t         audio_src_id;
    uint8_t         audio_sn;
    uint8_t         res;
    uint16_t        route_dest;
    uint16_t        group_id;
    uint8_t         ctrl_header;
    uint8_t         hop;
} wt_media_route_header_t;
#endif

typedef struct
{
    /// decoder handler
    void*                     decoder_handle;
    /// Encode Data
    wt_stream_buff_list_t     playback_encode_data_list;
    osMutexDef_t              encode_buf_mutex;
    /// Decoded PCM Data
    wt_stream_buff_list_t     playback_pcm_data_list;
    osMutexDef_t              decode_buf_mutex;
    uint16_t                  last_playback_seq_num;
    uint16_t                  excepted_playback_seq_num;
    uint16_t                  already_playback_num;
#if (defined(WT_ROUTE_ENABLE)&&defined(WT_AUDIO_MIXED))
    wt_media_route_header_t   last_frame_header;
    uint8_t                   last_frame_len;
#endif
} WT_AUD_PLAYBACK_DEC_INFO_T;

typedef struct
{
    /// playback state
    WT_PLAYBACK_STATE_E        playback_state;
    bool              customer_playback_start;
    /// store playback trigger channel
    uint8_t                    playback_trigger_channel;

    uint8_t                    is_doing_prefill;
    /// store decode info
    WT_AUD_PLAYBACK_DEC_INFO_T playback_dec_info[WALKIE_DEVICE_MAX];
    /// playback stream information
    APP_WT_AUDIO_STREAM_INFO_T playback_stream_info;
    // hook different codec
    const WT_AUDIO_DECODER_FUNC_LIST_T* decoder_func_list;
} WT_AUD_PLAYBACK_STREAM_ENV_T;

typedef struct
{
    WT_CAPTURE_STREAM_STATE_E  capture_stream_state;
    bool                       customer_capture_start;
    uint8_t                    captureTriggerChannel;
    wt_stream_buff_list_t      capture_buff_list;
    uint8_t                    dma_irq_count;

    void* encoder_handle;
    void* encoder_frame;

    APP_WT_AUDIO_STREAM_INFO_T     capture_info;
    osTimerId           voice_stream_checker_timer_id;
    osTimerDefEx_t      voice_stream_checker_timer_def;
    const WT_AUDIO_ENCODER_FUNC_LIST_T*  encoder_func_list;
} WT_AUD_CAPTURE_STREAM_ENV_T;

typedef struct
{
    uint16_t        data_len;
    uint8_t         flush_time;
    uint8_t         *data;
#ifdef WT_ROUTE_ENABLE
    wt_media_route_header_t route_header;
#endif
    uint16_t        frame_sn; /*BN>1,there will be severval frames in a pkt*/
} wt_media_data_t;

void wt_stream_heap_init(void *begin_addr, uint32_t size);
void *wt_stream_heap_malloc(uint32_t size);
void *wt_stream_heap_cmalloc(uint32_t size);
void *wt_stream_heap_realloc(void *rmem, uint32_t newsize);
void wt_stream_heap_free(void *rmem);
void wt_stream_data_free(void *packet);
void *wt_stream_data_frame_malloc(uint32_t packet_len);
list_node_t *wt_list_begin(wt_stream_buff_list_t *list_info);
list_node_t *wt_list_end(wt_stream_buff_list_t *list_info);
uint32_t wt_list_length(wt_stream_buff_list_t *list_info);
void *wt_list_node(wt_stream_buff_list_t *list_info);
list_node_t *wt_list_next(wt_stream_buff_list_t *list_info ,const list_node_t *node);
bool wt_list_remove(wt_stream_buff_list_t *list_info, void *data);
bool wt_list_append(wt_stream_buff_list_t *list_info, void *data);
void wt_list_clear(wt_stream_buff_list_t *list_info);
void wt_list_free(wt_stream_buff_list_t *list_info);
void wt_list_new(wt_stream_buff_list_t *list_info, const osMutexDef_t *mutex_def,
                 list_free_cb callback, list_mempool_zmalloc zmalloc, list_mempool_free free);

#endif /* __APP_WALKIE_TALKIE_UTILS_H__ */
