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
#ifndef __APP_VOICE_ASSIST_DEMO_H__
#define __APP_VOICE_ASSIST_DEMO_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t *data;
} voice_assist_demo_msg_t;

typedef struct {
    uint32_t mic_power;
} voice_assist_demo_res_t;

int32_t app_voice_assist_demo_open(void);
int32_t app_voice_assist_demo_close(void);
int32_t app_voice_assist_demo_reset(void);
int32_t app_voice_assist_demo_dsp_init(void);
int32_t app_voice_assist_demo_stream_init(void);

#ifdef __cplusplus
}
#endif

#endif
