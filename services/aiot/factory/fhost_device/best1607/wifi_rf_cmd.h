/***************************************************************************
 *
 * Copyright 2026 BES.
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

#ifndef _WIFI_RF_CMD_H_
#define _WIFI_RF_CMD_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int wifi_rf_save_wifi_power_calib_finish_5g_flag(void);

int wifi_rf_temp_calibration_open(void);

int wifi_rf_test_save_power_5g(int channel, uint16_t powerlevel);
#ifdef __cplusplus
}
#endif

#endif /*_WIFI_RF_CMD_H_ */
