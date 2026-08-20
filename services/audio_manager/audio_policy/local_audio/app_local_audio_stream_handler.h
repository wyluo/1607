
/***************************************************************************
 *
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
 ****************************************************************************/
#ifndef __APP_LOCAL_AUDIO_POLICY_H__
#define __APP_LOCAL_AUDIO_POLICY_H__

#include "bluetooth.h"
#include "app_audio_focus_control.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LOCAL_AUDIO_DEVICE_ID  (0XEF)

struct local_audio_addr_t {
    uint8_t address[6];
}__attribute__ ((packed));

typedef struct local_audio_addr_t local_aud_addr_t;
typedef void (*player_method)(uint8_t device_id, uint16_t stream_type);

typedef struct
{
    void (*play)(uint8_t device_id, uint16_t stream_type);
    void (*stop)(uint8_t device_id, uint16_t stream_type);
    void (*pause)(uint8_t device_id, uint16_t stream_type);
    void (*play_next)(void);
    void (*play_prev)(void);
}local_audio_player_action_t;

typedef enum 
{
    LOCAL_AUDIO_PAUSE_MODE,
    LOCAL_AUDIO_STOP_MODE,
}AUDIO_CLOSE_MODE_T;

typedef enum 
{
    LOCAL_AUDIO_STATE_IDLE, //not in local_audio_mode
    LOCAL_AUDIO_STATE_ENTERRING,
    LOCAL_AUDIO_STATE_ENTERED_AND_NOT_PLAY,
    LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING,
    LOCAL_AUDIO_STATE_EXITTING,
    LOCAL_AUDIO_STATE_EXITED,
}LOCAL_AUDIO_PLAYER_STATE_T;

typedef struct
{
    bool exit_local_mode_when_user_call_pause;
    bool exit_local_mode_when_user_call_stop;
    bool start_play_immediately_when_enter_local_mode;
}local_audio_player_config_t;

typedef struct
{
    bool is_obj_init;
    LOCAL_AUDIO_PLAYER_STATE_T local_player_state;
    local_aud_addr_t addr;
    uint8_t dev_id;
    int8_t audio_focus_state;
    uint8_t audio_type;
    AUDIO_USAGE_TYPE_E stream_type;
    int focus_request_type;
    bool allow_delay;
    af_ext_policy ext_policy;
    on_audio_focus_change_listener focus_changed_listener;
    AUDIO_CLOSE_MODE_T audio_close_mode;
    local_audio_player_action_t player_action;
}LOCAL_AUDIO_SOURCE_DEVICE_T;

void app_local_audio_player_config_init(void);
void app_local_audio_obj_init(void);

void app_local_audio_enter_local_mode(void);
void app_local_audio_exit_local_mode(void);

void app_local_audio_request_to_stop_and_exit_local_mode(void);
void app_local_audio_request_to_pause_and_exit_local_mode(void);

void app_local_audio_play_song(void);
void app_local_audio_play_next_song(void);
void app_local_audio_play_prev_song(void);

void app_local_audio_pause_song_without_exit_local_mode(void);
void app_local_audio_stop_song_without_exit_local_mode(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_LOCAL_AUDIO_POLICY_H__ */
