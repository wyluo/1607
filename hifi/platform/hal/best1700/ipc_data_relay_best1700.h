/***************************************************************************
 *
 * Copyright 2022-2025 BES.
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
#ifndef __IPC_DATA_RELAY_BEST1700_H__
#define __IPC_DATA_RELAY_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

struct IPC_DATA_RELAY_CFG_T {
    void *buf;
    uint32_t len;
    uint32_t rpos;
    uint32_t wpos;
    uint32_t last_wpos;
};

const void * ipc_data_relay_convert(struct IPC_DATA_RELAY_CFG_T *cfg, const void *data, uint32_t len, int to_src);

#ifdef __cplusplus
}
#endif

#endif

