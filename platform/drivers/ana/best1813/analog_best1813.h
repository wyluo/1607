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
#ifndef __ANALOG_BEST1813_H__
#define __ANALOG_BEST1813_H__

#ifdef __cplusplus
extern "C" {
#endif

void analog_1813_capsensor_open(void);

void analog_1813_capsensor_force_sleep(void);

void analog_1813_capsensor_reset_set(void);

void analog_1813_capsensor_reset_clear(void);

#ifdef __cplusplus
}
#endif

#endif
