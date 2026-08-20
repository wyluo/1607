/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef __VOICE_DECODER_INTERNAL_H__
#define __VOICE_DECODER_INTERNAL_H__

#ifdef VOICE_SERVER
#include "list.h"
#include "voice_decoder.h"

typedef VOICE_SERVER_OUTPUT_CONFIG_T VOICE_SERVER_STREAM_INFO_T;
typedef int (*VOICE_SERVER_INIT)(VOICE_SERVER_OUTPUT_CONFIG_T *, void *);
typedef int (*VOICE_SERVER_DEINIT)(void);
typedef int (*VOICE_SERVER_DECODE_FRAME)(uint8_t *, uint32_t);
typedef int (*VOICE_SERVER_PREPARSE_PACKET)(btif_media_header_t *, uint8_t *, uint32_t);
typedef int (*VOICE_SERVER_STORE_PACKET)(btif_media_header_t *, uint8_t *, uint32_t);
typedef int (*VOICE_SERVER_DISCARDS_PACKET)(uint32_t);
typedef int (*VOICE_SERVER_SYNCHRONIZE_PACKET)(VOICE_SERVER_SYNCFRAME_INFO_T *, uint32_t);
typedef int (*VOICE_SERVER_SYNCHRONIZE_DEST_PACKET_MUT)(uint16_t);
typedef int (*VOICE_SERVER_HEADFRAME_INFO_GET)(VOICE_SERVER_HEADFRAME_INFO_T*);
typedef int (*VOICE_SERVER_INFO_GET)(void *);
typedef void(*VOICE_SERVER_PACKET_FREE)(void *);
typedef int (*VOICE_SERVER_SYNCHRONIZE_CONVERT_LIST_TO_SAMPLES)(uint32_t *);
typedef int (*VOICE_SERVER_SYNCHRONIZE_DISCARDS_SAMPLES)(uint32_t);
typedef int (*VOICE_SERVER_CHANNEL_SELECT)(VOICE_SERVER_CHANNEL_SELECT_E);
typedef bool (*VOICE_SERVER_CUSTOM_LATENCY_TUNING)(uint8_t device_id, float averageChunkCnt, uint16_t expectedChunkCnt);
typedef void (*VOICE_SERVER_GET_SYNC_CUSTOM_DATA)(uint8_t* customData);
typedef void (*VOICE_SERVER_PUSH_SYNC_CUSTOM_DATA)(uint8_t* customData);
typedef struct {
    uint64_t codec;
    uint16_t frame_list_max;
    uint16_t frame_samples;
    uint16_t frame_bytes_max;
    uint16_t frame_package;
} VOICE_SERVER_FMT_T;

typedef struct {
    VOICE_SERVER_SYNC_PID_T pid;
    uint32_t tick;
    uint32_t cnt;
} VOICE_SERVER_SYNC_T;

enum VOICE_SERVER_DECODER_STATUS {
    VOICE_SERVER_DECODER_STATUS_NULL,
    VOICE_SERVER_DECODER_STATUS_READY,
    VOICE_SERVER_DECODER_STATUS_START,
    VOICE_SERVER_DECODER_STATUS_STOP
};

enum VOICE_SERVER_DECODER_STORE_PACKET_STATUS {
    VOICE_SERVER_DECODER_STORE_PACKET_STATUS_IDLE,
    VOICE_SERVER_DECODER_STORE_PACKET_STATUS_BUSY,
};

enum VOICE_SERVER_DECODER_PLAYBACK_STATUS {
    VOICE_SERVER_DECODER_PLAYBACK_STATUS_IDLE,
    VOICE_SERVER_DECODER_PLAYBACK_STATUS_BUSY,
};

typedef struct {
    uint16_t lastPopedSeqNum;
    uint16_t lastPopedTimeStamp;
    uint16_t sequenceNumber;
    uint32_t timestamp;
    uint16_t curSubSequenceNumber;
    uint16_t totalSubSequenceNumber;
    uint32_t frame_samples;
    uint32_t list_samples;
    uint32_t decoded_frames;
    uint32_t undecode_frames;
    uint32_t check_sum;
    VOICE_SERVER_OUTPUT_CONFIG_T stream_info;
} VOICE_SERVER_DECODER_LASTFRAME_INFO_T;

typedef struct {
    VOICE_SERVER_STREAM_INFO_T stream_info;
    uint32_t auto_synchronize_support;
    VOICE_SERVER_FMT_T audio_decoder_fmt;
    VOICE_SERVER_INIT audio_decoder_init;
    VOICE_SERVER_DEINIT audio_decoder_deinit;
    VOICE_SERVER_DECODE_FRAME audio_decoder_decode_frame;
    VOICE_SERVER_PREPARSE_PACKET audio_decoder_preparse_packet;
    VOICE_SERVER_STORE_PACKET audio_decoder_store_packet;
    VOICE_SERVER_DISCARDS_PACKET audio_decoder_discards_packet;
    VOICE_SERVER_SYNCHRONIZE_PACKET audio_decoder_synchronize_packet;
    VOICE_SERVER_SYNCHRONIZE_DEST_PACKET_MUT audio_decoder_synchronize_dest_packet_mut;
    VOICE_SERVER_SYNCHRONIZE_CONVERT_LIST_TO_SAMPLES audio_convert_list_to_samples;
    VOICE_SERVER_SYNCHRONIZE_DISCARDS_SAMPLES audio_discards_samples;
    VOICE_SERVER_HEADFRAME_INFO_GET audio_decoder_headframe_info_get;
    VOICE_SERVER_INFO_GET audio_decoder_info_get;
    VOICE_SERVER_PACKET_FREE audio_decoder_packet_free;
    VOICE_SERVER_CHANNEL_SELECT audio_decoder_channel_select;
    VOICE_SERVER_CUSTOM_LATENCY_TUNING audio_decoder_custom_latency_tuning;
    VOICE_SERVER_GET_SYNC_CUSTOM_DATA audio_decoder_get_sync_custom_data;
    VOICE_SERVER_PUSH_SYNC_CUSTOM_DATA audio_decoder_push_sync_custom_data;
} VOICE_SERVER_DECODER_T;

typedef struct {
    VOICE_SERVER_OUTPUT_CONFIG_T output_cfg;
    float init_factor_reference;
    VOICE_SERVER_DECODER_T audio_decoder;
    bool need_detect_first_packet;
    bool retrigger_onprocess;
    bool underflow_inprocess;
    uint32_t skip_frame_cnt_after_no_cache;
    uint32_t mute_frame_cnt_after_no_cache;
    void *voice_buffer_mutex;
    void *voice_status_mutex;
    enum VOICE_SERVER_DECODER_STATUS audio_decoder_status;
    enum VOICE_SERVER_DECODER_STORE_PACKET_STATUS store_packet_status;
    enum VOICE_SERVER_DECODER_PLAYBACK_STATUS playback_status;
    VOICE_SERVER_SYNC_T audio_sync;
    uint16_t max_seq_num;
} VOICE_SERVER_CONTEXT_T;
#endif//VOICE_SERVER
#endif//__VOICEPLAY_H__

