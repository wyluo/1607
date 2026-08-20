/***************************************************************************
*
*Copyright 2015-2030 BES.
*All rights reserved. All unpublished rights reserved.
*
*No part of this work may be used or reproduced in any form or by any
*means, or stored in a database or retrieval system, without prior written
*permission of BES.
*
*Use of this work is governed by a license granted by BES.
*This work contains confidential and proprietary information of
*BES. which is protected by copyright, trade secret,
*trademark and other intellectual property rights.
*
****************************************************************************/


#ifndef __GSOUND_CUSTOM_ACTIONS_H__
#define __GSOUND_CUSTOM_ACTIONS_H__

#ifdef __cplusplus
extern "C"{
#endif

/*****************************header include********************************/
#include "app_key.h"
#include "gsound_target.h"

/******************************macro defination*****************************/
#define BOOL_TO_BIT(b) ((b) ? 1 : 0)
#define BIT_TO_BOOL(b) (( bool )((b) != 0))

/******************************type defination******************************/
typedef enum {
    GSOUND_AUDIO_STATE_IDLE,
    GSOUND_AUDIO_STATE_DETECTING,
    GSOUND_AUDIO_STATE_UPSTREAMING,
} gsound_audio_state_e;

typedef GSoundOhdState (*gsound_custom_ohd_state_handler)(void);

typedef void (*gsound_custom_connection_handler)(bool connected);

typedef void (*gsound_custom_actions_handler)(GSoundActionMask actions);

typedef uint32_t (*gsound_custom_get_model_id_handler)(void);

typedef void (*gsound_custom_state_handler)(bool enabled, uint8_t *addr);

typedef void (*gsound_custom_audio_out_handler)(GSoundTargetAudioOutClip clip);

typedef uint32_t (*gsound_custom_get_sn_handler)(uint8_t *sn, uint32_t len);

typedef void (*gsound_custom_get_version_handler)(uint8_t *rev0, uint8_t *rev1, uint8_t *rev2);

typedef bool (*gsound_custom_get_init_flag_handler)(void);

typedef void (*gsound_custom_audio_state_handler)(gsound_audio_state_e state);

typedef bool (*gsound_custom_allow_detection_handler)(void);

typedef struct {
    gsound_custom_connection_handler connHandler;
    gsound_custom_state_handler stateHandler;
    gsound_custom_actions_handler actionsHandler;
    gsound_custom_get_model_id_handler getModelIdHandler;
    gsound_custom_ohd_state_handler ohdHandler;
    gsound_custom_audio_out_handler audioHandler;
    gsound_custom_get_sn_handler getSnHandler;
    gsound_custom_get_version_handler getVersionHandler;
    gsound_custom_get_init_flag_handler getFlagHandler;
    gsound_custom_audio_state_handler audStateHandler;
    gsound_custom_allow_detection_handler allowDetHandler;
} gsound_custom_user_callback_t;

/****************************function declearation**************************/
void gsound_custom_actions_store_lib_interface(const GSoundActionInterface *handlers);

void gsound_custom_key_event_handler(GSoundActionMask action);

GSoundOhdState gsound_custom_get_ohd_state(void);

void gsound_custom_register_user_callback(gsound_custom_user_callback_t *func);

void gsound_custom_update_ohd_state(GSoundOhdState ohd_status);

void gsound_custom_update_conn_state(bool isConnected);

void gsound_custom_update_enable_state(bool enabled, uint8_t *addr);

void gsound_custom_actions_rejected_handle(GSoundActionMask rejected_action);

uint32_t gsound_custom_get_model_id(void);

void gsound_custom_get_fw_version(char *version, uint32_t len);

void gsound_custom_audio_out_event_handler(GSoundTargetAudioOutClip clip);

void gsound_custom_enable(bool enable);

bool gsound_custom_check_if_enable(void);

void gsound_custom_update_audio_state(gsound_audio_state_e state);

bool gsound_custom_check_if_enable_detection(void);

bool gsound_custom_check_if_device_connected(uint8_t *addr);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* #ifndef __GSOUND_CUSTOM_ACTIONS_H__ */
