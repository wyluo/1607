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
#ifndef __VOICEPLAY_H__
#define __VOICEPLAY_H__
#ifdef VOICE_SERVER
#include "bluetooth_bt_api.h"
#include "app_utils.h"
#include "a2dp_api.h"

#define VOICE_SERVER_SYNCFRAME_MASK_SEQ         (1u<<0)
#define VOICE_SERVER_SYNCFRAME_MASK_TIMESTAMP   (1u<<1)
#define VOICE_SERVER_SYNCFRAME_MASK_CURRSUBSEQ  (1u<<2)
#define VOICE_SERVER_SYNCFRAME_MASK_TOTALSUBSEQ (1u<<3)

#define VOICE_SERVER_SYNCFRAME_MASK_ALL (VOICE_SERVER_SYNCFRAME_MASK_SEQ        | \
                                       VOICE_SERVER_SYNCFRAME_MASK_TIMESTAMP  | \
                                       VOICE_SERVER_SYNCFRAME_MASK_CURRSUBSEQ | \
                                       VOICE_SERVER_SYNCFRAME_MASK_TOTALSUBSEQ)

#define VOICE_SERVER_SYNCFRAME_CHK(equ, mask_val, mask) (((equ)|!(mask_val&mask)))

#define A2DP_INVALID_DELAY_MS   0xFFFF

typedef enum {
    VOICE_SERVER_LATENCY_STATUS_LOW,
    VOICE_SERVER_LATENCY_STATUS_HIGH,
} VOICE_SERVER_LATENCY_STATUS_E;

typedef struct  {
    uint32_t sample_rate;
    uint8_t num_channels;
    uint8_t bits_depth;
    uint32_t frame_samples;
    uint32_t mtu_per_frame;
    float factor_reference;
} VOICE_SERVER_OUTPUT_CONFIG_T;

typedef enum {
    VOICE_SERVER_CHANNEL_SELECT_STEREO,
    VOICE_SERVER_CHANNEL_SELECT_LRMERGE,
    VOICE_SERVER_CHANNEL_SELECT_LCHNL,
    VOICE_SERVER_CHANNEL_SELECT_RCHNL,
} VOICE_SERVER_CHANNEL_SELECT_E;

typedef struct {
    uint16_t sequenceNumber;
    uint32_t timestamp;
    uint16_t curSubSequenceNumber;
    uint16_t totalSubSequenceNumber;
    uint32_t frame_samples;
    uint32_t list_samples;
    uint32_t decoded_frames;
    uint32_t undecode_frames;
    uint32_t undecode_min_frames;
    uint32_t undecode_max_frames;
    uint32_t average_frames;
    uint32_t check_sum;
    VOICE_SERVER_OUTPUT_CONFIG_T stream_info;
    uint32_t start_seq;
} VOICE_SERVER_LASTFRAME_INFO_T;

typedef struct {
    uint16_t sequenceNumber;
    uint32_t timestamp;
    uint16_t curSubSequenceNumber;
    uint16_t totalSubSequenceNumber;
} VOICE_SERVER_HEADFRAME_INFO_T;

typedef struct {
    uint16_t sequenceNumber;
    uint16_t curSubSequenceNumber;
    bool     is_ignore;
} VOICE_SERVER_STARTFRAME_INFO_T;

typedef struct{
    float proportiongain;
    float integralgain;
    float derivativegain;
    float error[3];
    float result;
}VOICE_SERVER_SYNC_PID_T;

typedef VOICE_SERVER_LASTFRAME_INFO_T VOICE_SERVER_SYNCFRAME_INFO_T;
typedef int(*VOICE_SERVER_LATER_START_CALLBACK)(void);
typedef int(*VOICE_SERVER_DETECT_NEXT_PACKET_CALLBACK)(uint8_t device_id, unsigned char *, unsigned int len);
typedef void(*VOICE_SERVER_STORE_DATA_NTF_CALLBACK)(void);

