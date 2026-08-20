/*****************************************************************************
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
 *****************************************************************************/
#ifndef __TINYREC_ERRNO_H__
#define __TINYREC_ERRNO_H__

#ifdef __cplusplus
extern "C" {
#endif

enum TINYREC_ERRNO_E {
    TINYREC_OK                  = 0,
    TINYREC_ERR_INVALID_ARG     = -1,
    TINYREC_ERR_INVALID_STATE   = -2,
    TINYREC_ERR_NOT_FOUND       = -3,
    TINYREC_ERR_RESOURCE_BUSY   = -4,
    TINYREC_ERR_NO_MEMORY       = -5,
    TINYREC_ERR_UNSUPPORTED     = -6,
    TINYREC_ERR_FULL            = -7,
    TINYREC_ERR_EMPTY           = -8,
    TINYREC_ERR_IO              = -9,
    TINYREC_ERR_BACKEND         = -10,
    TINYREC_ERR_INTERNAL        = -11,
    TINYREC_ERR_BUSY            = -12,
};

static inline int tinyrec_is_ok(int ret)
{
    return ret == TINYREC_OK;
}

static inline int tinyrec_is_error(int ret)
{
    return ret < 0;
}

#ifdef __cplusplus
}
#endif

#endif /* __TINYREC_ERRNO_H__ */