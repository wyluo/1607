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
#ifndef __RC_BEST1700_H__
#define __RC_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

int rc_fast_wakeup_calib(void);

void rc_fast_wakeup_enable(void);

int rc_clock_calib(void);

void rc_clock_enable(void);

void rc_clock_disable(void);

#ifdef __cplusplus
}
#endif

#endif
