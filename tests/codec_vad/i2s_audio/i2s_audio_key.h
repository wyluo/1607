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
#ifndef __I2S_AUDIO_KEY__
#define __I2S_AUDIO_KEY__

#ifdef __cplusplus
extern "C" {
#endif
#include <stdbool.h>

void i2s_audio_key_init(void);

void i2s_audio_key_on(bool on);

int  i2s_audio_key_event_process(uint32_t key_code, uint8_t key_event);

#ifdef __cplusplus
}
#endif

#endif
