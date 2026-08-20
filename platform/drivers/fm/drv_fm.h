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
#ifndef __DRV_FM_H__
#define __DRV_FM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdbool.h"
#include "hal_analogif.h"
#include "hal_cmu.h"
#include "hal_aud.h"
#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(fm)

#ifndef ISPI_FM_REG
#define ISPI_FM_REG(reg)               (reg)
#endif

#define analog_read(reg, val)           hal_analogif_reg_read(ISPI_FM_REG(reg), val)
#define analog_write(reg, val)          hal_analogif_reg_write(ISPI_FM_REG(reg), val)

void fm_open(void);
void fm_close(void);

// etc.

#ifdef __cplusplus
	}
#endif

#endif//__FMDEC_H__
