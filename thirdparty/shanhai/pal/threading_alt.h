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

#ifndef __THREADING_ALT_H__
#define __THREADING_ALT_H__

#if !defined(MBEDTLS_THREADING_PTHREAD)
typedef void * mbedtls_threading_mutex_t;
#endif

void mutex_init_alt( mbedtls_threading_mutex_t *m );
int mutex_lock_alt( mbedtls_threading_mutex_t *m );
int mutex_unlock_alt( mbedtls_threading_mutex_t *m );
void mutex_free_alt( mbedtls_threading_mutex_t *m );

#endif
