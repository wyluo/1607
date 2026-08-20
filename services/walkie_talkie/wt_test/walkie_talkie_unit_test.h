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

#ifndef __WALKIE_TALKIE_UNIT_TEST_H__
#define __WALKIE_TALKIE_UNIT_TEST_H__

void wt_test_start_adv(uint8_t cmd_len, uint8_t *cmd_param);
void wt_test_stop_adv(uint8_t cmd_len, uint8_t *cmd_param);
void wt_test_update_adv_prim_cfg(uint8_t cmd_len, uint8_t *cmd_param);
void wt_test_update_adv_period_cfg(uint8_t cmd_len, uint8_t *cmd_param);
void wt_test_start_scan(uint8_t cmd_len, uint8_t *cmd_param);
void wt_test_stop_scan(uint8_t cmd_len, uint8_t *cmd_param);
void wt_test_set_scan_param_1m(uint8_t cmd_len, uint8_t *cmd_param);
void wt_test_stop_per_sync(uint8_t cmd_len, uint8_t *cmd_param);

#endif /* __APP_WALKIE_TALKIE_UNIT_TEST_H__ */

