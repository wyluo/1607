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

#ifndef PAL_SEMAPHORE_H
#define PAL_SEMAPHORE_H

typedef void *semaphore_t;

/**
 * \brief          This function initialize a semaphore.
 *
 * \param sem      The semaphore to initialize.
 * \param val      The initializing value.
 */
void pal_sema_init(semaphore_t *sem, int val);

/**
 * \brief          This function try to get a semaphore.
 *
 * \param sem      The semaphore to get.
 */
void pal_sema_down(semaphore_t sem);

/**
 * \brief          This function release a semaphore.
 *
 * \param sem      The semaphrore to release.
 */
void pal_sema_up(semaphore_t sem);

/**
 * \brief          This function destroy a semaphore.
 *
 * \param sem      The semaphore to destroy.
 */
void pal_sema_destroy(semaphore_t sem);

#endif /* PAL_SEMAPHORE_H */
