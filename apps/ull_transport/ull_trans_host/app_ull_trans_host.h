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
 * @brief ULL Transport host command control module - header.
 *
 ****************************************************************************/
#ifndef APP_ULL_TRANS_HOST_H_
#define APP_ULL_TRANS_HOST_H_

#ifdef ULL_TRANSPORT_HOST

#include "app_ull_trans.h"

/**
 * @brief Open a ULL transport on the device side.
 *
 * Sends an OPEN command via UART to the data transport chip with the
 * specified transport type, role, and optional configuration payload.
 *
 * @param trans_type  Transport type (ULL_TRANS_TYPE_BIS/ACL/CIS).
 * @param role        Device role (e.g. 0=SOURCE/CENTRAL, 1=SINK/PERIPHERAL).
 * @param cfg         Pointer to the transport-specific configuration struct
 *                    (ull_trans_bis_cfg_t / ull_trans_acl_cfg_t /
 *                    ull_trans_cis_cfg_t), or NULL to use defaults.
 *                    The caller must ensure cfg remains valid until the
 *                    function returns (it is copied into the UART tx buffer).
 */
void ull_trans_host_open(uint8_t trans_type, uint8_t role, const void *cfg);

/**
 * @brief Close a ULL transport on the device side.
 *
 * Sends a CLOSE command via UART to the data transport chip for the
 * specified transport type.
 *
 * @param trans_type  Transport type (ULL_TRANS_TYPE_BIS/ACL/CIS).
 */
void ull_trans_host_close(uint8_t trans_type);

#endif /* ULL_TRANSPORT_HOST */

#endif /* APP_ULL_TRANS_HOST_H_ */

