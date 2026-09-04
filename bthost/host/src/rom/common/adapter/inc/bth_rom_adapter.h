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
 * @brief xxx.
 *
 ****************************************************************************/
#ifndef __BTH_ROM_ADAPTER_H__
#define __BTH_ROM_ADAPTER_H__

#ifdef __cplusplus
extern "C" {
#endif

/****************************** header include ********************************/
#include <stdint.h>

/***************************** external declaration *****************************/

/***************************** macro defination *******************************/

/*****************************  type defination ********************************/

void* bth_rom_adapter_bt_fn_get(void);

void* bth_rom_adapter_sys_fn_get(void);

/*****************************  variable defination *****************************/

/*****************************  function declaration ****************************/

#ifdef __cplusplus
}
#endif
#endif /* __BTH_ROM_ADAPTER_H__ */

