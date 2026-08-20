/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __HW_VAD_H__
#define __HW_VAD_H__

#include "hal_aud.h"
#include "audioflinger.h"
#include "hal_sysfreq.h"

#ifdef __cplusplus
extern "C" {
#endif

/* VAD default parameters */
#define VAD_DEFAULT_UDC         0x1//0xa
#define VAD_DEFAULT_UPRE        0x4
#define VAD_DEFAULT_SENSOR_FRAME_LEN    8       // 1.6K sample rate
#define VAD_DEFAULT_MIC_FRAME_LEN       0x50    // 16K sample rate
#define VAD_DEFAULT_MVAD        0x7
#define VAD_DEFAULT_DIG_MODE    0x1
#define VAD_DEFAULT_PRE_GAIN    0x4
#define VAD_DEFAULT_STH         0x10
#define VAD_DEFAULT_DC_BYPASS   0x0
#define VAD_DEFAULT_FRAME_TH0   0x32
#define VAD_DEFAULT_FRAME_TH1   0x1f4
#define VAD_DEFAULT_FRAME_TH2   0x1388
#define VAD_DEFAULT_RANGE0      0xf
#define VAD_DEFAULT_RANGE1      0x32
#define VAD_DEFAULT_RANGE2      0x96
#define VAD_DEFAULT_RANGE3      0x12c
#define VAD_DEFAULT_PSD_TH0     0x0
#define VAD_DEFAULT_PSD_TH1     0x07ffffff

/* identify number of voice detector */
enum hw_vad_id {
    HW_VAD_ID_0,
    HW_VAD_ID_QTY,
};

struct hw_vad_dev {
    uint8_t init;
    uint8_t dfl;
    uint32_t wakeup_cnt;
    struct AUD_VAD_CONFIG_T conf;
    struct CODEC_VAD_BUF_INFO_T vad_buf_info;
};

/* apis to user */
typedef void (*vad_data_cb_t)(int found);

void hw_vad_config_init(enum hw_vad_id id, enum AUD_SAMPRATE_T sample_rate, enum AUD_BITS_T bits, enum AUD_VAD_TYPE_T vad_type);

void hw_vad_open(enum hw_vad_id id);

void hw_vad_start(enum hw_vad_id id);

void hw_vad_stop(enum hw_vad_id id);

void hw_vad_close(enum hw_vad_id id);

void hw_vad_register_cb(vad_data_cb_t func);

int hw_vad_get_data(uint8_t *buffer, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif