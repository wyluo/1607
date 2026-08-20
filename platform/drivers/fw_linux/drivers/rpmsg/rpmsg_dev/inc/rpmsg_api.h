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
#ifndef RPMSG_API_H
#define RPMSG_API_H

#include "regulator.h"
#include "reset.h"
#include <stdint.h>

#define RPMSG_SERVICE_NAME              "rpmsg-openamp-demo-channel"
#define RPMSG_REGULATOR_SERVICE_NAME    "rpmsg-regulator-channel"
#define RPMSG_RESET_SERVICE_NAME        "rpmsg-reset-channel"

int rpmsg_dev_init(int argc, char *argv[]);
int rpmsg_dev_slave_creat(uint32_t dev_id);
struct rpmsg_device * rpmsg_get_dev(int rproc_id, int vdev_id );

/* rpmsg regulator API */
struct regulator_rpmsg_device * get_regulator_rpmsg_device(void);
void rpmsg_regulator_driver_init(void);

/* rpmsg reset API */
struct reset_rpmsg_device * get_reset_rpmsg_device(void);
void rpmsg_reset_driver_init(void);

#endif
