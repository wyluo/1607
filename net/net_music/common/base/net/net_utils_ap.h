

/*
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
* Author: jianchen@bestechnic.com
* Date: 2024-09-29
*/

#ifndef __NET_UTILS_AP__
#define __NET_UTILS_AP__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

typedef struct {
    char ssid[32];
    size_t ssid_len;
    char password[64];
    size_t pwd_len;
    uint8_t channel;
    uint8_t bandwidth;
    uint8_t hidden;
}net_utils_ap_param_t;

#define GET_WIFI_CHANNEL_NUM    42// 14个2g + 28个5g

typedef struct {
    int is_valid;
    int valid_channel_nums;
    uint8_t channels[GET_WIFI_CHANNEL_NUM + 1];
} wifi_support_channel_info_t;

int net_utils_ap_is_enabled();
int net_utils_ap_start_with_IE_none_password(char *ssid, size_t ssid_len, uint8_t channel, const uint8_t *ie, size_t ie_len);
int net_utils_ap_start(char *ssid, size_t ssid_len, char *password, size_t pwd_len, uint8_t channel);
int net_utils_ap_start_with_none_password(char *ssid, size_t ssid_len, uint8_t channel);
void net_utils_ap_stop(void);
int net_utils_ap_is_on();
net_utils_ap_param_t net_utils_ap_get_default_param();
int net_utils_ap_start_with_param(net_utils_ap_param_t *ctx);
int net_utils_ap_switch_channel(uint8_t ch);
// Get current wifi support channels.
wifi_support_channel_info_t *net_utils_ap_get_support_channel_info();
#ifdef __cplusplus
}
#endif

#endif /* __NET_UTILS_AP__ */
