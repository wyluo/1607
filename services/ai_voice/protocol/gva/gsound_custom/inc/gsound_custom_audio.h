/***************************************************************************
*
*Copyright 2015-2019 BES.
*All rights reserved. All unpublished rights reserved.
*
*No part of this work may be used or reproduced in any form or by any
*means, or stored in a database or retrieval system, without prior written
*permission of BES.
*
*Use of this work is governed by a license granted by BES.
*This work contains confidential and proprietary information of
*BES. which is protected by copyright, trade secret,
*trademark and other intellectual property rights.
*
****************************************************************************/

#ifndef __GSOUND_CUSTOM_AUDIO_H__
#define __GSOUND_CUSTOM_AUDIO_H__

#ifdef __cplusplus
extern "C"{
#endif

/*****************************header include********************************/
#include <stdint.h>

/******************************macro defination*****************************/
/*
frame interval = 8ms; frame size = 56; 
GSOUND_ENCODER_OUTPUT_FRAME_SIZE need larger than (GSOUND_SBC_HANDLE_INTERVAL_MS/frame interval) * frame size
*/
#define GSOUND_SBC_HANDLE_INTERVAL_MS    (40)
#define GSOUND_ENCODER_OUTPUT_FRAME_SIZE (336)
#define GSOUND_ENCODER_OUTPUT_FRAME_NUM  (1)
#define GSOUND_ENCODER_OUTPUT_BUF_SIZE   (GSOUND_ENCODER_OUTPUT_FRAME_SIZE * GSOUND_ENCODER_OUTPUT_FRAME_NUM)

#define GSOUND_SBC_FRAME_HEADER_LEN (4)
#define GSOUND_SBC_CHANNEL_COUNT    (1)
#define GSOUND_SBC_CHANNEL_MODE     (SBC_CHANNEL_MODE_MONO)
// bitpool vs block size:
/*
block size = 4 + (4 * nrof_subbands * nrof_channels ) / 8 + round_up(nrof_blocks * nrof_channels * bitpool / 8)

block size = 4 + (4 * 8 * 1) / 8 + round_up(16 * 1 * bitpool / 8)

block size = 56
*/
// 10 - 28: 3.5KB/s (suggested to be used for android ble)
// 12 - 32: 4KB/s 	(suggested to be used for ios ble)
// 24 - 56: 7KB/s	(suggested to be used for android RFComm)
#define GSOUND_SBC_BIT_POOL           (24)
#define GSOUND_SBC_BLOCK_SIZE         (56)
#define GSOUND_SBC_SIZE_PER_SAMPLE    (2)  // 16 bits, 1 channel
#define GSOUND_SBC_SAMPLE_RATE        (SBC_SAMPLERATE_16K)
#define GSOUND_SBC_NUM_BLOCKS         (16)
#define GSOUND_SBC_NUM_SUB_BANDS      (8)
#define GSOUND_SBC_MSBC_FLAG          (SBC_FLAGS_DEFAULT)
#define GSOUND_SBC_ALLOC_METHOD       (SBC_ALLOC_METHOD_LOUDNESS)
#define GSOUND_SBC_SAMPLE_RATE_VALUE   (16000)

#define GSOUND_SBC_PCM_DATA_SIZE_PER_HANDLE \
    (((GSOUND_SBC_HANDLE_INTERVAL_MS * GSOUND_SBC_SAMPLE_RATE_VALUE) / 1000) * GSOUND_SBC_SIZE_PER_SAMPLE)

/******************************type defination******************************/
enum {
    AUDIO_BLOCK_REASON_NULL = 0,
    AUDIO_BLOCK_REASON_ROLE = 1,

    AUDIO_BLOCK_REASON_NUM,
};

enum
{
    STATE_IDLE = 0,
    STATE_BUSY = 1,

    STATE_NUM,
};
/****************************function declearation**************************/
/**
 * @brief init custom audio env
 * 
 */
void gsound_custom_audio_init(void);

/**
 * @brief get output frame length
 * 
 * @return uint32_t output sbc frame length
 */
uint32_t gsound_custom_audio_get_output_sbc_frame_len(void);

/**
 * @brief get sbc frame count per ms
 * 
 * @return double sbc frame count per ms
 */
double gsound_custom_audio_get_sbc_frame_cnt_per_ms(void);

/**
 * @brief set the libgsound request data flag, only when this flag is set
 * should we upload data to libgsound(then transmit to APP)
 * 
 * @param flag flag value to set
 */
void gsound_custom_audio_set_libgsound_request_data_flag(bool flag);

/**
 * @brief store settings comes from library
 * 
 * @param settings library settings, should be in type of @see GSoundTargetAudioInSettings
 */
void gsound_custom_audio_store_audio_in_settings(const void *settings);

/**
 * @brief store audio interfaces come form library
 * 
 * @param handler pointer of audio interface, should be in type of @see GSoundAudioInterface
 */
void gsound_custom_audio_store_lib_interface(const void *handler);

/**
 * @brief get current bitpool
 * 
 * @return uint32_t current bitpool
 */
uint32_t gsound_custom_audio_get_bitpool(void);

/**
 * @brief open mic and start capture stream
 * 
 * @param sbc_bitpool bitpool used for SBC encode
 */
void gsound_custom_audio_open_mic(int sbc_bitpool);

/**
 * @brief close mic and stop the capture stream
 * 
 */
void gsound_custom_audio_close_mic(void);

/**
 * @brief transmit data into libgsound
 * 
 */
void gsound_custom_audio_transmit_data_to_libgsound();

/**
 * @brief handle mic data
 * 
 * @param buf pointer of incoming data
 * @param len length of incoming data
 * @param encoder_output_buf pointer of output data
 * @param outBufSize length of output buffer
 * @return uint32_t length of data consumed
 */
uint32_t gsound_custom_audio_handle_mic_data(uint8_t *buf,
                                             uint32_t len,
                                             uint8_t *encoder_output_buf,
                                             uint32_t outBufSize);

void gsound_custom_audio_in_stream_interrupted_handler(uint8_t reason);

/**
 * @brief Callback function when audio upstream is started
 * 
 */
void gsound_custom_audio_on_upstream_started(void);

/**
 * @brief Callback function when audio upstream is stopped
 * 
 */
void gsound_custom_audio_on_upstream_stopped(void);

#ifdef IBRT
void gsound_custom_audio_role_switch_complete_handler(uint8_t role);
#endif

void gsound_custom_audio_trigger_data_process();

uint32_t gsound_custom_encode_handler(uint8_t *inputBuf, uint32_t inLen, uint8_t *outputBuf, uint32_t outLen);

bool gsound_custom_hotword_get_flag(void);

void *gsound_audio_get_config(void);

void gsound_custom_audio_sync_model_file_msg(void);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef __GSOUND_CUSTOM_AUDIO_H__ */