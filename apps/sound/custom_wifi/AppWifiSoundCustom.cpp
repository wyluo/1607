/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author ruisong
 * @date 2023.06.27         v1.0
 *
 ****************************************************************************/
#ifdef WIFI_SPEAKER_UI_ENABLE
#include "AppWifiSoundCustom.h"
#include "airplay.h"
#include "airplay_sdk.h"
#include "bwifi_interface.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "wac.h"

#ifdef APP_SPEAKER_UI_ENABLE
#include "app_speaker_api.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

extern void posix_daemon_network_recovery(void);

#ifdef __cplusplus
}
#endif

#define entry_log() TRACE(0, "[AWS] %s| entry", __func__)

static wifi_sound_ctx_t wifi_sound_ctx = {
    .is_initialized = 0
};

static void wifi_handle(void const* pArg);
static osThreadId wifi_handle_tid = NULL;
osThreadDef(wifi_handle, osPriorityAboveNormal, 1, (64 * 1024), "wifi_handle");

static void wifi_sound_connect_state_callback(WifiSoundWifiState_t state, WifiSoundWifiError_t error) {
    TRACE(0, "[AWS] %s| status %d=>%d", __func__, wifi_sound_ctx.wifi_ctx.state, state);

    switch (state) {
        case WIFISOUND_WIFI_STATE_IDLE:
            break;
        case WIFISOUND_WIFI_STATE_CONNECT_START:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_wifi_acl_state_handle(SPEAKER_ACL_CONNECTING);
#endif
            break;
        case WIFISOUND_WIFI_STATE_CONNECT_STOP:
            if (error) {
#ifdef APP_SPEAKER_UI_ENABLE
                app_speaker_wifi_acl_state_handle(SPEAKER_ACL_DISCONNECTED);
#endif
            } else {
#ifdef APP_SPEAKER_UI_ENABLE
                app_speaker_wifi_acl_state_handle(SPEAKER_ACL_CONNECTED);
#endif
            }
            break;
        default:
            break;
    }
    wifi_sound_ctx.wifi_ctx.state = state;
}

static void handle_airplay_state_change(char* state_str) {
    if (!state_str) { TRACE(0, "[AWS] %s| !state_str", __func__); return; }

    TRACE(0, "[AWS] %s| state %s", __func__, state_str);
    if (0 == strcmp(state_str, "AIRPLAY_SDK_STATE_IDLE")) {
#ifdef APP_SPEAKER_UI_ENABLE
        app_speaker_airplay_state_handle(SPEAKER_WIFI_AIRPLAY_DISCONNECTED);
#endif
    } else if (0 == strcmp(state_str, "AIRPLAY_SDK_STATE_PREPARED")) {
#ifdef APP_SPEAKER_UI_ENABLE
        app_speaker_airplay_state_handle(SPEAKER_WIFI_AIRPLAY_DISCONNECTED);
#endif
    } else if (0 == strcmp(state_str, "AIRPLAY_SDK_STATE_CONNECTED")) {
#ifdef APP_SPEAKER_UI_ENABLE
        app_speaker_airplay_state_handle(SPEAKER_WIFI_AIRPLAY_CONNECTED);
#endif
    } else if (0 == strcmp(state_str, "AIRPLAY_SDK_STATE_PLAYING")) {
#ifdef APP_SPEAKER_UI_ENABLE
        app_speaker_airplay_state_handle(SPEAKER_WIFI_AIRPLAY_STREAM_STARTED);
#endif
    } else if (0 == strcmp(state_str, "AIRPLAY_SDK_STATE_PAUSED")) {
#ifdef APP_SPEAKER_UI_ENABLE
        app_speaker_airplay_state_handle(SPEAKER_WIFI_AIRPLAY_STREAM_CLOSE);
#endif
    } else {
        TRACE(0, "[AWS] %s| state:%s unknown", __func__, state_str);
    }
}

static void handle_airplay_error(char* error_str) {
    if (!error_str) { TRACE(0, "[AWS] %s| !error_str", __func__); return; }

    TRACE(0, "[AWS] %s| error %s", __func__, error_str);
}

