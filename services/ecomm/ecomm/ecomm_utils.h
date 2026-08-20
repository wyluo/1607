/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

#ifndef __ECOMM_UTILS_H__
#define __ECOMM_UTILS_H__

#include "cmsis_os.h"

#if defined(__cplusplus)
extern "C" {
#endif

#define ECOMM_LOCK_DECLARE(name) \
    void _init_mutex_lock_##name(void); \
    void _mutex_lock_##name(void); \
    void _mutex_unlock_##name(void);

#define ECOMM_LOCK_DEFINE(name) \
    osMutexId _ecomm_gen_mutex_lock_id_##name = NULL; \
    osMutexDef(_ecomm_gen_mutex_lock_##name); \
    void _init_mutex_lock_##name(void) \
    { \
        _ecomm_gen_mutex_lock_id_##name = osMutexCreate(osMutex(_ecomm_gen_mutex_lock_##name)); \
    } \
    void _mutex_lock_##name(void) \
    { \
        osMutexWait(_ecomm_gen_mutex_lock_id_##name, osWaitForever); \
    } \
    void _mutex_unlock_##name(void) \
    { \
        osMutexRelease(_ecomm_gen_mutex_lock_id_##name); \
    }

#define ECOMM_INIT_LOCK(name) _init_mutex_lock_##name()
#define ECOMM_LOCK(name) _mutex_lock_##name()
#define ECOMM_UNLOCK(name) _mutex_unlock_##name()

#if defined(__cplusplus)
}
#endif

#endif /* __ECOMM_UTILS__ */
