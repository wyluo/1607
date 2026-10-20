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

#ifndef _RWNX_NOTIFY_H_
#define _RWNX_NOTIFY_H_

#include "rwnx_defs.h"

#ifndef __WIFI_RF_TEST_ONLY__
void rwnx_notify_lmac_fatal_error(void);

void rwnx_notify_work_channel_changed(uint8_t vif_type, int channel);

void rwnx_notify_cca_busy_report(uint16_t freq, uint32_t detect_time, uint32_t busy_time);

#else
static inline void rwnx_notify_lmac_fatal_error(void) {}

static inline void rwnx_notify_work_channel_changed(uint8_t vif_type, int channel) {}

static inline void rwnx_notify_cca_busy_report(uint16_t freq, uint32_t detect_time,
                                               uint32_t busy_time) {}
#endif /* __WIFI_RF_TEST_ONLY__ */

#endif /* _RWNX_NOTIFY_H_ */