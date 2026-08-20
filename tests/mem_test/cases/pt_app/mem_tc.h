/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __MEM_TC_H__
#define __MEM_TC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"

typedef void (*mem_test_err_notify_t)(const char *s, uint32_t addr, uint32_t val, uint32_t patt);

void mem_test_setup_error_notify(mem_test_err_notify_t notify);

int mem_device_test_suite(uint32_t addr, uint32_t size);

#ifdef __cplusplus
}
#endif

#endif
