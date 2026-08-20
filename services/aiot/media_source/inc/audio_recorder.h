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

#ifndef __AUDIO_RECORDER_H__
#define __AUDIO_RECORDER_H__

#define RECORDER_SAMPLE_BITS         (16)
#define MAX_AUDIO_STREAM_NUMBER      (3) // Supports distribution of up to three streams.

#ifdef __cplusplus
extern "C" {
#endif

typedef void(*pcm_output_func_t)(unsigned char* pcm, int size, void* user_data);

int audio_recorder_get_config(int* sample_rates);

int audio_recorder_set_config(int sample_rates);

int audio_recorder_opened();

int audio_recorder_start();

void audio_recorder_stop();

int audio_recorder_register_capture(pcm_output_func_t fn, void* user_data);

void audio_recorder_unregister_capture(pcm_output_func_t fn, void* user_data);

#ifdef __cplusplus
}
#endif

#endif /* __AUDIO_RECORDER_H__ */
