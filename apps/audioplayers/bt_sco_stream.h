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
#ifndef __BT_SCO_STREAM_H__
#define __BT_SCO_STREAM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "app_utils.h"

typedef bool (*bt_sco_stream_switch_trigger_t)(void);

bool bt_sco_stream_is_cvsd(void);

bool bt_sco_stream_is_msbc(void);

void bt_sco_stream_store_encode_frame2buff();

void bt_sco_stream_switch_trigger_init(bt_sco_stream_switch_trigger_t sco_switch_trigger);

void bt_sco_stream_switch_trigger_deinit(void);

int bt_sco_stream_switch(bool on, enum APP_SYSFREQ_FREQ_T freq);

void bt_sco_stream_set_ext_sco_data_path(void(*playback_cb)(uint8_t *buf, uint32_t len),
        uint32_t (*capture_cb)(uint8_t *buf, uint32_t len));

#ifdef __cplusplus
}
#endif

#endif
