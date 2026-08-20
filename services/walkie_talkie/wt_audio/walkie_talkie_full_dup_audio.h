/**
 * @copyright Copyright (c) 2015-2022 BES Technic.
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
 */

#ifndef __WALKIE_TALKIE_FULL_DUP_AUDIO_H__
#define __WALKIE_TALKIE_FULL_DUP_AUDIO_H__

void wt_audio_full_dup_capture_start(WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env);

void wt_audio_full_dup_capture_stop(WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env);

void wt_audio_full_dup_playback_init(uint8_t playback_id,WT_AUD_PLAYBACK_STREAM_ENV_T *p_stream_env);

bool wt_audio_full_dup_playback_deinit(uint8_t playback_id,WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env);

void wt_audio_full_dup_init(WT_AUD_CAPTURE_STREAM_ENV_T* p_cap_stream_env, WT_AUD_PLAYBACK_STREAM_ENV_T *p_pb_stream_env);

void wt_audio_full_dup_deinit(WT_AUD_CAPTURE_STREAM_ENV_T* p_cap_stream_env, WT_AUD_PLAYBACK_STREAM_ENV_T *p_pb_stream_env);

void wt_audio_full_dup_buf_reinit(WT_AUD_CAPTURE_STREAM_ENV_T* p_cap_stream_env, WT_AUD_PLAYBACK_STREAM_ENV_T *p_pb_stream_env);
/*if audio such as frame_ms ,sample_rate,bitrate change ,the pcm size and frame size will change,so the audio buffer need to change */
void wt_audio_full_dup_on_received_packet(WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env, void *audio_data);

bool wt_audio_full_dup_get_playback_data(WT_AUD_PLAYBACK_STREAM_ENV_T *p_stream_env,uint8_t* outbuf);

void wt_audio_full_dup_decode_data(WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_ctx,uint8_t playback_id);

bool wt_audio_full_dup_contains_audio_track(uint8_t playback_id);

void wt_audio_full_dup_safe_clear_data_list(
    WT_AUD_PLAYBACK_STREAM_ENV_T* stream_ctx,uint8_t playback_id);

void wt_audio_full_dup_close_all_track();

#endif /* __WALKIE_TALKIE_FULL_DUP_AUDIO_H__ */

