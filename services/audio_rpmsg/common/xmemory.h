/*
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
 * Date: 2024-01-22
 */

#ifndef __XMEMORY_H__
#define __XMEMORY_H__

#ifdef __cplusplus
extern "C" {
#endif

int xmemory_init(void);

void xmemory_uninit(void);

void *xmemory_malloc(size_t size);

void *xmemory_calloc(size_t nmemb, size_t size);

void xmemory_free(void *p);

#ifdef __cplusplus
}
#endif

#endif /* __XMEMORY_H__ */
