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

#ifndef __WIFI_DRV_CALI_DC_IQ_2G_V3_H__
#define __WIFI_DRV_CALI_DC_IQ_2G_V3_H__

#include "hal_analogif.h"



void wifi_dc_cali_2g_v3(uint8_t level_sel, uint8_t band);
void wifi_iq_cali_2g_v3(uint8_t level_sel, uint8_t band);
float process_rand_hwacc_2g(void);


#endif

