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

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "string.h"
#include "plat_types.h"
#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_analogif.h"
#include "hal_chipid.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "wifi_drv_agc.h"
#include "wifi_drv.h"
#include "wifi_drv_cali_common.h"
#include "wifi_drv_rf_init.h"
/********************* outside data ********************/



/********************* inside data *********************/



/********************* interface ***********************/

