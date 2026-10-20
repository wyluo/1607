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

#ifndef _WIFI_CH_OPT_IMPL_
#define  _WIFI_CH_OPT_IMPL_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define GET_WIFI_CHANNEL_NUM    42      // 2g(14) + 5g(28)

typedef struct {
    int is_valid;
    int valid_channel_nums;
    uint8_t channels[GET_WIFI_CHANNEL_NUM + 1];
} wifi_support_channel_info_t;

/* support channels, null is error, do not free. */
const wifi_support_channel_info_t *vow_wifi_get_local_channel_info(int update);

/* all channels, -1 is error */
int wifi_ch_opt_init(uint8_t *channels, int count);

/* release all channels */
void wifi_ch_opt_release(void);

/* caculate per channel quality */
void wifi_ch_opt_quality_calc(int channel, char rssi);

/* sort channel, quality value low -> high */
void wifi_ch_opt_sort(void);

/* map support channels to all channels */
void wifi_ch_opts_set_valid(uint8_t *channels, int count);

/* The specified x channel is valid */
void wifi_ch_opt_set_valid(uint8_t channel);

/* The specified x channel is invalid */
void wifi_ch_opt_set_invalid(uint8_t channel);

/* Check channel valid, 1 valid, 0 invalid*/
uint8_t wifi_ch_opt_is_valid(uint8_t channel);

/* get next valid channel, 0 is error */
uint8_t wifi_ch_opt_get_next_valid_channel(void);

/* set next valid channel index, -1 is error */
int wifi_ch_opt_set_valid_channel_index(int index);

void wifi_ch_opt_debug(void);

int wifi_ch_opt_get_best_ch();
uint32_t wifi_ch_opt_get_last_traverse_duration(uint32_t* last_traverse_index);

/* please call vow_wifi_get_local_channel_info refresh before each setup */

#ifdef __cplusplus
}
#endif

#endif /* _WIFI_CH_OPT_IMPL_ */
