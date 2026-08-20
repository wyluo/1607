/*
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
* Date: 2024-01-19
*/

#ifndef __SPEAKER_AF_H__
#define __SPEAKER_AF_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef void(*speaker_af_stream_cfg_cb_t)(void* user_cfg);

typedef void (*speaker_af_cb_t)(unsigned char* buf, unsigned int len, void* user_data);

void speaker_af_set_stream_cfg_callback(speaker_af_stream_cfg_cb_t cb);

void* speaker_af_open(unsigned int sample_rate, int channel, int format_size);

int speaker_af_start(void* handle);

void speaker_af_stop(void* handle);

void speaker_af_close(void* handle);

int speaker_af_write(void* handle, unsigned char* buffer, int buffer_size);

int speaker_af_volume_get(int* get_vol);

void speaker_af_volume_set(uint8_t set_vol);

int speaker_af_volume_level_get(int* get_level);

int speaker_af_volume_level_set(int set_level);

int speaker_af_disable_soft_volume(int disable);

#ifdef __cplusplus
}
#endif

#endif // __SPEAKER_AF_H__
