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

#ifndef __WALKIE_TALKIE_AUDIO_H__
#define __WALKIE_TALKIE_AUDIO_H__
#include "walkie_talkie_utils.h"
#include "walkie_talkie.h"

#if WT_ENABLE_ENC
#define CAPTURE_CHANNEL_NUM (AUD_CHANNEL_NUM_2)
#else
#define CAPTURE_CHANNEL_NUM (AUD_CHANNEL_NUM_1)
#endif

#define WT_AUDIO_TEST            0
#define BLOCK_SIZE             (80)

struct WT_STREAM_CONFIG_T
{
    uint32_t               sample_rate;//sameple_rate such as 8k/16k
    uint8_t               num_channels;//
    uint8_t                 bits_depth;//each sample bits, such as 8,16,32 bit
    uint8_t                        vol;//volume
    float            frame_duration_ms;//frame duration in ms ,such as 2.5 ,5 ,10 ,20 ms
    uint32_t                  pcm_size;//each frame pcm size
};

typedef struct
{
    /// cb to start capture and set capture params
    uint8_t (*capture_start)(WT_STREAM_CONFIG_T* p_stream_env);//return 0 is start fail,1 success

    uint8_t (*capture_stop)(void);
    /// cb to start playback and set playbcak params
    uint8_t (*playback_start)(WT_STREAM_CONFIG_T* p_stream_env);
    ///
    uint8_t (*playback_stop)(void);
    ///when walkie recv audio data from adv or iso ,use this cb send pcm data to customer to play
    void (* pcm_playback_cb)(uint8_t* outbuf, uint32_t length);
} wt_customer_audio_func_t;

typedef enum
{
    WALKIE_OPUS,
    WALKIE_CODEC2,
}WALKIE_CODEC_TYP_E;

typedef struct
{
    int  sample_rate;
    int  frame_bitrate;
    int  frame_ms;
    int  codec_type;
    int  burst_num;
    int  flush_timeout;
    int  playback_delay;
} walkie_audio_params_t;

typedef struct
{
    uint8_t playback_id;
    uint8_t encode_data_list_len;
    uint16_t frame_sn;
    uint16_t excepted_playback_seq_num;
} walkie_audio_playbackinfo_t;

typedef struct
{
    uint8_t audio_sn;
    /// audio data_length
    uint8_t frame_len;
    /// audio data
    uint8_t *data;
    //
    uint8_t playback_id;
    //
    uint8_t first_frame_rt;
#ifdef WT_ROUTE_ENABLE
    uint8_t res;

    uint16_t route_dest;

    uint16_t group_id;

    uint8_t ctrl_header;

    uint8_t hop;
#endif
} walkie_audio_data_t;

typedef struct
{
    uint16_t frame_sn;
    uint8_t frame_length;
    uint8_t frame_data[__ARRAY_EMPTY];
}__attribute__ ((packed)) walkie_audio_frame_t;

void wt_audio_stream_playback_start(uint8_t device_id);
void wt_audio_stream_playback_stop(uint8_t device_id);
void wt_audio_stream_capture_stop(uint8_t device_id);
void wt_audio_stream_capture_start(uint8_t device_id);

/*customer use this to send pcm data each frame duration ,return 1 mean decoder success and
0 is decoder fail drop this pcm data*/
uint8_t wt_customer_send_encoded_pcm_data(uint8_t* data, uint32_t length);

void wt_audio_customer_audio_fuc_cb_register(wt_customer_audio_func_t *cb);

void wt_audio_customer_audio_fuc_cb_ungister(void);

void wt_audio_stream_init(void);

void wt_audio_stream_deinit(void);

void wt_audio_stream_receive_data(walkie_audio_data_t *audio_data);

void* wt_audio_get_playback_stream_handler(uint8_t playback_id);

wt_stream_buff_list_t* wt_audio_full_dup_get_audio_data_list(uint8_t playback_id);

void wt_audio_reset_parameter(int bitrate, int duration, uint8_t burst_num, uint8_t flush_timeout);

#endif /* __APP_WALKIE_TALKIE_AUDIO_H__ */
