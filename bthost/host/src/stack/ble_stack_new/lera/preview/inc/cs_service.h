/***************************************************************************
 *
 * Copyright (c) 2015-2024 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#ifndef __CHANNEL_SOUNDING_SERVICE_H__
#define __CHANNEL_SOUNDING_SERVICE_H__

#include "cs_types.h"

#ifdef __cplusplus
extern "C" {
#endif

// TODO callbacks for CS setup phase status or CS procedure status

// TODO api for continuing CS Setup Phase

// TODO api for enable CS Procedure with parameters or disable CS Procedure

const cs_supp_capas_t *cs_get_local_supp_capas(void);
const cs_config_t *cs_get_config(uint16_t connhdl, uint8_t config_id);
const cs_proc_params_t *cs_get_proc_params(uint16_t connhdl);

#ifdef __cplusplus
}
#endif

#endif  /* __CHANNEL_SOUNDING_SERVICE_H__ */
