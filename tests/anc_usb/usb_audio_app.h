/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __USB_AUDIO_APP_H__
#define __USB_AUDIO_APP_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_key.h"
#include "audio_process.h"
#ifdef DONGLE_SUPPORT
#include CHIP_SPECIFIC_HDR(dongle)
#endif

struct USB_AUDIO_BUF_CFG {
    uint8_t *play_buf;
    uint32_t play_size;
    uint8_t *cap_buf;
    uint32_t cap_size;
    uint8_t *recv_buf;
    uint32_t recv_size;
    uint8_t *send_buf;
    uint32_t send_size;
    uint8_t *eq_buf;
    uint32_t eq_size;
    uint8_t *resample_buf;
    uint32_t resample_size;
#ifdef USB_AUDIO_MULTIFUNC
    uint8_t *recv2_buf;
    uint32_t recv2_size;
#endif
};

struct USB_AUDIO_PARAM {
    uint32_t playback_sample_rate;
    uint8_t  playback_ch_num;
    uint8_t  playback_bits_byte;
    uint32_t playback_frame_size;
    uint32_t capture_sample_rate;
    uint8_t  capture_ch_num;
    uint8_t  capture_bits_byte;
    uint32_t capture_frame_size;
};

typedef void (*USB_AUDIO_ENQUEUE_CMD_CALLBACK)(uint32_t data);

void usb_audio_app(bool on);
void usb_audio_keep_streams_running(bool enable);
void usb_audio_app_init(const struct USB_AUDIO_BUF_CFG *cfg);
void usb_set_stream1_first_pkt(bool first_flag);
bool usb_get_stream1_first_pkt(void);
void usb_audio_app_term(void);
int usb_audio_app_key(enum HAL_KEY_CODE_T code, enum HAL_KEY_EVENT_T event);
void usb_audio_app_loop(void);

uint32_t usb_audio_set_eq(AUDIO_EQ_TYPE_T audio_eq_type,uint8_t index);
uint8_t usb_audio_get_eq_index(AUDIO_EQ_TYPE_T audio_eq_type,uint8_t anc_status);

void usb_audio_set_enqueue_cmd_callback(USB_AUDIO_ENQUEUE_CMD_CALLBACK cb);

#ifdef DONGLE_SUPPORT
void usb_dongle_callback(DONGLE_NOTIFY_EVENT_E, DONGLE_INFORM_PARAM_T*);
#endif

typedef void (*USB_AUDIO_SOURCE_DATA_CALLBACK)(uint8_t * pcm_buf, uint32_t len);
typedef void (*USB_AUDIO_SOURCE_PLAYBACK_STREAM_START_CALLBACK)(void);
typedef void (*USB_AUDIO_SOURCE_PLAYBACK_STREAM_STOP_CALLBACK)(void);
typedef void (*USB_AUDIO_SOURCE_CAPTURE_STREAM_START_CALLBACK)(void);
typedef void (*USB_AUDIO_SOURCE_CAPTURE_STREAM_STOP_CALLBACK)(void);
typedef void (*USB_AUDIO_SOURCE_DATA_PREPARATION_CALLBACK)(enum AUD_STREAM_T stream);
typedef void (*USB_AUDIO_SOURCE_VOL_CHANGE)(uint32_t level);

struct USB_AUDIO_SOURCE_EVENT_CALLBACK_T {
    USB_AUDIO_SOURCE_DATA_CALLBACK                     data_playback_cb;
    USB_AUDIO_SOURCE_DATA_CALLBACK                     data_recv_cb;
    USB_AUDIO_SOURCE_DATA_CALLBACK                     data_capture_cb;
    USB_AUDIO_SOURCE_DATA_CALLBACK                     data_send_cb;
    USB_AUDIO_SOURCE_DATA_PREPARATION_CALLBACK         data_prep_cb;
    USB_AUDIO_SOURCE_PLAYBACK_STREAM_START_CALLBACK    playback_start_cb;
    USB_AUDIO_SOURCE_PLAYBACK_STREAM_STOP_CALLBACK     playback_stop_cb;
    USB_AUDIO_SOURCE_CAPTURE_STREAM_START_CALLBACK     capture_start_cb;
    USB_AUDIO_SOURCE_CAPTURE_STREAM_STOP_CALLBACK      capture_stop_cb;

    USB_AUDIO_SOURCE_VOL_CHANGE                        playback_vol_change_cb;
    USB_AUDIO_SOURCE_VOL_CHANGE                        capture_vol_change_cb;
};

void usb_audio_source_config_init(const struct USB_AUDIO_SOURCE_EVENT_CALLBACK_T *cb_list);
enum AUD_BITS_T usb_audio_get_sample_bits(void);
uint32_t usb_audio_get_capture_sample_rate(void);
void usb_audio_get_param(struct USB_AUDIO_PARAM* param);

typedef void (*USB_AUDIO_DISALLOW_PLAYBACK_CALLBACK)(void);
typedef void (*USB_AUDIO_DISALLOW_CAPTURE_CALLBACK)(void);

void usb_audio_allow_codec_playback(void);
void usb_audio_disallow_codec_playback(USB_AUDIO_DISALLOW_PLAYBACK_CALLBACK cb);
void usb_audio_allow_codec_capture(void);
void usb_audio_disallow_codec_capture(USB_AUDIO_DISALLOW_CAPTURE_CALLBACK cb);

#ifdef __cplusplus
}
#endif

#endif
