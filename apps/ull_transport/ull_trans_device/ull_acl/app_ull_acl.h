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
 * @brief ULL ACL transport module - header.
 *
 ****************************************************************************/
#ifndef APP_ULL_ACL_H_
#define APP_ULL_ACL_H_

#ifdef ULL_ACL_SUPPORT

#include "app_ull_trans.h"

#ifdef __cplusplus
extern "C" {
#endif

enum ULL_ACL_ROLE_T {
    ULL_ACL_CENTRAL    = 0,
    ULL_ACL_PERIPHERAL = 1,
    ULL_ACL_ROLE_MAX
};

/**
 * @brief Open an ACL transport connection.
 *
 * @param role  ACL role (CENTRAL or PERIPHERAL).
 * @param cfg   ACL configuration. Pass NULL for defaults.
 */
void ull_acl_open(enum ULL_ACL_ROLE_T role, const ull_trans_acl_cfg_t *cfg);

/**
 * @brief Close the ACL transport connection.
 */
void ull_acl_close(void);

#ifdef __cplusplus
}
#endif

#endif /* ULL_ACL_SUPPORT */

#endif /* APP_ULL_ACL_H_ */
