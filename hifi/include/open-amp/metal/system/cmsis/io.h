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

#ifndef __METAL_IO__H__
#error "Include metal/io.h instead of metal/cmsis/io.h"
#endif

#ifndef __METAL_CMSIS_IO_H__
#define __METAL_CMSIS_IO_H__

#ifdef __cplusplus
extern "C" {
#endif

struct metal_io_ops *metal_io_get_ops(void);

struct metal_io_region *metal_io_get_region(void);

#ifdef METAL_INTERNAL
void metal_sys_io_mem_map(struct metal_io_region *io);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __METAL_CMSIS_IO_H__ */
