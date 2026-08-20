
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
#ifndef __AUDIO_MONITOR_H__
#define __AUDIO_MONITOR_H__
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
    AUDIO_MONITOR_HEAD = (1 << 0),
    AUDIO_MONITOR_HEAD_TAIL = (1 << 1),
    AUDIO_MONITOR_SAVE = (1 << 2),
    AUDIO_MONITOR_SAVE_TAIL = (1 << 3),
} audio_monitor_mode_t;
uint32_t audio_monitor_open(const char *name, audio_monitor_mode_t mode, uint32_t bits, uint32_t num, float frame_ms, float interval_ms);
int32_t audio_monitor_close(uint32_t id);
int32_t audio_monitor_process(uint32_t id, uint8_t *buf, uint32_t len);
int32_t audio_monitor_print_curve(uint32_t id, uint8_t *buf, uint32_t len);
#ifdef __cplusplus
}
#endif
#endif
