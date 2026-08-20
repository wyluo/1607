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
#ifndef RPMSG_RESET_H
#define RPMSG_RESET_H
#include "stdbool.h"
#include "stdint.h"


/**
 * struct reset_control_ops - reset controller driver callbacks
 *
 * @reset: for self-deasserting resets, does all necessary
 *         things to reset the device
 * @assert: manually assert the reset line, if supported
 * @deassert: manually deassert the reset line, if supported
 * @status: return the status of the reset line, if supported
 */
struct reset_control_ops {
    int (*bes_reset)(int id);
    int (*bes_assert)(int id);
    int (*bes_deassert)(int id);
    int (*bes_reset_status)(int id);
};

struct reset_rpmsg_device {
    struct rpmsg_device *rdev;
    unsigned long id;
    const struct reset_control_ops *ops;
};

#endif  // RPMSG_RESET_H