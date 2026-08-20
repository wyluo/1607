/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifndef __I2S_AUDIO_STREAM_H__
#define __I2S_AUDIO_STREAM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_aud.h"
#include "i2s_host.h"

enum {
    CMD_DESC_ID_TEST1_ON = 1,
    CMD_DESC_ID_TEST1_OFF,
    CMD_DESC_ID_DEBUG,
    CMD_DESC_ID_PLAY_ON,
    CMD_DESC_ID_PLAY_OFF,
    CMD_DESC_ID_RECORD_ON,
    CMD_DESC_ID_RECORD_OFF,
    CMD_DESC_ID_CALL_ON,
    CMD_DESC_ID_CALL_OFF,
    CMD_DESC_ID_ANC_ON,
    CMD_DESC_ID_ANC_OFF,
    CMD_DESC_ID_SET_PLAY,
    CMD_DESC_ID_GET_PLAY,
    CMD_DESC_ID_SET_CALL,
    CMD_DESC_ID_GET_CALL,
    CMD_DESC_ID_SET_RECORD,
    CMD_DESC_ID_GET_RECORD,
    CMD_DESC_ID_PING_DEVICE,
};

enum I2S_AUD_FMT_T {
    I2S_AUD_FMT_48K_32B_2CH   = 1,
    I2S_AUD_FMT_48K_24B_2CH   = 2,
    I2S_AUD_FMT_48K_16B_2CH   = 3,
    I2S_AUD_FMT_16K_32B_2CH   = 4,
    I2S_AUD_FMT_16K_24B_2CH   = 5,
    I2S_AUD_FMT_16K_16B_2CH   = 6,
    I2S_AUD_FMT_44P1K_32B_2CH = 7,
    I2S_AUD_FMT_44P1K_24B_2CH = 8,
    I2S_AUD_FMT_44P1K_16B_2CH = 9,
    I2S_AUD_FMT_384K_32B_2CH  = 10,
    I2S_AUD_FMT_48K_16B_8CH   = 11,
    I2S_AUD_FMT_48K_32B_4CH   = 12,
    I2S_AUD_FMT_48K_24B_4CH   = 13,
    I2S_AUD_FMT_48K_16B_4CH   = 14,
    I2S_AUD_FMT_16K_16B_8CH   = 15,
    I2S_AUD_FMT_16K_32B_4CH   = 16,
    I2S_AUD_FMT_16K_24B_4CH   = 17,
    I2S_AUD_FMT_16K_16B_4CH   = 18,

    I2S_AUD_FMT_QTY,
};

enum I2S_AUD_STREAM_ID_T {
    I2S_AUD_STREAM_ID_PLAY,    //play stream from host to device
    I2S_AUD_STREAM_ID_RECORD,  //record stream from device to host
    I2S_AUD_STREAM_ID_CALL_TX, //phone calling stream from host to device
    I2S_AUD_STREAM_ID_CALL_RX, //phone calling stream from device to host

    I2S_AUD_STREAM_ID_QTY,
};

typedef struct {
    enum AUD_SAMPRATE_T    samp_rate;
    enum AUD_BITS_T        samp_bits;
    enum AUD_CHANNEL_NUM_T chan_num;
    enum AUD_CHANNEL_MAP_T chan_map;
} i2s_aud_stream_cfg_t;

typedef struct {
    int (*start_play)(void);
    int (*stop_play)(void);
    int (*start_call)(void);
    int (*stop_call)(void);
    int (*start_record)(void);
    int (*stop_record)(void);
    int (*start_anc)(void);
    int (*stop_anc)(void);
    int (*ctrl_anc)(void *param);
    int (*exec)(void);
    int (*switch_interface)(enum I2S_AUD_STREAM_ID_T id, bool use_tdm);
    int (*set_config)(enum I2S_AUD_STREAM_ID_T id, i2s_aud_stream_cfg_t *cfg, uint32_t ms);
    int (*get_config)(enum I2S_AUD_STREAM_ID_T id, i2s_aud_stream_cfg_t *cfg);
    int (*setup_stream_handler)(enum I2S_AUD_STREAM_ID_T id, I2S_AUD_STREAM_HANDLER_T handler);
    int (*remove_stream_handler)(enum I2S_AUD_STREAM_ID_T id);
} i2s_aud_stream_ops_t;

void i2s_audio_stream_init(bool init, void *param);
i2s_aud_stream_ops_t *i2s_audio_stream_get_ops(void);
void i2s_audio_stream_cmd_handler(uint32_t cmd, void *param);

int audio_stream_start_tdm_send(uint8_t *buf, uint32_t len);
int audio_stream_stop_tdm_send(void);
int audio_stream_start_tdm_recv(uint8_t *buf, uint32_t len);
int audio_stream_stop_tdm_recv(void);
int audio_stream_start_i2s_send(uint8_t *buf, uint32_t len);
int audio_stream_stop_i2s_send(void);
int audio_stream_start_i2s_recv(uint8_t *buf, uint32_t len);
int audio_stream_stop_i2s_recv(void);

#ifdef __cplusplus
}
#endif

#endif /* __I2S_AUDIO_STREAM_H__*/
