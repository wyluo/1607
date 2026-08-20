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

#ifndef __SOURCE_MEM_H__
#define __SOURCE_MEM_H__

#include "esource.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct source_mem_priv {
    unsigned char *buff;
    unsigned int buff_len;
} source_mem_priv_t;

extern ep_source_t ep_source_mem;

#ifdef __cplusplus
} // extern "C"
#endif

#endif // __SOURCE_MEM_H__
