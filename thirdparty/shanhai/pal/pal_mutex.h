/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
 * Copyright (C), 2018-2021, Arm Technology (China) Co., Ltd.
 * All rights reserved
 *
 * The content of this file or document is CONFIDENTIAL and PROPRIETARY
 * to Arm Technology (China) Co., Ltd. It is subject to the terms of a
 * License Agreement between Licensee and Arm Technology (China) Co., Ltd
 * restricting among other things, the use, reproduction, distribution
 * and transfer.  Each of the embodiments, including this information and,,
 * any derivative work shall retain this copyright notice.
 */

#ifndef PAL_MUTEX_H
#define PAL_MUTEX_H

#include "pal_common.h"

#define MUTEX_LOCK_SUCCESS      0
#define MUTEX_LOCK_FAIL        -1
#define MUTEX_UNLOCK_SUCCESS    0
#define MUTEX_UNLOCK_FAIL      -1

typedef void *pal_mutex_t;

/**
 * \brief          This function initialize a mutex lock.
 *
 *
 * \return         \c Initialized mutex on success, else NULL.
 */
pal_mutex_t pal_mutex_init(void);

/**
 * \brief          This function get a mutex lock.
 *
 * \param m         The mutex lock to get.
 *
 * \return         \c 0 on success.
 */
int32_t pal_mutex_lock(pal_mutex_t m);

/**
 * \brief          This function release a mutex lock.
 *
 * \param m         The mutex lock to release.
 *
 * \return         \c 0 on success.
 */
int32_t pal_mutex_unlock(pal_mutex_t m);

/**
 * \brief          This function destroy a mutex lock.
 *
 * \param m         The mutex lock to destroy.
 *
 * \return         \c 0 on success.
 */
int32_t pal_mutex_destroy(pal_mutex_t m);

#endif /* PAL_MUTEX_H */
