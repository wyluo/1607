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
 * @file bes_rpchan.h
 * @brief rpchan header entry in old version
 */

#ifndef __BES_RPCHAN_H__
#define __BES_RPCHAN_H__

#include "open-amp/rpchan/rpchan.h"

/**
 * @defgroup RPchan_Callback_Level Callback Level
 * @{
 */

#define BES_RPCHAN_CB_FIX                   RPCHAN_CB_PRIV      /*!< equivalent RPCHAN_CB_PRIV */
#define BES_RPCHAN_CB_LV0                   RPCHAN_CB_L0        /*!< equivalent RPCHAN_CB_L0 */
#define BES_RPCHAN_CB_LV1                   RPCHAN_CB_L1        /*!< equivalent RPCHAN_CB_L1 */
#define BES_RPCHAN_CB_LV2                   RPCHAN_CB_L2        /*!< equivalent RPCHAN_CB_L2 */
#define BES_RPCHAN_CB_LV3                   RPCHAN_CB_L3        /*!< equivalent RPCHAN_CB_L3 */
#define BES_RPCHAN_CB_LV4                   RPCHAN_CB_L4        /*!< equivalent RPCHAN_CB_L4 */
#define BES_RPCHAN_CB_LV_QTY                RPCHAN_CB_L_QTY     /*!< equivalent RPCHAN_CB_L_QTY */

/**
 * @}
 */

/**
 * @defgroup RPchan_Callback_Type Callback Type
 * @{
 */

#define BES_RPCHAN_RX_MASK                  RPCHAN_CB_RX        /*!< equivalent RPCHAN_CB_RX */
#define BES_RPCHAN_TX_MASK                  RPCHAN_CB_TX        /*!< equivalent RPCHAN_CB_TX */
#define BES_RPCHAN_START_MASK               RPCHAN_CB_START     /*!< equivalent RPCHAN_CB_START */
#define BES_RPCHAN_CLOSE_MASK               RPCHAN_CB_STOP      /*!< equivalent RPCHAN_CB_STOP */

/**
 * @}
 */

/**
 * @defgroup RPchan_Channel_Status Channel Status
 * @{
 */

#define BES_RPCHAN_STATUS_CLOSE             RPCHAN_STATUS_STOP          /*!< equivalent RPCHAN_STATUS_STOP */
#define BES_RPCHAN_STATUS_INVOK             RPCHAN_STATUS_READY_START   /*!< equivalent RPCHAN_STATUS_READY_START */
#define BES_RPCHAN_STATUS_START             RPCHAN_STATUS_START         /*!< equivalent RPCHAN_STATUS_START */
#define BES_RPCHAN_STATUS_READYCLOSE        RPCHAN_STATUS_READY_STOP    /*!< equivalent RPCHAN_STATUS_READY_STOP */

/**
 * @}
 */

#endif
