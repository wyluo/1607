/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include "rpmsg_demo.h"
#include "platform_info.h"
#include <openamp/rpmsg.h>

static struct amp_plat_s *g_amp_plat = NULL;
static void *platform = NULL;
static openamp_platform_init_hook platform_init_hook = NULL;

static void openamp_app(const void *arg)
{
#ifndef RPMSG_DEMO_MASTER
    AMP_DEBUG("slave wait master ready. ");
    while (amp_wait_peer_ready() == 0)
        osDelay(10);
#endif

    platform_init(0, NULL, &platform);

    if (g_amp_plat == NULL)
        g_amp_plat =  metal_allocate_memory(sizeof(struct amp_plat_s));


    g_amp_plat->platform = platform;

#ifdef RPMSG_DEMO_MASTER
    AMP_DEBUG("master notify slave ready. ");
    amp_notify_peer_ready(1);

    g_amp_plat->rdev = platform_create_rpmsg_vdev(platform, 0, VIRTIO_DEV_DRIVER, NULL, NULL);

    AMP_DEBUG("master wait slave ready. ");
    while (amp_wait_peer_ready() == 0)
        osDelay(10);
    if (platform_init_hook) {
        platform_init_hook();
    }
#else
    g_amp_plat->rdev = platform_create_rpmsg_vdev(platform, 0, VIRTIO_DEV_DEVICE, NULL, NULL);
    if (platform_init_hook) {
        platform_init_hook();
    }
    AMP_DEBUG("slave notify master ready. ");
    amp_notify_peer_ready(1);
#endif
}

osThreadDef(openamp_app, osPriorityNormal, 1, (8 * 1024), "openamp_app");

void openamp_init(void)
{
    AMP_DEBUG("Starting amp application...");
    osThreadCreate(osThread(openamp_app), NULL);
}

struct amp_plat_s *openamp_get_inst(void)
{
    return g_amp_plat;
}

void openamp_platform_regster_hook(openamp_platform_init_hook hook)
{
    platform_init_hook = hook;
}
