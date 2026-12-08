/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#ifndef __WIFI_RF_DRV_HARDWARE_CFG_H__
#define __WIFI_RF_DRV_HARDWARE_CFG_H__

/*
1700wifi external pa bias en gpio cfg
WIFI_EXTERNAL_PA_BIAS_EN : pa_bias en    0:pa bias no need gpio enable 1:pa bias need gpio en
*/
#if (WIFI_ANA_YB_CFG == 1) && (WIFI_LOWER_POWER_MODE == 0)
#define            WIFI_EXTERNAL_PA_BIAS_EN                 1
#else
#define            WIFI_EXTERNAL_PA_BIAS_EN                 0
#endif

#endif //__WIFI_RF_DRV_HARDWARE_CFG_H__

