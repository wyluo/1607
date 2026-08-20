/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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

#ifndef __SSVT_LIB_H__
#define __SSVT_LIB_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ssvt_key_word_handler_t)(void * kws_info,uint16_t len);

/*
 * ssvt_lib_init - initialize/deinitialize samsung voice trigger library
 * parameters:
 *     init    -  true for initilization, false for denitialization
 *     handler -  the key word handler subroutinie; When the sound stream is
 *                parsed and some key words is recognized by ssvt engine, this
 *                subroutine will be invoked immediatelty;
 *
 * return: 0(success), otherwise(failed)
 */
int ssvt_lib_init(bool init, ssvt_key_word_handler_t handler);

/*
 * ssvt_lib_parse_sound - parse sound data comes from microphone
 * parameters:
 *     buf    - the buffer address for mic data
 *     len    - the data length byte number for mic data
 */
uint32_t ssvt_lib_parse_sound(uint8_t *buf, uint32_t len);

uint32_t app_ss_voice_read_ind_ptr_get(uint32_t ** read_ind);

void app_ss_lib_voice_reset(void);

#ifdef __cplusplus
}
#endif

#endif

