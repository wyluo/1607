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
#ifndef __AUDIO_GBL_H__
#define __AUDIO_GBL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "hal_trace.h"

#ifdef I2S_MASTER
#undef I2S_MASTER
#endif

#ifdef USE_PLL
#undef USE_PLL
#endif

extern const uint32_t aud_eng_trmask;

#define AUD_TRACE(mask, str, ...) {if (aud_eng_trmask & (1 << mask)) { TRACE(str, ##__VA_ARGS__);}}

#ifdef __cplusplus
}
#endif

#endif
