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
#ifndef __APP_WIFI_SOUND_CUSTOM_H__
#define __APP_WIFI_SOUND_CUSTOM_H__

#ifdef WIFI_SPEAKER_UI_ENABLE
#include "bwifi_interface.h"

typedef enum {
    WIFISOUND_WIFI_STATE_IDLE,
    WIFISOUND_WIFI_STATE_CONNECT_START,
    WIFISOUND_WIFI_STATE_CONNECT_STOP
} WifiSoundWifiState_t;

typedef enum {
    WIFISOUND_WIFI_ERROR_NO_ERROR,
    WIFISOUND_WIFI_ERROR_CONNECT_FAIL
} WifiSoundWifiError_t;

typedef enum {
    WIFISOUND_WIFI_CONNECT_WAY_UNKNOWN,
    WIFISOUND_WIFI_CONNECT_WAY_BWIFI,
    WIFISOUND_WIFI_CONNECT_WAY_WAC
} WifiSoundWifiConnectWay_t;

#define WifiSoundWifiStateToString( X ) (                                                  \
    ( (X) == WIFISOUND_WIFI_STATE_IDLE )          ? "WIFISOUND_WIFI_STATE_IDLE"          : \
    ( (X) == WIFISOUND_WIFI_STATE_CONNECT_START ) ? "WIFISOUND_WIFI_STATE_CONNECT_START" : \
    ( (X) == WIFISOUND_WIFI_STATE_CONNECT_STOP )  ? "WIFISOUND_WIFI_STATE_CONNECT_STOP"  : \
                                                    "?" )

#define WifiSoundWifiErrorToString( X ) (                                                \
    ( (X) == WIFISOUND_WIFI_ERROR_NO_ERROR )     ? "WIFISOUND_WIFI_ERROR_NO_ERROR"     : \
    ( (X) == WIFISOUND_WIFI_ERROR_CONNECT_FAIL ) ? "WIFISOUND_WIFI_ERROR_CONNECT_FAIL" : \
                                                   "?" )

typedef struct {
    WifiSoundWifiState_t state;
    void (*state_cb)(WifiSoundWifiState_t state, WifiSoundWifiError_t error);
    WifiSoundWifiConnectWay_t connect_way;
    WIFI_USER_EVT_ID wifi_user_event;
    void* connect_sem;
} wifi_sound_wifi_ctx_t;

typedef struct {
    int state;
} wifi_sound_airplay_ctx_t;

typedef struct {
    wifi_sound_wifi_ctx_t wifi_ctx;
    wifi_sound_airplay_ctx_t airplay_ctx;
    int is_initialized;
} wifi_sound_ctx_t;

void soundWifiPowerOn(void);
void speakerWifiPowerOff(void);
void soundWifiPairingModeEntry(void);
void soundWifiPairingModeExit(void);
void speakerWifiAirplayVolUp(void);
void speakerWifiAirplayVolDown(void);
void speakerWifiAirplayPlay(void);
void speakerWifiAirplayPause(void);
void speakerWifiAirplayPlaypause(void);
void speakWifiAirplayPrevious(void);
void speakerWifiAirplayNext(void);
void soundWifiAirplayTeardown(void);
#endif

#endif /*__APP_WIFI_SOUND_CUSTOM_H__ */
