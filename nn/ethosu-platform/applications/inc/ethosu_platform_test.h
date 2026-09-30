/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __ETHOSU_PLATFORM_TEST_H__
#define __ETHOSU_PLATFORM_TEST_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * conv_test, bes_ethosu_test and runInference_test are old API, will be deleted.
 * ethosu_platform_test is new API. Use MACRO to change test case
 */
int conv_test();

int bes_ethosu_test();

int runInference_test();

int ethosu_platform_test();

#ifdef __cplusplus
}
#endif

#endif
