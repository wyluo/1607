/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "hal_trace.h"
#include "bt_common_define.h"
#include "audio_manager.h"
#include "app_audio_active_device_manager.h"
#include "app_audio_focus_control.h"
#include "app_audio_control.h"
#include "hal_location.h"

bool g_sco_ringtone_mode = false;
uint8_t bt_sco_mode;
static bool a2dp_is_run =  false;

void amgr_init(void)
{
    app_audio_adm_init();
    app_audio_focus_init();
    app_audio_control_reset_media_call_info();
}

void amgr_set_bt_sco_ringtone_mode(bool en)
{
    TRACE(2, "[%s] Ringtone mode: %d", __func__, en);
    g_sco_ringtone_mode = en;
}

bool amgr_is_bt_sco_ringtone_mode(void)
{
    return g_sco_ringtone_mode;
}

FRAM_TEXT_LOC uint8_t amgr_is_bluetooth_sco_on()
{
    return bt_sco_mode;
}

void amgr_set_bluetooth_sco_on(uint8_t sco_on)
{
    bt_sco_mode = sco_on;
}

void amgr_set_bt_a2dp_is_on(bool a2dp_on)
{
    a2dp_is_run = a2dp_on;
}

bool amgr_is_bt_a2dp_on(void)
{
    return a2dp_is_run;
}

void amgr_set_bluetooth_output(bool on)
{

}

void amgr_set_speaker_output(bool on)
{

}

void amgr_set_audio_model(bool bt)
{
}

