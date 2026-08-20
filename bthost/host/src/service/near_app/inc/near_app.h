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
#ifndef __NEAR_APP_H__
#define __NEAR_APP_H__
#ifdef NEARLINK_HOST_SUPPORT
#include "near_ssap.h"
#include "near_dip.h"
#include "near_batt.h"
#include "near_spp.h"
#include "near_hid.h"
#ifdef __cplusplus
extern "C" {
#endif

void near_app_init(void);
void near_test_init(void);

#ifdef __cplusplus
}
#endif
#endif /* NEARLINK_HOST_SUPPORT */
#endif /* __NEAR_APP_H__ */