#ifdef __cplusplus
extern "C" {
#endif

float voice_server_sync_pid_calc(VOICE_SERVER_SYNC_PID_T *pid, float diff);
int voice_server_sync_init(double ratio);
int voice_server_reset_data(void);
int voice_server_sync_tune_sample_rate(double ratio);
int voice_server_sync_direct_tune_sample_rate(double ratio);
int voice_server_sync_tune_cancel(void);
int voice_server_sysfreq_boost_start(uint32_t boost_cnt,bool is_init_boost);
int voice_server_sysfreq_boost_running(void);
uint32_t voice_playback_handler(uint8_t device_id, uint8_t *buffer, uint32_t buffer_bytes);
int voice_server_init(VOICE_SERVER_OUTPUT_CONFIG_T *config);
int voice_server_deinit(void);
int voice_server_start(void);
int voice_server_stop(void);

int voice_server_later_start_callback_register(VOICE_SERVER_LATER_START_CALLBACK callback);
int voice_server_later_start(void);
int voice_server_detect_next_packet_callback_register(VOICE_SERVER_DETECT_NEXT_PACKET_CALLBACK callback);
int voice_server_detect_next_packet(uint8_t device_id, unsigned char *buf, unsigned int len);
int voice_server_detect_store_packet_callback_register(VOICE_SERVER_DETECT_NEXT_PACKET_CALLBACK callback);
int voice_server_store_packet_ntf_callback_register(VOICE_SERVER_STORE_DATA_NTF_CALLBACK callback);
int voice_server_detect_first_packet(void);
int voice_server_detect_first_packet_clear(void);
int voice_server_discards_samples(uint32_t samples);
int voice_server_convert_list_to_samples(uint32_t *samples);
int voice_server_synchronize_packet(VOICE_SERVER_SYNCFRAME_INFO_T *sync_info, uint32_t mask);
int voice_server_decoder_headframe_info_get(VOICE_SERVER_HEADFRAME_INFO_T *headframe_info);
int voice_server_lastframe_info_get(VOICE_SERVER_LASTFRAME_INFO_T *lastframe_info);
int voice_server_lastframe_info_reset_undecodeframe(void);
int voice_server_refill_packet(void);
bool voice_server_auto_synchronize_support(void);
VOICE_SERVER_OUTPUT_CONFIG_T *voice_server_get_output_config(void);
int voice_server_latency_factor_setlow(void);
float voice_server_latency_factor_get(void);

void voice_server_set_freq(uint32_t freq);
void voice_server_sysfreq_update_normalfreq(void);
bool voice_server_retrigger_is_on_process(void);
void voice_server_retrigger_set_on_process(bool flag);
bool voice_server_is_underflow_in_processing(void);

typedef enum
{
    VOICE_SERVER_STARTED = 0,
    VOICE_SERVER_STOPPED = 1,
} VOICE_SERVER_STATUS_E;

typedef enum
{
    VOICE_SERVER_MINIMUM_NORMAL_FREQ_WITH_ONE_MOBILE_LINK = 0,
    VOICE_SERVER_MINIMUM_NORMAL_FREQ_WITH_TWO_MOBILE_LINK = 1,
    VOICE_SERVER_BOOST_MODE_FREQ = 2,
    VOICE_SERVER_FREQ_USER_CASE_CNT = 3,
    VOICE_SERVER_FREQ_USER_CASE_INVALID = VOICE_SERVER_FREQ_USER_CASE_CNT,

} VOICE_SERVER_FREQ_USER_CASE_INDEX_E;

typedef enum
{
    VOICE_SERVER_DYNAMIC_FREQ_HIGH_RSSI_CASE = 0,
    VOICE_SERVER_DYNAMIC_FREQ_LOW_RSSI_CASE = 1,
    VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_CNT = 2,
    VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_INVALID = VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_CNT,
} VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_INDEX_E;

void voice_server_set_freq_user_case(VOICE_SERVER_FREQ_USER_CASE_INDEX_E userCase);
void voice_server_set_freq_rssi_case(VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_INDEX_E rssiCase);
void voice_server_sysfreq_reset(void);
#if defined(MUTE_FRAME_DETECT)
bool voice_server_is_mute_frame(uint8_t device_id);
#endif
#ifdef __cplusplus
}
#endif
#endif//VOICE_SERVER
#endif//__VOICEPLAY_H__
