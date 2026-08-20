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
#ifndef __APP_VOICE_SERVER_PLAYER_H__
#define __APP_VOICE_SERVER_PLAYER_H__

#ifdef VOICE_SERVER

#include "bluetooth_bt_api.h"
#include "app_bt_stream.h"
#include "hal_aud.h"
#include "stdint.h"

#ifdef __cplusplus
extern "C" {
#endif

enum BT_VOICE_SERVER_TRIGGER_STATUS_T {
    BT_VOICE_SERVER_TRIGGER_STATUS_NULL = 0,
    BT_VOICE_SERVER_TRIGGER_STATUS_INIT,
    BT_VOICE_SERVER_TRIGGER_STATUS_WAIT,
    BT_VOICE_SERVER_TRIGGER_STATUS_OK,
};

typedef struct
{
    uint32_t tg_tick;
    uint32_t vol;
} __attribute__((packed)) app_ibrt_voice_server_report_info_t;

typedef struct
{
    uint8_t voice_device_id;
    bool on;
} __attribute__((packed)) app_ibrt_voice_server_report_request_t;

#define VOICE_SERVER_STREAM_ID (AUD_STREAM_ID_5)
#define VOICE_SERVER_FREQ_CLOCK (APP_SYSFREQ_52M)

#define TRIGGER_CHECKER_VOICE_SERVER_PLAYERBLACK        (1<<0)
#define TRIGGER_CHECKER_VOICE_SERVER_DONE               (TRIGGER_CHECKER_VOICE_SERVER_PLAYERBLACK)

typedef int (*APP_VOICE_SERVER_TRIGGER_CHECKER_TRIGOK_CB)(uint32_t);

void app_voice_server_set_device_id(uint8_t device_id);
uint8_t app_voice_server_get_device_id(void);

uint32_t app_voice_server_get_dma_buffer_delay_us(void);
uint32_t app_voice_server_get_dma_buffer_samples(void);
uint8_t app_voice_server_start(void);
uint8_t app_voice_server_stop(void);
void app_voice_server_trigger_start(uint8_t device_id, uint32_t delay_time_ms);
void app_voice_server_trigger_init(void);
void app_voice_server_trigger_deinit(void);
int app_voice_server_trigger_success(uint32_t trigger_checker);
void app_voice_server_update_trigger_time(uint32_t trigger_time_us);
void app_voice_server_set_trigger_time(uint32_t trigger_time_us);

void app_voice_server_trigger_status_set(enum BT_VOICE_SERVER_TRIGGER_STATUS_T status);
enum BT_VOICE_SERVER_TRIGGER_STATUS_T app_voice_server_trigger_status_get(void);

void app_voice_server_playback_irq_notification(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream);

void app_voice_server_trigger_result(uint8_t device_id);

int app_voice_server_process_run(uint8_t *buf, uint32_t len);
uint32_t bt_voice_server_playback_handler(uint8_t *buf, uint32_t len);
bool app_check_voice_server_isrun(void);

int app_voice_server_trigger_checker_handler(uint32_t trigger_checker);
int app_voice_server_trigger_checker_set_cb(APP_VOICE_SERVER_TRIGGER_CHECKER_TRIGOK_CB trigok_cb_fn);

int app_voice_server_trigger_checker_init(void);
int app_voice_server_trigger_checker_start(void);
int app_voice_server_trigger_checker_stop(void);
int app_voice_server_force_retrigger(uint8_t retriggerType);
int app_bt_stream_ibrt_voice_mismatch_stopaudio(uint8_t device_id);

#ifdef __cplusplus
}
#endif

#endif
#endif