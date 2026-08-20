/***************************************************************************
 *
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
 ****************************************************************************/
#ifndef I2S_PLAYBACK_H
#define I2S_PLAYBACK_H

#ifdef __cplusplus
extern "C" {
#endif

void i2s_playback_init();
void i2s_playback_open(enum AUD_STREAM_USE_DEVICE_T device);
void i2s_playback_close(enum AUD_STREAM_USE_DEVICE_T device);

#ifdef __cplusplus
}
#endif

#endif /* I2S_PLAYBACK_H */
