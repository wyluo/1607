/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __SPEECH_PROCESS_H__
#define __SPEECH_PROCESS_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_sysfreq.h"

enum HAL_CMU_FREQ_T speech_process_need_freq(void);
void speech_process_reset_speech_buffer(void);
enum AUD_SAMPRATE_T speech_process_get_codec_sample_rate(void);

void speech_process_init(int usb_sample_rate, int usb_sample_bit, int frame_len,
                        int channel_num, int usb_channel_num);
void speech_process_deinit(void);
void speech_process_capture_run(uint8_t **buf, uint32_t *len);
void speech_process_playback_run(uint8_t *buf, uint32_t *len);

#ifdef __cplusplus
}
#endif

#endif