static void airplay_event_callback(void* user_param, char* event_type, char** event_param, int event_param_count, void* ret_buff, int ret_buff_len) {
    if (!event_type) { TRACE(0, "[AWS] %s| !event_type", __func__); return; }
    if (!event_param) { TRACE(0, "[AWS] %s| !event_param", __func__); return; }
    if (event_param_count < 0) { TRACE(0, "[AWS] %s| event_param_count invalid", __func__); return; }

    if (0 == strcmp(event_type, "state_change")) {
        char state_str[32] = {0};
        strncpy(state_str, event_param[0], sizeof(state_str) - 1);
        handle_airplay_state_change(state_str);

    } else if (0 == strcmp(event_type, "error")) {
        char error_str[32] = {0};
        strncpy(error_str, event_param[0], sizeof(error_str) - 1);
        handle_airplay_error(error_str);
    }
}

static int semaphore_wait(osSemaphoreId_t sem_id) {
    if (!sem_id) {
        TRACE(0, "[AWS] %s| !sem_id", __func__);
        return -1;
    }

    int err = -1;
    do {
        int ret = osSemaphoreAcquire(sem_id, osWaitForever);
        if (ret != 0) {
            TRACE(0, "[AWS] %s| osSemaphoreAcquire error(%d)", __func__, ret);
            break;
        }
        err = 0;
    } while (0);
    return err;
}

static int semaphore_post(osSemaphoreId_t sem_id) {
    if (!sem_id) {
        TRACE(0, "[AWS] %s| !sem_id", __func__);
        return -1;
    }

    int err = -1;
    do {
        int ret = osSemaphoreRelease(sem_id);
        if (ret != 0) {
            TRACE(0, "[AWS] %s| osSemaphoreRelease error(%d)", __func__, ret);
            break;
        }
        err = 0;
    } while (0);
    return err;
}

static int semaphore_destroy(osSemaphoreId_t sem_id) {
    if (!sem_id) {
        TRACE(0, "[AWS] %s| !sem_id", __func__);
        return -1;
    }

    int err = -1;
    do {
        int ret = osSemaphoreDelete(sem_id);
        if (ret != 0) {
            TRACE(0, "[AWS] %s| osSemaphoreDelete error(%d)", __func__, ret);
            break;
        }
        err = 0;
    } while (0);
    return err;
}

static osSemaphoreId_t semaphore_create(uint32_t max_count, uint32_t initial_count) {
    osSemaphoreAttr_t sem_attr;
    sem_attr.name = NULL;
    sem_attr.attr_bits = 0U;
    sem_attr.cb_mem = NULL;
    sem_attr.cb_size = 0U;
    return osSemaphoreNew(max_count, initial_count, &sem_attr);
}

static int wifi_destroy_conn_sem(wifi_sound_ctx_t* ctx) {
    if (!ctx) {
        TRACE(0, "[AWS] %s| !ctx", __func__);
        return -1;
    }
    int ret = semaphore_destroy(ctx->wifi_ctx.connect_sem);
    if (ret != 0) {
        TRACE(0, "[AWS] %s| semaphore_destroy error", __func__);
        return -1;
    }
    return 0;
}

static int wifi_create_conn_sem(wifi_sound_ctx_t* ctx) {
    if (!ctx) {
        TRACE(0, "[AWS] %s| !ctx", __func__);
        return -1;
    }
    ctx->wifi_ctx.connect_sem = semaphore_create(1, 0);
    if (ctx->wifi_ctx.connect_sem == NULL) {
        TRACE(0, "[AWS] %s| semaphore_create error", __func__);
        return -1;
    }
    return 0;
}

static int wifi_wait_conn_event(wifi_sound_ctx_t* ctx) {
    if (!ctx) {
        TRACE(0, "[AWS] %s| !ctx", __func__);
        return -1;
    }
    int ret = semaphore_wait(ctx->wifi_ctx.connect_sem);
    if (ret != 0) {
        TRACE(0, "[AWS] %s| semaphore_wait error", __func__);
        return -1;
    }
    return 0;
}

static int wifi_finish_conn_event(wifi_sound_ctx_t* ctx) {
    if (!ctx) {
        TRACE(0, "[AWS] %s| !ctx", __func__);
        return -1;
    }
    int ret = semaphore_post(ctx->wifi_ctx.connect_sem);
    if (ret != 0) {
        TRACE(0, "[AWS] %s| semaphore_post error", __func__);
        return -1;
    }
    return 0;
}

