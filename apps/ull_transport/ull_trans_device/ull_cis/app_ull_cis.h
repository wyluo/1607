/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 * @brief ULL CIS transport module - header.
 *
 ****************************************************************************/
#ifndef APP_ULL_CIS_H_
#define APP_ULL_CIS_H_

#ifdef ULL_CIS_SUPPORT

#include "app_ull_trans.h"

#ifdef __cplusplus
extern "C" {
#endif

enum ULL_CIS_ROLE_T {
    ULL_CIS_CENTRAL    = 0,
    ULL_CIS_PERIPHERAL = 1,
    ULL_CIS_ROLE_MAX
};

/**
 * @brief Open a CIS transport connection.
 *
 * Initializes the internal environment, validates the role, caches the
 * configuration for later use in CIG parameter setup, allocates the
 * downlink data queue, and starts the appropriate BLE subsystem:
 * - CENTRAL:    starts BLE scanning for a PERIPHERAL advertising the CIS
 *               service UUID.
 * - PERIPHERAL: starts BLE advertising with the CIS service UUID.
 *
 * @param role  CIS role (CENTRAL or PERIPHERAL).
 * @param cfg   CIS configuration. Pass NULL for defaults.
 *              Individual fields set to 0 also fall back to defaults.
 */
void ull_cis_open(enum ULL_CIS_ROLE_T role, const ull_trans_cis_cfg_t *cfg);

/**
 * @brief Close the CIS transport connection.
 *
 * Stops all BLE and audio subsystems in reverse order of ull_cis_open():
 * stops the DAC playback stream, disconnects the ACL connection (which also
 * triggers CIS/CIG teardown via callbacks), stops BLE scanning/advertising,
 * stops and closes the I2S capture stream (central only), re-enables BT sleep,
 * and releases the system frequency request.
 *
 * Safe to call multiple times; a no-op if no connection is currently open.
 */
void ull_cis_close(void);

#ifdef __cplusplus
}
#endif

#endif /* ULL_CIS_SUPPORT */

#endif /* APP_ULL_CIS_H_ */
