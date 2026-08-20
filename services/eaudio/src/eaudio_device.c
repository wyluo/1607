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

#include "eaudio.h"
#include "eaudio_defines.h"
#include "eaudio_device.h"

#include "eaudio_device_audio_pcm_player.h"
#include "eaudio_device_a2dp_source_thread_delay.h"
#include "eaudio_device_a2dp_source_thread_tick.h"

#define CASE_ENUM(e) case e: return "["#e"]"; break;

static eaudio_device_t *devices[EAUDIO_DEVICE_NUM];

const char *eaudio_device_event_2_str(eaudio_device_event_t event)
{
    switch (event) {
        CASE_ENUM(EAUDIO_DEVICE_EVENT_PULL);
    }

    return "[]";
}

int eaudio_device_init(void)
{
    memset(devices, 0, sizeof(devices));

    eaudio_device_register(&eaudio_device_bt_pcm_player);
    //eaudio_device_register(&eaudio_device_a2dp_source_thread_delay);
    eaudio_device_register(&eaudio_device_a2dp_source_thread_tick);

    return 0;
}

eaudio_device_t *eaudio_device_get(eaudio_device_type_t device_type)
{
    int i = 0;
    for (i = 0; i < EAUDIO_DEVICE_NUM; ++i) {
        if ( (devices[i] != NULL) && (devices[i]->device_type == device_type) ) {
            return devices[i];
        }
    }

    return NULL;
}

int eaudio_device_register(eaudio_device_t *device)
{
    int i = 0;
    for (i = 0; i < EAUDIO_DEVICE_NUM; ++i) {
        if (devices[i] == NULL) {
            devices[i] = device;
            return 0;
        }
    }

    return -1;
}

int eaudio_device_unregister(eaudio_device_t *device)
{
    int i = 0;
    for (i = 0; i < EAUDIO_DEVICE_NUM; ++i) {
        if (devices[i] == device) {
            devices[i] = NULL;
            return 0;
        }
    }

    return -1;
}