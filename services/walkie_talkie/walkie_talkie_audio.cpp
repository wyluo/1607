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
#include "walkie_talkie_audio.h"
__attribute__((weak)) void wt_audio_stream_init(void)
{
    return;
}
/* @brief   This function use to init audio buffer and set default audio params
*@return   return NULL
*
* @note we use function in walkie init
*/
__attribute__((weak)) void wt_audio_stream_deinit(void)
{
    return;
}
/* @brief   This function use deinit stream when walkie deinit
*@return   return NULL
*/
__attribute__((weak)) void wt_audio_reset_parameter(int bitrate, int duration, uint8_t burst_num, uint8_t flush_timeout)
{
    return;
}
/* @brief   This function use to change audio parameter
*
* @param1   bitrate: encode decode bitrate such as 11000pbs,16000bps
* @param2   duration: pcm frame ms such 10ms, 20ms
* burst_num & flush_timeout the audio send only one frame, we can do it in walke_talkie cpp
*
* @return   return NULL
*
* @note */
__attribute__((weak)) void* wt_audio_get_playback_stream_handler(uint8_t playback_id)
{
    return NULL;
}
/* @brief   This function use to get stream state
*
* @param   playback_id:
*
* @return   return the stream state for the playback_id start/stop
*
* @note */
__attribute__((weak)) void wt_audio_stream_receive_data(walkie_audio_data_t *audio_data)
{
    return;
}
/* @brief   This function use to send recv audio data to stream
*
* @param  struct walkie_audio_data_t contians audio sn, frame length, p_data
*
* @return   return NULL
*
* @note */
__attribute__((weak)) void wt_audio_stream_playback_start(uint8_t playback_id)
{
    return;
}
/* @brief   This function use to stop playback stream
*
* @param1   playback_id
*
* @return   return NULL
*
* @note*/

__attribute__((weak)) void wt_audio_stream_playback_stop(uint8_t playback_id)
{
    return;
}
/* @brief   This function use to stop playback stream
*
* @param1   playback_id , we can use invalid playback id or add a param close all
*           to stop all stream
*
* @return   return NULL
*
* @note */
__attribute__((weak)) void wt_audio_stream_capture_stop(uint8_t playback_id)
{
    return;
}
/* @brief   This function use to stop capture stream
*
* @param1   playback_id
*
* @return   return NULL
*
* @note */
__attribute__((weak)) void wt_audio_stream_capture_start(uint8_t playback_id)
{
    return;
}
/* @brief   This function use to start capture stream
*
* @param1   playback_id
*
* @return   return NULL
*
* @note */