/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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

#ifndef __BES3003C_DLD_H__
#define __BES3003C_DLD_H__

#ifdef __cplusplus
extern "C" {
#endif

int dld_start(int mode, int type);

int mst_trans_check_interface(void);

int mst_trans_write32(uint32_t addr, uint32_t val);

int mst_trans_read32(uint32_t addr, uint32_t *val);

int mst_trans_write32_array(uint32_t addr, const uint32_t *pbuf, uint32_t word_size);

#ifdef __cplusplus
}
#endif

#endif
