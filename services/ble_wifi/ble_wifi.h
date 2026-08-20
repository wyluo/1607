/***************************************************************************
 *
 * Copyright 2020-2025 BES.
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

#ifndef __BLE_WIFI_H__
#define __BLE_WIFI_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ble_wifi_handler_t)(const char* cmdParam, uint32_t cmdParamLen);
typedef struct {
    const char* string;
    ble_wifi_handler_t function;
} ble_wifi_cmd_handler_t;

typedef struct {
    uint16_t filepathlen;
    const char* filepath;
    uint16_t  ssid0len;
    const char* ssid0;
    uint16_t  psw00len;
    const char* psw00;
    uint16_t  bssidlen;
    const char* bssid;
    uint16_t  chl00len;
    const char* chl00;
    uint16_t  SecTplen;
    const char* SecTp;
    uint16_t  IsHidlen;
    const char* IsHid;
} ble_wifi_wificonfig_t;

typedef enum {
    conn_event=0x01,
    disconn_event,
    istrs_event,
    delthumbnail_event,
} ble_wifi_transf_event_t;

void ble_wifi_init(void);
void ble_wifi_event_handle(uint8_t* data, uint16_t len);
int ble_wifi_thumbnailtest(const char *filename, uint8_t* buf, uint32_t len);
typedef void (*ble_wifi_transf_handle)(uint8_t event, uint8_t* data, uint32_t len);
#ifdef __cplusplus
    }
#endif

#endif
