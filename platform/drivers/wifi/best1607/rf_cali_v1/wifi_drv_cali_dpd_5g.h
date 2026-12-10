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

#ifndef __WIFI_DRV_CALI_DPD_5G_H__
#define __WIFI_DRV_CALI_DPD_5G_H__

#include "wifi_drv_cali_common.h"

extern uint16_t wifi_cali_dpd_loop_5g_anareg[][2];

extern uint32_t wifi_cali_dpd_loop_5g_digreg[][2];

void wifi_cali_dpd_loop_5g_table_rows_size(wifi_rf_tbl_row_info_t *tbl_info);

void wifi_cali_dpd_loop_cfg_5g(void);

void wifi_rf_dpd_5g_search_tpc_gain(uint8_t band, uint8_t channel, bool fem_byp_flag);

void wifi_cali_dpd_5G(uint8_t freq_index, uint8_t band);

#endif