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

#ifndef __EAUDIO_HEAP_H__
#define __EAUDIO_HEAP_H__

#include "eaudio_defines.h"

#if defined(__cplusplus)
extern "C" {
#endif

int eaudio_heap_init(void);
void *eaudio_heap_alloc(unsigned int size);
void eaudio_heap_free(void *ptr);

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_HEAP_H__ */