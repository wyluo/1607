/**************************************[*************************************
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eaudio_defines.h"
#include "eaudio_policy.h"

eaudio_device_type_t eaudio_policy_select_primary_output(eaudio_device_type_t devices)
{
    if (devices & EAUDIO_DEVICE_OUT_A2DP_SOURCE) {
        return EAUDIO_DEVICE_OUT_A2DP_SOURCE;
    }

    if (devices & EAUDIO_DEVICE_OUT_TIMER) {
        return EAUDIO_DEVICE_OUT_TIMER;
    }
    
    if (devices & EAUDIO_DEVICE_OUT_AUDIO_PCM_PLAYER) {
        return EAUDIO_DEVICE_OUT_AUDIO_PCM_PLAYER;
    }

    return 0;
}

int eaudio_policy_auto_start_after_change_primary(eaudio_device_type_t from, eaudio_device_type_t to)
{
    return 1;
}