static void wifi_connect_sucess_proc(void) {
    TRACE(0, "[AWS] %s| wifi connect sucess", __func__);

    airplay_stop_all();
    posix_daemon_network_recovery();
    airplay_run((char*)"bes_airplay");
    osDelay(100);
    airplay_add_event_listener((char*)"state_change", airplay_event_callback, NULL);
}

static void wifi_disconnect_sucess_proc(void) {
}

static void wifi_handle(void const* pArg) {
    while (1) {
        wifi_wait_conn_event(&wifi_sound_ctx);
        TRACE(0, "[AWS] %s| wifi_user_event: %d", __func__, wifi_sound_ctx.wifi_ctx.wifi_user_event);
        if (wifi_sound_ctx.wifi_ctx.wifi_user_event == WIFI_USER_EVT_GOT_IP) {
            if (wifi_sound_ctx.wifi_ctx.state_cb) {
                wifi_sound_ctx.wifi_ctx.state_cb(WIFISOUND_WIFI_STATE_CONNECT_STOP, WIFISOUND_WIFI_ERROR_NO_ERROR);
            }
            // wifi_story_info_to_flash();
            osDelay(1000);
            wifi_connect_sucess_proc();
        } else if (wifi_sound_ctx.wifi_ctx.wifi_user_event == WIFI_USER_EVT_DISCONNECTED) {
            if (wifi_sound_ctx.wifi_ctx.state_cb) {
                wifi_sound_ctx.wifi_ctx.state_cb(WIFISOUND_WIFI_STATE_IDLE, WIFISOUND_WIFI_ERROR_NO_ERROR);
            }
            wifi_disconnect_sucess_proc();
            osDelay(200);
        }
    }
}

static void bwifi_connect_callback(WIFI_USER_EVT_ID event_id, void* arg) {
    TRACE(0, "[AWS] %s| event_id: %d", __func__, event_id);

    if (event_id == WIFI_USER_EVT_CONN_INTER_STATE) {
        BWIFI_EVENT_STAMODE_CONNECTING_T *connecting = (BWIFI_EVENT_STAMODE_CONNECTING_T *)arg;
        switch (connecting->state) {
            case INTER_STATE_AUTHENTICATING:
            case INTER_STATE_ASSOCIATING:
            case INTER_STATE_ASSOCIATED:
            case INTER_STATE_4WAY_HANDSHAKE:
            case INTER_STATE_GROUP_HANDSHAKE:
                break;
            case INTER_STATE_AUTH_REJECT:
                break;
            case INTER_STATE_AUTH_TIMEOUT:
            case INTER_STATE_ASSOC_REJECT:
            case INTER_STATE_ASSOC_TIMEOUT:
            case INTER_STATE_HANDSHAKE_FAIL:
                break;
            default:
                /* Unhandled intermediate states */
                return;
        }
    } else if (event_id == WIFI_USER_EVT_CONNECTED) {
        TRACE(0, "[AWS] %s| wifi connect connected", __func__);
#if LWIP_SUPPORT
    } else if (event_id == WIFI_USER_EVT_GOT_IP) {
        TRACE(0, "[AWS] %s| wifi device got ip", __func__);
        wifi_sound_ctx.wifi_ctx.wifi_user_event = WIFI_USER_EVT_GOT_IP;
        wifi_finish_conn_event(&wifi_sound_ctx);
#endif
    } else if (event_id == WIFI_USER_EVT_DISCONNECTED) {
        TRACE(0, "[AWS] %s| wifi connect disconnect", __func__);
        wifi_sound_ctx.wifi_ctx.wifi_user_event = WIFI_USER_EVT_DISCONNECTED;
        wifi_finish_conn_event(&wifi_sound_ctx);
    } else if (event_id == WIFI_USER_EVT_AP_STA_CONNECTED) {
        TRACE(0, "[AWS] %s| wifi ap have station connect", __func__);
    } else if (event_id == WIFI_USER_EVT_AP_STA_DISCONNECTED) {
        TRACE(0, "[AWS] %s| wifi ap have station disconnect", __func__);
    }
}

static void wifi_connect_enter() {
    if (wifi_sound_ctx.wifi_ctx.state_cb) {
        wifi_sound_ctx.wifi_ctx.state_cb(WIFISOUND_WIFI_STATE_CONNECT_START, WIFISOUND_WIFI_ERROR_NO_ERROR);
    }
    if (0) {
        TRACE(0, "[AWS] %s| bwifi_connect_to_ssid starting...", __func__);
        wifi_sound_ctx.wifi_ctx.connect_way = WIFISOUND_WIFI_CONNECT_WAY_BWIFI;
    } else {
        TRACE(0, "[AWS] %s| WAC starting...", __func__);
        wifi_sound_ctx.wifi_ctx.connect_way = WIFISOUND_WIFI_CONNECT_WAY_WAC;
        WACStart();
    }
}

