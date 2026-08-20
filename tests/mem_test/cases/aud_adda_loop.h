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
#ifndef __AUD_ADDA_LOOP_H__
#define __AUD_ADDA_LOOP_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_key.h"

void aud_adda_loop_app_loop(void);

void aud_adda_loop_init(void);
void aud_adda_setup_mic_ch(enum AUD_CHANNEL_MAP_T ch);
void aud_adda_loop_app(bool on);
void aud_adda_spk_tone(bool enable);
void aud_adda_eq_start(bool on);
void aud_adda_psap_start(bool on);
void aud_adda_anc_spkcalib_start(bool on);
int  aud_adda_fir_test(void);
int  aud_adda_loop_app_key(enum HAL_KEY_CODE_T code, enum HAL_KEY_EVENT_T event);
#ifdef __cplusplus
}
#endif

#endif
