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
#ifndef __WIFI_DRV_CALI_DAC_H__
#define __WIFI_DRV_CALI_DAC_H__

#ifdef __cplusplus
extern "C" {
#endif


#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_analogif.h"
#include "wifi_rf_test_def.h"


/*********************** macro **********************/




/*********************** enum **********************/



/*********************** struct **********************/



/********************** extern *************************/


/********************* interface ***********************/

void wifi_cali_dac(void);
void wifi_dac_cali_result_enable(void);

#ifdef __cplusplus
}
#endif

#endif

