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
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_key.h"
#include "i2s_host.h"

void i2s_audio_app(bool on)
{
    TRACE(1, "%s", __func__);
    i2s_host_open();
    TRACE(1, "[%s]: done", __func__);
}

void i2s_audio_app_loop(void)
{

}

int i2s_audio_app_key(enum HAL_KEY_CODE_T code, enum HAL_KEY_EVENT_T event)
{
    return 1;
}

