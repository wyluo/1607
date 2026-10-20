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

#ifndef _RWNX_VENDOR_H_
#define _RWNX_VENDOR_H_

#include "rwnx_defs.h"

#define OUI_BES 0x000BE5


/**
 * enum vendor subcommand id
 */
enum bes_vendor_subcmd {
    BES_VENDOR_SUBCMD_TEST = 0,
};


/**
 * vendor commands process definition
 * @vif_idx: VIF index in driver
 * @subcmd: Vendor subcommand id
 * @data: Vendor subcommand data (%NULL if no parameters)
 * @data_len: Data length
 * @resp: Return the pointer of allocated buffer to store the response data
 * @resp_len: Return the length of the response data
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_vendor_cmd_process(u8 vif_idx, u32 subcmd, const u8 *data, size_t data_len, u8 **resp,
                            size_t *resp_len);

#endif