static void app_airplay_entry() {
    bwifi_reg_user_evt_handler(WIFI_USER_EVT_CONN_INTER_STATE, bwifi_connect_callback);
    bwifi_reg_user_evt_handler(WIFI_USER_EVT_CONNECTED, bwifi_connect_callback);
    bwifi_reg_user_evt_handler(WIFI_USER_EVT_GOT_IP, bwifi_connect_callback);
    bwifi_reg_user_evt_handler(WIFI_USER_EVT_DISCONNECTED, bwifi_connect_callback);
    bwifi_reg_user_evt_handler(WIFI_USER_EVT_AP_STA_CONNECTED, bwifi_connect_callback);
    bwifi_reg_user_evt_handler(WIFI_USER_EVT_AP_STA_DISCONNECTED, bwifi_connect_callback);

    if (bwifi_get_current_status() >= BWIFI_STATUS_GOT_IP) {
        TRACE(0, "[AWS] %s| wifi is already connected", __func__);
        wifi_sound_ctx.wifi_ctx.wifi_user_event = WIFI_USER_EVT_GOT_IP;
        wifi_finish_conn_event(&wifi_sound_ctx);
    } else {
        TRACE(0, "[AWS] %s| enter wifi connect ", __func__);
        wifi_connect_enter();
    }
    return;
}

static void app_wifi_sound_init(void) {
    if (wifi_sound_ctx.is_initialized == 1) {
        return;
    }

    if (wifi_handle_tid == NULL) {
        wifi_handle_tid = osThreadCreate(osThread(wifi_handle), NULL);
    }
    memset(&wifi_sound_ctx, 0, sizeof(wifi_sound_ctx_t));
    wifi_create_conn_sem(&wifi_sound_ctx);
    wifi_sound_ctx.wifi_ctx.state_cb = wifi_sound_connect_state_callback;
    wifi_sound_ctx.is_initialized = 1;
}

static void app_wifi_sound_release(void) {
    if (wifi_sound_ctx.is_initialized == 0) {
        return;
    }

    if (wifi_handle_tid) {
        osThreadTerminate(wifi_handle_tid);
        wifi_handle_tid = NULL;
    }
    wifi_destroy_conn_sem(&wifi_sound_ctx);
    memset(&wifi_sound_ctx, 0, sizeof(wifi_sound_ctx_t));
    wifi_sound_ctx.is_initialized = 0;
}

void soundWifiPowerOn(void) {
    entry_log();

    app_wifi_sound_init();
    app_airplay_entry();
}

void speakerWifiPowerOff(void) {
    entry_log();

    airplay_control((char*)"teardown");
    airplay_stop_all();
    bwifi_disconnect();
    app_wifi_sound_release();
}

void soundWifiPairingModeEntry(void) {
    entry_log();

    app_wifi_sound_init();
    app_airplay_entry();
}

void soundWifiPairingModeExit(void) {
    entry_log();

    airplay_control((char*)"teardown");
}

void speakerWifiAirplayVolUp(void) {
    entry_log();

    char cmd[] = "vol_up";
    airplay_control(cmd);
}

void speakerWifiAirplayVolDown(void) {
    entry_log();

    char cmd[] = "vol_down";
    airplay_control(cmd);
}

void speakerWifiAirplayPlay(void) {
    entry_log();

    char cmd[] = "play";
    airplay_control(cmd);
}

void speakerWifiAirplayPause(void) {
    entry_log();

    char cmd[] = "pause";
    airplay_control(cmd);
}

void speakerWifiAirplayPlaypause(void) {
    entry_log();

    char cmd[] = "playpause";
    airplay_control(cmd);
}

void speakWifiAirplayPrevious(void) {
    entry_log();

    char cmd[] = "previous";
    airplay_control(cmd);
}

void speakerWifiAirplayNext(void) {
    entry_log();

    char cmd[] = "next";
    airplay_control(cmd);
}

void soundWifiAirplayTeardown(void) {
    entry_log();

    char cmd[] = "teardown";
    airplay_control(cmd);
}

#endif