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
#ifndef __APP_ANC_ASSIST_H__
#define __APP_ANC_ASSIST_H__

#include "plat_types.h"
#include "hal_aud.h"
#include "app_anc_assist_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ANC_ASSIST_MODE_NONE = 0,
    ANC_ASSIST_MODE_STANDALONE,
    ANC_ASSIST_MODE_PHONE_CALL,
    ANC_ASSIST_MODE_RECORD,
    ANC_ASSIST_MODE_MUSIC,
    ANC_ASSIST_MODE_MUSIC_AAC,
    ANC_ASSIST_MODE_MUSIC_SBC,
    ANC_ASSIST_MODE_LE_CALL,
    ANC_ASSIST_MODE_USB,

    ANC_ASSIST_MODE_QTY
} anc_assist_mode_t;

int32_t app_anc_assist_init(void);
int32_t app_anc_assist_deinit(void);
app_voice_assist_result_handler_t app_anc_assist_get_result_register(anc_assist_user_t user);
app_voice_assist_sync_info_t app_anc_assist_get_user_sync_handler(anc_assist_user_t user);
int32_t app_anc_assist_is_runing(void);
uint32_t app_anc_assist_get_mic_ch_num(enum AUD_IO_PATH_T path);
uint32_t app_anc_assist_get_mic_ch_map(enum AUD_IO_PATH_T path);
int32_t app_anc_assist_set_mode(anc_assist_mode_t mode);
int32_t app_anc_assist_set_playback_info(int32_t sample_rate);

/*
 * ANC Assist public API
 *
 * Default behavior:
 *   - All app_anc_assist_xxx() APIs are ASYNC.
 *   - Use app_anc_assist_xxx_sync() for synchronous call.
 */
int32_t app_anc_assist_open_ex(anc_assist_user_t user, anc_assist_sync_mode_t mode, uint32_t timeout_ms);
int32_t app_anc_assist_close_ex(anc_assist_user_t user, anc_assist_sync_mode_t mode, uint32_t timeout_ms);
int32_t app_anc_assist_reset_ex(anc_assist_user_t user, anc_assist_sync_mode_t mode, uint32_t timeout_ms);
int32_t app_anc_assist_ctrl_algo_ex(anc_assist_user_t user, anc_assist_sync_mode_t mode, uint32_t timeout_ms, uint32_t ctrl, uint32_t ctrl_type, uint8_t *buf, uint32_t len);
int32_t app_anc_assist_ctrl_stream_ex(anc_assist_user_t user, anc_assist_sync_mode_t mode, uint32_t timeout_ms, uint32_t ctrl, uint32_t ctrl_type, uint8_t *buf, uint32_t len);
#define app_anc_assist_open(u) \
    app_anc_assist_open_ex((u), ANC_ASSIST_ASYNC, ANC_ASSIST_NO_WAIT)
#define app_anc_assist_close(u) \
    app_anc_assist_close_ex((u), ANC_ASSIST_ASYNC, ANC_ASSIST_NO_WAIT)
#define app_anc_assist_reset(u) \
    app_anc_assist_reset_ex((u), ANC_ASSIST_ASYNC, ANC_ASSIST_NO_WAIT)
#define app_anc_assist_ctrl_algo(u, ctrl, ctrl_type, buf, len) \
    app_anc_assist_ctrl_algo_ex((u), ANC_ASSIST_ASYNC, ANC_ASSIST_NO_WAIT, \
                                    (ctrl), (ctrl_type), (buf), (len))
#define app_anc_assist_ctrl_stream(u, ctrl, ctrl_type, buf, len) \
    app_anc_assist_ctrl_stream_ex((u), ANC_ASSIST_ASYNC, ANC_ASSIST_NO_WAIT, \
                                    (ctrl), (ctrl_type), (buf), (len))

int32_t app_anc_assist_process(void *pcm_buf, uint32_t pcm_len);
int32_t app_anc_assist_process_interval(void *buf, uint32_t len);
int32_t app_anc_assist_parser_app_mic_buf(void *buf, uint32_t *len);
voice_assist_user_info_t *app_anc_assist_get_user_index(void);

int32_t app_voice_assist_stream_register(const uint8_t* user_name, voice_assist_user_register_cfg* voice_assist_callback, uint8_t *user_ptr, uint32_t *user_mic_cfg);

int32_t anc_assist_dsp_send_result_to_apply(anc_assist_user_t user, uint8_t *buf, uint32_t len,  uint32_t cmd);
uint32_t codec_play_merge_pilot_data(uint8_t *buf, uint32_t len, void *cfg);
int32_t app_anc_assist_users_suspend(bool en, uint32_t users);
int32_t app_anc_assist_set_app_capture_info(uint32_t frame_len, int32_t sample_rate);
int32_t app_anc_assist_algo_reset(void);
void app_anc_assist_get_cfg(int *frame_size, int *sample_rate,int *ch_num);
int32_t app_anc_assist_get_mic_buf_index(uint32_t mic_map, uint32_t *mic_index);
anc_assist_mode_t app_anc_assist_get_mode(void);

#ifdef __cplusplus
}
#endif

#endif
