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
#include <errno.h>
#include "reset.h"
#include "rpmsg_api.h"
#include "hal_cmu.h"
#include "hal_trace.h"
#include "hal_timer.h"

#ifdef RTOS
#include "cmsis_os.h"
#endif

#define LPRINTF(format, ...) TRACE(0, format, ##__VA_ARGS__)
#define LPERROR(format, ...) TRACE(0, "ERROR: " format, ##__VA_ARGS__)


static int bes_assert(int id)
{
    int ret;
    ret = hal_cmu_reset_set(id);
    return ret;
}

static int bes_deassert(int id)
{
    int ret;
    ret = hal_cmu_reset_clear(id);
    return ret;
}

static int bes_reset(int id)
{
    int ret;

    ret = hal_cmu_reset_set(id);
    osDelay(5);                     //ensure reset done

    ret = hal_cmu_reset_clear(id);

    return ret;

}

static int bes_reset_status(int id)
{
    int ret;
    ret = hal_cmu_reset_get_status(id);
    return ret;
}

static struct reset_rpmsg_device reset;
static const struct reset_control_ops ops= {
    .bes_assert = bes_assert,
    .bes_deassert = bes_deassert,
    .bes_reset = bes_reset,
    .bes_reset_status = bes_reset_status,
};

struct reset_rpmsg_device * get_reset_rpmsg_device(void)
{
    struct reset_rpmsg_device *rst = &reset;
    rst->ops = &ops;
    rst->rdev = rpmsg_get_dev(0, 0);
    return rst;
}