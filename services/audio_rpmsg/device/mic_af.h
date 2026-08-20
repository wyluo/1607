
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
* Date: 2024-01-16
*/

#ifndef __MIC_AF_H__
#define __MIC_AF_H__

#ifdef __cplusplus
extern "C" {
#endif

enum {
    CAPTURE_STATUS_IDLE = 0,
    CAPTURE_STATUS_OPEN,
    CAPTURE_STATUS_START,
    CAPTURE_STATUS_STOP,
};

typedef void(*mic_af_stream_cfg_cb_t)(void* user_cfg);

typedef void (*mic_af_cb_t)(unsigned char* buf, unsigned int len, void* user_data);

void mic_af_set_stream_cfg_callback(mic_af_stream_cfg_cb_t cb);

// void aud_record_subscribe(capture_cb_t cbf, void *param);

// void aud_record_unsubscribe(capture_cb_t cbf, void *param);

void mic_af_register_output_callback(mic_af_cb_t cb, void* user_data);

void mic_af_unregister_output_callback(mic_af_cb_t cb, void* user_data);

int mic_af_open(int sample_rate, int channels, int sample_bits);

int mic_af_start(void);

void mic_af_stop(void);

void mic_af_close(void);

void mic_af_reset(void);

int mic_af_status(void);

#ifdef __cplusplus
}
#endif

#endif // __MIC_AF_H__
