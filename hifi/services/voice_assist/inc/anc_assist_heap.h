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
#ifndef __ANC_ASSIST_HEAP_H__
#define __ANC_ASSIST_HEAP_H__

#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif

int anc_assist_heap_init(void);
void *anc_assist_heap_malloc(size_t size);
void *anc_assist_heap_callloc(size_t nmemb, size_t size);
void anc_assist_heap_free(void *p);

#ifdef __cplusplus
}
#endif

#endif
