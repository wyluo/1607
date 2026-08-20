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

#ifndef __EAUDIO_DEFINES_H__
#define __EAUDIO_DEFINES_H__

#if defined(__cplusplus)
extern "C" {
#endif

#define EAUDIO_DEVICE_NUM                          (4)
#define EAUDIO_STREAM_NUM                          (2)
#define EAUDIO_STREAM_TRACK_NUM_PER_STREAM         (2)

typedef unsigned int eaudio_samplerate_t;
#define EAUDIO_SAMPLERATE_16000             (16000)
#define EAUDIO_SAMPLERATE_44100             (44100)
#define EAUDIO_SAMPLERATE_48000             (48000)
#define EAUDIO_SAMPLERATE_96000             (96000)

typedef unsigned int eaudio_channel_num_t;
#define EAUDIO_CHANNEL_NUM_1                (1)
#define EAUDIO_CHANNEL_NUM_2                (2)
#define EAUDIO_CHANNEL_NUM_3                (3)
#define EAUDIO_CHANNEL_NUM_4                (4)

typedef unsigned int eaudio_bits_t;
#define EAUDIO_BITS_16                      (16)
#define EAUDIO_BITS_24                      (24)
#define EAUDIO_BITS_32                      (32)

typedef unsigned int eaudio_action_type_t;
#define EAUDIO_ACTION_TYPE_PUSH             (1)  // write data with interface
#define EAUDIO_ACTION_TYPE_PULL             (2)  // get data from callback

typedef unsigned int eaudio_device_type_t;
#define EAUDIO_DEVICE_OUT_ALL               (1<<1) // audio track outputs on all output devices
#define EAUDIO_DEVICE_OUT_PRIMARY           (1<<2) // primary output device is main output device seleted by system
#define EAUDIO_DEVICE_OUT_AF_STREAM         (1<<3) // audioflinger stream as output device
#define EAUDIO_DEVICE_OUT_AUDIO_PCM_PLAYER  (1<<4) // audio pcm player of app_bt_stream as output device
#define EAUDIO_DEVICE_OUT_A2DP_SOURCE       (1<<5) // a2dp source as output device
#define EAUDIO_DEVICE_OUT_TIMER             (1<<6) // a2dp source as output device

#define EAUDIO_DEVICE_PLUG_IN               (1)
#define EAUDIO_DEVICE_PLUG_OUT              (2)

typedef struct eaudio_format {
    eaudio_bits_t bits;
    eaudio_samplerate_t sample_rate;
    eaudio_channel_num_t channel_num;
} eaudio_format_t;

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_DEFINES_H__ */