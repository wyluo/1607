/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __BES_HM_ADAPTER_UI_H__
#define __BES_HM_ADAPTER_UI_H__
#include "hal_aud.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CUSTOM_BITRATE
typedef struct
{
    uint32_t aac_bitrate;
    uint32_t sbc_bitpool;
    uint32_t aac_audio_latentcy;
    uint32_t sbc_audio_latentcy;
} ibrt_custome_codec_t;

#ifdef FREEMAN_ENABLED_STERO
#define DEFAULT_AAC_AUDIO_LATENCY (150)
#define DEFAULT_SBC_AUDIO_LATENCY (150)
#else
#define DEFAULT_AAC_AUDIO_LATENCY (280)
#define DEFAULT_SBC_AUDIO_LATENCY (280)
#endif

#define USER_CONFIG_SBC_AUDIO_LATENCY_ERROR (0)
#define USER_CONFIG_AAC_AUDIO_LATENCY_ERROR (0)

#define USER_CONFIG_MIN_AAC_BITRATE (197*1024)
#define USER_CONFIG_MAX_AAC_BITRATE (256*1024)
#define USER_CONFIG_DEFAULT_AAC_BITRATE USER_CONFIG_MAX_AAC_BITRATE

#define USER_CONFIG_MIN_SBC_BITPOOL (41)
#define USER_CONFIG_MAX_SBC_BITPOOL (53)
#define USER_CONFIG_DEFAULT_SBC_BITPOOL USER_CONFIG_MAX_SBC_BITPOOL

void bta_ui_user_a2dp_codec_info_action(void);
uint8_t bta_ui_a2dp_player_playback_delay_mtu_get(uint16_t codec_type);
void bta_ui_update_dest_packet_mtu_set(uint8_t codec_index, uint8_t packet_mtu, uint8_t user_configure);
void bta_ui_set_codec_param(uint32_t aac_bitrate,uint32_t sbc_boitpool,uint32_t aac_audio_latency,uint32_t sbc_audio_latency);
#endif

enum HM_ADAPT_STREAM_TYPE{
    IDLE_MODE = 0,
    BT_MUSIC_MODE = 1,
    BT_CALL_MODE = 2,
    USB_MODE = 3,
    AUX_MODE = 4,
};

void hm_adapt_judge_anc_mode(uint32_t scene , uint32_t curr_anc_mode);

void hm_adapt_set_dac_volume_table(const CODEC_DAC_VOL_T *table_ptr, uint32_t table_num);
void hm_adapt_immediately_update_vol(int8_t vol);
int hm_adapt_get_strean_local_vol(void);


/*CALLBACKS*/
typedef void (*hm_adapt_stream_type_change_cb)(uint32_t type); //HM_ADAPT_STREAM_TYPE
typedef struct hm_adapt_ui_evt_cb
{
    hm_adapt_stream_type_change_cb cb_stream_type_change;
} hm_adapt_ui_evt_cb_t;


hm_adapt_ui_evt_cb_t * hm_adapt_ui_cust_evt_cb(void);
int hm_adapt_ui_register_evt_cb(hm_adapt_ui_evt_cb_t *p_evt_cb);

void hm_adapt_stream_type_change(uint32_t stream_type);

#ifdef __cplusplus
}
#endif

#endif
