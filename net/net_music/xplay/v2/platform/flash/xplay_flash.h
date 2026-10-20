/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#ifndef _XPLAY_FLASH_H_
#define _XPLAY_FLASH_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    XPLAY_FLASH_CONN_TYPE_AP,
    XPLAY_FLASH_CONN_TYPE_P2P,
    XPLAY_FLASH_CONN_TYPE_COUNT,
} XPLAY_FLASH_CONN_TYPE_E;

typedef enum {
    XPLAY_FLASH_MODE_WORK,
    XPLAY_FLASH_MODE_TEST,
    XPLAY_FLASH_MODE_COUNT,
} XPLAY_FLASH_MODE_E;

typedef enum {
    XPLAY_FLASH_RESET_ALL,
    XPLAY_FLASH_RESET_FACTORY_ONLY,
    XPLAY_FLASH_RESET_USERDATA_ONLY,
} XPLAY_FLASH_RESET_TYPE_E;

#define xplay_flash_conn_type_to_string(X) (                             \
    ( (X) == XPLAY_FLASH_CONN_TYPE_AP )  ? "XPLAY_FLASH_CONN_TYPE_AP"  : \
    ( (X) == XPLAY_FLASH_CONN_TYPE_P2P ) ? "XPLAY_FLASH_CONN_TYPE_P2P" : \
                                           "?" )

#define xplay_flash_mode_to_string(X) (                                \
    ( (X) == XPLAY_FLASH_MODE_WORK )    ? "XPLAY_FLASH_MODE_WORK"    : \
    ( (X) == XPLAY_FLASH_MODE_TEST )    ? "XPLAY_FLASH_MODE_TEST"    : \
                                          "?" )

int xplay_flash_init();
int xplay_flash_set_wifi_ssid_pwd(uint8_t conn_type, char* ssid, int ssid_len, char* pwd, int pwd_len, uint8_t hidden);
int xplay_flash_get_wifi_ssid_pwd(uint8_t* conn_type,
                                  char* ssid_buff,
                                  int ssid_buff_len,
                                  int* ssid_buff_used,
                                  char* pwd_buff,
                                  int pwd_buff_len,
                                  int* pwd_buff_used,
                                  uint8_t* hidden);
int xplay_flash_set_wifi_channel(uint8_t channel);
int xplay_flash_get_wifi_channel(uint8_t* channel);
int xplay_flash_set_mode(uint8_t mode);
int xplay_flash_get_mode(uint8_t* mode);
int xplay_flash_set_audio_channel_type(char* channel_type, int channel_type_len);
int xplay_flash_get_audio_channel_type(char* buff, int buff_len, int* used);
int xplay_flash_set_dev_name(char* dev_name, int dev_name_len);
int xplay_flash_get_dev_name(char* buff, int buff_len, int* used);
int xplay_flash_set_group_id(int group_id);
int xplay_flash_get_group_id(int* group_id);
int xplay_flash_set(char* key, void* value, uint32_t value_len);
int xplay_flash_get(char* key, uint8_t* buff, uint32_t buff_len, uint32_t* used);
void xplay_flash_flush();
void xplay_flash_reset(XPLAY_FLASH_RESET_TYPE_E reset_type);
void xplay_flash_show();

#ifdef __cplusplus
}
#endif

#endif  //_XPLAY_FLASH_H_
