/***************************************************************************
 *
 * Copyright 2020-2030 BES.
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
#ifndef __GSOUND_HOTWORD_COMMON_H__
#define __GSOUND_HOTWORD_COMMON_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "gsound_target_hotword_common.h"

/******************************macro defination*****************************/
#define STRING_TERMINATOR_NULL "\0"
#define STRING_TERMINATOR_SIZE 1

//!< hotword model size changed and should adjust the flash section size at
//!< the sametime., @see HOTWORD_SECTION_SIZE in common.mk
#ifndef HOTWORD_MODEL_MAX_SIZE
#define HOTWORD_MODEL_MAX_SIZE (0xD000) //!< should adjust this value if
#endif

#define GSOUND_MAX_SUPPORTED_MODELS 8
#define GSOUND_HOTWORD_SUPPORTED_MODEL_ID_BYTES \
  ((GSOUND_HOTWORD_MODEL_ID_BYTES) + (STRING_TERMINATOR_SIZE))
#define GSOUND_MAX_SUPPORTED_HOTWORD_MODELS_BYTES \
  ((GSOUND_MAX_SUPPORTED_MODELS) * (GSOUND_HOTWORD_SUPPORTED_MODEL_ID_BYTES))

void gsound_custom_hotword_mcu_prepare(const char *model_id, uint32_t modelAddr, uint32_t modelLen);

void gsound_custom_hotword_mcu_start(void);

void gsound_custom_hotword_mcu_process(uint8_t *ptrBuf, uint32_t length, uint8_t *outputPtr, uint32_t outputSize);

void gsound_custom_hotword_mcu_stream_started(void);

void gsound_custom_hotword_mcu_stream_stoped(void);

void gsound_custom_hotword_mcu_mic_open(void);

void gsound_custom_hotword_mcu_mic_close(void);

void gsound_custom_hotword_upstream_start(void);

void gsound_custom_hotword_upstream_stop(void);

bool gsound_custom_hotword_if_allow_process(void);

bool gsound_custom_hotword_if_need_cache_pcm(void);

bool gsound_custom_hotword_if_need_hw_buff(void);

uint8_t *gsound_custom_hotword_get_cache_pcm_buff(void);

uint8_t *gsound_custom_hotword_get_hw_buff(void);

void gsound_custom_hotword_detection_stop(void) __attribute__((used));

void gsound_custom_set_model_actived(bool enable) __attribute__((used));

#ifdef GSOUND_HOTWORD_ON_DSP
void gsound_custom_recv_cmd_or_rsp_handler(uint16_t cmd, uint8_t* ptr, uint16_t len);
void gsound_custom_sync_model_file(void);
#endif

#ifdef __cplusplus
}
#endif

#endif //#ifndef __GSOUND_HOTWORD_MCU_COMMON_H__
