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
#include <stdint.h>
#include <openamp/rpmsg.h>
#include "cmsis_os.h"

/****************************************************************************
 * Public Types
 ****************************************************************************/

#define AMP_INFO(fmt, ...) TRACE(0,"[INFO][%s:%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define AMP_DEBUG(fmt, ...) TRACE(0,"[DEBUG][%s:%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define AMP_WARN(fmt, ...) TRACE(0,"[WARN][%s:%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define AMP_ERROR(fmt, ...) TRACE(0,"[ERROR][%s:%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define AMP_FATAL(fmt, ...) TRACE(0,"[FATAL][%s:%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)

struct amp_plat_s
{
    void *platform;
    struct rpmsg_device *rdev;
    struct metal_list dev_list;
    void *priv;
};

void openamp_init(void);
struct amp_plat_s *openamp_get_inst(void);

typedef void (*openamp_platform_init_hook)(void);
void openamp_platform_regster_hook(openamp_platform_init_hook hook);
