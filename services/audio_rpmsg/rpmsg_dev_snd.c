
/*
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
* Date: 2024-01-19
*/

#include <openamp/open_amp.h>
#include "rpmsg_api.h"
#include "rpmsg_audio.h"
#include "hal_trace.h"
#include "inner_debug.h"
#include "xmemory.h"

static void *audio_ctx = NULL;

int rpmsg_dev_snd_driver_init(void)
{
    TRACE(0, "%s(%d)", __func__, __LINE__);
    int ret = xmemory_init();
    if(ret < 0) {
        TRACE(0, "rpmsg dev memory init error.");
        return -1;
    }
    struct rpmsg_device *rpdev = rpmsg_get_dev(0, 0);
    if (rpdev == NULL) {
        TRACE(0, "rpmsg device is null.");
        return -1;
    }
    if (audio_ctx) {
        return 0;
    }
    void *handle = rpmsg_audio_open(rpdev, NULL);
    if (!handle) {
        TRACE(0, "rpmsg_audio_open");
        return -1;
    }
    ret = rpmsg_audio_start(handle);
    if (ret < 0) {
        TRACE(0, "rpmsg_audio_start");
        return -1;
    }
    audio_ctx = handle;
    return 0;
}

void rpmsg_dev_snd_driver_deinit(void)
{
    if (!audio_ctx) {
        return;
    }
    void *temp = audio_ctx;
    audio_ctx = NULL;
    rpmsg_audio_stop(temp);
    rpmsg_audio_close(temp);
    xmemory_uninit();
}
