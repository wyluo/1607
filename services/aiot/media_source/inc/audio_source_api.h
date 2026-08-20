/*
* Copyright 2015-2023 BES.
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
* Author: jianchen@bestechnic.com
* Date: 2023-05-06
*/

#ifndef __AUDIO_SOURCE_API_H__
#define __AUDIO_SOURCE_API_H__

#ifdef __cplusplus
extern "C" {
#endif

struct audio_config {
    int sample_rates;
    int channels;
    int codec_id;
};

struct audio_capture_ops {
    void* (*open)(void* parameter);
    void (*close)(void* handler);
    int (*read)(void*handler, unsigned char* data, int size);
};

struct audio_player_ops {
    void* (*open)(void* parameter);
    void (*close)(void* handler);
    int (*write)(void*handler, unsigned char* data, int size);
    void (*set_volume)(void*handler, int vol);
    void (*set_mute)(void*handler, int mute);
};

struct audio_capture_ops* get_audio_amrwb_ops();

struct audio_capture_ops* get_audio_pcm_ops();

struct audio_player_ops* get_audio_pcm_player_ops();

#ifdef __cplusplus
}
#endif

#endif /* __AUDIO_SOURCE_API_H__ */
