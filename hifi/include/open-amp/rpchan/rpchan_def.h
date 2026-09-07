/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

/**
 * @file rpchan_def.h
 * @brief RPchan general definations
 */

#ifndef __RPCHAN_DEF_H__
#define __RPCHAN_DEF_H__

#define RPCHAN_NAME_LENGTH                  (8)                 /*!< RPchan core name max length */

#define RPCHAN_NAME_GEN_A(tunnel, mod)      rpchan_##tunnel##_##mod
#define RPCHAN_NAME_GEN(tunnel, mod)        RPCHAN_NAME_GEN_A(tunnel, mod)
#define RPCHAN_OPS(ops, tunnel)             RPCHAN_NAME_GEN(tunnel, ops)    /*!< generate unique operator name by tunnel name and ops name */
#define RPCHAN_CFG_NAME(tunnel)             RPCHAN_NAME_GEN(tunnel, cfg)    /*!< generate unique config name by tunnel name */
#define RPCHAN_RX_CALLBACK(tunnel)          RPCHAN_NAME_GEN(tunnel, rx)     /*!< generate unique rx handler name by tunnel name */
#define RPCHAN_TX_CALLBACK(tunnel)          RPCHAN_NAME_GEN(tunnel, tx)     /*!< generate unique rx handler name by tunnel name */

/**
 * @brief RPCHAN_REGISTER - register rpchan config to rpchan manager
 *
 * @param tunnel - rpchan tunnel name
 * @param data - private data
 */

#define RPCHAN_REGISTER(tunnel, data)       \
    bes_rpchan_register(&RPCHAN_CFG_NAME(tunnel), &(data))

/**
 * @defgroup RPchan_Error_Code Error Code
 * @details RPchan API return's value
 * @{
 */

#define RPCHAN_STATUS_OK                    (0)
#define RPCHAN_ERROR                        (- 0x10000)

#define RPCHAN_ERR_TIMEOUT                  (RPCHAN_ERROR-0)
#define RPCHAN_ERR_EXEC_ABNORMAL            (RPCHAN_ERROR-1)
#define RPCHAN_ERR_UNENOUGH_BUFFER          (RPCHAN_ERROR-2)
#define RPCHAN_ERR_LEVEL_USED               (RPCHAN_ERROR-3)

#define RPCHAN_ERR_NOT_START                (RPCHAN_ERROR-10)
#define RPCHAN_ERR_NOT_STOP                 (RPCHAN_ERROR-11)
#define RPCHAN_ERR_NOT_IMPL_OPS             (RPCHAN_ERROR-12)

#define RPCHAN_ERR_INVALID_CHAN             (RPCHAN_ERROR-20)
#define RPCHAN_ERR_INVALID_CALLBACK_LEVEL   (RPCHAN_ERROR-21)
#define RPCHAN_ERR_INVALID_CALLBACK_TYPE    (RPCHAN_ERROR-22)
#define RPCHAN_ERR_INVALID_PARAM            (RPCHAN_ERROR-23)

#define RPCHAN_ERR_UNKNOW_CORE_ID           (RPCHAN_ERROR-30)
#define RPCHAN_ERR_UNKNOW_CORE_NAME         (RPCHAN_ERROR-31)
#define RPCHAN_ERR_UNKNOW_CALLBACK          (RPCHAN_ERROR-32)

/**
 * @}
 */

#endif
